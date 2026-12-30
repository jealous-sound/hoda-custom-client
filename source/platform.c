#ifdef __EMSCRIPTEN__
#define _GNU_SOURCE
#endif
#include "platform.h"
#include "client_version.h"

#include <stdlib.h>
#include <string.h>

#define PLATFORM_DOWNLOAD_CONNECT_TIMEOUT_SECONDS 15L
#define PLATFORM_DOWNLOAD_STALL_BYTES_PER_SECOND 1L
#define PLATFORM_DOWNLOAD_STALL_SECONDS 20L
#define PLATFORM_DOWNLOAD_MAX_REDIRECTS 5L
#define PLATFORM_HTTP_BODY_INITIAL_BYTES 16384
#define PLATFORM_HTTP_STALL_BYTES_PER_SECOND 1L

static bool PlatformReadLocalRanges(const char *path, PlatformFileRange *ranges, int count) {
    FILE *file = fopen(path, "rb");
    bool all_read = file != NULL;
    for (int i = 0; i < count; i++) {
        ranges[i].read = file && PlatformReadAt(file, ranges[i].offset, ranges[i].out, ranges[i].size);
        all_read = all_read && ranges[i].read;
    }
    if (file) fclose(file);
    return all_read;
}

static int PlatformCompareSpans(const void *a, const void *b) {
    const PlatformByteSpan *left = a, *right = b;
    if (left->start != right->start) return left->start < right->start ? -1 : 1;
    return (left->end > right->end) - (left->end < right->end);
}

int PlatformCoalesceRanges(const PlatformFileRange *ranges, int count, long long gap, PlatformByteSpan *spans) {
    for (int i = 0; i < count; i++)
        spans[i] = (PlatformByteSpan){ranges[i].offset, ranges[i].offset + (long long)ranges[i].size};
    qsort(spans, (size_t)count, sizeof(*spans), PlatformCompareSpans);
    int merged = 0;
    for (int i = 0; i < count; i++) {
        if (merged > 0 && spans[i].start <= spans[merged - 1].end + gap) {
            if (spans[i].end > spans[merged - 1].end) spans[merged - 1].end = spans[i].end;
        } else {
            spans[merged++] = spans[i];
        }
    }
    return merged;
}

#ifndef __EMSCRIPTEN__
bool PlatformReadFileRanges(const char *path, PlatformFileRange *ranges, int count) {
    return PlatformReadLocalRanges(path, ranges, count);
}

void PlatformExpectGameFile(const char *path) {
    (void)path;
}
#endif

#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#include <direct.h>
#include <errno.h>
#include <io.h>

#define PLATFORM_MILLISECONDS_PER_SECOND 1000
#define PLATFORM_DOWNLOAD_TIMEOUT_MILLISECONDS 30000
#define PLATFORM_DOWNLOAD_USER_AGENT L"" HOD_CLIENT_PRODUCT HOD_VERSION
#define PLATFORM_DOWNLOAD_BUFFER_BYTES 65536
#define PLATFORM_WIDE_URL_CAP 2048
#define PLATFORM_HOST_CAP 256
#define PLATFORM_RANGE_HEADER_CAP 64
#define PLATFORM_HTTP_METHOD_CAP 16
#define PLATFORM_HTTP_HEADER_NAME_CAP 64
#define PLATFORM_HTTP_HEADERS_CAP 2048
#define PLATFORM_HTTP_OK 200
#define PLATFORM_HTTP_PARTIAL_CONTENT 206
#define PLATFORM_HTTP_RANGE_NOT_SATISFIABLE 416
#define PLATFORM_APP_DATA_ENV "APPDATA"
#define PLATFORM_LOCAL_APP_DATA_ENV "LOCALAPPDATA"
#define PLATFORM_WINDOWS_DIR_ENV "WINDIR"
#define PLATFORM_WINDOWS_DIR_DEFAULT "C:\\Windows"
#define PLATFORM_PATH_CAP 1024
#define PLATFORM_COMMAND_CAP 1100

bool PlatformPrepareGameFiles(void) {
    return true;
}

void PlatformJoinThread(pthread_t thread) {
    pthread_join(thread, NULL);
}

bool PlatformReadAt(FILE *file, long long offset, void *out, size_t size) {
    HANDLE handle = (HANDLE)_get_osfhandle(_fileno(file));
    if (handle == INVALID_HANDLE_VALUE) return false;
    OVERLAPPED position = {.Offset = (DWORD)offset, .OffsetHigh = (DWORD)((unsigned long long)offset >> 32)};
    DWORD read = 0;
    return ReadFile(handle, out, (DWORD)size, &read, &position) && read == (DWORD)size;
}

bool PlatformReplaceFile(const char *source, const char *target) {
    return MoveFileExA(source, target, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}

bool PlatformRemoveFile(const char *path) {
    return remove(path) == 0;
}

bool PlatformMoveEntry(const char *source, const char *target) {
    return MoveFileExA(source, target, MOVEFILE_COPY_ALLOWED) != 0;
}

bool PlatformDiskFull(void) {
    DWORD error = GetLastError();
    return errno == ENOSPC || error == ERROR_DISK_FULL || error == ERROR_HANDLE_DISK_FULL;
}

long PlatformLastFailure(void) {
    return (long)GetLastError();
}

void PlatformKeepLog(const char *path) {
    if (freopen(path, "w", stdout)) setvbuf(stdout, NULL, _IONBF, 0);
}

int PlatformProcessorCount(void) {
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return (int)info.dwNumberOfProcessors;
}

time_t PlatformTimeFromUtc(struct tm *utc) {
    return _mkgmtime(utc);
}

static long long PlatformFileBytes(const char *path) {
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    long long size = _fseeki64(file, 0, SEEK_END) == 0 ? _ftelli64(file) : 0;
    fclose(file);
    return size > 0 ? size : 0;
}

static bool PlatformWiden(const char *text, wchar_t *out, int capacity) {
    return MultiByteToWideChar(CP_UTF8, 0, text, -1, out, capacity) > 0;
}

static PlatformDownloadResult PlatformReceiveBody(
    HINTERNET request, FILE *file, long long written, PlatformDownloadProgress progress, void *context
) {
    char *buffer = malloc(PLATFORM_DOWNLOAD_BUFFER_BYTES);
    if (!buffer) return PLATFORM_DOWNLOAD_FILE_ERROR;
    PlatformDownloadResult result = PLATFORM_DOWNLOAD_OK;
    for (;;) {
        DWORD available = 0, read = 0;
        if (!WinHttpQueryDataAvailable(request, &available)) {
            result = PLATFORM_DOWNLOAD_NETWORK_ERROR;
            break;
        }
        if (available == 0) break;
        DWORD wanted = available < PLATFORM_DOWNLOAD_BUFFER_BYTES ? available : PLATFORM_DOWNLOAD_BUFFER_BYTES;
        if (!WinHttpReadData(request, buffer, wanted, &read)) {
            result = PLATFORM_DOWNLOAD_NETWORK_ERROR;
            break;
        }
        if (fwrite(buffer, 1, read, file) != read) {
            result = PlatformDiskFull() ? PLATFORM_DOWNLOAD_DISK_FULL : PLATFORM_DOWNLOAD_FILE_ERROR;
            break;
        }
        written += read;
        if (progress && !progress(context, written)) {
            result = PLATFORM_DOWNLOAD_CANCELLED;
            break;
        }
    }
    free(buffer);
    return result;
}

typedef struct {
    wchar_t host[PLATFORM_HOST_CAP];
    wchar_t path[PLATFORM_WIDE_URL_CAP];
    INTERNET_PORT port;
    DWORD secure;
} PlatformWinHttpTarget;

typedef struct {
    const wchar_t *method;
    const wchar_t *headers;
    const char *body;
    DWORD timeout_milliseconds;
} PlatformWinHttpCall;

typedef struct {
    HINTERNET session;
    HINTERNET connection;
    HINTERNET request;
    wchar_t host[PLATFORM_HOST_CAP];
    INTERNET_PORT port;
} PlatformWinHttp;

typedef struct {
    pthread_mutex_t lock;
    PlatformWinHttp idle;
} PlatformWinHttpSlot;

static PlatformWinHttpSlot platform_api_winhttp = {.lock = PTHREAD_MUTEX_INITIALIZER};
static PlatformWinHttpSlot platform_download_winhttp = {.lock = PTHREAD_MUTEX_INITIALIZER};

static void PlatformWinHttpClose(PlatformWinHttp *handles) {
    if (handles->request) WinHttpCloseHandle(handles->request);
    if (handles->connection) WinHttpCloseHandle(handles->connection);
    if (handles->session) WinHttpCloseHandle(handles->session);
    *handles = (PlatformWinHttp){0};
}

static void PlatformWinHttpBorrow(PlatformWinHttpSlot *slot, PlatformWinHttp *handles) {
    pthread_mutex_lock(&slot->lock);
    *handles = slot->idle;
    slot->idle = (PlatformWinHttp){0};
    pthread_mutex_unlock(&slot->lock);
}

static void PlatformWinHttpKeepConnected(PlatformWinHttpSlot *slot, PlatformWinHttp *handles) {
    WinHttpCloseHandle(handles->request);
    handles->request = NULL;
    pthread_mutex_lock(&slot->lock);
    PlatformWinHttp surplus = slot->idle;
    slot->idle = *handles;
    pthread_mutex_unlock(&slot->lock);
    PlatformWinHttpClose(&surplus);
    *handles = (PlatformWinHttp){0};
}

static void PlatformWinHttpFinish(PlatformWinHttpSlot *slot, PlatformWinHttp *handles, bool reply_complete) {
    if (reply_complete)
        PlatformWinHttpKeepConnected(slot, handles);
    else
        PlatformWinHttpClose(handles);
}

static bool PlatformWinHttpCrackUrl(const wchar_t *url, PlatformWinHttpTarget *target) {
    wchar_t extra[PLATFORM_WIDE_URL_CAP];
    URL_COMPONENTS parts = {
        .dwStructSize = sizeof(parts),
        .lpszHostName = target->host,
        .dwHostNameLength = PLATFORM_HOST_CAP,
        .lpszUrlPath = target->path,
        .dwUrlPathLength = PLATFORM_WIDE_URL_CAP,
        .lpszExtraInfo = extra,
        .dwExtraInfoLength = PLATFORM_WIDE_URL_CAP,
    };
    if (!WinHttpCrackUrl(url, 0, 0, &parts)) return false;
    if (wcslen(target->path) + wcslen(extra) >= PLATFORM_WIDE_URL_CAP) return false;
    wcscat(target->path, extra);
    target->port = parts.nPort;
    target->secure = parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0;
    return true;
}

static void PlatformWinHttpConnect(PlatformWinHttp *handles, const PlatformWinHttpTarget *target) {
    bool same_server = handles->connection && handles->port == target->port && !wcscmp(handles->host, target->host);
    if (same_server) return;
    if (handles->connection) WinHttpCloseHandle(handles->connection);
    handles->connection = WinHttpConnect(handles->session, target->host, target->port, 0);
    wcscpy(handles->host, target->host);
    handles->port = target->port;
}

static void PlatformWinHttpSendNoKeptCookies(HINTERNET request) {
    DWORD disabled = WINHTTP_DISABLE_COOKIES;
    WinHttpSetOption(request, WINHTTP_OPTION_DISABLE_FEATURE, &disabled, sizeof(disabled));
}

static bool
PlatformWinHttpOpen(PlatformWinHttp *handles, const PlatformWinHttpTarget *target, const PlatformWinHttpCall *call) {
    if (!handles->session)
        handles->session = WinHttpOpen(
            PLATFORM_DOWNLOAD_USER_AGENT,
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS,
            0
        );
    if (handles->session) PlatformWinHttpConnect(handles, target);
    handles->request = handles->connection ? WinHttpOpenRequest(
                                                 handles->connection,
                                                 call->method,
                                                 target->path,
                                                 NULL,
                                                 WINHTTP_NO_REFERER,
                                                 WINHTTP_DEFAULT_ACCEPT_TYPES,
                                                 target->secure
                                             )
                                           : NULL;
    if (!handles->request) return false;
    DWORD timeout = call->timeout_milliseconds;
    WinHttpSetTimeouts(handles->request, timeout, timeout, timeout, timeout);
    PlatformWinHttpSendNoKeptCookies(handles->request);
    return true;
}

static bool PlatformWinHttpStatus(HINTERNET request, DWORD *status) {
    DWORD status_size = sizeof(*status);
    return WinHttpQueryHeaders(
        request,
        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX,
        status,
        &status_size,
        WINHTTP_NO_HEADER_INDEX
    );
}

static bool PlatformWinHttpAsk(
    PlatformWinHttp *handles, const PlatformWinHttpTarget *target, const PlatformWinHttpCall *call, DWORD *status
) {
    if (!PlatformWinHttpOpen(handles, target, call)) return false;
    bool has_headers = call->headers && call->headers[0];
    DWORD body_length = call->body ? (DWORD)strlen(call->body) : 0;
    return WinHttpSendRequest(
               handles->request,
               has_headers ? call->headers : WINHTTP_NO_ADDITIONAL_HEADERS,
               has_headers ? (DWORD)-1L : 0,
               body_length ? (LPVOID)call->body : WINHTTP_NO_REQUEST_DATA,
               body_length,
               body_length,
               0
           ) &&
           WinHttpReceiveResponse(handles->request, NULL) && PlatformWinHttpStatus(handles->request, status);
}

static bool PlatformWinHttpExchange(
    PlatformWinHttpSlot *slot,
    const wchar_t *url,
    const PlatformWinHttpCall *call,
    PlatformWinHttp *handles,
    DWORD *status
) {
    *handles = (PlatformWinHttp){0};
    PlatformWinHttpTarget target;
    if (!PlatformWinHttpCrackUrl(url, &target)) return false;
    PlatformWinHttpBorrow(slot, handles);
    bool kept_from_earlier_request = handles->session != NULL;
    if (PlatformWinHttpAsk(handles, &target, call, status)) return true;
    bool request_never_opened = !handles->request;
    bool connection_lost = GetLastError() == ERROR_WINHTTP_CONNECTION_ERROR;
    bool kept_handles_stale = kept_from_earlier_request && (request_never_opened || connection_lost);
    PlatformWinHttpClose(handles);
    return kept_handles_stale && PlatformWinHttpAsk(handles, &target, call, status);
}

static PlatformDownloadResult PlatformTransfer(
    const wchar_t *url,
    const char *path,
    long long offset,
    PlatformDownloadProgress progress,
    void *context,
    bool *resume_rejected
) {
    wchar_t range[PLATFORM_RANGE_HEADER_CAP] = L"";
    if (offset > 0) {
        char narrow[PLATFORM_RANGE_HEADER_CAP];
        snprintf(narrow, sizeof(narrow), "Range: bytes=%lld-", offset);
        PlatformWiden(narrow, range, PLATFORM_RANGE_HEADER_CAP);
    }

    PlatformWinHttpCall call = {
        .method = L"GET", .headers = range, .timeout_milliseconds = PLATFORM_DOWNLOAD_TIMEOUT_MILLISECONDS
    };
    PlatformWinHttp handles;
    DWORD status = 0;
    bool answered = PlatformWinHttpExchange(&platform_download_winhttp, url, &call, &handles, &status);

    PlatformDownloadResult result = PLATFORM_DOWNLOAD_NETWORK_ERROR;
    bool resumed = offset > 0 && status == PLATFORM_HTTP_PARTIAL_CONTENT;
    if (!answered) {
        result = PLATFORM_DOWNLOAD_NETWORK_ERROR;
    } else if (offset > 0 && status == PLATFORM_HTTP_RANGE_NOT_SATISFIABLE) {
        *resume_rejected = true;
        result = PLATFORM_DOWNLOAD_SERVER_ERROR;
    } else if (status == PLATFORM_HTTP_OK || resumed) {
        FILE *file = fopen(path, resumed ? "ab" : "wb");
        result = file ? PlatformReceiveBody(handles.request, file, resumed ? offset : 0, progress, context)
                      : PLATFORM_DOWNLOAD_FILE_ERROR;
        if (file && fclose(file) != 0 && result == PLATFORM_DOWNLOAD_OK) result = PLATFORM_DOWNLOAD_FILE_ERROR;
    } else {
        result = PLATFORM_DOWNLOAD_SERVER_ERROR;
    }
    PlatformWinHttpFinish(&platform_download_winhttp, &handles, result == PLATFORM_DOWNLOAD_OK);
    return result;
}

PlatformDownloadResult
PlatformDownload(const char *url, const char *path, bool resume, PlatformDownloadProgress progress, void *context) {
    wchar_t wide_url[PLATFORM_WIDE_URL_CAP];
    if (!PlatformWiden(url, wide_url, PLATFORM_WIDE_URL_CAP)) return PLATFORM_DOWNLOAD_NETWORK_ERROR;
    bool resume_rejected = false;
    long long offset = resume ? PlatformFileBytes(path) : 0;
    PlatformDownloadResult result = PlatformTransfer(wide_url, path, offset, progress, context, &resume_rejected);
    if (resume_rejected) result = PlatformTransfer(wide_url, path, 0, progress, context, &resume_rejected);
    return result;
}

static bool PlatformWinHttpHeaders(const PlatformHttpRequest *request, wchar_t *out, int capacity) {
    char joined[PLATFORM_HTTP_HEADERS_CAP] = "";
    size_t used = 0;
    for (int i = 0; i < request->header_count; i++) {
        int written = snprintf(joined + used, sizeof(joined) - used, "%s\r\n", request->headers[i]);
        if (written < 0 || (size_t)written >= sizeof(joined) - used) return false;
        used += (size_t)written;
    }
    return PlatformWiden(joined, out, capacity);
}

static void PlatformWinHttpReplyHeader(HINTERNET request, const char *name, char *out, int capacity) {
    out[0] = '\0';
    wchar_t wide_name[PLATFORM_HTTP_HEADER_NAME_CAP], value[PLATFORM_HTTP_HEADER_VALUE_CAP];
    DWORD value_size = sizeof(value);
    if (!name || !PlatformWiden(name, wide_name, PLATFORM_HTTP_HEADER_NAME_CAP)) return;
    if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, wide_name, value, &value_size, WINHTTP_NO_HEADER_INDEX))
        return;
    if (WideCharToMultiByte(CP_UTF8, 0, value, -1, out, capacity, NULL, NULL) == 0) out[0] = '\0';
}

static char *PlatformWinHttpReadBody(HINTERNET request) {
    size_t length = 0, capacity = PLATFORM_HTTP_BODY_INITIAL_BYTES;
    char *body = malloc(capacity + 1);
    for (;;) {
        DWORD available = 0, read = 0;
        if (!body || !WinHttpQueryDataAvailable(request, &available)) break;
        if (available == 0) {
            body[length] = '\0';
            return body;
        }
        if (length + available > capacity) {
            while (length + available > capacity) capacity *= 2;
            char *grown = realloc(body, capacity + 1);
            if (!grown) break;
            body = grown;
        }
        if (!WinHttpReadData(request, body + length, available, &read)) break;
        length += read;
    }
    free(body);
    return NULL;
}

bool PlatformHttpSend(const PlatformHttpRequest *request, PlatformHttpResponse *response) {
    *response = (PlatformHttpResponse){0};
    wchar_t url[PLATFORM_WIDE_URL_CAP], method[PLATFORM_HTTP_METHOD_CAP], headers[PLATFORM_HTTP_HEADERS_CAP];
    if (!PlatformWiden(request->url, url, PLATFORM_WIDE_URL_CAP) ||
        !PlatformWiden(request->method, method, PLATFORM_HTTP_METHOD_CAP) ||
        !PlatformWinHttpHeaders(request, headers, PLATFORM_HTTP_HEADERS_CAP))
        return false;
    PlatformWinHttpCall call = {
        .method = method,
        .headers = headers,
        .body = request->body,
        .timeout_milliseconds = (DWORD)request->timeout_seconds * PLATFORM_MILLISECONDS_PER_SECOND,
    };
    PlatformWinHttp handles;
    DWORD status = 0;
    if (PlatformWinHttpExchange(&platform_api_winhttp, url, &call, &handles, &status)) {
        PlatformWinHttpReplyHeader(
            handles.request, request->reply_header, response->reply_header_value, PLATFORM_HTTP_HEADER_VALUE_CAP
        );
        response->body = PlatformWinHttpReadBody(handles.request);
        response->status = (int)status;
    }
    PlatformWinHttpFinish(&platform_api_winhttp, &handles, response->body != NULL);
    return response->body != NULL;
}

bool PlatformUserDataDirectory(const char *app_name, char *out, size_t capacity) {
    const char *base = getenv(PLATFORM_APP_DATA_ENV);
    if (!base || !base[0]) return false;
    int length = snprintf(out, capacity, "%s/%s", base, app_name);
    return length > 0 && (size_t)length < capacity;
}

bool PlatformCompactDataDirectory(const char *compact_name, char *out, size_t capacity) {
    const char *base = getenv(PLATFORM_LOCAL_APP_DATA_ENV);
    if (!base || !base[0]) return false;
    int length = snprintf(out, capacity, "%s/%s", base, compact_name);
    return length > 0 && (size_t)length < capacity;
}

bool PlatformMakeDirectory(const char *path) {
    return _mkdir(path) == 0 || errno == EEXIST;
}

static const char *const platform_fallback_fonts[] = {
    "msyh.ttc",
    "msyh.ttf",
    "simhei.ttf",
    "msjh.ttc",
    "msjh.ttf",
    "simsun.ttc",
    "mingliu.ttc",
    "malgun.ttf",
    "meiryo.ttc",
};

int PlatformFallbackFonts(char paths[][PLATFORM_FONT_PATH_CAP], int capacity) {
    const char *windows = getenv(PLATFORM_WINDOWS_DIR_ENV);
    if (!windows || !windows[0]) windows = PLATFORM_WINDOWS_DIR_DEFAULT;
    int count = 0;
    for (size_t i = 0; i < sizeof(platform_fallback_fonts) / sizeof(platform_fallback_fonts[0]) && count < capacity;
         i++)
        snprintf(paths[count++], PLATFORM_FONT_PATH_CAP, "%s\\Fonts\\%s", windows, platform_fallback_fonts[i]);
    return count;
}

unsigned char *
PlatformSystemGlyphs(const int *codepoints, int count, int em_pixels, const char *language, PlatformGlyph *glyphs) {
    (void)codepoints;
    (void)count;
    (void)em_pixels;
    (void)language;
    (void)glyphs;
    return NULL;
}

bool PlatformPreferredLanguage(char *out, size_t capacity) {
    wchar_t name[LOCALE_NAME_MAX_LENGTH];
    LCID interface_language = MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT);
    if (!LCIDToLocaleName(interface_language, name, LOCALE_NAME_MAX_LENGTH, 0)) return false;
    return WideCharToMultiByte(CP_UTF8, 0, name, -1, out, (int)capacity, NULL, NULL) > 0;
}

bool PlatformMakeExecutable(const char *path) {
    (void)path;
    return true;
}

static bool PlatformRemoveEntry(const char *path, DWORD attributes) {
    if (attributes & FILE_ATTRIBUTE_READONLY) SetFileAttributesA(path, attributes & ~(DWORD)FILE_ATTRIBUTE_READONLY);
    return attributes & FILE_ATTRIBUTE_DIRECTORY ? RemoveDirectoryA(path) != 0 : DeleteFileA(path) != 0;
}

bool PlatformRemoveTree(const char *path) {
    DWORD attributes = GetFileAttributesA(path);
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        DWORD error = GetLastError();
        return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
    }
    bool walkable = (attributes & FILE_ATTRIBUTE_DIRECTORY) && !(attributes & FILE_ATTRIBUTE_REPARSE_POINT);
    if (!walkable) return PlatformRemoveEntry(path, attributes);
    char pattern[PLATFORM_PATH_CAP];
    if ((size_t)snprintf(pattern, sizeof(pattern), "%s\\*", path) >= sizeof(pattern)) return false;
    bool emptied = true;
    WIN32_FIND_DATAA found;
    HANDLE search = FindFirstFileA(pattern, &found);
    if (search != INVALID_HANDLE_VALUE) {
        do {
            if (!strcmp(found.cFileName, ".") || !strcmp(found.cFileName, "..")) continue;
            char child[PLATFORM_PATH_CAP];
            bool named = (size_t)snprintf(child, sizeof(child), "%s\\%s", path, found.cFileName) < sizeof(child);
            emptied = named && PlatformRemoveTree(child) && emptied;
        } while (FindNextFileA(search, &found));
        FindClose(search);
    }
    return PlatformRemoveEntry(path, attributes) && emptied;
}

bool PlatformStartProgram(const char *executable) {
    char command[PLATFORM_COMMAND_CAP];
    if ((size_t)snprintf(command, sizeof(command), "\"%s\"", executable) >= sizeof(command)) return false;
    STARTUPINFOA startup = {.cb = sizeof(startup)};
    PROCESS_INFORMATION process;
    if (!CreateProcessA(executable, command, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process)) return false;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

bool PlatformContinueAs(const char *executable) {
    return PlatformStartProgram(executable);
}

#else
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <pthread.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/fetch.h>
#include <emscripten/threading.h>
#include <emscripten/wasmfs.h>
#include <fcntl.h>
#include <limits.h>
#elif defined(__ANDROID__)
#include <android_native_app_glue.h>
#include <jni.h>
#else
#include <curl/curl.h>
#include <dlfcn.h>
#include <signal.h>
#include <spawn.h>
#endif

extern char **environ;

#define PLATFORM_DOWNLOAD_USER_AGENT HOD_CLIENT_PRODUCT HOD_VERSION
#define PLATFORM_HTTP_RANGE_NOT_SATISFIABLE 416
#define PLATFORM_DIRECTORY_MODE 0755
#define PLATFORM_EXECUTABLE_MODE 0755
#define PLATFORM_PATH_CAP 1024
#define PLATFORM_HOME_ENV "HOME"
#define PLATFORM_XDG_DATA_ENV "XDG_DATA_HOME"
#define PLATFORM_HTTP_NO_EXPECT_HEADER "Expect:"
#define PLATFORM_HTTP_GET "GET"

#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#define PLATFORM_USER_DATA_SUFFIX "Library/Application Support"
static const char *const platform_curl_libraries[] = {"/usr/lib/libcurl.4.dylib", "libcurl.4.dylib"};
#elif defined(__EMSCRIPTEN__)
#define PLATFORM_USER_DATA_SUFFIX ".local/share"
#elif !defined(__ANDROID__)
#define PLATFORM_USER_DATA_SUFFIX ".local/share"
static const char *const platform_curl_libraries[] = {"libcurl.so.4", "libcurl-gnutls.so.4", "libcurl.so"};
#endif

#ifdef __EMSCRIPTEN__
#ifndef HOD_GAME_FILES_URL
#define HOD_GAME_FILES_URL ""
#endif
#define PLATFORM_WEB_FILES_URL_ENV "HOD_GAME_FILES_URL"
#define PLATFORM_WEB_ROOT "/"
#define PLATFORM_WEB_NODE_ROOT "."
#define PLATFORM_WEB_FILE_LIST "game_files.txt"
#define PLATFORM_WEB_LIST_SEPARATOR "  "
#define PLATFORM_WEB_URL_CAP 2048
#define PLATFORM_WEB_PATH_CAP 1024
#define PLATFORM_WEB_SAVES_DIR "/saves"
#define PLATFORM_WEB_STAGED_SUFFIX ".staged"
#define PLATFORM_WEB_COPY_BYTES 65536
#define PLATFORM_WEB_SAVE_QUEUE_CAP 16
#define PLATFORM_WEB_PREPARE_POLL_MILLISECONDS 10
#define PLATFORM_WEB_JOIN_POLL_MILLISECONDS 1
#define PLATFORM_WEB_LIST_TIMEOUT_SECONDS 60
#define PLATFORM_WEB_DOWNLOAD_TIMEOUT_SECONDS 600
#define PLATFORM_WEB_DIRECTORY_MODE 0777
#define PLATFORM_WEB_FILE_MODE 0644
#define PLATFORM_WEB_HEADER_SLOTS 16
#define PLATFORM_WEB_HEADER_CAP 512
#define PLATFORM_WEB_PROCESSOR_CAP 16
#define PLATFORM_WEB_SIZE_UNKNOWN (-1LL)
#define PLATFORM_WEB_WHOLE_FILE_BYTES (64LL * 1024)
#define PLATFORM_WEB_WHOLE_FILE_PERCENT 75
#define PLATFORM_WEB_PIECEMEAL_READS_BEFORE_WHOLE 3
#define PLATFORM_WEB_PIECEMEAL_SHARE_PERCENT 50
#define PLATFORM_WEB_RANGE_GAP_BYTES (64LL * 1024)
#define PLATFORM_WEB_RANGE_HEADER_CAP 64
#define PLATFORM_WEB_SHELF_NAME "game-files"
#define PLATFORM_WEB_SHELF_DIR PLATFORM_WEB_SAVES_DIR "/" PLATFORM_WEB_SHELF_NAME
#define PLATFORM_WEB_OBJECT_NAME_LENGTH 32
#define PLATFORM_PERCENT 100
#define PLATFORM_HTTP_OK 200
#define PLATFORM_HTTP_PARTIAL_CONTENT 206
#define PLATFORM_HTTP_GET "GET"

typedef struct {
    char files_url[PLATFORM_WEB_URL_CAP];
    bool prepared;
    int restored;
    int shelved;
    volatile int finished;
} PlatformWebFiles;

// clang-format off
EM_JS(int, PlatformWebPageUrl, (char *out, int capacity), {
    var url = new URL(".", location.href).href;
    if (lengthBytesUTF8(url) >= capacity) return 0;
    stringToUTF8(url, out, capacity);
    return 1;
});

EM_JS(int, PlatformWebHasOpfs, (void), {
    var storage = typeof navigator !== "undefined" && navigator.storage;
    return storage && typeof storage.getDirectory === "function" ? 1 : 0;
});

EM_JS(int, PlatformWebRunsInNode, (void), {
    return typeof process === "object" && process.versions && process.versions.node ? 1 : 0;
});
// clang-format on

static bool PlatformWebSplitHeader(const char *header, char *name, char *value, size_t capacity) {
    const char *colon = strchr(header, ':');
    if (!colon || (size_t)(colon - header) >= capacity) return false;
    memcpy(name, header, (size_t)(colon - header));
    name[colon - header] = '\0';
    const char *start = colon + 1;
    while (*start && isspace((unsigned char)*start)) start++;
    return (size_t)snprintf(value, capacity, "%s", start) < capacity;
}

static void PlatformWebReplyHeader(emscripten_fetch_t *fetch, const char *name, char *out, size_t capacity) {
    out[0] = '\0';
    if (!name || !name[0]) return;
    size_t length = emscripten_fetch_get_response_headers_length(fetch);
    char *raw = malloc(length + 1);
    if (!raw) return;
    emscripten_fetch_get_response_headers(fetch, raw, length + 1);
    char **pairs = emscripten_fetch_unpack_response_headers(raw);
    for (int i = 0; pairs && pairs[i] && pairs[i + 1]; i += 2) {
        if (strcasecmp(pairs[i], name) != 0) continue;
        const char *value = pairs[i + 1];
        while (*value && isspace((unsigned char)*value)) value++;
        snprintf(out, capacity, "%s", value);
        size_t end = strlen(out);
        while (end > 0 && isspace((unsigned char)out[end - 1])) out[--end] = '\0';
        break;
    }
    if (pairs) emscripten_fetch_free_unpacked_response_headers(pairs);
    free(raw);
}

static emscripten_fetch_t *PlatformWebFetch(const PlatformHttpRequest *request) {
    if (emscripten_is_main_browser_thread()) return NULL;
    char names[PLATFORM_WEB_HEADER_SLOTS][PLATFORM_WEB_HEADER_CAP];
    char values[PLATFORM_WEB_HEADER_SLOTS][PLATFORM_WEB_HEADER_CAP];
    const char *fields[PLATFORM_WEB_HEADER_SLOTS * 2 + 1];
    int field_count = 0;
    for (int i = 0; i < request->header_count && i < PLATFORM_WEB_HEADER_SLOTS; i++) {
        if (!PlatformWebSplitHeader(request->headers[i], names[i], values[i], PLATFORM_WEB_HEADER_CAP)) continue;
        fields[field_count++] = names[i];
        fields[field_count++] = values[i];
    }
    fields[field_count] = NULL;
    emscripten_fetch_attr_t attributes;
    emscripten_fetch_attr_init(&attributes);
    snprintf(attributes.requestMethod, sizeof(attributes.requestMethod), "%s", request->method);
    attributes.attributes = EMSCRIPTEN_FETCH_LOAD_TO_MEMORY | EMSCRIPTEN_FETCH_SYNCHRONOUS | EMSCRIPTEN_FETCH_REPLACE;
    attributes.timeoutMSecs = (uint32_t)request->timeout_seconds * 1000u;
    attributes.requestHeaders = fields;
    if (request->body || strcmp(request->method, PLATFORM_HTTP_GET) != 0) {
        attributes.requestData = request->body ? request->body : "";
        attributes.requestDataSize = strlen(attributes.requestData);
    }
    emscripten_fetch_t *fetch = emscripten_fetch(&attributes, request->url);
    if (fetch && fetch->status == 0) {
        emscripten_fetch_close(fetch);
        return NULL;
    }
    return fetch;
}

static bool PlatformWebSucceeded(const emscripten_fetch_t *fetch) {
    return fetch->status >= 200 && fetch->status < 300;
}

bool PlatformHttpSend(const PlatformHttpRequest *request, PlatformHttpResponse *response) {
    *response = (PlatformHttpResponse){0};
    emscripten_fetch_t *fetch = PlatformWebFetch(request);
    bool answered = fetch != NULL;
    if (answered) {
        response->status = fetch->status;
        response->body = malloc((size_t)fetch->numBytes + 1);
        if (response->body) {
            if (fetch->numBytes > 0) memcpy(response->body, fetch->data, (size_t)fetch->numBytes);
            response->body[fetch->numBytes] = '\0';
        }
        PlatformWebReplyHeader(
            fetch, request->reply_header, response->reply_header_value, sizeof(response->reply_header_value)
        );
    }
    if (fetch) emscripten_fetch_close(fetch);
    return answered && response->body;
}

PlatformDownloadResult
PlatformDownload(const char *url, const char *path, bool resume, PlatformDownloadProgress progress, void *context) {
    (void)resume;
    PlatformHttpRequest request = {
        .method = PLATFORM_HTTP_GET,
        .url = url,
        .timeout_seconds = PLATFORM_WEB_DOWNLOAD_TIMEOUT_SECONDS,
    };
    emscripten_fetch_t *fetch = PlatformWebFetch(&request);
    if (!fetch) return PLATFORM_DOWNLOAD_NETWORK_ERROR;
    PlatformDownloadResult result = PlatformWebSucceeded(fetch) ? PLATFORM_DOWNLOAD_OK : PLATFORM_DOWNLOAD_SERVER_ERROR;
    size_t length = (size_t)fetch->numBytes;
    FILE *file = result == PLATFORM_DOWNLOAD_OK ? fopen(path, "wb") : NULL;
    if (result == PLATFORM_DOWNLOAD_OK && (!file || fwrite(fetch->data, 1, length, file) != length))
        result = PlatformDiskFull() ? PLATFORM_DOWNLOAD_DISK_FULL : PLATFORM_DOWNLOAD_FILE_ERROR;
    if (file && fclose(file) != 0 && result == PLATFORM_DOWNLOAD_OK) result = PLATFORM_DOWNLOAD_FILE_ERROR;
    if (result == PLATFORM_DOWNLOAD_OK && progress && !progress(context, (long long)length))
        result = PLATFORM_DOWNLOAD_CANCELLED;
    emscripten_fetch_close(fetch);
    return result;
}

typedef enum {
    PLATFORM_WEB_FILE_MISSING,
    PLATFORM_WEB_FILE_LOADING,
    PLATFORM_WEB_FILE_READY,
} PlatformWebFileState;

typedef struct {
    const char *path;
    const char *location;
    const char *object;
    long long size;
    int state;
    int piecemeal_reads;
    long long piecemeal_bytes;
    int shelved;
    int pieces_shelved;
} PlatformWebGameFile;

typedef struct {
    char files_url[PLATFORM_WEB_URL_CAP];
    char *list;
    PlatformWebGameFile *files;
    int count;
    PlatformWebGameFile **by_object;
    int object_count;
} PlatformWebGameFiles;

static PlatformWebGameFiles platform_web_game_files;
static unsigned int platform_web_downloaded_bytes;
static unsigned int platform_web_expected_bytes;

EM_JS_DEPS(platform_web_downloads, "malloc");

// clang-format off
EM_JS(void, PlatformWebShareDownloadCounts, (unsigned int *downloaded, unsigned int *expected), {
    Module.hodDownloadedBytes = function () { return Atomics.load(HEAPU32, downloaded >> 2); };
    Module.hodExpectedBytes = function () { return Atomics.load(HEAPU32, expected >> 2); };
});

EM_ASYNC_JS(int, PlatformWebDownloadYielding,
            (const char *url, const char *range, unsigned int *downloaded, unsigned char **data, int *size), {
    var length = 0;
    try {
        var headers = range ? { Range: UTF8ToString(range) } : {};
        var response = await fetch(UTF8ToString(url), { headers: headers });
        if (!response.ok) return response.status;
        var reader = response.body.getReader(), parts = [];
        for (var part = await reader.read(); !part.done; part = await reader.read()) {
            parts.push(part.value);
            length += part.value.length;
            Atomics.add(HEAPU32, downloaded >> 2, part.value.length);
        }
        var pointer = _malloc(length || 1);
        for (var i = 0, at = pointer; i < parts.length; at += parts[i].length, i++) HEAPU8.set(parts[i], at);
        HEAPU32[data >> 2] = pointer;
        HEAP32[size >> 2] = length;
        return response.status;
    } catch (failure) {
        Atomics.sub(HEAPU32, downloaded >> 2, length);
        return 0;
    }
});

EM_JS(int, PlatformWebDownloadBlocking,
      (const char *url, const char *range, unsigned int *downloaded, unsigned char **data, int *size), {
    var request = new XMLHttpRequest();
    request.open("GET", UTF8ToString(url), false);
    request.responseType = "arraybuffer";
    if (range) request.setRequestHeader("Range", UTF8ToString(range));
    try {
        request.send(null);
    } catch (failure) {
        return 0;
    }
    if (request.status < 200 || request.status >= 300) return request.status;
    var bytes = new Uint8Array(request.response);
    var pointer = _malloc(bytes.length || 1);
    HEAPU8.set(bytes, pointer);
    HEAPU32[data >> 2] = pointer;
    HEAP32[size >> 2] = bytes.length;
    Atomics.add(HEAPU32, downloaded >> 2, bytes.length);
    return request.status;
});
// clang-format on

static int PlatformWebDownload(const char *url, const char *range, unsigned char **data, int *size) {
    unsigned int *downloaded = &platform_web_downloaded_bytes;
    return emscripten_is_main_browser_thread() ? PlatformWebDownloadYielding(url, range, downloaded, data, size)
                                               : PlatformWebDownloadBlocking(url, range, downloaded, data, size);
}

static bool PlatformWebMakeParents(const char *path, char *made, size_t capacity) {
    const char *slash = strrchr(path, '/');
    if (!slash || slash == path) return true;
    size_t parent_length = (size_t)(slash - path);
    if (parent_length >= capacity) return false;
    if (strlen(made) == parent_length && strncmp(made, path, parent_length) == 0) return true;
    char parent[PLATFORM_WEB_PATH_CAP];
    memcpy(parent, path, parent_length);
    parent[parent_length] = '\0';
    for (char *cursor = parent + 1; *cursor; cursor++) {
        if (*cursor != '/') continue;
        *cursor = '\0';
        if (mkdir(parent, PLATFORM_WEB_DIRECTORY_MODE) != 0 && errno != EEXIST) return false;
        *cursor = '/';
    }
    if (mkdir(parent, PLATFORM_WEB_DIRECTORY_MODE) != 0 && errno != EEXIST) return false;
    snprintf(made, capacity, "%s", parent);
    return true;
}

static bool PlatformWebAbsolutePath(const char *relative, char *out, size_t capacity) {
    return (size_t)snprintf(out, capacity, "%s%s", PLATFORM_WEB_ROOT, relative) < capacity;
}

static bool PlatformWebCreatePlaceholder(const char *relative, char *made, size_t capacity) {
    char path[PLATFORM_WEB_PATH_CAP];
    if (!PlatformWebAbsolutePath(relative, path, sizeof(path)) || !PlatformWebMakeParents(path, made, capacity))
        return false;
    int descriptor = open(path, O_CREAT | O_WRONLY, PLATFORM_WEB_FILE_MODE);
    if (descriptor < 0) return false;
    close(descriptor);
    return true;
}

static int PlatformWebCompareGameFiles(const void *a, const void *b) {
    return strcmp(((const PlatformWebGameFile *)a)->path, ((const PlatformWebGameFile *)b)->path);
}

static int PlatformWebFindGameFile(const void *relative, const void *file) {
    return strcmp(relative, ((const PlatformWebGameFile *)file)->path);
}

static char *PlatformWebNextListField(char *field) {
    char *separator = strstr(field, PLATFORM_WEB_LIST_SEPARATOR);
    if (!separator) return NULL;
    *separator = '\0';
    return separator + strlen(PLATFORM_WEB_LIST_SEPARATOR);
}

static bool PlatformWebObjectNameAt(const char *name) {
    for (int i = 0; i < PLATFORM_WEB_OBJECT_NAME_LENGTH; i++)
        if (!isdigit((unsigned char)name[i]) && (name[i] < 'a' || name[i] > 'f')) return false;
    return true;
}

static const char *PlatformWebObjectName(const char *location) {
    const char *slash = strrchr(location, '/');
    const char *name = slash ? slash + 1 : location;
    return strlen(name) == PLATFORM_WEB_OBJECT_NAME_LENGTH && PlatformWebObjectNameAt(name) ? name : NULL;
}

static long long PlatformWebListedSize(char **rest) {
    char *end = *rest;
    while (isdigit((unsigned char)*end)) end++;
    size_t separator = strlen(PLATFORM_WEB_LIST_SEPARATOR);
    if (end == *rest || strncmp(end, PLATFORM_WEB_LIST_SEPARATOR, separator) != 0) return PLATFORM_WEB_SIZE_UNKNOWN;
    long long size = strtoll(*rest, NULL, 10);
    *rest = end + separator;
    return size;
}

static bool PlatformWebListGameFiles(PlatformWebGameFiles *game, char *list) {
    int capacity = 1;
    for (const char *cursor = list; *cursor; cursor++) capacity += *cursor == '\n';
    game->list = list;
    game->files = calloc((size_t)capacity, sizeof(*game->files));
    if (!game->files) return false;
    char made[PLATFORM_WEB_PATH_CAP] = "";
    for (char *line = strtok(list, "\r\n"); line; line = strtok(NULL, "\r\n")) {
        if (!line[0]) continue;
        char *path = PlatformWebNextListField(line);
        if (!path) {
            fprintf(stderr, "Platform: %s names no location for %s\n", PLATFORM_WEB_FILE_LIST, line);
            return false;
        }
        long long size = PlatformWebListedSize(&path);
        if (!PlatformWebCreatePlaceholder(path, made, sizeof(made))) {
            fprintf(stderr, "Platform: could not expose %s\n", path);
            return false;
        }
        game->files[game->count++] =
            (PlatformWebGameFile){.path = path, .location = line, .object = PlatformWebObjectName(line), .size = size};
    }
    qsort(game->files, (size_t)game->count, sizeof(*game->files), PlatformWebCompareGameFiles);
    return game->count > 0;
}

static bool PlatformWebRelativePath(const char *path, char *out, size_t capacity) {
    char joined[PLATFORM_WEB_PATH_CAP];
    if (path[0] == '/') {
        if ((size_t)snprintf(joined, sizeof(joined), "%s", path) >= sizeof(joined)) return false;
    } else {
        char directory[PLATFORM_WEB_PATH_CAP];
        if (!getcwd(directory, sizeof(directory))) return false;
        if ((size_t)snprintf(joined, sizeof(joined), "%s/%s", directory, path) >= sizeof(joined)) return false;
    }
    size_t length = 0;
    for (const char *segment = joined; *segment;) {
        const char *slash = strchr(segment, '/');
        size_t size = slash ? (size_t)(slash - segment) : strlen(segment);
        bool current = size == 1 && segment[0] == '.';
        bool parent = size == 2 && segment[0] == '.' && segment[1] == '.';
        if (parent) {
            while (length > 0 && out[length - 1] != '/') length--;
            if (length > 0) length--;
        } else if (size > 0 && !current) {
            if (length + size + 2 > capacity) return false;
            if (length > 0) out[length++] = '/';
            memcpy(out + length, segment, size);
            length += size;
        }
        segment += size;
        if (*segment == '/') segment++;
    }
    out[length] = '\0';
    return length > 0;
}

static PlatformWebGameFile *PlatformWebGameFileAt(const char *path) {
    PlatformWebGameFiles *game = &platform_web_game_files;
    char relative[PLATFORM_WEB_PATH_CAP];
    if (game->count == 0 || !PlatformWebRelativePath(path, relative, sizeof(relative))) return NULL;
    return bsearch(relative, game->files, (size_t)game->count, sizeof(*game->files), PlatformWebFindGameFile);
}

static bool PlatformWebStoreGameFile(const char *relative, const unsigned char *data, int size) {
    char path[PLATFORM_WEB_PATH_CAP];
    if (!PlatformWebAbsolutePath(relative, path, sizeof(path))) return false;
    FILE *file = fopen(path, "wb");
    if (!file) return false;
    bool written = size == 0 || fwrite(data, 1, (size_t)size, file) == (size_t)size;
    return fclose(file) == 0 && written;
}

static bool PlatformWebCopyFile(const char *source, const char *target) {
    FILE *from = fopen(source, "rb");
    FILE *to = from ? fopen(target, "wb") : NULL;
    bool copied = from && to;
    char buffer[PLATFORM_WEB_COPY_BYTES];
    for (size_t read = copied ? fread(buffer, 1, sizeof(buffer), from) : 0; copied && read > 0;
         read = fread(buffer, 1, sizeof(buffer), from))
        copied = fwrite(buffer, 1, read, to) == read;
    copied = copied && !ferror(from);
    if (to && fclose(to) != 0) copied = false;
    if (from) fclose(from);
    return copied;
}

static int PlatformWebCompareObjects(const void *a, const void *b) {
    return strcmp((*(PlatformWebGameFile *const *)a)->object, (*(PlatformWebGameFile *const *)b)->object);
}

static int PlatformWebFindObject(const void *name, const void *file) {
    return strncmp(name, (*(PlatformWebGameFile *const *)file)->object, PLATFORM_WEB_OBJECT_NAME_LENGTH);
}

static bool PlatformWebIndexObjects(PlatformWebGameFiles *game) {
    game->by_object = malloc(sizeof(*game->by_object) * (size_t)(game->count > 0 ? game->count : 1));
    if (!game->by_object) return false;
    for (int i = 0; i < game->count; i++)
        if (game->files[i].object) game->by_object[game->object_count++] = &game->files[i];
    qsort(game->by_object, (size_t)game->object_count, sizeof(*game->by_object), PlatformWebCompareObjects);
    return true;
}

static PlatformWebGameFile **PlatformWebFilesHolding(const char *name, int *count) {
    PlatformWebGameFiles *game = &platform_web_game_files;
    PlatformWebGameFile **found =
        bsearch(name, game->by_object, (size_t)game->object_count, sizeof(*game->by_object), PlatformWebFindObject);
    *count = 0;
    if (!found) return NULL;
    PlatformWebGameFile **first = found, **last = found, **end = game->by_object + game->object_count;
    while (first > game->by_object && PlatformWebFindObject(name, first - 1) == 0) first--;
    while (last + 1 < end && PlatformWebFindObject(name, last + 1) == 0) last++;
    *count = (int)(last - first) + 1;
    return first;
}

typedef enum {
    PLATFORM_WEB_SHELF_STRAY,
    PLATFORM_WEB_SHELF_WHOLE,
    PLATFORM_WEB_SHELF_PIECE,
} PlatformWebShelfItem;

static void PlatformWebMarkHolders(const char *object, PlatformWebShelfItem item) {
    int holders = 0;
    PlatformWebGameFile **files = PlatformWebFilesHolding(object, &holders);
    for (int i = 0; i < holders; i++)
        __atomic_store_n(
            item == PLATFORM_WEB_SHELF_WHOLE ? &files[i]->shelved : &files[i]->pieces_shelved, 1, __ATOMIC_RELEASE
        );
}

typedef struct PlatformWebShelfJob {
    struct PlatformWebShelfJob *next;
    PlatformWebGameFile *file;
    PlatformByteSpan span;
    unsigned char *piece;
    int size;
} PlatformWebShelfJob;

typedef struct {
    char **names;
    int count;
    int capacity;
} PlatformWebNames;

typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t wake;
    PlatformWebShelfJob *first;
    PlatformWebShelfJob *last;
    PlatformWebNames stale;
    bool open;
} PlatformWebShelf;

static PlatformWebShelf platform_web_shelf = {
    .lock = PTHREAD_MUTEX_INITIALIZER,
    .wake = PTHREAD_COND_INITIALIZER,
};

static bool PlatformWebShelfName(const PlatformWebGameFile *file, char *out, size_t capacity) {
    return file->object && (size_t)snprintf(out, capacity, "%s", file->object) < capacity;
}

static bool
PlatformWebShelfPieceName(const PlatformWebGameFile *file, PlatformByteSpan span, char *out, size_t capacity) {
    return file->object &&
           (size_t)snprintf(out, capacity, "%s.%lld-%lld", file->object, span.start, span.end) < capacity;
}

static bool PlatformWebShelfPath(const char *name, char *out, size_t capacity) {
    return (size_t)snprintf(out, capacity, "%s/%s", PLATFORM_WEB_SHELF_DIR, name) < capacity;
}

// clang-format off
EM_ASYNC_JS(int, PlatformWebReadShelfYielding,
            (const char *shelf, const char *name, double expected, double offset, int length, unsigned char *out), {
    try {
        var root = await navigator.storage.getDirectory();
        var directory = await root.getDirectoryHandle(UTF8ToString(shelf));
        var file = await (await directory.getFileHandle(UTF8ToString(name))).getFile();
        if (file.size !== expected) return 0;
        var bytes = new Uint8Array(await file.slice(offset, offset + length).arrayBuffer());
        if (bytes.length !== length) return 0;
        HEAPU8.set(bytes, out);
        return 1;
    } catch (failure) {
        return 0;
    }
});
// clang-format on

static bool
PlatformWebReadShelf(const char *name, long long expected, long long offset, int length, unsigned char *out) {
    if (emscripten_is_main_browser_thread())
        return PlatformWebReadShelfYielding(
                   PLATFORM_WEB_SHELF_NAME, name, (double)expected, (double)offset, length, out
               ) != 0;
    char path[PLATFORM_WEB_PATH_CAP];
    FILE *shelved = PlatformWebShelfPath(name, path, sizeof(path)) ? fopen(path, "rb") : NULL;
    if (!shelved) return false;
    bool read = fseek(shelved, 0, SEEK_END) == 0 && ftell(shelved) == expected &&
                PlatformReadAt(shelved, offset, out, (size_t)length);
    fclose(shelved);
    return read;
}

static bool PlatformWebTakeFromShelf(PlatformWebGameFile *file) {
    char name[PLATFORM_WEB_PATH_CAP];
    if (!__atomic_load_n(&file->shelved, __ATOMIC_ACQUIRE) || file->size == PLATFORM_WEB_SIZE_UNKNOWN ||
        file->size > INT_MAX || !PlatformWebShelfName(file, name, sizeof(name)))
        return false;
    int size = (int)file->size;
    unsigned char *data = malloc(size > 0 ? (size_t)size : 1);
    bool restored =
        data && PlatformWebReadShelf(name, size, 0, size, data) && PlatformWebStoreGameFile(file->path, data, size);
    free(data);
    if (!restored) __atomic_store_n(&file->shelved, 0, __ATOMIC_RELEASE);
    return restored;
}

static bool PlatformWebRangesFromShelf(PlatformWebGameFile *file, PlatformFileRange *ranges, int count) {
    char name[PLATFORM_WEB_PATH_CAP];
    if (!__atomic_load_n(&file->shelved, __ATOMIC_ACQUIRE) || file->size == PLATFORM_WEB_SIZE_UNKNOWN ||
        !PlatformWebShelfName(file, name, sizeof(name)))
        return false;
    bool all_read = true;
    for (int i = 0; i < count && all_read; i++) {
        bool fits = ranges[i].size <= INT_MAX;
        ranges[i].read =
            fits && PlatformWebReadShelf(name, file->size, ranges[i].offset, (int)ranges[i].size, ranges[i].out);
        all_read = ranges[i].read;
    }
    if (!all_read) __atomic_store_n(&file->shelved, 0, __ATOMIC_RELEASE);
    return all_read;
}

static int PlatformWebSpanFromShelf(PlatformWebGameFile *file, PlatformByteSpan span, unsigned char **data, int *size) {
    char name[PLATFORM_WEB_PATH_CAP];
    long long length = span.end - span.start;
    if (!__atomic_load_n(&file->pieces_shelved, __ATOMIC_ACQUIRE) || length > INT_MAX ||
        !PlatformWebShelfPieceName(file, span, name, sizeof(name)))
        return 0;
    unsigned char *piece = malloc(length > 0 ? (size_t)length : 1);
    if (!piece || !PlatformWebReadShelf(name, length, 0, (int)length, piece)) {
        free(piece);
        return 0;
    }
    *data = piece;
    *size = (int)length;
    return PLATFORM_HTTP_PARTIAL_CONTENT;
}

static void
PlatformWebShelveLater(PlatformWebGameFile *file, PlatformByteSpan span, const unsigned char *piece, int size) {
    PlatformWebShelf *shelf = &platform_web_shelf;
    if (!__atomic_load_n(&shelf->open, __ATOMIC_ACQUIRE) || !file->object) return;
    PlatformWebShelfJob *job = calloc(1, sizeof(*job));
    if (!job) return;
    *job = (PlatformWebShelfJob){.file = file, .span = span, .size = size};
    if (piece) {
        job->piece = malloc(size > 0 ? (size_t)size : 1);
        if (!job->piece) {
            free(job);
            return;
        }
        memcpy(job->piece, piece, (size_t)size);
    }
    pthread_mutex_lock(&shelf->lock);
    if (shelf->last)
        shelf->last->next = job;
    else
        shelf->first = job;
    shelf->last = job;
    pthread_cond_signal(&shelf->wake);
    pthread_mutex_unlock(&shelf->lock);
}

static void PlatformWebShelveWholeLater(PlatformWebGameFile *file) {
    PlatformWebShelveLater(file, (PlatformByteSpan){0, 0}, NULL, 0);
}

static bool PlatformWebWriteShelved(const char *target, const PlatformWebShelfJob *job) {
    if (!job->piece) {
        char path[PLATFORM_WEB_PATH_CAP];
        return PlatformWebAbsolutePath(job->file->path, path, sizeof(path)) && PlatformWebCopyFile(path, target);
    }
    FILE *out = fopen(target, "wb");
    if (!out) return false;
    bool written = job->size == 0 || fwrite(job->piece, 1, (size_t)job->size, out) == (size_t)job->size;
    return fclose(out) == 0 && written;
}

static void PlatformWebShelve(const PlatformWebShelfJob *job) {
    if (!job->piece && __atomic_load_n(&job->file->shelved, __ATOMIC_ACQUIRE)) return;
    char name[PLATFORM_WEB_PATH_CAP], target[PLATFORM_WEB_PATH_CAP];
    bool named = job->piece ? PlatformWebShelfPieceName(job->file, job->span, name, sizeof(name))
                            : PlatformWebShelfName(job->file, name, sizeof(name));
    if (!named || !PlatformWebShelfPath(name, target, sizeof(target))) return;
    if (PlatformWebWriteShelved(target, job)) {
        PlatformWebMarkHolders(job->file->object, job->piece ? PLATFORM_WEB_SHELF_PIECE : PLATFORM_WEB_SHELF_WHOLE);
        return;
    }
    remove(target);
}

static void PlatformWebAddName(PlatformWebNames *list, const char *name) {
    if (list->count == list->capacity) {
        int capacity = list->capacity > 0 ? list->capacity * 2 : 64;
        char **grown = realloc(list->names, sizeof(*grown) * (size_t)capacity);
        if (!grown) return;
        list->names = grown;
        list->capacity = capacity;
    }
    char *copy = strdup(name);
    if (copy) list->names[list->count++] = copy;
}

static void PlatformWebFreeNames(PlatformWebNames *list) {
    for (int i = 0; i < list->count; i++) free(list->names[i]);
    free(list->names);
    *list = (PlatformWebNames){0};
}

static void PlatformWebClearStale(PlatformWebShelf *shelf) {
    for (int i = 0; i < shelf->stale.count; i++) {
        char path[PLATFORM_WEB_PATH_CAP];
        if (PlatformWebShelfPath(shelf->stale.names[i], path, sizeof(path))) remove(path);
    }
    PlatformWebFreeNames(&shelf->stale);
}

static void *PlatformWebStockShelf(void *argument) {
    PlatformWebShelf *shelf = argument;
    PlatformWebClearStale(shelf);
    for (;;) {
        pthread_mutex_lock(&shelf->lock);
        while (!shelf->first) pthread_cond_wait(&shelf->wake, &shelf->lock);
        PlatformWebShelfJob *job = shelf->first;
        shelf->first = job->next;
        if (!shelf->first) shelf->last = NULL;
        pthread_mutex_unlock(&shelf->lock);
        PlatformWebShelve(job);
        free(job->piece);
        free(job);
    }
    return NULL;
}

static bool PlatformWebGameFileUrl(const PlatformWebGameFile *file, char *url, size_t capacity) {
    const PlatformWebGameFiles *game = &platform_web_game_files;
    return (size_t)snprintf(url, capacity, "%s%s", game->files_url, file->location) < capacity;
}

static bool PlatformWebLoadGameFile(PlatformWebGameFile *file) {
    if (PlatformWebTakeFromShelf(file)) return true;
    char url[PLATFORM_WEB_URL_CAP];
    if (!PlatformWebGameFileUrl(file, url, sizeof(url))) return false;
    unsigned char *data = NULL;
    int size = 0;
    int status = PlatformWebDownload(url, NULL, &data, &size);
    bool loaded = status >= 200 && status < 300 && PlatformWebStoreGameFile(file->path, data, size);
    free(data);
    if (loaded)
        PlatformWebShelveWholeLater(file);
    else
        fprintf(stderr, "Platform: could not download %s from %s (HTTP %d)\n", file->path, url, status);
    return loaded;
}

static void PlatformWebAwaitOtherDownload(void) {
    if (emscripten_is_main_browser_thread())
        emscripten_sleep(PLATFORM_WEB_JOIN_POLL_MILLISECONDS);
    else
        usleep(PLATFORM_WEB_JOIN_POLL_MILLISECONDS * 1000);
}

static bool PlatformWebGameFileReady(PlatformWebGameFile *file) {
    return __atomic_load_n(&file->state, __ATOMIC_ACQUIRE) == PLATFORM_WEB_FILE_READY;
}

static bool PlatformWebClaimGameFile(PlatformWebGameFile *file) {
    int missing = PLATFORM_WEB_FILE_MISSING;
    return __atomic_compare_exchange_n(
        &file->state, &missing, PLATFORM_WEB_FILE_LOADING, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE
    );
}

static void PlatformWebSettleGameFile(PlatformWebGameFile *file, bool stored) {
    __atomic_store_n(&file->state, stored ? PLATFORM_WEB_FILE_READY : PLATFORM_WEB_FILE_MISSING, __ATOMIC_RELEASE);
}

static bool PlatformWebLoadGameFileOnce(PlatformWebGameFile *file) {
    while (!PlatformWebGameFileReady(file)) {
        if (!PlatformWebClaimGameFile(file)) {
            PlatformWebAwaitOtherDownload();
            continue;
        }
        bool loaded = PlatformWebLoadGameFile(file);
        PlatformWebSettleGameFile(file, loaded);
        return loaded;
    }
    return true;
}

static bool PlatformWebEnsureGameFile(const char *path) {
    PlatformWebGameFile *file = PlatformWebGameFileAt(path);
    return !file || PlatformWebLoadGameFileOnce(file);
}

void PlatformExpectGameFile(const char *path) {
    PlatformWebGameFile *file = PlatformWebGameFileAt(path);
    if (!file || file->size == PLATFORM_WEB_SIZE_UNKNOWN || PlatformWebGameFileReady(file) ||
        __atomic_load_n(&file->shelved, __ATOMIC_ACQUIRE))
        return;
    unsigned int downloaded = __atomic_load_n(&platform_web_downloaded_bytes, __ATOMIC_RELAXED);
    unsigned int expected = __atomic_load_n(&platform_web_expected_bytes, __ATOMIC_RELAXED);
    unsigned int already_counted = expected > downloaded ? expected : downloaded;
    __atomic_store_n(&platform_web_expected_bytes, already_counted + (unsigned int)file->size, __ATOMIC_RELAXED);
}

static bool PlatformWebPrefersWholeFile(PlatformWebGameFile *file, long long span_bytes) {
    bool read_often =
        __atomic_load_n(&file->piecemeal_reads, __ATOMIC_RELAXED) >= PLATFORM_WEB_PIECEMEAL_READS_BEFORE_WHOLE;
    if (file->size == PLATFORM_WEB_SIZE_UNKNOWN) return read_often;
    long long piecemeal = __atomic_load_n(&file->piecemeal_bytes, __ATOMIC_RELAXED);
    return file->size <= PLATFORM_WEB_WHOLE_FILE_BYTES ||
           span_bytes * PLATFORM_PERCENT >= file->size * PLATFORM_WEB_WHOLE_FILE_PERCENT ||
           (read_often && piecemeal * PLATFORM_PERCENT < file->size * PLATFORM_WEB_PIECEMEAL_SHARE_PERCENT);
}

static void PlatformWebKeepWholeFile(PlatformWebGameFile *file, const unsigned char *data, int size) {
    if (!PlatformWebClaimGameFile(file)) return;
    bool stored = PlatformWebStoreGameFile(file->path, data, size);
    PlatformWebSettleGameFile(file, stored);
    if (stored) PlatformWebShelveWholeLater(file);
}

static void
PlatformWebFetchSpan(PlatformWebGameFile *file, PlatformByteSpan span, PlatformFileRange *ranges, int count) {
    char url[PLATFORM_WEB_URL_CAP], range[PLATFORM_WEB_RANGE_HEADER_CAP];
    if (!PlatformWebGameFileUrl(file, url, sizeof(url))) return;
    snprintf(range, sizeof(range), "bytes=%lld-%lld", span.start, span.end - 1);
    unsigned char *data = NULL;
    int size = 0;
    int status = PlatformWebSpanFromShelf(file, span, &data, &size);
    if (!status) {
        status = PlatformWebDownload(url, range, &data, &size);
        if (status == PLATFORM_HTTP_PARTIAL_CONTENT && size == span.end - span.start)
            PlatformWebShelveLater(file, span, data, size);
    }
    bool whole = status == PLATFORM_HTTP_OK, partial = status == PLATFORM_HTTP_PARTIAL_CONTENT;
    if (whole) PlatformWebKeepWholeFile(file, data, size);
    long long covered_start = whole ? 0 : span.start;
    long long covered_end = whole || partial ? covered_start + size : covered_start;
    for (int i = 0; i < count; i++) {
        PlatformFileRange *wanted = &ranges[i];
        if (wanted->read || wanted->offset < covered_start || wanted->offset + (long long)wanted->size > covered_end)
            continue;
        memcpy(wanted->out, data + (wanted->offset - covered_start), wanted->size);
        wanted->read = true;
    }
    free(data);
    if (!whole && !partial)
        fprintf(stderr, "Platform: could not read %s %s from %s (HTTP %d)\n", file->path, range, url, status);
}

bool PlatformReadFileRanges(const char *path, PlatformFileRange *ranges, int count) {
    PlatformWebGameFile *file = PlatformWebGameFileAt(path);
    if (!file || PlatformWebGameFileReady(file)) return PlatformReadLocalRanges(path, ranges, count);
    if (count == 0 || PlatformWebRangesFromShelf(file, ranges, count)) return true;
    PlatformByteSpan *spans = malloc(sizeof(*spans) * (size_t)count);
    if (!spans) return false;
    int span_count = PlatformCoalesceRanges(ranges, count, PLATFORM_WEB_RANGE_GAP_BYTES, spans);
    long long span_bytes = 0;
    for (int i = 0; i < span_count; i++) span_bytes += spans[i].end - spans[i].start;
    bool whole = PlatformWebPrefersWholeFile(file, span_bytes);
    if (!whole) {
        __atomic_fetch_add(&file->piecemeal_reads, 1, __ATOMIC_RELAXED);
        __atomic_fetch_add(&file->piecemeal_bytes, span_bytes, __ATOMIC_RELAXED);
    }
    for (int i = 0; i < count; i++) ranges[i].read = false;
    for (int i = 0; !whole && i < span_count && !PlatformWebGameFileReady(file); i++)
        PlatformWebFetchSpan(file, spans[i], ranges, count);
    free(spans);
    if (whole || PlatformWebGameFileReady(file))
        return PlatformWebLoadGameFileOnce(file) && PlatformReadLocalRanges(path, ranges, count);
    bool all_read = true;
    for (int i = 0; i < count; i++) all_read = all_read && ranges[i].read;
    return all_read;
}

FILE *__real_fopen(const char *path, const char *mode);

FILE *__wrap_fopen(const char *path, const char *mode) {
    if (mode[0] == 'r' && !PlatformWebEnsureGameFile(path)) {
        errno = EIO;
        return NULL;
    }
    return __real_fopen(path, mode);
}

backend_t wasmfs_create_root_dir(void) {
    return PlatformWebRunsInNode() ? wasmfs_create_node_backend(PLATFORM_WEB_NODE_ROOT)
                                   : wasmfs_create_memory_backend();
}

static bool platform_web_saves_mounted;

static bool PlatformWebSavedPath(const char *path, char *out, size_t capacity) {
    if (!platform_web_saves_mounted || !path[0] || strchr(path, '/')) return false;
    return (size_t)snprintf(out, capacity, "%s/%s", PLATFORM_WEB_SAVES_DIR, path) < capacity;
}

typedef struct {
    char path[PLATFORM_WEB_PATH_CAP];
    bool removal;
} PlatformWebSaveChange;

typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t wake;
    PlatformWebSaveChange changes[PLATFORM_WEB_SAVE_QUEUE_CAP];
    int count;
    bool keeper_started;
} PlatformWebSaveQueue;

static PlatformWebSaveQueue platform_web_save_queue = {
    .lock = PTHREAD_MUTEX_INITIALIZER,
    .wake = PTHREAD_COND_INITIALIZER,
};

static void PlatformWebApplySaveChange(const PlatformWebSaveChange *change) {
    char saved[PLATFORM_WEB_PATH_CAP], staged[PLATFORM_WEB_PATH_CAP];
    if (!PlatformWebSavedPath(change->path, saved, sizeof(saved))) return;
    if (change->removal) {
        remove(saved);
        return;
    }
    bool kept = (size_t)snprintf(staged, sizeof(staged), "%s%s", saved, PLATFORM_WEB_STAGED_SUFFIX) < sizeof(staged) &&
                PlatformWebCopyFile(change->path, staged) && rename(staged, saved) == 0;
    if (!kept) fprintf(stderr, "Platform: could not keep %s in browser storage\n", change->path);
}

static void *PlatformWebKeepSaves(void *argument) {
    PlatformWebSaveQueue *queue = argument;
    for (;;) {
        pthread_mutex_lock(&queue->lock);
        while (queue->count == 0) pthread_cond_wait(&queue->wake, &queue->lock);
        PlatformWebSaveChange change = queue->changes[0];
        queue->count--;
        memmove(queue->changes, queue->changes + 1, sizeof(*queue->changes) * (size_t)queue->count);
        pthread_mutex_unlock(&queue->lock);
        PlatformWebApplySaveChange(&change);
    }
    return NULL;
}

static bool PlatformWebSaveQueued(const PlatformWebSaveQueue *queue, const PlatformWebSaveChange *change) {
    for (int i = 0; i < queue->count; i++)
        if (queue->changes[i].removal == change->removal && strcmp(queue->changes[i].path, change->path) == 0)
            return true;
    return false;
}

static void PlatformWebQueueSaveChange(const char *path, bool removal) {
    char saved[PLATFORM_WEB_PATH_CAP];
    if (!PlatformWebSavedPath(path, saved, sizeof(saved))) return;
    PlatformWebSaveChange change = {.removal = removal};
    snprintf(change.path, sizeof(change.path), "%s", path);
    PlatformWebSaveQueue *queue = &platform_web_save_queue;
    pthread_mutex_lock(&queue->lock);
    if (!queue->keeper_started) {
        pthread_t keeper;
        queue->keeper_started = pthread_create(&keeper, NULL, PlatformWebKeepSaves, queue) == 0;
        if (queue->keeper_started) pthread_detach(keeper);
    }
    if (queue->keeper_started && !PlatformWebSaveQueued(queue, &change) && queue->count < PLATFORM_WEB_SAVE_QUEUE_CAP)
        queue->changes[queue->count++] = change;
    else if (!queue->keeper_started || queue->count == PLATFORM_WEB_SAVE_QUEUE_CAP)
        fprintf(stderr, "Platform: could not queue %s for browser storage\n", path);
    pthread_cond_signal(&queue->wake);
    pthread_mutex_unlock(&queue->lock);
}

static bool PlatformWebStagedName(const char *name) {
    size_t length = strlen(name), suffix = strlen(PLATFORM_WEB_STAGED_SUFFIX);
    return length >= suffix && strcmp(name + length - suffix, PLATFORM_WEB_STAGED_SUFFIX) == 0;
}

static int PlatformWebRestoreSaves(void) {
    DIR *directory = opendir(PLATFORM_WEB_SAVES_DIR);
    if (!directory) return 0;
    int restored = 0;
    for (struct dirent *entry = readdir(directory); entry; entry = readdir(directory)) {
        if (entry->d_type != DT_REG || PlatformWebStagedName(entry->d_name)) continue;
        char saved[PLATFORM_WEB_PATH_CAP];
        if ((size_t)snprintf(saved, sizeof(saved), "%s/%s", PLATFORM_WEB_SAVES_DIR, entry->d_name) >= sizeof(saved))
            continue;
        char restored_path[PLATFORM_WEB_PATH_CAP];
        if ((size_t)snprintf(restored_path, sizeof(restored_path), "%s%s", PLATFORM_WEB_ROOT, entry->d_name) >=
            sizeof(restored_path))
            continue;
        restored += PlatformWebCopyFile(saved, restored_path);
    }
    closedir(directory);
    return restored;
}

static void PlatformWebMountSaves(PlatformWebFiles *files) {
    if (!PlatformWebHasOpfs()) return;
    backend_t saves = wasmfs_create_opfs_backend();
    if (!saves || wasmfs_create_directory(PLATFORM_WEB_SAVES_DIR, PLATFORM_WEB_DIRECTORY_MODE, saves) != 0) return;
    platform_web_saves_mounted = true;
    files->restored = PlatformWebRestoreSaves();
}

static PlatformWebShelfItem PlatformWebShelfItemOf(const char *name) {
    if (strlen(name) < PLATFORM_WEB_OBJECT_NAME_LENGTH || !PlatformWebObjectNameAt(name))
        return PLATFORM_WEB_SHELF_STRAY;
    const char *rest = name + PLATFORM_WEB_OBJECT_NAME_LENGTH;
    if (!rest[0]) return PLATFORM_WEB_SHELF_WHOLE;
    long long start = 0, end = 0;
    char tail = 0;
    bool piece = sscanf(rest, ".%lld-%lld%c", &start, &end, &tail) == 2 && start >= 0 && end > start;
    return piece ? PLATFORM_WEB_SHELF_PIECE : PLATFORM_WEB_SHELF_STRAY;
}

static void PlatformWebMarkShelved(const char *name, PlatformWebShelfItem item, PlatformWebShelf *shelf, int *wholes) {
    int holders = 0;
    PlatformWebGameFile **files = PlatformWebFilesHolding(name, &holders);
    bool redundant = item == PLATFORM_WEB_SHELF_PIECE && holders > 0 && files[0]->shelved;
    if (holders == 0 || redundant) {
        PlatformWebAddName(&shelf->stale, name);
        return;
    }
    PlatformWebMarkHolders(name, item);
    *wholes += item == PLATFORM_WEB_SHELF_WHOLE;
}

static int PlatformWebSurveyShelf(PlatformWebShelf *shelf) {
    DIR *directory = opendir(PLATFORM_WEB_SHELF_DIR);
    if (!directory) return 0;
    int wholes = 0;
    PlatformWebNames pieces = {0};
    for (struct dirent *entry = readdir(directory); entry; entry = readdir(directory)) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        PlatformWebShelfItem item = PlatformWebShelfItemOf(entry->d_name);
        if (item == PLATFORM_WEB_SHELF_STRAY)
            PlatformWebAddName(&shelf->stale, entry->d_name);
        else if (item == PLATFORM_WEB_SHELF_WHOLE)
            PlatformWebMarkShelved(entry->d_name, item, shelf, &wholes);
        else
            PlatformWebAddName(&pieces, entry->d_name);
    }
    closedir(directory);
    for (int i = 0; i < pieces.count; i++)
        PlatformWebMarkShelved(pieces.names[i], PLATFORM_WEB_SHELF_PIECE, shelf, &wholes);
    PlatformWebFreeNames(&pieces);
    return wholes;
}

static int PlatformWebOpenShelf(PlatformWebShelf *shelf) {
    if (!platform_web_saves_mounted) return 0;
    if (mkdir(PLATFORM_WEB_SHELF_DIR, PLATFORM_WEB_DIRECTORY_MODE) != 0 && errno != EEXIST) return 0;
    if (!PlatformWebIndexObjects(&platform_web_game_files)) return 0;
    int shelved = PlatformWebSurveyShelf(shelf);
    pthread_t keeper;
    if (pthread_create(&keeper, NULL, PlatformWebStockShelf, shelf) != 0) return 0;
    pthread_detach(keeper);
    __atomic_store_n(&shelf->open, true, __ATOMIC_RELEASE);
    return shelved;
}

static void *PlatformWebPrepare(void *argument) {
    PlatformWebFiles *files = argument;
    PlatformWebMountSaves(files);
    char url[PLATFORM_WEB_URL_CAP];
    snprintf(url, sizeof(url), "%s%s", files->files_url, PLATFORM_WEB_FILE_LIST);
    PlatformHttpRequest request = {
        .method = PLATFORM_HTTP_GET,
        .url = url,
        .timeout_seconds = PLATFORM_WEB_LIST_TIMEOUT_SECONDS,
    };
    PlatformHttpResponse response;
    if (PlatformHttpSend(&request, &response)) {
        snprintf(platform_web_game_files.files_url, sizeof(platform_web_game_files.files_url), "%s", files->files_url);
        files->prepared = response.status == 200 && PlatformWebListGameFiles(&platform_web_game_files, response.body);
        if (!files->prepared) free(response.body);
        if (files->prepared) files->shelved = PlatformWebOpenShelf(&platform_web_shelf);
    }
    __atomic_store_n(&files->finished, 1, __ATOMIC_RELEASE);
    return NULL;
}

static bool PlatformWebFilesUrl(char *out, size_t capacity) {
    const char *chosen = getenv(PLATFORM_WEB_FILES_URL_ENV);
    const char *configured = chosen && chosen[0] ? chosen : HOD_GAME_FILES_URL;
    if (!configured[0]) return PlatformWebPageUrl(out, (int)capacity);
    const char *separator = configured[strlen(configured) - 1] == '/' ? "" : "/";
    return (size_t)snprintf(out, capacity, "%s%s", configured, separator) < capacity;
}

void PlatformJoinThread(pthread_t thread) {
    if (!emscripten_is_main_browser_thread()) {
        pthread_join(thread, NULL);
        return;
    }
    while (pthread_tryjoin_np(thread, NULL) == EBUSY) emscripten_sleep(PLATFORM_WEB_JOIN_POLL_MILLISECONDS);
}

bool PlatformPrepareGameFiles(void) {
    static PlatformWebFiles files;
    if (!PlatformWebFilesUrl(files.files_url, sizeof(files.files_url))) return false;
    PlatformWebShareDownloadCounts(&platform_web_downloaded_bytes, &platform_web_expected_bytes);
    pthread_t thread;
    if (pthread_create(&thread, NULL, PlatformWebPrepare, &files) != 0) return false;
    while (!__atomic_load_n(&files.finished, __ATOMIC_ACQUIRE))
        emscripten_sleep(PLATFORM_WEB_PREPARE_POLL_MILLISECONDS);
    pthread_join(thread, NULL);
    if (!files.prepared) {
        fprintf(stderr, "Platform: could not prepare the game files from %s\n", files.files_url);
        return false;
    }
    printf(
        "Platform: exposed %d game files listed in %s%s, restored %d saved files, %d game files kept in the browser\n",
        platform_web_game_files.count,
        files.files_url,
        PLATFORM_WEB_FILE_LIST,
        files.restored,
        files.shelved
    );
    return chdir(PLATFORM_WEB_ROOT) == 0;
}

#elif defined(__ANDROID__)
#include "platform_android.c"
#else
bool PlatformPrepareGameFiles(void) {
    return true;
}

void PlatformJoinThread(pthread_t thread) {
    pthread_join(thread, NULL);
}

typedef struct {
    CURLcode (*global_init)(long flags);
    CURL *(*easy_init)(void);
    CURLcode (*easy_setopt)(CURL *handle, CURLoption option, ...);
    CURLcode (*easy_perform)(CURL *handle);
    CURLcode (*easy_getinfo)(CURL *handle, CURLINFO info, ...);
    void (*easy_reset)(CURL *handle);
    void (*easy_cleanup)(CURL *handle);
    struct curl_slist *(*slist_append)(struct curl_slist *list, const char *text);
    void (*slist_free_all)(struct curl_slist *list);
    bool ready;
} PlatformCurl;

typedef struct {
    FILE *file;
    long long offset;
    PlatformDownloadProgress progress;
    void *context;
    bool cancelled;
    bool write_failed;
    bool disk_full;
} PlatformTransferState;

typedef struct {
    pthread_mutex_t lock;
    CURL *idle;
} PlatformCurlSlot;

static PlatformCurl platform_curl;
static pthread_once_t platform_curl_once = PTHREAD_ONCE_INIT;
static PlatformCurlSlot platform_api_curl = {.lock = PTHREAD_MUTEX_INITIALIZER};
static PlatformCurlSlot platform_download_curl = {.lock = PTHREAD_MUTEX_INITIALIZER};

static void *PlatformCurlSymbol(void *library, const char *name) {
    return dlsym(library, name);
}

static void PlatformCurlSurviveWritesToClosedConnections(void) {
    signal(SIGPIPE, SIG_IGN);
}

static void PlatformCurlLoad(void) {
    PlatformCurlSurviveWritesToClosedConnections();
    void *library = NULL;
    size_t candidates = sizeof(platform_curl_libraries) / sizeof(platform_curl_libraries[0]);
    for (size_t i = 0; !library && i < candidates; i++)
        library = dlopen(platform_curl_libraries[i], RTLD_NOW | RTLD_LOCAL);
    if (!library) return;
    *(void **)&platform_curl.global_init = PlatformCurlSymbol(library, "curl_global_init");
    *(void **)&platform_curl.easy_init = PlatformCurlSymbol(library, "curl_easy_init");
    *(void **)&platform_curl.easy_setopt = PlatformCurlSymbol(library, "curl_easy_setopt");
    *(void **)&platform_curl.easy_perform = PlatformCurlSymbol(library, "curl_easy_perform");
    *(void **)&platform_curl.easy_getinfo = PlatformCurlSymbol(library, "curl_easy_getinfo");
    *(void **)&platform_curl.easy_reset = PlatformCurlSymbol(library, "curl_easy_reset");
    *(void **)&platform_curl.easy_cleanup = PlatformCurlSymbol(library, "curl_easy_cleanup");
    *(void **)&platform_curl.slist_append = PlatformCurlSymbol(library, "curl_slist_append");
    *(void **)&platform_curl.slist_free_all = PlatformCurlSymbol(library, "curl_slist_free_all");
    bool resolved = platform_curl.global_init && platform_curl.easy_init && platform_curl.easy_setopt &&
                    platform_curl.easy_perform && platform_curl.easy_getinfo && platform_curl.easy_reset &&
                    platform_curl.easy_cleanup && platform_curl.slist_append && platform_curl.slist_free_all;
    platform_curl.ready = resolved && platform_curl.global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK;
}

static CURL *PlatformCurlTakeIdle(PlatformCurlSlot *slot) {
    pthread_mutex_lock(&slot->lock);
    CURL *idle = slot->idle;
    slot->idle = NULL;
    pthread_mutex_unlock(&slot->lock);
    return idle;
}

static CURL *PlatformCurlBorrow(PlatformCurlSlot *slot) {
    CURL *connected = PlatformCurlTakeIdle(slot);
    return connected ? connected : platform_curl.easy_init();
}

static void PlatformCurlCloseIdle(PlatformCurlSlot *slot) {
    CURL *idle = PlatformCurlTakeIdle(slot);
    if (idle) platform_curl.easy_cleanup(idle);
}

static void PlatformCloseConnectionsTheNextProgramWouldInherit(void) {
    PlatformCurlCloseIdle(&platform_api_curl);
    PlatformCurlCloseIdle(&platform_download_curl);
}

static void PlatformCurlKeepConnected(PlatformCurlSlot *slot, CURL *curl) {
    platform_curl.easy_reset(curl);
    pthread_mutex_lock(&slot->lock);
    CURL *surplus = slot->idle;
    slot->idle = curl;
    pthread_mutex_unlock(&slot->lock);
    if (surplus) platform_curl.easy_cleanup(surplus);
}

static void PlatformCurlFinish(PlatformCurlSlot *slot, CURL *curl, CURLcode code) {
    if (code == CURLE_OK)
        PlatformCurlKeepConnected(slot, curl);
    else
        platform_curl.easy_cleanup(curl);
}

static size_t PlatformTransferWrite(char *data, size_t size, size_t count, void *user) {
    PlatformTransferState *transfer = user;
    size_t length = size * count;
    if (fwrite(data, 1, length, transfer->file) == length) return length;
    transfer->write_failed = true;
    transfer->disk_full = PlatformDiskFull();
    return 0;
}

static int PlatformTransferProgress(
    void *user, curl_off_t expected, curl_off_t received, curl_off_t upload_expected, curl_off_t uploaded
) {
    (void)expected;
    (void)upload_expected;
    (void)uploaded;
    PlatformTransferState *transfer = user;
    if (!transfer->progress || transfer->progress(transfer->context, transfer->offset + (long long)received)) return 0;
    transfer->cancelled = true;
    return 1;
}

static long long PlatformFileBytes(const char *path) {
    struct stat info;
    return stat(path, &info) == 0 ? (long long)info.st_size : 0;
}

static bool PlatformResumeRejected(CURLcode code, long status) {
    return code == CURLE_RANGE_ERROR || code == CURLE_BAD_DOWNLOAD_RESUME ||
           (code == CURLE_HTTP_RETURNED_ERROR && status == PLATFORM_HTTP_RANGE_NOT_SATISFIABLE);
}

static PlatformDownloadResult PlatformTransfer(
    const char *url,
    const char *path,
    long long offset,
    PlatformDownloadProgress progress,
    void *context,
    bool *resume_rejected
) {
    PlatformTransferState transfer = {.offset = offset, .progress = progress, .context = context};
    transfer.file = fopen(path, offset > 0 ? "ab" : "wb");
    if (!transfer.file) return PLATFORM_DOWNLOAD_FILE_ERROR;
    CURL *curl = PlatformCurlBorrow(&platform_download_curl);
    if (!curl) {
        fclose(transfer.file);
        return PLATFORM_DOWNLOAD_UNAVAILABLE;
    }
    platform_curl.easy_setopt(curl, CURLOPT_URL, url);
    platform_curl.easy_setopt(curl, CURLOPT_USERAGENT, PLATFORM_DOWNLOAD_USER_AGENT);
    platform_curl.easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    platform_curl.easy_setopt(curl, CURLOPT_MAXREDIRS, PLATFORM_DOWNLOAD_MAX_REDIRECTS);
    platform_curl.easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
    platform_curl.easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    platform_curl.easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, PLATFORM_DOWNLOAD_CONNECT_TIMEOUT_SECONDS);
    platform_curl.easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, PLATFORM_DOWNLOAD_STALL_BYTES_PER_SECOND);
    platform_curl.easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, PLATFORM_DOWNLOAD_STALL_SECONDS);
    platform_curl.easy_setopt(curl, CURLOPT_WRITEFUNCTION, PlatformTransferWrite);
    platform_curl.easy_setopt(curl, CURLOPT_WRITEDATA, &transfer);
    platform_curl.easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
    platform_curl.easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, PlatformTransferProgress);
    platform_curl.easy_setopt(curl, CURLOPT_XFERINFODATA, &transfer);
    if (offset > 0) platform_curl.easy_setopt(curl, CURLOPT_RESUME_FROM_LARGE, (curl_off_t)offset);
    CURLcode code = platform_curl.easy_perform(curl);
    long status = 0;
    platform_curl.easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    PlatformCurlFinish(&platform_download_curl, curl, code);
    if (fclose(transfer.file) != 0) transfer.write_failed = true;

    if (transfer.cancelled) return PLATFORM_DOWNLOAD_CANCELLED;
    if (transfer.disk_full) return PLATFORM_DOWNLOAD_DISK_FULL;
    if (transfer.write_failed) return PLATFORM_DOWNLOAD_FILE_ERROR;
    if (code == CURLE_OK) return PLATFORM_DOWNLOAD_OK;
    if (offset > 0 && PlatformResumeRejected(code, status)) *resume_rejected = true;
    return code == CURLE_HTTP_RETURNED_ERROR ? PLATFORM_DOWNLOAD_SERVER_ERROR : PLATFORM_DOWNLOAD_NETWORK_ERROR;
}

PlatformDownloadResult
PlatformDownload(const char *url, const char *path, bool resume, PlatformDownloadProgress progress, void *context) {
    pthread_once(&platform_curl_once, PlatformCurlLoad);
    if (!platform_curl.ready) return PLATFORM_DOWNLOAD_UNAVAILABLE;
    bool resume_rejected = false;
    long long offset = resume ? PlatformFileBytes(path) : 0;
    PlatformDownloadResult result = PlatformTransfer(url, path, offset, progress, context, &resume_rejected);
    if (resume_rejected) result = PlatformTransfer(url, path, 0, progress, context, &resume_rejected);
    return result;
}

typedef struct {
    char *body;
    size_t length;
    size_t capacity;
    bool failed;
    const char *header_name;
    char header_value[PLATFORM_HTTP_HEADER_VALUE_CAP];
} PlatformHttpReply;

static size_t PlatformHttpCollectBody(char *data, size_t size, size_t count, void *user) {
    PlatformHttpReply *reply = user;
    size_t length = size * count;
    size_t needed = reply->length + length + 1;
    if (needed > reply->capacity) {
        size_t capacity = reply->capacity ? reply->capacity : PLATFORM_HTTP_BODY_INITIAL_BYTES;
        while (capacity < needed) capacity *= 2;
        char *grown = realloc(reply->body, capacity);
        if (!grown) {
            reply->failed = true;
            return 0;
        }
        reply->body = grown;
        reply->capacity = capacity;
    }
    memcpy(reply->body + reply->length, data, length);
    reply->length += length;
    reply->body[reply->length] = '\0';
    return length;
}

static size_t PlatformHttpCollectHeader(char *data, size_t size, size_t count, void *user) {
    PlatformHttpReply *reply = user;
    size_t length = size * count;
    size_t name_length = reply->header_name ? strlen(reply->header_name) : 0;
    bool wanted = name_length > 0 && length > name_length && data[name_length] == ':' &&
                  strncasecmp(data, reply->header_name, name_length) == 0;
    if (!wanted) return length;
    const char *value = data + name_length + 1, *end = data + length;
    while (value < end && isspace((unsigned char)*value)) value++;
    while (end > value && isspace((unsigned char)end[-1])) end--;
    size_t value_length = (size_t)(end - value);
    if (value_length >= sizeof(reply->header_value)) value_length = sizeof(reply->header_value) - 1;
    memcpy(reply->header_value, value, value_length);
    reply->header_value[value_length] = '\0';
    return length;
}

static struct curl_slist *PlatformHttpHeaderList(const PlatformHttpRequest *request) {
    struct curl_slist *headers = platform_curl.slist_append(NULL, PLATFORM_HTTP_NO_EXPECT_HEADER);
    for (int i = 0; headers && i < request->header_count; i++) {
        struct curl_slist *appended = platform_curl.slist_append(headers, request->headers[i]);
        if (!appended) platform_curl.slist_free_all(headers);
        headers = appended;
    }
    return headers;
}

bool PlatformHttpSend(const PlatformHttpRequest *request, PlatformHttpResponse *response) {
    *response = (PlatformHttpResponse){0};
    pthread_once(&platform_curl_once, PlatformCurlLoad);
    if (!platform_curl.ready) return false;
    struct curl_slist *headers = PlatformHttpHeaderList(request);
    CURL *curl = headers ? PlatformCurlBorrow(&platform_api_curl) : NULL;
    if (!curl) {
        if (headers) platform_curl.slist_free_all(headers);
        return false;
    }
    PlatformHttpReply reply = {.header_name = request->reply_header};
    long timeout = (long)request->timeout_seconds;
    platform_curl.easy_setopt(curl, CURLOPT_URL, request->url);
    platform_curl.easy_setopt(curl, CURLOPT_CUSTOMREQUEST, request->method);
    platform_curl.easy_setopt(curl, CURLOPT_USERAGENT, PLATFORM_DOWNLOAD_USER_AGENT);
    platform_curl.easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    platform_curl.easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, timeout);
    platform_curl.easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, PLATFORM_HTTP_STALL_BYTES_PER_SECOND);
    platform_curl.easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, timeout);
    platform_curl.easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    platform_curl.easy_setopt(curl, CURLOPT_WRITEFUNCTION, PlatformHttpCollectBody);
    platform_curl.easy_setopt(curl, CURLOPT_WRITEDATA, &reply);
    platform_curl.easy_setopt(curl, CURLOPT_HEADERFUNCTION, PlatformHttpCollectHeader);
    platform_curl.easy_setopt(curl, CURLOPT_HEADERDATA, &reply);
    if (request->body || strcmp(request->method, PLATFORM_HTTP_GET) != 0) {
        const char *body = request->body ? request->body : "";
        platform_curl.easy_setopt(curl, CURLOPT_POSTFIELDS, body);
        platform_curl.easy_setopt(curl, CURLOPT_POSTFIELDSIZE_LARGE, (curl_off_t)strlen(body));
    }
    CURLcode code = platform_curl.easy_perform(curl);
    long status = 0;
    platform_curl.easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    PlatformCurlFinish(&platform_api_curl, curl, code);
    platform_curl.slist_free_all(headers);
    if (code != CURLE_OK || reply.failed) {
        free(reply.body);
        return false;
    }
    response->body = reply.body ? reply.body : calloc(1, 1);
    response->status = (int)status;
    memcpy(response->reply_header_value, reply.header_value, sizeof(reply.header_value));
    return response->body != NULL;
}
#endif

#ifndef __ANDROID__
bool PlatformUserDataDirectory(const char *app_name, char *out, size_t capacity) {
    const char *xdg = getenv(PLATFORM_XDG_DATA_ENV);
    const char *home = getenv(PLATFORM_HOME_ENV);
    int length = -1;
#ifndef __APPLE__
    if (xdg && xdg[0] == '/') length = snprintf(out, capacity, "%s/%s", xdg, app_name);
#else
    (void)xdg;
#endif
    if (length < 0 && home && home[0])
        length = snprintf(out, capacity, "%s/%s/%s", home, PLATFORM_USER_DATA_SUFFIX, app_name);
    return length > 0 && (size_t)length < capacity;
}
#endif

bool PlatformCompactDataDirectory(const char *compact_name, char *out, size_t capacity) {
    (void)compact_name;
    (void)out;
    (void)capacity;
    return false;
}

bool PlatformMakeDirectory(const char *path) {
    return mkdir(path, PLATFORM_DIRECTORY_MODE) == 0 || errno == EEXIST;
}

bool PlatformMoveEntry(const char *source, const char *target) {
    return rename(source, target) == 0;
}

bool PlatformDiskFull(void) {
    return errno == ENOSPC || errno == EDQUOT;
}

long PlatformLastFailure(void) {
    return (long)errno;
}

void PlatformKeepLog(const char *path) {
    (void)path;
}

#ifdef __APPLE__
static const char *const platform_fallback_fonts[] = {
    "/System/Library/Fonts/Hiragino Sans GB.ttc",
    "/System/Library/Fonts/STHeiti Medium.ttc",
    "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
    "/Library/Fonts/Arial Unicode.ttf",
    "/System/Library/Fonts/Supplemental/Songti.ttc",
    "/System/Library/Fonts/AppleSDGothicNeo.ttc",
};
#elif !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
static const char *const platform_fallback_fonts[] = {
    "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
    "/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc",
    "/usr/share/fonts/google-noto-cjk/NotoSansCJK-Regular.ttc",
    "/usr/share/fonts/opentype/noto/NotoSerifCJK-Regular.ttc",
    "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
    "/usr/share/fonts/wenquanyi/wqy-microhei/wqy-microhei.ttc",
    "/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc",
    "/usr/share/fonts/truetype/droid/DroidSansFallbackFull.ttf",
    "/usr/share/fonts/truetype/arphic/uming.ttc",
};
#endif

#ifdef __EMSCRIPTEN__
int PlatformFallbackFonts(char paths[][PLATFORM_FONT_PATH_CAP], int capacity) {
    (void)paths;
    (void)capacity;
    return 0;
}

#define PLATFORM_WEB_TRADITIONAL_CHINESE "zh-hant"
#define PLATFORM_WEB_TRADITIONAL_FAMILIES                                                                              \
    "'PingFang TC', 'Microsoft JhengHei', 'Noto Sans TC', 'Noto Sans CJK TC', 'Source Han Sans TC', sans-serif"
#define PLATFORM_WEB_SIMPLIFIED_FAMILIES                                                                               \
    "'PingFang SC', 'Microsoft YaHei', 'Noto Sans SC', 'Noto Sans CJK SC', 'Source Han Sans SC', sans-serif"

_Static_assert(sizeof(PlatformGlyph) == 6 * sizeof(int), "PlatformWebDrawGlyphs writes six ints a glyph");

// clang-format off
EM_JS(unsigned char *, PlatformWebDrawGlyphs,
      (const int *codepoints, int count, int em_pixels, const char *families, PlatformGlyph *glyphs), {
    var margin = Math.ceil(em_pixels / 2), side = em_pixels + margin * 2, baseline = margin + em_pixels;
    var canvas = document.createElement("canvas");
    canvas.width = canvas.height = side;
    var pen = canvas.getContext("2d", { willReadFrequently: true });
    if (!pen) return 0;
    pen.font = em_pixels + "px " + UTF8ToString(families);
    pen.fillStyle = "#fff";
    var pieces = [], total = 0;
    for (var i = 0; i < count; i++) {
        var text = String.fromCodePoint(HEAP32[(codepoints >> 2) + i]);
        pen.clearRect(0, 0, side, side);
        pen.fillText(text, margin, baseline);
        var pixels = pen.getImageData(0, 0, side, side).data;
        var left = side, right = -1, top = side, bottom = -1;
        for (var y = 0; y < side; y++)
            for (var x = 0; x < side; x++)
                if (pixels[(y * side + x) * 4 + 3]) {
                    left = Math.min(left, x);
                    right = Math.max(right, x);
                    top = Math.min(top, y);
                    bottom = Math.max(bottom, y);
                }
        if (right < 0) left = right = margin, top = bottom = baseline;
        var width = right - left + 1, height = bottom - top + 1, coverage = new Uint8Array(width * height);
        for (var row = 0; row < height; row++)
            for (var column = 0; column < width; column++)
                coverage[row * width + column] = pixels[((top + row) * side + left + column) * 4 + 3];
        var advance = Math.round(pen.measureText(text).width);
        HEAP32.set([total, width, height, left - margin, baseline - top, advance], (glyphs >> 2) + i * 6);
        pieces.push(coverage);
        total += coverage.length;
    }
    var all = _malloc(total);
    if (!all) return 0;
    var at = all;
    pieces.forEach(function (coverage) {
        HEAPU8.set(coverage, at);
        at += coverage.length;
    });
    return all;
});
// clang-format on

unsigned char *
PlatformSystemGlyphs(const int *codepoints, int count, int em_pixels, const char *language, PlatformGlyph *glyphs) {
    bool traditional = strcmp(language, PLATFORM_WEB_TRADITIONAL_CHINESE) == 0;
    const char *families = traditional ? PLATFORM_WEB_TRADITIONAL_FAMILIES : PLATFORM_WEB_SIMPLIFIED_FAMILIES;
    return PlatformWebDrawGlyphs(codepoints, count, em_pixels, families, glyphs);
}
#elif !defined(__ANDROID__)
int PlatformFallbackFonts(char paths[][PLATFORM_FONT_PATH_CAP], int capacity) {
    int count = 0;
    for (size_t i = 0; i < sizeof(platform_fallback_fonts) / sizeof(platform_fallback_fonts[0]) && count < capacity;
         i++)
        snprintf(paths[count++], PLATFORM_FONT_PATH_CAP, "%s", platform_fallback_fonts[i]);
    return count;
}

unsigned char *
PlatformSystemGlyphs(const int *codepoints, int count, int em_pixels, const char *language, PlatformGlyph *glyphs) {
    (void)codepoints;
    (void)count;
    (void)em_pixels;
    (void)language;
    (void)glyphs;
    return NULL;
}
#endif

#ifdef __APPLE__
bool PlatformPreferredLanguage(char *out, size_t capacity) {
    CFArrayRef languages = CFLocaleCopyPreferredLanguages();
    if (!languages) return false;
    bool found =
        CFArrayGetCount(languages) > 0 &&
        CFStringGetCString(CFArrayGetValueAtIndex(languages, 0), out, (CFIndex)capacity, kCFStringEncodingUTF8);
    CFRelease(languages);
    return found;
}
#elif !defined(__ANDROID__)
static const char *const platform_language_variables[] = {"LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG"};

bool PlatformPreferredLanguage(char *out, size_t capacity) {
    for (size_t i = 0; i < sizeof(platform_language_variables) / sizeof(platform_language_variables[0]); i++) {
        const char *value = getenv(platform_language_variables[i]);
        if (!value || !value[0] || !strcmp(value, "C") || !strcmp(value, "POSIX")) continue;
        int length = snprintf(out, capacity, "%s", value);
        return length > 0 && (size_t)length < capacity;
    }
    return false;
}
#endif

#ifdef __APPLE__
#include <objc/message.h>
#include <objc/runtime.h>

#define PLATFORM_COCOA_FULLSCREEN_STYLE_MASK (1ul << 14)

bool PlatformNativeFullscreen(void *window) {
    unsigned long style = ((unsigned long (*)(id, SEL))objc_msgSend)((id)window, sel_registerName("styleMask"));
    return (style & PLATFORM_COCOA_FULLSCREEN_STYLE_MASK) != 0;
}

void PlatformToggleNativeFullscreen(void *window) {
    ((void (*)(id, SEL, id))objc_msgSend)((id)window, sel_registerName("toggleFullScreen:"), nil);
}

void PlatformHideApplication(void) {
    id application =
        ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("NSApplication"), sel_registerName("sharedApplication"));
    ((void (*)(id, SEL, id))objc_msgSend)(application, sel_registerName("hide:"), nil);
}
#endif

bool PlatformReadAt(FILE *file, long long offset, void *out, size_t size) {
    return pread(fileno(file), out, size, (off_t)offset) == (ssize_t)size;
}

#ifdef __EMSCRIPTEN__
bool PlatformReplaceFile(const char *source, const char *target) {
    if (rename(source, target) != 0) return false;
    PlatformWebQueueSaveChange(target, false);
    return true;
}

bool PlatformRemoveFile(const char *path) {
    PlatformWebQueueSaveChange(path, true);
    return remove(path) == 0;
}
#else
bool PlatformReplaceFile(const char *source, const char *target) {
    return rename(source, target) == 0;
}

bool PlatformRemoveFile(const char *path) {
    return remove(path) == 0;
}
#endif

#ifdef __EMSCRIPTEN__
int PlatformProcessorCount(void) {
    int count = emscripten_num_logical_cores();
    return count < 1 ? 1 : count < PLATFORM_WEB_PROCESSOR_CAP ? count : PLATFORM_WEB_PROCESSOR_CAP;
}
#else
int PlatformProcessorCount(void) {
    long count = sysconf(_SC_NPROCESSORS_ONLN);
    return count > 0 ? (int)count : 1;
}
#endif

time_t PlatformTimeFromUtc(struct tm *utc) {
    return timegm(utc);
}

bool PlatformMakeExecutable(const char *path) {
    return chmod(path, PLATFORM_EXECUTABLE_MODE) == 0;
}

bool PlatformRemoveTree(const char *path) {
    struct stat info;
    if (lstat(path, &info) != 0) return errno == ENOENT;
    if (!S_ISDIR(info.st_mode)) return unlink(path) == 0;
    DIR *directory = opendir(path);
    if (!directory) return false;
    bool emptied = true;
    for (struct dirent *entry = readdir(directory); entry; entry = readdir(directory)) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        char child[PLATFORM_PATH_CAP];
        bool named = (size_t)snprintf(child, sizeof(child), "%s/%s", path, entry->d_name) < sizeof(child);
        emptied = named && PlatformRemoveTree(child) && emptied;
    }
    closedir(directory);
    return rmdir(path) == 0 && emptied;
}

#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
bool PlatformStartProgram(const char *executable) {
    (void)executable;
    return false;
}

bool PlatformContinueAs(const char *executable) {
    (void)executable;
    return false;
}
#else
bool PlatformStartProgram(const char *executable) {
    PlatformCloseConnectionsTheNextProgramWouldInherit();
    char *arguments[] = {(char *)executable, NULL};
    pid_t child;
    return posix_spawn(&child, executable, NULL, NULL, arguments, environ) == 0;
}

bool PlatformContinueAs(const char *executable) {
    PlatformCloseConnectionsTheNextProgramWouldInherit();
    char *arguments[] = {(char *)executable, NULL};
    execv(executable, arguments);
    return false;
}
#endif
#endif
