#define HERO_STARS_MERGE_ACTION "star_merge"
#define HERO_STARS_VIEW_MESSAGE_CAP 512
#define HERO_STARS_VIEW_ROW_LEFT 112.0f
#define HERO_STARS_VIEW_ROW_RIGHT 466.0f
#define HERO_STARS_VIEW_ROW_TOP 89.0f
#define HERO_STARS_VIEW_ROW_HEIGHT 31.0f
#define HERO_STARS_VIEW_DETAILS_SPAN 512.0f
#define HERO_STARS_VIEW_BUTTON_WIDTH 132.0f
#define HERO_STARS_VIEW_LABEL_CAP 64
#define HERO_STARS_VIEW_TEXT_SIZE 18.0f
#define HERO_STARS_VIEW_TEXT_GAP 10.0f
#define HERO_STARS_VIEW_STAR_SPACING 1.08f
#define HERO_STARS_VIEW_DIALOG_STAR_SIZE 44.0f
#define HERO_STARS_VIEW_DIALOG_TEXT_SIZE 22.0f

static const Color HERO_STARS_VIEW_TIER_COLORS[HERO_STAR_TIERS + 1] = {
    [HERO_STAR_TIER_NONE] = {150, 150, 150, 255},
    [HERO_STAR_TIER_BRONZE] = {214, 142, 82, 255},
    [HERO_STAR_TIER_SILVER] = {214, 220, 230, 255},
    [HERO_STAR_TIER_GOLD] = {255, 214, 92, 255},
};
static const Color HERO_STARS_VIEW_HINT_COLOR = {150, 150, 150, 255};

typedef struct {
    bool loaded;
    Button merge;
    Button accept;
    Button decline;
    char merge_label[HERO_STARS_VIEW_LABEL_CAP];
    bool dialog_open;
    double opened_at;
    HeroStarsMerge pending;
    bool merged;
    HeroStarsMerge done;
} HeroStarsView;

static HeroStarsView hero_stars_view;

static float HeroStarsViewEarningPulse(void) {
    if (getenv("HOD_SHOT")) return 1.0f;
    return HeroStarsEarningPulse(GetTime() - hero_stars_view.opened_at);
}

static void HeroStarsViewEnsure(void) {
    if (hero_stars_view.loaded) return;
    Font font = GuiFont(FNT_COOL);
    Vector2 anchor = {0.5f, 0.5f};
    hero_stars_view.merge = ButtonLoadText(
        GUI_CONSUME_CATEGORY, GUI_CONSUME_CATEGORY_ON, LocGet("HODA_HERO_STARS_MERGE_BUTTON"), font, anchor, 0.42f
    );
    hero_stars_view.accept =
        ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, LocGet("HODA_HERO_STARS_MERGE_BUTTON"), font, anchor, 0.3f);
    hero_stars_view.decline =
        ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, LocGet("CONFIRM_DIALOG_NO"), font, anchor, 0.3f);
    ButtonSetClickSound(&hero_stars_view.accept, SND_PACK_RARE);
    hero_stars_view.loaded = true;
}

bool HeroStarsViewDialogOpen(void) {
    return hero_stars_view.dialog_open;
}

bool HeroStarsViewCloseDialog(void) {
    if (!hero_stars_view.dialog_open) return false;
    hero_stars_view.dialog_open = false;
    return true;
}

static Rectangle HeroStarsViewRow(Rectangle body) {
    float sx = body.width / HERO_STARS_VIEW_DETAILS_SPAN, sy = body.height / HERO_STARS_VIEW_DETAILS_SPAN;
    return (Rectangle){
        body.x + HERO_STARS_VIEW_ROW_LEFT * sx,
        body.y + HERO_STARS_VIEW_ROW_TOP * sy,
        (HERO_STARS_VIEW_ROW_RIGHT - HERO_STARS_VIEW_ROW_LEFT) * sx,
        HERO_STARS_VIEW_ROW_HEIGHT * sy,
    };
}

static float HeroStarsViewDrawStars(int rank, Rectangle row) {
    float size = row.height * 0.95f, spacing = size * HERO_STARS_VIEW_STAR_SPACING;
    float width = spacing * (float)(HERO_STARS_PER_TIER - 1) + size;
    Vector2 centre = {row.x + width * 0.5f, row.y + row.height * 0.5f};
    HeroStarsDrawRow(rank, centre, size, spacing, true, WHITE);
    return row.x + width;
}

static void HeroStarsViewDrawLabel(const char *text, float left, float right, Rectangle row, Color color) {
    Font font = GuiFont(FNT_MENU);
    Rectangle area = {
        left + HERO_STARS_VIEW_TEXT_GAP, row.y, right - left - HERO_STARS_VIEW_TEXT_GAP * 2.0f, row.height
    };
    float size = UiFitTextSize(font, text, HERO_STARS_VIEW_TEXT_SIZE, 1.0f, area.width);
    UiDrawTextLeftMiddle(font, text, area, size, color);
}

static void HeroStarsViewOpenDialog(const Player *p, int hero) {
    HeroStarsMerge *pending = &hero_stars_view.pending;
    pending->target = hero;
    pending->copy_count = HeroStarCopiesFor(p->roster[hero].star_rank);
    PlayerStarCopies(p, hero, pending->copies, pending->copy_count);
    hero_stars_view.dialog_open = true;
    hero_stars_view.opened_at = GetTime();
}

void HeroStarsViewDrawRow(const Player *p, int hero, Rectangle body, bool input) {
    HeroStarsViewEnsure();
    const Character *ch = &p->roster[hero];
    Rectangle row = HeroStarsViewRow(body);
    float after_stars = HeroStarsViewDrawStars(ch->star_rank, row);
    float row_right = row.x + row.width;
    HeroStarTier tier = HeroStarTierOf(ch->star_rank);
    if (ch->star_rank >= HERO_STAR_RANK_MAX) {
        HeroStarsViewDrawLabel(
            LocGet("HODA_HERO_STARS_MAXED"), after_stars, row_right, row, HERO_STARS_VIEW_TIER_COLORS[tier]
        );
        return;
    }
    if (ch->tier != ch->max_tier) {
        char hint[128];
        LocFormat1(hint, sizeof(hint), "HODA_HERO_STARS_NEEDS_TOP_TIER", TIER_NAMES[ch->max_tier]);
        HeroStarsViewDrawLabel(hint, after_stars, row_right, row, HERO_STARS_VIEW_HINT_COLOR);
        return;
    }
    float sx = body.width / HERO_STARS_VIEW_DETAILS_SPAN;
    Rectangle button = {
        row_right - HERO_STARS_VIEW_BUTTON_WIDTH * sx, row.y, HERO_STARS_VIEW_BUTTON_WIDTH * sx, row.height
    };
    if (tier != HERO_STAR_TIER_NONE)
        HeroStarsViewDrawLabel(HeroStarTierName(tier), after_stars, button.x, row, HERO_STARS_VIEW_TIER_COLORS[tier]);
    int needed = HeroStarCopiesFor(ch->star_rank);
    int owned = PlayerStarCopies(p, hero, NULL, 0);
    LocFormatInt2(
        hero_stars_view.merge_label,
        sizeof(hero_stars_view.merge_label),
        "HODA_HERO_STARS_MERGE_COUNT",
        owned < needed ? owned : needed,
        needed
    );
    hero_stars_view.merge.label = hero_stars_view.merge_label;
    bool ready = owned >= needed && PlayerStarTargetAllowed(p, hero);
    if (ButtonDrawTinted(&hero_stars_view.merge, button, input && ready, ready ? WHITE : GRAY) && ready)
        HeroStarsViewOpenDialog(p, hero);
}

static void HeroStarsViewConfirm(Player *p) {
    HeroStarsMerge *pending = &hero_stars_view.pending;
    hero_stars_view.dialog_open = false;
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
}

bool HeroStarsViewTakeMerge(HeroStarsMerge *out) {
    if (!hero_stars_view.merged) return false;
    *out = hero_stars_view.done;
    hero_stars_view.merged = false;
    return true;
}

static void HeroStarsViewDrawDialogBody(const Player *p, Rectangle content) {
    const HeroStarsMerge *pending = &hero_stars_view.pending;
    const Character *ch = &p->roster[pending->target];
    char count[16], question[HERO_STARS_VIEW_MESSAGE_CAP];
    snprintf(count, sizeof(count), "%d", pending->copy_count);
    const char *args[] = {count, CharacterName(ch)};
    LocFormatArgs(
        question,
        sizeof(question),
        pending->copy_count == 1 ? "HODA_HERO_STARS_MERGE_ONE" : "HODA_HERO_STARS_MERGE_MANY",
        pending->copy_count == 1 ? args + 1 : args,
        pending->copy_count == 1 ? 1 : 2
    );
    MessagePopupDrawText(
        GuiFont(FNT_MENU),
        question,
        UiRect(content, 0.5f, 0.17f, 1.0f, 0.12f),
        HERO_STARS_VIEW_DIALOG_TEXT_SIZE,
        MESSAGE_POPUP_TEXT_COLOR
    );

    int next = ch->star_rank + 1;
    HeroStarTier tier = HeroStarTierOf(next);
    Rectangle tier_line = UiRect(content, 0.5f, 0.32f, 1.0f, 0.08f);
    UiDrawTextCentered(
        GuiFont(FNT_COOL),
        HeroStarTierName(tier),
        tier_line,
        HERO_STARS_VIEW_DIALOG_TEXT_SIZE,
        HERO_STARS_VIEW_TIER_COLORS[tier]
    );
    Vector2 centre = {content.x + content.width * 0.5f, content.y + content.height * 0.45f};
    float size = HERO_STARS_VIEW_DIALOG_STAR_SIZE;
    HeroStarsDrawEarning(next, centre, size, size * HERO_STARS_VIEW_STAR_SPACING, HeroStarsViewEarningPulse());

    int cap = ch->stats[ch->tier].max_level;
    char cap_line[128];
    LocFormatInt2(cap_line, sizeof(cap_line), "HODA_HERO_STARS_LEVEL_CAP", cap, cap + HeroStarCopiesFor(ch->star_rank));
    UiDrawTextCentered(
        GuiFont(FNT_MENU),
        cap_line,
        UiRect(content, 0.5f, 0.66f, 1.0f, 0.08f),
        HERO_STARS_VIEW_DIALOG_TEXT_SIZE,
        MESSAGE_POPUP_TEXT_COLOR
    );
}

void HeroStarsViewDrawDialog(Player *p) {
    if (!hero_stars_view.dialog_open) return;
    HeroStarsViewEnsure();
    const HeroStarsMerge *pending = &hero_stars_view.pending;
    if (pending->target < 0 || pending->target >= p->roster_count) {
        hero_stars_view.dialog_open = false;
        return;
    }
    Rectangle popup = MessagePopupDrawFrame();
    Rectangle content = MessagePopupContent(popup);
    UiDrawTextCentered(
        GuiFont(FNT_COOL),
        LocGet("HODA_HERO_STARS_MERGE_TITLE"),
        UiRect(content, 0.5f, 0.0f, 1.0f, 0.12f),
        MESSAGE_POPUP_TITLE_SIZE,
        MESSAGE_POPUP_TEXT_COLOR
    );
    HeroStarsViewDrawDialogBody(p, content);
    Rectangle row = MessagePopupChoiceRow(popup);
    if (ButtonDraw(&hero_stars_view.decline, UiRect(row, 0.0f, 0.0f, 0.5f, 1.0f))) {
        hero_stars_view.dialog_open = false;
        return;
    }
    if (ButtonDraw(&hero_stars_view.accept, UiRect(row, 1.0f, 0.0f, 0.5f, 1.0f))) HeroStarsViewConfirm(p);
}
