#ifndef HOD_PLATFORM_H
#define HOD_PLATFORM_H

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

#define PLATFORM_HTTP_HEADER_VALUE_CAP 64
#define PLATFORM_FONT_PATH_CAP 512

typedef enum {
    PLATFORM_DOWNLOAD_OK,
    PLATFORM_DOWNLOAD_UNAVAILABLE,
    PLATFORM_DOWNLOAD_NETWORK_ERROR,
    PLATFORM_DOWNLOAD_SERVER_ERROR,
    PLATFORM_DOWNLOAD_FILE_ERROR,
    PLATFORM_DOWNLOAD_DISK_FULL,
    PLATFORM_DOWNLOAD_CANCELLED,
} PlatformDownloadResult;

typedef bool (*PlatformDownloadProgress)(void *context, long long file_bytes);

typedef struct {
    const char *method;
    const char *url;
    const char *const *headers;
    int header_count;
    const char *body;
    int timeout_seconds;
    const char *reply_header;
} PlatformHttpRequest;

typedef struct {
    int status;
    char *body;
    char reply_header_value[PLATFORM_HTTP_HEADER_VALUE_CAP];
} PlatformHttpResponse;

typedef struct {
    long long offset;
    size_t size;
    void *out;
    bool read;
} PlatformFileRange;

typedef struct {
    long long start;
    long long end;
} PlatformByteSpan;

bool PlatformPrepareGameFiles(void);
void PlatformJoinThread(pthread_t thread);
bool PlatformHttpSend(const PlatformHttpRequest *request, PlatformHttpResponse *response);
bool PlatformReadAt(FILE *file, long long offset, void *out, size_t size);
bool PlatformReadFileRanges(const char *path, PlatformFileRange *ranges, int count);
void PlatformExpectGameFile(const char *path);

typedef struct {
    int first_pixel;
    int width;
    int height;
    int left;
    int above_baseline;
    int advance;
} PlatformGlyph;

int PlatformCoalesceRanges(const PlatformFileRange *ranges, int count, long long gap, PlatformByteSpan *spans);
bool PlatformReplaceFile(const char *source, const char *target);
bool PlatformRemoveFile(const char *path);
int PlatformProcessorCount(void);
time_t PlatformTimeFromUtc(struct tm *utc);
PlatformDownloadResult PlatformDownload(
    const char *url, const char *path, bool resume, PlatformDownloadProgress progress, void *context
);
bool PlatformUserDataDirectory(const char *app_name, char *out, size_t capacity);
bool PlatformCompactDataDirectory(const char *compact_name, char *out, size_t capacity);
bool PlatformMakeDirectory(const char *path);
bool PlatformMoveEntry(const char *source, const char *target);
bool PlatformDiskFull(void);
long PlatformLastFailure(void);
void PlatformKeepLog(const char *path);
bool PlatformPreferredLanguage(char *out, size_t capacity);
int PlatformFallbackFonts(char paths[][PLATFORM_FONT_PATH_CAP], int capacity);
unsigned char *
PlatformSystemGlyphs(const int *codepoints, int count, int em_pixels, const char *language, PlatformGlyph *glyphs);
bool PlatformMakeExecutable(const char *path);
bool PlatformRemoveTree(const char *path);
bool PlatformStartProgram(const char *executable);
bool PlatformContinueAs(const char *executable);

#ifdef __ANDROID__
#define PLATFORM_TEXT_BAR_CAP 1024
#define PLATFORM_TEXT_BAR_OTHER_FIELD (-1)

typedef struct {
    const char *text;
    const char *hint;
    int seen_revision;
    bool masked;
    bool digits_only;
    bool prose;
} PlatformTextBar;

typedef enum {
    PLATFORM_TEXT_BAR_OPEN,
    PLATFORM_TEXT_BAR_SUBMITTED,
    PLATFORM_TEXT_BAR_DISMISSED,
} PlatformTextBarEnd;

void PlatformSendToBack(void);
void PlatformTextBarShow(const PlatformTextBar *bar);
void PlatformTextBarHide(void);
bool PlatformTextBarTyped(char *out, size_t capacity, int *seen_revision);
PlatformTextBarEnd PlatformTextBarTakeEnd(void);
#endif

#ifdef __APPLE__
bool PlatformNativeFullscreen(void *window);
void PlatformToggleNativeFullscreen(void *window);
void PlatformHideApplication(void);
#endif

#endif
