
#define MM_SX (1280.0f / 1003.0f)
#define MM_SY (648.0f / 564.0f)
#define MM_X(v) ((v) * MM_SX)
#define MM_Y(v) (72.0f + (v) * MM_SY)
#define MM_BOTTOM_Y(v) UiBottomY(MM_Y(v))
#define BATTLE_BOSS_COUNTER_INSET 44.0f
#define BATTLE_BOSS_COUNTER_Y 76.0f
#define BATTLE_BOSS_COUNTER_HEIGHT 36.0f
#define BATTLE_BOSS_COUNTER_PAD 12.0f
#define BATTLE_BOSS_COUNTER_SIZE 24.0f
#define BATTLE_BOSS_COUNTER_ROUNDNESS 0.4f
#define BATTLE_BOSS_COUNTER_SEGMENTS 8
#define BATTLE_BOSS_PANEL_TEXT_INSET 14.0f

static const GuiId BATTLE_UI_FACTION_INTRO_ICON = GUI_DETAILS_POWER;

#define BATTLE_PERKS_SHOWN_MAX 3

typedef enum {
    BATTLE_UI_NONE,
    BATTLE_UI_FIGHT,
    BATTLE_UI_RETREAT,
    BATTLE_UI_RUNES,
    BATTLE_UI_NEXT,
    BATTLE_UI_SQUAD,
} BattleUiAction;

typedef struct {
    const Character *ch;
    bool enemy;
    char name[64];
    int level, power, health;
    bool has_border;
    Color left, right;
    Vector3 world;
} BattlePlate;

typedef struct {
    Button info;
    Button retreat;
    Button fight;
    Button fight_zero;
    Button next;
    char next_label[48];

    bool pvp;
    bool pvp_can_next;
    int pvp_nexts;
    int pvp_gain;
    GuiId pvp_stake_icon;
    int opponent_perks[BATTLE_PERKS_SHOWN_MAX];
    int opponent_perk_count;
    char player_name[64];
    NameBadges player_badges;
    NameBadges opponent_badges;

    char title[128];
    char mastery[64];
    char diff_value[64];
    Color diff_color;
    int energy_cost;
    int gold, xp, gems;
    float reward_preview_time;
    const CampaignNode *node;
    CampaignNode nexus_node;
    bool new_map_on_win;
    bool boss;
    GuildBossFight boss_fight;

    int requested_squad;

    bool tactical;
    BattlePlate plates[2][SQUAD_SLOT_COUNT];
    const BattlePlate *plate_armed;
    bool fast_forward_armed;
    bool detail_close_armed;
    HeroCard detail_card;
    bool detail_open;
    int detail_gear_slot;
    int detail_gear_pressed;
    bool detail_item_close_armed;
} BattleUi;

static void BattleUiParseColored(const char *src, char *out, int cap, Color *col) {
    const char *open = strstr(src, ">");
    const char *close = strstr(src, "</color>");
    if (strncmp(src, "<color=", 7) != 0 || !open || !close || open > close) {
        StrCopy(out, (size_t)cap, src);
        return;
    }
    snprintf(out, (size_t)cap, "%.*s", (int)(close - open - 1), open + 1);
    char name[16] = {0};
    sscanf(src + 7, "%*[\"]%15[^\"]", name);
    for (char *c = name; *c; c++) *c = (char)tolower(*c);
    *col = HeroesRichColor(name, *col);
}

void BattleUiInitialize(BattleUi *ui) {
    memset(ui, 0, sizeof(*ui));
    Font font = GuiFont(FNT_COOL);
    ui->info = ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, LocGet("MORE_INFO"), font, (Vector2){0.5f, 0.5f}, 0.35f);
    ui->info.click = (Sound){0};
    ui->retreat = ButtonLoadText(
        GUI_BTN_GREY, GUI_BTN_GREY_ON, LocGet("BUTTON_MATCHMAKING_RETURN"), font, (Vector2){0.5f, 0.5f}, 0.3f
    );
    const char *fight = LocGet("BUTTON_MATCHMAKING_FIGHT");
    ui->fight = ButtonLoadText(GUI_BTN_GOLD_COST, GUI_BTN_GOLD_COST_ON, fight, font, (Vector2){0.35f, 0.5f}, 0.3f);
    ui->fight_zero = ButtonLoadText(GUI_BTN_GOLD, GUI_BTN_GOLD_ON, fight, font, (Vector2){0.5f, 0.5f}, 0.3f);
    ui->next = ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, ui->next_label, font, (Vector2){0.5f, 0.5f}, 0.3f);
}

static float BattleUiDifficultyRatio(const SimUnit *units) {
    double power[2] = {0}, health[2] = {0};
    for (int side = 0; side < 2; side++) {
        for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
            const SimUnit *unit = &units[side * SQUAD_SLOT_COUNT + slot];
            if (!unit->present) continue;
            power[side] += unit->start_power;
            health[side] += unit->max_health;
        }
    }
    if (power[0] <= 0.0 || health[0] <= 0.0) return 1.0f;
    if (power[1] <= 0.0 || health[1] <= 0.0) return 0.0f;
    return sqrtf((float)((power[1] / power[0]) * (health[1] / health[0])));
}

static const char *BattleUiDifficultyKey(float ratio) {
    return ratio < 0.85f ? "PVE_COLORED_EASY" : ratio <= 1.25f ? "PVE_COLORED_MEDIUM" : "PVE_COLORED_HARD";
}

static bool BattleUiFactionColors(Faction f, Color *left, Color *right) {
    const Color white = {255, 255, 255, 255}, red = {192, 2, 1, 255}, blue = {0, 126, 255, 255},
                black = {60, 60, 60, 255};
    switch (f) {
        case FACTION_WHITE:
            *left = white;
            *right = white;
            break;
        case FACTION_RED:
            *left = red;
            *right = red;
            break;
        case FACTION_BLUE:
            *left = blue;
            *right = blue;
            break;
        case FACTION_BLACK:
            *left = black;
            *right = black;
            break;
        case FACTION_WHITE_RED:
            *left = white;
            *right = red;
            break;
        case FACTION_WHITE_BLUE:
            *left = white;
            *right = blue;
            break;
        case FACTION_RED_BLUE:
            *left = red;
            *right = blue;
            break;
        case FACTION_WHITE_BLACK:
            *left = black;
            *right = white;
            break;
        case FACTION_RED_BLACK:
            *left = black;
            *right = red;
            break;
        case FACTION_BLUE_BLACK:
            *left = black;
            *right = blue;
            break;
        case FACTION_ALL:
            *left = black;
            *right = blue;
            break;
        default:
            return false;
    }
    return true;
}

static void
BattlePlateBuild(BattlePlate *p, const Character *ch, const SimUnit *setup_unit, bool enemy, const BattleSpot *spot) {
    p->ch = ch;
    p->enemy = enemy;

    StrCopy(p->name, sizeof(p->name), CharacterName(ch));

    p->level = ch->level;
    p->power = setup_unit->start_power;
    p->health = setup_unit->max_health;
    p->has_border = BattleUiFactionColors(ch->faction, &p->left, &p->right);
    p->world = (Vector3){spot->x, BattleFeetY(ch->giant ? 2.0f : 1.0f), spot->z};
}

void BattleUiShowSquads(BattleUi *ui, const Player *player, const BattleRoster *enemy) {
    SimUnit preview[SIM_UNIT_COUNT];
    BattleSimPreview(preview, player, enemy);

    const char *diff_key = BattleUiDifficultyKey(BattleUiDifficultyRatio(preview));
    ui->diff_color = (Color){230, 230, 230, 255};
    BattleUiParseColored(LocGet(diff_key), ui->diff_value, sizeof(ui->diff_value), &ui->diff_color);

    ui->detail_open = false;
    ui->plate_armed = NULL;
    memset(ui->plates, 0, sizeof(ui->plates));
    for (int s = 0; s < SQUAD_SLOT_COUNT; s++) {
        const Character *ours = PlayerSquadCharacter(player, s);
        if (ours) BattlePlateBuild(&ui->plates[0][s], ours, &preview[s], false, &BATTLE_PLAYER_SPOTS[s]);
        if (enemy->present[s])
            BattlePlateBuild(
                &ui->plates[1][s], &enemy->chars[s], &preview[SQUAD_SLOT_COUNT + s], true, &BATTLE_ENEMY_SPOTS[s]
            );
    }
}

bool BattleUiCloseDetail(BattleUi *ui) {
    if (!ui->detail_open) return false;
    ui->detail_open = false;
    GuiSoundPlay(SND_UI_POPUP_CLOSE);
    return true;
}

void BattleUiSetEnergyCost(BattleUi *ui, int energy_cost) {
    ui->energy_cost = energy_cost;
}

void BattleUiEnterNode(
    BattleUi *ui,
    const Player *player,
    const BattleRoster *enemy,
    const CampaignNode *node,
    const char *map_id,
    int step
) {
    char key[96];
    snprintf(key, sizeof(key), "MAP_%s_NODE_%d_NAME", map_id, step);
    const char *name = LocGet(key);
    if (!name[0] && node) name = node->name;
    StrCopy(ui->title, sizeof(ui->title), name);

    StrCopy(ui->mastery, sizeof(ui->mastery), LocGet("PVE_UNLOCKED"));

    ui->node = node;
    ui->pvp = false;
    ui->boss = false;
    ui->opponent_perk_count = 0;
    ui->energy_cost = node ? node->energy_cost : 1;
    ui->gold = node ? node->gold : 0;
    ui->xp = node ? node->xp : 0;
    ui->gems = node ? node->default_gems : 0;
    ui->reward_preview_time = 0.0f;
    ui->new_map_on_win = false;
    StrCopy(ui->player_name, sizeof(ui->player_name), player->name);
    ui->player_badges = PlayerNameBadges(player);
    ui->opponent_badges = (NameBadges){0};

    ui->tactical = false;
    ui->info.label = LocGet("MORE_INFO");
    BattleUiShowSquads(ui, player, enemy);
}

void BattleUiEnterNexusNode(
    BattleUi *ui,
    const Player *player,
    const BattleRoster *enemy,
    const NexusEvent *event,
    const NexusDifficulty *difficulty,
    int step,
    int energy_cost
) {
    int index = (int)Clamp((float)(step - 1), 0.0f, (float)(difficulty->node_count - 1));
    const NexusNode *node = &difficulty->nodes[index];
    ui->nexus_node = (CampaignNode){
        .energy_cost = energy_cost,
        .gold = node->gold,
        .xp = node->xp,
        .wins_to_master = 1,
    };
    BattleUiEnterNode(ui, player, enemy, &ui->nexus_node, difficulty->id, step);
    ui->node = &ui->nexus_node;
    if (event->node_energy > 0)
        StrCopy(ui->title, sizeof(ui->title), NexusDifficultyTitle(difficulty));
    else
        snprintf(ui->title, sizeof(ui->title), "%s — %s", event->name, NexusDifficultyTitle(difficulty));
    LocFormat2(
        ui->mastery,
        sizeof(ui->mastery),
        "PVE_HUB_NEXUS_MAP_PROGRESS_BAR",
        TextFormat("%d", step - 1),
        TextFormat("%d", difficulty->node_count)
    );
}

void BattleUiShowCountdown(BattleUi *ui, const NexusDifficulty *difficulty, long long seconds) {
    char left[48];
    NexusCountdownText(left, sizeof(left), seconds);
    snprintf(ui->title, sizeof(ui->title), "%s (%s)", NexusDifficultyTitle(difficulty), left);
}

void BattleUiHideCountdown(BattleUi *ui, const NexusDifficulty *difficulty) {
    StrCopy(ui->title, sizeof(ui->title), NexusDifficultyTitle(difficulty));
}

static int BattleUiPerksOf(const TalentBuild *build, int *perks) {
    int count = 0;
    for (int talent = 0; talent < TalentCount() && count < BATTLE_PERKS_SHOWN_MAX; talent++)
        if (TalentIsPerk(talent) && TalentRank(build, talent) > 0) perks[count++] = talent;
    return count;
}

void BattleUiEnterPvp(
    BattleUi *ui,
    const Player *player,
    const BattleRoster *enemy,
    const PvpOpponent *opponent,
    int stamina_cost,
    int nexts,
    bool event
) {
    BattleUiEnterNode(ui, player, enemy, NULL, "", 0);
    ui->pvp = true;
    ui->pvp_can_next = nexts >= 0;
    ui->pvp_nexts = nexts;
    ui->pvp_gain = event ? PvpEventBannerReward(opponent, player->pvp.event.banners, true) : opponent->gain;
    ui->pvp_stake_icon = event ? GUI_PVP_BANNER : GUI_TAB_TROPHY;
    ui->energy_cost = stamina_cost;
    ui->gold = PvpGoldReward(opponent, true);
    ui->xp = PvpXpReward(opponent, true);
    StrCopy(ui->title, sizeof(ui->title), PvpOpponentName(opponent));
    ui->opponent_badges = PvpOpponentBadges(opponent);
    ui->opponent_perk_count = BattleUiPerksOf(&enemy->talents, ui->opponent_perks);
    snprintf(ui->next_label, sizeof(ui->next_label), "%s (%d)", LocGet("BUTTON_MATCHMAKING_NEXT"), nexts);
}

void BattleUiEnterGuildBoss(
    BattleUi *ui,
    const Player *player,
    const BattleRoster *enemy,
    GuildBossFight fight,
    int attacks_left,
    int attacks_per_day
) {
    BattleUiEnterNode(ui, player, enemy, NULL, "", 0);
    ui->boss = true;
    ui->boss_fight = fight;
    ui->energy_cost = 0;
    StrCopy(ui->title, sizeof(ui->title), CharacterName(&enemy->chars[SQUAD_SLOT_LARGE]));
    const char *args[] = {TextFormat("%d", attacks_left), TextFormat("%d", attacks_per_day)};
    LocFormatArgs(ui->mastery, sizeof(ui->mastery), "HODA_GUILD_BOSS_ATTACKS_LEFT", args, 2);
}

static long long BattleUiBossDamageSoFar(const BattlePlay *bp) {
    bool ended = bp->state == BP_END_SPLASH || bp->state == BP_SUMMARY || BattlePlayFinished(bp);
    int through = ended ? bp->sim.action_count : bp->action;
    long long damage = 0;
    for (int a = 0; a < through && a < bp->sim.action_count; a++) {
        const BattleSimAction *action = &bp->sim.actions[a];
        if (action->actor < 0 || action->actor / SQUAD_SLOT_COUNT != 0) continue;
        for (int t = 0; t < action->target_count; t++) {
            const BattleSimTarget *target = &action->targets[t];
            int dealt = target->health_delta + target->health_faction_delta;
            if (target->unit / SQUAD_SLOT_COUNT != 0 && dealt < 0) damage -= dealt;
        }
    }
    return GuildBossHitDamage(&bp->sim, damage);
}

static int BattleUiBossLevelsBeaten(const BattleUi *ui, const BattlePlay *bp) {
    return GuildBossFightLevelsBeaten(
        &ui->boss_fight, GuildBossHitDamage(&bp->sim, MissionsBattleFacts(&bp->sim).damage)
    );
}

void GuildBossLevelsBeatenText(char *out, size_t size, int beaten) {
    if (beaten <= 0) {
        StrCopy(out, size, LocGet("HODA_GUILD_BOSS_BATTLE_OVER"));
    } else if (beaten == 1) {
        StrCopy(out, size, LocGet("HODA_GUILD_BOSS_LEVEL_BEATEN"));
    } else {
        const char *args[] = {TextFormat("%d", beaten)};
        LocFormatArgs(out, size, "HODA_GUILD_BOSS_LEVELS_BEATEN", args, 1);
    }
}

static void BattleUiDrawBossCounter(Font cool, const char *text, float x, bool from_right) {
    Color plate = {0, 0, 0, 150}, ink = {240, 236, 222, 255};
    float width = MeasureTextEx(cool, text, BATTLE_BOSS_COUNTER_SIZE, 1.0f).x;
    float left = from_right ? x - width : x;
    Rectangle back = {
        left - BATTLE_BOSS_COUNTER_PAD,
        BATTLE_BOSS_COUNTER_Y,
        width + BATTLE_BOSS_COUNTER_PAD * 2.0f,
        BATTLE_BOSS_COUNTER_HEIGHT
    };
    DrawRectangleRounded(back, BATTLE_BOSS_COUNTER_ROUNDNESS, BATTLE_BOSS_COUNTER_SEGMENTS, plate);
    UiDrawTextLeftMiddle(
        cool,
        text,
        (Rectangle){left, BATTLE_BOSS_COUNTER_Y, width + 1.0f, BATTLE_BOSS_COUNTER_HEIGHT},
        BATTLE_BOSS_COUNTER_SIZE,
        ink
    );
}

static void BattleUiDrawBossCounters(const BattleUi *ui, const BattlePlay *bp, float W, Font cool) {
    long long dealt = BattleUiBossDamageSoFar(bp);
    GuildBossLevel level = GuildBossLevelAfter(&ui->boss_fight, dealt);
    char text[128], amount[GUILD_BOSS_NUMBER_TEXT];
    GuildBossGrouped(amount, sizeof(amount), dealt);
    const char *args[] = {amount};
    LocFormatArgs(text, sizeof(text), "HODA_GUILD_BOSS_RESULT_DAMAGE", args, 1);
    BattleUiDrawBossCounter(cool, text, BATTLE_BOSS_COUNTER_INSET, false);
    GuildBossLevelText(text, sizeof(text), &level);
    BattleUiDrawBossCounter(cool, text, W - BATTLE_BOSS_COUNTER_INSET, true);
}

void BattleUiSetNewMapOnWin(BattleUi *ui, bool enabled) {
    ui->new_map_on_win = enabled;
}

void BattleUiSetNodeWins(BattleUi *ui, int wins) {
    CampaignRewards rewards = CampaignNodeRewardsForWins(ui->node, wins);
    ui->gold = rewards.gold;
    ui->xp = rewards.xp;
    ui->gems = rewards.gems;
    CampaignNodeMasteryLabel(ui->node, wins, ui->mastery, sizeof(ui->mastery));
}

static void BattleUiSetTacticalEx(BattleUi *ui, Battle *battle, bool on, bool play_sound) {
    if (ui->tactical == on) return;
    ui->tactical = on;
    ui->detail_open = false;
    ui->plate_armed = NULL;
    ui->detail_close_armed = false;
    ui->info.label = LocGet(on ? "LESS_INFO" : "MORE_INFO");
    BattleSetTactical(battle, on);
    if (play_sound) GuiSoundPlay(on ? SND_BATTLE_INFO_OPEN : SND_BATTLE_INFO_CLOSE);
}

void BattleUiSetTactical(BattleUi *ui, Battle *battle, bool on) {
    BattleUiSetTacticalEx(ui, battle, on, true);
}

static void BattleUiOpenPlateDetails(BattleUi *ui, const BattlePlate *plate) {
    ui->detail_card = (HeroCard){0};
    HeroCardBuild(&ui->detail_card, plate->ch);
    if (plate->enemy) {
        ui->detail_card.max_level = 0;
        ui->detail_card.xp_frac = 1.0f;
    }
    ui->detail_open = true;
    ui->detail_gear_slot = GEAR_NO_WORN_SLOT;
    ui->detail_gear_pressed = GEAR_NO_WORN_SLOT;
    ui->detail_item_close_armed = false;
}

static void BattleUiDetailTap(BattleUi *ui, const Character *ch, Rectangle details) {
    if (UiInputBlocked()) return;
    Vector2 mouse = UiMouse();
    int under = GearWornSlotAt(ch, details, mouse);
    bool on_card = CheckCollisionPointRec(mouse, details);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        ui->detail_gear_pressed = under;
        ui->detail_item_close_armed = ui->detail_gear_slot != GEAR_NO_WORN_SLOT && on_card;
    }
    if (!IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return;
    if (under != GEAR_NO_WORN_SLOT && under == ui->detail_gear_pressed) {
        GuiClickSoundPlay();
        ui->detail_gear_slot = under == ui->detail_gear_slot ? GEAR_NO_WORN_SLOT : under;
    } else if (ui->detail_item_close_armed && on_card) {
        ui->detail_gear_slot = GEAR_NO_WORN_SLOT;
    }
    ui->detail_gear_pressed = GEAR_NO_WORN_SLOT;
    ui->detail_item_close_armed = false;
}

static void BattleUiDrawDetail(BattleUi *ui, float right) {
    Rectangle details = HeroesDetailsBounds(0.0f, right);
    const Character *ch = ui->detail_card.ch;
    if (GearInSlot(ch, ui->detail_gear_slot)) {
        HeroesDrawDetailsHead(&ui->detail_card, details);
        GearDrawWornItemCard(ch, ui->detail_gear_slot, HeroesDetailsBody(details));
    } else {
        HeroesDrawDetailsAt(&ui->detail_card, details);
    }
    Rectangle panel = GearWornSlotsPanel(ch, details);
    bool input = !UiInputBlocked();
    GearDrawWornSlots(ch, details, ui->detail_gear_slot);
    BattleUiDetailTap(ui, ch, details);
    if (input && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        ui->detail_close_armed = !CheckCollisionPointRec(UiMouse(), panel);
    if (input && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        if (ui->detail_close_armed && !CheckCollisionPointRec(UiMouse(), panel)) ui->detail_open = false;
        ui->detail_close_armed = false;
    }
}

static Rectangle BattleUiPlateRect(const BattlePlate *p, const Camera3D *cam) {
    float w = 135 * MM_SY, h = 75 * MM_SY;
    Vector2 sp = GetWorldToScreen(p->world, *cam);
    float x = sp.x / UiScale() - w * 0.5f;
    float y = sp.y / UiScale() - h * 1.5f;
    x = fminf(fmaxf(x, 2.4f), UiWidth() - w - 2.4f);
    y = fminf(fmaxf(y, 74.0f), UiHeight() - h - 2.4f);
    return (Rectangle){x, y, w, h};
}

static bool BattleUiDrawPlate(const BattlePlate *p, const Camera3D *cam, bool interactive) {
    float k = MM_SY;
    Rectangle plate = BattleUiPlateRect(p, cam);
    float x = plate.x, y = plate.y, w = plate.width, h = plate.height;

    Texture2D bg = GuiTex(GUI_MM_PLATE);
    UiDrawTexture(bg, (Rectangle){x, y, w, 35 * k}, WHITE);

    if (p->has_border) {
        Texture2D border = GuiTex(GUI_MM_PLATE_BORDER);
        float cw = 129 * k, ch = 31 * k, bw = cw * 0.52f;
        Rectangle src = {0, 0, (float)border.width, (float)border.height};
        DrawTexturePro(border, src, (Rectangle){x + 3 * k, y + 2 * k, bw, ch}, (Vector2){0, 0}, 0.0f, p->left);
        src.width = -src.width;
        DrawTexturePro(
            border, src, (Rectangle){x + 3 * k + cw - bw, y + 2 * k, bw, ch}, (Vector2){0, 0}, 0.0f, p->right
        );
    }

    Font cool = GuiFont(FNT_COOL), menu = GuiFont(FNT_MENU);

    Texture2D badge = GuiTex(GUI_HUD_XP);
    Rectangle br = {x - 5.25f * k, y + 0.9f * k, 30 * k, 30 * k};
    UiDrawTexture(badge, br, WHITE);
    char text[16];
    snprintf(text, sizeof(text), "%d", p->level);
    float fs = 15.0f;
    UiDrawTextCentered(cool, text, br, fs, WHITE);

    fs = 13.0f;
    Vector2 tsz = MeasureTextEx(cool, p->name, fs, 1.0f);
    float name_w = 99 * k;
    if (tsz.x > name_w) {
        fs *= name_w / tsz.x;
        tsz = MeasureTextEx(cool, p->name, fs, 1.0f);
    }
    DrawTextEx(
        cool,
        p->name,
        (Vector2){x + 23.4f * k + (name_w - tsz.x) * 0.5f, y + (34 * k - tsz.y) * 0.5f},
        fs,
        1.0f,
        (Color){230, 230, 230, 255}
    );

    Texture2D icons[2] = {GuiTex(GUI_DETAILS_POWER), GuiTex(GUI_MM_HEALTH)};
    int values[2] = {p->power, p->health};
    for (int i = 0; i < 2; i++) {
        Rectangle ir = {x + 34 * k, y + (32.4f + i * 19.6f) * k, 24 * k, 23 * k};
        UiDrawTexture(icons[i], ir, WHITE);
        snprintf(text, sizeof(text), "%d", values[i]);
        fs = 17.0f;
        tsz = MeasureTextEx(menu, text, fs, 1.0f);
        DrawTextEx(menu, text, (Vector2){ir.x + ir.width + 6.0f, ir.y + (ir.height - tsz.y) * 0.5f}, fs, 1.0f, WHITE);
    }

    return interactive && CheckCollisionPointRec(UiMouse(), (Rectangle){x, y, w, h});
}

static void BattleUiRewardRow(float right, float y, Texture2D icon, bool mirror_icon, int value) {
    Font font = GuiFont(FNT_COOL);
    Texture2D tag = GuiTex(GUI_MM_TAG);
    float row_h = 44 * MM_SY, icon_s = 53 * MM_SY, tag_w = MM_X(110);
    Rectangle icon_dst = {right - icon_s, y + (row_h - icon_s) * 0.5f, icon_s, icon_s};
    Rectangle tag_dst = {icon_dst.x + icon_s * 0.5f - tag_w, y, tag_w, row_h};
    UiDrawTexture(tag, tag_dst, WHITE);

    char text[16];
    snprintf(text, sizeof(text), "+%d", value);
    float fs = row_h * 0.6f;
    UiDrawTextRight(font, text, (Rectangle){0.0f, y, icon_dst.x - 6.0f, row_h}, fs, (Color){245, 244, 238, 255});
    Rectangle src = {0, 0, mirror_icon ? -icon.width : icon.width, icon.height};
    DrawTexturePro(icon, src, icon_dst, (Vector2){0, 0}, 0.0f, WHITE);
}

static void BattleUiChanceRow(float right, float y, const ChallengeDropTable *drops, float elapsed) {
    Font font = GuiFont(FNT_COOL);
    Texture2D tag = GuiTex(GUI_MM_TAG);
    float row_h = 44 * MM_SY, icon_s = 53 * MM_SY;
    const char *label = LocGet("REWARD_CHANCE_AT");
    float fs = row_h * 0.45f;
    float text_w = MeasureTextEx(font, label, fs, 1.0f).x;
    float tag_w = fmaxf(MM_X(110), text_w + icon_s * 0.5f + MM_X(24));
    Rectangle icon_dst = {right - icon_s, y + (row_h - icon_s) * 0.5f, icon_s, icon_s};
    Rectangle tag_dst = {icon_dst.x + icon_s * 0.5f - tag_w, y, tag_w, row_h};
    UiDrawTexture(tag, tag_dst, WHITE);
    UiDrawTextRight(font, label, (Rectangle){0.0f, y, icon_dst.x - 6.0f, row_h}, fs, (Color){245, 244, 238, 255});
    ChallengeDropsDrawPreview(drops, icon_dst, elapsed);
}

static const float RIBBON_LEFT[14][4] = {
    {2.9581f, -1.0548f, 0.1963f, 0.0000f},
    {4.2316f, -0.9812f, 0.0000f, 0.0419f},
    {2.9581f, -0.9812f, 0.1963f, 0.0419f},
    {4.2316f, -1.0548f, 0.0000f, 0.0000f},
    {2.3389f, -1.0548f, 0.2918f, 0.0000f},
    {2.3614f, -0.9812f, 0.2883f, 0.0419f},
    {1.7381f, -0.3748f, 0.3844f, 0.3875f},
    {1.6432f, -0.3748f, 0.3990f, 0.3875f},
    {2.3389f, 0.3052f, 0.2918f, 0.7751f},
    {2.3614f, 0.2316f, 0.2883f, 0.7331f},
    {2.9581f, 0.3052f, 0.1963f, 0.7751f},
    {2.9581f, 0.2316f, 0.1963f, 0.7331f},
    {4.2316f, 0.3052f, 0.0000f, 0.7751f},
    {4.2316f, 0.2316f, 0.0000f, 0.7331f}
};
static const unsigned char RIBBON_I[36] = {0, 1, 2, 0, 3, 1, 2, 4,  0, 2, 5,  4,  6,  4,  5,  6,  7,  4,
                                           6, 8, 7, 6, 9, 8, 9, 10, 8, 9, 11, 10, 11, 12, 10, 11, 13, 12};

static void BattleUiSplashChevron(float xpoint, float xopen, float bcy, Color tint) {
    const float dxp = 1.6432f, dxo = 4.2316f, dycy = -0.3748f;
    float xs = (xopen - xpoint) / (dxo - dxp);
    float ys = fabsf(xs);
    Texture2D grunge = GuiTex(GUI_SPLASH_GRUNGE);
    rlSetTexture(grunge.id);
    rlBegin(RL_TRIANGLES);
    rlColor4ub(tint.r, tint.g, tint.b, tint.a);
    for (int k = 0; k < 36; k++) {
        const float *r = RIBBON_LEFT[RIBBON_I[k]];
        rlTexCoord2f(r[2], r[3]);
        rlVertex2f(xpoint + (r[0] - dxp) * xs, bcy - (r[1] - dycy) * ys);
    }
    rlEnd();
    rlSetTexture(0);
}

static void BattleUiResultSplash(BattleUi *ui, BattlePlay *bp, float W, float H, float cx, Font cool) {
    bool won = ui->boss || bp->won;
    float fade = bp->state == BP_END_SPLASH ? bp->t / 0.30f : 1.0f;
    if (fade > 1.0f) fade = 1.0f;
    if (fade < 0.0f) fade = 0.0f;
    fade = fade * fade * (3.0f - 2.0f * fade);

    float bw = W * 0.92f, bh = bw * 0.25f, bcy = H * 0.435f;
    Rectangle banner = {cx - bw * 0.5f, bcy - bh * 0.5f, bw, bh};

    if (won) {
        Texture2D t = GuiTex(GUI_SPLASH_GLOW);
        float gw = bw * 0.6f, gh = gw * 0.42f;
        BeginBlendMode(BLEND_ADDITIVE);
        UiDrawTexture(
            t,
            (Rectangle){cx - gw * 0.5f, bcy - gh * 0.5f, gw, gh},
            (Color){255, 205, 110, (unsigned char)(fade * 205.0f)}
        );
        EndBlendMode();
    } else {
        Texture2D t = GuiTex(GUI_SPLASH_SMOKE);
        UiDrawTexture(
            t,
            (Rectangle){cx - bw * 0.5f, bcy - bh * 0.72f, bw, bh * 1.44f},
            (Color){16, 14, 18, (unsigned char)(fade * 165.0f)}
        );
    }

    {
        Texture2D t = GuiTex(GUI_SPLASH_INKSMEAR);
        UiDrawTexture(t, banner, (Color){0, 0, 0, (unsigned char)(fade * 255.0f)});
    }

    {
        Texture2D t = GuiTex(GUI_SPLASH_INKSPLAT);
        UiDrawTexture(
            t,
            (Rectangle){cx - bw * 0.52f, bcy - bh * 0.60f, bw * 1.04f, bh * 1.20f},
            (Color){0, 0, 0, (unsigned char)(fade * 205.0f)}
        );
    }

    {
        Color arr = won ? (Color){40, 220, 70, (unsigned char)(fade * 235.0f)}
                        : (Color){225, 34, 22, (unsigned char)(fade * 235.0f)};
        rlDisableBackfaceCulling();
        BattleUiSplashChevron(cx - bw * 0.47f, cx - bw * 0.29f, bcy, arr);
        BattleUiSplashChevron(cx + bw * 0.47f, cx + bw * 0.29f, bcy, arr);
        rlDrawRenderBatchActive();
        rlEnableBackfaceCulling();
    }

    {
        const char *msg = LocGet(won ? "BATTLE_RESULTS_VICTORY_MESSAGE" : "BATTLE_RESULTS_DEFEAT_MESSAGE");
        char boss_msg[128];
        if (ui->boss) {
            GuildBossLevelsBeatenText(boss_msg, sizeof(boss_msg), BattleUiBossLevelsBeaten(ui, bp));
            msg = boss_msg;
        }
        float fs = 120.0f;
        Vector2 m = MeasureTextEx(cool, msg, fs, 1.0f);
        if (m.x > 1.0f) fs *= (bw * 0.5f) / m.x;
        if (fs > 132.0f) fs = 132.0f;
        Vector2 ts = MeasureTextEx(cool, msg, fs, 1.0f);
        Vector2 pos = {cx - ts.x * 0.5f, bcy - ts.y * 0.5f};
        Color col = won ? (Color){240, 240, 240, (unsigned char)(fade * 255.0f)}
                        : (Color){139, 0, 0, (unsigned char)(fade * 255.0f)};
        DrawTextEx(
            cool, msg, (Vector2){pos.x + 2.5f, pos.y + 2.5f}, fs, 1.0f, (Color){0, 0, 0, (unsigned char)(fade * 140.0f)}
        );
        DrawTextEx(cool, msg, pos, fs, 1.0f, col);
    }

    if (won && ui->new_map_on_win) {
        const char *msg = LocGet("MAP_PVE_NEWMAPUNLOCK");
        float fs = 34.0f;
        Vector2 ts = MeasureTextEx(cool, msg, fs, 1.0f);
        Vector2 pos = {cx - ts.x * 0.5f, bcy + bh * 0.58f};
        DrawTextEx(
            cool, msg, (Vector2){pos.x + 2.0f, pos.y + 2.0f}, fs, 1.0f, (Color){0, 0, 0, (unsigned char)(fade * 190.0f)}
        );
        DrawTextEx(cool, msg, pos, fs, 1.0f, (Color){244, 204, 99, (unsigned char)(fade * 255.0f)});
    }
}

static void BattleUiIntroText(const BpIntroEvent *event, char *dst, int cap) {
    char value[16];
    if (fabsf(event->value - roundf(event->value)) < 0.05f)
        snprintf(value, sizeof(value), "%.0f", event->value);
    else
        snprintf(value, sizeof(value), "%.1f", event->value);

    HeroesFormat2(dst, cap, LocGet("FACTION_BONUS"), value, "");
}

typedef struct {
    float x, y, width, height, aspect;
} BattleSummaryAnchor;

typedef struct {
    const char *label_key;
    GuiId icon;
    BattleSummaryAnchor icon_anchor;
    FontId value_font;
} BattleSummaryStat;

typedef struct {
    int group;
    BattleSummaryAnchor anchor;
} BattleSummaryBand;

enum { SUMMARY_SIDES = 2, SUMMARY_ROWS_PER_GROUP = 3, SUMMARY_STAT_COUNT = 6, SUMMARY_VALUE_CAPACITY = 64 };

static const float SUMMARY_FADE_TIME = 0.20f;
static const float SUMMARY_SCRIM_OPACITY = 0.7f;
static const float SUMMARY_BAND_OPACITY = 0.7f;
static const float SUMMARY_LABEL_STYLE_TINT = 0.9f;
static const float INQUISITION_LINE_HEIGHT_PER_EM = 1.2f;
static const float SUMMARY_NAME_FONT = 0.4f;
static const float SUMMARY_VS_FONT = 0.35f;
static const float SUMMARY_ROW_FONT = 0.45f;
static const float SUMMARY_TAP_FONT = 0.45f;
static const float SUMMARY_ROW_HEIGHT = 0.333f;
static const float SUMMARY_VALUE_WIDTH = 0.45f;
static const float SUMMARY_ROW_Y[SUMMARY_ROWS_PER_GROUP] = {0.0f, 0.5f, 1.0f};
static const Color SUMMARY_WINNER_COLOR = {34, 204, 43, 255};
static const Color SUMMARY_LOSER_COLOR = {255, 0, 0, 255};
static const Color SUMMARY_STAT_NAME_COLOR = {191, 191, 191, 255};

static const BattleSummaryAnchor SUMMARY_NAMES = {0.5f, 0.25f, 1.0f, 0.1f, 13.0f};
static const BattleSummaryAnchor SUMMARY_PLAYER_NAME = {0.0f, 0.25f, 0.45f, 1.0f, 0.0f};
static const BattleSummaryAnchor SUMMARY_OPPONENT_NAME = {1.0f, 0.25f, 0.45f, 1.0f, 0.0f};
static const BattleSummaryAnchor SUMMARY_VS_IMAGE = {0.5f, 0.0f, 1.0f, 1.0f, 1.077f};
static const BattleSummaryAnchor SUMMARY_VS_LABEL = {1.0f, 0.25f, 1.0f, 1.0f, 0.0f};
static const BattleSummaryAnchor SUMMARY_BACKGROUND = {0.5f, 0.8f, 1.9f, 0.6f, 3.0f};
static const BattleSummaryAnchor SUMMARY_LINES = {0.0f, 0.3f, 1.0f, 0.65f, 0.0f};
static const BattleSummaryAnchor SUMMARY_LABELS = {0.5f, 0.0f, 1.0f, 1.0f, 3.2f};
static const BattleSummaryAnchor SUMMARY_TAP = {0.5f, 0.92f, 1.0f, 0.12f, 0.0f};
static const BattleSummaryAnchor SUMMARY_GROUPS[] = {
    {0.0f, 0.0f, 1.0f, 0.5f, 0.0f},
    {0.0f, 1.0f, 1.0f, 0.5f, 0.0f},
};

static const BattleSummaryBand SUMMARY_BANDS[] = {
    {0, {0.5f, 0.0f, 1.0f, 0.333f, 0.0f}},
    {0, {0.5f, 1.0f, 1.0f, 0.33f, 0.0f}},
    {1, {0.0f, 0.5f, 1.0f, 0.333f, 0.0f}},
};

static const BattleSummaryStat SUMMARY_STATS[SUMMARY_STAT_COUNT] = {
    {"BATTLE_SUMMARY_DAMAGE_DEALT", GUI_SUMMARY_DAMAGE, {0.5f, 0.035f, 1.0f, 0.28f, 1.0f}, FNT_COOL},
    {"BATTLE_SUMMARY_STARTING_HEALTH", GUI_MM_HEALTH, {0.5f, 0.5f, 1.0f, 0.28f, 1.0f}, FNT_COOL},
    {"BATTLE_SUMMARY_CRIT_HITS", GUI_DETAILS_CRIT, {0.5f, 0.965f, 1.0f, 0.28f, 1.0f}, FNT_COOL},
    {"BATTLE_SUMMARY_FACTION_HITS", GUI_SUMMARY_FACTION, {0.5f, 0.05f, 1.0f, 0.25f, 1.0f}, FNT_COOL},
    {"BATTLE_SUMMARY_MVP", GUI_SUMMARY_MVP, {0.5f, 0.5f, 1.0f, 0.28f, 1.0f}, FNT_MENU},
    {"BATTLE_SUMMARY_SURVIVORS", GUI_SUMMARY_SURVIVORS, {0.5f, 0.965f, 1.0f, 0.28f, 1.0f}, FNT_COOL},
};

static Rectangle BattleSummaryRect(Rectangle parent, BattleSummaryAnchor anchor) {
    return HudFitRect(parent, anchor.x, anchor.y, anchor.width, anchor.height, anchor.aspect);
}

static float BattleSummaryLineHeightPerEm(FontId font) {
    return font == FNT_COOL && !LocIdeographic() ? INQUISITION_LINE_HEIGHT_PER_EM : 1.0f;
}

static float BattleSummaryFontSize(FontId font, Rectangle rect, float dynamic_size) {
    return roundf(rect.height * dynamic_size) * BattleSummaryLineHeightPerEm(font);
}

static Color BattleSummaryTextColor(Color label_color, unsigned char alpha) {
    return (Color){
        (unsigned char)roundf(label_color.r * SUMMARY_LABEL_STYLE_TINT),
        (unsigned char)roundf(label_color.g * SUMMARY_LABEL_STYLE_TINT),
        (unsigned char)roundf(label_color.b * SUMMARY_LABEL_STYLE_TINT),
        alpha,
    };
}

static const char *BattleSummaryPlayerName(const BattleUi *ui) {
    return TutorialRunning() || !ui->player_name[0] ? LocGet("BATTLE_SUMMARY_PLAYER") : ui->player_name;
}

static void
BattleSummaryValues(const BattlePlay *bp, char values[SUMMARY_STAT_COUNT][SUMMARY_SIDES][SUMMARY_VALUE_CAPACITY]) {
    BattleSummary sum;
    BattlePlaySummary(bp, &sum);
    for (int side = 0; side < SUMMARY_SIDES; side++) {
        snprintf(values[0][side], SUMMARY_VALUE_CAPACITY, "%d", sum.dmg[side]);
        snprintf(values[1][side], SUMMARY_VALUE_CAPACITY, "%ld", sum.start_hp[side]);
        snprintf(values[2][side], SUMMARY_VALUE_CAPACITY, "%d", sum.crits[side]);
        snprintf(values[3][side], SUMMARY_VALUE_CAPACITY, "%d", sum.fac_hits[side]);
        snprintf(values[4][side], SUMMARY_VALUE_CAPACITY, "%s", sum.mvp[side]);
        snprintf(values[5][side], SUMMARY_VALUE_CAPACITY, "%d", sum.survivors[side]);
    }
}

static void BattleUiDrawSummaryNames(const BattleUi *ui, const BattlePlay *bp, Rectangle screen, unsigned char alpha) {
    Font cool = GuiFont(FNT_COOL);
    Rectangle names = BattleSummaryRect(screen, SUMMARY_NAMES);
    Rectangle player = BattleSummaryRect(names, SUMMARY_PLAYER_NAME);
    Rectangle opponent = BattleSummaryRect(names, SUMMARY_OPPONENT_NAME);
    float name_size = BattleSummaryFontSize(FNT_COOL, player, SUMMARY_NAME_FONT);
    Color winner = BattleSummaryTextColor(SUMMARY_WINNER_COLOR, alpha);
    Color loser = BattleSummaryTextColor(SUMMARY_LOSER_COLOR, alpha);
    UiDrawTextRight(cool, BattleSummaryPlayerName(ui), player, name_size, bp->won ? winner : loser);
    UiDrawTextLeftMiddle(cool, ui->title, opponent, name_size, bp->won ? loser : winner);

    UiDrawTexture(GuiTex(GUI_SUMMARY_VS), BattleSummaryRect(names, SUMMARY_VS_IMAGE), (Color){255, 255, 255, alpha});
    Rectangle vs = BattleSummaryRect(names, SUMMARY_VS_LABEL);
    UiDrawTextCentered(
        cool,
        LocGet("BATTLE_SUMMARY_VS"),
        vs,
        BattleSummaryFontSize(FNT_COOL, vs, SUMMARY_VS_FONT),
        BattleSummaryTextColor(WHITE, alpha)
    );
}

static void BattleUiDrawSummaryStats(const BattlePlay *bp, Rectangle background, unsigned char alpha) {
    Rectangle lines = BattleSummaryRect(background, SUMMARY_LINES);
    Color band = {0, 0, 0, (unsigned char)(SUMMARY_BAND_OPACITY * alpha)};
    for (int i = 0; i < (int)(sizeof(SUMMARY_BANDS) / sizeof(SUMMARY_BANDS[0])); i++) {
        Rectangle group = BattleSummaryRect(lines, SUMMARY_GROUPS[SUMMARY_BANDS[i].group]);
        DrawRectangleRec(BattleSummaryRect(group, SUMMARY_BANDS[i].anchor), band);
    }

    char values[SUMMARY_STAT_COUNT][SUMMARY_SIDES][SUMMARY_VALUE_CAPACITY];
    BattleSummaryValues(bp, values);
    Font menu = GuiFont(FNT_MENU);
    Color stat_name = BattleSummaryTextColor(SUMMARY_STAT_NAME_COLOR, alpha);
    Color value = BattleSummaryTextColor(WHITE, alpha);
    Rectangle labels = BattleSummaryRect(lines, SUMMARY_LABELS);
    for (int i = 0; i < SUMMARY_STAT_COUNT; i++) {
        const BattleSummaryStat *stat = &SUMMARY_STATS[i];
        Rectangle group = BattleSummaryRect(labels, SUMMARY_GROUPS[i / SUMMARY_ROWS_PER_GROUP]);
        float y = SUMMARY_ROW_Y[i % SUMMARY_ROWS_PER_GROUP];
        Rectangle name = HudFitRect(group, 0.5f, y, 1.0f, SUMMARY_ROW_HEIGHT, 0.0f);
        Rectangle player = HudFitRect(group, 0.0f, y, SUMMARY_VALUE_WIDTH, SUMMARY_ROW_HEIGHT, 0.0f);
        Rectangle opponent = HudFitRect(group, 1.0f, y, SUMMARY_VALUE_WIDTH, SUMMARY_ROW_HEIGHT, 0.0f);
        float name_size = BattleSummaryFontSize(FNT_MENU, name, SUMMARY_ROW_FONT);
        float value_size = BattleSummaryFontSize(stat->value_font, player, SUMMARY_ROW_FONT);
        Font value_font = GuiFont(stat->value_font);
        UiDrawTextLeftMiddle(menu, LocGet(stat->label_key), name, name_size, stat_name);
        UiDrawTexture(GuiTex(stat->icon), BattleSummaryRect(group, stat->icon_anchor), (Color){255, 255, 255, alpha});
        UiDrawTextRight(value_font, values[i][0], player, value_size, value);
        UiDrawTextLeftMiddle(value_font, values[i][1], opponent, value_size, value);
    }
}

static void BattleUiDrawSummary(const BattleUi *ui, const BattlePlay *bp, float W, float H) {
    unsigned char alpha = (unsigned char)(255.0f * Clamp(bp->t / SUMMARY_FADE_TIME, 0.0f, 1.0f));
    Rectangle screen = UiFullScaleRoot();
    DrawRectangle(0, 0, (int)W + 1, (int)H + 1, (Color){0, 0, 0, (unsigned char)(SUMMARY_SCRIM_OPACITY * alpha)});
    BattleUiDrawSummaryNames(ui, bp, screen, alpha);

    Rectangle background = BattleSummaryRect(screen, SUMMARY_BACKGROUND);
    UiDrawTexture(GuiTex(GUI_SUMMARY_PLAQUE), background, (Color){255, 255, 255, alpha});
    BattleUiDrawSummaryStats(bp, background, alpha);

    Rectangle tap = BattleSummaryRect(background, SUMMARY_TAP);
    UiDrawTextCentered(
        GuiFont(FNT_MENU),
        LocGet("TAP_TO_CONTINUE"),
        tap,
        BattleSummaryFontSize(FNT_MENU, tap, SUMMARY_TAP_FONT),
        BattleSummaryTextColor(WHITE, alpha)
    );
}

static void BattleUiDrawIntroBanner(const BpIntroEvent *event, float cx, Font cool) {
    Texture2D bg = GuiTex(GUI_COMBAT_PREBATTLE_BG);
    UiDrawTexture(bg, (Rectangle){cx - 237.5f, 198.0f, 475.0f, 65.0f}, WHITE);

    char text[128];
    const RuneDef *rune = event->rune_def >= 0 ? RuneDefAt(event->rune_def) : NULL;
    if (event->event_bonus)
        StrCopy(text, sizeof(text), LocGet("NEXUS_EVENT_BONUS"));
    else if (event->no_event_bonus)
        StrCopy(text, sizeof(text), LocGet("PVP_EVENT_NO_BONUS"));
    else if (rune)
        snprintf(text, sizeof(text), "%s %s", RuneName(rune), RuneValueText(rune));
    else
        BattleUiIntroText(event, text, sizeof(text));
    float fs = 24.0f;
    Vector2 size = MeasureTextEx(cool, text, fs, 1.0f);
    if (size.x > 620.0f) {
        fs *= 620.0f / size.x;
        size = MeasureTextEx(cool, text, fs, 1.0f);
    }
    DrawTextEx(cool, text, (Vector2){cx - size.x * 0.5f, 198.0f + (65.0f - size.y) * 0.5f}, fs, 1.0f, WHITE);

    Texture2D icon = rune ? RuneIconLoad(rune->buff_icon) : GuiTex(BATTLE_UI_FACTION_INTRO_ICON);
    UiDrawTexture(icon, (Rectangle){cx - 36.0f, 252.0f, 72.0f, 72.0f}, WHITE);
}

static const float COMBAT_MESSAGE_RISE = 72.0f;
static const Rectangle COMBAT_MESSAGE_PLATE = {43.0f, 57.0f, 310.0f, 95.0f};

static Rectangle BattleUiCombatMessageRect(float canvas_width, int slot, float rise) {
    float cx = canvas_width * 0.5f;
    float x = slot == 1 ? cx - 468.0f : slot == 0 ? cx - 216.0f : cx + 36.0f;
    return (Rectangle){x, 270.0f - rise, 432.0f, 216.0f};
}

static Vector2 BattleUiRewardCoinStart(float canvas_width) {
    Rectangle actor = BattleUiCombatMessageRect(canvas_width, 0, COMBAT_MESSAGE_RISE);
    float x_max = actor.x + actor.width;
    float y_max = actor.y + actor.height;
    return (Vector2){0.75f * x_max, 0.625f * y_max};
}

static float BattleUiRewardCoinAlpha(float age) {
    if (age <= 0.0f || age >= BP_REWARD_COIN_MOVE_TIME) return 0.0f;
    if (age < BP_REWARD_COIN_FADE_IN) return age / BP_REWARD_COIN_FADE_IN;
    float fade_out_at = BP_REWARD_COIN_MOVE_TIME - BP_REWARD_COIN_FADE_OUT;
    if (age > fade_out_at) return (BP_REWARD_COIN_MOVE_TIME - age) / BP_REWARD_COIN_FADE_OUT;
    return 1.0f;
}

typedef struct {
    float height, text_size, icon_size;
} BattleCalloutStyle;

static const BattleCalloutStyle CALLOUT_NAME = {64.0f, 22.0f, 40.0f};
static const BattleCalloutStyle CALLOUT_HEALTH = {50.0f, 20.0f, 27.0f};
static const float CALLOUT_PLATE_DESIGN_HEIGHT = 128.0f;
static const float CALLOUT_LEFT_CAP = 60.0f;
static const float CALLOUT_RIGHT_CAP = 92.0f;
static const float CALLOUT_ICON_CENTER = 56.0f;
static const float CALLOUT_TEXT_PAD = 6.0f;
static const float CALLOUT_SETTLE_RATE = 12.0f;
static const float CALLOUT_RISE = 24.0f;
static const float CALLOUT_ABOVE_HEAD = 4.0f;
static const float CALLOUT_TOP_LIMIT = 172.0f;
static const float CALLOUT_SIDE_MARGIN = 6.0f;
static const float CALLOUT_PLATE_INSET = 0.12f;
static const Color CALLOUT_NAME_COLOR = {244, 204, 99, 255};
static const Color CALLOUT_DAMAGE_COLOR = {240, 72, 60, 255};
static const Color CALLOUT_HEAL_COLOR = {150, 230, 120, 255};

static void BattleUiDrawCalloutPlate(Rectangle dst, Color tint) {
    Texture2D plate = GuiTex(GUI_COMBAT_BANNER);
    float width = (float)plate.width, height = (float)plate.height;
    float in_texture = height / CALLOUT_PLATE_DESIGN_HEIGHT, on_screen = dst.height / CALLOUT_PLATE_DESIGN_HEIGHT;
    float cuts[] = {0.0f, CALLOUT_LEFT_CAP * in_texture, width - CALLOUT_RIGHT_CAP * in_texture, width};
    float right = dst.x + dst.width;
    float edges[] = {dst.x, dst.x + CALLOUT_LEFT_CAP * on_screen, right - CALLOUT_RIGHT_CAP * on_screen, right};
    for (int i = 0; i < 3; i++) {
        Rectangle src = {cuts[i], 0.0f, cuts[i + 1] - cuts[i], height};
        Rectangle part = {edges[i], dst.y, edges[i + 1] - edges[i], dst.height};
        DrawTexturePro(plate, src, part, (Vector2){0}, 0.0f, tint);
    }
}

static Vector2 BattleUiAboveHead(const BattlePlay *bp, const Battle *battle, int unit) {
    int side = unit / SQUAD_SLOT_COUNT, slot = unit % SQUAD_SLOT_COUNT;
    Vector3 head = bp->units[side][slot].pos;
    head.y += battle->squads.figure_height[side][slot];
    Vector2 screen = GetWorldToScreen(head, battle->cam);
    return (Vector2){screen.x / UiScale(), screen.y / UiScale()};
}

static float BattleUiCalloutAlpha(float age) {
    if (age < BP_CALLOUT_FADE_TIME) return Clamp(age / BP_CALLOUT_FADE_TIME, 0.0f, 1.0f);
    return Clamp((BP_CALLOUT_TIME - age) / BP_CALLOUT_FADE_TIME, 0.0f, 1.0f);
}

static void BattleUiCalloutText(const BpCallout *callout, char *out, size_t size) {
    if (BpCalloutIsName(callout))
        StrCopy(out, size, TalentName(TalentFromId(callout->perk->id)));
    else
        snprintf(out, size, "%+d", callout->health_delta);
}

static const BattleCalloutStyle *BattleUiCalloutStyle(const BpCallout *callout) {
    return BpCalloutIsName(callout) ? &CALLOUT_NAME : &CALLOUT_HEALTH;
}

static void BattleUiDrawCallout(const BpCallout *callout, const char *text, Rectangle dst, float alpha) {
    const BattleCalloutStyle *style = BattleUiCalloutStyle(callout);
    Color tint = Fade(WHITE, alpha);
    BattleUiDrawCalloutPlate(dst, tint);
    float scale = dst.height / CALLOUT_PLATE_DESIGN_HEIGHT;
    Color ink = BpCalloutIsName(callout)    ? CALLOUT_NAME_COLOR
                : callout->health_delta < 0 ? CALLOUT_DAMAGE_COLOR
                                            : CALLOUT_HEAL_COLOR;
    Rectangle label = {dst.x + CALLOUT_LEFT_CAP * scale, dst.y, 0.0f, dst.height};
    label.width = dst.width - (CALLOUT_LEFT_CAP + CALLOUT_RIGHT_CAP) * scale;
    UiDrawTextCentered(GuiFont(FNT_COOL), text, label, style->text_size, Fade(ink, alpha));
    Rectangle icon = {
        dst.x + dst.width - CALLOUT_ICON_CENTER * scale - style->icon_size * 0.5f,
        dst.y + (dst.height - style->icon_size) * 0.5f,
        style->icon_size,
        style->icon_size,
    };
    if (callout->perk)
        TalentDrawIcon(TalentFromId(callout->perk->id), icon, tint);
    else
        UiDrawTexture(GuiTex(GUI_MM_HEALTH), icon, tint);
}

static float BattleUiCalloutShift(Rectangle plate, const Rectangle *taken, int taken_count, bool up) {
    float from = plate.y;
    for (int pass = 0; pass < taken_count; pass++) {
        for (int i = 0; i < taken_count; i++) {
            if (!CheckCollisionRecs(plate, taken[i])) continue;
            plate.y = up ? fminf(plate.y, taken[i].y - plate.height) : fmaxf(plate.y, taken[i].y + taken[i].height);
        }
    }
    return plate.y - from;
}

static float BattleUiCalloutClearShift(Rectangle plate, const Rectangle *taken, int taken_count) {
    float up = BattleUiCalloutShift(plate, taken, taken_count, true);
    float down = BattleUiCalloutShift(plate, taken, taken_count, false);
    bool up_fits = plate.y + up >= CALLOUT_TOP_LIMIT;
    return up_fits && -up <= down ? up : down;
}

static bool BattleUiMessagePlate(const BattlePlay *bp, Rectangle *plate) {
    int shown = (int)(bp->message_t / BP_MESSAGE_TIME);
    if (bp->state != BP_ACT_MESSAGES || shown < 0 || shown >= bp->message_count) return false;
    Rectangle cell = BattleUiCombatMessageRect(UiWidth(), bp->messages[shown].slot, COMBAT_MESSAGE_RISE);
    *plate = (Rectangle){
        cell.x + COMBAT_MESSAGE_PLATE.x,
        cell.y + COMBAT_MESSAGE_PLATE.y,
        COMBAT_MESSAGE_PLATE.width,
        COMBAT_MESSAGE_PLATE.height,
    };
    return true;
}

static Rectangle
BattleUiCalloutRect(const BattlePlay *bp, const Battle *battle, const BpCallout *callout, const char *text) {
    const BattleCalloutStyle *style = BattleUiCalloutStyle(callout);
    float caps = (CALLOUT_LEFT_CAP + CALLOUT_RIGHT_CAP) * style->height / CALLOUT_PLATE_DESIGN_HEIGHT;
    float text_width = MeasureTextEx(GuiFont(FNT_COOL), text, style->text_size, 1.0f).x;
    float width = text_width + 2.0f * CALLOUT_TEXT_PAD + caps;
    Vector2 head = BattleUiAboveHead(bp, battle, callout->unit);
    return (Rectangle){
        Clamp(head.x - width * 0.5f, CALLOUT_SIDE_MARGIN, UiWidth() - width - CALLOUT_SIDE_MARGIN),
        fmaxf(head.y - CALLOUT_ABOVE_HEAD - style->height, CALLOUT_TOP_LIMIT),
        width,
        style->height,
    };
}

static void BattleUiPlaceCallout(BpCallout *callout, Rectangle dst, Rectangle *taken, int *taken_count) {
    Rectangle plate = dst;
    plate.y += CALLOUT_PLATE_INSET * dst.height;
    plate.height *= 1.0f - 2.0f * CALLOUT_PLATE_INSET;
    float shift = BattleUiCalloutClearShift(plate, taken, *taken_count);
    plate.y += shift;
    taken[(*taken_count)++] = plate;
    float settle = callout->placed ? 1.0f - expf(-CALLOUT_SETTLE_RATE * GetFrameTime()) : 1.0f;
    callout->shift += (shift - callout->shift) * settle;
    callout->placed = true;
}

static void
BattleUiDrawCalloutsOfKind(BattlePlay *bp, const Battle *battle, bool names, Rectangle *taken, int *taken_count) {
    for (int i = 0; i < bp->callout_count; i++) {
        BpCallout *callout = &bp->callouts[i];
        if (callout->age < 0.0f || BpCalloutIsName(callout) != names) continue;
        char text[64];
        BattleUiCalloutText(callout, text, sizeof(text));
        Rectangle dst = BattleUiCalloutRect(bp, battle, callout, text);
        BattleUiPlaceCallout(callout, dst, taken, taken_count);
        float risen = Clamp(callout->age / BP_CALLOUT_FADE_TIME, 0.0f, 1.0f);
        dst.y += (1.0f - risen) * CALLOUT_RISE + callout->shift;
        BattleUiDrawCallout(callout, text, dst, BattleUiCalloutAlpha(callout->age));
    }
}

static void BattleUiDrawCallouts(BattlePlay *bp, const Battle *battle) {
    Rectangle taken[BP_MAX_CALLOUTS + 1];
    int taken_count = BattleUiMessagePlate(bp, &taken[0]) ? 1 : 0;
    BattleUiDrawCalloutsOfKind(bp, battle, true, taken, &taken_count);
    BattleUiDrawCalloutsOfKind(bp, battle, false, taken, &taken_count);
}

static void BattleUiDrawCombat(BattleUi *ui, const Battle *battle, BattlePlay *bp) {
    Font cool = GuiFont(FNT_COOL);
    Color off_white = {230, 230, 230, 255};
    const Color style_red = {232, 43, 43, 255};
    float W = UiWidth(), H = UiHeight(), cx = W * 0.5f;

    for (int side = 0; side < 2; side++) {
        float pct = BattlePlayTeamPct(bp, side);
        if (ui->boss && side == 1) {
            GuildBossLevel level = GuildBossLevelAfter(&ui->boss_fight, BattleUiBossDamageSoFar(bp));
            pct = GuildBossLevelLeftPct(&level);
        }
        Texture2D geom = GuiTex(GUI_TEAMBAR_GEOM), fill = GuiTex(GUI_TEAMBAR_FILL);
        Texture2D lcap = GuiTex(GUI_TEAMBAR_LCAP), rcap = GuiTex(GUI_TEAMBAR_RCAP);
        bool mir = side == 1;
#define MMX(x, w) (mir ? W - (x) - (w) : (x))
        Rectangle g = {MMX(2.9f, 570), 7.6f, 570, 65.1f};
        Rectangle gs = {0, 0, mir ? -geom.width : geom.width, geom.height};
        DrawTexturePro(geom, gs, g, (Vector2){0, 0}, 0.0f, WHITE);
        float fw = 541.5f * pct;
        Rectangle f = {mir ? W - 11.5f - fw : 11.5f, 17.4f, fw, 26};
        Rectangle fsrc = {0, 0, mir ? -fill.width : fill.width, fill.height};
        DrawTexturePro(fill, fsrc, f, (Vector2){0, 0}, 0.0f, WHITE);
        Rectangle lc = {MMX(-6.0f, 122.5f), -0.2f, 122.5f, 58.6f};
        Rectangle lcs = {0, 0, mir ? -lcap.width : lcap.width, lcap.height};
        DrawTexturePro(lcap, lcs, lc, (Vector2){0, 0}, 0.0f, WHITE);
        Rectangle rc = {MMX(509.6f, 73.2f), 7.6f, 73.2f, 48.8f};
        Rectangle rcs = {0, 0, mir ? -rcap.width : rcap.width, rcap.height};
        DrawTexturePro(rcap, rcs, rc, (Vector2){0, 0}, 0.0f, WHITE);
#undef MMX
    }

    {
        Texture2D flourish = GuiTex(GUI_COMBAT_FLOURISH);
        Rectangle src = {0, 0, flourish.width, flourish.height};
        DrawTexturePro(flourish, src, (Rectangle){2.9f, 49.9f, 570.0f, 152.0f}, (Vector2){0}, 0.0f, WHITE);
        src.width = -src.width;
        DrawTexturePro(flourish, src, (Rectangle){W - 572.9f, 49.9f, 570.0f, 152.0f}, (Vector2){0}, 0.0f, WHITE);
    }

    if (ui->boss) BattleUiDrawBossCounters(ui, bp, W, cool);

    Rectangle gold_counter = {180.0f, 65.0f, 216.0f, 72.0f};
    Rectangle gold_coin = {315.0f, 73.0f, 54.0f, 54.0f};
    if (bp->gold_counter_alpha > 0.001f) {
        unsigned char ga = (unsigned char)(255.0f * bp->gold_counter_alpha);
        Color gt = {255, 255, 255, ga};
        Texture2D bg = GuiTex(GUI_COMBAT_GOLD_BG), coin = GuiTex(GUI_HUD_GOLD);
        UiDrawTexture(bg, gold_counter, gt);
        UiDrawTexture(coin, gold_coin, gt);
        char amount[16];
        snprintf(amount, sizeof(amount), "%d", bp->total_bonus_gold);
        UiDrawTextRight(
            cool, amount, (Rectangle){0.0f, gold_counter.y, gold_coin.x - 14.0f, gold_counter.height}, 27.0f, gt
        );
    }

    {
        Texture2D plaque = GuiTex(GUI_COMBAT_ROUND);
        Rectangle dst = {cx - 92.7f, 0, 185.5f, 115.2f};
        UiDrawTexture(plaque, dst, WHITE);
        char num[8];
        snprintf(num, sizeof(num), "%d", bp->cur_round);
        float fs = 34.0f;
        UiDrawTextCentered(cool, num, (Rectangle){cx, 8.0f, 0.0f, 69.0f}, fs, off_white);
    }

    if (bp->state == BP_INTRO_BANNER && bp->intro_event >= 0 && bp->intro_event < bp->intro_event_count)
        BattleUiDrawIntroBanner(&bp->intro_events[bp->intro_event], cx, cool);

    int actor = BattlePlayCurrentActor(bp);
    if (actor >= 0) {
        int init_class = BattlePlayActorInitiativeClass(bp);
        Texture2D banner = GuiTex(GUI_COMBAT_BANNER);
        Rectangle dst = {cx - 172.8f + 26.0f, 98.0f, 293.8f, 76.5f};
        UiDrawTexture(banner, dst, WHITE);
        int icon_id = init_class == SIM_INIT_CLASS_FAST   ? GUI_DETAILS_INIT_QUICK
                      : init_class == SIM_INIT_CLASS_SLOW ? GUI_DETAILS_INIT_SLOW
                                                          : GUI_DETAILS_INIT_NORMAL;
        Texture2D icon = GuiTex(icon_id);
        UiDrawTexture(icon, (Rectangle){cx + 86.0f, 91.0f, 81, 90}, WHITE);
        const char *label = LocGet(
            init_class == SIM_INIT_CLASS_FAST   ? "INITIATIVE_FAST"
            : init_class == SIM_INIT_CLASS_SLOW ? "INITIATIVE_SLOW"
                                                : "INITIATIVE_MEDIUM"
        );
        float fs = 30.0f;
        Vector2 tsz = MeasureTextEx(cool, label, fs, 1.0f);
        DrawTextEx(
            cool,
            label,
            (Vector2){dst.x + (dst.width - tsz.x) * 0.5f - 20.0f, dst.y + (dst.height - tsz.y) * 0.5f},
            fs,
            1.0f,
            off_white
        );
    }

    if ((bp->state == BP_ACT_MESSAGES || bp->state == BP_ACT_FLIGHT) && bp->message_count > 0) {
        int idx = (int)(bp->message_t / BP_MESSAGE_TIME);
        if (idx >= 0 && idx < bp->message_count && bp->state == BP_ACT_MESSAGES) {
            BpMessage *m = &bp->messages[idx];
            float within = bp->message_t - idx * BP_MESSAGE_TIME;
            float alpha = within < 0.15f ? within / 0.15f : within > 0.91f ? (BP_MESSAGE_TIME - within) / 0.15f : 1.0f;
            if (alpha < 0) alpha = 0;
            if (alpha > 1) alpha = 1;
            float rise = (within < 0.15f ? within / 0.15f : 1.0f) * COMBAT_MESSAGE_RISE;
            Rectangle cell = BattleUiCombatMessageRect(W, m->slot, rise);
            if (m->icon >= 0) {
                Texture2D icon = GuiTex((GuiId)m->icon);
                Color tint = {255, 255, 255, (unsigned char)(alpha * 255)};
                UiDrawTexture(icon, cell, tint);
            }
            float fs = 28.0f * m->big;
            Color col = m->color;
            col.a = (unsigned char)(alpha * 255);
            Vector2 tsz = MeasureTextEx(cool, m->text, fs, 1.0f);
            DrawTextEx(
                cool,
                m->text,
                (Vector2){cell.x + cell.width * 0.55f - tsz.x, cell.y + cell.height * 0.42f},
                fs,
                1.0f,
                col
            );
            if (m->bonus[0]) {
                Color bc = m->bonus_color.a ? m->bonus_color : style_red;
                bc.a = col.a;
                const float bonus_size = 22.0f;
                float bonus_width = MeasureTextEx(cool, m->bonus, bonus_size, 1.0f).x;
                float bonus_x = cell.x + cell.width * 0.55f - fmaxf(tsz.x, bonus_width);
                DrawTextEx(cool, m->bonus, (Vector2){bonus_x, cell.y + cell.height * 0.42f + fs}, bonus_size, 1.0f, bc);
            }
        }
    }

    if (bp->state != BP_END_SPLASH && bp->state != BP_SUMMARY) BattleUiDrawCallouts(bp, battle);

    if (bp->reward_anim_active) {
        Texture2D coin = GuiTex(GUI_HUD_GOLD);
        Vector2 start = BattleUiRewardCoinStart(W);
        Vector2 end = {gold_coin.x, gold_coin.y};
        for (int i = 0; i < BP_REWARD_COIN_COUNT; i++) {
            float age = bp->reward_anim_t - i * BP_REWARD_COIN_STAGGER;
            float alpha = BattleUiRewardCoinAlpha(age);
            if (alpha <= 0.0f) continue;
            float q = age / BP_REWARD_COIN_MOVE_TIME;
            Vector2 p = Vector2Lerp(start, end, q * q);
            float size = 26.0f;
            unsigned char ca = (unsigned char)(255.0f * alpha);
            UiDrawTexture(
                coin, (Rectangle){p.x - size * 0.5f, p.y - size * 0.5f, size, size}, (Color){255, 255, 255, ca}
            );
        }
    }

    if (bp->state != BP_END_SPLASH && bp->state != BP_SUMMARY) {
        Rectangle r = {12.8f, 356.4f, 72, 72};
        Texture2D ff = GuiTex(BattlePlayFast(bp) ? GUI_COMBAT_FF_ON : GUI_COMBAT_FF);
        UiDrawTexture(ff, r, WHITE);
        bool hover = CheckCollisionPointRec(UiMouse(), r);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ui->fast_forward_armed = hover;
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            bool clicked = ui->fast_forward_armed && hover;
            ui->fast_forward_armed = false;
            if (clicked) {
                GuiSoundPlay(SND_COMBAT_SPEED);
                BattlePlayToggleSpeed(bp);
            }
        }
    } else
        ui->fast_forward_armed = false;

    if (bp->state == BP_END_SPLASH || bp->state == BP_SUMMARY) {
        BattleUiResultSplash(ui, bp, W, H, cx, cool);

        if (bp->state == BP_SUMMARY) BattleUiDrawSummary(ui, bp, W, H);
    }
}

static void BattleUiDrawCombatRuneRail(const int *rune_defs, int count, float x) {
    float size = 54.0f;
    for (int i = 0; i < count && i < RUNE_SLOT_COUNT; i++) {
        Texture2D icon = RuneIconLoad(RuneDefAt(rune_defs[i])->icon);
        if (icon.id != 0) UiDrawTexture(icon, (Rectangle){x, 92.0f + i * (size + 4.0f), size * 0.78f, size}, WHITE);
    }
}

static void BattleUiDrawCombatRunes(const BattlePlay *bp, const BattleRoster *enemy) {
    float width = 54.0f * 0.78f;
    BattleUiDrawCombatRuneRail(bp->sim.rune_defs, bp->sim.rune_def_count, 8.0f);
    BattleUiDrawCombatRuneRail(enemy->rune_defs, enemy->rune_def_count, UiWidth() - 8.0f - width);
}

static void BattleUiDrawOpponentRuneSlots(const BattleRoster *enemy) {
    if (enemy->rune_def_count <= 0) return;
    float width = MM_X(76);
    for (int slot = 0; slot < enemy->rune_def_count && slot < RUNE_SLOT_COUNT; slot++) {
        Rectangle rect = {UiWidth() - width, MM_Y(4) + slot * 97 * MM_SY, width, 98 * MM_SY};
        Texture2D texture = RuneIconLoad(RuneDefAt(enemy->rune_defs[slot])->icon);
        UiDrawTexture(texture.id != 0 ? texture : GuiTex(GUI_MM_RUNE_SLOT), rect, WHITE);
    }
}

static const char VS_PERKS_CAPTION_KEY[] = "HODA_TALENTS_ENEMY_PERKS";
static const float VS_PERKS_TOP = 85.0f;
static const float VS_PERKS_CAPTION_HEIGHT = 25.0f;
static const float VS_PERKS_CAPTION_SIZE = 17.0f;
static const float VS_PERKS_ROW_HEIGHT = 32.0f;
static const float VS_PERKS_ROW_STRIDE = 34.0f;
static const float VS_PERKS_NAME_SIZE = 19.0f;
static const float VS_PERKS_WIDTH_MAX = 186.0f;
static const float VS_PERKS_TEXT_GAP = 8.0f;
static const float VS_PERKS_ONE_LINE_SHRINK_MIN = 0.75f;
static const float VS_PERKS_TWO_LINE_SIZE = 0.44f;
static const float VS_PERKS_TAG_LEFT_PAD = 26.0f;
static const float VS_PERKS_SCREEN_GAP = 9.0f;
static const Color VS_PERKS_CAPTION_COLOR = {244, 204, 99, 255};
static const Color VS_PERKS_NAME_COLOR = {245, 244, 238, 255};

static float BattleUiPerksLeftLimit(const BattleUi *ui, const Battle *battle, Rectangle area) {
    float limit = area.x;
    for (int s = 0; ui->tactical && s < SQUAD_SLOT_COUNT; s++) {
        if (!ui->plates[1][s].ch) continue;
        Rectangle plate = BattleUiPlateRect(&ui->plates[1][s], &battle->cam);
        if (CheckCollisionRecs(plate, area)) limit = fmaxf(limit, plate.x + plate.width);
    }
    return limit;
}

static int BattleUiMiddleSpace(const char *text) {
    int length = (int)strlen(text), nearest = -1;
    for (int i = 0; i < length; i++)
        if (text[i] == ' ' && (nearest < 0 || abs(2 * i - length) < abs(2 * nearest - length))) nearest = i;
    return nearest;
}

static void BattleUiDrawPerkTag(Rectangle row, const char *text, float text_right, float size, Color color) {
    Font font = GuiFont(FNT_COOL);
    float room = text_right - row.x - VS_PERKS_TAG_LEFT_PAD;
    float fitted = UiFitTextSize(font, text, size, 1.0f, room);
    int split = fitted < size * VS_PERKS_ONE_LINE_SHRINK_MIN ? BattleUiMiddleSpace(text) : -1;
    char lines[2][64] = {0};
    int line_count = split < 0 ? 1 : 2;
    StrCopy(lines[0], sizeof(lines[0]), text);
    if (split >= 0) {
        lines[0][split] = 0;
        StrCopy(lines[1], sizeof(lines[1]), text + split + 1);
        fitted = fminf(size, row.height * VS_PERKS_TWO_LINE_SIZE);
        for (int i = 0; i < line_count; i++) fitted = UiFitTextSize(font, lines[i], fitted, 1.0f, room);
    }
    float width = 0.0f;
    for (int i = 0; i < line_count; i++) width = fmaxf(width, MeasureTextEx(font, lines[i], fitted, 1.0f).x);
    float left = text_right - width - VS_PERKS_TAG_LEFT_PAD;
    UiDrawTexture(GuiTex(GUI_MM_TAG), (Rectangle){left, row.y, row.x + row.width - left, row.height}, WHITE);
    float line_height = row.height / (float)line_count;
    for (int i = 0; i < line_count; i++) {
        Rectangle line = {0.0f, row.y + line_height * (float)i, text_right, line_height};
        UiDrawTextRight(font, lines[i], line, fitted, color);
    }
}

static void BattleUiDrawOpponentPerks(const BattleUi *ui, const Battle *battle) {
    if (ui->opponent_perk_count == 0) return;
    float runes_width = battle->enemy_roster.rune_def_count > 0 ? 76.0f : 0.0f;
    float right = UiWidth() - MM_X(runes_width + VS_PERKS_SCREEN_GAP);
    float icon_size = VS_PERKS_ROW_HEIGHT * MM_SY;
    float rows_height = (VS_PERKS_CAPTION_HEIGHT + VS_PERKS_ROW_STRIDE * (float)ui->opponent_perk_count) * MM_SY;
    Rectangle area = {right - MM_X(VS_PERKS_WIDTH_MAX), MM_Y(VS_PERKS_TOP), MM_X(VS_PERKS_WIDTH_MAX), rows_height};
    float left = BattleUiPerksLeftLimit(ui, battle, area);
    Rectangle row = {left, area.y, right - left, VS_PERKS_CAPTION_HEIGHT * MM_SY};
    BattleUiDrawPerkTag(
        row, LocGet(VS_PERKS_CAPTION_KEY), right - VS_PERKS_TEXT_GAP, VS_PERKS_CAPTION_SIZE, VS_PERKS_CAPTION_COLOR
    );
    row.y += row.height + (VS_PERKS_ROW_STRIDE - VS_PERKS_ROW_HEIGHT) * MM_SY;
    row.height = icon_size;
    for (int i = 0; i < ui->opponent_perk_count; i++) {
        Rectangle icon = {right - icon_size, row.y, icon_size, icon_size};
        BattleUiDrawPerkTag(
            row, TalentName(ui->opponent_perks[i]), icon.x - VS_PERKS_TEXT_GAP, VS_PERKS_NAME_SIZE, VS_PERKS_NAME_COLOR
        );
        TalentDrawIcon(ui->opponent_perks[i], icon, WHITE);
        row.y += VS_PERKS_ROW_STRIDE * MM_SY;
    }
}

static bool BattleUiDrawRuneSlots(const Player *player, bool input_ok) {
    long long now = RuneNow();
    int squad = player->current_squad;
    int slots = player->runes.prestige_unlocked[squad] ? RUNE_SLOT_COUNT : RUNE_NORMAL_SLOT_COUNT;
    Rectangle area = {0, MM_Y(4), MM_X(76), 97 * MM_SY * slots};
    for (int slot = 0; slot < slots; slot++) {
        Rectangle rect = {0, MM_Y(4) + slot * 97 * MM_SY, MM_X(76), 98 * MM_SY};
        const PlayerRune *rune = RuneInSlot(&player->runes, squad, slot);
        Texture2D texture = rune ? RuneIconLoad(RuneDefFor(rune)->icon) : GuiTex(GUI_MM_RUNE_SLOT);
        if (rune && !RuneIsExpired(rune, now) && texture.id != 0)
            UiDrawTexture(texture, rect, WHITE);
        else
            UiDrawTexture(GuiTex(GUI_MM_RUNE_SLOT), rect, WHITE);
    }
    return input_ok && IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(UiMouse(), area);
}

static const char VS_LABEL_KEY[] = "BATTLE_SUMMARY_VS";
static const Rectangle VS_PLAYER_PLATE = {-398.5f, 20.0f, 321.0f, 61.0f};
static const Rectangle VS_OPPONENT_PLATE = {78.5f, 20.0f, 321.0f, 61.0f};
static const Rectangle VS_PLAYER_NAME = {-368.5f, 27.0f, 261.0f, 50.0f};
static const Rectangle VS_OPPONENT_NAME = {109.5f, 27.0f, 261.0f, 50.0f};
static const Rectangle VS_LABEL_BOX = {-103.5f, 15.0f, 207.0f, 61.0f};
static const Rectangle VS_INFO_BUTTON = {-125.5f, 71.0f, 251.0f, 61.0f};
static const float VS_NAME_FONT = 15.0f;
static const float VS_LABEL_FONT_FRACTION = 0.77f;
static const Vector2 VS_LABEL_SHADOW = {0.01f, 0.05f};
static const Color VS_LABEL_SHADOW_COLOR = {26, 26, 26, 128};

static Rectangle BattleUiMatchmakingRect(float cx, Rectangle design) {
    return (Rectangle){cx + MM_X(design.x), MM_Y(design.y), MM_X(design.width), design.height * MM_SY};
}

static void BattleUiDrawVsPlate(Rectangle box) {
    Texture2D tex = GuiTex(GUI_MM_VS_PLATE);
    float height = fminf(box.height, box.width * (float)tex.height / (float)tex.width);
    float width = height * (float)tex.width / (float)tex.height;
    Rectangle dst = {box.x + (box.width - width) * 0.5f, box.y + (box.height - height) * 0.5f, width, height};
    UiDrawTexture(tex, dst, WHITE);
}

static void BattleUiDrawVsHeader(BattleUi *ui, Battle *battle, float cx, bool input_ok) {
    Font font = GuiFont(FNT_COOL);
    Color off_white = {230, 230, 230, 255};
    BattleUiDrawVsPlate(BattleUiMatchmakingRect(cx, VS_PLAYER_PLATE));
    BattleUiDrawVsPlate(BattleUiMatchmakingRect(cx, VS_OPPONENT_PLATE));
    float name_size = VS_NAME_FONT * MM_SY;
    const char *player_name = ui->player_name[0] ? ui->player_name : LocGet("BATTLE_SUMMARY_PLAYER");
    NameBadgesDrawCentred(
        ui->player_badges, font, player_name, BattleUiMatchmakingRect(cx, VS_PLAYER_NAME), name_size, off_white
    );
    NameBadgesDrawCentred(
        ui->opponent_badges, font, ui->title, BattleUiMatchmakingRect(cx, VS_OPPONENT_NAME), name_size, off_white
    );

    Rectangle vs = BattleUiMatchmakingRect(cx, VS_LABEL_BOX);
    float vs_size = vs.height * VS_LABEL_FONT_FRACTION;
    Rectangle shadow = vs;
    shadow.x += VS_LABEL_SHADOW.x * vs.width;
    shadow.y += VS_LABEL_SHADOW.y * vs.height;
    UiDrawTextCentered(font, LocGet(VS_LABEL_KEY), shadow, vs_size, VS_LABEL_SHADOW_COLOR);
    UiDrawTextCentered(font, LocGet(VS_LABEL_KEY), vs, vs_size, off_white);

    if (ButtonDrawEx(&ui->info, BattleUiMatchmakingRect(cx, VS_INFO_BUTTON), input_ok))
        BattleUiSetTactical(ui, battle, !ui->tactical);
}

static void BattleUiDrawTacticalNote(float cx, float y) {
    const char *note = LocGet("MATCHMAKING_UNIT_DETAILS_NOTE");
    float nfs = 18.0f;
    Vector2 nsz = MeasureTextEx(GuiFont(FNT_MENU), note, nfs, 1.0f);
    DrawTextEx(GuiFont(FNT_MENU), note, (Vector2){cx - nsz.x * 0.5f, y}, nfs, 1.0f, (Color){230, 230, 230, 255});
}

BattleUiAction BattleUiDraw(BattleUi *ui, const Player *player, Battle *battle, BattlePlay *bp) {
    Font font = GuiFont(FNT_COOL);
    Color off_white = {230, 230, 230, 255};
    float right = UiWidth();
    float cx = right * 0.5f;
    bool input_ok = !ui->detail_open && !UiInputBlocked();
    BattleUiAction result = BATTLE_UI_NONE;

    if (BattlePlayActive(bp)) {
        ui->detail_open = false;
        if (ui->tactical) BattleUiSetTacticalEx(ui, battle, false, false);
        BattleUiDrawCombat(ui, battle, bp);
        BattleUiDrawCombatRunes(bp, &battle->enemy_roster);
        return BATTLE_UI_NONE;
    }

    if (ui->tactical) {
        DrawRectangle(0, 72, (int)right + 1, (int)(UiHeight() - 72.0f) + 1, (Color){0, 0, 0, 127});
        const BattlePlate *hovered = NULL;
        for (int side = 0; side < 2; side++) {
            for (int s = 0; s < SQUAD_SLOT_COUNT; s++) {
                const BattlePlate *p = &ui->plates[side][s];
                if (p->ch && BattleUiDrawPlate(p, &battle->cam, input_ok)) hovered = p;
            }
        }
        if (!UiInputBlocked() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ui->plate_armed = hovered;
        const BattlePlate *tapped = NULL;
        if (!UiInputBlocked() && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            if (hovered == ui->plate_armed) tapped = hovered;
            ui->plate_armed = NULL;
        }
        if (tapped) {
            BattleUiOpenPlateDetails(ui, tapped);
            GuiClickSoundPlayDuplicate();
        }
    }

    if (ui->pvp) {
        BattleUiDrawVsHeader(ui, battle, cx, input_ok);
        if (ui->tactical) BattleUiDrawTacticalNote(cx, MM_Y(VS_INFO_BUTTON.y + VS_INFO_BUTTON.height + 4.0f));
    } else {
        Texture2D panel = GuiTex(GUI_MM_PANEL);
        Rectangle dst = {cx - MM_X(266.5f), MM_Y(17), MM_X(534), 113 * MM_SY};
        UiDrawTexture(panel, dst, WHITE);

        float fs = 22.0f;
        UiDrawTextCentered(font, ui->title, (Rectangle){cx, MM_Y(24), 0.0f, 45.0f}, fs, off_white);

        Texture2D trough = GuiTex(GUI_MM_TROUGH);
        Rectangle trough_dst = {cx - MM_X(189.5f), MM_Y(59), MM_X(374), 32 * MM_SY};
        NPatchInfo n9 = {{0, 0, (float)trough.width, (float)trough.height}, 9, 1, 9, 1, NPATCH_NINE_PATCH};
        DrawTextureNPatch(trough, n9, trough_dst, (Vector2){0, 0}, 0.0f, WHITE);
        fs = 17.0f;
        Vector2 tsz = MeasureTextEx(font, ui->mastery, fs, 1.0f);
        DrawTextEx(
            font,
            ui->mastery,
            (Vector2){trough_dst.x + BATTLE_BOSS_PANEL_TEXT_INSET, trough_dst.y + (trough_dst.height - tsz.y) * 0.5f},
            fs,
            1.0f,
            off_white
        );

        if (ui->boss) {
            char health[128];
            GuildBossLevelText(health, sizeof(health), &ui->boss_fight.level);
            UiDrawTextLeftMiddle(
                font,
                health,
                (Rectangle){
                    trough_dst.x + BATTLE_BOSS_PANEL_TEXT_INSET,
                    MM_Y(100),
                    trough_dst.width - BATTLE_BOSS_PANEL_TEXT_INSET * 2.0f,
                    22.0f
                },
                20.0f,
                (Color){244, 204, 99, 255}
            );
        } else {
            fs = 20.0f;
            char label[64];
            HeroesFormat2(label, sizeof(label), LocGet("DIFFICULTY_STRING"), "", "");
            Vector2 pos = {cx - MM_X(206.5f), MM_Y(100)};
            DrawTextEx(font, label, pos, fs, 1.0f, (Color){130, 125, 115, 255});
            pos.x += MeasureTextEx(font, label, fs, 1.0f).x + 6.0f;
            DrawTextEx(font, ui->diff_value, pos, fs, 1.0f, ui->diff_color);
        }

        if (ButtonDrawEx(&ui->info, (Rectangle){cx - MM_X(104), MM_Y(132), MM_X(208), 52 * MM_SY}, input_ok))
            BattleUiSetTactical(ui, battle, !ui->tactical);

        if (ui->tactical) BattleUiDrawTacticalNote(cx, MM_Y(190));
    }

    if (BattleUiDrawRuneSlots(player, input_ok)) result = BATTLE_UI_RUNES;
    BattleUiDrawOpponentRuneSlots(&battle->enemy_roster);
    BattleUiDrawOpponentPerks(ui, battle);

    if (!ui->tactical) {
        float row_h = 44 * MM_SY, stride = 40 * MM_SY;
        float tag_right = right - MM_X(9);
        float y = MM_BOTTOM_Y(478) - row_h;
        if (ui->gems > 0) {
            BattleUiRewardRow(tag_right, y, GuiTex(GUI_MAP_GEMS), false, ui->gems);
            y -= stride;
        }
        if (ui->xp > 0) {
            BattleUiRewardRow(tag_right, y, GuiTex(GUI_MM_XP), false, ui->xp);
            y -= stride;
        }
        if (ui->gold > 0) {
            BattleUiRewardRow(tag_right, y, GuiTex(GUI_HUD_GOLD), true, ui->gold);
            y -= stride;
        }
        if (ui->pvp) BattleUiRewardRow(tag_right, y, GuiTex(ui->pvp_stake_icon), false, ui->pvp_gain);
        const ChallengeDropTable *drops = !ui->pvp && ui->node ? ui->node->drops : NULL;
        ui->reward_preview_time += GetFrameTime();
        if (drops && drops->preview_count > 0) BattleUiChanceRow(tag_right, y, drops, ui->reward_preview_time);
    }

    {
        Texture2D frame = GuiTex(GUI_MM_SQUAD_FRAME);
        Rectangle frame_dst = {MM_X(23), MM_BOTTOM_Y(502), MM_X(248), 62 * MM_SY};
        UiDrawTexture(frame, frame_dst, WHITE);

        Font tab_font = GuiFont(FNT_MENU);
        float size = 60 * MM_SY, stride = MM_X(60);
        bool tab_released = input_ok && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
        for (int q = 0; q < PLAYER_MAX_SQUADS; q++) {
            Rectangle r = {MM_X(26) + q * stride, MM_BOTTOM_Y(504), stride, size};
            bool active = player->current_squad == q;
            if (tab_released && !active && CheckCollisionPointRec(UiMouse(), r)) {
                if (PlayerSquadCount(player, q) > 0) {
                    GuiClickSoundPlay();
                    ui->requested_squad = q;
                    result = BATTLE_UI_SQUAD;
                } else {
                    GuiSoundPlay(SND_STORE_ERROR);
                }
            }
            SquadBadgeDrawTab(q, active, r);

            char num[4];
            snprintf(num, sizeof(num), "%d", q + 1);
            float fs = size * 0.5f;
            UiDrawTextCentered(tab_font, num, (Rectangle){r.x, r.y, r.width, size}, fs, WHITE);
        }

        Rectangle retreat_dst = {right - MM_X(480), MM_BOTTOM_Y(497), MM_X(240), 60 * MM_SY};
        if (ui->pvp && ui->pvp_can_next) {
            retreat_dst.x = right - MM_X(600);
            retreat_dst.width = MM_X(180);
            Rectangle next_dst = {right - MM_X(420), MM_BOTTOM_Y(497), MM_X(180), 60 * MM_SY};
            if (ButtonDrawEx(&ui->next, next_dst, input_ok && ui->pvp_nexts > 0)) result = BATTLE_UI_NEXT;
        }
        TutorialAnchorSet(TUTORIAL_ANCHOR_BATTLE_RETREAT, retreat_dst);
        if (!TutorialHides(TUTORIAL_ANCHOR_BATTLE_RETREAT) && ButtonDrawEx(&ui->retreat, retreat_dst, input_ok))
            result = BATTLE_UI_RETREAT;

        Rectangle fight_dst = {right - MM_X(240), MM_BOTTOM_Y(497), MM_X(240), 60 * MM_SY};
        TutorialAnchorSet(TUTORIAL_ANCHOR_BATTLE_FIGHT, fight_dst);
        bool fight_shown = !TutorialHides(TUTORIAL_ANCHOR_BATTLE_FIGHT);
        if (ui->energy_cost <= 0) {
            if (fight_shown && ButtonDrawEx(&ui->fight_zero, fight_dst, input_ok)) result = BATTLE_UI_FIGHT;
        } else if (fight_shown) {
            if (ButtonDrawEx(&ui->fight, fight_dst, input_ok)) result = BATTLE_UI_FIGHT;

            char cost[8];
            snprintf(cost, sizeof(cost), "-%d", ui->energy_cost);
            float fs = 26.0f;
            Vector2 tsz = MeasureTextEx(font, cost, fs, 1.0f);
            Rectangle cell = {fight_dst.x + MM_X(147), fight_dst.y, MM_X(36), fight_dst.height};
            DrawTextEx(
                font,
                cost,
                (Vector2){cell.x + (cell.width - tsz.x) * 0.5f, cell.y + (cell.height - tsz.y) * 0.5f},
                fs,
                1.0f,
                WHITE
            );

            Texture2D potion = GuiTex(ui->pvp ? GUI_HUD_STAMINA : GUI_MM_POTION);
            float ps = 39 * MM_SY;
            UiDrawTexture(potion, (Rectangle){fight_dst.x + MM_X(185), MM_BOTTOM_Y(508), ps, ps}, WHITE);
        }
    }

    if (ui->detail_open) BattleUiDrawDetail(ui, right);
    return result;
}
