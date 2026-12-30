#define WINDOW_MONITOR_SHARE_LIMIT 0.8f
#define WINDOW_TEXT_FIELD_CAP 16
#define WINDOW_TYPED_TEXT_CAP 1024

static unsigned window_frame_number = 0;

typedef struct {
    Rectangle page_box;
    const void *id;
    const char *text;
    const char *hint;
    bool focused;
    bool masked;
    bool digits_only;
    bool prose;
    int max_runes;
} WindowTextField;

typedef enum {
    WINDOW_TYPING_GOES_ON,
    WINDOW_TYPING_SUBMITTED,
    WINDOW_TYPING_DISMISSED,
} WindowTypingEnd;

#if defined(__APPLE__)
#define WINDOW_PIXEL_DENSITY_FLAGS FLAG_WINDOW_HIGHDPI

static void WindowFitToDisplay(void) {
}

static bool WindowFullscreen(void) {
    return PlatformNativeFullscreen(GetWindowHandle());
}

static void WindowSetFullscreen(bool fullscreen) {
    if (WindowFullscreen() != fullscreen) PlatformToggleNativeFullscreen(GetWindowHandle());
}

static void WindowSendToBack(void) {
    PlatformHideApplication();
}
#elif defined(__ANDROID__)
#include "window_android.c"
#else
#define WINDOW_PIXEL_DENSITY_FLAGS 0

#ifdef __EMSCRIPTEN__
#include <GLES3/gl3.h>
#include <emscripten/em_js.h>
#include <emscripten/html5.h>

#define WINDOW_RESIZE_FLAGS 0
#define WINDOW_SAMPLING_FLAGS 0
#define WINDOW_PAGE_DENSITY_LIMIT 3.0
#define WINDOW_FRAME_SAMPLES 4
#define WINDOW_MILLISECONDS_PER_SECOND 1000.0
#define WINDOW_FRAME_LIMIT_SLACK_MILLISECONDS 4.0
#define WINDOW_HIDDEN_PAGE_FRAME_MILLISECONDS 100
#define WINDOW_LOADER_ART_FORMAT ".png"

typedef struct {
    GLuint framebuffer;
    GLuint color;
    GLuint depth;
    int width;
    int height;
} WindowFrame;

static WindowFrame window_frame;
static double window_frame_interval_milliseconds;
static bool window_loader_wanted;
static bool window_progress_drawn;
static WindowTextField window_text_fields[WINDOW_TEXT_FIELD_CAP];
static int window_text_field_count;
static unsigned int window_typed_sequence;

// clang-format off
EM_JS(int, WindowPageTurned, (void), { return Module.hodPageTurned ? 1 : 0; });
EM_JS(int, WindowPageWidth, (void), { return Module.canvas.clientWidth; });
EM_JS(int, WindowPageHeight, (void), { return Module.canvas.clientHeight; });
EM_JS(double, WindowPageDensity, (void), { return window.devicePixelRatio || 1; });
EM_JS(void, WindowPagePublishLoader, (int wanted, int progress_drawn), {
    Module.hodLoaderWanted = wanted !== 0;
    Module.hodProgressDrawn = progress_drawn !== 0;
});

EM_JS(void, WindowPagePublishTextFields,
      (const float *boxes, int count, int focused, double field, const char *text, int masked, int digits_only,
       int max_runes, double applied), {
    if (typeof Module.hodShowTextFields !== "function") return;
    var flat = Array.from(HEAPF32.subarray(boxes >> 2, (boxes >> 2) + count * 4));
    var shown = focused >= 0 ? UTF8ToString(text) : "";
    Module.hodShowTextFields(flat, focused, field, shown, masked !== 0, digits_only !== 0, max_runes, applied);
});

EM_JS(int, WindowPageTypedText, (double field, char *out, int capacity, unsigned int *sequence), {
    var typed = Module.hodTypedText;
    if (!typed || typed.field !== field || typed.sequence === HEAPU32[sequence >> 2]) return 0;
    HEAPU32[sequence >> 2] = typed.sequence;
    stringToUTF8(typed.text, out, capacity);
    return 1;
});

EM_JS(void, WindowPageLoaderArt, (const unsigned char *png, int size), {
    if (typeof Module.hodSetLoaderArt !== "function") return;
    Module.hodSetLoaderArt(new Blob([HEAPU8.slice(png, png + size)], { type: "image/png" }));
});

EM_ASYNC_JS(void, WindowAwaitPageFrame, (double interval, double slack, int hidden_page_wait), {
    await new Promise(function (resolve) {
        var frame = 0, fallback = 0;
        function show(time) {
            cancelAnimationFrame(frame);
            clearTimeout(fallback);
            Module.hodFrameShown = time;
            resolve();
        }
        function tick(time) {
            if (time - (Module.hodFrameShown || 0) + slack < interval) frame = requestAnimationFrame(tick);
            else show(time);
        }
        frame = requestAnimationFrame(tick);
        fallback = setTimeout(function () { show(performance.now()); }, hidden_page_wait);
    });
});
// clang-format on

bool __wrap_WindowShouldClose(void) {
    WindowAwaitPageFrame(
        window_frame_interval_milliseconds, WINDOW_FRAME_LIMIT_SLACK_MILLISECONDS, WINDOW_HIDDEN_PAGE_FRAME_MILLISECONDS
    );
    return false;
}

static void WindowSetFrameRateLimit(int frames_per_second) {
    window_frame_interval_milliseconds =
        frames_per_second > 0 ? WINDOW_MILLISECONDS_PER_SECOND / frames_per_second : 0.0;
    SetTargetFPS(0);
}

static void WindowSetLoaderArt(Image ring) {
    int size = 0;
    unsigned char *png = ExportImageToMemory(ring, WINDOW_LOADER_ART_FORMAT, &size);
    if (png && size > 0) WindowPageLoaderArt(png, size);
    MemFree(png);
}

static bool WindowShowPageLoader(void) {
    window_loader_wanted = true;
    return true;
}

static void WindowHidePageProgress(void) {
    window_progress_drawn = true;
}

static void WindowOfferTextField(WindowTextField field) {
    if (window_text_field_count < WINDOW_TEXT_FIELD_CAP) window_text_fields[window_text_field_count++] = field;
}

static bool WindowTakeTypedText(const void *field, char *out, int capacity) {
    return WindowPageTypedText((double)(uintptr_t)field, out, capacity, &window_typed_sequence) != 0;
}

static void WindowPublishTextFields(void) {
    float boxes[WINDOW_TEXT_FIELD_CAP * 4];
    int focused = -1;
    for (int i = 0; i < window_text_field_count; i++) {
        const WindowTextField *field = &window_text_fields[i];
        boxes[i * 4] = field->page_box.x;
        boxes[i * 4 + 1] = field->page_box.y;
        boxes[i * 4 + 2] = field->page_box.width;
        boxes[i * 4 + 3] = field->page_box.height;
        if (field->focused && focused < 0) focused = i;
    }
    const WindowTextField *typed = focused >= 0 ? &window_text_fields[focused] : &(WindowTextField){0};
    WindowPagePublishTextFields(
        boxes,
        window_text_field_count,
        focused,
        (double)(uintptr_t)typed->id,
        typed->text ? typed->text : "",
        typed->masked,
        typed->digits_only,
        typed->max_runes,
        window_typed_sequence
    );
    window_text_field_count = 0;
}

static int WindowDevicePixels(int page_pixels) {
    double density = fmin(fmax(WindowPageDensity(), 1.0), WINDOW_PAGE_DENSITY_LIMIT);
    return (int)lround(page_pixels * density);
}

static EM_BOOL WindowFillPage(int event_type, const EmscriptenUiEvent *event, void *user_data) {
    (void)event_type;
    (void)event;
    (void)user_data;
    int width = WindowPageWidth(), height = WindowPageHeight();
    if (width >= 1 && height >= 1) SetWindowSize(WindowDevicePixels(width), WindowDevicePixels(height));
    return EM_TRUE;
}

static void WindowFrameRelease(WindowFrame *frame) {
    if (frame->framebuffer) glDeleteFramebuffers(1, &frame->framebuffer);
    if (frame->color) glDeleteRenderbuffers(1, &frame->color);
    if (frame->depth) glDeleteRenderbuffers(1, &frame->depth);
    *frame = (WindowFrame){0};
}

static GLuint WindowFrameStorage(GLenum format, GLsizei samples, int width, int height) {
    GLuint storage = 0;
    glGenRenderbuffers(1, &storage);
    glBindRenderbuffer(GL_RENDERBUFFER, storage);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, format, width, height);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    return storage;
}

static bool WindowFrameFit(WindowFrame *frame, int width, int height) {
    if (frame->framebuffer && frame->width == width && frame->height == height) return true;
    WindowFrameRelease(frame);
    if (width < 1 || height < 1) return false;
    GLint most_samples = 0;
    glGetIntegerv(GL_MAX_SAMPLES, &most_samples);
    GLsizei samples = most_samples < WINDOW_FRAME_SAMPLES ? most_samples : WINDOW_FRAME_SAMPLES;
    frame->color = WindowFrameStorage(GL_RGBA8, samples, width, height);
    frame->depth = WindowFrameStorage(GL_DEPTH24_STENCIL8, samples, width, height);
    glGenFramebuffers(1, &frame->framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, frame->framebuffer);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, frame->color);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, frame->depth);
    bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!complete) {
        WindowFrameRelease(frame);
        return false;
    }
    frame->width = width;
    frame->height = height;
    return true;
}

static void WindowBeginFrame(void) {
    BeginDrawing();
    window_frame_number++;
    window_loader_wanted = false;
    window_progress_drawn = false;
    if (WindowFrameFit(&window_frame, GetRenderWidth(), GetRenderHeight()))
        glBindFramebuffer(GL_FRAMEBUFFER, window_frame.framebuffer);
}

static void WindowEndFrame(void) {
    if (window_frame.framebuffer) {
        rlDrawRenderBatchActive();
        rlDisableScissorTest();
        glBindFramebuffer(GL_READ_FRAMEBUFFER, window_frame.framebuffer);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glBlitFramebuffer(
            0,
            0,
            window_frame.width,
            window_frame.height,
            0,
            0,
            window_frame.width,
            window_frame.height,
            GL_COLOR_BUFFER_BIT,
            GL_NEAREST
        );
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    WindowPagePublishLoader(window_loader_wanted, window_progress_drawn);
    WindowPublishTextFields();
    EndDrawing();
}

static void WindowFitToDisplay(void) {
    emscripten_set_resize_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, EM_TRUE, WindowFillPage);
    WindowFillPage(EMSCRIPTEN_EVENT_RESIZE, NULL, NULL);
}
#else
static float WindowGrowthForDensity(Vector2 density, Vector2 window, Vector2 monitor) {
    float wanted = fminf(density.x, density.y);
    float room = fminf(monitor.x / window.x, monitor.y / window.y) * WINDOW_MONITOR_SHARE_LIMIT;
    return fminf(wanted, room);
}

static void WindowFitToDisplay(void) {
    int monitor = GetCurrentMonitor();
    Vector2 window = {(float)GetScreenWidth(), (float)GetScreenHeight()};
    Vector2 monitor_size = {(float)GetMonitorWidth(monitor), (float)GetMonitorHeight(monitor)};
    float growth = WindowGrowthForDensity(GetWindowScaleDPI(), window, monitor_size);
    if (growth <= 1.0f) return;
    int width = (int)(window.x * growth), height = (int)(window.y * growth);
    Vector2 origin = GetMonitorPosition(monitor);
    SetWindowSize(width, height);
    SetWindowPosition(
        (int)origin.x + ((int)monitor_size.x - width) / 2, (int)origin.y + ((int)monitor_size.y - height) / 2
    );
}
#endif

static bool WindowFullscreen(void) {
    return IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
}

static void WindowSetFullscreen(bool fullscreen) {
    if (WindowFullscreen() != fullscreen) ToggleBorderlessWindowed();
    if (fullscreen) ClearWindowState(FLAG_WINDOW_TOPMOST);
}

static void WindowSendToBack(void) {
    MinimizeWindow();
}
#endif

#ifndef __ANDROID__
#define WINDOW_ALWAYS_FILLS_SCREEN 0

static void WindowOpen(int width, int height) {
    InitWindow(width, height, APP_NAME);
}
#endif

#ifndef __EMSCRIPTEN__
#define WINDOW_RESIZE_FLAGS FLAG_WINDOW_RESIZABLE
#define WINDOW_SAMPLING_FLAGS FLAG_MSAA_4X_HINT

static int WindowPageTurned(void) {
    return 0;
}

static void WindowSetFrameRateLimit(int frames_per_second) {
    SetTargetFPS(frames_per_second);
}

static void WindowSetLoaderArt(Image ring) {
    (void)ring;
}

static bool WindowShowPageLoader(void) {
    return false;
}

static void WindowHidePageProgress(void) {
}

#ifndef __ANDROID__
static void WindowOfferTextField(WindowTextField field) {
    (void)field;
}

static bool WindowTakeTypedText(const void *field, char *out, int capacity) {
    (void)field;
    (void)out;
    (void)capacity;
    return false;
}

static void WindowPublishTextFields(void) {
}
#endif

static void WindowBeginFrame(void) {
    BeginDrawing();
    window_frame_number++;
}

static void WindowEndFrame(void) {
    WindowPublishTextFields();
    EndDrawing();
}
#endif

#ifndef __ANDROID__
static WindowTypingEnd WindowTakeTypingEnd(const void *field) {
    (void)field;
    return WINDOW_TYPING_GOES_ON;
}
#endif

static bool WindowBackPressed(void) {
    return IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACK);
}

static Vector2 WindowPointer(void) {
    Vector2 page = GetMousePosition();
    if (!WindowPageTurned()) return page;
    float width = (float)GetScreenWidth(), height = (float)GetScreenHeight();
    return (Vector2){page.y * width / height, height - page.x * height / width};
}

static Vector2 WindowPointerDelta(void) {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return (Vector2){0.0f, 0.0f};
    Vector2 page = GetMouseDelta();
    if (!WindowPageTurned()) return page;
    float width = (float)GetScreenWidth(), height = (float)GetScreenHeight();
    return (Vector2){page.y * width / height, -page.x * height / width};
}
