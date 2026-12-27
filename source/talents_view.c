#define TALENTS_ACTION_SET "talents_set"
#define TALENTS_ACTION_SQUAD_FIELD "squad"

#define TALENTS_VIEW_NONE (-1)
#define TALENTS_VIEW_TEXT_CAP 512
#define TALENTS_VIEW_COPY_LABEL_CAP 64
#define TALENTS_VIEW_IDLE_SEND_SECONDS 2.0
#define TALENTS_VIEW_DOUBLE_TAP_SECONDS 0.5
#define TALENTS_VIEW_BUTTON_LABEL_SCALE 0.36f
#define TALENTS_VIEW_SQUAD_GAP 8.0f
#define TALENTS_VIEW_SQUAD_NUMBER 0.55f
#define TALENTS_VIEW_TREE_GAP 6.0f
#define TALENTS_VIEW_ROW_HEIGHT 44.0f
#define TALENTS_VIEW_PERK_ROW_HEIGHT 53.0f
#define TALENTS_VIEW_ROW_GAP 18.0f
#define TALENTS_VIEW_CELL_GAP 22.0f
#define TALENTS_VIEW_TRUNK_WIDTH 3.0f
#define TALENTS_VIEW_NODE_SIZE 30.0f
#define TALENTS_VIEW_LOCK_SIZE 42.0f
#define TALENTS_VIEW_LOCK_FACE_CENTRE 0.596f
#define TALENTS_VIEW_PIP_WIDTH 20.0f
#define TALENTS_VIEW_PIP_HEIGHT 12.0f
#define TALENTS_VIEW_CAPTION_SIZE 15.0f
#define TALENTS_VIEW_DESCRIPTION_SIZE 17.0f
#define TALENTS_VIEW_DESCRIPTION_MIN_SIZE 11.0f
#define TALENTS_VIEW_FACT_GAP 22.0f
#define TALENTS_VIEW_VALUE_GAP 8.0f
#define TALENTS_VIEW_PHRASE_CAPACITY 3
#define TALENTS_VIEW_PERK_INNER_LINE 3.0f
#define TALENTS_VIEW_PERK_MARK 28.0f
#define TALENTS_VIEW_PERK_NAME_SIZE 20.0f
#define TALENTS_VIEW_PERK_WRAPPED_SIZE 16.0f
#define TALENTS_VIEW_WARNING ((Color){232, 150, 96, 255})
#define TALENTS_VIEW_SELECTED_LINE ((Color){255, 236, 178, 255})
#define TALENTS_VIEW_PERK_TOP ((Color){92, 66, 20, 200})
#define TALENTS_VIEW_PERK_BOTTOM ((Color){38, 26, 8, 200})
#define TALENTS_VIEW_PERK_CHOSEN_TOP ((Color){176, 124, 36, 230})
#define TALENTS_VIEW_PERK_CHOSEN_BOTTOM ((Color){78, 50, 12, 230})
#define TALENTS_VIEW_UNLEARNED_TINT ((Color){168, 168, 168, 255})
#define TALENTS_VIEW_CLOSED_TINT ((Color){100, 100, 100, 255})
#define TALENTS_VIEW_CLOSED_TEXT ((Color){126, 122, 114, 255})
#define TALENTS_VIEW_CLOSED_GOLD ((Color){126, 106, 64, 255})
#define TALENTS_VIEW_BUTTON_OFF_TINT ((Color){104, 104, 104, 255})

static const Rectangle TALENTS_VIEW_CARD = {62.0f, 80.0f, 252.0f, 372.0f};
static const Rectangle TALENTS_VIEW_SQUADS = {74.0f, 92.0f, 228.0f, 51.0f};
static const Rectangle TALENTS_VIEW_POINTS_BRUSH = {92.0f, 158.0f, 192.0f, 76.0f};
static const Rectangle TALENTS_VIEW_POINTS = {92.0f, 156.0f, 192.0f, 78.0f};
static const Rectangle TALENTS_VIEW_POINTS_LABEL = {74.0f, 234.0f, 228.0f, 26.0f};
static const Rectangle TALENTS_VIEW_NEXT_POINT = {74.0f, 268.0f, 228.0f, 22.0f};
static const Rectangle TALENTS_VIEW_NEXT_BAR = {76.0f, 290.0f, 224.0f, 28.0f};
static const Rectangle TALENTS_VIEW_NEXT_WITHOUT_BAR = {74.0f, 268.0f, 228.0f, 48.0f};
static const Rectangle TALENTS_VIEW_CARD_DIVIDER = {78.0f, 328.0f, 220.0f, 1.0f};
static const Rectangle TALENTS_VIEW_NOTE = {74.0f, 334.0f, 228.0f, 54.0f};
static const Rectangle TALENTS_VIEW_CARD_BUTTON = {104.0f, 392.0f, 168.0f, 52.0f};
static const Rectangle TALENTS_VIEW_TREES = {328.0f, 80.0f, 550.0f, 46.0f};
static const Rectangle TALENTS_VIEW_TREE_HEROES = {328.0f, 126.0f, 550.0f, 20.0f};
static const Rectangle TALENTS_VIEW_ROWS = {328.0f, 146.0f, 550.0f, 306.0f};
static const Rectangle TALENTS_VIEW_DETAIL = {62.0f, 460.0f, 816.0f, 92.0f};
static const Rectangle TALENTS_VIEW_DETAIL_ICON = {71.0f, 469.0f, 74.0f, 74.0f};
static const Rectangle TALENTS_VIEW_DETAIL_NAME = {158.0f, 464.0f, 420.0f, 26.0f};
static const Rectangle TALENTS_VIEW_DETAIL_RANK = {584.0f, 464.0f, 140.0f, 26.0f};
static const Rectangle TALENTS_VIEW_DETAIL_DESCRIPTION = {158.0f, 490.0f, 566.0f, 38.0f};
static const Rectangle TALENTS_VIEW_DETAIL_FACTS = {158.0f, 527.0f, 566.0f, 22.0f};
static const Rectangle TALENTS_VIEW_MINUS = {738.0f, 475.0f, 62.0f, 62.0f};
static const Rectangle TALENTS_VIEW_PLUS = {806.0f, 475.0f, 62.0f, 62.0f};
static const Rectangle TALENTS_VIEW_SIGN_BAR = {29.0f, 50.0f, 69.0f, 30.0f};
static const Rectangle TALENTS_VIEW_SIGN_BAR_FACE = {34.0f, 57.0f, 57.0f, 17.0f};
static const float TALENTS_VIEW_SIGN_PLATE = 128.0f;

typedef enum {
    TALENTS_TAP_SQUAD,
    TALENTS_TAP_TREE,
    TALENTS_TAP_TALENT,
} TalentsTapKind;

typedef struct {
    int squad;
    int tree;
    int selected;
    int copy_from;
    bool armed;
    TalentsTapKind armed_kind;
    int armed_index;
    bool unsent;
    TalentBuild draft;
    TalentBuild sent;
    double edited_at;
    char copy_label[TALENTS_VIEW_COPY_LABEL_CAP];
    Button reset;
    Button reset_locked;
    Button copy;
    Button minus;
    Button plus;
} TalentsView;

typedef struct {
    char text[TALENTS_VIEW_TEXT_CAP];
    Color color;
    float gap_before;
} TalentsPhrase;

cJSON *TalentsSetAction(int squad, const TalentBuild *build) {
    cJSON *fields = ServerActionCreate(TALENTS_ACTION_SET);
    if (!fields) return NULL;
    cJSON_AddNumberToObject(fields, TALENTS_ACTION_SQUAD_FIELD, squad);
    cJSON_AddItemToObject(fields, TALENT_BUILD_FIELD, TalentBuildJson(build));
    return fields;
}

static const char *TalentTreeText(int tree, const char *suffix) {
    const TalentTree *t = TalentTreeAt(tree);
    return LocGet(TextFormat("HODA_TALENT_TREE_%s%s", t ? t->id : "", suffix));
}

static void TalentsViewDescribe(char *out, size_t size, int talent, int rank) {
    const TalentDef *def = TalentAt(talent);
    char values[TALENT_EFFECTS_PER_TALENT][16];
    const char *args[TALENT_EFFECTS_PER_TALENT];
    int count = def ? def->effect_count : 0;
    for (int i = 0; i < count; i++) {
        snprintf(values[i], sizeof(values[i]), "%d", abs(def->effects[i].value * rank));
        args[i] = values[i];
    }
    LocFormatTextArgs(out, size, TalentDescription(talent), args, count);
}

void TalentsViewInitialize(TalentsView *v) {
    *v = (TalentsView){.copy_from = TALENTS_VIEW_NONE};
    Font font = GuiFont(FNT_COOL);
    Vector2 centre = {0.5f, 0.5f};
    const char *reset = LocGet("HODA_TALENTS_RESET");
    v->reset = ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, reset, font, centre, TALENTS_VIEW_BUTTON_LABEL_SCALE);
    ButtonSetClickSound(&v->reset, SND_RUNE_PICKUP);
    v->reset_locked = ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY, reset, font, centre, TALENTS_VIEW_BUTTON_LABEL_SCALE);
    ButtonSetLabelColor(&v->reset_locked, TALENTS_VIEW_CLOSED_TEXT);
    v->copy = ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, "", font, centre, TALENTS_VIEW_BUTTON_LABEL_SCALE);
    ButtonSetLabelColor(&v->copy, WHITE);
    ButtonSetClickSound(&v->copy, SND_RUNE_ACTIVATE);
}

static TalentBuild *TalentsViewBuild(const TalentsView *v, Player *player) {
    return &player->talents.squads[v->squad];
}

static bool TalentBuildsMatch(const TalentBuild *a, const TalentBuild *b) {
    return !memcmp(a, b, sizeof(*a));
}

static void TalentsViewKeepDraft(TalentsView *v, Player *player) {
    if (!v->unsent) return;
    TalentBuild *build = TalentsViewBuild(v, player);
    if (TalentBuildsMatch(build, &v->draft)) return;
    v->sent = *build;
    v->unsent = TalentBuildLegal(&v->draft, TalentPointsEarned(player->experience));
    if (v->unsent) *build = v->draft;
}

void TalentsViewSend(TalentsView *v, Player *player) {
    TalentsViewKeepDraft(v, player);
    if (v->unsent && !TalentBuildsMatch(&v->draft, &v->sent)) ServerActionSubmit(TalentsSetAction(v->squad, &v->draft));
    v->unsent = false;
}

void TalentsViewUpdate(TalentsView *v, Player *player, double now) {
    TalentsViewKeepDraft(v, player);
    bool idle = now - v->edited_at >= TALENTS_VIEW_IDLE_SEND_SECONDS;
    if (idle && ServerActionsDrained()) TalentsViewSend(v, player);
}

static void TalentsViewStore(TalentsView *v, Player *player, const TalentBuild *build) {
    if (!v->unsent) v->sent = *TalentsViewBuild(v, player);
    v->unsent = true;
    v->edited_at = GetTime();
    v->draft = *build;
    *TalentsViewBuild(v, player) = *build;
    if (!ServerActionsActive()) ProgressionSave(player);
}

static bool TalentReaches(int talent, const Character *hero) {
    return hero && SimTalentFilterMatches(&TalentAt(talent)->heroes, hero);
}

static bool TalentHeroStrikesAgain(const TalentBuild *build, const Character *hero) {
    for (int talent = 0; talent < TalentCount(); talent++)
        if (TalentRank(build, talent) > 0 && TalentGrants(TalentAt(talent), TALENT_AGAIN_CHANCE) &&
            TalentReaches(talent, hero))
            return true;
    return false;
}

static int TalentsViewHeroesHelped(const Player *player, int squad, int talent) {
    const TalentDef *def = TalentAt(talent);
    int members = 0, reached = 0, reached_strike_again = 0;
    for (int slot = 0; def && slot < SQUAD_SLOT_COUNT; slot++) {
        const Character *hero = PlayerSquadCharacterAt(player, squad, slot);
        if (!hero) continue;
        members++;
        if (!TalentReaches(talent, hero)) continue;
        reached++;
        reached_strike_again += TalentHeroStrikesAgain(&player->talents.squads[squad], hero);
    }
    if (!reached) return 0;
    if (TalentGrants(def, TALENT_SHELTER)) return members - reached;
    if (TalentGrants(def, TALENT_AGAIN_BONUS)) return reached_strike_again;
    bool needs_company = TalentGrants(def, TALENT_PACKMATE_POWER) || TalentGrants(def, TALENT_ALLY_FALL_POWER);
    return needs_company && reached == 1 ? 0 : reached;
}

static int TalentTreeHeroes(const Player *player, int squad, int tree) {
    TalentFilter tree_heroes = {.roles = TalentTreeAt(tree)->roles};
    int count = 0;
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        const Character *hero = PlayerSquadCharacterAt(player, squad, slot);
        count += hero && SimTalentFilterMatches(&tree_heroes, hero);
    }
    return count;
}

static int TalentsViewMainTree(const Player *player, int squad) {
    const TalentBuild *build = &player->talents.squads[squad];
    bool empty = TalentBuildEmpty(build);
    int best = 0, best_weight = -1;
    for (int tree = 0; tree < TalentTreeCount(); tree++) {
        int weight = empty ? TalentTreeHeroes(player, squad, tree) : TalentPointsInTree(build, tree);
        if (weight <= best_weight) continue;
        best = tree;
        best_weight = weight;
    }
    return best;
}

static bool TalentsViewReplacesChoice(const TalentBuild *build, int talent) {
    const TalentRow *row = TalentRowOf(talent);
    for (int i = 0; row->choose_one && i < row->talent_count; i++)
        if (row->talents[i] != talent && TalentRank(build, row->talents[i]) > 0) return true;
    return false;
}

static int TalentsViewFirstUseful(const Player *player, int squad, int tree) {
    const TalentBuild *build = &player->talents.squads[squad];
    int points = TalentPointsEarned(player->experience);
    for (int talent = 0; talent < TalentCount(); talent++) {
        bool can_add = TalentAt(talent)->tree == tree && TalentCanAdd(build, points, talent);
        if (can_add && !TalentsViewReplacesChoice(build, talent)) return talent;
    }
    return TalentTreeAt(tree)->rows[0].talents[0];
}

static void TalentsViewShowTree(TalentsView *v, const Player *player, int tree) {
    TalentTreePicturesFetch(tree);
    v->tree = tree;
    v->selected = TalentsViewFirstUseful(player, v->squad, tree);
}

void TalentsViewOpen(TalentsView *v, const Player *player) {
    v->armed = false;
    v->unsent = false;
    v->copy_from = TALENTS_VIEW_NONE;
    v->squad = player->current_squad;
    TalentsViewShowTree(v, player, TalentsViewMainTree(player, v->squad));
}

static bool TalentsViewTapped(TalentsView *v, TalentsTapKind kind, int index, Rectangle rect, bool interactive) {
    if (!interactive || !CheckCollisionPointRec(UiMouse(), rect)) return false;
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        v->armed = true;
        v->armed_kind = kind;
        v->armed_index = index;
    }
    bool armed_here = v->armed && v->armed_kind == kind && v->armed_index == index;
    return armed_here && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

static void TalentsViewShowSquad(TalentsView *v, Player *player, int squad) {
    TalentsViewSend(v, player);
    if (!TalentBuildEmpty(TalentsViewBuild(v, player))) v->copy_from = v->squad;
    v->squad = squad;
    GuiSoundPlay(SND_UI_TAB);
}

static int TalentsViewCopySource(const TalentsView *v, const Player *player) {
    if (!TalentBuildEmpty(&player->talents.squads[v->squad])) return TALENTS_VIEW_NONE;
    if (v->copy_from != TALENTS_VIEW_NONE && !TalentBuildEmpty(&player->talents.squads[v->copy_from]))
        return v->copy_from;
    for (int squad = 0; squad < PLAYER_MAX_SQUADS; squad++)
        if (!TalentBuildEmpty(&player->talents.squads[squad])) return squad;
    return TALENTS_VIEW_NONE;
}

static void TalentsViewAdd(TalentsView *v, Player *player, int talent) {
    TalentBuild build = *TalentsViewBuild(v, player);
    if (!TalentAdd(&build, TalentPointsEarned(player->experience), talent)) {
        GuiSoundPlay(SND_STORE_ERROR);
        return;
    }
    TalentsViewStore(v, player, &build);
    GuiSoundPlay(TalentIsPerk(talent) ? SND_RUNE_ACTIVATE : SND_RUNE_PLACE);
}

static void TalentsViewTakeAway(TalentsView *v, Player *player, int talent) {
    TalentBuild build = *TalentsViewBuild(v, player);
    if (!TalentRemove(&build, TalentPointsEarned(player->experience), talent)) return;
    TalentsViewStore(v, player, &build);
    GuiSoundPlay(SND_RUNE_PICKUP);
}

static void TalentsViewTapTalent(TalentsView *v, Player *player, int talent) {
    const TalentBuild *build = TalentsViewBuild(v, player);
    bool again = v->selected == talent;
    bool complete = TalentRank(build, talent) >= TalentAt(talent)->max_rank;
    v->selected = talent;
    if (again && complete) return;
    if (again)
        TalentsViewAdd(v, player, talent);
    else
        GuiSoundPlay(SND_UI_TAB);
}

static void TalentsViewDrawSquads(TalentsView *v, Rectangle panel, Player *player, bool interactive) {
    Rectangle strip = RenownPanelPlace(panel, TALENTS_VIEW_SQUADS);
    float size = (strip.width - TALENTS_VIEW_SQUAD_GAP * (PLAYER_MAX_SQUADS - 1)) / PLAYER_MAX_SQUADS;
    int tapped = v->squad;
    for (int squad = 0; squad < PLAYER_MAX_SQUADS; squad++) {
        Rectangle badge = {strip.x + squad * (size + TALENTS_VIEW_SQUAD_GAP), strip.y, size, size};
        if (TalentsViewTapped(v, TALENTS_TAP_SQUAD, squad, badge, interactive)) tapped = squad;
        SquadBadgeDrawTab(squad, squad == v->squad, badge);
        UiDrawTextCentered(
            GuiFont(FNT_COOL), TextFormat("%d", squad + 1), badge, size * TALENTS_VIEW_SQUAD_NUMBER, WHITE
        );
    }
    if (tapped != v->squad) TalentsViewShowSquad(v, player, tapped);
}

static void TalentsViewDrawNextPoint(Rectangle panel, const Player *player) {
    Font body = GuiFont(FNT_MENU);
    int earned = TalentPointsEarned(player->experience);
    char text[TALENTS_VIEW_TEXT_CAP];
    if (earned >= TalentPointsMax()) {
        LocFormatInt(text, sizeof(text), "HODA_TALENTS_ALL_POINTS", TalentPointsMax());
        RenownPanelTextWrapped(
            body, text, RenownPanelPlace(panel, TALENTS_VIEW_NEXT_WITHOUT_BAR), 17.0f, true, RENOWN_PANEL_GOLD
        );
        return;
    }
    if (earned == 0) {
        RenownPanelTextWrapped(
            body,
            LocGet("HODA_TALENTS_FIRST_POINT"),
            RenownPanelPlace(panel, TALENTS_VIEW_NEXT_WITHOUT_BAR),
            17.0f,
            true,
            RENOWN_PANEL_TEXT
        );
        return;
    }
    int reached = TalentPointXp(earned), next = TalentPointXp(earned + 1);
    LocFormatInt(text, sizeof(text), "HODA_TALENTS_NEXT_POINT", next - player->experience);
    RenownPanelTextCentered(body, text, RenownPanelPlace(panel, TALENTS_VIEW_NEXT_POINT), 16.0f, RENOWN_PANEL_TEXT);
    float fraction = (float)(player->experience - reached) / (float)(next - reached);
    RenownPanelDrawBar(RenownPanelPlace(panel, TALENTS_VIEW_NEXT_BAR), fraction, "");
}

static void TalentsViewDrawCardButton(TalentsView *v, Rectangle panel, Player *player, bool interactive) {
    Rectangle button = RenownPanelPlace(panel, TALENTS_VIEW_CARD_BUTTON);
    interactive = interactive && GetTime() - v->edited_at >= TALENTS_VIEW_DOUBLE_TAP_SECONDS;
    int source = TalentsViewCopySource(v, player);
    if (source != TALENTS_VIEW_NONE) {
        LocFormatInt(v->copy_label, sizeof(v->copy_label), "HODA_TALENTS_COPY", source + 1);
        v->copy.label = v->copy_label;
        if (ButtonDrawEx(&v->copy, button, interactive)) TalentsViewStore(v, player, &player->talents.squads[source]);
        return;
    }
    bool empty = TalentBuildEmpty(TalentsViewBuild(v, player));
    bool reset = ButtonDrawEx(empty ? &v->reset_locked : &v->reset, button, interactive && !empty);
    if (reset) TalentsViewStore(v, player, &(TalentBuild){0});
}

static void TalentsViewDrawCard(TalentsView *v, Rectangle panel, Player *player, bool interactive) {
    Font body = GuiFont(FNT_MENU);
    RenownPanelDrawCard(RenownPanelPlace(panel, TALENTS_VIEW_CARD));
    TalentsViewDrawSquads(v, panel, player, interactive);

    int left = TalentPointsFree(TalentsViewBuild(v, player), player->experience);
    UiDrawTexture(GuiTex(GUI_REWARD_BRUSH), RenownPanelPlace(panel, TALENTS_VIEW_POINTS_BRUSH), WHITE);
    RenownDrawNumeral(
        TextFormat("%d", left),
        RenownPanelPlace(panel, TALENTS_VIEW_POINTS),
        64.0f,
        left > 0 ? RENOWN_PANEL_GOLD : RENOWN_PANEL_DIM
    );
    RenownPanelTextCentered(
        body,
        LocGet("HODA_TALENTS_POINTS_LEFT"),
        RenownPanelPlace(panel, TALENTS_VIEW_POINTS_LABEL),
        20.0f,
        RENOWN_PANEL_TEXT
    );
    TalentsViewDrawNextPoint(panel, player);
    DrawRectangleRec(RenownPanelPlace(panel, TALENTS_VIEW_CARD_DIVIDER), RENOWN_PANEL_LINE);
    RenownPanelTextWrapped(
        body,
        LocGet("HODA_TALENTS_SQUAD_NOTE"),
        RenownPanelPlace(panel, TALENTS_VIEW_NOTE),
        16.0f,
        true,
        RENOWN_PANEL_DIM
    );
    TalentsViewDrawCardButton(v, panel, player, interactive);
}

static void TalentsViewDrawTreeTab(const TalentsView *v, const TalentBuild *build, int tree, Rectangle tab) {
    Font cool = GuiFont(FNT_COOL);
    bool selected = tree == v->tree;
    int spent = TalentPointsInTree(build, tree);
    RenownPanelDrawBox(tab, selected);
    Rectangle emblem = {tab.x + tab.width * 0.5f - 27.0f, tab.y + 2.0f, 27.0f, 27.0f};
    RenownDrawFit(TalentTreeIcon(tree), emblem, TalentTreeColor(tree));
    Rectangle points = {tab.x + tab.width * 0.5f + 6.0f, tab.y + 3.0f, 32.0f, 24.0f};
    UiDrawTextLeftMiddle(
        cool, TextFormat("%d", spent), points, 20.0f, spent > 0 ? RENOWN_PANEL_GOLD : TALENTS_VIEW_CLOSED_TEXT
    );
    Rectangle name = {tab.x + 5.0f, tab.y + 26.0f, tab.width - 10.0f, 18.0f};
    RenownPanelTextCentered(cool, TalentTreeText(tree, ""), name, 15.0f, selected ? WHITE : RENOWN_PANEL_DIM);
}

static void TalentsViewDrawTrees(TalentsView *v, Rectangle panel, Player *player, bool interactive) {
    Rectangle strip = RenownPanelPlace(panel, TALENTS_VIEW_TREES);
    int count = TalentTreeCount();
    float width = (strip.width - TALENTS_VIEW_TREE_GAP * (count - 1)) / count;
    int tapped = v->tree;
    for (int tree = 0; tree < count; tree++) {
        Rectangle tab = {strip.x + tree * (width + TALENTS_VIEW_TREE_GAP), strip.y, width, strip.height};
        if (TalentsViewTapped(v, TALENTS_TAP_TREE, tree, tab, interactive)) tapped = tree;
        TalentsViewDrawTreeTab(v, TalentsViewBuild(v, player), tree, tab);
    }
    RenownPanelTextCentered(
        GuiFont(FNT_MENU),
        TalentTreeText(v->tree, "_HEROES"),
        RenownPanelPlace(panel, TALENTS_VIEW_TREE_HEROES),
        TALENTS_VIEW_CAPTION_SIZE,
        TalentTreeColor(v->tree)
    );
    if (tapped == v->tree) return;
    TalentsViewShowTree(v, player, tapped);
    GuiSoundPlay(SND_UI_TAB);
}

static float TalentsViewRowHeight(const TalentRow *row) {
    return row->choose_one ? TALENTS_VIEW_PERK_ROW_HEIGHT : TALENTS_VIEW_ROW_HEIGHT;
}

static Rectangle TalentsViewRow(Rectangle panel, const TalentTree *tree, int row) {
    Rectangle zone = RenownPanelPlace(panel, TALENTS_VIEW_ROWS);
    float above = 0.0f, total = -TALENTS_VIEW_ROW_GAP;
    for (int i = 0; i < tree->row_count; i++) {
        float step = TalentsViewRowHeight(&tree->rows[i]) + TALENTS_VIEW_ROW_GAP;
        total += step;
        if (i < row) above += step;
    }
    float scale = zone.height / total;
    return (Rectangle){zone.x, zone.y + above * scale, zone.width, TalentsViewRowHeight(&tree->rows[row]) * scale};
}

static Rectangle TalentsViewCell(Rectangle row, int index, int count) {
    float width = (row.width - TALENTS_VIEW_CELL_GAP * (count - 1)) / count;
    return (Rectangle){row.x + index * (width + TALENTS_VIEW_CELL_GAP), row.y, width, row.height};
}

static void TalentsViewDrawRowLink(Rectangle panel, const TalentBuild *build, int tree, int row_index) {
    const TalentTree *t = TalentTreeAt(tree);
    const TalentRow *row = &t->rows[row_index];
    Rectangle rect = TalentsViewRow(panel, t, row_index);
    bool open = TalentRowIsOpen(build, tree, row_index);
    Color color = open ? RENOWN_PANEL_GOLD : RENOWN_PANEL_LINE;
    float centre = rect.x + rect.width * 0.5f;
    Rectangle previous = TalentsViewRow(panel, t, row_index > 0 ? row_index - 1 : row_index);
    float above = row_index > 0 ? previous.y + previous.height : rect.y;
    Rectangle caption = {rect.x, above, rect.width, rect.y - above};
    Rectangle trunk = {centre - TALENTS_VIEW_TRUNK_WIDTH * 0.5f, rect.y, TALENTS_VIEW_TRUNK_WIDTH, rect.height};
    char text[TALENTS_VIEW_TEXT_CAP] = "";
    if (!open)
        LocFormatInt(text, sizeof(text), "HODA_TALENTS_ROW_LOCKED", row->points);
    else if (row->choose_one)
        StrCopy(text, sizeof(text), LocGet("HODA_TALENTS_CHOOSE_ONE"));
    if (text[0]) {
        Color caption_color = open ? RENOWN_PANEL_GOLD : RENOWN_PANEL_DIM;
        RenownPanelTextCentered(GuiFont(FNT_MENU), text, caption, TALENTS_VIEW_CAPTION_SIZE, caption_color);
    } else {
        trunk.y = caption.y;
        trunk.height += caption.height;
    }
    DrawRectangleRec(trunk, color);
    Vector2 middle = {centre, rect.y + rect.height * 0.5f};
    DrawRectangleRec(
        (Rectangle){centre - TALENTS_VIEW_CELL_GAP * 0.5f, middle.y - 1.0f, TALENTS_VIEW_CELL_GAP, 2.0f}, color
    );
}

static void TalentsViewDrawRowNode(Rectangle row, bool open) {
    float size = open ? TALENTS_VIEW_NODE_SIZE : TALENTS_VIEW_LOCK_SIZE;
    float centre = open ? 0.5f : TALENTS_VIEW_LOCK_FACE_CENTRE;
    Rectangle node = {row.x + (row.width - size) * 0.5f, row.y + row.height * 0.5f - size * centre, size, size};
    UiDrawTexture(
        TalentArtTexture(open ? TALENT_ART_ROW_OPEN : TALENT_ART_ROW_LOCKED),
        node,
        open ? RENOWN_PANEL_GOLD : TALENTS_VIEW_UNLEARNED_TINT
    );
}

static void TalentsViewDrawPerkBox(Rectangle cell, bool open, bool chosen, bool selected) {
    Color top = chosen ? TALENTS_VIEW_PERK_CHOSEN_TOP : TALENTS_VIEW_PERK_TOP;
    Color bottom = chosen ? TALENTS_VIEW_PERK_CHOSEN_BOTTOM : TALENTS_VIEW_PERK_BOTTOM;
    if (!open) top = bottom = RENOWN_PANEL_SHADE;
    DrawRectangleGradientV((int)cell.x, (int)cell.y, (int)cell.width, (int)cell.height, top, bottom);
    Color line = selected ? TALENTS_VIEW_SELECTED_LINE : open ? RENOWN_PANEL_GOLD : TALENTS_VIEW_CLOSED_GOLD;
    DrawRectangleLinesEx(cell, selected ? 3.0f : 2.0f, line);
    Rectangle inner = {
        cell.x + TALENTS_VIEW_PERK_INNER_LINE + 1.0f,
        cell.y + TALENTS_VIEW_PERK_INNER_LINE + 1.0f,
        cell.width - 2.0f * TALENTS_VIEW_PERK_INNER_LINE - 2.0f,
        cell.height - 2.0f * TALENTS_VIEW_PERK_INNER_LINE - 2.0f,
    };
    DrawRectangleLinesEx(inner, 1.0f, Fade(line, 0.35f));
}

static void TalentsViewDrawPerk(Rectangle cell, int talent, bool open, bool chosen, bool selected) {
    TalentsViewDrawPerkBox(cell, open, chosen, selected);
    Color tint = !open ? TALENTS_VIEW_CLOSED_TINT : chosen ? WHITE : TALENTS_VIEW_UNLEARNED_TINT;
    float icon_size = cell.height - 12.0f;
    TalentDrawIcon(talent, (Rectangle){cell.x + 6.0f, cell.y + 6.0f, icon_size, icon_size}, tint);
    float text_x = cell.x + icon_size + 16.0f, mark_size = TALENTS_VIEW_PERK_MARK;
    Rectangle mark = {
        cell.x + cell.width - mark_size - 10.0f, cell.y + (cell.height - mark_size) * 0.5f, mark_size, mark_size
    };
    Rectangle text = {text_x, cell.y + 4.0f, mark.x - 8.0f - text_x, cell.height - 8.0f};
    Color color = !open ? TALENTS_VIEW_CLOSED_TEXT : chosen ? WHITE : RENOWN_PANEL_GOLD;
    Font font = GuiFont(FNT_COOL);
    const char *name = TalentName(talent);
    if (RenownFittedTextSize(font, name, text.width, TALENTS_VIEW_PERK_NAME_SIZE) >= TALENTS_VIEW_PERK_WRAPPED_SIZE)
        RenownPanelTextLeft(font, name, text, TALENTS_VIEW_PERK_NAME_SIZE, color);
    else
        RenownPanelTextWrapped(font, name, text, TALENTS_VIEW_PERK_WRAPPED_SIZE, false, color);
    if (!chosen) return;
    RenownDrawFit(GuiTex(GUI_CONSUME_IN_USE), mark, WHITE);
}

static void
TalentsViewDrawTalent(Rectangle cell, const TalentBuild *build, int talent, bool open, bool can_add, bool selected) {
    int rank = TalentRank(build, talent), max_rank = TalentAt(talent)->max_rank;
    bool maxed = rank >= max_rank;
    RenownPanelDrawBox(cell, selected);
    Color tint = !open ? TALENTS_VIEW_CLOSED_TINT : rank > 0 ? WHITE : TALENTS_VIEW_UNLEARNED_TINT;
    float icon_size = cell.height - 6.0f;
    TalentDrawIcon(talent, (Rectangle){cell.x + 4.0f, cell.y + 3.0f, icon_size, icon_size}, tint);
    float text_x = cell.x + icon_size + 12.0f;
    Rectangle name = {text_x, cell.y + 3.0f, cell.x + cell.width - 8.0f - text_x, 21.0f};
    Color name_color = !open ? TALENTS_VIEW_CLOSED_TEXT : rank > 0 ? RENOWN_PANEL_TEXT : RENOWN_PANEL_DIM;
    RenownPanelTextLeft(GuiFont(FNT_COOL), TalentName(talent), name, 17.0f, name_color);
    Vector2 pips = {text_x, cell.y + cell.height - TALENTS_VIEW_PIP_HEIGHT - 6.0f};
    Vector2 pip_size = {TALENTS_VIEW_PIP_WIDTH, TALENTS_VIEW_PIP_HEIGHT};
    RenownPanelDrawPips(pips, pip_size, rank, max_rank, selected && can_add, open ? WHITE : TALENTS_VIEW_CLOSED_TINT);
    Rectangle count = {cell.x + cell.width - 58.0f, cell.y + cell.height - 22.0f, 50.0f, 20.0f};
    Color count_color = !open     ? TALENTS_VIEW_CLOSED_TEXT
                        : maxed   ? RENOWN_PANEL_GOLD
                        : can_add ? RENOWN_PANEL_GREEN
                                  : RENOWN_PANEL_DIM;
    UiDrawTextRight(GuiFont(FNT_MENU), TextFormat("%d/%d", rank, max_rank), count, 17.0f, count_color);
}

static void TalentsViewDrawRows(TalentsView *v, Rectangle panel, Player *player, bool interactive) {
    const TalentTree *t = TalentTreeAt(v->tree);
    const TalentBuild *build = TalentsViewBuild(v, player);
    int points = TalentPointsEarned(player->experience);
    int tapped = TALENTS_VIEW_NONE;
    for (int row_index = 0; row_index < t->row_count; row_index++) {
        const TalentRow *row = &t->rows[row_index];
        Rectangle rect = TalentsViewRow(panel, t, row_index);
        bool open = TalentRowIsOpen(build, v->tree, row_index);
        TalentsViewDrawRowLink(panel, build, v->tree, row_index);
        for (int i = 0; i < row->talent_count; i++) {
            int talent = row->talents[i];
            Rectangle cell = TalentsViewCell(rect, i, row->talent_count);
            bool selected = talent == v->selected;
            if (TalentsViewTapped(v, TALENTS_TAP_TALENT, talent, cell, interactive)) tapped = talent;
            if (row->choose_one)
                TalentsViewDrawPerk(cell, talent, open, TalentRank(build, talent) > 0, selected);
            else
                TalentsViewDrawTalent(cell, build, talent, open, TalentCanAdd(build, points, talent), selected);
        }
        TalentsViewDrawRowNode(rect, open);
    }
    if (tapped != TALENTS_VIEW_NONE) TalentsViewTapTalent(v, player, tapped);
}

static void TalentsViewNextRankValues(char *out, size_t size, int talent, int rank) {
    const TalentDef *def = TalentAt(talent);
    const char *description = TalentDescription(talent);
    size_t written = 0;
    out[0] = '\0';
    for (int i = 0; i < def->effect_count && written < size; i++) {
        char placeholder[8];
        snprintf(placeholder, sizeof(placeholder), "{%d}", i);
        if (!strstr(description, placeholder)) continue;
        int value = abs(def->effects[i].value * (rank + 1));
        written += (size_t)snprintf(out + written, size - written, "%s%d%%", written ? " / " : "", value);
    }
}

static void TalentsViewDrawPhrases(Rectangle line, const TalentsPhrase *phrases, int count, float size) {
    Font body = GuiFont(FNT_MENU);
    float width = 0.0f;
    for (int i = 0; i < count; i++) width += phrases[i].gap_before + MeasureTextEx(body, phrases[i].text, size, 1.0f).x;
    float scale = width > line.width ? line.width / width : 1.0f;
    for (int i = 0; i < count; i++) {
        line.x += phrases[i].gap_before * scale;
        UiDrawTextLeftMiddle(body, phrases[i].text, line, size * scale, phrases[i].color);
        line.x += MeasureTextEx(body, phrases[i].text, size, 1.0f).x * scale;
    }
}

static void TalentsViewDrawFacts(const TalentsView *v, Rectangle panel, Player *player) {
    const TalentBuild *build = TalentsViewBuild(v, player);
    const TalentDef *def = TalentAt(v->selected);
    int rank = TalentRank(build, v->selected), helped = TalentsViewHeroesHelped(player, v->squad, v->selected);
    TalentsPhrase phrases[TALENTS_VIEW_PHRASE_CAPACITY] = {0};
    int count = 0;
    TalentsPhrase *helps = &phrases[count++];
    helps->color = helped > 0 ? RENOWN_PANEL_TEXT : TALENTS_VIEW_WARNING;
    if (helped > 0)
        LocFormatInt(helps->text, sizeof(helps->text), "HODA_TALENTS_HELPS", helped);
    else
        StrCopy(helps->text, sizeof(helps->text), LocGet("HODA_TALENTS_HELPS_NONE"));
    if (!TalentRowIsOpen(build, def->tree, def->row)) {
        TalentsPhrase *closed = &phrases[count++];
        closed->color = RENOWN_PANEL_GOLD;
        closed->gap_before = TALENTS_VIEW_FACT_GAP;
        LocFormatInt(closed->text, sizeof(closed->text), "HODA_TALENTS_ROW_LOCKED", TalentRowOf(v->selected)->points);
    } else if (rank > 0 && rank < def->max_rank) {
        TalentsPhrase *label = &phrases[count++], *values = &phrases[count++];
        label->color = RENOWN_PANEL_DIM;
        label->gap_before = TALENTS_VIEW_FACT_GAP;
        StrCopy(label->text, sizeof(label->text), LocGet("HODA_TALENTS_NEXT_RANK"));
        values->color = RENOWN_PANEL_GREEN;
        values->gap_before = TALENTS_VIEW_VALUE_GAP;
        TalentsViewNextRankValues(values->text, sizeof(values->text), v->selected, rank);
    }
    TalentsViewDrawPhrases(RenownPanelPlace(panel, TALENTS_VIEW_DETAIL_FACTS), phrases, count, 17.0f);
}

static Rectangle TalentsViewSignPart(Rectangle plate, Rectangle part) {
    float scale = plate.width / TALENTS_VIEW_SIGN_PLATE;
    return (Rectangle){plate.x + part.x * scale, plate.y + part.y * scale, part.width * scale, part.height * scale};
}

static void TalentsViewDrawPlusSign(Texture2D minus_plate, Rectangle plate, Color tint) {
    Rectangle bar = TalentsViewSignPart(plate, TALENTS_VIEW_SIGN_BAR);
    Rectangle upright = {bar.x + bar.width * 0.5f, bar.y + bar.height * 0.5f, bar.width, bar.height};
    Vector2 middle = {bar.width * 0.5f, bar.height * 0.5f};
    DrawTexturePro(minus_plate, TALENTS_VIEW_SIGN_BAR, upright, middle, 90.0f, tint);
    DrawTexturePro(
        minus_plate,
        TALENTS_VIEW_SIGN_BAR_FACE,
        TalentsViewSignPart(plate, TALENTS_VIEW_SIGN_BAR_FACE),
        (Vector2){0},
        0.0f,
        tint
    );
}

static bool
TalentsViewDrawChange(Button *button, Rectangle rect, bool adds, bool perk, bool possible, bool interactive) {
    ButtonTouch touch = ButtonTouchAt(button, rect, interactive && possible, ButtonPointerNow());
    bool chooses = adds && perk, bright = touch.held || (adds && possible);
    Texture2D plate = chooses ? TalentArtTexture(bright ? TALENT_ART_CHOOSE_ON : TALENT_ART_CHOOSE)
                              : TalentArtTexture(bright ? TALENT_ART_MINUS_ON : TALENT_ART_MINUS);
    Color tint = !possible ? TALENTS_VIEW_BUTTON_OFF_TINT : touch.held ? RENOWN_PANEL_DIM : WHITE;
    UiDrawTexture(plate, rect, tint);
    if (adds && !perk) TalentsViewDrawPlusSign(plate, rect, tint);
    return touch.clicked;
}

static void TalentsViewDrawDetail(TalentsView *v, Rectangle panel, Player *player, bool interactive) {
    const TalentBuild *build = TalentsViewBuild(v, player);
    int talent = v->selected, points = TalentPointsEarned(player->experience);
    int rank = TalentRank(build, talent), max_rank = TalentAt(talent)->max_rank;
    bool perk = TalentIsPerk(talent);
    RenownPanelDrawBox(RenownPanelPlace(panel, TALENTS_VIEW_DETAIL), false);
    TalentDrawIcon(talent, RenownPanelPlace(panel, TALENTS_VIEW_DETAIL_ICON), WHITE);
    RenownPanelTextLeft(
        GuiFont(FNT_COOL),
        TalentName(talent),
        RenownPanelPlace(panel, TALENTS_VIEW_DETAIL_NAME),
        22.0f,
        perk ? RENOWN_PANEL_GOLD : RENOWN_PANEL_TEXT
    );
    char text[TALENTS_VIEW_TEXT_CAP];
    if (perk)
        StrCopy(text, sizeof(text), LocGet("HODA_TALENTS_PERK"));
    else
        LocFormatInt2(text, sizeof(text), "HODA_TALENTS_RANK", rank, max_rank);
    RenownPanelTextRight(
        GuiFont(FNT_MENU),
        text,
        RenownPanelPlace(panel, TALENTS_VIEW_DETAIL_RANK),
        17.0f,
        rank >= max_rank ? RENOWN_PANEL_GOLD : RENOWN_PANEL_DIM
    );
    TalentsViewDescribe(text, sizeof(text), talent, rank > 0 ? rank : 1);
    Rectangle box = RenownPanelPlace(panel, TALENTS_VIEW_DETAIL_DESCRIPTION);
    float size = CampaignFitWrappedSize(
        GuiFont(FNT_MENU), text, box, TALENTS_VIEW_DESCRIPTION_SIZE, TALENTS_VIEW_DESCRIPTION_MIN_SIZE
    );
    HeroesDrawRich(GuiFont(FNT_MENU), text, box, size, RENOWN_PANEL_TEXT);
    TalentsViewDrawFacts(v, panel, player);

    bool can_add = TalentCanAdd(build, points, talent), can_remove = TalentCanRemove(build, points, talent);
    Rectangle minus = RenownPanelPlace(panel, TALENTS_VIEW_MINUS), plus = RenownPanelPlace(panel, TALENTS_VIEW_PLUS);
    bool removed = TalentsViewDrawChange(&v->minus, minus, false, perk, can_remove, interactive);
    bool added = TalentsViewDrawChange(&v->plus, plus, true, perk, can_add, interactive);
    if (removed) TalentsViewTakeAway(v, player, talent);
    if (added) TalentsViewAdd(v, player, talent);
}

void TalentsViewDraw(TalentsView *v, Rectangle panel, Player *player, bool interactive) {
    if (!interactive) v->armed = false;
    TalentsViewDrawCard(v, panel, player, interactive);
    TalentsViewDrawTrees(v, panel, player, interactive);
    TalentsViewDrawRows(v, panel, player, interactive);
    TalentsViewDrawDetail(v, panel, player, interactive);
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) v->armed = false;
}
