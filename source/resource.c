#define ORIGINAL_GAME_DIR HOD_CACHE "Heroes-of-Dragon-Age-v4-4-0-cache-androidp1/com.ea.game.dragonage_row"
#define ORIGINAL_BUNDLE_DIR ORIGINAL_GAME_DIR "/files/UnityCache/Shared"
#define ORIGINAL_LOCALIZATION_DIR ORIGINAL_GAME_DIR "/cache/Localization"
#define ORIGINAL_APK_PATH HOD_CACHE "Heroes-of-Dragon-Age-v4-4-0-androidp1.com.apk"
#define ORIGINAL_APK_DATA_PREFIX "assets/bin/Data/"
#define BUNDLE_FILE_PREFIX "CAB-"
#define EXTRA_ASSET_DIR HOD_CACHE "extra/"

#define CACHE_RESOURCE_PREFIX "cache:"
#define APK_RESOURCE_PREFIX "apk:"
#define CACHE_RESOURCE(name) CACHE_RESOURCE_PREFIX name
#define CACHE_BUNDLE_RESOURCE(bundle, name) CACHE_RESOURCE_PREFIX bundle "/" name
#define APK_RESOURCE(name) APK_RESOURCE_PREFIX name

#define RESOURCE_BUCKET_COUNT 16384
#define RESOURCE_METADATA_MAX (16 * 1024 * 1024)
#define RESOURCE_MUSIC_MAX 32
#define RESOURCE_WORKERS_MAX 16
#define RESOURCE_REF_MAX 256
#define RESOURCE_WORKER_STACK (8 * 1024 * 1024)
#define RESOURCE_INDEX_HEADER "hoda-resource-index 1"
#define RESOURCE_INDEX_BUNDLES_LABEL "bundles"
#define RESOURCE_INDEX_OBJECTS_LABEL "objects"
#define RESOURCE_INDEX_OBJECT_FIELDS 4
#define RESOURCE_UNGROUPED (-1)
#define RESOURCE_FILE_BATCH_MAX 32
#define RESOURCE_FILE_PATH_MAX 512

typedef enum {
    RESOURCE_FILE,
    RESOURCE_CACHE,
    RESOURCE_APK,
} ResourceOrigin;

typedef struct {
    ResourceOrigin origin;
    char bundle[UNITY_NAME_MAX];
    char name[UNITY_NAME_MAX];
    const char *path;
} ResourceRef;

typedef struct {
    char name[UNITY_NAME_MAX];
    int container;
    UnityObject object;
    int next;
} ResourceEntry;

typedef struct {
    ResourceEntry *entries;
    int count;
    int capacity;
    int buckets[RESOURCE_BUCKET_COUNT];
    bool indexed;
} ResourceCatalog;

typedef struct {
    void *stream;
    unsigned char *data;
} ResourceMusicData;

typedef struct {
    char ref[RESOURCE_REF_MAX];
    Image image;
} ResourcePrefetchedImage;

typedef struct {
    ResourcePrefetchedImage *entries;
    int count;
} ResourcePrefetch;

typedef struct {
    char (*refs)[RESOURCE_REF_MAX];
    int count;
    int capacity;
} ResourceRecording;

typedef struct {
    int ref;
    int container;
    unsigned int offset;
    unsigned int size;
} ResourceImageRead;

typedef struct {
    int first;
    int count;
    unsigned int bytes;
} ResourceReadGroup;

typedef struct {
    char paths[RESOURCE_FILE_BATCH_MAX][RESOURCE_FILE_PATH_MAX];
    int count;
} ResourceFileBatch;

typedef struct {
    const ResourceFileBatch *batch;
    int next;
} ResourceFileFetch;

static ResourcePrefetch resource_prefetched;
static ResourceRecording resource_recorded;
static bool resource_recording;
static ResourceCatalog resource_cache;
static ResourceCatalog resource_apk;
static FilePathList resource_bundle_files;
static ApkArchive resource_apk_archive;
static ResourceMusicData resource_music[RESOURCE_MUSIC_MAX];

static int ResourceThreadStart(pthread_t *thread, void *(*routine)(void *), void *argument) {
    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, RESOURCE_WORKER_STACK);
    int result = pthread_create(thread, &attributes, routine, argument);
    pthread_attr_destroy(&attributes);
    return result;
}

static unsigned int ResourceHash(const char *name) {
    unsigned int hash = 2166136261u;
    for (; *name; name++) hash = (hash ^ (unsigned char)*name) * 16777619u;
    return hash % RESOURCE_BUCKET_COUNT;
}

static void ResourceCatalogReset(ResourceCatalog *catalog) {
    MemFree(catalog->entries);
    *catalog = (ResourceCatalog){0};
    for (int i = 0; i < RESOURCE_BUCKET_COUNT; i++) catalog->buckets[i] = -1;
}

static void ResourceCatalogAdd(ResourceCatalog *catalog, const char *name, int container, UnityObject object) {
    if (catalog->count == catalog->capacity) {
        catalog->capacity = catalog->capacity ? catalog->capacity * 2 : 1024;
        catalog->entries = MemRealloc(catalog->entries, sizeof(*catalog->entries) * catalog->capacity);
    }
    unsigned int bucket = ResourceHash(name);
    ResourceEntry *entry = &catalog->entries[catalog->count];
    *entry = (ResourceEntry){.container = container, .object = object, .next = catalog->buckets[bucket]};
    snprintf(entry->name, sizeof(entry->name), "%s", name);
    catalog->buckets[bucket] = catalog->count++;
}

static const char *ResourceBundleName(int container) {
    return GetFileName(resource_bundle_files.paths[container]) + strlen(BUNDLE_FILE_PREFIX);
}

static bool ResourceReadFileRange(FILE *file, unsigned int offset, unsigned char *out, unsigned int size) {
    return fseek(file, (long)offset, SEEK_SET) == 0 && fread(out, 1, size, file) == size;
}

static void ResourceIndexBundle(ResourceCatalog *catalog, int container) {
    FILE *file = fopen(resource_bundle_files.paths[container], "rb");
    if (!file) return;
    unsigned char header[UNITY_HEADER_SIZE];
    unsigned char *metadata = NULL;
    UnityObject *objects = NULL;
    int count = -1;
    if (ResourceReadFileRange(file, 0, header, UNITY_HEADER_SIZE)) {
        unsigned int metadata_end = UnityMetadataEnd(header);
        if (metadata_end <= RESOURCE_METADATA_MAX) {
            metadata = MemAlloc(metadata_end);
            if (ResourceReadFileRange(file, 0, metadata, metadata_end))
                count = UnityReadObjectTable(metadata, metadata_end, &objects);
        }
    }
    unsigned char name_field[4 + UNITY_NAME_MAX];
    for (int i = 0; i < count; i++) {
        if (!UnityIsNamedClass(objects[i].class_id)) continue;
        unsigned int length = objects[i].size < sizeof(name_field) ? objects[i].size : sizeof(name_field);
        if (!ResourceReadFileRange(file, objects[i].offset, name_field, length)) continue;
        char name[UNITY_NAME_MAX];
        UnityObjectName(name_field, length, name);
        ResourceCatalogAdd(catalog, name, container, objects[i]);
    }
    if (count < 0) TraceLog(LOG_WARNING, "Resource: unreadable bundle %s", resource_bundle_files.paths[container]);
    MemFree(objects);
    MemFree(metadata);
    fclose(file);
}

typedef struct {
    ResourceCatalog catalog;
    int *next;
} ResourceBundleJob;

static int ResourceWorkerCount(int tasks) {
    int cores = PlatformProcessorCount();
    int count = cores < RESOURCE_WORKERS_MAX ? cores : RESOURCE_WORKERS_MAX;
    return count < tasks ? count : tasks;
}

static void *ResourceBundleWorker(void *argument) {
    ResourceBundleJob *job = argument;
    ResourceCatalogReset(&job->catalog);
    for (int i = __atomic_fetch_add(job->next, 1, __ATOMIC_RELAXED); i < (int)resource_bundle_files.count;
         i = __atomic_fetch_add(job->next, 1, __ATOMIC_RELAXED))
        ResourceIndexBundle(&job->catalog, i);
    return NULL;
}

static void ResourceIndexBundles(void) {
    int worker_count = ResourceWorkerCount((int)resource_bundle_files.count);
    int next = 0;
    ResourceBundleJob *jobs = MemAlloc(sizeof(*jobs) * RESOURCE_WORKERS_MAX);
    pthread_t threads[RESOURCE_WORKERS_MAX];
    bool threaded[RESOURCE_WORKERS_MAX] = {0};
    for (int i = 0; i < worker_count; i++) jobs[i].next = &next;
    for (int i = 1; i < worker_count; i++) threaded[i] = ResourceThreadStart(&threads[i], ResourceBundleWorker, &jobs[i]) == 0;
    ResourceBundleWorker(&jobs[0]);
    for (int i = 0; i < worker_count; i++) {
        if (i > 0 && threaded[i]) PlatformJoinThread(threads[i]);
        for (int e = 0; e < jobs[i].catalog.count; e++) {
            const ResourceEntry *entry = &jobs[i].catalog.entries[e];
            ResourceCatalogAdd(&resource_cache, entry->name, entry->container, entry->object);
        }
        MemFree(jobs[i].catalog.entries);
    }
    MemFree(jobs);
}

static bool ResourceIndexReadLine(char **cursor, char *line, size_t capacity) {
    char *end = strchr(*cursor, '\n');
    if (!end) return false;
    size_t length = (size_t)(end - *cursor);
    if (length >= capacity) return false;
    memcpy(line, *cursor, length);
    line[length] = '\0';
    *cursor = end + 1;
    return true;
}

static bool ResourceIndexReadCount(char **cursor, const char *label, int *count) {
    char line[RESOURCE_REF_MAX];
    char expected[RESOURCE_REF_MAX];
    snprintf(expected, sizeof(expected), "%s %%d", label);
    return ResourceIndexReadLine(cursor, line, sizeof(line)) && sscanf(line, expected, count) == 1 && *count >= 0;
}

static bool ResourceIndexReadBundles(char **cursor) {
    int count = 0;
    if (!ResourceIndexReadCount(cursor, RESOURCE_INDEX_BUNDLES_LABEL, &count)) return false;
    resource_bundle_files = (FilePathList){
        .capacity = (unsigned int)count,
        .paths = MemAlloc(sizeof(char *) * (count > 0 ? count : 1)),
    };
    char line[RESOURCE_REF_MAX];
    for (int i = 0; i < count; i++) {
        if (!ResourceIndexReadLine(cursor, line, sizeof(line))) return false;
        size_t length = strlen(line) + 1;
        char *path = MemAlloc((unsigned int)length);
        memcpy(path, line, length);
        resource_bundle_files.paths[resource_bundle_files.count++] = path;
    }
    return true;
}

static bool ResourceIndexReadObjects(char **cursor) {
    int count = 0;
    if (!ResourceIndexReadCount(cursor, RESOURCE_INDEX_OBJECTS_LABEL, &count)) return false;
    char line[RESOURCE_REF_MAX];
    for (int i = 0; i < count; i++) {
        if (!ResourceIndexReadLine(cursor, line, sizeof(line))) return false;
        int container = 0, name_start = 0;
        UnityObject object = {0};
        int fields =
            sscanf(line, "%d %u %u %d %n", &container, &object.offset, &object.size, &object.class_id, &name_start);
        if (fields != RESOURCE_INDEX_OBJECT_FIELDS) return false;
        if (container < 0 || container >= (int)resource_bundle_files.count) return false;
        ResourceCatalogAdd(&resource_cache, line + name_start, container, object);
    }
    return true;
}

static bool ResourceLoadIndex(const char *path) {
    if (!path[0] || !FileExists(path)) return false;
    char *text = LoadFileText(path);
    if (!text) return false;
    char *cursor = text;
    char line[RESOURCE_REF_MAX];
    bool loaded = ResourceIndexReadLine(&cursor, line, sizeof(line)) && strcmp(line, RESOURCE_INDEX_HEADER) == 0 &&
                  ResourceIndexReadBundles(&cursor) && ResourceIndexReadObjects(&cursor);
    UnloadFileText(text);
    if (!loaded) TraceLog(LOG_WARNING, "Resource: %s is not a resource index", path);
    return loaded;
}

static bool ResourceIndexNameWritable(const char *name) {
    return name[0] && !strchr(name, '\n') && !strchr(name, '\r');
}

static void ResourceIndexCache(void);

static bool ResourceWriteIndex(const char *path) {
    ResourceIndexCache();
    FILE *file = fopen(path, "wb");
    if (!file) return false;
    int writable = 0;
    for (int i = 0; i < resource_cache.count; i++)
        writable += ResourceIndexNameWritable(resource_cache.entries[i].name);
    fprintf(file, "%s\n%s %u\n", RESOURCE_INDEX_HEADER, RESOURCE_INDEX_BUNDLES_LABEL, resource_bundle_files.count);
    for (unsigned int i = 0; i < resource_bundle_files.count; i++)
        fprintf(file, "%s\n", resource_bundle_files.paths[i]);
    fprintf(file, "%s %d\n", RESOURCE_INDEX_OBJECTS_LABEL, writable);
    for (int i = 0; i < resource_cache.count; i++) {
        const ResourceEntry *entry = &resource_cache.entries[i];
        if (!ResourceIndexNameWritable(entry->name)) continue;
        fprintf(
            file,
            "%d %u %u %d %s\n",
            entry->container,
            entry->object.offset,
            entry->object.size,
            entry->object.class_id,
            entry->name
        );
    }
    bool written = !ferror(file);
    written = fclose(file) == 0 && written;
    TraceLog(LOG_INFO, "Resource: wrote %d objects in %u bundles to %s", writable, resource_bundle_files.count, path);
    return written;
}

static FilePathList ResourceListBundleFiles(void) {
    FilePathList bundle_dirs = LoadDirectoryFiles(ORIGINAL_BUNDLE_DIR);
    FilePathList bundles = {
        .capacity = bundle_dirs.count,
        .paths = MemAlloc(sizeof(char *) * (bundle_dirs.count > 0 ? bundle_dirs.count : 1)),
    };
    for (unsigned int d = 0; d < bundle_dirs.count; d++) {
        if (!DirectoryExists(bundle_dirs.paths[d])) continue;
        FilePathList files = LoadDirectoryFiles(bundle_dirs.paths[d]);
        for (unsigned int i = 0; i < files.count && bundles.count < bundles.capacity; i++) {
            if (strncmp(GetFileName(files.paths[i]), BUNDLE_FILE_PREFIX, strlen(BUNDLE_FILE_PREFIX)) != 0) continue;
            size_t length = strlen(files.paths[i]) + 1;
            char *path = MemAlloc((unsigned int)length);
            memcpy(path, files.paths[i], length);
            bundles.paths[bundles.count++] = path;
        }
        UnloadDirectoryFiles(files);
    }
    UnloadDirectoryFiles(bundle_dirs);
    return bundles;
}

bool ResourceCacheInstalled(void) {
    FilePathList bundles = ResourceListBundleFiles();
    bool installed = bundles.count > 0;
    UnloadDirectoryFiles(bundles);
    return installed;
}

static void ResourceIndexCache(void) {
    if (resource_cache.indexed) return;
    ResourceCatalogReset(&resource_cache);
    resource_cache.indexed = true;
    if (ResourceLoadIndex(HOD_RESOURCE_INDEX)) {
        TraceLog(
            LOG_INFO,
            "Resource: loaded %d objects in %u cache bundles from %s",
            resource_cache.count,
            resource_bundle_files.count,
            HOD_RESOURCE_INDEX
        );
        return;
    }
    resource_bundle_files = ResourceListBundleFiles();
    if (resource_bundle_files.count == 0) TraceLog(LOG_FATAL, "Resource: no bundles in %s", ORIGINAL_BUNDLE_DIR);
    ResourceIndexBundles();
    TraceLog(
        LOG_INFO, "Resource: indexed %d objects in %u cache bundles", resource_cache.count, resource_bundle_files.count
    );
}

static bool ResourceIsApkData(const ApkEntry *entry) {
    size_t prefix = strlen(ORIGINAL_APK_DATA_PREFIX);
    return strncmp(entry->name, ORIGINAL_APK_DATA_PREFIX, prefix) == 0 && entry->name[strlen(entry->name) - 1] != '/';
}

static void ResourceIndexApk(void) {
    if (resource_apk.indexed) return;
    ResourceCatalogReset(&resource_apk);
    resource_apk.indexed = true;
    if (!ApkOpen(&resource_apk_archive, ORIGINAL_APK_PATH))
        TraceLog(LOG_FATAL, "Resource: could not open %s", ORIGINAL_APK_PATH);
    for (int e = 0; e < resource_apk_archive.count; e++) {
        if (!ResourceIsApkData(&resource_apk_archive.entries[e])) continue;
        unsigned int size = 0;
        unsigned char *data = ApkReadEntry(&resource_apk_archive, &resource_apk_archive.entries[e], &size);
        UnityObject *objects = NULL;
        int count = data ? UnityReadObjectTable(data, size, &objects) : -1;
        for (int i = 0; i < count; i++) {
            if (!UnityIsNamedClass(objects[i].class_id) || objects[i].offset + objects[i].size > size) continue;
            char name[UNITY_NAME_MAX];
            UnityObjectName(data + objects[i].offset, objects[i].size, name);
            ResourceCatalogAdd(&resource_apk, name, e, objects[i]);
        }
        MemFree(objects);
        MemFree(data);
    }
    TraceLog(LOG_INFO, "Resource: indexed %d objects in %s", resource_apk.count, ORIGINAL_APK_PATH);
}

static ResourceRef ResourceParse(const char *ref) {
    ResourceRef parsed = {.origin = RESOURCE_FILE, .path = ref};
    const char *rest = NULL;
    if (strncmp(ref, CACHE_RESOURCE_PREFIX, strlen(CACHE_RESOURCE_PREFIX)) == 0) {
        parsed.origin = RESOURCE_CACHE;
        rest = ref + strlen(CACHE_RESOURCE_PREFIX);
    } else if (strncmp(ref, APK_RESOURCE_PREFIX, strlen(APK_RESOURCE_PREFIX)) == 0) {
        parsed.origin = RESOURCE_APK;
        rest = ref + strlen(APK_RESOURCE_PREFIX);
    }
    if (!rest) return parsed;
    const char *slash = strchr(rest, '/');
    if (slash) {
        snprintf(parsed.bundle, sizeof(parsed.bundle), "%.*s", (int)(slash - rest), rest);
        rest = slash + 1;
    }
    snprintf(parsed.name, sizeof(parsed.name), "%s", rest);
    return parsed;
}

static bool ResourceCacheEntryPrecedes(const ResourceCatalog *catalog, int entry, int other) {
    int bundle_order = strcmp(
        ResourceBundleName(catalog->entries[entry].container), ResourceBundleName(catalog->entries[other].container)
    );
    return bundle_order < 0 || (bundle_order == 0 && entry < other);
}

static const ResourceEntry *ResourceFind(const ResourceRef *ref, int class_id) {
    ResourceCatalog *catalog = ref->origin == RESOURCE_CACHE ? &resource_cache : &resource_apk;
    if (ref->origin == RESOURCE_CACHE)
        ResourceIndexCache();
    else
        ResourceIndexApk();
    int found = -1;
    for (int i = catalog->buckets[ResourceHash(ref->name)]; i >= 0; i = catalog->entries[i].next) {
        const ResourceEntry *entry = &catalog->entries[i];
        if (entry->object.class_id != class_id || strcmp(entry->name, ref->name) != 0) continue;
        if (ref->origin != RESOURCE_CACHE) return entry;
        if (ref->bundle[0] && strcmp(ResourceBundleName(entry->container), ref->bundle) != 0) continue;
        if (found < 0 || ResourceCacheEntryPrecedes(catalog, i, found)) found = i;
    }
    return found < 0 ? NULL : &catalog->entries[found];
}

static unsigned char *ResourceReadObject(const ResourceRef *ref, const ResourceEntry *entry) {
    unsigned char *object = MemAlloc(entry->object.size > 0 ? entry->object.size : 1);
    bool ok = false;
    if (ref->origin == RESOURCE_CACHE) {
        PlatformFileRange range = {.offset = entry->object.offset, .size = entry->object.size, .out = object};
        ok = PlatformReadFileRanges(resource_bundle_files.paths[entry->container], &range, 1);
    } else {
        unsigned int size = 0;
        unsigned char *data =
            ApkReadEntry(&resource_apk_archive, &resource_apk_archive.entries[entry->container], &size);
        ok = data && entry->object.offset + entry->object.size <= size;
        if (ok) memcpy(object, data + entry->object.offset, entry->object.size);
        MemFree(data);
    }
    if (ok) return object;
    MemFree(object);
    return NULL;
}

static unsigned char *ResourceLoadObject(const char *ref, int class_id, unsigned int *size) {
    ResourceRef parsed = ResourceParse(ref);
    const ResourceEntry *entry = ResourceFind(&parsed, class_id);
    unsigned char *object = entry ? ResourceReadObject(&parsed, entry) : NULL;
    *size = object ? entry->object.size : 0;
    if (!object) TraceLog(LOG_WARNING, "Resource: %s not found", ref);
    return object;
}

typedef struct {
    int path_id;
    unsigned char *data;
    unsigned int size;
} ResourceBundleObject;

static int ResourceBundleContainer(const char *bundle) {
    ResourceIndexCache();
    for (unsigned int i = 0; i < resource_bundle_files.count; i++)
        if (strcmp(ResourceBundleName((int)i), bundle) == 0) return (int)i;
    return -1;
}

static UnityObject *ResourceBundleObjectTable(const char *path, int *count) {
    *count = -1;
    unsigned char header[UNITY_HEADER_SIZE];
    PlatformFileRange range = {.offset = 0, .size = UNITY_HEADER_SIZE, .out = header};
    if (!PlatformReadFileRanges(path, &range, 1)) return NULL;
    unsigned int metadata_end = UnityMetadataEnd(header);
    if (metadata_end > RESOURCE_METADATA_MAX) return NULL;
    unsigned char *metadata = MemAlloc(metadata_end);
    range = (PlatformFileRange){.offset = 0, .size = metadata_end, .out = metadata};
    UnityObject *objects = NULL;
    if (PlatformReadFileRanges(path, &range, 1)) *count = UnityReadObjectTable(metadata, metadata_end, &objects);
    MemFree(metadata);
    return objects;
}

static const UnityObject *ResourceTableObject(const UnityObject *table, int count, int path_id) {
    for (int i = 0; i < count; i++)
        if (table[i].path_id == path_id) return &table[i];
    return NULL;
}

bool ResourceReadBundleObjects(const char *bundle, ResourceBundleObject *objects, int count) {
    for (int i = 0; i < count; i++) objects[i].data = NULL, objects[i].size = 0;
    int container = ResourceBundleContainer(bundle);
    if (container < 0) {
        TraceLog(LOG_WARNING, "Resource: no cache bundle %s", bundle);
        return false;
    }
    const char *path = resource_bundle_files.paths[container];
    int table_count = 0;
    UnityObject *table = ResourceBundleObjectTable(path, &table_count);
    if (table_count < 0) {
        TraceLog(LOG_WARNING, "Resource: unreadable bundle %s", path);
        MemFree(table);
        return false;
    }
    PlatformFileRange *ranges = MemAlloc(sizeof(*ranges) * (size_t)(count > 0 ? count : 1));
    int *owners = MemAlloc(sizeof(*owners) * (size_t)(count > 0 ? count : 1));
    int range_count = 0;
    for (int i = 0; i < count; i++) {
        const UnityObject *found = ResourceTableObject(table, table_count, objects[i].path_id);
        if (!found) continue;
        objects[i].size = found->size;
        objects[i].data = MemAlloc(found->size > 0 ? found->size : 1);
        owners[range_count] = i;
        ranges[range_count++] =
            (PlatformFileRange){.offset = found->offset, .size = found->size, .out = objects[i].data};
    }
    bool all_read = PlatformReadFileRanges(path, ranges, range_count) && range_count == count;
    for (int i = 0; i < range_count; i++) {
        if (ranges[i].read) continue;
        ResourceBundleObject *object = &objects[owners[i]];
        MemFree(object->data);
        object->data = NULL;
        object->size = 0;
    }
    MemFree(owners);
    MemFree(ranges);
    MemFree(table);
    return all_read;
}

bool ResourceExists(const char *ref) {
    ResourceRef parsed = ResourceParse(ref);
    if (parsed.origin == RESOURCE_FILE) return FileExists(ref);
    return ResourceFind(&parsed, UNITY_CLASS_TEXTURE_2D) || ResourceFind(&parsed, UNITY_CLASS_AUDIO_CLIP) ||
           ResourceFind(&parsed, UNITY_CLASS_FONT);
}

static void *ResourceApkIndexWorker(void *argument) {
    (void)argument;
    ResourceIndexApk();
    return NULL;
}

static void ResourceIndexSources(const char *const *refs, int count) {
    bool needs_cache = false, needs_apk = false;
    for (int i = 0; i < count; i++) {
        ResourceOrigin origin = ResourceParse(refs[i]).origin;
        needs_cache |= origin == RESOURCE_CACHE;
        needs_apk |= origin == RESOURCE_APK;
    }
    pthread_t apk_thread;
    bool apk_threaded = needs_apk && ResourceThreadStart(&apk_thread, ResourceApkIndexWorker, NULL) == 0;
    if (needs_apk && !apk_threaded) ResourceIndexApk();
    if (needs_cache) ResourceIndexCache();
    if (apk_threaded) PlatformJoinThread(apk_thread);
}

static Image ResourceDecodeImage(const char *ref) {
    unsigned int object_size = 0;
    if (ResourceParse(ref).origin == RESOURCE_FILE) return LoadImage(ref);
    unsigned char *object = ResourceLoadObject(ref, UNITY_CLASS_TEXTURE_2D, &object_size);
    if (!object) return (Image){0};
    Image image = UnityDecodeTexture(object, object_size);
    MemFree(object);
    return image;
}

static ResourceImageRead ResourceImageReadFor(const char *ref, int index) {
    ResourceRef parsed = ResourceParse(ref);
    const ResourceEntry *entry = parsed.origin == RESOURCE_CACHE ? ResourceFind(&parsed, UNITY_CLASS_TEXTURE_2D) : NULL;
    if (!entry) return (ResourceImageRead){.ref = index, .container = RESOURCE_UNGROUPED};
    return (ResourceImageRead){
        .ref = index, .container = entry->container, .offset = entry->object.offset, .size = entry->object.size
    };
}

static int ResourceCompareImageReads(const void *a, const void *b) {
    const ResourceImageRead *left = a, *right = b;
    if (left->container != right->container) return left->container < right->container ? -1 : 1;
    if (left->offset != right->offset) return left->offset < right->offset ? -1 : 1;
    return left->ref - right->ref;
}

static int ResourceCompareReadGroups(const void *a, const void *b) {
    const ResourceReadGroup *left = a, *right = b;
    if (left->bytes != right->bytes) return left->bytes > right->bytes ? -1 : 1;
    return left->first - right->first;
}

static int ResourceGroupImageReads(ResourceImageRead *reads, int count, ResourceReadGroup *groups) {
    qsort(reads, (size_t)count, sizeof(*reads), ResourceCompareImageReads);
    int group_count = 0;
    for (int i = 0; i < count; i++) {
        ResourceReadGroup *open = group_count > 0 ? &groups[group_count - 1] : NULL;
        bool joins =
            open && reads[i].container != RESOURCE_UNGROUPED && reads[open->first].container == reads[i].container;
        if (!joins) groups[group_count++] = (ResourceReadGroup){.first = i};
        groups[group_count - 1].count++;
        groups[group_count - 1].bytes += reads[i].size;
    }
    qsort(groups, (size_t)group_count, sizeof(*groups), ResourceCompareReadGroups);
    return group_count;
}

typedef struct {
    const char *const *refs;
    Image *images;
    const ResourceImageRead *reads;
    const ResourceReadGroup *groups;
    int group_count;
    int next;
} ResourceImageJob;

static void ResourceDecodeImageGroup(const ResourceImageJob *job, const ResourceReadGroup *group) {
    const ResourceImageRead *reads = job->reads + group->first;
    if (reads[0].container == RESOURCE_UNGROUPED) {
        job->images[reads[0].ref] = ResourceDecodeImage(job->refs[reads[0].ref]);
        return;
    }
    PlatformFileRange *ranges = MemAlloc(sizeof(*ranges) * group->count);
    for (int i = 0; i < group->count; i++)
        ranges[i] = (PlatformFileRange){
            .offset = reads[i].offset, .size = reads[i].size, .out = MemAlloc(reads[i].size > 0 ? reads[i].size : 1)
        };
    PlatformReadFileRanges(resource_bundle_files.paths[reads[0].container], ranges, group->count);
    for (int i = 0; i < group->count; i++) {
        if (ranges[i].read)
            job->images[reads[i].ref] = UnityDecodeTexture(ranges[i].out, reads[i].size);
        else
            TraceLog(LOG_WARNING, "Resource: %s not found", job->refs[reads[i].ref]);
        MemFree(ranges[i].out);
    }
    MemFree(ranges);
}

static void *ResourceImageWorker(void *argument) {
    ResourceImageJob *job = argument;
    for (int i = __atomic_fetch_add(&job->next, 1, __ATOMIC_RELAXED); i < job->group_count;
         i = __atomic_fetch_add(&job->next, 1, __ATOMIC_RELAXED))
        ResourceDecodeImageGroup(job, &job->groups[i]);
    return NULL;
}

static void ResourceDecodeImages(const char *const *refs, int count, Image *images) {
    ResourceIndexSources(refs, count);
    ResourceImageRead *reads = MemAlloc(sizeof(*reads) * (count > 0 ? count : 1));
    ResourceReadGroup *groups = MemAlloc(sizeof(*groups) * (count > 0 ? count : 1));
    for (int i = 0; i < count; i++) reads[i] = ResourceImageReadFor(refs[i], i);
    ResourceImageJob job = {
        .refs = refs,
        .images = images,
        .reads = reads,
        .groups = groups,
        .group_count = ResourceGroupImageReads(reads, count, groups),
    };
    int worker_count = ResourceWorkerCount(job.group_count);
    pthread_t workers[RESOURCE_WORKERS_MAX];
    int started = 0;
    for (int i = 1; i < worker_count; i++)
        if (ResourceThreadStart(&workers[started], ResourceImageWorker, &job) == 0) started++;
    ResourceImageWorker(&job);
    for (int i = 0; i < started; i++) PlatformJoinThread(workers[i]);
    MemFree(groups);
    MemFree(reads);
}

static bool ResourceIsRecordable(const char *ref) {
    return ResourceParse(ref).origin != RESOURCE_FILE && strlen(ref) < RESOURCE_REF_MAX;
}

static void ResourceRecordImage(const char *ref) {
    if (!resource_recording || !ResourceIsRecordable(ref)) return;
    if (resource_recorded.count == resource_recorded.capacity) {
        resource_recorded.capacity = resource_recorded.capacity ? resource_recorded.capacity * 2 : 256;
        resource_recorded.refs =
            MemRealloc(resource_recorded.refs, sizeof(*resource_recorded.refs) * resource_recorded.capacity);
    }
    snprintf(resource_recorded.refs[resource_recorded.count++], RESOURCE_REF_MAX, "%s", ref);
}

static Image ResourceTakePrefetched(const char *ref) {
    for (int i = 0; i < resource_prefetched.count; i++) {
        ResourcePrefetchedImage *entry = &resource_prefetched.entries[i];
        if (!entry->image.data || strcmp(entry->ref, ref) != 0) continue;
        Image image = entry->image;
        entry->image = (Image){0};
        return image;
    }
    return (Image){0};
}

void ResourcePrefetchImages(const char *manifest_path) {
    char *text = LoadFileText(manifest_path);
    if (!text) return;
    int line_count = 1;
    for (const char *c = text; *c; c++) line_count += *c == '\n';
    const char **refs = MemAlloc(sizeof(*refs) * line_count);
    int count = 0;
    for (char *line = text; line && *line;) {
        char *end = strchr(line, '\n');
        if (end) *end = '\0';
        if (ResourceIsRecordable(line)) refs[count++] = line;
        line = end ? end + 1 : NULL;
    }
    Image *images = MemAlloc(sizeof(*images) * (count > 0 ? count : 1));
    ResourceDecodeImages(refs, count, images);
    resource_prefetched.entries = MemAlloc(sizeof(*resource_prefetched.entries) * (count > 0 ? count : 1));
    for (int i = 0; i < count; i++) {
        snprintf(resource_prefetched.entries[i].ref, RESOURCE_REF_MAX, "%s", refs[i]);
        resource_prefetched.entries[i].image = images[i];
    }
    resource_prefetched.count = count;
    MemFree(images);
    MemFree(refs);
    UnloadFileText(text);
}

void ResourceRecordImagesBegin(void) {
    resource_recording = true;
}

void ResourceRecordImagesEnd(const char *manifest_path) {
    resource_recording = false;
    for (int i = 0; i < resource_prefetched.count; i++) UnloadImage(resource_prefetched.entries[i].image);
    MemFree(resource_prefetched.entries);
    resource_prefetched = (ResourcePrefetch){0};
    FILE *file = fopen(manifest_path, "w");
    if (!file) return;
    for (int i = 0; i < resource_recorded.count; i++) fprintf(file, "%s\n", resource_recorded.refs[i]);
    fclose(file);
    MemFree(resource_recorded.refs);
    resource_recorded = (ResourceRecording){0};
}

Image ResourceLoadImage(const char *ref) {
    ResourceRecordImage(ref);
    Image image = ResourceTakePrefetched(ref);
    return image.data ? image : ResourceDecodeImage(ref);
}

void ResourceLoadImages(const char *const *refs, int count, Image *images) {
    const char **missing_refs = MemAlloc(sizeof(*missing_refs) * (count > 0 ? count : 1));
    int *missing_slots = MemAlloc(sizeof(*missing_slots) * (count > 0 ? count : 1));
    int missing = 0;
    for (int i = 0; i < count; i++) {
        ResourceRecordImage(refs[i]);
        images[i] = ResourceTakePrefetched(refs[i]);
        if (images[i].data) continue;
        missing_refs[missing] = refs[i];
        missing_slots[missing++] = i;
    }
    Image *decoded = MemAlloc(sizeof(*decoded) * (missing > 0 ? missing : 1));
    ResourceDecodeImages(missing_refs, missing, decoded);
    for (int i = 0; i < missing; i++) images[missing_slots[i]] = decoded[i];
    MemFree(decoded);
    MemFree(missing_slots);
    MemFree(missing_refs);
}

void ResourceFileBatchAdd(ResourceFileBatch *batch, const char *path) {
    if (!path || !path[0] || strlen(path) >= RESOURCE_FILE_PATH_MAX) return;
    for (int i = 0; i < batch->count; i++)
        if (strcmp(batch->paths[i], path) == 0) return;
    if (batch->count == RESOURCE_FILE_BATCH_MAX) return;
    snprintf(batch->paths[batch->count++], RESOURCE_FILE_PATH_MAX, "%s", path);
}

static void *ResourceFileFetchWorker(void *argument) {
    ResourceFileFetch *fetch = argument;
    for (int i = __atomic_fetch_add(&fetch->next, 1, __ATOMIC_RELAXED); i < fetch->batch->count;
         i = __atomic_fetch_add(&fetch->next, 1, __ATOMIC_RELAXED)) {
        FILE *file = fopen(fetch->batch->paths[i], "rb");
        if (file) fclose(file);
    }
    return NULL;
}

void ResourceFileBatchFetch(const ResourceFileBatch *batch) {
    ResourceFileFetch fetch = {.batch = batch};
    int worker_count = ResourceWorkerCount(batch->count);
    pthread_t workers[RESOURCE_WORKERS_MAX];
    int started = 0;
    for (int i = 1; i < worker_count; i++)
        if (ResourceThreadStart(&workers[started], ResourceFileFetchWorker, &fetch) == 0) started++;
    ResourceFileFetchWorker(&fetch);
    for (int i = 0; i < started; i++) PlatformJoinThread(workers[i]);
}

Texture2D ResourceLoadTexture(const char *ref) {
    if (ResourceParse(ref).origin == RESOURCE_FILE) return LoadTexture(ref);
    Image image = ResourceLoadImage(ref);
    if (!image.data) return (Texture2D){0};
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    return texture;
}

static Wave ResourceLoadWave(const char *ref) {
    unsigned int object_size = 0;
    if (ResourceParse(ref).origin == RESOURCE_FILE) return LoadWave(ref);
    unsigned char *object = ResourceLoadObject(ref, UNITY_CLASS_AUDIO_CLIP, &object_size);
    if (!object) return (Wave){0};
    int size = 0;
    const char *file_type = NULL;
    const unsigned char *data = UnityAudioClipData(object, object_size, &size, &file_type);
    Wave wave = data ? LoadWaveFromMemory(file_type, data, size) : (Wave){0};
    MemFree(object);
    return wave;
}

Sound ResourceLoadSound(const char *ref) {
    Wave wave = ResourceLoadWave(ref);
    if (!IsWaveValid(wave)) return (Sound){0};
    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return sound;
}

Music ResourceLoadMusic(const char *ref) {
    unsigned int object_size = 0;
    if (ResourceParse(ref).origin == RESOURCE_FILE) return LoadMusicStream(ref);
    unsigned char *object = ResourceLoadObject(ref, UNITY_CLASS_AUDIO_CLIP, &object_size);
    if (!object) return (Music){0};
    int size = 0;
    const char *file_type = NULL;
    const unsigned char *data = UnityAudioClipData(object, object_size, &size, &file_type);
    int slot = 0;
    while (slot < RESOURCE_MUSIC_MAX && resource_music[slot].stream) slot++;
    if (!data || slot == RESOURCE_MUSIC_MAX) {
        if (slot == RESOURCE_MUSIC_MAX) TraceLog(LOG_WARNING, "Resource: too many music streams for %s", ref);
        MemFree(object);
        return (Music){0};
    }
    unsigned char *stream_data = MemAlloc(size);
    memcpy(stream_data, data, size);
    MemFree(object);
    Music music = LoadMusicStreamFromMemory(file_type, stream_data, size);
    if (!music.ctxData) {
        MemFree(stream_data);
        return music;
    }
    resource_music[slot] = (ResourceMusicData){music.ctxData, stream_data};
    return music;
}

void ResourceUnloadMusic(Music music) {
    void *stream = music.ctxData;
    UnloadMusicStream(music);
    for (int i = 0; stream && i < RESOURCE_MUSIC_MAX; i++) {
        if (resource_music[i].stream != stream) continue;
        MemFree(resource_music[i].data);
        resource_music[i] = (ResourceMusicData){0};
    }
}

unsigned char *ResourceLoadFontData(const char *ref, int *data_size) {
    *data_size = 0;
    if (ResourceParse(ref).origin == RESOURCE_FILE) return LoadFileData(ref, data_size);
    unsigned int object_size = 0;
    unsigned char *object = ResourceLoadObject(ref, UNITY_CLASS_FONT, &object_size);
    if (!object) return NULL;
    int size = 0;
    const unsigned char *data = UnityFontData(object, object_size, &size);
    unsigned char *copy = data && size > 0 ? MemAlloc((unsigned int)size) : NULL;
    if (copy) {
        memcpy(copy, data, (size_t)size);
        *data_size = size;
    }
    MemFree(object);
    return copy;
}

Font ResourceLoadFont(const char *ref, int size, int *codepoints, int codepoint_count) {
    unsigned int object_size = 0;
    if (ResourceParse(ref).origin == RESOURCE_FILE) return LoadFontEx(ref, size, codepoints, codepoint_count);
    unsigned char *object = ResourceLoadObject(ref, UNITY_CLASS_FONT, &object_size);
    if (!object) return (Font){0};
    int data_size = 0;
    const unsigned char *data = UnityFontData(object, object_size, &data_size);
    Font font = data ? LoadFontFromMemory(".ttf", data, data_size, size, codepoints, codepoint_count) : (Font){0};
    MemFree(object);
    return font;
}

void ResourceShutdown(void) {
    for (unsigned int i = 0; i < resource_bundle_files.count; i++) MemFree(resource_bundle_files.paths[i]);
    MemFree(resource_bundle_files.paths);
    resource_bundle_files = (FilePathList){0};
    ApkClose(&resource_apk_archive);
    MemFree(resource_cache.entries);
    MemFree(resource_apk.entries);
    resource_cache = (ResourceCatalog){0};
    resource_apk = (ResourceCatalog){0};
}
