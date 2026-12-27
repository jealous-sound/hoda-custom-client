#define RENOWN_ACTION_UPGRADE "renown_upgrade"
#define RENOWN_ACTION_PERK_FIELD "perk"
#define RENOWN_VIEW_BRANCH_COUNT 3
#define RENOWN_VIEW_BRANCH_PERKS (RENOWN_PERK_COUNT / RENOWN_VIEW_BRANCH_COUNT)
#define RENOWN_VIEW_PANEL_WIDTH 940.0f
#define RENOWN_VIEW_PANEL_HEIGHT 597.0f
#define RENOWN_VIEW_PANEL_ANCHOR_Y 0.6f
#define RENOWN_VIEW_CLOSE_SIZE 61.0f
#define RENOWN_VIEW_TITLE_Y 38.0f
#define RENOWN_VIEW_TITLE_SIZE 42.0f
#define RENOWN_VIEW_TAB_Y 14.0f
#define RENOWN_VIEW_TAB_WIDTH 208.0f
#define RENOWN_VIEW_TAB_HEIGHT 52.0f
#define RENOWN_VIEW_TAB_GAP 6.0f
#define RENOWN_VIEW_TAB_LABEL_SCALE 0.4f
#define RENOWN_VIEW_TAB_LABEL_ROOM 0.8f
#define RENOWN_VIEW_GRID_HEADER 28.0f
#define RENOWN_VIEW_GRID_GAP 8.0f
#define RENOWN_VIEW_PIP_WIDTH 23.2f
#define RENOWN_VIEW_PIP_HEIGHT 14.5f
#define RENOWN_VIEW_UPGRADE_LABEL_SCALE 0.34f
#define RENOWN_VIEW_TEXT_CAP 96
#define RENOWN_VIEW_PERMILLE_PER_PCT 10
#define RENOWN_VIEW_SCRIM ((Color){0, 0, 0, 170})
#define RENOWN_VIEW_UNLEARNED_TINT ((Color){120, 120, 120, 255})

static const Rectangle RENOWN_VIEW_CARD = {62.0f, 80.0f, 252.0f, 472.0f};
static const Rectangle RENOWN_VIEW_EMBLEM = {56.0f, 64.0f, 264.0f, 264.0f};
static const Rectangle RENOWN_VIEW_RANK = {62.0f, 306.0f, 252.0f, 34.0f};
static const Rectangle RENOWN_VIEW_TIER = {62.0f, 338.0f, 252.0f, 24.0f};
static const Rectangle RENOWN_VIEW_NEXT_RANK = {62.0f, 372.0f, 252.0f, 22.0f};
static const Rectangle RENOWN_VIEW_BAR = {70.0f, 394.0f, 236.0f, 34.0f};
static const Rectangle RENOWN_VIEW_POINTS = {88.0f, 442.0f, 200.0f, 46.0f};
static const Rectangle RENOWN_VIEW_POINTS_ICON = {102.0f, 446.0f, 38.0f, 38.0f};
static const Rectangle RENOWN_VIEW_POINTS_COUNT = {146.0f, 442.0f, 34.0f, 46.0f};
static const Rectangle RENOWN_VIEW_POINTS_LABEL = {180.0f, 442.0f, 104.0f, 46.0f};
static const Rectangle RENOWN_VIEW_CARD_DIVIDER = {78.0f, 498.0f, 220.0f, 1.0f};
static const Rectangle RENOWN_VIEW_NEXT_EMBLEM = {76.0f, 504.0f, 48.0f, 48.0f};
static const Rectangle RENOWN_VIEW_NEXT_TIER_RANK = {132.0f, 506.0f, 176.0f, 22.0f};
static const Rectangle RENOWN_VIEW_NEXT_TIER_NAME = {132.0f, 528.0f, 176.0f, 22.0f};
static const Rectangle RENOWN_VIEW_GRID = {328.0f, 80.0f, 550.0f, 362.0f};
static const Rectangle RENOWN_VIEW_DETAIL = {328.0f, 452.0f, 550.0f, 100.0f};
static const Rectangle RENOWN_VIEW_DETAIL_ICON = {340.0f, 466.0f, 72.0f, 72.0f};
static const Rectangle RENOWN_VIEW_DETAIL_NAME = {424.0f, 460.0f, 250.0f, 30.0f};
static const Rectangle RENOWN_VIEW_DETAIL_DESCRIPTION = {424.0f, 490.0f, 250.0f, 24.0f};
static const Rectangle RENOWN_VIEW_DETAIL_VALUES = {424.0f, 518.0f, 250.0f, 26.0f};
static const Rectangle RENOWN_VIEW_UPGRADE = {688.0f, 462.0f, 176.0f, 56.0f};
static const Rectangle RENOWN_VIEW_UPGRADE_NOTE = {682.0f, 520.0f, 188.0f, 26.0f};
static const Rectangle RENOWN_VIEW_UPGRADE_WITHOUT_NOTE = {688.0f, 474.0f, 176.0f, 56.0f};

typedef enum {
    RENOWN_VALUE_PERCENT,
    RENOWN_VALUE_PERMILLE,
    RENOWN_VALUE_FLAT,
} RenownValueKind;

typedef struct {
    GuiId icon;
    const char *name_key;
    const char *description_key;
    RenownValueKind value_kind;
} RenownPerkText;

static const RenownPerkText RENOWN_PERK_TEXT[RENOWN_PERK_COUNT] = {
    [RENOWN_PERK_POWER] =
        {GUI_DETAILS_POWER, "HODA_RENOWN_PERK_POWER", "HODA_RENOWN_PERK_POWER_DESCRIPTION", RENOWN_VALUE_PERCENT},
    [RENOWN_PERK_HEALTH] =
        {GUI_MM_HEALTH, "HODA_RENOWN_PERK_HEALTH", "HODA_RENOWN_PERK_HEALTH_DESCRIPTION", RENOWN_VALUE_PERCENT},
    [RENOWN_PERK_CRIT] =
        {GUI_DETAILS_CRIT, "HODA_RENOWN_PERK_CRIT", "HODA_RENOWN_PERK_CRIT_DESCRIPTION", RENOWN_VALUE_PERMILLE},
    [RENOWN_PERK_GOLD] =
        {GUI_HUD_GOLD, "HODA_RENOWN_PERK_GOLD", "HODA_RENOWN_PERK_GOLD_DESCRIPTION", RENOWN_VALUE_PERCENT},
    [RENOWN_PERK_VOUCHER] =
        {GUI_RENOWN_VOUCHER, "HODA_RENOWN_PERK_VOUCHER", "HODA_RENOWN_PERK_VOUCHER_DESCRIPTION", RENOWN_VALUE_PERCENT},
    [RENOWN_PERK_KEY] =
        {GUI_NEXUS_KEY_1, "HODA_RENOWN_PERK_KEY", "HODA_RENOWN_PERK_KEY_DESCRIPTION", RENOWN_VALUE_PERCENT},
    [RENOWN_PERK_HERO_XP] =
        {GUI_CARD_LEVEL, "HODA_RENOWN_PERK_HERO_XP", "HODA_RENOWN_PERK_HERO_XP_DESCRIPTION", RENOWN_VALUE_PERCENT},
    [RENOWN_PERK_ENERGY] =
        {GUI_HUD_ENERGY, "HODA_RENOWN_PERK_ENERGY", "HODA_RENOWN_PERK_ENERGY_DESCRIPTION", RENOWN_VALUE_FLAT},
    [RENOWN_PERK_STAMINA] = {
        GUI_HUD_STAMINA, "HODA_RENOWN_PERK_STAMINA", "HODA_RENOWN_PERK_STAMINA_DESCRIPTION", RENOWN_VALUE_FLAT
    },
};

static const char *const RENOWN_BRANCH_KEYS[RENOWN_VIEW_BRANCH_COUNT] = {
    "HODA_RENOWN_BRANCH_BATTLE",
    "HODA_RENOWN_BRANCH_SPOILS",
    "HODA_RENOWN_BRANCH_ENDURANCE",
};

static const char *const RENOWN_TIER_NAME_KEYS[RENOWN_TIER_COUNT] = {
    [RENOWN_TIER_NONE] = "HODA_RENOWN_TIER_NONE",
    [RENOWN_TIER_BRONZE] = "HODA_RENOWN_TIER_BRONZE",
    [RENOWN_TIER_SILVER] = "HODA_RENOWN_TIER_SILVER",
    [RENOWN_TIER_GOLD] = "HODA_RENOWN_TIER_GOLD",
    [RENOWN_TIER_CRIMSON] = "HODA_RENOWN_TIER_CRIMSON",
    [RENOWN_TIER_ROYAL] = "HODA_RENOWN_TIER_ROYAL",
};

typedef struct {
    Rectangle icon;
    float text_x;
    float name_size;
    float value_size;
    float pips_x;
    float pips_from_bottom;
} RenownCellLayout;

static const RenownCellLayout RENOWN_VIEW_NARROW_CELL = {
    .icon = {8.0f, 10.0f, 62.0f, 62.0f},
    .text_x = 76.0f,
    .name_size = 19.0f,
    .value_size = 17.0f,
    .pips_x = 10.0f,
    .pips_from_bottom = 26.0f,
};

static const RenownCellLayout RENOWN_VIEW_WIDE_CELL = {
    .icon = {12.0f, 13.0f, 80.0f, 80.0f},
    .text_x = 106.0f,
    .name_size = 22.0f,
    .value_size = 18.0f,
    .pips_x = 102.0f,
    .pips_from_bottom = 32.0f,
};

typedef enum {
    RENOWN_TAB_TALENTS,
    RENOWN_TAB_PERKS,
    RENOWN_TAB_COUNT,
} RenownTab;

static const char *const RENOWN_TAB_KEYS[RENOWN_TAB_COUNT] = {
    [RENOWN_TAB_TALENTS] = "HODA_TALENTS_TITLE",
    [RENOWN_TAB_PERKS] = "HODA_RENOWN_TITLE",
};

typedef struct {
    bool open;
    RenownTab tab;
    bool scrim_armed;
    int selected;
    int armed_perk;
    Button close;
    Button upgrade;
    Button upgrade_locked;
    Button tabs[RENOWN_TAB_COUNT];
    TalentsView talents;
} RenownView;

void RenownViewInitialize(RenownView *v) {
    *v = (RenownView){.armed_perk = RENOWN_NONE};
    Font font = GuiFont(FNT_COOL);
    Vector2 centre = {0.5f, 0.5f};
    v->close = ButtonLoad(GUI_BTN_CLOSE, GUI_BTN_CLOSE);
    ButtonSetClickSound(&v->close, SND_UI_POPUP_CLOSE);
    v->upgrade = ButtonLoadText(
        GUI_BTN_GOLD, GUI_BTN_GOLD_ON, LocGet("HODA_RENOWN_UPGRADE"), font, centre, RENOWN_VIEW_UPGRADE_LABEL_SCALE
    );
    ButtonSetLabelColor(&v->upgrade, WHITE);
    ButtonSetClickSound(&v->upgrade, SND_CONSUME_LEVEL_1);
    v->upgrade_locked = ButtonLoadText(
        GUI_BTN_GREY, GUI_BTN_GREY, LocGet("HODA_RENOWN_UPGRADE"), font, centre, RENOWN_VIEW_UPGRADE_LABEL_SCALE
    );
    ButtonSetLabelColor(&v->upgrade_locked, RENOWN_PANEL_DIM);
    for (int tab = 0; tab < RENOWN_TAB_COUNT; tab++) {
        v->tabs[tab] = ButtonLoadText(
            GUI_GOALS_TAB, GUI_GOALS_TAB_ON, LocGet(RENOWN_TAB_KEYS[tab]), font, centre, RENOWN_VIEW_TAB_LABEL_SCALE
        );
        ButtonSetClickSound(&v->tabs[tab], SND_UI_TAB);
        ButtonSetLabelRoom(&v->tabs[tab], RENOWN_VIEW_TAB_LABEL_ROOM);
    }
    TalentsViewInitialize(&v->talents);
}

bool RenownViewIsOpen(const RenownView *v) {
    return v->open;
}

static int RenownViewFirstBranch(void) {
    int branch = 0;
    while (branch + 1 < RENOWN_VIEW_BRANCH_COUNT && RenownPerkRetired((RenownPerk)(branch * RENOWN_VIEW_BRANCH_PERKS)))
        branch++;
    return branch;
}

static int RenownViewFirstUpgradable(const Player *player) {
    int first = RenownViewFirstBranch() * RENOWN_VIEW_BRANCH_PERKS;
    for (int perk = first; perk < RENOWN_PERK_COUNT; perk++)
        if (RenownCanUpgrade(&player->renown, player->experience, (RenownPerk)perk)) return perk;
    return first;
}

void RenownViewOpen(RenownView *v, const Player *player) {
    if (!RenownAvailable()) return;
    v->open = true;
    v->scrim_armed = false;
    v->armed_perk = RENOWN_NONE;
    v->selected = RenownViewFirstUpgradable(player);
    v->tab = TalentsAvailable() ? RENOWN_TAB_TALENTS : RENOWN_TAB_PERKS;
    if (!TalentsAvailable()) return;
    TalentArtLoadTogether();
    TalentsViewOpen(&v->talents, player);
}

void RenownViewClose(RenownView *v, Player *player) {
    TalentsViewSend(&v->talents, player);
    v->open = false;
}

bool RenownViewBack(RenownView *v, Player *player) {
    if (!v->open) return false;
    GuiSoundPlay(SND_UI_POPUP_CLOSE);
    RenownViewClose(v, player);
    return true;
}

static Rectangle RenownViewPanel(void) {
    return UiRect(UiRoot(), 0.5f, RENOWN_VIEW_PANEL_ANCHOR_Y, RENOWN_VIEW_PANEL_WIDTH, RENOWN_VIEW_PANEL_HEIGHT);
}

static void RenownViewValueText(char *out, size_t size, RenownPerk perk, int perk_rank) {
    int value = RenownPerkValueAtRank(perk, perk_rank);
    switch (RENOWN_PERK_TEXT[perk].value_kind) {
        case RENOWN_VALUE_PERMILLE:
            snprintf(out, size, "+%d.%d%%", value / RENOWN_VIEW_PERMILLE_PER_PCT, value % RENOWN_VIEW_PERMILLE_PER_PCT);
            break;
        case RENOWN_VALUE_PERCENT:
            snprintf(out, size, "+%d%%", value);
            break;
        default:
            snprintf(out, size, "+%d", value);
            break;
    }
}

static RenownTier RenownViewNextTier(RenownTier tier) {
    return tier + 1 < RENOWN_TIER_COUNT ? (RenownTier)(tier + 1) : RENOWN_TIER_NONE;
}

static void RenownViewDrawCard(Rectangle panel, const Player *player) {
    Font cool = GuiFont(FNT_COOL), body = GuiFont(FNT_MENU);
    RenownPanelDrawCard(RenownPanelPlace(panel, RENOWN_VIEW_CARD));

    int rank = RenownRank(player->experience);
    RenownTier tier = RenownTierForRank(rank);
    RenownDrawEmblem(rank, RenownPanelPlace(panel, RENOWN_VIEW_EMBLEM), WHITE);

    char text[RENOWN_VIEW_TEXT_CAP];
    LocFormatInt(text, sizeof(text), "HODA_RENOWN_RANK", rank);
    RenownPanelTextCentered(cool, text, RenownPanelPlace(panel, RENOWN_VIEW_RANK), 30.0f, RENOWN_PANEL_TEXT);
    RenownPanelTextCentered(
        body, LocGet(RENOWN_TIER_NAME_KEYS[tier]), RenownPanelPlace(panel, RENOWN_VIEW_TIER), 18.0f, RENOWN_PANEL_GOLD
    );

    int floor_xp = ProgressionRenownRankXp(rank), ceiling_xp = ProgressionRenownRankXp(rank + 1);
    float span = (float)(ceiling_xp - floor_xp);
    float fraction = span > 0.0f ? (float)(player->experience - floor_xp) / span : 1.0f;
    RenownPanelTextCentered(
        body, LocGet("HODA_RENOWN_NEXT_RANK"), RenownPanelPlace(panel, RENOWN_VIEW_NEXT_RANK), 16.0f, RENOWN_PANEL_DIM
    );
    LocFormatInt2(text, sizeof(text), "HODA_RENOWN_XP", player->experience - floor_xp, ceiling_xp - floor_xp);
    RenownPanelDrawBar(RenownPanelPlace(panel, RENOWN_VIEW_BAR), fraction, text);

    UiDrawTexture(GuiTex(GUI_REWARD_BRUSH), RenownPanelPlace(panel, RENOWN_VIEW_POINTS), WHITE);
    RenownDrawFit(GuiTex(GUI_MISSION_STAR), RenownPanelPlace(panel, RENOWN_VIEW_POINTS_ICON), WHITE);
    snprintf(text, sizeof(text), "%d", RenownPointsFree(&player->renown, player->experience));
    RenownPanelTextCentered(cool, text, RenownPanelPlace(panel, RENOWN_VIEW_POINTS_COUNT), 28.0f, WHITE);
    RenownPanelTextLeft(
        body, LocGet("HODA_RENOWN_POINTS"), RenownPanelPlace(panel, RENOWN_VIEW_POINTS_LABEL), 18.0f, RENOWN_PANEL_TEXT
    );

    RenownTier next = RenownViewNextTier(tier);
    if (next == RENOWN_TIER_NONE) return;
    DrawRectangleRec(RenownPanelPlace(panel, RENOWN_VIEW_CARD_DIVIDER), RENOWN_PANEL_LINE);
    RenownDrawFit(RenownEmblemTexture(next), RenownPanelPlace(panel, RENOWN_VIEW_NEXT_EMBLEM), WHITE);
    LocFormatInt(text, sizeof(text), "HODA_RENOWN_RANK", RenownTierFirstRank(next));
    RenownPanelTextLeft(body, text, RenownPanelPlace(panel, RENOWN_VIEW_NEXT_TIER_RANK), 17.0f, RENOWN_PANEL_TEXT);
    RenownPanelTextLeft(
        body,
        LocGet(RENOWN_TIER_NAME_KEYS[next]),
        RenownPanelPlace(panel, RENOWN_VIEW_NEXT_TIER_NAME),
        16.0f,
        RENOWN_PANEL_DIM
    );
}

static Rectangle RenownViewCell(Rectangle panel, int perk) {
    Rectangle grid = RenownPanelPlace(panel, RENOWN_VIEW_GRID);
    float gap = RENOWN_VIEW_GRID_GAP;
    int first_branch = RenownViewFirstBranch(), columns = RENOWN_VIEW_BRANCH_COUNT - first_branch;
    float width = (grid.width - gap * (columns - 1)) / columns;
    float height =
        (grid.height - RENOWN_VIEW_GRID_HEADER - gap * (RENOWN_VIEW_BRANCH_PERKS - 1)) / RENOWN_VIEW_BRANCH_PERKS;
    int column = perk / RENOWN_VIEW_BRANCH_PERKS - first_branch, row = perk % RENOWN_VIEW_BRANCH_PERKS;
    return (Rectangle){
        grid.x + column * (width + gap),
        grid.y + RENOWN_VIEW_GRID_HEADER + row * (height + gap),
        width,
        height,
    };
}

static RenownCellLayout RenownViewCellLayout(void) {
    return RenownViewFirstBranch() > 0 ? RENOWN_VIEW_WIDE_CELL : RENOWN_VIEW_NARROW_CELL;
}

static void RenownViewDrawCell(const RenownView *v, Rectangle panel, const Player *player, int perk) {
    Font cool = GuiFont(FNT_COOL), body = GuiFont(FNT_MENU);
    const RenownPerkText *perk_text = &RENOWN_PERK_TEXT[perk];
    Rectangle cell = RenownViewCell(panel, perk);
    bool selected = perk == v->selected;
    int perk_rank = RenownPerkRank(&player->renown, (RenownPerk)perk);
    bool owned = perk_rank > 0, maxed = RenownPerkMaxed(&player->renown, (RenownPerk)perk);

    RenownPanelDrawBox(cell, selected);
    RenownCellLayout layout = RenownViewCellLayout();
    Rectangle icon = {cell.x + layout.icon.x, cell.y + layout.icon.y, layout.icon.width, layout.icon.height};
    RenownDrawFit(GuiTex(perk_text->icon), icon, owned ? WHITE : RENOWN_VIEW_UNLEARNED_TINT);

    float text_width = cell.width - layout.text_x - 6.0f;
    Rectangle name = {cell.x + layout.text_x, cell.y + 12.0f, text_width, 26.0f};
    const char *name_text = LocGet(perk_text->name_key);
    RenownPanelTextLeft(cool, name_text, name, layout.name_size, owned ? RENOWN_PANEL_TEXT : RENOWN_PANEL_DIM);

    char value[RENOWN_VIEW_TEXT_CAP];
    RenownViewValueText(value, sizeof(value), (RenownPerk)perk, perk_rank);
    Rectangle value_rect = {cell.x + layout.text_x, cell.y + 40.0f, text_width, 24.0f};
    RenownPanelTextLeft(
        body,
        owned ? value : LocGet("HODA_RENOWN_PERK_UNLEARNED"),
        value_rect,
        layout.value_size,
        maxed   ? RENOWN_PANEL_GOLD
        : owned ? RENOWN_PANEL_GREEN
                : RENOWN_PANEL_DIM
    );

    bool preview_next = selected && RenownCanUpgrade(&player->renown, player->experience, (RenownPerk)perk);
    Vector2 pips = {cell.x + layout.pips_x, cell.y + cell.height - layout.pips_from_bottom};
    Vector2 pip_size = {RENOWN_VIEW_PIP_WIDTH, RENOWN_VIEW_PIP_HEIGHT};
    RenownPanelDrawPips(pips, pip_size, perk_rank, RenownPerkMaxRank(), preview_next, WHITE);
    if (!maxed) return;
    Rectangle tag = {cell.x + cell.width - 58.0f, cell.y + cell.height - layout.pips_from_bottom - 4.0f, 50.0f, 22.0f};
    UiDrawTextRight(cool, LocGet("HODA_RENOWN_MAX"), tag, 15.0f, RENOWN_PANEL_GOLD);
}

static void RenownViewDrawGrid(RenownView *v, Rectangle panel, const Player *player, bool interactive) {
    Rectangle grid = RenownPanelPlace(panel, RENOWN_VIEW_GRID);
    int first_branch = RenownViewFirstBranch();
    for (int branch = first_branch; branch < RENOWN_VIEW_BRANCH_COUNT; branch++) {
        Rectangle first = RenownViewCell(panel, branch * RENOWN_VIEW_BRANCH_PERKS);
        Rectangle title = {first.x, grid.y, first.width, RENOWN_VIEW_GRID_HEADER - 4.0f};
        RenownPanelTextCentered(GuiFont(FNT_COOL), LocGet(RENOWN_BRANCH_KEYS[branch]), title, 20.0f, RENOWN_PANEL_GOLD);
    }
    Vector2 mouse = UiMouse();
    int hovered = RENOWN_NONE;
    for (int perk = first_branch * RENOWN_VIEW_BRANCH_PERKS; perk < RENOWN_PERK_COUNT; perk++) {
        if (interactive && CheckCollisionPointRec(mouse, RenownViewCell(panel, perk))) hovered = perk;
        RenownViewDrawCell(v, panel, player, perk);
    }
    if (!interactive) v->armed_perk = RENOWN_NONE;
    if (interactive && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) v->armed_perk = hovered;
    if (!interactive || !IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return;
    if (hovered != RENOWN_NONE && hovered == v->armed_perk && hovered != v->selected) {
        v->selected = hovered;
        GuiSoundPlay(SND_UI_TAB);
    }
    v->armed_perk = RENOWN_NONE;
}

cJSON *RenownUpgradeAction(RenownPerk perk) {
    cJSON *fields = ServerActionCreate(RENOWN_ACTION_UPGRADE);
    if (fields) cJSON_AddStringToObject(fields, RENOWN_ACTION_PERK_FIELD, RenownPerkId(perk));
    return fields;
}

static void RenownViewSubmitUpgrade(Player *player, RenownPerk perk) {
    if (!ProgressionRenownUpgrade(player, perk)) return;
    ProgressionSave(player);
    ServerActionSubmit(RenownUpgradeAction(perk));
}

static void RenownViewDrawDetailValues(Rectangle panel, const Player *player, RenownPerk perk) {
    Font body = GuiFont(FNT_MENU);
    int perk_rank = RenownPerkRank(&player->renown, perk);
    bool maxed = RenownPerkMaxed(&player->renown, perk);
    Rectangle line = RenownPanelPlace(panel, RENOWN_VIEW_DETAIL_VALUES);
    char current[RENOWN_VIEW_TEXT_CAP], next[RENOWN_VIEW_TEXT_CAP];
    RenownViewValueText(current, sizeof(current), perk, perk_rank);
    RenownViewValueText(next, sizeof(next), perk, perk_rank + 1);
    const char *shown = perk_rank > 0 ? current : LocGet("HODA_RENOWN_PERK_UNLEARNED");
    float size = 19.0f;
    UiDrawTextLeftMiddle(body, shown, line, size, maxed ? RENOWN_PANEL_GOLD : RENOWN_PANEL_TEXT);
    if (maxed) return;
    float gap = 10.0f;
    line.x += MeasureTextEx(body, shown, size, 1.0f).x + gap;
    UiDrawTextLeftMiddle(body, ">", line, size, RENOWN_PANEL_DIM);
    line.x += MeasureTextEx(body, ">", size, 1.0f).x + gap;
    UiDrawTextLeftMiddle(body, next, line, size, RENOWN_PANEL_GREEN);
}

static void RenownViewDrawDetail(RenownView *v, Rectangle panel, Player *player, bool interactive) {
    Font cool = GuiFont(FNT_COOL), body = GuiFont(FNT_MENU);
    RenownPerk perk = (RenownPerk)v->selected;
    const RenownPerkText *perk_text = &RENOWN_PERK_TEXT[perk];
    RenownPanelDrawBox(RenownPanelPlace(panel, RENOWN_VIEW_DETAIL), false);
    RenownDrawFit(GuiTex(perk_text->icon), RenownPanelPlace(panel, RENOWN_VIEW_DETAIL_ICON), WHITE);
    RenownPanelTextLeft(
        cool, LocGet(perk_text->name_key), RenownPanelPlace(panel, RENOWN_VIEW_DETAIL_NAME), 24.0f, RENOWN_PANEL_TEXT
    );
    RenownPanelTextLeft(
        body,
        LocGet(perk_text->description_key),
        RenownPanelPlace(panel, RENOWN_VIEW_DETAIL_DESCRIPTION),
        17.0f,
        RENOWN_PANEL_DIM
    );
    RenownViewDrawDetailValues(panel, player, perk);

    Rectangle centred = RenownPanelPlace(panel, RENOWN_VIEW_UPGRADE_WITHOUT_NOTE);
    if (RenownPerkMaxed(&player->renown, perk)) {
        RenownPanelTextCentered(cool, LocGet("HODA_RENOWN_MAXED"), centred, 24.0f, RENOWN_PANEL_GOLD);
        return;
    }
    if (!RenownCanUpgrade(&player->renown, player->experience, perk)) {
        ButtonDrawEx(&v->upgrade_locked, centred, false);
        return;
    }
    Rectangle button = RenownPanelPlace(panel, RENOWN_VIEW_UPGRADE);
    bool pressed = ButtonDrawEx(&v->upgrade, button, interactive);
    Rectangle note = RenownPanelPlace(panel, RENOWN_VIEW_UPGRADE_NOTE);
    RenownPanelTextCentered(body, LocGet("HODA_RENOWN_COST"), note, 16.0f, RENOWN_PANEL_TEXT);
    if (pressed) RenownViewSubmitUpgrade(player, perk);
}

static bool RenownViewScrimClicked(RenownView *v, Rectangle panel) {
    if (!UiClicksReachScreen()) {
        v->scrim_armed = false;
        return false;
    }
    bool outside = !CheckCollisionPointRec(UiMouse(), panel);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) v->scrim_armed = outside;
    if (!IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return false;
    bool clicked = v->scrim_armed && outside;
    v->scrim_armed = false;
    return clicked;
}

static void RenownViewDrawTitle(Rectangle panel) {
    Rectangle title = {
        panel.x, panel.y + RENOWN_VIEW_TITLE_Y - RENOWN_VIEW_TITLE_SIZE * 0.5f, panel.width, RENOWN_VIEW_TITLE_SIZE
    };
    RenownPanelTextCentered(
        GuiFont(FNT_COOL), LocGet("HODA_RENOWN_TITLE"), title, RENOWN_VIEW_TITLE_SIZE, RENOWN_PANEL_TEXT
    );
}

static void RenownViewDrawTabs(RenownView *v, Rectangle panel, Player *player, bool interactive) {
    float width = RENOWN_TAB_COUNT * (RENOWN_VIEW_TAB_WIDTH + RENOWN_VIEW_TAB_GAP) - RENOWN_VIEW_TAB_GAP;
    Rectangle slot = {
        panel.x + (panel.width - width) * 0.5f,
        panel.y + RENOWN_VIEW_TAB_Y,
        RENOWN_VIEW_TAB_WIDTH,
        RENOWN_VIEW_TAB_HEIGHT,
    };
    const int free_points[RENOWN_TAB_COUNT] = {
        [RENOWN_TAB_TALENTS] = TalentPointsFree(TalentsViewBuild(&v->talents, player), player->experience),
        [RENOWN_TAB_PERKS] = RenownPointsFree(&player->renown, player->experience),
    };
    for (int tab = 0; tab < RENOWN_TAB_COUNT; tab++) {
        bool selected = (int)v->tab == tab;
        bool clicked = false;
        if (selected)
            ButtonDrawSelected(&v->tabs[tab], slot);
        else
            clicked = ButtonDrawEx(&v->tabs[tab], slot, interactive);
        ButtonDrawBadge(slot, free_points[tab]);
        slot.x += RENOWN_VIEW_TAB_WIDTH + RENOWN_VIEW_TAB_GAP;
        if (!clicked) continue;
        TalentsViewSend(&v->talents, player);
        v->tab = (RenownTab)tab;
    }
}

void RenownViewDraw(RenownView *v, Player *player, bool interactive) {
    if (!v->open) return;
    TalentsViewUpdate(&v->talents, player, GetTime());
    DrawRectangleRec(UiRoot(), RENOWN_VIEW_SCRIM);
    Rectangle panel = RenownViewPanel();
    UiDrawTexture(GuiTex(GUI_QUESTS_BG), panel, WHITE);
    if (TalentsAvailable())
        RenownViewDrawTabs(v, panel, player, interactive);
    else
        RenownViewDrawTitle(panel);
    if (v->tab == RENOWN_TAB_TALENTS) {
        TalentsViewDraw(&v->talents, panel, player, interactive);
    } else {
        RenownViewDrawCard(panel, player);
        RenownViewDrawGrid(v, panel, player, interactive);
        RenownViewDrawDetail(v, panel, player, interactive);
    }

    float close_size = RENOWN_VIEW_CLOSE_SIZE;
    Rectangle close = {
        panel.x + panel.width - close_size * 1.25f, panel.y + panel.height * 0.07f, close_size, close_size
    };
    bool closed = ButtonDrawEx(&v->close, close, interactive);
    if (interactive && (closed || RenownViewScrimClicked(v, panel))) RenownViewClose(v, player);
}
