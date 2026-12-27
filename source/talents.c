#define TALENT_PATH "data/talents.json"
#define TALENT_VERSION 1
#define TALENT_NONE (-1)
#define TALENT_CAPACITY 64
#define TALENT_TREE_CAPACITY 6
#define TALENT_ROW_CAPACITY 6
#define TALENT_ROW_TALENT_CAPACITY 4
#define TALENT_POINT_CAPACITY 60
#define TALENT_EFFECTS_PER_TALENT 3
#define TALENT_GROUPS_PER_FILTER 3
#define TALENT_ID_CAPACITY 32
#define TALENT_GROUP_CAPACITY 24
#define TALENT_BUILD_FIELD "talents"
#define TALENT_SQUADS_FIELD "squads"

typedef enum {
    TALENT_ROLE_GUARDIAN,
    TALENT_ROLE_BERSERKER,
    TALENT_ROLE_RANGER,
    TALENT_ROLE_ARCANE,
    TALENT_ROLE_CREATURE,
    TALENT_ROLE_GIANT,
    TALENT_ROLE_COUNT,
} TalentRole;

typedef enum {
    TALENT_POWER,
    TALENT_HEALTH,
    TALENT_PACKMATE_POWER,
    TALENT_CRIT,
    TALENT_DAMAGE,
    TALENT_RESIST,
    TALENT_STUN_RESIST,
    TALENT_SHELTER,
    TALENT_HIT_HEAL,
    TALENT_COUNTER_CHANCE,
    TALENT_COUNTER_POWER,
    TALENT_REFLECT,
    TALENT_SURVIVE_HEALTH,
    TALENT_LAST_STAND_HEALTH,
    TALENT_LAST_STAND_RESIST,
    TALENT_RAGE_HEALTH,
    TALENT_RAGE_DAMAGE,
    TALENT_RAMP_DAMAGE,
    TALENT_RAMP_DAMAGE_MAX,
    TALENT_KILL_ATTACK_AGAIN,
    TALENT_KILL_BLAST,
    TALENT_AGAIN_CHANCE,
    TALENT_AGAIN_BONUS,
    TALENT_AGAIN_STUN,
    TALENT_AGAIN_DRAIN,
    TALENT_AGAIN_KILL,
    TALENT_OPENING_ATTACK_AGAIN,
    TALENT_OPENING_STUN,
    TALENT_LIFESTEAL,
    TALENT_AILING_DAMAGE,
    TALENT_VERSUS_DAMAGE,
    TALENT_ALLY_FALL_POWER,
    TALENT_ENEMY_FALL_HEAL,
    TALENT_ENEMY_FALL_POWER,
    TALENT_EFFECT_COUNT,
} TalentEffect;

static const char *const TALENT_ROLE_IDS[TALENT_ROLE_COUNT] = {
    [TALENT_ROLE_GUARDIAN] = "guardian",
    [TALENT_ROLE_BERSERKER] = "berserker",
    [TALENT_ROLE_RANGER] = "ranger",
    [TALENT_ROLE_ARCANE] = "arcane",
    [TALENT_ROLE_CREATURE] = "creature",
    [TALENT_ROLE_GIANT] = "giant",
};

static const char *const TALENT_EFFECT_IDS[TALENT_EFFECT_COUNT] = {
    [TALENT_POWER] = "power_pct",
    [TALENT_HEALTH] = "health_pct",
    [TALENT_PACKMATE_POWER] = "packmate_power_pct",
    [TALENT_CRIT] = "crit_pct",
    [TALENT_DAMAGE] = "damage_pct",
    [TALENT_RESIST] = "resist_pct",
    [TALENT_STUN_RESIST] = "stun_resist_pct",
    [TALENT_SHELTER] = "shelter_pct",
    [TALENT_HIT_HEAL] = "hit_heal_pct",
    [TALENT_COUNTER_CHANCE] = "counter_chance_pct",
    [TALENT_COUNTER_POWER] = "counter_power_pct",
    [TALENT_REFLECT] = "reflect_pct",
    [TALENT_SURVIVE_HEALTH] = "survive_health_pct",
    [TALENT_LAST_STAND_HEALTH] = "last_stand_health_pct",
    [TALENT_LAST_STAND_RESIST] = "last_stand_resist_pct",
    [TALENT_RAGE_HEALTH] = "rage_health_pct",
    [TALENT_RAGE_DAMAGE] = "rage_damage_pct",
    [TALENT_RAMP_DAMAGE] = "ramp_damage_pct",
    [TALENT_RAMP_DAMAGE_MAX] = "ramp_damage_max_pct",
    [TALENT_KILL_ATTACK_AGAIN] = "kill_attack_again",
    [TALENT_KILL_BLAST] = "kill_blast_pct",
    [TALENT_AGAIN_CHANCE] = "again_chance_pct",
    [TALENT_AGAIN_BONUS] = "again_bonus_pct",
    [TALENT_AGAIN_STUN] = "again_stun_pct",
    [TALENT_AGAIN_DRAIN] = "again_drain_pct",
    [TALENT_AGAIN_KILL] = "again_kill_pct",
    [TALENT_OPENING_ATTACK_AGAIN] = "opening_attack_again",
    [TALENT_OPENING_STUN] = "opening_stun",
    [TALENT_LIFESTEAL] = "lifesteal_pct",
    [TALENT_AILING_DAMAGE] = "ailing_damage_pct",
    [TALENT_VERSUS_DAMAGE] = "versus_damage_pct",
    [TALENT_ALLY_FALL_POWER] = "ally_fall_power_pct",
    [TALENT_ENEMY_FALL_HEAL] = "enemy_fall_heal_pct",
    [TALENT_ENEMY_FALL_POWER] = "enemy_fall_power_pct",
};

typedef struct {
    unsigned roles;
    char all_groups[TALENT_GROUPS_PER_FILTER][TALENT_GROUP_CAPACITY];
    int all_group_count;
    char any_groups[TALENT_GROUPS_PER_FILTER][TALENT_GROUP_CAPACITY];
    int any_group_count;
    unsigned any_specialties;
    bool spares_someone;
} TalentFilter;

typedef struct {
    TalentEffect effect;
    int value;
} TalentEffectValue;

typedef struct {
    char id[TALENT_ID_CAPACITY];
    int tree, row;
    int max_rank;
    TalentFilter heroes;
    TalentFilter versus;
    TalentEffectValue effects[TALENT_EFFECTS_PER_TALENT];
    int effect_count;
} TalentDef;

typedef struct {
    int points;
    bool choose_one;
    int talents[TALENT_ROW_TALENT_CAPACITY];
    int talent_count;
} TalentRow;

typedef struct {
    char id[TALENT_ID_CAPACITY];
    unsigned roles;
    TalentRow rows[TALENT_ROW_CAPACITY];
    int row_count;
} TalentTree;

typedef struct {
    bool loaded;
    int point_xp[TALENT_POINT_CAPACITY];
    int point_count;
    TalentTree trees[TALENT_TREE_CAPACITY];
    int tree_count;
    TalentDef talents[TALENT_CAPACITY];
    int talent_count;
} TalentCatalog;

typedef struct {
    unsigned char ranks[TALENT_CAPACITY];
} TalentBuild;

typedef struct {
    TalentBuild squads[PLAYER_MAX_SQUADS];
} PlayerTalents;

static TalentCatalog talent_catalog;

static int TalentNameIndex(const char *const *names, int count, const char *name) {
    for (int i = 0; name && i < count; i++)
        if (!strcmp(names[i], name)) return i;
    return TALENT_NONE;
}

static bool TalentNamesParse(const cJSON *json, const char *const *names, int count, unsigned *mask) {
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, json) {
        int index = TalentNameIndex(names, count, cJSON_GetStringValue(item));
        if (index == TALENT_NONE) return false;
        *mask |= 1u << index;
    }
    return true;
}

static bool TalentGroupsParse(const cJSON *json, char groups[][TALENT_GROUP_CAPACITY], int *count) {
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, json) {
        const char *name = cJSON_GetStringValue(item);
        if (*count == TALENT_GROUPS_PER_FILTER || !name || strlen(name) >= TALENT_GROUP_CAPACITY) return false;
        StrCopy(groups[(*count)++], TALENT_GROUP_CAPACITY, name);
    }
    return true;
}

static bool TalentFilterParse(const cJSON *json, TalentFilter *filter) {
    filter->spares_someone = JsonBool(json, "spares_someone");
    return TalentNamesParse(
               cJSON_GetObjectItemCaseSensitive(json, "roles"), TALENT_ROLE_IDS, TALENT_ROLE_COUNT, &filter->roles
           ) &&
           TalentNamesParse(
               cJSON_GetObjectItemCaseSensitive(json, "any_specialties"),
               SPECIALTY_NAMES,
               SPECIALTY_COUNT,
               &filter->any_specialties
           ) &&
           TalentGroupsParse(
               cJSON_GetObjectItemCaseSensitive(json, "all_groups"), filter->all_groups, &filter->all_group_count
           ) &&
           TalentGroupsParse(
               cJSON_GetObjectItemCaseSensitive(json, "any_groups"), filter->any_groups, &filter->any_group_count
           );
}

int TalentCount(void) {
    return talent_catalog.talent_count;
}

const TalentDef *TalentAt(int talent) {
    return talent >= 0 && talent < talent_catalog.talent_count ? &talent_catalog.talents[talent] : NULL;
}

int TalentFromId(const char *id) {
    for (int talent = 0; id && talent < talent_catalog.talent_count; talent++)
        if (!strcmp(id, talent_catalog.talents[talent].id)) return talent;
    return TALENT_NONE;
}

bool TalentGrants(const TalentDef *talent, TalentEffect effect) {
    for (int i = 0; talent && i < talent->effect_count; i++)
        if (talent->effects[i].effect == effect) return true;
    return false;
}

static const char *TalentText(int talent, const char *suffix) {
    const TalentDef *def = TalentAt(talent);
    return LocGet(TextFormat("HODA_TALENT_%s%s", def ? def->id : "", suffix));
}

const char *TalentName(int talent) {
    return TalentText(talent, "");
}

const char *TalentDescription(int talent) {
    return TalentText(talent, "_DESCRIPTION");
}

static bool TalentParse(TalentCatalog *c, const cJSON *json, int tree, int row) {
    const char *id = JsonStr(json, "id");
    if (c->talent_count == TALENT_CAPACITY || !id[0] || strlen(id) >= TALENT_ID_CAPACITY) return false;
    if (TalentFromId(id) != TALENT_NONE) return false;
    TalentDef *talent = &c->talents[c->talent_count++];
    StrCopy(talent->id, sizeof(talent->id), id);
    talent->tree = tree;
    talent->row = row;
    talent->max_rank = JsonInt(json, "max_rank");
    const cJSON *heroes = cJSON_GetObjectItemCaseSensitive(json, "heroes");
    if (!heroes) talent->heroes.roles = c->trees[tree].roles;
    if (!TalentFilterParse(heroes, &talent->heroes)) return false;
    if (!TalentFilterParse(cJSON_GetObjectItemCaseSensitive(json, "versus"), &talent->versus)) return false;
    const cJSON *value = NULL;
    cJSON_ArrayForEach(value, cJSON_GetObjectItemCaseSensitive(json, "effects")) {
        int effect = TalentNameIndex(TALENT_EFFECT_IDS, TALENT_EFFECT_COUNT, value->string);
        if (effect == TALENT_NONE || !cJSON_IsNumber(value) || value->valueint == 0) return false;
        if (talent->effect_count == TALENT_EFFECTS_PER_TALENT) return false;
        talent->effects[talent->effect_count++] = (TalentEffectValue){(TalentEffect)effect, value->valueint};
    }
    return talent->effect_count > 0 && talent->max_rank > 0 && talent->max_rank <= UCHAR_MAX;
}

static bool TalentRowParse(TalentCatalog *c, const cJSON *json, int tree) {
    TalentTree *t = &c->trees[tree];
    if (t->row_count == TALENT_ROW_CAPACITY) return false;
    int row_index = t->row_count++;
    TalentRow *row = &t->rows[row_index];
    row->points = JsonInt(json, "points");
    row->choose_one = JsonBool(json, "choose_one");
    if (row->points < 0 || (row_index == 0 && row->points != 0)) return false;
    if (row_index > 0 && row->points <= t->rows[row_index - 1].points) return false;
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, cJSON_GetObjectItemCaseSensitive(json, "talents")) {
        if (row->talent_count == TALENT_ROW_TALENT_CAPACITY || !TalentParse(c, item, tree, row_index)) return false;
        int talent = c->talent_count - 1;
        if (row->choose_one && c->talents[talent].max_rank != 1) return false;
        row->talents[row->talent_count++] = talent;
    }
    return row->talent_count > 0;
}

static bool TalentTreeParse(TalentCatalog *c, const cJSON *json) {
    const char *id = JsonStr(json, "id");
    if (c->tree_count == TALENT_TREE_CAPACITY || !id[0] || strlen(id) >= TALENT_ID_CAPACITY) return false;
    int tree = c->tree_count++;
    TalentTree *t = &c->trees[tree];
    StrCopy(t->id, sizeof(t->id), id);
    const cJSON *roles = cJSON_GetObjectItemCaseSensitive(json, "roles");
    if (!TalentNamesParse(roles, TALENT_ROLE_IDS, TALENT_ROLE_COUNT, &t->roles) || !t->roles) return false;
    const cJSON *row = NULL;
    cJSON_ArrayForEach(
        row, cJSON_GetObjectItemCaseSensitive(json, "rows")
    ) if (!TalentRowParse(c, row, tree)) return false;
    return t->row_count > 0;
}

static bool TalentPointXpParse(TalentCatalog *c, const cJSON *json) {
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, json) {
        if (c->point_count == TALENT_POINT_CAPACITY || !cJSON_IsNumber(item)) return false;
        int previous = c->point_count > 0 ? c->point_xp[c->point_count - 1] : 0;
        if (item->valueint <= previous) return false;
        c->point_xp[c->point_count++] = item->valueint;
    }
    return c->point_count > 0;
}

bool TalentCatalogLoad(const char *path) {
    TalentCatalog *c = &talent_catalog;
    memset(c, 0, sizeof(*c));
    char *text = FileExists(path) ? LoadFileText(path) : NULL;
    cJSON *root = text ? cJSON_Parse(text) : NULL;
    if (text) UnloadFileText(text);
    bool ok = root && JsonInt(root, "version") == TALENT_VERSION &&
              TalentPointXpParse(c, cJSON_GetObjectItemCaseSensitive(root, "point_xp"));
    const cJSON *tree = NULL;
    cJSON_ArrayForEach(tree, cJSON_GetObjectItemCaseSensitive(root, "trees")) ok = ok && TalentTreeParse(c, tree);
    ok = ok && c->tree_count > 0;
    cJSON_Delete(root);
    if (!ok) {
        TraceLog(LOG_WARNING, "Talents: %s is missing or invalid, talents are off", path);
        memset(c, 0, sizeof(*c));
    }
    c->loaded = ok;
    return ok;
}

bool TalentsAvailable(void) {
    return talent_catalog.loaded;
}

int TalentTreeCount(void) {
    return talent_catalog.tree_count;
}

const TalentTree *TalentTreeAt(int tree) {
    return tree >= 0 && tree < talent_catalog.tree_count ? &talent_catalog.trees[tree] : NULL;
}

const TalentRow *TalentRowOf(int talent) {
    const TalentDef *def = TalentAt(talent);
    return def ? &talent_catalog.trees[def->tree].rows[def->row] : NULL;
}

bool TalentIsPerk(int talent) {
    const TalentRow *row = TalentRowOf(talent);
    return row && row->choose_one;
}

int TalentPointsMax(void) {
    return talent_catalog.point_count;
}

int TalentPointsEarned(int experience) {
    int points = 0;
    while (points < talent_catalog.point_count && experience >= talent_catalog.point_xp[points]) points++;
    return points;
}

int TalentPointXp(int points) {
    if (points <= 0 || talent_catalog.point_count == 0) return 0;
    int last = talent_catalog.point_count;
    return talent_catalog.point_xp[(points < last ? points : last) - 1];
}

int TalentRank(const TalentBuild *build, int talent) {
    return TalentAt(talent) ? build->ranks[talent] : 0;
}

static int TalentRowPointsSpent(const TalentBuild *build, const TalentRow *row) {
    int spent = 0;
    for (int i = 0; !row->choose_one && i < row->talent_count; i++) spent += build->ranks[row->talents[i]];
    return spent;
}

static int TalentPointsAboveRow(const TalentBuild *build, int tree, int row) {
    int spent = 0;
    for (int above = 0; above < row; above++)
        spent += TalentRowPointsSpent(build, &talent_catalog.trees[tree].rows[above]);
    return spent;
}

int TalentPointsInTree(const TalentBuild *build, int tree) {
    const TalentTree *t = TalentTreeAt(tree);
    return t ? TalentPointsAboveRow(build, tree, t->row_count) : 0;
}

int TalentPointsSpent(const TalentBuild *build) {
    int spent = 0;
    for (int tree = 0; tree < talent_catalog.tree_count; tree++) spent += TalentPointsInTree(build, tree);
    return spent;
}

int TalentPointsFree(const TalentBuild *build, int experience) {
    int left = TalentPointsEarned(experience) - TalentPointsSpent(build);
    return left > 0 ? left : 0;
}

bool TalentRowIsOpen(const TalentBuild *build, int tree, int row) {
    const TalentTree *t = TalentTreeAt(tree);
    return t && row >= 0 && row < t->row_count && TalentPointsAboveRow(build, tree, row) >= t->rows[row].points;
}

static bool TalentRowIsLegal(const TalentBuild *build, int tree, int row_index) {
    const TalentRow *row = &talent_catalog.trees[tree].rows[row_index];
    int chosen = 0;
    for (int i = 0; i < row->talent_count; i++) {
        int rank = build->ranks[row->talents[i]];
        if (rank > talent_catalog.talents[row->talents[i]].max_rank) return false;
        chosen += rank > 0;
    }
    if (chosen == 0) return true;
    return (!row->choose_one || chosen == 1) && TalentRowIsOpen(build, tree, row_index);
}

bool TalentBuildLegal(const TalentBuild *build, int points) {
    for (int tree = 0; tree < talent_catalog.tree_count; tree++)
        for (int row = 0; row < talent_catalog.trees[tree].row_count; row++)
            if (!TalentRowIsLegal(build, tree, row)) return false;
    return TalentPointsSpent(build) <= points;
}

bool TalentBuildEmpty(const TalentBuild *build) {
    for (int talent = 0; talent < talent_catalog.talent_count; talent++)
        if (build->ranks[talent] > 0) return false;
    return true;
}

bool TalentCanAdd(const TalentBuild *build, int points, int talent) {
    const TalentDef *def = TalentAt(talent);
    if (!def || build->ranks[talent] >= def->max_rank || !TalentRowIsOpen(build, def->tree, def->row)) return false;
    return TalentIsPerk(talent) || TalentPointsSpent(build) < points;
}

bool TalentAdd(TalentBuild *build, int points, int talent) {
    if (!TalentCanAdd(build, points, talent)) return false;
    const TalentRow *row = TalentRowOf(talent);
    for (int i = 0; row->choose_one && i < row->talent_count; i++) build->ranks[row->talents[i]] = 0;
    build->ranks[talent]++;
    return true;
}

static void TalentDropClosedPerks(TalentBuild *build) {
    for (int talent = 0; talent < talent_catalog.talent_count; talent++) {
        const TalentDef *def = &talent_catalog.talents[talent];
        if (TalentIsPerk(talent) && !TalentRowIsOpen(build, def->tree, def->row)) build->ranks[talent] = 0;
    }
}

bool TalentRemove(TalentBuild *build, int points, int talent) {
    if (TalentRank(build, talent) == 0) return false;
    TalentBuild reduced = *build;
    reduced.ranks[talent]--;
    TalentDropClosedPerks(&reduced);
    if (!TalentBuildLegal(&reduced, points)) return false;
    *build = reduced;
    return true;
}

bool TalentCanRemove(const TalentBuild *build, int points, int talent) {
    TalentBuild trial = *build;
    return TalentRemove(&trial, points, talent);
}

static bool TalentRaisesOnlyStats(const TalentDef *talent) {
    for (int i = 0; i < talent->effect_count; i++) {
        TalentEffect effect = talent->effects[i].effect;
        if (effect != TALENT_POWER && effect != TALENT_HEALTH && effect != TALENT_PACKMATE_POWER) return false;
    }
    return true;
}

TalentBuild TalentStatsOnly(const TalentBuild *build) {
    TalentBuild stats = *build;
    for (int talent = 0; talent < talent_catalog.talent_count; talent++)
        if (!TalentRaisesOnlyStats(&talent_catalog.talents[talent])) stats.ranks[talent] = 0;
    return stats;
}

cJSON *TalentBuildJson(const TalentBuild *build) {
    cJSON *json = cJSON_CreateObject();
    for (int talent = 0; json && talent < talent_catalog.talent_count; talent++)
        if (build->ranks[talent] > 0)
            cJSON_AddNumberToObject(json, talent_catalog.talents[talent].id, build->ranks[talent]);
    return json;
}

bool TalentBuildParse(const cJSON *json, TalentBuild *build) {
    memset(build, 0, sizeof(*build));
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, json) {
        int talent = TalentFromId(item->string);
        if (talent == TALENT_NONE || !cJSON_IsNumber(item)) return false;
        if (item->valueint < 1 || item->valueint > talent_catalog.talents[talent].max_rank) return false;
        build->ranks[talent] = (unsigned char)item->valueint;
    }
    return true;
}

static cJSON *talents_kept_unread;

cJSON *TalentsSave(const PlayerTalents *talents) {
    if (talents_kept_unread) return cJSON_Duplicate(talents_kept_unread, true);
    cJSON *root = cJSON_CreateObject();
    cJSON *squads = root ? cJSON_AddArrayToObject(root, TALENT_SQUADS_FIELD) : NULL;
    bool ok = squads != NULL;
    for (int squad = 0; ok && squad < PLAYER_MAX_SQUADS; squad++)
        ok = cJSON_AddItemToArray(squads, TalentBuildJson(&talents->squads[squad]));
    if (ok) return root;
    cJSON_Delete(root);
    return NULL;
}

void TalentsLoad(const cJSON *json, int experience, PlayerTalents *talents) {
    memset(talents, 0, sizeof(*talents));
    cJSON_Delete(talents_kept_unread);
    talents_kept_unread = TalentsAvailable() ? NULL : cJSON_Duplicate(json, true);
    const cJSON *squads = cJSON_GetObjectItemCaseSensitive(json, TALENT_SQUADS_FIELD);
    for (int squad = 0; squad < PLAYER_MAX_SQUADS; squad++) {
        TalentBuild *build = &talents->squads[squad];
        bool legal = TalentBuildParse(cJSON_GetArrayItem(squads, squad), build) &&
                     TalentBuildLegal(build, TalentPointsEarned(experience));
        if (!legal) *build = (TalentBuild){0};
    }
}
