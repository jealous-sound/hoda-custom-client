#define GAUNTLET_PATH "data/gauntlets.json"
#define GAUNTLET_ROSTERS_PATH "data/gauntlet_rosters.json"
#define GAUNTLET_SCENES_PATH "data/gauntlet_scenes.json"
#define GAUNTLET_CHARACTERS_PATH HOD_CACHE "characters.json"
#define GAUNTLET_VERSION 1
#define GAUNTLET_MAPS_EVERY_CLIENT_READS "maps"
#define GAUNTLET_MAPS_ADDED_LATER "later_maps"
#define GAUNTLET_MAX_HERO_BANDS 4
#define GAUNTLET_NODE_HERO_CAPACITY 12
#define GAUNTLET_NODE_ITEM_CAPACITY 12
#define GAUNTLET_KEY_CAPACITY 64
#define GAUNTLET_REWARD_HERO_CAPACITY 4
#define GAUNTLET_ENVIRONMENT_CAPACITY 48
#define GAUNTLET_NODE_HEROES 1
#define GAUNTLET_PERCENT 100

typedef struct {
    PvpPrize prize;
    int rarity;
} GauntletLoot;

typedef struct {
    float x, z;
    char battle_environment[GAUNTLET_ENVIRONMENT_CAPACITY];
    int gold, xp, first_clear_xp;
    GauntletLoot heroes[GAUNTLET_NODE_HERO_CAPACITY];
    int hero_count;
    GauntletLoot items[GAUNTLET_NODE_ITEM_CAPACITY];
    int item_count;
    PvpReward first_clear;
} GauntletNode;

typedef struct {
    int from_step;
    int weights[RARITY_MYTHIC];
} GauntletHeroBand;

typedef struct {
    char id[GAUNTLET_ID_CAPACITY];
    char title_key[GAUNTLET_KEY_CAPACITY];
    char info_key[GAUNTLET_KEY_CAPACITY];
    char scene[GAUNTLET_KEY_CAPACITY];
    int node_energy;
    int gear_chance_pct, tome_chance_pct;
    GauntletHeroBand hero_bands[GAUNTLET_MAX_HERO_BANDS];
    int hero_band_count;
    GauntletNode nodes[GAUNTLET_MAX_NODES];
    int node_count;
    Character reward_heroes[GAUNTLET_REWARD_HERO_CAPACITY];
    Ability reward_abilities[GAUNTLET_REWARD_HERO_CAPACITY];
    int reward_hero_count;
} GauntletMap;

typedef struct {
    bool attempted;
    bool loaded;
    char event_id[GAUNTLET_KEY_CAPACITY];
    char name_key[GAUNTLET_KEY_CAPACITY];
    char subtitle_key[GAUNTLET_KEY_CAPACITY];
    char hub_art[GAUNTLET_KEY_CAPACITY];
    Color highlight;
    int max_runs;
    long long unlock_duration;
    int gear_weights[RARITY_MYTHIC];
    GauntletMap maps[GAUNTLET_MAX_MAPS];
    int map_count;
} GauntletCatalog;

typedef enum {
    GAUNTLET_LOOT_ROLLED_HERE,
    GAUNTLET_LOOT_FROM_SERVER,
} GauntletLootSource;

typedef struct {
    const PvpPrize *hero;
    const PvpPrize *item;
    const PvpPrize *tome;
} GauntletDrops;

static GauntletCatalog gauntlet_catalog;
static const PvpPrize GAUNTLET_TOME = {.kind = PVP_PRIZE_TOME, .count = 1};

static bool GauntletWeightsParse(const cJSON *json, int weights[RARITY_MYTHIC]) {
    if (cJSON_GetArraySize(json) != RARITY_MYTHIC) return false;
    int total = 0;
    for (int i = 0; i < RARITY_MYTHIC; i++) {
        weights[i] = cJSON_GetArrayItem(json, i)->valueint;
        if (weights[i] < 0) return false;
        total += weights[i];
    }
    return total > 0;
}

static bool GauntletHeroParse(const cJSON *id, const cJSON *characters, GauntletLoot *loot) {
    const cJSON *character = ChallengeDropsFindCharacter(characters, cJSON_GetStringValue(id));
    if (!character || !JsonBool(character, "obtainable")) return false;
    loot->rarity = RarityFromString(JsonStr(character, "rarity"));
    loot->prize = (PvpPrize){.kind = PVP_PRIZE_UNIT, .count = 1};
    const char *icon = ChallengeDropsGrantedIcon(character);
    StrCopy(loot->prize.id, sizeof(loot->prize.id), JsonStr(character, "id"));
    StrCopy(loot->prize.icon, sizeof(loot->prize.icon), icon);
    return icon[0] && strlen(icon) < sizeof(loot->prize.icon);
}

static bool GauntletGearParse(const cJSON *id, GauntletLoot *loot) {
    const char *name = cJSON_GetStringValue(id);
    const GearDef *def = name ? GearDefAt(GearDefIndex(name)) : NULL;
    if (!def) return false;
    loot->rarity = def->rarity;
    loot->prize = (PvpPrize){.kind = PVP_PRIZE_GEAR, .count = 1, .index = GearDefIndex(name)};
    StrCopy(loot->prize.id, sizeof(loot->prize.id), name);
    return true;
}

static bool GauntletRuneParse(const cJSON *id, GauntletLoot *loot) {
    const char *name = cJSON_GetStringValue(id);
    const RuneDef *def = name ? RuneDefAt(RuneDefIndex(name)) : NULL;
    if (!def) return false;
    loot->rarity = def->rarity > RARITY_MYTHIC ? RARITY_MYTHIC : def->rarity;
    loot->prize = (PvpPrize){.kind = PVP_PRIZE_RUNE, .count = 1, .index = RuneDefIndex(name)};
    StrCopy(loot->prize.id, sizeof(loot->prize.id), name);
    return true;
}

static bool GauntletItemsParse(const cJSON *ids, bool (*parse)(const cJSON *, GauntletLoot *), GauntletNode *node) {
    const cJSON *id = NULL;
    cJSON_ArrayForEach(id, ids) {
        if (node->item_count == GAUNTLET_NODE_ITEM_CAPACITY || !parse(id, &node->items[node->item_count++]))
            return false;
    }
    return true;
}

static bool GauntletNodeParse(const cJSON *json, const cJSON *characters, int step, GauntletNode *node) {
    *node = (GauntletNode){
        .x = JsonFloat(json, "x"),
        .z = JsonFloat(json, "z"),
        .gold = JsonInt(json, "gold"),
        .xp = JsonInt(json, "xp"),
        .first_clear_xp = JsonInt(json, "first_clear_xp"),
        .first_clear = PvpRewardParse(cJSON_GetObjectItemCaseSensitive(json, "first_clear")),
    };
    StrCopy(node->battle_environment, sizeof(node->battle_environment), JsonStr(json, "battle_environment"));
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, cJSON_GetObjectItemCaseSensitive(json, "heroes")) {
        if (node->hero_count == GAUNTLET_NODE_HERO_CAPACITY ||
            !GauntletHeroParse(item, characters, &node->heroes[node->hero_count++]))
            return false;
    }
    return JsonInt(json, "step") == step && node->hero_count > 0 &&
           GauntletItemsParse(cJSON_GetObjectItemCaseSensitive(json, "gear"), GauntletGearParse, node) &&
           GauntletItemsParse(cJSON_GetObjectItemCaseSensitive(json, "runes"), GauntletRuneParse, node) &&
           node->item_count > 0;
}

static bool GauntletRewardHeroesParse(const PvpReward *reward, const cJSON *characters, GauntletMap *map) {
    for (int i = 0; i < reward->prize_count; i++) {
        if (reward->prizes[i].kind != PVP_PRIZE_UNIT) continue;
        const cJSON *character = ChallengeDropsFindCharacter(characters, reward->prizes[i].id);
        if (!character || map->reward_hero_count == GAUNTLET_REWARD_HERO_CAPACITY) return false;
        Character *hero = &map->reward_heroes[map->reward_hero_count];
        CharacterParse(character, hero, &map->reward_abilities[map->reward_hero_count++]);
        hero->tier = GalleryLowestTier(hero);
    }
    return true;
}

static bool GauntletMapParse(const cJSON *json, const cJSON *characters, int event_node_energy, GauntletMap *map) {
    StrCopy(map->id, sizeof(map->id), JsonStr(json, "id"));
    StrCopy(map->title_key, sizeof(map->title_key), JsonStr(json, "title_key"));
    StrCopy(map->info_key, sizeof(map->info_key), JsonStr(json, "info_key"));
    StrCopy(map->scene, sizeof(map->scene), JsonStr(json, "scene"));
    map->node_energy = cJSON_HasObjectItem(json, "node_energy") ? JsonInt(json, "node_energy") : event_node_energy;
    map->gear_chance_pct = JsonInt(json, "gear_chance_pct");
    map->tome_chance_pct = JsonInt(json, "tome_chance_pct");
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, cJSON_GetObjectItemCaseSensitive(json, "hero_rarity_weights")) {
        if (map->hero_band_count == GAUNTLET_MAX_HERO_BANDS) return false;
        GauntletHeroBand *band = &map->hero_bands[map->hero_band_count++];
        band->from_step = JsonInt(item, "from_step");
        if (!GauntletWeightsParse(cJSON_GetObjectItemCaseSensitive(item, "weights"), band->weights)) return false;
    }
    cJSON_ArrayForEach(item, cJSON_GetObjectItemCaseSensitive(json, "nodes")) {
        if (map->node_count == GAUNTLET_MAX_NODES) return false;
        GauntletNode *node = &map->nodes[map->node_count++];
        if (!GauntletNodeParse(item, characters, map->node_count, node)) return false;
        if (!GauntletRewardHeroesParse(&node->first_clear, characters, map)) return false;
    }
    return map->id[0] && map->node_energy >= 0 && map->hero_band_count > 0 && map->reward_hero_count > 0;
}

static Color GauntletColorParse(const cJSON *json) {
    if (cJSON_GetArraySize(json) < 3) return WHITE;
    return (Color){
        (unsigned char)cJSON_GetArrayItem(json, 0)->valueint,
        (unsigned char)cJSON_GetArrayItem(json, 1)->valueint,
        (unsigned char)cJSON_GetArrayItem(json, 2)->valueint,
        255,
    };
}

static bool GauntletMapsParse(const cJSON *maps, const cJSON *characters, int event_node_energy, GauntletCatalog *c) {
    const cJSON *map = NULL;
    cJSON_ArrayForEach(map, maps) {
        if (c->map_count == GAUNTLET_MAX_MAPS ||
            !GauntletMapParse(map, characters, event_node_energy, &c->maps[c->map_count++])) {
            TraceLog(LOG_WARNING, "Gauntlet: map %s is not usable", JsonStr(map, "id"));
            return false;
        }
    }
    return true;
}

static bool GauntletCatalogParse(const cJSON *root, const cJSON *characters, GauntletCatalog *c) {
    const cJSON *event = cJSON_GetObjectItemCaseSensitive(root, "event");
    StrCopy(c->event_id, sizeof(c->event_id), JsonStr(event, "id"));
    StrCopy(c->name_key, sizeof(c->name_key), JsonStr(event, "name_key"));
    StrCopy(c->subtitle_key, sizeof(c->subtitle_key), JsonStr(event, "subtitle"));
    StrCopy(c->hub_art, sizeof(c->hub_art), JsonStr(event, "hub_art"));
    c->highlight = GauntletColorParse(cJSON_GetObjectItemCaseSensitive(event, "highlight_color"));
    c->max_runs = JsonInt(event, "max_runs");
    c->unlock_duration = JsonInt(event, "unlock_duration");
    int node_energy = JsonInt(event, "node_energy");
    if (!GauntletWeightsParse(cJSON_GetObjectItemCaseSensitive(root, "gear_rarity_weights"), c->gear_weights))
        return false;
    return GauntletMapsParse(
               cJSON_GetObjectItemCaseSensitive(root, GAUNTLET_MAPS_ADDED_LATER), characters, node_energy, c
           ) &&
           GauntletMapsParse(
               cJSON_GetObjectItemCaseSensitive(root, GAUNTLET_MAPS_EVERY_CLIENT_READS), characters, node_energy, c
           ) &&
           c->map_count > 0 && c->max_runs > 0 && c->unlock_duration > 0;
}

bool GauntletCatalogLoad(const char *path, const char *characters_path) {
    GauntletCatalog *c = &gauntlet_catalog;
    memset(c, 0, sizeof(*c));
    c->attempted = true;
    char *text = FileExists(path) ? LoadFileText(path) : NULL;
    cJSON *root = text ? cJSON_Parse(text) : NULL;
    if (text) UnloadFileText(text);
    bool ok = JsonInt(root, "version") == GAUNTLET_VERSION;
    if (ok) {
        GearCatalogEnsure();
        RuneCatalogEnsure();
        cJSON *catalog = CharacterCatalogAddCustomHeroes(JsonLoadFile(characters_path));
        ok = GauntletCatalogParse(root, cJSON_GetObjectItemCaseSensitive(catalog, "characters"), c);
        cJSON_Delete(catalog);
    }
    cJSON_Delete(root);
    if (!ok) {
        TraceLog(LOG_WARNING, "Gauntlet: %s is missing or invalid, the Gauntlet is off", path);
        memset(c, 0, sizeof(*c));
        c->attempted = true;
        return false;
    }
    c->loaded = true;
    TraceLog(LOG_INFO, "Gauntlet: loaded %d maps from %s", c->map_count, path);
    return true;
}

const GauntletCatalog *GauntletCatalogGet(void) {
    if (!gauntlet_catalog.attempted) GauntletCatalogLoad(GAUNTLET_PATH, GAUNTLET_CHARACTERS_PATH);
    return &gauntlet_catalog;
}

int GauntletMapIndex(const char *id) {
    const GauntletCatalog *c = GauntletCatalogGet();
    for (int i = 0; id && i < c->map_count; i++)
        if (!strcmp(c->maps[i].id, id)) return i;
    return -1;
}

const GauntletMap *GauntletMapFind(const char *id) {
    int index = GauntletMapIndex(id);
    return index >= 0 ? &gauntlet_catalog.maps[index] : NULL;
}

const GauntletNode *GauntletNodeAt(const GauntletMap *map, int step) {
    return map && step >= 1 && step <= map->node_count ? &map->nodes[step - 1] : NULL;
}

const Character *GauntletRewardHero(const GauntletMap *map, const char *id) {
    for (int i = 0; i < map->reward_hero_count; i++)
        if (!strcmp(map->reward_heroes[i].id, id)) return &map->reward_heroes[i];
    return NULL;
}

const PvpPrize *GauntletTopReward(const GauntletMap *map) {
    for (int step = map->node_count; step >= 1; step--) {
        const PvpReward *reward = &GauntletNodeAt(map, step)->first_clear;
        for (int i = 0; i < reward->prize_count; i++)
            if (reward->prizes[i].kind == PVP_PRIZE_UNIT) return &reward->prizes[i];
    }
    return NULL;
}

int GauntletHeroesAtStake(const GauntletNode *node, bool first_clear) {
    return GAUNTLET_NODE_HEROES + (node && first_clear ? PvpRewardUnitCount(&node->first_clear) : 0);
}

static const int *GauntletHeroWeightsAt(const GauntletMap *map, int step) {
    const int *weights = map->hero_bands[0].weights;
    for (int i = 0; i < map->hero_band_count; i++)
        if (step >= map->hero_bands[i].from_step) weights = map->hero_bands[i].weights;
    return weights;
}

static int GauntletLootOfRarity(const GauntletLoot *loot, int count, int rarity) {
    int found = 0;
    for (int i = 0; i < count; i++) found += loot[i].rarity == rarity;
    return found;
}

static int GauntletNearestRarity(const GauntletLoot *loot, int count, int rolled) {
    for (int rarity = rolled; rarity >= RARITY_COMMON; rarity--)
        if (GauntletLootOfRarity(loot, count, rarity) > 0) return rarity;
    for (int rarity = rolled + 1; rarity <= RARITY_MYTHIC; rarity++)
        if (GauntletLootOfRarity(loot, count, rarity) > 0) return rarity;
    return RARITY_COMMON;
}

static const PvpPrize *GauntletPick(const GauntletLoot *loot, int count, const int *weights, uint32_t *rng) {
    int total = 0;
    for (int i = 0; i < RARITY_MYTHIC; i++) total += weights[i];
    int roll = StoreRngRange(rng, total), rolled = RARITY_COMMON;
    for (int i = 0; i < RARITY_MYTHIC; i++) {
        rolled = RARITY_COMMON + i;
        if (roll < weights[i]) break;
        roll -= weights[i];
    }
    int rarity = GauntletNearestRarity(loot, count, rolled);
    int pick = StoreRngRange(rng, GauntletLootOfRarity(loot, count, rarity));
    for (int i = 0; i < count; i++)
        if (loot[i].rarity == rarity && pick-- == 0) return &loot[i].prize;
    return NULL;
}

GauntletDrops GauntletRoll(const GauntletMap *map, int step, uint32_t *rng) {
    const GauntletNode *node = GauntletNodeAt(map, step);
    if (!node) return (GauntletDrops){0};
    GauntletDrops drops = {
        .hero = GauntletPick(node->heroes, node->hero_count, GauntletHeroWeightsAt(map, step), rng),
    };
    if (StoreRngRange(rng, GAUNTLET_PERCENT) < map->gear_chance_pct)
        drops.item = GauntletPick(node->items, node->item_count, gauntlet_catalog.gear_weights, rng);
    if (StoreRngRange(rng, GAUNTLET_PERCENT) < map->tome_chance_pct) drops.tome = &GAUNTLET_TOME;
    return drops;
}

static void GauntletPayoutPush(PvpPayout *payout, const PvpPrize *prize) {
    if (prize && payout->prize_count < PVP_PAYOUT_PRIZE_CAPACITY) payout->prizes[payout->prize_count++] = prize;
}

PvpPayout GauntletPayoutOf(const GauntletNode *node, GauntletDrops drops, bool first_clear) {
    PvpPayout payout = {0};
    GauntletPayoutPush(&payout, drops.hero);
    GauntletPayoutPush(&payout, drops.item);
    GauntletPayoutPush(&payout, drops.tome);
    if (first_clear) PvpPayoutAdd(&payout, &node->first_clear);
    return payout;
}

static int GauntletFirstClearCount(const GauntletNode *node, PvpPrizeKind kind, const char *id) {
    int count = 0;
    for (int i = 0; i < node->first_clear.prize_count; i++) {
        const PvpPrize *prize = &node->first_clear.prizes[i];
        if (prize->kind == kind && (!id || !strcmp(prize->id, id))) count += prize->count;
    }
    return count;
}

static const PvpPrize *GauntletLootFind(const GauntletLoot *loot, int count, PvpPrizeKind kind, const char *id) {
    for (int i = 0; id && i < count; i++)
        if (loot[i].prize.kind == kind && !strcmp(loot[i].prize.id, id)) return &loot[i].prize;
    return NULL;
}

static const char *GauntletReplyId(const cJSON *item) {
    return cJSON_IsString(item) ? item->valuestring : JsonStr(item, "id");
}

static const PvpPrize *GauntletReplyDrop(
    const GauntletNode *node, const cJSON *granted, const char *list, PvpPrizeKind kind, bool first_clear
) {
    bool hero = kind == PVP_PRIZE_UNIT;
    const GauntletLoot *loot = hero ? node->heroes : node->items;
    int count = hero ? node->hero_count : node->item_count;
    const cJSON *items = cJSON_GetObjectItemCaseSensitive(granted, list);
    for (int i = 0; i < cJSON_GetArraySize(items); i++) {
        const char *id = GauntletReplyId(cJSON_GetArrayItem(items, i));
        int seen = 0;
        for (int earlier = 0; earlier < i; earlier++)
            seen += !strcmp(GauntletReplyId(cJSON_GetArrayItem(items, earlier)), id);
        if (first_clear && seen < GauntletFirstClearCount(node, kind, id)) continue;
        const PvpPrize *prize = GauntletLootFind(loot, count, kind, id);
        if (prize) return prize;
    }
    return NULL;
}

PvpPayout GauntletPayoutFromReply(const GauntletNode *node, const cJSON *reply) {
    const cJSON *result = cJSON_GetObjectItemCaseSensitive(reply, "granted");
    const cJSON *granted = cJSON_GetObjectItemCaseSensitive(result, "granted");
    if (!node || !granted) return (PvpPayout){0};
    bool first_clear = JsonBool(result, "first_win");
    GauntletDrops drops = {
        .hero = GauntletReplyDrop(node, granted, "heroes", PVP_PRIZE_UNIT, first_clear),
        .item = GauntletReplyDrop(node, granted, "gear", PVP_PRIZE_GEAR, first_clear),
    };
    if (!drops.item) drops.item = GauntletReplyDrop(node, granted, "runes", PVP_PRIZE_RUNE, first_clear);
    int first_tomes = first_clear ? GauntletFirstClearCount(node, PVP_PRIZE_TOME, NULL) : 0;
    if (JsonInt(granted, "tomes") > first_tomes) drops.tome = &GAUNTLET_TOME;
    return GauntletPayoutOf(node, drops, first_clear);
}

const PlayerGauntletMap *PlayerGauntletMapFind(const PlayerGauntlet *gauntlet, const char *map_id) {
    for (int i = 0; map_id && i < gauntlet->map_count; i++)
        if (!strcmp(gauntlet->maps[i].map_id, map_id)) return &gauntlet->maps[i];
    return NULL;
}

PlayerGauntletMap *PlayerGauntletMapEnsure(PlayerGauntlet *gauntlet, const char *map_id) {
    PlayerGauntletMap *known = (PlayerGauntletMap *)PlayerGauntletMapFind(gauntlet, map_id);
    if (known || !map_id[0] || strlen(map_id) >= GAUNTLET_ID_CAPACITY || gauntlet->map_count == GAUNTLET_MAX_MAPS)
        return known;
    PlayerGauntletMap *added = &gauntlet->maps[gauntlet->map_count++];
    *added = (PlayerGauntletMap){0};
    StrCopy(added->map_id, sizeof(added->map_id), map_id);
    return added;
}

bool GauntletFirstClearDue(const PlayerGauntlet *gauntlet, const GauntletMap *map, int step) {
    const PlayerGauntletMap *record = PlayerGauntletMapFind(gauntlet, map->id);
    return step > (record ? record->best_step : 0);
}

int GauntletNodeXp(const PlayerGauntlet *gauntlet, const GauntletMap *map, int step) {
    const GauntletNode *node = GauntletNodeAt(map, step);
    if (!node) return 0;
    return node->xp + (GauntletFirstClearDue(gauntlet, map, step) ? node->first_clear_xp : 0);
}

static bool GauntletSaveCount(cJSON *object, const char *key, int count) {
    return count <= 0 || cJSON_AddNumberToObject(object, key, count);
}

cJSON *GauntletSave(const PlayerGauntlet *gauntlet) {
    cJSON *root = cJSON_CreateObject();
    const PlayerNexusRun *run = &gauntlet->run;
    bool ok = root && cJSON_AddNumberToObject(root, "unlocked_at", (double)gauntlet->unlocked_at) &&
              cJSON_AddNumberToObject(root, "remaining_runs", gauntlet->remaining_runs) &&
              cJSON_AddStringToObject(root, "map_id", run->committed ? run->map_id : "") &&
              cJSON_AddNumberToObject(root, "step", run->committed ? run->current_node_step : 0);
    cJSON *best = ok ? cJSON_AddObjectToObject(root, "best") : NULL;
    cJSON *completions = ok ? cJSON_AddObjectToObject(root, "completions") : NULL;
    ok = best && completions;
    for (int i = 0; ok && i < gauntlet->map_count; i++) {
        const PlayerGauntletMap *map = &gauntlet->maps[i];
        ok = GauntletSaveCount(best, map->map_id, map->best_step) &&
             GauntletSaveCount(completions, map->map_id, map->completions);
    }
    if (ok) return root;
    cJSON_Delete(root);
    return NULL;
}

static int GauntletSavedCount(const cJSON *item) {
    if (!cJSON_IsNumber(item) || item->valuedouble < 0.0 || item->valuedouble > (double)INT_MAX) return 0;
    return (int)item->valuedouble;
}

void GauntletLoad(const cJSON *root, PlayerGauntlet *gauntlet) {
    *gauntlet = (PlayerGauntlet){0};
    const cJSON *unlocked_at = cJSON_GetObjectItemCaseSensitive(root, "unlocked_at");
    if (cJSON_IsNumber(unlocked_at) && unlocked_at->valuedouble > 0.0)
        gauntlet->unlocked_at = (long long)unlocked_at->valuedouble;
    gauntlet->remaining_runs = GauntletSavedCount(cJSON_GetObjectItemCaseSensitive(root, "remaining_runs"));
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, cJSON_GetObjectItemCaseSensitive(root, "best")) {
        PlayerGauntletMap *map = PlayerGauntletMapEnsure(gauntlet, item->string);
        if (map) map->best_step = GauntletSavedCount(item);
    }
    cJSON_ArrayForEach(item, cJSON_GetObjectItemCaseSensitive(root, "completions")) {
        PlayerGauntletMap *map = PlayerGauntletMapEnsure(gauntlet, item->string);
        if (map) map->completions = GauntletSavedCount(item);
    }
    const char *map_id = JsonStr(root, "map_id");
    int step = GauntletSavedCount(cJSON_GetObjectItemCaseSensitive(root, "step"));
    if (!map_id[0] || !GauntletNodeAt(GauntletMapFind(map_id), step)) return;
    PlayerNexusRun *run = &gauntlet->run;
    StrCopy(run->map_id, sizeof(run->map_id), map_id);
    run->event_index = NEXUS_GAUNTLET_EVENT;
    run->difficulty_index = GauntletMapIndex(map_id);
    run->current_node_step = run->selected_node_step = step;
    run->committed = true;
}
