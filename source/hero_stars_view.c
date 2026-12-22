#define HERO_STARS_MERGE_ACTION "star_merge"
#define HERO_STARS_VIEW_MESSAGE_CAP 1024
#define HERO_STARS_VIEW_BUTTON_TEXT_SCALE 0.62f
#define HERO_STARS_VIEW_BUTTON_ART_WIDTH 256.0f
#define HERO_STARS_VIEW_BUTTON_PLATE_LEFT 1.0f
#define HERO_STARS_VIEW_BUTTON_PLATE_RIGHT 252.0f
#define HERO_STARS_VIEW_LABEL_CAP 64
#define HERO_STARS_VIEW_TEXT_SIZE 18.0f
#define HERO_STARS_VIEW_STAR_SPACING 1.08f
#define HERO_STARS_VIEW_DIALOG_BAND_CENTRE 0.37f
#define HERO_STARS_VIEW_DIALOG_LEVEL_CAP_Y 0.61f
#define HERO_STARS_VIEW_DIALOG_PRICE_X 0.54f
#define HERO_STARS_VIEW_DIALOG_PRICE_Y 0.71f
#define HERO_STARS_VIEW_DIALOG_CARD_SIZE 112.0f
#define HERO_STARS_VIEW_DIALOG_CARD_GAP 6.0f
#define HERO_STARS_VIEW_DIALOG_CARDS_SHOWN 3
#define HERO_STARS_VIEW_DIALOG_PILE_STEP 24.0f
#define HERO_STARS_VIEW_DIALOG_PILE_COUNT_SIZE 30.0f
#define HERO_STARS_VIEW_DIALOG_BUTTON_SPAN 0.28f
#define HERO_STARS_VIEW_DIALOG_ARROW_SIZE 34.0f
#define HERO_STARS_VIEW_DIALOG_ARROW_GAP 20.0f
#define HERO_STARS_VIEW_DIALOG_STAR_SIZE 44.0f
#define HERO_STARS_VIEW_DIALOG_STAR_ROW_DROP 4.4f
#define HERO_STARS_VIEW_DIALOG_TEXT_SIZE 22.0f
#define HERO_STARS_VIEW_CELEBRATION_PULSES 2.0

static const Color HERO_STARS_VIEW_TIER_COLORS[HERO_STAR_TIERS + 1] = {
    [HERO_STAR_TIER_NONE] = {150, 150, 150, 255},
    [HERO_STAR_TIER_BRONZE] = {214, 142, 82, 255},
    [HERO_STAR_TIER_SILVER] = {214, 220, 230, 255},
    [HERO_STAR_TIER_GOLD] = {255, 214, 92, 255},
};
static const Color HERO_STARS_VIEW_HINT_COLOR = {150, 150, 150, 255};
static const Color HERO_STARS_VIEW_UNAFFORDABLE_COLOR = {255, 96, 80, 255};

typedef enum {
    HERO_STARS_DIALOG_NONE,
    HERO_STARS_DIALOG_MERGE,
    HERO_STARS_DIALOG_HELP,
} HeroStarsDialog;

typedef struct {
    bool loaded;
    Button merge_ready;
    Button merge_short;
    Button accept;
    Button accept_all;
    Button decline;
    Button dismiss;
    char merge_label[HERO_STARS_VIEW_LABEL_CAP];
    const char *help_title;
    char help[HERO_STARS_VIEW_MESSAGE_CAP];
    HeroStarsDialog dialog;
    double opened_at;
    HeroStarsMerge pending;
    bool merged;
    HeroStarsMerge done;
    uint64_t celebrated_instance;
    double celebrated_at;
} HeroStarsView;

typedef struct {
    int shown;
    float step;
    float cards_width;
    float width;
    char count_label[16];
} HeroStarsViewCopies;

static HeroStarsView hero_stars_view;

static float HeroStarsViewEarningPulse(void) {
    if (getenv("HOD_SHOT")) return 1.0f;
    return HeroStarsEarningPulse(GetTime() - hero_stars_view.opened_at);
}

static void HeroStarsViewEnsure(void) {
    if (hero_stars_view.loaded) return;
    Font font = GuiFont(FNT_COOL);
    Vector2 anchor = {0.5f, 0.5f};
    hero_stars_view.merge_ready = ButtonLoadText(
        GUI_CONSUME_CATEGORY_ON,
        GUI_CONSUME_CATEGORY,
        hero_stars_view.merge_label,
        font,
        anchor,
        HERO_STARS_VIEW_BUTTON_TEXT_SCALE
    );
    hero_stars_view.merge_short = ButtonLoadText(
        GUI_CONSUME_CATEGORY,
        GUI_CONSUME_CATEGORY_ON,
        hero_stars_view.merge_label,
        font,
        anchor,
        HERO_STARS_VIEW_BUTTON_TEXT_SCALE
    );
    hero_stars_view.accept =
        ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, LocGet("HODA_HERO_STARS_MERGE_BUTTON"), font, anchor, 0.3f);
    hero_stars_view.decline =
        ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, LocGet("CONFIRM_DIALOG_NO"), font, anchor, 0.3f);
    hero_stars_view.accept_all =
        ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, LocGet("HODA_HERO_STARS_MERGE_ALL_BUTTON"), font, anchor, 0.3f);
    hero_stars_view.dismiss =
        ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, LocGet("RUNE_SINGLE_CONFIRMATION_OK_BUTTON"), font, anchor, 0.3f);
    hero_stars_view.loaded = true;
}

bool HeroStarsViewDialogOpen(void) {
    return hero_stars_view.dialog != HERO_STARS_DIALOG_NONE;
}

bool HeroStarsViewCloseDialog(void) {
    if (!HeroStarsViewDialogOpen()) return false;
    hero_stars_view.dialog = HERO_STARS_DIALOG_NONE;
    return true;
}

static bool HeroStarsViewCelebrates(const Character *ch) {
    double elapsed = GetTime() - hero_stars_view.celebrated_at;
    return ch->instance_id == hero_stars_view.celebrated_instance && hero_stars_view.celebrated_instance != 0 &&
           elapsed < HERO_STARS_VIEW_CELEBRATION_PULSES / HERO_STAR_EARNING_PULSE_HZ;
}

static void HeroStarsViewDrawStars(const Character *ch, Rectangle row) {
    if (HeroStarsViewCelebrates(ch)) {
        float pulse = HeroStarsEarningPulse(GetTime() - hero_stars_view.celebrated_at);
        HeroStarsDrawEarningInRow(hero_stars_view.done.rank_before, ch->star_rank, row, pulse);
    } else {
        HeroStarsDrawInRow(ch->star_rank, row);
    }
}

static void HeroStarsViewDrawLabel(const char *text, Rectangle area, float scale, Color color) {
    Font font = GuiFont(FNT_MENU);
    float size = UiFitTextSize(font, text, HERO_STARS_VIEW_TEXT_SIZE * scale, 1.0f, area.width);
    UiDrawTextLeftMiddle(font, text, area, size, color);
}

static int HeroStarsViewReachableRank(const Player *p, int hero) {
    int rank = p->roster[hero].star_rank;
    return HeroStarRankWithGold(rank, HeroStarRankWithCopies(rank, PlayerStarCopies(p, hero, NULL, 0)), p->gold);
}

static void HeroStarsViewPreview(const Player *p, int hero, int rank_after) {
    HeroStarsMerge *pending = &hero_stars_view.pending;
    pending->target = hero;
    pending->rank_before = p->roster[hero].star_rank;
    pending->rank_after = rank_after;
    pending->copy_count = HeroStarCopiesBetween(pending->rank_before, rank_after);
    PlayerStarCopies(p, hero, pending->copies, pending->copy_count);
    hero_stars_view.dialog = HERO_STARS_DIALOG_MERGE;
    hero_stars_view.opened_at = GetTime();
}

static void HeroStarsViewOpenDialog(const Player *p, int hero) {
    HeroStarsViewPreview(p, hero, p->roster[hero].star_rank + 1);
}

static void HeroStarsViewOpenHelp(const Player *p, int hero, int owned, int needed) {
    hero_stars_view.help_title = LocGet("HODA_HERO_STARS_HELP_TITLE");
    if (PlayerHeroAway(p, hero))
        StrCopy(hero_stars_view.help, sizeof(hero_stars_view.help), LocGet("HODA_EXPEDITION_HERO_AWAY_MESSAGE"));
    else
        LocFormatInt2(hero_stars_view.help, sizeof(hero_stars_view.help), "HODA_HERO_STARS_HELP", owned, needed);
    hero_stars_view.dialog = HERO_STARS_DIALOG_HELP;
}

static void HeroStarsViewOpenGoldShort(void) {
    hero_stars_view.help_title = LocGet("ERROR_NOT_ENOUGH_GOLD_TITLE");
    StrCopy(hero_stars_view.help, sizeof(hero_stars_view.help), LocGet("MESSAGE_CANT_AFFORD_BODY"));
    hero_stars_view.dialog = HERO_STARS_DIALOG_HELP;
}

static Rectangle HeroStarsViewButtonAroundPlate(Rectangle plate) {
    float texel = plate.width / (HERO_STARS_VIEW_BUTTON_PLATE_RIGHT - HERO_STARS_VIEW_BUTTON_PLATE_LEFT);
    plate.x -= HERO_STARS_VIEW_BUTTON_PLATE_LEFT * texel;
    plate.width = HERO_STARS_VIEW_BUTTON_ART_WIDTH * texel;
    return plate;
}

void HeroStarsViewDrawRow(const Player *p, int hero, Rectangle body, bool input) {
    const Character *ch = &p->roster[hero];
    if (!HeroStarsEarnable(ch)) return;
    HeroStarsViewEnsure();
    HeroStarsViewDrawStars(ch, HeroesDetailsPart(body, HEROES_DETAILS_STARS));
    Rectangle action = HeroesDetailsPart(body, HEROES_DETAILS_STAR_ACTION);
    float scale = HeroesDetailsScale(body);
    if (ch->star_rank >= HERO_STAR_RANK_MAX) {
        Color gold = HERO_STARS_VIEW_TIER_COLORS[HERO_STAR_TIER_GOLD];
        HeroStarsViewDrawLabel(LocGet("HODA_HERO_STARS_MAXED"), action, scale, gold);
        return;
    }
    if (ch->tier != ch->max_tier) {
        char hint[128];
        LocFormat1(hint, sizeof(hint), "HODA_HERO_STARS_NEEDS_TOP_TIER", TIER_NAMES[ch->max_tier]);
        HeroStarsViewDrawLabel(hint, action, scale, HERO_STARS_VIEW_HINT_COLOR);
        return;
    }
    int needed = HeroStarCopiesFor(ch->star_rank);
    int owned = PlayerStarCopies(p, hero, NULL, 0);
    LocFormatInt2(
        hero_stars_view.merge_label, sizeof(hero_stars_view.merge_label), "HODA_HERO_STARS_MERGE_COUNT", owned, needed
    );
    bool ready = owned >= needed && PlayerStarTargetAllowed(p, hero);
    Button *merge = ready ? &hero_stars_view.merge_ready : &hero_stars_view.merge_short;
    if (!ButtonDrawTinted(merge, HeroStarsViewButtonAroundPlate(action), input, ready ? WHITE : LIGHTGRAY)) return;
    if (ready)
        HeroStarsViewOpenDialog(p, hero);
    else
        HeroStarsViewOpenHelp(p, hero, owned, needed);
}

static void HeroStarsViewConfirm(Player *p) {
    HeroStarsMerge *pending = &hero_stars_view.pending;
    hero_stars_view.dialog = HERO_STARS_DIALOG_NONE;
    cJSON *fields = ServerActionCreate(HERO_STARS_MERGE_ACTION);
    cJSON *list = fields ? cJSON_AddArrayToObject(fields, "copies") : NULL;
    if (!list) {
        cJSON_Delete(fields);
        return;
    }
    cJSON_AddNumberToObject(fields, "target", (double)p->roster[pending->target].instance_id);
    for (int i = 0; i < pending->copy_count; i++)
        cJSON_AddItemToArray(list, cJSON_CreateNumber((double)p->roster[pending->copies[i]].instance_id));
    pending->new_target = PlayerStarMerge(p, pending->target, pending->copies, pending->copy_count);
    if (pending->new_target < 0) {
        cJSON_Delete(fields);
        return;
    }
    ProgressionSave(p);
    ServerActionSubmit(fields);
    hero_stars_view.done = *pending;
    hero_stars_view.merged = true;
    hero_stars_view.celebrated_instance = p->roster[pending->new_target].instance_id;
    hero_stars_view.celebrated_at = GetTime();
}

bool HeroStarsViewTakeMerge(HeroStarsMerge *out) {
    if (!hero_stars_view.merged) return false;
    *out = hero_stars_view.done;
    hero_stars_view.merged = false;
    return true;
}

static void HeroStarsViewDrawTitle(const char *title, Rectangle content) {
    Font font = GuiFont(FNT_COOL);
    float size = UiFitTextSize(font, title, MESSAGE_POPUP_TITLE_SIZE, 1.0f, content.width);
    UiDrawTextCentered(font, title, UiRect(content, 0.5f, 0.0f, 1.0f, 0.12f), size, MESSAGE_POPUP_TEXT_COLOR);
}

static Rectangle HeroStarsViewCopyCell(float left, float centre_y) {
    float size = HERO_STARS_VIEW_DIALOG_CARD_SIZE;
    return (Rectangle){left, centre_y - size * 0.5f, size, size};
}

static HeroStarsViewCopies HeroStarsViewLayoutCopies(int count) {
    HeroStarsViewCopies copies = {
        .shown = count, .step = HERO_STARS_VIEW_DIALOG_CARD_SIZE + HERO_STARS_VIEW_DIALOG_CARD_GAP
    };
    if (count > HERO_STARS_VIEW_DIALOG_CARDS_SHOWN) {
        copies.shown = HERO_STARS_VIEW_DIALOG_CARDS_SHOWN;
        copies.step = HERO_STARS_VIEW_DIALOG_PILE_STEP;
        snprintf(copies.count_label, sizeof(copies.count_label), "x%d", count);
    }
    copies.cards_width = copies.step * (float)(copies.shown - 1) + HERO_STARS_VIEW_DIALOG_CARD_SIZE;
    copies.width = copies.cards_width;
    if (copies.count_label[0])
        copies.width +=
            HERO_STARS_VIEW_DIALOG_CARD_GAP +
            MeasureTextEx(GuiFont(FNT_COOL), copies.count_label, HERO_STARS_VIEW_DIALOG_PILE_COUNT_SIZE, 1.0f).x;
    return copies;
}

static void HeroStarsViewDrawCopies(const Heroes *h, const HeroStarsViewCopies *copies, float left, float centre_y) {
    const HeroStarsMerge *pending = &hero_stars_view.pending;
    const int *dearest = pending->copies + pending->copy_count - copies->shown;
    for (int i = 0; i < copies->shown; i++) {
        const HeroCard *card = &h->cards[dearest[i]];
        RosterCardState state = {.progress = card->xp_frac, .maxed = card->xp_frac >= 1.0f};
        RosterDrawCard(card, HeroStarsViewCopyCell(left + copies->step * (float)i, centre_y), &state);
    }
    if (!copies->count_label[0]) return;
    float size = HERO_STARS_VIEW_DIALOG_PILE_COUNT_SIZE;
    Rectangle area = {left + copies->cards_width + HERO_STARS_VIEW_DIALOG_CARD_GAP, centre_y - size * 0.5f, 0.0f, size};
    UiDrawTextLeftMiddle(GuiFont(FNT_COOL), copies->count_label, area, size, MESSAGE_POPUP_TEXT_COLOR);
}

static void HeroStarsViewDrawTierName(HeroStarTier tier, float centre_x, float ink_top) {
    Font font = GuiFont(FNT_COOL);
    const char *name = HeroStarTierName(tier);
    float size = HERO_STARS_VIEW_DIALOG_TEXT_SIZE;
    Vector2 at = {
        centre_x - MeasureTextEx(font, name, size, 1.0f).x * 0.5f, ink_top - UiTextInkSpan(font, name, size).x
    };
    DrawTextEx(font, name, at, size, 1.0f, HERO_STARS_VIEW_TIER_COLORS[tier]);
}

static void HeroStarsViewDrawExchange(const Heroes *h, Rectangle content) {
    float star = HERO_STARS_VIEW_DIALOG_STAR_SIZE, spacing = star * HERO_STARS_VIEW_STAR_SPACING;
    float stars_width = spacing * (float)(HERO_STARS_PER_TIER - 1) + star;
    float arrow = HERO_STARS_VIEW_DIALOG_ARROW_SIZE, arrow_gap = HERO_STARS_VIEW_DIALOG_ARROW_GAP;
    const HeroStarsMerge *pending = &hero_stars_view.pending;
    HeroStarsViewCopies copies = HeroStarsViewLayoutCopies(pending->copy_count);
    float left = content.x + (content.width - copies.width - arrow - arrow_gap * 2.0f - stars_width) * 0.5f;
    float centre_y = content.y + content.height * HERO_STARS_VIEW_DIALOG_BAND_CENTRE;
    float portrait_top = RosterCardPortrait(HeroStarsViewCopyCell(left, centre_y)).y;
    float stars_y = centre_y + HERO_STARS_VIEW_DIALOG_STAR_ROW_DROP;

    HeroStarsViewDrawCopies(h, &copies, left, centre_y);
    left += copies.width + arrow_gap;
    UiDrawTexture(GuiTex(GUI_GALLERY_PAGE_ARROW), (Rectangle){left, stars_y - arrow * 0.5f, arrow, arrow}, WHITE);
    left += arrow + arrow_gap;

    float stars_x = left + stars_width * 0.5f;
    HeroStarsViewDrawTierName(HeroStarTierOf(pending->rank_after), stars_x, portrait_top);
    HeroStarsDrawEarning(
        pending->rank_before,
        pending->rank_after,
        (Vector2){stars_x, stars_y},
        star,
        spacing,
        HeroStarsViewEarningPulse()
    );
}

static Rectangle HeroStarsViewDialogButton(Rectangle popup, int index, int count) {
    Rectangle row = MessagePopupChoiceRow(popup);
    float width = popup.width * HERO_STARS_VIEW_DIALOG_BUTTON_SPAN;
    float left = popup.x + (popup.width - width * (float)count) * 0.5f;
    return (Rectangle){left + width * (float)index, row.y, width, row.height};
}

static void HeroStarsViewDrawMergeDialog(const Heroes *h, Player *p) {
    const HeroStarsMerge *pending = &hero_stars_view.pending;
    const Character *ch = &p->roster[pending->target];
    Rectangle popup = MessagePopupDrawFrame();
    Rectangle content = MessagePopupContent(popup);
    char title[HERO_STARS_VIEW_MESSAGE_CAP], cap_line[128];
    LocFormat1(title, sizeof(title), "HODA_HERO_STARS_MERGE_TITLE", CharacterName(ch));
    HeroStarsViewDrawTitle(title, content);
    HeroStarsViewDrawExchange(h, content);

    int cap = ch->stats[ch->tier].max_level;
    LocFormatInt2(cap_line, sizeof(cap_line), "HODA_HERO_STARS_LEVEL_CAP", cap, cap + pending->copy_count);
    UiDrawTextCentered(
        GuiFont(FNT_MENU),
        cap_line,
        UiRect(content, 0.5f, HERO_STARS_VIEW_DIALOG_LEVEL_CAP_Y, 1.0f, 0.08f),
        HERO_STARS_VIEW_DIALOG_TEXT_SIZE,
        MESSAGE_POPUP_TEXT_COLOR
    );
    int gold = HeroStarGoldBetween(pending->rank_before, pending->rank_after);
    bool affordable = p->gold >= gold;
    MessagePopupDrawPrice(
        UiRect(popup, HERO_STARS_VIEW_DIALOG_PRICE_X, HERO_STARS_VIEW_DIALOG_PRICE_Y, 0.2f, 0.11f),
        LocGet("REFRESH_COST"),
        GUI_HUD_GOLD,
        gold,
        affordable ? WHITE : HERO_STARS_VIEW_UNAFFORDABLE_COLOR
    );

    int reachable = HeroStarsViewReachableRank(p, pending->target);
    int buttons = reachable > pending->rank_after ? 3 : 2;
    bool declined = ButtonDraw(&hero_stars_view.decline, HeroStarsViewDialogButton(popup, 0, buttons));
    ButtonSetClickSound(&hero_stars_view.accept, affordable ? SND_PACK_RARE : SND_UI_CLICK);
    bool accepted = ButtonDraw(&hero_stars_view.accept, HeroStarsViewDialogButton(popup, 1, buttons));
    bool all = buttons == 3 && ButtonDraw(&hero_stars_view.accept_all, HeroStarsViewDialogButton(popup, 2, buttons));
    if (declined)
        hero_stars_view.dialog = HERO_STARS_DIALOG_NONE;
    else if (accepted && !affordable)
        HeroStarsViewOpenGoldShort();
    else if (accepted)
        HeroStarsViewConfirm(p);
    else if (all)
        HeroStarsViewPreview(p, pending->target, reachable);
}

static void HeroStarsViewDrawHelpDialog(void) {
    Rectangle popup = MessagePopupDrawFrame();
    Rectangle content = MessagePopupContent(popup);
    HeroStarsViewDrawTitle(hero_stars_view.help_title, content);
    MessagePopupDrawText(
        GuiFont(FNT_MENU),
        hero_stars_view.help,
        UiRect(content, 0.5f, 0.4f, 1.0f, 0.55f),
        HERO_STARS_VIEW_DIALOG_TEXT_SIZE,
        MESSAGE_POPUP_TEXT_COLOR
    );
    if (ButtonDraw(&hero_stars_view.dismiss, MessagePopupOkButton(popup)))
        hero_stars_view.dialog = HERO_STARS_DIALOG_NONE;
}

static bool HeroStarsViewPendingShown(const Heroes *h, const Player *p) {
    const HeroStarsMerge *pending = &hero_stars_view.pending;
    bool shown = PlayerStarTargetAllowed(p, pending->target);
    for (int i = 0; i < pending->copy_count && shown; i++)
        shown = pending->copies[i] < h->card_count && PlayerStarCopyAllowed(p, pending->target, pending->copies[i]);
    return shown;
}

void HeroStarsViewDrawDialog(const Heroes *h, Player *p) {
    HeroStarsViewEnsure();
    if (hero_stars_view.dialog == HERO_STARS_DIALOG_MERGE && !HeroStarsViewPendingShown(h, p))
        hero_stars_view.dialog = HERO_STARS_DIALOG_NONE;
    if (hero_stars_view.dialog == HERO_STARS_DIALOG_MERGE)
        HeroStarsViewDrawMergeDialog(h, p);
    else if (hero_stars_view.dialog == HERO_STARS_DIALOG_HELP)
        HeroStarsViewDrawHelpDialog();
}
