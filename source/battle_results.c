#define BATTLE_RESULTS_MAX_PRIZES 5
#define BATTLE_RESULTS_REWARDS_PER_ROW 3
#define BATTLE_RESULTS_SINGLE_ROW_REWARD_HEIGHT 0.7f
#define BATTLE_RESULTS_STACKED_ROW_REWARD_HEIGHT 0.6f
#define BATTLE_RESULTS_STACKED_ROWS_SLACK 1.1f
#define BATTLE_RESULTS_REWARD_ASPECT 1.7f
#define BATTLE_RESULTS_REWARD_DESIGN_HEIGHT 129.0f
#define BATTLE_RESULTS_STARBURST_SCALE 3.0f
#define BATTLE_RESULTS_STARBURST_FADE_TIME 1.0f
#define BATTLE_RESULTS_STARBURST_SPEED 90.0f
#define BATTLE_RESULTS_SHINE_PERIOD 4.0f
#define BATTLE_RESULTS_SHINE_DIM_TIME 2.0f
#define BATTLE_RESULTS_SHINE_BRIGHTEN_TIME 1.0f
#define BATTLE_RESULTS_SHINE_DIMMED 0.75f
#define BATTLE_RESULTS_MAX_REWARDS (5 + BATTLE_RESULTS_MAX_PRIZES)
#define BATTLE_RESULTS_CLICK_GUARD_SECONDS 0.22f
#define BATTLE_RESULTS_ESCAPED_NEWLINE "\\n"
#define BATTLE_RESULTS_VICTORIES_TOKEN "[numberOfVictories]"
#define BATTLE_RESULTS_RETRY_DUEL_LIMIT 3
#define BATTLE_RESULTS_TITLE_SIZE 24.0f
#define BATTLE_RESULTS_TITLE_MARGIN 9.0f
#define BATTLE_RESULTS_TITLE_CAP 256
#define BATTLE_RESULTS_ELLIPSIS "..."
#define UTF8_LEAD_MASK 0xC0
#define UTF8_CONTINUATION 0x80
#define BATTLE_RESULTS_DEFEAT_COLOR CLITERAL(Color){232, 43, 43, 255}
#define HERO_LEVEL_DESIGN_WIDTH 1280.0f
#define HERO_LEVEL_DESIGN_HEIGHT 720.0f
#define HERO_LEVEL_XP_EASE_SECONDS 2.0f
#define HERO_LEVEL_FADE_SECONDS 0.2f
#define RENOWN_RANK_UP_TEXT_X 293.0f
#define RENOWN_RANK_UP_TEXT_END 560.0f
#define RENOWN_RANK_UP_ICON 22.0f
#define RENOWN_RANK_UP_ICON_STEP 28.0f
#define RENOWN_RANK_UP_BODY_SIZE 12.5f
#define LEVEL_CAP_TITLE_SIZE 16.0f
#define LEVEL_REWARD_PRIZE_X 271.0f
#define LEVEL_REWARD_GOLD_X 398.0f
#define LEVEL_REWARD_AMOUNT_COLOR CLITERAL(Color){242, 242, 242, 255}
#define TEXT_ALIGN_START 0.0f
#define TEXT_ALIGN_CENTER 0.5f
#define TEXT_ALIGN_END 1.0f
#define BATTLE_RESULTS_SLIDE_SECONDS 0.75f
#define BATTLE_RESULTS_REWARD_WAIT_SECONDS 1.0f
#define BATTLE_RESULTS_DROP_WAIT_SECONDS 0.8f
#define BATTLE_RESULTS_COUNT_SECONDS 1.0f
#define BATTLE_RESULTS_COUNT_HOLD_SECONDS 1.0f
#define BATTLE_RESULTS_BONUS_COUNT_SECONDS 0.5f
#define BATTLE_RESULTS_BONUS_COLOR CLITERAL(Color){77, 136, 52, 255}
#define BATTLE_RESULTS_RUNE_ICON_SCALE 0.781f
#define BATTLE_RESULTS_HERO_DROP_SCALE 0.85f

typedef struct {
    bool victory;
    bool first_win;
    bool mastered;
    bool grind;
    int completions_pre;
    int completions_post;
    int wins_to_master;
    int player_level_pre;
    int player_level_post;
    int renown_rank_pre;
    int renown_rank_post;
    int renown_gems;
    int energy_max_delta;
    PvpPayout level_payout;
    bool level_cap_title;
    int xp;
    int bonus_xp;
    int gold;
    int bonus_gold;
    int completion_gold;
    int completion_mastery_gems;
    int gems;
    bool escrowed;
    bool next_quest;
    bool pvp;
    bool retry_duel;
    char opponent[PVP_OPPONENT_NAME_CAP];
    int trophy_delta;
    int banner_delta;
    PvpPayout event_payout;
    ChallengeDropAward challenge_drop;
    BattleSquadLeveling squad;
    bool boss;
    int boss_levels_beaten;
    long long boss_damage;
    GuildBossLevel boss_level;
    long long boss_week_damage;
} BattleResultsPresentation;

typedef enum {
    BATTLE_RESULTS_OFF,
    BATTLE_RESULTS_PLAYER_LEVEL,
    BATTLE_RESULTS_RENOWN_RANK,
    BATTLE_RESULTS_HERO_LEVEL,
    BATTLE_RESULTS_NODE_COMPLETION,
    BATTLE_RESULTS_REWARDS,
    BATTLE_RESULTS_DONE,
} BattleResultsStage;

typedef enum {
    BATTLE_RESULTS_ACTION_NONE,
    BATTLE_RESULTS_ACTION_CONTINUE,
    BATTLE_RESULTS_ACTION_RETRY_DUEL,
    BATTLE_RESULTS_ACTION_HEROES,
    BATTLE_RESULTS_ACTION_MAP,
    BATTLE_RESULTS_ACTION_STORE,
} BattleResultsAction;

typedef struct {
    float from, to, duration, time;
    bool running;
} HeroLevelEasing;

typedef struct {
    int hero;
    int next_hero;
    float min, max, value;
    HeroLevelEasing easing;
    bool crossed_level;
} HeroLevelScreen;

typedef struct {
    BattleResultsPresentation presentation;
    BattleResultsStage stage;
    float stage_time;
    int reward_sounds_played;
    int reward_effects_started;
    BattleResultsAction armed_action;
    HeroLevelScreen hero_level;
} BattleResultsFlow;

typedef enum {
    BATTLE_RESULTS_REWARD_NORMAL,
    BATTLE_RESULTS_REWARD_COOL,
    BATTLE_RESULTS_REWARD_AWESOME,
} BattleResultsCoolness;

typedef struct {
    BattleResultsCoolness coolness;
    GuiId icon;
    int amount;
    int bonus;
    bool counts_up;
    const PvpPrize *prize;
    const ChallengeDrop *drop;
} BattleResultsReward;

typedef struct {
    int amount;
    bool bonus;
} BattleResultsCount;

static float BattleResultsClamp01(float x) {
    if (x < 0.0f) return 0.0f;
    if (x > 1.0f) return 1.0f;
    return x;
}

static float BattleResultsEaseInCubic(float x) {
    x = BattleResultsClamp01(x);
    return x * x * x;
}

static float BattleResultsEaseInExpo(float x) {
    return powf(2.0f, 10.0f * (BattleResultsClamp01(x) - 1.0f));
}

static float BattleResultsEaseOutExpo(float x) {
    return 1.0f - powf(2.0f, -10.0f * BattleResultsClamp01(x));
}

static Color BattleResultsAlpha(Color color, float alpha) {
    color.a = (unsigned char)((float)color.a * BattleResultsClamp01(alpha));
    return color;
}

static void BattleResultsDrawTextureRotated(Texture2D texture, Rectangle dst, float rotation, Color tint) {
    DrawTexturePro(
        texture,
        (Rectangle){0.0f, 0.0f, (float)texture.width, (float)texture.height},
        (Rectangle){dst.x + dst.width * 0.5f, dst.y + dst.height * 0.5f, dst.width, dst.height},
        (Vector2){dst.width * 0.5f, dst.height * 0.5f},
        rotation,
        tint
    );
}

static void
BattleResultsDrawTextInRect(Font font, const char *text, Rectangle rect, float size, Color tint, bool shadow) {
    if (shadow) {
        Vector2 measured = MeasureTextEx(font, text, size, 1.0f);
        Vector2 at = {
            rect.x + (rect.width - measured.x) * 0.5f + 1.0f,
            rect.y + (rect.height - measured.y) * 0.5f + 2.0f,
        };
        DrawTextEx(font, text, at, size, 1.0f, BattleResultsAlpha(BLACK, (float)tint.a / 255.0f * 0.8f));
    }
    UiDrawTextCentered(font, text, rect, size, tint);
}

static void BattleResultsDrawScrim(float opacity) {
    DrawRectangleRec(UiRoot(), BattleResultsAlpha((Color){4, 5, 7, 224}, opacity));
}

static bool BattleResultsHasCompletion(const BattleResultsPresentation *p) {
    return !p->grind && (p->first_win || p->mastered);
}

static bool HeroLeveled(const BattleHeroLeveling *hero) {
    return hero->post.level != hero->pre.level;
}

static int HeroLevelNextFrom(const BattleResultsPresentation *p, int from) {
    for (int i = from; i < p->squad.count; i++)
        if (HeroLeveled(&p->squad.heroes[i])) return i;
    return -1;
}

static bool BattleResultsHasHeroLevel(const BattleResultsPresentation *p) {
    return HeroLevelNextFrom(p, 0) >= 0;
}

static float HeroLevelQuarticEase(float t) {
    if (t < 0.5f) return 8.0f * t * t * t * t;
    t -= 1.0f;
    return 1.0f - 8.0f * t * t * t * t;
}

static HeroLevelEasing HeroLevelEasingStart(float from, float to) {
    return (HeroLevelEasing){.from = from, .to = to, .duration = HERO_LEVEL_XP_EASE_SECONDS, .running = true};
}

static float HeroLevelEasingStep(HeroLevelEasing *easing, float dt) {
    easing->time += dt;
    float t = easing->duration > 0.0f ? fminf(easing->time / easing->duration, 1.0f) : 1.0f;
    if (t >= 1.0f) easing->running = false;
    return easing->from + (easing->to - easing->from) * HeroLevelQuarticEase(t);
}

static SoundId HeroLevelSound(int level) {
    static const struct {
        int above;
        SoundId sound;
    } bands[] = {{30, SND_CONSUME_LEVEL_4}, {20, SND_CONSUME_LEVEL_3}, {10, SND_CONSUME_LEVEL_2}};
    for (size_t i = 0; i < sizeof(bands) / sizeof(bands[0]); i++)
        if (level > bands[i].above) return bands[i].sound;
    return SND_CONSUME_LEVEL_1;
}

static void HeroLevelScreenShow(HeroLevelScreen *screen, const BattleHeroLeveling *hero, int index) {
    screen->hero = index;
    screen->crossed_level = false;
    screen->min = (float)hero->pre.band_low;
    screen->max = (float)hero->pre.band_high;
    screen->value = (float)hero->pre.xp;
    float target = hero->pre.level < hero->post.level ? screen->max : (float)hero->post.xp;
    screen->easing = HeroLevelEasingStart(screen->value, target);
    GuiSoundPlayOverMusic(HeroLevelSound(hero->post.level));
}

static void HeroLevelScreenUpdate(HeroLevelScreen *screen, const BattleHeroLeveling *hero, float dt) {
    if (!screen->easing.running) return;
    screen->value = HeroLevelEasingStep(&screen->easing, dt);
    if (screen->easing.running) return;
    if (hero->pre.level >= hero->post.level || screen->crossed_level) return;
    screen->crossed_level = true;
    if (hero->post.maxed) {
        screen->min = 0.0f;
        screen->max = screen->value = 1.0f;
        return;
    }
    screen->min = screen->value = (float)hero->post.band_low;
    screen->max = (float)hero->post.band_high;
    screen->easing = HeroLevelEasingStart(screen->value, (float)hero->post.xp);
}

static float HeroLevelBarRatio(float min, float max, float value) {
    return max > min ? BattleResultsClamp01((value - min) / (max - min)) : 1.0f;
}

static int BattleResultsAddPrizes(
    const PvpPayout *payout, bool vouchers, BattleResultsReward rewards[BATTLE_RESULTS_MAX_REWARDS], int count
) {
    for (int i = 0; i < payout->prize_count && i < BATTLE_RESULTS_MAX_PRIZES; i++) {
        const PvpPrize *prize = payout->prizes[i];
        if ((prize->kind == PVP_PRIZE_VOUCHER) != vouchers) continue;
        rewards[count++] = (BattleResultsReward){
            .coolness = vouchers ? BATTLE_RESULTS_REWARD_NORMAL : BATTLE_RESULTS_REWARD_AWESOME,
            .amount = prize->count,
            .prize = prize,
        };
    }
    return count;
}

static int
BattleResultsBuildRewards(const BattleResultsPresentation *p, BattleResultsReward rewards[BATTLE_RESULTS_MAX_REWARDS]) {
    int count = 0;
    if (p->challenge_drop.drop)
        rewards[count++] =
            (BattleResultsReward){.coolness = BATTLE_RESULTS_REWARD_AWESOME, .drop = p->challenge_drop.drop};
    count = BattleResultsAddPrizes(&p->event_payout, false, rewards, count);
    if (p->gems > 0)
        rewards[count++] = (BattleResultsReward){
            .coolness = BATTLE_RESULTS_REWARD_COOL, .icon = GUI_STORE_CURRENCY_GEMS, .amount = p->gems
        };
    if (p->banner_delta != 0)
        rewards[count++] = (BattleResultsReward){.icon = GUI_PVP_BANNER, .amount = p->banner_delta, .counts_up = true};
    if (p->trophy_delta != 0)
        rewards[count++] = (BattleResultsReward){.icon = GUI_TAB_TROPHY, .amount = p->trophy_delta, .counts_up = true};
    count = BattleResultsAddPrizes(&p->event_payout, true, rewards, count);
    if (p->xp > 0)
        rewards[count++] =
            (BattleResultsReward){.icon = GUI_MM_XP, .amount = p->xp, .bonus = p->bonus_xp, .counts_up = true};
    if (p->gold > 0)
        rewards[count++] =
            (BattleResultsReward){.icon = GUI_HUD_GOLD, .amount = p->gold, .bonus = p->bonus_gold, .counts_up = true};
    return count;
}

static float BattleResultsRewardWait(const BattleResultsReward *reward) {
    return reward->coolness == BATTLE_RESULTS_REWARD_AWESOME ? BATTLE_RESULTS_DROP_WAIT_SECONDS
                                                             : BATTLE_RESULTS_REWARD_WAIT_SECONDS;
}

static float BattleResultsRewardStart(const BattleResultsReward *rewards, int index) {
    float start = 0.0f;
    for (int i = 0; i < index; i++) start += BattleResultsRewardWait(&rewards[i]);
    return start;
}

static int BattleResultsCountedPart(int amount, float time, float seconds) {
    return (int)lround((double)amount * BattleResultsClamp01(time / seconds));
}

static BattleResultsCount BattleResultsCountAt(const BattleResultsReward *reward, float time) {
    int base = reward->amount - reward->bonus;
    float bonus_starts = base != 0 ? BATTLE_RESULTS_COUNT_SECONDS + BATTLE_RESULTS_COUNT_HOLD_SECONDS : 0.0f;
    if (reward->bonus <= 0 || time < bonus_starts)
        return (BattleResultsCount){.amount = BattleResultsCountedPart(base, time, BATTLE_RESULTS_COUNT_SECONDS)};
    int counted = BattleResultsCountedPart(reward->bonus, time - bonus_starts, BATTLE_RESULTS_BONUS_COUNT_SECONDS);
    return (BattleResultsCount){.amount = base + counted, .bonus = true};
}

static void BattleResultsFormatAmount(char *out, size_t size, int amount) {
    char grouped[32];
    GuildBossGrouped(grouped, sizeof(grouped), amount);
    snprintf(out, size, "%s%s", amount > 0 ? "+" : "", grouped);
}

static float BattleResultsPopupScale(void) {
    return fminf(UI_DESIGN_H / 639.0f, UiFullScaleWidth() / 1061.0f);
}

static Rectangle BattleResultsPopupRect(float x, float y, float width, float height) {
    float scale = BattleResultsPopupScale();
    float root_width = 1061.0f * scale;
    float root_height = 639.0f * scale;
    float origin_x = (UiWidth() - root_width) * 0.5f;
    float origin_y = (UiHeight() - root_height) * 0.5f;
    return (Rectangle){origin_x + x * scale, origin_y + y * scale, width * scale, height * scale};
}

static Rectangle BattleResultsRewardsContinueRect(void) {
    return BattleResultsPopupRect(659.0f, 535.0f, 240.0f, 60.0f);
}

static Rectangle BattleResultsRewardsStoreRect(void) {
    return BattleResultsPopupRect(164.0f, 535.0f, 120.0f, 60.0f);
}

static Rectangle BattleResultsRewardsHeroesRect(void) {
    return BattleResultsPopupRect(284.0f, 535.0f, 120.0f, 60.0f);
}

static Rectangle BattleResultsRewardsMapRect(void) {
    return BattleResultsPopupRect(404.0f, 535.0f, 120.0f, 60.0f);
}

static Rectangle BattleResultsRetryDuelRect(void) {
    return BattleResultsPopupRect(539.0f, 535.0f, 180.0f, 60.0f);
}

static Rectangle BattleResultsNewDuelRect(void) {
    return BattleResultsPopupRect(719.0f, 535.0f, 180.0f, 60.0f);
}

static Rectangle BattleResultsDuelDiamondRect(void) {
    return BattleResultsPopupRect(704.0f, 550.0f, 30.0f, 30.0f);
}

static BattleResultsAction BattleResultsActionAt(const BattleResultsPresentation *p, Vector2 point) {
    Rectangle next = p->pvp ? BattleResultsNewDuelRect() : BattleResultsRewardsContinueRect();
    if (CheckCollisionPointRec(point, next)) return BATTLE_RESULTS_ACTION_CONTINUE;
    if (p->retry_duel && CheckCollisionPointRec(point, BattleResultsRetryDuelRect()))
        return BATTLE_RESULTS_ACTION_RETRY_DUEL;
    if (CheckCollisionPointRec(point, BattleResultsRewardsHeroesRect())) return BATTLE_RESULTS_ACTION_HEROES;
    if (CheckCollisionPointRec(point, BattleResultsRewardsMapRect())) return BATTLE_RESULTS_ACTION_MAP;
    if (CheckCollisionPointRec(point, BattleResultsRewardsStoreRect())) return BATTLE_RESULTS_ACTION_STORE;
    return BATTLE_RESULTS_ACTION_NONE;
}

static void BattleResultsEnterStage(BattleResultsFlow *flow, BattleResultsStage stage) {
    flow->stage = stage;
    flow->stage_time = 0.0f;
    flow->reward_sounds_played = 0;
    flow->reward_effects_started = 0;
    flow->armed_action = BATTLE_RESULTS_ACTION_NONE;

    if (stage == BATTLE_RESULTS_PLAYER_LEVEL || stage == BATTLE_RESULTS_RENOWN_RANK ||
        stage == BATTLE_RESULTS_NODE_COMPLETION)
        GuiSoundPlay(SND_LEVEL_UP);
    if (stage == BATTLE_RESULTS_HERO_LEVEL) {
        int first = HeroLevelNextFrom(&flow->presentation, 0);
        HeroLevelScreenShow(&flow->hero_level, &flow->presentation.squad.heroes[first], first);
        flow->hero_level.next_hero = HeroLevelNextFrom(&flow->presentation, first + 1);
    }
}

static BattleResultsStage BattleResultsStageAfterHeroLevels(const BattleResultsPresentation *p) {
    return BattleResultsHasCompletion(p) ? BATTLE_RESULTS_NODE_COMPLETION : BATTLE_RESULTS_REWARDS;
}

static BattleResultsStage BattleResultsStageAfterRenownRank(const BattleResultsPresentation *p) {
    return BattleResultsHasHeroLevel(p) ? BATTLE_RESULTS_HERO_LEVEL : BattleResultsStageAfterHeroLevels(p);
}

static BattleResultsStage BattleResultsStageAfterPlayerLevel(const BattleResultsPresentation *p) {
    bool ranked_up = p->renown_rank_post > p->renown_rank_pre;
    return ranked_up ? BATTLE_RESULTS_RENOWN_RANK : BattleResultsStageAfterRenownRank(p);
}

void BattleResultsFlowInitialize(BattleResultsFlow *flow) {
    *flow = (BattleResultsFlow){0};
}

static int BattleResultsPartOf(int part, int whole) {
    if (part < 0) return 0;
    return part < whole ? part : whole;
}

void BattleResultsFlowStart(BattleResultsFlow *flow, BattleResultsPresentation presentation) {
    if (presentation.xp < 0) presentation.xp = 0;
    if (presentation.gold < 0) presentation.gold = 0;
    if (presentation.completion_gold < 0) presentation.completion_gold = 0;
    if (presentation.completion_mastery_gems < 0) presentation.completion_mastery_gems = 0;
    if (presentation.gems < 0) presentation.gems = 0;
    presentation.bonus_xp = BattleResultsPartOf(presentation.bonus_xp, presentation.xp);
    presentation.bonus_gold = BattleResultsPartOf(presentation.bonus_gold, presentation.gold);
    flow->presentation = presentation;

    if (presentation.player_level_post > presentation.player_level_pre)
        BattleResultsEnterStage(flow, BATTLE_RESULTS_PLAYER_LEVEL);
    else
        BattleResultsEnterStage(flow, BattleResultsStageAfterPlayerLevel(&presentation));
}

const BattleHeroLeveling *BattleResultsFlowLevelUpHero(const BattleResultsFlow *flow) {
    if (flow->stage != BATTLE_RESULTS_HERO_LEVEL) return NULL;
    return &flow->presentation.squad.heroes[flow->hero_level.hero];
}

void BattleResultsFlowReset(BattleResultsFlow *flow) {
    *flow = (BattleResultsFlow){0};
}

bool BattleResultsFlowActive(const BattleResultsFlow *flow) {
    return flow->stage > BATTLE_RESULTS_OFF && flow->stage < BATTLE_RESULTS_DONE;
}

bool BattleResultsFlowTopUiVisible(const BattleResultsFlow *flow) {
    return BattleResultsFlowActive(flow) && flow->stage == BATTLE_RESULTS_REWARDS;
}

static bool BattleResultsRewardsLanded(const BattleResultsFlow *flow) {
    BattleResultsReward rewards[BATTLE_RESULTS_MAX_REWARDS];
    int count = BattleResultsBuildRewards(&flow->presentation, rewards);
    return flow->stage_time >= BattleResultsRewardStart(rewards, count);
}

bool BattleResultsFlowHoldsCurrency(const BattleResultsFlow *flow) {
    return flow->stage == BATTLE_RESULTS_REWARDS && !flow->presentation.escrowed && !BattleResultsRewardsLanded(flow);
}

Player BattleResultsFlowHudPlayer(const BattleResultsFlow *flow, const Player *player) {
    Player copy = *player;
    if (!BattleResultsFlowHoldsCurrency(flow)) return copy;
    copy.gold = copy.gold > flow->presentation.gold ? copy.gold - flow->presentation.gold : 0;
    copy.gems = copy.gems > flow->presentation.gems ? copy.gems - flow->presentation.gems : 0;
    return copy;
}

static void BattleResultsAdvance(BattleResultsFlow *flow) {
    if (flow->stage == BATTLE_RESULTS_PLAYER_LEVEL) {
        BattleResultsEnterStage(flow, BattleResultsStageAfterPlayerLevel(&flow->presentation));
    } else if (flow->stage == BATTLE_RESULTS_RENOWN_RANK) {
        BattleResultsEnterStage(flow, BattleResultsStageAfterRenownRank(&flow->presentation));
    } else if (flow->stage == BATTLE_RESULTS_HERO_LEVEL) {
        HeroLevelScreen *screen = &flow->hero_level;
        if (screen->next_hero < 0) {
            BattleResultsEnterStage(flow, BattleResultsStageAfterHeroLevels(&flow->presentation));
            return;
        }
        int shown = screen->next_hero;
        HeroLevelScreenShow(screen, &flow->presentation.squad.heroes[shown], shown);
        screen->next_hero = HeroLevelNextFrom(&flow->presentation, shown + 1);
        flow->armed_action = BATTLE_RESULTS_ACTION_NONE;
    } else if (flow->stage == BATTLE_RESULTS_NODE_COMPLETION) {
        BattleResultsEnterStage(flow, BATTLE_RESULTS_REWARDS);
    } else if (flow->stage == BATTLE_RESULTS_REWARDS) {
        BattleResultsEnterStage(flow, BATTLE_RESULTS_DONE);
    }
}

static SoundId BattleResultsTallySound(bool victory, int index, int count) {
    if (index == 0) return victory ? SND_TALLY_START : SND_TALLY_LOSS_START;
    if (index == count - 1) return victory ? SND_TALLY_END : SND_TALLY_LOSS_END;
    return SND_TALLY_HIT;
}

static void BattleResultsPlayRewardSounds(BattleResultsFlow *flow) {
    BattleResultsReward rewards[BATTLE_RESULTS_MAX_REWARDS];
    int count = BattleResultsBuildRewards(&flow->presentation, rewards);
    while (flow->reward_sounds_played < count &&
           flow->stage_time >= BattleResultsRewardStart(rewards, flow->reward_sounds_played))
        GuiSoundPlay(BattleResultsTallySound(flow->presentation.victory, flow->reward_sounds_played++, count));
    while (flow->reward_effects_started < count &&
           flow->stage_time >= BattleResultsRewardStart(rewards, flow->reward_effects_started + 1))
        if (rewards[flow->reward_effects_started++].coolness >= BATTLE_RESULTS_REWARD_COOL)
            GuiSoundPlay(SND_TALLY_BONUS);
}

BattleResultsAction BattleResultsFlowUpdate(BattleResultsFlow *flow, float dt, bool interactive) {
    if (!BattleResultsFlowActive(flow)) return BATTLE_RESULTS_ACTION_NONE;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    flow->stage_time += dt;
    if (flow->stage == BATTLE_RESULTS_HERO_LEVEL)
        HeroLevelScreenUpdate(&flow->hero_level, &flow->presentation.squad.heroes[flow->hero_level.hero], dt);

    if (flow->stage == BATTLE_RESULTS_REWARDS) BattleResultsPlayRewardSounds(flow);

    bool keyboard = interactive && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE));
    BattleResultsAction under_mouse = BATTLE_RESULTS_ACTION_CONTINUE;
    if (flow->stage == BATTLE_RESULTS_REWARDS) under_mouse = BattleResultsActionAt(&flow->presentation, UiMouse());

    if (!interactive) flow->armed_action = BATTLE_RESULTS_ACTION_NONE;
    if (interactive && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) flow->armed_action = under_mouse;

    BattleResultsAction action = keyboard ? BATTLE_RESULTS_ACTION_CONTINUE : BATTLE_RESULTS_ACTION_NONE;
    if (interactive && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        if (flow->armed_action != BATTLE_RESULTS_ACTION_NONE && flow->armed_action == under_mouse)
            action = flow->armed_action;
        flow->armed_action = BATTLE_RESULTS_ACTION_NONE;
    }
    if (action == BATTLE_RESULTS_ACTION_NONE || flow->stage_time < BATTLE_RESULTS_CLICK_GUARD_SECONDS)
        return BATTLE_RESULTS_ACTION_NONE;

    if (flow->stage == BATTLE_RESULTS_REWARDS) {
        if (action == BATTLE_RESULTS_ACTION_HEROES || action == BATTLE_RESULTS_ACTION_MAP ||
            action == BATTLE_RESULTS_ACTION_STORE)
            GuiSoundPlay(SND_UI_BIG_BUTTON);
        else
            GuiClickSoundPlay();
    }
    BattleResultsAdvance(flow);
    return flow->stage == BATTLE_RESULTS_DONE ? action : BATTLE_RESULTS_ACTION_NONE;
}

static Rectangle BattleResultsLevelRect(Rectangle panel, float x, float y, float width, float height) {
    float scale = panel.height / 265.0f;
    return (Rectangle){
        panel.x + (x - 46.0f) * scale,
        panel.y + (y - 80.0f) * scale,
        width * scale,
        height * scale,
    };
}

static Rectangle BattleResultsLevelPanel(void) {
    float aspect = 564.185f / 265.0f;
    float panel_height = UI_DESIGN_H * 0.625f;
    float panel_width = panel_height * aspect;
    if (panel_width > UiFullScaleWidth() * 0.96f) {
        panel_width = UiFullScaleWidth() * 0.96f;
        panel_height = panel_width / aspect;
    }
    return (Rectangle){
        (UiWidth() - panel_width) * 0.5f,
        (UiHeight() - panel_height) * 0.5f,
        panel_width,
        panel_height,
    };
}

static void BattleResultsDrawLevelReward(Rectangle panel, float x, Texture2D icon, const char *amount, Color tint) {
    UiDrawTexture(GuiTex(GUI_REWARD_BRUSH), BattleResultsLevelRect(panel, x, 233.0f, 116.0f, 39.19f), tint);
    RenownDrawFit(icon, BattleResultsLevelRect(panel, x + 64.0f, 224.0f, 52.0f, 52.0f), tint);
    Rectangle amount_rect = BattleResultsLevelRect(panel, x, 234.0f, 64.0f, 32.0f);
    float size = 21.0f * panel.height / 265.0f;
    Font font = GuiFont(FNT_COOL);
    size = RenownFittedTextSize(font, amount, amount_rect.width, size);
    BattleResultsDrawTextInRect(font, amount, amount_rect, size, ColorTint(LEVEL_REWARD_AMOUNT_COLOR, tint), false);
}

static void BattleResultsDrawLevelGold(Rectangle panel, int gold, Color tint) {
    if (gold <= 0) return;
    BattleResultsDrawLevelReward(panel, LEVEL_REWARD_GOLD_X, GuiTex(GUI_HUD_GOLD), TextFormat("+%d", gold), tint);
}

static void BattleResultsDrawLevelPrize(Rectangle panel, const PvpPrize *prize, Color tint) {
    BattleResultsDrawLevelReward(
        panel, LEVEL_REWARD_PRIZE_X, PvpPrizeTexture(prize), TextFormat("+%d", prize->count), tint
    );
}

static void BattleResultsDrawLevelRefreshed(Rectangle panel, float fade) {
    float scale = panel.height / 265.0f;
    BattleResultsDrawTextInRect(
        GuiFont(FNT_MENU),
        LocGet("PLAYER_LEVEL_ENERGY"),
        BattleResultsLevelRect(panel, 100.0f, 164.0f, 115.0f, 64.0f),
        16.0f * scale,
        BattleResultsAlpha(WHITE, fade),
        false
    );
    UiDrawTexture(
        GuiTex(GUI_HUD_ENERGY),
        BattleResultsLevelRect(panel, 215.0f, 173.0f, 46.0f, 46.0f),
        BattleResultsAlpha(WHITE, fade)
    );
    BattleResultsDrawTextInRect(
        GuiFont(FNT_MENU),
        LocGet("PLAYER_LEVEL_STAMINA"),
        BattleResultsLevelRect(panel, 261.0f, 164.0f, 92.0f, 64.0f),
        16.0f * scale,
        BattleResultsAlpha(WHITE, fade),
        false
    );
    UiDrawTexture(
        GuiTex(GUI_HUD_STAMINA),
        BattleResultsLevelRect(panel, 353.0f, 173.0f, 46.0f, 46.0f),
        BattleResultsAlpha(WHITE, fade)
    );
    BattleResultsDrawTextInRect(
        GuiFont(FNT_MENU),
        LocGet("PLAYER_LEVEL_REFRESH"),
        BattleResultsLevelRect(panel, 399.0f, 164.0f, 161.0f, 64.0f),
        16.0f * scale,
        BattleResultsAlpha(WHITE, fade),
        false
    );
}

static void BattleResultsDrawLevelCapTitle(Rectangle panel, float fade) {
    MessagePopupDrawText(
        GuiFont(FNT_MENU),
        LocGet("HODA_LEVEL_CAP_TITLE_EARNED"),
        BattleResultsLevelRect(panel, 100.0f, 164.0f, 460.0f, 58.0f),
        LEVEL_CAP_TITLE_SIZE * panel.height / 265.0f,
        BattleResultsAlpha(RENOWN_LEVEL_CAP_TITLE_COLOR, fade)
    );
}

static void BattleResultsDrawLevelUp(const BattleResultsFlow *flow) {
    const BattleResultsPresentation *p = &flow->presentation;
    float fade = BattleResultsClamp01(flow->stage_time / 0.2f);
    Rectangle panel = BattleResultsLevelPanel();
    float scale = panel.height / 265.0f;

    BattleResultsDrawScrim(fade);
    UiDrawTexture(GuiTex(GUI_STORE_OVERLAY), panel, BattleResultsAlpha(WHITE, fade));

    char escaped[160], heading[160];
    LocFormatInt(escaped, sizeof(escaped), "PLAYER_LEVEL_UP_STRING", p->player_level_post);
    StrReplaceToken(heading, sizeof(heading), escaped, BATTLE_RESULTS_ESCAPED_NEWLINE, "\n");
    BattleResultsDrawTextInRect(
        GuiFont(FNT_COOL),
        heading,
        BattleResultsLevelRect(panel, 75.0f, 107.0f, 508.0f, 53.0f),
        21.0f * scale,
        BattleResultsAlpha(WHITE, fade),
        false
    );

    if (p->level_cap_title)
        BattleResultsDrawLevelCapTitle(panel, fade);
    else
        BattleResultsDrawLevelRefreshed(panel, fade);

    if (p->energy_max_delta != 0) {
        Rectangle brush = BattleResultsLevelRect(panel, 145.0f, 233.0f, 116.0f, 39.19f);
        UiDrawTexture(GuiTex(GUI_REWARD_BRUSH), brush, BattleResultsAlpha(WHITE, fade));
        UiDrawTexture(
            GuiTex(GUI_HUD_ENERGY),
            BattleResultsLevelRect(panel, 209.0f, 224.0f, 52.0f, 52.0f),
            BattleResultsAlpha(WHITE, fade)
        );

        char amount[24];
        snprintf(amount, sizeof(amount), "%+d", p->energy_max_delta);
        BattleResultsDrawTextInRect(
            GuiFont(FNT_COOL),
            amount,
            BattleResultsLevelRect(panel, 151.0f, 234.0f, 58.0f, 32.0f),
            21.0f * scale,
            BattleResultsAlpha((Color){242, 242, 242, 255}, fade),
            false
        );
        BattleResultsDrawTextInRect(
            GuiFont(FNT_COOL),
            LocGet("PLAYER_LEVEL_UP_MAX"),
            BattleResultsLevelRect(panel, 111.0f, 237.0f, 58.0f, 32.0f),
            14.0f * scale,
            BattleResultsAlpha((Color){242, 242, 242, 255}, fade),
            false
        );
    }

    BattleResultsDrawLevelGold(panel, p->level_payout.gold, BattleResultsAlpha(WHITE, fade));
    if (p->level_payout.prize_count > 0)
        BattleResultsDrawLevelPrize(panel, p->level_payout.prizes[0], BattleResultsAlpha(WHITE, fade));

    BattleResultsDrawTextInRect(
        GuiFont(FNT_MENU),
        LocGet("PLAYER_LEVEL_UP_TAP"),
        BattleResultsLevelRect(panel, 75.0f, 287.0f, 508.0f, 32.0f),
        16.0f * scale,
        BattleResultsAlpha((Color){230, 230, 230, 255}, fade),
        false
    );
}

static void
BattleResultsDrawRenownLine(Rectangle panel, float y, GuiId icon, GuiId second_icon, const char *text, Color tint) {
    float x = RENOWN_RANK_UP_TEXT_X;
    RenownDrawFit(GuiTex(icon), BattleResultsLevelRect(panel, x, y, RENOWN_RANK_UP_ICON, RENOWN_RANK_UP_ICON), tint);
    x += RENOWN_RANK_UP_ICON_STEP;
    if (second_icon != icon) {
        RenownDrawFit(
            GuiTex(second_icon), BattleResultsLevelRect(panel, x, y, RENOWN_RANK_UP_ICON, RENOWN_RANK_UP_ICON), tint
        );
        x += RENOWN_RANK_UP_ICON_STEP;
    }
    Rectangle line = BattleResultsLevelRect(panel, x, y, RENOWN_RANK_UP_TEXT_END - x, RENOWN_RANK_UP_ICON);
    Font font = GuiFont(FNT_MENU);
    float size = RENOWN_RANK_UP_BODY_SIZE * panel.height / 265.0f;
    UiDrawTextLeftMiddle(font, text, line, RenownFittedTextSize(font, text, line.width, size), tint);
}

static void BattleResultsDrawRenownRank(const BattleResultsFlow *flow) {
    const BattleResultsPresentation *p = &flow->presentation;
    float fade = BattleResultsClamp01(flow->stage_time / 0.2f);
    Rectangle panel = BattleResultsLevelPanel();
    float scale = panel.height / 265.0f;
    Color white = BattleResultsAlpha(WHITE, fade);
    Color gold = BattleResultsAlpha((Color){236, 200, 120, 255}, fade);

    BattleResultsDrawScrim(fade);
    UiDrawTexture(GuiTex(GUI_STORE_OVERLAY), panel, white);
    RenownDrawEmblem(p->renown_rank_post, BattleResultsLevelRect(panel, 105.0f, 114.0f, 192.0f, 192.0f), white);

    Font cool = GuiFont(FNT_COOL), body = GuiFont(FNT_MENU);
    float text_width = RENOWN_RANK_UP_TEXT_END - RENOWN_RANK_UP_TEXT_X;
    char text[160];
    LocFormatInt(text, sizeof(text), "HODA_RENOWN_RANK_UP", p->renown_rank_post);
    Rectangle heading = BattleResultsLevelRect(panel, RENOWN_RANK_UP_TEXT_X, 141.0f, text_width, 26.0f);
    UiDrawTextLeftMiddle(cool, text, heading, RenownFittedTextSize(cool, text, heading.width, 21.0f * scale), white);

    bool new_emblem = RenownTierForRank(p->renown_rank_post) != RenownTierForRank(p->renown_rank_pre);
    const char *note = LocGet(new_emblem ? "HODA_RENOWN_NEW_EMBLEM" : "HODA_RENOWN_SPEND_HINT");
    Rectangle note_rect = BattleResultsLevelRect(panel, RENOWN_RANK_UP_TEXT_X, 167.0f, text_width, 22.0f);
    float note_size = RenownFittedTextSize(body, note, note_rect.width, RENOWN_RANK_UP_BODY_SIZE * scale);
    UiDrawTextLeftMiddle(body, note, note_rect, note_size, gold);

    LocFormatInt(text, sizeof(text), "HODA_RENOWN_GAIN_POINTS", p->renown_rank_post - p->renown_rank_pre);
    BattleResultsDrawRenownLine(panel, 200.0f, GUI_MISSION_STAR, GUI_MISSION_STAR, text, white);
    LocFormatInt(text, sizeof(text), "HODA_RENOWN_GAIN_GEMS", p->renown_gems);
    BattleResultsDrawRenownLine(panel, 226.0f, GUI_MAP_GEMS, GUI_MAP_GEMS, text, white);
    BattleResultsDrawRenownLine(panel, 252.0f, GUI_HUD_ENERGY, GUI_HUD_STAMINA, LocGet("HODA_RENOWN_REFRESHED"), white);

    BattleResultsDrawTextInRect(
        body,
        LocGet("PLAYER_LEVEL_UP_TAP"),
        BattleResultsLevelRect(panel, 75.0f, 287.0f, 508.0f, 32.0f),
        16.0f * scale,
        BattleResultsAlpha((Color){230, 230, 230, 255}, fade),
        false
    );
}

static Rectangle HeroLevelRect(float x, float y, float width, float height) {
    Rectangle frame = UiFullScaleRoot();
    float sx = frame.width / HERO_LEVEL_DESIGN_WIDTH, sy = frame.height / HERO_LEVEL_DESIGN_HEIGHT;
    return (Rectangle){frame.x + x * sx, frame.y + y * sy, width * sx, height * sy};
}

static float HeroLevelFontSize(float dynamic_size, float element_height) {
    return dynamic_size * element_height * UI_DESIGN_H / HERO_LEVEL_DESIGN_HEIGHT;
}

static void BattleResultsDrawTextAligned(
    Font font, const char *text, Rectangle rect, float size, Color color, float align_x, float align_y
) {
    Vector2 measured = MeasureTextEx(font, text, size, 1.0f);
    Vector2 at = {
        rect.x + (rect.width - measured.x) * align_x,
        rect.y + (rect.height - measured.y) * align_y,
    };
    DrawTextEx(font, text, at, size, 1.0f, color);
}

static GuiId HeroLevelRarityHeader(Rarity rarity) {
    static const GuiId headers[RARITY_MYTHIC + 1] = {
        GUI_PLAQUE_COMMON,
        GUI_PLAQUE_COMMON,
        GUI_PLAQUE_UNCOMMON,
        GUI_PLAQUE_RARE,
        GUI_PLAQUE_EPIC,
        GUI_PLAQUE_LEGENDARY,
        GUI_PLAQUE_MYTHIC,
    };
    return headers[rarity >= RARITY_COMMON && rarity <= RARITY_MYTHIC ? rarity : RARITY_COMMON];
}

static void HeroLevelDrawStatRow(const char *name, int value, int gain, float y, float fade) {
    Color text = BattleResultsAlpha((Color){230, 230, 230, 255}, fade);
    BattleResultsDrawTextAligned(
        GuiFont(FNT_MENU),
        name,
        HeroLevelRect(848.0f, y, 146.0f, 54.0f),
        HeroLevelFontSize(0.6f, 54.0f),
        text,
        TEXT_ALIGN_START,
        TEXT_ALIGN_CENTER
    );
    char amount[48];
    snprintf(amount, sizeof(amount), "%d (+%d)", value, gain);
    BattleResultsDrawTextAligned(
        GuiFont(FNT_MENU),
        amount,
        HeroLevelRect(930.0f, y, 271.0f, 54.0f),
        HeroLevelFontSize(0.5f, 54.0f),
        text,
        TEXT_ALIGN_END,
        TEXT_ALIGN_CENTER
    );
}

static void BattleResultsDrawHeroLevel(const BattleResultsFlow *flow, const Heroes *heroes) {
    const HeroLevelScreen *screen = &flow->hero_level;
    const BattleHeroLeveling *hero = &flow->presentation.squad.heroes[screen->hero];
    if (!heroes || hero->roster_index < 0 || hero->roster_index >= heroes->card_count) return;
    const HeroCard *card = &heroes->cards[hero->roster_index];
    float fade = BattleResultsClamp01(flow->stage_time / HERO_LEVEL_FADE_SECONDS);
    Color tint = BattleResultsAlpha(WHITE, fade);
    Color text = BattleResultsAlpha((Color){230, 230, 230, 255}, fade);

    UiDrawTexture(GuiTex(GUI_LEVEL_UP_TITLE), HeroLevelRect(426.0f, 0.0f, 430.0f, 126.0f), tint);
    BattleResultsDrawTextAligned(
        GuiFont(FNT_COOL),
        LocGet("LEVEL_UP_TITLE"),
        HeroLevelRect(426.0f, 13.0f, 430.0f, 91.0f),
        HeroLevelFontSize(0.4f, 91.0f),
        text,
        TEXT_ALIGN_CENTER,
        TEXT_ALIGN_CENTER
    );

    Rectangle level_badge = HeroLevelRect(604.0f, 98.0f, 73.0f, 73.0f);
    UiDrawTexture(GuiTex(GUI_HUD_XP), level_badge, tint);
    char level[16];
    snprintf(level, sizeof(level), "%d", hero->post.level);
    BattleResultsDrawTextAligned(
        GuiFont(FNT_COOL),
        level,
        level_badge,
        HeroLevelFontSize(0.4f, 73.0f),
        text,
        TEXT_ALIGN_CENTER,
        TEXT_ALIGN_CENTER
    );

    UiDrawTexture(GuiTex(GUI_LEVEL_UP_OVERLAY), HeroLevelRect(735.0f, 202.0f, 513.0f, 389.0f), tint);
    UiDrawTexture(
        GuiTex(HeroLevelRarityHeader(CharacterShownRarity(card->ch))),
        HeroLevelRect(778.0f, 236.0f, 427.0f, 97.0f),
        tint
    );
    BattleResultsDrawTextAligned(
        GuiFont(FNT_COOL),
        card->name,
        HeroLevelRect(778.0f, 236.0f, 427.0f, 51.0f),
        HeroLevelFontSize(0.365f, 51.0f),
        text,
        TEXT_ALIGN_CENTER,
        TEXT_ALIGN_END
    );
    BattleResultsDrawTextAligned(
        GuiFont(FNT_COOL),
        HeroRarityName(card->ch),
        HeroLevelRect(778.0f, 286.0f, 427.0f, 47.0f),
        HeroLevelFontSize(0.325f, 47.0f),
        BattleResultsAlpha(HeroRarityColor(card->ch), fade),
        TEXT_ALIGN_CENTER,
        TEXT_ALIGN_START
    );

    Rectangle bar = HeroLevelRect(922.0f, 352.0f, 279.0f, 33.0f);
    bar.width *= HeroLevelBarRatio(screen->min, screen->max, screen->value);
    UiDrawTexture(GuiTex(GUI_CARD_BAR_FILL), bar, tint);

    const BattleHeroStats *pre = &hero->pre, *post = &hero->post;
    HeroLevelDrawStatRow(LocGet("UNIT_DETAIL_XP"), post->xp, post->xp - pre->xp, 345.0f, fade);
    HeroLevelDrawStatRow(LocGet("UNIT_DETAIL_POWER"), post->power, post->power - pre->power, 417.0f, fade);
    HeroLevelDrawStatRow(LocGet("UNIT_DETAIL_HEALTH"), post->health, post->health - pre->health, 486.0f, fade);

    BattleResultsDrawTextAligned(
        GuiFont(FNT_MENU),
        LocGet("TAP_TO_CONTINUE"),
        HeroLevelRect(0.0f, 662.0f, 1280.0f, 58.0f),
        HeroLevelFontSize(0.4f, 58.0f),
        text,
        TEXT_ALIGN_CENTER,
        TEXT_ALIGN_CENTER
    );
}

static Rectangle BattleResultsCompletionRect(Rectangle base, float x, float y, float width, float height) {
    float scale = base.height / 523.0f;
    return (Rectangle){
        base.x + (x - 191.0f) * scale,
        base.y + (y - 29.0f) * scale,
        width * scale,
        height * scale,
    };
}

static void BattleResultsDrawNodeCompletion(const BattleResultsFlow *flow) {
    const BattleResultsPresentation *p = &flow->presentation;
    float base_height = UI_DESIGN_H * 0.90f;
    float base_width = base_height * (756.0f / 523.0f);
    if (base_width > UiFullScaleWidth() * 0.96f) {
        base_width = UiFullScaleWidth() * 0.96f;
        base_height = base_width * (523.0f / 756.0f);
    }
    Rectangle base = {
        (UiWidth() - base_width) * 0.5f,
        (UiHeight() - base_height) * 0.5f,
        base_width,
        base_height,
    };
    float scale = base.height / 523.0f;

    UiDrawTexture(GuiTex(GUI_RESULTS_MASTERY_BASE), base, WHITE);
    if (p->mastered) {
        UiDrawTexture(
            GuiTex(GUI_RESULTS_MASTERY_HIGHLIGHT),
            BattleResultsCompletionRect(base, 643.0f, 160.0f, 257.36f, 354.0f),
            WHITE
        );
    } else {
        UiDrawTexture(
            GuiTex(GUI_RESULTS_MASTERY_PROGRESS),
            BattleResultsCompletionRect(base, 428.0f, 160.0f, 292.05f, 354.0f),
            WHITE
        );
    }

    BattleResultsDrawTextInRect(
        GuiFont(FNT_COOL),
        LocGet(p->mastered ? "PVE_QUEST_MASTERED" : "PVE_QUEST_COMPLETED"),
        BattleResultsCompletionRect(base, 380.0f, 95.0f, 378.0f, 53.0f),
        29.0f * scale,
        (Color){230, 230, 230, 255},
        false
    );
    BattleResultsDrawTextInRect(
        GuiFont(FNT_MENU),
        LocGet("PVE_UNLOCKED"),
        BattleResultsCompletionRect(base, 270.0f, 462.0f, 152.0f, 37.0f),
        22.0f * scale,
        (Color){230, 230, 230, 255},
        false
    );
    BattleResultsDrawTextInRect(
        GuiFont(FNT_MENU),
        LocGet("PVE_ONE_VICTORY"),
        BattleResultsCompletionRect(base, 493.0f, 421.0f, 152.0f, 37.0f),
        22.0f * scale,
        (Color){230, 230, 230, 255},
        false
    );

    char gold[32];
    snprintf(gold, sizeof(gold), "+%d", p->completion_gold);
    BattleResultsDrawTextInRect(
        GuiFont(FNT_MENU),
        gold,
        BattleResultsCompletionRect(base, 480.0f, 462.0f, 99.0f, 37.0f),
        22.0f * scale,
        (Color){230, 230, 230, 255},
        false
    );

    char wins[16], victories[96];
    snprintf(wins, sizeof(wins), "%d", p->wins_to_master);
    StrReplaceToken(victories, sizeof(victories), LocGet("PVE_VICTORIES"), BATTLE_RESULTS_VICTORIES_TOKEN, wins);
    BattleResultsDrawTextInRect(
        GuiFont(FNT_MENU),
        victories,
        BattleResultsCompletionRect(base, 717.0f, 421.0f, 152.0f, 37.0f),
        22.0f * scale,
        (Color){230, 230, 230, 255},
        false
    );

    char gems[32] = "?";
    if (p->mastered) snprintf(gems, sizeof(gems), "+%d", p->completion_mastery_gems);
    BattleResultsDrawTextInRect(
        GuiFont(FNT_MENU),
        gems,
        BattleResultsCompletionRect(base, 697.0f, 462.0f, 99.0f, 37.0f),
        22.0f * scale,
        (Color){230, 230, 230, 255},
        false
    );
    BattleResultsDrawTextInRect(
        GuiFont(FNT_MENU),
        LocGet("TAP_TO_CONTINUE"),
        BattleResultsCompletionRect(base, 191.0f, 535.0f, 756.0f, 42.0f),
        17.0f * scale,
        (Color){230, 230, 230, 255},
        false
    );
}

static Texture2D BattleResultsRewardTexture(const BattleResultsReward *reward) {
    if (reward->drop) return ChallengeDropTexture(reward->drop);
    if (reward->prize) return PvpPrizeTexture(reward->prize);
    return GuiTex(reward->icon);
}

static float BattleResultsRewardIconScale(const BattleResultsReward *reward) {
    if (!reward->drop) return 1.0f;
    return reward->drop->kind == CHALLENGE_DROP_RUNE ? BATTLE_RESULTS_RUNE_ICON_SCALE : BATTLE_RESULTS_HERO_DROP_SCALE;
}

static bool BattleResultsRewardShowsAmount(const BattleResultsReward *reward, float effect_time) {
    if (reward->drop) return false;
    if (reward->prize) return reward->amount > 1;
    return !reward->counts_up || effect_time >= 0.0f;
}

static float BattleResultsRewardColumn(int column, int in_row) {
    if (in_row == 1) return 0.5f;
    if (in_row == 2) return column == 0 ? 0.75f : 0.25f;
    return 1.0f - (float)column / (float)(BATTLE_RESULTS_REWARDS_PER_ROW - 1);
}

static Rectangle BattleResultsRewardItemRect(Rectangle rewards_rect, int index, int count) {
    int rows = (count - 1) / BATTLE_RESULTS_REWARDS_PER_ROW + 1;
    int row = index / BATTLE_RESULTS_REWARDS_PER_ROW;
    int in_row = count - row * BATTLE_RESULTS_REWARDS_PER_ROW;
    if (in_row > BATTLE_RESULTS_REWARDS_PER_ROW) in_row = BATTLE_RESULTS_REWARDS_PER_ROW;
    bool stacked = rows > 1;
    float height = stacked ? BATTLE_RESULTS_STACKED_ROW_REWARD_HEIGHT : BATTLE_RESULTS_SINGLE_ROW_REWARD_HEIGHT;
    height *= rewards_rect.height;
    float width = height * BATTLE_RESULTS_REWARD_ASPECT;
    float column = BattleResultsRewardColumn(index % BATTLE_RESULTS_REWARDS_PER_ROW, in_row);
    float down = stacked ? (float)row / ((float)rows - BATTLE_RESULTS_STACKED_ROWS_SLACK) : 0.5f;
    return (Rectangle){
        rewards_rect.x + column * (rewards_rect.width - width),
        rewards_rect.y + down * (rewards_rect.height - height),
        width,
        height,
    };
}

static Rectangle BattleResultsRewardIconRect(Rectangle item) {
    float scale = item.height / BATTLE_RESULTS_REWARD_DESIGN_HEIGHT;
    return (Rectangle){item.x + 116.0f * scale, item.y + 13.0f * scale, 104.0f * scale, 104.0f * scale};
}

static float BattleResultsShineBrightness(float shine_time) {
    float phase = fmodf(shine_time, BATTLE_RESULTS_SHINE_PERIOD);
    if (phase < BATTLE_RESULTS_SHINE_DIM_TIME)
        return Lerp(1.0f, BATTLE_RESULTS_SHINE_DIMMED, BattleResultsEaseOutExpo(phase / BATTLE_RESULTS_SHINE_DIM_TIME));
    float brightening = (phase - BATTLE_RESULTS_SHINE_DIM_TIME) / BATTLE_RESULTS_SHINE_BRIGHTEN_TIME;
    return Lerp(BATTLE_RESULTS_SHINE_DIMMED, 1.0f, BattleResultsEaseOutExpo(brightening));
}

static void BattleResultsDrawRewardItem(
    const BattleResultsFlow *flow,
    const BattleResultsReward *rewards,
    Rectangle rewards_rect,
    int index,
    int count,
    float popup_fade
) {
    const BattleResultsReward *reward = &rewards[index];
    float local = flow->stage_time - BattleResultsRewardStart(rewards, index);
    float effect_time = local - BattleResultsRewardWait(reward);
    float alpha = BattleResultsClamp01(local / 0.15f) * popup_fade;
    if (alpha <= 0.0f) return;

    Rectangle item = BattleResultsRewardItemRect(rewards_rect, index, count);
    float move = BattleResultsEaseInCubic(local / BATTLE_RESULTS_SLIDE_SECONDS);
    item.x -= 1000.0f * BattleResultsPopupScale() * (1.0f - move);
    float scale = item.height / BATTLE_RESULTS_REWARD_DESIGN_HEIGHT;
    Rectangle brush = {item.x, item.y + 33.0f * scale, 220.0f * scale, 74.32f * scale};
    Rectangle icon = BattleResultsRewardIconRect(item);

    bool celebrated = reward->coolness >= BATTLE_RESULTS_REWARD_COOL && effect_time >= 0.0f;
    if (celebrated) {
        float burst_alpha = BattleResultsEaseInExpo(effect_time / BATTLE_RESULTS_STARBURST_FADE_TIME) * alpha;
        float burst = icon.width * BATTLE_RESULTS_STARBURST_SCALE;
        BattleResultsDrawTextureRotated(
            GuiTex(GUI_RESULTS_STARBURST),
            UiRect(icon, 0.5f, 0.5f, burst, burst),
            effect_time * BATTLE_RESULTS_STARBURST_SPEED,
            BattleResultsAlpha(WHITE, burst_alpha)
        );
    }
    UiDrawTexture(GuiTex(GUI_REWARD_BRUSH), brush, BattleResultsAlpha(WHITE, alpha));

    float brightness = celebrated ? BattleResultsShineBrightness(effect_time) : 1.0f;
    unsigned char channel = (unsigned char)(255.0f * brightness);
    float shown_scale = BattleResultsRewardIconScale(reward);
    Rectangle shown = UiRect(icon, 0.5f, 0.5f, shown_scale, shown_scale);
    UiDrawTexture(
        BattleResultsRewardTexture(reward), shown, BattleResultsAlpha((Color){channel, channel, channel, 255}, alpha)
    );

    if (!BattleResultsRewardShowsAmount(reward, effect_time)) return;
    BattleResultsCount count_now = {.amount = reward->amount};
    if (reward->counts_up) count_now = BattleResultsCountAt(reward, effect_time);
    char amount[32];
    BattleResultsFormatAmount(amount, sizeof(amount), count_now.amount);
    Color color = count_now.bonus ? BATTLE_RESULTS_BONUS_COLOR : WHITE;
    BattleResultsDrawTextAligned(
        GuiFont(FNT_COOL),
        amount,
        UiRect(item, 0.02f, 0.5f, 0.5f, 0.5f),
        42.0f * scale,
        BattleResultsAlpha(color, alpha),
        TEXT_ALIGN_END,
        TEXT_ALIGN_CENTER
    );
}

static const char *BattleResultsContinueLabel(const BattleResultsPresentation *p) {
    if (p->boss) return LocGet("HODA_GUILD_BOSS_BACK_BUTTON");
    if (!p->victory) return LocGet("BUTTON_BATTLERESULTS_RETRYQUEST");
    if (p->first_win || p->mastered || p->next_quest) return LocGet("BUTTON_BATTLERESULTS_NEXTQUEST");
    if (p->wins_to_master > 0 && p->completions_post > p->wins_to_master)
        return LocGet("BUTTON_BATTLERESULTS_REPEATQUEST");
    return LocGet("BUTTON_BATTLERESULTS_CONTINUEQUEST");
}

static void BattleResultsDrawContinueButton(Rectangle button, const char *label, float fade) {
    bool hot = CheckCollisionPointRec(UiMouse(), button) && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    Texture2D texture = GuiTex(hot ? GUI_BTN_GOLD_ON : GUI_BTN_GOLD);
    UiDrawTexture(texture, button, BattleResultsAlpha(WHITE, fade));
    BattleResultsDrawTextInRect(
        GuiFont(FNT_COOL),
        label,
        button,
        18.0f * BattleResultsPopupScale(),
        BattleResultsAlpha((Color){242, 239, 224, 255}, fade),
        true
    );
}

static void BattleResultsDrawDuelButton(GuiId idle, GuiId active, const char *label_key, Rectangle button, float fade) {
    bool hot = CheckCollisionPointRec(UiMouse(), button) && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    UiDrawTexture(GuiTex(hot ? active : idle), button, BattleResultsAlpha(WHITE, fade));
    BattleResultsDrawTextInRect(
        GuiFont(FNT_COOL),
        LocGet(label_key),
        button,
        18.0f * BattleResultsPopupScale(),
        BattleResultsAlpha((Color){242, 239, 224, 255}, fade),
        true
    );
}

static void BattleResultsDrawDuelButtons(const BattleResultsPresentation *p, float fade) {
    if (p->retry_duel)
        BattleResultsDrawDuelButton(
            GUI_RESULTS_RETRY_DUEL,
            GUI_RESULTS_RETRY_DUEL_ON,
            "BUTTON_BATTLERESULTS_RETRYDUEL",
            BattleResultsRetryDuelRect(),
            fade
        );
    BattleResultsDrawDuelButton(
        GUI_RESULTS_NEW_DUEL, GUI_RESULTS_NEW_DUEL_ON, "BUTTON_BATTLERESULTS_NEWDUEL", BattleResultsNewDuelRect(), fade
    );
    UiDrawTexture(GuiTex(GUI_RESULTS_DUEL_DIAMOND), BattleResultsDuelDiamondRect(), BattleResultsAlpha(WHITE, fade));
}

static size_t BattleResultsPreviousCharacter(const char *text, size_t end) {
    if (end > 0) end--;
    while (end > 0 && ((unsigned char)text[end] & UTF8_LEAD_MASK) == UTF8_CONTINUATION) end--;
    return end;
}

static void BattleResultsFitTitle(char title[BATTLE_RESULTS_TITLE_CAP], Font font, float size, float width) {
    if (MeasureTextEx(font, title, size, 1.0f).x <= width) return;
    size_t kept = strlen(title);
    char fitted[BATTLE_RESULTS_TITLE_CAP + sizeof(BATTLE_RESULTS_ELLIPSIS)];
    do {
        snprintf(fitted, sizeof(fitted), "%.*s" BATTLE_RESULTS_ELLIPSIS, (int)kept, title);
        kept = BattleResultsPreviousCharacter(title, kept);
    } while (kept > 0 && MeasureTextEx(font, fitted, size, 1.0f).x > width);
    StrCopy(title, BATTLE_RESULTS_TITLE_CAP, fitted);
}

static void BattleResultsTitle(const BattleResultsPresentation *p, char title[BATTLE_RESULTS_TITLE_CAP]) {
    if (!p->pvp) {
        const char *key = p->victory ? "BUTTON_BATTLERESULTS_VICTORY" : "BUTTON_BATTLERESULTS_DEFEATED";
        StrCopy(title, BATTLE_RESULTS_TITLE_CAP, LocGet(key));
        return;
    }
    const char *key = p->victory ? "BUTTON_BATTLERESULTS_WIN_FORMAT" : "BUTTON_BATTLERESULTS_LOSE_FORMAT";
    LocFormat2(title, BATTLE_RESULTS_TITLE_CAP, key, p->opponent, "");
}

static void BattleResultsDrawTitle(const BattleResultsPresentation *p, Rectangle rect, float fade) {
    char title[BATTLE_RESULTS_TITLE_CAP];
    BattleResultsTitle(p, title);
    float scale = BattleResultsPopupScale();
    float size = BATTLE_RESULTS_TITLE_SIZE * scale;
    BattleResultsFitTitle(title, GuiFont(FNT_COOL), size, rect.width - 2.0f * BATTLE_RESULTS_TITLE_MARGIN * scale);
    Color color = p->victory ? WHITE : BATTLE_RESULTS_DEFEAT_COLOR;
    BattleResultsDrawTextInRect(GuiFont(FNT_COOL), title, rect, size, BattleResultsAlpha(color, fade), false);
}

static void BattleResultsDrawLeftButton(GuiId idle, GuiId active, Rectangle rect, float fade, bool interactive) {
    bool hot = interactive && CheckCollisionPointRec(UiMouse(), rect) && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    Color tint = interactive ? WHITE : (Color){165, 165, 165, 255};
    UiDrawTexture(GuiTex(hot ? active : idle), rect, BattleResultsAlpha(tint, fade));
}

typedef struct {
    int roster_index;
    int level;
    float xp_ratio;
    bool show_xp;
} BattleResultsRosterEntry;

static BattleResultsRosterEntry BattleResultsRosterEntryFromLeveling(const BattleHeroLeveling *hero) {
    const BattleHeroStats *post = &hero->post;
    return (BattleResultsRosterEntry){
        .roster_index = hero->roster_index,
        .level = post->level,
        .xp_ratio =
            post->maxed ? 1.0f : HeroLevelBarRatio((float)post->band_low, (float)post->band_high, (float)post->xp),
        .show_xp = post->maxed || post->xp > post->band_low,
    };
}

static BattleResultsRosterEntry BattleResultsRosterEntryFromCard(const HeroCard *card, int roster_index) {
    bool maxed = card->max_level > 0 && card->level >= card->max_level;
    return (BattleResultsRosterEntry){
        .roster_index = roster_index,
        .level = card->level,
        .xp_ratio = maxed ? 1.0f : card->xp_frac,
        .show_xp = maxed || card->xp_frac > 0.0f,
    };
}

static void BattleResultsDrawRosterCard(
    const HeroCard *card, const BattleResultsRosterEntry *entry, Rectangle cell, float popup_fade
) {
    Color tint = BattleResultsAlpha(WHITE, popup_fade);
    Rectangle inner = UiRect(cell, 0.5f, 0.5f, 0.9f, 0.9f);
    UiDrawTexture(HeroCardPortrait(card), inner, tint);

    Rectangle data = UiRect(inner, 0.5f, 0.975f, 0.98f, 0.2f);
    float bar_width = data.width * 0.8f;
    Rectangle bar = UiRect(data, 0.75f, 0.6f, bar_width, bar_width / 7.0f);
    UiDrawTexture(GuiTex(GUI_CARD_BAR_BG), (Rectangle){bar.x, bar.y, bar.width * 1.02f, bar.height}, tint);
    if (entry->show_xp) {
        Rectangle fill = {bar.x, bar.y + bar.height * 0.2f, bar.width * entry->xp_ratio, bar.height * 0.6f};
        UiDrawTexture(GuiTex(GUI_CARD_BAR_FILL), fill, tint);
    }

    float badge_size = fminf(data.width, data.height * 1.5f);
    Rectangle badge = UiRect(data, -0.05f, 0.5f, badge_size, badge_size);
    UiDrawTexture(GuiTex(GUI_HUD_XP), badge, tint);
    char level[16];
    snprintf(level, sizeof(level), "%d", entry->level);
    BattleResultsDrawTextInRect(GuiFont(FNT_COOL), level, badge, badge_size * 0.48f, tint, false);
}

static int BattleResultsRosterEntries(
    const BattleResultsPresentation *p,
    const Player *player,
    const Heroes *heroes,
    int squad_index,
    BattleResultsRosterEntry entries[SQUAD_SLOT_COUNT]
) {
    int count = 0;
    if (p->squad.count > 0) {
        for (int i = 0; i < p->squad.count; i++)
            if (p->squad.heroes[i].roster_index < heroes->card_count)
                entries[count++] = BattleResultsRosterEntryFromLeveling(&p->squad.heroes[i]);
        return count;
    }
    if (!player || squad_index < 0 || squad_index >= PLAYER_MAX_SQUADS) return 0;
    for (int giant_pass = 0; giant_pass < 2; giant_pass++) {
        for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
            int roster_index = PlayerSquadUnitAt(player, squad_index, slot);
            if (roster_index < 0 || roster_index >= player->roster_count || roster_index >= heroes->card_count)
                continue;
            if ((int)player->roster[roster_index].giant != giant_pass) continue;
            entries[count++] = BattleResultsRosterEntryFromCard(&heroes->cards[roster_index], roster_index);
        }
    }
    return count;
}

static void BattleResultsDrawRoster(
    Rectangle roster,
    const BattleResultsPresentation *p,
    const Player *player,
    const Heroes *heroes,
    int squad_index,
    float popup_fade
) {
    if (!heroes) return;
    BattleResultsRosterEntry entries[SQUAD_SLOT_COUNT];
    int count = BattleResultsRosterEntries(p, player, heroes, squad_index, entries);
    if (count <= 0) return;

    float item = roster.height;
    float x = roster.x + (roster.width - item * (float)count) * 0.5f;
    for (int i = 0; i < count; i++) {
        BattleResultsDrawRosterCard(
            &heroes->cards[entries[i].roster_index],
            &entries[i],
            (Rectangle){x + item * (float)i, roster.y, item, item},
            popup_fade
        );
    }
}

static void
BattleResultsDrawBossOutcome(const BattleResultsPresentation *p, Rectangle title, Rectangle area, float popup_fade) {
    Color gold = {244, 204, 99, 255};
    bool beaten = p->boss_levels_beaten > 0;
    char outcome[128];
    GuildBossLevelsBeatenText(outcome, sizeof(outcome), p->boss_levels_beaten);
    BattleResultsDrawTextInRect(
        GuiFont(FNT_COOL),
        outcome,
        title,
        24.0f * BattleResultsPopupScale(),
        BattleResultsAlpha(beaten ? gold : WHITE, popup_fade),
        false
    );
    char damage[GUILD_BOSS_NUMBER_TEXT], week[GUILD_BOSS_NUMBER_TEXT];
    GuildBossGrouped(damage, sizeof(damage), p->boss_damage);
    GuildBossCompact(week, sizeof(week), p->boss_week_damage);
    char lines[3][128];
    const char *damage_args[] = {damage};
    const char *week_args[] = {week};
    LocFormatArgs(lines[0], sizeof(lines[0]), "HODA_GUILD_BOSS_RESULT_DAMAGE", damage_args, 1);
    GuildBossLevelText(lines[1], sizeof(lines[1]), &p->boss_level);
    LocFormatArgs(lines[2], sizeof(lines[2]), "HODA_GUILD_BOSS_RESULT_WEEK", week_args, 1);
    float row = area.height / 3.0f;
    for (int i = 0; i < 3; i++) {
        Rectangle line = {area.x, area.y + row * (float)i, area.width, row};
        BattleResultsDrawTextInRect(
            GuiFont(FNT_COOL),
            lines[i],
            line,
            (i == 0 ? 26.0f : 20.0f) * BattleResultsPopupScale(),
            BattleResultsAlpha(i == 0 ? gold : WHITE, popup_fade),
            true
        );
    }
}

static Rectangle BattleResultsRewardsRect(void) {
    return BattleResultsPopupRect(215.0f, 221.0f, 633.0f, 147.0f);
}

bool BattleResultsCurrencySource(const BattleResultsFlow *flow, bool gems, Vector2 *source) {
    BattleResultsReward rewards[BATTLE_RESULTS_MAX_REWARDS];
    int count = BattleResultsBuildRewards(&flow->presentation, rewards);
    for (int i = 0; i < count; i++) {
        if (rewards[i].icon != (gems ? GUI_STORE_CURRENCY_GEMS : GUI_HUD_GOLD)) continue;
        Rectangle icon = BattleResultsRewardIconRect(BattleResultsRewardItemRect(BattleResultsRewardsRect(), i, count));
        *source = (Vector2){icon.x + icon.width * 0.5f, icon.y + icon.height * 0.5f};
        return true;
    }
    return false;
}

static void
BattleResultsDrawRewards(const BattleResultsFlow *flow, const Player *player, const Heroes *heroes, int squad_index) {
    const BattleResultsPresentation *p = &flow->presentation;
    float popup_fade = BattleResultsClamp01(flow->stage_time / 0.2f);
    Rectangle background = BattleResultsPopupRect(104.0f, 63.0f, 854.0f, 576.0f);
    Rectangle header = BattleResultsPopupRect(160.0f, 150.0f, 743.0f, 240.84f);
    Rectangle title = BattleResultsPopupRect(104.0f, 63.0f, 854.0f, 58.0f);
    Rectangle result_title = BattleResultsPopupRect(164.0f, 149.0f, 735.0f, 59.0f);
    Rectangle rewards_rect = BattleResultsRewardsRect();
    Rectangle roster = BattleResultsPopupRect(173.0f, 390.0f, 717.0f, 135.0f);

    UiDrawTexture(GuiTex(GUI_RESULTS_OVERLAY), background, BattleResultsAlpha(WHITE, popup_fade));
    UiDrawTexture(GuiTex(GUI_RESULTS_BG), header, BattleResultsAlpha(WHITE, popup_fade));
    UiDrawTexture(GuiTex(GUI_RESULTS_ROSTER_BG), roster, BattleResultsAlpha(WHITE, popup_fade));

    BattleResultsDrawTextAligned(
        GuiFont(FNT_COOL),
        LocGet("BATTLERESULTS_TITLE"),
        title,
        29.0f * BattleResultsPopupScale(),
        BattleResultsAlpha(WHITE, popup_fade),
        TEXT_ALIGN_CENTER,
        TEXT_ALIGN_END
    );
    if (p->boss) {
        BattleResultsDrawBossOutcome(p, result_title, rewards_rect, popup_fade);
    } else {
        BattleResultsDrawTitle(p, result_title, popup_fade);
    }

    BattleResultsReward rewards[BATTLE_RESULTS_MAX_REWARDS];
    int count = BattleResultsBuildRewards(p, rewards);
    for (int i = 0; i < count; i++) BattleResultsDrawRewardItem(flow, rewards, rewards_rect, i, count, popup_fade);

    int xp_index = -1;
    for (int i = 0; i < count; i++) {
        if (rewards[i].icon == GUI_MM_XP) xp_index = i;
    }
    if (xp_index >= 0) {
        float sparkle_time =
            flow->stage_time - BattleResultsRewardStart(rewards, xp_index) - BATTLE_RESULTS_SLIDE_SECONDS;
        if (sparkle_time >= 0.0f && sparkle_time <= 1.25f) {
            float alpha = 1.0f - BattleResultsClamp01((sparkle_time - 0.75f) / 0.5f);
            BattleResultsDrawTextureRotated(
                GuiTex(GUI_RESULTS_STARBURST),
                HudXpSparkleRect(player),
                sparkle_time * 180.0f,
                BattleResultsAlpha(WHITE, popup_fade * alpha)
            );
        }
    }

    BattleResultsDrawRoster(roster, p, player, heroes, squad_index, popup_fade);

    TutorialAnchorSet(TUTORIAL_ANCHOR_RESULTS_STORE, BattleResultsRewardsStoreRect());
    TutorialAnchorSet(TUTORIAL_ANCHOR_RESULTS_CONTINUE, BattleResultsRewardsContinueRect());
    BattleResultsDrawLeftButton(
        GUI_RESULTS_STORE, GUI_RESULTS_STORE_ON, BattleResultsRewardsStoreRect(), popup_fade, true
    );
    BattleResultsDrawLeftButton(
        GUI_RESULTS_HEROES, GUI_RESULTS_HEROES_ON, BattleResultsRewardsHeroesRect(), popup_fade, true
    );
    BattleResultsDrawLeftButton(GUI_RESULTS_MAP, GUI_RESULTS_MAP_ON, BattleResultsRewardsMapRect(), popup_fade, true);
    if (p->pvp)
        BattleResultsDrawDuelButtons(p, popup_fade);
    else
        BattleResultsDrawContinueButton(BattleResultsRewardsContinueRect(), BattleResultsContinueLabel(p), popup_fade);
}

void BattleResultsFlowDraw(const BattleResultsFlow *flow, const Player *player, const Heroes *heroes, int squad_index) {
    switch (flow->stage) {
        case BATTLE_RESULTS_RENOWN_RANK:
            BattleResultsDrawRenownRank(flow);
            break;
        case BATTLE_RESULTS_PLAYER_LEVEL:
            BattleResultsDrawLevelUp(flow);
            break;
        case BATTLE_RESULTS_HERO_LEVEL:
            BattleResultsDrawHeroLevel(flow, heroes);
            break;
        case BATTLE_RESULTS_NODE_COMPLETION:
            BattleResultsDrawNodeCompletion(flow);
            break;
        case BATTLE_RESULTS_REWARDS:
            BattleResultsDrawRewards(flow, player, heroes, squad_index);
            break;
        case BATTLE_RESULTS_OFF:
        case BATTLE_RESULTS_DONE:
            break;
    }
}
