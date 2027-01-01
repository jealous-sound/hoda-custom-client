typedef enum {
    SCREEN_HOME,
    SCREEN_STORE,
    SCREEN_HEROES,
    SCREEN_RUNES,
    SCREEN_CONSUME,
    SCREEN_FORTIFY,
    SCREEN_GALLERY,
    SCREEN_QUESTS,
    SCREEN_MISSIONS,
    SCREEN_PVP_HUB,
    SCREEN_PVP_EVENT,
    SCREEN_GUILD,
    SCREEN_EXPEDITIONS,
    SCREEN_MAP,
    SCREEN_NEXUS,
    SCREEN_BATTLE
} Screen;

#define GAME_WISP_LOOP_CAPACITY 64
#define GAME_NEW_PLAYER_PATH "data/new_player.json"
#define GAME_NEW_PLAYER_ENV "HOD_NEW_PLAYER"
#define GAME_SKIP_TUTORIAL_ENV "HOD_SKIP_TUTORIAL"
#define GAME_TUTORIAL_INTRO_PATH "data/tutorial_intro.json"
#define GAME_TUTORIAL_INTRO_MAP "TUTORIAL_INTRO"
#define GAME_TUTORIAL_SEED_ATTEMPTS 1024
#define GAME_TUTORIAL_UNIT_MARKER_SIZE 80.0f

#define GAME_TUTORIAL_CAMPAIGN_MAPS 2
#define GAME_PVP_KIND_REVENGE "revenge"
#define GAME_PVP_MATCHMAKING -1
#define GAME_BATTLE_LOOT_WAIT_SECONDS 6.0f
#define GAME_NEXUS_ROSTERS_PATH "data/nexus_rosters.json"
#define GAME_BATTLE_LOOT_SPINNER_SECONDS 0.4f
#define GAME_BATTLE_LOOT_SPINNER_HEIGHT 0.12f

typedef struct {
    long long id;
    long long at;
    int side;
} GamePvpMatch;

typedef struct {
    bool event;
    int bot;
    bool next;
    int side;
    bool retry;
    bool from_leaderboard;
    Screen screen;
    Screen return_screen;
} GamePvpMatchRequest;

typedef struct {
    int index;
    unsigned serial;
    unsigned frame;
} GameWispLoop;

typedef struct {
    bool open;
    bool armed;
    const char *title_key;
    const char *message_key;
} GameNotice;

#define GAME_POPUP_FADE_TIME 0.2f

typedef enum {
    GAME_POPUP_STORE,
    GAME_POPUP_QUESTS,
    GAME_POPUP_GOALS,
    GAME_POPUP_EXPEDITIONS,
    GAME_POPUP_PVP_HUB,
    GAME_POPUP_PVP_EVENT,
    GAME_POPUP_GUILD,
    GAME_POPUP_GALLERY,
    GAME_POPUP_RESOURCE,
    GAME_POPUP_OPTIONS,
    GAME_POPUP_PROFILE,
    GAME_POPUP_RENOWN,
    GAME_POPUP_COUNT,
} GamePopup;

typedef struct {
    Screen screen;
    Screen screen_drawn;
    UiFadeIn popup_fades[GAME_POPUP_COUNT];
    Player player;
    Hud hud;
    HomeUI home_ui;
    HomeBackground scene;
    HeroesBackground heroes_scene;
    SquadFactionBonus faction_bonus;
    Battle battle;
    BattleUi battle_ui;
    BattlePlay battle_play;
    MusicPlayer music;
    Heroes heroes;
    RunesScreen runes;
    MissionsScreen missions;
    ConsumeScreen consume;
    FortifyScreen fortify;
    Character consume_shown_target;
    ConsumeAttackClip consume_attack_pending;
    GameWispLoop wisp_loops[GAME_WISP_LOOP_CAPACITY];
    int wisp_loop_count;
    unsigned wisp_frame;
    Gallery gallery;
    Store store;
    Screen store_return_screen;
    Quests quests;
    News news;
    Campaign map;
    Nexus nexus;
    NexusRecap nexus_recap;
    EnergyDialog energy_dialog;
    EnergyDialog stamina_dialog;
    bool stamina_dialog_top;
    OptionsPopup options;
    ProfilePopup profile;
    RenownView renown_view;
    bool account_changed;
    bool restart_requested;
    bool quit_requested;
    bool update_buttons_ready;
    Texture2D update_picture;
    Texture2D update_bar_track;
    Texture2D update_bar_fill;
    Button update_quit;
    Button update_download;

    PvpHub pvp_hub;
    ExpeditionsView expeditions;
    PvpEventView pvp_event_view;
    Guild guild;
    GuildView guild_view;
    GuildNoticePopup guild_notice;
    PvpRuleNotice pvp_rule_notice;
    GuildNoticePopup pvp_notice;
    MaintenanceNotice maintenance;
    bool battle_is_pvp;
    bool battle_is_boss;
    bool pvp_event;
    bool pvp_can_next;
    int pvp_revenge_index;
    long long pvp_revenge_at;
    PvpOpponent pvp_opponent;
    GamePvpMatch pvp_match;
    int pvp_retries;
    int pvp_trophy_change;
    int pvp_banner_change;
    long long pvp_banner_change_cycle;
    bool pvp_match_waiting;
    bool pvp_rival_waiting;
    bool pvp_rival_event;
    Screen pvp_rival_screen;
    GamePvpMatchRequest pvp_match_request;
    Screen pvp_return_screen;

    bool battle_is_nexus;
    int battle_map_index;
    int battle_node_index;
    int battle_squad_index;
    int battle_energy_cost;
    bool battle_energy_spent;
    bool battle_nexus_revived;
    bool battle_outcome_committed;
    bool battle_start_waiting;
    bool battle_start_dropped;
    bool settled_battle_unseen;
    long long battle_server_id;
    bool nexus_award_waiting;
    int nexus_award_potions;
    BattleRewardResult battle_reward;
    BattleResultsFlow battle_results;
    bool battle_results_queued;
    float battle_loot_wait;
    bool battle_end_announced;
    bool map_fx_shown;
    bool battle_back_continue;
    GameNotice notice;

    Tutorial tutorial;
    float tutorial_aura_wait;
    bool tutorial_init_signal;
    bool battle_is_intro;
    Player intro_player;
    NamePrompt name_prompt;
    LevelPacePrompt level_pace_prompt;
} Game;

static bool GameBattleSelectionValid(const Game *g) {
    if (g->battle_map_index < 0 || g->battle_map_index >= g->map.map_count) return false;
    const CampaignMap *map = &g->map.maps[g->battle_map_index];
    return g->battle_node_index >= 0 && g->battle_node_index < map->node_count;
}

static void GameClearBattleOutcome(Game *g) {
    g->battle_outcome_committed = false;
    g->battle_reward = (BattleRewardResult){0};
    g->battle_results_queued = false;
    g->battle_loot_wait = 0.0f;
}

static void GameEnterSelectedBattle(Game *g) {
    if (!GameBattleSelectionValid(g)) {
        TraceLog(
            LOG_ERROR, "Battle: invalid saved selection map=%d node=%d", g->battle_map_index, g->battle_node_index
        );
        return;
    }

    g->battle_is_nexus = false;
    CampaignMap *map = &g->map.maps[g->battle_map_index];
    CampaignNode *node = &map->nodes[g->battle_node_index];
    int step = g->battle_node_index + 1;
    BattleArenaUse(&g->battle.arena, BattleArenaPick());
    BattleEnterNode(&g->battle, &g->player, map->id, step);
    BattleUiEnterNode(&g->battle_ui, &g->player, &g->battle.enemy_roster, node, map->id, step);

    int wins = g->player.campaign_progress.node_completions[g->battle_map_index][g->battle_node_index];
    bool boss = g->battle_node_index == CampaignBossNodeIndex(&g->map, g->battle_map_index);
    BattleUiSetNodeWins(&g->battle_ui, wins);
    BattleUiSetNewMapOnWin(&g->battle_ui, boss && wins == 0 && g->battle_map_index + 1 < g->map.map_count);
    g->battle_squad_index = g->player.current_squad;
    g->battle_energy_cost =
        CampaignNodeEnergyCost(&g->map, &g->player.campaign_progress, g->battle_map_index, g->battle_node_index);
    BattleUiSetEnergyCost(&g->battle_ui, g->battle_energy_cost);
}

static bool GameBattleIsGauntlet(const Game *g) {
    return g->battle_is_nexus && NexusEventIsGauntlet(g->nexus.active_event);
}

static const char *GameNexusNodeEnvironment(const NexusDifficulty *difficulty, int step) {
    const GauntletNode *node = GauntletNodeAt(GauntletMapFind(difficulty->id), step);
    return node ? node->battle_environment : difficulty->battle_environment;
}

static void GameEnterSelectedNexusBattle(Game *g) {
    const NexusEvent *event = NexusEventAt(&g->nexus, g->nexus.active_event);
    const NexusDifficulty *difficulty = NexusActiveDifficulty(&g->nexus);
    if (!event || !difficulty) {
        TraceLog(LOG_ERROR, "Nexus: no map selected for battle");
        return;
    }
    g->battle_is_nexus = true;
    int step = g->battle_node_index + 1;
    const char *rosters = GameBattleIsGauntlet(g) ? GAUNTLET_ROSTERS_PATH : GAME_NEXUS_ROSTERS_PATH;
    BattleArenaUse(&g->battle.arena, BattleArenaForEnvironment(GameNexusNodeEnvironment(difficulty, step)));
    BattleEnterNodeFrom(&g->battle, &g->player, rosters, difficulty->id, step);
    g->battle.enemy_roster.game_changer = NexusEventGameChanger(&g->nexus, g->nexus.active_event);
    BattleUiEnterNexusNode(
        &g->battle_ui,
        &g->player,
        &g->battle.enemy_roster,
        event,
        difficulty,
        step,
        NexusSelectedEnergyCost(&g->nexus, &g->player)
    );
    BattleUiSetNewMapOnWin(&g->battle_ui, false);
    g->battle_squad_index = g->player.current_squad;
}

static bool GameEnterGuildBoss(Game *g) {
    const GuildBoss *boss = &g->guild.boss;
    const GuildBossDef *def = boss->ready ? GuildBossAt(boss->boss) : NULL;
    if (!def || !ServerActionsActive()) return false;
    BattleArenaUse(&g->battle.arena, BattleArenaPick());
    if (!BattleEnterGuildBoss(&g->battle, &g->player, def)) return false;
    BattleUiEnterGuildBoss(
        &g->battle_ui,
        &g->player,
        &g->battle.enemy_roster,
        GuildBossFightOf(boss),
        boss->attacks_left,
        boss->attacks_per_day
    );
    g->battle_is_boss = true;
    g->battle_is_pvp = false;
    g->battle_is_nexus = false;
    g->pvp_event = false;
    g->battle_squad_index = g->player.current_squad;
    g->battle_energy_cost = 0;
    g->battle_energy_spent = false;
    GameClearBattleOutcome(g);
    g->screen = SCREEN_BATTLE;
    return true;
}

static void GameEnterPvpOpponent(Game *g) {
    long long now = ServerNow();
    BattleArenaUse(&g->battle.arena, BattleArenaPick());
    BattleEnterPvp(&g->battle, &g->player, &g->pvp_opponent);
    if (g->pvp_event) g->battle.enemy_roster.game_changer = &PvpEventForCycle(PvpEventCycle(g->pvp_match.at))->changer;
    int nexts = g->pvp_can_next ? PvpNextsRemaining(&g->player.pvp, now) : -1;
    BattleUiEnterPvp(
        &g->battle_ui, &g->player, &g->battle.enemy_roster, &g->pvp_opponent, PVP_STAMINA_COST, nexts, g->pvp_event
    );
    g->battle_is_pvp = true;
    g->battle_is_boss = false;
    g->battle_is_nexus = false;
    g->battle_squad_index = g->player.current_squad;
    g->battle_energy_cost = PVP_STAMINA_COST;
    g->battle_energy_spent = false;
    GameClearBattleOutcome(g);
    g->screen = SCREEN_BATTLE;
}

static void GameTakePvpMatch(Game *g, PvpOpponent opponent, GamePvpMatch match, const GamePvpMatchRequest *request) {
    g->pvp_event = request->event;
    g->pvp_match = match;
    g->pvp_opponent = opponent;
    g->pvp_opponent.from_leaderboard =
        request->retry ? request->from_leaderboard : request->bot != GAME_PVP_MATCHMAKING;
    g->pvp_retries = request->retry ? g->pvp_retries + 1 : 0;
    g->pvp_can_next = request->bot == GAME_PVP_MATCHMAKING;
    g->pvp_revenge_index = -1;
    g->pvp_revenge_at = 0;
    g->pvp_return_screen = request->return_screen;
}

static void GameEnterMatchedPvp(Game *g, PvpOpponent opponent, GamePvpMatch match, const GamePvpMatchRequest *request) {
    GameTakePvpMatch(g, opponent, match, request);
    GameEnterPvpOpponent(g);
}

static PvpOpponent GameLocalOpponent(const Game *g, const GamePvpMatchRequest *request, long long now) {
    if (request->retry) return PvpOpponentRematch(g->pvp_opponent, g->player.pvp.trophies);
    unsigned seed = (unsigned)GetRandomValue(1, 0x7FFFFFFF);
    const PlayerPvp *pvp = &g->player.pvp;
    int level = PlayerPvpLevel(&g->player);
    if (request->event && request->bot != GAME_PVP_MATCHMAKING)
        return PvpEventOpponentFromBot(request->bot, level, pvp->trophies, now, request->side, seed);
    if (request->bot != GAME_PVP_MATCHMAKING)
        return PvpOpponentFromBot(request->bot, level, pvp->trophies, PvpDay(now), seed);
    if (request->event)
        return PvpEventOpponentGenerate(level, pvp->trophies, pvp->event.banners, now, request->side, seed);
    return PvpOpponentGenerate(level, pvp->trophies, PvpDay(now), seed);
}

static const PvpEvent *GameCurrentPvpEvent(void) {
    return PvpEventForCycle(PvpEventCycle(ServerNow()));
}

static bool GamePvpMatchTakesPlayers(const GamePvpMatchRequest *request) {
    return !request->event && request->bot == GAME_PVP_MATCHMAKING;
}

static cJSON *GamePvpMatchFields(const GamePvpMatchRequest *request) {
    cJSON *fields = ServerActionCreate("pvp_match");
    if (!fields) return NULL;
    cJSON_AddBoolToObject(fields, "event", request->event);
    if (request->bot != GAME_PVP_MATCHMAKING) cJSON_AddNumberToObject(fields, "bot", request->bot);
    if (request->next) cJSON_AddBoolToObject(fields, "next", true);
    if (request->retry) cJSON_AddBoolToObject(fields, "retry", true);
    if (GamePvpMatchTakesPlayers(request)) cJSON_AddBoolToObject(fields, "players", true);
    if (request->event && GameCurrentPvpEvent()->rules.side_count > 0)
        cJSON_AddNumberToObject(fields, "side", request->side);
    return fields;
}

static bool GamePvpEventSquadEnters(Game *g, const PvpEvent *event, int side, bool matched) {
    int squad = g->player.current_squad;
    PvpSquadVerdict verdict = PvpEventJudgeSquad(event, &g->player, squad, side);
    if (verdict.kind == PVP_SQUAD_ALLOWED || verdict.kind == PVP_SQUAD_EMPTY) return true;
    PvpRuleNoticeShow(&g->pvp_rule_notice, event, &g->player, squad, verdict, matched);
    return false;
}

static int GamePvpEventSide(const Game *g, const PvpEvent *event) {
    return PvpEventJudgeSquad(event, &g->player, g->player.current_squad, PVP_RULE_ANY_SIDE).side;
}

static bool GameBattlesOnServer(const Game *g);

static bool GameBattleHeld(const Game *g) {
    return GameBattlesOnServer(g) && MaintenanceNoticeHoldsBattles(&g->maintenance);
}

static void GameExplainHeldBattle(Game *g) {
    if (GameBattleHeld(g)) MaintenanceNoticeExplain(&g->maintenance);
}

static void GameRequestPvpMatch(Game *g, GamePvpMatchRequest request) {
    if (!GameBattlesOnServer(g)) {
        long long now = ServerNow();
        GamePvpMatch match = {.at = now, .side = request.side};
        GameEnterMatchedPvp(g, GameLocalOpponent(g, &request, now), match, &request);
        return;
    }
    cJSON *fields = GamePvpMatchFields(&request);
    if (!fields) return;
    g->pvp_match_waiting = true;
    g->pvp_match_request = request;
    ServerActionSubmitTagged(fields, SERVER_REPLY_PVP_MATCH);
}

static void GameMatchPvp(Game *g, bool event, int bot, bool next, Screen return_screen) {
    if (g->pvp_match_waiting) return;
    if (event && !GamePvpEventSquadEnters(g, GameCurrentPvpEvent(), PVP_RULE_ANY_SIDE, false)) return;
    GamePvpMatchRequest request = {
        .event = event,
        .bot = bot,
        .next = next,
        .side = event ? GamePvpEventSide(g, GameCurrentPvpEvent()) : 0,
        .screen = g->screen,
        .return_screen = return_screen
    };
    GameRequestPvpMatch(g, request);
}

static void GameExitBattleTo(Game *g, Screen destination);
static bool GameResourceDialogOpen(const Game *g);
static void GameOpenConsume(Game *g);

static long long GameJsonWhole(const cJSON *object, const char *key) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, key);
    return cJSON_IsNumber(item) ? (long long)item->valuedouble : 0;
}

static PvpOpponent GameOpponentFromDuel(const GuildDuel *d, int player_trophies, unsigned seed) {
    PvpOpponent opponent = PvpOpponentFromDuel(d->id, d->name, d->level, d->trophies, player_trophies, seed);
    for (int i = 0; i < d->unit_count; i++) {
        const GuildDuelUnit *unit = &d->units[i];
        const BattleHeroBuild *build = d->hero_builds ? &unit->build : NULL;
        PvpOpponentAddDuelUnit(&opponent, unit->slot, unit->id, TierFromString(unit->tier), unit->level, build);
    }
    for (int i = 0; i < d->rune_count; i++) PvpOpponentAddDuelRune(&opponent, d->runes[i]);
    opponent.banners = d->banners;
    opponent.renown = d->renown;
    opponent.duel_renown_rank = d->renown_rank;
    opponent.duel_vault_tier = d->vault_tier;
    return opponent;
}

static bool GameMatchedOpponent(const cJSON *granted, int player_trophies, PvpOpponent *out) {
    const cJSON *match = cJSON_GetObjectItemCaseSensitive(granted, "match");
    const cJSON *rival = cJSON_GetObjectItemCaseSensitive(granted, "rival");
    if (!rival) return PvpOpponentFromServerMatch(match, player_trophies, out);
    GuildDuel defence;
    GuildDuelLoad(&defence, rival);
    *out = GameOpponentFromDuel(&defence, player_trophies, (unsigned)GameJsonWhole(match, "seed"));
    return defence.id[0] && defence.unit_count > 0;
}

static void GamePollPvpMatch(Game *g) {
    cJSON *reply = NULL;
    if (!g->pvp_match_waiting || !ServerActionsTakeSettledReply(SERVER_REPLY_PVP_MATCH, &reply)) return;
    g->pvp_match_waiting = false;
    const GamePvpMatchRequest *request = &g->pvp_match_request;
    const cJSON *granted = cJSON_GetObjectItemCaseSensitive(reply, "granted");
    const cJSON *match = cJSON_GetObjectItemCaseSensitive(granted, "match");
    PvpOpponent opponent;
    GamePvpMatch issued = {.id = GameJsonWhole(match, "id"), .at = GameJsonWhole(match, "at"), .side = request->side};
    bool matched = issued.id > 0 && GameMatchedOpponent(granted, g->player.pvp.trophies, &opponent);
    if (matched && request->event && !opponent.duel) opponent.banners = PvpEventBotStanding(opponent.bot, issued.at);
    if (!matched) {
        TraceLog(LOG_WARNING, "Server: no PvP opponent was matched");
        GameExplainHeldBattle(g);
    }
    if (g->screen == request->screen && matched) {
        GameEnterMatchedPvp(g, opponent, issued, request);
    } else if (g->screen == SCREEN_BATTLE && request->screen == SCREEN_BATTLE && !request->next) {
        GameExitBattleTo(g, request->return_screen);
    }
    cJSON_Delete(reply);
}

static bool GamePvpNextSquadEnters(Game *g) {
    return !g->pvp_event || GamePvpEventSquadEnters(g, GameCurrentPvpEvent(), PVP_RULE_ANY_SIDE, false);
}

static bool GameBattleSquadEnters(Game *g) {
    if (!g->battle_is_pvp || !g->pvp_event) return true;
    const PvpEvent *event = PvpEventForCycle(PvpEventCycle(g->pvp_match.at));
    int side = event->rules.side_count > 0 ? g->pvp_match.side : PVP_RULE_ANY_SIDE;
    return GamePvpEventSquadEnters(g, event, side, true);
}

static void
GameEnterFixedPvpBattle(Game *g, PvpOpponent opponent, int revenge_index, bool event, Screen return_screen) {
    g->pvp_event = event;
    g->pvp_match = (GamePvpMatch){.at = ServerNow(), .side = PVP_RULE_ANY_SIDE};
    g->pvp_opponent = opponent;
    g->pvp_can_next = false;
    g->pvp_retries = 0;
    g->pvp_revenge_index = revenge_index;
    g->pvp_revenge_at =
        revenge_index >= 0 && revenge_index < g->player.pvp.history_count ? g->player.pvp.history[revenge_index].at : 0;
    g->pvp_return_screen = return_screen;
    GameEnterPvpOpponent(g);
}

static PlayerCampaignAnimation
GamePendingCampaignAnimation(const Campaign *campaign, const BattleRewardResult *reward) {
    PlayerCampaignAnimation animation = {0};
    if (!campaign || !reward || !reward->resolved || !reward->won || reward->grind ||
        (!reward->first_win && !reward->mastered) || reward->map_index < 0 ||
        reward->map_index >= campaign->map_count || reward->node_index < 0 ||
        reward->node_index >= campaign->maps[reward->map_index].node_count - 1)
        return animation;

    animation.active = true;
    animation.unlock_next =
        reward->first_win && !(reward->wins_to_master > 0 && reward->completions_post >= reward->wins_to_master);
    animation.from_map = reward->map_index;
    animation.from_node = reward->node_index;
    animation.to_map = reward->next_map_index;
    animation.to_node = reward->mastered ? reward->node_index + 1 : reward->next_node_index;
    return animation;
}

static PvpOpponent GameDuelOpponent(const Game *g) {
    unsigned seed = (unsigned)GetRandomValue(1, 0x7FFFFFFF);
    return GameOpponentFromDuel(&g->guild.duel, g->player.pvp.trophies, seed);
}

static void GameDrawPvpNotice(Game *g, bool resource_modal) {
    UiSetInputBlocked(resource_modal);
    if (!resource_modal) GuildNoticePopupDrawIfOpen(&g->pvp_notice);
}

static bool GameExplainAttackCooldown(Game *g, const char *id, bool event) {
    long long left = PvpAttackCooldownLeft(&g->player.pvp, id, ServerNow());
    if (left <= 0) return false;
    char message[GUILD_MESSAGE_CAP];
    const char *key = event ? "PVPEVENTINFO_DOUBLE_TAP_MESSAGE" : "LEADERBOARD_DOUBLE_TAP_MESSAGE";
    GoalsCooldownMessage(message, sizeof(message), key, left);
    GuildNoticePopupShow(&g->pvp_notice, "", message);
    return true;
}

static void GameEnterDuel(Game *g, bool event, Screen return_screen) {
    PvpOpponent opponent = GameDuelOpponent(g);
    if (GameExplainAttackCooldown(g, opponent.duel_id, event)) return;
    GameEnterFixedPvpBattle(g, opponent, -1, event, return_screen);
}

static void GameChallengePlayer(Game *g, const char *id, bool event) {
    if (!id[0] || g->pvp_rival_waiting || GameExplainAttackCooldown(g, id, event)) return;
    GuildRequestRival(&g->guild, id, event);
    g->pvp_rival_waiting = true;
    g->pvp_rival_event = event;
    g->pvp_rival_screen = g->screen;
}

static void GameChallengeRival(Game *g, int rival) {
    const PvpLadderPlayer *player = PvpLadderPlayerAt(&pvp_ladder, rival);
    if (player) GameChallengePlayer(g, player->id, false);
}

static void GamePollRival(Game *g) {
    if (!g->pvp_rival_waiting) return;
    GuildRivalState rival = GuildTakeRival(&g->guild);
    if (rival == GUILD_RIVAL_WAITING) return;
    g->pvp_rival_waiting = false;
    if (rival != GUILD_RIVAL_READY) {
        TraceLog(LOG_WARNING, "Server: the ladder rival has no squad to fight");
    } else if (g->screen == g->pvp_rival_screen) {
        GameEnterDuel(g, g->pvp_rival_event, g->pvp_rival_screen);
    }
}

static GoalsGuildAward GameGuildAward(const Game *g) {
    const GuildOnslaught *o = &g->guild.previous;
    return (GoalsGuildAward){
        .shown = o->ready && o->finished && o->award_rank > 0,
        .cycle = o->cycle,
        .rank = o->award_rank,
        .claimed = o->claimed,
        .pending = GuildClaimPending(&g->guild),
    };
}

static GoalsBossChests GameBossChests(const Game *g) {
    const GuildBossClaimable *claim = GuildBossNextClaim(&g->guild);
    if (!claim) return (GoalsBossChests){0};
    return (GoalsBossChests){
        .shown = true,
        .boss = claim->boss,
        .rewards = claim->milestones + claim->chests,
        .reward = GuildBossClaimableReward(claim),
        .pending = GuildBossClaimPending(&g->guild),
    };
}

static int GameGuildAwardBadge(const Game *g) {
    GoalsGuildAward award = GameGuildAward(g);
    return (award.shown && !award.claimed) + (GuildBossNextClaim(&g->guild) != NULL);
}

static GoalsTab GameGoalsHomeTab(const Game *g) {
    if (GameGuildAwardBadge(g)) return GOALS_TAB_EVENTS;
    bool daily = TimedQuestsUnlocked(g->player.level) || VaultInterestWaiting(&g->player.vault, ServerNow());
    return daily ? GOALS_TAB_DAILY : GOALS_TAB_MISSIONS;
}

static bool GameBattleLootPending(const Game *g) {
    return g->battle_reward.challenge_drop.pending || g->battle_reward.gauntlet_loot_pending;
}

static void GameSubmitBattle(const Game *g, bool won) {
    cJSON *fields = ServerActionCreate("battle");
    if (!fields) return;
    cJSON_AddNumberToObject(fields, "battle_id", (double)g->battle_server_id);
    cJSON_AddBoolToObject(fields, "won", won);
    cJSON_AddNumberToObject(fields, "crit_gold", BattlePlayCriticalGold(&g->battle_play));
    ServerActionSubmitTagged(fields, GameBattleLootPending(g) ? SERVER_REPLY_BATTLE_RESULT : SERVER_REPLY_NONE);
}

static const CampaignNode *GameBattleCampaignNode(const Game *g) {
    if (g->battle_is_nexus || g->battle_is_pvp || g->battle_is_boss || !GameBattleSelectionValid(g)) return NULL;
    return &g->map.maps[g->battle_map_index].nodes[g->battle_node_index];
}

static void GameDiscardBattleLootReply(void) {
    cJSON *stale = NULL;
    if (ServerActionsTakeSettledReply(SERVER_REPLY_BATTLE_RESULT, &stale)) cJSON_Delete(stale);
}

static void GameResolveChallengeDrop(Game *g) {
    const CampaignNode *node = GameBattleCampaignNode(g);
    GameDiscardBattleLootReply();
    if (ServerActionsActive())
        g->battle_reward.challenge_drop.pending = CampaignChallengeDropDue(&g->battle_reward, node);
    else
        CampaignAwardChallengeDrop(&g->player, node, &g->battle_reward, RuneNow());
}

static const GauntletNode *GameGauntletBattleNode(const Game *g) {
    const NexusDifficulty *difficulty = NexusActiveDifficulty(&g->nexus);
    return difficulty ? GauntletNodeAt(GauntletMapFind(difficulty->id), g->battle_node_index + 1) : NULL;
}

static void GamePollBattleLoot(Game *g) {
    BattleRewardResult *reward = &g->battle_reward;
    cJSON *reply = NULL;
    if (!GameBattleLootPending(g) || !ServerActionsTakeSettledReply(SERVER_REPLY_BATTLE_RESULT, &reply)) return;
    if (reward->gauntlet_loot_pending) {
        PvpPayout loot = GauntletPayoutFromReply(GameGauntletBattleNode(g), reply);
        GauntletResultAddLoot(reward, &loot);
        reward->gauntlet_loot_pending = false;
    } else {
        const CampaignNode *node = GameBattleCampaignNode(g);
        reward->challenge_drop = ChallengeDropAwardFromReply(node ? node->drops : NULL, reply);
    }
    cJSON_Delete(reply);
}

static bool GameBattleLootSettled(Game *g, float dt) {
    if (!GameBattleLootPending(g)) return true;
    g->battle_loot_wait += dt;
    if (g->battle_loot_wait < GAME_BATTLE_LOOT_WAIT_SECONDS) return false;
    TraceLog(LOG_WARNING, "Battle: no server reply for the loot, showing results without it");
    g->battle_reward.challenge_drop = (ChallengeDropAward){0};
    g->battle_reward.gauntlet_loot_pending = false;
    return true;
}

static void GameDrawBattleLootWait(const Game *g) {
    if (!g->battle_results_queued || g->battle_loot_wait < GAME_BATTLE_LOOT_SPINNER_SECONDS) return;
    Rectangle box = LoadingIndicatorBox(UiRoot(), 0.5f, 0.5f, GAME_BATTLE_LOOT_SPINNER_HEIGHT);
    LoadingIndicatorDraw(GuiTex(GUI_LOADING_RING), box);
}

static void GameAddPvpOpponent(cJSON *fields, const Game *g) {
    const PvpOpponent *o = &g->pvp_opponent;
    cJSON_AddBoolToObject(fields, "event", g->pvp_event);
    if (o->duel && o->from_leaderboard && g->pvp_match.id <= 0) {
        cJSON_AddStringToObject(fields, "duel", o->duel_id);
        return;
    }
    if (g->pvp_revenge_at <= 0) {
        cJSON_AddNumberToObject(fields, "match", (double)g->pvp_match.id);
        return;
    }
    cJSON_AddNumberToObject(fields, "revenge_at", (double)g->pvp_revenge_at);
    cJSON *opponent = cJSON_AddObjectToObject(fields, "opponent");
    if (!opponent) return;
    cJSON_AddStringToObject(opponent, "kind", GAME_PVP_KIND_REVENGE);
    cJSON_AddNumberToObject(opponent, "seed", o->seed);
}

static void GameAddActiveRuneIds(cJSON *fields, const Player *player) {
    cJSON *ids = cJSON_AddArrayToObject(fields, "rune_ids");
    long long now = RuneNow();
    for (int slot = 0; ids && slot < RUNE_SLOT_COUNT; slot++) {
        const PlayerRune *rune = RuneInSlot(&player->runes, player->current_squad, slot);
        if (rune && !RuneIsExpired(rune, now)) cJSON_AddItemToArray(ids, cJSON_CreateNumber((double)rune->uuid));
    }
}

static cJSON *GameBattleStartFields(const Game *g) {
    cJSON *fields = ServerActionCreate("battle_start");
    if (!fields) return NULL;
    if (g->battle_is_boss) {
        cJSON_AddStringToObject(fields, "mode", GUILD_BOSS_MODE);
    } else if (g->battle_is_pvp) {
        cJSON_AddStringToObject(fields, "mode", "pvp");
        GameAddPvpOpponent(fields, g);
    } else if (GameBattleIsGauntlet(g)) {
        const NexusDifficulty *map = NexusActiveDifficulty(&g->nexus);
        cJSON_AddStringToObject(fields, "mode", "gauntlet");
        cJSON_AddStringToObject(fields, "gauntlet", map ? map->id : "");
        cJSON_AddNumberToObject(fields, "step", g->battle_node_index + 1);
    } else if (g->battle_is_nexus) {
        cJSON_AddStringToObject(fields, "mode", "nexus");
        cJSON_AddNumberToObject(fields, "step", g->battle_node_index + 1);
        cJSON_AddBoolToObject(fields, "revive", g->battle_nexus_revived);
    } else {
        cJSON_AddStringToObject(fields, "mode", "campaign");
        cJSON_AddNumberToObject(fields, "map", g->battle_map_index);
        cJSON_AddNumberToObject(fields, "node", g->battle_node_index);
        if (TutorialActive(&g->tutorial) && g->battle_map_index < GAME_TUTORIAL_CAMPAIGN_MAPS)
            cJSON_AddStringToObject(
                fields, "tutorial_outcome", TutorialWantsVictory(&g->tutorial) ? "victory" : "defeat"
            );
    }
    cJSON_AddItemToObject(fields, "squad", BattleReplayPlayerJson(&g->player));
    GameAddActiveRuneIds(fields, &g->player);
    cJSON_AddItemToObject(fields, "enemy", BattleReplayRosterJson(&g->battle.enemy_roster, false));
    cJSON_AddItemToObject(fields, "changer", BattleReplayChangerJson(g->battle.enemy_roster.game_changer));
    return fields;
}

static void GameSubmitSimpleAction(const char *action) {
    ServerActionSubmit(ServerActionCreate(action));
}

static void GameSubmitTutorialReward(const char *reward) {
    cJSON *fields = ServerActionCreate("tutorial_reward");
    if (fields) cJSON_AddStringToObject(fields, "reward", reward);
    ServerActionSubmit(fields);
}

static void GameRefreshSquadCards(Game *g) {
    const BattleSquadLeveling *leveling = &g->battle_reward.squad_leveling;
    for (int i = 0; i < leveling->count; i++) {
        int roster_index = leveling->heroes[i].roster_index;
        if (roster_index < g->heroes.card_count) HeroesRebuildCard(&g->heroes, &g->player, roster_index);
    }
}

static void GameResolveGauntletBattle(Game *g, bool won) {
    const NexusDifficulty *map = NexusActiveDifficulty(&g->nexus);
    int step = g->battle_node_index + 1;
    GameDiscardBattleLootReply();
    g->battle_reward = GauntletResolveBattle(
        &g->player,
        GauntletMapFind(map ? map->id : NULL),
        step,
        won,
        BattlePlayCriticalGold(&g->battle_play),
        ServerActionsActive() ? GAUNTLET_LOOT_FROM_SERVER : GAUNTLET_LOOT_ROLLED_HERE
    );
    if (!won || !g->battle_reward.resolved) return;
    g->nexus.gauntlet_won_step = step;
    if (!g->battle_reward.advanced) NexusBeginGauntletCompletion(&g->nexus, g->nexus.active_difficulty);
    if (!HeroesSyncRoster(&g->heroes, &g->player)) TraceLog(LOG_FATAL, "Gauntlet: won heroes cannot sync to Heroes");
}

static void GameRememberStandingChange(Game *g) {
    if (!g->pvp_event) {
        g->pvp_trophy_change = g->battle_reward.trophy_delta;
        return;
    }
    g->pvp_banner_change = g->battle_reward.banner_delta;
    g->pvp_banner_change_cycle = g->player.pvp.event.cycle;
}

static void GameCommitBattleOutcome(Game *g, bool won) {
    if (g->battle_outcome_committed || g->battle_is_intro) return;

    g->battle_outcome_committed = true;
    GalleryRecordBattle(&g->player.gallery, &g->battle.enemy_roster, &g->battle_play.sim);
    int crits = BattlePlayCriticalGold(&g->battle_play) / BP_CRIT_GOLD_REWARD;
    bool challenge = GameBattleCampaignNode(g) && GameBattleCampaignNode(g)->grind;
    MissionsRecordBattle(&g->player, &g->battle_play.sim, crits, challenge, ServerNow());
    TimedQuestsRecordBattle(
        &g->player.timed_quests,
        g->battle_is_pvp     ? TIMED_QUEST_BATTLE_PVP
        : g->battle_is_nexus ? TIMED_QUEST_BATTLE_NEXUS
                             : TIMED_QUEST_BATTLE_CAMPAIGN,
        won && !g->battle_is_boss,
        crits,
        MissionsBattleFacts(&g->battle_play.sim).faction_hit,
        ServerNow()
    );
    if (g->battle_is_boss) {
        g->battle_reward = (BattleRewardResult){.won = won};
        MissionsSync(&g->player, &g->map);
        ProgressionSave(&g->player);
        GameSubmitBattle(g, won);
        return;
    }
    if (g->battle_is_pvp) {
        g->battle_reward = PvpResolveBattle(
            &g->player,
            &g->pvp_opponent,
            won,
            g->pvp_revenge_index,
            BattlePlayCriticalGold(&g->battle_play),
            ServerNow(),
            g->pvp_event
        );
        g->pvp_revenge_index = -1;
        GameRememberStandingChange(g);
        if (g->pvp_event) MissionsRecordEventBattle(&g->player, &g->battle_play.sim, g->battle_reward.banner_delta);
        GameRefreshSquadCards(g);
        MissionsSync(&g->player, &g->map);
        ProgressionSave(&g->player);
        GameSubmitBattle(g, won);
        return;
    }
    if (GameBattleIsGauntlet(g)) {
        GameResolveGauntletBattle(g, won);
        GameRefreshSquadCards(g);
        MissionsSync(&g->player, &g->map);
        ProgressionSave(&g->player);
        GameSubmitBattle(g, won);
        return;
    }
    if (g->battle_is_nexus) {
        PlayerNexusRun *run = &g->player.nexus_run;
        int from_step = g->battle_node_index + 1;
        NexusRememberLoot(&g->nexus, run);
        g->battle_reward =
            NexusResolveBattle(&g->player, &g->nexus, from_step, won, BattlePlayCriticalGold(&g->battle_play));
        run->pending_animation = won;
        run->pending_from_step = from_step;
        run->pending_to_step = run->current_node_step;
        GameRefreshSquadCards(g);
        MissionsSync(&g->player, &g->map);
        ProgressionSave(&g->player);
        GameSubmitBattle(g, won);
        g->battle_nexus_revived = false;
        return;
    }
    g->battle_reward = CampaignResolveBattle(
        &g->player, &g->map, g->battle_map_index, g->battle_node_index, won, BattlePlayCriticalGold(&g->battle_play)
    );
    GameResolveChallengeDrop(g);
    g->player.campaign_progress.pending_animation = GamePendingCampaignAnimation(&g->map, &g->battle_reward);
    GameRefreshSquadCards(g);
    MissionsSync(&g->player, &g->map);
    ProgressionSave(&g->player);
    GameSubmitBattle(g, won);
}

static void GameStageLevelUpHero(Game *g) {
    const BattleHeroLeveling *hero = BattleResultsFlowLevelUpHero(&g->battle_results);
    if (hero && hero->roster_index < g->player.roster_count)
        BattleLevelUpStageShow(&g->battle, hero->slot, CharacterShownRarity(&g->player.roster[hero->roster_index]));
    else
        BattleLevelUpStageHide(&g->battle);
}

static BattleResultsPresentation GameBattleResultsSnapshot(const Game *g) {
    MissionBattleFacts facts = MissionsBattleFacts(&g->battle_play.sim);
    GuildBossFight boss_fight = GuildBossFightOf(&g->guild.boss);
    long long boss_hit = GuildBossHitDamage(&g->battle_play.sim, facts.damage);
    BattleResultsPresentation presentation = {
        .victory = g->battle_reward.won,
        .first_win = g->battle_reward.first_win,
        .mastered = g->battle_reward.mastered,
        .grind = g->battle_reward.grind,
        .completions_pre = g->battle_reward.completions_pre,
        .completions_post = g->battle_reward.completions_post,
        .wins_to_master = g->battle_reward.wins_to_master,
        .player_level_pre = g->battle_reward.player_level_pre,
        .player_level_post = g->battle_reward.player_level_post,
        .renown_rank_pre = g->battle_reward.renown_rank_pre,
        .renown_rank_post = g->battle_reward.renown_rank_post,
        .renown_gems = g->battle_reward.renown_gems_reward,
        .energy_max_delta = g->battle_reward.energy_max_post - g->battle_reward.energy_max_pre,
        .level_payout =
            ProgressionLevelPayout(&g->player, g->battle_reward.player_level_pre, g->battle_reward.player_level_post),
        .level_cap_title = PlayerHasLevelCapTitle(&g->player),
        .xp = g->battle_reward.xp_reward,
        .bonus_xp = g->battle_reward.bonus_xp_reward,
        .gold = g->battle_reward.gold_reward,
        .bonus_gold = ProgressionSaturatingAdd(g->battle_reward.crit_gold_reward, g->battle_reward.bonus_gold_reward),
        .completion_gold = g->battle_reward.default_gold_reward,
        .completion_mastery_gems = g->battle_reward.mastery_gems_reward,
        .gems = g->battle_reward.gems_reward,
        .escrowed = g->battle_is_nexus && !GameBattleIsGauntlet(g),
        .next_quest = GameBattleIsGauntlet(g),
        .pvp = g->battle_is_pvp,
        .retry_duel = g->battle_is_pvp && !g->battle_reward.won && g->pvp_retries < BATTLE_RESULTS_RETRY_DUEL_LIMIT,
        .trophy_delta = g->battle_reward.trophy_delta,
        .banner_delta = g->battle_reward.banner_delta,
        .event_payout = g->battle_reward.event_payout,
        .challenge_drop = g->battle_reward.challenge_drop,
        .squad = g->battle_reward.squad_leveling,
        .boss = g->battle_is_boss,
        .boss_levels_beaten = g->battle_is_boss ? GuildBossFightLevelsBeaten(&boss_fight, boss_hit) : 0,
        .boss_damage = boss_hit,
        .boss_level = GuildBossLevelAfter(&boss_fight, boss_hit),
        .boss_week_damage = g->guild.boss.damage + boss_hit,
    };
    if (g->battle_is_pvp)
        StrCopy(presentation.opponent, sizeof(presentation.opponent), PvpOpponentName(&g->pvp_opponent));
    return presentation;
}

static void GameStartGauntletAnimation(Game *g) {
    int won_step = g->nexus.gauntlet_won_step;
    g->nexus.gauntlet_won_step = 0;
    if (won_step <= 0) return;
    NexusLaunchCoinFlight(&g->nexus, won_step - 1);
    if (!NexusCompletionActive(&g->nexus)) NexusBeginProgressionAnimation(&g->nexus, won_step, won_step + 1);
}

static void GameStartPendingNexusAnimation(Game *g) {
    if (NexusEventIsGauntlet(g->nexus.active_event)) {
        GameStartGauntletAnimation(g);
        return;
    }
    PlayerNexusRun *run = &g->player.nexus_run;
    if (!run->pending_animation) return;
    run->pending_animation = false;
    int from = run->pending_from_step, to = run->pending_to_step;
    ProgressionSave(&g->player);

    const NexusDifficulty *d = NexusActiveDifficulty(&g->nexus);
    if (!d || from < 1 || from > d->node_count || to < 1 || to > d->node_count) return;
    NexusLaunchLootFlight(&g->nexus, run, from - 1);
    if (from == to && run->nodes[from - 1].wins > 0 && from == d->node_count)
        NexusBeginCompletion(&g->nexus);
    else
        NexusBeginProgressionAnimation(&g->nexus, from, to);
}

NexusAward GameNexusAwardFromReply(const Player *player, const cJSON *reply, int potions) {
    NexusAward award = {.potions = potions};
    const cJSON *result = cJSON_GetObjectItemCaseSensitive(reply, "granted");
    const cJSON *gold = cJSON_GetObjectItemCaseSensitive(result, "gold");
    award.gold = cJSON_IsNumber(gold) ? gold->valueint : 0;
    const cJSON *granted = cJSON_GetObjectItemCaseSensitive(result, "granted");
    const cJSON *hero = NULL;
    cJSON_ArrayForEach(hero, cJSON_GetObjectItemCaseSensitive(granted, "heroes")) {
        uint64_t instance = (uint64_t)JsonFloat(hero, "instance_id");
        int index = -1;
        for (int r = 0; r < player->roster_count && index < 0; r++)
            if (player->roster[r].instance_id == instance) index = r;
        if (index >= 0) NexusAwardAdd(&award, NEXUS_DROP_HERO, index);
    }
    for (int i = 0; i < cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(granted, "runes")); i++)
        NexusAwardAdd(&award, NEXUS_DROP_RUNE, StoreGrantedDef(granted, "runes", i, true));
    for (int i = 0; i < cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(granted, "gear")); i++)
        NexusAwardAdd(&award, NEXUS_DROP_GEAR, StoreGrantedDef(granted, "gear", i, false));
    NexusAwardMarkNewlyOwned(&award, player);
    return award;
}

static const NexusEvent *GameNexusRunEvent(const Game *g) {
    return NexusEventAt(&g->nexus, g->player.nexus_run.event_index);
}

static void GameOpenNexusRecapFromServer(Game *g, const cJSON *reply) {
    NexusAward award = GameNexusAwardFromReply(&g->player, reply, g->nexus_award_potions);
    NexusRecapOpen(&g->nexus_recap, &award);
}

static void GameOpenNexusRecap(Game *g) {
    if (ServerActionsActive()) {
        g->nexus_award_potions = g->player.nexus_run.escrow_potions;
        g->nexus_award_waiting = true;
        ProgressionSave(&g->player);
        ServerActionSubmitTagged(ServerActionCreate("nexus_award"), SERVER_REPLY_NEXUS_AWARD);
        return;
    }
    NexusAward award = NexusAwardEscrow(&g->player, GameNexusRunEvent(g));
    if (!HeroesSyncRoster(&g->heroes, &g->player)) TraceLog(LOG_FATAL, "Nexus: granted units cannot sync to Heroes");
    ProgressionSave(&g->player);
    NexusRecapOpen(&g->nexus_recap, &award);
}

static void GameReplayNexusMap(Game *g) {
    int event = g->nexus.active_event, difficulty = g->nexus.active_difficulty;
    if (NexusEventUnlocked(&g->nexus, &g->player, event) && NexusEnterMap(&g->nexus, &g->player, event, difficulty))
        ProgressionSave(&g->player);
    else
        g->screen = SCREEN_QUESTS;
}

static void GameStartPendingCampaignAnimation(Game *g) {
    PlayerCampaignAnimation animation = g->player.campaign_progress.pending_animation;
    if (!animation.active) return;
    g->player.campaign_progress.pending_animation = (PlayerCampaignAnimation){0};
    ProgressionSave(&g->player);

    bool valid = animation.from_map >= 0 && animation.from_map < g->map.map_count && animation.to_map >= 0 &&
                 animation.to_map < g->map.map_count && animation.from_node >= 0 &&
                 animation.from_node < g->map.maps[animation.from_map].node_count && animation.to_node >= 0 &&
                 animation.to_node < g->map.maps[animation.to_map].node_count;
    if (!valid) {
        TraceLog(LOG_WARNING, "Campaign: discarded invalid pending progression animation");
        return;
    }

    if (animation.unlock_next)
        CampaignBeginProgressionAnimation(
            &g->map, animation.from_map, animation.from_node, animation.to_map, animation.to_node
        );
    else
        CampaignBeginMasteryAnimation(&g->map, animation.from_map, animation.from_node, animation.to_node);
}

static MusicMode GameMusicMode(const Game *g) {
    if (g->screen == SCREEN_BATTLE) return MUSIC_MODE_BATTLE;
    bool opening = g->screen == SCREEN_STORE && StoreShowsPackOpening(&g->store);
    return opening ? MUSIC_MODE_PACK_OPENING : MUSIC_MODE_MENUS;
}

static void GameExitBattleTo(Game *g, Screen destination) {
    if (g->battle_start_waiting) {
        g->battle_start_waiting = false;
        g->battle_start_dropped = !ServerActionsCancelUnsent(SERVER_REPLY_BATTLE_START);
    }
    if (g->pvp_match_waiting) {
        g->pvp_match_waiting = false;
        ServerActionsCancelUnsent(SERVER_REPLY_PVP_MATCH);
    }
    BattlePlayStop(&g->battle_play);
    BattleResultsFlowReset(&g->battle_results);
    BattleStopAmbience(&g->battle);
    BattleExitNode(&g->battle);
    RunesClosePopup(&g->runes);
    g->battle_energy_spent = false;
    GameClearBattleOutcome(g);
    g->screen = destination;
    if (destination == SCREEN_MAP) GameStartPendingCampaignAnimation(g);
    if (destination == SCREEN_NEXUS) GameStartPendingNexusAnimation(g);
    if (destination != SCREEN_NEXUS && destination != SCREEN_BATTLE) g->battle_is_nexus = false;
    if (destination != SCREEN_BATTLE) g->battle_is_pvp = false;
    if (destination != SCREEN_BATTLE && g->battle_is_boss) {
        g->battle_is_boss = false;
        if (destination == SCREEN_GUILD) GuildViewOpenOnBoss(&g->guild_view, &g->guild);
    }
    if (destination != SCREEN_BATTLE) g->pvp_event = false;
    if (destination == SCREEN_PVP_HUB) PvpHubOpen(&g->pvp_hub, &g->player, ServerNow());
    if (destination == SCREEN_PVP_EVENT) PvpLadderRefresh(&pvp_event_ladder.rivals);
    if (destination == SCREEN_MISSIONS) MissionsSelectTab(&g->missions, &g->player, g->missions.tab);
}

static void GameLeavePvpResults(Game *g) {
    BattlePlayStop(&g->battle_play);
    BattleResultsFlowReset(&g->battle_results);
    BattleStopAmbience(&g->battle);
}

static void GameFindNewDuel(Game *g) {
    GameLeavePvpResults(g);
    GameMatchPvp(g, g->pvp_event, GAME_PVP_MATCHMAKING, false, g->pvp_return_screen);
}

static bool GameLostDuelEventEnded(const Game *g) {
    return g->pvp_event && PvpEventCycle(g->pvp_match.at) != PvpEventCycle(ServerNow());
}

static void GameRetryDuel(Game *g) {
    if (GameLostDuelEventEnded(g)) {
        GameExitBattleTo(g, g->pvp_return_screen);
        return;
    }
    GameLeavePvpResults(g);
    GamePvpMatchRequest request = {
        .event = g->pvp_event,
        .bot = GAME_PVP_MATCHMAKING,
        .side = g->pvp_match.side,
        .retry = true,
        .from_leaderboard = g->pvp_opponent.from_leaderboard,
        .screen = g->screen,
        .return_screen = g->pvp_return_screen
    };
    GameRequestPvpMatch(g, request);
}

static void GameOpenPvpEvent(Game *g) {
    PvpEventSync(&g->player.pvp, ServerNow());
    PvpEventViewOpen(&g->pvp_event_view);
    g->screen = SCREEN_PVP_EVENT;
}

static void GameOpenGuild(Game *g, bool chat) {
    GuildViewOpen(&g->guild_view, &g->guild, chat);
    g->screen = SCREEN_GUILD;
}

static void GameHandleGuildButton(Game *g, HomeButton pressed) {
    if (pressed == HOME_GUILD_LOCKED) {
        const char *args[] = {TextFormat("%d", GUILD_LEVEL_UNLOCK)};
        char message[GUILD_MESSAGE_CAP];
        LocFormatArgs(message, sizeof(message), "GUILD_NOT_AVAILABLE_MESSAGE", args, 1);
        GuildNoticePopupShow(&g->guild_notice, LocGet("GUILD_NOT_AVAILABLE_TITLE"), message);
    } else if (pressed == HOME_GUILD_CHAT_LOCKED) {
        GuildNoticePopupShow(&g->guild_notice, LocGet("GUILD_CHAT_TITLE"), GUILD_OFFLINE_MESSAGE);
    } else if (!GuildAvailable()) {
        GuildNoticePopupShow(&g->guild_notice, LocGet("GUILD_FIND_TITLE"), GUILD_OFFLINE_MESSAGE);
    } else {
        GameOpenGuild(g, pressed == HOME_GUILD_CHAT);
    }
}

static void GameOpenPvpHub(Game *g) {
    PvpHubOpen(&g->pvp_hub, &g->player, ServerNow());
    g->screen = SCREEN_PVP_HUB;
}

static void GameReturnToBattleMatchmaking(Game *g) {
    BattlePlayStop(&g->battle_play);
    BattleResultsFlowReset(&g->battle_results);
    BattleStopAmbience(&g->battle);

    g->battle_energy_spent = false;
    GameClearBattleOutcome(g);
    GameEnterSelectedBattle(g);
}

static void GameOpenStore(Game *g, Screen return_screen) {
    g->store_return_screen = return_screen;
    StoreOpen(&g->store);
    if (TutorialActive(&g->tutorial)) StoreShowHeroes(&g->store);
    g->screen = SCREEN_STORE;
}

static void GameOpenQuests(Game *g) {
    if (!TutorialMainActive(&g->tutorial)) {
        g->screen = SCREEN_QUESTS;
        return;
    }
    g->screen = SCREEN_MAP;
    GameStartPendingCampaignAnimation(g);
}

static void GameStartNewAccount(Game *g) {
    const char *starter = getenv(GAME_NEW_PLAYER_ENV);
    PlayerUnloadRoster(&g->player);
    PlayerLoadRoster(&g->player, HOD_CACHE "characters.json", starter && starter[0] ? starter : GAME_NEW_PLAYER_PATH);
    bool skip = EnvFlag(GAME_SKIP_TUTORIAL_ENV);
    g->player.tutorial = (PlayerTutorial){.main_complete = skip, .consume_complete = skip};
    g->player.level_pace = LEVEL_PACE_CHOOSING;
    ProgressionSave(&g->player);
    TraceLog(LOG_INFO, "Account: new player, tutorial %s", skip ? "skipped" : "starts");
}

static unsigned GameTutorialBattleSeed(Game *g, const Player *player) {
    unsigned seed = (unsigned)GetRandomValue(1, 0x7FFFFFFF);
    if (!TutorialActive(&g->tutorial)) return seed;
    bool victory = g->battle_is_intro || TutorialWantsVictory(&g->tutorial);
    static BattleSim trial;
    for (int attempt = 0; attempt < GAME_TUTORIAL_SEED_ATTEMPTS; attempt++, seed++) {
        BattleSimRun(&trial, player, &g->battle.enemy_roster, seed);
        if (trial.player_won == victory) return seed;
    }
    TraceLog(LOG_WARNING, "Tutorial: no seed gives the scripted %s", victory ? "victory" : "defeat");
    return seed;
}

static void GameStartBattlePlayWithSeed(Game *g, const Player *player, unsigned seed) {
    g->battle_end_announced = false;
    BattlePlayStart(&g->battle_play, &g->battle, player, seed);
    g->battle_play.crit_gold_unpaid = g->battle_is_boss;
    BattlePlaySetFast(&g->battle_play, g->player.fast_battles);
}

static void GameStartBattlePlay(Game *g, const Player *player) {
    GameStartBattlePlayWithSeed(g, player, GameTutorialBattleSeed(g, player));
}

static bool GameBattlesOnServer(const Game *g) {
    return ServerActionsActive() && !g->battle_is_intro;
}

static void GameRequestBattleStart(Game *g) {
    cJSON *fields = GameBattleStartFields(g);
    if (!fields) return;
    g->battle_start_waiting = true;
    ServerActionSubmitTagged(fields, SERVER_REPLY_BATTLE_START);
}

static Screen GameBattleReturnScreen(const Game *g) {
    if (g->battle_is_boss) return SCREEN_GUILD;
    return g->battle_is_pvp ? g->pvp_return_screen : g->battle_is_nexus ? SCREEN_NEXUS : SCREEN_MAP;
}

static bool GameFacesMatchedPlayer(const Game *g) {
    return g->battle_is_pvp && g->pvp_opponent.duel && !g->pvp_opponent.from_leaderboard;
}

static bool GameBattleStartSettledAnUnplayedBattle(const cJSON *reply) {
    const cJSON *granted = cJSON_GetObjectItemCaseSensitive(reply, "granted");
    return cJSON_IsObject(cJSON_GetObjectItemCaseSensitive(granted, "settled"));
}

static void GamePollBattleStart(Game *g) {
    cJSON *reply = NULL;
    if (!g->battle_start_waiting || !ServerActionsTakeSettledReply(SERVER_REPLY_BATTLE_START, &reply)) return;
    g->battle_start_waiting = false;
    g->settled_battle_unseen |= GameBattleStartSettledAnUnplayedBattle(reply);
    const cJSON *granted = cJSON_GetObjectItemCaseSensitive(reply, "granted");
    const cJSON *id = cJSON_GetObjectItemCaseSensitive(granted, "battle_id");
    const cJSON *seed = cJSON_GetObjectItemCaseSensitive(granted, "seed");
    if (!cJSON_IsNumber(id) || !cJSON_IsNumber(seed) || id->valuedouble <= 0) {
        TraceLog(LOG_WARNING, "Server: the battle could not start");
        cJSON_Delete(reply);
        GameExplainHeldBattle(g);
        bool offer_lapsed = GameFacesMatchedPlayer(g) && !GameBattleHeld(g);
        Screen return_screen = GameBattleReturnScreen(g);
        GameExitBattleTo(g, return_screen);
        if (offer_lapsed) GameMatchPvp(g, false, GAME_PVP_MATCHMAKING, false, return_screen);
        return;
    }
    g->battle_server_id = (long long)id->valuedouble;
    GameStartBattlePlayWithSeed(g, &g->player, (unsigned)seed->valuedouble);
    cJSON_Delete(reply);
    GameCommitBattleOutcome(g, g->battle_play.sim.player_won);
}

static void GameStartIntroBattle(Game *g) {
    PlayerLoadRoster(&g->intro_player, HOD_CACHE "characters.json", GAME_TUTORIAL_INTRO_PATH);
    g->battle_is_intro = true;
    g->battle_is_pvp = false;
    g->battle_is_boss = false;
    g->battle_is_nexus = false;
    BattleArenaUse(&g->battle.arena, BattleArenaDefault());
    BattleEnterNodeFrom(&g->battle, &g->intro_player, GAME_TUTORIAL_INTRO_PATH, GAME_TUTORIAL_INTRO_MAP, 1);
    GameClearBattleOutcome(g);
    GameStartBattlePlay(g, &g->intro_player);
    g->screen = SCREEN_BATTLE;
}

static void GameExitIntroBattle(Game *g) {
    if (!g->battle_is_intro) return;
    GameExitBattleTo(g, SCREEN_HOME);
    PlayerUnloadRoster(&g->intro_player);
    g->battle_is_intro = false;
}

static const Player *GameBattlePlayer(const Game *g) {
    return g->battle_is_intro ? &g->intro_player : &g->player;
}

static void GameTutorialSelectMapNode(Game *g, const char *map_id, int node) {
    PlayerCampaignProgress *pcp = &g->player.campaign_progress;
    for (int i = 0; i < g->map.map_count; i++) {
        if (strcasecmp(g->map.maps[i].id, map_id) != 0) continue;
        if (!CampaignMapUnlocked(&g->map, pcp, i)) return;
        if (pcp->campaign_index != i) CampaignSelectMap(&g->map, pcp, i);
        if (node >= 0 && node < g->map.maps[i].node_count && node <= CampaignFrontierForMap(&g->map, pcp, i))
            g->map.selected_node = node;
        return;
    }
}

static int GameGrantTutorialHeroes(Game *g, const char (*ids)[TUTORIAL_ID_CAPACITY], int count) {
    const cJSON *definitions[TUTORIAL_PACK_REWARD_HEROES] = {0};
    int found = 0;
    for (int i = 0; i < count && found < TUTORIAL_PACK_REWARD_HEROES; i++) {
        definitions[found] = CatalogFindCharacter(g->store.catalog, ids[i]);
        if (definitions[found])
            found++;
        else
            TraceLog(LOG_WARNING, "Tutorial: reward hero %s is not in the catalog", ids[i]);
    }
    int first = -1;
    if (found == 0 || !PlayerRosterAppendDefinitions(&g->player, definitions, found, &first)) return -1;
    if (!HeroesSyncRoster(&g->heroes, &g->player))
        TraceLog(LOG_FATAL, "Tutorial: rewarded roster cannot sync to Heroes");
    return first;
}

static void GameTutorialAwardGiant(Game *g) {
    char giant[1][TUTORIAL_ID_CAPACITY];
    StrCopy(giant[0], sizeof(giant[0]), g->tutorial.giant);
    int first = GameGrantTutorialHeroes(g, giant, 1);
    if (first < 0) return;
    ProgressionSave(&g->player);
    GameSubmitTutorialReward("giant");
    StoreRevealGrantedHeroes(&g->store, first, 1);
    g->store_return_screen = SCREEN_HOME;
    g->screen = SCREEN_STORE;
}

static void GameTutorialPartingGift(Game *g) {
    GameGrantTutorialHeroes(g, g->tutorial.gift_heroes, g->tutorial.gift_hero_count);
    for (int i = 0; i < g->tutorial.gift_rune_count; i++)
        RuneGrantById(&g->player.runes, g->tutorial.gift_runes[i], RuneNow());
    HomeBackgroundMarkSquadStale(&g->scene);
    ProgressionSave(&g->player);
    GameSubmitTutorialReward("parting_gift");
}

static TutorialSignal GameTutorialBattleSignal(const Game *g) {
    if (BattleResultsFlowActive(&g->battle_results)) {
        if (g->battle_results.stage == BATTLE_RESULTS_NODE_COMPLETION) return TUTORIAL_SIGNAL_NODE_COMPLETION;
        if (g->battle_results.stage == BATTLE_RESULTS_REWARDS) return TUTORIAL_SIGNAL_BATTLE_RESULTS;
        return TUTORIAL_SIGNAL_UNSUPPORTED;
    }
    return g->battle_play.state == BP_OFF ? TUTORIAL_SIGNAL_BATTLE_MATCHMAKING : TUTORIAL_SIGNAL_BATTLE;
}

static TutorialSignal GameTutorialSignal(const Game *g) {
    if (g->tutorial_init_signal) return TUTORIAL_SIGNAL_MAIN_INIT;
    switch (g->screen) {
        case SCREEN_HOME:
            return TUTORIAL_SIGNAL_MAIN_SCREEN;
        case SCREEN_MAP:
            return TUTORIAL_SIGNAL_BATTLE_MAP;
        case SCREEN_HEROES:
            return TUTORIAL_SIGNAL_EDIT_FORMATION;
        case SCREEN_CONSUME:
            return ConsumeDialogOpen(&g->consume) ? TUTORIAL_SIGNAL_UNSUPPORTED : TUTORIAL_SIGNAL_CONSUME;
        case SCREEN_STORE:
            return StoreShowsPackOpening(&g->store) ? TUTORIAL_SIGNAL_PACK_OPENING : TUTORIAL_SIGNAL_STORE;
        case SCREEN_BATTLE:
            return GameTutorialBattleSignal(g);
        default:
            return TUTORIAL_SIGNAL_UNSUPPORTED;
    }
}

static Rectangle GameTutorialMarker(Vector3 world, Camera3D camera) {
    Vector2 at = GetWorldToScreen(world, camera);
    float scale = UiScale(), size = GAME_TUTORIAL_UNIT_MARKER_SIZE;
    return (Rectangle){at.x / scale - size * 0.5f, at.y / scale - size * 0.5f, size, size};
}

static void GamePlayTutorialUnitAuras(Game *g, const TutorialFrame *frame, float dt) {
    bool marked = false;
    g->tutorial_aura_wait -= dt;
    for (int side = 0; side < 2; side++)
        for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
            if (!TutorialMarksUnit(&g->tutorial, frame, side == 1, slot)) continue;
            marked = true;
            if (g->tutorial_aura_wait <= 0.0f)
                BattleFxUnitColorAura(&g->battle, BATTLE_FX[BATTLE_FX_RUNE_AURA], side, slot, WHITE);
        }
    if (!marked)
        g->tutorial_aura_wait = 0.0f;
    else if (g->tutorial_aura_wait <= 0.0f)
        g->tutorial_aura_wait = TUTORIAL_UNIT_AURA_INTERVAL;
}

static int GameTutorialDragTargetSlot(const Player *p) {
    if (TutorialDragsGiant()) return SQUAD_SLOT_LARGE;
    for (int slot = 0; slot < SQUAD_SLOT_LARGE; slot++)
        if (PlayerSquadUnitAt(p, p->current_squad, slot) < 0) return slot;
    for (int slot = 0; slot < SQUAD_SLOT_LARGE; slot++) {
        int unit = PlayerSquadUnitAt(p, p->current_squad, slot);
        if (unit >= 0 && p->roster[unit].rarity == RARITY_COMMON) return slot;
    }
    return 0;
}

static void GamePublishHeroesDragTarget(const Game *g) {
    if (!TutorialWantsDrag()) return;
    Vector3 pad = HeroesBackgroundSlotPosition(GameTutorialDragTargetSlot(&g->player));
    TutorialAnchorSet(TUTORIAL_ANCHOR_HEROES_DRAG_TARGET, GameTutorialMarker(pad, g->heroes_scene.cam));
}

static void GameRaiseSquadAddition(const Game *g, int roster_index) {
    if (roster_index < 0 || PlayerSquadFindUnit(&g->player, g->player.current_squad, roster_index) < 0) return;
    TutorialRaise(
        g->player.roster[roster_index].giant ? TUTORIAL_EVENT_GIANT_UNIT_ADDED_TO_SQUAD
                                             : TUTORIAL_EVENT_UNIT_ADDED_TO_SQUAD
    );
}

static void GameTutorialOpenScreen(Game *g, TutorialSignal screen) {
    if (g->screen == SCREEN_BATTLE) GameExitBattleTo(g, SCREEN_MAP);
    if (g->screen == SCREEN_MAP && screen == TUTORIAL_SIGNAL_BATTLE_MAP) return;
    switch (screen) {
        case TUTORIAL_SIGNAL_BATTLE_MAP:
            GameOpenQuests(g);
            break;
        case TUTORIAL_SIGNAL_STORE:
            GameOpenStore(g, SCREEN_HOME);
            break;
        case TUTORIAL_SIGNAL_EDIT_FORMATION:
            g->screen = SCREEN_HEROES;
            break;
        case TUTORIAL_SIGNAL_CONSUME:
            GameOpenConsume(g);
            break;
        default:
            g->screen = SCREEN_HOME;
            break;
    }
}

static bool GameTutorialPackTooExpensive(const Game *g) {
    const char *pack = TutorialWantedPackId(&g->tutorial);
    return pack && !StoreCanAffordPack(&g->store, &g->player, pack);
}

static void GameHandleTutorialRequests(Game *g) {
    TutorialRequest request;
    while (TutorialTakeRequest(&g->tutorial, &request)) {
        switch (request.kind) {
            case TUTORIAL_REQUEST_START_INTRO_BATTLE:
                GameStartIntroBattle(g);
                break;
            case TUTORIAL_REQUEST_EXIT_INTRO_BATTLE:
                GameExitIntroBattle(g);
                break;
            case TUTORIAL_REQUEST_SELECT_MAP_NODE:
                GameTutorialSelectMapNode(g, request.map_id, request.node);
                break;
            case TUTORIAL_REQUEST_AWARD_GIANT:
                GameTutorialAwardGiant(g);
                break;
            case TUTORIAL_REQUEST_AWARD_GEM_PACK:
                g->player.gems += g->tutorial.gem_pack_gems;
                ProgressionSave(&g->player);
                GameSubmitTutorialReward("gem_pack");
                break;
            case TUTORIAL_REQUEST_GO_HOME:
                if (g->screen == SCREEN_MAP) g->screen = SCREEN_HOME;
                break;
            case TUTORIAL_REQUEST_MAIN_FINISHED:
                GameTutorialPartingGift(g);
                ProgressionSave(&g->player);
                break;
            case TUTORIAL_REQUEST_SAVE:
            case TUTORIAL_REQUEST_CONSUME_FINISHED:
                ProgressionSave(&g->player);
                break;
            case TUTORIAL_REQUEST_SHOW_ABOUT:
                if (g->screen == SCREEN_CONSUME) ConsumeShowHowTo(&g->consume);
                break;
            case TUTORIAL_REQUEST_OPEN_SCREEN:
                GameTutorialOpenScreen(g, request.screen);
                break;
            case TUTORIAL_REQUEST_NONE:
                break;
        }
    }
}

static void GameDrawTutorial(Game *g, float dt) {
    TutorialFrame frame = {
        .signal = GameTutorialSignal(g),
        .squad = GameBattlePlayer(g),
        .enemy = g->screen == SCREEN_BATTLE ? &g->battle.enemy_roster : NULL,
        .dialog_open = GameResourceDialogOpen(g) || (g->screen == SCREEN_STORE && StoreDialogOpen(&g->store)),
        .waiting_for_server = StoreAwaitsServer(&g->store) || g->battle_start_waiting || g->battle_start_dropped,
        .pack_too_expensive = GameTutorialPackTooExpensive(g),
    };
    if (g->screen == SCREEN_BATTLE && g->battle_play.state != BP_OFF) GamePlayTutorialUnitAuras(g, &frame, dt);
    UiFrameBegin();
    TutorialDraw(&g->tutorial, &g->player, &frame, dt);
    UiFrameEnd();
    g->tutorial_init_signal = false;
    GameHandleTutorialRequests(g);
}

static bool GameAwaitingPlayerName(const Game *g) {
    return g->player.tutorial.main_complete && !g->player.name[0] && ProgressionPersistenceEnabled();
}

static void GameDrawNamePrompt(Game *g, float dt) {
    bool wanted = GameAwaitingPlayerName(g) && !TutorialActive(&g->tutorial) && g->screen == SCREEN_HOME;
    if (wanted && !NamePromptIsOpen(&g->name_prompt)) NamePromptOpen(&g->name_prompt);
    if (!NamePromptIsOpen(&g->name_prompt)) return;
    UiSetInputBlocked(false);
    UiSetInputWindow(false, (Rectangle){0});
    UiFrameBegin();
    bool named = NamePromptDraw(&g->name_prompt, &g->player, dt);
    UiFrameEnd();
    if (named) {
        ProgressionSave(&g->player);
        TraceLog(LOG_INFO, "Account: player named %s", g->player.name);
    }
}

static bool GameAwaitingLevelPace(const Game *g) {
    return g->player.tutorial.main_complete && g->player.level_pace == LEVEL_PACE_CHOOSING &&
           ProgressionPersistenceEnabled();
}

static void GameDrawLevelPacePrompt(Game *g) {
    LevelPacePrompt *prompt = &g->level_pace_prompt;
    bool wanted = GameAwaitingLevelPace(g) && !GameAwaitingPlayerName(g) && !TutorialActive(&g->tutorial) &&
                  g->screen == SCREEN_HOME;
    if (wanted && !LevelPacePromptIsOpen(prompt)) LevelPacePromptOpen(prompt);
    if (!LevelPacePromptIsOpen(prompt)) return;
    UiSetInputBlocked(false);
    UiSetInputWindow(false, (Rectangle){0});
    UiFrameBegin();
    LevelPace pace = LevelPacePromptDraw(prompt);
    UiFrameEnd();
    if (!ProgressionChooseLevelPace(&g->player, pace)) return;
    ProgressionSave(&g->player);
    ServerActionSubmit(LevelPaceChooseAction(pace));
    TraceLog(LOG_INFO, "Account: level pace %s", LevelPaceId(pace));
}

#define STARTUP_IMAGE_MANIFEST HOD_CACHE "startup_images.txt"
#define GAME_BUSY_OVERLAY_DELAY_SECONDS 1.0f
#define GAME_BUSY_DIM_OPACITY 0.7f
#define GAME_BUSY_SPINNER_HEIGHT 0.2f

static bool GameDrawConnectionError(Button *retry) {
    return MessagePopupDrawAlert(
        GuiTex(GUI_STORE_OVERLAY),
        GuiFont(FNT_COOL),
        GuiFont(FNT_MENU),
        LocGet("CONNECTION_ERROR_TITLE"),
        LocGet("CONNECTION_ERROR_MESSAGE"),
        retry
    );
}

static bool GameAwaitServerRetry(void) {
    Button retry = ButtonLoadText(
        GUI_BTN_GOLD,
        GUI_BTN_GOLD_ON,
        LocGet("CONNECTION_ERROR_TRY_AGAIN"),
        GuiFont(FNT_COOL),
        (Vector2){0.5f, 0.5f},
        0.34f
    );
    while (!WindowShouldClose() && !WindowBackPressed()) {
        WindowBeginFrame();
        ClearBackground(BLACK);
        UiFrameBegin();
        bool retried = GameDrawConnectionError(&retry);
        UiFrameEnd();
        WindowEndFrame();
        if (retried) {
            BackendRetryNow();
            return true;
        }
    }
    return false;
}

static void GameDrawClientUpdate(Game *g) {
    if (!ClientUpdateOnlineRefused()) return;
    if (!g->update_buttons_ready) {
        g->update_buttons_ready = true;
        g->update_picture = LoadingScreenTexture(CLIENT_INSTALL_PICTURE);
        g->update_bar_track = LoadingScreenTexture(CLIENT_INSTALL_BAR_TRACK);
        g->update_bar_fill = LoadingScreenTexture(CLIENT_INSTALL_BAR_FILL);
        g->update_quit = ButtonLoadText(
            GUI_BTN_GREY, GUI_BTN_GREY_ON, LocGet("HODA_UPDATE_QUIT"), GuiFont(FNT_COOL), (Vector2){0.5f, 0.5f}, 0.34f
        );
        g->update_download = ButtonLoadText(
            GUI_BTN_GOLD,
            GUI_BTN_GOLD_ON,
            LocGet("HODA_UPDATE_DOWNLOAD"),
            GuiFont(FNT_COOL),
            (Vector2){0.5f, 0.5f},
            0.34f
        );
    }
    ClientInstallPrompt prompt = {
        .frame = GuiTex(GUI_STORE_OVERLAY),
        .picture = g->update_picture,
        .loader = GuiTex(GUI_LOADING_RING),
        .bar_track = g->update_bar_track,
        .bar_fill = g->update_bar_fill,
        .body_font = GuiFont(FNT_MENU),
        .title = LocGet("HODA_UPDATE_REQUIRED_TITLE"),
        .occasion = CLIENT_INSTALL_OCCASION_REQUIRED,
        .decline_label = LocGet("HODA_UPDATE_QUIT"),
        .decline = &g->update_quit,
        .accept = &g->update_download,
    };
    UiSetInputBlocked(false);
    UiSetInputSuspended(false);
    UiSetInputWindow(false, (Rectangle){0});
    UiFrameBegin();
    ClientInstallPromptResult result = ClientInstallPromptDraw(&prompt);
    UiFrameEnd();
    bool staying = result == CLIENT_INSTALL_PROMPT_OPEN || result == CLIENT_INSTALL_PROMPT_WEBSITE;
    if (!staying) g->quit_requested = true;
}

static void GameDrawPvpRuleNotice(Game *g) {
    if (!PvpRuleNoticeIsOpen(&g->pvp_rule_notice)) return;
    UiSetInputBlocked(false);
    UiSetInputWindow(false, (Rectangle){0});
    UiFrameBegin();
    PvpRuleNoticeDraw(&g->pvp_rule_notice);
    UiFrameEnd();
}

static void GameDrawMaintenance(Game *g) {
    if (BackendEnabled()) ClientUpdateKeepFresh();
    bool interruptible = g->screen != SCREEN_BATTLE && !TutorialActive(&g->tutorial) &&
                         !NamePromptIsOpen(&g->name_prompt) && !LevelPacePromptIsOpen(&g->level_pace_prompt);
    MaintenanceNoticeUpdate(&g->maintenance, interruptible);
    if (!ClientUpdateOnlineRefused()) MaintenanceNoticeDraw(&g->maintenance);
}

static void GameAwaitClientUpdate(Game *g) {
    while (!g->quit_requested && !WindowShouldClose() && !WindowBackPressed()) {
        WindowBeginFrame();
        ClearBackground(BLACK);
        GameDrawClientUpdate(g);
        WindowEndFrame();
    }
}

static bool GameAwaitProfileFetch(void) {
    BackendBeginProfileFetch();
    while (!BackendProfileFetchSettled()) {
        if (WindowShouldClose()) return false;
        LoadingScreenPresent();
    }
    return true;
}

static ProgressionLoadResult GameFetchProgression(Game *g, bool *window_closed) {
    *window_closed = ProgressionNeedsServer() && !GameAwaitProfileFetch();
    if (*window_closed) return PROGRESSION_LOAD_UNAVAILABLE;
    return ProgressionLoad(&g->player);
}

static void GameLeaveAccount(Game *g) {
    g->account_changed = true;
    g->restart_requested = true;
}

static bool game_busy_overlay_shown = false;

bool GameBusyOverlayUpdate(const Game *g, float dt) {
    static float busy_seconds = 0.0f;
    busy_seconds = BackendBusy() && !ClientUpdateOnlineRefused() ? busy_seconds + dt : 0.0f;
    bool slow = busy_seconds >= GAME_BUSY_OVERLAY_DELAY_SECONDS;
    game_busy_overlay_shown = slow && g->screen != SCREEN_BATTLE;
    UiSetInputSuspended(game_busy_overlay_shown);
    return game_busy_overlay_shown;
}

void GameBusyOverlayDraw(void) {
    if (!game_busy_overlay_shown) return;
    UiFrameBegin();
    Rectangle root = UiRoot();
    DrawRectangleRec(root, Fade(BLACK, GAME_BUSY_DIM_OPACITY));
    LoadingIndicatorDraw(GuiTex(GUI_LOADING_RING), LoadingIndicatorBox(root, 0.5f, 0.5f, GAME_BUSY_SPINNER_HEIGHT));
    UiFrameEnd();
}

static bool GameChooseAccount(const char *message_key) {
    AccountGate gate;
    AccountGateInitialize(&gate, LoadingScreenSplash(), message_key);
    AccountGateChoice choice = ACCOUNT_GATE_UNDECIDED;
    while (choice == ACCOUNT_GATE_UNDECIDED && !WindowShouldClose()) {
        WindowBeginFrame();
        ClearBackground(BLACK);
        UiFrameBegin();
        choice = AccountGateDraw(&gate);
        UiFrameEnd();
        WindowEndFrame();
    }
    if (choice == ACCOUNT_GATE_GUEST) BackendAllowGuest();
    return choice == ACCOUNT_GATE_GUEST || choice == ACCOUNT_GATE_SIGNED_IN;
}

static bool GameForgetRevokedDevice(void) {
    if (!BackendCredentialsRefused() || !BackendBeginAccountCall(BACKEND_ACCOUNT_FORGET_DEVICE, NULL)) return false;
    BackendAccountAnswer answer;
    BackendAccountState state = BACKEND_ACCOUNT_PENDING;
    while (state == BACKEND_ACCOUNT_PENDING && !WindowShouldClose()) {
        LoadingScreenPresent();
        state = BackendPollAccountCall(&answer);
    }
    return state == BACKEND_ACCOUNT_DONE;
}

static bool GameLoadProgression(Game *g) {
    bool asks_player = ProgressionNeedsServer() && BackendNeedsAccountChoice();
    if (asks_player && !GameChooseAccount(NULL)) return false;
    if (!asks_player) BackendAllowGuest();
    bool window_closed = false;
    ProgressionLoadResult loaded = GameFetchProgression(g, &window_closed);
    if (window_closed) return false;
    while (loaded == PROGRESSION_LOAD_UNAVAILABLE && ProgressionNeedsServer()) {
        if (ClientUpdateOnlineRefused()) {
            GameAwaitClientUpdate(g);
            return false;
        }
        if (GameForgetRevokedDevice()) {
            TraceLog(LOG_WARNING, "Account: this device was logged out, asking how to continue");
            if (!GameChooseAccount("HODA_ACCOUNT_SIGNED_OUT_MESSAGE")) return false;
        } else {
            TraceLog(LOG_WARNING, "Account: server unreachable, waiting for retry");
            if (!GameAwaitServerRetry()) return false;
        }
        loaded = GameFetchProgression(g, &window_closed);
        if (window_closed) return false;
    }
    if (loaded == PROGRESSION_LOAD_NEW_ACCOUNT) GameStartNewAccount(g);
    return true;
}

bool GameInitialize(Game *g) {
    g->screen = SCREEN_HOME;
    g->screen_drawn = SCREEN_HOME;
    ProgressionInitializePlayerDefaults(&g->player);

    LoadingScreenBegin();
    LoadingScreenPresent();
    ResourcePrefetchImages(STARTUP_IMAGE_MANIFEST);
    ResourceRecordImagesBegin();
    LocLoadPreferred();
    AssetsLoad();
    LoadingScreenShowMessage();
    LoadingScreenPresent();
    MissionCatalogLoad("data/missions.json");
    ExpeditionCatalogLoad(EXPEDITIONS_PATH);
    RenownCatalogLoad(RENOWN_PATH);
    VaultCatalogLoad(VAULT_PATH);
    TimedQuestCatalogLoad(TIMED_QUESTS_PATH);

    PlayerLoadRoster(&g->player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    LoadingScreenPresent();
    if (!GameLoadProgression(g)) {
        LoadingScreenEnd();
        return false;
    }
    PvpEventSync(&g->player.pvp, ServerNow());
    if (ServerActionsActive()) {
        if (g->player.pvp.wins + g->player.pvp.losses > 0) GameSubmitSimpleAction("pvp_defend");
    } else if (PvpSimulateDefense(&g->player, ServerNow()) > 0) {
        ProgressionSave(&g->player);
    }
    PlayerGallerySync(&g->player);

    HudInitialize(&g->hud);
    HomeUIInitialize(&g->home_ui);
    LoadingScreenAdvance(STARTUP_HOME_INTERFACE);
    SeasonLoad(SEASONS_PATH, ServerNow());
    HomeBackgroundInitialize(&g->scene, HOD_CACHE "meshes", HOD_CACHE "char_pack", &g->player);
    LoadingScreenAdvance(STARTUP_HOME_SCENE);
    HeroesBackgroundInitialize(&g->heroes_scene, HOD_CACHE "meshes", HOD_CACHE "char_pack", &g->player);
    LoadingScreenAdvance(STARTUP_HEROES_SCENE);
    BattleInitialize(&g->battle);
    LoadingScreenAdvance(STARTUP_BATTLE);
    BattleUiInitialize(&g->battle_ui);
    memset(&g->battle_play, 0, sizeof(g->battle_play));
    MusicPlayerInitialize(&g->music);
    HeroesInitialize(&g->heroes, &g->player);
    RunesInitialize(&g->runes);
    ConsumeInitialize(&g->consume, &g->player);
    FortifyInitialize(&g->fortify, &g->player);
    GalleryInitialize(&g->gallery, HOD_CACHE "characters.json");
    RuneGrantStarterSet(&g->player.runes, RuneNow());
    StoreInitialize(&g->store, "data/store_packs.json", HOD_CACHE "characters.json");
    QuestsInitialize(&g->quests);
    LoadingScreenAdvance(STARTUP_STORE);
    CampaignInitialize(&g->map, "data/campaign_maps.json");
    LoadingScreenAdvance(STARTUP_MAPS);
    MissionsInitialize(&g->missions);
    PvpHubInitialize(&g->pvp_hub);
    ExpeditionsInitialize(&g->expeditions);
    PvpEventViewInitialize(&g->pvp_event_view);
    GuildInitialize(&g->guild);
    GuildViewInitialize(&g->guild_view);
    GuildNoticePopupInitialize(&g->guild_notice);
    PvpRuleNoticeInitialize(&g->pvp_rule_notice);
    GuildNoticePopupInitialize(&g->pvp_notice);
    MaintenanceNoticeInitialize(&g->maintenance);
    MissionsSync(&g->player, &g->map);
    CampaignProgressSync(&g->map, &g->player.campaign_progress);
    NexusInitialize(&g->nexus, "data/nexus_maps.json");
    g->map.effects = &g->battle;
    g->nexus.effects = &g->battle;
    NewsInitialize(&g->news, &g->nexus, "data/news_feed.json");
    NewsDescribeEvents(&g->news, &g->nexus, &g->quests);
    NexusRecapInitialize(&g->nexus_recap);
    EnergyDialogInitialize(&g->energy_dialog);
    StaminaDialogInitialize(&g->stamina_dialog);
    g->stamina_dialog_top = false;
    OptionsPopupInitialize(&g->options);
    ProfilePopupInitialize(&g->profile);
    RenownViewInitialize(&g->renown_view);
    g->account_changed = false;
    g->restart_requested = false;
    g->battle_map_index = 0;
    g->battle_node_index = 0;
    g->battle_squad_index = 0;
    g->battle_energy_cost = 0;
    g->battle_energy_spent = false;
    GameClearBattleOutcome(g);
    BattleResultsFlowInitialize(&g->battle_results);
    TutorialLoad(&g->tutorial);
    if (!g->player.tutorial.main_complete) TutorialResumeMain(&g->tutorial, &g->player.tutorial);
    g->tutorial_init_signal = true;
    NamePromptInitialize(&g->name_prompt);
    LevelPacePromptInitialize(&g->level_pace_prompt);
    ResourceRecordImagesEnd(STARTUP_IMAGE_MANIFEST);
    LoadingScreenEnd();
    return true;
}

static bool GameResourceDialogOpen(const Game *g) {
    return g->notice.open || EnergyDialogIsOpen(&g->energy_dialog) || EnergyDialogIsOpen(&g->stamina_dialog) ||
           OptionsPopupIsOpen(&g->options) || ProfilePopupIsOpen(&g->profile) || RenownViewIsOpen(&g->renown_view);
}

static EnergyDialog *GameTopResourceDialog(Game *g) {
    bool energy_open = EnergyDialogIsOpen(&g->energy_dialog);
    bool stamina_open = EnergyDialogIsOpen(&g->stamina_dialog);
    if (!energy_open && !stamina_open) return NULL;
    if (energy_open && stamina_open) return g->stamina_dialog_top ? &g->stamina_dialog : &g->energy_dialog;
    g->stamina_dialog_top = stamina_open;
    return stamina_open ? &g->stamina_dialog : &g->energy_dialog;
}

static void GameOpenNotice(Game *g, const char *title_key, const char *message_key) {
    g->notice = (GameNotice){.open = true, .title_key = title_key, .message_key = message_key};
}

static bool GameCloseNotice(Game *g) {
    if (!g->notice.open) return false;
    g->notice.open = false;
    GuiSoundPlay(SND_UI_POPUP_CLOSE);
    return true;
}

static void GameDrawNotice(Game *g) {
    Font title_font = GuiFont(FNT_COOL), body_font = GuiFont(FNT_MENU);
    Rectangle popup = MessagePopupDrawMessage(
        GuiTex(GUI_STORE_OVERLAY),
        title_font,
        body_font,
        g->notice.title_key ? LocGet(g->notice.title_key) : "",
        LocGet(g->notice.message_key)
    );
    UiDrawTextCentered(
        body_font,
        LocGet("TAP_TO_CONTINUE"),
        UiRect(MessagePopupContent(popup), 0.5f, 1.0f, 1.0f, 0.12f),
        MESSAGE_POPUP_MESSAGE_SIZE,
        MESSAGE_POPUP_TEXT_COLOR
    );
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) g->notice.armed = true;
    bool tapped = g->notice.armed && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    if (tapped || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) GameCloseNotice(g);
}

static void GameForfeitRun(Game *g, int event) {
    bool gauntlet = NexusEventIsGauntlet(event);
    if (gauntlet)
        GauntletResetRun(&g->player);
    else
        NexusResetRun(&g->player);
    ProgressionSave(&g->player);
    GameSubmitSimpleAction(gauntlet ? "gauntlet_reset" : "nexus_reset");
}

static bool GameGauntletLootFits(Game *g) {
    const NexusDifficulty *map = NexusActiveDifficulty(&g->nexus);
    const GauntletMap *gauntlet = GauntletMapFind(map ? map->id : NULL);
    int step = g->nexus.selected_node + 1;
    const GauntletNode *node = GauntletNodeAt(gauntlet, step);
    bool first_clear = node && GauntletFirstClearDue(&g->player.gauntlet, gauntlet, step);
    if (PvpRosterRoom(&g->player) >= GauntletHeroesAtStake(node, first_clear)) return true;
    GameOpenNotice(g, NULL, "MESSAGE_TOO_MANY_BODY_NEW_CONSUME");
    return false;
}

static void GameRefreshGauntletCountdown(Game *g, bool combat) {
    const NexusDifficulty *map = NexusActiveDifficulty(&g->nexus);
    if (!map || !GameBattleIsGauntlet(g)) return;
    if (combat)
        BattleUiHideCountdown(&g->battle_ui, map);
    else
        BattleUiShowCountdown(
            &g->battle_ui, map, NexusEventUnlockRemaining(&g->nexus, &g->player, NEXUS_GAUNTLET_EVENT, ServerNow())
        );
}

static bool GameGauntletTimeIsUp(const Game *g) {
    return GameBattleIsGauntlet(g) && NexusEventLocked(&g->nexus, &g->player, NEXUS_GAUNTLET_EVENT, ServerNow());
}

static bool GameEnergyExceedsMax(Game *g, int cost) {
    if (cost <= g->player.energy_max) return false;
    GameOpenNotice(g, "REFRESH_ENERGY_MAX_CTA_TITLE", "REFRESH_ENERGY_MAX_CTA_MESSAGE");
    return true;
}

static void GameKeepBattleWhileStarting(Game *g, bool *leave, HudAction *hud) {
    if (!g->battle_start_waiting || (!*leave && *hud == HUD_NONE)) return;
    GameOpenNotice(g, NULL, "BACK_BUTTON_DURING_BATTLE_MESSAGE");
    *leave = false;
    *hud = HUD_NONE;
}

static bool GameHandleBattleBack(Game *g) {
    if (g->battle_is_intro) return true;
    if (RunesPopupIsOpen(&g->runes)) return RunesHandleBack(&g->runes);
    if (BattleResultsFlowActive(&g->battle_results)) {
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        GameExitBattleTo(
            g,
            g->battle_is_boss    ? SCREEN_GUILD
            : g->battle_is_pvp   ? SCREEN_HOME
            : g->battle_is_nexus ? SCREEN_NEXUS
                                 : SCREEN_MAP
        );
        return true;
    }
    if (g->battle_play.state == BP_END_SPLASH || BattlePlayFinished(&g->battle_play)) {
        g->battle_back_continue = true;
        return true;
    }
    bool starting = g->battle_start_waiting || g->battle_start_dropped || g->pvp_match_waiting;
    if (BattlePlayActive(&g->battle_play) || starting) {
        GameOpenNotice(g, NULL, "BACK_BUTTON_DURING_BATTLE_MESSAGE");
        return true;
    }
    if (BattleUiCloseDetail(&g->battle_ui)) return true;
    if (g->battle_ui.tactical) {
        BattleUiSetTactical(&g->battle_ui, &g->battle, false);
        return true;
    }
    if (TutorialHides(TUTORIAL_ANCHOR_BATTLE_RETREAT)) return true;
    GuiSoundPlay(SND_UI_POPUP_CLOSE);
    GameExitBattleTo(g, GameBattleReturnScreen(g));
    return true;
}

static bool GameBackLeave(Game *g, Screen destination, SoundId sound) {
    if (TutorialRunning()) return true;
    GuiSoundPlay(sound);
    g->screen = destination;
    return true;
}

static bool GameHandleHeroesBack(Game *g) {
    if (TutorialRunning() || HeroesBackgroundDragActive(&g->heroes_scene)) return true;
    if (HeroesCloseDetails(&g->heroes)) return true;
    return GameBackLeave(g, SCREEN_HOME, SND_UI_HOME);
}

static bool GameHandleNexusMapBack(Game *g) {
    if (TutorialRunning()) return true;
    if (!NexusActiveRun(&g->nexus, &g->player)->committed) QuestsOpenLadder(&g->quests, g->nexus.active_event);
    return GameBackLeave(g, SCREEN_QUESTS, SND_UI_HOME);
}

bool GameHandlePopupBack(Game *g) {
    if (ClientUpdateOnlineRefused()) return false;
    if (GameCloseNotice(g)) return true;
    if (MaintenanceNoticeClose(&g->maintenance) || PvpRuleNoticeClose(&g->pvp_rule_notice)) {
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        return true;
    }
    if (ProfilePopupBack(&g->profile)) return true;
    if (RenownViewBack(&g->renown_view)) return true;
    if (OptionsPopupBack(&g->options)) return true;
    EnergyDialog *top = GameTopResourceDialog(g);
    if (top) {
        EnergyDialogClose(top);
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        return true;
    }
    if (GalleryHandleBack(&g->gallery)) return true;
    if (g->screen == SCREEN_GALLERY) {
        g->screen = SCREEN_HEROES;
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        return true;
    }
    if (g->screen == SCREEN_HEROES && HeroStarsViewCloseDialog()) {
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        return true;
    }
    if (g->screen == SCREEN_HEROES && GearViewIsOpen()) {
        GearViewClose();
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        return true;
    }
    if (g->screen == SCREEN_HEROES) return GameHandleHeroesBack(g);
    if (g->screen == SCREEN_RUNES) return RunesHandleBack(&g->runes);
    if (g->screen == SCREEN_CONSUME) return ConsumeHandleBack(&g->consume);
    if (g->screen == SCREEN_FORTIFY) return FortifyHandleBack(&g->fortify);
    if (g->screen == SCREEN_HOME && NewsHandleBack(&g->news)) return true;
    if (g->screen == SCREEN_HOME && GuildNoticePopupClose(&g->guild_notice)) return true;
    if (GuildNoticePopupClose(&g->pvp_notice)) {
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        return true;
    }
    if (g->screen == SCREEN_GUILD) {
        if (!GuildViewHandleBack(&g->guild_view, &g->guild)) {
            GuildViewLeave(&g->guild_view, &g->guild);
            g->screen = SCREEN_HOME;
        }
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        return true;
    }
    if (g->screen == SCREEN_QUESTS && QuestsHandleBack(&g->quests)) return true;
    if (g->screen == SCREEN_QUESTS) return GameBackLeave(g, SCREEN_HOME, SND_UI_POPUP_CLOSE);
    if (g->screen == SCREEN_EXPEDITIONS && ExpeditionsHandleBack(&g->expeditions)) return true;
    if (g->screen == SCREEN_MISSIONS || g->screen == SCREEN_PVP_HUB || g->screen == SCREEN_PVP_EVENT ||
        g->screen == SCREEN_EXPEDITIONS) {
        g->screen = SCREEN_HOME;
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        return true;
    }
    if (g->screen == SCREEN_MAP && CampaignHandleBack(&g->map)) return true;
    if (g->screen == SCREEN_MAP) return GameBackLeave(g, SCREEN_HOME, SND_UI_HOME);
    if (g->screen == SCREEN_NEXUS && NexusRecapHandleBack(&g->nexus_recap)) {
        if (!NexusRecapOpened(&g->nexus_recap)) g->screen = SCREEN_QUESTS;
        return true;
    }
    if (g->screen == SCREEN_NEXUS && NexusHandleBack(&g->nexus)) return true;
    if (g->screen == SCREEN_NEXUS) return GameHandleNexusMapBack(g);
    if (g->screen == SCREEN_BATTLE) return GameHandleBattleBack(g);
    if (g->screen == SCREEN_STORE) {
        StoreAction back = StoreHandleBack(&g->store, &g->heroes);
        if (back == STORE_ACTION_CLOSE) g->screen = SCREEN_HOME;
        if (back == STORE_ACTION_REWARDS_SHOWN) g->screen = g->store_return_screen;
        return true;
    }
    if (g->screen == SCREEN_HOME) {
        WindowSendToBack();
        return true;
    }
    return false;
}

static void GamePlayRuneActivationFx(Game *g) {
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++)
        if (PlayerSquadUnitAt(&g->player, g->player.current_squad, slot) >= 0)
            BattleFxBurst(
                &g->battle, RUNE_ACTIVATION_FX, Vector3Add(HeroesBackgroundSlotPosition(slot), RUNE_ACTIVATION_FX_LIFT)
            );
}

static void GamePlayBattleRuneActivationFx(Game *g) {
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++)
        if (PlayerSquadUnitAt(&g->player, g->player.current_squad, slot) >= 0)
            BattleFxBurst(&g->battle, RUNE_ACTIVATION_FX, BattlePlayerMarker(slot));
}

static void GameOpenRunes(Game *g) {
    RunesOpen(&g->runes, &g->player);
    g->screen = SCREEN_RUNES;
}

static void GameOpenBattleRunes(Game *g) {
    RunesOpenPopup(&g->runes, &g->player);
    SquadTabsFollowCurrent(&g->heroes.squad_tabs);
}

static void GameKeepSquadChange(Game *g) {
    HomeBackgroundMarkSquadStale(&g->scene);
    ProgressionSave(&g->player);
}

static void GameSelectBattleSquad(Game *g, int squad) {
    PlayerSquadSelect(&g->player, squad);
    HeroesBackgroundReloadSquad(&g->heroes_scene, &g->player);
    GameKeepSquadChange(g);
    BattleSwapPlayerSquad(&g->battle, &g->player);
    BattleUiShowSquads(&g->battle_ui, &g->player, &g->battle.enemy_roster);
    g->battle_squad_index = squad;
}

static void GameEmitWispFx(Game *g) {
    for (int i = 0; i < home_wisp_queue_count; i++) {
        HomeWispRequest *request = &home_wisp_queue[i];
        HomeSquadUnit *unit = request->unit;
        if (!BattleFxLoopMove(&g->battle, unit->wisp_loop, unit->wisp_loop_serial, request->pos))
            unit->wisp_loop = BattleFxLoopStart(&g->battle, unit->wisp_fx, request->pos, &unit->wisp_loop_serial);
        if (unit->wisp_loop < 0) continue;
        g->wisp_loops[g->wisp_loop_count % GAME_WISP_LOOP_CAPACITY] =
            (GameWispLoop){unit->wisp_loop, unit->wisp_loop_serial, g->wisp_frame};
        g->wisp_loop_count = (g->wisp_loop_count + 1) % GAME_WISP_LOOP_CAPACITY;
    }
    home_wisp_queue_count = 0;
}

static void GameStopUnseenWispLoops(Game *g) {
    home_wisp_queue_count = 0;
    for (int i = 0; i < GAME_WISP_LOOP_CAPACITY; i++) {
        GameWispLoop *loop = &g->wisp_loops[i];
        if (loop->serial == 0) continue;
        bool drawn_later = false;
        for (int other = 0; other < GAME_WISP_LOOP_CAPACITY; other++)
            drawn_later |= g->wisp_loops[other].serial == loop->serial && g->wisp_loops[other].frame == g->wisp_frame;
        if (drawn_later) continue;
        BattleFxLoopStop(&g->battle, loop->index, loop->serial);
        *loop = (GameWispLoop){0};
    }
    g->wisp_frame++;
}

static void GameKeepMapFxOnMaps(Game *g) {
    bool on_map = g->screen == SCREEN_MAP || g->screen == SCREEN_NEXUS;
    if (on_map != g->map_fx_shown) BattleFxClear(&g->battle);
    g->map_fx_shown = on_map;
}

static void GameDrawSceneFx(Game *g, Camera3D camera, float dt) {
    GameEmitWispFx(g);
    BattleFxPlayOnCamera(&g->battle, camera, dt);
}

static void GameClearSquadBonuses(Game *g) {
    HeroesBackgroundClearRowBonus(&g->heroes_scene);
    SquadFactionBonusClear(&g->faction_bonus);
}

static void GameStartFactionBonus(Game *g) {
    SquadFactionBonusClear(&g->faction_bonus);
    if (!HeroesBackgroundTakePlacement(&g->heroes_scene)) return;
    bool row_bonus_first = g->heroes_scene.row_bonus_effect != HFX_NONE;
    SquadFactionBonusStart(&g->faction_bonus, &g->player, row_bonus_first ? HERO_ROW_BONUS_DISPLAY_TIME : 0.0f);
}

static void GameUpdateFactionBonus(Game *g, float dt) {
    unsigned faction = g->faction_bonus.faction;
    int slot = SquadFactionBonusUpdate(&g->faction_bonus, dt);
    if (slot < 0) return;
    Vector3 root = HeroesBackgroundSlotPosition(slot);
    root.y = HERO_PLAYER_POS_Y;
    BattleFxBurst(&g->battle, BpFactionFx(faction), root);
}

static void GameOpenConsume(Game *g) {
    if (g->player.tutorial.main_complete && !g->player.tutorial.consume_complete) TutorialStartConsume(&g->tutorial);
    ConsumeOpen(&g->consume, &g->player);
    g->consume_attack_pending = CONSUME_ATTACK_NONE;
    const Character *empty[CONSUME_MAX_SEEDS + 1] = {0};
    HeroesBackgroundShowConsumeBoard(&g->heroes_scene, empty);
    ConsumeEnvSnapCamera(&g->heroes_scene.consume_env, CONSUME_CAM_BOARD);
    ConsumeEnvUpdate(&g->heroes_scene.consume_env, 0.0f);
    g->screen = SCREEN_CONSUME;
}

static void GameOpenFortify(Game *g) {
    FortifyOpen(&g->fortify, &g->player);
    g->screen = SCREEN_FORTIFY;
}

static void GameHandleFortifyLeave(Game *g, FortifyLeave leave) {
    switch (leave) {
        case FORTIFY_LEAVE_SQUAD:
            g->screen = SCREEN_HEROES;
            break;
        case FORTIFY_LEAVE_HOME:
            g->screen = SCREEN_HOME;
            break;
        case FORTIFY_LEAVE_CONSUME:
            GameOpenConsume(g);
            break;
        case FORTIFY_LEAVE_RUNES:
            GameOpenRunes(g);
            break;
        case FORTIFY_LEAVE_STORE:
            g->store_return_screen = SCREEN_HEROES;
            StoreOpen(&g->store);
            g->screen = SCREEN_STORE;
            break;
        case FORTIFY_LEAVE_GALLERY:
            g->screen = SCREEN_HEROES;
            GalleryOpenPopup(&g->gallery, &g->player);
            break;
        default:
            break;
    }
}

static void GameHandleConsumeLeave(Game *g, ConsumeLeave leave) {
    switch (leave) {
        case CONSUME_LEAVE_SQUAD:
            g->screen = SCREEN_HEROES;
            break;
        case CONSUME_LEAVE_HOME:
            g->screen = SCREEN_HOME;
            break;
        case CONSUME_LEAVE_QUESTS:
            g->screen = SCREEN_QUESTS;
            break;
        case CONSUME_LEAVE_PVP:
            GameOpenPvpHub(g);
            break;
        case CONSUME_LEAVE_RUNES:
            GameOpenRunes(g);
            break;
        case CONSUME_LEAVE_STORE:
            g->screen = SCREEN_HEROES;
            g->store_return_screen = SCREEN_HEROES;
            StoreOpen(&g->store);
            g->screen = SCREEN_STORE;
            break;
        case CONSUME_LEAVE_GALLERY:
            g->screen = SCREEN_HEROES;
            GalleryOpenPopup(&g->gallery, &g->player);
            break;
        case CONSUME_LEAVE_FORTIFY:
            GameOpenFortify(g);
            break;
        default:
            break;
    }
}

static void GameUpdateConsumeBoard(Game *g) {
    const Character *units[CONSUME_MAX_SEEDS + 1];
    if (ConsumeTakeBoardUpdate(&g->consume, &g->player, units, &g->consume_shown_target))
        HeroesBackgroundShowConsumeBoard(&g->heroes_scene, units);
    int placed_spot = ConsumeTakePlacedSpot(&g->consume);
    if (placed_spot >= 0) HeroesBackgroundPlayMelee(&g->heroes_scene, placed_spot);
    ConsumeEnvSetCamera(&g->heroes_scene.consume_env, ConsumeWantedCamera(&g->consume, &g->player));
    Vector3 target_root = HeroesBackgroundConsumeTargetRoot(&g->heroes_scene);
    const char *fx = ConsumeTakeFxRequest(&g->consume);
    if (fx) BattleFxBurst(&g->battle, fx, target_root);
    ConsumeAttackClip attack = ConsumeTakeAttackRequest(&g->consume);
    if (attack == CONSUME_ATTACK_LEVEL) BattleFxBurst(&g->battle, CONSUME_LEVEL_BEAM_FX, target_root);
    if (attack > g->consume_attack_pending) g->consume_attack_pending = attack;
    if (g->consume_attack_pending == CONSUME_ATTACK_NONE || HeroesBackgroundAttackPlaying(&g->heroes_scene, 0)) return;
    if (g->consume_attack_pending == CONSUME_ATTACK_TIER)
        HeroesBackgroundPlayMelee(&g->heroes_scene, 0);
    else
        HeroesBackgroundPlayProjectile(&g->heroes_scene, 0);
    g->consume_attack_pending = CONSUME_ATTACK_NONE;
}

static void GameOpenItemStore(Game *g) {
    g->store_return_screen = SCREEN_HEROES;
    StoreOpen(&g->store);
    StoreShowItems(&g->store);
    g->screen = SCREEN_STORE;
}

static void GameHandleRunesLeave(Game *g, RunesLeave leave) {
    switch (leave) {
        case RUNES_LEAVE_SQUAD:
            g->screen = SCREEN_HEROES;
            break;
        case RUNES_LEAVE_RETURN:
            HomeBackgroundMarkSquadStale(&g->scene);
            g->screen = SCREEN_HEROES;
            break;
        case RUNES_LEAVE_HOME:
            g->screen = SCREEN_HOME;
            break;
        case RUNES_LEAVE_STORE:
            GameOpenItemStore(g);
            break;
        case RUNES_LEAVE_GALLERY:
            g->screen = SCREEN_HEROES;
            GalleryOpenPopup(&g->gallery, &g->player);
            break;
        case RUNES_LEAVE_CONSUME:
            g->screen = SCREEN_HEROES;
            GameOpenConsume(g);
            break;
        case RUNES_LEAVE_FORTIFY:
            g->screen = SCREEN_HEROES;
            GameOpenFortify(g);
            break;
        case RUNES_LEAVE_SELECT_SQUAD:
            PlayerSquadSelect(&g->player, g->runes.leave_squad);
            HeroesBackgroundReloadSquad(&g->heroes_scene, &g->player);
            GameKeepSquadChange(g);
            break;
        default:
            break;
    }
}

static void GameShowActivatedRuneStats(Game *g) {
    if (RunesTakeActivatedStats(&g->runes)) BattleUiShowSquads(&g->battle_ui, &g->player, &g->battle.enemy_roster);
}

static RunesLeave GameDrawBattleRunes(Game *g, HudAction *hud, float dt) {
    if (*hud == HUD_HOME) {
        RunesRequestLeave(&g->runes, RUNES_LEAVE_HOME, 0);
        *hud = HUD_NONE;
    }
    BattleUiDrawPlatesBehindPopup(&g->battle_ui, &g->battle);
    RunesDrawPopupScrim(&g->runes);
    BattleUiDrawOpponentRuneSlots(&g->battle.enemy_roster);
    RunesLeave leave = RunesDraw(&g->runes, &g->heroes, &g->player, dt);
    while (RunesTakeActivationFx(&g->runes)) GamePlayBattleRuneActivationFx(g);
    GameShowActivatedRuneStats(g);
    return leave;
}

static void GameHandleBattleRunesLeave(Game *g, RunesLeave leave) {
    switch (leave) {
        case RUNES_LEAVE_RETURN:
            RunesClosePopup(&g->runes);
            BattleUiShowSquads(&g->battle_ui, &g->player, &g->battle.enemy_roster);
            GuiSoundPlay(SND_UI_POPUP_CLOSE);
            break;
        case RUNES_LEAVE_HOME:
            GameExitBattleTo(g, SCREEN_HOME);
            break;
        case RUNES_LEAVE_STORE:
            GameExitBattleTo(g, SCREEN_HEROES);
            GameOpenItemStore(g);
            break;
        case RUNES_LEAVE_SELECT_SQUAD:
            if (PlayerSquadCount(&g->player, g->runes.leave_squad) > 0)
                GameSelectBattleSquad(g, g->runes.leave_squad);
            else
                GuiSoundPlay(SND_STORE_ERROR);
            break;
        default:
            break;
    }
}

static void GameToggleResourceDialog(Game *g, bool stamina) {
    EnergyDialog *target = stamina ? &g->stamina_dialog : &g->energy_dialog;
    EnergyDialog *other = stamina ? &g->energy_dialog : &g->stamina_dialog;
    bool target_open = EnergyDialogIsOpen(target);
    bool other_open = EnergyDialogIsOpen(other);
    bool target_top = target_open && (!other_open || g->stamina_dialog_top == stamina);
    if (target_top) {
        EnergyDialogClose(target);
        if (other_open) g->stamina_dialog_top = !stamina;
        if (stamina) GuiSoundPlay(SND_UI_POPUP_CLOSE);
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        return;
    }

    if (!target_open) EnergyDialogOpen(target);
    g->stamina_dialog_top = stamina;
    GuiSoundPlay(other_open ? SND_UI_TAB : SND_UI_HOME);
}

static void GameOpenResourceDialogSilently(Game *g, bool stamina) {
    EnergyDialog *target = stamina ? &g->stamina_dialog : &g->energy_dialog;
    if (!EnergyDialogIsOpen(target)) EnergyDialogOpen(target);
    g->stamina_dialog_top = stamina;
}

static HudAction GameHudActionAfterPopup(HudAction action, HudAction popup_button, bool popup_still_open) {
    bool spent_closing_popup = action == popup_button && !popup_still_open;
    return spent_closing_popup ? HUD_NONE : action;
}

static void GameHandleHudAction(Game *g, HudAction a) {
    if (a != HUD_NONE && a != HUD_OPTIONS) OptionsPopupClose(&g->options);
    if (a != HUD_NONE && a != HUD_PROFILE) ProfilePopupClose(&g->profile);
    if (a != HUD_NONE && a != HUD_RENOWN) RenownViewClose(&g->renown_view);
    switch (a) {
        case HUD_HOME:
            if (EnergyDialogIsOpen(&g->stamina_dialog)) GuiSoundPlay(SND_UI_POPUP_CLOSE);
            EnergyDialogClose(&g->energy_dialog);
            EnergyDialogClose(&g->stamina_dialog);
            if (g->screen == SCREEN_BATTLE)
                GameExitBattleTo(g, SCREEN_HOME);
            else
                g->screen = SCREEN_HOME;
            break;
        case HUD_ENERGY:
            GameToggleResourceDialog(g, false);
            break;
        case HUD_STAMINA:
            GameToggleResourceDialog(g, true);
            break;
        case HUD_BANNERS:
            if (g->screen != SCREEN_BATTLE) GameOpenPvpEvent(g);
            break;
        case HUD_TROPHIES:
            if (g->screen == SCREEN_BATTLE) break;
            MissionsOpen(&g->missions, &g->player, GOALS_TAB_TROPHIES);
            g->screen = SCREEN_MISSIONS;
            break;
        case HUD_GOLD:
        case HUD_GEMS:
            if (g->screen == SCREEN_BATTLE) break;
            EnergyDialogClose(&g->energy_dialog);
            EnergyDialogClose(&g->stamina_dialog);
            if (g->screen != SCREEN_STORE) {
                g->store_return_screen = g->screen;
                StoreOpen(&g->store);
                g->screen = SCREEN_STORE;
            }
            StoreShowPage(&g->store, a == HUD_GEMS);
            break;
        case HUD_OPTIONS:
            EnergyDialogClose(&g->energy_dialog);
            EnergyDialogClose(&g->stamina_dialog);
            if (OptionsPopupIsOpen(&g->options)) {
                OptionsPopupClose(&g->options);
                GuiSoundPlay(SND_UI_POPUP_CLOSE);
            } else {
                OptionsPopupOpen(&g->options);
                GuiClickSoundPlay();
            }
            break;
        case HUD_PROFILE:
            EnergyDialogClose(&g->energy_dialog);
            EnergyDialogClose(&g->stamina_dialog);
            if (ProfilePopupIsOpen(&g->profile)) {
                ProfilePopupClose(&g->profile);
                GuiSoundPlay(SND_UI_POPUP_CLOSE);
            } else {
                ProfilePopupOpen(&g->profile);
                GuiClickSoundPlay();
            }
            break;
        case HUD_RENOWN:
            if (g->screen == SCREEN_BATTLE) break;
            EnergyDialogClose(&g->energy_dialog);
            EnergyDialogClose(&g->stamina_dialog);
            if (RenownViewIsOpen(&g->renown_view)) {
                RenownViewClose(&g->renown_view);
                GuiSoundPlay(SND_UI_POPUP_CLOSE);
            } else {
                RenownViewOpen(&g->renown_view, &g->player);
                GuiClickSoundPlay();
            }
            break;
        case HUD_NONE:
            break;
        default:
            TraceLog(LOG_INFO, "HUD action %d (no target screen yet)", a);
            break;
    }
}

static void GameFadePopupIn(Game *g, GamePopup popup) {
    UiFadeInBegin(&g->popup_fades[popup], GAME_POPUP_FADE_TIME);
}

static void GameDrawGalleryPopup(Game *g, bool resource_modal) {
    GameFadePopupIn(g, GAME_POPUP_GALLERY);
    UiSetInputBlocked(resource_modal);
    if (GalleryPopupDraw(&g->gallery, &g->player) != GALLERY_ACTION_SHOW_UNIT) return;
    GalleryScreenEnter(&g->gallery, &g->player, &g->scene);
    g->screen = SCREEN_GALLERY;
}

static bool GameAdoptServerProfile(Game *g, cJSON *adopt) {
    int gold = g->player.gold, gems = g->player.gems;
    bool adopted = ProgressionAdoptServerProfile(&g->player, adopt);
    if (adopted) {
        HudCurrencyCorrect(&g->hud, g->player.gold - gold, g->player.gems - gems);
        if (!HeroesSyncRoster(&g->heroes, &g->player))
            TraceLog(LOG_WARNING, "Server: adopted roster cannot sync to Heroes");
        HomeBackgroundMarkSquadStale(&g->scene);
        MissionsSync(&g->player, &g->map);
        g->settled_battle_unseen = false;
    }
    cJSON_Delete(adopt);
    return adopted;
}

static bool GameBattleAwaitsFight(const Game *g) {
    return !g->battle_is_intro && !BattlePlayActive(&g->battle_play) && !BattleResultsFlowActive(&g->battle_results) &&
           !g->battle_results_queued && !g->battle_start_waiting && !g->battle_start_dropped && !g->pvp_match_waiting;
}

static void GameCatchUpSettledBattle(Game *g) {
    if (!g->settled_battle_unseen || !GameBattleAwaitsFight(g)) return;
    cJSON *adopt = ServerActionsTakeAdoption();
    if (!adopt || !GameAdoptServerProfile(g, adopt)) return;
    BattleSwapPlayerSquad(&g->battle, &g->player);
    BattleUiShowSquads(&g->battle_ui, &g->player, &g->battle.enemy_roster);
    g->battle_squad_index = g->player.current_squad;
}

static void GameBeginNewsClaim(Game *g) {
    ProgressionSave(&g->player);
    ServerActionSubmitTagged(NewsClaimAction(&g->news), SERVER_REPLY_NEWS_CLAIM);
}

static bool GameOpenClaimedPack(Game *g, const PvpReward *reward) {
    if (reward->prize_count == 0 || reward->prizes[0].kind != PVP_PRIZE_VOUCHER) return false;
    if (g->screen != SCREEN_HOME || !NewsIsOpen(&g->news)) return false;
    if (!StoreShowVoucherPack(&g->store, reward->prizes[0].index)) return false;
    g->store_return_screen = SCREEN_HOME;
    g->screen = SCREEN_STORE;
    return true;
}

static void GameFinishNewsClaim(Game *g, bool paid) {
    const PvpReward *reward = NewsFinishClaim(&g->news, &g->player, paid);
    if (!reward) return;
    HudCurrencyCorrect(&g->hud, -reward->gold, -reward->gems);
    if (reward->gold > 0) HudCurrencyComesFrom(&g->hud, false, g->news.claim_button_center);
    if (reward->gems > 0) HudCurrencyComesFrom(&g->hud, true, g->news.claim_button_center);
    if (reward->prize_count > 0 && !GameOpenClaimedPack(g, reward)) NewsShowAward(&g->news, reward);
}

static void GameSyncServerActions(Game *g) {
    ServerActionsPump();
    cJSON *dropped = NULL;
    if (g->battle_start_dropped && ServerActionsTakeSettledReply(SERVER_REPLY_BATTLE_START, &dropped)) {
        g->battle_start_dropped = false;
        g->settled_battle_unseen |= GameBattleStartSettledAnUnplayedBattle(dropped);
        cJSON_Delete(dropped);
    }
    if (g->screen == SCREEN_BATTLE) {
        GameCatchUpSettledBattle(g);
        GamePollPvpMatch(g);
        return;
    }
    cJSON *adopt = ServerActionsTakeAdoption();
    if (adopt) GameAdoptServerProfile(g, adopt);
    cJSON *reply = NULL;
    if (g->nexus_award_waiting && ServerActionsTakeReply(SERVER_REPLY_NEXUS_AWARD, &reply)) {
        g->nexus_award_waiting = false;
        GameOpenNexusRecapFromServer(g, reply);
        cJSON_Delete(reply);
    }
    if (g->expeditions.claim_waiting && ServerActionsTakeReply(SERVER_REPLY_EXPEDITION_CLAIM, &reply)) {
        ExpeditionsTakeClaimReply(&g->expeditions, &g->heroes, &g->player, reply);
        cJSON_Delete(reply);
    }
    if (g->missions.quests.chest_waiting && ServerActionsTakeReply(SERVER_REPLY_QUEST_CHEST, &reply)) {
        TimedQuestViewTakeChestReply(&g->missions.quests, &g->heroes, &g->player, reply);
        cJSON_Delete(reply);
    }
    if (NewsClaimWaiting(&g->news) && ServerActionsTakeReply(SERVER_REPLY_NEWS_CLAIM, &reply)) {
        GameFinishNewsClaim(g, reply != NULL);
        cJSON_Delete(reply);
    }
    GamePollPvpMatch(g);
}

static void GameFlyResultsCurrency(Game *g) {
    for (int gems = 0; gems < 2; gems++) {
        Vector2 source;
        if (BattleResultsFlowHoldsCurrency(&g->battle_results))
            HudCurrencyHold(&g->hud, gems);
        else if (BattleResultsCurrencySource(&g->battle_results, gems, &source))
            HudCurrencyComesFrom(&g->hud, gems, source);
    }
}

static HudStanding GameStandingShown(Game *g) {
    if (GameTopResourceDialog(g)) return HUD_STANDING_HIDDEN;
    if (g->screen == SCREEN_PVP_EVENT) return HUD_STANDING_BANNERS;
    if (g->screen == SCREEN_PVP_HUB) return HUD_STANDING_TROPHIES;
    bool matchmaking = g->screen == SCREEN_BATTLE && g->battle_is_pvp && !BattleResultsFlowActive(&g->battle_results);
    if (!matchmaking) return HUD_STANDING_HIDDEN;
    return g->pvp_event ? HUD_STANDING_BANNERS : HUD_STANDING_TROPHIES;
}

static void GameShowStanding(Game *g) {
    const PlayerPvp *pvp = &g->player.pvp;
    HudShowStanding(&g->hud, GameStandingShown(g));
    g->hud.trophy_change = g->pvp_trophy_change;
    g->hud.banner_change = g->pvp_banner_change_cycle == pvp->event.cycle ? g->pvp_banner_change : 0;
    if (g->hud.show_banners) g->hud.banner_rank = pvp->event.banners > 0 ? PvpEventCurrentRank(pvp, ServerNow()) : 0;
}

static int GameHomeTrophyChange(const Game *g) {
    const PlayerPvp *pvp = &g->player.pvp;
    return g->pvp_trophy_change != 0 ? g->pvp_trophy_change : pvp->trophies - pvp->trophies_seen;
}

void GameDraw(Game *g) {
    float dt = GetFrameTime();
    TutorialHooksBeginFrame();
    bool overlay_owns_input = NamePromptIsOpen(&g->name_prompt) || LevelPacePromptIsOpen(&g->level_pace_prompt) ||
                              ClientUpdateOnlineRefused() || MaintenanceNoticeIsOpen(&g->maintenance) ||
                              PvpRuleNoticeIsOpen(&g->pvp_rule_notice);
    if (overlay_owns_input) UiSetInputWindow(true, (Rectangle){0});
    Screen previous_screen = g->screen_drawn;
    GameShowStanding(g);
    AudioUpdateMusicDuck(dt);
    MusicPlayerUpdate(&g->music, GameMusicMode(g), dt);
    PlayerUpdate(&g->player, dt);
    if (g->screen != SCREEN_STORE) StorePollServerPurchase(&g->store, &g->player, &g->heroes);
    GameSyncServerActions(g);
    TimedQuestsRoll(&g->player.timed_quests, ServerNow());
    g->home_ui.expeditions_shown = ExpeditionsAvailable();
    g->home_ui.expeditions_open = ExpeditionsHomeOpen(&g->player);
    g->home_ui.expeditions_badge = ExpeditionsHomeBadge(&g->player);
    if (g->screen != SCREEN_GUILD) GuildHideChat(&g->guild);
    GuildUpdate(&g->guild, &g->player);
    GamePollRival(g);
    if (g->player.roster_count != g->player.gallery.synced_roster_count) PlayerGallerySync(&g->player);

    ClearBackground(RAYWHITE);
    GameKeepMapFxOnMaps(g);

    bool resource_modal = GameResourceDialogOpen(g);
    UiSetInputBlocked(resource_modal);

    switch (g->screen) {
        case SCREEN_HOME: {
            HomeBackgroundUpdate(&g->scene, dt);
            HomeBackgroundDraw(&g->scene);
            GameDrawSceneFx(g, g->scene.cam, dt);

            UiFrameBegin();
            bool news_allowed = !TutorialMainActive(&g->tutorial);
            bool popups_allowed = !TutorialActive(&g->tutorial);
            bool news_auto_show = popups_allowed && !GameAwaitingPlayerName(g) && !GameAwaitingLevelPace(g);
            if (news_auto_show && NewsAutoShow(&g->news, &g->player)) ProgressionSave(&g->player);
            bool news_open = news_allowed && NewsIsOpen(&g->news);
            bool home_interactive = !news_open;
            if (!resource_modal) GameHandleHudAction(g, HudDraw(&g->hud, &g->player, home_interactive, true));

            int missions_badge = MissionUnseenClaimableCount(&g->player.missions);
            missions_badge += MissionsUnclaimedEventCount(&g->player, ServerNow()) + GameGuildAwardBadge(g);
            missions_badge += TimedQuestsClaimableCount(&g->player);
            missions_badge += VaultInterestWaiting(&g->player.vault, ServerNow()) ? 1 : 0;
            bool guild_notice_open = popups_allowed && !news_open && GuildNoticePopupIsOpen(&g->guild_notice);
            if (guild_notice_open) home_interactive = false;
            HomeButton pressed = HomeUIDraw(
                &g->home_ui, home_interactive, g->player.gallery.badge, missions_badge, GameHomeTrophyChange(g)
            );
            if (news_allowed) {
                HomeButton guild_pressed = HomeUIDrawGuild(
                    &g->home_ui,
                    home_interactive && !resource_modal,
                    GuildUnlocked(&g->player),
                    GuildAvailable(),
                    GuildIsMember(&g->guild) ? g->guild.unread : 0
                );
                if (guild_pressed != HOME_NONE) pressed = guild_pressed;
            }
            if (news_allowed) NewsDrawHome(&g->news, &g->nexus, &g->player, home_interactive && !resource_modal);
            if (NewsTakePvpEventRequest(&g->news)) GameOpenPvpEvent(g);
            if (!news_open && NewsIsOpen(&g->news)) ProgressionSave(&g->player);
            NewsAction news_action =
                news_allowed ? NewsDrawOverlay(&g->news, &g->quests, &g->nexus, &g->player) : NEWS_NONE;
            if (news_action == NEWS_CLAIM) GameBeginNewsClaim(g);
            if (news_action == NEWS_OPEN_EVENT) {
                QuestsOpenEvent(&g->quests, &g->nexus, &g->player, NewsTargetEvent(&g->news));
                g->screen = SCREEN_QUESTS;
            }
            if (popups_allowed && !NewsIsOpen(&g->news) && !resource_modal)
                GuildNoticePopupDraw(&g->guild_notice, &g->guild);
            UiFrameEnd();
            if (pressed == HOME_NONE && home_interactive && !news_open && !resource_modal &&
                IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                HomeBackgroundSquadClick(&g->scene, WindowPointer());
            if (pressed == HOME_HEROES) {
                g->screen = SCREEN_HEROES;
            } else if (pressed == HOME_STORE) {
                GameOpenStore(g, SCREEN_HOME);
            } else if (pressed == HOME_QUESTS) {
                GameOpenQuests(g);
            } else if (pressed == HOME_HISTORY) {
                MissionsSync(&g->player, &g->map);
                MissionsOpen(&g->missions, &g->player, GameGoalsHomeTab(g));
                g->screen = SCREEN_MISSIONS;
            } else if (pressed == HOME_PVP) {
                GameOpenPvpHub(g);
            } else if (pressed == HOME_EXPEDITIONS) {
                ExpeditionsOpen(&g->expeditions);
                g->screen = SCREEN_EXPEDITIONS;
            } else if (pressed == HOME_EXPEDITIONS_LOCKED) {
                char message[GUILD_MESSAGE_CAP];
                LocFormat1(
                    message,
                    sizeof(message),
                    "HODA_EXPEDITION_LOCKED_MESSAGE",
                    TextFormat("%d", ExpeditionUnlockLevel())
                );
                GuildNoticePopupShow(&g->guild_notice, LocGet("HODA_EXPEDITIONS_TITLE"), message);
            } else if (pressed != HOME_NONE) {
                GameHandleGuildButton(g, pressed);
            }
            break;
        }
        case SCREEN_STORE: {
            if (StoreUsesHomeBackground(&g->store)) {
                HomeBackgroundUpdate(&g->scene, resource_modal ? 0.0f : dt);
                HomeBackgroundDraw(&g->scene);
                GameDrawSceneFx(g, g->scene.cam, dt);
            } else {
                StoreDrawWorld(&g->store, &g->heroes);
                GameDrawSceneFx(g, g->store.opening_camera, dt);
            }

            UiFrameBegin();
            if (StoreUsesHomeBackground(&g->store)) GameFadePopupIn(g, GAME_POPUP_STORE);
            StoreAction store_action = StoreDraw(&g->store, &g->player, &g->heroes, resource_modal ? 0.0f : dt);
            UiFadeInEnd();
            if (!resource_modal && StoreTopHudVisible(&g->store)) {
                if (StoreUsesHomeBackground(&g->store))
                    HudSetStoreSelection(&g->hud, StoreIsOnGemsPage(&g->store) ? HUD_GEMS : HUD_GOLD);
                GameHandleHudAction(
                    g, HudDraw(&g->hud, &g->player, !StoreDialogOpen(&g->store), !StoreTopHudHomeActive(&g->store))
                );
                HudSetStoreSelection(&g->hud, HUD_NONE);
            }
            UiFrameEnd();

            if (store_action == STORE_ACTION_CLOSE || store_action == STORE_ACTION_REWARDS_SHOWN) {
                g->screen = g->store_return_screen;
            } else if (store_action == STORE_ACTION_GOTO_MAP) {
                g->screen = SCREEN_MAP;
                GameStartPendingCampaignAnimation(g);
            } else if (store_action == STORE_ACTION_GOTO_SQUAD) {
                g->screen = SCREEN_HEROES;
            } else if (store_action == STORE_ACTION_GOTO_CONSUME) {
                GameOpenConsume(g);
            } else if (store_action == STORE_ACTION_GOTO_RUNES) {
                GameOpenRunes(g);
            }
            break;
        }
        case SCREEN_HEROES: {
            HeroesBackgroundUpdate(&g->heroes_scene, dt);
            HeroesBackgroundDraw(&g->heroes_scene);
            GameUpdateFactionBonus(g, dt);
            GameDrawSceneFx(g, g->heroes_scene.cam, dt);

            UiFrameBegin();
            if (!resource_modal) GameHandleHudAction(g, HudDraw(&g->hud, &g->player, true, false));
            bool gallery_modal = GalleryPopupOpen(&g->gallery);
            bool heroes_modal = resource_modal || gallery_modal;
            UiSetInputBlocked(heroes_modal);
            int prev_squad = g->player.current_squad;
            HeroesButton heroes_action = HeroesDraw(&g->heroes, &g->player);
            bool squad_tab_changed = g->player.current_squad != prev_squad;
            bool leaving_for_battle = heroes_action == HEROES_QUEST || heroes_action == HEROES_PVP;
            if (squad_tab_changed || g->screen != SCREEN_HEROES || leaving_for_battle) GameClearSquadBonuses(g);
            HeroesBackgroundDrawRowBonus(&g->heroes_scene);
            SquadFactionBonusDraw(&g->faction_bonus);
            if (gallery_modal) GameDrawGalleryPopup(g, resource_modal);
            UiFrameEnd();

            if (heroes_action == HEROES_QUEST) {
                GameOpenQuests(g);
            } else if (heroes_action == HEROES_PVP) {
                GameOpenPvpHub(g);
            } else if (GearViewTakeStoreRequest()) {
                GearViewClose();
                StoreOpen(&g->store);
                StoreShowItems(&g->store);
                g->screen = SCREEN_STORE;
            } else if (heroes_action == HEROES_RUNES) {
                GameOpenRunes(g);
            } else if (heroes_action == HEROES_GALLERY) {
                GalleryOpenPopup(&g->gallery, &g->player);
            } else if (heroes_action == HEROES_CONSUME) {
                GameOpenConsume(g);
            } else if (heroes_action == HEROES_FORTIFY) {
                GameOpenFortify(g);
            } else if (heroes_action != HEROES_NONE && heroes_action != HEROES_SQUAD) {
                TraceLog(LOG_INFO, "Heroes action %d has no local target screen yet", heroes_action);
            }

            bool squad_changed = false;
            int req = HeroesTakeDragRequest(&g->heroes);
            if (req >= 0 && HeroesBackgroundDragStart(&g->heroes_scene, &g->player, req, -1)) g->heroes.drag_icon = req;
            if (!heroes_modal && !HeroesBoardInputBlocked(&g->heroes) &&
                !HeroesBackgroundDragActive(&g->heroes_scene) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                UiMouse().x > ROSTER_PANEL_WIDTH) {
                int slot = HeroesBackgroundSlotAtMouse(&g->heroes_scene, &g->player);
                if (slot >= 0) {
                    int unit = PlayerSquadUnitAt(&g->player, g->player.current_squad, slot);
                    HeroesBackgroundDragStart(&g->heroes_scene, &g->player, unit, slot);
                }
            }
            if (!heroes_modal && HeroesBackgroundDragActive(&g->heroes_scene)) {
                bool over_tray = UiMouse().x < ROSTER_PANEL_WIDTH;
                g->heroes.drag_icon = over_tray && !HeroesBackgroundDragFromBoard(&g->heroes_scene)
                                          ? HeroesBackgroundDragRosterIndex(&g->heroes_scene)
                                          : -1;
                HeroesBackgroundDragMove(&g->heroes_scene, over_tray);
                if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                    int dragged = HeroesBackgroundDragRosterIndex(&g->heroes_scene);
                    bool from_board = HeroesBackgroundDragFromBoard(&g->heroes_scene);
                    squad_changed = HeroesBackgroundDragDrop(&g->heroes_scene, &g->player, over_tray);
                    if (squad_changed) GameStartFactionBonus(g);
                    if (squad_changed && !from_board) GameRaiseSquadAddition(g, dragged);
                    g->heroes.drag_icon = -1;
                }
            }

            if (squad_tab_changed) {
                HeroesBackgroundReloadSquad(&g->heroes_scene, &g->player);
                squad_changed = true;
            }
            if (squad_changed) GameKeepSquadChange(g);
            GamePublishHeroesDragTarget(g);
            break;
        }
        case SCREEN_RUNES: {
            HeroesBackgroundUpdate(&g->heroes_scene, dt);
            HeroesBackgroundDraw(&g->heroes_scene);
            while (RunesTakeActivationFx(&g->runes)) GamePlayRuneActivationFx(g);
            GameDrawSceneFx(g, g->heroes_scene.cam, dt);

            UiFrameBegin();
            HudAction hud_action = resource_modal ? HUD_NONE : HudDraw(&g->hud, &g->player, true, false);
            if (hud_action == HUD_HOME) {
                RunesRequestLeave(&g->runes, RUNES_LEAVE_HOME, 0);
                hud_action = HUD_NONE;
            }
            RunesLeave leave = RunesDraw(&g->runes, &g->heroes, &g->player, dt);
            UiFrameEnd();
            GameHandleRunesLeave(g, leave);
            GameHandleHudAction(g, hud_action);
            break;
        }
        case SCREEN_CONSUME: {
            GameUpdateConsumeBoard(g);
            HeroesBackgroundUpdate(&g->heroes_scene, dt);
            HeroesBackgroundDraw(&g->heroes_scene);
            GameDrawSceneFx(g, HeroesBackgroundConsumeCamera(&g->heroes_scene), dt);

            UiFrameBegin();
            HudAction hud_action = resource_modal ? HUD_NONE : HudDraw(&g->hud, &g->player, true, false);
            if (hud_action == HUD_HOME) {
                ConsumeRequestLeave(&g->consume, CONSUME_LEAVE_HOME);
                hud_action = HUD_NONE;
            }
            ConsumeLeave leave = ConsumeDraw(&g->consume, &g->heroes_scene, &g->heroes, &g->player, dt);
            UiFrameEnd();
            if (TutorialWantsDrag())
                TutorialAnchorSet(
                    TUTORIAL_ANCHOR_CONSUME_DRAG_TARGET,
                    GameTutorialMarker(
                        HeroesBackgroundConsumeTargetRoot(&g->heroes_scene),
                        HeroesBackgroundConsumeCamera(&g->heroes_scene)
                    )
                );
            GameHandleConsumeLeave(g, leave);
            GameHandleHudAction(g, hud_action);
            break;
        }
        case SCREEN_FORTIFY: {
            HeroesBackgroundUpdate(&g->heroes_scene, dt);
            HeroesBackgroundDraw(&g->heroes_scene);
            GameDrawSceneFx(g, g->heroes_scene.cam, dt);

            UiFrameBegin();
            HudAction hud_action = resource_modal ? HUD_NONE : HudDraw(&g->hud, &g->player, true, false);
            if (hud_action == HUD_HOME) {
                FortifyRequestLeave(&g->fortify, FORTIFY_LEAVE_HOME);
                hud_action = HUD_NONE;
            }
            UiSetInputBlocked(resource_modal);
            FortifyLeave leave = FortifyDraw(&g->fortify, &g->heroes, &g->player, dt);
            UiFrameEnd();
            GameHandleFortifyLeave(g, leave);
            GameHandleHudAction(g, hud_action);
            break;
        }
        case SCREEN_GALLERY: {
            HomeBackgroundUpdate(&g->scene, dt);
            HomeBackgroundSetGalleryView(&g->scene, true);
            HomeBackgroundDraw(&g->scene);
            GameDrawSceneFx(g, HomeBackgroundViewCamera(&g->scene), dt);
            HomeBackgroundSetGalleryView(&g->scene, false);

            UiFrameBegin();
            if (!resource_modal) GameHandleHudAction(g, HudDraw(&g->hud, &g->player, true, false));
            bool gallery_modal = GalleryPopupOpen(&g->gallery);
            UiSetInputBlocked(resource_modal || gallery_modal);
            GalleryScreenAction gallery_action = GalleryScreenDraw(&g->gallery, &g->heroes, &g->player, &g->scene);
            if (gallery_modal) GameDrawGalleryPopup(g, resource_modal);
            UiFrameEnd();

            if (g->screen == SCREEN_GALLERY) {
                if (gallery_action == GALLERY_SCREEN_ACTION_SQUAD) {
                    g->screen = SCREEN_HEROES;
                } else if (gallery_action == GALLERY_SCREEN_ACTION_RUNES) {
                    GameOpenRunes(g);
                } else if (gallery_action == GALLERY_SCREEN_ACTION_CONSUME) {
                    GameOpenConsume(g);
                } else if (gallery_action == GALLERY_SCREEN_ACTION_FORTIFY) {
                    GameOpenFortify(g);
                } else if (gallery_action == GALLERY_SCREEN_ACTION_POPUP) {
                    GalleryOpenPopup(&g->gallery, &g->player);
                }
            }
            break;
        }
        case SCREEN_QUESTS: {
            HomeBackgroundUpdate(&g->scene, dt);
            HomeBackgroundDraw(&g->scene);
            GameDrawSceneFx(g, g->scene.cam, dt);

            UiFrameBegin();
            if (!resource_modal) GameHandleHudAction(g, HudDraw(&g->hud, &g->player, true, false));
            HomeUIDraw(&g->home_ui, false, g->player.gallery.badge, 0, 0);

            GameFadePopupIn(g, GAME_POPUP_QUESTS);
            QuestButton pressed = QuestsDraw(&g->quests, &g->nexus, &g->player, &g->map);
            UiFrameEnd();
            if (pressed == QUESTS_MAP) {
                g->screen = SCREEN_MAP;
                GameStartPendingCampaignAnimation(g);
            } else if (pressed == QUESTS_NEXUS) {
                int event = QuestsSelectedNexusEvent(&g->quests);
                int difficulty = QuestsSelectedNexusDifficulty(&g->quests);
                if (NexusEventUnlocked(&g->nexus, &g->player, event) &&
                    NexusEnterMap(&g->nexus, &g->player, event, difficulty)) {
                    ProgressionSave(&g->player);
                    g->screen = SCREEN_NEXUS;
                }
            } else if (pressed == QUESTS_UNLOCK) {
                int event = QuestsPendingNexusEvent(&g->quests);
                if (NexusEventIsGauntlet(event)) {
                    if (GauntletUnlock(&g->player, ServerNow())) {
                        ProgressionSave(&g->player);
                        GameSubmitSimpleAction("gauntlet_unlock");
                        QuestsOpenLadder(&g->quests, event);
                    }
                } else if (NexusUnlockEvent(&g->player, &g->nexus, event)) {
                    ProgressionSave(&g->player);
                    cJSON *fields = ServerActionCreate("nexus_unlock");
                    if (fields) cJSON_AddNumberToObject(fields, "event", event);
                    ServerActionSubmit(fields);
                }
            } else if (pressed == QUESTS_FORFEIT) {
                GameForfeitRun(g, QuestsForfeitedEvent(&g->quests));
                QuestsOpenLadder(&g->quests, QuestsPendingNexusEvent(&g->quests));
            } else if (pressed == QUESTS_NEWS) {
                NewsOpen(&g->news, &g->player);
                ProgressionSave(&g->player);
                g->screen = SCREEN_HOME;
            } else if (pressed == QUESTS_CLOSE) {
                g->screen = SCREEN_HOME;
            }
            break;
        }
        case SCREEN_MISSIONS: {
            HomeBackgroundUpdate(&g->scene, dt);
            HomeBackgroundDraw(&g->scene);
            GameDrawSceneFx(g, g->scene.cam, dt);

            UiFrameBegin();
            UiSetInputBlocked(resource_modal || GuildNoticePopupIsOpen(&g->pvp_notice));
            if (!resource_modal) GameHandleHudAction(g, HudDraw(&g->hud, &g->player, true, false));
            HomeUIDraw(&g->home_ui, false, g->player.gallery.badge, 0, 0);
            GoalsGuildAward award = GameGuildAward(g);
            GoalsBossChests chests = GameBossChests(g);
            GameFadePopupIn(g, GAME_POPUP_GOALS);
            MissionsAction pressed = MissionsDraw(&g->missions, &g->hud, &g->heroes, &g->player, &award, &chests, dt);
            GameDrawPvpNotice(g, resource_modal);
            UiFrameEnd();
            if (TimedQuestViewRevealRewards(&g->missions.quests, &g->store)) {
                g->store_return_screen = SCREEN_MISSIONS;
                g->screen = SCREEN_STORE;
            } else if (pressed == MISSIONS_CLOSE) {
                g->screen = SCREEN_HOME;
            } else if (pressed == MISSIONS_FIGHT_BOT) {
                GameMatchPvp(g, false, g->missions.tabs.selected, false, SCREEN_MISSIONS);
            } else if (pressed == MISSIONS_FIGHT_RIVAL) {
                GameChallengeRival(g, g->missions.tabs.selected);
            } else if (pressed == MISSIONS_CLAIM_GUILD_EVENT) {
                GuildClaimOnslaught(&g->guild, &g->player);
            } else if (pressed == MISSIONS_CLAIM_GUILD_BOSS) {
                GuildClaimBoss(&g->guild, &g->player);
            } else if (pressed == MISSIONS_REVENGE) {
                int index = g->missions.tabs.selected;
                PvpOpponent opponent = PvpOpponentFromBattle(&g->player.pvp.history[index], g->player.pvp.trophies);
                GameEnterFixedPvpBattle(g, opponent, index, false, SCREEN_MISSIONS);
            } else if (pressed == MISSIONS_REVENGE_PLAYER) {
                GameChallengePlayer(g, g->player.pvp.history[g->missions.tabs.selected].opponent_id, false);
            }
            break;
        }
        case SCREEN_EXPEDITIONS: {
            HomeBackgroundUpdate(&g->scene, dt);
            HomeBackgroundDraw(&g->scene);
            GameDrawSceneFx(g, g->scene.cam, dt);

            UiFrameBegin();
            if (!resource_modal) GameHandleHudAction(g, HudDraw(&g->hud, &g->player, true, false));
            HomeUIDraw(&g->home_ui, false, g->player.gallery.badge, 0, 0);
            GameFadePopupIn(g, GAME_POPUP_EXPEDITIONS);
            ExpeditionsAction pressed = ExpeditionsDraw(&g->expeditions, &g->heroes, &g->player);
            UiFrameEnd();
            if (pressed == EXPEDITIONS_CLOSE) g->screen = SCREEN_HOME;
            if (pressed != EXPEDITIONS_CLOSE && ExpeditionsRevealRewards(&g->expeditions, &g->store)) {
                g->store_return_screen = SCREEN_EXPEDITIONS;
                g->screen = SCREEN_STORE;
            }
            break;
        }
        case SCREEN_PVP_HUB: {
            HomeBackgroundUpdate(&g->scene, dt);
            HomeBackgroundDraw(&g->scene);
            GameDrawSceneFx(g, g->scene.cam, dt);

            UiFrameBegin();
            if (!resource_modal) GameHandleHudAction(g, HudDraw(&g->hud, &g->player, true, false));
            HomeUIDraw(&g->home_ui, false, g->player.gallery.badge, 0, 0);
            GameFadePopupIn(g, GAME_POPUP_PVP_HUB);
            PvpHubAction pressed = PvpHubDraw(&g->pvp_hub, &g->player);
            UiFrameEnd();
            if (pressed == PVP_HUB_CLOSE) g->screen = SCREEN_HOME;
            if (pressed == PVP_HUB_EVENT) GameOpenPvpEvent(g);
            if (pressed == PVP_HUB_LADDER) GameMatchPvp(g, false, GAME_PVP_MATCHMAKING, false, SCREEN_PVP_HUB);
            break;
        }
        case SCREEN_GUILD: {
            HomeBackgroundUpdate(&g->scene, dt);
            HomeBackgroundDraw(&g->scene);
            GameDrawSceneFx(g, g->scene.cam, dt);

            UiFrameBegin();
            UiSetInputBlocked(resource_modal || GuildNoticePopupIsOpen(&g->pvp_notice));
            if (!resource_modal) GameHandleHudAction(g, HudDraw(&g->hud, &g->player, true, false));
            HomeUIDraw(&g->home_ui, false, g->player.gallery.badge, 0, 0);
            GameFadePopupIn(g, GAME_POPUP_GUILD);
            GuildViewAction pressed = GuildViewDraw(&g->guild_view, &g->guild, &g->player);
            GameDrawPvpNotice(g, resource_modal);
            UiFrameEnd();
            if (pressed == GUILD_VIEW_CLOSE) g->screen = SCREEN_HOME;
            if (pressed == GUILD_VIEW_ENTER_ONSLAUGHT) GameOpenPvpEvent(g);
            if (pressed == GUILD_VIEW_DUEL) GameEnterDuel(g, false, SCREEN_GUILD);
            if (pressed == GUILD_VIEW_ATTACK_BOSS && !GameEnterGuildBoss(g))
                GuildViewOpenOnBoss(&g->guild_view, &g->guild);
            if (pressed == GUILD_VIEW_CLAIM_ONSLAUGHT) {
                MissionsOpen(&g->missions, &g->player, GOALS_TAB_EVENTS);
                g->screen = SCREEN_MISSIONS;
            }
            break;
        }
        case SCREEN_PVP_EVENT: {
            HomeBackgroundUpdate(&g->scene, dt);
            HomeBackgroundDraw(&g->scene);
            GameDrawSceneFx(g, g->scene.cam, dt);

            UiFrameBegin();
            UiSetInputBlocked(resource_modal || GuildNoticePopupIsOpen(&g->pvp_notice));
            if (!resource_modal) GameHandleHudAction(g, HudDraw(&g->hud, &g->player, true, false));
            HomeUIDraw(&g->home_ui, false, g->player.gallery.badge, 0, 0);
            GameFadePopupIn(g, GAME_POPUP_PVP_EVENT);
            PvpEventViewAction pressed = PvpEventViewDraw(&g->pvp_event_view, &g->player);
            GameDrawPvpNotice(g, resource_modal);
            UiFrameEnd();
            if (pressed == PVP_EVENT_VIEW_CLOSE) g->screen = SCREEN_HOME;
            if (pressed == PVP_EVENT_VIEW_ENTER) GameMatchPvp(g, true, GAME_PVP_MATCHMAKING, false, SCREEN_PVP_EVENT);
            if (pressed == PVP_EVENT_VIEW_FIGHT)
                GameMatchPvp(g, true, g->pvp_event_view.selected_bot, false, SCREEN_PVP_EVENT);
            if (pressed == PVP_EVENT_VIEW_FIGHT_PLAYER) GameChallengePlayer(g, g->pvp_event_view.selected_player, true);
            if (pressed == PVP_EVENT_VIEW_GALLERY) {
                g->screen = SCREEN_HOME;
                GalleryOpenPopup(&g->gallery, &g->player);
            }
            break;
        }
        case SCREEN_MAP: {
            CampaignDrawWorld(&g->map, &g->player.campaign_progress);
            UiFrameBegin();
            CampaignAction act = CampaignDraw(&g->map, &g->player.campaign_progress);
            if (!g->map.progression_active) TutorialRaise(TUTORIAL_EVENT_BATTLE_MAP_NODE_PAN_FINISHED);
            if (!resource_modal) GameHandleHudAction(g, HudDraw(&g->hud, &g->player, true, false));
            UiFrameEnd();
            if (act == CAMPAIGN_ENTER) {
                int cost = CampaignSelectedEnergyCost(&g->map, &g->player.campaign_progress);
                if (TutorialMainActive(&g->tutorial) && g->player.energy < cost)
                    g->player.energy = g->player.energy_max;
                bool capped = GameEnergyExceedsMax(g, cost);
                if (!capped && g->player.energy >= cost) {
                    g->battle_map_index = g->player.campaign_progress.campaign_index;
                    g->battle_node_index = g->map.selected_node;
                    g->battle_squad_index = g->player.current_squad;
                    g->battle_energy_cost = cost;
                    g->battle_energy_spent = false;
                    GameClearBattleOutcome(g);
                    GameEnterSelectedBattle(g);
                    g->screen = SCREEN_BATTLE;
                } else if (!capped) {
                    GameOpenResourceDialogSilently(g, false);
                }
            }
            break;
        }
        case SCREEN_NEXUS: {
            if (!NexusMapOpen(&g->nexus)) {
                g->screen = SCREEN_QUESTS;
                break;
            }
            bool gauntlet = NexusEventIsGauntlet(g->nexus.active_event);
            NexusAction act = NexusDraw(&g->nexus, &g->player, NexusActiveRun(&g->nexus, &g->player));
            if (act == NEXUS_SHOW_RECAP) GameOpenNexusRecap(g);
            UiFrameBegin();
            NexusRecapAction recap_action = NexusRecapDraw(&g->nexus_recap, &g->heroes, &g->hud, &g->player);
            bool hud_interactive = !NexusCompletionActive(&g->nexus) && !NexusDialogLocksHud(&g->nexus);
            if (!resource_modal) GameHandleHudAction(g, HudDraw(&g->hud, &g->player, hud_interactive, false));
            UiFrameEnd();
            if (recap_action == NEXUS_RECAP_REPLAY || act == NEXUS_REPLAY) GameReplayNexusMap(g);
            if (recap_action == NEXUS_RECAP_RETURN) g->screen = SCREEN_QUESTS;
            int nexus_cost = NexusSelectedEnergyCost(&g->nexus, &g->player);
            if (act == NEXUS_ENTER && GameEnergyExceedsMax(g, nexus_cost)) {
                act = NEXUS_NONE;
            }
            if (act == NEXUS_ENTER && gauntlet && !GameGauntletLootFits(g)) act = NEXUS_NONE;
            if (act == NEXUS_ENTER || act == NEXUS_REVIVE) {
                int cost = nexus_cost;
                bool paid = act != NEXUS_REVIVE || NexusReviveRun(&g->player);
                g->battle_nexus_revived = act == NEXUS_REVIVE && paid;
                if (g->battle_nexus_revived)
                    GameOpenNotice(g, "NEXUS_REVIVE_SUCCESS_TITLE", "NEXUS_REVIVE_SUCCESS_BODY");
                if (paid && g->player.energy >= cost) {
                    g->battle_is_nexus = true;
                    g->battle_node_index = g->nexus.selected_node;
                    g->battle_squad_index = g->player.current_squad;
                    g->battle_energy_cost = cost;
                    g->battle_energy_spent = false;
                    GameClearBattleOutcome(g);
                    GameEnterSelectedNexusBattle(g);
                    g->screen = SCREEN_BATTLE;
                } else if (paid) {
                    GameOpenResourceDialogSilently(g, false);
                }
            } else if (act == NEXUS_EXPIRE) {
                g->screen = SCREEN_QUESTS;
            } else if (act == NEXUS_QUIT || act == NEXUS_LEAVE) {
                if (act == NEXUS_QUIT && (gauntlet || !NexusRunComplete(&g->nexus, &g->player.nexus_run)))
                    GameForfeitRun(g, g->nexus.active_event);
                if (act == NEXUS_LEAVE) QuestsOpenLadder(&g->quests, g->nexus.active_event);
                g->screen = SCREEN_QUESTS;
            }
            break;
        }
        case SCREEN_BATTLE: {
            GamePollBattleStart(g);
            GamePollBattleLoot(g);
            bool showing_results = BattleResultsFlowActive(&g->battle_results);
            if (!showing_results) {
                BattlePlayUpdate(&g->battle_play, &g->battle, TutorialHoldsBattle(&g->tutorial) ? 0.0f : dt);
                bool ended = g->battle_play.state == BP_END_SPLASH || g->battle_play.state == BP_SUMMARY;
                if (ended && !g->battle_end_announced) {
                    g->battle_end_announced = true;
                    TutorialRaise(TUTORIAL_EVENT_VICTORY_OR_DEFEAT);
                }
                if (!g->battle_outcome_committed && ended) GameCommitBattleOutcome(g, g->battle_play.won);
            }
            GameStageLevelUpHero(g);
            BattleUpdate(&g->battle, showing_results ? dt : dt * BattlePlayTimeScale(&g->battle_play));
            BattleDraw(&g->battle);
            GameEmitWispFx(g);

            UiFrameBegin();
            bool combat = BattlePlayActive(&g->battle_play);
            GameRefreshGauntletCountdown(g, combat);
            HudAction a = HUD_NONE;
            BattleUiAction ba = BATTLE_UI_NONE;
            RunesLeave runes_leave = RUNES_LEAVE_NONE;
            if (showing_results) {
                GameFlyResultsCurrency(g);
                if (!resource_modal && BattleResultsFlowTopUiVisible(&g->battle_results)) {
                    Player hud_player = BattleResultsFlowHudPlayer(&g->battle_results, &g->player);
                    a = HudDraw(&g->hud, &hud_player, true, false);
                }
                BattleResultsFlowDraw(&g->battle_results, &g->player, &g->heroes, g->battle_squad_index);
            } else {
                if (!resource_modal && !combat && !g->battle_is_intro) a = HudDraw(&g->hud, &g->player, true, false);
                if (RunesPopupIsOpen(&g->runes))
                    runes_leave = GameDrawBattleRunes(g, &a, dt);
                else if (!g->battle_is_intro || !g->battle_end_announced)
                    ba = BattleUiDraw(&g->battle_ui, GameBattlePlayer(g), &g->battle, &g->battle_play);
                GameDrawBattleLootWait(g);
                if (combat && BattlePlayFast(&g->battle_play) != g->player.fast_battles) {
                    g->player.fast_battles = BattlePlayFast(&g->battle_play);
                    ProgressionSave(&g->player);
                }
            }
            UiFrameEnd();

            bool leave = false;
            bool starting = g->battle_start_waiting || g->battle_start_dropped || g->pvp_match_waiting;
            if (showing_results) {
                BattleResultsAction result_action =
                    BattleResultsFlowUpdate(&g->battle_results, dt, !resource_modal && UiClicksReachScreen());
                if (result_action != BATTLE_RESULTS_ACTION_NONE) {
                    bool completion_route = g->battle_reward.first_win || g->battle_reward.mastered;
                    if (result_action == BATTLE_RESULTS_ACTION_STORE) {
                        GameExitBattleTo(g, GameBattleReturnScreen(g));
                        GameOpenStore(g, g->screen);
                    } else if (g->battle_is_boss) {
                        GameExitBattleTo(
                            g, result_action == BATTLE_RESULTS_ACTION_HEROES ? SCREEN_HEROES : SCREEN_GUILD
                        );
                    } else if (g->battle_is_pvp) {
                        if (result_action == BATTLE_RESULTS_ACTION_CONTINUE)
                            GameFindNewDuel(g);
                        else if (result_action == BATTLE_RESULTS_ACTION_RETRY_DUEL)
                            GameRetryDuel(g);
                        else
                            GameExitBattleTo(
                                g, result_action == BATTLE_RESULTS_ACTION_HEROES ? SCREEN_HEROES : g->pvp_return_screen
                            );
                    } else if (
                        result_action == BATTLE_RESULTS_ACTION_CONTINUE && !completion_route && !g->battle_is_nexus
                    ) {
                        GameReturnToBattleMatchmaking(g);
                    } else {
                        Screen map_screen = g->battle_is_nexus ? SCREEN_NEXUS : SCREEN_MAP;
                        Screen destination = result_action == BATTLE_RESULTS_ACTION_HEROES ? SCREEN_HEROES : map_screen;
                        GameExitBattleTo(g, destination);
                    }
                }
            } else {
                if (ba == BATTLE_UI_SQUAD && !combat && !starting && !g->battle_is_intro)
                    GameSelectBattleSquad(g, g->battle_ui.requested_squad);
                if (ba == BATTLE_UI_FIGHT && !combat && !starting && GameBattleHeld(g)) {
                    MaintenanceNoticeExplain(&g->maintenance);
                } else if (ba == BATTLE_UI_FIGHT && !combat && !starting && GameGauntletTimeIsUp(g)) {
                    leave = true;
                } else if (ba == BATTLE_UI_FIGHT && !combat && !starting && GameBattleSquadEnters(g)) {
                    bool paid = g->battle_energy_spent ||
                                (g->battle_is_pvp ? PlayerSpendStamina(&g->player, g->battle_energy_cost)
                                                  : PlayerSpendEnergy(&g->player, g->battle_energy_cost));
                    if (paid) {
                        g->battle_energy_spent = true;
                        GameClearBattleOutcome(g);
                        ProgressionSave(&g->player);
                        if (GameBattlesOnServer(g)) {
                            GameRequestBattleStart(g);
                        } else {
                            GameStartBattlePlay(g, &g->player);
                            GameCommitBattleOutcome(g, g->battle_play.sim.player_won);
                        }
                    } else if (g->battle_is_pvp || !GameEnergyExceedsMax(g, g->battle_energy_cost)) {
                        GameOpenResourceDialogSilently(g, g->battle_is_pvp);
                    }
                }
                if (ba == BATTLE_UI_NEXT && !combat && !starting && GamePvpNextSquadEnters(g) &&
                    PvpSpendNext(&g->player.pvp, ServerNow())) {
                    ProgressionSave(&g->player);
                    GameMatchPvp(g, g->pvp_event, GAME_PVP_MATCHMAKING, true, g->pvp_return_screen);
                }
                leave |= ba == BATTLE_UI_RETREAT;
                bool battle_continue =
                    g->battle_back_continue ||
                    (!resource_modal && !g->battle_is_intro && UiClicksReachScreen() &&
                     (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)));
                g->battle_back_continue = false;
                if (g->battle_play.state == BP_END_SPLASH && battle_continue) {
                    g->battle_play.state = BP_SUMMARY;
                    g->battle_play.t = 0.0f;
                } else if (BattlePlayFinished(&g->battle_play) && battle_continue) {
                    g->battle_results_queued = true;
                }
                if (g->battle_results_queued && GameBattleLootSettled(g, dt)) {
                    g->battle_results_queued = false;
                    BattleResultsFlowStart(&g->battle_results, GameBattleResultsSnapshot(g));
                }
            }
            GameKeepBattleWhileStarting(g, &leave, &a);
            if (leave) {
                GameExitBattleTo(g, GameBattleReturnScreen(g));
            } else if (ba == BATTLE_UI_RUNES && !combat && !starting) {
                GameOpenBattleRunes(g);
            }
            GameHandleBattleRunesLeave(g, runes_leave);
            if (a == HUD_HOME) {
                GameExitBattleTo(g, SCREEN_HOME);
                a = HUD_NONE;
            }
            GameHandleHudAction(g, a);
            break;
        }
    }

    UiSetInputBlocked(false);
    HudAction popup_hud_action = HUD_NONE;
    EnergyDialogAction resource_dialog_action = ENERGY_DIALOG_ACTION_NONE;
    EnergyDialog *top_resource_dialog = GameTopResourceDialog(g);
    if (top_resource_dialog) {
        UiFrameBegin();
        GameFadePopupIn(g, GAME_POPUP_RESOURCE);
        resource_dialog_action = EnergyDialogDraw(top_resource_dialog, &g->player, true);
        UiFadeInEnd();
        Player popup_hud_player = g->player;
        if (g->screen == SCREEN_BATTLE && BattleResultsFlowActive(&g->battle_results) &&
            BattleResultsFlowTopUiVisible(&g->battle_results))
            popup_hud_player = BattleResultsFlowHudPlayer(&g->battle_results, &g->player);
        popup_hud_action = HudDraw(&g->hud, &popup_hud_player, resource_modal, false);
        UiFrameEnd();
    }
    if (g->notice.open) {
        UiFrameBegin();
        GameDrawNotice(g);
        UiFrameEnd();
    }
    if (OptionsPopupIsOpen(&g->options)) {
        UiFrameBegin();
        GameFadePopupIn(g, GAME_POPUP_OPTIONS);
        if (OptionsPopupDraw(&g->options) == OPTIONS_ACTION_RESTART) g->restart_requested = true;
        UiFadeInEnd();
        HudAction clicked = HudDraw(&g->hud, &g->player, true, g->screen == SCREEN_HOME);
        popup_hud_action = GameHudActionAfterPopup(clicked, HUD_OPTIONS, OptionsPopupIsOpen(&g->options));
        UiFrameEnd();
    } else if (ProfilePopupIsOpen(&g->profile)) {
        UiFrameBegin();
        const char *guild_name = GuildIsMember(&g->guild) ? g->guild.mine.summary.name : "";
        GameFadePopupIn(g, GAME_POPUP_PROFILE);
        if (ProfilePopupDraw(&g->profile, &g->player, guild_name) == PROFILE_ACTION_ACCOUNT_CHANGED)
            GameLeaveAccount(g);
        UiFadeInEnd();
        bool hud_interactive = !ProfilePopupModal(&g->profile);
        HudAction clicked = HudDraw(&g->hud, &g->player, hud_interactive, g->screen == SCREEN_HOME);
        popup_hud_action = GameHudActionAfterPopup(clicked, HUD_PROFILE, ProfilePopupIsOpen(&g->profile));
        UiFrameEnd();
    } else if (RenownViewIsOpen(&g->renown_view)) {
        UiFrameBegin();
        GameFadePopupIn(g, GAME_POPUP_RENOWN);
        RenownViewDraw(&g->renown_view, &g->player, true);
        UiFadeInEnd();
        HudAction clicked = HudDraw(&g->hud, &g->player, true, g->screen == SCREEN_HOME);
        popup_hud_action = GameHudActionAfterPopup(clicked, HUD_RENOWN, RenownViewIsOpen(&g->renown_view));
        UiFrameEnd();
    }
    if (BackendCredentialsRefused()) GameLeaveAccount(g);
    if (resource_dialog_action == ENERGY_DIALOG_ACTION_PVP) {
        EnergyDialogClose(&g->energy_dialog);
        EnergyDialogClose(&g->stamina_dialog);
        if (g->screen == SCREEN_BATTLE)
            GameExitBattleTo(g, SCREEN_PVP_HUB);
        else
            GameOpenPvpHub(g);
    }
    if (resource_dialog_action == ENERGY_DIALOG_ACTION_QUESTS) {
        EnergyDialogClose(&g->energy_dialog);
        EnergyDialogClose(&g->stamina_dialog);
        if (g->screen == SCREEN_BATTLE)
            GameExitBattleTo(g, SCREEN_QUESTS);
        else
            g->screen = SCREEN_QUESTS;
    }
    GameHandleHudAction(g, popup_hud_action);
    if (previous_screen == SCREEN_HEROES && g->screen != SCREEN_HEROES && g->screen != SCREEN_RUNES)
        GameClearSquadBonuses(g);
    if (previous_screen == SCREEN_FORTIFY && g->screen != SCREEN_FORTIFY) {
        FortifyPortraitsUnload(&g->fortify);
        HomeBackgroundMarkSquadStale(&g->scene);
    }
    if (previous_screen == SCREEN_CONSUME && g->screen != SCREEN_CONSUME) {
        HeroesBackgroundReloadSquad(&g->heroes_scene, &g->player);
        HomeBackgroundMarkSquadStale(&g->scene);
    }
    if (previous_screen != g->screen) MissionsSync(&g->player, &g->map);
    if (previous_screen == SCREEN_QUESTS && g->screen != SCREEN_QUESTS) QuestsClose(&g->quests);
    if (previous_screen == SCREEN_MISSIONS && g->screen != SCREEN_MISSIONS) MissionsClose(&g->missions, &g->hud);
    if (g->screen != SCREEN_HEROES && g->screen != SCREEN_GALLERY && GalleryPopupOpen(&g->gallery))
        GalleryClosePopup(&g->gallery);
    if (previous_screen == SCREEN_GALLERY && g->screen != SCREEN_GALLERY && g->screen != SCREEN_STORE)
        HomeBackgroundGalleryClear(&g->scene);
    if (previous_screen == SCREEN_NEXUS && g->screen != SCREEN_NEXUS && g->screen != SCREEN_BATTLE &&
        NexusRunComplete(&g->nexus, &g->player.nexus_run) && !g->nexus_award_waiting) {
        NexusAwardEscrow(&g->player, GameNexusRunEvent(g));
        ProgressionSave(&g->player);
        GameSubmitSimpleAction("nexus_award");
    }
    HudDrawCurrencyFlights(&g->hud, dt);
    GameDrawPvpRuleNotice(g);
    g->screen_drawn = g->screen;
    GameDrawTutorial(g, dt);
    GameDrawNamePrompt(g, dt);
    GameDrawLevelPacePrompt(g);
    GameDrawMaintenance(g);
    GameDrawClientUpdate(g);
    GameStopUnseenWispLoops(g);
}

void GameDestroy(Game *g) {
    LevelPacePromptClose(&g->level_pace_prompt);
    if (g->update_picture.id) UnloadTexture(g->update_picture);
    if (g->update_bar_track.id) UnloadTexture(g->update_bar_track);
    if (g->update_bar_fill.id) UnloadTexture(g->update_bar_fill);
    if (g->battle_is_intro) PlayerUnloadRoster(&g->intro_player);
    ConsumeCatalogUnload();
    FortifyDestroy(&g->fortify);
    FortifyCatalogUnload();
    PortraitOverlaysUnload();
    StoreDestroy(&g->store);
    GalleryDestroy(&g->gallery);
    RuneIconsUnload();
    GearIconsUnload();
    HeroStarsUnload();
    HeroesDestroy(&g->heroes);
    LocUnload();
    if (!g->account_changed) ProgressionSave(&g->player);
    BackendShutdown();
    PlayerUnloadRoster(&g->player);
    HomeBackgroundDestroy(&g->scene);
    HeroesBackgroundDestroy(&g->heroes_scene);
    NexusUnload(&g->nexus);
    BattleDestroy(&g->battle);
    UnitPoolClear();
    PassiveManifestUnload();
    AssetsUnload();
    ResourceShutdown();
}
