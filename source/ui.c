#define UI_DESIGN_W 1280.0f
#define UI_DESIGN_H 720.0f

static float ui_chosen_scale = SETTINGS_FULL_UI_SCALE;
static float ui_fit_width = 0.0f;

void UiSetChosenScale(float scale) {
    ui_chosen_scale = scale;
}

static float UiHeightScale(void) {
    return GetScreenHeight() / UI_DESIGN_H * ui_chosen_scale;
}

float UiScale(void) {
    if (ui_fit_width <= 0.0f) return UiHeightScale();
    return fminf(UiHeightScale(), GetScreenWidth() / ui_fit_width);
}

float UiUnfittedLength(float length) {
    return length * (UiHeightScale() / UiScale());
}

float UiWidth(void) {
    return GetScreenWidth() / UiScale();
}

float UiHeight(void) {
    return GetScreenHeight() / UiScale();
}

float UiSpareHeight(void) {
    return UiHeight() - UI_DESIGN_H;
}

float UiCentredY(float design_y) {
    return design_y + UiSpareHeight() * 0.5f;
}

float UiBottomY(float design_y) {
    return design_y + UiSpareHeight();
}

Rectangle UiCentredRect(Rectangle design) {
    design.y = UiCentredY(design.y);
    return design;
}

Rectangle UiBottomRect(Rectangle design) {
    design.y = UiBottomY(design.y);
    return design;
}

Rectangle UiPageBox(Rectangle rect) {
    float scale = UiScale(), width = (float)GetScreenWidth(), height = (float)GetScreenHeight();
    return (Rectangle){
        rect.x * scale / width, rect.y * scale / height, rect.width * scale / width, rect.height * scale / height
    };
}

Rectangle UiRoot(void) {
    return (Rectangle){0.0f, 0.0f, UiWidth(), UiHeight()};
}

float UiFullScaleWidthOf(float ui_width) {
    return ui_width * ui_chosen_scale;
}

float UiFullScaleWidth(void) {
    return UiFullScaleWidthOf(UiWidth());
}

float UiSpareWidth(void) {
    return UiWidth() - UiFullScaleWidth();
}

Rectangle UiFullScaleRoot(void) {
    return (Rectangle){UiSpareWidth() * 0.5f, UiSpareHeight() * 0.5f, UiFullScaleWidth(), UI_DESIGN_H};
}

static bool ui_input_blocked = false;
static bool ui_input_suspended = false;
static bool ui_input_window_active = false;
static Rectangle ui_input_window = {0};
static bool ui_input_aimed = false;

void UiSetInputBlocked(bool blocked) {
    ui_input_blocked = blocked;
}

void UiSetInputSuspended(bool suspended) {
    ui_input_suspended = suspended;
}

bool UiInputBlocked(void) {
    return ui_input_blocked || ui_input_suspended;
}

void UiSetInputWindow(bool active, Rectangle window) {
    ui_input_window_active = active;
    ui_input_window = window;
    ui_input_aimed = false;
}

void UiAimInputAt(Rectangle target) {
    UiSetInputWindow(true, target);
    ui_input_aimed = true;
}

static bool UiInputAimed(void) {
    return ui_input_aimed && (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_LEFT) ||
                              IsMouseButtonReleased(MOUSE_BUTTON_LEFT));
}

Vector2 UiPointer(void) {
    Vector2 m = WindowPointer();
    float s = UiScale();
    return (Vector2){m.x / s, m.y / s};
}

static bool UiPointerOutsideWindow(void) {
    return ui_input_window_active && !UiInputAimed() && !CheckCollisionPointRec(UiPointer(), ui_input_window);
}

bool UiClicksReachScreen(void) {
    return !UiInputBlocked() && !UiPointerOutsideWindow();
}

static Vector2 UiAimedPoint(void) {
    return (Vector2){
        ui_input_window.x + ui_input_window.width * 0.5f, ui_input_window.y + ui_input_window.height * 0.5f
    };
}

Vector2 UiMouse(void) {
    if (UiInputBlocked() || UiPointerOutsideWindow()) return (Vector2){-1.0e6f, -1.0e6f};
    if (UiInputAimed()) return UiAimedPoint();
    return UiPointer();
}

Vector2 UiMouseDelta(void) {
    if (UiInputBlocked() || UiInputAimed() || UiPointerOutsideWindow()) return (Vector2){0, 0};
    Vector2 d = WindowPointerDelta();
    float s = UiScale();
    return (Vector2){d.x / s, d.y / s};
}

#define UI_FADE_LONGEST_STEP (1.0f / 30.0f)

typedef struct {
    unsigned last_frame;
    float shown_for;
} UiFadeIn;

static const char *const UI_FADE_FS =
    SHADER_GLSL_HEADER "in vec2 fragTexCoord; in vec4 fragColor;\n"
                       "uniform sampler2D texture0; uniform vec4 colDiffuse; uniform float opacity;\n"
                       "out vec4 finalColor;\n"
                       "void main(){\n"
                       "  vec4 c = texture(texture0, fragTexCoord)*colDiffuse*fragColor;\n"
                       "  finalColor = vec4(c.rgb, c.a*opacity);\n"
                       "}\n";

static Shader ui_fade_shader;
static bool ui_fading = false;

static float UiFadeInStep(UiFadeIn *fade, float duration, unsigned frame, float dt) {
    bool drawn_already = fade->last_frame == frame;
    bool stayed_open = fade->last_frame + 1 == frame;
    if (!drawn_already) fade->shown_for = stayed_open ? fade->shown_for + fminf(dt, UI_FADE_LONGEST_STEP) : 0.0f;
    fade->last_frame = frame;
    return Clamp(fade->shown_for / duration, 0.0f, 1.0f);
}

void UiFadeInEnd(void) {
    if (!ui_fading) return;
    ui_fading = false;
    EndShaderMode();
}

void UiFadeInBegin(UiFadeIn *fade, float duration) {
    float opacity = UiFadeInStep(fade, duration, window_frame_number, GetFrameTime());
    if (opacity >= 1.0f) return;
    UiFadeInEnd();
    if (!ui_fade_shader.id) ui_fade_shader = LoadShaderFromMemory(NULL, UI_FADE_FS);
    SetShaderValue(ui_fade_shader, GetShaderLocation(ui_fade_shader, "opacity"), &opacity, SHADER_UNIFORM_FLOAT);
    BeginShaderMode(ui_fade_shader);
    ui_fading = true;
}

void UiFrameBegin(void) {
    BeginMode2D((Camera2D){.zoom = UiScale()});
}

void UiFrameEnd(void) {
    UiFadeInEnd();
    EndMode2D();
}

void UiFitWidthBegin(float width) {
    if (UiWidth() >= width) return;
    EndMode2D();
    ui_fit_width = width;
    UiFrameBegin();
}

void UiFitWidthEnd(void) {
    if (ui_fit_width <= 0.0f) return;
    EndMode2D();
    ui_fit_width = 0.0f;
    UiFrameBegin();
}

void UiDrawTexture(Texture2D texture, Rectangle dst, Color tint) {
    Rectangle src = {0.0f, 0.0f, (float)texture.width, (float)texture.height};
    DrawTexturePro(texture, src, dst, (Vector2){0.0f, 0.0f}, 0.0f, tint);
}

void UiDrawNineSlice(Texture2D texture, Rectangle dst, float border, float measured_side, Color tint) {
    float source_x = border * (float)texture.width / measured_side;
    float source_y = border * (float)texture.height / measured_side;
    float sx[4] = {0.0f, source_x, (float)texture.width - source_x, (float)texture.width};
    float sy[4] = {0.0f, source_y, (float)texture.height - source_y, (float)texture.height};
    float dx[4] = {dst.x, dst.x + border, dst.x + dst.width - border, dst.x + dst.width};
    float dy[4] = {dst.y, dst.y + border, dst.y + dst.height - border, dst.y + dst.height};
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            Rectangle src = {sx[col], sy[row], sx[col + 1] - sx[col], sy[row + 1] - sy[row]};
            Rectangle out = {dx[col], dy[row], dx[col + 1] - dx[col], dy[row + 1] - dy[row]};
            if (src.width > 0.0f && src.height > 0.0f && out.width > 0.0f && out.height > 0.0f)
                DrawTexturePro(texture, src, out, (Vector2){0}, 0.0f, tint);
        }
    }
}

static Rectangle UiCoverSource(Texture2D texture, Rectangle dst) {
    float scale = fmaxf(dst.width / texture.width, dst.height / texture.height);
    float width = dst.width / scale, height = dst.height / scale;
    return (Rectangle){(texture.width - width) * 0.5f, (texture.height - height) * 0.5f, width, height};
}

void UiDrawTextureCover(Texture2D texture, Rectangle dst, Color tint) {
    DrawTexturePro(texture, UiCoverSource(texture, dst), dst, (Vector2){0.0f, 0.0f}, 0.0f, tint);
}

void UiDrawTextCentered(Font font, const char *text, Rectangle rect, float size, Color color) {
    Vector2 measured = MeasureTextEx(font, text, size, 1.0f);
    Vector2 at = {rect.x + (rect.width - measured.x) * 0.5f, rect.y + (rect.height - measured.y) * 0.5f};
    DrawTextEx(font, text, at, size, 1.0f, color);
}

Vector2 UiTextInkSpan(Font font, const char *text, float size) {
    float scale = size / (float)font.baseSize;
    float top = INFINITY, bottom = -INFINITY;
    for (const char *c = text; *c;) {
        int bytes = 0;
        int codepoint = GetCodepointNext(c, &bytes);
        c += bytes > 0 ? bytes : 1;
        if (codepoint == ' ') continue;
        int glyph = GetGlyphIndex(font, codepoint);
        top = fminf(top, font.glyphs[glyph].offsetY * scale);
        bottom = fmaxf(bottom, (font.glyphs[glyph].offsetY + font.recs[glyph].height) * scale);
    }
    return top <= bottom ? (Vector2){top, bottom} : (Vector2){0.0f, size};
}

float UiFitTextSize(Font font, const char *text, float size, float spacing, float width) {
    float measured = MeasureTextEx(font, text, size, spacing).x;
    if (measured <= width) return size;
    float gaps = spacing * (float)(GetCodepointCount(text) - 1);
    float glyphs = measured - gaps;
    if (glyphs <= 0.0f) return size;
    return size * fmaxf(width - gaps, 0.0f) / glyphs;
}

void UiDrawTextLeftMiddle(Font font, const char *text, Rectangle rect, float size, Color color) {
    Vector2 measured = MeasureTextEx(font, text, size, 1.0f);
    DrawTextEx(font, text, (Vector2){rect.x, rect.y + (rect.height - measured.y) * 0.5f}, size, 1.0f, color);
}

void UiDrawTextRight(Font font, const char *text, Rectangle rect, float size, Color color) {
    Vector2 measured = MeasureTextEx(font, text, size, 1.0f);
    Vector2 at = {rect.x + rect.width - measured.x, rect.y + (rect.height - measured.y) * 0.5f};
    DrawTextEx(font, text, at, size, 1.0f, color);
}

static float UiRectValue(float parent, float v) {
    return (v > -2.0f && v < 2.0f) ? parent * v : v;
}

Rectangle UiRect(Rectangle parent, float x, float y, float w, float h) {
    Rectangle r;
    r.width = UiRectValue(parent.width, w);
    r.height = UiRectValue(parent.height, h);
    r.x = parent.x + UiRectValue(parent.width - r.width, x);
    r.y = parent.y + UiRectValue(parent.height - r.height, y);
    return r;
}

typedef struct {
    int first;
    int last;
} UiCodepointRange;

static const UiCodepointRange UI_IDEOGRAPHIC_RANGES[] = {
    {0x2E80, 0x2FFF},
    {0x3000, 0x30FF},
    {0x3100, 0x31FF},
    {0x3400, 0x4DBF},
    {0x4E00, 0x9FFF},
    {0xF900, 0xFAFF},
    {0xFF00, 0xFFEF},
};

static const int UI_NO_BREAK_BEFORE[] = {
    0x3001,
    0x3002,
    0x300D,
    0x300F,
    0x3011,
    0x3015,
    0x30FC,
    0xFF01,
    0xFF09,
    0xFF0C,
    0xFF0E,
    0xFF1A,
    0xFF1B,
    0xFF1F,
    0x2026,
    0x30FB,
    0x309D,
    0x309E,
};

bool UiIdeographic(int codepoint) {
    for (size_t i = 0; i < sizeof(UI_IDEOGRAPHIC_RANGES) / sizeof(UI_IDEOGRAPHIC_RANGES[0]); i++)
        if (codepoint >= UI_IDEOGRAPHIC_RANGES[i].first && codepoint <= UI_IDEOGRAPHIC_RANGES[i].last) return true;
    return false;
}

static bool UiNoBreakBefore(int codepoint) {
    for (size_t i = 0; i < sizeof(UI_NO_BREAK_BEFORE) / sizeof(UI_NO_BREAK_BEFORE[0]); i++)
        if (codepoint == UI_NO_BREAK_BEFORE[i]) return true;
    return false;
}

static int UiCodepointAt(const char *text, int *bytes) {
    int size = 0;
    int codepoint = GetCodepointNext(text, &size);
    *bytes = size > 0 ? size : 1;
    return codepoint;
}

const char *UiBreakUnitEnd(const char *text) {
    if (!*text) return text;
    int bytes = 0;
    int codepoint = UiCodepointAt(text, &bytes);
    const char *end = text + bytes;
    if (UiIdeographic(codepoint)) {
        while (*end && UiNoBreakBefore(UiCodepointAt(end, &bytes))) end += bytes;
        return end;
    }
    while (*end && *end != ' ' && *end != '\n' && !(end[0] == '\\' && end[1] == 'n') &&
           !UiIdeographic(UiCodepointAt(end, &bytes)))
        end += bytes;
    return end;
}

#define UI_WRAPPED_LINE_CAP 512
#define UI_WRAPPED_MAX_LINES 4
#define UI_WRAPPED_LINE_HEIGHT 1.1f

void UiDrawTextCenteredWrapped(Font font, const char *text, Rectangle r, float size, Color color) {
    char lines[UI_WRAPPED_MAX_LINES][UI_WRAPPED_LINE_CAP];
    int line_count = 0, line_length = 0;
    lines[0][0] = '\0';
    const char *cursor = text;
    while (*cursor && line_count < UI_WRAPPED_MAX_LINES) {
        const char *word_end = cursor;
        while (*word_end == ' ') word_end++;
        word_end = UiBreakUnitEnd(word_end);
        int length = (int)(word_end - cursor);
        if (line_length + length >= UI_WRAPPED_LINE_CAP) break;
        char candidate[UI_WRAPPED_LINE_CAP];
        memcpy(candidate, lines[line_count], (size_t)line_length);
        memcpy(candidate + line_length, cursor, (size_t)length);
        candidate[line_length + length] = '\0';
        if (line_length > 0 && MeasureTextEx(font, candidate, size, 1.0f).x > r.width) {
            line_count++;
            line_length = 0;
            while (*cursor == ' ') cursor++;
            if (line_count < UI_WRAPPED_MAX_LINES) lines[line_count][0] = '\0';
            continue;
        }
        memcpy(lines[line_count], candidate, (size_t)(line_length + length + 1));
        line_length += length;
        cursor = word_end;
    }
    if (line_length > 0 && line_count < UI_WRAPPED_MAX_LINES) line_count++;
    float line_height = size * UI_WRAPPED_LINE_HEIGHT;
    float y = r.y + (r.height - (float)line_count * line_height) * 0.5f;
    for (int i = 0; i < line_count; i++) {
        UiDrawTextCentered(font, lines[i], (Rectangle){r.x, y, r.width, line_height}, size, color);
        y += line_height;
    }
}
