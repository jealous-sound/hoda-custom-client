#define PVP_HUB_BUTTON_WIDTH 250.0f
#define PVP_HUB_BUTTON_HEIGHT 56.0f
#define PVP_HUB_ICON_OF_INNER_HEIGHT 0.225f
#define PVP_HUB_DEFENSE_BADGE_SIZE 44.0f
#define PVP_HUB_DEFENSE_OFFSET_OF_COLUMN 0.7f
#define PVP_HUB_DEFENSE_CUP_OF_BADGE 0.8f
#define PVP_HUB_DEFENSE_NUMBER_OF_BADGE 0.55f
#define PVP_HUB_TITLE_SIZE 28.0f
#define PVP_HUB_BODY_SIZE 19.0f
#define PVP_HUB_EVENT_TITLE_SIZE 24.0f
#define PVP_HUB_RULE_SIZE 18.0f
#define PVP_HUB_RULE_MIN_SIZE 13.0f
#define PVP_HUB_RULE_LINES 8
#define PVP_HUB_RULE_CAPACITY 512
#define PVP_HUB_COLUMN_PADDING 18.0f
#define PVP_HUB_DIVIDER_WIDTH 2.0f
#define PVP_HUB_RECOMMENDED_MAX_LEVEL 14
#define PVP_HUB_REWARD_COLUMNS 2
#define PVP_HUB_REWARD_ROWS 3
#define PVP_HUB_REWARD_SIZE 22.0f
#define PVP_HUB_REWARD_ICON_SIZE 30.0f
#define PVP_HUB_REWARD_ICON_GAP 1.0f
#define PVP_HUB_REWARD_DIVIDER_GAP 7.0f
#define PVP_HUB_REWARD_DIVIDER_INSET_OF_ROW 0.12f
#define PVP_HUB_HEADING_CAPACITY 160
#define PVP_HUB_CLAIM_GEM_SIZE 56.0f
#define PVP_HUB_CLAIM_AMOUNT_SIZE 40.0f

void PvpEventViewRuleText(char *out, size_t size, const PvpEvent *event);

static const Rectangle PVP_HUB_INNER_OF_PANEL = {64.0f, 79.0f, 812.0f, 476.0f};

typedef struct {
    float title;
    float defense_label;
    float icon;
    float description;
    float heading;
    float timer;
    float rewards_top;
    float detail_top;
    float detail_bottom;
    float button;
} PvpHubRows;

static const PvpHubRows PVP_HUB_ROWS = {
    .title = 0.075f,
    .defense_label = 0.15f,
    .icon = 0.24f,
    .description = 0.41f,
    .heading = 0.512f,
    .timer = 0.572f,
    .rewards_top = 0.56f,
    .detail_top = 0.61f,
    .detail_bottom = 0.82f,
    .button = 0.9f,
};

typedef enum { PVP_HUB_NONE = 0, PVP_HUB_CLOSE, PVP_HUB_LADDER, PVP_HUB_EVENT } PvpHubAction;

static const Color PVP_HUB_TEXT = {235, 232, 220, 255};
static const Color PVP_HUB_TEXT_DIM = {182, 178, 168, 255};
static const Color PVP_HUB_ORANGE = {255, 165, 0, 255};
static const Color PVP_HUB_RECOMMENDED = {120, 220, 120, 255};
static const Color PVP_HUB_DIVIDER = {120, 96, 52, 150};
static const Color PVP_HUB_DEFENSE_CUP = {0, 0, 0, 255};
static const Color PVP_HUB_REWARD_DIVIDER = {178, 138, 66, 230};

typedef struct {
    Font font;
    Font body;
    Button close;
    Button ladder;
    Button event;
    Button claim;
    bool scrim_armed;
} PvpHub;

void PvpHubInitialize(PvpHub *hub) {
    memset(hub, 0, sizeof(*hub));
    hub->font = GuiFont(FNT_COOL);
    hub->body = GuiFont(FNT_MENU);
    hub->close = ButtonLoad(GUI_BTN_CLOSE, GUI_BTN_CLOSE);
    ButtonSetClickSound(&hub->close, SND_UI_POPUP_CLOSE);
    const char *go = LocGet("PVP_HUB_GO_BUTTON_STRING");
    hub->ladder = ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, go, hub->font, (Vector2){0.5f, 0.5f}, 0.46f);
    hub->event = ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, go, hub->font, (Vector2){0.5f, 0.5f}, 0.46f);
    const char *claim = LocGet("LEADERBOARD_MISSIONS_CLAIM");
    hub->claim = ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, claim, hub->font, (Vector2){0.5f, 0.5f}, 0.46f);
    ButtonSetClickSound(&hub->claim, SND_MISSION_COLLECT);
}

void PvpHubOpen(PvpHub *hub, Player *p, long long now) {
    PvpEventSync(&p->pvp, now);
    PvpLadderRefresh(&pvp_ladder);
    hub->scrim_armed = false;
}

static Rectangle PvpHubRow(Rectangle column, float row, float height) {
    return (Rectangle){column.x, column.y + column.height * row - height * 0.5f, column.width, height};
}

static Rectangle PvpHubPadded(Rectangle area) {
    return (Rectangle){
        area.x + PVP_HUB_COLUMN_PADDING, area.y, area.width - PVP_HUB_COLUMN_PADDING * 2.0f, area.height
    };
}

static void PvpHubDrawDefenseBadge(const PvpHub *hub, Rectangle badge, int squad) {
    bool trophy_squad = squad == PVP_LADDER_DEFENSE_SQUAD;
    UiDrawTexture(GuiTex(trophy_squad ? GUI_TAB_SQUAD : GUI_TAB_DEFENSE), badge, WHITE);
    if (trophy_squad) {
        float cup = badge.width * PVP_HUB_DEFENSE_CUP_OF_BADGE;
        Rectangle cup_rect = {badge.x + (badge.width - cup) * 0.5f, badge.y + (badge.height - cup) * 0.5f, cup, cup};
        UiDrawTexture(GuiTex(GUI_TAB_TROPHY), cup_rect, PVP_HUB_DEFENSE_CUP);
    }
    float number = badge.width * PVP_HUB_DEFENSE_NUMBER_OF_BADGE;
    UiDrawTextCentered(hub->font, TextFormat("%d", squad + 1), badge, number, WHITE);
}

static void PvpHubDrawDefense(const PvpHub *hub, Rectangle column, float side, int squad) {
    float center = column.x + column.width * (0.5f + side * PVP_HUB_DEFENSE_OFFSET_OF_COLUMN * 0.5f);
    Rectangle label = PvpHubRow(column, PVP_HUB_ROWS.defense_label, 20.0f);
    label.x = center - column.width * 0.25f;
    label.width = column.width * 0.5f;
    QuestsDrawFit(hub->font, LocGet("HODA_PVP_HUB_DEFENSE"), label, 15.0f, PVP_HUB_TEXT);
    float size = PVP_HUB_DEFENSE_BADGE_SIZE;
    Rectangle badge = {center - size * 0.5f, column.y + column.height * PVP_HUB_ROWS.icon - size * 0.5f, size, size};
    PvpHubDrawDefenseBadge(hub, badge, squad);
}

static void
PvpHubDrawColumnHead(const PvpHub *hub, Rectangle column, const char *title, const char *description, GuiId icon_id) {
    UiDrawTextCentered(
        hub->font, title, PvpHubRow(column, PVP_HUB_ROWS.title, 36.0f), PVP_HUB_TITLE_SIZE, PVP_HUB_TEXT
    );
    float size = column.height * PVP_HUB_ICON_OF_INNER_HEIGHT;
    Rectangle icon = {
        column.x + (column.width - size) * 0.5f, column.y + column.height * PVP_HUB_ROWS.icon - size * 0.5f, size, size
    };
    UiDrawTexture(GuiTex(icon_id), icon, WHITE);
    Rectangle text = PvpHubPadded(PvpHubRow(column, PVP_HUB_ROWS.description, PVP_HUB_BODY_SIZE * 3.0f));
    MessagePopupDrawText(hub->body, description, text, PVP_HUB_BODY_SIZE, PVP_HUB_TEXT);
}

static bool PvpHubDrawGo(Button *button, Rectangle column, bool interactive) {
    Rectangle dst = {
        column.x + (column.width - PVP_HUB_BUTTON_WIDTH) * 0.5f,
        column.y + column.height * PVP_HUB_ROWS.button - PVP_HUB_BUTTON_HEIGHT * 0.5f,
        PVP_HUB_BUTTON_WIDTH,
        PVP_HUB_BUTTON_HEIGHT,
    };
    return ButtonDrawEx(button, dst, interactive);
}

static float PvpHubRuleSize(Font font, const char *text, Rectangle area) {
    static char lines[PVP_HUB_RULE_LINES][MESSAGE_POPUP_TEXT_CAP];
    float size = PVP_HUB_RULE_SIZE;
    for (; size > PVP_HUB_RULE_MIN_SIZE; size -= 1.0f) {
        int count = MessagePopupWrap(font, text, area.width, size, lines, PVP_HUB_RULE_LINES);
        if (count * size * MESSAGE_POPUP_LINE_SPACING <= area.height) break;
    }
    return size;
}

static void PvpHubDrawEventColumn(const PvpHub *hub, const Player *p, Rectangle column, long long now) {
    const PvpEvent *event = PvpEventForCycle(PvpEventCycle(now));
    Rectangle heading = PvpHubPadded(PvpHubRow(column, PVP_HUB_ROWS.heading, 30.0f));
    QuestsDrawFit(hub->font, LocGet(event->title_key), heading, PVP_HUB_EVENT_TITLE_SIZE, PVP_HUB_TEXT);
    char remaining[48];
    QuestsShortTime(remaining, sizeof(remaining), PvpEventRemaining(now));
    UiDrawTextCentered(
        hub->font,
        TextFormat("(%s)", remaining),
        PvpHubRow(column, PVP_HUB_ROWS.timer, 28.0f),
        PVP_HUB_EVENT_TITLE_SIZE,
        PVP_HUB_ORANGE
    );
    bool recommended = p->level <= PVP_HUB_RECOMMENDED_MAX_LEVEL;
    float top = column.y + column.height * PVP_HUB_ROWS.detail_top;
    float bottom = column.y + column.height * PVP_HUB_ROWS.detail_bottom;
    float recommended_height = recommended ? PVP_HUB_BODY_SIZE * MESSAGE_POPUP_LINE_SPACING : 0.0f;
    Rectangle rule_area = PvpHubPadded((Rectangle){column.x, top, column.width, bottom - top - recommended_height});
    char rule[PVP_HUB_RULE_CAPACITY];
    PvpEventViewRuleText(rule, sizeof(rule), event);
    MessagePopupDrawText(hub->body, rule, rule_area, PvpHubRuleSize(hub->body, rule, rule_area), PVP_HUB_TEXT_DIM);
    if (!recommended) return;
    Rectangle note = {column.x, bottom - recommended_height, column.width, recommended_height};
    QuestsDrawFit(hub->body, LocGet("PVP_HUB_RECOMMENDED"), PvpHubPadded(note), PVP_HUB_BODY_SIZE, PVP_HUB_RECOMMENDED);
}

static float PvpHubHeadingSize(Font font, const char *heading, float width) {
    float measured = MessagePopupRichWidth(font, heading, PVP_HUB_EVENT_TITLE_SIZE);
    return measured > width ? PVP_HUB_EVENT_TITLE_SIZE * width / measured : PVP_HUB_EVENT_TITLE_SIZE;
}

static void PvpHubDrawWeeklyHeading(const PvpHub *hub, Rectangle column, long long now) {
    char remaining[48];
    QuestsShortTime(remaining, sizeof(remaining), PvpLadderWeekEndsIn(&pvp_ladder, now));
    char heading[PVP_HUB_HEADING_CAPACITY];
    snprintf(heading, sizeof(heading), "%s <color=orange>(%s)</color>", LocGet("PVP_HUB_WEEKLY_REWARDS"), remaining);
    Rectangle row = PvpHubPadded(PvpHubRow(column, PVP_HUB_ROWS.heading, 30.0f));
    float size = PvpHubHeadingSize(hub->font, heading, row.width);
    Color colour = PVP_HUB_TEXT;
    MessagePopupDrawLine(hub->font, heading, row, row.y + (row.height - size) * 0.5f, size, PVP_HUB_TEXT, &colour);
}

static void PvpHubDrawRewardCell(const PvpHub *hub, const PvpLadderBracket *bracket, Rectangle cell, bool own) {
    Color colour = own ? PVP_HUB_ORANGE : PVP_HUB_TEXT;
    const char *ranks = TextFormat("%d - %d", bracket->first, bracket->last);
    UiDrawTextLeftMiddle(hub->font, ranks, cell, PVP_HUB_REWARD_SIZE, colour);
    float icon = PVP_HUB_REWARD_ICON_SIZE;
    Rectangle gem = {cell.x + cell.width - icon, cell.y + (cell.height - icon) * 0.5f, icon, icon};
    Rectangle amount = {cell.x, cell.y, gem.x - PVP_HUB_REWARD_ICON_GAP - cell.x, cell.height};
    UiDrawTextRight(hub->font, TextFormat("%d", bracket->gems), amount, PVP_HUB_REWARD_SIZE, colour);
    UiDrawTexture(GuiTex(GUI_STORE_CURRENCY_GEMS), gem, WHITE);
}

static Rectangle PvpHubRewardCell(Rectangle table, int bracket) {
    float half = (table.width - PVP_HUB_DIVIDER_WIDTH) * 0.5f - PVP_HUB_REWARD_DIVIDER_GAP;
    float row_height = table.height / PVP_HUB_REWARD_ROWS;
    int column = bracket / PVP_HUB_REWARD_ROWS;
    return (Rectangle){
        table.x + column * (table.width - half),
        table.y + (bracket % PVP_HUB_REWARD_ROWS) * row_height,
        half,
        row_height,
    };
}

static void PvpHubDrawRewardDivider(Rectangle table) {
    float inset = table.height / PVP_HUB_REWARD_ROWS * PVP_HUB_REWARD_DIVIDER_INSET_OF_ROW;
    Rectangle line = {
        table.x + (table.width - PVP_HUB_DIVIDER_WIDTH) * 0.5f,
        table.y + inset,
        PVP_HUB_DIVIDER_WIDTH,
        table.height - inset * 2.0f,
    };
    DrawRectangleRec(line, PVP_HUB_REWARD_DIVIDER);
}

static void PvpHubDrawLadderColumn(const PvpHub *hub, Rectangle column, long long now) {
    const PvpLadderRewards *rewards = &PvpTableEnsure()->ladder_rewards;
    if (rewards->bracket_count == 0) return;
    PvpHubDrawWeeklyHeading(hub, column, now);
    float top = column.y + column.height * PVP_HUB_ROWS.rewards_top;
    float bottom = column.y + column.height * PVP_HUB_ROWS.detail_bottom;
    Rectangle table = PvpHubPadded((Rectangle){column.x, top, column.width, bottom - top});
    PvpHubDrawRewardDivider(table);
    int own = PvpLadderBracketForRank(PvpLadderPaidRank(&pvp_ladder));
    for (int i = 0; i < rewards->bracket_count && i < PVP_HUB_REWARD_COLUMNS * PVP_HUB_REWARD_ROWS; i++)
        PvpHubDrawRewardCell(hub, &rewards->brackets[i], PvpHubRewardCell(table, i), i == own);
}

static bool PvpHubDrawWeeklyClaim(PvpHub *hub, const PvpLadderWeekReward *reward) {
    Rectangle popup = MessagePopupDrawFrame();
    Rectangle content = MessagePopupContent(popup);
    UiDrawTextCentered(
        hub->font,
        LocGet("PVP_HUB_WEEKLY_REWARDS"),
        UiRect(content, 0.5f, 0.0f, 1.0f, 0.2f),
        MESSAGE_POPUP_TITLE_SIZE,
        MESSAGE_POPUP_TEXT_COLOR
    );
    char message[MESSAGE_POPUP_TEXT_CAP];
    LocFormatInt(message, sizeof(message), "HODA_PVP_WEEKLY_REWARD_RANK", reward->rank);
    MessagePopupDrawText(
        hub->body,
        message,
        UiRect(content, 0.5f, 0.3f, 1.0f, 0.26f),
        MESSAGE_POPUP_MESSAGE_SIZE,
        MESSAGE_POPUP_TEXT_COLOR
    );
    const char *gems = TextFormat("+%d", reward->gems);
    float gems_width = MeasureTextEx(hub->font, gems, PVP_HUB_CLAIM_AMOUNT_SIZE, 1.0f).x;
    float gap = PVP_HUB_CLAIM_GEM_SIZE * 0.2f;
    Rectangle prize = UiRect(content, 0.5f, 0.6f, gems_width + gap + PVP_HUB_CLAIM_GEM_SIZE, PVP_HUB_CLAIM_GEM_SIZE);
    UiDrawTexture(
        GuiTex(GUI_MISSION_GEM), (Rectangle){prize.x, prize.y, PVP_HUB_CLAIM_GEM_SIZE, PVP_HUB_CLAIM_GEM_SIZE}, WHITE
    );
    UiDrawTextRight(hub->font, gems, prize, PVP_HUB_CLAIM_AMOUNT_SIZE, PVP_HUB_ORANGE);
    bool pressed = ButtonDrawEx(&hub->claim, MessagePopupOkButton(popup), !UiInputBlocked());
    return pressed || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
}

PvpHubAction PvpHubDraw(PvpHub *hub, Player *p) {
    Rectangle root = UiRoot();
    DrawRectangle(0, 0, root.width, root.height, (Color){0, 0, 0, 170});
    Rectangle panel = UiRect(root, 0.5f, 0.6f, 940.0f, 597.0f);
    UiDrawTexture(GuiTex(GUI_QUESTS_BG), panel, WHITE);
    UiDrawTextCentered(
        hub->font, LocGet("PVP_HUB_TITLE"), (Rectangle){0.0f, panel.y + 38.0f, UiWidth(), 0.0f}, 42.0f, PVP_HUB_TEXT
    );

    long long now = ServerNow();
    bool claiming = PvpLadderRewardWaiting(&pvp_ladder, now);
    bool interactive = !UiInputBlocked() && !claiming;
    Rectangle inner = {
        panel.x + PVP_HUB_INNER_OF_PANEL.x,
        panel.y + PVP_HUB_INNER_OF_PANEL.y,
        PVP_HUB_INNER_OF_PANEL.width,
        PVP_HUB_INNER_OF_PANEL.height
    };
    Rectangle left = {inner.x, inner.y, inner.width * 0.5f, inner.height};
    Rectangle right = {inner.x + inner.width * 0.5f, inner.y, inner.width * 0.5f, inner.height};
    Rectangle divider = {
        inner.x + (inner.width - PVP_HUB_DIVIDER_WIDTH) * 0.5f,
        inner.y + inner.height * 0.04f,
        PVP_HUB_DIVIDER_WIDTH,
        inner.height * 0.92f
    };
    DrawRectangleRec(divider, PVP_HUB_DIVIDER);

    PvpHubAction action = PVP_HUB_NONE;
    PvpHubDrawColumnHead(
        hub, left, LocGet("PVP_HUB_EVENT_SIDE_TITLE"), LocGet("PVP_HUB_EVENT_SIDE_DESCRIPTION"), GUI_EVENT_BANNER
    );
    PvpHubDrawDefense(hub, left, -1.0f, PVP_EVENT_DEFENSE_SQUAD);
    PvpHubDrawEventColumn(hub, p, left, now);
    if (PvpHubDrawGo(&hub->event, left, interactive)) action = PVP_HUB_EVENT;

    PvpHubDrawColumnHead(
        hub,
        right,
        LocGet("PVP_HUB_PROVING_GROUND_SIDE_TITLE"),
        LocGet("PVP_HUB_PROVING_GROUND_SIDE_DESCRIPTION"),
        GUI_TAB_TROPHY
    );
    PvpHubDrawDefense(hub, right, 1.0f, PvpLadderDefenseSquad(p));
    PvpHubDrawLadderColumn(hub, right, now);
    if (PvpHubDrawGo(&hub->ladder, right, interactive)) action = PVP_HUB_LADDER;

    float close_size = 61.0f;
    Rectangle close = {
        panel.x + panel.width - close_size * 1.25f, panel.y + panel.height * 0.07f, close_size, close_size
    };
    if (ButtonDrawEx(&hub->close, close, interactive)) action = PVP_HUB_CLOSE;

    Vector2 mouse = UiMouse();
    Rectangle top_ui = {0.0f, 0.0f, UiWidth(), 96.0f};
    bool scrim_hover = !CheckCollisionPointRec(mouse, panel) && !CheckCollisionPointRec(mouse, close) &&
                       !CheckCollisionPointRec(mouse, top_ui);
    if (!interactive) {
        hub->scrim_armed = false;
    } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        hub->scrim_armed = scrim_hover;
    } else if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        if (hub->scrim_armed && scrim_hover && action == PVP_HUB_NONE) {
            GuiSoundPlay(SND_UI_POPUP_CLOSE);
            action = PVP_HUB_CLOSE;
        }
        hub->scrim_armed = false;
    }
    if (claiming && PvpHubDrawWeeklyClaim(hub, &pvp_ladder.weekly.reward)) PvpLadderClaimWeek(p, &pvp_ladder);
    return action;
}
