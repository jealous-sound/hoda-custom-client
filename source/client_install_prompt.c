#define CLIENT_INSTALL_PROMPT_TEXT_CAP 512
#define CLIENT_INSTALL_PROMPT_VERSION_FORMAT "<color=orange>%s</color>"
#define CLIENT_INSTALL_PICTURE                                                                                         \
    CACHE_BUNDLE_RESOURCE("Interstitial_GenericAnnouncement", "tex.Interstitial_GenericAnnouncement")
#define CLIENT_INSTALL_BAR_TRACK APK_RESOURCE("Bar_ProgBarBg_v4")
#define CLIENT_INSTALL_BAR_FILL APK_RESOURCE("Meter_LoadingFill")
#define CLIENT_INSTALL_RESTART_NOTICE_SECONDS 1.5
#define CLIENT_INSTALL_BUTTON_FALLBACK "Update"
#define CLIENT_INSTALL_CANCEL_FALLBACK "Cancel"
#define CLIENT_INSTALL_AVAILABLE_FALLBACK                                                                              \
    "Heroes of Dragon Age {0} is out. Update now to get the latest heroes and fixes."
#define CLIENT_INSTALL_REQUIRED_FALLBACK                                                                               \
    "This version can no longer play online. Update to Heroes of Dragon Age {0} to keep playing online."
#define CLIENT_INSTALL_REQUIRED_FOR_ONLINE_FALLBACK                                                                    \
    "Online play needs a newer version. Update to Heroes of Dragon Age {0} to play online, or start a local game."
#define CLIENT_INSTALL_RETRY_FALLBACK "Try Again"
#define CLIENT_INSTALL_CONNECTION_FALLBACK                                                                             \
    "Heroes of Dragon Age was unable to connect to the server. Please check your Internet connection."
#define CLIENT_INSTALL_RESTARTING_FALLBACK "Heroes of Dragon Age {0} is installed. Restarting..."
#define CLIENT_INSTALL_FAILED_FALLBACK                                                                                 \
    "The update could not be installed. Download Heroes of Dragon Age {0} from the website instead."
#define CLIENT_INSTALL_FRAME_HEIGHT 0.78f
#define CLIENT_INSTALL_FRAME_ASPECT (961.0f / 648.0f)
#define CLIENT_INSTALL_TITLE_SIZE 30.0f
#define CLIENT_INSTALL_MESSAGE_SIZE 24.0f
#define CLIENT_INSTALL_BAR_Y 0.57f
#define CLIENT_INSTALL_BAR_TRACK_BORDER 7
#define CLIENT_INSTALL_BAR_FILL_INSET 8.0f
#define CLIENT_INSTALL_BAR_FILL_HEIGHT 0.35f
#define CLIENT_INSTALL_BAR_MINIMUM_FILL 10.0f
#define CLIENT_INSTALL_ACCEPT_Y 0.72f
#define CLIENT_INSTALL_DECLINE_Y 1.0f
#define CLIENT_INSTALL_BUTTON_HEIGHT 0.2f

static const Color CLIENT_INSTALL_TITLE_COLOR = {246, 226, 170, 255};
static const Rectangle CLIENT_INSTALL_TITLE_PLACE = {0.075f, 0.11f, 0.85f, 0.08f};
static const Rectangle CLIENT_INSTALL_PICTURE_PLACE = {0.0885f, 0.245f, 0.4182f, 0.62f};
static const Rectangle CLIENT_INSTALL_COLUMN_PLACE = {0.545f, 0.245f, 0.365f, 0.62f};
static const Rectangle CLIENT_INSTALL_BARE_COLUMN_PLACE = {0.2f, 0.245f, 0.6f, 0.62f};
static const Rectangle CLIENT_INSTALL_MESSAGE_PLACE = {0.0f, 0.0f, 1.0f, 0.52f};
static const Rectangle CLIENT_INSTALL_LOADER_PLACE = {0.0f, 0.1f, 1.0f, 0.29f};

typedef enum {
    CLIENT_INSTALL_OCCASION_AVAILABLE,
    CLIENT_INSTALL_OCCASION_REQUIRED,
    CLIENT_INSTALL_OCCASION_REQUIRED_FOR_ONLINE,
    CLIENT_INSTALL_OCCASION_COUNT,
} ClientInstallOccasion;

typedef enum {
    CLIENT_INSTALL_PROMPT_OPEN,
    CLIENT_INSTALL_PROMPT_DECLINED,
    CLIENT_INSTALL_PROMPT_WEBSITE,
    CLIENT_INSTALL_PROMPT_ABANDONED,
    CLIENT_INSTALL_PROMPT_RESTART,
} ClientInstallPromptResult;

typedef struct {
    const char *website_key;
    const char *install_key;
    const char *install_fallback;
} ClientInstallWording;

typedef struct {
    Texture2D frame;
    Texture2D picture;
    Texture2D loader;
    Texture2D bar_track;
    Texture2D bar_fill;
    Font body_font;
    const char *title;
    ClientInstallOccasion occasion;
    const char *fixed_message;
    const char *decline_label;
    Button *decline;
    Button *accept;
} ClientInstallPrompt;

typedef struct {
    bool showing;
    double since;
} ClientInstallRestartNotice;

static ClientInstallRestartNotice client_install_restart_notice;

static const ClientInstallWording client_install_wording[CLIENT_INSTALL_OCCASION_COUNT] = {
    [CLIENT_INSTALL_OCCASION_AVAILABLE] =
        {"HODA_UPDATE_AVAILABLE_MESSAGE", "HODA_UPDATE_AVAILABLE_INSTALL_MESSAGE", CLIENT_INSTALL_AVAILABLE_FALLBACK},
    [CLIENT_INSTALL_OCCASION_REQUIRED] =
        {"HODA_UPDATE_REQUIRED_MESSAGE", "HODA_UPDATE_REQUIRED_INSTALL_MESSAGE", CLIENT_INSTALL_REQUIRED_FALLBACK},
    [CLIENT_INSTALL_OCCASION_REQUIRED_FOR_ONLINE] = {
        "HODA_UPDATE_REQUIRED_ONLINE_MESSAGE",
        "HODA_UPDATE_REQUIRED_ONLINE_INSTALL_MESSAGE",
        CLIENT_INSTALL_REQUIRED_FOR_ONLINE_FALLBACK
    },
};

static bool ClientInstallPromptAnswered(ClientInstallPromptResult result) {
    return result == CLIENT_INSTALL_PROMPT_DECLINED || result == CLIENT_INSTALL_PROMPT_WEBSITE ||
           result == CLIENT_INSTALL_PROMPT_ABANDONED;
}

static bool ClientInstallRestartNoticeRead(void) {
    ClientInstallRestartNotice *notice = &client_install_restart_notice;
    if (!notice->showing) *notice = (ClientInstallRestartNotice){.showing = true, .since = GetTime()};
    return GetTime() - notice->since >= CLIENT_INSTALL_RESTART_NOTICE_SECONDS;
}

static void ClientInstallVersionText(const char *format, const char *version, char *out, size_t capacity) {
    char highlighted[CLIENT_INSTALL_PROMPT_TEXT_CAP];
    snprintf(highlighted, sizeof(highlighted), CLIENT_INSTALL_PROMPT_VERSION_FORMAT, version);
    const char *arguments[] = {highlighted};
    LocFormatTextArgs(out, capacity, format, arguments, 1);
}

static void ClientInstallOfferText(const ClientInstallPrompt *prompt, bool installable, char *out, size_t capacity) {
    if (prompt->fixed_message) {
        StrCopy(out, (int)capacity, prompt->fixed_message);
        return;
    }
    const ClientInstallWording *wording = &client_install_wording[prompt->occasion];
    ClientRelease release = ClientUpdateCurrentRelease();
    const char *format =
        installable ? LocGetOr(wording->install_key, wording->install_fallback) : LocGet(wording->website_key);
    ClientInstallVersionText(format, release.latest, out, capacity);
}

static Rectangle ClientInstallSection(Rectangle parent, Rectangle share) {
    return (Rectangle){
        parent.x + parent.width * share.x,
        parent.y + parent.height * share.y,
        parent.width * share.width,
        parent.height * share.height,
    };
}

static Rectangle ClientInstallButtonBox(Rectangle column, const Button *button, float y) {
    float height = column.height * CLIENT_INSTALL_BUTTON_HEIGHT;
    return UiRect(column, 0.5f, y, height * ButtonAspect(button), height);
}

static Rectangle ClientInstallPromptDrawWindow(const ClientInstallPrompt *prompt) {
    float height = UI_DESIGN_H * CLIENT_INSTALL_FRAME_HEIGHT;
    float width = fminf(height * CLIENT_INSTALL_FRAME_ASPECT, UiFullScaleWidth());
    Rectangle window = {(UiWidth() - width) * 0.5f, (UiHeight() - height) * 0.5f, width, height};
    MessagePopupDrawFrameAt(prompt->frame, window);
    MessagePopupDrawText(
        prompt->body_font,
        prompt->title,
        ClientInstallSection(window, CLIENT_INSTALL_TITLE_PLACE),
        CLIENT_INSTALL_TITLE_SIZE,
        CLIENT_INSTALL_TITLE_COLOR
    );
    if (!prompt->picture.id) return ClientInstallSection(window, CLIENT_INSTALL_BARE_COLUMN_PLACE);
    UiDrawTexture(prompt->picture, ClientInstallSection(window, CLIENT_INSTALL_PICTURE_PLACE), WHITE);
    return ClientInstallSection(window, CLIENT_INSTALL_COLUMN_PLACE);
}

static void ClientInstallPromptDrawMessage(const ClientInstallPrompt *prompt, const char *message, Rectangle box) {
    float size = MessagePopupFitSize(prompt->body_font, message, box, CLIENT_INSTALL_MESSAGE_SIZE);
    MessagePopupDrawText(prompt->body_font, message, box, size, MESSAGE_POPUP_TEXT_COLOR);
}

static MessagePopupChoice
ClientInstallPromptDrawChoice(const ClientInstallPrompt *prompt, const char *message, const char *accept_label) {
    Rectangle column = ClientInstallPromptDrawWindow(prompt);
    ClientInstallPromptDrawMessage(prompt, message, ClientInstallSection(column, CLIENT_INSTALL_MESSAGE_PLACE));
    prompt->accept->label = accept_label;
    prompt->decline->label = prompt->decline_label;
    bool accepted = ButtonDraw(prompt->accept, ClientInstallButtonBox(column, prompt->accept, CLIENT_INSTALL_ACCEPT_Y));
    bool declined =
        ButtonDraw(prompt->decline, ClientInstallButtonBox(column, prompt->decline, CLIENT_INSTALL_DECLINE_Y));
    if (accepted || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) return MESSAGE_POPUP_CHOICE_ACCEPT;
    return declined ? MESSAGE_POPUP_CHOICE_DECLINE : MESSAGE_POPUP_CHOICE_NONE;
}

static ClientInstallPromptResult ClientInstallPromptDrawOffer(const ClientInstallPrompt *prompt) {
    bool installable = ClientInstallOffered();
    char message[CLIENT_INSTALL_PROMPT_TEXT_CAP];
    ClientInstallOfferText(prompt, installable, message, sizeof(message));
    const char *accept_label =
        installable ? LocGetOr("HODA_UPDATE_INSTALL", CLIENT_INSTALL_BUTTON_FALLBACK) : LocGet("HODA_UPDATE_DOWNLOAD");
    MessagePopupChoice choice = ClientInstallPromptDrawChoice(prompt, message, accept_label);
    if (choice == MESSAGE_POPUP_CHOICE_DECLINE) return CLIENT_INSTALL_PROMPT_DECLINED;
    if (choice != MESSAGE_POPUP_CHOICE_ACCEPT) return CLIENT_INSTALL_PROMPT_OPEN;
    if (installable) {
        ClientInstallStart();
        return CLIENT_INSTALL_PROMPT_OPEN;
    }
    ClientUpdateOpenDownload();
    return CLIENT_INSTALL_PROMPT_WEBSITE;
}

static float ClientInstallShareDone(const ClientInstallProgress *progress) {
    if (progress->phase == CLIENT_INSTALL_UNPACKING) return 1.0f;
    if (progress->total_bytes <= 0) return 0.0f;
    return Clamp((float)((double)progress->received_bytes / (double)progress->total_bytes), 0.0f, 1.0f);
}

static void ClientInstallPromptDrawBar(const ClientInstallPrompt *prompt, Rectangle column, float share) {
    Rectangle box = UiRect(column, 0.5f, CLIENT_INSTALL_BAR_Y, column.width, (float)prompt->bar_track.height);
    NPatchInfo slices = {
        .source = {0.0f, 0.0f, (float)prompt->bar_track.width, (float)prompt->bar_track.height},
        .left = CLIENT_INSTALL_BAR_TRACK_BORDER,
        .right = CLIENT_INSTALL_BAR_TRACK_BORDER,
        .layout = NPATCH_THREE_PATCH_HORIZONTAL,
    };
    DrawTextureNPatch(prompt->bar_track, slices, box, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
    if (share <= 0.0f) return;
    float full_width = box.width - CLIENT_INSTALL_BAR_FILL_INSET * 2.0f;
    Rectangle fill = UiRect(box, 0.5f, 0.5f, full_width, CLIENT_INSTALL_BAR_FILL_HEIGHT);
    fill.width = fmaxf(fill.width * share, CLIENT_INSTALL_BAR_MINIMUM_FILL);
    UiDrawTexture(prompt->bar_fill, fill, WHITE);
}

static ClientInstallPromptResult
ClientInstallPromptDrawWorking(const ClientInstallPrompt *prompt, const ClientInstallProgress *progress) {
    Rectangle column = ClientInstallPromptDrawWindow(prompt);
    Rectangle area = ClientInstallSection(column, CLIENT_INSTALL_LOADER_PLACE);
    LoadingIndicatorDraw(prompt->loader, LoadingIndicatorBox(area, 0.5f, 0.5f, 1.0f));
    ClientInstallPromptDrawBar(prompt, column, ClientInstallShareDone(progress));
    prompt->decline->label = LocGetOr("FORTIFY_CANCEL_BUTTON", CLIENT_INSTALL_CANCEL_FALLBACK);
    if (ButtonDraw(prompt->decline, ClientInstallButtonBox(column, prompt->decline, CLIENT_INSTALL_DECLINE_Y)))
        ClientInstallCancel();
    return CLIENT_INSTALL_PROMPT_OPEN;
}

static ClientInstallPromptResult
ClientInstallPromptDrawRestart(const ClientInstallPrompt *prompt, const ClientInstallProgress *progress) {
    char message[CLIENT_INSTALL_PROMPT_TEXT_CAP];
    const char *format = LocGetOr("HODA_UPDATE_RESTARTING_MESSAGE", CLIENT_INSTALL_RESTARTING_FALLBACK);
    ClientInstallVersionText(format, progress->version, message, sizeof(message));
    ClientInstallPromptDrawMessage(prompt, message, ClientInstallPromptDrawWindow(prompt));
    return ClientInstallRestartNoticeRead() ? CLIENT_INSTALL_PROMPT_RESTART : CLIENT_INSTALL_PROMPT_OPEN;
}

static MessagePopupChoice
ClientInstallPromptDrawFailure(const ClientInstallPrompt *prompt, const ClientInstallProgress *progress) {
    if (ClientInstallRetryHelps(progress))
        return ClientInstallPromptDrawChoice(
            prompt,
            LocGetOr("CONNECTION_ERROR_MESSAGE", CLIENT_INSTALL_CONNECTION_FALLBACK),
            LocGetOr("CONNECTION_ERROR_TRY_AGAIN", CLIENT_INSTALL_RETRY_FALLBACK)
        );
    char message[CLIENT_INSTALL_PROMPT_TEXT_CAP];
    const char *format = LocGetOr("HODA_UPDATE_FAILED_MESSAGE", CLIENT_INSTALL_FAILED_FALLBACK);
    ClientInstallVersionText(format, progress->version, message, sizeof(message));
    return ClientInstallPromptDrawChoice(prompt, message, LocGet("HODA_UPDATE_DOWNLOAD"));
}

static ClientInstallPromptResult
ClientInstallPromptDrawFailed(const ClientInstallPrompt *prompt, const ClientInstallProgress *progress) {
    MessagePopupChoice choice = ClientInstallPromptDrawFailure(prompt, progress);
    if (choice == MESSAGE_POPUP_CHOICE_NONE) return CLIENT_INSTALL_PROMPT_OPEN;
    if (choice == MESSAGE_POPUP_CHOICE_ACCEPT && ClientInstallRetryHelps(progress)) {
        ClientInstallRetry();
        return CLIENT_INSTALL_PROMPT_OPEN;
    }
    ClientInstallAcknowledgeFailure();
    if (choice == MESSAGE_POPUP_CHOICE_DECLINE) return CLIENT_INSTALL_PROMPT_ABANDONED;
    ClientUpdateOpenDownload();
    return CLIENT_INSTALL_PROMPT_WEBSITE;
}

static ClientInstallPromptResult ClientInstallPromptDraw(const ClientInstallPrompt *prompt) {
    ClientInstallProgress progress = ClientInstallPoll();
    switch (progress.phase) {
        case CLIENT_INSTALL_CHECKING:
        case CLIENT_INSTALL_DOWNLOADING:
        case CLIENT_INSTALL_UNPACKING:
            return ClientInstallPromptDrawWorking(prompt, &progress);
        case CLIENT_INSTALL_READY:
            return ClientInstallPromptDrawRestart(prompt, &progress);
        case CLIENT_INSTALL_FAILED:
            return ClientInstallPromptDrawFailed(prompt, &progress);
        case CLIENT_INSTALL_IDLE:
            break;
    }
    return ClientInstallPromptDrawOffer(prompt);
}
