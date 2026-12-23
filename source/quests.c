typedef enum {
    QUESTS_NONE = 0,
    QUESTS_MAP,
    QUESTS_NEXUS,
    QUESTS_UNLOCK,
    QUESTS_FORFEIT,
    QUESTS_CLOSE,
    QUESTS_NEWS
} QuestButton;

typedef enum {
    QUESTS_DIALOG_NONE = 0,
    QUESTS_DIALOG_MESSAGE,
    QUESTS_DIALOG_UNLOCK,
    QUESTS_DIALOG_COMMITTED,
    QUESTS_DIALOG_QUIT_MAP,
    QUESTS_DIALOG_EXPIRED
} QuestsDialogKind;

#define QUESTS_LANE_INSET 92.0f
#define QUESTS_CELL_STRIDE 244.0f
#define QUESTS_CELL_GUTTER 12.0f
#define QUESTS_CELL_HEIGHT 226.0f
#define QUESTS_SCROLL_STEP (QUESTS_CELL_STRIDE * 2.0f)
#define QUESTS_HUB_IMAGE_SIZE 72.0f
#define QUESTS_MAX_HUB_IMAGES NEXUS_EVENT_CAPACITY
#define QUESTS_DIALOG_TEXT_SIZE 512
#define QUESTS_SECONDS_PER_MINUTE 60LL
#define QUESTS_SECONDS_PER_HOUR 3600LL
#define QUESTS_TIMER_ICON "IconTimer"
#define QUESTS_TITLE_SIZE 17.0f
#define QUESTS_TITLE_MIN_SIZE 12.0f
#define QUESTS_TITLE_TOP 60.0f
#define QUESTS_DIVIDER_FROM_FOOT 92.0f
#define QUESTS_CHANGER_HEIGHT 42.0f
#define QUESTS_GAUNTLET_LORE_TOP 154.0f
#define QUESTS_GAUNTLET_LORE_HEIGHT 128.0f
#define QUESTS_GAUNTLET_LORE_SIZE 18.0f
#define QUESTS_GAUNTLET_LORE_MIN_SIZE 12.0f
#define QUESTS_GAUNTLET_NOTE_FROM_FOOT 78.0f
#define QUESTS_GAUNTLET_NOTE_HEIGHT 28.0f
#define QUESTS_FRAME_BORDER 4.0f
#define QUESTS_FRAME_MEASURED_SIDE 128.0f
#define QUESTS_TITLEBAR_BAND_TOP 140.0f
#define QUESTS_TITLEBAR_BAND_HEIGHT 232.0f
#define QUESTS_TITLEBAR_MEASURED_SIDE 512.0f
#define QUESTS_CAROUSEL_TOP 120.0f
#define QUESTS_CONTINUE_SIZE 30.0f
#define QUESTS_KEY_TEXT_SIZE 16.0f
#define QUESTS_CURRENT_MAP_CENTER_X 0.761f
#define QUESTS_CURRENT_MAP_ICON_CENTER_Y 0.801f
#define QUESTS_CURRENT_MAP_LABEL_CENTER_Y 0.875f
#define QUESTS_CURRENT_MAP_ICON_SIZE 102.0f
#define QUESTS_CURRENT_MAP_LABEL_WIDTH 190.0f
#define QUESTS_CURRENT_MAP_LABEL_HEIGHT 24.0f
#define QUESTS_KEY_ICON_SIZE 52.0f
#define QUESTS_KEY_ICON_INSET 8.0f
#define QUESTS_KEY_COUNT_SIZE 22.0f
#define QUESTS_KEY_COUNT_LEFT 0.72f
#define QUESTS_KEY_COUNT_TOP 0.55f
#define QUESTS_KEY_PAIR_GAP 10.0f

static const Color QUESTS_KEY_TINTS[NEXUS_KEY_COUNT] = {
    {31, 128, 244, 255},
    {255, 243, 69, 255},
    {98, 237, 43, 255},
    {90, 90, 175, 255},
};
static const Color QUESTS_COMMITTED_ELSEWHERE = {150, 150, 150, 255};
static const Color QUESTS_TEXT = {235, 232, 220, 255};
static const Color QUESTS_CHANGER_COLOR = {255, 165, 0, 255};
static const Color QUESTS_TEXT_DIM = {162, 159, 152, 255};

typedef struct {
    QuestsDialogKind kind;
    int event;
    char text[QUESTS_DIALOG_TEXT_SIZE];
    bool opening_release;
} QuestsDialog;

typedef struct {
    Texture2D background;
    Texture2D frame;
    Texture2D titlebar;
    Texture2D divider;
    Texture2D arrow;
    Texture2D energy;
    Texture2D popup;
    Texture2D timer_icon;
    Texture2D key_icons[NEXUS_KEY_COUNT];
    Font font;
    Font body;
    Button map;
    Button esc;
    Button back;
    Button news;
    Button dialog_yes;
    Button dialog_no;
    Button dialog_ok;
    Button dialog_quit;
    Button dialog_continue;
    Button dialog_back;
    Button dialog_retreat;
    Button dialog_stay;
    bool scrim_armed;
    bool key_strip_armed;
    bool show_key_instructions;

    bool hub_images_loaded;
    char hub_image_names[QUESTS_MAX_HUB_IMAGES][64];
    Texture2D hub_images[QUESTS_MAX_HUB_IMAGES];
    int hub_image_count;
    int event_hub_image[NEXUS_EVENT_CAPACITY];

    int live[NEXUS_EVENT_CAPACITY];
    int live_count;
    float scroll;
    bool dragging;
    bool drag_scrolled;
    float drag_start_x;
    float scroll_start;

    QuestsDialog dialog;
    int ladder_event;
    int selected_event;
    int selected_difficulty;
    int pending_event;
    int forfeit_event;
} Quests;

void QuestsInitialize(Quests *q) {
    memset(q, 0, sizeof(*q));
    q->background = GuiTex(GUI_QUESTS_BG);
    q->frame = GuiTex(GUI_NEXUS_EVENT_FRAME);
    q->titlebar = GuiTex(GUI_NEXUS_EVENT_TITLEBAR);
    q->divider = GuiTex(GUI_NEXUS_DIVIDER);
    q->arrow = GuiTex(GUI_STORE_SCROLL_ARROW);
    q->energy = GuiTex(GUI_HUD_ENERGY);
    q->popup = GuiTex(GUI_STORE_OVERLAY);
    q->timer_icon = LoadSprite(CACHE_RESOURCE(QUESTS_TIMER_ICON));
    for (int i = 0; i < NEXUS_KEY_COUNT; i++) q->key_icons[i] = GuiTex(GUI_NEXUS_KEY_1 + i);
    q->font = GuiFont(FNT_COOL);
    q->body = GuiFont(FNT_MENU);
    q->map = ButtonLoad(GUI_BTN_MAINQUEST, GUI_BTN_MAINQUEST_ON);
    q->esc = ButtonLoad(GUI_BTN_CLOSE, GUI_BTN_CLOSE);
    q->back = ButtonLoad(GUI_STORE_BACK, GUI_STORE_BACK);
    q->news = ButtonLoad(GUI_NEWS_BUTTON, GUI_NEWS_BUTTON);
    ButtonSetClickSound(&q->esc, SND_UI_POPUP_CLOSE);
    ButtonSetClickSound(&q->back, SND_UI_POPUP_CLOSE);
    q->dialog_ok = ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, "", q->font, (Vector2){0.5f, 0.5f}, 0.32f);
    q->dialog_yes = ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, "", q->font, (Vector2){0.5f, 0.5f}, 0.32f);
    q->dialog_no = ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, "", q->font, (Vector2){0.5f, 0.5f}, 0.32f);
    q->dialog_quit = ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, "", q->font, (Vector2){0.5f, 0.5f}, 0.32f);
    q->dialog_continue = ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, "", q->font, (Vector2){0.5f, 0.5f}, 0.32f);
    q->dialog_back = ButtonLoad(GUI_STORE_BACK, GUI_STORE_BACK);
    ButtonSetClickSound(&q->dialog_back, SND_UI_POPUP_CLOSE);
    q->dialog_retreat = ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, "", q->font, (Vector2){0.5f, 0.5f}, 0.3f);
    q->dialog_stay = ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, "", q->font, (Vector2){0.5f, 0.5f}, 0.32f);
    q->dialog.event = -1;
    q->ladder_event = -1;
    q->selected_event = -1;
    q->selected_difficulty = -1;
    q->pending_event = -1;
    q->forfeit_event = -1;
}

int QuestsSelectedNexusEvent(const Quests *q) {
    return q->selected_event;
}

int QuestsSelectedNexusDifficulty(const Quests *q) {
    return q->selected_difficulty;
}

int QuestsPendingNexusEvent(const Quests *q) {
    return q->pending_event;
}

int QuestsForfeitedEvent(const Quests *q) {
    return q->forfeit_event;
}

static void QuestsDialogClose(Quests *q) {
    q->dialog.kind = QUESTS_DIALOG_NONE;
    q->dialog.event = -1;
}

void QuestsClose(Quests *q) {
    q->ladder_event = -1;
    QuestsDialogClose(q);
}

bool QuestsHandleBack(Quests *q) {
    if (q->dialog.kind == QUESTS_DIALOG_EXPIRED) return true;
    if (q->dialog.kind != QUESTS_DIALOG_NONE) {
        QuestsDialogClose(q);
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        return true;
    }
    if (q->ladder_event >= 0) {
        q->ladder_event = -1;
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        return true;
    }
    return false;
}

static long long QuestsNow(void) {
    return ServerNow();
}

static bool QuestsEventLocked(const Nexus *nexus, const Player *player, int event) {
    return NexusEventLocked(nexus, player, event, QuestsNow());
}

static bool QuestsEventSelectable(const Nexus *nexus, const Player *player, int event) {
    if (QuestsEventLocked(nexus, player, event)) return false;
    if (NexusRunBlocking(nexus, player, event)) return NexusEventCommitted(player, event);
    return true;
}

static bool QuestsCommittedElsewhere(const Nexus *nexus, const Player *player, int event) {
    return NexusRunBlocking(nexus, player, event) && !NexusEventCommitted(player, event);
}

static bool QuestsPlayerHasUnlockItem(const Player *player, const NexusEvent *e) {
    return e->unlock_key == 0 || PlayerKeyCount(player, e->unlock_key) >= e->unlock_key_qty;
}

static int QuestsKeyIndex(int inventory_id) {
    return Clamp(inventory_id - NEXUS_KEY_FIRST_ID, 0, NEXUS_KEY_COUNT - 1);
}

static bool QuestsEventPrecedes(const Nexus *nexus, const Player *player, int a, int b, long long now) {
    bool a_committed = NexusEventCommitted(player, a);
    bool b_committed = NexusEventCommitted(player, b);
    if (a_committed != b_committed) return a_committed;
    long long a_left = NexusEventTimeRemaining(nexus, player, a, now);
    long long b_left = NexusEventTimeRemaining(nexus, player, b, now);
    if (a_left != b_left) return a_left < b_left;
    return strcmp(NexusEventAt(nexus, a)->id, NexusEventAt(nexus, b)->id) < 0;
}

static void QuestsAddLiveEvent(Quests *q, const Nexus *nexus, const Player *player, int event, long long now) {
    if (!NexusEventScheduled(nexus, player, event, now)) return;
    int at = q->live_count++;
    while (at > 0 && QuestsEventPrecedes(nexus, player, event, q->live[at - 1], now)) {
        q->live[at] = q->live[at - 1];
        at--;
    }
    q->live[at] = event;
}

static void QuestsCollectLiveEvents(Quests *q, const Nexus *nexus, const Player *player) {
    long long now = QuestsNow();
    q->live_count = 0;
    for (int event = 0; event < NexusEventCount(nexus); event++) QuestsAddLiveEvent(q, nexus, player, event, now);
    QuestsAddLiveEvent(q, nexus, player, NEXUS_GAUNTLET_EVENT, now);
}

static Texture2D QuestsLoadCacheSprite(const char *name) {
    return LoadSprite(TextFormat("%s%s", CACHE_RESOURCE_PREFIX, name));
}

static const char *QuestsHubImageRef(const NexusEvent *e) {
    return e->hub_art[0] ? e->hub_art : e->hub_image;
}

static Texture2D QuestsLoadHubImage(const NexusEvent *e) {
    if (e->hub_art[0]) {
        char path[RESOURCE_FILE_PATH_MAX];
        snprintf(path, sizeof(path), EXTRA_ASSET_DIR "%s", e->hub_art);
        if (ResourceExists(path)) return LoadSprite(path);
        TraceLog(LOG_WARNING, "Quests: missing hub art %s, showing %s", e->hub_art, e->hub_image);
    }
    return e->hub_image[0] ? QuestsLoadCacheSprite(e->hub_image) : (Texture2D){0};
}

static void QuestsEnsureHubImage(Quests *q, const NexusEvent *e, int event) {
    q->event_hub_image[event] = -1;
    const char *name = e ? QuestsHubImageRef(e) : "";
    if (!name[0]) return;
    int found = -1;
    for (int i = 0; i < q->hub_image_count; i++) {
        if (!strcmp(q->hub_image_names[i], name)) found = i;
    }
    if (found < 0 && q->hub_image_count < QUESTS_MAX_HUB_IMAGES) {
        found = q->hub_image_count++;
        StrCopy(q->hub_image_names[found], sizeof(q->hub_image_names[found]), name);
        q->hub_images[found] = QuestsLoadHubImage(e);
    }
    q->event_hub_image[event] = found;
}

static void QuestsEnsureHubImages(Quests *q, const Nexus *nexus) {
    if (q->hub_images_loaded) return;
    q->hub_images_loaded = true;
    for (int event = 0; event < NexusEventCount(nexus); event++)
        QuestsEnsureHubImage(q, NexusEventAt(nexus, event), event);
    QuestsEnsureHubImage(q, NexusEventAt(nexus, NEXUS_GAUNTLET_EVENT), NEXUS_GAUNTLET_EVENT);
}

static int QuestsHighestUnlockedMap(const Campaign *campaign, const PlayerCampaignProgress *progress) {
    int highest = -1;
    for (int i = 0; i < campaign->map_count; i++) {
        if (CampaignMapUnlocked(campaign, progress, i)) highest = i;
    }
    return highest;
}

static bool QuestsMapCompleted(const Campaign *campaign, const PlayerCampaignProgress *progress, int map) {
    int boss = CampaignBossNodeIndex(campaign, map);
    return boss >= 0 && progress->node_completions[map][boss] > 0;
}

static void QuestsShortTime(char *out, size_t size, long long seconds) {
    if (seconds < 0) seconds = 0;
    long long unit = seconds < QUESTS_SECONDS_PER_MINUTE ? 1
                     : seconds < QUESTS_SECONDS_PER_HOUR ? QUESTS_SECONDS_PER_MINUTE
                     : seconds < NEXUS_SECONDS_PER_DAY   ? QUESTS_SECONDS_PER_HOUR
                                                         : NEXUS_SECONDS_PER_DAY;
    long long remainder = unit == 1 ? 0 : seconds % unit;
    long long sub_unit = remainder < QUESTS_SECONDS_PER_MINUTE ? 1
                         : remainder < QUESTS_SECONDS_PER_HOUR ? QUESTS_SECONDS_PER_MINUTE
                         : remainder < NEXUS_SECONDS_PER_DAY   ? QUESTS_SECONDS_PER_HOUR
                                                               : NEXUS_SECONDS_PER_DAY;
    static const struct {
        long long unit;
        const char *key;
    } suffixes[] = {
        {1, "SECONDS_SHORT"},
        {QUESTS_SECONDS_PER_MINUTE, "MINUTE_SHORT"},
        {QUESTS_SECONDS_PER_HOUR, "HOUR_SHORT"},
        {NEXUS_SECONDS_PER_DAY, "DAY_SHORT"},
    };
    const char *suffix = "", *sub_suffix = "";
    for (int i = 0; i < (int)(sizeof(suffixes) / sizeof(suffixes[0])); i++) {
        if (suffixes[i].unit == unit) suffix = LocGet(suffixes[i].key);
        if (suffixes[i].unit == sub_unit) sub_suffix = LocGet(suffixes[i].key);
    }
    long long sub_value = remainder / sub_unit;
    if (unit != 1 && sub_value != 0)
        snprintf(out, size, "%lld%s %lld%s", seconds / unit, suffix, sub_value, sub_suffix);
    else
        snprintf(out, size, "%lld%s", seconds / unit, suffix);
}

static void QuestsStripRichTags(char *text) {
    char *write = text;
    for (const char *read = text; *read;) {
        if (*read == '<') {
            const char *end = strchr(read, '>');
            if (end && (!strncmp(read, "<color", 6) || !strncmp(read, "</color", 7))) {
                read = end + 1;
                continue;
            }
        }
        *write++ = *read++;
    }
    *write = '\0';
}

static void QuestsHubTimeString(char *out, size_t size, const Nexus *nexus, const Player *player, int event) {
    long long now = QuestsNow();
    const NexusEvent *e = NexusEventAt(nexus, event);
    long long remaining = NexusEventTimeRemaining(nexus, player, event, now);
    if (remaining <= 0) {
        StrCopy(out, size, LocGet("PVE_HUB_NEXUS_TIME_EXPIRED"));
        return;
    }
    bool unlocked = NexusEventGated(e) && !NexusEventLocked(nexus, player, event, now);
    char time_text[48];
    QuestsShortTime(
        time_text,
        sizeof(time_text),
        NexusEventTimeGated(e) && unlocked ? NexusEventUnlockRemaining(nexus, player, event, now) : remaining
    );
    if (NexusEventRunGated(e) && unlocked) {
        int runs = NexusEventRunsLeft(player, event);
        char runs_text[16];
        snprintf(runs_text, sizeof(runs_text), "%d", runs);
        LocFormat2(
            out,
            size,
            runs == 1 ? "PVE_HUB_NEXUS_TIME_AND_ONE_RUN_REMAINING_NO_DISCLAIMER"
                      : "PVE_HUB_NEXUS_TIME_AND_MULTIPLE_RUNS_REMAINING_NO_DISCLAIMER",
            time_text,
            runs_text
        );
        return;
    }
    LocFormat2(out, size, "PVE_HUB_NEXUS_TIME_REMAINING", time_text, "");
}

static void QuestsEventTitle(char *out, size_t size, const Nexus *nexus, const Player *player, int event) {
    if (NexusEventIsGauntlet(event) && QuestsEventLocked(nexus, player, event)) {
        StrCopy(out, size, NexusEventAt(nexus, event)->name);
        return;
    }
    char time_text[128];
    QuestsHubTimeString(time_text, sizeof(time_text), nexus, player, event);
    QuestsStripRichTags(time_text);
    LocFormat2(out, size, "PVE_HUB_NEXUS_EVENT_TITLE_FORMAT", NexusEventAt(nexus, event)->name, time_text);
}

static void QuestsUnlockConfirmText(char *out, size_t size, const NexusEvent *e) {
    char duration[48], runs[16];
    QuestsShortTime(duration, sizeof(duration), e->unlock_duration);
    snprintf(runs, sizeof(runs), "%d", e->max_runs);
    bool timed = NexusEventTimeGated(e), counted = NexusEventRunGated(e);
    if (timed && counted) {
        const char *args[] = {e->name, duration, runs};
        LocFormatArgs(
            out,
            size,
            e->max_runs == 1 ? "CONFIRM_NEXUS_UNLOCK_TIME_LIMIT_OR_SINGLE_RUN"
                             : "CONFIRM_NEXUS_UNLOCK_TIME_LIMIT_OR_MULT_RUNS",
            args,
            3
        );
    } else if (counted) {
        LocFormat2(
            out,
            size,
            e->max_runs == 1 ? "CONFIRM_NEXUS_UNLOCK_SINGLE_RUN" : "CONFIRM_NEXUS_UNLOCK_MULT_RUNS",
            e->name,
            runs
        );
    } else if (timed) {
        LocFormat2(out, size, "CONFIRM_NEXUS_UNLOCK_TIME_LIMIT", e->name, duration);
    } else {
        LocFormat2(out, size, "CONFIRM_NEXUS_UNLOCK", e->name, "");
    }
}

static void QuestsDialogOpen(Quests *q, QuestsDialogKind kind, int event, const char *text) {
    q->dialog.kind = kind;
    q->dialog.event = event;
    q->dialog.opening_release = true;
    StrCopy(q->dialog.text, sizeof(q->dialog.text), text);
}

static void QuestsRequestUnlock(Quests *q, const Nexus *nexus, const Player *player, int event) {
    const NexusEvent *e = NexusEventAt(nexus, event);
    if (!QuestsPlayerHasUnlockItem(player, e)) {
        QuestsDialogOpen(q, QUESTS_DIALOG_MESSAGE, -1, LocGet("INSUFFICIENT_NEXUS_KEYS"));
        return;
    }
    char text[QUESTS_DIALOG_TEXT_SIZE];
    QuestsUnlockConfirmText(text, sizeof(text), e);
    QuestsDialogOpen(q, QUESTS_DIALOG_UNLOCK, event, text);
}

static void QuestsExplainCommitment(Quests *q, const Nexus *nexus, const Player *player, int event) {
    const NexusEvent *committed = NexusEventAt(nexus, NexusPlayerRun(player, event)->event_index);
    char text[QUESTS_DIALOG_TEXT_SIZE];
    LocFormat2(text, sizeof(text), "NEXUS_COMMIT_MAP_EXPLANATION", committed ? committed->name : "", "");
    QuestsDialogOpen(q, QUESTS_DIALOG_COMMITTED, event, text);
}

static bool QuestsEnterMap(Quests *q, const Player *player, int event, int difficulty) {
    if (player->roster_count >= player->roster_capacity) {
        QuestsDialogOpen(q, QUESTS_DIALOG_MESSAGE, -1, LocGet("MESSAGE_TOO_MANY_BODY_NO_CONSUME"));
        return false;
    }
    q->selected_event = event;
    q->selected_difficulty = difficulty;
    return true;
}

static bool QuestsInputBlocked(const Quests *q) {
    return UiInputBlocked() || q->drag_scrolled || q->dialog.kind != QUESTS_DIALOG_NONE;
}

static bool QuestsReleasedOn(const Quests *q, Rectangle rect) {
    return !QuestsInputBlocked(q) && CheckCollisionPointRec(UiMouse(), rect) &&
           IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

static void QuestsDrawFrame(Texture2D texture, Rectangle dst, float border, Color tint) {
    float source_x = border * (float)texture.width / QUESTS_FRAME_MEASURED_SIDE;
    float source_y = border * (float)texture.height / QUESTS_FRAME_MEASURED_SIDE;
    float sx[4] = {0.0f, source_x, (float)texture.width - source_x, (float)texture.width};
    float sy[4] = {0.0f, source_y, (float)texture.height - source_y, (float)texture.height};
    float dx[4] = {dst.x, dst.x + border, dst.x + dst.width - border, dst.x + dst.width};
    float dy[4] = {dst.y, dst.y + border, dst.y + dst.height - border, dst.y + dst.height};
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            Rectangle src = {sx[col], sy[row], sx[col + 1] - sx[col], sy[row + 1] - sy[row]};
            Rectangle out = {dx[col], dy[row], dx[col + 1] - dx[col], dy[row + 1] - dy[row]};
            DrawTexturePro(texture, src, out, (Vector2){0}, 0.0f, tint);
        }
    }
}

static Rectangle QuestsTitlebarBand(Texture2D titlebar) {
    float scale = (float)titlebar.height / QUESTS_TITLEBAR_MEASURED_SIDE;
    return (Rectangle){
        0.0f, QUESTS_TITLEBAR_BAND_TOP * scale, (float)titlebar.width, QUESTS_TITLEBAR_BAND_HEIGHT * scale
    };
}

static void QuestsDrawFit(Font font, const char *text, Rectangle rect, float size, Color color) {
    Vector2 measured = MeasureTextEx(font, text, size, 1.0f);
    if (measured.x > rect.width && measured.x > 0.0f) size *= rect.width / measured.x;
    UiDrawTextCentered(font, text, rect, size, color);
}

static void QuestsDrawActionPlate(const Quests *q, Rectangle rect, const char *label, bool gold, Color tint) {
    bool hover = !QuestsInputBlocked(q) && CheckCollisionPointRec(UiMouse(), rect);
    GuiId art = gold ? (hover ? GUI_BTN_GOLD_ON : GUI_BTN_GOLD) : (hover ? GUI_BTN_GREY_ON : GUI_BTN_GREY);
    UiDrawTexture(GuiTex(art), rect, tint);
    QuestsDrawFit(
        q->font,
        label,
        (Rectangle){rect.x + 12.0f, rect.y, rect.width - 24.0f, rect.height},
        rect.height * 0.42f,
        ColorTint(QUESTS_TEXT, tint)
    );
}

static void QuestsDrawArrowTexture(Rectangle rect, bool left) {
    Texture2D arrow = GuiTex(GUI_STORE_SCROLL_ARROW);
    Rectangle src = {0.0f, 0.0f, left ? -(float)arrow.width : (float)arrow.width, (float)arrow.height};
    DrawTexturePro(arrow, src, rect, (Vector2){0}, 0.0f, WHITE);
}

static void QuestsDrawScrollArrow(const Quests *q, Rectangle rect, bool left, bool enabled) {
    Rectangle src = {0.0f, 0.0f, (float)q->arrow.width, (float)q->arrow.height};
    if (left) {
        src.x = (float)q->arrow.width;
        src.width = -(float)q->arrow.width;
    }
    Color tint = enabled ? WHITE : (Color){105, 105, 105, 115};
    if (enabled && !QuestsInputBlocked(q) && CheckCollisionPointRec(UiMouse(), rect))
        tint = (Color){255, 224, 133, 255};
    DrawTexturePro(q->arrow, src, rect, (Vector2){0}, 0.0f, tint);
}

static void QuestsDrawImageFit(Texture2D texture, Rectangle dst, Color tint) {
    if (texture.id == 0 || texture.width <= 0 || texture.height <= 0) return;
    float scale = fminf(dst.width / texture.width, dst.height / texture.height);
    Rectangle fit = {
        dst.x + (dst.width - texture.width * scale) * 0.5f,
        dst.y + (dst.height - texture.height * scale) * 0.5f,
        texture.width * scale,
        texture.height * scale,
    };
    UiDrawTexture(texture, fit, tint);
}

static float QuestsMaxScroll(const Quests *q, Rectangle viewport) {
    float content = q->live_count * QUESTS_CELL_STRIDE;
    return content > viewport.width ? content - viewport.width : 0.0f;
}

static void QuestsUpdateScrollInput(Quests *q, Rectangle viewport) {
    Vector2 mouse = UiMouse();
    if (!UiInputBlocked() && q->dialog.kind == QUESTS_DIALOG_NONE) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, viewport)) {
            q->dragging = true;
            q->drag_start_x = mouse.x;
            q->scroll_start = q->scroll;
        }
        if (q->dragging) {
            float delta = mouse.x - q->drag_start_x;
            if (fabsf(delta) > 13.0f) q->drag_scrolled = true;
            if (q->drag_scrolled) q->scroll = q->scroll_start - delta;
            if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) q->dragging = false;
        } else if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            q->drag_scrolled = false;
        }
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f && CheckCollisionPointRec(mouse, viewport)) q->scroll -= wheel * 160.0f;
    }
    q->scroll = Clamp(q->scroll, 0.0f, QuestsMaxScroll(q, viewport));
}

static void QuestsDrawUnlockRequirement(const Quests *q, const Player *player, const NexusEvent *e, Rectangle band) {
    bool has_item = QuestsPlayerHasUnlockItem(player, e);
    Color tint = has_item ? WHITE : QUESTS_COMMITTED_ELSEWHERE;
    Texture2D icon = q->timer_icon;
    Color icon_tint = tint;
    if (e->unlock_key != 0) {
        int key = QuestsKeyIndex(e->unlock_key);
        icon = q->key_icons[key];
        icon_tint = ColorTint(QUESTS_KEY_TINTS[key], tint);
    }
    bool show_quantity = e->unlock_key != 0 && e->unlock_key_qty > 1;
    float icon_size = band.height;
    const char *quantity = TextFormat("%d", e->unlock_key_qty);
    float quantity_width = show_quantity ? MeasureTextEx(q->font, quantity, 23.0f, 1.0f).x + 8.0f : 0.0f;
    float x = band.x + (band.width - icon_size - quantity_width) * 0.5f;
    QuestsDrawImageFit(icon, (Rectangle){x, band.y, icon_size, icon_size}, icon_tint);
    if (show_quantity)
        UiDrawTextLeftMiddle(
            q->font,
            quantity,
            (Rectangle){x + icon_size + 8.0f, band.y, quantity_width, band.height},
            23.0f,
            ColorTint(QUESTS_TEXT, tint)
        );
}

static void QuestsHandleCellClick(Quests *q, const Nexus *nexus, const Player *player, int event) {
    if (QuestsEventLocked(nexus, player, event)) {
        QuestsRequestUnlock(q, nexus, player, event);
    } else if (QuestsCommittedElsewhere(nexus, player, event)) {
        QuestsExplainCommitment(q, nexus, player, event);
    } else {
        q->ladder_event = event;
    }
    GuiSoundPlay(SND_UI_TAB);
}

void QuestsOpenEvent(Quests *q, const Nexus *nexus, const Player *player, int event) {
    QuestsHandleCellClick(q, nexus, player, event);
}

static Texture2D QuestsHubImage(const Quests *q, int event) {
    int hub = q->event_hub_image[event];
    return hub >= 0 ? q->hub_images[hub] : (Texture2D){0};
}

static bool QuestsDrawEventCell(Quests *q, const Nexus *nexus, const Player *player, int event, Rectangle cell) {
    const NexusEvent *e = NexusEventAt(nexus, event);
    bool committed = NexusEventCommitted(player, event);
    bool locked = QuestsEventLocked(nexus, player, event);
    bool selectable = QuestsEventSelectable(nexus, player, event);

    QuestsDrawFrame(q->frame, cell, QUESTS_FRAME_BORDER, selectable || locked ? WHITE : QUESTS_COMMITTED_ELSEWHERE);
    if (committed) DrawRectangleLinesEx(cell, 3.0f, e->highlight);

    Rectangle category = {cell.x + 5.0f, cell.y + 5.0f, cell.width - 10.0f, 46.0f};
    DrawTexturePro(q->titlebar, QuestsTitlebarBand(q->titlebar), category, (Vector2){0}, 0.0f, e->highlight);
    QuestsDrawFit(q->font, LocGet(e->subtitle), category, 23.0f, (Color){246, 244, 236, 255});

    Rectangle image = {cell.x + 12.0f, cell.y + QUESTS_TITLE_TOP, QUESTS_HUB_IMAGE_SIZE, QUESTS_HUB_IMAGE_SIZE};
    int hub = q->event_hub_image[event];
    if (hub >= 0) QuestsDrawImageFit(q->hub_images[hub], image, WHITE);

    char title[256];
    QuestsEventTitle(title, sizeof(title), nexus, player, event);
    float text_x = image.x + image.width + 10.0f;
    float foot = cell.y + cell.height;
    float divider_y = foot - QUESTS_DIVIDER_FROM_FOOT;
    Rectangle title_box = {text_x, image.y, cell.x + cell.width - 12.0f - text_x, divider_y - image.y};
    HeroesDrawRich(
        q->body,
        title,
        title_box,
        CampaignFitWrappedSize(q->body, title, title_box, QUESTS_TITLE_SIZE, QUESTS_TITLE_MIN_SIZE),
        selectable || locked ? QUESTS_TEXT : QUESTS_TEXT_DIM
    );

    UiDrawTexture(q->divider, (Rectangle){cell.x + 14.0f, divider_y, cell.width - 28.0f, 10.0f}, e->highlight);

    Rectangle plate = {cell.x + 16.0f, foot - 48.0f, cell.width - 32.0f, 40.0f};
    if (locked) {
        QuestsDrawUnlockRequirement(q, player, e, (Rectangle){cell.x + 20.0f, foot - 80.0f, cell.width - 40.0f, 30.0f});
        const char *label = LocGet(e->unlock_key == 0 ? "HODA_NEXUS_UNLOCK_START" : "BUTTON_LOCKED");
        QuestsDrawActionPlate(
            q, plate, label, false, QuestsPlayerHasUnlockItem(player, e) ? WHITE : QUESTS_COMMITTED_ELSEWHERE
        );
        return QuestsReleasedOn(q, plate);
    }

    bool unlocked = NexusEventGated(e);
    const char *label = LocGet(!unlocked || e->unlock_key == 0 ? "PVE_HUB_EVENT_ENTER_BUTTON" : "BUTTON_UNLOCKED");
    if (committed) label = LocGet("PVE_HUB_NEXUS_EVENT_CONTINUE_BUTTON");
    QuestsDrawActionPlate(
        q, plate, label, committed, QuestsCommittedElsewhere(nexus, player, event) ? QUESTS_COMMITTED_ELSEWHERE : WHITE
    );
    return QuestsReleasedOn(q, cell);
}

static void QuestsDrawCarousel(Quests *q, const Nexus *nexus, const Player *player, Rectangle panel) {
    UiDrawTextCentered(
        q->font,
        LocGet("PVE_HUB_SELECT_MAP"),
        (Rectangle){panel.x, panel.y + 94.0f, panel.width, 0.0f},
        24.0f,
        (Color){206, 198, 176, 255}
    );

    Rectangle viewport = {
        panel.x + QUESTS_LANE_INSET,
        panel.y + QUESTS_CAROUSEL_TOP,
        panel.width - 2.0f * QUESTS_LANE_INSET,
        QUESTS_CELL_HEIGHT
    };
    QuestsUpdateScrollInput(q, viewport);

    float max_scroll = QuestsMaxScroll(q, viewport);
    Rectangle left = {viewport.x - 48.0f, viewport.y + viewport.height * 0.5f - 26.0f, 42.0f, 52.0f};
    Rectangle right = {viewport.x + viewport.width + 6.0f, left.y, 42.0f, 52.0f};
    QuestsDrawScrollArrow(q, left, true, q->scroll > 0.0f);
    QuestsDrawScrollArrow(q, right, false, q->scroll < max_scroll);
    if (q->scroll > 0.0f && QuestsReleasedOn(q, left)) {
        q->scroll -= QUESTS_SCROLL_STEP;
        GuiSoundPlay(SND_UI_TAB);
    }
    if (q->scroll < max_scroll && QuestsReleasedOn(q, right)) {
        q->scroll += QUESTS_SCROLL_STEP;
        GuiSoundPlay(SND_UI_TAB);
    }
    q->scroll = Clamp(q->scroll, 0.0f, max_scroll);

    if (q->live_count == 0) {
        UiDrawTextCentered(
            q->font,
            LocGet("NEXUS_HUB_FEATURED_PLACEHOLDER"),
            (Rectangle){viewport.x, viewport.y, viewport.width, viewport.height},
            28.0f,
            (Color){178, 178, 178, 255}
        );
        return;
    }

    int clicked = -1;
    float scale = UiScale();
    BeginScissorMode(
        (int)(viewport.x * scale),
        (int)(viewport.y * scale),
        (int)(viewport.width * scale),
        (int)(viewport.height * scale)
    );
    for (int i = 0; i < q->live_count; i++) {
        float x = viewport.x + i * QUESTS_CELL_STRIDE - q->scroll;
        if (x + QUESTS_CELL_STRIDE < viewport.x || x > viewport.x + viewport.width) continue;
        Rectangle cell = {
            x + QUESTS_CELL_GUTTER * 0.5f, viewport.y, QUESTS_CELL_STRIDE - QUESTS_CELL_GUTTER, viewport.height
        };
        bool released = QuestsDrawEventCell(q, nexus, player, q->live[i], cell);
        Vector2 mouse = UiMouse();
        if (clicked < 0 && released && CheckCollisionPointRec(mouse, viewport)) clicked = q->live[i];
    }
    EndScissorMode();
    if (clicked >= 0) QuestsHandleCellClick(q, nexus, player, clicked);
}

static void QuestsDrawGauntletLore(const Quests *q, const Nexus *nexus, const Player *player, Rectangle panel) {
    char left[128];
    QuestsHubTimeString(left, sizeof(left), nexus, player, NEXUS_GAUNTLET_EVENT);
    QuestsStripRichTags(left);
    UiDrawTextCentered(
        q->body,
        TextFormat("%s *", left),
        (Rectangle){panel.x, panel.y + 130.0f, panel.width, 0.0f},
        20.0f,
        QUESTS_CHANGER_COLOR
    );
    const char *lore = LocGet("HODA_GAUNTLET_DESCRIPTION");
    Rectangle box = {
        panel.x + 110.0f, panel.y + QUESTS_GAUNTLET_LORE_TOP, panel.width - 220.0f, QUESTS_GAUNTLET_LORE_HEIGHT
    };
    float size = CampaignFitWrappedSize(q->body, lore, box, QUESTS_GAUNTLET_LORE_SIZE, QUESTS_GAUNTLET_LORE_MIN_SIZE);
    HeroesDrawRich(q->body, lore, box, size, QUESTS_TEXT);
    Rectangle note = {
        box.x, panel.y + panel.height - QUESTS_GAUNTLET_NOTE_FROM_FOOT, box.width, QUESTS_GAUNTLET_NOTE_HEIGHT
    };
    QuestsDrawFit(q->body, LocGet("HODA_GAUNTLET_EXPIRY_NOTE"), note, 16.0f, QUESTS_TEXT_DIM);
}

static bool QuestsDrawLadder(Quests *q, const Nexus *nexus, const Player *player, Rectangle panel) {
    const NexusEvent *e = NexusEventAt(nexus, q->ladder_event);
    if (!e) {
        q->ladder_event = -1;
        return false;
    }

    QuestsDrawFit(
        q->font,
        e->name,
        (Rectangle){panel.x + 130.0f, panel.y + 86.0f, panel.width - 260.0f, 32.0f},
        30.0f,
        e->highlight
    );
    bool gauntlet = NexusEventIsGauntlet(q->ladder_event);
    if (gauntlet)
        QuestsDrawGauntletLore(q, nexus, player, panel);
    else
        UiDrawTextCentered(
            q->body,
            LocGet(e->subtitle),
            (Rectangle){panel.x, panel.y + 130.0f, panel.width, 0.0f},
            20.0f,
            (Color){196, 192, 182, 255}
        );

    float changer_height = gauntlet ? QUESTS_GAUNTLET_LORE_HEIGHT : 0.0f;
    const BattleGameChanger *changer = NexusEventGameChanger(nexus, q->ladder_event);
    if (changer) {
        changer_height = QUESTS_CHANGER_HEIGHT;
        Rectangle box = {panel.x + 110.0f, panel.y + 152.0f, panel.width - 220.0f, changer_height};
        const char *rule = NexusGameChangerText(changer);
        HeroesDrawRich(
            q->body, rule, box, CampaignFitWrappedSize(q->body, rule, box, 16.0f, 11.0f), QUESTS_CHANGER_COLOR
        );
    }
    Rectangle list = {
        panel.x + 96.0f, panel.y + 156.0f + changer_height, panel.width - 192.0f, 376.0f - changer_height
    };
    float stride = fminf(list.height / (float)e->difficulty_count, 96.0f);
    float top = list.y + (list.height - stride * e->difficulty_count) * 0.5f;
    bool entered = false;
    for (int i = 0; i < e->difficulty_count; i++) {
        const NexusDifficulty *d = NexusDifficultyAt(nexus, q->ladder_event, i);
        Rectangle row = {list.x, top + i * stride, list.width, stride - 10.0f};
        bool committed = NexusEventCommitted(player, q->ladder_event) &&
                         NexusPlayerRun(player, q->ladder_event)->difficulty_index == i;
        bool selectable = NexusRunBlocking(nexus, player, q->ladder_event)
                              ? committed
                              : QuestsEventSelectable(nexus, player, q->ladder_event);
        Color label_color = selectable ? (Color){240, 236, 224, 255} : (Color){164, 161, 154, 255};
        QuestsDrawFrame(q->frame, row, QUESTS_FRAME_BORDER, selectable ? WHITE : QUESTS_COMMITTED_ELSEWHERE);
        if (committed) DrawRectangleLinesEx(row, 3.0f, e->highlight);

        float cy = row.y + row.height * 0.5f;
        Rectangle plate = {row.x + row.width - 172.0f, cy - 23.0f, 156.0f, 46.0f};
        Rectangle nodes = {plate.x - 148.0f, row.y, 132.0f, row.height};
        Rectangle cost = {nodes.x - 196.0f, row.y, 180.0f, row.height};

        char title[96];
        StrCopy(title, sizeof(title), NexusDifficultyTitle(d));
        if (NexusMapCompletions(nexus, player, q->ladder_event, i) > 0) {
            char done[96];
            LocFormat2(done, sizeof(done), "PVE_HUB_NEXUS_MAP_COMPLETED", title, "");
            if (done[0]) StrCopy(title, sizeof(title), done);
        }
        QuestsDrawFit(
            q->font, title, (Rectangle){row.x + 22.0f, row.y, cost.x - row.x - 36.0f, row.height}, 26.0f, label_color
        );

        Color muted = selectable ? (Color){198, 194, 184, 255} : (Color){136, 133, 128, 255};
        UiDrawTextLeftMiddle(q->body, LocGet("PVE_HUB_MAP_COST"), cost, 19.0f, muted);
        UiDrawTexture(
            q->energy,
            (Rectangle){cost.x + cost.width - 78.0f, cy - 15.0f, 30.0f, 30.0f},
            selectable ? WHITE : (Color){140, 140, 140, 220}
        );
        UiDrawTextRight(q->font, TextFormat("%d", d->energy_cost), cost, 24.0f, label_color);
        char battles[48];
        LocFormatInt(battles, sizeof(battles), "HODA_NEXUS_MAP_BATTLE_COUNT", d->node_count);
        UiDrawTextRight(q->body, battles, nodes, 19.0f, muted);

        const char *label = LocGet(committed ? "PVE_HUB_NEXUS_EVENT_CONTINUE_BUTTON" : "PVE_HUB_EVENT_ENTER_BUTTON");
        QuestsDrawActionPlate(q, plate, label, committed, selectable ? WHITE : QUESTS_COMMITTED_ELSEWHERE);
        if (!entered && selectable && QuestsReleasedOn(q, row) && QuestsEnterMap(q, player, q->ladder_event, i)) {
            GuiSoundPlay(SND_PVE_NODE_SELECTED);
            entered = true;
        }
    }
    return entered;
}

static float QuestsKeyPairWidth(Font font, int count, float icon, float count_size) {
    float count_width = MeasureTextEx(font, TextFormat("%d", count), count_size, 1.0f).x;
    return fmaxf(icon, icon * QUESTS_KEY_COUNT_LEFT + count_width);
}

static float QuestsKeyRowWidth(Font font, const Player *player, float icon, float count_size, float gap) {
    float width = 0.0f;
    int pairs = 0;
    for (int key = 0; key < NEXUS_KEY_COUNT; key++) {
        if (player->keys[key] <= 0) continue;
        width += QuestsKeyPairWidth(font, player->keys[key], icon, count_size);
        pairs++;
    }
    return pairs > 0 ? width + gap * (pairs - 1) : 0.0f;
}

static void QuestsDrawKeyCounts(const Quests *q, const Player *player, Rectangle strip) {
    float icon = fminf(strip.height - QUESTS_KEY_ICON_INSET, QUESTS_KEY_ICON_SIZE);
    float natural = QuestsKeyRowWidth(q->font, player, icon, QUESTS_KEY_COUNT_SIZE, QUESTS_KEY_PAIR_GAP);
    float scale = natural > strip.width ? strip.width / natural : 1.0f;
    icon *= scale;
    float count_size = QUESTS_KEY_COUNT_SIZE * scale;
    float gap = QUESTS_KEY_PAIR_GAP * scale;
    float x = strip.x + (strip.width - QuestsKeyRowWidth(q->font, player, icon, count_size, gap)) * 0.5f;
    float y = strip.y + (strip.height - icon) * 0.5f;
    for (int key = 0; key < NEXUS_KEY_COUNT; key++) {
        int count = player->keys[key];
        if (count <= 0) continue;
        QuestsDrawImageFit(q->key_icons[key], (Rectangle){x, y, icon, icon}, QUESTS_KEY_TINTS[key]);
        UiDrawTextLeftMiddle(
            q->font,
            TextFormat("%d", count),
            (Rectangle){
                x + icon * QUESTS_KEY_COUNT_LEFT,
                y + icon * QUESTS_KEY_COUNT_TOP,
                icon,
                icon * (1.0f - QUESTS_KEY_COUNT_TOP)
            },
            count_size,
            QUESTS_TEXT
        );
        x += QuestsKeyPairWidth(q->font, count, icon, count_size) + gap;
    }
}

static void QuestsDrawKeyStrip(Quests *q, const Player *player, Rectangle strip) {
    Vector2 mouse = UiMouse();
    bool hover = !QuestsInputBlocked(q) && CheckCollisionPointRec(mouse, strip);
    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) q->key_strip_armed = true;
    if (hover && q->key_strip_armed && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        q->show_key_instructions = !q->show_key_instructions;
        GuiSoundPlay(SND_UI_TAB);
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) q->key_strip_armed = false;

    if (q->show_key_instructions) {
        UiDrawTextCenteredWrapped(
            q->body, LocGet("NEXUS_UNLOCK_INSTRUCTIONS"), strip, QUESTS_KEY_TEXT_SIZE, QUESTS_TEXT
        );
        return;
    }
    int owned = 0;
    for (int key = 0; key < NEXUS_KEY_COUNT; key++) {
        if (player->keys[key] > 0) owned++;
    }
    if (owned == 0) {
        UiDrawTextCenteredWrapped(q->body, LocGet("NEXUS_UNLOCK_NO_KEYS"), strip, QUESTS_KEY_TEXT_SIZE, QUESTS_TEXT);
        return;
    }
    QuestsDrawKeyCounts(q, player, strip);
}

static Rectangle QuestsKeyStrip(Rectangle panel, Rectangle continue_button) {
    float top = panel.y + QUESTS_CAROUSEL_TOP + QUESTS_CELL_HEIGHT;
    float bottom = continue_button.y - QUESTS_CONTINUE_SIZE * 1.5f;
    return (Rectangle){panel.x + QUESTS_LANE_INSET, top, panel.width - 2.0f * QUESTS_LANE_INSET, bottom - top};
}

static bool
QuestsDrawCurrentMap(Quests *q, const Campaign *campaign, const PlayerCampaignProgress *progress, Rectangle panel) {
    int map = QuestsHighestUnlockedMap(campaign, progress);
    if (map < 0 || QuestsMapCompleted(campaign, progress, map)) return false;
    float center_x = panel.x + panel.width * QUESTS_CURRENT_MAP_CENTER_X;
    Rectangle icon = {
        center_x - QUESTS_CURRENT_MAP_ICON_SIZE * 0.5f,
        panel.y + panel.height * QUESTS_CURRENT_MAP_ICON_CENTER_Y - QUESTS_CURRENT_MAP_ICON_SIZE * 0.5f,
        QUESTS_CURRENT_MAP_ICON_SIZE,
        QUESTS_CURRENT_MAP_ICON_SIZE
    };
    Rectangle label = {
        center_x - QUESTS_CURRENT_MAP_LABEL_WIDTH * 0.5f,
        panel.y + panel.height * QUESTS_CURRENT_MAP_LABEL_CENTER_Y - QUESTS_CURRENT_MAP_LABEL_HEIGHT * 0.5f,
        QUESTS_CURRENT_MAP_LABEL_WIDTH,
        QUESTS_CURRENT_MAP_LABEL_HEIGHT
    };
    bool hover = !QuestsInputBlocked(q) && CheckCollisionPointRec(UiMouse(), icon);
    UiDrawTexture(GuiTex(hover ? GUI_MAP_TRAY_NODE_SELECTED : GUI_MAP_TRAY_NODE), icon, WHITE);
    UiDrawTexture(campaign->maps[map].tray_icon, icon, WHITE);
    QuestsDrawFit(q->font, CapitalizeFirst(LocGet("NEXUS_HUB_FEATURED_CURRENT")), label, 18.0f, QUESTS_TEXT_DIM);
    return QuestsReleasedOn(q, icon);
}

static QuestButton QuestsDrawUnlockChoice(Quests *q, Rectangle popup, bool interactive) {
    Rectangle row = MessagePopupChoiceRow(popup);
    int event = q->dialog.event;
    q->dialog_yes.label = LocGet("CONFIRM_DIALOG_YES");
    q->dialog_no.label = LocGet("CONFIRM_DIALOG_NO");
    if (ButtonDrawEx(&q->dialog_yes, UiRect(row, 0.0f, 0.0f, 0.5f, 1.0f), interactive)) {
        QuestsDialogClose(q);
        q->pending_event = event;
        return QUESTS_UNLOCK;
    }
    if (ButtonDrawEx(&q->dialog_no, UiRect(row, 1.0f, 0.0f, 0.5f, 1.0f), interactive)) QuestsDialogClose(q);
    return QUESTS_NONE;
}

static QuestButton QuestsDrawForfeitChoice(Quests *q, Rectangle popup, const Player *player, bool interactive) {
    Rectangle row = MessagePopupChoiceRow(popup);
    int event = q->dialog.event;
    q->dialog_quit.label = LocGet("NEXUS_COMMIT_MAP_EXPLANATION_QUIT_BUTTON");
    q->dialog_continue.label = LocGet("NEXUS_COMMIT_MAP_EXPLANATION_CONTINUE_BUTTON");
    if (ButtonDrawEx(&q->dialog_quit, UiRect(row, 0.0f, 0.0f, 0.5f, 1.0f), interactive)) {
        QuestsDialogOpen(q, QUESTS_DIALOG_QUIT_MAP, event, "");
        return QUESTS_NONE;
    }
    if (ButtonDrawEx(&q->dialog_continue, UiRect(row, 1.0f, 0.0f, 0.5f, 1.0f), interactive)) {
        QuestsDialogClose(q);
        const PlayerNexusRun *run = NexusPlayerRun(player, event);
        return QuestsEnterMap(q, player, run->event_index, run->difficulty_index) ? QUESTS_NEXUS : QUESTS_NONE;
    }
    if (ButtonDrawEx(&q->dialog_back, MessagePopupBackButton(popup), interactive)) QuestsDialogClose(q);
    return QUESTS_NONE;
}

static QuestButton QuestsDrawMessageBox(Quests *q, const Player *player, bool interactive) {
    QuestsDialog *d = &q->dialog;
    Rectangle popup = MessagePopupDrawCompactMessage(q->popup, q->font, q->body, "", d->text);
    if (d->kind == QUESTS_DIALOG_UNLOCK) return QuestsDrawUnlockChoice(q, popup, interactive);
    if (d->kind == QUESTS_DIALOG_COMMITTED) return QuestsDrawForfeitChoice(q, popup, player, interactive);
    q->dialog_ok.label = LocGet("MAIN_MESSAGE_DIALOG_OK");
    if (ButtonDrawEx(&q->dialog_ok, MessagePopupOkButton(popup), interactive)) QuestsDialogClose(q);
    return QUESTS_NONE;
}

static QuestButton QuestsDrawQuitMap(Quests *q, const Player *player, bool interactive) {
    q->dialog_retreat.label = LocGet("NEXUS_QUIT_SCREEN_RETREAT_BUTTON");
    q->dialog_stay.label = LocGet("NEXUS_QUIT_SCREEN_STAY_BUTTON");
    int event = q->dialog.event;
    const PlayerNexusRun *run = NexusPlayerRun(player, event);
    NexusQuitChoice choice =
        NexusDrawQuitPrompt(q->font, &q->dialog_retreat, &q->dialog_stay, run, GetTime(), interactive);
    if (choice == NEXUS_QUIT_CHOICE_NONE) return QUESTS_NONE;
    QuestsDialogClose(q);
    if (choice == NEXUS_QUIT_CHOICE_STAY) return QUESTS_NONE;
    q->forfeit_event = run->event_index;
    q->pending_event = event;
    return QUESTS_FORFEIT;
}

static QuestButton QuestsDrawExpiredNotice(Quests *q, bool interactive) {
    Rectangle root = UiRoot();
    DrawRectangle(0, 0, root.width, root.height, (Color){0, 0, 0, 150});
    Rectangle panel = UiRect(root, 0.5f, 0.5f, 760.0f, 356.0f);
    UiDrawTexture(q->popup, panel, WHITE);
    HeroesDrawRich(
        q->body,
        q->dialog.text,
        (Rectangle){panel.x + 80.0f, panel.y + 70.0f, panel.width - 160.0f, panel.height - 170.0f},
        24.0f,
        QUESTS_TEXT
    );
    Rectangle ok = {panel.x + (panel.width - 260.0f) * 0.5f, panel.y + panel.height - 98.0f, 260.0f, 66.0f};
    q->dialog_ok.label = LocGet("NEXUS_MAP_EXPIRED_OK");
    if (!ButtonDrawEx(&q->dialog_ok, ok, interactive)) return QUESTS_NONE;
    q->forfeit_event = q->dialog.event;
    QuestsDialogClose(q);
    q->pending_event = -1;
    return QUESTS_FORFEIT;
}

static QuestButton QuestsDrawDialog(Quests *q, const Player *player) {
    QuestsDialog *d = &q->dialog;
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) d->opening_release = false;
    bool interactive = !d->opening_release && !UiInputBlocked();
    if (d->kind == QUESTS_DIALOG_EXPIRED) return QuestsDrawExpiredNotice(q, interactive);
    if (d->kind == QUESTS_DIALOG_QUIT_MAP) return QuestsDrawQuitMap(q, player, interactive);
    return QuestsDrawMessageBox(q, player, interactive);
}

void QuestsOpenLadder(Quests *q, int event) {
    q->ladder_event = event;
}

static void QuestsNoticeExpiredRun(Quests *q, const Nexus *nexus, const Player *player, const PlayerNexusRun *run) {
    if (q->dialog.kind != QUESTS_DIALOG_NONE || !NexusRunExpired(nexus, player, run, QuestsNow())) return;
    char text[QUESTS_DIALOG_TEXT_SIZE];
    LocFormat2(text, sizeof(text), "NEXUS_MAP_EXPIRED_BODY", NexusEventAt(nexus, run->event_index)->name, "");
    QuestsDialogOpen(q, QUESTS_DIALOG_EXPIRED, run->event_index, text);
}

static bool QuestsLadderClosed(const Quests *q, const Nexus *nexus, const Player *player) {
    if (q->ladder_event < 0) return false;
    if (NexusEventIsGauntlet(q->ladder_event)) return QuestsEventLocked(nexus, player, q->ladder_event);
    return !NexusEventLive(NexusEventAt(nexus, q->ladder_event), NexusWeekdayToday());
}

QuestButton QuestsDraw(Quests *q, const Nexus *nexus, const Player *player, const Campaign *campaign) {
    QuestButton clicked = QUESTS_NONE;
    QuestsEnsureHubImages(q, nexus);
    QuestsNoticeExpiredRun(q, nexus, player, &player->nexus_run);
    QuestsNoticeExpiredRun(q, nexus, player, &player->gauntlet.run);
    bool dialog_open = q->dialog.kind != QUESTS_DIALOG_NONE;

    Rectangle root = UiRoot();

    DrawRectangle(0, 0, root.width, root.height, (Color){0, 0, 0, 170});

    Rectangle panel = UiRect(root, 0.5f, 0.6f, 940.0f, 597.0f);
    {
        Rectangle src = {0, 0, q->background.width, q->background.height};
        DrawTexturePro(q->background, src, panel, (Vector2){0, 0}, 0.0f, WHITE);
    }

    UiDrawTextCentered(
        q->font, LocGet("PVE_HUB_TITLE"), (Rectangle){0.0f, panel.y + 38.0f, UiWidth(), 0.0f}, 42.0f, QUESTS_TEXT
    );

    QuestsCollectLiveEvents(q, nexus, player);
    if (QuestsLadderClosed(q, nexus, player)) q->ladder_event = -1;

    bool ladder = q->ladder_event >= 0;
    if (ladder) {
        if (QuestsDrawLadder(q, nexus, player, panel)) clicked = QUESTS_NEXUS;
    } else {
        QuestsDrawCarousel(q, nexus, player, panel);
    }
    bool ladder_opened = !ladder && q->ladder_event >= 0;

    Rectangle back_rect = {0};
    bool interactive = !QuestsInputBlocked(q);
    if (!ladder) {
        Rectangle dst = UiRect(panel, 0.5f, 0.88f, 211.0f, 95.0f);

        UiDrawTextCentered(
            q->font,
            LocGet("NEXUS_HUB_FEATURED_CONTINUE"),
            (Rectangle){0.0f, dst.y - QUESTS_CONTINUE_SIZE, UiWidth(), 0.0f},
            QUESTS_CONTINUE_SIZE,
            QUESTS_TEXT
        );

        if (ButtonDrawEx(&q->map, dst, interactive)) clicked = QUESTS_MAP;
        if (QuestsDrawCurrentMap(q, campaign, &player->campaign_progress, panel)) {
            GuiClickSoundPlay();
            clicked = QUESTS_MAP;
        }
        QuestsDrawKeyStrip(q, player, QuestsKeyStrip(panel, dst));
        Rectangle news_rect = {panel.x + 36.0f, panel.y + panel.height * 0.07f, 54.0f, 54.0f};
        if (ButtonDrawEx(&q->news, news_rect, interactive)) clicked = QUESTS_NEWS;
    } else {
        back_rect = (Rectangle){panel.x + 36.0f, panel.y + panel.height * 0.07f, 54.0f, 54.0f};
        if (ButtonDrawEx(&q->back, back_rect, interactive)) q->ladder_event = -1;
    }

    Rectangle close_rect;
    {
        float s = 61.0f;
        close_rect = (Rectangle){panel.x + panel.width - s * 1.25f, panel.y + panel.height * 0.07f, s, s};
        if (ButtonDrawEx(&q->esc, close_rect, interactive)) clicked = QUESTS_CLOSE;
    }

    Vector2 mouse = UiMouse();
    Rectangle top_ui = {0.0f, 0.0f, UiWidth(), 96.0f};
    bool scrim_hover = !CheckCollisionPointRec(mouse, panel) && !CheckCollisionPointRec(mouse, close_rect) &&
                       !CheckCollisionPointRec(mouse, back_rect) && !CheckCollisionPointRec(mouse, top_ui);
    if (UiInputBlocked() || dialog_open)
        q->scrim_armed = false;
    else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        q->scrim_armed = scrim_hover;

    if (!UiInputBlocked() && !dialog_open && !ladder_opened && clicked == QUESTS_NONE &&
        IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && q->scrim_armed && scrim_hover) {
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        if (q->ladder_event >= 0)
            q->ladder_event = -1;
        else
            clicked = QUESTS_CLOSE;
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) q->scrim_armed = false;

    if (dialog_open) {
        QuestButton dialog_result = QuestsDrawDialog(q, player);
        if (dialog_result != QUESTS_NONE) clicked = dialog_result;
    }

    if (clicked == QUESTS_CLOSE || clicked == QUESTS_NEXUS || clicked == QUESTS_NEWS) {
        q->ladder_event = -1;
        QuestsDialogClose(q);
    }
    return clicked;
}
