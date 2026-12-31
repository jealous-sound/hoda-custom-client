#define NEWS_ANNOUNCEMENTS_PATH "data/announcements.json"
#define NEWS_ANNOUNCEMENT_CAPACITY 8
#define NEWS_NO_ANNOUNCEMENT 0
#define NEWS_ANNOUNCEMENT_RANK -1
#define NEWS_ANNOUNCEMENT_IMAGE GUI_PVP_BANNER
#define NEWS_CLAIM_CAPACITY 8
#define NEWS_NO_CLAIM (-1)
#define NEWS_MAX_MESSAGES (NEXUS_MAX_EVENTS + NEWS_ANNOUNCEMENT_CAPACITY)
#define NEWS_LOC_KEY_SIZE 96
#define NEWS_IMAGE_REF_SIZE 72
#define NEWS_FRAME_X 160.0f
#define NEWS_FRAME_Y 72.0f
#define NEWS_FRAME_W 961.0f
#define NEWS_FRAME_H 648.0f
#define NEWS_TITLE_H 65.0f
#define NEWS_CONTENT_X 242.0f
#define NEWS_CONTENT_W 798.0f
#define NEWS_FEATURED_Y 178.0f
#define NEWS_FEATURED_H 227.0f
#define NEWS_FEATURED_CELL_W 399.0f
#define NEWS_FEATURED_VISIBLE 2
#define NEWS_FEATURED_MARGIN 6.0f
#define NEWS_FEATURED_IMAGE_SIZE 170.0f
#define NEWS_LIST_Y 405.0f
#define NEWS_LIST_H 268.0f
#define NEWS_ROW_H 112.0f
#define NEWS_ROW_ICON_SIZE 92.0f
#define NEWS_ROW_TEXT_X 112.0f
#define NEWS_ROW_TIMER_W 170.0f
#define NEWS_ROW_LINE_H 6.0f
#define NEWS_CLAIM_BUTTON_W 216.0f
#define NEWS_CLAIM_BUTTON_H 72.0f
#define NEWS_CLAIM_BUTTON_RIGHT_GAP 14.0f
#define NEWS_CLAIM_TEXT_GAP 12.0f
#define NEWS_AWARD_SECONDS 1.0f
#define NEWS_AWARD_FADE_SECONDS 0.3f
#define NEWS_AWARD_START_Y 0.12f
#define NEWS_AWARD_END_Y -0.12f
#define NEWS_ARROW_W 82.0f
#define NEWS_ARROW_H 104.0f
#define NEWS_ARROW_Y 232.0f
#define NEWS_ARROW_LEFT_X 160.0f
#define NEWS_ARROW_RIGHT_X 1039.0f
#define NEWS_WHEEL_STEP 60.0f
#define NEWS_TAP_SLOP 12.0f
#define NEWS_BUTTON_X 13.0f
#define NEWS_BUTTON_Y 227.0f
#define NEWS_BUTTON_SIZE 73.0f
#define NEWS_TICKER_W 400.0f
#define NEWS_TICKER_H 104.0f
#define NEWS_TICKER_Y 98.0f
#define NEWS_TICKER_IMAGE_X 52.0f
#define NEWS_TICKER_IMAGE_Y 22.0f
#define NEWS_TICKER_IMAGE_SIZE 60.0f
#define NEWS_TICKER_TEXT_X 120.0f
#define NEWS_TICKER_TEXT_W 232.0f
#define NEWS_TICKER_TITLE_Y 14.0f
#define NEWS_TICKER_TITLE_H 30.0f
#define NEWS_TICKER_TIMER_Y 44.0f
#define NEWS_TICKER_TIMER_H 46.0f
#define NEWS_POPUP_TITLE_X 232.0f
#define NEWS_POPUP_TITLE_Y 161.0f
#define NEWS_POPUP_TITLE_W 817.0f
#define NEWS_POPUP_TITLE_H 39.0f
#define NEWS_POPUP_SUBTITLE_Y 201.0f
#define NEWS_POPUP_SUBTITLE_H 65.0f
#define NEWS_POPUP_IMAGE_X 245.0f
#define NEWS_POPUP_IMAGE_Y 281.0f
#define NEWS_POPUP_IMAGE_SIZE 376.0f
#define NEWS_POPUP_MESSAGE_X 651.0f
#define NEWS_POPUP_MESSAGE_Y 286.0f
#define NEWS_POPUP_MESSAGE_W 380.0f
#define NEWS_POPUP_MESSAGE_H 292.0f
#define NEWS_POPUP_CHANGER_H 60.0f
#define NEWS_POPUP_LINK_X 711.0f
#define NEWS_POPUP_LINK_Y 594.0f
#define NEWS_POPUP_LINK_W 272.0f
#define NEWS_POPUP_LINK_H 68.0f
#define NEWS_TEXT_MIN_SIZE 11.0f
#define NEWS_ZOOM_SECONDS 0.5f
#define NEWS_ZOOM_MAX_FRAME_SECONDS (1.0f / 30.0f)
#define NEWS_ZOOM_MIN_SCALE 0.01f
#define NEWS_ZOOM_SOURCE_OFFSET_Y -30.0f

static const Color NEWS_TEXT = {235, 232, 220, 255};
static const Color NEWS_TEXT_DIM = {180, 176, 166, 255};
static const Color NEWS_TITLE_COLOR = {246, 226, 170, 255};
static const Color NEWS_CHANGER_COLOR = {255, 165, 0, 255};
static const Color NEWS_CLAIMED_TINT = {120, 120, 120, 255};

typedef enum { NEWS_TIMING_ACTIVE = 0, NEWS_TIMING_NEXT, NEWS_TIMING_EXPIRED } NewsTiming;
typedef enum { NEWS_NONE = 0, NEWS_OPEN_EVENT, NEWS_CLAIM } NewsAction;
typedef enum { NEWS_VIEW_CLOSED = 0, NEWS_VIEW_FEED, NEWS_VIEW_MESSAGE } NewsView;
typedef enum { NEWS_ZOOM_NONE = 0, NEWS_ZOOM_OPENING, NEWS_ZOOM_CLOSING } NewsZoom;
typedef enum {
    NEWS_NOTICE_NONE = 0,
    NEWS_NOTICE_ROSTER_FULL,
    NEWS_NOTICE_ALREADY_CLAIMED,
    NEWS_NOTICE_RETRY
} NewsNotice;

typedef struct {
    char title[NEWS_LOC_KEY_SIZE];
    char subtitle[NEWS_LOC_KEY_SIZE];
    char summary[NEWS_LOC_KEY_SIZE];
    char message[NEWS_LOC_KEY_SIZE];
} NewsText;

typedef struct {
    NewsText text;
    char image[NEWS_IMAGE_REF_SIZE];
    long long starts_at;
    long long ends_at;
} NewsAnnouncement;

typedef struct {
    char id[NEWS_CLAIM_ID_CAPACITY];
    char title[NEWS_LOC_KEY_SIZE];
    char subtitle[NEWS_LOC_KEY_SIZE];
    long long starts_at;
    long long ends_at;
    PvpReward reward;
} NewsClaim;

typedef struct {
    int event;
    int announcement;
    NewsTiming timing;
    long long started_at;
    long long seconds;
} NewsMessage;

typedef struct {
    NewsText text[NEXUS_MAX_EVENTS];
    NewsAnnouncement announcements[NEWS_ANNOUNCEMENT_CAPACITY];
    int announcement_count;
    NewsClaim claims[NEWS_CLAIM_CAPACITY];
    int claim_count;
    bool claimed_since_opened[NEWS_CLAIM_CAPACITY];
    int claim_rows[NEWS_CLAIM_CAPACITY];
    int claim_row_count;
    int waiting_claim;
    int awarded_claim;
    float award_time;
    Vector2 claim_button_center;
    NewsNotice notice;
    NewsMessage messages[NEWS_MAX_MESSAGES];
    int message_count;
    int featured_count;
    int unseen_count;
    NewsView view;
    NewsZoom zoom;
    float zoom_progress;
    NewsMessage opened;
    bool opened_from_feed;
    bool auto_shown;
    int target_event;
    bool pvp_event_requested;
    int featured_scroll;
    float list_scroll;
    bool dragging;
    bool drag_moved;
    Vector2 drag_start;
    float drag_scroll;
    bool scrim_armed;
    Button link;
    Button feed_button;
    Button claim_button;
    Button notice_ok;
} News;

static float NewsLeft(void) {
    return (UiWidth() - UI_DESIGN_W) * 0.5f;
}

static float NewsTop(void) {
    return (UiHeight() - UI_DESIGN_H) * 0.5f;
}

static Rectangle NewsDesignRect(float x, float y, float width, float height) {
    return (Rectangle){NewsLeft() + x, NewsTop() + y, width, height};
}

static void NewsTextLoad(NewsText *text, const cJSON *item) {
    StrCopy(text->title, sizeof(text->title), JsonStr(item, "title"));
    StrCopy(text->subtitle, sizeof(text->subtitle), JsonStr(item, "subtitle"));
    StrCopy(text->summary, sizeof(text->summary), JsonStr(item, "summary"));
    StrCopy(text->message, sizeof(text->message), JsonStr(item, "message"));
}

static long long NewsJsonTime(const cJSON *item, const char *key) {
    const cJSON *value = cJSON_GetObjectItemCaseSensitive((cJSON *)item, key);
    return cJSON_IsNumber(value) ? (long long)value->valuedouble : 0;
}

void NewsLoadAnnouncements(News *news, const char *path) {
    news->announcement_count = 0;
    if (!FileExists(path)) return;
    cJSON *root = JsonLoadFile(path);
    cJSON *item = NULL;
    cJSON_ArrayForEach(item, root) {
        if (news->announcement_count == NEWS_ANNOUNCEMENT_CAPACITY) break;
        NewsAnnouncement *announcement = &news->announcements[news->announcement_count++];
        NewsTextLoad(&announcement->text, item);
        StrCopy(announcement->image, sizeof(announcement->image), JsonStr(item, "image"));
        announcement->starts_at = NewsJsonTime(item, "starts_at");
        announcement->ends_at = NewsJsonTime(item, "ends_at");
    }
    cJSON_Delete(root);
}

void NewsLoadClaims(News *news, const char *path) {
    news->claim_count = 0;
    news->claim_row_count = 0;
    news->waiting_claim = NEWS_NO_CLAIM;
    news->awarded_claim = NEWS_NO_CLAIM;
    if (!FileExists(path)) return;
    cJSON *root = JsonLoadFile(path);
    bool readable = JsonInt(root, "version") == NEWS_CLAIMS_VERSION;
    if (!readable) TraceLog(LOG_WARNING, "News: %s is for another client version", path);
    cJSON *claims = readable ? cJSON_GetObjectItemCaseSensitive(root, "claims") : NULL;
    cJSON *item = NULL;
    cJSON_ArrayForEach(item, claims) {
        if (news->claim_count == NEWS_CLAIM_CAPACITY) break;
        NewsClaim *claim = &news->claims[news->claim_count++];
        StrCopy(claim->id, sizeof(claim->id), JsonStr(item, "id"));
        StrCopy(claim->title, sizeof(claim->title), JsonStr(item, "title"));
        StrCopy(claim->subtitle, sizeof(claim->subtitle), JsonStr(item, "subtitle"));
        claim->starts_at = NewsJsonTime(item, "starts_at");
        claim->ends_at = NewsJsonTime(item, "ends_at");
        claim->reward = PvpRewardParse(cJSON_GetObjectItemCaseSensitive(item, "reward"));
    }
    cJSON_Delete(root);
}

void NewsInitialize(News *news, const Nexus *nexus, const char *path) {
    memset(news, 0, sizeof(*news));
    news->target_event = -1;
    news->auto_shown = getenv("HOD_SHOT") != NULL;
    Font font = GuiFont(FNT_COOL);
    news->link = ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, "", font, (Vector2){0.5f, 0.5f}, 0.32f);
    news->feed_button = ButtonLoad(GUI_NEWS_BUTTON, GUI_NEWS_BUTTON);
    ButtonSetClickSound(&news->feed_button, SND_UI_BIG_BUTTON);
    news->claim_button = ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, "", font, (Vector2){0.5f, 0.5f}, 0.36f);
    news->notice_ok = ButtonLoadText(
        GUI_BTN_GOLD, GUI_BTN_GOLD_ON, LocGet("MAIN_MESSAGE_DIALOG_OK"), font, (Vector2){0.5f, 0.5f}, 0.34f
    );

    cJSON *root = JsonLoadFile(path);
    if (!cJSON_IsArray(root)) TraceLog(LOG_FATAL, "News: %s is not an array", path);
    int loaded = 0;
    cJSON *item = NULL;
    cJSON_ArrayForEach(item, root) {
        int event = NexusFindEvent(nexus, JsonStr(item, "event"));
        if (event < 0) TraceLog(LOG_FATAL, "News: unknown event %s", JsonStr(item, "event"));
        NewsTextLoad(&news->text[event], item);
        loaded++;
    }
    cJSON_Delete(root);
    if (loaded != NexusEventCount(nexus))
        TraceLog(LOG_FATAL, "News: %d of %d events have text", loaded, NexusEventCount(nexus));
    NewsLoadAnnouncements(news, NEWS_ANNOUNCEMENTS_PATH);
    NewsLoadClaims(news, NEWS_CLAIMS_PATH);
}

void NewsDescribeEvents(const News *news, const Nexus *nexus, Quests *quests) {
    for (int event = 0; event < NexusEventCount(nexus); event++)
        QuestsDescribeEvent(quests, event, news->text[event].summary);
    QuestsDescribeEvent(quests, NEXUS_GAUNTLET_EVENT, "HODA_GAUNTLET_DESCRIPTION");
}

static bool NewsIsAnnouncement(const NewsMessage *message) {
    return message->announcement != NEWS_NO_ANNOUNCEMENT;
}

static const NewsText *NewsMessageText(const News *news, const NewsMessage *message) {
    if (NewsIsAnnouncement(message)) return &news->announcements[message->announcement - 1].text;
    return &news->text[message->event];
}

static int NewsRank(const NexusEvent *e, NewsTiming timing) {
    if (timing != NEWS_TIMING_ACTIVE) return 2 + timing;
    if (e->weekday == 0 && e->unlock_key == 0) return 0;
    return e->weekday != 0 ? 1 : 2;
}

static int NewsMessageRank(const Nexus *nexus, const NewsMessage *message) {
    if (NewsIsAnnouncement(message)) return NEWS_ANNOUNCEMENT_RANK;
    return NewsRank(NexusEventAt(nexus, message->event), message->timing);
}

static void NewsInsert(News *news, const Nexus *nexus, NewsMessage message) {
    int rank = NewsMessageRank(nexus, &message);
    int at = news->message_count++;
    while (at > 0 && NewsMessageRank(nexus, &news->messages[at - 1]) > rank) {
        news->messages[at] = news->messages[at - 1];
        at--;
    }
    news->messages[at] = message;
}

static bool NewsClaimOpen(const NewsClaim *claim, const Player *player, long long now) {
    bool tutorial_done = player->tutorial.main_complete && player->tutorial.consume_complete;
    return tutorial_done && now >= claim->starts_at && now < claim->ends_at &&
           !NewsClaimsHave(&player->news_claims, claim->id);
}

static int NewsCollectClaims(News *news, const Player *player, long long now) {
    int unclaimed = 0;
    news->claim_row_count = 0;
    for (int i = 0; i < news->claim_count; i++) {
        bool open = NewsClaimOpen(&news->claims[i], player, now);
        if (open || news->claimed_since_opened[i]) news->claim_rows[news->claim_row_count++] = i;
        unclaimed += open;
    }
    return unclaimed;
}

static void NewsCollect(News *news, const Nexus *nexus, const Player *player, long long now) {
    news->message_count = 0;
    news->unseen_count = ServerActionsActive() ? NewsCollectClaims(news, player, now) : 0;
    for (int i = 0; i < news->announcement_count; i++) {
        const NewsAnnouncement *announcement = &news->announcements[i];
        if (now < announcement->starts_at || now >= announcement->ends_at) continue;
        NewsInsert(news, nexus, (NewsMessage){.announcement = i + 1, .started_at = announcement->starts_at});
        if (announcement->starts_at > player->news_seen_at) news->unseen_count++;
    }
    for (int event = 0; event < NexusEventCount(nexus); event++) {
        const NexusEvent *e = NexusEventAt(nexus, event);
        NewsMessage message = {.event = event, .timing = NEWS_TIMING_ACTIVE};
        bool rotates = e->weekday == 0 && e->unlock_key == 0 && e->duration > 0;
        if (NexusEventScheduled(nexus, player, event, now)) {
            message.seconds = NexusEventTimeRemaining(nexus, player, event, now);
            message.started_at = e->unlock_key == 0 ? NexusEventWindowStart(e, now) : 0;
        } else if (rotates && NexusEventScheduled(nexus, player, event, now + e->duration)) {
            message.timing = NEWS_TIMING_NEXT;
            message.started_at = NexusEventWindowStart(e, now + e->duration);
            message.seconds = message.started_at - now;
        } else if (rotates && NexusEventScheduled(nexus, player, event, now - e->duration)) {
            message.timing = NEWS_TIMING_EXPIRED;
            message.started_at = NexusEventWindowStart(e, now - e->duration);
            message.seconds = now - NexusEventWindowStart(e, now);
        } else {
            continue;
        }
        NewsInsert(news, nexus, message);
        if (message.timing == NEWS_TIMING_ACTIVE && message.started_at > player->news_seen_at) news->unseen_count++;
    }
    news->featured_count = 0;
    while (news->featured_count < news->message_count &&
           NewsMessageRank(nexus, &news->messages[news->featured_count]) <= 0)
        news->featured_count++;
    if (news->featured_count == 0 && news->message_count > 0) news->featured_count = 1;
}

bool NewsIsOpen(const News *news) {
    return news->view != NEWS_VIEW_CLOSED;
}

int NewsTargetEvent(const News *news) {
    return news->target_event;
}

void NewsOpen(News *news, Player *player) {
    news->view = NEWS_VIEW_FEED;
    news->zoom = NEWS_ZOOM_OPENING;
    news->zoom_progress = 0.0f;
    news->list_scroll = 0.0f;
    news->featured_scroll = 0;
    news->scrim_armed = false;
    memset(news->claimed_since_opened, 0, sizeof(news->claimed_since_opened));
    news->awarded_claim = NEWS_NO_CLAIM;
    news->notice = NEWS_NOTICE_NONE;
    player->news_seen_at = ServerNow();
}

static bool NewsBeginClaim(News *news, const Player *player, int index) {
    int heroes = PvpRewardUnitCount(&news->claims[index].reward);
    if (heroes > 0 && !PlayerRosterHasCapacity(player, heroes)) {
        news->notice = NEWS_NOTICE_ROSTER_FULL;
        return false;
    }
    news->waiting_claim = index;
    return true;
}

bool NewsClaimWaiting(const News *news) {
    return news->waiting_claim != NEWS_NO_CLAIM;
}

cJSON *NewsClaimAction(const News *news) {
    cJSON *fields = ServerActionCreate("news_claim");
    if (fields) cJSON_AddStringToObject(fields, "claim", news->claims[news->waiting_claim].id);
    return fields;
}

const PvpReward *NewsFinishClaim(News *news, const Player *player, bool paid) {
    int index = news->waiting_claim;
    news->waiting_claim = NEWS_NO_CLAIM;
    if (!paid) {
        bool claimed_before = NewsClaimsHave(&player->news_claims, news->claims[index].id);
        news->notice = claimed_before ? NEWS_NOTICE_ALREADY_CLAIMED : NEWS_NOTICE_RETRY;
        return NULL;
    }
    news->claimed_since_opened[index] = true;
    return &news->claims[index].reward;
}

void NewsShowAward(News *news, const PvpReward *reward) {
    for (int i = 0; i < news->claim_count; i++)
        if (&news->claims[i].reward == reward) news->awarded_claim = i;
    news->award_time = 0.0f;
}

bool NewsAutoShow(News *news, Player *player) {
    if (news->auto_shown) return false;
    news->auto_shown = true;
    NewsOpen(news, player);
    return true;
}

static void NewsOpenMessage(News *news, const NewsMessage *message, bool from_feed) {
    news->opened = *message;
    news->opened_from_feed = from_feed;
    news->view = NEWS_VIEW_MESSAGE;
    news->scrim_armed = false;
    GuiSoundPlay(SND_UI_TAB);
}

void NewsOpenEvent(News *news, const Nexus *nexus, const Player *player, int event) {
    NewsCollect(news, nexus, player, ServerNow());
    for (int i = 0; i < news->message_count; i++) {
        if (!NewsIsAnnouncement(&news->messages[i]) && news->messages[i].event == event) {
            NewsOpenMessage(news, &news->messages[i], false);
            return;
        }
    }
}

static void NewsCloseCurrent(News *news) {
    news->scrim_armed = false;
    if (news->view == NEWS_VIEW_FEED) {
        news->zoom = NEWS_ZOOM_CLOSING;
        news->zoom_progress = 0.0f;
        return;
    }
    news->view = news->opened_from_feed ? NEWS_VIEW_FEED : NEWS_VIEW_CLOSED;
}

bool NewsHandleBack(News *news) {
    if (!NewsIsOpen(news)) return false;
    if (news->zoom != NEWS_ZOOM_NONE) return true;
    if (news->notice != NEWS_NOTICE_NONE) {
        news->notice = NEWS_NOTICE_NONE;
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        return true;
    }
    NewsCloseCurrent(news);
    GuiSoundPlay(SND_UI_POPUP_CLOSE);
    return true;
}

static const char *NewsTitle(const News *news, const Nexus *nexus, const NewsMessage *message) {
    const char *title = NewsMessageText(news, message)->title;
    if (title[0] || NewsIsAnnouncement(message)) return LocGet(title);
    return NexusEventAt(nexus, message->event)->name;
}

static Texture2D NewsMessageImage(const News *news, Quests *quests, const NewsMessage *message) {
    if (!NewsIsAnnouncement(message)) return QuestsHubImage(quests, message->event);
    const char *image = news->announcements[message->announcement - 1].image;
    return image[0] ? RuneIconLoad(image) : GuiTex(NEWS_ANNOUNCEMENT_IMAGE);
}

static Color NewsMessageHighlight(const Nexus *nexus, const NewsMessage *message) {
    return NewsIsAnnouncement(message) ? NEWS_TITLE_COLOR : NexusEventAt(nexus, message->event)->highlight;
}

static void
NewsTitleWithState(char *out, size_t size, const News *news, const Nexus *nexus, const NewsMessage *message) {
    char time_text[48];
    const char *title = NewsTitle(news, nexus, message);
    if (message->timing == NEWS_TIMING_EXPIRED) {
        snprintf(out, size, "%s %s", title, LocGet("NEWSFEED_TITLE_DESCRIPTOR_EXPIRED"));
    } else if (message->timing == NEWS_TIMING_NEXT) {
        snprintf(out, size, "%s %s", title, LocGet("NEWSFEED_TITLE_DESCRIPTOR_NEXT"));
    } else if (message->seconds > 0) {
        QuestsShortTime(time_text, sizeof(time_text), message->seconds);
        snprintf(out, size, "%s <color=orange>(%s)</color>", title, time_text);
    } else {
        StrCopy(out, size, title);
    }
}

static void NewsTimerText(char *out, size_t size, const NewsMessage *message) {
    char time_text[48];
    QuestsShortTime(time_text, sizeof(time_text), message->seconds);
    LocFormat2(
        out,
        size,
        message->timing == NEWS_TIMING_EXPIRED ? "NEWSFEED_PREVIOUS_TIME" : "NEWSFEED_COMING_TIME",
        time_text,
        ""
    );
}

static void NewsDrawRich(Font font, const char *text, Rectangle box, float size, Color color) {
    HeroesDrawRich(font, text, box, CampaignFitWrappedSize(font, text, box, size, NEWS_TEXT_MIN_SIZE), color);
}

static void NewsDrawTickerLine(Font font, const char *text, Rectangle box, float size, Color color) {
    float width = MeasureTextEx(font, text, size, 1.0f).x;
    if (width > box.width) {
        size *= box.width / width;
        width = box.width;
    }
    DrawTextEx(font, text, (Vector2){box.x + (box.width - width) * 0.5f, box.y}, size, 1.0f, color);
}

static float NewsZoomScale(const News *news) {
    if (news->zoom == NEWS_ZOOM_NONE) return 1.0f;
    float shown = news->zoom == NEWS_ZOOM_OPENING ? news->zoom_progress : 1.0f - news->zoom_progress;
    return Lerp(NEWS_ZOOM_MIN_SCALE, 1.0f, shown);
}

static Vector2 NewsZoomOffset(const News *news) {
    if (news->zoom == NEWS_ZOOM_NONE) return (Vector2){0.0f, 0.0f};
    float hidden = news->zoom == NEWS_ZOOM_OPENING ? 1.0f - news->zoom_progress : news->zoom_progress;
    float source_x = NEWS_BUTTON_X + NEWS_BUTTON_SIZE * 0.5f - UiWidth() * 0.5f;
    return (Vector2){source_x * hidden, NEWS_ZOOM_SOURCE_OFFSET_Y * hidden};
}

static Vector2 NewsZoomPoint(const News *news, Vector2 point) {
    Vector2 center = {UiWidth() * 0.5f, UiHeight() * 0.5f};
    Vector2 offset = NewsZoomOffset(news);
    float scale = NewsZoomScale(news);
    return (Vector2){
        center.x + offset.x + (point.x - center.x) * scale,
        center.y + offset.y + (point.y - center.y) * scale,
    };
}

static void NewsZoomBegin(const News *news) {
    Vector2 origin = NewsZoomPoint(news, (Vector2){0.0f, 0.0f});
    float scale = NewsZoomScale(news);
    rlPushMatrix();
    rlTranslatef(origin.x, origin.y, 0.0f);
    rlScalef(scale, scale, 1.0f);
}

static void NewsZoomEnd(void) {
    rlPopMatrix();
}

static bool NewsZoomAdvance(News *news, float dt) {
    if (news->zoom == NEWS_ZOOM_NONE) return false;
    news->zoom_progress += fminf(dt, NEWS_ZOOM_MAX_FRAME_SECONDS) / NEWS_ZOOM_SECONDS;
    if (news->zoom_progress < 1.0f) return false;
    bool closed = news->zoom == NEWS_ZOOM_CLOSING;
    news->zoom = NEWS_ZOOM_NONE;
    if (closed) news->view = NEWS_VIEW_CLOSED;
    return closed;
}

static void NewsDrawScrim(void) {
    DrawRectangle(0, 0, (int)UiWidth() + 1, (int)UiHeight() + 1, (Color){0, 0, 0, 150});
}

static void NewsDrawFrame(const char *title) {
    Rectangle frame = NewsDesignRect(NEWS_FRAME_X, NEWS_FRAME_Y, NEWS_FRAME_W, NEWS_FRAME_H);
    UiDrawTexture(GuiTex(GUI_STORE_OVERLAY), frame, WHITE);
    if (title) {
        Rectangle band = {frame.x, frame.y + NEWS_TITLE_H, frame.width, 0.0f};
        UiDrawTextCentered(GuiFont(FNT_COOL), title, band, 40.0f, NEWS_TEXT);
    }
}

static bool NewsScrimClicked(News *news) {
    Vector2 mouse = UiMouse();
    Rectangle frame = NewsDesignRect(NEWS_FRAME_X, NEWS_FRAME_Y, NEWS_FRAME_W, NEWS_FRAME_H);
    bool outside = !CheckCollisionPointRec(mouse, frame);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) news->scrim_armed = outside;
    bool clicked = IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && news->scrim_armed && outside;
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) news->scrim_armed = false;
    return clicked;
}

static bool NewsCellTapped(const News *news, Rectangle cell) {
    return IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && !news->drag_moved && CheckCollisionPointRec(UiMouse(), cell) &&
           CheckCollisionPointRec(news->drag_start, cell);
}

static void NewsDrawImageFit(Texture2D texture, Rectangle dst, Color tint) {
    if (texture.id == 0) return;
    float fit = fminf(dst.width / texture.width, dst.height / texture.height);
    Rectangle fitted = {
        dst.x + (dst.width - texture.width * fit) * 0.5f,
        dst.y + (dst.height - texture.height * fit) * 0.5f,
        texture.width * fit,
        texture.height * fit,
    };
    UiDrawTexture(texture, fitted, tint);
}

static bool NewsDrawFeaturedCell(
    News *news, Quests *quests, const Nexus *nexus, const NewsMessage *message, Rectangle cell, bool enabled
) {
    Rectangle frame = {
        cell.x + NEWS_FEATURED_MARGIN,
        cell.y + NEWS_FEATURED_MARGIN,
        cell.width - NEWS_FEATURED_MARGIN * 2.0f,
        cell.height - NEWS_FEATURED_MARGIN * 2.0f,
    };
    QuestsDrawFrame(quests->frame, frame, QUESTS_FRAME_BORDER, WHITE);
    Rectangle image = {
        frame.x + 10.0f,
        frame.y + (frame.height - NEWS_FEATURED_IMAGE_SIZE) * 0.5f,
        NEWS_FEATURED_IMAGE_SIZE,
        NEWS_FEATURED_IMAGE_SIZE
    };
    NewsDrawImageFit(NewsMessageImage(news, quests, message), image, WHITE);
    float text_x = image.x + image.width + 10.0f;
    float text_w = frame.x + frame.width - 10.0f - text_x;
    char title[256];
    NewsTitleWithState(title, sizeof(title), news, nexus, message);
    Rectangle title_box = {text_x, frame.y + 10.0f, text_w, 76.0f};
    NewsDrawRich(GuiFont(FNT_MENU), title, title_box, 18.0f, NEWS_TITLE_COLOR);
    DrawRectangle((int)text_x, (int)(frame.y + 90.0f), (int)text_w, 2, NewsMessageHighlight(nexus, message));
    const char *summary = LocGet(NewsMessageText(news, message)->summary);
    Rectangle summary_box = {text_x, frame.y + 98.0f, text_w, frame.height - 106.0f};
    NewsDrawRich(GuiFont(FNT_MENU), summary, summary_box, 15.0f, NEWS_TEXT);
    return enabled && NewsCellTapped(news, frame);
}

static bool NewsDrawArrow(News *news, Rectangle rect, bool left, bool enabled) {
    if (!enabled) return false;
    QuestsDrawArrowTexture(rect, left);
    return NewsCellTapped(news, rect);
}

static void NewsDrawFeatured(News *news, Quests *quests, const Nexus *nexus, bool enabled) {
    int visible = news->featured_count < NEWS_FEATURED_VISIBLE ? news->featured_count : NEWS_FEATURED_VISIBLE;
    int max_scroll = news->featured_count - visible;
    if (news->featured_scroll > max_scroll) news->featured_scroll = max_scroll;
    float total = visible * NEWS_FEATURED_CELL_W;
    float x = NewsLeft() + NEWS_CONTENT_X + (NEWS_CONTENT_W - total) * 0.5f;
    float y = NewsTop() + NEWS_FEATURED_Y;
    for (int i = 0; i < visible; i++) {
        const NewsMessage *message = &news->messages[news->featured_scroll + i];
        Rectangle cell = {x + i * NEWS_FEATURED_CELL_W, y, NEWS_FEATURED_CELL_W, NEWS_FEATURED_H};
        if (NewsDrawFeaturedCell(news, quests, nexus, message, cell, enabled)) NewsOpenMessage(news, message, true);
    }
    Rectangle left = NewsDesignRect(NEWS_ARROW_LEFT_X, NEWS_ARROW_Y, NEWS_ARROW_W, NEWS_ARROW_H);
    Rectangle right = NewsDesignRect(NEWS_ARROW_RIGHT_X, NEWS_ARROW_Y, NEWS_ARROW_W, NEWS_ARROW_H);
    if (NewsDrawArrow(news, left, true, enabled && news->featured_scroll > 0)) news->featured_scroll--;
    if (NewsDrawArrow(news, right, false, enabled && news->featured_scroll < max_scroll)) news->featured_scroll++;
}

static void NewsDrawRow(News *news, Quests *quests, const Nexus *nexus, const NewsMessage *message, Rectangle row) {
    UiDrawTexture(GuiTex(GUI_NEWS_ROW_LINE), (Rectangle){row.x, row.y, row.width, NEWS_ROW_LINE_H}, WHITE);
    Rectangle icon = {row.x, row.y + 12.0f, NEWS_ROW_ICON_SIZE, NEWS_ROW_ICON_SIZE};
    NewsDrawImageFit(NewsMessageImage(news, quests, message), icon, WHITE);
    bool timed = message->timing != NEWS_TIMING_ACTIVE;
    float text_w = row.width - NEWS_ROW_TEXT_X - (timed ? NEWS_ROW_TIMER_W : 0.0f);
    char title[256];
    NewsTitleWithState(title, sizeof(title), news, nexus, message);
    Rectangle title_box = {row.x + NEWS_ROW_TEXT_X, row.y + 12.0f, text_w, 40.0f};
    NewsDrawRich(GuiFont(FNT_MENU), title, title_box, 18.0f, NEWS_TITLE_COLOR);
    const char *subtitle = message->timing == NEWS_TIMING_EXPIRED ? LocGet("ALLY_EXPIRED")
                           : message->timing == NEWS_TIMING_NEXT  ? ""
                                                                  : LocGet(NewsMessageText(news, message)->summary);
    Rectangle subtitle_box = {row.x + NEWS_ROW_TEXT_X, row.y + 54.0f, text_w, row.height - 58.0f};
    NewsDrawRich(GuiFont(FNT_MENU), subtitle, subtitle_box, 15.0f, NEWS_TEXT_DIM);
    if (timed) {
        char timer[64];
        NewsTimerText(timer, sizeof(timer), message);
        Rectangle timer_box = {row.x + row.width - NEWS_ROW_TIMER_W, row.y, NEWS_ROW_TIMER_W, row.height};
        UiDrawTextCentered(GuiFont(FNT_MENU), timer, timer_box, 18.0f, NEWS_TEXT);
    }
}

static void NewsUpdateListScroll(News *news, Rectangle viewport, float max_scroll) {
    Vector2 mouse = UiMouse();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        news->drag_start = mouse;
        news->drag_moved = false;
        news->dragging = CheckCollisionPointRec(mouse, viewport);
        news->drag_scroll = news->list_scroll;
    }
    if (news->dragging && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        float delta = mouse.y - news->drag_start.y;
        if (fabsf(delta) > NEWS_TAP_SLOP) news->drag_moved = true;
        if (news->drag_moved) news->list_scroll = news->drag_scroll - delta;
    }
    if (CheckCollisionPointRec(mouse, viewport)) news->list_scroll -= GetMouseWheelMove() * NEWS_WHEEL_STEP;
    news->list_scroll = Clamp(news->list_scroll, 0.0f, max_scroll);
}

static float NewsAwardOpacity(float time) {
    float fading = time - (NEWS_AWARD_SECONDS - NEWS_AWARD_FADE_SECONDS);
    return 1.0f - Clamp(fading / NEWS_AWARD_FADE_SECONDS, 0.0f, 1.0f);
}

static void NewsDrawAward(const News *news, Texture2D icon, Rectangle row) {
    float progress = Clamp(news->award_time / NEWS_AWARD_SECONDS, 0.0f, 1.0f);
    float rise = Lerp(NEWS_AWARD_START_Y, NEWS_AWARD_END_Y, progress * progress) * NEWS_ROW_H;
    Rectangle image = {
        row.x + row.width - NEWS_ROW_ICON_SIZE, row.y + 12.0f + rise, NEWS_ROW_ICON_SIZE, NEWS_ROW_ICON_SIZE
    };
    NewsDrawImageFit(icon, image, Fade(WHITE, NewsAwardOpacity(news->award_time)));
}

static bool NewsDrawClaimRow(News *news, int index, Rectangle row, bool enabled) {
    const NewsClaim *claim = &news->claims[index];
    bool claimed = news->claimed_since_opened[index];
    UiDrawTexture(GuiTex(GUI_NEWS_ROW_LINE), (Rectangle){row.x, row.y, row.width, NEWS_ROW_LINE_H}, WHITE);
    Texture2D reward = PvpRewardTexture(&claim->reward);
    Rectangle icon = {row.x, row.y + 12.0f, NEWS_ROW_ICON_SIZE, NEWS_ROW_ICON_SIZE};
    NewsDrawImageFit(reward, icon, WHITE);
    Rectangle button = {
        row.x + row.width - NEWS_CLAIM_BUTTON_RIGHT_GAP - NEWS_CLAIM_BUTTON_W,
        icon.y + (icon.height - NEWS_CLAIM_BUTTON_H) * 0.5f,
        NEWS_CLAIM_BUTTON_W,
        NEWS_CLAIM_BUTTON_H
    };
    float text_x = row.x + NEWS_ROW_TEXT_X;
    float text_w = button.x - NEWS_CLAIM_TEXT_GAP - text_x;
    Rectangle title_box = {text_x, row.y + 12.0f, text_w, 40.0f};
    NewsDrawRich(GuiFont(FNT_MENU), LocGet(claim->title), title_box, 18.0f, NEWS_TITLE_COLOR);
    Rectangle subtitle_box = {text_x, row.y + 54.0f, text_w, row.height - 58.0f};
    NewsDrawRich(GuiFont(FNT_MENU), LocGet(claim->subtitle), subtitle_box, 15.0f, NEWS_TEXT_DIM);
    bool passive = claimed || NewsClaimWaiting(news);
    news->claim_button.label = LocGet(claimed ? "BUTTON_CLAIMED_LOC_KEY" : "ALLY_CODE_INCENTIVE_CLAIM_BUTTON");
    bool clicked =
        ButtonDrawTinted(&news->claim_button, button, enabled && !passive, passive ? NEWS_CLAIMED_TINT : WHITE);
    if (clicked) news->claim_button_center = (Vector2){button.x + button.width * 0.5f, button.y + button.height * 0.5f};
    if (news->awarded_claim == index) NewsDrawAward(news, reward, row);
    return clicked && !news->drag_moved;
}

static int NewsDrawList(News *news, Quests *quests, const Nexus *nexus, bool enabled) {
    Rectangle viewport = NewsDesignRect(NEWS_CONTENT_X, NEWS_LIST_Y, NEWS_CONTENT_W, NEWS_LIST_H);
    int rows = news->claim_row_count + news->message_count - news->featured_count;
    float max_scroll = fmaxf(rows * NEWS_ROW_H - viewport.height, 0.0f);
    if (enabled) NewsUpdateListScroll(news, viewport, max_scroll);
    Vector2 clip_min = NewsZoomPoint(news, (Vector2){viewport.x, viewport.y});
    Vector2 clip_max = NewsZoomPoint(news, (Vector2){viewport.x + viewport.width, viewport.y + viewport.height});
    float scale = UiScale();
    BeginScissorMode(
        (int)(clip_min.x * scale),
        (int)(clip_min.y * scale),
        (int)((clip_max.x - clip_min.x) * scale),
        (int)((clip_max.y - clip_min.y) * scale)
    );
    NewsMessage *tapped = NULL;
    int claimed = NEWS_NO_CLAIM;
    bool pointer_in_list = CheckCollisionPointRec(UiMouse(), viewport);
    for (int i = 0; i < rows; i++) {
        Rectangle row = {viewport.x, viewport.y + i * NEWS_ROW_H - news->list_scroll, viewport.width, NEWS_ROW_H};
        if (row.y + row.height < viewport.y || row.y > viewport.y + viewport.height) continue;
        if (i < news->claim_row_count) {
            if (NewsDrawClaimRow(news, news->claim_rows[i], row, enabled && pointer_in_list))
                claimed = news->claim_rows[i];
            continue;
        }
        NewsMessage *message = &news->messages[news->featured_count + i - news->claim_row_count];
        NewsDrawRow(news, quests, nexus, message, row);
        Rectangle tappable = GetCollisionRec(row, viewport);
        if (enabled && NewsCellTapped(news, tappable)) tapped = message;
    }
    EndScissorMode();
    if (tapped) NewsOpenMessage(news, tapped, true);
    return claimed;
}

static void NewsDrawNotice(News *news) {
    const char *title =
        LocGet(news->notice == NEWS_NOTICE_ROSTER_FULL ? "MESSAGE_TOO_MANY_HEADER" : "FAILED_TO_CLAIM_TITLE");
    const char *message = LocGet(
        news->notice == NEWS_NOTICE_ROSTER_FULL       ? "MESSAGE_TOO_MANY_BODY_NEW_CONSUME"
        : news->notice == NEWS_NOTICE_ALREADY_CLAIMED ? "FAILED_TO_CLAIM_BODY"
                                                      : "HODA_GUILD_PROFILE_CHANGED_MESSAGE"
    );
    if (MessagePopupDrawAlert(
            GuiTex(GUI_STORE_OVERLAY), GuiFont(FNT_COOL), GuiFont(FNT_MENU), title, message, &news->notice_ok
        ))
        news->notice = NEWS_NOTICE_NONE;
}

static NewsAction NewsDrawFeed(News *news, Quests *quests, const Nexus *nexus, const Player *player) {
    bool enabled = news->zoom == NEWS_ZOOM_NONE && news->notice == NEWS_NOTICE_NONE;
    int claimed = NEWS_NO_CLAIM;
    NewsZoomBegin(news);
    NewsDrawFrame(LocGet("NEWSFEED_TITLE"));
    NewsDrawFeatured(news, quests, nexus, enabled);
    if (news->view == NEWS_VIEW_FEED) claimed = NewsDrawList(news, quests, nexus, enabled);
    NewsZoomEnd();
    if (news->notice != NEWS_NOTICE_NONE) NewsDrawNotice(news);
    if (claimed != NEWS_NO_CLAIM) return NewsBeginClaim(news, player, claimed) ? NEWS_CLAIM : NEWS_NONE;
    if (enabled && news->view == NEWS_VIEW_FEED && NewsScrimClicked(news)) {
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        NewsCloseCurrent(news);
    }
    return NEWS_NONE;
}

static NewsAction NewsDrawMessage(News *news, Quests *quests, const Nexus *nexus) {
    const NewsMessage *message = &news->opened;
    const NewsText *text = NewsMessageText(news, message);
    bool announcement = NewsIsAnnouncement(message);
    NewsDrawFrame(NULL);
    char title[256];
    NewsTitleWithState(title, sizeof(title), news, nexus, message);
    Rectangle title_box =
        NewsDesignRect(NEWS_POPUP_TITLE_X, NEWS_POPUP_TITLE_Y, NEWS_POPUP_TITLE_W, NEWS_POPUP_TITLE_H);
    float title_size = CampaignFitWrappedSize(GuiFont(FNT_MENU), title, title_box, 30.0f, NEWS_TEXT_MIN_SIZE);
    HeroesDrawRich(GuiFont(FNT_MENU), title, title_box, title_size, NEWS_TITLE_COLOR);
    if (message->timing == NEWS_TIMING_ACTIVE) {
        const char *subtitle = LocGet(text->subtitle[0] ? text->subtitle : text->summary);
        Rectangle subtitle_box =
            NewsDesignRect(NEWS_POPUP_TITLE_X, NEWS_POPUP_SUBTITLE_Y, NEWS_POPUP_TITLE_W, NEWS_POPUP_SUBTITLE_H);
        NewsDrawRich(GuiFont(FNT_MENU), subtitle, subtitle_box, 20.0f, NEWS_TEXT);
    }
    Rectangle image =
        NewsDesignRect(NEWS_POPUP_IMAGE_X, NEWS_POPUP_IMAGE_Y, NEWS_POPUP_IMAGE_SIZE, NEWS_POPUP_IMAGE_SIZE);
    NewsDrawImageFit(NewsMessageImage(news, quests, message), image, WHITE);
    Rectangle body =
        NewsDesignRect(NEWS_POPUP_MESSAGE_X, NEWS_POPUP_MESSAGE_Y, NEWS_POPUP_MESSAGE_W, NEWS_POPUP_MESSAGE_H);
    const BattleGameChanger *changer = announcement ? NULL : NexusEventGameChanger(nexus, message->event);
    if (changer) {
        body.height -= NEWS_POPUP_CHANGER_H;
        Rectangle rule = {body.x, body.y + body.height, body.width, NEWS_POPUP_CHANGER_H};
        NewsDrawRich(GuiFont(FNT_MENU), NexusGameChangerText(changer), rule, 17.0f, NEWS_CHANGER_COLOR);
    }
    NewsDrawRich(GuiFont(FNT_MENU), LocGet(text->message), body, 19.0f, NEWS_TEXT);

    NewsAction action = NEWS_NONE;
    if (!announcement && message->timing == NEWS_TIMING_ACTIVE) {
        news->link.label = LocGet("INTERSTITIAL_BUTTON_GO");
        Rectangle link = NewsDesignRect(NEWS_POPUP_LINK_X, NEWS_POPUP_LINK_Y, NEWS_POPUP_LINK_W, NEWS_POPUP_LINK_H);
        if (ButtonDrawEx(&news->link, link, true)) {
            news->target_event = message->event;
            news->view = NEWS_VIEW_CLOSED;
            action = NEWS_OPEN_EVENT;
        }
    }
    if (action == NEWS_NONE && NewsScrimClicked(news)) {
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        NewsCloseCurrent(news);
    }
    return action;
}

NewsAction NewsDrawOverlay(News *news, Quests *quests, const Nexus *nexus, const Player *player) {
    if (!NewsIsOpen(news) || NewsZoomAdvance(news, GetFrameTime())) return NEWS_NONE;
    QuestsEnsureHubImages(quests, nexus);
    long long now = ServerNow();
    NewsCollect(news, nexus, player, now);
    NewsDrawScrim();
    news->award_time += GetFrameTime();
    if (news->award_time >= NEWS_AWARD_SECONDS) news->awarded_claim = NEWS_NO_CLAIM;
    if (news->view == NEWS_VIEW_FEED) return NewsDrawFeed(news, quests, nexus, player);
    return NewsDrawMessage(news, quests, nexus);
}

static void NewsDrawPvpTicker(News *news, bool interactive) {
    long long now = ServerNow();
    Rectangle frame = {(UiWidth() - NEWS_TICKER_W) * 0.5f, NEWS_TICKER_Y, NEWS_TICKER_W, NEWS_TICKER_H};
    UiDrawTexture(GuiTex(GUI_NEWS_TICKER), frame, WHITE);
    Rectangle image = {
        frame.x + NEWS_TICKER_IMAGE_X, frame.y + NEWS_TICKER_IMAGE_Y, NEWS_TICKER_IMAGE_SIZE, NEWS_TICKER_IMAGE_SIZE
    };
    NewsDrawImageFit(GuiTex(GUI_PVP_BANNER), image, WHITE);
    Rectangle title = {
        frame.x + NEWS_TICKER_TEXT_X, frame.y + NEWS_TICKER_TITLE_Y, NEWS_TICKER_TEXT_W, NEWS_TICKER_TITLE_H
    };
    QuestsDrawFit(GuiFont(FNT_COOL), LocGet("INTERSTITIAL_TICKER_TODAYS_EVENT"), title, 24.0f, NEWS_TEXT);
    char time_text[48], timer[160];
    QuestsShortTime(time_text, sizeof(time_text), PvpEventRemaining(now));
    snprintf(timer, sizeof(timer), "%s (%s)", LocGet(PvpEventForCycle(PvpEventCycle(now))->title_key), time_text);
    Rectangle timer_box = {title.x, frame.y + NEWS_TICKER_TIMER_Y, title.width, NEWS_TICKER_TIMER_H};
    NewsDrawTickerLine(GuiFont(FNT_MENU), timer, timer_box, 16.0f, NEWS_TITLE_COLOR);
    if (interactive && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(UiMouse(), frame)) {
        GuiSoundPlay(SND_UI_BIG_BUTTON);
        news->pvp_event_requested = true;
    }
}

bool NewsTakePvpEventRequest(News *news) {
    bool requested = news->pvp_event_requested;
    news->pvp_event_requested = false;
    return requested;
}

void NewsDrawHome(News *news, const Nexus *nexus, Player *player, bool interactive) {
    NewsCollect(news, nexus, player, ServerNow());
    Rectangle button = {NEWS_BUTTON_X, NEWS_BUTTON_Y, NEWS_BUTTON_SIZE, NEWS_BUTTON_SIZE};
    if (ButtonDrawEx(&news->feed_button, button, interactive)) NewsOpen(news, player);
    ButtonDrawBadge(button, news->unseen_count);
    NewsDrawPvpTicker(news, interactive);
}
