#define LEVEL_PACE_ACTION_CHOOSE "level_pace_choose"
#define LEVEL_PACE_ACTION_FIELD "pace"
#define LEVEL_PACE_SIDE_COUNT 2
#define LEVEL_PACE_FADE_SECONDS 0.35f
#define LEVEL_PACE_EASE_RATE 7.0f
#define LEVEL_PACE_FOCUS_ZOOM 0.05f
#define LEVEL_PACE_CREST_DIVIDER CACHE_RESOURCE("PVE_endcap")
#define LEVEL_PACE_CREST_SIZE 512.0f
#define LEVEL_PACE_CREST_WIDTH 230.0f
#define LEVEL_PACE_CREST_BODY 0.61f
#define LEVEL_PACE_TITLE_PLATE ((Rectangle){0.5f, 8.0f, 640.0f, 128.0f})
#define LEVEL_PACE_TITLE_SIZE 34.0f
#define LEVEL_PACE_NOTE_SIZE 20.0f
#define LEVEL_PACE_SHADE_TOP 0.46f
#define LEVEL_PACE_SHADE_SOLID 0.74f
#define LEVEL_PACE_TEXT_MARGIN 26.0f
#define LEVEL_PACE_EMBLEM_SIZE 92.0f
#define LEVEL_PACE_NAME_SIZE 44.0f
#define LEVEL_PACE_BODY_SIZE 23.0f
#define LEVEL_PACE_EMBLEM_BOTTOM_GAP 212.0f
#define LEVEL_PACE_NAME_BOTTOM_GAP 160.0f
#define LEVEL_PACE_BODY_BOTTOM_GAP 24.0f
#define LEVEL_PACE_OK_SIZE ((Vector2){250.0f, 74.0f})
#define LEVEL_PACE_OK_BOTTOM_GAP 26.0f
#define LEVEL_PACE_FRAME_INSET 12.0f
#define LEVEL_PACE_FRAME_GAP 8.0f
#define LEVEL_PACE_FRAME_CUT 26.0f
#define LEVEL_PACE_FRAME_LINE 3.0f
#define LEVEL_PACE_FRAME_IDLE_COLOR ((Color){122, 104, 74, 150})
#define LEVEL_PACE_BURST_SIZE 250.0f
#define LEVEL_PACE_BURST_DEGREES_PER_SECOND 9.0f
#define LEVEL_PACE_EMBERS 22
#define LEVEL_PACE_EMBER_SIZE 13.0f
#define LEVEL_PACE_TEXT_COLOR ((Color){242, 236, 218, 255})
#define LEVEL_PACE_GOLD_COLOR ((Color){240, 200, 104, 255})
#define LEVEL_PACE_SHADE_COLOR ((Color){8, 7, 7, 238})
#define LEVEL_PACE_UNLIT 0.42f
#define LEVEL_PACE_WAITING 0.78f

bool ProgressionChooseLevelPace(Player *player, LevelPace pace);

typedef struct {
    LevelPace pace;
    const char *painting;
    Vector2 focus;
    float zoom;
    const char *emblem;
    Color ember;
    const char *name_key;
    const char *body_key;
} LevelPaceSide;

static const LevelPaceSide LEVEL_PACE_SIDES[LEVEL_PACE_SIDE_COUNT] = {
    {
        .pace = LEVEL_PACE_ACCELERATED,
        .painting = APK_RESOURCE("loadingart2"),
        .focus = {0.265f, 0.0f},
        .zoom = 1.0f,
        .emblem = CACHE_RESOURCE("tex.rune-buff-xp-4-icon"),
        .ember = {255, 92, 48, 255},
        .name_key = "HODA_LEVEL_PACE_ACCELERATED",
        .body_key = "HODA_LEVEL_PACE_ACCELERATED_BODY",
    },
    {
        .pace = LEVEL_PACE_CLASSIC,
        .painting = APK_RESOURCE("loadingart4"),
        .focus = {0.6f, 0.0f},
        .zoom = 1.3f,
        .emblem = CACHE_BUNDLE_RESOURCE("SnexusDP_map1_pre", "ico_nodemastered_selected"),
        .ember = {255, 214, 128, 255},
        .name_key = "HODA_LEVEL_PACE_CLASSIC",
        .body_key = "HODA_LEVEL_PACE_CLASSIC_BODY",
    },
};

typedef struct {
    Texture2D paintings[LEVEL_PACE_SIDE_COUNT];
    Texture2D emblems[LEVEL_PACE_SIDE_COUNT];
    Texture2D crest, glow;
} LevelPaceArt;

typedef struct {
    bool open;
    LevelPace selected;
    float shown, light[LEVEL_PACE_SIDE_COUNT];
    LevelPaceArt art;
    Button ok;
} LevelPacePrompt;

void LevelPacePromptInitialize(LevelPacePrompt *prompt) {
    *prompt = (LevelPacePrompt){.selected = LEVEL_PACE_CHOOSING};
    prompt->ok = ButtonLoadText(
        GUI_BTN_GOLD, GUI_BTN_GOLD_ON, LocGet("ENTER_NAME_OK_BUTTON"), GuiFont(FNT_COOL), (Vector2){0.5f, 0.5f}, 0.34f
    );
}

static void LevelPaceArtLoad(LevelPaceArt *art) {
    for (int side = 0; side < LEVEL_PACE_SIDE_COUNT; side++) {
        art->paintings[side] = ResourceLoadTexture(LEVEL_PACE_SIDES[side].painting);
        art->emblems[side] = ResourceLoadTexture(LEVEL_PACE_SIDES[side].emblem);
    }
    art->crest = ResourceLoadTexture(LEVEL_PACE_CREST_DIVIDER);
    art->glow = ResourceLoadTexture(CACHE_RESOURCE("GlowDot"));
}

static void LevelPaceArtUnload(LevelPaceArt *art) {
    for (int side = 0; side < LEVEL_PACE_SIDE_COUNT; side++) {
        UnloadTexture(art->paintings[side]);
        UnloadTexture(art->emblems[side]);
    }
    UnloadTexture(art->crest);
    UnloadTexture(art->glow);
    *art = (LevelPaceArt){0};
}

void LevelPacePromptOpen(LevelPacePrompt *prompt) {
    prompt->open = true;
    prompt->selected = LEVEL_PACE_CHOOSING;
    prompt->shown = 0.0f;
    for (int side = 0; side < LEVEL_PACE_SIDE_COUNT; side++) prompt->light[side] = LEVEL_PACE_WAITING;
    LevelPaceArtLoad(&prompt->art);
}

void LevelPacePromptClose(LevelPacePrompt *prompt) {
    if (prompt->open) LevelPaceArtUnload(&prompt->art);
    prompt->open = false;
}

bool LevelPacePromptIsOpen(const LevelPacePrompt *prompt) {
    return prompt->open;
}

static Rectangle LevelPaceSideRect(int side) {
    float width = UiWidth() / LEVEL_PACE_SIDE_COUNT;
    return (Rectangle){side * width, 0.0f, width, UiHeight()};
}

static Rectangle LevelPaceSideOpen(int side) {
    Rectangle rect = LevelPaceSideRect(side);
    float covered = LEVEL_PACE_CREST_WIDTH * LEVEL_PACE_CREST_BODY * 0.5f;
    if (side > 0) rect.x += covered;
    rect.width -= covered;
    return rect;
}

static Rectangle LevelPaceSideText(int side, float bottom_gap, float height) {
    Rectangle rect = LevelPaceSideRect(side);
    float middle = LEVEL_PACE_OK_SIZE.x * 0.5f;
    float left = side == 0 ? 0.0f : middle;
    return (Rectangle){
        rect.x + left + LEVEL_PACE_TEXT_MARGIN,
        rect.height - bottom_gap - height,
        rect.width - middle - 2.0f * LEVEL_PACE_TEXT_MARGIN,
        height,
    };
}

static Rectangle LevelPaceOkButton(void) {
    return (Rectangle){
        (UiWidth() - LEVEL_PACE_OK_SIZE.x) * 0.5f,
        UiHeight() - LEVEL_PACE_OK_BOTTOM_GAP - LEVEL_PACE_OK_SIZE.y,
        LEVEL_PACE_OK_SIZE.x,
        LEVEL_PACE_OK_SIZE.y,
    };
}

static Rectangle LevelPacePaintingCrop(Texture2D painting, const LevelPaceSide *side, Rectangle rect, float zoom) {
    float scale = fmaxf(rect.height / (float)painting.height, rect.width / (float)painting.width) * zoom;
    float width = rect.width / scale, height = rect.height / scale;
    float x = side->focus.x * (float)painting.width - width * 0.5f;
    return (Rectangle){
        fminf(fmaxf(x, 0.0f), (float)painting.width - width),
        side->focus.y * ((float)painting.height - height),
        width,
        height,
    };
}

static Color LevelPaceLit(Color color, float light) {
    return (Color){
        (unsigned char)(color.r * light), (unsigned char)(color.g * light), (unsigned char)(color.b * light), color.a
    };
}

static void LevelPaceDrawEmbers(Texture2D glow, const LevelPaceSide *side, Rectangle rect, float light) {
    float time = (float)GetTime();
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < LEVEL_PACE_EMBERS; i++) {
        float seed = fmodf((float)i * 0.618034f + rect.x, 1.0f), speed = 0.05f + 0.07f * fmodf((float)i * 0.414f, 1.0f);
        float rise = fmodf(time * speed + (float)i * 0.271f, 1.0f);
        float sway = sinf(time * 0.8f + (float)i) * 14.0f;
        float size = LEVEL_PACE_EMBER_SIZE * (0.35f + fmodf((float)i * 0.733f, 0.65f));
        Rectangle dot = {rect.x + seed * rect.width + sway, rect.height * (1.0f - rise), size, size};
        UiDrawTexture(glow, dot, Fade(side->ember, sinf(rise * PI) * light));
    }
    EndBlendMode();
}

static void LevelPaceDrawCutFrame(Rectangle r, float cut, float line, Color color) {
    float right = r.x + r.width, bottom = r.y + r.height;
    const Vector2 points[] = {
        {r.x + cut, r.y},
        {right - cut, r.y},
        {right, r.y + cut},
        {right, bottom - cut},
        {right - cut, bottom},
        {r.x + cut, bottom},
        {r.x, bottom - cut},
        {r.x, r.y + cut},
    };
    enum { CORNERS = sizeof(points) / sizeof(points[0]) };
    for (int i = 0; i < CORNERS; i++) DrawLineEx(points[i], points[(i + 1) % CORNERS], line, color);
}

static void LevelPaceDrawFrame(int side, bool selected) {
    Color color = selected ? LEVEL_PACE_GOLD_COLOR : LEVEL_PACE_FRAME_IDLE_COLOR;
    Rectangle outer = LevelPaceSideOpen(side);
    outer = (Rectangle){
        outer.x + LEVEL_PACE_FRAME_INSET,
        outer.y + LEVEL_PACE_FRAME_INSET,
        outer.width - 2.0f * LEVEL_PACE_FRAME_INSET,
        outer.height - 2.0f * LEVEL_PACE_FRAME_INSET,
    };
    Rectangle inner = {
        outer.x + LEVEL_PACE_FRAME_GAP,
        outer.y + LEVEL_PACE_FRAME_GAP,
        outer.width - 2.0f * LEVEL_PACE_FRAME_GAP,
        outer.height - 2.0f * LEVEL_PACE_FRAME_GAP,
    };
    LevelPaceDrawCutFrame(outer, LEVEL_PACE_FRAME_CUT, LEVEL_PACE_FRAME_LINE, color);
    LevelPaceDrawCutFrame(inner, LEVEL_PACE_FRAME_CUT, 1.0f, color);
}

static void LevelPaceDrawEmblem(Texture2D emblem, Rectangle rect, bool selected, float light) {
    if (selected) {
        Texture2D burst = GuiTex(GUI_RESULTS_STARBURST);
        Rectangle source = {0.0f, 0.0f, (float)burst.width, (float)burst.height};
        float half = LEVEL_PACE_BURST_SIZE * 0.5f, turn = (float)GetTime() * LEVEL_PACE_BURST_DEGREES_PER_SECOND;
        Rectangle target = {rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f, 2.0f * half, 2.0f * half};
        BeginBlendMode(BLEND_ADDITIVE);
        DrawTexturePro(burst, source, target, (Vector2){half, half}, turn, WHITE);
        EndBlendMode();
    }
    UiDrawTexture(emblem, rect, LevelPaceLit(WHITE, light));
}

static void LevelPaceDrawSide(LevelPacePrompt *prompt, int index) {
    const LevelPaceSide *side = &LEVEL_PACE_SIDES[index];
    Rectangle rect = LevelPaceSideRect(index);
    bool selected = prompt->selected == side->pace, waiting = prompt->selected == LEVEL_PACE_CHOOSING;
    bool hovered = CheckCollisionPointRec(UiMouse(), LevelPaceSideOpen(index)) &&
                   !CheckCollisionPointRec(UiMouse(), LevelPaceOkButton());
    float wanted = selected || (hovered && waiting) ? 1.0f : hovered || waiting ? LEVEL_PACE_WAITING : LEVEL_PACE_UNLIT;
    float *light = &prompt->light[index];
    *light += (wanted - *light) * fminf(GetFrameTime() * LEVEL_PACE_EASE_RATE, 1.0f);

    Texture2D painting = prompt->art.paintings[index];
    float zoom = side->zoom * (1.0f + LEVEL_PACE_FOCUS_ZOOM * (*light - LEVEL_PACE_UNLIT));
    if (painting.id) {
        Rectangle crop = LevelPacePaintingCrop(painting, side, rect, zoom);
        DrawTexturePro(painting, crop, rect, (Vector2){0}, 0.0f, LevelPaceLit(WHITE, *light));
    }
    LevelPaceDrawEmbers(prompt->art.glow, side, rect, *light);

    float shade_top = rect.height * LEVEL_PACE_SHADE_TOP, shade_solid = rect.height * LEVEL_PACE_SHADE_SOLID;
    Rectangle fade = {rect.x, shade_top, rect.width, shade_solid - shade_top};
    Color clear = Fade(LEVEL_PACE_SHADE_COLOR, 0.0f);
    DrawRectangleGradientEx(fade, clear, LEVEL_PACE_SHADE_COLOR, LEVEL_PACE_SHADE_COLOR, clear);
    DrawRectangleRec((Rectangle){rect.x, shade_solid, rect.width, rect.height - shade_solid}, LEVEL_PACE_SHADE_COLOR);
    LevelPaceDrawFrame(index, selected);

    Font name_font = GuiFont(FNT_COOL);
    const char *name = LocGet(side->name_key);
    Rectangle name_rect = LevelPaceSideText(index, LEVEL_PACE_NAME_BOTTOM_GAP, LEVEL_PACE_NAME_SIZE);
    Rectangle emblem = LevelPaceSideText(index, LEVEL_PACE_EMBLEM_BOTTOM_GAP, LEVEL_PACE_EMBLEM_SIZE);
    LevelPaceDrawEmblem(
        prompt->art.emblems[index],
        UiRect(emblem, 0.5f, 0.5f, LEVEL_PACE_EMBLEM_SIZE, LEVEL_PACE_EMBLEM_SIZE),
        selected,
        *light
    );
    UiDrawTextCentered(
        name_font,
        name,
        name_rect,
        RenownFittedTextSize(name_font, name, name_rect.width, LEVEL_PACE_NAME_SIZE),
        LevelPaceLit(LEVEL_PACE_GOLD_COLOR, *light)
    );
    float body_height = LEVEL_PACE_NAME_BOTTOM_GAP - LEVEL_PACE_BODY_BOTTOM_GAP;
    MessagePopupDrawText(
        GuiFont(FNT_MENU),
        LocGet(side->body_key),
        LevelPaceSideText(index, LEVEL_PACE_BODY_BOTTOM_GAP, body_height),
        LEVEL_PACE_BODY_SIZE,
        LevelPaceLit(LEVEL_PACE_TEXT_COLOR, *light)
    );
    if (hovered && !selected && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        prompt->selected = side->pace;
        GuiSoundPlay(SND_UI_TAB);
    }
}

static void LevelPaceDrawCrestCloth(Texture2D crest, float x, float top, float bottom, float scale) {
    const Rectangle weave = {147.0f, 386.0f, 215.0f, 58.0f};
    float step = weave.height * scale;
    bool flipped = false;
    for (float y = top; y < bottom; y += step, flipped = !flipped) {
        float height = fminf(step, bottom - y), rows = height / scale;
        float from = flipped ? weave.y + weave.height - rows : weave.y;
        Rectangle source = {weave.x, from, weave.width, flipped ? -rows : rows};
        Rectangle target = {x + weave.x * scale, y, weave.width * scale, height};
        DrawTexturePro(crest, source, target, (Vector2){0}, 0.0f, WHITE);
    }
}

static void LevelPaceDrawCrest(Texture2D crest) {
    enum { TOP_SEAM = 97, BOTTOM_SEAM = 398, SEAM = 2 };
    const float rows[] = {0, TOP_SEAM, TOP_SEAM + SEAM, BOTTOM_SEAM, BOTTOM_SEAM + SEAM, LEVEL_PACE_CREST_SIZE};
    float scale = LEVEL_PACE_CREST_WIDTH / LEVEL_PACE_CREST_SIZE, height = UiHeight();
    float centre = (rows[3] - rows[2]) * scale, bottom = (rows[5] - rows[4]) * scale, top = rows[1] * scale;
    const float edges[] = {0, top, (height - centre) * 0.5f, (height + centre) * 0.5f, height - bottom, height};
    float x = (UiWidth() - LEVEL_PACE_CREST_WIDTH) * 0.5f;
    for (int i = 0; i < 5; i++) {
        Rectangle source = {0.0f, rows[i], LEVEL_PACE_CREST_SIZE, rows[i + 1] - rows[i]};
        Rectangle target = {x, edges[i], LEVEL_PACE_CREST_WIDTH, edges[i + 1] - edges[i]};
        DrawTexturePro(crest, source, target, (Vector2){0}, 0.0f, WHITE);
    }
    LevelPaceDrawCrestCloth(crest, x, edges[1], edges[2], scale);
    LevelPaceDrawCrestCloth(crest, x, edges[3], edges[4], scale);
}

static void LevelPaceDrawTitle(void) {
    Rectangle plate = UiRect(
        UiRoot(),
        LEVEL_PACE_TITLE_PLATE.x,
        LEVEL_PACE_TITLE_PLATE.y,
        LEVEL_PACE_TITLE_PLATE.width,
        LEVEL_PACE_TITLE_PLATE.height
    );
    UiDrawTexture(GuiTex(GUI_LEVEL_UP_TITLE), plate, WHITE);
    Font font = GuiFont(FNT_COOL);
    const char *title = LocGet("HODA_LEVEL_PACE_TITLE");
    Rectangle line = UiRect(plate, 0.5f, 0.33f, 0.8f, 0.3f);
    UiDrawTextCentered(
        font, title, line, RenownFittedTextSize(font, title, line.width, LEVEL_PACE_TITLE_SIZE), LEVEL_PACE_TEXT_COLOR
    );
    UiDrawTextCentered(
        GuiFont(FNT_MENU),
        LocGet("HODA_LEVEL_PACE_NOTE"),
        UiRect(plate, 0.5f, 0.65f, 0.8f, 0.2f),
        LEVEL_PACE_NOTE_SIZE,
        LEVEL_PACE_GOLD_COLOR
    );
}

LevelPace LevelPacePromptDraw(LevelPacePrompt *prompt) {
    if (!prompt->open) return LEVEL_PACE_CHOOSING;
    prompt->shown = fminf(prompt->shown + GetFrameTime() / LEVEL_PACE_FADE_SECONDS, 1.0f);
    for (int side = 0; side < LEVEL_PACE_SIDE_COUNT; side++) LevelPaceDrawSide(prompt, side);
    LevelPaceDrawCrest(prompt->art.crest);
    LevelPaceDrawTitle();
    bool picked = prompt->selected != LEVEL_PACE_CHOOSING;
    bool accepted = picked && ButtonDraw(&prompt->ok, LevelPaceOkButton());
    DrawRectangleRec(UiRoot(), Fade(BLACK, 1.0f - prompt->shown));
    if (!accepted) return LEVEL_PACE_CHOOSING;
    LevelPacePromptClose(prompt);
    return prompt->selected;
}

cJSON *LevelPaceChooseAction(LevelPace pace) {
    cJSON *fields = ServerActionCreate(LEVEL_PACE_ACTION_CHOOSE);
    if (fields) cJSON_AddStringToObject(fields, LEVEL_PACE_ACTION_FIELD, LevelPaceId(pace));
    return fields;
}
