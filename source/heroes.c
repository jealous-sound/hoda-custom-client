
#define HEROES_LEVEL_BADGE_TEXT_WIDTH 0.62f
#define HEROES_GEAR_COLUMN_WIDTH 64.0f
#define HEROES_DETAILS_WIDTH 440.0f
#define HEROES_DETAILS_ASPECT 0.78f
#define HEROES_DETAILS_BODY_ASPECT 0.93f
#define HEROES_DETAILS_PLAQUE_ASPECT 4.44f
#define HEROES_DETAILS_PLAQUE_HEIGHT 0.165f
#define HEROES_DETAILS_PIP_GAP 2.2f
#define HEROES_PULSE_PEAK_SCALE 1.15f
#define HEROES_STAT_CONTAINER_ASPECT 3.7f
#define HEROES_STAT_LABEL_ASPECT 3.5f
#define HEROES_STAT_LABEL_SLACK (1.0f - HEROES_STAT_LABEL_ASPECT / HEROES_STAT_CONTAINER_ASPECT)
#define HEROES_POWER_LABEL_X -0.57f
#define HEROES_HEALTH_LABEL_X 0.06f
#define HEROES_CRIT_LABEL_X -0.57f
#define HEROES_POWER_PULSE_X -0.97f
#define HEROES_HEALTH_PULSE_X -0.53f
#define HEROES_CRIT_PULSE_X 0.0f
#define HEROES_POWER_PULSE_SHIFT (HEROES_POWER_PULSE_X - HEROES_POWER_LABEL_X)
#define HEROES_HEALTH_PULSE_SHIFT (HEROES_HEALTH_PULSE_X - HEROES_HEALTH_LABEL_X)
#define HEROES_CRIT_PULSE_SHIFT (HEROES_CRIT_PULSE_X - HEROES_CRIT_LABEL_X)
#define HEROES_GEAR_BUTTON_GAP 6.0f
#define HEROES_GEAR_BUTTON_X (ROSTER_PANEL_WIDTH + HEROES_GEAR_BUTTON_GAP)
#define HEROES_DRAG_THRESHOLD 51.0f
#define ROSTER_PREFAB_WIDTH 2030.0f
#define ROSTER_PREFAB_HEIGHT 938.0f
#define ROSTER_PREFAB_TOP 72.0f
#define ROSTER_PANEL_DESIGN_WIDTH 278.0f
#define ROSTER_PANEL_WIDTH (ROSTER_PANEL_DESIGN_WIDTH * UiFullScaleWidth() / UI_DESIGN_W)
#define ROSTER_GRID_COLS 2
#define ROSTER_TRAY_FIXED_TOP 0.15f
#define ROSTER_TRAY_FIXED_BOTTOM 0.15f
#define TRAY_SLICES 3
#define ROSTER_MENU_ROW 65.0f
#define ROSTER_MENU_TOP 124.0f
#define ROSTER_MAX_GROUPS 64
#define ROSTER_MENU_LABEL_SCALE 0.38f
#define ROSTER_SCROLL_STEP 50.0f

typedef enum {
    HEROES_NONE,
    HEROES_QUEST,
    HEROES_PVP,
    HEROES_CONSUME,
    HEROES_FORTIFY,
    HEROES_RUNES,
    HEROES_GALLERY,
    HEROES_SQUAD
} HeroesButton;

typedef struct {
    bool shown;
    bool levelled;
    float gained_frac;
    float level_pulse;
    float crit_pulse;
} HeroCardTraining;

typedef struct {
    const Character *ch;
    FramedPortrait portrait;
    Texture2D coin;
    Texture2D init_icon;
    const char *name;
    const char *speed;
    char info[320];
    char description[1280];
    int level, max_level;
    int power, health, crit;
    float xp_frac;
    float desc_fs;
    HeroCardTraining training;
    bool gallery_preview;
} HeroCard;

typedef enum {
    ROSTER_FILTER_ALL,
    ROSTER_FILTER_EVENT,
    ROSTER_FILTER_DUPLICATES,
    ROSTER_FILTER_RED,
    ROSTER_FILTER_BLUE,
    ROSTER_FILTER_WHITE,
    ROSTER_FILTER_BLACK,
    ROSTER_FILTER_DUAL_FACTION,
    ROSTER_FILTER_LARGE,
    ROSTER_FILTER_COMMON,
    ROSTER_FILTER_UNCOMMON,
    ROSTER_FILTER_RARE,
    ROSTER_FILTER_EPIC,
    ROSTER_FILTER_LEGENDARY,
    ROSTER_FILTER_MYTHIC,
    ROSTER_FILTER_FORTIFIED,
    ROSTER_FILTER_GROUP,
    ROSTER_FILTER_TUTORIAL,
    ROSTER_FILTER_COUNT
} RosterFilter;

#define ROSTER_FILTER_FIXED_CHOICES ROSTER_FILTER_GROUP

static const char *const ROSTER_FILTER_KEYS[ROSTER_FILTER_COUNT] = {
    "ROSTER_FILTER_ALL_HEROES",
    "ROSTER_FILTER_EVENT",
    "HODA_ROSTER_FILTER_DUPLICATES",
    "ROSTER_FILTER_RED_FACTION",
    "ROSTER_FILTER_BLUE_FACTION",
    "ROSTER_FILTER_WHITE_FACTION",
    "ROSTER_FILTER_BLACK_FACTION",
    "ROSTER_FILTER_DUAL_FACTION",
    "ROSTER_FILTER_LARGE_CREATURES",
    "ROSTER_FILTER_COMMON",
    "ROSTER_FILTER_UNCOMMON",
    "ROSTER_FILTER_RARE",
    "HODA_ROSTER_FILTER_EPIC",
    "HODA_ROSTER_FILTER_LEGENDARY",
    "HODA_ROSTER_FILTER_MYTHIC",
    "ROSTER_FILTER_FORTIFY",
    "GALLERY_GROUP_TITLE",
    "ROSTER_FILTER_TUTORIAL",
};

typedef enum {
    ROSTER_SORT_RARITY,
    ROSTER_SORT_NEWEST,
    ROSTER_SORT_LEVEL,
    ROSTER_SORT_POWER,
    ROSTER_SORT_HEALTH,
    ROSTER_SORT_INITIATIVE,
    ROSTER_SORT_NAME,
    ROSTER_SORT_COUNT
} RosterSort;

static const char *const ROSTER_SORT_KEYS[ROSTER_SORT_COUNT] = {
    "UNIT_DETAIL_RARITY",
    "ROSTER_FILTER_NEWEST",
    "LEADERBOARD_LEVEL",
    "UNIT_DETAIL_POWER",
    "UNIT_DETAIL_HEALTH",
    "buff-type-initiative",
    "ALLY_NAME",
};

typedef enum {
    ROSTER_MENU_NONE,
    ROSTER_MENU_FILTER,
    ROSTER_MENU_SORT,
} RosterMenu;

typedef struct {
    RosterFilter filter;
    char group[CHARACTER_GROUP_KEY_CAPACITY];
    int count;
} RosterFilterRow;

#define ROSTER_FILTER_ROW_CAPACITY (ROSTER_FILTER_FIXED_CHOICES + ROSTER_MAX_GROUPS)

typedef struct {
    const PvpEvent *event;
    bool has_copies[PLAYER_ROSTER_CAPACITY];
} RosterFilterFacts;

typedef struct {
    int order[PLAYER_ROSTER_CAPACITY];
    int order_count;
    RosterSort sort;
    bool sort_reversed;
    RosterFilter filter;
    char group[CHARACTER_GROUP_KEY_CAPACITY];
    long long event_cycle;
    bool shows_original_rarity;
    RosterMenu menu;
    RosterFilterRow filter_rows[ROSTER_FILTER_ROW_CAPACITY];
    int filter_row_count;
    float menu_scroll;
    float scroll;
    DragScroll menu_drag;
    DragScroll drag;
    bool pin_squad;
    int pinned_squad;
    int pinned_units[SQUAD_SLOT_COUNT];
    Button category, sort_button;
} Roster;

typedef struct {
    float progress;
    bool maxed;
    bool grey_bar;
    Texture2D unlock_icon;
    bool in_squad;
    bool in_use;
    bool selected;
    bool fortified;
    bool away;
} RosterCardState;

typedef void (*RosterCardDrawFn)(const HeroCard *card, Rectangle cell, int roster_index, const void *context);

typedef struct {
    Button gray;
    Button gold;
    Button gear;
    Button train;
    Button fortify;
    Button runes;
    Button gallery;
    Button squad;

    HeroCard *cards;
    int card_count;
    int card_capacity;
    int selected;
    Roster roster;

    SquadTabs squad_tabs;

    int press_card;
    Vector2 press_pos;
    bool details_close_armed;
    int drag_request;
    int drag_icon;
} Heroes;

bool GearViewIsOpen(void);

int HeroesTakeDragRequest(Heroes *h) {
    int req = h->drag_request;
    h->drag_request = -1;
    return req;
}

static void HeroesFormat2(char *dst, int cap, const char *fmt, const char *a0, const char *a1) {
    int n = 0;
    for (const char *c = fmt; *c && n < cap - 1;) {
        if (c[0] == '{' && (c[1] == '0' || c[1] == '1') && c[2] == '}') {
            const char *src = c[1] == '0' ? a0 : a1;
            while (*src && n < cap - 1) dst[n++] = *src++;
            c += 3;
        } else {
            dst[n++] = *c++;
        }
    }
    dst[n] = '\0';
}

static void HeroesAppendList(char *dst, int cap, const char *item) {
    int len = (int)strlen(dst);
    snprintf(dst + len, cap - len, "%s%s", dst[0] ? ", " : "", item);
}

static void HeroesAppendSentence(char *dst, int cap, const char *sentence) {
    if (!sentence[0]) return;
    int len = (int)strlen(dst);
    snprintf(dst + len, cap - len, "%s%s", len ? "  " : "", sentence);
}

const char *HeroRarityName(const Character *ch) {
    static const char *const keys[RARITY_MYTHIC + 1] = {
        [RARITY_COMMON] = "RARITY_COMMON",
        [RARITY_UNCOMMON] = "RARITY_UNCOMMON",
        [RARITY_RARE] = "RARITY_RARE",
        [RARITY_EPIC] = "RARITY_EPIC",
        [RARITY_LEGENDARY] = "RARITY_LEGENDARY",
        [RARITY_MYTHIC] = "HODA_RARITY_MYTHIC",
    };
    return LocGet(keys[CharacterShownRarity(ch)]);
}

Color HeroRarityColor(const Character *ch) {
    static const Color colors[RARITY_MYTHIC + 1] = {
        [RARITY_COMMON] = {195, 141, 77, 255},
        [RARITY_UNCOMMON] = {173, 171, 163, 255},
        [RARITY_RARE] = {255, 242, 154, 255},
        [RARITY_EPIC] = {236, 78, 68, 255},
        [RARITY_LEGENDARY] = {182, 252, 240, 255},
        [RARITY_MYTHIC] = {255, 0, 255, 255},
    };
    return colors[CharacterShownRarity(ch)];
}

static FramedPortrait HeroPortraitLoad(const Character *ch) {
    return FramedPortraitLoad(ch->icon_prefab[ch->tier], PortraitRarityOf(ch));
}

Texture2D HeroCardPortrait(const HeroCard *card) {
    const Character *ch = card->ch;
    FramedPortrait *held = &((HeroCard *)card)->portrait;
    return FramedPortraitTexture(held, ch->icon_prefab[ch->tier], PortraitRarityOf(ch));
}

static void HeroCardBuild(HeroCard *card, const Character *ch) {
    card->ch = ch;
    card->coin = GuiTex(ch->giant || ch->faction == FACTION_ALL ? GUI_COIN_LARGE : GUI_COIN_LARGE + (int)ch->faction);

    card->name = CharacterName(ch);

    card->speed = LocGet(
        ch->speed == SPEED_QUICK  ? "INITIATIVE_FAST"
        : ch->speed == SPEED_SLOW ? "INITIATIVE_SLOW"
                                  : "INITIATIVE_MEDIUM"
    );
    card->init_icon = GuiTex(
        ch->speed == SPEED_QUICK  ? GUI_DETAILS_INIT_QUICK
        : ch->speed == SPEED_SLOW ? GUI_DETAILS_INIT_SLOW
                                  : GUI_DETAILS_INIT_NORMAL
    );

    {
        char factions[128] = "";
        if (ch->giant) HeroesAppendList(factions, sizeof(factions), LocGet("UNIT_DETAIL_FACTION_GIANT"));
        if (FactionIsBlack(ch->faction))
            HeroesAppendList(factions, sizeof(factions), LocGet("UNIT_DETAIL_FACTION_BLACK"));
        if (FactionIsWhite(ch->faction))
            HeroesAppendList(factions, sizeof(factions), LocGet("UNIT_DETAIL_FACTION_WHITE"));
        if (FactionIsRed(ch->faction)) HeroesAppendList(factions, sizeof(factions), LocGet("UNIT_DETAIL_FACTION_RED"));
        if (FactionIsBlue(ch->faction))
            HeroesAppendList(factions, sizeof(factions), LocGet("UNIT_DETAIL_FACTION_BLUE"));

        char groups[256] = "";
        for (int g = 0; g < ch->group_count; g++)
            HeroesAppendList(groups, sizeof(groups), CharacterGroupTitle(ch->groups[g]));
        LocFormat2(card->info, sizeof(card->info), "UNIT_DETAIL_FACTION_GROUP_LABEL_FORMAT", factions, groups);
    }

    {
        StrCopy(card->description, sizeof(card->description), CharacterAbilityText(ch->ability));
        if (ch->equipped_rune[0])
            HeroesAppendSentence(card->description, sizeof(card->description), CharacterLocText(ch->equipped_rune));
        if (ch->target_weight[0])
            HeroesAppendSentence(card->description, sizeof(card->description), CharacterLocText(ch->target_weight));
    }

    const TierStats *stats = &ch->stats[ch->tier];
    card->level = ch->level;
    card->max_level = stats->max_level;
    card->power = CharacterStatPower(ch);
    card->health = CharacterStatHealth(ch);
    card->crit = ch->crit_chance > CONSUME_BASE_CRIT_CHANCE ? ch->crit_chance : CONSUME_BASE_CRIT_CHANCE;
    card->xp_frac = ch->level >= stats->max_level
                        ? 1.0f
                        : ConsumeBandFraction(ConsumeProfileFor(ch)->level_table, ch->level, ch->xp);
    card->desc_fs = 0.0f;
}

typedef struct {
    float x;
    float y;
    bool fill_height;
} RosterAnchor;

static const RosterAnchor ROSTER_TOP_LEFT = {0.0f, 0.0f, false};
static const RosterAnchor ROSTER_FILL_LEFT = {0.0f, 0.0f, true};
static const RosterAnchor ROSTER_BOTTOM_LEFT = {0.0f, 1.0f, false};
static const RosterAnchor ROSTER_TOP_CENTRE = {0.5f, 0.0f, false};
static const RosterAnchor ROSTER_MIDDLE_CENTRE = {0.5f, 0.5f, false};
static const RosterAnchor ROSTER_BOTTOM_CENTRE = {0.5f, 1.0f, false};
static const RosterAnchor ROSTER_MIDDLE_RIGHT = {1.0f, 0.5f, false};
static const RosterAnchor ROSTER_BOTTOM_RIGHT = {1.0f, 1.0f, false};

static float RosterPrefabScale(void) {
    return (UI_DESIGN_H - ROSTER_PREFAB_TOP) / ROSTER_PREFAB_HEIGHT;
}

static Rectangle RosterPxAt(RosterAnchor anchor, float x, float y, float w, float h) {
    float sx = UiFullScaleWidth() / ROSTER_PREFAB_WIDTH, sy = RosterPrefabScale();
    Rectangle r = {x * sx + UiSpareWidth() * anchor.x, ROSTER_PREFAB_TOP + y * sy, w * sx, h * sy};
    if (anchor.fill_height)
        r.height += UiSpareHeight();
    else
        r.y += UiSpareHeight() * anchor.y;
    return r;
}

static Rectangle RosterPx(float x, float y, float w, float h) {
    return RosterPxAt(ROSTER_TOP_LEFT, x, y, w, h);
}

static void TrayDrawStretchedMiddle(Texture2D tray, Rectangle full, float top_share, float bottom_share, Color tint) {
    float top = full.height * top_share, bottom = full.height * bottom_share;
    float source_top = tray.height * top_share, source_bottom = tray.height * bottom_share;
    float stretched = full.height - top - bottom + UiSpareHeight();
    Rectangle sources[TRAY_SLICES] = {
        {0.0f, 0.0f, (float)tray.width, source_top},
        {0.0f, source_top, (float)tray.width, tray.height - source_top - source_bottom},
        {0.0f, tray.height - source_bottom, (float)tray.width, source_bottom},
    };
    Rectangle targets[TRAY_SLICES] = {
        {full.x, full.y, full.width, top},
        {full.x, full.y + top, full.width, stretched},
        {full.x, full.y + top + stretched, full.width, bottom},
    };
    for (int i = 0; i < TRAY_SLICES; i++)
        DrawTexturePro(tray, sources[i], targets[i], (Vector2){0.0f, 0.0f}, 0.0f, tint);
}

static void RosterDrawTray(void) {
    Rectangle full = RosterPx(-7.0f, 0.0f, 455.0f, 938.0f);
    TrayDrawStretchedMiddle(GuiTex(GUI_CONSUME_TRAY), full, ROSTER_TRAY_FIXED_TOP, ROSTER_TRAY_FIXED_BOTTOM, WHITE);
}

static Rectangle RosterGridView(void) {
    return RosterPxAt(ROSTER_FILL_LEFT, 8.0f, 120.0f, 375.0f, 704.0f);
}

static Rectangle RosterTileRect(const Roster *r, int index) {
    Rectangle view = RosterGridView();
    float cell = view.width / ROSTER_GRID_COLS;
    return (Rectangle){
        view.x + (index % ROSTER_GRID_COLS) * cell, view.y + (index / ROSTER_GRID_COLS) * cell - r->scroll, cell, cell
    };
}

static int RosterCompareIds(const void *left, const void *right) {
    return strcmp((*(const Character *const *)left)->id, (*(const Character *const *)right)->id);
}

static void RosterMarkCopies(bool has_copies[PLAYER_ROSTER_CAPACITY], const Player *p) {
    static const Character *by_id[PLAYER_ROSTER_CAPACITY];
    for (int i = 0; i < p->roster_count; i++) {
        by_id[i] = &p->roster[i];
        has_copies[i] = false;
    }
    qsort(by_id, (size_t)p->roster_count, sizeof(*by_id), RosterCompareIds);
    for (int i = 1; i < p->roster_count; i++) {
        if (strcmp(by_id[i - 1]->id, by_id[i]->id) != 0) continue;
        has_copies[by_id[i - 1] - p->roster] = true;
        has_copies[by_id[i] - p->roster] = true;
    }
}

static long long RosterEventCycle(void) {
    return PvpEventCycle(ServerNow());
}

static const RosterFilterFacts *RosterGatherFilterFacts(const Player *p, long long event_cycle) {
    static RosterFilterFacts facts;
    facts.event = PvpEventForCycle(event_cycle);
    RosterMarkCopies(facts.has_copies, p);
    return &facts;
}

static bool RosterFilterAccepts(
    RosterFilter filter, const char *group, const RosterFilterFacts *facts, const Player *p, int index
) {
    const Character *ch = &p->roster[index];
    switch (filter) {
        case ROSTER_FILTER_EVENT:
            return PvpEventFavoursHero(facts->event, ch);
        case ROSTER_FILTER_DUPLICATES:
            return facts->has_copies[index];
        case ROSTER_FILTER_RED:
            return !ch->giant && FactionIsRed(ch->faction);
        case ROSTER_FILTER_BLUE:
            return !ch->giant && FactionIsBlue(ch->faction);
        case ROSTER_FILTER_WHITE:
            return !ch->giant && FactionIsWhite(ch->faction);
        case ROSTER_FILTER_BLACK:
            return !ch->giant && FactionIsBlack(ch->faction);
        case ROSTER_FILTER_DUAL_FACTION:
            return !ch->giant && FactionIsDual(ch->faction);
        case ROSTER_FILTER_LARGE:
            return ch->giant;
        case ROSTER_FILTER_COMMON:
            return CharacterShownRarity(ch) == RARITY_COMMON;
        case ROSTER_FILTER_UNCOMMON:
            return CharacterShownRarity(ch) == RARITY_UNCOMMON;
        case ROSTER_FILTER_RARE:
            return CharacterShownRarity(ch) == RARITY_RARE;
        case ROSTER_FILTER_EPIC:
            return CharacterShownRarity(ch) == RARITY_EPIC;
        case ROSTER_FILTER_LEGENDARY:
            return CharacterShownRarity(ch) == RARITY_LEGENDARY;
        case ROSTER_FILTER_MYTHIC:
            return CharacterShownRarity(ch) == RARITY_MYTHIC;
        case ROSTER_FILTER_FORTIFIED:
            return FortifyHasChildren(ch);
        case ROSTER_FILTER_GROUP:
            return CharacterInGroup(ch, group);
        case ROSTER_FILTER_TUTORIAL:
            return TutorialMockStoreUnit(ch);
        default:
            return true;
    }
}

static int RosterCompareOrder(const Character *a, const Character *b) {
    Rarity a_rarity = CharacterShownRarity(a), b_rarity = CharacterShownRarity(b);
    if (a_rarity != b_rarity) return (int)b_rarity - (int)a_rarity;
    if (a->tier != b->tier) return (int)b->tier - (int)a->tier;
    if (a->level != b->level) return b->level - a->level;
    return strcmp(a->id, b->id);
}

typedef struct {
    int pin;
    long long rank;
    const char *name;
} RosterSortKey;

static long long RosterSortRank(RosterSort sort, const Character *ch) {
    switch (sort) {
        case ROSTER_SORT_NEWEST:
            return (long long)ch->instance_id;
        case ROSTER_SORT_LEVEL:
            return ch->level;
        case ROSTER_SORT_POWER:
            return CharacterStatPower(ch);
        case ROSTER_SORT_HEALTH:
            return CharacterStatHealth(ch);
        case ROSTER_SORT_INITIATIVE:
            return ch->speed;
        default:
            return 0;
    }
}

static int RosterPinRank(const Roster *r, const Player *p, int index) {
    return r->pin_squad && PlayerSquadFindUnit(p, p->current_squad, index) < 0;
}

static int RosterCompareEntries(const Roster *r, const Player *p, const RosterSortKey *keys, int a, int b) {
    int pin_order = keys[a].pin - keys[b].pin;
    if (pin_order != 0) return pin_order;
    int order = 0;
    if (keys[a].rank != keys[b].rank)
        order = keys[a].rank < keys[b].rank ? 1 : -1;
    else if (r->sort == ROSTER_SORT_NAME)
        order = strcasecmp(keys[a].name, keys[b].name);
    if (order == 0) order = RosterCompareOrder(&p->roster[a], &p->roster[b]);
    return r->sort_reversed ? -order : order;
}

static void RosterRefreshOrder(Roster *r, const Player *p) {
    static RosterSortKey keys[PLAYER_ROSTER_CAPACITY];
    r->order_count = 0;
    r->event_cycle = RosterEventCycle();
    r->shows_original_rarity = OriginalRarityShown();
    const RosterFilterFacts *facts = RosterGatherFilterFacts(p, r->event_cycle);
    for (int i = 0; i < p->roster_count; i++) {
        const Character *ch = &p->roster[i];
        if (!RosterFilterAccepts(r->filter, r->group, facts, p, i)) continue;
        keys[i] = (RosterSortKey){
            .pin = RosterPinRank(r, p, i),
            .rank = RosterSortRank(r->sort, ch),
            .name = r->sort == ROSTER_SORT_NAME ? CharacterName(ch) : "",
        };
        int slot = r->order_count++;
        while (slot > 0 && RosterCompareEntries(r, p, keys, r->order[slot - 1], i) > 0) {
            r->order[slot] = r->order[slot - 1];
            slot--;
        }
        r->order[slot] = i;
    }
}

static void RosterSyncPinnedSquad(Roster *r, const Player *p) {
    int units[SQUAD_SLOT_COUNT];
    for (int s = 0; s < SQUAD_SLOT_COUNT; s++) units[s] = PlayerSquadUnitAt(p, p->current_squad, s);
    bool squad_switched = r->pinned_squad != p->current_squad;
    if (!squad_switched && memcmp(units, r->pinned_units, sizeof(units)) == 0) return;
    if (squad_switched) r->scroll = 0.0f;
    r->pinned_squad = p->current_squad;
    memcpy(r->pinned_units, units, sizeof(units));
    RosterRefreshOrder(r, p);
}

static void RosterSyncEvent(Roster *r, const Player *p) {
    if (r->filter == ROSTER_FILTER_EVENT && r->event_cycle != RosterEventCycle()) RosterRefreshOrder(r, p);
}

static void RosterInitialize(Roster *r, const Player *p) {
    memset(r, 0, sizeof(*r));
    Font font = GuiFont(FNT_COOL);
    Vector2 anchor = {0.5f, 0.5f};
    r->category = ButtonLoadText(GUI_CONSUME_CATEGORY, GUI_CONSUME_CATEGORY_ON, "", font, anchor, 0.42f);
    r->sort_button = ButtonLoadText(GUI_CONSUME_CATEGORY, GUI_CONSUME_CATEGORY_ON, "", font, anchor, 0.38f);
    RosterRefreshOrder(r, p);
}

static int RosterCompareGroupTitles(const void *left, const void *right) {
    return strcasecmp(CharacterGroupTitle((const char *)left), CharacterGroupTitle((const char *)right));
}

static int RosterOwnedGroups(const Player *p, char groups[][CHARACTER_GROUP_KEY_CAPACITY]) {
    int count = 0;
    for (int i = 0; i < p->roster_count; i++) {
        const Character *ch = &p->roster[i];
        for (int g = 0; g < ch->group_count; g++) {
            bool listed = false;
            for (int known = 0; known < count && !listed; known++) listed = !strcmp(groups[known], ch->groups[g]);
            if (!listed && count < ROSTER_MAX_GROUPS)
                StrCopy(groups[count++], CHARACTER_GROUP_KEY_CAPACITY, ch->groups[g]);
        }
    }
    qsort(groups, (size_t)count, CHARACTER_GROUP_KEY_CAPACITY, RosterCompareGroupTitles);
    return count;
}

static void
RosterAddFilterRow(Roster *r, const Player *p, const RosterFilterFacts *facts, RosterFilter filter, const char *group) {
    RosterFilterRow *row = &r->filter_rows[r->filter_row_count++];
    *row = (RosterFilterRow){.filter = filter};
    StrCopy(row->group, sizeof(row->group), group);
    for (int i = 0; i < p->roster_count; i++) row->count += RosterFilterAccepts(filter, group, facts, p, i);
}

static void RosterOpenMenu(Roster *r, const Player *p, RosterMenu menu) {
    r->menu = menu;
    r->menu_scroll = 0.0f;
    if (menu != ROSTER_MENU_FILTER) return;
    r->filter_row_count = 0;
    const RosterFilterFacts *facts = RosterGatherFilterFacts(p, RosterEventCycle());
    for (int filter = 0; filter < ROSTER_FILTER_FIXED_CHOICES; filter++)
        RosterAddFilterRow(r, p, facts, (RosterFilter)filter, "");
    char groups[ROSTER_MAX_GROUPS][CHARACTER_GROUP_KEY_CAPACITY];
    int group_count = RosterOwnedGroups(p, groups);
    for (int g = 0; g < group_count; g++) RosterAddFilterRow(r, p, facts, ROSTER_FILTER_GROUP, groups[g]);
}

static void RosterFollowShownRarity(Roster *r, const Player *p) {
    if (r->shows_original_rarity == OriginalRarityShown()) return;
    RosterRefreshOrder(r, p);
    if (r->menu == ROSTER_MENU_FILTER) RosterOpenMenu(r, p, r->menu);
}

static void RosterToggleMenu(Roster *r, const Player *p, RosterMenu menu) {
    if (r->menu == menu)
        r->menu = ROSTER_MENU_NONE;
    else
        RosterOpenMenu(r, p, menu);
    GuiSoundPlay(SND_UI_TAB);
}

static const char *RosterFilterTitle(RosterFilter filter, const char *group) {
    return filter == ROSTER_FILTER_GROUP ? CharacterGroupTitle(group) : LocGet(ROSTER_FILTER_KEYS[filter]);
}

static void RosterApplyChoice(Roster *r, const Player *p) {
    r->menu = ROSTER_MENU_NONE;
    r->scroll = 0.0f;
    RosterRefreshOrder(r, p);
    GuiSoundPlay(SND_UI_TAB);
}

static void RosterPickFilter(Roster *r, const Player *p, const RosterFilterRow *row) {
    r->filter = row->filter;
    StrCopy(r->group, sizeof(r->group), row->group);
    RosterApplyChoice(r, p);
}

static void RosterPickSort(Roster *r, const Player *p, RosterSort sort) {
    r->sort_reversed = r->sort == sort && !r->sort_reversed;
    r->sort = sort;
    RosterApplyChoice(r, p);
}

static Rectangle RosterMenuRowRect(const Roster *r, int index) {
    Rectangle row = RosterPx(8.0f, ROSTER_MENU_TOP + index * ROSTER_MENU_ROW, 378.0f, 70.0f);
    row.y -= r->menu_scroll;
    return row;
}

static void RosterDrawSortDirection(Rectangle row, bool reversed) {
    float half = row.height * 0.14f;
    Vector2 centre = {row.x + row.width - row.height * 0.5f, row.y + row.height * 0.5f};
    float tip = reversed ? -half : half;
    Vector2 left = {centre.x - half, centre.y - tip * 0.6f}, right = {centre.x + half, centre.y - tip * 0.6f};
    Vector2 point = {centre.x, centre.y + tip * 0.6f};
    if (reversed)
        DrawTriangle(left, right, point, WHITE);
    else
        DrawTriangle(left, point, right, WHITE);
}

static void RosterDrawMenuLabel(Font font, const char *label, Rectangle row, Color tint) {
    float size = row.height * ROSTER_MENU_LABEL_SCALE;
    float width = MeasureTextEx(font, label, size, 1.0f).x;
    float room = row.width * BUTTON_LABEL_MAX_WIDTH;
    if (width > room) size *= room / width;
    UiDrawTextCentered(font, label, row, size, tint);
}

static int RosterMenuRowCount(const Roster *r) {
    return r->menu == ROSTER_MENU_FILTER ? r->filter_row_count : ROSTER_SORT_COUNT;
}

static void RosterDrawMenu(Roster *r, const Player *p, bool input) {
    Font font = GuiFont(FNT_COOL);
    Rectangle view = RosterGridView();
    int count = RosterMenuRowCount(r);
    float content_bottom = RosterMenuRowRect(r, count - 1).y + r->menu_scroll + RosterMenuRowRect(r, 0).height;
    bool over = input && CheckCollisionPointRec(UiMouse(), view);
    if (over) r->menu_scroll -= GetMouseWheelMove() * ROSTER_SCROLL_STEP;
    DragScrollUpdate(&r->menu_drag, &r->menu_scroll, view, input);
    r->menu_scroll = Clamp(r->menu_scroll, 0.0f, fmaxf(content_bottom - (view.y + view.height), 0.0f));
    bool released = over && !DragScrolling(&r->menu_drag) && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    float ui = UiScale();
    BeginScissorMode(0, (int)(view.y * ui), (int)(ROSTER_PANEL_WIDTH * ui), (int)(view.height * ui));
    for (int i = 0; i < count; i++) {
        Rectangle row = RosterMenuRowRect(r, i);
        if (row.y + row.height < view.y || row.y > view.y + view.height) continue;
        bool selected, enabled = true;
        const char *label;
        if (r->menu == ROSTER_MENU_FILTER) {
            const RosterFilterRow *choice = &r->filter_rows[i];
            selected = r->filter == choice->filter &&
                       (choice->filter != ROSTER_FILTER_GROUP || !strcmp(r->group, choice->group));
            enabled = choice->count > 0 || choice->filter == ROSTER_FILTER_ALL;
            label = TextFormat("%s(%d)", RosterFilterTitle(choice->filter, choice->group), choice->count);
        } else {
            selected = r->sort == (RosterSort)i;
            label = LocGet(ROSTER_SORT_KEYS[i]);
        }
        Color tint = enabled ? WHITE : GRAY;
        UiDrawTexture(GuiTex(selected ? GUI_CONSUME_CATEGORY_ON : GUI_CONSUME_CATEGORY), row, tint);
        RosterDrawMenuLabel(font, label, row, tint);
        if (selected && r->menu == ROSTER_MENU_SORT) RosterDrawSortDirection(row, r->sort_reversed);
        if (!released || !enabled || !CheckCollisionPointRec(UiMouse(), row)) continue;
        if (r->menu == ROSTER_MENU_FILTER)
            RosterPickFilter(r, p, &r->filter_rows[i]);
        else
            RosterPickSort(r, p, (RosterSort)i);
        break;
    }
    EndScissorMode();
}

static bool RosterScrolling(const Roster *r) {
    return r->menu == ROSTER_MENU_NONE && DragScrolling(&r->drag);
}

static int
RosterDraw(Roster *r, const HeroCard *cards, const Player *p, bool input, RosterCardDrawFn draw, const void *context) {
    RosterSyncEvent(r, p);
    RosterFollowShownRarity(r, p);
    RosterDrawTray();

    r->category.label = RosterFilterTitle(r->filter, r->group);
    if (ButtonDrawEx(&r->category, RosterPx(16.0f, 56.0f, 226.0f, 68.0f), input))
        RosterToggleMenu(r, p, ROSTER_MENU_FILTER);
    r->sort_button.label = LocGet(ROSTER_SORT_KEYS[r->sort]);
    if (ButtonDrawEx(&r->sort_button, RosterPx(246.0f, 56.0f, 150.0f, 68.0f), input))
        RosterToggleMenu(r, p, ROSTER_MENU_SORT);

    if (r->menu != ROSTER_MENU_NONE) {
        RosterDrawMenu(r, p, input);
        return -1;
    }

    Rectangle view = RosterGridView();
    int rows = (r->order_count + ROSTER_GRID_COLS - 1) / ROSTER_GRID_COLS;
    float cell = view.width / ROSTER_GRID_COLS;
    float max_scroll = fmaxf(rows * cell - view.height, 0.0f);
    bool over = input && CheckCollisionPointRec(UiMouse(), view);
    if (over) r->scroll -= GetMouseWheelMove() * ROSTER_SCROLL_STEP;
    DragScrollUpdate(&r->drag, &r->scroll, view, input);
    r->scroll = Clamp(r->scroll, 0.0f, max_scroll);

    int hovered = -1;
    float ui = UiScale();
    BeginScissorMode(0, (int)(view.y * ui), (int)(ROSTER_PANEL_WIDTH * ui), (int)(view.height * ui));
    for (int i = 0; i < r->order_count; i++) {
        Rectangle tile = RosterTileRect(r, i);
        if (tile.y + tile.height < view.y || tile.y > view.y + view.height) continue;
        int index = r->order[i];
        draw(&cards[index], tile, index, context);
        if (over && CheckCollisionPointRec(UiMouse(), tile)) hovered = index;
    }
    EndScissorMode();
    return hovered;
}

void HeroesInitialize(Heroes *h, const Player *p) {
    Font font = GuiFont(FNT_COOL);
    Vector2 anchor = {0.5f, 0.5f};
    float scale = 0.35f;
    Vector2 icon_anchor = {0.5f, 0.72f};
    float icon_scale = 0.15f;
    h->gray = ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, LocGet("NEXUS_BUTTON_LOC_STRING"), font, anchor, scale);
    h->gold = ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, LocGet("BUTTON_MAINSCREEN_BATTLE"), font, anchor, scale);
    h->gear =
        ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, LocGet("HODA_GEAR_REVEAL_WINDOW_TITLE"), font, anchor, 0.25f);
    h->train =
        ButtonLoadText(GUI_BTN_TRAIN, GUI_BTN_TRAIN_ON, LocGet("TRAIN_BUTTON_LABEL"), font, icon_anchor, icon_scale);
    h->fortify = ButtonLoadText(
        GUI_BTN_FORTIFY, GUI_BTN_FORTIFY_ON, LocGet("FORTIFY_BUTTON_LABEL"), font, icon_anchor, icon_scale
    );
    h->runes =
        ButtonLoadText(GUI_BTN_RUNES, GUI_BTN_RUNES_ON, LocGet("RUNES_BUTTON_LABEL"), font, icon_anchor, icon_scale);
    h->gallery = ButtonLoadText(
        GUI_BTN_GALLERY, GUI_BTN_GALLERY_ON, LocGet("BUTTON_MAINSCREEN_GALLERY"), font, icon_anchor, icon_scale
    );
    h->squad =
        ButtonLoadText(GUI_BTN_SQUAD, GUI_BTN_SQUAD_ON, LocGet("SQUAD_BUTTON_LABEL"), font, icon_anchor, icon_scale);
    ButtonSetClickSound(&h->train, SND_UI_BIG_BUTTON);
    ButtonSetClickSound(&h->fortify, SND_UI_BIG_BUTTON);
    ButtonSetClickSound(&h->runes, SND_UI_BIG_BUTTON);
    ButtonSetClickSound(&h->gallery, SND_UI_BIG_BUTTON);
    ButtonDisableClickSound(&h->squad);

    h->card_capacity = p->roster_capacity > 0 ? p->roster_capacity : p->roster_count;
    h->cards = (HeroCard *)MemAlloc((size_t)h->card_capacity * sizeof(HeroCard));
    h->card_count = p->roster_count;
    h->selected = -1;
    h->squad_tabs = (SquadTabs){.followed_squad = -1};
    h->press_card = -1;
    h->details_close_armed = false;
    h->drag_request = -1;
    h->drag_icon = -1;
    for (int i = 0; i < p->roster_count; i++) {
        HeroCard *card = &h->cards[i];
        const Character *ch = &p->roster[i];
        HeroCardBuild(card, ch);
        card->portrait = HeroPortraitLoad(ch);
        LoadingScreenAdvanceWithin(STARTUP_BATTLE, STARTUP_HERO_PORTRAITS, i + 1, p->roster_count);
    }
    RosterInitialize(&h->roster, p);
    h->roster.pin_squad = true;
    h->roster.pinned_squad = -1;
}

bool HeroesSyncRoster(Heroes *h, const Player *p) {
    if (p->roster_count < h->card_count || p->roster_count > h->card_capacity) {
        TraceLog(
            LOG_ERROR,
            "Heroes: cannot sync %d roster entries into card capacity %d (currently %d)",
            p->roster_count,
            h->card_capacity,
            h->card_count
        );
        return false;
    }
    for (int i = h->card_count; i < p->roster_count; i++) {
        HeroCard *card = &h->cards[i];
        const Character *ch = &p->roster[i];
        HeroCardBuild(card, ch);
        card->portrait = HeroPortraitLoad(ch);
    }
    h->card_count = p->roster_count;
    RosterRefreshOrder(&h->roster, p);
    return true;
}

bool HeroStarsViewDialogOpen(void);

bool HeroesBoardInputBlocked(const Heroes *h) {
    return h->selected >= 0 || GearViewIsOpen() || HeroStarsViewDialogOpen();
}

bool HeroesCloseDetails(Heroes *h) {
    if (h->selected < 0) return false;
    h->selected = -1;
    h->details_close_armed = false;
    return true;
}

void HeroesRebuildCard(Heroes *h, const Player *p, int index) {
    HeroCardBuild(&h->cards[index], &p->roster[index]);
    RosterRefreshOrder(&h->roster, p);
}

void HeroesApplyConsume(Heroes *h, const Player *p, const int *seeds, int seed_count, int target) {
    bool *removed = (bool *)MemAlloc((unsigned int)h->card_count);
    for (int i = 0; i < seed_count; i++) {
        removed[seeds[i]] = true;
        FramedPortraitUnload(&h->cards[seeds[i]].portrait);
    }
    int kept = 0;
    for (int i = 0; i < h->card_count; i++) {
        if (removed[i]) continue;
        if (kept != i) h->cards[kept] = h->cards[i];
        h->cards[kept].ch = &p->roster[kept];
        kept++;
    }
    MemFree(removed);
    h->card_count = kept;
    h->selected = -1;
    h->press_card = -1;
    h->drag_icon = -1;

    HeroCard *card = &h->cards[target];
    const Character *ch = &p->roster[target];
    FramedPortraitUnload(&card->portrait);
    HeroCardBuild(card, ch);
    card->portrait = HeroPortraitLoad(ch);
    RosterRefreshOrder(&h->roster, p);
}

void HeroesDestroy(Heroes *h) {
    for (int i = 0; i < h->card_count; i++) FramedPortraitUnload(&h->cards[i].portrait);
    MemFree(h->cards);
    h->cards = NULL;
    h->card_count = 0;
    h->card_capacity = 0;
}

#define HEROES_RICH_GREEN_ON_DARK ((Color){51, 204, 51, 255})

static Color HeroesRichColor(const char *name, Color base) {
    if (name[0] == '#') {
        unsigned value = 0;
        int digits = (int)strlen(name + 1);
        if ((digits == 6 || digits == 8) && sscanf(name + 1, "%x", &value) == 1) {
            if (digits == 8) value >>= 8;
            return (Color){(value >> 16) & 255, (value >> 8) & 255, value & 255, 255};
        }
        return base;
    }
    if (!strcasecmp(name, "green")) return HEROES_RICH_GREEN_ON_DARK;
    if (!strcasecmp(name, "red")) return (Color){255, 0, 0, 255};
    if (!strcasecmp(name, "orange")) return (Color){255, 165, 0, 255};
    if (!strcasecmp(name, "grey") || !strcasecmp(name, "gray")) return (Color){128, 128, 128, 255};
    if (!strcasecmp(name, "yellow")) return (Color){255, 255, 0, 255};
    if (!strcasecmp(name, "white")) return WHITE;
    return base;
}

typedef enum {
    HEROES_RICH_END,
    HEROES_RICH_SPACE,
    HEROES_RICH_NEWLINE,
    HEROES_RICH_COLOR_OPEN,
    HEROES_RICH_COLOR_CLOSE,
    HEROES_RICH_TEXT,
} HeroesRichTokenKind;

typedef struct {
    HeroesRichTokenKind kind;
    int bytes;
    Color color;
} HeroesRichToken;

static bool HeroesAsciiPrefix(const char *text, const char *prefix) {
    while (*prefix) {
        char a = *text++, b = *prefix++;
        if (a >= 'A' && a <= 'Z') a += 'a' - 'A';
        if (b >= 'A' && b <= 'Z') b += 'a' - 'A';
        if (a != b) return false;
    }
    return true;
}

static HeroesRichToken HeroesRichNextToken(const char *text, Color base) {
    HeroesRichToken token = {.kind = HEROES_RICH_END, .color = base};
    if (!text || !text[0]) return token;
    if (text[0] == ' ') return (HeroesRichToken){HEROES_RICH_SPACE, 1, base};
    if (text[0] == '\n') return (HeroesRichToken){HEROES_RICH_NEWLINE, 1, base};
    if (text[0] == '\\' && text[1] == 'n') return (HeroesRichToken){HEROES_RICH_NEWLINE, 2, base};
    if (HeroesAsciiPrefix(text, "</color>")) return (HeroesRichToken){HEROES_RICH_COLOR_CLOSE, 8, base};
    if (HeroesAsciiPrefix(text, "<color=")) {
        const char *end = strchr(text + 7, '>');
        if (end) {
            const char *value = text + 7;
            char quote = 0;
            if (*value == '\'' || *value == '"') quote = *value++;
            char name[16];
            int n = 0;
            while (value < end && (!quote || *value != quote) && n < (int)sizeof(name) - 1) name[n++] = *value++;
            name[n] = '\0';
            token.kind = HEROES_RICH_COLOR_OPEN;
            token.bytes = (int)(end - text) + 1;
            token.color = HeroesRichColor(name, base);
            return token;
        }
    }

    token.kind = HEROES_RICH_TEXT;
    if (text[0] == '<') {
        token.bytes = 1;
        return token;
    }
    const char *end = UiBreakUnitEnd(text);
    const char *tag = memchr(text, '<', (size_t)(end - text));
    token.bytes = (int)((tag ? tag : end) - text);
    if (token.bytes == 0) token.bytes = 1;
    return token;
}

#define HEROES_RICH_LINE_HEIGHT 1.25f

static bool HeroesRichTrailsWord(const char *word, bool after_space) {
    return !after_space && word[0] && strchr(",.!?:;)", word[0]);
}

static float HeroesRichLayout(Font font, const char *text, Rectangle r, float fs, Color base, bool draw) {
    bool after_space = true;
    Color col = base;
    float x = 0.0f, y = 0.0f, spacing = 1.0f, line_h = fs * HEROES_RICH_LINE_HEIGHT;
    float space_w = MeasureTextEx(font, " ", fs, spacing).x;
    const char *c = text;
    for (;;) {
        HeroesRichToken token = HeroesRichNextToken(c, base);
        if (token.kind == HEROES_RICH_END) break;
        if (token.kind == HEROES_RICH_SPACE) {
            c += token.bytes;
            x += space_w;
            after_space = true;
            continue;
        }
        if (token.kind == HEROES_RICH_NEWLINE) {
            c += token.bytes;
            x = 0.0f;
            y += line_h;
            continue;
        }
        if (token.kind == HEROES_RICH_COLOR_CLOSE) {
            c += token.bytes;
            col = base;
            continue;
        }
        if (token.kind == HEROES_RICH_COLOR_OPEN) {
            c += token.bytes;
            col = token.color;
            continue;
        }

        char word[1280];
        int n = token.bytes;
        if (n >= (int)sizeof(word)) {
            n = (int)sizeof(word) - 1;
            while (n > 0 && ((unsigned char)c[n] & 0xC0) == 0x80) n--;
            if (n == 0) n = 1;
        }
        memcpy(word, c, (size_t)n);
        word[n] = '\0';
        c += n;
        float w = MeasureTextEx(font, word, fs, spacing).x;
        if (x > 0.0f && x + w > r.width && !HeroesRichTrailsWord(word, after_space)) {
            x = 0.0f;
            y += line_h;
        }
        if (draw) DrawTextEx(font, word, (Vector2){r.x + x, r.y + y}, fs, spacing, col);
        x += w;
        after_space = false;
    }
    return y + line_h;
}

static float HeroesDrawRich(Font font, const char *text, Rectangle r, float fs, Color base) {
    return HeroesRichLayout(font, text, r, fs, base, true);
}

static const Color HEROES_DETAILS_WHITE = {230, 230, 230, 255};
static const Color HEROES_DETAILS_GREY = {127, 127, 127, 255};
static const Rectangle HEROES_DETAILS_BADGE = {29.1f, 23.8f, 75.7f, 75.7f};
static const Rectangle HEROES_DETAILS_MAX_LEVEL = {113.0f, 23.8f, 84.0f, 75.7f};
static const Rectangle HEROES_DETAILS_TIER_PIPS = {206.2f, 29.0f, 117.8f, 18.0f};
static const Rectangle HEROES_DETAILS_TIER_NAME = {328.0f, 29.0f, 59.5f, 18.0f};
static const Rectangle HEROES_DETAILS_XP_BAR = {206.2f, 53.0f, 181.3f, 22.0f};
static const Rectangle HEROES_DETAILS_STARS = {97.0f, 81.0f, 101.0f, 26.0f};
static const Rectangle HEROES_DETAILS_STAR_ACTION = {206.2f, 81.0f, 181.3f, 26.0f};
static const Rectangle HEROES_DETAILS_STAT_CELLS[] = {
    {43.9f, 117.3f, 153.4f, 44.4f},
    {229.4f, 117.3f, 158.1f, 44.4f},
    {43.9f, 166.8f, 153.4f, 44.4f},
    {229.4f, 166.8f, 158.1f, 44.4f},
};
static const Rectangle HEROES_DETAILS_TEXT = {43.9f, 227.3f, 351.0f, 199.6f};

static Rectangle HeroesDetailsBounds(float span_x, float span_w) {
    float width = HEROES_DETAILS_WIDTH, height = width / HEROES_DETAILS_ASPECT;
    return (Rectangle){span_x + (span_w - width) * 0.5f, 72.0f + (UiHeight() - 72.0f - height) * 0.5f, width, height};
}

static Rectangle HeroesDetailsPlaque(Rectangle bounds) {
    float height = bounds.width / HEROES_DETAILS_ASPECT * HEROES_DETAILS_PLAQUE_HEIGHT;
    float width = height * HEROES_DETAILS_PLAQUE_ASPECT;
    return (Rectangle){bounds.x + (bounds.width - width) * 0.5f, bounds.y, width, height};
}

static Rectangle HeroesDetailsBody(Rectangle bounds) {
    float height = bounds.width / HEROES_DETAILS_BODY_ASPECT;
    return (Rectangle){bounds.x, bounds.y + bounds.height - height, bounds.width, height};
}

static float HeroesDetailsScale(Rectangle body) {
    return body.width / HEROES_DETAILS_WIDTH;
}

static Rectangle HeroesDetailsPart(Rectangle body, Rectangle part) {
    float scale = HeroesDetailsScale(body);
    return (Rectangle){body.x + part.x * scale, body.y + part.y * scale, part.width * scale, part.height * scale};
}

static void HeroesDrawFitted(Font font, const char *text, Rectangle rect, float size, Color color) {
    UiDrawTextCentered(font, text, rect, UiFitTextSize(font, text, size, 1.0f, rect.width), color);
}

static void HeroesDrawDetailsHead(const HeroCard *card, Rectangle bounds) {
    Font font = GuiFont(FNT_COOL);
    Rectangle plaque = HeroesDetailsPlaque(bounds);
    float scale = bounds.width / HEROES_DETAILS_WIDTH;
    UiDrawTexture(GuiTex(GUI_PLAQUE_COMMON + (CharacterShownRarity(card->ch) - RARITY_COMMON)), plaque, WHITE);
    UiDrawTexture(card->coin, HudFitRect(plaque, -0.02f, -0.2f, 0.5f, 0.55f, 1.0f), WHITE);

    Rectangle name = UiRect(plaque, 0.5f, 0.35f, 0.7f, 0.27f), rarity = UiRect(plaque, 0.5f, 0.64f, 0.7f, 0.2f);
    HeroesDrawFitted(font, card->name, name, 24.0f * scale, (Color){230, 230, 230, 255});
    HeroesDrawFitted(font, HeroRarityName(card->ch), rarity, 18.0f * scale, HeroRarityColor(card->ch));
}

static float HeroesPulseScale(float pulse) {
    return 1.0f + (HEROES_PULSE_PEAK_SCALE - 1.0f) * pulse;
}

static Rectangle HeroesPulseRect(Rectangle rect, float pulse, float shift) {
    float scale = HeroesPulseScale(pulse);
    Rectangle grown = UiRect(rect, 0.5f, 0.5f, rect.width * scale, rect.height * scale);
    grown.x += rect.width * HEROES_STAT_LABEL_SLACK * shift * pulse;
    return grown;
}

static void HeroesDrawDetailsLevel(const HeroCard *card, Rectangle body) {
    Font font = GuiFont(FNT_COOL);
    float scale = HeroesDetailsScale(body);
    Rectangle badge = HeroesDetailsPart(body, HEROES_DETAILS_BADGE);
    UiDrawTexture(GuiTex(GUI_CARD_LEVEL), badge, WHITE);
    char text[16];
    snprintf(text, sizeof(text), "%d", card->level);
    float size = UiFitTextSize(font, text, 40.0f * scale, 1.0f, badge.width * HEROES_LEVEL_BADGE_TEXT_WIDTH);
    UiDrawTextCentered(font, text, badge, size * HeroesPulseScale(card->training.level_pulse), WHITE);
    if (card->max_level <= 0) return;
    Rectangle max_level = HeroesDetailsPart(body, HEROES_DETAILS_MAX_LEVEL);
    snprintf(text, sizeof(text), "/%d", card->max_level);
    size = UiFitTextSize(font, text, 36.0f * scale, 1.0f, max_level.width);
    UiDrawTextLeftMiddle(font, text, max_level, size, HEROES_DETAILS_GREY);
}

static void HeroesDrawDetailsTier(const HeroCard *card, Rectangle body) {
    float scale = HeroesDetailsScale(body);
    Rectangle pips = HeroesDetailsPart(body, HEROES_DETAILS_TIER_PIPS);
    float gap = HEROES_DETAILS_PIP_GAP * scale, width = (pips.width - gap * (TIER_COUNT - 1)) / TIER_COUNT;
    for (int i = 0; i < TIER_COUNT; i++) {
        Rectangle src = {i <= (int)card->ch->tier ? 0.0f : 197.0f, 0.0f, 59.0f, 32.0f};
        Rectangle dst = {pips.x + (width + gap) * (float)i, pips.y, width, pips.height};
        DrawTexturePro(GuiTex(GUI_DETAILS_PIPS), src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    }

    Font font = GuiFont(FNT_COOL);
    Rectangle area = HeroesDetailsPart(body, HEROES_DETAILS_TIER_NAME);
    char current[8], both[16];
    const char *top = TIER_NAMES[card->ch->max_tier];
    snprintf(current, sizeof(current), "%s/", TIER_NAMES[card->ch->tier]);
    snprintf(both, sizeof(both), "%s%s", current, top);
    float size = UiFitTextSize(font, both, 26.0f * scale, 1.0f, area.width);
    UiDrawTextRight(font, top, area, size, HEROES_DETAILS_GREY);
    area.width -= MeasureTextEx(font, top, size, 1.0f).x + 1.0f;
    UiDrawTextRight(font, current, area, size, WHITE);
}

static void HeroesDrawXpFill(GuiId texture, Rectangle bar, float fraction) {
    if (fraction <= 0.0f) return;
    Texture2D fill = GuiTex(texture);
    Rectangle src = {0, 0, fill.width * fraction, fill.height};
    Rectangle dst = {bar.x, bar.y, bar.width * fraction, bar.height};
    DrawTexturePro(fill, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
}

static bool HeroesShowsMaxedLabel(const HeroCard *card) {
    return !card->gallery_preview && !card->training.levelled && card->max_level > 0 && card->level >= card->max_level;
}

static void HeroesDrawDetailsXp(const HeroCard *card, Rectangle body) {
    Rectangle bar = HeroesDetailsPart(body, HEROES_DETAILS_XP_BAR);
    UiDrawTexture(GuiTex(GUI_DETAILS_BAR), bar, (Color){62, 62, 62, 255});
    if (card->training.shown) HeroesDrawXpFill(GUI_CONSUME_BAR_NEW, bar, card->training.gained_frac);
    HeroesDrawXpFill(GUI_CARD_BAR_FILL, bar, card->xp_frac);
    if (HeroesShowsMaxedLabel(card))
        HeroesDrawFitted(GuiFont(FNT_MENU), LocGet("CONSUME_PROGRESS_BAR_MAXED"), bar, bar.height * 0.8f, WHITE);
}

static void HeroesDrawDetailsStats(const HeroCard *card, Rectangle body) {
    char power[16], health[16], crit[16];
    snprintf(power, sizeof(power), "%d", card->power);
    snprintf(health, sizeof(health), "%d", card->health);
    snprintf(crit, sizeof(crit), "%d%%", card->crit);
    const struct {
        Texture2D icon;
        const char *text;
        float pulse;
        float pulse_shift;
    } stats[] = {
        {GuiTex(GUI_DETAILS_POWER), power, card->training.level_pulse, HEROES_POWER_PULSE_SHIFT},
        {GuiTex(GUI_DETAILS_HEALTH), health, card->training.level_pulse, HEROES_HEALTH_PULSE_SHIFT},
        {GuiTex(GUI_DETAILS_CRIT), crit, card->training.crit_pulse, HEROES_CRIT_PULSE_SHIFT},
        {card->init_icon, card->speed, 0.0f, 0.0f},
    };
    Font font = GuiFont(FNT_MENU);
    float scale = HeroesDetailsScale(body);
    for (int i = 0; i < (int)(sizeof(stats) / sizeof(stats[0])); i++) {
        Rectangle cell = HeroesDetailsPart(body, HEROES_DETAILS_STAT_CELLS[i]);
        float icon = 35.5f * scale;
        UiDrawTexture(stats[i].icon, (Rectangle){cell.x, cell.y + (cell.height - icon) * 0.5f, icon, icon}, WHITE);
        float size = UiFitTextSize(font, stats[i].text, 26.0f * scale, 1.0f, cell.width - icon * 1.1f);
        UiDrawTextRight(
            font,
            stats[i].text,
            HeroesPulseRect(cell, stats[i].pulse, stats[i].pulse_shift),
            size * HeroesPulseScale(stats[i].pulse),
            HEROES_DETAILS_WHITE
        );
    }
}

static void HeroesDrawDetailsText(HeroCard *card, Rectangle body) {
    Font font = GuiFont(FNT_MENU);
    float scale = HeroesDetailsScale(body);
    Rectangle area = HeroesDetailsPart(body, HEROES_DETAILS_TEXT);
    float used = HeroesDrawRich(font, card->info, area, 17.0f * scale, HEROES_DETAILS_WHITE) + 4.0f * scale;
    Rectangle rest = {area.x, area.y + used, area.width, area.height - used};
    if (card->desc_fs <= 0.0f) {
        card->desc_fs = 17.0f;
        while (card->desc_fs > 10.0f &&
               HeroesRichLayout(font, card->description, rest, card->desc_fs * scale, HEROES_DETAILS_WHITE, false) >
                   rest.height)
            card->desc_fs -= 0.5f;
    }
    HeroesDrawRich(font, card->description, rest, card->desc_fs * scale, HEROES_DETAILS_WHITE);
}

static void HeroesDrawDetailsWithoutStars(HeroCard *card, Rectangle bounds) {
    Rectangle body = HeroesDetailsBody(bounds);
    UiDrawTexture(GuiTex(GUI_UNIT_DETAILS), body, WHITE);
    HeroesDrawDetailsHead(card, bounds);
    HeroesDrawDetailsLevel(card, body);
    HeroesDrawDetailsTier(card, body);
    HeroesDrawDetailsXp(card, body);
    HeroesDrawDetailsStats(card, body);
    HeroesDrawDetailsText(card, body);
}

static void HeroesDrawDetailsAt(HeroCard *card, Rectangle bounds) {
    HeroesDrawDetailsWithoutStars(card, bounds);
    int rank = card->ch->star_rank;
    if (rank > 0) HeroStarsDrawInRow(rank, HeroesDetailsPart(HeroesDetailsBody(bounds), HEROES_DETAILS_STARS));
}

static void HeroesDrawDetails(HeroCard *card, float span_x, float span_w) {
    HeroesDrawDetailsAt(card, HeroesDetailsBounds(span_x, span_w));
}

static Rectangle RosterCardPortrait(Rectangle cell) {
    return UiRect(cell, 0.5f, 0.5f, 0.85f, 0.85f);
}

static Rectangle RosterCardCornerBadge(Rectangle cell) {
    float size = cell.height * 0.2f;
    return UiRect(cell, 0.14f, 0.06f, size, size);
}

static float RosterCardStarsLeftLimit(Rectangle cell, const RosterCardState *state) {
    if (!state->in_squad && !state->away) return cell.x;
    Rectangle badge = RosterCardCornerBadge(cell);
    return badge.x + badge.width;
}

static void RosterDrawCard(const HeroCard *card, Rectangle cell, const RosterCardState *state) {
    Font font = GuiFont(FNT_MENU);
    Color tint = state->in_use || state->away ? (Color){110, 110, 110, 255} : WHITE;
    if (state->selected) UiDrawTexture(GuiTex(GUI_CARD_SELECT), UiRect(cell, 0.5f, 0.5f, 1.1f, 1.1f), WHITE);
    if (state->fortified)
        UiDrawTexture(GuiTex(GUI_ROSTER_FORTIFIED), HudFitRect(cell, 0.5f, 0.5f, 1.9f, 0.96f, 0.97f), tint);
    Rectangle portrait = RosterCardPortrait(cell);
    UiDrawTexture(HeroCardPortrait(card), portrait, tint);

    float bh = cell.height * 0.06f, bw = bh * 10.0f;
    Rectangle bar = {cell.x + (cell.width - bw) * 0.68f, cell.y + (cell.height - bh) * 0.855f, bw, bh};
    UiDrawTexture(GuiTex(GUI_CARD_BAR_BG), UiRect(bar, 0.5f, 0.5f, 1.05f, 1.5f), WHITE);
    if (state->maxed) {
        UiDrawTextCentered(font, LocGet("UNIT_PROGRESS_BAR_MAXED"), bar, bh * 1.6f, WHITE);
    } else if (state->progress > 0.0f) {
        Texture2D fill = GuiTex(GUI_CARD_BAR_FILL);
        DrawTexturePro(
            fill,
            (Rectangle){0, 0, fill.width * state->progress, fill.height},
            (Rectangle){bar.x, bar.y, bar.width * state->progress, bar.height},
            (Vector2){0, 0},
            0.0f,
            state->grey_bar ? (Color){170, 170, 170, 255} : WHITE
        );
    }

    float badge_size = cell.height * 0.25f;
    if (state->grey_bar) {
        if (state->unlock_icon.id)
            UiDrawTexture(state->unlock_icon, UiRect(cell, 0.1f, 0.9f, badge_size, badge_size), tint);
    } else {
        Rectangle badge = UiRect(cell, 0.08f, 0.93f, badge_size, badge_size);
        UiDrawTexture(GuiTex(GUI_CARD_LEVEL), badge, WHITE);
        char level[16];
        snprintf(level, sizeof(level), "%d", card->level);
        float level_size =
            UiFitTextSize(font, level, badge_size * 0.62f, 1.0f, badge_size * HEROES_LEVEL_BADGE_TEXT_WIDTH);
        UiDrawTextCentered(font, level, badge, level_size, WHITE);
    }

    if (state->in_use) {
        float size = cell.height * 0.6f;
        UiDrawTexture(GuiTex(GUI_CONSUME_IN_USE), UiRect(cell, 0.5f, 0.28f, size, size), WHITE);
    }
    if (state->in_squad) UiDrawTexture(GuiTex(GUI_GALLERY_IN_SQUAD), RosterCardCornerBadge(cell), WHITE);
    Texture2D away_badge = state->away ? ExpeditionTexture(EXPEDITION_AWAY_BADGE_ART) : (Texture2D){0};
    if (away_badge.id) UiDrawTexture(away_badge, RosterCardCornerBadge(cell), WHITE);
    HeroStarsDrawOnPortrait(card->ch->star_rank, portrait, RosterCardStarsLeftLimit(cell, state), tint);
}

typedef struct {
    const Heroes *heroes;
    const Player *player;
    int newest_unit;
} HeroesCardContext;

static int HeroesNewestRosterIndex(const Player *p) {
    int newest = -1;
    for (int i = 0; i < p->roster_count; i++)
        if (newest < 0 || p->roster[i].instance_id > p->roster[newest].instance_id) newest = i;
    return newest;
}

static void
HeroesPublishTutorialCard(const HeroesCardContext *c, const HeroCard *card, Rectangle cell, int index, bool in_squad) {
    if (index == c->newest_unit) TutorialAnchorSet(TUTORIAL_ANCHOR_HEROES_NEWEST_UNIT, cell);
    Rectangle published;
    if (!in_squad && TutorialWantsDragFrom(card->ch) &&
        !TutorialAnchorRect(TUTORIAL_ANCHOR_HEROES_DRAG_SOURCE, &published))
        TutorialAnchorSet(TUTORIAL_ANCHOR_HEROES_DRAG_SOURCE, cell);
}

static void HeroesDrawRosterCard(const HeroCard *card, Rectangle cell, int roster_index, const void *context) {
    const HeroesCardContext *c = (const HeroesCardContext *)context;
    bool in_squad = PlayerSquadFindUnit(c->player, c->player->current_squad, roster_index) >= 0;
    RosterCardState state = {
        .progress = card->xp_frac,
        .maxed = card->xp_frac >= 1.0f,
        .in_squad = in_squad,
        .in_use = in_squad,
        .away = PlayerHeroAway(c->player, roster_index),
        .selected = roster_index == c->heroes->selected,
        .fortified = FortifyHasChildren(card->ch),
    };
    RosterDrawCard(card, cell, &state);
    if (TutorialRunning()) HeroesPublishTutorialCard(c, card, cell, roster_index, in_squad);
}

HeroesButton HeroesDrawNav(Heroes *h, HeroesButton active, bool interactive, int runes_badge, int gallery_badge) {
    interactive = interactive && !TutorialWantsDrag();
    HeroesButton clicked = HEROES_NONE;
    float w = 112.0f;
    float x = UiWidth() - w;
    float y = 84.0f;
    float gap = 4.0f;

    Rectangle train = {x, y, w, w};
    if (active == HEROES_CONSUME)
        ButtonDrawSelected(&h->train, train);
    else if (ButtonDrawEx(&h->train, train, interactive))
        clicked = HEROES_CONSUME;
    y += w + gap;
    Rectangle fortify = {x, y, w, w};
    if (active == HEROES_FORTIFY)
        ButtonDrawSelected(&h->fortify, fortify);
    else if (ButtonDrawEx(&h->fortify, fortify, interactive))
        clicked = HEROES_FORTIFY;
    y += w + gap;
    Rectangle runes = {x, y, w, w};
    if (active == HEROES_RUNES)
        ButtonDrawSelected(&h->runes, runes);
    else if (ButtonDrawEx(&h->runes, runes, interactive))
        clicked = HEROES_RUNES;
    ButtonDrawBadge(runes, runes_badge);
    y += w + gap;
    Rectangle gallery = {x, y, w, w};
    if (ButtonDrawEx(&h->gallery, gallery, interactive)) clicked = HEROES_GALLERY;
    if (active == HEROES_GALLERY) ButtonDrawVisual(&h->gallery, gallery, true, WHITE);
    ButtonDrawBadge(gallery, gallery_badge);
    y += w + gap;
    Rectangle squad = {x, y, w, w};
    if (active == HEROES_CONSUME) TutorialAnchorSet(TUTORIAL_ANCHOR_CONSUME_SQUAD, squad);
    if (active == HEROES_SQUAD)
        ButtonDrawSelected(&h->squad, squad);
    else if (ButtonDrawEx(&h->squad, squad, interactive))
        clicked = HEROES_SQUAD;
    return clicked;
}

int HeroesDrawSquadTabs(Heroes *h, const Player *p, Rectangle view) {
    float size = view.height;
    SquadTabsLayout layout = {.view = view, .tab_width = size, .stride = size - 3.0f, .number_size = size * 0.55f};
    int requested = SquadTabsDraw(&h->squad_tabs, &layout, p->current_squad, !UiInputBlocked() && !TutorialWantsDrag());
    if (requested >= 0) GuiClickSoundPlay();
    return requested;
}

void GearViewOpenInventory(void);
void GearViewClose(void);
bool GearViewAcceptsInput(void);
void GearViewDrawSlots(Player *p, int hero, Rectangle details, bool screen_input);
void GearViewDrawPanel(Player *p);
void GearViewDrawDialogs(Player *p);
int GearViewTakeChangedHero(void);
int GearViewShownWornSlot(int hero);
void GearDrawWornItemCard(const Character *ch, int slot, Rectangle area);
void HeroStarsViewDrawRow(const Player *p, int hero, Rectangle body, bool input);
void HeroStarsViewDrawDialog(const Heroes *h, Player *p);
bool HeroStarsViewTakeMerge(HeroStarsMerge *out);

static void HeroesTakeStarMerge(Heroes *h, const Player *p) {
    HeroStarsMerge merge;
    if (!HeroStarsViewTakeMerge(&merge)) return;
    HeroesApplyConsume(h, p, merge.copies, merge.copy_count, merge.new_target);
    h->selected = merge.new_target;
}

static void HeroesDrawSelectedDetails(const Player *p, HeroCard *card, int hero, Rectangle details, bool input) {
    int worn_slot = GearViewShownWornSlot(hero);
    if (GearInSlot(card->ch, worn_slot)) {
        HeroesDrawDetailsHead(card, details);
        GearDrawWornItemCard(card->ch, worn_slot, HeroesDetailsBody(details));
    } else {
        HeroesDrawDetailsWithoutStars(card, details);
        HeroStarsViewDrawRow(p, hero, HeroesDetailsBody(details), input);
    }
}

static const Rectangle HEROES_SQUAD_TABS = {8.0f, 644.0f, 246.0f, 64.0f};

HeroesButton HeroesDraw(Heroes *h, Player *p) {
    HeroesButton clicked = HEROES_NONE;

    HeroesCardContext card_context = {h, p, TutorialRunning() ? HeroesNewestRosterIndex(p) : -1};
    int selected_before = h->selected;
    bool gear_open = GearViewIsOpen();
    bool stars_open = HeroStarsViewDialogOpen();
    int hovered = -1;
    RosterSyncPinnedSquad(&h->roster, p);
    if (gear_open)
        GearViewDrawPanel(p);
    else
        hovered = RosterDraw(
            &h->roster, h->cards, p, !UiInputBlocked() && h->selected < 0, HeroesDrawRosterCard, &card_context
        );
    {
        int requested_squad = HeroesDrawSquadTabs(h, p, UiBottomRect(HEROES_SQUAD_TABS));
        if (requested_squad >= 0) PlayerSquadSelect(p, requested_squad);
    }

    {
        Vector2 mouse = UiMouse();
        bool ui_input = !UiInputBlocked() && !gear_open && !stars_open;
        if (h->selected >= 0) {
            Rectangle details = HeroesDetailsBounds(156.0f, UiWidth() - 256.0f);
            TutorialAnchorSet(TUTORIAL_ANCHOR_HEROES_DETAILS, details);
            details.width += HEROES_GEAR_COLUMN_WIDTH;
            bool tap_closes = TutorialRequires(TUTORIAL_ANCHOR_HEROES_DETAILS);
            bool close_input = ui_input && UiClicksReachScreen();
            if (close_input && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                h->details_close_armed = tap_closes || !CheckCollisionPointRec(mouse, details);
            if (ui_input && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                if (h->details_close_armed && (tap_closes || !CheckCollisionPointRec(mouse, details))) h->selected = -1;
                h->details_close_armed = false;
            }
            h->press_card = -1;
        } else {
            if (ui_input && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hovered >= 0) {
                h->press_card = hovered;
                h->press_pos = mouse;
            }
            if (RosterScrolling(&h->roster)) h->press_card = -1;
            if (ui_input && h->press_card >= 0 && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                float dx = fabsf(mouse.x - h->press_pos.x), dy = fabsf(mouse.y - h->press_pos.y);
                if (dx >= HEROES_DRAG_THRESHOLD || dy >= HEROES_DRAG_THRESHOLD) {
                    h->drag_request = h->press_card;
                    h->press_card = -1;
                }
            }
            if (ui_input && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                if (h->press_card >= 0) {
                    GuiClickSoundPlayDuplicate();
                    h->selected = h->press_card;
                    h->press_card = -1;
                }
                h->drag_icon = -1;
            }
        }
    }
    bool buttons_active = h->selected < 0 && !gear_open && !TutorialWantsDrag();

    {
        float gap = 8.0f;
        float x = UiFullScaleWidth() / 4.0f + 96.0f;
        float y = UiHeight() - h->gray.idle.height - 12.0f;

        Rectangle inventory = {HEROES_GEAR_BUTTON_X, y, x - HEROES_GEAR_BUTTON_X - gap, (float)h->gray.idle.height};
        h->gear.label = gear_open ? LocGet("BUTTON_STORE_HERO_TAB") : LocGet("HODA_GEAR_REVEAL_WINDOW_TITLE");
        if (ButtonDrawEx(&h->gear, inventory, gear_open ? GearViewAcceptsInput() : buttons_active && !stars_open)) {
            if (gear_open)
                GearViewClose();
            else
                GearViewOpenInventory();
        }
        Rectangle quest = {x, y, (float)h->gray.idle.width, (float)h->gray.idle.height};
        TutorialAnchorSet(TUTORIAL_ANCHOR_HEROES_QUEST, quest);
        if (ButtonDrawEx(&h->gray, quest, buttons_active)) clicked = HEROES_QUEST;
        x += h->gray.idle.width + gap;
        if (ButtonDrawEx(&h->gold, (Rectangle){x, y, -1, -1}, buttons_active)) clicked = HEROES_PVP;
    }

    {
        HeroesButton nav =
            HeroesDrawNav(h, HEROES_SQUAD, buttons_active, RuneUnseenCount(&p->runes, RuneNow()), p->gallery.badge);
        if (nav != HEROES_NONE) clicked = nav;
    }

    if (h->selected >= 0) {
        int hero = (int)(h->cards[h->selected].ch - p->roster);
        Rectangle details = HeroesDetailsBounds(156.0f, UiWidth() - 256.0f);
        HeroesDrawSelectedDetails(
            p, &h->cards[h->selected], hero, details, !UiInputBlocked() && !gear_open && !stars_open
        );
        GearViewDrawSlots(p, hero, details, !stars_open);
    }
    GearViewDrawDialogs(p);
    HeroStarsViewDrawDialog(h, p);
    HeroesTakeStarMerge(h, p);
    int changed_hero = GearViewTakeChangedHero();
    if (changed_hero >= 0) HeroesRebuildCard(h, p, changed_hero);

    if (h->drag_icon >= 0) {
        Vector2 m = UiMouse();
        if (m.x < ROSTER_PANEL_WIDTH) {
            Texture2D pt = HeroCardPortrait(&h->cards[h->drag_icon]);
            float sz = 82.0f * 0.85f * 1.9f;
            Rectangle dst = {m.x - sz * 0.5f, m.y - sz * 0.5f, sz, sz};
            UiDrawTexture(pt, dst, WHITE);
        }
    }

    if (selected_before < 0 && h->selected >= 0) TutorialRaise(TUTORIAL_EVENT_UNIT_DETAILS_SHOWING);
    if (selected_before >= 0 && h->selected < 0) TutorialRaise(TUTORIAL_EVENT_UNIT_DETAILS_CLOSED);
    return clicked;
}
