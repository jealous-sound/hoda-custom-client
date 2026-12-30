#define main hod_game_main
#include "../source/main.c"
#undef main

#include <assert.h>
#include <unistd.h>

#define TEST_GAP 16
#define TEST_FILE_BYTES 64
#define TEST_TEMPORARY_TEMPLATE "hod_resource_read_XXXXXX"
#define TEST_MEGABYTE (1024u * 1024)
#define TEST_BUNDLE_READS 6
#define TEST_PATH_CAP 1024
#define TEST_GLB_VERSION 2
#define TEST_MODEL_SUFFIX ".glb"
#define TEST_MODEL_JSON                                                                                                \
    "{\"images\":[{\"uri\":\"body.png\"},{\"uri\":\"data:image/png;base64,AAAA\"},{\"bufferView\":0},"                 \
    "{\"uri\":\"body.png\"},{\"uri\":\"shared_cloth.png\"}]}"

static char test_path[TEST_PATH_CAP];

static void TestRangesWithinTheGapShareOneSpan(void) {
    PlatformFileRange ranges[] = {
        {.offset = 40, .size = 8},
        {.offset = 0, .size = 10},
        {.offset = 20, .size = 4},
        {.offset = 100, .size = 1},
    };
    PlatformByteSpan spans[4];
    assert(PlatformCoalesceRanges(ranges, 4, TEST_GAP, spans) == 2);
    assert(spans[0].start == 0 && spans[0].end == 48);
    assert(spans[1].start == 100 && spans[1].end == 101);
}

static void TestOverlappingAndRepeatedRangesMerge(void) {
    PlatformFileRange ranges[] = {{.offset = 0, .size = 10}, {.offset = 5, .size = 10}, {.offset = 0, .size = 10}};
    PlatformByteSpan spans[3];
    assert(PlatformCoalesceRanges(ranges, 3, 0, spans) == 1);
    assert(spans[0].start == 0 && spans[0].end == 15);
}

static void TestOnlyTouchingRangesMergeWithoutAGap(void) {
    PlatformFileRange ranges[] = {{.offset = 10, .size = 5}, {.offset = 0, .size = 10}, {.offset = 16, .size = 1}};
    PlatformByteSpan spans[3];
    assert(PlatformCoalesceRanges(ranges, 3, 0, spans) == 2);
    assert(spans[0].start == 0 && spans[0].end == 15);
    assert(spans[1].start == 16 && spans[1].end == 17);
}

static void TestLocalReadsMarkEachRange(void) {
    unsigned char head[2], middle[4], past_end[8];
    PlatformFileRange ranges[] = {
        {.offset = 8, .size = sizeof(middle), .out = middle},
        {.offset = TEST_FILE_BYTES - 4, .size = sizeof(past_end), .out = past_end},
        {.offset = 0, .size = sizeof(head), .out = head},
    };
    assert(!PlatformReadFileRanges(test_path, ranges, 3));
    assert(ranges[0].read && middle[0] == 8 && middle[3] == 11);
    assert(!ranges[1].read);
    assert(ranges[2].read && head[0] == 0 && head[1] == 1);
}

static void TestAMissingFileReadsNothing(void) {
    unsigned char byte;
    PlatformFileRange range = {.offset = 0, .size = 1, .out = &byte, .read = true};
    assert(!PlatformReadFileRanges("no/such/bundle", &range, 1));
    assert(!range.read);
}

static void TestImageReadsGroupByBundleInOffsetOrder(void) {
    ResourceImageRead reads[] = {
        {.ref = 0, .container = 2, .offset = 500, .size = 10},
        {.ref = 1, .container = RESOURCE_UNGROUPED},
        {.ref = 2, .container = 2, .offset = 100, .size = 10},
        {.ref = 3, .container = 0, .offset = 0, .size = 5},
        {.ref = 4, .container = RESOURCE_UNGROUPED},
    };
    ResourceReadGroup groups[5];
    assert(ResourceGroupImageReads(reads, 5, groups) == 4);
    assert(groups[0].count == 2 && groups[0].bytes == 20);
    assert(reads[groups[0].first].ref == 2 && reads[groups[0].first + 1].ref == 0);
    assert(groups[1].count == 1 && reads[groups[1].first].ref == 3);
    for (int i = 2; i < 4; i++) {
        assert(groups[i].count == 1 && groups[i].bytes == 0);
        assert(reads[groups[i].first].container == RESOURCE_UNGROUPED);
    }
}

static void TestTheBundleNeedingMostBytesIsReadFirst(void) {
    ResourceImageRead reads[TEST_BUNDLE_READS];
    for (int i = 0; i < TEST_BUNDLE_READS; i++)
        reads[i] = (ResourceImageRead){
            .ref = i,
            .container = i % 2,
            .offset = (unsigned int)(TEST_BUNDLE_READS - i) * TEST_MEGABYTE,
            .size = TEST_MEGABYTE * (unsigned int)(1 + i % 2),
        };
    ResourceReadGroup groups[TEST_BUNDLE_READS];
    assert(ResourceGroupImageReads(reads, TEST_BUNDLE_READS, groups) == 2);
    assert(reads[groups[0].first].container == 1 && groups[0].count == TEST_BUNDLE_READS / 2);
    assert(groups[0].bytes > groups[1].bytes);
    for (int i = 1; i < groups[0].count; i++)
        assert(reads[groups[0].first + i].offset > reads[groups[0].first + i - 1].offset);
}

static void TestAFileBatchKeepsEachPathOnce(void) {
    ResourceFileBatch batch = {0};
    ResourceFileBatchAdd(&batch, "data/first.json");
    ResourceFileBatchAdd(&batch, "data/second.json");
    ResourceFileBatchAdd(&batch, "data/first.json");
    ResourceFileBatchAdd(&batch, "");
    ResourceFileBatchAdd(&batch, NULL);
    assert(batch.count == 2);
    assert(strcmp(batch.paths[0], "data/first.json") == 0);
    assert(strcmp(batch.paths[1], "data/second.json") == 0);
}

static void TestAFileBatchStopsAtItsLimit(void) {
    ResourceFileBatch batch = {0};
    for (int i = 0; i <= RESOURCE_FILE_BATCH_MAX; i++) ResourceFileBatchAdd(&batch, TextFormat("data/%d.json", i));
    assert(batch.count == RESOURCE_FILE_BATCH_MAX);
}

static void TestAFileBatchSkipsAPathTooLongToHold(void) {
    char long_path[RESOURCE_FILE_PATH_MAX + 1];
    memset(long_path, 'a', RESOURCE_FILE_PATH_MAX);
    long_path[RESOURCE_FILE_PATH_MAX] = '\0';
    ResourceFileBatch batch = {0};
    ResourceFileBatchAdd(&batch, long_path);
    assert(batch.count == 0);
}

static void TestFetchingABatchPassesOverMissingFiles(void) {
    ResourceFileBatch batch = {0};
    ResourceFileBatchAdd(&batch, test_path);
    for (int i = 1; i < RESOURCE_FILE_BATCH_MAX; i++)
        ResourceFileBatchAdd(&batch, TextFormat("%s.missing%d", test_path, i));
    ResourceFileBatchFetch(&batch);
    assert(FileExists(test_path));
    assert(!FileExists(batch.paths[1]));
}

static void TestWriteWord(FILE *file, uint32_t word) {
    unsigned char bytes[] = {
        (unsigned char)word, (unsigned char)(word >> 8), (unsigned char)(word >> 16), (unsigned char)(word >> 24)
    };
    assert(fwrite(bytes, 1, sizeof(bytes), file) == sizeof(bytes));
}

static void TestWriteModel(const char *path, const char *json) {
    uint32_t json_bytes = (uint32_t)strlen(json);
    FILE *file = fopen(path, "wb");
    assert(file);
    TestWriteWord(file, GLB_MAGIC);
    TestWriteWord(file, TEST_GLB_VERSION);
    TestWriteWord(file, GLB_HEADER_SIZE + GLB_CHUNK_HEADER_SIZE + json_bytes);
    TestWriteWord(file, json_bytes);
    TestWriteWord(file, GLB_JSON_CHUNK);
    assert(fwrite(json, 1, json_bytes, file) == json_bytes);
    fclose(file);
}

static void TestAModelListsEachExternalImageBesideItOnce(void) {
    char model_path[TEST_PATH_CAP];
    snprintf(model_path, sizeof(model_path), "%s%s", test_path, TEST_MODEL_SUFFIX);
    TestWriteModel(model_path, TEST_MODEL_JSON);
    ResourceFileBatch batch = {0};
    GlbAddImageFiles(&batch, model_path);
    remove(model_path);
    assert(batch.count == 2);
    assert(strcmp(batch.paths[0], TextFormat("%s/body.png", GetDirectoryPath(model_path))) == 0);
    assert(strcmp(batch.paths[1], TextFormat("%s/shared_cloth.png", GetDirectoryPath(model_path))) == 0);
}

static void TestAMissingModelListsNoImages(void) {
    ResourceFileBatch batch = {0};
    GlbAddImageFiles(&batch, TextFormat("%s.missing%s", test_path, TEST_MODEL_SUFFIX));
    assert(batch.count == 0);
}

static void TestTheCacheCountsAsInstalledFromItsFirstBundle(void) {
    char start[TEST_PATH_CAP], install[TEST_PATH_CAP];
    assert(getcwd(start, sizeof(start)));
    snprintf(install, sizeof(install), "%s.install", test_path);
    const char *bundle_dir = ORIGINAL_BUNDLE_DIR "/first_bundle";
    const char *bundle = ORIGINAL_BUNDLE_DIR "/first_bundle/" BUNDLE_FILE_PREFIX "first";
    assert(MakeDirectory(install) == 0 && ChangeDirectory(install));
    assert(!ResourceCacheInstalled());
    assert(MakeDirectory(bundle_dir) == 0);
    assert(!ResourceCacheInstalled());
    assert(SaveFileText(bundle, "bundle"));
    assert(ResourceCacheInstalled());
    assert(ChangeDirectory(start));
}

int main(void) {
    SetTraceLogLevel(LOG_ERROR);
    const char *temporary = getenv("TMPDIR");
    snprintf(
        test_path, sizeof(test_path), "%s/%s", temporary && temporary[0] ? temporary : "/tmp", TEST_TEMPORARY_TEMPLATE
    );
    int descriptor = mkstemp(test_path);
    assert(descriptor >= 0);
    unsigned char bytes[TEST_FILE_BYTES];
    for (int i = 0; i < TEST_FILE_BYTES; i++) bytes[i] = (unsigned char)i;
    assert(write(descriptor, bytes, sizeof(bytes)) == (ssize_t)sizeof(bytes));
    close(descriptor);

    TestRangesWithinTheGapShareOneSpan();
    TestOverlappingAndRepeatedRangesMerge();
    TestOnlyTouchingRangesMergeWithoutAGap();
    TestLocalReadsMarkEachRange();
    TestAMissingFileReadsNothing();
    TestImageReadsGroupByBundleInOffsetOrder();
    TestTheBundleNeedingMostBytesIsReadFirst();
    TestAFileBatchKeepsEachPathOnce();
    TestAFileBatchStopsAtItsLimit();
    TestAFileBatchSkipsAPathTooLongToHold();
    TestFetchingABatchPassesOverMissingFiles();
    TestAModelListsEachExternalImageBesideItOnce();
    TestAMissingModelListsNoImages();
    TestTheCacheCountsAsInstalledFromItsFirstBundle();

    remove(test_path);
    printf("resource read tests passed\n");
    return 0;
}
