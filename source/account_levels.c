#define ACCOUNT_LEVELS_PATH "data/account_levels.json"
#define ACCOUNT_LEVELS_VERSION 1
#define ACCOUNT_LEVEL_REWARD_CAPACITY 16
#define ACCOUNT_REFILL_STEP_CAPACITY 16
#define RELEASED_CURVE_SQUARE 5
#define RELEASED_CURVE_LINEAR 15
#define RELEASED_CURVE_LEVELS_PER_RANK 10

typedef struct {
    int level;
    PvpReward reward;
} AccountLevelReward;

typedef struct {
    int gems[ACCOUNT_REFILL_STEP_CAPACITY];
    int count;
} AccountRefillPrices;

typedef struct {
    bool loaded;
    int xp_to_finish_level[PLAYER_MAX_LEVEL - 1];
    int gold_per_level;
    AccountLevelReward rewards[ACCOUNT_LEVEL_REWARD_CAPACITY];
    int reward_count;
    AccountRefillPrices refills[PLAYER_REFILL_COUNT];
} AccountLevels;

static const char *const ACCOUNT_REFILL_IDS[PLAYER_REFILL_COUNT] = {
    [PLAYER_REFILL_ENERGY] = "energy",
    [PLAYER_REFILL_STAMINA] = "stamina",
};

static AccountLevels account_levels;

static void AccountLevelsParseXp(AccountLevels *levels, const cJSON *json) {
    if (cJSON_GetArraySize(json) != PLAYER_MAX_LEVEL - 1)
        TraceLog(LOG_FATAL, "Levels: want the XP of %d levels", PLAYER_MAX_LEVEL - 1);
    int finished = 0, previous = 0;
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, json) {
        if (!cJSON_IsNumber(item) || item->valueint <= previous)
            TraceLog(LOG_FATAL, "Levels: level %d needs more XP than the level before", finished + 1);
        previous = levels->xp_to_finish_level[finished++] = item->valueint;
    }
}

static void AccountLevelsParseRewards(AccountLevels *levels, const cJSON *json) {
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, json) {
        if (levels->reward_count == ACCOUNT_LEVEL_REWARD_CAPACITY) TraceLog(LOG_FATAL, "Levels: too many rewards");
        AccountLevelReward *reward = &levels->rewards[levels->reward_count++];
        *reward = (AccountLevelReward){JsonInt(item, "level"), PvpRewardParse(item)};
        for (int i = 0; i < reward->reward.prize_count; i++)
            if (reward->reward.prizes[i].kind != PVP_PRIZE_VOUCHER)
                TraceLog(LOG_FATAL, "Levels: level %d grants something other than a voucher", reward->level);
    }
}

static void AccountLevelsParseRefills(AccountRefillPrices *prices, const cJSON *json, const char *id) {
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, json) {
        if (prices->count == ACCOUNT_REFILL_STEP_CAPACITY) TraceLog(LOG_FATAL, "Levels: too many %s prices", id);
        prices->gems[prices->count++] = item->valueint;
    }
    if (prices->count == 0) TraceLog(LOG_FATAL, "Levels: no %s refill price", id);
}

static const AccountLevels *AccountLevelsCatalog(void) {
    if (account_levels.loaded) return &account_levels;
    cJSON *root = JsonLoadFile(ACCOUNT_LEVELS_PATH);
    if (!root || JsonInt(root, "version") != ACCOUNT_LEVELS_VERSION)
        TraceLog(LOG_FATAL, "Levels: %s is missing or not version %d", ACCOUNT_LEVELS_PATH, ACCOUNT_LEVELS_VERSION);
    account_levels = (AccountLevels){.loaded = true, .gold_per_level = JsonInt(root, "gold_per_level")};
    AccountLevelsParseXp(&account_levels, cJSON_GetObjectItemCaseSensitive(root, "xp_to_finish_level"));
    AccountLevelsParseRewards(&account_levels, cJSON_GetObjectItemCaseSensitive(root, "level_rewards"));
    const cJSON *refills = cJSON_GetObjectItemCaseSensitive(root, "refill_gems");
    for (int kind = 0; kind < PLAYER_REFILL_COUNT; kind++) {
        const char *id = ACCOUNT_REFILL_IDS[kind];
        AccountLevelsParseRefills(&account_levels.refills[kind], cJSON_GetObjectItemCaseSensitive(refills, id), id);
    }
    cJSON_Delete(root);
    return &account_levels;
}

int AccountXpToReachLevel(int level) {
    level = Clamp(level, 1, PLAYER_MAX_LEVEL);
    return level == 1 ? 0 : AccountLevelsCatalog()->xp_to_finish_level[level - 2];
}

int AccountLevelForXp(int experience) {
    int level = 1;
    while (level < PLAYER_MAX_LEVEL && experience >= AccountXpToReachLevel(level + 1)) level++;
    return level;
}

PvpPayout AccountLevelPayout(int level_before, int level_after) {
    const AccountLevels *levels = AccountLevelsCatalog();
    PvpPayout payout = {0};
    for (int level = level_before + 1; level <= level_after; level++) payout.gold += level * levels->gold_per_level;
    for (int i = 0; i < levels->reward_count; i++)
        if (levels->rewards[i].level > level_before && levels->rewards[i].level <= level_after)
            PvpPayoutAdd(&payout, &levels->rewards[i].reward);
    return payout;
}

int AccountRefillGemCost(PlayerRefillKind kind, int refills_today) {
    const AccountRefillPrices *prices = &AccountLevelsCatalog()->refills[kind];
    int step = Clamp(refills_today, 0, prices->count - 1);
    return prices->gems[step];
}

static long long ReleasedCurveXpToReach(long long level) {
    return level <= 1 ? 0 : RELEASED_CURVE_SQUARE * (level - 1) * (level - 1) + RELEASED_CURVE_LINEAR * (level - 1);
}

static int ReleasedCurveLevel(int experience) {
    int level = 1;
    while (ReleasedCurveXpToReach(level + 1) <= experience) level++;
    return level;
}

static int AccountXpAtSameProgress(int released, long long released_low, long long released_high, int low, int high) {
    return low + (int)((released - released_low) * (high - low) / (released_high - released_low));
}

int AccountXpFromReleasedCurve(int released) {
    int level = ReleasedCurveLevel(released);
    if (level < PLAYER_MAX_LEVEL)
        return AccountXpAtSameProgress(
            released,
            ReleasedCurveXpToReach(level),
            ReleasedCurveXpToReach(level + 1),
            AccountXpToReachLevel(level),
            AccountXpToReachLevel(level + 1)
        );
    int rank = level / RELEASED_CURVE_LEVELS_PER_RANK;
    return AccountXpAtSameProgress(
        released,
        ReleasedCurveXpToReach(rank * RELEASED_CURVE_LEVELS_PER_RANK),
        ReleasedCurveXpToReach((rank + 1) * RELEASED_CURVE_LEVELS_PER_RANK),
        RenownXpToReachRank(rank),
        RenownXpToReachRank(rank + 1)
    );
}
