#define PLATFORM_ANDROID_EXCHANGE_CLASS "com/hodareborn/client/HttpExchange"
#define PLATFORM_ANDROID_OPEN_SIGNATURE                                                                                \
    "(Ljava/lang/String;Ljava/lang/String;[Ljava/lang/String;[BI)L" PLATFORM_ANDROID_EXCHANGE_CLASS ";"
#define PLATFORM_ANDROID_READ_END (-1)
#define PLATFORM_ANDROID_LOCAL_REFERENCES 32
#define PLATFORM_ANDROID_HEADER_CAP 512
#define PLATFORM_ANDROID_GLYPH_FIELDS 6
#define PLATFORM_ANDROID_DOWNLOAD_TIMEOUT_SECONDS 30
#define PLATFORM_ANDROID_MILLISECONDS_PER_SECOND 1000
#define PLATFORM_HTTP_OK 200
#define PLATFORM_HTTP_PARTIAL_CONTENT 206
#define PLATFORM_HTTP_USER_AGENT_HEADER "User-Agent: " PLATFORM_DOWNLOAD_USER_AGENT

struct android_app *GetAndroidApp(void);

typedef struct {
    pthread_key_t attached_thread;
    jclass exchange;
    jmethodID open;
    jmethodID status;
    jmethodID header;
    jmethodID read;
    jmethodID close;
    jfieldID buffer;
    jclass painter;
    jmethodID paint;
    jmethodID language;
    jmethodID send_to_back;
    jmethodID show_text_bar;
    jmethodID hide_text_bar;
    bool ready;
} PlatformAndroidBridge;

typedef struct {
    pthread_mutex_t lock;
    char text[PLATFORM_TEXT_BAR_CAP];
    int revision;
    PlatformTextBarEnd end;
} PlatformAndroidTyping;

typedef struct {
    JNIEnv *env;
    jobject exchange;
    int status;
} PlatformAndroidExchange;

static PlatformAndroidBridge platform_android;
static pthread_once_t platform_android_once = PTHREAD_ONCE_INIT;
static PlatformAndroidTyping platform_android_typing = {.lock = PTHREAD_MUTEX_INITIALIZER};

bool PlatformPrepareGameFiles(void) {
    return true;
}

void PlatformJoinThread(pthread_t thread) {
    pthread_join(thread, NULL);
}

static jobject PlatformAndroidActivity(void) {
    return GetAndroidApp()->activity->clazz;
}

static void PlatformAndroidDetachThread(void *vm) {
    (*(JavaVM *)vm)->DetachCurrentThread(vm);
}

static JNIEnv *PlatformAndroidThreadEnv(void) {
    JavaVM *vm = GetAndroidApp()->activity->vm;
    JNIEnv *env = NULL;
    if ((*vm)->GetEnv(vm, (void **)&env, JNI_VERSION_1_6) == JNI_OK) return env;
    if ((*vm)->AttachCurrentThread(vm, &env, NULL) != JNI_OK) return NULL;
    pthread_setspecific(platform_android.attached_thread, vm);
    return env;
}

static bool PlatformAndroidFailed(JNIEnv *env) {
    if (!(*env)->ExceptionCheck(env)) return false;
    (*env)->ExceptionDescribe(env);
    (*env)->ExceptionClear(env);
    return true;
}

static jclass PlatformAndroidAppClass(JNIEnv *env, const char *name) {
    jclass activity = (*env)->GetObjectClass(env, PlatformAndroidActivity());
    jclass loader_class = (*env)->FindClass(env, "java/lang/ClassLoader");
    jmethodID get_loader = (*env)->GetMethodID(env, activity, "getClassLoader", "()Ljava/lang/ClassLoader;");
    jmethodID load = (*env)->GetMethodID(env, loader_class, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
    jobject loader = (*env)->CallObjectMethod(env, PlatformAndroidActivity(), get_loader);
    return (*env)->CallObjectMethod(env, loader, load, (*env)->NewStringUTF(env, name));
}

static void PlatformAndroidFindActivityMethods(JNIEnv *env) {
    jclass activity = (*env)->GetObjectClass(env, PlatformAndroidActivity());
    platform_android.language = (*env)->GetMethodID(env, activity, "preferredLanguage", "()Ljava/lang/String;");
    platform_android.send_to_back = (*env)->GetMethodID(env, activity, "sendToBack", "()V");
    platform_android.show_text_bar = (*env)->GetMethodID(env, activity, "showTextBar", "([B[BIZZZ)V");
    platform_android.hide_text_bar = (*env)->GetMethodID(env, activity, "hideTextBar", "()V");
}

static void PlatformAndroidFindExchangeMethods(JNIEnv *env) {
    jclass exchange = PlatformAndroidAppClass(env, "com.hodareborn.client.HttpExchange");
    platform_android.exchange = (*env)->NewGlobalRef(env, exchange);
    platform_android.open = (*env)->GetStaticMethodID(env, exchange, "open", PLATFORM_ANDROID_OPEN_SIGNATURE);
    platform_android.status = (*env)->GetMethodID(env, exchange, "status", "()I");
    platform_android.header = (*env)->GetMethodID(env, exchange, "header", "(Ljava/lang/String;)Ljava/lang/String;");
    platform_android.read = (*env)->GetMethodID(env, exchange, "read", "()I");
    platform_android.close = (*env)->GetMethodID(env, exchange, "close", "()V");
    platform_android.buffer = (*env)->GetFieldID(env, exchange, "buffer", "[B");
}

static void PlatformAndroidFindPainterMethods(JNIEnv *env) {
    jclass painter = PlatformAndroidAppClass(env, "com.hodareborn.client.GlyphPainter");
    platform_android.painter = (*env)->NewGlobalRef(env, painter);
    platform_android.paint = (*env)->GetStaticMethodID(env, painter, "paint", "([IILjava/lang/String;[I)[B");
}

static void PlatformAndroidLoad(void) {
    pthread_key_create(&platform_android.attached_thread, PlatformAndroidDetachThread);
    JNIEnv *env = PlatformAndroidThreadEnv();
    if (!env || (*env)->PushLocalFrame(env, PLATFORM_ANDROID_LOCAL_REFERENCES) != JNI_OK) return;
    PlatformAndroidFindActivityMethods(env);
    PlatformAndroidFindExchangeMethods(env);
    PlatformAndroidFindPainterMethods(env);
    platform_android.ready = !PlatformAndroidFailed(env);
    (*env)->PopLocalFrame(env, NULL);
}

static JNIEnv *PlatformAndroidBegin(void) {
    pthread_once(&platform_android_once, PlatformAndroidLoad);
    if (!platform_android.ready) return NULL;
    JNIEnv *env = PlatformAndroidThreadEnv();
    return env && (*env)->PushLocalFrame(env, PLATFORM_ANDROID_LOCAL_REFERENCES) == JNI_OK ? env : NULL;
}

static void PlatformAndroidEnd(JNIEnv *env) {
    PlatformAndroidFailed(env);
    (*env)->PopLocalFrame(env, NULL);
}

static jbyteArray PlatformAndroidBytes(JNIEnv *env, const char *text) {
    jsize length = (jsize)strlen(text);
    jbyteArray bytes = (*env)->NewByteArray(env, length);
    if (bytes) (*env)->SetByteArrayRegion(env, bytes, 0, length, (const jbyte *)text);
    return bytes;
}

static bool PlatformAndroidCopyString(JNIEnv *env, jstring value, char *out, size_t capacity) {
    const char *text = value ? (*env)->GetStringUTFChars(env, value, NULL) : NULL;
    if (!text) return false;
    int length = snprintf(out, capacity, "%s", text);
    (*env)->ReleaseStringUTFChars(env, value, text);
    return length > 0 && (size_t)length < capacity;
}

static jobjectArray PlatformAndroidHeaders(JNIEnv *env, const char *const *headers, int count, const char *extra) {
    jclass string = (*env)->FindClass(env, "java/lang/String");
    int total = count + 1 + (extra != NULL);
    jobjectArray list = (*env)->NewObjectArray(env, total, string, NULL);
    for (int i = 0; list && i < total; i++) {
        const char *text = i < count ? headers[i] : i == count ? PLATFORM_HTTP_USER_AGENT_HEADER : extra;
        jstring line = (*env)->NewStringUTF(env, text);
        (*env)->SetObjectArrayElement(env, list, i, line);
        (*env)->DeleteLocalRef(env, line);
    }
    return list;
}

static bool PlatformAndroidOpen(
    PlatformAndroidExchange *call,
    const char *method,
    const char *url,
    jobjectArray headers,
    const char *body,
    int timeout_seconds
) {
    JNIEnv *env = call->env;
    call->exchange = (*env)->CallStaticObjectMethod(
        env,
        platform_android.exchange,
        platform_android.open,
        (*env)->NewStringUTF(env, method),
        (*env)->NewStringUTF(env, url),
        headers,
        body ? PlatformAndroidBytes(env, body) : NULL,
        (jint)(timeout_seconds * PLATFORM_ANDROID_MILLISECONDS_PER_SECOND)
    );
    if (PlatformAndroidFailed(env) || !call->exchange) return false;
    call->status = (*env)->CallIntMethod(env, call->exchange, platform_android.status);
    return true;
}

static int PlatformAndroidRead(const PlatformAndroidExchange *call) {
    return (*call->env)->CallIntMethod(call->env, call->exchange, platform_android.read);
}

static jbyteArray PlatformAndroidReadBuffer(const PlatformAndroidExchange *call) {
    return (*call->env)->GetObjectField(call->env, call->exchange, platform_android.buffer);
}

static void PlatformAndroidClose(const PlatformAndroidExchange *call) {
    if (call->exchange) (*call->env)->CallVoidMethod(call->env, call->exchange, platform_android.close);
}

static long long PlatformFileBytes(const char *path) {
    struct stat info;
    return stat(path, &info) == 0 ? (long long)info.st_size : 0;
}

static PlatformDownloadResult PlatformAndroidWriteChunk(JNIEnv *env, jbyteArray buffer, int length, FILE *file) {
    jbyte *bytes = (*env)->GetByteArrayElements(env, buffer, NULL);
    if (!bytes) return PLATFORM_DOWNLOAD_FILE_ERROR;
    bool written = fwrite(bytes, 1, (size_t)length, file) == (size_t)length;
    bool disk_full = !written && PlatformDiskFull();
    (*env)->ReleaseByteArrayElements(env, buffer, bytes, JNI_ABORT);
    if (written) return PLATFORM_DOWNLOAD_OK;
    return disk_full ? PLATFORM_DOWNLOAD_DISK_FULL : PLATFORM_DOWNLOAD_FILE_ERROR;
}

static PlatformDownloadResult PlatformReceiveBody(
    const PlatformAndroidExchange *call, FILE *file, long long written, PlatformDownloadProgress progress, void *context
) {
    jbyteArray buffer = PlatformAndroidReadBuffer(call);
    for (;;) {
        int length = PlatformAndroidRead(call);
        if (length == PLATFORM_ANDROID_READ_END) return PLATFORM_DOWNLOAD_OK;
        if (length < 0) return PLATFORM_DOWNLOAD_NETWORK_ERROR;
        PlatformDownloadResult stored = PlatformAndroidWriteChunk(call->env, buffer, length, file);
        if (stored != PLATFORM_DOWNLOAD_OK) return stored;
        written += length;
        if (progress && !progress(context, written)) return PLATFORM_DOWNLOAD_CANCELLED;
    }
}

static PlatformDownloadResult PlatformStoreBody(
    const PlatformAndroidExchange *call,
    const char *path,
    long long offset,
    PlatformDownloadProgress progress,
    void *context
) {
    FILE *file = fopen(path, offset > 0 ? "ab" : "wb");
    if (!file) return PLATFORM_DOWNLOAD_FILE_ERROR;
    PlatformDownloadResult result = PlatformReceiveBody(call, file, offset, progress, context);
    if (fclose(file) == 0 || result != PLATFORM_DOWNLOAD_OK) return result;
    return PlatformDiskFull() ? PLATFORM_DOWNLOAD_DISK_FULL : PLATFORM_DOWNLOAD_FILE_ERROR;
}

static PlatformDownloadResult PlatformTransfer(
    JNIEnv *env,
    const char *url,
    const char *path,
    long long offset,
    PlatformDownloadProgress progress,
    void *context,
    bool *resume_rejected
) {
    char range[PLATFORM_ANDROID_HEADER_CAP];
    snprintf(range, sizeof(range), "Range: bytes=%lld-", offset);
    PlatformAndroidExchange call = {.env = env};
    jobjectArray headers = PlatformAndroidHeaders(env, NULL, 0, offset > 0 ? range : NULL);
    if (!PlatformAndroidOpen(&call, PLATFORM_HTTP_GET, url, headers, NULL, PLATFORM_ANDROID_DOWNLOAD_TIMEOUT_SECONDS))
        return PLATFORM_DOWNLOAD_NETWORK_ERROR;
    bool resumed = offset > 0 && call.status == PLATFORM_HTTP_PARTIAL_CONTENT;
    PlatformDownloadResult result = PLATFORM_DOWNLOAD_SERVER_ERROR;
    if (offset > 0 && call.status == PLATFORM_HTTP_RANGE_NOT_SATISFIABLE)
        *resume_rejected = true;
    else if (call.status == PLATFORM_HTTP_OK || resumed)
        result = PlatformStoreBody(&call, path, resumed ? offset : 0, progress, context);
    PlatformAndroidClose(&call);
    return result;
}

PlatformDownloadResult
PlatformDownload(const char *url, const char *path, bool resume, PlatformDownloadProgress progress, void *context) {
    JNIEnv *env = PlatformAndroidBegin();
    if (!env) return PLATFORM_DOWNLOAD_UNAVAILABLE;
    bool resume_rejected = false;
    long long offset = resume ? PlatformFileBytes(path) : 0;
    PlatformDownloadResult result = PlatformTransfer(env, url, path, offset, progress, context, &resume_rejected);
    if (resume_rejected) result = PlatformTransfer(env, url, path, 0, progress, context, &resume_rejected);
    PlatformAndroidEnd(env);
    return result;
}

static char *PlatformAndroidReadText(const PlatformAndroidExchange *call) {
    jbyteArray buffer = PlatformAndroidReadBuffer(call);
    size_t length = 0, capacity = PLATFORM_HTTP_BODY_INITIAL_BYTES;
    char *body = malloc(capacity + 1);
    while (body) {
        int read = PlatformAndroidRead(call);
        if (read == PLATFORM_ANDROID_READ_END) {
            body[length] = '\0';
            return body;
        }
        if (read < 0) break;
        if (length + (size_t)read > capacity) {
            while (length + (size_t)read > capacity) capacity *= 2;
            char *grown = realloc(body, capacity + 1);
            if (!grown) break;
            body = grown;
        }
        (*call->env)->GetByteArrayRegion(call->env, buffer, 0, read, (jbyte *)(body + length));
        length += (size_t)read;
    }
    free(body);
    return NULL;
}

static void PlatformAndroidReplyHeader(const PlatformAndroidExchange *call, const char *name, char *out, size_t size) {
    JNIEnv *env = call->env;
    out[0] = '\0';
    if (!name) return;
    jstring value =
        (*env)->CallObjectMethod(env, call->exchange, platform_android.header, (*env)->NewStringUTF(env, name));
    if (!PlatformAndroidCopyString(env, value, out, size)) out[0] = '\0';
}

bool PlatformHttpSend(const PlatformHttpRequest *request, PlatformHttpResponse *response) {
    *response = (PlatformHttpResponse){0};
    JNIEnv *env = PlatformAndroidBegin();
    if (!env) return false;
    bool sends_body = request->body || strcmp(request->method, PLATFORM_HTTP_GET) != 0;
    const char *body = request->body ? request->body : "";
    PlatformAndroidExchange call = {.env = env};
    jobjectArray headers = PlatformAndroidHeaders(env, request->headers, request->header_count, NULL);
    if (PlatformAndroidOpen(
            &call, request->method, request->url, headers, sends_body ? body : NULL, request->timeout_seconds
        )) {
        PlatformAndroidReplyHeader(
            &call, request->reply_header, response->reply_header_value, sizeof(response->reply_header_value)
        );
        response->body = PlatformAndroidReadText(&call);
        response->status = call.status;
        PlatformAndroidClose(&call);
    }
    PlatformAndroidEnd(env);
    return response->body != NULL;
}

bool PlatformUserDataDirectory(const char *app_name, char *out, size_t capacity) {
    (void)app_name;
    int length = snprintf(out, capacity, "%s", GetAndroidApp()->activity->internalDataPath);
    return length > 0 && (size_t)length < capacity;
}

bool PlatformPreferredLanguage(char *out, size_t capacity) {
    JNIEnv *env = PlatformAndroidBegin();
    if (!env) return false;
    jstring language = (*env)->CallObjectMethod(env, PlatformAndroidActivity(), platform_android.language);
    bool found = PlatformAndroidCopyString(env, language, out, capacity);
    PlatformAndroidEnd(env);
    return found;
}

int PlatformFallbackFonts(char paths[][PLATFORM_FONT_PATH_CAP], int capacity) {
    (void)paths;
    (void)capacity;
    return 0;
}

_Static_assert(
    sizeof(PlatformGlyph) == PLATFORM_ANDROID_GLYPH_FIELDS * sizeof(jint), "GlyphPainter writes six ints a glyph"
);

static unsigned char *PlatformAndroidPaintGlyphs(
    JNIEnv *env, const int *codepoints, int count, int em_pixels, const char *language, PlatformGlyph *glyphs
) {
    jintArray wanted = (*env)->NewIntArray(env, count);
    jintArray fields = (*env)->NewIntArray(env, count * PLATFORM_ANDROID_GLYPH_FIELDS);
    if (!wanted || !fields) return NULL;
    (*env)->SetIntArrayRegion(env, wanted, 0, count, codepoints);
    jstring locale = (*env)->NewStringUTF(env, language);
    jbyteArray painted = (*env)->CallStaticObjectMethod(
        env, platform_android.painter, platform_android.paint, wanted, (jint)em_pixels, locale, fields
    );
    if (PlatformAndroidFailed(env) || !painted) return NULL;
    jsize bytes = (*env)->GetArrayLength(env, painted);
    unsigned char *coverage = malloc((size_t)bytes);
    if (!coverage) return NULL;
    (*env)->GetByteArrayRegion(env, painted, 0, bytes, (jbyte *)coverage);
    (*env)->GetIntArrayRegion(env, fields, 0, count * PLATFORM_ANDROID_GLYPH_FIELDS, (jint *)glyphs);
    return coverage;
}

unsigned char *
PlatformSystemGlyphs(const int *codepoints, int count, int em_pixels, const char *language, PlatformGlyph *glyphs) {
    JNIEnv *env = PlatformAndroidBegin();
    if (!env) return NULL;
    unsigned char *coverage = PlatformAndroidPaintGlyphs(env, codepoints, count, em_pixels, language, glyphs);
    PlatformAndroidEnd(env);
    return coverage;
}

void PlatformSendToBack(void) {
    JNIEnv *env = PlatformAndroidBegin();
    if (!env) return;
    (*env)->CallVoidMethod(env, PlatformAndroidActivity(), platform_android.send_to_back);
    PlatformAndroidEnd(env);
}

void PlatformTextBarShow(const PlatformTextBar *bar) {
    JNIEnv *env = PlatformAndroidBegin();
    if (!env) return;
    pthread_mutex_lock(&platform_android_typing.lock);
    platform_android_typing.end = PLATFORM_TEXT_BAR_OPEN;
    pthread_mutex_unlock(&platform_android_typing.lock);
    (*env)->CallVoidMethod(
        env,
        PlatformAndroidActivity(),
        platform_android.show_text_bar,
        PlatformAndroidBytes(env, bar->text),
        PlatformAndroidBytes(env, bar->hint),
        (jint)bar->seen_revision,
        (jboolean)bar->masked,
        (jboolean)bar->digits_only,
        (jboolean)bar->prose
    );
    PlatformAndroidEnd(env);
}

void PlatformTextBarHide(void) {
    JNIEnv *env = PlatformAndroidBegin();
    if (!env) return;
    (*env)->CallVoidMethod(env, PlatformAndroidActivity(), platform_android.hide_text_bar);
    PlatformAndroidEnd(env);
}

bool PlatformTextBarTyped(char *out, size_t capacity, int *seen_revision) {
    pthread_mutex_lock(&platform_android_typing.lock);
    bool changed = platform_android_typing.revision != *seen_revision;
    if (changed) snprintf(out, capacity, "%s", platform_android_typing.text);
    *seen_revision = platform_android_typing.revision;
    pthread_mutex_unlock(&platform_android_typing.lock);
    return changed;
}

PlatformTextBarEnd PlatformTextBarTakeEnd(void) {
    pthread_mutex_lock(&platform_android_typing.lock);
    PlatformTextBarEnd end = platform_android_typing.end;
    platform_android_typing.end = PLATFORM_TEXT_BAR_OPEN;
    pthread_mutex_unlock(&platform_android_typing.lock);
    return end;
}

JNIEXPORT void JNICALL
Java_com_hodareborn_client_GameActivity_textTyped(JNIEnv *env, jobject activity, jbyteArray text, jint revision) {
    (void)activity;
    jsize length = (*env)->GetArrayLength(env, text);
    if (length >= PLATFORM_TEXT_BAR_CAP) return;
    pthread_mutex_lock(&platform_android_typing.lock);
    (*env)->GetByteArrayRegion(env, text, 0, length, (jbyte *)platform_android_typing.text);
    platform_android_typing.text[length] = '\0';
    platform_android_typing.revision = revision;
    pthread_mutex_unlock(&platform_android_typing.lock);
}

JNIEXPORT void JNICALL
Java_com_hodareborn_client_GameActivity_textBarEnded(JNIEnv *env, jobject activity, jboolean submitted) {
    (void)env;
    (void)activity;
    pthread_mutex_lock(&platform_android_typing.lock);
    platform_android_typing.end = submitted ? PLATFORM_TEXT_BAR_SUBMITTED : PLATFORM_TEXT_BAR_DISMISSED;
    pthread_mutex_unlock(&platform_android_typing.lock);
}
