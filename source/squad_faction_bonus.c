#define SQUAD_FACTION_HEROES SQUAD_SLOT_LARGE
#define SQUAD_FACTION_SHARE_TIME 0.5f
#define SQUAD_FACTION_AURA_TIME 0.625f
#define SQUAD_FACTION_HERO_TIME (SQUAD_FACTION_SHARE_TIME + SQUAD_FACTION_AURA_TIME)
#define SQUAD_FACTION_FADE_TIME 0.375f
#define SQUAD_FACTION_FADE_OUT_START (SQUAD_FACTION_HEROES * SQUAD_FACTION_HERO_TIME)
#define SQUAD_FACTION_SHARE_LIFT (HERO_BONUS_PANEL_HEIGHT * 0.66f)

static const Color SQUAD_FACTION_AMOUNT_COLOR = {0, 255, 20, 255};
static const Color SQUAD_FACTION_SHARE_COLOR = {0, 255, 31, 255};

typedef struct {
    unsigned faction;
    int share_percent[SQUAD_FACTION_HEROES];
    float time;
    int auras_played;
} SquadFactionBonus;

static SquadFactionBonus SquadFactionBonusOf(const Player *player) {
    unsigned shared = SimFactionMask(FACTION_ALL);
    SquadFactionBonus bonus = {0};
    for (int slot = 0; slot < SQUAD_FACTION_HEROES; slot++) {
        const Character *hero = PlayerSquadCharacter(player, slot);
        if (!hero) return (SquadFactionBonus){0};
        shared &= SimHeroFactionMask(hero);
        bonus.share_percent[slot] = (int)lroundf(SimFormationBonus(hero->rarity) * 100.0f);
    }
    bonus.faction = SimFirstFaction(shared);
    return bonus;
}

static void SquadFactionBonusStart(SquadFactionBonus *bonus, const Player *player, float delay) {
    *bonus = SquadFactionBonusOf(player);
    bonus->time = -delay;
}

static void SquadFactionBonusClear(SquadFactionBonus *bonus) {
    *bonus = (SquadFactionBonus){0};
}

static int SquadFactionSharesCounted(const SquadFactionBonus *bonus) {
    if (bonus->time < SQUAD_FACTION_SHARE_TIME) return 0;
    int counted = 1 + (int)((bonus->time - SQUAD_FACTION_SHARE_TIME) / SQUAD_FACTION_HERO_TIME);
    return counted < SQUAD_FACTION_HEROES ? counted : SQUAD_FACTION_HEROES;
}

static int SquadFactionPercentCounted(const SquadFactionBonus *bonus) {
    int percent = 0;
    for (int slot = 0; slot < SquadFactionSharesCounted(bonus); slot++) percent += bonus->share_percent[slot];
    return percent;
}

static int SquadFactionBonusUpdate(SquadFactionBonus *bonus, float dt) {
    if (!bonus->faction) return -1;
    bonus->time += dt;
    if (bonus->time >= SQUAD_FACTION_FADE_OUT_START + SQUAD_FACTION_FADE_TIME) {
        SquadFactionBonusClear(bonus);
        return -1;
    }
    return bonus->auras_played < SquadFactionSharesCounted(bonus) ? bonus->auras_played++ : -1;
}

static float SquadFactionBonusOpacity(float shown_for, float fade_in_time, float time) {
    float fade_out = (time - SQUAD_FACTION_FADE_OUT_START) / SQUAD_FACTION_FADE_TIME;
    return HeroRowBonusEaseOutExpo(shown_for / fade_in_time) * (1.0f - HeroRowBonusEaseOutExpo(fade_out));
}

static void SquadFactionDrawTotal(const SquadFactionBonus *bonus) {
    float opacity = SquadFactionBonusOpacity(bonus->time, SQUAD_FACTION_FADE_TIME, bonus->time);
    Rectangle panel = HeroBonusPanelRect(0.0f, UiWidth(), UiHeight());
    UiDrawTexture(GuiTex(GUI_HEROES_FACTION_BONUS), panel, Fade(WHITE, opacity));

    Rectangle labels = HeroRowBonusChildRect(panel, 0.5f, 0.0f, 0.625f, 1.0f);
    Rectangle title = HeroRowBonusChildRect(labels, -0.49f, 0.44f, 0.75f, 0.5f);
    Rectangle amount = HeroRowBonusChildRect(labels, 0.45f, 0.92f, 0.3f, 0.5f);
    Font font = GuiFont(FNT_COOL);
    const char *total = TextFormat("+%d%%", SquadFactionPercentCounted(bonus));
    UiDrawTextRight(font, LocGet("SQUAD_FACTION_BONUS"), title, 0.22f * title.height, Fade(WHITE, opacity));
    UiDrawTextRight(font, total, amount, 0.25f * amount.height, Fade(SQUAD_FACTION_AMOUNT_COLOR, opacity));
}

static void SquadFactionDrawShare(const SquadFactionBonus *bonus) {
    int slot = (int)(bonus->time / SQUAD_FACTION_HERO_TIME);
    if (slot >= SQUAD_FACTION_HEROES) slot = SQUAD_FACTION_HEROES - 1;
    float shown_for = bonus->time - slot * SQUAD_FACTION_HERO_TIME;
    float opacity = SquadFactionBonusOpacity(shown_for, HERO_ROW_BONUS_MOVE_TIME, bonus->time);
    Rectangle panel = HeroBonusScrollRect(shown_for, SQUAD_FACTION_SHARE_LIFT, UiWidth(), UiHeight());
    UiDrawTexture(GuiTex(GUI_HEROES_FACTION_SHARE), panel, Fade(WHITE, opacity));

    Rectangle label = HeroRowBonusChildRect(panel, 0.2f, 0.5f, 0.9f, 0.5f);
    const char *share = TextFormat("+%d%%", bonus->share_percent[slot]);
    UiDrawTextCentered(
        GuiFont(FNT_COOL), share, label, 0.265f * label.height, Fade(SQUAD_FACTION_SHARE_COLOR, opacity)
    );
}

static void SquadFactionBonusDraw(const SquadFactionBonus *bonus) {
    if (!bonus->faction || bonus->time < 0.0f) return;
    SquadFactionDrawTotal(bonus);
    SquadFactionDrawShare(bonus);
}
