#define GOALS_WHEEL_STEP 70.0f
#define GOALS_DRAG_THRESHOLD 13.0f
#define GOALS_RANK_ROW_HEIGHT 58.0f
#define GOALS_BATTLE_ROW_HEIGHT 82.0f
#define GOALS_ROW_GAP 6.0f
#define GOALS_LIST_TOP_INSET 8.0f
#define GOALS_HEADER_HEIGHT 34.0f
#define GOALS_PLAYER_ROW_HEIGHT 61.0f
#define GOALS_TROPHY_ICON_SIZE 40.0f
#define GOALS_BUTTON_WIDTH 124.0f
#define GOALS_BUTTON_HEIGHT 48.0f
#define GOALS_RANK_COLUMN_WIDTH 96.0f
#define GOALS_NAME_INSET 20.0f
#define GOALS_RANK_NAME_SIZE 24.0f
#define GOALS_TROPHY_COLUMN_WIDTH 150.0f
#define GOALS_TEXT_SIZE 256
#define GOALS_MINUTE 60LL
#define GOALS_HOUR 3600LL
#define GOALS_BAR_INNER_WIDTH 0.79f
#define GOALS_BAR_INNER_HEIGHT 0.4f
#define GOALS_EMBLEM_SIZE 58.0f
#define GOALS_EMBLEM_INSET 12.0f
#define GOALS_PRIZE_ICON_SIZE 40.0f
#define GOALS_REWARD_ICON_SIZE 34.0f
#define GOALS_REWARD_AMOUNT_SIZE 24.0f
#define GOALS_REWARD_ICON_GAP 4.0f
#define GOALS_REWARD_CELL_GAP 14.0f
#define GOALS_TITLE_SIZE 22.0f
#define GOALS_STANDING_SIZE 18.0f

typedef enum {
    GOALS_TAB_TROPHIES,
    GOALS_TAB_DAILY,
    GOALS_TAB_MISSIONS,
    GOALS_TAB_EVENTS,
    GOALS_TAB_BATTLES,
    GOALS_TAB_COUNT
} GoalsTab;

typedef enum {
    GOALS_NONE = 0,
    GOALS_FIGHT_BOT,
    GOALS_FIGHT_RIVAL,
    GOALS_REVENGE,
    GOALS_REVENGE_PLAYER,
    GOALS_CLAIM_EVENT,
    GOALS_CLAIM_GUILD_EVENT,
    GOALS_CLAIM_GUILD_BOSS,
    GOALS_CLAIM_LADDER_WEEK
} GoalsAction;

typedef struct {
    bool shown;
    long long cycle;
    int rank;
    bool claimed;
    bool pending;
} GoalsGuildAward;

typedef struct {
    bool shown;
    int boss;
    int rewards;
    PvpReward reward;
    bool pending;
} GoalsBossChests;

static const Color GOALS_TEXT = {235, 232, 220, 255};
static const Color GOALS_TEXT_DIM = {182, 178, 168, 255};
static const Color GOALS_PLAYER_TEXT = {36, 22, 8, 255};
static const Color GOALS_ROW_TINT = {0, 0, 0, 120};
static const Color GOALS_GAIN = {132, 214, 112, 255};
static const Color GOALS_LOSS = {226, 104, 92, 255};
static const Color GOALS_COOLDOWN_TINT = {128, 128, 128, 255};

typedef struct {
    float offset;
    bool dragging;
    bool drag_scrolled;
    float drag_start_y;
    float start;
} GoalsScroll;

typedef struct {
    Font font;
    Font body;
    Button tabs[GOALS_TAB_COUNT];
    Button fight;
    Button claim;
    PvpRankEntry ranks[PVP_LEADERBOARD_CAPACITY];
    int rank_count;
    int player_rank;
    int ladder_revision;
    int selected;
} GoalsTabs;

void GoalsTabsInitialize(GoalsTabs *t) {
    memset(t, 0, sizeof(*t));
    t->font = GuiFont(FNT_COOL);
    t->body = GuiFont(FNT_MENU);
    Vector2 centre = {0.5f, 0.5f};
    t->tabs[GOALS_TAB_TROPHIES] = ButtonLoad(GUI_GOALS_TAB_FEATURED, GUI_GOALS_TAB_FEATURED_ON);
    t->tabs[GOALS_TAB_DAILY] =
        ButtonLoadText(GUI_GOALS_TAB, GUI_GOALS_TAB_ON, LocGet("HODA_QUESTS_TAB"), t->font, centre, 0.36f);
    t->tabs[GOALS_TAB_MISSIONS] =
        ButtonLoadText(GUI_GOALS_TAB, GUI_GOALS_TAB_ON, LocGet("LEADERBOARD_MISSIONS_BUTTON"), t->font, centre, 0.36f);
    t->tabs[GOALS_TAB_EVENTS] =
        ButtonLoadText(GUI_GOALS_TAB, GUI_GOALS_TAB_ON, LocGet("LEADERBOARD_MYEVENTS_BUTTON"), t->font, centre, 0.36f);
    t->tabs[GOALS_TAB_BATTLES] =
        ButtonLoadText(GUI_GOALS_TAB, GUI_GOALS_TAB_ON, LocGet("LEADERBOARD_MYBATTLES_BUTTON"), t->font, centre, 0.36f);
    for (int tab = 0; tab < GOALS_TAB_COUNT; tab++) ButtonSetClickSound(&t->tabs[tab], SND_UI_TAB);
    t->fight = ButtonLoad(GUI_PVP_BUTTON_SHORT, GUI_PVP_BUTTON_SHORT_ON);
    t->claim = ButtonLoadText(
        GUI_MISSION_CLAIM, GUI_MISSION_CLAIM_ON, LocGet("LEADERBOARD_MISSIONS_CLAIM"), t->font, centre, 0.5f
    );
    ButtonSetClickSound(&t->claim, SND_MISSION_COLLECT);
}

void GoalsRefreshLeaderboard(GoalsTabs *t, const Player *p, long long now) {
    t->rank_count = PvpLadderBuild(&pvp_ladder, t->ranks, p->pvp.trophies, PvpDay(now));
    t->player_rank = PvpLeaderboardRank(t->ranks, t->rank_count);
    t->ladder_revision = pvp_ladder.revision;
}

Color GoalsCooldownTint(const PlayerPvp *pvp, const char *id) {
    return PvpAttackCooldownLeft(pvp, id, ServerNow()) > 0 ? GOALS_COOLDOWN_TINT : WHITE;
}

void GoalsScrollReset(GoalsScroll *scroll) {
    *scroll = (GoalsScroll){0};
}

void GoalsScrollUpdate(GoalsScroll *scroll, Rectangle list, float content_height) {
    Vector2 mouse = UiMouse();
    if (!UiInputBlocked()) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, list)) {
            scroll->dragging = true;
            scroll->drag_start_y = mouse.y;
            scroll->start = scroll->offset;
        }
        if (scroll->dragging) {
            float delta = mouse.y - scroll->drag_start_y;
            if (fabsf(delta) > GOALS_DRAG_THRESHOLD) scroll->drag_scrolled = true;
            if (scroll->drag_scrolled) scroll->offset = scroll->start - delta;
            if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) scroll->dragging = false;
        } else if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            scroll->drag_scrolled = false;
        }
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f && CheckCollisionPointRec(mouse, list)) scroll->offset -= wheel * GOALS_WHEEL_STEP;
    }
    float limit = content_height > list.height ? content_height - list.height : 0.0f;
    scroll->offset = Clamp(scroll->offset, 0.0f, limit);
}

static void GoalsBeginClip(Rectangle list) {
    float scale = UiScale();
    BeginScissorMode(
        (int)(list.x * scale), (int)(list.y * scale), (int)(list.width * scale), (int)(list.height * scale)
    );
}

void GoalsDrawEmpty(const GoalsTabs *t, const char *text, Rectangle area) {
    UiDrawTextCentered(t->body, text, area, 24.0f, GOALS_TEXT_DIM);
}

GoalsTab GoalsDrawTabBar(GoalsTabs *t, GoalsTab selected, Rectangle bar, bool interactive) {
    static const float widths[GOALS_TAB_COUNT] = {81.25f, 174.5f, 174.5f, 174.5f, 174.5f};
    static const float gaps[GOALS_TAB_COUNT] = {12.75f, 8.875f, 8.875f, 8.875f, 0.0f};
    float x = bar.x;
    GoalsTab pressed = selected;
    for (int tab = 0; tab < GOALS_TAB_COUNT; tab++) {
        Rectangle slot = {x, bar.y, widths[tab], bar.height};
        if (tab == (int)selected)
            ButtonDrawSelected(&t->tabs[tab], slot);
        else if (ButtonDrawEx(&t->tabs[tab], slot, interactive))
            pressed = (GoalsTab)tab;
        if (tab == GOALS_TAB_TROPHIES) {
            float inset = (slot.width - bar.height) * 0.5f;
            UiDrawTexture(GuiTex(GUI_TAB_TROPHY), (Rectangle){slot.x + inset, slot.y, bar.height, bar.height}, WHITE);
        }
        x += widths[tab] + gaps[tab];
        if (tab + 1 < GOALS_TAB_COUNT)
            UiDrawTexture(
                GuiTex(GUI_GOALS_TAB_SPACER),
                (Rectangle){x - gaps[tab], bar.y + 6.0f, 11.925f, bar.height - 12.0f},
                WHITE
            );
    }
    return pressed;
}

static void GoalsDrawRankCells(
    const GoalsTabs *t,
    Rectangle row,
    int rank,
    NameBadges badges,
    const char *name,
    int trophies,
    float right_inset,
    Color color
) {
    UiDrawTextCentered(
        t->font, TextFormat("%d", rank), (Rectangle){row.x, row.y, GOALS_RANK_COLUMN_WIDTH, row.height}, 26.0f, color
    );
    Rectangle trophy = {
        row.x + row.width - right_inset - GOALS_TROPHY_ICON_SIZE,
        row.y + (row.height - GOALS_TROPHY_ICON_SIZE) * 0.5f,
        GOALS_TROPHY_ICON_SIZE,
        GOALS_TROPHY_ICON_SIZE,
    };
    UiDrawTexture(GuiTex(GUI_TAB_TROPHY), trophy, WHITE);
    float name_x = row.x + GOALS_RANK_COLUMN_WIDTH + GOALS_NAME_INSET;
    Rectangle trophies_cell = {
        trophy.x - GOALS_TROPHY_COLUMN_WIDTH - 8.0f, row.y, GOALS_TROPHY_COLUMN_WIDTH, row.height
    };
    Rectangle name_cell = {name_x, row.y, trophies_cell.x - name_x, row.height};
    NameBadgesDraw(badges, t->body, name, name_cell, GOALS_RANK_NAME_SIZE, color);
    UiDrawTextRight(t->font, TextFormat("%d", trophies), trophies_cell, 26.0f, color);
}

static void GoalsDrawRankHeader(const GoalsTabs *t, Rectangle row) {
    UiDrawTextCentered(
        t->body,
        LocGet("LEADERBOARD_RANK"),
        (Rectangle){row.x, row.y, GOALS_RANK_COLUMN_WIDTH, row.height},
        19.0f,
        GOALS_TEXT_DIM
    );
    UiDrawTextLeftMiddle(
        t->body,
        LocGet("LEADERBOARD_NAME"),
        (Rectangle){row.x + GOALS_RANK_COLUMN_WIDTH + GOALS_NAME_INSET, row.y, 240.0f, row.height},
        19.0f,
        GOALS_TEXT_DIM
    );
    UiDrawTextRight(
        t->body,
        LocGet("LEADERBOARD_TROPHIES"),
        (Rectangle){row.x, row.y, row.width - GOALS_BUTTON_WIDTH - 16.0f, row.height},
        19.0f,
        GOALS_TEXT_DIM
    );
}

GoalsAction GoalsDrawTrophies(GoalsTabs *t, GoalsScroll *scroll, const Player *p, Rectangle content, bool interactive) {
    if (t->ladder_revision != pvp_ladder.revision) GoalsRefreshLeaderboard(t, p, ServerNow());
    Rectangle header = {content.x, content.y, content.width, GOALS_HEADER_HEIGHT};
    GoalsDrawRankHeader(t, header);
    Rectangle mine = {content.x, header.y + header.height, content.width, GOALS_PLAYER_ROW_HEIGHT};
    UiDrawTexture(GuiTex(GUI_GOALS_PLAYER_ROW), mine, WHITE);
    GoalsDrawRankCells(
        t,
        mine,
        t->player_rank,
        PlayerNameBadges(p),
        LocGet("HODA_PVP_YOU"),
        p->pvp.trophies,
        GOALS_BUTTON_WIDTH + 16.0f,
        GOALS_PLAYER_TEXT
    );

    float top = mine.y + mine.height + GOALS_LIST_TOP_INSET;
    Rectangle list = {content.x, top, content.width, content.y + content.height - top};
    float stride = GOALS_RANK_ROW_HEIGHT + GOALS_ROW_GAP;
    GoalsScrollUpdate(scroll, list, t->rank_count * stride - GOALS_ROW_GAP);

    GoalsAction action = GOALS_NONE;
    bool visible = CheckCollisionPointRec(UiMouse(), list);
    GoalsBeginClip(list);
    for (int i = 0; i < t->rank_count; i++) {
        float y = list.y + i * stride - scroll->offset;
        if (y + GOALS_RANK_ROW_HEIGHT < list.y || y > list.y + list.height) continue;
        Rectangle row = {list.x, y, list.width, GOALS_RANK_ROW_HEIGHT};
        const PvpRankEntry *entry = &t->ranks[i];
        bool self = entry->bot == PVP_RANK_PLAYER;
        DrawRectangleRec(row, GOALS_ROW_TINT);
        const char *name = PvpLadderEntryName(&pvp_ladder, entry);
        NameBadges badges = PvpLadderEntryBadges(&pvp_ladder, entry, p);
        GoalsDrawRankCells(t, row, i + 1, badges, name, entry->trophies, GOALS_BUTTON_WIDTH + 16.0f, GOALS_TEXT);
        if (self) continue;
        Rectangle button = {
            row.x + row.width - GOALS_BUTTON_WIDTH - 6.0f,
            row.y + (row.height - GOALS_BUTTON_HEIGHT) * 0.5f,
            GOALS_BUTTON_WIDTH,
            GOALS_BUTTON_HEIGHT,
        };
        bool rival = entry->bot == PVP_RANK_RIVAL;
        const PvpLadderPlayer *listed = rival ? PvpLadderPlayerAt(&pvp_ladder, entry->rival) : NULL;
        Color tint = listed ? GoalsCooldownTint(&p->pvp, listed->id) : WHITE;
        if (ButtonDrawTinted(&t->fight, button, interactive && visible && !scroll->drag_scrolled, tint)) {
            t->selected = rival ? entry->rival : entry->bot;
            action = rival ? GOALS_FIGHT_RIVAL : GOALS_FIGHT_BOT;
        }
    }
    EndScissorMode();
    return action;
}

void GoalsTimeSpanText(char *out, size_t size, long long seconds) {
    const char *unit = "SECOND";
    long long number = seconds > 0 ? seconds : 0;
    if (seconds >= NEXUS_SECONDS_PER_DAY) {
        unit = "DAY";
        number = seconds / NEXUS_SECONDS_PER_DAY;
    } else if (seconds >= GOALS_HOUR) {
        unit = "HOUR";
        number = seconds / GOALS_HOUR;
    } else if (seconds >= GOALS_MINUTE) {
        unit = "MINUTE";
        number = seconds / GOALS_MINUTE;
    }
    StrReplaceToken(
        out, size, LocGet(TextFormat("%s%s", unit, number == 1 ? "" : "S")), "[number]", TextFormat("%lld", number)
    );
}

void GoalsCooldownMessage(char *out, size_t size, const char *key, long long seconds) {
    char span[GOALS_TEXT_SIZE];
    GoalsTimeSpanText(span, sizeof(span), seconds);
    LocFormat1(out, size, key, span);
}

static void GoalsAgoText(char *out, size_t size, long long seconds) {
    const char *key = "MOMENTS_AGO";
    long long number = 0;
    if (seconds >= NEXUS_SECONDS_PER_DAY) {
        number = seconds / NEXUS_SECONDS_PER_DAY;
        key = number == 1 ? "DAY_AGO" : "DAYS_AGO";
    } else if (seconds >= GOALS_HOUR) {
        number = seconds / GOALS_HOUR;
        key = number == 1 ? "HOUR_AGO" : "HOURS_AGO";
    } else if (seconds >= GOALS_MINUTE) {
        number = seconds / GOALS_MINUTE;
        key = number == 1 ? "MINUTE_AGO" : "MINUTES_AGO";
    }
    StrReplaceToken(out, size, LocGet(key), "[number]", TextFormat("%lld", number));
}

static void GoalsBattleText(char *out, size_t size, const PlayerPvpBattle *battle) {
    const char *key =
        TextFormat("BATTLE_HISTORY_%s_&_%s", battle->defense ? "DEFEND" : "ATTACK", battle->won ? "WIN" : "LOSE");
    char named[GOALS_TEXT_SIZE];
    const char *opponent = battle->opponent[0] ? battle->opponent : PvpTableEnsure()->bots[battle->bot].name;
    StrReplaceToken(named, sizeof(named), LocGet(key), "[opponent]", opponent);
    StrReplaceToken(out, size, named, "[xp]", TextFormat("%d", battle->xp));
}

static void GoalsDrawBattleRow(Font font, Font body, const PlayerPvpBattle *battle, Rectangle row, long long now) {
    DrawRectangleRec(row, GOALS_ROW_TINT);
    float reserved = GOALS_BUTTON_WIDTH + GOALS_TROPHY_COLUMN_WIDTH + 24.0f;
    Rectangle text = {row.x + 18.0f, row.y + 8.0f, row.width - reserved, 44.0f};
    char description[GOALS_TEXT_SIZE], ago[64];
    GoalsBattleText(description, sizeof(description), battle);
    GoalsAgoText(ago, sizeof(ago), now - battle->at);
    HeroesDrawRich(body, description, text, 19.0f, GOALS_TEXT);
    UiDrawTextLeftMiddle(
        body, ago, (Rectangle){text.x, row.y + row.height - 28.0f, text.width, 22.0f}, 16.0f, GOALS_TEXT_DIM
    );
    Rectangle delta = {
        row.x + row.width - reserved + 12.0f, row.y, GOALS_TROPHY_COLUMN_WIDTH - GOALS_TROPHY_ICON_SIZE, row.height
    };
    bool event = PvpBattleInEvent(battle);
    if (event && battle->defense) return;
    int amount = event ? battle->banners : battle->trophy_delta;
    UiDrawTextRight(font, TextFormat("%+d", amount), delta, 26.0f, amount >= 0 ? GOALS_GAIN : GOALS_LOSS);
    UiDrawTexture(
        GuiTex(event ? GUI_PVP_BANNER : GUI_TAB_TROPHY),
        (Rectangle){
            delta.x + delta.width + 4.0f,
            row.y + (row.height - GOALS_TROPHY_ICON_SIZE) * 0.5f,
            GOALS_TROPHY_ICON_SIZE,
            GOALS_TROPHY_ICON_SIZE,
        },
        WHITE
    );
}

GoalsAction GoalsDrawBattles(
    GoalsTabs *t, GoalsScroll *scroll, const PlayerPvp *pvp, Rectangle content, bool interactive, long long now
) {
    if (pvp->history_count == 0) {
        GoalsDrawEmpty(t, LocGet("HODA_PVP_NO_BATTLES"), content);
        return GOALS_NONE;
    }
    float stride = GOALS_BATTLE_ROW_HEIGHT + GOALS_ROW_GAP;
    GoalsScrollUpdate(scroll, content, pvp->history_count * stride - GOALS_ROW_GAP);

    GoalsAction action = GOALS_NONE;
    bool visible = CheckCollisionPointRec(UiMouse(), content);
    GoalsBeginClip(content);
    for (int i = 0; i < pvp->history_count; i++) {
        float y = content.y + i * stride - scroll->offset;
        if (y + GOALS_BATTLE_ROW_HEIGHT < content.y || y > content.y + content.height) continue;
        Rectangle row = {content.x, y, content.width, GOALS_BATTLE_ROW_HEIGHT};
        const PlayerPvpBattle *battle = &pvp->history[i];
        GoalsDrawBattleRow(t->font, t->body, battle, row, now);
        bool player = PvpRevengesAPlayer(battle);
        if (!player && !PvpCanRevenge(battle)) continue;
        Rectangle button = {
            row.x + row.width - GOALS_BUTTON_WIDTH - 6.0f,
            row.y + (row.height - GOALS_BUTTON_HEIGHT) * 0.5f,
            GOALS_BUTTON_WIDTH,
            GOALS_BUTTON_HEIGHT,
        };
        Color tint = player ? GoalsCooldownTint(pvp, battle->opponent_id) : WHITE;
        if (ButtonDrawTinted(&t->fight, button, interactive && visible && !scroll->drag_scrolled, tint)) {
            t->selected = i;
            action = player ? GOALS_REVENGE_PLAYER : GOALS_REVENGE;
        }
    }
    EndScissorMode();
    return action;
}

static void GoalsDrawLeftFit(Font font, const char *text, Rectangle line, float size, Color color) {
    float width = MeasureTextEx(font, text, size, 1.0f).x;
    if (width > line.width && width > 0.0f) size *= line.width / width;
    UiDrawTextLeftMiddle(font, text, line, size, color);
}

static void GoalsDrawResultHeadingTo(
    const GoalsTabs *t, Texture2D emblem, const char *title, const char *standing, Rectangle row, float text_right
) {
    DrawRectangleRec(row, GOALS_ROW_TINT);
    Rectangle icon = {
        row.x + GOALS_EMBLEM_INSET,
        row.y + (row.height - GOALS_EMBLEM_SIZE) * 0.5f,
        GOALS_EMBLEM_SIZE,
        GOALS_EMBLEM_SIZE
    };
    UiDrawTexture(emblem, icon, WHITE);
    float x = icon.x + icon.width + GOALS_EMBLEM_INSET;
    float width = text_right - x;
    GoalsDrawLeftFit(t->font, title, (Rectangle){x, row.y + 8.0f, width, 34.0f}, GOALS_TITLE_SIZE, GOALS_TEXT);
    GoalsDrawLeftFit(
        t->body, standing, (Rectangle){x, row.y + 44.0f, width, 26.0f}, GOALS_STANDING_SIZE, GOALS_TEXT_DIM
    );
}

static void
GoalsDrawResultHeading(const GoalsTabs *t, Texture2D emblem, const char *title, const char *standing, Rectangle row) {
    float text_x = row.x + GOALS_EMBLEM_INSET * 2.0f + GOALS_EMBLEM_SIZE;
    float text_width = row.width - GOALS_BUTTON_WIDTH - GOALS_EMBLEM_SIZE - 200.0f;
    GoalsDrawResultHeadingTo(t, emblem, title, standing, row, text_x + text_width);
}

static void GoalsDrawResultPrize(const GoalsTabs *t, Rectangle row, int amount, Texture2D icon) {
    Rectangle text = {row.x + row.width - GOALS_BUTTON_WIDTH - 180.0f, row.y, 120.0f, row.height};
    if (amount > 0) UiDrawTextRight(t->font, TextFormat("+%d", amount), text, 28.0f, GOALS_TEXT);
    UiDrawTexture(
        icon,
        (Rectangle){
            text.x + text.width + 6.0f,
            row.y + (row.height - GOALS_PRIZE_ICON_SIZE) * 0.5f,
            GOALS_PRIZE_ICON_SIZE,
            GOALS_PRIZE_ICON_SIZE
        },
        WHITE
    );
}

static void GoalsDrawEventRow(const GoalsTabs *t, const PlayerPvpEventResult *result, Rectangle row) {
    char rank[64];
    LocFormat2(rank, sizeof(rank), "PVP_EVENT_RANKING", TextFormat("%d", result->rank), "");
    GoalsDrawResultHeading(t, GuiTex(GUI_PVP_BANNER), LocGet(PvpEventForCycle(result->cycle)->title_key), rank, row);
    bool gems = result->gems > 0;
    int value = gems ? result->gems : result->gold;
    const PvpEventRankReward *reward = PvpEventRewardForRank(PvpEventForCycle(result->cycle), result->rank);
    bool lead_prize = reward && reward->reward.prize_count > 0;
    GoalsDrawResultPrize(
        t,
        row,
        lead_prize ? 0 : value,
        reward ? PvpRewardTexture(&reward->reward) : GuiTex(gems ? GUI_MISSION_GEM : GUI_MISSION_GOLD)
    );
}

static void GoalsDrawGuildEventRow(const GoalsTabs *t, const GoalsGuildAward *award, Rectangle row) {
    const PvpEvent *event = PvpEventForCycle(award->cycle);
    char rank[GOALS_TEXT_SIZE];
    const char *args[] = {TextFormat("%d", award->rank)};
    LocFormatArgs(rank, sizeof(rank), "GUILD_EVENT_RANKING", args, 1);
    GoalsDrawResultHeading(t, GuiTex(GUI_PVP_BANNER), LocGet(event->title_key), rank, row);
    const PvpEventRankReward *reward = PvpGuildRewardForRank(event, award->rank);
    if (reward) GoalsDrawResultPrize(t, row, reward->reward.gems, GuiTex(GUI_MISSION_GEM));
}

static Rectangle GoalsResultButton(Rectangle row);

static float GoalsRewardItemWidth(const GoalsTabs *t, const GuildBossRewardItem *item) {
    const char *amount = TextFormat("+%d", item->count);
    return MeasureTextEx(t->font, amount, GOALS_REWARD_AMOUNT_SIZE, 1.0f).x + GOALS_REWARD_ICON_GAP +
           GOALS_REWARD_ICON_SIZE;
}

static float GoalsRewardItemsLeft(const GoalsTabs *t, const GuildBossRewardItem *items, int count, Rectangle row) {
    float left = GoalsResultButton(row).x - GOALS_REWARD_CELL_GAP;
    for (int i = 0; i < count; i++) left -= GoalsRewardItemWidth(t, &items[i]) + (i > 0 ? GOALS_REWARD_CELL_GAP : 0.0f);
    return left;
}

static void GoalsDrawRewardItems(const GoalsTabs *t, const GuildBossRewardItem *items, int count, Rectangle row) {
    float x = GoalsRewardItemsLeft(t, items, count, row);
    for (int i = 0; i < count; i++) {
        const char *amount = TextFormat("+%d", items[i].count);
        float width = MeasureTextEx(t->font, amount, GOALS_REWARD_AMOUNT_SIZE, 1.0f).x;
        UiDrawTextLeftMiddle(
            t->font, amount, (Rectangle){x, row.y, width, row.height}, GOALS_REWARD_AMOUNT_SIZE, GOALS_TEXT
        );
        Rectangle icon = {
            x + width + GOALS_REWARD_ICON_GAP,
            row.y + (row.height - GOALS_REWARD_ICON_SIZE) * 0.5f,
            GOALS_REWARD_ICON_SIZE,
            GOALS_REWARD_ICON_SIZE,
        };
        UiDrawTexture(items[i].icon, icon, WHITE);
        x = icon.x + icon.width + GOALS_REWARD_CELL_GAP;
    }
}

static void GoalsDrawBossChestsRow(const GoalsTabs *t, const GoalsBossChests *chests, Rectangle row) {
    GuildBossRewardItem items[GUILD_BOSS_REWARD_ITEMS];
    int count = GuildBossRewardItemsOf(&chests->reward, items);
    char ready[GOALS_TEXT_SIZE];
    const char *args[] = {TextFormat("%d", chests->rewards)};
    LocFormatArgs(ready, sizeof(ready), "HODA_GUILD_BOSS_EVENT_REWARDS", args, 1);
    Texture2D portrait = GuildBossPortrait(chests->boss);
    float text_right = GoalsRewardItemsLeft(t, items, count, row) - GOALS_REWARD_CELL_GAP;
    GoalsDrawResultHeadingTo(
        t, portrait.id ? portrait : GuiTex(GUI_PVP_BANNER), LocGet("HODA_GUILD_BOSS_TITLE"), ready, row, text_right
    );
    GoalsDrawRewardItems(t, items, count, row);
}

static void GoalsDrawLadderWeekRow(const GoalsTabs *t, const PvpLadderWeekReward *week, Rectangle row) {
    char rank[64];
    LocFormat2(rank, sizeof(rank), "PVP_EVENT_RANKING", TextFormat("%d", week->rank), "");
    GoalsDrawResultHeading(t, GuiTex(GUI_TAB_TROPHY), LocGet("PROVING_GROUNDS_EVENT_REWARD_TITLE"), rank, row);
    GoalsDrawResultPrize(t, row, week->gems, GuiTex(GUI_MISSION_GEM));
}

static Rectangle GoalsResultButton(Rectangle row) {
    return (Rectangle){
        row.x + row.width - GOALS_BUTTON_WIDTH - 6.0f,
        row.y + (row.height - GOALS_BUTTON_HEIGHT) * 0.5f,
        GOALS_BUTTON_WIDTH,
        GOALS_BUTTON_HEIGHT,
    };
}

static bool GoalsDrawResultClaim(GoalsTabs *t, Rectangle row, bool claimed, bool live) {
    Rectangle button = GoalsResultButton(row);
    if (!claimed) return ButtonDrawEx(&t->claim, button, live);
    UiDrawTextCentered(t->body, LocGet("PVP_EVENT_DONE"), button, 20.0f, GOALS_TEXT_DIM);
    return false;
}

GoalsAction GoalsDrawEvents(
    GoalsTabs *t,
    GoalsScroll *scroll,
    const PlayerPvp *pvp,
    const GoalsGuildAward *award,
    const GoalsBossChests *chests,
    const PvpLadder *ladder,
    Rectangle content,
    bool interactive,
    long long now
) {
    int guild_rows = award && award->shown ? 1 : 0;
    int lead_rows = guild_rows + (chests && chests->shown ? 1 : 0);
    bool week_shown = PvpLadderFinishedWeekShown(ladder, now);
    int week_slot = week_shown ? lead_rows + PvpLadderWeekListSlot(ladder, pvp) : -1;
    int rows = lead_rows + pvp->event_result_count + (week_shown ? 1 : 0);
    if (rows == 0) {
        GoalsDrawEmpty(t, LocGet("HODA_PVP_NO_FINISHED_EVENTS"), content);
        return GOALS_NONE;
    }
    float stride = GOALS_BATTLE_ROW_HEIGHT + GOALS_ROW_GAP;
    GoalsScrollUpdate(scroll, content, rows * stride - GOALS_ROW_GAP);
    GoalsAction action = GOALS_NONE;
    bool visible = CheckCollisionPointRec(UiMouse(), content);
    bool live = interactive && visible && !scroll->drag_scrolled;
    GoalsBeginClip(content);
    for (int i = 0; i < rows; i++) {
        float y = content.y + i * stride - scroll->offset;
        if (y + GOALS_BATTLE_ROW_HEIGHT < content.y || y > content.y + content.height) continue;
        Rectangle row = {content.x, y, content.width, GOALS_BATTLE_ROW_HEIGHT};
        if (i < guild_rows) {
            GoalsDrawGuildEventRow(t, award, row);
            if (award->pending && !award->claimed) {
                UiDrawTextCentered(t->body, "...", GoalsResultButton(row), 20.0f, GOALS_TEXT_DIM);
            } else if (GoalsDrawResultClaim(t, row, award->claimed, live)) {
                action = GOALS_CLAIM_GUILD_EVENT;
            }
            continue;
        }
        if (i < lead_rows) {
            GoalsDrawBossChestsRow(t, chests, row);
            if (chests->pending) {
                UiDrawTextCentered(t->body, "...", GoalsResultButton(row), 20.0f, GOALS_TEXT_DIM);
            } else if (GoalsDrawResultClaim(t, row, false, live)) {
                action = GOALS_CLAIM_GUILD_BOSS;
            }
            continue;
        }
        if (i == week_slot) {
            GoalsDrawLadderWeekRow(t, &ladder->weekly.finished, row);
            if (GoalsDrawResultClaim(t, row, ladder->weekly.finished.claimed, live)) action = GOALS_CLAIM_LADDER_WEEK;
            continue;
        }
        int result = i - lead_rows - (week_slot >= 0 && i > week_slot ? 1 : 0);
        GoalsDrawEventRow(t, &pvp->event_results[result], row);
        if (GoalsDrawResultClaim(t, row, pvp->event_results[result].claimed, live)) {
            t->selected = result;
            action = GOALS_CLAIM_EVENT;
        }
    }
    EndScissorMode();
    return action;
}
