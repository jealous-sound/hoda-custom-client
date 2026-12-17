#define GUILD_BOSS_RULES_PATH "data/guild_boss.json"
#define GUILD_BOSS_RULES_VERSION 1
#define GUILD_BOSS_CAPACITY 8
#define GUILD_BOSS_REWARD_CAPACITY 10
#define GUILD_BOSS_UNIT_CAP 48
#define GUILD_BOSS_TIER TIER_IV
#define GUILD_BOSS_MODE "guild_boss"
#define GUILD_BOSS_NUMBER_TEXT 32
#define GUILD_BOSS_PERCENT 100
#define GUILD_BOSS_THOUSAND 1000LL
#define GUILD_BOSS_MILLION 1000000LL

typedef struct {
    long long threshold;
    PvpReward reward;
} GuildBossReward;

typedef struct {
    char unit[GUILD_BOSS_UNIT_CAP];
    int level;
    RenownBattleBonus renown;
    BattleGameChanger favoured;
} GuildBossDef;

typedef struct {
    bool loaded;
    int attacks_per_day;
    long long member_share;
    int member_cap_pct;
    GuildBossDef bosses[GUILD_BOSS_CAPACITY];
    int boss_count;
    GuildBossReward milestones[GUILD_BOSS_REWARD_CAPACITY];
    int milestone_count;
    GuildBossReward tiers[GUILD_BOSS_REWARD_CAPACITY];
    int tier_count;
} GuildBossRules;

static GuildBossRules guild_boss_rules;

static int GuildBossRewardsParse(GuildBossReward *out, const cJSON *json, const char *threshold_field) {
    int count = 0;
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, json) {
        if (count == GUILD_BOSS_REWARD_CAPACITY) TraceLog(LOG_FATAL, "GuildBoss: too many rewards");
        const cJSON *threshold = cJSON_GetObjectItemCaseSensitive(item, threshold_field);
        out[count].threshold = cJSON_IsNumber(threshold) ? (long long)threshold->valuedouble : 0;
        out[count].reward = PvpRewardParse(item);
        count++;
    }
    return count;
}

static void GuildBossParse(GuildBossDef *boss, const cJSON *json) {
    StrCopy(boss->unit, sizeof(boss->unit), JsonStr(json, "unit"));
    boss->level = JsonInt(json, "level");
    boss->renown =
        (RenownBattleBonus){.power_pct = JsonInt(json, "power_pct"), .health_pct = JsonInt(json, "health_pct")};
    const cJSON *favoured = cJSON_GetObjectItemCaseSensitive(json, "favoured");
    StrCopy(boss->favoured.text_key, sizeof(boss->favoured.text_key), JsonStr(favoured, "text_key"));
    const cJSON *effect = NULL;
    cJSON_ArrayForEach(effect, cJSON_GetObjectItemCaseSensitive(favoured, "effects")) {
        if (boss->favoured.effect_count == BATTLE_CHANGER_MAX_EFFECTS)
            TraceLog(LOG_FATAL, "GuildBoss: %s has too many favoured effects", boss->unit);
        BattleChangerEffectLoad(&boss->favoured.effects[boss->favoured.effect_count++], effect);
    }
}

const GuildBossRules *GuildBossRulesEnsure(void) {
    GuildBossRules *rules = &guild_boss_rules;
    if (rules->loaded) return rules;
    if (!FileExists(GUILD_BOSS_RULES_PATH)) return NULL;
    cJSON *root = JsonLoadFile(GUILD_BOSS_RULES_PATH);
    if (JsonInt(root, "version") != GUILD_BOSS_RULES_VERSION) {
        TraceLog(LOG_WARNING, "GuildBoss: %s has another version", GUILD_BOSS_RULES_PATH);
        cJSON_Delete(root);
        return NULL;
    }
    rules->attacks_per_day = JsonInt(root, "attacks_per_day");
    const cJSON *share = cJSON_GetObjectItemCaseSensitive(root, "member_share");
    rules->member_share = cJSON_IsNumber(share) ? (long long)share->valuedouble : 0;
    rules->member_cap_pct = JsonInt(root, "member_cap_pct");
    const cJSON *boss = NULL;
    cJSON_ArrayForEach(boss, cJSON_GetObjectItemCaseSensitive(root, "bosses")) {
        if (rules->boss_count == GUILD_BOSS_CAPACITY) TraceLog(LOG_FATAL, "GuildBoss: too many bosses");
        GuildBossParse(&rules->bosses[rules->boss_count++], boss);
    }
    rules->milestone_count =
        GuildBossRewardsParse(rules->milestones, cJSON_GetObjectItemCaseSensitive(root, "milestones"), "damage");
    rules->tier_count =
        GuildBossRewardsParse(rules->tiers, cJSON_GetObjectItemCaseSensitive(root, "tiers"), "health_pct");
    cJSON_Delete(root);
    if (rules->boss_count == 0) TraceLog(LOG_FATAL, "GuildBoss: %s has no bosses", GUILD_BOSS_RULES_PATH);
    rules->loaded = true;
    return rules;
}

const GuildBossDef *GuildBossAt(int index) {
    const GuildBossRules *rules = GuildBossRulesEnsure();
    if (!rules || index < 0 || index >= rules->boss_count) return NULL;
    return &rules->bosses[index];
}

bool GuildBossRoster(BattleRoster *roster, const GuildBossDef *boss) {
    memset(roster, 0, sizeof(*roster));
    cJSON *catalog_root = CharacterCatalogAddCustomHeroes(JsonLoadFile(PVP_CATALOG_PATH));
    cJSON *def = CatalogFindCharacter(cJSON_GetObjectItemCaseSensitive(catalog_root, "characters"), boss->unit);
    if (def) {
        Character *ch = &roster->chars[SQUAD_SLOT_LARGE];
        CharacterParse(def, ch, &roster->abilities[SQUAD_SLOT_LARGE]);
        ch->tier = GUILD_BOSS_TIER;
        ch->level = boss->level;
        roster->present[SQUAD_SLOT_LARGE] = true;
    }
    cJSON_Delete(catalog_root);
    roster->renown = boss->renown;
    roster->game_changer = boss->favoured.effect_count > 0 ? &boss->favoured : NULL;
    return def != NULL;
}

typedef struct {
    long long health;
    long long left;
    long long counted_before;
    long long member_cap;
} GuildBossFight;

long long GuildBossFightCounted(const GuildBossFight *f, long long damage) {
    long long before = f->counted_before < f->member_cap ? f->counted_before : f->member_cap;
    long long after = f->counted_before + damage < f->member_cap ? f->counted_before + damage : f->member_cap;
    return after - before;
}

long long GuildBossFightLeftAfter(const GuildBossFight *f, long long damage) {
    long long left = f->left - GuildBossFightCounted(f, damage);
    return left > 0 ? left : 0;
}

bool GuildBossFightSlays(const GuildBossFight *f, long long damage) {
    return f->left > 0 && GuildBossFightLeftAfter(f, damage) == 0;
}

float GuildBossFightLeftPct(const GuildBossFight *f, long long left) {
    return f->health > 0 ? (float)((double)left / (double)f->health) : 0.0f;
}

void GuildBossGrouped(char *out, size_t size, long long value) {
    char digits[32];
    snprintf(digits, sizeof(digits), "%lld", value < 0 ? -value : value);
    int length = (int)strlen(digits), at = 0;
    if (value < 0 && at + 1 < (int)size) out[at++] = '-';
    for (int i = 0; i < length && at + 1 < (int)size; i++) {
        if (i > 0 && (length - i) % 3 == 0 && at + 2 < (int)size) out[at++] = ',';
        out[at++] = digits[i];
    }
    out[at] = '\0';
}

#define GUILD_BOSS_COMPACT_TENTHS 10LL
#define GUILD_BOSS_COMPACT_FROM 10000LL

static void GuildBossCompactUnit(char *out, size_t size, long long tenths, const char *key) {
    char amount[GUILD_BOSS_NUMBER_TEXT];
    if (tenths % GUILD_BOSS_COMPACT_TENTHS == 0)
        snprintf(amount, sizeof(amount), "%lld", tenths / GUILD_BOSS_COMPACT_TENTHS);
    else
        snprintf(
            amount, sizeof(amount), "%lld.%lld", tenths / GUILD_BOSS_COMPACT_TENTHS, tenths % GUILD_BOSS_COMPACT_TENTHS
        );
    const char *args[] = {amount};
    LocFormatArgs(out, size, key, args, 1);
}

static long long GuildBossTenths(long long value, long long unit) {
    long long tenth = unit / GUILD_BOSS_COMPACT_TENTHS;
    return (value + tenth / 2) / tenth;
}

void GuildBossCompact(char *out, size_t size, long long value) {
    long long thousands = GuildBossTenths(value, GUILD_BOSS_THOUSAND);
    if (value < GUILD_BOSS_COMPACT_FROM)
        GuildBossGrouped(out, size, value);
    else if (thousands < GUILD_BOSS_THOUSAND * GUILD_BOSS_COMPACT_TENTHS)
        GuildBossCompactUnit(out, size, thousands, "NUMBER_FORMAT_THOUSANDS");
    else
        GuildBossCompactUnit(out, size, GuildBossTenths(value, GUILD_BOSS_MILLION), "NUMBER_FORMAT_MILLIONS");
}
