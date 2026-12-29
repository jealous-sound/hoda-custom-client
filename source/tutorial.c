#define TUTORIAL_SCRIPT_PATH "data/ftue_script.json"
#define TUTORIAL_REWARDS_PATH "data/tutorial_rewards.json"
#define TUTORIAL_MAX_STEPS 96
#define TUTORIAL_TEXT_KEY_CAPACITY 64
#define TUTORIAL_MAP_ID_CAPACITY 32
#define TUTORIAL_REQUEST_CAPACITY 4
#define TUTORIAL_DESIGN_WIDTH 1280.0f
#define TUTORIAL_TEXT_MIN_SIZE 14.0f
#define TUTORIAL_TEXT_COLOR WHITE
#define TUTORIAL_TEXT_PADDING 18.0f
#define TUTORIAL_SCRIM_OPACITY 0.7f
#define TUTORIAL_DIM_DURATION 3.0f
#define TUTORIAL_ARROW_SIZE 144.0f
#define TUTORIAL_ARROW_BLINK_SPEED 3.0f
#define TUTORIAL_ARROW_POINTS_DOWN 0.0f
#define TUTORIAL_ARROW_POINTS_RIGHT (-90.0f)
#define TUTORIAL_ARROW_POINTS_UP 180.0f
#define TUTORIAL_NEXT_ARROW_SIZE 82.08f
#define TUTORIAL_HAND_SIZE 216.0f
#define TUTORIAL_HAND_FINGERTIP ((Vector2){0.41f, 0.15f})
#define TUTORIAL_DRAG_SPEED 1.5f
#define TUTORIAL_GLOW_PULSE_DURATION 0.75f
#define TUTORIAL_GLOW_MIN_OPACITY 0.25f
#define TUTORIAL_UNIT_AURA_INTERVAL 1.0f
#define TUTORIAL_PRESS_ANSWER_TIME 0.5f
#define TUTORIAL_INPUT_HOLD_LIMIT 8.0f
#define TUTORIAL_MISSED_PRESS_LIMIT 5
#define GUIDE_FADE_IN_DELAY 0.5f
#define GUIDE_FADE_IN_DURATION 0.5f
#define GUIDE_SLIDE_IN_DELAY 1.0f
#define GUIDE_SLIDE_IN_DURATION 0.25f
#define GUIDE_SLIDE_IN_OFFSET 1.9f
#define GUIDE_LABEL_X_WITH_GUIDE_ON_LEFT 0.8f
#define GUIDE_LABEL_X_WITH_GUIDE_ON_RIGHT 0.1f
#define GUIDE_CONTINUE_LABEL_SIZE 19.8f
#define GUIDE_CONTINUE_LABEL_COLOR ((Color){230, 230, 230, 255})

typedef enum { TUTORIAL_FUNNEL_MAIN, TUTORIAL_FUNNEL_CONSUME, TUTORIAL_FUNNEL_COUNT } TutorialFunnel;

static const char *const TUTORIAL_FUNNEL_KEYS[TUTORIAL_FUNNEL_COUNT] = {"main", "consume"};

typedef enum {
    TUTORIAL_SIGNAL_ANY,
    TUTORIAL_SIGNAL_MAIN_INIT,
    TUTORIAL_SIGNAL_MAIN_SCREEN,
    TUTORIAL_SIGNAL_BATTLE_MAP,
    TUTORIAL_SIGNAL_BATTLE_MATCHMAKING,
    TUTORIAL_SIGNAL_BATTLE,
    TUTORIAL_SIGNAL_NODE_COMPLETION,
    TUTORIAL_SIGNAL_BATTLE_RESULTS,
    TUTORIAL_SIGNAL_STORE,
    TUTORIAL_SIGNAL_PACK_OPENING,
    TUTORIAL_SIGNAL_EDIT_FORMATION,
    TUTORIAL_SIGNAL_CONSUME,
    TUTORIAL_SIGNAL_UNSUPPORTED,
} TutorialSignal;

typedef enum { TUTORIAL_TEXT_TOP, TUTORIAL_TEXT_BOTTOM, TUTORIAL_TEXT_RIGHT, TUTORIAL_TEXT_LEFT } TutorialTextBar;
typedef enum { TUTORIAL_GUIDE_SMALL, TUTORIAL_GUIDE_MEDIUM, TUTORIAL_GUIDE_LARGE } TutorialGuideSize;
typedef enum {
    TUTORIAL_MOOD_DEFAULT,
    TUTORIAL_MOOD_CONTEMPLATIVE,
    TUTORIAL_MOOD_SATISFIED,
    TUTORIAL_MOOD_HAPPY,
} TutorialGuideMood;
typedef enum { TUTORIAL_ARROW_DOWN, TUTORIAL_ARROW_RIGHT, TUTORIAL_ARROW_UP, TUTORIAL_ARROW_HIDDEN } TutorialArrow;

typedef enum {
    TUTORIAL_ICON_NONE,
    TUTORIAL_ICON_HEALTH_POWER_SPEED,
    TUTORIAL_ICON_HEALTH,
    TUTORIAL_ICON_CRIT,
    TUTORIAL_ICON_FACTIONS,
    TUTORIAL_ICON_ENERGY,
    TUTORIAL_ICON_STAMINA,
    TUTORIAL_ICON_SPEEDS,
    TUTORIAL_ICON_STUN,
    TUTORIAL_ICON_BATTLE,
    TUTORIAL_ICON_GIANT,
    TUTORIAL_ICON_COUNT
} TutorialIcon;

typedef enum {
    TUTORIAL_ACTION_NONE,
    TUTORIAL_ACTION_ABOUT_SCREEN,
    TUTORIAL_ACTION_START_INTRO_BATTLE,
    TUTORIAL_ACTION_EXIT_INTRO_BATTLE,
    TUTORIAL_ACTION_FLIP_BOSS_NODE,
    TUTORIAL_ACTION_AWARD_GEM_PACK,
    TUTORIAL_ACTION_UNSUPPORTED,
} TutorialAction;

typedef enum {
    TUTORIAL_UNITS_NONE,
    TUTORIAL_UNITS_PLAYER_FRONT_ROW,
    TUTORIAL_UNITS_PLAYER_BACK_ROW,
    TUTORIAL_UNITS_ENEMY_UNCOMMON,
    TUTORIAL_UNITS_ALL_ENEMIES,
    TUTORIAL_UNITS_ENEMY_RARE,
    TUTORIAL_UNITS_PLAYER_POSITION_1,
} TutorialUnitHighlight;

typedef enum { TUTORIAL_FUNNEL_END_NONE, TUTORIAL_FUNNEL_END_MAIN, TUTORIAL_FUNNEL_END_CONSUME } TutorialFunnelEnd;

typedef struct {
    float step;
    char text[TUTORIAL_TEXT_KEY_CAPACITY];
    TutorialSignal signal;
    TutorialEvent event;
    TutorialTextBar text_bar;
    bool guide_on_left;
    TutorialGuideSize guide_size;
    TutorialGuideMood guide_mood;
    TutorialIcon icon;
    TutorialAnchor highlight;
    TutorialArrow arrow;
    bool drag_arrow;
    Rarity drag_rarity;
    bool drag_giant;
    bool highlight_required;
    bool continue_button;
    TutorialAction action;
    bool award_giant;
    bool hold_battle;
    TutorialUnitHighlight highlight_units;
    int highlight_position;
    TutorialAnchor hidden;
    char map_id[TUTORIAL_MAP_ID_CAPACITY];
    int map_node;
    bool restore_point;
    bool restore_point_for_server;
    bool mock_store;
    TutorialFunnelEnd funnel_end;
} TutorialStep;

typedef enum {
    TUTORIAL_REQUEST_NONE,
    TUTORIAL_REQUEST_START_INTRO_BATTLE,
    TUTORIAL_REQUEST_EXIT_INTRO_BATTLE,
    TUTORIAL_REQUEST_SELECT_MAP_NODE,
    TUTORIAL_REQUEST_AWARD_GIANT,
    TUTORIAL_REQUEST_AWARD_GEM_PACK,
    TUTORIAL_REQUEST_GO_HOME,
    TUTORIAL_REQUEST_SAVE,
    TUTORIAL_REQUEST_MAIN_FINISHED,
    TUTORIAL_REQUEST_CONSUME_FINISHED,
    TUTORIAL_REQUEST_SHOW_ABOUT,
    TUTORIAL_REQUEST_OPEN_SCREEN,
} TutorialRequestKind;

typedef struct {
    TutorialRequestKind kind;
    char map_id[TUTORIAL_MAP_ID_CAPACITY];
    int node;
    TutorialSignal screen;
} TutorialRequest;

typedef struct {
    TutorialSignal signal;
    const Player *squad;
    const BattleRoster *enemy;
    bool dialog_open;
    bool waiting_for_server;
    bool pack_too_expensive;
} TutorialFrame;

typedef struct {
    bool unanswered;
    int step_index;
    TutorialSignal screen;
    float age;
} TutorialPress;

typedef struct {
    TutorialStep steps[TUTORIAL_FUNNEL_COUNT][TUTORIAL_MAX_STEPS];
    int step_count[TUTORIAL_FUNNEL_COUNT];
    TutorialPackReward packs[TUTORIAL_PACK_REWARD_CAPACITY];
    int pack_count;
    char giant[TUTORIAL_ID_CAPACITY];
    int gem_pack_gems;
    char gift_heroes[TUTORIAL_PACK_REWARD_HEROES][TUTORIAL_ID_CAPACITY];
    int gift_hero_count;
    char gift_runes[TUTORIAL_PACK_REWARD_HEROES][TUTORIAL_ID_CAPACITY];
    int gift_rune_count;

    bool active;
    TutorialFunnel funnel;
    int index;
    bool event_seen;
    bool entered;
    bool visible;
    float visible_time;
    bool guide_kept;
    bool dim_kept;
    float time;
    bool press_armed;
    bool button_window_open;
    TutorialSignal button_screen;
    TutorialPress press;
    int missed_presses;
    bool pack_already_given;
    float input_held_time;
    int pending_pack;
    TutorialRequest requests[TUTORIAL_REQUEST_CAPACITY];
    int request_count;
} Tutorial;

typedef struct {
    const char *name;
    int value;
} TutorialName;

static const TutorialName TUTORIAL_SIGNAL_NAMES[] = {
    {"None", TUTORIAL_SIGNAL_ANY},
    {"MainInitState", TUTORIAL_SIGNAL_MAIN_INIT},
    {"MainScreenState", TUTORIAL_SIGNAL_MAIN_SCREEN},
    {"BattleMapScreenState", TUTORIAL_SIGNAL_BATTLE_MAP},
    {"BattleMatchmakingScreenState", TUTORIAL_SIGNAL_BATTLE_MATCHMAKING},
    {"BattleScreenState", TUTORIAL_SIGNAL_BATTLE},
    {"PVENodeCompletionScreenState", TUTORIAL_SIGNAL_NODE_COMPLETION},
    {"BattleResultsPopupView", TUTORIAL_SIGNAL_BATTLE_RESULTS},
    {"StoreTabsPopupView", TUTORIAL_SIGNAL_STORE},
    {"PackOpeningScreenState", TUTORIAL_SIGNAL_PACK_OPENING},
    {"EditFormationScreenState", TUTORIAL_SIGNAL_EDIT_FORMATION},
    {"ConsumeScreenState", TUTORIAL_SIGNAL_CONSUME},
};

static const TutorialName TUTORIAL_EVENT_NAMES[] = {
    {"None", TUTORIAL_EVENT_NONE},
    {"UnitPurchaseSucceeded", TUTORIAL_EVENT_UNIT_PURCHASE_SUCCEEDED},
    {"UnitPurchaseFinished", TUTORIAL_EVENT_UNIT_PURCHASE_FINISHED},
    {"UnitPurchaseNextButtonAppeared", TUTORIAL_EVENT_UNIT_PURCHASE_NEXT_BUTTON_APPEARED},
    {"UnitAddedToSquad", TUTORIAL_EVENT_UNIT_ADDED_TO_SQUAD},
    {"GiantUnitAddedToSquad", TUTORIAL_EVENT_GIANT_UNIT_ADDED_TO_SQUAD},
    {"UnitDetailsShowing", TUTORIAL_EVENT_UNIT_DETAILS_SHOWING},
    {"UnitDetailsClosed", TUTORIAL_EVENT_UNIT_DETAILS_CLOSED},
    {"TargetUnitAdded", TUTORIAL_EVENT_TARGET_UNIT_ADDED},
    {"SeedUnitAdded", TUTORIAL_EVENT_SEED_UNIT_ADDED},
    {"VictoryOrDefeatEvent", TUTORIAL_EVENT_VICTORY_OR_DEFEAT},
    {"BattleMapNodePanFinished", TUTORIAL_EVENT_BATTLE_MAP_NODE_PAN_FINISHED},
};

static const TutorialName TUTORIAL_HIGHLIGHT_NAMES[] = {
    {"None", TUTORIAL_ANCHOR_NONE},
    {"MainScreen_QuestButton", TUTORIAL_ANCHOR_HOME_QUESTS},
    {"MainScreen_StoreButton", TUTORIAL_ANCHOR_HOME_STORE},
    {"PveMapScreen_EnterButton", TUTORIAL_ANCHOR_MAP_ENTER},
    {"PveMapScreen_EnergyBar", TUTORIAL_ANCHOR_HUD_ENERGY},
    {"MainScreen_StaminaBar", TUTORIAL_ANCHOR_HUD_STAMINA},
    {"BattleMatchmakingScreen_FightButton", TUTORIAL_ANCHOR_BATTLE_FIGHT},
    {"BattleMatchmakingScreen_RetreatButton", TUTORIAL_ANCHOR_BATTLE_RETREAT},
    {"BattleResultsPopup_NextQuestButton", TUTORIAL_ANCHOR_RESULTS_CONTINUE},
    {"BattleResultsPopup_StoreButton", TUTORIAL_ANCHOR_RESULTS_STORE},
    {"StoreTabsPopup_SilverPack", TUTORIAL_ANCHOR_STORE_SOLDIER_CARD},
    {"StoreTabsPopup_GoldPack", TUTORIAL_ANCHOR_STORE_CHAMPION_CARD},
    {"StoreTabsPopup_SilverPackButton", TUTORIAL_ANCHOR_STORE_SOLDIER_BUY},
    {"StoreTabsPopup_GoldPackButton", TUTORIAL_ANCHOR_STORE_CHAMPION_BUY},
    {"StoreTabsPopup_ConsumePack", TUTORIAL_ANCHOR_STORE_TUTORIAL_PACK_BUY},
    {"StoreTabsPopup_ConsumePackButton", TUTORIAL_ANCHOR_STORE_TUTORIAL_PACK_BUY},
    {"PackOpenScreen_SquadButton", TUTORIAL_ANCHOR_PACK_SQUAD},
    {"PackOpenScreen_ConsumeButton", TUTORIAL_ANCHOR_PACK_CONSUME},
    {"PackOpenScreen_NextButton", TUTORIAL_ANCHOR_PACK_NEXT},
    {"PackOpenScreen_RuneIcon", TUTORIAL_ANCHOR_PACK_RUNE},
    {"EditFormation_NewUnitButton", TUTORIAL_ANCHOR_HEROES_NEWEST_UNIT},
    {"UnitDetails_UnitPanelButton", TUTORIAL_ANCHOR_HEROES_DETAILS},
    {"EditFormation_QuestButton", TUTORIAL_ANCHOR_HEROES_QUEST},
    {"ConsumeScreen_HomeButton", TUTORIAL_ANCHOR_HUD_HOME},
    {"TrainingScreen_ConsumeButton", TUTORIAL_ANCHOR_CONSUME_BUTTON},
    {"TrainingScreen_SquadButton", TUTORIAL_ANCHOR_CONSUME_SQUAD},
};

static const TutorialName TUTORIAL_ICON_NAMES[] = {
    {"None", TUTORIAL_ICON_NONE},
    {"CenterHealthPowerSpeed", TUTORIAL_ICON_HEALTH_POWER_SPEED},
    {"RightHeath", TUTORIAL_ICON_HEALTH},
    {"RightTimes2", TUTORIAL_ICON_CRIT},
    {"FactionColors", TUTORIAL_ICON_FACTIONS},
    {"EnergyIcon", TUTORIAL_ICON_ENERGY},
    {"StaminaIcon", TUTORIAL_ICON_STAMINA},
    {"LeftSpeeds", TUTORIAL_ICON_SPEEDS},
    {"StunIcon", TUTORIAL_ICON_STUN},
    {"CenterBattle", TUTORIAL_ICON_BATTLE},
    {"CenterGiant", TUTORIAL_ICON_GIANT},
};

static const TutorialName TUTORIAL_ACTION_NAMES[] = {
    {"None", TUTORIAL_ACTION_NONE},
    {"ShowReactiveScreenAbout", TUTORIAL_ACTION_ABOUT_SCREEN},
    {"ShowFtueBattle", TUTORIAL_ACTION_START_INTRO_BATTLE},
    {"ForceExitFromFtueBattle", TUTORIAL_ACTION_EXIT_INTRO_BATTLE},
    {"BattleMapFlipBossNode", TUTORIAL_ACTION_FLIP_BOSS_NODE},
    {"AwardHiddenStorePack", TUTORIAL_ACTION_AWARD_GEM_PACK},
};

static const TutorialName TUTORIAL_UNIT_HIGHLIGHT_NAMES[] = {
    {"None", TUTORIAL_UNITS_NONE},
    {"PlayerFrontRow", TUTORIAL_UNITS_PLAYER_FRONT_ROW},
    {"PlayerBackRow", TUTORIAL_UNITS_PLAYER_BACK_ROW},
    {"EnemyUncommon", TUTORIAL_UNITS_ENEMY_UNCOMMON},
    {"AllEnemies", TUTORIAL_UNITS_ALL_ENEMIES},
    {"EnemyRare", TUTORIAL_UNITS_ENEMY_RARE},
    {"PlayerPos1", TUTORIAL_UNITS_PLAYER_POSITION_1},
    {"PlayerPos2", TUTORIAL_UNITS_PLAYER_POSITION_1},
    {"PlayerPos3", TUTORIAL_UNITS_PLAYER_POSITION_1},
    {"PlayerPos4", TUTORIAL_UNITS_PLAYER_POSITION_1},
};

static const TutorialName TUTORIAL_TEXT_BAR_NAMES[] = {
    {"Top", TUTORIAL_TEXT_TOP},
    {"Bottom", TUTORIAL_TEXT_BOTTOM},
    {"Right", TUTORIAL_TEXT_RIGHT},
    {"Left", TUTORIAL_TEXT_LEFT},
};

static const TutorialName TUTORIAL_GUIDE_SIZE_NAMES[] = {
    {"Small", TUTORIAL_GUIDE_SMALL},
    {"Medium", TUTORIAL_GUIDE_MEDIUM},
    {"Large", TUTORIAL_GUIDE_LARGE},
};

static const TutorialName TUTORIAL_GUIDE_MOOD_NAMES[] = {
    {"Default", TUTORIAL_MOOD_DEFAULT},
    {"Contemplative", TUTORIAL_MOOD_CONTEMPLATIVE},
    {"Satisfied", TUTORIAL_MOOD_SATISFIED},
    {"Happy", TUTORIAL_MOOD_HAPPY},
};

static const TutorialName TUTORIAL_ARROW_NAMES[] = {
    {"Down", TUTORIAL_ARROW_DOWN},
    {"Right", TUTORIAL_ARROW_RIGHT},
    {"Up", TUTORIAL_ARROW_UP},
    {"Hidden", TUTORIAL_ARROW_HIDDEN},
};

static const TutorialName TUTORIAL_RARITY_NAMES[] = {
    {"Undefined", TUTORIAL_NO_RARITY},
    {"Common", RARITY_COMMON},
    {"Uncommon", RARITY_UNCOMMON},
    {"Rare", RARITY_RARE},
    {"Epic", RARITY_EPIC},
    {"Legendary", RARITY_LEGENDARY},
    {"Mythic", RARITY_MYTHIC},
};

static const TutorialName TUTORIAL_FUNNEL_END_NAMES[] = {
    {"None", TUTORIAL_FUNNEL_END_NONE},
    {"Regular", TUTORIAL_FUNNEL_END_MAIN},
    {"Consume", TUTORIAL_FUNNEL_END_CONSUME},
};

#define TUTORIAL_LOOKUP(table, text, fallback)                                                                         \
    TutorialLookup((table), sizeof(table) / sizeof((table)[0]), (text), (fallback))

static int TutorialLookup(const TutorialName *table, int count, const char *text, int fallback) {
    if (!text || !text[0]) return table[0].value;
    for (int i = 0; i < count; i++)
        if (!strcmp(table[i].name, text)) return table[i].value;
    return fallback;
}

static const char *TutorialJsonText(const cJSON *json, const char *key, const char *fallback) {
    const char *text = JsonStr(json, key);
    return text[0] ? text : fallback;
}

static int TutorialPlayerPositionNumber(const char *name) {
    int number = 0;
    return sscanf(name, "PlayerPos%d", &number) == 1 ? number : 0;
}

static TutorialStep TutorialParseStep(const cJSON *json) {
    TutorialStep step = {0};
    cJSON *number = cJSON_GetObjectItemCaseSensitive((cJSON *)json, "step");
    step.step = cJSON_IsNumber(number) ? (float)number->valuedouble : 0.0f;
    StrCopy(step.text, sizeof(step.text), JsonStr(json, "text"));
    step.signal = TUTORIAL_LOOKUP(TUTORIAL_SIGNAL_NAMES, JsonStr(json, "signal"), TUTORIAL_SIGNAL_UNSUPPORTED);
    step.event = TUTORIAL_LOOKUP(TUTORIAL_EVENT_NAMES, JsonStr(json, "event"), TUTORIAL_EVENT_COUNT);
    step.text_bar = TUTORIAL_LOOKUP(TUTORIAL_TEXT_BAR_NAMES, JsonStr(json, "text_bar"), TUTORIAL_TEXT_TOP);
    step.guide_on_left = JsonBool(json, "guide_on_left");
    step.guide_size = TUTORIAL_LOOKUP(TUTORIAL_GUIDE_SIZE_NAMES, JsonStr(json, "guide_size"), TUTORIAL_GUIDE_LARGE);
    step.guide_mood = TUTORIAL_LOOKUP(TUTORIAL_GUIDE_MOOD_NAMES, JsonStr(json, "guide_type"), TUTORIAL_MOOD_DEFAULT);
    step.icon = TUTORIAL_LOOKUP(TUTORIAL_ICON_NAMES, JsonStr(json, "extra_icon"), TUTORIAL_ICON_NONE);
    step.highlight = TUTORIAL_LOOKUP(TUTORIAL_HIGHLIGHT_NAMES, JsonStr(json, "highlight"), TUTORIAL_ANCHOR_NONE);
    step.arrow = TUTORIAL_LOOKUP(TUTORIAL_ARROW_NAMES, JsonStr(json, "arrow"), TUTORIAL_ARROW_DOWN);
    step.drag_arrow = JsonBool(json, "drag_arrow");
    step.drag_rarity = TUTORIAL_LOOKUP(TUTORIAL_RARITY_NAMES, JsonStr(json, "drag_unit_rarity"), TUTORIAL_NO_RARITY);
    step.drag_giant = !strcmp(JsonStr(json, "drag_item"), "GiantUnit");
    step.highlight_required = JsonBool(json, "highlight_required");
    step.continue_button = JsonBool(json, "continue_button");
    step.action = TUTORIAL_LOOKUP(TUTORIAL_ACTION_NAMES, JsonStr(json, "special_action"), TUTORIAL_ACTION_UNSUPPORTED);
    step.award_giant = JsonBool(json, "award_giant");
    step.hold_battle = JsonBool(json, "hold_battle");
    const char *units = JsonStr(json, "highlight_units");
    step.highlight_units = TUTORIAL_LOOKUP(TUTORIAL_UNIT_HIGHLIGHT_NAMES, units, TUTORIAL_UNITS_NONE);
    step.highlight_position = TutorialPlayerPositionNumber(units);
    const char *hidden = JsonStr(json, "hidden_element");
    step.hidden = !strcmp(hidden, "BattleMatchmakingScreen_RetreatButton") ? TUTORIAL_ANCHOR_BATTLE_RETREAT
                  : !strcmp(hidden, "BattleMatchmakingScreen_FightButton") ? TUTORIAL_ANCHOR_BATTLE_FIGHT
                                                                           : TUTORIAL_ANCHOR_NONE;
    StrCopy(step.map_id, sizeof(step.map_id), JsonStr(json, "map_id"));
    step.map_node = JsonInt(json, "map_node_step");
    step.restore_point = JsonBool(json, "restore_point");
    step.restore_point_for_server = JsonBool(json, "restore_point_for_server");
    step.mock_store = strcmp(TutorialJsonText(json, "mock_store", "None"), "None") != 0;
    step.funnel_end = TUTORIAL_LOOKUP(TUTORIAL_FUNNEL_END_NAMES, JsonStr(json, "funnel_end"), TUTORIAL_FUNNEL_END_NONE);
    return step;
}

static void TutorialLoadPackReward(Tutorial *t, const char *id, const cJSON *json) {
    if (!cJSON_IsObject(json) || t->pack_count >= TUTORIAL_PACK_REWARD_CAPACITY) return;
    TutorialPackReward *reward = &t->packs[t->pack_count++];
    *reward = (TutorialPackReward){0};
    StrCopy(reward->pack_id, sizeof(reward->pack_id), id);
    cJSON *hero = NULL;
    cJSON_ArrayForEach(hero, cJSON_GetObjectItemCaseSensitive((cJSON *)json, "heroes")) {
        if (!cJSON_IsString(hero) || reward->hero_count >= TUTORIAL_PACK_REWARD_HEROES) continue;
        StrCopy(reward->heroes[reward->hero_count++], TUTORIAL_ID_CAPACITY, hero->valuestring);
    }
    StrCopy(reward->rune, sizeof(reward->rune), JsonStr(json, "rune"));
}

static void TutorialLoadRewards(Tutorial *t) {
    cJSON *root = JsonLoadFile(TUTORIAL_REWARDS_PATH);
    if (!root) TraceLog(LOG_FATAL, "Tutorial: cannot read %s", TUTORIAL_REWARDS_PATH);
    cJSON *pack = NULL;
    cJSON_ArrayForEach(pack, cJSON_GetObjectItemCaseSensitive(root, "packs")) {
        TutorialLoadPackReward(t, pack->string, pack);
    }
    StrCopy(t->giant, sizeof(t->giant), JsonStr(cJSON_GetObjectItemCaseSensitive(root, "giant"), "hero"));
    t->gem_pack_gems = JsonInt(cJSON_GetObjectItemCaseSensitive(root, "hidden_gem_pack"), "gems");
    cJSON *gift = cJSON_GetObjectItemCaseSensitive(root, "parting_gift");
    cJSON *item = NULL;
    cJSON_ArrayForEach(item, cJSON_GetObjectItemCaseSensitive(gift, "heroes")) {
        if (cJSON_IsString(item) && t->gift_hero_count < TUTORIAL_PACK_REWARD_HEROES)
            StrCopy(t->gift_heroes[t->gift_hero_count++], TUTORIAL_ID_CAPACITY, item->valuestring);
    }
    cJSON_ArrayForEach(item, cJSON_GetObjectItemCaseSensitive(gift, "runes")) {
        if (cJSON_IsString(item) && t->gift_rune_count < TUTORIAL_PACK_REWARD_HEROES)
            StrCopy(t->gift_runes[t->gift_rune_count++], TUTORIAL_ID_CAPACITY, item->valuestring);
    }
    cJSON_Delete(root);
}

void TutorialLoad(Tutorial *t) {
    *t = (Tutorial){0};
    t->pending_pack = -1;
    cJSON *root = JsonLoadFile(TUTORIAL_SCRIPT_PATH);
    if (!root) TraceLog(LOG_FATAL, "Tutorial: cannot read %s", TUTORIAL_SCRIPT_PATH);
    cJSON *funnels = cJSON_GetObjectItemCaseSensitive(root, "funnels");
    for (int funnel = 0; funnel < TUTORIAL_FUNNEL_COUNT; funnel++) {
        cJSON *step = NULL;
        cJSON_ArrayForEach(step, cJSON_GetObjectItemCaseSensitive(funnels, TUTORIAL_FUNNEL_KEYS[funnel])) {
            if (t->step_count[funnel] >= TUTORIAL_MAX_STEPS)
                TraceLog(
                    LOG_FATAL, "Tutorial: more than %d %s steps", TUTORIAL_MAX_STEPS, TUTORIAL_FUNNEL_KEYS[funnel]
                );
            t->steps[funnel][t->step_count[funnel]++] = TutorialParseStep(step);
        }
    }
    cJSON_Delete(root);
    TutorialLoadRewards(t);
    TraceLog(
        LOG_INFO,
        "Tutorial: %d main and %d consume steps",
        t->step_count[TUTORIAL_FUNNEL_MAIN],
        t->step_count[TUTORIAL_FUNNEL_CONSUME]
    );
}

static const TutorialStep *TutorialCurrent(const Tutorial *t) {
    if (!t->active || t->index < 0 || t->index >= t->step_count[t->funnel]) return NULL;
    return &t->steps[t->funnel][t->index];
}

static void TutorialPush(Tutorial *t, TutorialRequest request) {
    if (t->request_count < TUTORIAL_REQUEST_CAPACITY) t->requests[t->request_count++] = request;
}

static void TutorialPushKind(Tutorial *t, TutorialRequestKind kind) {
    TutorialPush(t, (TutorialRequest){.kind = kind});
}

bool TutorialTakeRequest(Tutorial *t, TutorialRequest *out) {
    if (t->request_count == 0) return false;
    *out = t->requests[0];
    memmove(t->requests, t->requests + 1, (size_t)(t->request_count - 1) * sizeof(t->requests[0]));
    t->request_count--;
    return true;
}

static bool TutorialKeepsGuide(const TutorialStep *previous, const TutorialStep *step) {
    if (!previous || !previous->text[0] || step->event != TUTORIAL_EVENT_NONE) return false;
    bool same_guide = previous->guide_on_left == step->guide_on_left && previous->guide_size == step->guide_size &&
                      previous->guide_mood == step->guide_mood;
    return same_guide && (step->signal == TUTORIAL_SIGNAL_ANY || step->signal == previous->signal);
}

static bool TutorialShowsScrim(const TutorialStep *step) {
    return step->highlight == TUTORIAL_ANCHOR_NONE && step->text_bar == TUTORIAL_TEXT_TOP;
}

static void TutorialBeginStep(Tutorial *t, const TutorialStep *previous) {
    const TutorialStep *step = TutorialCurrent(t);
    t->guide_kept = step && TutorialKeepsGuide(previous, step);
    t->dim_kept = previous && previous->text_bar == TUTORIAL_TEXT_TOP;
    t->event_seen = false;
    t->entered = false;
    t->visible = false;
    t->visible_time = 0.0f;
    t->press_armed = false;
    t->button_window_open = false;
    t->press = (TutorialPress){0};
    t->input_held_time = 0.0f;
}

static void TutorialStartFunnel(Tutorial *t, TutorialFunnel funnel, int index) {
    t->active = true;
    t->funnel = funnel;
    t->index = index;
    TutorialBeginStep(t, NULL);
}

void TutorialResumeMain(Tutorial *t, const PlayerTutorial *state) {
    int index = 0;
    for (int i = 0; i < t->step_count[TUTORIAL_FUNNEL_MAIN]; i++) {
        const TutorialStep *step = &t->steps[TUTORIAL_FUNNEL_MAIN][i];
        if (step->restore_point && (int)step->step == state->restore_step) index = i;
    }
    TutorialStartFunnel(t, TUTORIAL_FUNNEL_MAIN, index);
    TraceLog(LOG_INFO, "Tutorial: main funnel from step %.1f", t->steps[TUTORIAL_FUNNEL_MAIN][index].step);
}

bool TutorialJumpTo(Tutorial *t, float step) {
    for (int funnel = 0; funnel < TUTORIAL_FUNNEL_COUNT; funnel++)
        for (int i = 0; i < t->step_count[funnel]; i++)
            if (fabsf(t->steps[funnel][i].step - step) < 0.01f) {
                TutorialStartFunnel(t, (TutorialFunnel)funnel, i);
                return true;
            }
    return false;
}

void TutorialStartConsume(Tutorial *t) {
    if (t->active || t->step_count[TUTORIAL_FUNNEL_CONSUME] == 0) return;
    TutorialStartFunnel(t, TUTORIAL_FUNNEL_CONSUME, 0);
    TraceLog(LOG_INFO, "Tutorial: consume funnel started");
}

bool TutorialActive(const Tutorial *t) {
    return t->active;
}

bool TutorialMainActive(const Tutorial *t) {
    return t->active && t->funnel == TUTORIAL_FUNNEL_MAIN;
}

bool TutorialHoldsBattle(const Tutorial *t) {
    const TutorialStep *step = TutorialCurrent(t);
    return step && t->entered && step->hold_battle;
}

bool TutorialWantsVictory(const Tutorial *t) {
    if (!t->active) return true;
    for (int i = t->index; i < t->step_count[t->funnel]; i++) {
        const TutorialStep *step = &t->steps[t->funnel][i];
        if (step->signal == TUTORIAL_SIGNAL_BATTLE_RESULTS || step->signal == TUTORIAL_SIGNAL_NODE_COMPLETION)
            return step->highlight != TUTORIAL_ANCHOR_RESULTS_STORE;
    }
    return true;
}

const TutorialPackReward *TutorialPackRewardFor(const Tutorial *t, const char *pack_id) {
    for (int i = 0; i < t->pack_count; i++)
        if (!strcmp(t->packs[i].pack_id, pack_id)) return &t->packs[i];
    return NULL;
}

static const char *TutorialPackIdForAnchor(TutorialAnchor anchor) {
    return anchor == TUTORIAL_ANCHOR_STORE_SOLDIER_BUY         ? TUTORIAL_SOLDIER_PACK_ID
           : anchor == TUTORIAL_ANCHOR_STORE_CHAMPION_BUY      ? TUTORIAL_CHAMPION_PACK_ID
           : anchor == TUTORIAL_ANCHOR_STORE_TUTORIAL_PACK_BUY ? TUTORIAL_CONSUME_PACK_ID
                                                               : NULL;
}

const char *TutorialWantedPackId(const Tutorial *t) {
    const TutorialStep *step = TutorialCurrent(t);
    return step ? TutorialPackIdForAnchor(step->highlight) : NULL;
}

static int TutorialPackForAnchor(const Tutorial *t, TutorialAnchor anchor) {
    const char *id = TutorialPackIdForAnchor(anchor);
    if (!id) return -1;
    for (int i = 0; i < t->pack_count; i++)
        if (!strcmp(t->packs[i].pack_id, id)) return i;
    return -1;
}

static int TutorialNextRestorePoint(const Tutorial *t) {
    for (int i = t->index + 1; i < t->step_count[t->funnel]; i++)
        if (t->steps[t->funnel][i].restore_point) return (int)t->steps[t->funnel][i].step;
    return -1;
}

static int TutorialLastRestorePoint(const Tutorial *t) {
    for (int i = t->index; i >= 0; i--)
        if (t->steps[t->funnel][i].restore_point) return (int)t->steps[t->funnel][i].step;
    return 0;
}

static void TutorialKeepRestorePoint(Tutorial *t, Player *player, int restore) {
    if (restore == player->tutorial.restore_step) return;
    player->tutorial.restore_step = restore;
    TutorialPushKind(t, TUTORIAL_REQUEST_SAVE);
}

static void TutorialUpdateRestorePoint(Tutorial *t, Player *player) {
    const TutorialStep *step = TutorialCurrent(t);
    if (!step || t->funnel != TUTORIAL_FUNNEL_MAIN) return;
    int restore = -1;
    if (step->restore_point && !step->restore_point_for_server)
        restore = (int)step->step;
    else if (step->restore_point_for_server)
        restore = TutorialNextRestorePoint(t);
    if (restore >= 0) TutorialKeepRestorePoint(t, player, restore);
}

static void TutorialFinishFunnel(Tutorial *t, Player *player) {
    if (t->funnel == TUTORIAL_FUNNEL_MAIN) {
        player->tutorial.main_complete = true;
        player->tutorial.restore_step = 0;
        TutorialPushKind(t, TUTORIAL_REQUEST_MAIN_FINISHED);
    } else {
        player->tutorial.consume_complete = true;
        TutorialPushKind(t, TUTORIAL_REQUEST_CONSUME_FINISHED);
    }
    t->active = false;
    TraceLog(LOG_INFO, "Tutorial: %s funnel finished", TUTORIAL_FUNNEL_KEYS[t->funnel]);
}

static void TutorialAdvance(Tutorial *t, Player *player) {
    const TutorialStep *left = TutorialCurrent(t);
    if (!left) return;
    if (left->action == TUTORIAL_ACTION_EXIT_INTRO_BATTLE) TutorialPushKind(t, TUTORIAL_REQUEST_EXIT_INTRO_BATTLE);
    if (left->highlight == TUTORIAL_ANCHOR_BATTLE_RETREAT) TutorialPushKind(t, TUTORIAL_REQUEST_GO_HOME);
    bool finished = left->funnel_end != TUTORIAL_FUNNEL_END_NONE || t->index + 1 >= t->step_count[t->funnel];
    if (finished) {
        TutorialFinishFunnel(t, player);
        return;
    }
    t->index++;
    TutorialBeginStep(t, left);
    TutorialUpdateRestorePoint(t, player);
}

static bool TutorialIsLeadableScreen(TutorialSignal signal) {
    switch (signal) {
        case TUTORIAL_SIGNAL_MAIN_SCREEN:
        case TUTORIAL_SIGNAL_BATTLE_MAP:
        case TUTORIAL_SIGNAL_STORE:
        case TUTORIAL_SIGNAL_EDIT_FORMATION:
        case TUTORIAL_SIGNAL_CONSUME:
            return true;
        default:
            return false;
    }
}

static bool TutorialPlayerActsWhileWaiting(const TutorialStep *step, TutorialSignal screen) {
    if (screen == TUTORIAL_SIGNAL_BATTLE_MAP) return !TutorialIsLeadableScreen(step->signal);
    return !TutorialIsLeadableScreen(screen);
}

static bool TutorialPressMissed(const Tutorial *t, const TutorialFrame *frame) {
    const TutorialStep *pressed = &t->steps[t->funnel][t->press.step_index];
    const TutorialStep *step = TutorialCurrent(t);
    if (frame->signal != t->press.screen || t->event_seen) return false;
    if (step->signal == TUTORIAL_SIGNAL_ANY) return TutorialPackIdForAnchor(pressed->highlight) != NULL;
    return step->signal != frame->signal;
}

static void TutorialRepeatPressedStep(Tutorial *t, Player *player) {
    TraceLog(LOG_INFO, "Tutorial: the press of step %.1f did nothing", t->steps[t->funnel][t->press.step_index].step);
    t->index = t->press.step_index;
    t->missed_presses++;
    TutorialBeginStep(t, NULL);
    if (t->funnel == TUTORIAL_FUNNEL_MAIN) TutorialKeepRestorePoint(t, player, TutorialLastRestorePoint(t));
}

static void TutorialFollowPress(Tutorial *t, Player *player, const TutorialFrame *frame, float dt) {
    if (!t->press.unanswered || frame->dialog_open || frame->waiting_for_server) return;
    if (!TutorialPressMissed(t, frame)) {
        t->press.unanswered = false;
        t->missed_presses = 0;
        return;
    }
    t->press.age += dt;
    if (t->press.age >= TUTORIAL_PRESS_ANSWER_TIME) TutorialRepeatPressedStep(t, player);
}

static bool TutorialCanLeadFrom(TutorialSignal screen) {
    return TutorialIsLeadableScreen(screen) || screen == TUTORIAL_SIGNAL_BATTLE_MATCHMAKING;
}

static void TutorialPassGivenPack(Tutorial *t, Player *player) {
    t->pack_already_given = false;
    t->pending_pack = -1;
    int index = t->index;
    while (index < t->step_count[t->funnel] && !t->steps[t->funnel][index].restore_point) index++;
    if (index == t->step_count[t->funnel]) return;
    t->index = index;
    TutorialBeginStep(t, NULL);
    TutorialUpdateRestorePoint(t, player);
}

static bool TutorialPaused(const Tutorial *t, const TutorialFrame *frame) {
    return frame->pack_too_expensive || t->missed_presses >= TUTORIAL_MISSED_PRESS_LIMIT;
}

static void TutorialLeadToStepScreen(Tutorial *t, const TutorialStep *step, const TutorialFrame *frame) {
    if (t->press.unanswered || frame->dialog_open || frame->waiting_for_server || TutorialPaused(t, frame)) return;
    if (step->signal == frame->signal || !TutorialIsLeadableScreen(step->signal) || !TutorialCanLeadFrom(frame->signal))
        return;
    TutorialPush(t, (TutorialRequest){.kind = TUTORIAL_REQUEST_OPEN_SCREEN, .screen = step->signal});
}

static void TutorialHoldInput(Tutorial *t, bool player_acts, float dt) {
    t->input_held_time = player_acts ? 0.0f : t->input_held_time + dt;
    UiSetInputWindow(!player_acts && t->input_held_time < TUTORIAL_INPUT_HOLD_LIMIT, (Rectangle){0});
}

static bool TutorialStepIsSilent(const TutorialStep *step) {
    bool anchor_unsupported = step->highlight_required && step->highlight == TUTORIAL_ANCHOR_NONE;
    bool shows_nothing = !step->text[0] && !step->highlight_required;
    bool drag_without_event = step->drag_arrow && step->event == TUTORIAL_EVENT_NONE;
    return (shows_nothing && !drag_without_event) || anchor_unsupported ||
           step->action == TUTORIAL_ACTION_ABOUT_SCREEN || step->action == TUTORIAL_ACTION_UNSUPPORTED;
}

static bool TutorialEnterStep(Tutorial *t, Player *player, const TutorialStep *step) {
    t->entered = true;
    if (step->map_id[0] && step->signal == TUTORIAL_SIGNAL_BATTLE_MAP) {
        TutorialRequest request = {.kind = TUTORIAL_REQUEST_SELECT_MAP_NODE, .node = step->map_node};
        StrCopy(request.map_id, sizeof(request.map_id), step->map_id);
        TutorialPush(t, request);
    }
    if (step->action == TUTORIAL_ACTION_START_INTRO_BATTLE) TutorialPushKind(t, TUTORIAL_REQUEST_START_INTRO_BATTLE);
    if (step->action == TUTORIAL_ACTION_AWARD_GEM_PACK) TutorialPushKind(t, TUTORIAL_REQUEST_AWARD_GEM_PACK);
    if (step->action == TUTORIAL_ACTION_ABOUT_SCREEN) TutorialPushKind(t, TUTORIAL_REQUEST_SHOW_ABOUT);
    if (step->award_giant) {
        TutorialPushKind(t, TUTORIAL_REQUEST_AWARD_GIANT);
        TutorialAdvance(t, player);
        return false;
    }
    if (TutorialStepIsSilent(step)) {
        TutorialAdvance(t, player);
        return false;
    }
    return true;
}

static TutorialEvent TutorialEventUndoneBy(TutorialEvent event) {
    return event == TUTORIAL_EVENT_UNIT_DETAILS_SHOWING ? TUTORIAL_EVENT_UNIT_DETAILS_CLOSED : TUTORIAL_EVENT_NONE;
}

static void TutorialTakeEvents(Tutorial *t, const TutorialStep *step) {
    for (int i = 0; i < tutorial_hooks.event_count; i++) {
        TutorialEvent event = tutorial_hooks.events[i];
        if (event == TUTORIAL_EVENT_UNIT_PURCHASE_SUCCEEDED) t->pending_pack = -1;
        if (event == TUTORIAL_EVENT_PACK_ALREADY_GIVEN) t->pack_already_given = true;
        if (!step) continue;
        if (step->event == event) t->event_seen = true;
        if (step->event != TUTORIAL_EVENT_NONE && TutorialEventUndoneBy(step->event) == event) {
            t->event_seen = false;
            t->visible_time = 0.0f;
            t->guide_kept = false;
            t->press_armed = false;
        }
    }
    tutorial_hooks.event_count = 0;
}

static float TutorialEaseOutExpo(float t) {
    return t >= 1.0f ? 1.0f : 1.0f - powf(2.0f, -10.0f * fmaxf(t, 0.0f));
}

static float TutorialEaseOutCirc(float t) {
    float left = 1.0f - Clamp(t, 0.0f, 1.0f);
    return sqrtf(1.0f - left * left);
}

static float TutorialIntroDuration(const Tutorial *t, const TutorialStep *step) {
    bool slides_in = step->text[0] && !t->guide_kept;
    return slides_in ? GUIDE_SLIDE_IN_DELAY + GUIDE_SLIDE_IN_DURATION : 0.0f;
}

static float TutorialDimOpacity(const Tutorial *t) {
    return TUTORIAL_SCRIM_OPACITY * (t->dim_kept ? 1.0f : TutorialEaseOutExpo(t->visible_time / TUTORIAL_DIM_DURATION));
}

static float TutorialGlowOpacity(float time) {
    float phase = fmodf(time / TUTORIAL_GLOW_PULSE_DURATION, 2.0f);
    float eased = TutorialEaseOutExpo(phase < 1.0f ? phase : 2.0f - phase);
    return Lerp(TUTORIAL_GLOW_MIN_OPACITY, TUTORIAL_SCRIM_OPACITY, eased);
}

static float TutorialArrowOpacity(float time) {
    return 0.5f + 0.5f * sinf(time * TUTORIAL_ARROW_BLINK_SPEED);
}

static float TutorialDragProgress(float time) {
    float angle = fmodf(time * TUTORIAL_DRAG_SPEED, PI) - PI * 0.5f;
    return 0.5f + 0.5f * sinf(angle);
}

static void
TutorialPublishHooks(const Tutorial *t, const TutorialStep *step, const TutorialFrame *frame, bool drag_phase) {
    bool shown = step && t->visible;
    tutorial_hooks.running = t->active;
    tutorial_hooks.holds_navigation = !TutorialPaused(t, frame);
    tutorial_hooks.required = shown && step->highlight_required ? step->highlight : TUTORIAL_ANCHOR_NONE;
    tutorial_hooks.spotlight = shown ? step->highlight : TUTORIAL_ANCHOR_NONE;
    tutorial_hooks.dim_opacity = shown ? TutorialDimOpacity(t) : 0.0f;
    tutorial_hooks.glow_opacity = shown ? TutorialGlowOpacity(t->visible_time) : 0.0f;
    tutorial_hooks.hidden = step ? step->hidden : TUTORIAL_ANCHOR_NONE;
    tutorial_hooks.drag_rarity = drag_phase ? step->drag_rarity : TUTORIAL_NO_RARITY;
    tutorial_hooks.drag_giant = drag_phase && step->drag_giant;
    tutorial_hooks.scripted_pack = t->pending_pack >= 0 ? &t->packs[t->pending_pack] : NULL;
    tutorial_hooks.mock_store = step && step->mock_store;
}

static float TutorialWidthOffset(void) {
    return UiWidth() - TUTORIAL_DESIGN_WIDTH;
}

static Rectangle TutorialDesignRect(float x, float y, float w, float h, float side) {
    return (Rectangle){x + TutorialWidthOffset() * side, y, w, h};
}

static bool TutorialSideBar(TutorialTextBar bar) {
    return bar == TUTORIAL_TEXT_LEFT || bar == TUTORIAL_TEXT_RIGHT;
}

static Rectangle TutorialGuideArea(const Tutorial *t, const TutorialStep *step) {
    float size = UiHeight(), slack = UiWidth() - size;
    float slide =
        t->guide_kept ? 1.0f : TutorialEaseOutCirc((t->visible_time - GUIDE_SLIDE_IN_DELAY) / GUIDE_SLIDE_IN_DURATION);
    float from = step->guide_on_left ? -GUIDE_SLIDE_IN_OFFSET : GUIDE_SLIDE_IN_OFFSET;
    float to = step->guide_on_left ? 0.0f : 1.0f;
    return (Rectangle){slack * Lerp(from, to, slide), 0.0f, size, size};
}

static Rectangle TutorialGuideRect(const TutorialStep *step, Rectangle area) {
    static const float sizes[] = {0.5f, 0.6f, 0.7f};
    float size = area.height * sizes[step->guide_size];
    float x = step->guide_on_left ? area.x : area.x + area.width - size;
    return (Rectangle){x, area.y + area.height - size, size, size};
}

static GuiId TutorialGuideTexture(TutorialGuideMood mood) {
    static const GuiId textures[] = {
        GUI_FTUE_HOST, GUI_FTUE_HOST_CONTEMPLATIVE, GUI_FTUE_HOST_SATISFIED, GUI_FTUE_HOST_HAPPY
    };
    return textures[mood];
}

static float TutorialSpeechOpacity(const Tutorial *t) {
    if (t->guide_kept) return 1.0f;
    float elapsed = t->visible_time - GUIDE_FADE_IN_DELAY;
    return elapsed <= 0.0f ? 0.0f : TutorialEaseOutExpo(elapsed / GUIDE_FADE_IN_DURATION);
}

static bool TutorialTextShown(const Tutorial *t) {
    return t->guide_kept || t->visible_time >= GUIDE_SLIDE_IN_DELAY;
}

static void TutorialDrawContinue(const TutorialStep *step, Rectangle area, float opacity) {
    if (!step->continue_button) return;
    Rectangle button = HudFitRect(area, step->guide_on_left ? 0.01f : 0.99f, 0.99f, 1.0f, 0.1f, 3.5f);
    UiDrawTexture(GuiTex(GUI_BTN_GREY), button, Fade(WHITE, opacity));
    Font font = GuiFont(FNT_COOL);
    const char *text = LocGet("CONTINUE_BUTTON_1");
    float size = UiFitTextSize(font, text, GUIDE_CONTINUE_LABEL_SIZE, 1.0f, button.width);
    UiDrawTextCentered(font, text, button, size, Fade(GUIDE_CONTINUE_LABEL_COLOR, opacity));
}

static void TutorialDrawGuide(const Tutorial *t, const TutorialStep *step) {
    Rectangle area = TutorialGuideArea(t, step);
    float opacity = TutorialSpeechOpacity(t);
    Texture2D texture = GuiTex(TutorialGuideTexture(step->guide_mood));
    float src_width = step->guide_on_left ? (float)texture.width : -(float)texture.width;
    Rectangle src = {0.0f, 0.0f, src_width, (float)texture.height};
    DrawTexturePro(texture, src, TutorialGuideRect(step, area), (Vector2){0.0f, 0.0f}, 0.0f, Fade(WHITE, opacity));
    TutorialDrawContinue(step, area, opacity);
}

typedef struct {
    Rectangle background;
    float rotation;
    Rectangle label;
    float text_size;
} TutorialTextLayout;

static Rectangle TutorialTextLock(Rectangle bar, float aspect) {
    return HudFitRect(bar, 0.5f, 0.5f, 1.0f, 0.95f, aspect);
}

static TutorialTextLayout TutorialTextBarLayout(TutorialTextBar bar, bool guide_on_left) {
    float stretch = TutorialWidthOffset();
    float label_x = guide_on_left ? GUIDE_LABEL_X_WITH_GUIDE_ON_LEFT : GUIDE_LABEL_X_WITH_GUIDE_ON_RIGHT;
    switch (bar) {
        case TUTORIAL_TEXT_LEFT:
            return (TutorialTextLayout){
                .background = TutorialDesignRect(-304.0f, 126.0f, 936.0f, 468.0f, 0.0f),
                .rotation = 90.0f,
                .label = TutorialDesignRect(28.0f, 29.0f, 319.0f, 577.0f, 0.0f),
                .text_size = 23.0f,
            };
        case TUTORIAL_TEXT_RIGHT:
            return (TutorialTextLayout){
                .background = TutorialDesignRect(650.0f, 126.0f, 936.0f, 468.0f, 1.0f),
                .rotation = 90.0f,
                .label = TutorialDesignRect(934.0f, 29.0f, 319.0f, 577.0f, 1.0f),
                .text_size = 26.0f,
            };
        case TUTORIAL_TEXT_BOTTOM:
            return (TutorialTextLayout){
                .background = {-9.0f, 488.0f, 1299.0f + stretch, 433.0f},
                .label = HudFitRect(
                    TutorialTextLock((Rectangle){0.0f, 489.6f, UiWidth(), 432.0f}, 1.4f),
                    label_x,
                    0.1f,
                    0.75f,
                    0.5f,
                    0.0f
                ),
                .text_size = 23.6f,
            };
        case TUTORIAL_TEXT_TOP:
        default:
            return (TutorialTextLayout){
                .background = {-9.0f, 58.0f, 1299.0f + stretch, 433.0f},
                .label = HudFitRect(
                    TutorialTextLock((Rectangle){0.0f, 57.6f, UiWidth(), 432.0f}, 1.6f),
                    label_x,
                    -0.2f,
                    0.8f,
                    0.8f,
                    0.0f
                ),
                .text_size = 29.5f,
            };
    }
}

static Rectangle TutorialNextArrowRect(TutorialTextBar bar) {
    Rectangle lock = bar == TUTORIAL_TEXT_BOTTOM ? TutorialTextLock((Rectangle){0.0f, 489.6f, UiWidth(), 432.0f}, 1.4f)
                                                 : TutorialTextLock((Rectangle){0.0f, 57.6f, UiWidth(), 432.0f}, 1.6f);
    return bar == TUTORIAL_TEXT_BOTTOM ? HudFitRect(lock, 1.1f, 0.2f, 1.0f, 0.2f, 1.0f)
                                       : HudFitRect(lock, 1.0f, 0.8f, 1.0f, 0.2f, 1.0f);
}

static float TutorialFitTextSize(Font font, const char *text, Rectangle area, float size) {
    while (size > TUTORIAL_TEXT_MIN_SIZE &&
           HeroesRichLayout(font, text, area, size, TUTORIAL_TEXT_COLOR, false) > area.height)
        size -= 1.0f;
    return size;
}

typedef struct {
    GuiId texture;
    Rectangle design;
    float side;
} TutorialIconLayout;

static const TutorialIconLayout TUTORIAL_ICON_LAYOUTS[TUTORIAL_ICON_COUNT] = {
    [TUTORIAL_ICON_HEALTH_POWER_SPEED] = {GUI_FTUE_ICON_HEALTH_POWER_SPEED, {47.0f, 293.0f, 282.0f, 70.5f}, 0.0f},
    [TUTORIAL_ICON_HEALTH] = {GUI_FTUE_ICON_HEALTH, {930.0f, 259.0f, 145.0f, 145.0f}, 1.0f},
    [TUTORIAL_ICON_CRIT] = {GUI_FTUE_ICON_CRIT, {930.0f, 231.0f, 145.0f, 145.0f}, 1.0f},
    [TUTORIAL_ICON_FACTIONS] = {GUI_FTUE_ICON_FACTIONS, {83.0f, 275.0f, 209.28f, 109.0f}, 0.0f},
    [TUTORIAL_ICON_ENERGY] = {GUI_HUD_ENERGY, {377.0f, 582.0f, 83.0f, 83.0f}, 0.5f},
    [TUTORIAL_ICON_STAMINA] = {GUI_HUD_STAMINA, {377.0f, 582.0f, 83.0f, 83.0f}, 0.5f},
    [TUTORIAL_ICON_SPEEDS] = {GUI_FTUE_ICON_SPEEDS, {47.0f, 293.0f, 282.0f, 70.5f}, 0.0f},
    [TUTORIAL_ICON_STUN] = {GUI_FTUE_ICON_STUN, {185.0f, 288.0f, 145.0f, 145.0f}, 0.0f},
    [TUTORIAL_ICON_BATTLE] = {GUI_FTUE_ICON_BATTLE, {579.0f, 329.0f, 124.0f, 124.0f}, 0.5f},
    [TUTORIAL_ICON_GIANT] = {GUI_FTUE_ICON_GIANT, {569.0f, 310.0f, 145.0f, 145.0f}, 0.5f},
};

static Rectangle TutorialIconRect(const TutorialStep *step) {
    if (step->icon == TUTORIAL_ICON_NONE) return (Rectangle){0};
    const TutorialIconLayout *layout = &TUTORIAL_ICON_LAYOUTS[step->icon];
    Rectangle r = layout->design;
    return TutorialDesignRect(r.x, r.y, r.width, r.height, layout->side);
}

static void TutorialDrawIconAt(const TutorialStep *step, Rectangle rect, float opacity) {
    if (step->icon == TUTORIAL_ICON_NONE) return;
    UiDrawTexture(GuiTex(TUTORIAL_ICON_LAYOUTS[step->icon].texture), rect, Fade(WHITE, opacity));
}

static float TutorialTextHeight(Font font, const char *text, Rectangle area, float size) {
    return HeroesRichLayout(font, text, area, size, TUTORIAL_TEXT_COLOR, false) -
           size * (HEROES_RICH_LINE_HEIGHT - 1.0f);
}

static Rectangle TutorialTextBeside(Rectangle area, const Rectangle *avoid) {
    if (!avoid || !CheckCollisionRecs(area, *avoid)) return area;
    float left = area.x, right = area.x + area.width;
    if (avoid->x > left)
        right = fminf(right, avoid->x - TUTORIAL_TEXT_PADDING);
    else
        left = fmaxf(left, avoid->x + avoid->width + TUTORIAL_TEXT_PADDING);
    area.x = left;
    area.width = fmaxf(right - left, TUTORIAL_TEXT_MIN_SIZE);
    return area;
}

static Rectangle TutorialTextArea(const TutorialStep *step, const TutorialTextLayout *layout, Rectangle icon) {
    Rectangle area = layout->label;
    if (!TutorialSideBar(step->text_bar)) return area;
    Rectangle settled = {0.0f, 0.0f, UiHeight(), UiHeight()};
    float bottom = TutorialGuideRect(step, settled).y;
    if (icon.height > 0.0f) bottom = fminf(bottom, icon.y);
    area.height = fmaxf(bottom - area.y, TUTORIAL_TEXT_MIN_SIZE);
    return area;
}

static void TutorialDrawTextBackground(const TutorialTextLayout *layout, float opacity) {
    Texture2D texture = GuiTex(GUI_FTUE_CONTAINER);
    Rectangle bar = layout->background;
    Vector2 pivot = {bar.width * 0.5f, bar.height * 0.5f};
    DrawTexturePro(
        texture,
        (Rectangle){0.0f, 0.0f, (float)texture.width, (float)texture.height},
        (Rectangle){bar.x + pivot.x, bar.y + pivot.y, bar.width, bar.height},
        pivot,
        layout->rotation,
        Fade(WHITE, opacity)
    );
}

static void TutorialDrawText(const Tutorial *t, const TutorialStep *step, const Rectangle *avoid) {
    float opacity = TutorialSpeechOpacity(t);
    TutorialTextLayout layout = TutorialTextBarLayout(step->text_bar, step->guide_on_left);
    TutorialDrawTextBackground(&layout, opacity);
    Rectangle icon = TutorialIconRect(step);
    TutorialDrawIconAt(step, icon, opacity);
    if (step->highlight == TUTORIAL_ANCHOR_NONE && !TutorialSideBar(step->text_bar))
        UiDrawTexture(GuiTex(GUI_FTUE_ARROW_SMALL), TutorialNextArrowRect(step->text_bar), Fade(WHITE, opacity));
    if (!TutorialTextShown(t)) return;
    Font font = GuiFont(FNT_MENU);
    const char *text = LocGet(step->text);
    Rectangle area = TutorialTextBeside(TutorialTextArea(step, &layout, icon), avoid);
    float size = TutorialFitTextSize(font, text, area, layout.text_size);
    if (!TutorialSideBar(step->text_bar)) area.y += (area.height - TutorialTextHeight(font, text, area, size)) * 0.5f;
    HeroesDrawRich(font, text, area, size, Fade(TUTORIAL_TEXT_COLOR, opacity));
}

static bool TutorialDimsHud(TutorialAnchor highlight) {
    return highlight == TUTORIAL_ANCHOR_MAP_ENTER || highlight == TUTORIAL_ANCHOR_STORE_SOLDIER_CARD ||
           highlight == TUTORIAL_ANCHOR_STORE_CHAMPION_CARD || highlight == TUTORIAL_ANCHOR_PACK_RUNE;
}

static void TutorialDrawHudGlow(TutorialAnchor highlight) {
    if (highlight != TUTORIAL_ANCHOR_HUD_ENERGY && highlight != TUTORIAL_ANCHOR_HUD_STAMINA) return;
    TutorialDrawGlow(GUI_FTUE_GLOW_RESOURCE, HudResourceRect(highlight == TUTORIAL_ANCHOR_HUD_STAMINA));
}

static void TutorialDrawArrowAt(Vector2 tip, float rotation, float opacity) {
    Texture2D arrow = GuiTex(GUI_FTUE_ARROW);
    Rectangle src = {0.0f, 0.0f, (float)arrow.width, (float)arrow.height};
    Rectangle dst = {tip.x, tip.y, TUTORIAL_ARROW_SIZE, TUTORIAL_ARROW_SIZE};
    Vector2 origin = {TUTORIAL_ARROW_SIZE * 0.5f, TUTORIAL_ARROW_SIZE};
    DrawTexturePro(arrow, src, dst, origin, rotation, Fade(WHITE, opacity));
}

static void TutorialDrawArrow(const Tutorial *t, Rectangle rect, TutorialArrow direction) {
    if (direction == TUTORIAL_ARROW_HIDDEN) return;
    float opacity = TutorialArrowOpacity(t->visible_time);
    Vector2 center = {rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f};
    Vector2 below = {center.x, rect.y + rect.height};
    bool fits_above = rect.y >= TUTORIAL_ARROW_SIZE;
    if (direction == TUTORIAL_ARROW_RIGHT)
        TutorialDrawArrowAt((Vector2){rect.x, center.y}, TUTORIAL_ARROW_POINTS_RIGHT, opacity);
    else if (direction == TUTORIAL_ARROW_UP || !fits_above)
        TutorialDrawArrowAt(below, TUTORIAL_ARROW_POINTS_UP, opacity);
    else
        TutorialDrawArrowAt((Vector2){center.x, rect.y}, TUTORIAL_ARROW_POINTS_DOWN, opacity);
}

bool TutorialMarksUnit(const Tutorial *t, const TutorialFrame *frame, bool enemy, int slot) {
    const TutorialStep *step = TutorialCurrent(t);
    if (!step || !t->visible) return false;
    if (!enemy && (!frame->squad || PlayerSquadUnitAt(frame->squad, frame->squad->current_squad, slot) < 0))
        return false;
    switch (step->highlight_units) {
        case TUTORIAL_UNITS_PLAYER_FRONT_ROW:
            return !enemy && SquadSlotIsFront(slot);
        case TUTORIAL_UNITS_PLAYER_BACK_ROW:
            return !enemy && SquadSlotIsBack(slot);
        case TUTORIAL_UNITS_PLAYER_POSITION_1:
            return !enemy && SquadSlotReferencePosition(slot) == step->highlight_position - 1;
        case TUTORIAL_UNITS_ALL_ENEMIES:
            return enemy && frame->enemy && frame->enemy->present[slot];
        case TUTORIAL_UNITS_ENEMY_UNCOMMON:
        case TUTORIAL_UNITS_ENEMY_RARE: {
            if (!enemy || !frame->enemy || !frame->enemy->present[slot]) return false;
            Rarity wanted = step->highlight_units == TUTORIAL_UNITS_ENEMY_RARE ? RARITY_RARE : RARITY_UNCOMMON;
            Rarity strongest = TUTORIAL_NO_RARITY;
            for (int other = 0; other < SQUAD_SLOT_COUNT; other++)
                if (frame->enemy->present[other] && frame->enemy->chars[other].rarity > strongest)
                    strongest = frame->enemy->chars[other].rarity;
            bool any_wanted = false;
            for (int other = 0; other < SQUAD_SLOT_COUNT; other++)
                any_wanted |= frame->enemy->present[other] && frame->enemy->chars[other].rarity == wanted;
            return frame->enemy->chars[slot].rarity == (any_wanted ? wanted : strongest);
        }
        case TUTORIAL_UNITS_NONE:
        default:
            return false;
    }
}

static void TutorialDrawDragHand(const Tutorial *t, TutorialAnchor from, TutorialAnchor to) {
    Rectangle source, target;
    if (!TutorialAnchorRect(from, &source) || !TutorialAnchorRect(to, &target)) return;
    Vector2 a = {source.x + source.width * 0.5f, source.y + source.height * 0.5f};
    Vector2 b = {target.x + target.width * 0.5f, target.y + target.height * 0.5f};
    Vector2 at = Vector2Lerp(a, b, TutorialDragProgress(t->time));
    Vector2 fingertip = Vector2Scale(TUTORIAL_HAND_FINGERTIP, TUTORIAL_HAND_SIZE);
    Rectangle hand = {at.x - fingertip.x, at.y - fingertip.y, TUTORIAL_HAND_SIZE, TUTORIAL_HAND_SIZE};
    UiDrawTexture(GuiTex(GUI_FTUE_HAND), hand, WHITE);
}

static bool TutorialTapped(Tutorial *t, Rectangle area) {
    Vector2 pointer = UiPointer();
    bool inside = CheckCollisionPointRec(pointer, area);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) t->press_armed = inside;
    if (!IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return false;
    bool tapped = t->press_armed && inside;
    t->press_armed = false;
    return tapped;
}

static void TutorialDrawSpeech(const Tutorial *t, const TutorialStep *step, const Rectangle *avoid) {
    TutorialDrawText(t, step, avoid);
    TutorialDrawGuide(t, step);
}

static void TutorialDrawSpeechAround(const Tutorial *t, const TutorialStep *step, Rectangle hole) {
    float w = UiWidth(), h = UiHeight(), scale = UiScale();
    Rectangle strips[] = {
        {0.0f, 0.0f, w, hole.y},
        {0.0f, hole.y + hole.height, w, h - hole.y - hole.height},
        {0.0f, hole.y, hole.x, hole.height},
        {hole.x + hole.width, hole.y, w - hole.x - hole.width, hole.height},
    };
    for (int i = 0; i < (int)(sizeof(strips) / sizeof(strips[0])); i++) {
        Rectangle strip = strips[i];
        if (strip.width <= 0.0f || strip.height <= 0.0f) continue;
        BeginScissorMode(
            (int)(strip.x * scale),
            (int)(strip.y * scale),
            (int)ceilf(strip.width * scale),
            (int)ceilf(strip.height * scale)
        );
        TutorialDrawSpeech(t, step, &hole);
        EndScissorMode();
    }
}

void TutorialDraw(Tutorial *t, Player *player, const TutorialFrame *frame, float dt) {
    t->time += dt;
    const TutorialStep *step = TutorialCurrent(t);
    if (step && t->button_window_open && TutorialTapped(t, UiRoot())) {
        TutorialPress press = {.unanswered = true, .step_index = t->index, .screen = t->button_screen};
        TutorialAdvance(t, player);
        t->press = press;
        step = TutorialCurrent(t);
    }
    t->button_window_open = false;
    TutorialTakeEvents(t, step);
    if (step) {
        if (t->pack_already_given) TutorialPassGivenPack(t, player);
        TutorialFollowPress(t, player, frame, dt);
        step = TutorialCurrent(t);
    }
    if (!step) {
        TutorialPublishHooks(t, NULL, frame, false);
        UiSetInputWindow(false, (Rectangle){0});
        return;
    }

    bool interrupted = frame->dialog_open || TutorialPaused(t, frame);
    bool signal_matches = !interrupted && (step->signal == TUTORIAL_SIGNAL_ANY || step->signal == frame->signal);
    bool event_ready = step->event == TUTORIAL_EVENT_NONE || t->event_seen;
    bool drag_phase = signal_matches && step->drag_arrow && !event_ready;
    t->visible = signal_matches && event_ready;
    if (t->visible && !t->entered && !TutorialEnterStep(t, player, step)) {
        TutorialPublishHooks(t, TutorialCurrent(t), frame, false);
        UiSetInputWindow(false, (Rectangle){0});
        return;
    }
    if (t->visible) t->visible_time += dt;
    int buy_pack = TutorialPackForAnchor(t, step->highlight);
    if (buy_pack >= 0) t->pending_pack = buy_pack;
    TutorialPublishHooks(t, step, frame, drag_phase);

    if (drag_phase) {
        TutorialAnchor from = TUTORIAL_ANCHOR_HEROES_DRAG_SOURCE, to = TUTORIAL_ANCHOR_HEROES_DRAG_TARGET;
        if (frame->signal == TUTORIAL_SIGNAL_CONSUME) {
            from = TUTORIAL_ANCHOR_CONSUME_DRAG_SOURCE;
            to = TUTORIAL_ANCHOR_CONSUME_DRAG_TARGET;
        }
        TutorialDrawDragHand(t, from, to);
        UiSetInputWindow(false, (Rectangle){0});
        return;
    }
    if (!t->visible) {
        TutorialLeadToStepScreen(t, step, frame);
        TutorialHoldInput(t, interrupted || TutorialPlayerActsWhileWaiting(step, frame->signal), dt);
        return;
    }

    Rectangle target = {0};
    bool has_target = TutorialAnchorRect(step->highlight, &target);
    if (TutorialShowsScrim(step)) DrawRectangleRec(UiRoot(), Fade(BLACK, TUTORIAL_SCRIM_OPACITY));
    if (TutorialDimsHud(step->highlight)) HudDrawDim(TutorialDimOpacity(t));
    TutorialDrawHudGlow(step->highlight);
    bool pressable = has_target && step->highlight_required;
    if (step->text[0] && pressable)
        TutorialDrawSpeechAround(t, step, target);
    else if (step->text[0])
        TutorialDrawSpeech(t, step, NULL);
    bool settled = t->visible_time >= TutorialIntroDuration(t, step) && !TutorialAnchorLocked(step->highlight);
    if (has_target && settled) TutorialDrawArrow(t, target, step->arrow);
    if (step->highlight_required) {
        t->button_window_open = settled && has_target;
        t->button_screen = frame->signal;
        if (t->button_window_open)
            UiAimInputAt(target);
        else
            TutorialHoldInput(t, false, has_target ? 0.0f : dt);
        return;
    }
    UiSetInputWindow(true, (Rectangle){0});
    if (settled && TutorialTapped(t, UiRoot())) TutorialAdvance(t, player);
}
