#define LOADING_SCREEN_SPLASH GUI_5X_DIR "Bg_DASplash.png"
#define LOADING_SCREEN_SPLASH_BEFORE_5X_ART APK_RESOURCE("Bg_DASplash")
#define LOADING_SCREEN_PLATE APK_RESOURCE("loader_message")
#define LOADING_INDICATOR_RING APK_RESOURCE("loadingSmooth")
#define LOADING_SCREEN_MESSAGE_KEY "LOADING_MESSAGE_LOGIN"
#define LOADING_PREFAB_CANVAS_HEIGHT 564.0f
#define LOADING_SCREEN_SPINNER_X 0.01f
#define LOADING_SCREEN_SPINNER_Y 0.02f
#define LOADING_SCREEN_SPINNER_HEIGHT 0.15f
#define LOADING_SCREEN_MESSAGE_X 0.5f
#define LOADING_SCREEN_MESSAGE_Y 0.5f
#define LOADING_SCREEN_MESSAGE_WIDTH 1.9f
#define LOADING_SCREEN_MESSAGE_HEIGHT 0.19f
#define LOADING_SCREEN_MESSAGE_ASPECT 5.535f
#define LOADING_SCREEN_LABEL_SIZE 0.8f
#define LOADING_SCREEN_LABEL_FONT_SIZE 22.0f
#define LOADING_LABEL_COLOR ((Color){230, 230, 230, 255})
#define LOADING_INDICATOR_TURNS_PER_SECOND 1.0f
#define LOADING_PROGRESS_CONTAINER_X 0.5f
#define LOADING_PROGRESS_CONTAINER_Y 0.25f
#define LOADING_PROGRESS_CONTAINER_WIDTH 0.7f
#define LOADING_PROGRESS_CONTAINER_HEIGHT 0.88f
#define LOADING_BAR_TRACK APK_RESOURCE("Bar_ProgBarBg_v4")
#define LOADING_BAR_FILL APK_RESOURCE("Meter_LoadingFill")
#define LOADING_BAR_CONTAINER_X 0.5f
#define LOADING_BAR_CONTAINER_Y 1.0f
#define LOADING_BAR_CONTAINER_WIDTH 0.76f
#define LOADING_BAR_CONTAINER_HEIGHT 0.05f
#define LOADING_BAR_X 0.5f
#define LOADING_BAR_Y 0.5f
#define LOADING_BAR_WIDTH 0.965f
#define LOADING_BAR_HEIGHT 0.35f
#define LOADING_BAR_MINIMUM_FILL_PIXELS 10.0f
#define LOADING_BAR_TRACK_BORDER_PIXELS 7.0f
#define LOADING_PERCENT_LABEL_X 0.5f
#define LOADING_PERCENT_LABEL_Y 0.99f
#define LOADING_PERCENT_LABEL_WIDTH 0.5f
#define LOADING_PERCENT_LABEL_HEIGHT 0.1f
#define LOADING_PERCENT_FONT_SIZE 26.0f
#define LOADING_PERCENT_MAX 100
#define LOADING_PERCENT_TEXT_CAP 16
#define LOADING_REFRESH_SECONDS 0.1
#define LOADING_PLAYER_ID_KEY "OPTIONS_PLAYER_ID"
#define LOADING_PLAYER_ID_X 0.0066f
#define LOADING_PLAYER_ID_Y 0.0072f
#define LOADING_PLAYER_ID_WIDTH 0.2871f
#define LOADING_PLAYER_ID_HEIGHT 0.0366f
#define LOADING_PLAYER_ID_TEXT_CAP 128
#define LOADING_PLAYER_ID_SHADOW ((Color){77, 77, 77, 255})

typedef enum {
    STARTUP_HOME_INTERFACE = 5,
    STARTUP_HOME_SCENE = 15,
    STARTUP_HEROES_SCENE = 25,
    STARTUP_BATTLE = 30,
    STARTUP_HERO_PORTRAITS = 80,
    STARTUP_STORE = 88,
    STARTUP_MAPS = 96,
} StartupPercent;

typedef struct {
    Texture2D track;
    Texture2D fill;
} LoadingBar;

typedef struct {
    Texture2D splash;
    Texture2D plate;
    Texture2D ring;
    LoadingBar bar;
    const char *message;
    int percent;
    double presented_at;
} LoadingScreen;

static LoadingScreen loading_screen;

static Texture2D LoadingScreenTextureFrom(Image image, const char *ref) {
    Texture2D texture = LoadTextureFromImage(image);
    if (texture.id == 0) TraceLog(LOG_WARNING, "LoadingScreen: failed to load %s", ref);
    SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    return texture;
}

static Texture2D LoadingScreenTexture(const char *ref) {
    Image image = ResourceLoadImage(ref);
    Texture2D texture = LoadingScreenTextureFrom(image, ref);
    UnloadImage(image);
    return texture;
}

static Texture2D LoadingScreenSplashTexture(void) {
    return LoadingScreenTexture(
        ResourceExists(LOADING_SCREEN_SPLASH) ? LOADING_SCREEN_SPLASH : LOADING_SCREEN_SPLASH_BEFORE_5X_ART
    );
}

static Texture2D LoadingScreenRingTexture(void) {
    Image image = ResourceLoadImage(LOADING_INDICATOR_RING);
    WindowSetLoaderArt(image);
    Texture2D texture = LoadingScreenTextureFrom(image, LOADING_INDICATOR_RING);
    UnloadImage(image);
    return texture;
}

static Rectangle LoadingFitAspect(Rectangle parent, float x, float y, float width, float height, float aspect) {
    float fitted_height = parent.height * height;
    float fitted_width = fminf(parent.width * width, fitted_height * aspect);
    return UiRect(parent, x, y, fitted_width, fitted_height);
}

void LoadingIndicatorDraw(Texture2D ring, Rectangle box) {
    float half_width = box.width * 0.5f, half_height = box.height * 0.5f;
    Rectangle src = {0.0f, 0.0f, (float)ring.width, (float)ring.height};
    Rectangle dst = {box.x + half_width, box.y + half_height, box.width, box.height};
    float counter_clockwise = -fmodf((float)GetTime() * LOADING_INDICATOR_TURNS_PER_SECOND * 360.0f, 360.0f);
    DrawTexturePro(ring, src, dst, (Vector2){half_width, half_height}, counter_clockwise, WHITE);
}

Rectangle LoadingIndicatorBox(Rectangle parent, float x, float y, float height) {
    return LoadingFitAspect(parent, x, y, 1.0f, height, 1.0f);
}

void LoadingScreenDrawRing(Texture2D ring, Rectangle root) {
    if (WindowShowPageLoader()) return;
    LoadingIndicatorDraw(
        ring,
        LoadingIndicatorBox(root, LOADING_SCREEN_SPINNER_X, LOADING_SCREEN_SPINNER_Y, LOADING_SCREEN_SPINNER_HEIGHT)
    );
}

static bool LoadingFillVisible(int percent) {
    return percent > 0;
}

static bool LoadingBarVisible(int percent) {
    return percent > 0 && percent < LOADING_PERCENT_MAX;
}

static float LoadingCanvasScale(void) {
    return UiHeight() / LOADING_PREFAB_CANVAS_HEIGHT;
}

static void LoadingDrawHorizontalSlices(Texture2D texture, Rectangle box, float border_pixels) {
    float border = fminf(border_pixels * LoadingCanvasScale(), box.width * 0.5f);
    float edge = fminf(border_pixels, texture.width * 0.5f);
    float height = (float)texture.height;
    Rectangle sources[] = {
        {0.0f, 0.0f, edge, height},
        {edge, 0.0f, texture.width - edge * 2.0f, height},
        {texture.width - edge, 0.0f, edge, height},
    };
    Rectangle targets[] = {
        {box.x, box.y, border, box.height},
        {box.x + border, box.y, box.width - border * 2.0f, box.height},
        {box.x + box.width - border, box.y, border, box.height},
    };
    for (int i = 0; i < 3; i++) DrawTexturePro(texture, sources[i], targets[i], (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
}

static void LoadingDrawBar(const LoadingBar *art, Rectangle root, int percent) {
    Rectangle container = UiRect(
        root,
        LOADING_PROGRESS_CONTAINER_X,
        LOADING_PROGRESS_CONTAINER_Y,
        LOADING_PROGRESS_CONTAINER_WIDTH,
        LOADING_PROGRESS_CONTAINER_HEIGHT
    );
    Rectangle track = UiRect(
        container,
        LOADING_BAR_CONTAINER_X,
        LOADING_BAR_CONTAINER_Y,
        LOADING_BAR_CONTAINER_WIDTH,
        LOADING_BAR_CONTAINER_HEIGHT
    );
    LoadingDrawHorizontalSlices(art->track, track, LOADING_BAR_TRACK_BORDER_PIXELS);
    if (!LoadingFillVisible(percent)) return;
    Rectangle bar = UiRect(track, LOADING_BAR_X, LOADING_BAR_Y, LOADING_BAR_WIDTH, LOADING_BAR_HEIGHT);
    float filled = bar.width * (float)percent / (float)LOADING_PERCENT_MAX;
    bar.width = fmaxf(filled, LOADING_BAR_MINIMUM_FILL_PIXELS * LoadingCanvasScale());
    UiDrawTexture(art->fill, bar, WHITE);
}

static void LoadingDrawPercent(Font font, Rectangle root, int percent) {
    char text[LOADING_PERCENT_TEXT_CAP];
    snprintf(text, sizeof(text), "%d%%", percent);
    WindowHidePageProgress();
    Rectangle box = UiRect(
        root,
        LOADING_PERCENT_LABEL_X,
        LOADING_PERCENT_LABEL_Y,
        LOADING_PERCENT_LABEL_WIDTH,
        LOADING_PERCENT_LABEL_HEIGHT
    );
    UiDrawTextCentered(font, text, box, LOADING_PERCENT_FONT_SIZE * LoadingCanvasScale(), WHITE);
}

static LoadingBar LoadingBarTextures(void) {
    return (LoadingBar){
        .track = LoadingScreenTexture(LOADING_BAR_TRACK), .fill = LoadingScreenTexture(LOADING_BAR_FILL)
    };
}

void LoadingScreenBegin(void) {
    loading_screen.splash = LoadingScreenSplashTexture();
    loading_screen.plate = LoadingScreenTexture(LOADING_SCREEN_PLATE);
    loading_screen.ring = LoadingScreenRingTexture();
    loading_screen.bar = LoadingBarTextures();
    loading_screen.message = NULL;
    loading_screen.percent = 0;
}

Texture2D LoadingScreenSplash(void) {
    return loading_screen.splash;
}

void LoadingScreenShowMessage(void) {
    loading_screen.message = LocGet(LOADING_SCREEN_MESSAGE_KEY);
}

static void LoadingScreenDrawPlayerId(Rectangle root) {
    const char *player_id = BackendCurrentPlayerId();
    if (!player_id) return;
    char text[LOADING_PLAYER_ID_TEXT_CAP];
    LocFormat1(text, sizeof(text), LOADING_PLAYER_ID_KEY, player_id);
    Rectangle box =
        UiRect(root, LOADING_PLAYER_ID_X, LOADING_PLAYER_ID_Y, LOADING_PLAYER_ID_WIDTH, LOADING_PLAYER_ID_HEIGHT);
    Font font = GuiFont(FNT_MENU);
    float size = UiFitTextSize(font, text, box.height, 1.0f, box.width);
    float shadow = LoadingCanvasScale();
    Rectangle dropped = {box.x + shadow, box.y + shadow, box.width, box.height};
    UiDrawTextLeftMiddle(font, text, dropped, size, LOADING_PLAYER_ID_SHADOW);
    UiDrawTextLeftMiddle(font, text, box, size, WHITE);
}

static void LoadingScreenDraw(void) {
    Rectangle root = UiRoot();
    UiDrawTextureCover(loading_screen.splash, root, WHITE);
    LoadingScreenDrawRing(loading_screen.ring, root);
    if (!loading_screen.message) return;
    LoadingScreenDrawPlayerId(root);
    if (LoadingBarVisible(loading_screen.percent)) {
        LoadingDrawBar(&loading_screen.bar, root, loading_screen.percent);
        LoadingDrawPercent(GuiFont(FNT_MENU), root, loading_screen.percent);
    }
    Rectangle container = LoadingFitAspect(
        root,
        LOADING_SCREEN_MESSAGE_X,
        LOADING_SCREEN_MESSAGE_Y,
        LOADING_SCREEN_MESSAGE_WIDTH,
        LOADING_SCREEN_MESSAGE_HEIGHT,
        LOADING_SCREEN_MESSAGE_ASPECT
    );
    UiDrawTexture(loading_screen.plate, container, WHITE);
    Rectangle label = UiRect(container, 0.5f, 0.5f, LOADING_SCREEN_LABEL_SIZE, LOADING_SCREEN_LABEL_SIZE);
    float font_size = LOADING_SCREEN_LABEL_FONT_SIZE * LoadingCanvasScale();
    UiDrawTextCentered(GuiFont(FNT_MENU), loading_screen.message, label, font_size, LOADING_LABEL_COLOR);
}

void LoadingScreenPresent(void) {
    WindowBeginFrame();
    ClearBackground(BLACK);
    UiFrameBegin();
    LoadingScreenDraw();
    UiFrameEnd();
    WindowEndFrame();
    loading_screen.presented_at = GetTime();
}

void LoadingScreenAdvance(StartupPercent reached) {
    loading_screen.percent = reached;
    LoadingScreenPresent();
}

static int LoadingPercentBetween(StartupPercent from, StartupPercent to, int done, int total) {
    return total > 0 ? from + (to - from) * done / total : to;
}

void LoadingScreenAdvanceWithin(StartupPercent from, StartupPercent to, int done, int total) {
    if (!loading_screen.message) return;
    loading_screen.percent = LoadingPercentBetween(from, to, done, total);
    if (GetTime() - loading_screen.presented_at >= LOADING_REFRESH_SECONDS) LoadingScreenPresent();
}

void LoadingScreenEnd(void) {
    UnloadTexture(loading_screen.splash);
    UnloadTexture(loading_screen.plate);
    UnloadTexture(loading_screen.ring);
    UnloadTexture(loading_screen.bar.track);
    UnloadTexture(loading_screen.bar.fill);
    loading_screen = (LoadingScreen){0};
}
