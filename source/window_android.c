#include <android/window.h>
#include <android_native_app_glue.h>

#define WINDOW_PIXEL_DENSITY_FLAGS 0
#define WINDOW_ALWAYS_FILLS_SCREEN 1
#define WINDOW_DISPLAY_SIZE 0

struct android_app *GetAndroidApp(void);

typedef struct {
    const void *field;
    char text[PLATFORM_TEXT_BAR_CAP];
    int seen_revision;
} WindowTextBar;

static WindowTextBar window_text_bar;
static WindowTextField window_typed_field;

static void WindowOpen(int width, int height) {
    (void)width;
    (void)height;
    InitWindow(WINDOW_DISPLAY_SIZE, WINDOW_DISPLAY_SIZE, APP_NAME);
    ANativeActivity_setWindowFlags(GetAndroidApp()->activity, AWINDOW_FLAG_KEEP_SCREEN_ON, 0);
}

static void WindowFitToDisplay(void) {
}

static bool WindowFullscreen(void) {
    return true;
}

static void WindowSetFullscreen(bool fullscreen) {
    (void)fullscreen;
}

static void WindowSendToBack(void) {
    PlatformSendToBack();
}

static void WindowOfferTextField(WindowTextField field) {
    if (field.focused) window_typed_field = field;
}

static bool WindowTakeTypedText(const void *field, char *out, int capacity) {
    if (window_text_bar.field != field) return false;
    if (!PlatformTextBarTyped(out, (size_t)capacity, &window_text_bar.seen_revision)) return false;
    snprintf(window_text_bar.text, sizeof(window_text_bar.text), "%s", out);
    return true;
}

static WindowTypingEnd WindowTakeTypingEnd(const void *field) {
    if (window_text_bar.field != field) return WINDOW_TYPING_GOES_ON;
    switch (PlatformTextBarTakeEnd()) {
        case PLATFORM_TEXT_BAR_SUBMITTED:
            return WINDOW_TYPING_SUBMITTED;
        case PLATFORM_TEXT_BAR_DISMISSED:
            return WINDOW_TYPING_DISMISSED;
        case PLATFORM_TEXT_BAR_OPEN:
            break;
    }
    return WINDOW_TYPING_GOES_ON;
}

static void WindowShowTextBar(const WindowTextField *field, int seen_revision) {
    snprintf(window_text_bar.text, sizeof(window_text_bar.text), "%s", field->text);
    PlatformTextBarShow(&(PlatformTextBar){
        .text = window_text_bar.text,
        .hint = field->hint ? field->hint : "",
        .seen_revision = seen_revision,
        .masked = field->masked,
        .digits_only = field->digits_only,
        .prose = field->prose,
    });
}

static void WindowPublishTextFields(void) {
    WindowTextField field = window_typed_field;
    window_typed_field = (WindowTextField){0};
    bool other_field = field.id != window_text_bar.field;
    window_text_bar.field = field.id;
    if (!field.id) {
        if (other_field) PlatformTextBarHide();
        return;
    }
    if (other_field) {
        char typed_elsewhere[PLATFORM_TEXT_BAR_CAP];
        PlatformTextBarTyped(typed_elsewhere, sizeof(typed_elsewhere), &window_text_bar.seen_revision);
        WindowShowTextBar(&field, PLATFORM_TEXT_BAR_OTHER_FIELD);
    } else if (strcmp(window_text_bar.text, field.text) != 0) {
        WindowShowTextBar(&field, window_text_bar.seen_revision);
    }
}
