#define PLAY_MODE_BUTTON APK_RESOURCE("Btn_CTA_gold")
#define PLAY_MODE_BUTTON_ACTIVE APK_RESOURCE("Btn_CTA_gold_active")
#define PLAY_MODE_SCREENSHOT_ENV "HOD_SHOT"
#define PLAY_MODE_BUTTON_LABEL_SCALE 0.34f
#define PLAY_MODE_BUTTON_HEIGHT 0.12f
#define PLAY_MODE_BUTTON_FALLBACK_ASPECT 3.0f
#define PLAY_MODE_BUTTON_GAP_RATIO 0.6f
#define PLAY_MODE_BUTTONS_Y 0.8f
#define PLAY_MODE_HINT_GAP_RATIO 0.08f
#define PLAY_MODE_HINT_HEIGHT_RATIO 0.6f
#define PLAY_MODE_HINT_FONT_SIZE 19.0f
#define PLAY_MODE_HINT_COLOR ((Color){230, 230, 230, 255})
#define PLAY_MODE_SHADE_HEIGHT 0.4f
#define PLAY_MODE_SHADE_COLOR ((Color){0, 0, 0, 200})
#define PLAY_MODE_NOTICE_FRAME APK_RESOURCE("Bg_Overlay_Short")
#define PLAY_MODE_NOTICE_DECLINE APK_RESOURCE("Btn_Default_grey")
#define PLAY_MODE_NOTICE_DECLINE_ACTIVE APK_RESOURCE("Btn_Default_grey_active")

typedef enum {
    PLAY_MODE_UNDECIDED,
    PLAY_MODE_LOCAL,
    PLAY_MODE_ONLINE,
    PLAY_MODE_QUIT,
} PlayModeChoice;

typedef enum {
    PLAY_MODE_NOTICE_NONE,
    PLAY_MODE_NOTICE_UPDATE_AVAILABLE,
    PLAY_MODE_NOTICE_UPDATE_REQUIRED,
} PlayModeNotice;

typedef struct {
    Texture2D splash;
    Font title_font;
    Font menu_font;
    Button local;
    Button online;
    Texture2D notice_frame;
    Texture2D notice_picture;
    Texture2D notice_loader;
    Texture2D notice_bar_track;
    Texture2D notice_bar_fill;
    Button notice_download;
    Button notice_decline;
    PlayModeNotice notice;
    bool offered_update;
    bool warned_required;
} PlayModeScreen;

static void PlayModeExpectDownloads(void) {
    LocExpectPreferred();
    PlatformExpectGameFile(ORIGINAL_APK_PATH);
    PlatformExpectGameFile(LOADING_SCREEN_SPLASH);
}

static void PlayModeScreenLoad(PlayModeScreen *screen) {
    PlayModeExpectDownloads();
    LocLoadPreferred();
    screen->splash = LoadingScreenSplashTexture();
    screen->title_font = LoadGameFont(FNT_COOL);
    screen->menu_font = LoadGameFont(FNT_MENU);
    Texture2D idle = LoadingScreenTexture(PLAY_MODE_BUTTON);
    Texture2D active = LoadingScreenTexture(PLAY_MODE_BUTTON_ACTIVE);
    Vector2 centre = {0.5f, 0.5f};
    screen->local = ButtonFromTextures(
        idle, active, LocGet("HODA_PLAY_MODE_LOCAL"), screen->title_font, centre, PLAY_MODE_BUTTON_LABEL_SCALE
    );
    screen->online = ButtonFromTextures(
        idle, active, LocGet("HODA_PLAY_MODE_ONLINE"), screen->title_font, centre, PLAY_MODE_BUTTON_LABEL_SCALE
    );
    screen->notice_frame = LoadingScreenTexture(PLAY_MODE_NOTICE_FRAME);
    if (CLIENT_UPDATE_DOWNLOAD_REPLACES_BUILD) {
        screen->notice_picture = LoadingScreenTexture(CLIENT_INSTALL_PICTURE);
        screen->notice_loader = LoadingScreenTexture(LOADING_INDICATOR_RING);
        screen->notice_bar_track = LoadingScreenTexture(CLIENT_INSTALL_BAR_TRACK);
        screen->notice_bar_fill = LoadingScreenTexture(CLIENT_INSTALL_BAR_FILL);
    }
    screen->notice_download = ButtonFromTextures(
        idle, active, LocGet("HODA_UPDATE_DOWNLOAD"), screen->title_font, centre, PLAY_MODE_BUTTON_LABEL_SCALE
    );
    screen->notice_decline = ButtonFromTextures(
        LoadingScreenTexture(PLAY_MODE_NOTICE_DECLINE),
        LoadingScreenTexture(PLAY_MODE_NOTICE_DECLINE_ACTIVE),
        NULL,
        screen->title_font,
        centre,
        PLAY_MODE_BUTTON_LABEL_SCALE
    );
    ResourceShutdown();
}

static void PlayModeScreenUnload(PlayModeScreen *screen) {
    Texture2D textures[] = {
        screen->splash,
        screen->local.idle,
        screen->local.active,
        screen->notice_frame,
        screen->notice_picture,
        screen->notice_loader,
        screen->notice_bar_track,
        screen->notice_bar_fill,
        screen->notice_decline.idle,
        screen->notice_decline.active,
    };
    for (size_t i = 0; i < sizeof(textures) / sizeof(textures[0]); i++)
        if (textures[i].id) UnloadTexture(textures[i]);
    if (screen->title_font.texture.id) UnloadFont(screen->title_font);
    if (screen->menu_font.texture.id) UnloadFont(screen->menu_font);
    LocUnload();
    *screen = (PlayModeScreen){0};
}

typedef struct {
    Rectangle first;
    Rectangle second;
} PlayModeButtonRow;

static void PlayModeDrawBackdrop(Texture2D splash) {
    Rectangle root = UiRoot();
    UiDrawTextureCover(splash, root, WHITE);
    Rectangle shade = UiRect(root, 0.0f, 1.0f, 1.0f, PLAY_MODE_SHADE_HEIGHT);
    DrawRectangleGradientV(
        (int)shade.x, (int)shade.y, (int)ceilf(shade.width), (int)ceilf(shade.height), BLANK, PLAY_MODE_SHADE_COLOR
    );
}

static PlayModeButtonRow PlayModeLayOutButtons(Texture2D idle) {
    Rectangle root = UiRoot();
    float aspect = idle.height > 0 ? (float)idle.width / (float)idle.height : PLAY_MODE_BUTTON_FALLBACK_ASPECT;
    float height = root.height * PLAY_MODE_BUTTON_HEIGHT;
    float width = height * aspect;
    float gap = height * PLAY_MODE_BUTTON_GAP_RATIO;
    Rectangle row = UiRect(root, 0.5f, PLAY_MODE_BUTTONS_Y, width * 2.0f + gap, height);
    return (PlayModeButtonRow){{row.x, row.y, width, height}, {row.x + width + gap, row.y, width, height}};
}

static void PlayModeDrawHint(Font font, const char *hint, Rectangle button) {
    float gap = button.height * PLAY_MODE_HINT_GAP_RATIO;
    Rectangle box = {
        button.x, button.y + button.height + gap, button.width, button.height * PLAY_MODE_HINT_HEIGHT_RATIO
    };
    float size = PLAY_MODE_HINT_FONT_SIZE * LoadingCanvasScale();
    MessagePopupDrawText(font, hint, box, size, PLAY_MODE_HINT_COLOR);
}

static void PlayModeRaiseNotice(PlayModeScreen *screen) {
    if (screen->notice != PLAY_MODE_NOTICE_NONE) return;
    if (!screen->warned_required && ClientUpdateStatusNow() == CLIENT_UPDATE_REQUIRED) {
        screen->warned_required = true;
        screen->notice = PLAY_MODE_NOTICE_UPDATE_REQUIRED;
    } else if (!screen->offered_update && ClientUpdateOffered()) {
        screen->offered_update = true;
        screen->notice = PLAY_MODE_NOTICE_UPDATE_AVAILABLE;
    }
}

static bool PlayModeNoticeRestarts(PlayModeScreen *screen) {
    bool required = screen->notice == PLAY_MODE_NOTICE_UPDATE_REQUIRED;
    ClientInstallPrompt prompt = {
        .frame = screen->notice_frame,
        .picture = screen->notice_picture,
        .loader = screen->notice_loader,
        .bar_track = screen->notice_bar_track,
        .bar_fill = screen->notice_bar_fill,
        .body_font = screen->menu_font,
        .title = LocGet(required ? "HODA_UPDATE_REQUIRED_TITLE" : "HODA_UPDATE_AVAILABLE_TITLE"),
        .occasion = required ? CLIENT_INSTALL_OCCASION_REQUIRED_FOR_ONLINE : CLIENT_INSTALL_OCCASION_AVAILABLE,
        .decline_label = LocGet("HODA_UPDATE_LATER"),
        .decline = &screen->notice_decline,
        .accept = &screen->notice_download,
    };
    ClientInstallPromptResult result = ClientInstallPromptDraw(&prompt);
    if (result == CLIENT_INSTALL_PROMPT_DECLINED && !required) ClientUpdateSkipOffered();
    bool escaped = !ClientInstallBusy() && IsKeyPressed(KEY_ESCAPE);
    if (escaped) ClientInstallAcknowledgeFailure();
    if (ClientInstallPromptAnswered(result) || escaped) screen->notice = PLAY_MODE_NOTICE_NONE;
    return result == CLIENT_INSTALL_PROMPT_RESTART;
}

static PlayModeChoice PlayModeScreenDraw(PlayModeScreen *screen) {
    PlayModeDrawBackdrop(screen->splash);
    PlayModeButtonRow row = PlayModeLayOutButtons(screen->local.idle);
    Rectangle local = row.first, online = row.second;
    PlayModeDrawHint(screen->menu_font, LocGet("HODA_PLAY_MODE_LOCAL_HINT"), local);
    PlayModeDrawHint(screen->menu_font, LocGet("HODA_PLAY_MODE_ONLINE_HINT"), online);
    PlayModeRaiseNotice(screen);
    bool interactive = screen->notice == PLAY_MODE_NOTICE_NONE;
    bool local_chosen = ButtonDrawEx(&screen->local, local, interactive);
    bool online_chosen = ButtonDrawEx(&screen->online, online, interactive);
    if (!interactive) return PlayModeNoticeRestarts(screen) ? PLAY_MODE_QUIT : PLAY_MODE_UNDECIDED;
    if (local_chosen) return PLAY_MODE_LOCAL;
    if (online_chosen && ClientUpdateStatusNow() == CLIENT_UPDATE_REQUIRED) {
        screen->notice = PLAY_MODE_NOTICE_UPDATE_REQUIRED;
        return PLAY_MODE_UNDECIDED;
    }
    if (online_chosen) return PLAY_MODE_ONLINE;
    return IsKeyPressed(KEY_ESCAPE) ? PLAY_MODE_QUIT : PLAY_MODE_UNDECIDED;
}

static bool PlayModeScreenRun(void) {
    const char *forced = BackendUrlOverride();
    if (forced) {
        BackendConnect(forced);
        return true;
    }
    const char *server = BackendDefaultUrl();
    if (!server || EnvFlag(PLAY_MODE_SCREENSHOT_ENV)) return true;
    PlayModeScreen screen = {0};
    PlayModeScreenLoad(&screen);
    PlayModeChoice choice = PLAY_MODE_UNDECIDED;
    while (choice == PLAY_MODE_UNDECIDED && !WindowShouldClose()) {
        WindowBeginFrame();
        ClearBackground(BLACK);
        UiFrameBegin();
        choice = PlayModeScreenDraw(&screen);
        UiFrameEnd();
        WindowEndFrame();
    }
    PlayModeScreenUnload(&screen);
    if (choice == PLAY_MODE_ONLINE) BackendConnect(server);
    return choice == PLAY_MODE_LOCAL || choice == PLAY_MODE_ONLINE;
}
