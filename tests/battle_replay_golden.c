#define main hod_game_main
#include "../source/main.c"
#undef main

#define GOLDEN_DEFAULT_DIR "tests/golden"
#define GOLDEN_REPLAYS_FILE "battle_replays.json"
#define GOLDEN_RECIPES_FILE "battle_recipes.json"
#define GOLDEN_RNG_SEED 0x5EEDB417u
#define GOLDEN_HERO_APPEARANCES 2
#define GOLDEN_CHARACTER_CAPACITY 1024
#define GOLDEN_CHANGER_CAPACITY 96
#define GOLDEN_EMPTY_SLOT_PCT 10
#define GOLDEN_GIANT_PCT 50
#define GOLDEN_ASCENDED_PCT 15
#define GOLDEN_GEAR_SLOT_PCT 35
#define GOLDEN_CHANGER_PCT 30
#define GOLDEN_STANDARD_SLOTS 4
#define GOLDEN_CONSUME_XP_JITTER 9
#define GOLDEN_CAMPAIGN_RANDOM_NODES 1
#define GOLDEN_NEXUS_BATTLES 24
#define GOLDEN_PVP_BATTLES 24
#define GOLDEN_PVP_OPPONENTS 40
#define GOLDEN_PVP_CYCLES 24
#define GOLDEN_FIRST_NOW 1767225600LL
#define GOLDEN_BUFFED_BATTLES 4
#define GOLDEN_NOW_SPAN (86400LL * 400)
#define GOLDEN_FORTIFIED_BATTLES 32
#define GOLDEN_FORTIFY_SLOT_PCT 60
#define GOLDEN_BUDGETED_BATTLES 96
#define GOLDEN_BUDGETED_FORTIFIED_BATTLES 32
#define GOLDEN_DUEL_BATTLES 16
#define GOLDEN_BUDGETED_DUEL_BATTLES 32
#define GOLDEN_RENOWN_BATTLES 18
#define GOLDEN_BUDGETED_RENOWN_BATTLES 18
#define GOLDEN_GUILD_BOSS_BATTLES_PER_BOSS 4
#define GOLDEN_GUILD_BOSS_TALENT_BATTLES 20
#define GOLDEN_TALENT_BATTLES 100
#define GOLDEN_BUDGETED_TALENT_BATTLES 60
#define GOLDEN_TALENT_ATTEMPTS 400
#define GOLDEN_TALENT_MAIN_TREE_POINTS 20
#define GOLDEN_RENOWN_SIDE_CYCLE 3
#define GOLDEN_RENOWN_MAX_PCT 10
#define GOLDEN_RENOWN_MAX_CRIT_PERMILLE 25
#define GOLDEN_BATTLES_SECTION "battles"
#define GOLDEN_USAGE "usage: battle_replay_golden [--check | --trace BATTLE] [DIR]"
#define GOLDEN_COUNT(array) ((int)(sizeof(array) / sizeof((array)[0])))

static const char *const GOLDEN_BATTLE_INPUTS[] = {
    "name", "seed", "player", "enemy", "changer", "stat_budget", "stat_talents_only"
};

typedef struct {
    char id[64];
    bool giant;
    bool consumable;
    bool trimmed;
    unsigned faction_mask;
    bool has_tier[TIER_COUNT];
    int max_level[TIER_COUNT];
    const ConsumeXpTable *consume_table;
    int uses;
} GoldenCharacter;

typedef struct {
    unsigned rng;
    const cJSON *catalog;
    GoldenCharacter characters[GOLDEN_CHARACTER_CAPACITY];
    int character_count;
    BattleGameChanger changers[GOLDEN_CHANGER_CAPACITY];
    int changer_count;
    bool trimmed_lead;
    cJSON *battles;
} Golden;

typedef struct {
    const char *name;
    const cJSON *entries;
} GoldenSection;

static unsigned GoldenRand(Golden *g) {
    unsigned x = g->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return g->rng = x;
}

static int GoldenRange(Golden *g, int lo, int hi) {
    return lo + (int)(GoldenRand(g) % (unsigned)(hi - lo + 1));
}

static bool GoldenChance(Golden *g, int pct) {
    return GoldenRange(g, 1, 100) <= pct;
}

static const ConsumeProfile *GoldenConsumeProfile(const Character *ch) {
    ConsumeCatalogEnsure();
    for (int i = 0; i < consume_catalog.profile_count; i++)
        if (!strcmp(consume_catalog.profiles[i].id, CharacterDataId(ch))) return &consume_catalog.profiles[i];
    return NULL;
}

static void GoldenLoadCharacters(Golden *g) {
    static Character ch;
    static Ability ability;
    const cJSON *row = NULL;
    cJSON_ArrayForEach(row, g->catalog) {
        CharacterParse(row, &ch, &ability);
        bool any_tier = false;
        for (int t = 0; t < TIER_COUNT; t++) any_tier |= ch.has_tier[t];
        if (!any_tier || g->character_count == GOLDEN_CHARACTER_CAPACITY) continue;
        GoldenCharacter *entry = &g->characters[g->character_count++];
        StrCopy(entry->id, sizeof(entry->id), ch.id);
        entry->giant = ch.giant;
        entry->trimmed = StatBudgetHeroPct(StatBudgetEnsure(), ch.id) != STAT_BUDGET_NEUTRAL_HERO_PCT;
        entry->faction_mask = SimFactionMask(ch.faction);
        for (int t = 0; t < TIER_COUNT; t++) {
            entry->has_tier[t] = ch.has_tier[t];
            entry->max_level[t] = ch.stats[t].max_level > 0 ? ch.stats[t].max_level : 1;
        }
        const ConsumeProfile *profile = GoldenConsumeProfile(&ch);
        entry->consumable = profile != NULL;
        if (profile) entry->consume_table = profile->consume_table;
    }
}

static void GoldenLoadChangers(Golden *g) {
    cJSON *root = JsonLoadFile(NEXUS_GAME_CHANGERS_PATH);
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, root) {
        if (g->changer_count == GOLDEN_CHANGER_CAPACITY) break;
        BattleGameChanger *changer = &g->changers[g->changer_count++];
        memset(changer, 0, sizeof(*changer));
        const cJSON *effect = NULL;
        cJSON_ArrayForEach(effect, cJSON_GetObjectItemCaseSensitive(item, "effects")) {
            if (changer->effect_count < BATTLE_CHANGER_MAX_EFFECTS)
                BattleChangerEffectLoad(&changer->effects[changer->effect_count++], effect);
        }
    }
    cJSON_Delete(root);
    const PvpEventRules *events = &PvpTableEnsure()->events;
    for (int i = 0; i < events->catalog_count && g->changer_count < GOLDEN_CHANGER_CAPACITY; i++)
        if (!events->catalog[i].rules.active) g->changers[g->changer_count++] = events->catalog[i].changer;
    for (int i = 0; i < events->guild_catalog_count && g->changer_count < GOLDEN_CHANGER_CAPACITY; i++)
        g->changers[g->changer_count++] = events->guild_catalog[i].changer;
}

static Tier GoldenTier(Golden *g, const GoldenCharacter *ch) {
    Tier tiers[TIER_COUNT];
    int count = 0;
    for (int t = 0; t < TIER_COUNT; t++)
        if (ch->has_tier[t]) tiers[count++] = (Tier)t;
    return tiers[GoldenRange(g, 0, count - 1)];
}

static GoldenCharacter *GoldenPickAmong(Golden *g, bool giant, bool player_side, const bool *taken, bool trimmed_only) {
    GoldenCharacter *best = NULL;
    int ties = 0;
    for (int i = 0; i < g->character_count; i++) {
        GoldenCharacter *ch = &g->characters[i];
        if (ch->giant != giant || taken[i] || (player_side && !ch->consumable)) continue;
        if (trimmed_only && !ch->trimmed) continue;
        if (!best || ch->uses < best->uses) {
            best = ch;
            ties = 1;
        } else if (ch->uses == best->uses && GoldenRange(g, 1, ++ties) == 1) {
            best = ch;
        }
    }
    return best;
}

static GoldenCharacter *GoldenPick(Golden *g, bool giant, bool player_side, const bool *taken) {
    return GoldenPickAmong(g, giant, player_side, taken, false);
}

static GoldenCharacter *GoldenPickLead(Golden *g, bool player_side, const bool *taken) {
    GoldenCharacter *trimmed = g->trimmed_lead ? GoldenPickAmong(g, false, player_side, taken, true) : NULL;
    return trimmed ? trimmed : GoldenPick(g, false, player_side, taken);
}

static cJSON *GoldenUnit(Golden *g, GoldenCharacter *ch, int slot, bool player_side) {
    ch->uses++;
    Tier tier = GoldenTier(g, ch);
    cJSON *unit = cJSON_CreateObject();
    cJSON_AddNumberToObject(unit, "slot", slot);
    cJSON_AddStringToObject(unit, "id", ch->id);
    cJSON_AddStringToObject(unit, "tier", TIER_NAMES[tier]);
    cJSON_AddNumberToObject(unit, "level", GoldenRange(g, 1, ch->max_level[tier]));
    if (!player_side) return unit;
    int consume_level = GoldenRange(g, 1, ch->consume_table->count);
    int consume_xp = ConsumeXpForLevel(ch->consume_table, consume_level) + GoldenRange(g, 0, GOLDEN_CONSUME_XP_JITTER);
    cJSON_AddNumberToObject(unit, "consume_xp", consume_xp);
    cJSON_AddBoolToObject(unit, "ascended", GoldenChance(g, GOLDEN_ASCENDED_PCT));
    cJSON *gear = cJSON_AddArrayToObject(unit, "gear");
    for (int s = 0; s < GEAR_SLOT_CAPACITY; s++) {
        const GearDef *def =
            GoldenChance(g, GOLDEN_GEAR_SLOT_PCT) ? GearDefAt(GoldenRange(g, 0, GearCatalogCount() - 1)) : NULL;
        cJSON_AddItemToArray(gear, cJSON_CreateString(def ? def->id : ""));
    }
    return unit;
}

static cJSON *GoldenRunes(Golden *g) {
    cJSON *runes = cJSON_CreateArray();
    int count = GoldenRange(g, -2, RUNE_SLOT_COUNT);
    for (int i = 0; i < count; i++)
        cJSON_AddItemToArray(runes, cJSON_CreateString(RuneDefAt(GoldenRange(g, 0, RuneCatalogCount() - 1))->id));
    return runes;
}

static cJSON *GoldenSide(Golden *g, bool player_side) {
    bool taken[GOLDEN_CHARACTER_CAPACITY] = {false};
    cJSON *side = cJSON_CreateObject();
    cJSON *units = cJSON_AddArrayToObject(side, "units");
    for (int slot = 0; slot < GOLDEN_STANDARD_SLOTS; slot++) {
        bool lead = cJSON_GetArraySize(units) == 0;
        if (!lead && GoldenChance(g, GOLDEN_EMPTY_SLOT_PCT)) continue;
        GoldenCharacter *ch = lead ? GoldenPickLead(g, player_side, taken) : GoldenPick(g, false, player_side, taken);
        if (!ch) continue;
        taken[ch - g->characters] = true;
        cJSON_AddItemToArray(units, GoldenUnit(g, ch, slot, player_side));
    }
    if (GoldenChance(g, GOLDEN_GIANT_PCT)) {
        GoldenCharacter *giant = GoldenPick(g, true, player_side, taken);
        if (giant) cJSON_AddItemToArray(units, GoldenUnit(g, giant, SQUAD_SLOT_LARGE, player_side));
    }
    cJSON_AddItemToObject(side, "runes", GoldenRunes(g));
    return side;
}

static cJSON *GoldenChanger(Golden *g) {
    if (!GoldenChance(g, GOLDEN_CHANGER_PCT)) return cJSON_CreateNull();
    return BattleReplayChangerJson(&g->changers[GoldenRange(g, 0, g->changer_count - 1)]);
}

static bool GoldenBudgetShapesBattle(const Golden *g, const cJSON *entry, const BattleReplayOutcome *budgeted) {
    cJSON *plain = cJSON_Duplicate(entry, true);
    cJSON_DeleteItemFromObjectCaseSensitive(plain, "stat_budget");
    BattleReplayOutcome outcome;
    bool loaded = BattleReplayRun(g->catalog, plain, &outcome);
    cJSON_Delete(plain);
    return loaded && strcmp(outcome.timeline, budgeted->timeline) != 0;
}

static bool
GoldenAddBattleUnderRules(Golden *g, const char *name, cJSON *player, cJSON *enemy, cJSON *changer, bool stat_budget) {
    cJSON *entry = cJSON_CreateObject();
    cJSON_AddStringToObject(entry, "name", name);
    cJSON_AddNumberToObject(entry, "seed", GoldenRand(g));
    cJSON_AddItemToObject(entry, "player", player);
    cJSON_AddItemToObject(entry, "enemy", enemy);
    cJSON_AddItemToObject(entry, "changer", changer);
    if (stat_budget) cJSON_AddBoolToObject(entry, "stat_budget", true);
    BattleReplayOutcome outcome;
    if (!BattleReplayRun(g->catalog, entry, &outcome)) TraceLog(LOG_FATAL, "Golden: battle %s does not load", name);
    if (stat_budget && !GoldenBudgetShapesBattle(g, entry, &outcome)) {
        cJSON_Delete(entry);
        return false;
    }
    BattleReplayOutcomeAdd(entry, &outcome);
    cJSON_AddItemToArray(g->battles, entry);
    return true;
}

static void GoldenAddBattle(Golden *g, const char *name, cJSON *player, cJSON *enemy, cJSON *changer) {
    GoldenAddBattleUnderRules(g, name, player, enemy, changer, false);
}

static void GoldenBudgetedBattles(Golden *g) {
    g->trimmed_lead = true;
    for (int battle = 0; battle < GOLDEN_BUDGETED_BATTLES;) {
        cJSON *player = GoldenSide(g, true);
        cJSON *enemy = GoldenSide(g, false);
        cJSON *changer = GoldenChanger(g);
        if (GoldenAddBattleUnderRules(g, TextFormat("budgeted-%03d", battle), player, enemy, changer, true)) battle++;
    }
    g->trimmed_lead = false;
}

static cJSON *GoldenFortifyChildren(Golden *g) {
    cJSON *children = cJSON_CreateArray();
    for (int slot = 0; slot < FORTIFY_SLOT_COUNT; slot++) {
        if (!GoldenChance(g, GOLDEN_FORTIFY_SLOT_PCT)) continue;
        const GoldenCharacter *child = &g->characters[GoldenRange(g, 0, g->character_count - 1)];
        cJSON *entry = cJSON_CreateObject();
        cJSON_AddNumberToObject(entry, "slot", slot);
        cJSON_AddStringToObject(entry, "id", child->id);
        cJSON_AddStringToObject(entry, "tier", TIER_NAMES[GoldenTier(g, child)]);
        if (GoldenChance(g, GOLDEN_ASCENDED_PCT)) cJSON_AddBoolToObject(entry, "ascended", true);
        cJSON_AddItemToArray(children, entry);
    }
    return children;
}

static cJSON *GoldenFortifiedSide(Golden *g) {
    cJSON *player = GoldenSide(g, true);
    cJSON *unit = NULL;
    cJSON_ArrayForEach(unit, cJSON_GetObjectItemCaseSensitive(player, "units")) {
        cJSON *children = GoldenFortifyChildren(g);
        if (cJSON_GetArraySize(children) > 0)
            cJSON_AddItemToObject(unit, "fortify", children);
        else
            cJSON_Delete(children);
    }
    return player;
}

static void GoldenFortifiedBattles(Golden *g) {
    for (int battle = 0; battle < GOLDEN_FORTIFIED_BATTLES; battle++) {
        cJSON *player = GoldenFortifiedSide(g);
        cJSON *enemy = GoldenSide(g, false);
        GoldenAddBattle(g, TextFormat("fortified-%03d", battle), player, enemy, GoldenChanger(g));
    }
}

static void GoldenBudgetedFortifiedBattles(Golden *g) {
    g->trimmed_lead = true;
    for (int battle = 0; battle < GOLDEN_BUDGETED_FORTIFIED_BATTLES;) {
        cJSON *player = GoldenFortifiedSide(g);
        cJSON *enemy = GoldenSide(g, false);
        cJSON *changer = GoldenChanger(g);
        if (GoldenAddBattleUnderRules(g, TextFormat("budgeted-fortified-%03d", battle), player, enemy, changer, true))
            battle++;
    }
    g->trimmed_lead = false;
}

static cJSON *GoldenRivalSide(Golden *g) {
    cJSON *rival = GoldenFortifiedSide(g);
    cJSON_AddBoolToObject(rival, BATTLE_HERO_BUILDS_FIELD, true);
    return rival;
}

static void GoldenDuelBattles(Golden *g, const char *name_format, int count, bool stat_budget) {
    g->trimmed_lead = stat_budget;
    for (int battle = 0; battle < count;) {
        cJSON *player = GoldenFortifiedSide(g);
        cJSON *enemy = GoldenRivalSide(g);
        if (GoldenAddBattleUnderRules(
                g, TextFormat(name_format, battle), player, enemy, cJSON_CreateNull(), stat_budget
            ))
            battle++;
    }
    g->trimmed_lead = false;
}

static cJSON *GoldenRenown(Golden *g) {
    RenownBattleBonus bonus = {
        .power_pct = GoldenRange(g, 1, GOLDEN_RENOWN_MAX_PCT),
        .health_pct = GoldenRange(g, 1, GOLDEN_RENOWN_MAX_PCT),
        .crit_permille = GoldenRange(g, 0, GOLDEN_RENOWN_MAX_CRIT_PERMILLE),
    };
    return RenownBattleBonusJson(&bonus);
}

static void GoldenRenownBattles(Golden *g, const char *name_format, int count, bool stat_budget) {
    g->trimmed_lead = stat_budget;
    for (int battle = 0; battle < count;) {
        cJSON *player = GoldenFortifiedSide(g);
        cJSON *enemy = GoldenRivalSide(g);
        bool player_only = battle % GOLDEN_RENOWN_SIDE_CYCLE == 0, enemy_only = battle % GOLDEN_RENOWN_SIDE_CYCLE == 1;
        if (!enemy_only) cJSON_AddItemToObject(player, BATTLE_RENOWN_FIELD, GoldenRenown(g));
        if (!player_only) cJSON_AddItemToObject(enemy, BATTLE_RENOWN_FIELD, GoldenRenown(g));
        if (GoldenAddBattleUnderRules(
                g, TextFormat(name_format, battle), player, enemy, cJSON_CreateNull(), stat_budget
            ))
            battle++;
    }
    g->trimmed_lead = false;
}

static void GoldenGuildBossBattles(Golden *g) {
    const GuildBossRules *rules = GuildBossRulesEnsure();
    if (!rules) TraceLog(LOG_FATAL, "Golden: no guild boss rules in %s", GUILD_BOSS_RULES_PATH);
    static BattleRoster roster;
    for (int boss = 0; boss < rules->boss_count; boss++) {
        if (!GuildBossRoster(&roster, &rules->bosses[boss]))
            TraceLog(LOG_FATAL, "Golden: guild boss %s is not in the catalog", rules->bosses[boss].unit);
        for (int battle = 0; battle < GOLDEN_GUILD_BOSS_BATTLES_PER_BOSS; battle++) {
            cJSON *player = GoldenFortifiedSide(g);
            cJSON *enemy = BattleReplayRosterJson(&roster, false);
            cJSON *changer = BattleReplayChangerJson(roster.game_changer);
            GoldenAddBattle(g, TextFormat("guild-boss-%d-%02d", boss, battle), player, enemy, changer);
        }
    }
}

static int GoldenRandomTalentIn(Golden *g, int tree) {
    const TalentTree *t = TalentTreeAt(tree);
    const TalentRow *row = &t->rows[GoldenRange(g, 0, t->row_count - 1)];
    return row->talents[GoldenRange(g, 0, row->talent_count - 1)];
}

static TalentBuild GoldenTalentBuild(Golden *g, int main_tree) {
    TalentBuild build = {0};
    int second_tree = (main_tree + GoldenRange(g, 1, TalentTreeCount() - 1)) % TalentTreeCount();
    int points = GoldenRange(g, GOLDEN_TALENT_MAIN_TREE_POINTS, TalentPointsMax());
    for (int attempt = 0; attempt < GOLDEN_TALENT_ATTEMPTS; attempt++) {
        bool main_done = TalentPointsInTree(&build, main_tree) >= GOLDEN_TALENT_MAIN_TREE_POINTS;
        int tree = main_done && GoldenRange(g, 0, 1) ? second_tree : main_tree;
        int talent = GoldenRandomTalentIn(g, tree);
        if (main_done && tree == main_tree && !TalentIsPerk(talent)) continue;
        TalentAdd(&build, points, talent);
    }
    return build;
}

static void GoldenTalentBattles(Golden *g, const char *name_format, int count, bool stat_budget) {
    g->trimmed_lead = stat_budget;
    for (int battle = 0; battle < count;) {
        TalentBuild player_build = GoldenTalentBuild(g, battle % TalentTreeCount());
        TalentBuild enemy_build = GoldenTalentBuild(g, battle / TalentTreeCount() % TalentTreeCount());
        cJSON *player = GoldenFortifiedSide(g);
        cJSON *enemy = GoldenRivalSide(g);
        cJSON_AddItemToObject(player, TALENT_BUILD_FIELD, TalentBuildJson(&player_build));
        cJSON_AddItemToObject(enemy, TALENT_BUILD_FIELD, TalentBuildJson(&enemy_build));
        if (GoldenAddBattleUnderRules(g, TextFormat(name_format, battle), player, enemy, GoldenChanger(g), stat_budget))
            battle++;
    }
    g->trimmed_lead = false;
}

static void GoldenGuildBossTalentBattles(Golden *g) {
    const GuildBossRules *rules = GuildBossRulesEnsure();
    static BattleRoster roster;
    for (int battle = 0; battle < GOLDEN_GUILD_BOSS_TALENT_BATTLES; battle++) {
        const GuildBossDef *boss = &rules->bosses[battle % rules->boss_count];
        if (!GuildBossRoster(&roster, boss))
            TraceLog(LOG_FATAL, "Golden: guild boss %s is not in the catalog", boss->unit);
        TalentBuild build = GoldenTalentBuild(g, battle % TalentTreeCount());
        cJSON *entry = cJSON_CreateObject();
        cJSON *player = GoldenFortifiedSide(g);
        cJSON_AddItemToObject(player, TALENT_BUILD_FIELD, TalentBuildJson(&build));
        cJSON_AddStringToObject(entry, "name", TextFormat("guild-boss-talents-%02d", battle));
        cJSON_AddNumberToObject(entry, "seed", GoldenRand(g));
        cJSON_AddItemToObject(entry, "player", player);
        cJSON_AddItemToObject(entry, "enemy", BattleReplayRosterJson(&roster, false));
        cJSON_AddItemToObject(entry, "changer", BattleReplayChangerJson(roster.game_changer));
        cJSON_AddBoolToObject(entry, "stat_talents_only", roster.stat_talents_only);
        BattleReplayOutcome outcome;
        if (!BattleReplayRun(g->catalog, entry, &outcome))
            TraceLog(LOG_FATAL, "Golden: guild boss talent battle %d does not load", battle);
        BattleReplayOutcomeAdd(entry, &outcome);
        cJSON_AddItemToArray(g->battles, entry);
    }
}

static bool GoldenHeroesCovered(const Golden *g) {
    for (int i = 0; i < g->character_count; i++)
        if (g->characters[i].uses < GOLDEN_HERO_APPEARANCES) return false;
    return true;
}

static void GoldenHeroBattles(Golden *g) {
    for (int battle = 0; !GoldenHeroesCovered(g); battle++) {
        cJSON *player = GoldenSide(g, true);
        cJSON *enemy = GoldenSide(g, false);
        GoldenAddBattle(g, TextFormat("heroes-%03d", battle), player, enemy, GoldenChanger(g));
    }
}

static bool GoldenChangerBuffsFaction(const BattleGameChanger *changer, unsigned *faction) {
    if (changer->effect_count == 0) return false;
    const BattleChangerEffect *effect = &changer->effects[0];
    *faction = effect->faction_mask;
    return effect->faction_mask && effect->group_count == 0 && effect->unit_count == 0;
}

static void GoldenBuffedBattles(Golden *g) {
    int written = 0;
    for (int c = 0; c < g->changer_count && written < GOLDEN_BUFFED_BATTLES; c++) {
        unsigned faction = 0;
        if (!GoldenChangerBuffsFaction(&g->changers[c], &faction)) continue;
        cJSON *player = cJSON_CreateObject();
        cJSON *units = cJSON_AddArrayToObject(player, "units");
        int slot = 0;
        for (int i = 0; i < g->character_count && slot < GOLDEN_STANDARD_SLOTS; i++) {
            GoldenCharacter *ch = &g->characters[GoldenRange(g, 0, g->character_count - 1)];
            if (ch->giant || !ch->consumable || !(ch->faction_mask & faction)) continue;
            cJSON_AddItemToArray(units, GoldenUnit(g, ch, slot++, true));
        }
        cJSON_AddItemToObject(player, "runes", cJSON_CreateArray());
        if (slot == 0) {
            cJSON_Delete(player);
            continue;
        }
        GoldenAddBattle(
            g,
            TextFormat("buffed-%d", written++),
            player,
            GoldenSide(g, false),
            BattleReplayChangerJson(&g->changers[c])
        );
    }
}

static cJSON *GoldenCampaignRosters(Golden *g, const char *rosters_path, const char *mode) {
    cJSON *rosters = cJSON_CreateArray();
    cJSON *root = JsonLoadFile(rosters_path);
    static BattleRoster roster;
    const cJSON *campaign = NULL;
    cJSON_ArrayForEach(campaign, cJSON_GetObjectItemCaseSensitive(root, "campaigns")) {
        const char *map_id = JsonStr(campaign, "campaign");
        int node_count = cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(campaign, "nodes"));
        int random_step = node_count > 0 ? GoldenRange(g, 1, node_count) : 0;
        const cJSON *node = NULL;
        cJSON_ArrayForEach(node, cJSON_GetObjectItemCaseSensitive(campaign, "nodes")) {
            int step = JsonInt(node, "step");
            BattleRosterLoad(&roster, rosters_path, BATTLE_REPLAY_CATALOG_PATH, map_id, step);
            cJSON *entry = cJSON_CreateObject();
            cJSON_AddStringToObject(entry, "mode", mode);
            cJSON_AddStringToObject(entry, "map", map_id);
            cJSON_AddNumberToObject(entry, "step", step);
            cJSON_AddItemToObject(entry, "enemy", BattleReplayRosterJson(&roster, false));
            cJSON_AddItemToArray(rosters, entry);
            bool campaign_battle = !strcmp(mode, "campaign") && (step == node_count || step == random_step);
            if (campaign_battle)
                GoldenAddBattle(
                    g,
                    TextFormat("%s-%s-%d", mode, map_id, step),
                    GoldenSide(g, true),
                    BattleReplayRosterJson(&roster, false),
                    cJSON_CreateNull()
                );
        }
    }
    cJSON_Delete(root);
    return rosters;
}

static void GoldenNexusBattles(Golden *g, const cJSON *rosters) {
    int count = 0;
    const cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, rosters) count++;
    for (int i = 0; i < GOLDEN_NEXUS_BATTLES; i++) {
        const cJSON *pick = cJSON_GetArrayItem(rosters, GoldenRange(g, 0, count - 1));
        cJSON *player = GoldenSide(g, true);
        cJSON *changer = BattleReplayChangerJson(&g->changers[GoldenRange(g, 0, g->changer_count - 1)]);
        GoldenAddBattle(
            g,
            TextFormat("nexus-%s-%d", JsonStr(pick, "map"), JsonInt(pick, "step")),
            player,
            cJSON_Duplicate(cJSON_GetObjectItemCaseSensitive(pick, "enemy"), true),
            changer
        );
    }
}

static cJSON *GoldenNexusChangers(void) {
    cJSON *changers = cJSON_CreateArray();
    cJSON *root = JsonLoadFile(NEXUS_GAME_CHANGERS_PATH);
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, root) {
        BattleGameChanger changer = {0};
        const cJSON *effect = NULL;
        cJSON_ArrayForEach(effect, cJSON_GetObjectItemCaseSensitive(item, "effects")) {
            if (changer.effect_count < BATTLE_CHANGER_MAX_EFFECTS)
                BattleChangerEffectLoad(&changer.effects[changer.effect_count++], effect);
        }
        cJSON *entry = cJSON_CreateObject();
        cJSON_AddStringToObject(entry, "event", JsonStr(item, "event"));
        cJSON_AddItemToObject(entry, "changer", BattleReplayChangerJson(&changer));
        cJSON_AddItemToArray(changers, entry);
    }
    cJSON_Delete(root);
    return changers;
}

static cJSON *GoldenPvpChangers(Golden *g) {
    cJSON *changers = cJSON_CreateArray();
    long long first = PvpEventCycle(GOLDEN_FIRST_NOW);
    for (int i = 0; i < GOLDEN_PVP_CYCLES; i++) {
        long long cycle = first + i + GoldenRange(g, 0, 3);
        cJSON *entry = cJSON_CreateObject();
        cJSON_AddNumberToObject(entry, "cycle", (double)cycle);
        cJSON_AddItemToObject(entry, "changer", BattleReplayChangerJson(&PvpEventForCycle(cycle)->changer));
        cJSON_AddItemToArray(changers, entry);
    }
    return changers;
}

static const char *const GOLDEN_PVP_KINDS[] = {"ladder", "event", "bot", "revenge"};

static PvpOpponent GoldenPvpOpponent(Golden *g, cJSON *entry) {
    const PvpTable *table = PvpTableEnsure();
    const char *kind = GOLDEN_PVP_KINDS[GoldenRange(g, 0, 3)];
    int level = GoldenRange(g, 1, PVP_LOCAL_MAX_LEVEL);
    int trophies = GoldenRange(g, 0, 4000);
    int banners = GoldenRange(g, 0, table->events.ladder_banners);
    long long now = GOLDEN_FIRST_NOW + (long long)GoldenRange(g, 0, (int)(GOLDEN_NOW_SPAN / 60)) * 60;
    unsigned seed = (unsigned)GoldenRange(g, 1, 0x7FFFFFFF);
    cJSON_AddStringToObject(entry, "kind", kind);
    cJSON_AddNumberToObject(entry, "level", level);
    cJSON_AddNumberToObject(entry, "trophies", trophies);
    cJSON_AddNumberToObject(entry, "now", (double)now);
    cJSON_AddNumberToObject(entry, "seed", seed);
    if (!strcmp(kind, "event")) {
        int sides = PvpEventForCycle(PvpEventCycle(now))->rules.side_count;
        int side = sides > 0 ? (int)(seed % (unsigned)sides) : 0;
        cJSON_AddNumberToObject(entry, "banners", banners);
        if (sides > 0) cJSON_AddNumberToObject(entry, "side", side);
        return PvpEventOpponentGenerate(level, trophies, banners, now, side, seed);
    }
    if (!strcmp(kind, "bot")) {
        int bot = GoldenRange(g, 0, table->bot_count - 1);
        cJSON_AddNumberToObject(entry, "bot", bot);
        return PvpOpponentFromBot(bot, level, trophies, PvpDay(now), seed);
    }
    if (!strcmp(kind, "revenge")) {
        int bot = GoldenRange(g, 0, table->bot_count - 1);
        int squad = GoldenRange(g, 0, table->ladder.count - 1);
        int opponent_trophies = GoldenRange(g, 0, 4000);
        PlayerPvpBattle battle = {
            .bot = bot,
            .squad = squad,
            .level = level,
            .opponent_trophies = opponent_trophies,
            .seed = seed,
        };
        cJSON_AddNumberToObject(entry, "bot", battle.bot);
        cJSON_AddNumberToObject(entry, "squad", battle.squad);
        cJSON_AddNumberToObject(entry, "opponent_trophies", battle.opponent_trophies);
        return PvpOpponentFromBattle(&battle, trophies);
    }
    return PvpOpponentGenerate(level, trophies, PvpDay(now), seed);
}

static cJSON *GoldenPvpOpponents(Golden *g) {
    static BattleRoster roster;
    cJSON *opponents = cJSON_CreateArray();
    for (int i = 0; i < GOLDEN_PVP_OPPONENTS; i++) {
        cJSON *entry = cJSON_CreateObject();
        PvpOpponent opponent = GoldenPvpOpponent(g, entry);
        PvpOpponentRoster(&roster, &opponent);
        cJSON *result = cJSON_AddObjectToObject(entry, "opponent");
        cJSON_AddNumberToObject(result, "bot", opponent.bot);
        cJSON_AddNumberToObject(result, "squad", opponent.squad);
        cJSON_AddNumberToObject(result, "level", opponent.level);
        cJSON_AddNumberToObject(result, "trophies", opponent.trophies);
        cJSON_AddItemToObject(entry, "enemy", BattleReplayRosterJson(&roster, false));
        cJSON_AddItemToArray(opponents, entry);
        if (i >= GOLDEN_PVP_BATTLES) continue;
        cJSON *player = GoldenSide(g, true);
        cJSON *changer = GoldenChanger(g);
        GoldenAddBattle(
            g,
            TextFormat("pvp-%s-%d", JsonStr(entry, "kind"), i),
            player,
            BattleReplayRosterJson(&roster, false),
            changer
        );
    }
    return opponents;
}

static const char *const GOLDEN_RECIPE_TARGETS[] = {
    "ability", "one", "row", "column", "all", "one_ally", "back_row", "any"
};

static void GoldenAddShort(cJSON *json, const char *name, short value) {
    if (value) cJSON_AddNumberToObject(json, name, value);
}

static cJSON *GoldenAttackJson(const AttackRecipe *a) {
    cJSON *json = cJSON_CreateObject();
    GoldenAddShort(json, "damage_pct", a->dmg_pct);
    GoldenAddShort(json, "stun_pct", a->stun_pct);
    GoldenAddShort(json, "slow_pct", a->slow_pct);
    GoldenAddShort(json, "slow_amt", a->slow_amt);
    GoldenAddShort(json, "drain_pct", a->drain_pct);
    GoldenAddShort(json, "drain_chance", a->drain_chance);
    GoldenAddShort(json, "curse_power_pct", a->curse_power_pct);
    GoldenAddShort(json, "curse_health_pct", a->curse_health_pct);
    GoldenAddShort(json, "curse_turns", a->curse_turns);
    GoldenAddShort(json, "levy_pct", a->levy_pct);
    GoldenAddShort(json, "assassinate_pct", a->assassinate_pct);
    if (a->assassinate_each) cJSON_AddBoolToObject(json, "assassinate_each", true);
    GoldenAddShort(json, "mark_pct", a->mark_pct);
    GoldenAddShort(json, "self_heal_pct", a->self_heal_pct);
    GoldenAddShort(json, "self_crit_pct", a->self_crit_pct);
    if (a->target != RECIPE_TARGET_ABILITY) cJSON_AddStringToObject(json, "target", GOLDEN_RECIPE_TARGETS[a->target]);
    if (a->status_only) cJSON_AddBoolToObject(json, "status_only", true);
    return json;
}

static cJSON *GoldenEffectsJson(const SecondaryEffects *fx) {
    cJSON *json = cJSON_CreateObject();
    GoldenAddShort(json, "self_power_pct", fx->self_power_pct);
    GoldenAddShort(json, "self_power_chance", fx->self_power_chance);
    GoldenAddShort(json, "self_heal_pct", fx->self_heal_pct);
    GoldenAddShort(json, "self_heal_chance", fx->self_heal_chance);
    GoldenAddShort(json, "self_damage_bonus_pct", fx->self_damage_bonus_pct);
    GoldenAddShort(json, "self_damage_pct", fx->self_damage_pct);
    GoldenAddShort(json, "ally_heal_pct", fx->ally_heal_pct);
    GoldenAddShort(json, "ally_heal_chance", fx->ally_heal_chance);
    GoldenAddShort(json, "ally_power_pct", fx->ally_power_pct);
    GoldenAddShort(json, "ally_power_chance", fx->ally_power_chance);
    GoldenAddShort(json, "ally_power_from_actor_pct", fx->ally_power_from_actor_pct);
    GoldenAddShort(json, "ally_slow_amt", fx->ally_slow_amt);
    GoldenAddShort(json, "ally_crit_pct", fx->ally_crit_pct);
    GoldenAddShort(json, "ally_damage_bonus_pct", fx->ally_damage_bonus_pct);
    GoldenAddShort(json, "ally_damage_pct", fx->ally_damage_pct);
    return json;
}

static cJSON *GoldenBuiltinRecipes(void) {
    cJSON *recipes = cJSON_CreateArray();
    for (int i = 0; i < SIM_RECIPE_COUNT; i++) {
        const AbilityRecipe *r = &SIM_RECIPES[i];
        cJSON *json = cJSON_CreateObject();
        cJSON_AddStringToObject(json, "key", r->key);
        cJSON_AddItemToObject(json, "hit", GoldenAttackJson(&r->hit));
        cJSON_AddItemToObject(json, "effects", GoldenEffectsJson(&r->fx));
        GoldenAddShort(json, "effect_pct", r->effect_pct);
        cJSON_AddItemToObject(json, "effect", GoldenAttackJson(&r->effect));
        GoldenAddShort(json, "followup_pct", r->followup_pct);
        GoldenAddShort(json, "followup_count", r->followup_count);
        GoldenAddShort(json, "followup_damage_step_pct", r->followup_damage_step_pct);
        GoldenAddShort(json, "followup_final_damage_pct", r->followup_final_damage_pct);
        cJSON_AddItemToObject(json, "followup", GoldenAttackJson(&r->followup));
        cJSON_AddItemToArray(recipes, json);
    }
    return recipes;
}

static void GoldenWriteArray(FILE *file, const char *name, const cJSON *array, bool last) {
    fprintf(file, "  \"%s\": [", name);
    const cJSON *item = NULL;
    bool first = true;
    cJSON_ArrayForEach(item, array) {
        char *text = cJSON_PrintUnformatted(item);
        fprintf(file, "%s\n    %s", first ? "" : ",", text);
        cJSON_free(text);
        first = false;
    }
    fprintf(file, "\n  ]%s\n", last ? "" : ",");
}

static bool GoldenSameContents(FILE *generated, const char *path) {
    FILE *tracked = fopen(path, "rb");
    if (!tracked) return false;
    rewind(generated);
    int a, b;
    do {
        a = fgetc(generated);
        b = fgetc(tracked);
    } while (a == b && a != EOF);
    fclose(tracked);
    return a == b;
}

static bool GoldenIsBattleInput(const char *field) {
    for (int i = 0; i < GOLDEN_COUNT(GOLDEN_BATTLE_INPUTS); i++)
        if (!strcmp(GOLDEN_BATTLE_INPUTS[i], field)) return true;
    return false;
}

static const char *GoldenFirstDifferentField(const cJSON *generated, const cJSON *tracked) {
    const cJSON *field = NULL;
    cJSON_ArrayForEach(field, generated) {
        if (!cJSON_Compare(field, cJSON_GetObjectItemCaseSensitive(tracked, field->string), true)) return field->string;
    }
    cJSON_ArrayForEach(field, tracked) {
        if (!cJSON_GetObjectItemCaseSensitive(generated, field->string)) return field->string;
    }
    return NULL;
}

static void GoldenReportEntry(const char *section, int index, const cJSON *generated, const cJSON *tracked) {
    const char *field = GoldenFirstDifferentField(generated, tracked);
    const char *label = JsonStr(generated, "name")[0] ? JsonStr(generated, "name") : JsonStr(generated, "key");
    printf(
        "Golden: first difference is %s[%d]%s%s, field %s\n",
        section,
        index,
        label[0] ? " " : "",
        label,
        field ? field : "order"
    );
    if (!field || strcmp(section, GOLDEN_BATTLES_SECTION)) return;
    if (GoldenIsBattleInput(field))
        printf("Golden: the generator drew different inputs for %s before the sim ran\n", label);
    else
        printf("Golden: the sim played %s differently; diff the output of --trace %s across builds\n", label, label);
}

static bool GoldenReportSection(const GoldenSection *section, const cJSON *tracked) {
    const cJSON *generated = section->entries->child;
    const cJSON *recorded = cJSON_IsArray(tracked) ? tracked->child : NULL;
    for (int i = 0; generated && recorded; i++, generated = generated->next, recorded = recorded->next) {
        if (cJSON_Compare(generated, recorded, true)) continue;
        GoldenReportEntry(section->name, i, generated, recorded);
        return true;
    }
    int generated_count = cJSON_GetArraySize(section->entries);
    int tracked_count = cJSON_GetArraySize(tracked);
    if (generated_count == tracked_count) return false;
    printf("Golden: %s has %d entries, the tracked file %d\n", section->name, generated_count, tracked_count);
    return true;
}

static void GoldenReportDifference(const char *path, const GoldenSection *sections, int count) {
    if (!FileExists(path)) return;
    cJSON *root = JsonLoadFile(path);
    bool found = false;
    for (int s = 0; s < count && !found; s++)
        found = GoldenReportSection(&sections[s], cJSON_GetObjectItemCaseSensitive(root, sections[s].name));
    if (!found) printf("Golden: %s holds the same entries laid out differently\n", path);
    cJSON_Delete(root);
}

static bool GoldenWriteFile(bool check, const char *path, const GoldenSection *sections, int count) {
    FILE *file = check ? tmpfile() : fopen(path, "wb");
    if (!file) TraceLog(LOG_FATAL, "Golden: cannot write %s", path);
    fprintf(file, "{\n  \"version\": 1,\n");
    for (int s = 0; s < count; s++) GoldenWriteArray(file, sections[s].name, sections[s].entries, s == count - 1);
    fprintf(file, "}\n");
    bool current = !check || GoldenSameContents(file, path);
    fclose(file);
    if (current) return true;
    printf("Golden: %s is stale; run make golden\n", path);
    GoldenReportDifference(path, sections, count);
    return false;
}

static int GoldenTrace(const cJSON *catalog, const char *dir, const char *name) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", dir, GOLDEN_REPLAYS_FILE);
    cJSON *root = JsonLoadFile(path);
    const cJSON *battle = NULL;
    cJSON_ArrayForEach(battle, cJSON_GetObjectItemCaseSensitive(root, GOLDEN_BATTLES_SECTION)) {
        if (!strcmp(JsonStr(battle, "name"), name)) break;
    }
    static BattleSim sim;
    bool played = battle && BattleReplaySimulate(catalog, battle, &sim);
    if (played)
        BattleReplayTimelineWrite(&sim, stdout);
    else
        printf("Golden: %s holds no playable battle named %s\n", path, name);
    cJSON_Delete(root);
    return played ? 0 : 1;
}

int main(int argc, char **argv) {
    SetTraceLogLevel(LOG_WARNING);
    bool check = argc > 1 && !strcmp(argv[1], "--check");
    bool trace = argc > 1 && !strcmp(argv[1], "--trace");
    if (trace && argc < 3) {
        printf("%s\n", GOLDEN_USAGE);
        return 2;
    }
    int dir_arg = trace ? 3 : check ? 2 : 1;
    const char *dir = argc > dir_arg ? argv[dir_arg] : GOLDEN_DEFAULT_DIR;
    cJSON *catalog_root = BattleReplayCatalogLoad();
    if (!TalentCatalogLoad(TALENT_PATH)) TraceLog(LOG_FATAL, "Golden: no talents in %s", TALENT_PATH);
    if (trace) {
        int status = GoldenTrace(cJSON_GetObjectItemCaseSensitive(catalog_root, "characters"), dir, argv[2]);
        cJSON_Delete(catalog_root);
        return status;
    }
    char replays_path[512], recipes_path[512];
    snprintf(replays_path, sizeof(replays_path), "%s/%s", dir, GOLDEN_REPLAYS_FILE);
    snprintf(recipes_path, sizeof(recipes_path), "%s/%s", dir, GOLDEN_RECIPES_FILE);
    static Golden golden;
    Golden *g = &golden;
    g->rng = GOLDEN_RNG_SEED;
    g->catalog = cJSON_GetObjectItemCaseSensitive(catalog_root, "characters");
    g->battles = cJSON_CreateArray();
    GoldenLoadCharacters(g);
    GoldenLoadChangers(g);

    GoldenHeroBattles(g);
    GoldenBuffedBattles(g);
    cJSON *campaign = GoldenCampaignRosters(g, "data/campaign_rosters.json", "campaign");
    cJSON *nexus = GoldenCampaignRosters(g, "data/nexus_rosters.json", "nexus");
    GoldenNexusBattles(g, nexus);
    cJSON *opponents = GoldenPvpOpponents(g);
    cJSON *nexus_changers = GoldenNexusChangers();
    cJSON *pvp_changers = GoldenPvpChangers(g);
    GoldenFortifiedBattles(g);
    GoldenBudgetedBattles(g);
    GoldenBudgetedFortifiedBattles(g);
    GoldenDuelBattles(g, "duel-%03d", GOLDEN_DUEL_BATTLES, false);
    GoldenDuelBattles(g, "budgeted-duel-%03d", GOLDEN_BUDGETED_DUEL_BATTLES, true);
    GoldenRenownBattles(g, "renown-%03d", GOLDEN_RENOWN_BATTLES, false);
    GoldenRenownBattles(g, "budgeted-renown-%03d", GOLDEN_BUDGETED_RENOWN_BATTLES, true);
    GoldenGuildBossBattles(g);
    cJSON *gauntlet = GoldenCampaignRosters(g, GAUNTLET_ROSTERS_PATH, "gauntlet");
    cJSON *recipes = GoldenBuiltinRecipes();
    GoldenTalentBattles(g, "talents-%03d", GOLDEN_TALENT_BATTLES, false);
    GoldenTalentBattles(g, "budgeted-talents-%03d", GOLDEN_BUDGETED_TALENT_BATTLES, true);
    GoldenGuildBossTalentBattles(g);

    const GoldenSection replay_sections[] = {
        {GOLDEN_BATTLES_SECTION, g->battles},
        {"campaign_rosters", campaign},
        {"nexus_rosters", nexus},
        {"gauntlet_rosters", gauntlet},
        {"nexus_changers", nexus_changers},
        {"pvp_changers", pvp_changers},
        {"pvp_opponents", opponents},
    };
    const GoldenSection recipe_sections[] = {{"recipes", recipes}};
    bool current = GoldenWriteFile(check, replays_path, replay_sections, GOLDEN_COUNT(replay_sections));
    current = GoldenWriteFile(check, recipes_path, recipe_sections, GOLDEN_COUNT(recipe_sections)) && current;

    if (check && current) printf("Golden: %s matches the sim\n", dir);
    if (!check) printf("Golden: %d battles written to %s\n", cJSON_GetArraySize(g->battles), dir);

    cJSON_Delete(g->battles);
    cJSON_Delete(campaign);
    cJSON_Delete(nexus);
    cJSON_Delete(opponents);
    cJSON_Delete(nexus_changers);
    cJSON_Delete(pvp_changers);
    cJSON_Delete(recipes);
    cJSON_Delete(catalog_root);
    return current ? 0 : 1;
}
