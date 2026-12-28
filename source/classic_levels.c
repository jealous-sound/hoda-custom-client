#define CLASSIC_LEVELS_PATH "data/classic_levels.json"
#define CLASSIC_LEVELS_VERSION 1
#define CLASSIC_LEVEL_REWARD_CAPACITY 16

typedef struct {
    int level;
    PvpReward reward;
} ClassicLevelReward;

typedef struct {
    bool loaded;
    int xp_to_finish_level[PLAYER_MAX_LEVEL - 1];
    int gold_per_level;
    ClassicLevelReward rewards[CLASSIC_LEVEL_REWARD_CAPACITY];
    int reward_count;
} ClassicLevels;

static ClassicLevels classic_levels;

static void ClassicLevelsParseXp(ClassicLevels *levels, const cJSON *json) {
    if (cJSON_GetArraySize(json) != PLAYER_MAX_LEVEL - 1)
        TraceLog(LOG_FATAL, "Classic levels: want the XP of %d levels", PLAYER_MAX_LEVEL - 1);
    int finished = 0, previous = 0;
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, json) {
        if (!cJSON_IsNumber(item) || item->valueint <= previous)
            TraceLog(LOG_FATAL, "Classic levels: level %d needs more XP than the level before", finished + 1);
        previous = levels->xp_to_finish_level[finished++] = item->valueint;
    }
}

static void ClassicLevelsParseRewards(ClassicLevels *levels, const cJSON *json) {
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, json) {
        if (levels->reward_count == CLASSIC_LEVEL_REWARD_CAPACITY)
            TraceLog(LOG_FATAL, "Classic levels: too many rewards");
        ClassicLevelReward *reward = &levels->rewards[levels->reward_count++];
        *reward = (ClassicLevelReward){JsonInt(item, "level"), PvpRewardParse(item)};
        for (int i = 0; i < reward->reward.prize_count; i++)
            if (reward->reward.prizes[i].kind != PVP_PRIZE_VOUCHER)
                TraceLog(LOG_FATAL, "Classic levels: level %d grants something other than a voucher", reward->level);
    }
}

static const ClassicLevels *ClassicLevelsCatalog(void) {
    if (classic_levels.loaded) return &classic_levels;
    cJSON *root = JsonLoadFile(CLASSIC_LEVELS_PATH);
    if (!root || JsonInt(root, "version") != CLASSIC_LEVELS_VERSION)
        TraceLog(
            LOG_FATAL, "Classic levels: %s is missing or not version %d", CLASSIC_LEVELS_PATH, CLASSIC_LEVELS_VERSION
        );
    classic_levels = (ClassicLevels){.loaded = true, .gold_per_level = JsonInt(root, "gold_per_level")};
    ClassicLevelsParseXp(&classic_levels, cJSON_GetObjectItemCaseSensitive(root, "xp_to_finish_level"));
    ClassicLevelsParseRewards(&classic_levels, cJSON_GetObjectItemCaseSensitive(root, "level_rewards"));
    cJSON_Delete(root);
    return &classic_levels;
}

int ClassicXpToFinishLevel(int level) {
    if (level <= 0) return 0;
    int last_finished = PLAYER_MAX_LEVEL - 1;
    return ClassicLevelsCatalog()->xp_to_finish_level[(level < last_finished ? level : last_finished) - 1];
}

PvpPayout ClassicLevelPayout(int level_before, int level_after) {
    const ClassicLevels *levels = ClassicLevelsCatalog();
    PvpPayout payout = {0};
    for (int level = level_before + 1; level <= level_after; level++) payout.gold += level * levels->gold_per_level;
    for (int i = 0; i < levels->reward_count; i++)
        if (levels->rewards[i].level > level_before && levels->rewards[i].level <= level_after)
            PvpPayoutAdd(&payout, &levels->rewards[i].reward);
    return payout;
}
