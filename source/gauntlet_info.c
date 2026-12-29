#define GAUNTLET_INFO_PREFAB_HEIGHT 476.0f
#define GAUNTLET_INFO_TITLE_SIZE 25.0f
#define GAUNTLET_INFO_CATEGORY_SIZE 16.0f
#define GAUNTLET_INFO_MAP_TITLE_SIZE 22.0f
#define GAUNTLET_INFO_MAP_TITLE_GAP 6.0f
#define GAUNTLET_INFO_TEXT_SIZE 13.0f
#define GAUNTLET_INFO_TEXT_MIN_SIZE 9.0f
#define GAUNTLET_INFO_REWARD_SIZE 14.0f
#define GAUNTLET_INFO_NAME_SIZE 15.0f
#define GAUNTLET_INFO_STAT_SIZE 13.0f
#define GAUNTLET_INFO_NOTE_SIZE 12.0f
#define GAUNTLET_INFO_TEXT_CAPACITY 4096
#define GAUNTLET_INFO_LINE_CAPACITY 256
#define GAUNTLET_INFO_VOUCHER_BLOODSTONE "bloodstone"
#define GAUNTLET_INFO_BLOODSTONE_COLOR ((Color){235, 72, 24, 255})
#define GAUNTLET_INFO_TEXT_COLOR ((Color){235, 235, 235, 255})
#define GAUNTLET_INFO_MUTED_COLOR ((Color){146, 146, 146, 255})

static const CampaignIguiAnchor GAUNTLET_INFO_FRAME = {0.5f, 1.0f, 1.0f, 0.9f, 1.482f};
static const CampaignIguiAnchor GAUNTLET_INFO_TITLE = {0.0f, 0.0f, 1.0f, 0.1f, 0.0f};
static const CampaignIguiAnchor GAUNTLET_INFO_CATEGORY = {0.5f, 0.21f, 1.99f, 0.3f, 4.35f};
static const CampaignIguiAnchor GAUNTLET_INFO_CATEGORY_HEADER = {0.5f, 0.0f, 1.99f, 0.165f, 24.0f};
static const CampaignIguiAnchor GAUNTLET_INFO_CATEGORY_LABEL = {0.5f, 0.05f, 0.75f, 0.1f, 7.88f};
static const CampaignIguiAnchor GAUNTLET_INFO_CLOSE = {0.985f, 0.065f, 1.0f, 0.113f, 1.0f};
static const CampaignIguiAnchor GAUNTLET_INFO_BODY = {0.5f, 0.65f, 0.82f, 0.72f, 1.88f};
static const CampaignIguiAnchor GAUNTLET_INFO_TEXT = {1.0f, 1.0f, 0.7f, 0.97f, 0.0f};
static const CampaignIguiAnchor GAUNTLET_INFO_CARD = {-0.05f, 0.25f, 1.0f, 1.1f, 0.575f};
static const CampaignIguiAnchor GAUNTLET_INFO_CARD_LABEL = {0.5f, 0.05f, 0.8f, 0.11f, 0.0f};
static const CampaignIguiAnchor GAUNTLET_INFO_PORTRAIT = {0.5f, 0.21f, 1.0f, 0.25f, 1.0f};
static const CampaignIguiAnchor GAUNTLET_INFO_NAME = {0.5f, 0.47f, 0.7f, 0.14f, 0.0f};
static const CampaignIguiAnchor GAUNTLET_INFO_POWER = {0.5f, 0.576f, 1.99f, 0.082f, 4.75f};
static const CampaignIguiAnchor GAUNTLET_INFO_HEALTH = {0.5f, 0.669f, 1.99f, 0.082f, 4.75f};
static const CampaignIguiAnchor GAUNTLET_INFO_INITIATIVE = {0.5f, 0.76f, 1.99f, 0.082f, 4.75f};
static const CampaignIguiAnchor GAUNTLET_INFO_NOTE = {0.42f, 0.88f, 0.7f, 0.11f, 0.0f};
static const CampaignIguiAnchor GAUNTLET_INFO_STAT_ICON = {0.05f, 0.5f, 0.16f, 1.0f, 1.0f};
static const CampaignIguiAnchor GAUNTLET_INFO_STAT_MIN = {0.35f, 1.0f, 0.3f, 0.8f, 0.0f};
static const CampaignIguiAnchor GAUNTLET_INFO_STAT_MAX = {0.92f, 1.0f, 0.28f, 0.8f, 0.0f};
static const CampaignIguiAnchor GAUNTLET_INFO_INITIATIVE_ICON = {0.045f, 0.5f, 0.165f, 1.0f, 0.9f};
static const CampaignIguiAnchor GAUNTLET_INFO_INITIATIVE_LABEL = {0.81f, 1.0f, 0.7f, 0.8f, 0.0f};

static float GauntletInfoTextSize(Rectangle frame, float prefab_size) {
    return prefab_size * frame.height / GAUNTLET_INFO_PREFAB_HEIGHT;
}

static void GauntletInfoDrawCentered(Font font, const char *text, Rectangle box, float size, Color color) {
    UiDrawTextCentered(font, text, box, UiFitTextSize(font, text, size, 1.0f, box.width), color);
}

static Rectangle GauntletInfoTopLine(Rectangle box, float size) {
    return (Rectangle){box.x, box.y, box.width, size};
}

static Rectangle GauntletInfoBottomLine(Rectangle box, float size) {
    return (Rectangle){box.x, box.y + box.height - size, box.width, size};
}

static void GauntletInfoDrawRight(Font font, const char *text, Rectangle box, float size, Color color) {
    UiDrawTextRight(font, text, box, UiFitTextSize(font, text, size, 1.0f, box.width), color);
}

static void GauntletInfoPackName(char *out, size_t size, const char *voucher) {
    char key[GAUNTLET_KEY_CAPACITY];
    snprintf(key, sizeof(key), "%s_PACK_NAME", TextToUpper(voucher));
    StrCopy(out, size, LocGet(key));
}

static Color GauntletInfoPrizeName(char *out, size_t size, const GauntletMap *map, const PvpPrize *prize) {
    switch (prize->kind) {
        case PVP_PRIZE_UNIT: {
            const Character *hero = GauntletRewardHero(map, prize->id);
            GalleryUnitDisplayName(out, (int)size, hero, hero->tier);
            return GearRarityColor(CharacterShownRarity(hero));
        }
        case PVP_PRIZE_GEAR: {
            const GearDef *def = GearDefAt(prize->index);
            StrCopy(out, size, GearTitle(def));
            return GearRarityColor(def->rarity);
        }
        case PVP_PRIZE_TOME:
            StrCopy(out, size, LocGet("HODA_TOME_POPUP_TITLE"));
            return GearRarityColor(RARITY_MYTHIC);
        case PVP_PRIZE_RUNE: {
            const RuneDef *def = RuneDefAt(prize->index);
            StrCopy(out, size, LocGet(def->name_key));
            return GearRarityColor(def->rarity);
        }
        case PVP_PRIZE_VOUCHER:
            break;
    }
    GauntletInfoPackName(out, size, prize->id);
    bool bloodstone = !strcmp(prize->id, GAUNTLET_INFO_VOUCHER_BLOODSTONE);
    return bloodstone ? GAUNTLET_INFO_BLOODSTONE_COLOR : GAUNTLET_INFO_TEXT_COLOR;
}

static void GauntletInfoAppend(char *text, size_t size, const char *line) {
    size_t used = strlen(text);
    snprintf(text + used, size - used, "\n%s", line);
}

static void GauntletInfoAppendReward(char *text, size_t size, int step, const char *reward) {
    char line[GAUNTLET_INFO_LINE_CAPACITY];
    LocFormat2(line, sizeof(line), "HODA_GAUNTLET_ROUND_REWARD", TextFormat("%d", step), reward);
    GauntletInfoAppend(text, size, line);
}

static void GauntletInfoAppendAmount(char *text, size_t size, int step, const char *key, int amount) {
    if (amount <= 0) return;
    char reward[GAUNTLET_INFO_LINE_CAPACITY];
    LocFormatInt(reward, sizeof(reward), key, amount);
    GauntletInfoAppendReward(text, size, step, reward);
}

static void GauntletInfoAppendPrize(char *text, size_t size, const GauntletMap *map, int step, const PvpPrize *prize) {
    char name[GAUNTLET_INFO_LINE_CAPACITY / 2], reward[GAUNTLET_INFO_LINE_CAPACITY];
    Color color = GauntletInfoPrizeName(name, sizeof(name), map, prize);
    const char *count = prize->count > 1 ? TextFormat(" x%d", prize->count) : "";
    snprintf(reward, sizeof(reward), "<color=#%02x%02x%02x>%s%s</color>", color.r, color.g, color.b, name, count);
    GauntletInfoAppendReward(text, size, step, reward);
}

void GauntletInfoText(char *text, size_t size, const GauntletMap *map) {
    LocFormatInt(text, size, map->info_key, map->node_count);
    GauntletInfoAppend(text, size, "");
    GauntletInfoAppend(text, size, LocGet("HODA_GAUNTLET_MILESTONES"));
    for (int step = 1; step <= map->node_count; step++) {
        const PvpReward *reward = &GauntletNodeAt(map, step)->first_clear;
        GauntletInfoAppendAmount(text, size, step, "HODA_GAUNTLET_GOLD", reward->gold);
        GauntletInfoAppendAmount(text, size, step, "HODA_GAUNTLET_GEMS", reward->gems);
        for (int i = 0; i < reward->prize_count; i++)
            GauntletInfoAppendPrize(text, size, map, step, &reward->prizes[i]);
    }
}

static void GauntletInfoDrawStat(Rectangle row, Texture2D icon, int lowest, int highest, float size) {
    Font font = GuiFont(FNT_MENU);
    UiDrawTexture(icon, CampaignIguiRect(row, GAUNTLET_INFO_STAT_ICON), WHITE);
    Rectangle min = CampaignIguiRect(row, GAUNTLET_INFO_STAT_MIN), max = CampaignIguiRect(row, GAUNTLET_INFO_STAT_MAX);
    GauntletInfoDrawRight(font, TextFormat("%d", lowest), min, size, GAUNTLET_INFO_TEXT_COLOR);
    GauntletInfoDrawRight(font, TextFormat("%d", highest), max, size, GAUNTLET_INFO_TEXT_COLOR);
}

static void GauntletInfoDrawInitiative(Rectangle row, Speed speed, float size) {
    GuiId icon = speed == SPEED_QUICK  ? GUI_DETAILS_INIT_QUICK
                 : speed == SPEED_SLOW ? GUI_DETAILS_INIT_SLOW
                                       : GUI_DETAILS_INIT_NORMAL;
    const char *label = LocGet(
        speed == SPEED_QUICK  ? "INITIATIVE_FAST"
        : speed == SPEED_SLOW ? "INITIATIVE_SLOW"
                              : "INITIATIVE_MEDIUM"
    );
    UiDrawTexture(GuiTex(icon), CampaignIguiRect(row, GAUNTLET_INFO_INITIATIVE_ICON), WHITE);
    Rectangle box = CampaignIguiRect(row, GAUNTLET_INFO_INITIATIVE_LABEL);
    GauntletInfoDrawRight(GuiFont(FNT_MENU), label, box, size, GAUNTLET_INFO_TEXT_COLOR);
}

static void GauntletInfoDrawTopReward(Rectangle frame, Rectangle card, const GauntletMap *map) {
    const PvpPrize *prize = GauntletTopReward(map);
    const Character *hero = GauntletRewardHero(map, prize->id);
    const TierStats *stats = &hero->stats[hero->tier];
    int max_power = TierPowerAtLevel(stats, stats->max_level) + FortifyMaxBonus(hero, FORTIFY_STAT_POWER);
    int max_health = TierHealthAtLevel(stats, stats->max_level) + FortifyMaxBonus(hero, FORTIFY_STAT_HEALTH);
    Font font = GuiFont(FNT_MENU);
    float stat_size = GauntletInfoTextSize(frame, GAUNTLET_INFO_STAT_SIZE);
    float label_size = GauntletInfoTextSize(frame, GAUNTLET_INFO_REWARD_SIZE);
    float note_size = GauntletInfoTextSize(frame, GAUNTLET_INFO_NOTE_SIZE);

    UiDrawTexture(GuiTex(GUI_MAP_INFO_CARD), card, WHITE);
    GauntletInfoDrawCentered(
        font,
        LocGet("NEXUS_MAP_INFO_REWARD_TITLE"),
        GauntletInfoBottomLine(CampaignIguiRect(card, GAUNTLET_INFO_CARD_LABEL), label_size),
        label_size,
        GAUNTLET_INFO_MUTED_COLOR
    );
    UiDrawTexture(PvpPrizeTexture(prize), CampaignIguiRect(card, GAUNTLET_INFO_PORTRAIT), WHITE);
    GauntletInfoDrawCentered(
        font,
        CharacterName(hero),
        CampaignIguiRect(card, GAUNTLET_INFO_NAME),
        GauntletInfoTextSize(frame, GAUNTLET_INFO_NAME_SIZE),
        GAUNTLET_INFO_TEXT_COLOR
    );
    Rectangle power = CampaignIguiRect(card, GAUNTLET_INFO_POWER);
    Rectangle health = CampaignIguiRect(card, GAUNTLET_INFO_HEALTH);
    GauntletInfoDrawStat(power, GuiTex(GUI_DETAILS_POWER), stats->base_power, max_power, stat_size);
    GauntletInfoDrawStat(health, GuiTex(GUI_DETAILS_HEALTH), stats->base_health, max_health, stat_size);
    GauntletInfoDrawInitiative(CampaignIguiRect(card, GAUNTLET_INFO_INITIATIVE), hero->speed, stat_size);
    GauntletInfoDrawRight(
        font,
        LocGet("UNIT_DETAIL_MAX_STAT"),
        GauntletInfoTopLine(CampaignIguiRect(card, GAUNTLET_INFO_NOTE), note_size),
        note_size,
        GAUNTLET_INFO_MUTED_COLOR
    );
}

static void GauntletInfoDrawText(Rectangle frame, Rectangle box, const GauntletMap *map) {
    Font title_font = GuiFont(FNT_COOL), font = GuiFont(FNT_MENU);
    const char *title = LocGet(map->title_key);
    float title_size = GauntletInfoTextSize(frame, GAUNTLET_INFO_MAP_TITLE_SIZE);
    title_size = UiFitTextSize(title_font, title, title_size, 1.0f, box.width);
    DrawTextEx(title_font, title, (Vector2){box.x, box.y}, title_size, 1.0f, GAUNTLET_INFO_TEXT_COLOR);

    char text[GAUNTLET_INFO_TEXT_CAPACITY];
    GauntletInfoText(text, sizeof(text), map);
    float title_height = title_size + GauntletInfoTextSize(frame, GAUNTLET_INFO_MAP_TITLE_GAP);
    Rectangle body = {box.x, box.y + title_height, box.width, box.height - title_height};
    float size = GauntletInfoTextSize(frame, GAUNTLET_INFO_TEXT_SIZE);
    float min_size = GauntletInfoTextSize(frame, GAUNTLET_INFO_TEXT_MIN_SIZE);
    size = CampaignFitWrappedSize(font, text, body, size, min_size);
    HeroesDrawRich(font, text, body, size, GAUNTLET_INFO_TEXT_COLOR);
}

bool GauntletInfoDraw(Button *close, const GauntletMap *map, Color highlight, bool interactive) {
    MessagePopupDrawScrim();
    Rectangle design = {0.0f, 0.0f, UI_DESIGN_W, UI_DESIGN_H};
    Rectangle frame = UiCentredRect(CampaignIguiRect(design, GAUNTLET_INFO_FRAME));
    frame.x += (UiWidth() - UI_DESIGN_W) * 0.5f;
    Rectangle category = CampaignIguiRect(frame, GAUNTLET_INFO_CATEGORY);
    Rectangle body = CampaignIguiRect(frame, GAUNTLET_INFO_BODY);
    float title_size = GauntletInfoTextSize(frame, GAUNTLET_INFO_TITLE_SIZE);

    UiDrawTexture(GuiTex(GUI_QUESTS_BG), frame, WHITE);
    GauntletInfoDrawCentered(
        GuiFont(FNT_COOL),
        LocGet("NEXUS_MAP_INFO_TITLE"),
        GauntletInfoBottomLine(CampaignIguiRect(frame, GAUNTLET_INFO_TITLE), title_size),
        title_size,
        GAUNTLET_INFO_TEXT_COLOR
    );
    UiDrawTexture(GuiTex(GUI_MAP_INFO_HEADER), CampaignIguiRect(category, GAUNTLET_INFO_CATEGORY_HEADER), highlight);
    GauntletInfoDrawCentered(
        GuiFont(FNT_MENU),
        LocGet("Nexus_Gauntlet_Event_Loc_Key"),
        CampaignIguiRect(category, GAUNTLET_INFO_CATEGORY_LABEL),
        GauntletInfoTextSize(frame, GAUNTLET_INFO_CATEGORY_SIZE),
        GAUNTLET_INFO_TEXT_COLOR
    );
    GauntletInfoDrawTopReward(frame, CampaignIguiRect(body, GAUNTLET_INFO_CARD), map);
    GauntletInfoDrawText(frame, CampaignIguiRect(body, GAUNTLET_INFO_TEXT), map);

    if (ButtonDrawEx(close, CampaignIguiRect(frame, GAUNTLET_INFO_CLOSE), interactive)) return true;
    bool tapped_outside = interactive && IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && UiMouse().y > HUD_TOP_HEIGHT &&
                          !CheckCollisionPointRec(UiMouse(), frame);
    if (tapped_outside) GuiSoundPlay(SND_UI_POPUP_CLOSE);
    return tapped_outside;
}
