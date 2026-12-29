typedef enum { RESULT_SPLASH_VICTORY, RESULT_SPLASH_DEFEAT, RESULT_SPLASH_MAP_COMPLETE } ResultSplashKind;

typedef struct {
    GuiId texture;
    Vector3 position;
    Vector2 area;
    float start_delay;
    float rate;
    int count;
    float life;
    float smallest, largest;
    float birth_scale;
    float opaque_from, opaque_until;
    bool spins;
} ResultSplashEmitter;

typedef struct {
    Vector2 position;
    float size;
    float rotation;
    float age;
    float opacity;
} ResultSplashParticle;

typedef struct {
    Vector2 centre;
    float unit;
} ResultSplashView;

#define RESULT_SPLASH_BANNER_WIDTH 0.92f
#define RESULT_SPLASH_BANNER_ASPECT 4.0f
#define RESULT_SPLASH_BANNER_Y 0.435f
#define RESULT_SPLASH_VIEWER_DISTANCE 3.0f
#define RESULT_SPLASH_SMEAR_MESH_WIDTH 19.835f
#define RESULT_SPLASH_SMEAR_SCALE 0.426f
#define RESULT_SPLASH_NEW_MAP_SMEAR_SCALE 0.306f
#define RESULT_SPLASH_STAYS 30.0f
#define RESULT_SPLASH_SWEEP_TIME 0.083f
#define RESULT_SPLASH_SWEEP_FROM 0.1f
#define RESULT_SPLASH_SWEEP_PIVOT_X 3.873f
#define RESULT_SPLASH_TEXT_SIZE 132.0f
#define RESULT_SPLASH_NEW_MAP_TEXT_SIZE 34.0f

static const Vector3 RESULT_SPLASH_SMEAR_AT = {-0.033f, 0.335f, -4.243f};
static const Vector3 RESULT_SPLASH_NEW_MAP_SMEAR_AT = {-1.424f, -0.886f, -4.067f};
static const Vector3 RESULT_SPLASH_NEW_MAP_TEXT_AT = {0.625f, -0.747f, -3.82f};
static const Color RESULT_SPLASH_TEXT_COLOR = {240, 240, 240, 255};
static const Color RESULT_SPLASH_DEFEAT_TEXT_COLOR = {139, 0, 0, 255};
static const Color RESULT_SPLASH_MAP_GLOW = {169, 126, 182, 255};

static const ResultSplashEmitter RESULT_SPLASH_GLOW = {
    .texture = GUI_SPLASH_GLOW,
    .position = {0.252f, 0.286f, -4.546f},
    .area = {7.238f, 0.188f},
    .rate = 16.0f,
    .life = 2.0f,
    .smallest = 2.48f,
    .largest = 4.0f,
    .birth_scale = 0.15f,
    .opaque_from = 0.319f,
    .opaque_until = 0.640f,
    .spins = true
};

static const ResultSplashEmitter RESULT_SPLASH_SMOKE = {
    .texture = GUI_SPLASH_SMOKE,
    .position = {0.252f, 0.286f, -3.977f},
    .area = {7.238f, 0.188f},
    .rate = 8.0f,
    .life = 4.0f,
    .smallest = 1.26f,
    .largest = 3.0f,
    .birth_scale = 0.5f,
    .opaque_from = 0.490f,
    .opaque_until = 0.490f,
    .spins = true
};

static const ResultSplashEmitter RESULT_SPLASH_BLOTS = {
    .texture = GUI_SPLASH_INKSPLAT,
    .position = {-2.025f, 0.302f, -3.977f},
    .area = {3.7f, 1.0f},
    .rate = 16.0f,
    .count = 8,
    .life = RESULT_SPLASH_STAYS,
    .smallest = 1.5f,
    .largest = 3.0f,
    .birth_scale = 1.0f,
    .opaque_from = 0.0f,
    .opaque_until = 0.490f,
    .spins = true
};

static const ResultSplashEmitter RESULT_SPLASH_NEW_MAP_MARKER = {
    .texture = GUI_FTUE_ARROW_SMALL,
    .position = {1.024f, -0.795f, -3.599f},
    .rate = 1.0f,
    .life = 1.0f,
    .smallest = 0.7f,
    .largest = 0.7f,
    .birth_scale = 1.0f,
    .opaque_from = 0.175f,
    .opaque_until = 0.716f
};

static const float RESULT_SPLASH_RIBBON_LEFT[14][4] = {
    {2.9581f, -1.0548f, 0.1963f, 0.0000f},
    {4.2316f, -0.9812f, 0.0000f, 0.0419f},
    {2.9581f, -0.9812f, 0.1963f, 0.0419f},
    {4.2316f, -1.0548f, 0.0000f, 0.0000f},
    {2.3389f, -1.0548f, 0.2918f, 0.0000f},
    {2.3614f, -0.9812f, 0.2883f, 0.0419f},
    {1.7381f, -0.3748f, 0.3844f, 0.3875f},
    {1.6432f, -0.3748f, 0.3990f, 0.3875f},
    {2.3389f, 0.3052f, 0.2918f, 0.7751f},
    {2.3614f, 0.2316f, 0.2883f, 0.7331f},
    {2.9581f, 0.3052f, 0.1963f, 0.7751f},
    {2.9581f, 0.2316f, 0.1963f, 0.7331f},
    {4.2316f, 0.3052f, 0.0000f, 0.7751f},
    {4.2316f, 0.2316f, 0.0000f, 0.7331f}
};
static const unsigned char RESULT_SPLASH_RIBBON_I[36] = {0, 1, 2, 0, 3, 1, 2, 4,  0, 2, 5,  4,  6,  4,  5,  6,  7,  4,
                                                         6, 8, 7, 6, 9, 8, 9, 10, 8, 9, 11, 10, 11, 12, 10, 11, 13, 12};

static void ResultSplashChevron(float xpoint, float xopen, float bcy, Color tint) {
    const float dxp = 1.6432f, dxo = 4.2316f, dycy = -0.3748f;
    float xs = (xopen - xpoint) / (dxo - dxp);
    float ys = fabsf(xs);
    Texture2D grunge = GuiTex(GUI_SPLASH_GRUNGE);
    rlSetTexture(grunge.id);
    rlBegin(RL_TRIANGLES);
    rlColor4ub(tint.r, tint.g, tint.b, tint.a);
    for (int k = 0; k < 36; k++) {
        const float *r = RESULT_SPLASH_RIBBON_LEFT[RESULT_SPLASH_RIBBON_I[k]];
        rlTexCoord2f(r[2], r[3]);
        rlVertex2f(xpoint + (r[0] - dxp) * xs, bcy - (r[1] - dycy) * ys);
    }
    rlEnd();
    rlSetTexture(0);
}

static void ResultSplashChevronsDraw(Rectangle banner, bool won) {
    Color color = won ? (Color){40, 220, 70, 235} : (Color){225, 34, 22, 235};
    float cx = banner.x + banner.width * 0.5f, cy = banner.y + banner.height * 0.5f;
    rlDisableBackfaceCulling();
    ResultSplashChevron(cx - banner.width * 0.47f, cx - banner.width * 0.29f, cy, color);
    ResultSplashChevron(cx + banner.width * 0.47f, cx + banner.width * 0.29f, cy, color);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}

static ResultSplashView ResultSplashViewFor(float screen_w, float screen_h) {
    float banner = screen_w * RESULT_SPLASH_BANNER_WIDTH;
    return (ResultSplashView){
        {screen_w * 0.5f, screen_h * RESULT_SPLASH_BANNER_Y},
        banner / (RESULT_SPLASH_SMEAR_MESH_WIDTH * RESULT_SPLASH_SMEAR_SCALE)
    };
}

static float ResultSplashNearness(Vector3 at) {
    return (RESULT_SPLASH_VIEWER_DISTANCE - RESULT_SPLASH_SMEAR_AT.z) / (RESULT_SPLASH_VIEWER_DISTANCE - at.z);
}

static Vector2 ResultSplashPoint(ResultSplashView view, Vector3 at) {
    float near = ResultSplashNearness(at);
    return (Vector2){
        view.centre.x - (at.x * near - RESULT_SPLASH_SMEAR_AT.x) * view.unit,
        view.centre.y - (at.y * near - RESULT_SPLASH_SMEAR_AT.y) * view.unit
    };
}

static float ResultSplashChance(int particle, int trait) {
    unsigned int bits = (unsigned int)particle * 374761393u + (unsigned int)trait * 668265263u;
    bits = (bits ^ (bits >> 13)) * 1274126177u;
    return (float)((bits ^ (bits >> 16)) & 0xffffu) / 65535.0f;
}

static float ResultSplashOpacity(const ResultSplashEmitter *emitter, float age) {
    if (age < emitter->opaque_from) return age / emitter->opaque_from;
    if (age > emitter->opaque_until) return Clamp((1.0f - age) / (1.0f - emitter->opaque_until), 0.0f, 1.0f);
    return 1.0f;
}

static int ResultSplashFirstAlive(const ResultSplashEmitter *emitter, float elapsed) {
    float oldest_birth = elapsed - emitter->start_delay - emitter->life;
    return oldest_birth < 0.0f ? 0 : (int)(oldest_birth * emitter->rate) + 1;
}

static bool
ResultSplashParticleAt(const ResultSplashEmitter *emitter, int index, float elapsed, ResultSplashParticle *particle) {
    float lived = elapsed - emitter->start_delay - (float)index / emitter->rate;
    if (lived < 0.0f || (emitter->count > 0 && index >= emitter->count)) return false;
    float age = fminf(lived / emitter->life, 1.0f);
    float full_size = Lerp(emitter->smallest, emitter->largest, ResultSplashChance(index, 0));
    *particle = (ResultSplashParticle){
        .position =
            {(ResultSplashChance(index, 1) - 0.5f) * emitter->area.x,
             (ResultSplashChance(index, 2) - 0.5f) * emitter->area.y},
        .size = full_size * Lerp(emitter->birth_scale, 1.0f, age),
        .rotation = emitter->spins ? ResultSplashChance(index, 3) * 360.0f : 0.0f,
        .age = age,
        .opacity = ResultSplashOpacity(emitter, age)
    };
    return true;
}

static Color ResultSplashGlowColor(Color tint, float age) {
    static const struct {
        float age;
        Color color;
    } KEYS[] = {
        {0.0f, {255, 255, 255, 255}},
        {0.316f, {255, 216, 0, 255}},
        {0.636f, {231, 136, 0, 255}},
        {1.0f, {255, 108, 0, 255}}
    };
    int key = 0;
    while (key < (int)(sizeof(KEYS) / sizeof(KEYS[0])) - 2 && age > KEYS[key + 1].age) key++;
    float between = Clamp((age - KEYS[key].age) / (KEYS[key + 1].age - KEYS[key].age), 0.0f, 1.0f);
    return ColorTint(ColorLerp(KEYS[key].color, KEYS[key + 1].color, between), tint);
}

static void
ResultSplashEmitterDraw(ResultSplashView view, const ResultSplashEmitter *emitter, Color tint, float elapsed) {
    Texture2D texture = GuiTex(emitter->texture);
    Rectangle source = {0.0f, 0.0f, (float)texture.width, (float)texture.height};
    Vector2 origin = ResultSplashPoint(view, emitter->position);
    float unit = view.unit * ResultSplashNearness(emitter->position);
    ResultSplashParticle particle;
    for (int i = ResultSplashFirstAlive(emitter, elapsed); ResultSplashParticleAt(emitter, i, elapsed, &particle);
         i++) {
        float size = particle.size * unit;
        Vector2 at = Vector2Add(origin, Vector2Scale(particle.position, unit));
        Color color = emitter == &RESULT_SPLASH_GLOW ? ResultSplashGlowColor(tint, particle.age) : tint;
        color.a = (unsigned char)(255.0f * particle.opacity);
        DrawTexturePro(
            texture,
            source,
            (Rectangle){at.x, at.y, size, size},
            (Vector2){size * 0.5f, size * 0.5f},
            particle.rotation,
            color
        );
    }
}

static Rectangle ResultSplashSmearRect(ResultSplashView view, Vector3 at, float scale) {
    Vector2 centre = ResultSplashPoint(view, at);
    float width = RESULT_SPLASH_SMEAR_MESH_WIDTH * scale * ResultSplashNearness(at) * view.unit;
    float height = width / RESULT_SPLASH_BANNER_ASPECT;
    return (Rectangle){centre.x - width * 0.5f, centre.y - height * 0.5f, width, height};
}

static Rectangle ResultSplashSweptSmear(ResultSplashView view, Rectangle smear, float elapsed) {
    float pivot = view.centre.x - RESULT_SPLASH_SWEEP_PIVOT_X * view.unit;
    float swept = Clamp(elapsed / RESULT_SPLASH_SWEEP_TIME, 0.0f, 1.0f);
    float stretch = Lerp(RESULT_SPLASH_SWEEP_FROM, 1.0f, swept);
    return (Rectangle){pivot + (smear.x - pivot) * stretch, smear.y, smear.width * stretch, smear.height};
}

static void ResultSplashTextDraw(const char *text, Vector2 at, float size, Color color) {
    float shadow = size * 0.02f + 1.0f;
    Font font = GuiFont(FNT_COOL);
    DrawTextEx(font, text, (Vector2){at.x + shadow, at.y + shadow}, size, 1.0f, (Color){0, 0, 0, 140});
    DrawTextEx(font, text, at, size, 1.0f, color);
}

static void ResultSplashMessageDraw(ResultSplashView view, const char *message, float fit_width, Color color) {
    Font font = GuiFont(FNT_COOL);
    float width = MeasureTextEx(font, message, RESULT_SPLASH_TEXT_SIZE, 1.0f).x;
    float size = width > fit_width ? RESULT_SPLASH_TEXT_SIZE * fit_width / width : RESULT_SPLASH_TEXT_SIZE;
    Vector2 area = MeasureTextEx(font, message, size, 1.0f);
    ResultSplashTextDraw(message, (Vector2){view.centre.x - area.x * 0.5f, view.centre.y - area.y * 0.5f}, size, color);
}

static void ResultSplashNewMapDraw(ResultSplashView view, float elapsed) {
    Rectangle smear = ResultSplashSmearRect(view, RESULT_SPLASH_NEW_MAP_SMEAR_AT, RESULT_SPLASH_NEW_MAP_SMEAR_SCALE);
    UiDrawTexture(GuiTex(GUI_SPLASH_INKSMEAR), smear, BLACK);
    ResultSplashEmitterDraw(view, &RESULT_SPLASH_NEW_MAP_MARKER, WHITE, elapsed);
    const char *text = LocGet("MAP_PVE_NEWMAPUNLOCK");
    Vector2 at = ResultSplashPoint(view, RESULT_SPLASH_NEW_MAP_TEXT_AT);
    at.y -= MeasureTextEx(GuiFont(FNT_COOL), text, RESULT_SPLASH_NEW_MAP_TEXT_SIZE, 1.0f).y * 0.5f;
    ResultSplashTextDraw(text, at, RESULT_SPLASH_NEW_MAP_TEXT_SIZE, RESULT_SPLASH_TEXT_COLOR);
}

static void ResultSplashDraw(
    ResultSplashKind kind, const char *message, bool new_map, float elapsed, float screen_w, float screen_h
) {
    ResultSplashView view = ResultSplashViewFor(screen_w, screen_h);
    Rectangle banner = ResultSplashSmearRect(view, RESULT_SPLASH_SMEAR_AT, RESULT_SPLASH_SMEAR_SCALE);

    if (kind != RESULT_SPLASH_DEFEAT) {
        BeginBlendMode(BLEND_ADDITIVE);
        Color glow = kind == RESULT_SPLASH_MAP_COMPLETE ? RESULT_SPLASH_MAP_GLOW : WHITE;
        ResultSplashEmitterDraw(view, &RESULT_SPLASH_GLOW, glow, elapsed);
        EndBlendMode();
    }

    Rectangle smear = kind == RESULT_SPLASH_MAP_COMPLETE ? ResultSplashSweptSmear(view, banner, elapsed) : banner;
    UiDrawTexture(GuiTex(GUI_SPLASH_INKSMEAR), smear, BLACK);
    if (kind == RESULT_SPLASH_DEFEAT) ResultSplashEmitterDraw(view, &RESULT_SPLASH_SMOKE, BLACK, elapsed);
    ResultSplashEmitterDraw(view, &RESULT_SPLASH_BLOTS, BLACK, elapsed);

    if (kind != RESULT_SPLASH_MAP_COMPLETE) {
        ResultSplashChevronsDraw(banner, kind == RESULT_SPLASH_VICTORY);
        if (new_map) ResultSplashNewMapDraw(view, elapsed);
    }
    Color text = kind == RESULT_SPLASH_DEFEAT ? RESULT_SPLASH_DEFEAT_TEXT_COLOR : RESULT_SPLASH_TEXT_COLOR;
    ResultSplashMessageDraw(view, message, banner.width * 0.5f, text);
}
