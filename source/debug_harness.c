typedef struct {
    const char *output;
    const char *screen;
    int frames_drawn;
    int capture_frame;
    bool flow_started;
    bool resource_opened;
    bool runes_seeded;
    int battle_runes_opened_frame;
    bool consume_opened;
    bool fortify_opened;
    bool gear_store;
} DebugShot;

#define DEBUG_SHOT_DEFAULT_FRAMES 90
#define DEBUG_NEXUS_SCENE_SETTLE_SECONDS 3.0f
#define DEBUG_NEXUS_DROP_STRIDE 2
#define DEBUG_EXPEDITION_LEVEL 30
#define DEBUG_EXPEDITION_LONG_AGO 3600
#define DEBUG_EXPEDITION_HALF_WAY 7200
#define DEBUG_EXPEDITION_JUST_LEFT 600
#define DEBUG_EXPEDITION_MYTHIC_LEVEL 60
#define DEBUG_EXPEDITION_SCROLL_TO_END 1.0e6f
#define DEBUG_EXPEDITION_CHAPTERS_DONE 3
#define DEBUG_TUTORIAL_SELECT_FRAME 5
#define DEBUG_PVP_TROPHIES 640
#define DEBUG_NO_DETAIL (-1)
#define DEBUG_PVP_FIGHT_SEED 7
#define DEBUG_PVP_BANNERS 320
#define DEBUG_PVP_MILESTONES 2
#define DEBUG_PVP_EVENT_SEARCH_CYCLES 400
#define DEBUG_PVP_EVENT_INTO_CYCLE 3600
#define DEBUG_PVP_BATTLES 5
#define DEBUG_PVP_BATTLE_SPACING 5400
#define DEBUG_PVP_DEFENSE_DELAY 90000
#define DEBUG_PVP_PLAYER_ATTACK_AGO 3600
#define DEBUG_PVP_PLAYER_TROPHY_SWING 31
#define DEBUG_BFX_DEFAULT_AGE 30
#define DEBUG_PACK_FUNDS 999999
static const char *const DEBUG_FACTION_SQUAD[SQUAD_FACTION_HEROES] = {
    "UNIT_CARTATHUG", "UNIT_STEN", "UNIT_MORRIGAN", "UNIT_THEARISHOK"
};
#define DEBUG_STAR_HERO "UNIT_DESIREDEMON"
#define DEBUG_STAR_RANK 7
#define DEBUG_REVEAL_STEPS_PER_SECOND 60.0f
#define DEBUG_RUNE_FX_START_FRAME 30
#define DEBUG_WINS_TO_MASTER 3
#define DEBUG_RESULTS_XP 20
#define DEBUG_RESULTS_GOLD 140
#define DEBUG_RENOWN_RANK 14
#define DEBUG_RENOWN_FREE_POINTS 3
#define DEBUG_RENOWN_RANK_PROGRESS 0.62f
#define DEBUG_VAULT_LOCKED 6200
#define DEBUG_VAULT_WALLET 8000
#define DEBUG_VAULT_UNLOCK_SECONDS (9LL * 86400LL + 4LL * 3600LL)
#define DEBUG_VAULT_UNCOLLECTED_HOURS 36
#define DEBUG_SECONDS_PER_HOUR 3600LL
#define DEBUG_LADDER_RIVALS                                                                                            \
    "{\"cycle\":%lld,\"players\":["                                                                                    \
    "{\"id\":\"isabela\",\"name\":\"Isabela\",\"level\":100,\"trophies\":6100,\"banners\":9600,\"renown_rank\":41,"    \
    "\"vault_tier\":3},"                                                                                               \
    "{\"id\":\"varric\",\"name\":\"Varric\",\"level\":100,\"trophies\":5975,\"banners\":9500,\"renown_rank\":33,"      \
    "\"vault_tier\":2},"                                                                                               \
    "{\"id\":\"aveline\",\"name\":\"Aveline\",\"level\":100,\"trophies\":5925,\"banners\":9400,\"renown_rank\":24},"   \
    "{\"id\":\"merrill\",\"name\":\"Merrill\",\"level\":100,\"trophies\":5875,\"banners\":9300,\"renown_rank\":12,"    \
    "\"vault_tier\":1},"                                                                                               \
    "{\"id\":\"fenris\",\"name\":\"Fenris\",\"level\":64,\"trophies\":5825,\"banners\":9200,\"renown_rank\":6},"       \
    "{\"id\":\"anders\",\"name\":\"Anders\",\"level\":8,\"trophies\":5775,\"banners\":9100}]}"
#define DEBUG_LADDER_WEEK_REPLY                                                                                        \
    "{\"players\":[],\"weekly\":{\"seconds_left\":%lld,\"rank\":%d,"                                                   \
    "\"finished\":{\"week\":1,\"rank\":%d,\"gems\":%d,\"claimed\":%s}}}"
#define DEBUG_LADDER_WEEK_LEFT (4 * NEXUS_SECONDS_PER_DAY + 20 * DEBUG_SECONDS_PER_HOUR)
#define DEBUG_LADDER_WEEK_RANK 37
#define DEBUG_LADDER_WEEK_CLOSED_RANK 64
#define DEBUG_DUEL_RIVAL                                                                                               \
    "{\"id\":\"isabela\",\"name\":\"Isabela\",\"level\":100,\"trophies\":900,\"renown_rank\":41,\"vault_tier\":3,"     \
    "\"hero_builds\":true,\"units\":[{\"slot\":0,\"id\":\"UNIT_VIVIENNE\",\"tier\":\"II\",\"level\":9,"                \
    "\"gear\":[\"augurs_witchstaff\",\"cobra_crown\",\"\",\"\",\"\"]},"                                                \
    "{\"slot\":1,\"id\":\"UNIT_ELVENMAGE\",\"tier\":\"I\",\"level\":2}],\"runes\":[]}"
#define DEBUG_RESULTS_SETTLE_FRAMES 10
#define DEBUG_MISSION_SUMMONS 600
#define DEBUG_MISSION_CONSUMES 60
#define DEBUG_MISSION_GOLD 45000
#define DEBUG_MISSION_SUMMON_SERIES 4
#define DEBUG_MISSION_CLAIM_FRAME 30
#define DEBUG_MISSION_CLAIMED_TIERS 3
#define DEBUG_MISSION_ROW_X 234.0f
#define DEBUG_MISSION_ROW_Y 141.0f
#define DEBUG_MISSION_ROW_WIDTH 816.0f
#define DEBUG_QUEST_CRITS 26
#define DEBUG_QUEST_CAMPAIGN_WINS 6
#define DEBUG_QUEST_CONSUMED 3
#define DEBUG_QUEST_WEEKLY_DAILIES 18
#define DEBUG_QUEST_ACTIVE_DAYS 4
#define DEBUG_QUEST_DAILY_CLAIMED 2
#define DEBUG_QUEST_WEEKLY_SCROLL 644.0f
#define DEBUG_MAINTENANCE_ANNOUNCED_SECONDS 754
#define DEBUG_MAINTENANCE_HOLDING_SECONDS 95
#define DEBUG_INSTALL_ENV "HOD_SHOT_INSTALL"
#define DEBUG_INSTALL_LIVE "live"
#define DEBUG_INSTALL_LIVE_FRAME_LIMIT 36000
#define DEBUG_INSTALL_PREVIEW_ROOT "build/update-preview"
#define DEBUG_INSTALL_PREVIEW_TOTAL_BYTES 100
#define DEBUG_INSTALL_PREVIEW_RECEIVED_BYTES 42

typedef struct {
    const char *name;
    ClientInstallPhase phase;
    ClientInstallError error;
} DebugInstallPreview;

static const DebugInstallPreview debug_install_previews[] = {
    {"offer", CLIENT_INSTALL_IDLE},
    {"downloading", CLIENT_INSTALL_DOWNLOADING},
    {"restarting", CLIENT_INSTALL_READY},
    {"failed", CLIENT_INSTALL_FAILED, CLIENT_INSTALL_ERROR_CORRUPT},
    {"offline", CLIENT_INSTALL_FAILED, CLIENT_INSTALL_ERROR_DOWNLOAD},
};

static const char DEBUG_UPDATE_AVAILABLE_RELEASE[] =
    "{\"latest\":\"v9.9.0\",\"minimum\":\"\",\"download_url\":\"https://hodareborn.com/#download\"}";
static const char DEBUG_UPDATE_REQUIRED_RELEASE[] =
    "{\"latest\":\"v9.9.0\",\"minimum\":\"v9.0.0\",\"download_url\":\"https://hodareborn.com/#download\"}";

static const Vector3 DEBUG_BFX_ORIGIN = {-0.526f, 1.87f, 15.886f};

static DebugShot DebugShotFromEnvironment(void) {
    return (DebugShot){
        .output = getenv("HOD_SHOT"),
        .screen = getenv("HOD_SHOT_SCREEN"),
        .capture_frame = EnvInt("HOD_SHOT_FRAMES", DEBUG_SHOT_DEFAULT_FRAMES),
    };
}

static bool DebugShotIs(const DebugShot *shot, const char *name) {
    return shot->screen && strcmp(shot->screen, name) == 0;
}

static bool DebugShotIsAny(const DebugShot *shot, const char *const *names, int count) {
    for (int i = 0; i < count; i++)
        if (DebugShotIs(shot, names[i])) return true;
    return false;
}

static bool DebugMousePosition(float *x, float *y) {
    const char *mouse = getenv("HOD_MOUSE");
    return mouse && sscanf(mouse, "%f,%f", x, y) == 2;
}

static void DebugRunModelLoadTest(const char *list_path) {
    bool quiet = EnvFlag("HOD_LOADTEST_QUIET");
    char *text = LoadFileText(list_path);
    int pass = 0, fail = 0;
    for (char *line = text ? strtok(text, "\r\n") : NULL; line; line = strtok(NULL, "\r\n")) {
        if (!line[0] || line[0] == '#') continue;
        Model model = LoadModel(line);
        int clip_count = 0, frames = 0;
        ModelAnimation *clips = LoadModelAnimations(line, &clip_count);
        if (clips) {
            for (int i = 0; i < clip_count; i++) {
                if (frames == 0 && clips[i].frameCount > 0 && IsModelAnimationValid(model, clips[i]))
                    frames = clips[i].frameCount;
                UnloadModelAnimation(clips[i]);
            }
            MemFree(clips);
        }
        bool ok = model.meshCount > 0 && frames > 0;
        const char *why = "";
        if (model.meshCount <= 0)
            why = "no mesh";
        else if (frames == 0)
            why = "no usable idle clip";
        if (!quiet || !ok)
            printf(
                "LOADTEST %-4s meshes=%d frames=%d %-20s | %s\n", ok ? "OK" : "FAIL", model.meshCount, frames, why, line
            );
        if (model.meshCount > 0) UnloadModel(model);
        ok ? pass++ : fail++;
    }
    if (text) UnloadFileText(text);
    printf("LOADTEST DONE pass=%d fail=%d\n", pass, fail);
}

static void DebugRenderNexusScene(const char *scene_name) {
    static NexusBackground bg;
    NexusBackgroundLoad(&bg, EnvFlag("HOD_GAUNTLET_SCENE") ? GAUNTLET_SCENES_PATH : NEXUS_SCENES_PATH, scene_name);
    float art_lo = 0.0f, art_hi = 0.0f;
    NexusBackgroundFitView(&bg, NULL, 0, 0.0f, 1.0f);
    NexusBackgroundScrollLimits(&bg, &art_lo, &art_hi);
    NexusBackgroundSetScroll(&bg, Clamp(EnvFloat("HOD_NEXUS_SCROLL", NexusBackgroundHomeX(&bg)), art_lo, art_hi));
    TraceLog(LOG_INFO, "Nexus: %s art scroll limits [%.2f, %.2f]", scene_name, art_lo, art_hi);
    for (float settled = 0.0f; settled < DEBUG_NEXUS_SCENE_SETTLE_SECONDS; settled += MAP_SCENE_STEP)
        NexusBackgroundUpdate(&bg, MAP_SCENE_STEP);
    for (int frame = 0; frame < 4; frame++) {
        WindowBeginFrame();
        ClearBackground(BLACK);
        BeginMode3D(bg.cam);
        NexusBackgroundDraw(&bg);
        EndMode3D();
        WindowEndFrame();
    }
    const char *output = getenv("HOD_SHOT");
    if (output) TakeScreenshot(GetFileName(output));
    NexusBackgroundUnload(&bg);
}

static void DebugAdvanceItemReveal(Store *store) {
    int dismissals = EnvInt("HOD_REVEAL_DISMISSALS", 0);
    int steps = (int)(EnvFloat("HOD_REVEAL_TIME", 2.0f) * DEBUG_REVEAL_STEPS_PER_SECOND);
    for (int step = 0; step < steps; step++) {
        StoreAdvanceItemReveal(store, 1.0f / DEBUG_REVEAL_STEPS_PER_SECOND);
        if (store->item_details >= 0 && dismissals-- > 0) StoreDismissItemDetails(store);
    }
    TraceLog(
        LOG_WARNING,
        "Reveal: started %d of %d, details %d, pending %d",
        store->item_reveal_next,
        store->item_result_count,
        store->item_details,
        store->item_details_pending
    );
}

static void DebugSeedVault(Player *player) {
    long long now = ServerNow();
    long long locked = EnvInt("HOD_VAULT_LOCKED", DEBUG_VAULT_LOCKED);
    player->gems = EnvInt("HOD_VAULT_WALLET", DEBUG_VAULT_WALLET);
    player->vault = (PlayerVault){0};
    if (locked <= 0) return;
    long long since =
        now - EnvInt("HOD_VAULT_UNCOLLECTED_HOURS", DEBUG_VAULT_UNCOLLECTED_HOURS) * DEBUG_SECONDS_PER_HOUR;
    long long unlocks_in = EnvInt("HOD_VAULT_UNLOCKED", 0) ? -1 : DEBUG_VAULT_UNLOCK_SECONDS;
    player->vault = (PlayerVault){
        .locked = locked,
        .unlocks_at = now + unlocks_in,
        .accrued_at = since,
        .claimed_at = since,
    };
}

static void DebugShowStorePackInfo(Store *store, Player *player) {
    int pack = EnvInt("HOD_STORE_INFO", -1);
    if (pack < 0 || pack >= store->pack_count) return;
    store->info_pack = pack;
    const char *counter = StorePackPityCounter(&store->packs[pack]);
    PlayerSetPacksSinceLegendary(player, counter, EnvInt("HOD_PACKS_SINCE_LEGENDARY", 0));
    for (int stars = STORE_STAR_GUARANTEE_LOWEST_STARS; stars <= STORE_LEGENDARY_STAR_MAX; stars++)
        if (StorePackHasStarGuarantee(&store->packs[pack], stars))
            PlayerSetPacksSinceStarGuarantee(player, counter, stars, EnvInt("HOD_PACKS_SINCE_STAR_GUARANTEE", 0));
}

static void DebugPrepareStore(Game *game, DebugShot *shot) {
    static const char *const names[] = {
        "store",
        "store_heroes",
        "store_gems",
        "store_gems_processing",
        "store_gems_purchased",
        "store_items",
        "store_featured",
        "store_vault",
        "store_vault_deposit",
        "store_vault_withdraw",
        "store_voucher",
        "store_gem_confirm",
        "pack",
        "pack_reveal",
        "pack_summary",
    };
    if (!DebugShotIsAny(shot, names, (int)(sizeof(names) / sizeof(names[0])))) return;
    game->screen = SCREEN_STORE;
    if (!shot->flow_started) {
        StoreOpen(&game->store);
        game->store.clock_override = EnvInt("HOD_STORE_NOW", 0);
        game->store.scroll = EnvFloat("HOD_STORE_SCROLL", 0.0f);
        game->store.bullet_time = EnvFloat("HOD_STORE_BULLET_TIME", 0.0f);
        for (int voucher = 0; voucher < game->store.voucher_count; voucher++)
            game->player.pack_vouchers[voucher] = EnvInt("HOD_VOUCHERS", 0);
        DebugShowStorePackInfo(&game->store, &game->player);
        if (DebugShotIs(shot, "store_heroes")) {
            game->store.view = STORE_VIEW_HEROES;
        } else if (DebugShotIs(shot, "store_gems")) {
            game->store.view = STORE_VIEW_GEMS;
        } else if (DebugShotIs(shot, "store_gems_processing") || DebugShotIs(shot, "store_gems_purchased")) {
            game->store.view = STORE_VIEW_GEMS;
            StoreBeginGemPurchase(&game->store, Clamp(EnvInt("HOD_PACK", 2), 0, STORE_GEM_SKU_COUNT - 1));
            if (DebugShotIs(shot, "store_gems_purchased"))
                StoreAdvanceGemPurchase(&game->store, STORE_GEM_PAYMENT_SECONDS);
        } else if (DebugShotIs(shot, "store_items")) {
            game->store.view = STORE_VIEW_ITEMS;
        } else if (DebugShotIs(shot, "store_featured")) {
            game->store.view = STORE_VIEW_FEATURED;
        } else if (strncmp(shot->screen, "store_vault", strlen("store_vault")) == 0) {
            game->store.view = STORE_VIEW_VAULT;
            DebugSeedVault(&game->player);
            if (DebugShotIs(shot, "store_vault_deposit")) game->store.dialog = STORE_DIALOG_VAULT_DEPOSIT;
            if (DebugShotIs(shot, "store_vault_withdraw")) game->store.dialog = STORE_DIALOG_VAULT_WITHDRAW;
        } else if (DebugShotIs(shot, "store_voucher") || DebugShotIs(shot, "store_gem_confirm")) {
            game->store.view = STORE_VIEW_HEROES;
            game->store.pending_pack = Clamp(EnvInt("HOD_PACK", 0), 0, game->store.pack_count - 1);
            game->store.dialog = DebugShotIs(shot, "store_voucher") ? STORE_DIALOG_VOUCHER : STORE_DIALOG_CONFIRM_GEMS;
        } else if (!DebugShotIs(shot, "store")) {
            int pack = Clamp(EnvInt("HOD_PACK", STORE_PACK_CHAMPION), 0, game->store.pack_count - 1);
            game->player.gold = DEBUG_PACK_FUNDS;
            game->player.gems = DEBUG_PACK_FUNDS;
            bool purchased = StoreTryPurchase(&game->store, &game->player, &game->heroes, pack);
            if (purchased && (DebugShotIs(shot, "pack_reveal") || DebugShotIs(shot, "pack_summary"))) {
                if (EnvFlag("HOD_PACK_INDEX")) {
                    game->store.reveal_index = Clamp(EnvInt("HOD_PACK_INDEX", 0), 0, game->store.result_count - 1);
                    game->store.loaded_reveal_index = -1;
                }
                game->store.view = STORE_VIEW_RESULT;
                game->store.phase_time = STORE_OPEN_COMPLETE;
                game->store.result_time = 1.0f;
            }
        }
        shot->flow_started = true;
    }
    if (EnvFlag("HOD_PACK_TIME") && game->store.view == STORE_VIEW_OPENING)
        game->store.phase_time = EnvFloat("HOD_PACK_TIME", 0.0f);
}

static int DebugNexusEvent(const Game *game) {
    const char *want = getenv("HOD_NEXUS");
    int event = want ? NexusFindEvent(&game->nexus, want) : 0;
    return event < 0 ? 0 : event;
}

static void DebugStartGauntlet(Game *game, int difficulty, int step) {
    const NexusDifficulty *d = NexusDifficultyAt(&game->nexus, NEXUS_GAUNTLET_EVENT, difficulty);
    if (!d) TraceLog(LOG_FATAL, "HOD_NEXUS_DIFF=%d is out of range for the gauntlet", difficulty);
    PlayerGauntlet *gauntlet = &game->player.gauntlet;
    GauntletUnlock(&game->player, ServerNow() - EnvInt("HOD_GAUNTLET_ELAPSED", 0));
    gauntlet->remaining_runs = EnvInt("HOD_GAUNTLET_RUNS", gauntlet->remaining_runs);
    if (step <= 1) return;
    GauntletCommitRun(gauntlet, GauntletMapFind(d->id));
    gauntlet->run.current_node_step = Clamp(step, 1, d->node_count);
    PlayerGauntletMapEnsure(gauntlet, d->id)->best_step = EnvInt("HOD_GAUNTLET_BEST", step - 1);
}

static void DebugPrepareGauntletMap(Game *game, int difficulty) {
    int step = EnvInt("HOD_NEXUS_STEP", 1);
    DebugStartGauntlet(game, difficulty, step);
    NexusEnterMap(&game->nexus, &game->player, NEXUS_GAUNTLET_EVENT, difficulty);
    if (EnvFlag("HOD_NEXUS_COMPLETE")) NexusBeginGauntletCompletion(&game->nexus, difficulty);
    if (EnvFlag("HOD_GAUNTLET_WON")) {
        game->nexus.gauntlet_won_step = step - 1;
        GameStartGauntletAnimation(game);
    }
    if (EnvFlag("HOD_NEXUS_DIALOG")) game->nexus.dialog = (NexusDialog)EnvInt("HOD_NEXUS_DIALOG", 0);
    if (EnvFlag("HOD_NEXUS_QUIT")) game->nexus.dialog = NEXUS_DIALOG_QUIT;
}

static void DebugPrepareNexus(Game *game, DebugShot *shot) {
    if (!DebugShotIs(shot, "nexus")) return;
    game->screen = SCREEN_NEXUS;
    if (EnvFlag("HOD_NEXUS_PREVIEW_TIME")) {
        game->nexus.preview_node = game->nexus.selected_node;
        game->nexus.preview_time = EnvFloat("HOD_NEXUS_PREVIEW_TIME", 0.0f);
        game->nexus.loot_time = game->nexus.preview_time;
    }
    if (shot->flow_started) return;
    int event = DebugNexusEvent(game);
    int difficulty = EnvInt("HOD_NEXUS_DIFF", 0);
    if (NexusEventIsGauntlet(event)) {
        DebugPrepareGauntletMap(game, difficulty);
        shot->flow_started = true;
        return;
    }
    NexusEnterMap(&game->nexus, &game->player, event, difficulty);
    const NexusDifficulty *d = NexusActiveDifficulty(&game->nexus);
    int step = Clamp(EnvInt("HOD_NEXUS_STEP", 1), 1, d ? d->node_count : 1);
    game->player.nexus_run.current_node_step = step;
    game->player.nexus_run.committed = step > 1;
    for (int i = 0; i < step - 1; i++) {
        game->player.nexus_run.nodes[i].wins = 1;
        game->player.nexus_run.escrow_gold += d->nodes[i].gold;
        game->player.nexus_run.escrow_xp += d->nodes[i].xp;
        if (d->nodes[i].drop_count > 0) {
            NexusDrop drop = d->nodes[i].drops[(i * DEBUG_NEXUS_DROP_STRIDE) % d->nodes[i].drop_count];
            game->player.nexus_run.escrow_drops[drop.kind][drop.rarity]++;
        }
    }
    if (EnvFlag("HOD_NEXUS_COMPLETE")) {
        game->player.nexus_run.committed = true;
        game->player.nexus_run.nodes[step - 1].wins = 1;
        game->player.nexus_run.escrow_gold += d->nodes[step - 1].gold;
        game->player.nexus_run.escrow_xp += d->nodes[step - 1].xp;
        game->player.nexus_run.escrow_potions = EnvInt("HOD_NEXUS_POTIONS", 2);
        int kind = Clamp(EnvInt("HOD_NEXUS_DROP_KIND", NEXUS_DROP_HERO), NEXUS_DROP_HERO, NEXUS_DROP_KINDS - 1);
        game->player.nexus_run.escrow_drops[kind][EnvInt("HOD_NEXUS_RARITY", RARITY_RARE)] =
            EnvInt("HOD_NEXUS_UNITS", 3);
    }
    if (EnvFlag("HOD_NEXUS_REVIVE")) {
        game->player.nexus_run.committed = true;
        game->player.nexus_run.reset = true;
        game->player.potions = EnvInt("HOD_NEXUS_POTIONS_HELD", game->player.potions);
    }
    NexusEnterMap(&game->nexus, &game->player, event, difficulty);
    if (EnvFlag("HOD_NODE_WON") && step > 1) NexusBeginProgressionAnimation(&game->nexus, step - 1, step);
    if (EnvFlag("HOD_NEXUS_QUIT")) game->nexus.dialog = NEXUS_DIALOG_QUIT;
    if (EnvFlag("HOD_NEXUS_DIALOG")) game->nexus.dialog = (NexusDialog)EnvInt("HOD_NEXUS_DIALOG", 0);
    if (EnvFlag("HOD_NEXUS_RECAP")) GameOpenNexusRecap(game);
    shot->flow_started = true;
}

static void DebugPrepareNews(Game *game, DebugShot *shot) {
    bool event_popup = DebugShotIs(shot, "news_event");
    bool announcement_popup = DebugShotIs(shot, "news_announcement");
    if (!event_popup && !announcement_popup && !DebugShotIs(shot, "news")) return;
    game->screen = SCREEN_HOME;
    if (EnvFlag("HOD_NEWS_ZOOM")) {
        game->news.zoom = NEWS_ZOOM_OPENING;
        game->news.zoom_progress = EnvFloat("HOD_NEWS_ZOOM", 0.0f);
    }
    if (shot->flow_started) return;
    if (event_popup) {
        NewsOpenEvent(&game->news, &game->nexus, &game->player, DebugNexusEvent(game));
    } else if (announcement_popup) {
        NewsCollect(&game->news, &game->nexus, &game->player, ServerNow());
        if (game->news.message_count > 0 && NewsIsAnnouncement(&game->news.messages[0]))
            NewsOpenMessage(&game->news, &game->news.messages[0], false);
    } else {
        NewsOpen(&game->news, &game->player);
    }
    shot->flow_started = true;
}

static void DebugPrepareQuestLadder(Game *game, const DebugShot *shot) {
    if (!DebugShotIs(shot, "quests_ladder")) return;
    game->screen = SCREEN_QUESTS;
    if (NexusEventIsGauntlet(DebugNexusEvent(game)) && game->player.gauntlet.unlocked_at == 0)
        DebugStartGauntlet(game, EnvInt("HOD_NEXUS_DIFF", 0), EnvInt("HOD_NEXUS_STEP", 1));
    QuestsOpenLadder(&game->quests, DebugNexusEvent(game));
}

static void DebugPrepareCampaignMap(Game *game, DebugShot *shot) {
    if (!DebugShotIs(shot, "map")) return;
    game->screen = SCREEN_MAP;
    if (EnvFlag("HOD_MAP_TRAY")) game->map.tray_open = true;
    const char *map_number = getenv("HOD_MAP");
    if (!map_number || shot->flow_started) return;
    int map_index = Clamp(atoi(map_number) - 1, 0, game->map.map_count - 1);
    for (int i = 0; i < map_index; i++) {
        int boss = CampaignBossNodeIndex(&game->map, i);
        game->player.campaign_progress.node_completions[i][boss] = 1;
    }
    int selected = Clamp(EnvInt("HOD_NODE", 1) - 1, 0, game->map.maps[map_index].node_count - 1);
    for (int node = 0; node < selected; node++) game->player.campaign_progress.node_completions[map_index][node] = 1;
    CampaignSelectMap(&game->map, &game->player.campaign_progress, map_index);
    int wins = EnvInt("HOD_NODE_WINS", 0);
    if (wins > 0) {
        game->player.campaign_progress.node_completions[map_index][selected] = wins;
        game->map.selected_node = selected;
        game->map.scroll_map = map_index;
    }
    if (EnvFlag("HOD_NODE_WON") && selected > 0)
        CampaignBeginProgressionAnimation(&game->map, map_index, selected - 1, map_index, selected);
    shot->flow_started = true;
}

static void DebugPrepareChallengeReveal(Game *game, DebugShot *shot) {
    if (!DebugShotIs(shot, "map_progress_challenge")) return;
    game->screen = SCREEN_MAP;
    if (shot->flow_started) return;
    PlayerCampaignProgress *progress = &game->player.campaign_progress;
    int map_index = Clamp(EnvInt("HOD_MAP", 2) - 1, 0, game->map.map_count - 1);
    for (int map = 0; map <= map_index; map++) {
        int boss = CampaignBossNodeIndex(&game->map, map);
        for (int node = map < map_index ? boss : 0; node <= boss; node++) progress->node_completions[map][node] = 1;
    }
    int boss = CampaignBossNodeIndex(&game->map, map_index);
    progress->campaign_index = map_index;
    progress->node_index = CampaignFrontierForMap(&game->map, progress, map_index);
    CampaignBeginProgressionAnimation(&game->map, map_index, boss, map_index, progress->node_index);
    shot->flow_started = true;
}

static void DebugPrepareMapProgress(Game *game, DebugShot *shot) {
    DebugPrepareChallengeReveal(game, shot);
    bool is_new = DebugShotIs(shot, "map_progress_new");
    if (!is_new && !DebugShotIs(shot, "map_progress")) return;
    game->screen = SCREEN_MAP;
    if (shot->flow_started) return;
    PlayerCampaignProgress *progress = &game->player.campaign_progress;
    if (is_new) {
        int boss = CampaignBossNodeIndex(&game->map, 0);
        for (int i = 0; i <= boss; i++) progress->node_completions[0][i] = 1;
        progress->campaign_index = 1;
        progress->node_index = 0;
        CampaignBeginProgressionAnimation(&game->map, 0, boss, 1, 0);
    } else {
        progress->node_completions[0][0] = 1;
        progress->campaign_index = 0;
        progress->node_index = 1;
        CampaignBeginProgressionAnimation(&game->map, 0, 0, 0, 1);
    }
    shot->flow_started = true;
}

static void DebugPrepareNexusBattle(Game *game, const DebugShot *shot) {
    if (!DebugShotIs(shot, "nexus_battle")) return;
    game->screen = SCREEN_BATTLE;
    if (game->battle.squads_loaded) {
        const char *fight_seed = getenv("HOD_FIGHT");
        if (fight_seed && !BattlePlayActive(&game->battle_play))
            BattlePlayStart(&game->battle_play, &game->battle, &game->player, (unsigned)atoi(fight_seed));
        return;
    }
    int difficulty = EnvInt("HOD_NEXUS_DIFF", 0);
    if (NexusEventIsGauntlet(DebugNexusEvent(game))) DebugStartGauntlet(game, difficulty, EnvInt("HOD_NEXUS_STEP", 1));
    NexusEnterMap(&game->nexus, &game->player, DebugNexusEvent(game), difficulty);
    const NexusDifficulty *d = NexusActiveDifficulty(&game->nexus);
    if (!d) TraceLog(LOG_FATAL, "HOD_NEXUS_DIFF=%d is out of range for this event", difficulty);
    int step = EnvInt("HOD_NEXUS_STEP", 1);
    game->nexus.selected_node = Clamp(step - 1, 0, d->node_count - 1);
    game->battle_is_nexus = true;
    game->battle_node_index = game->nexus.selected_node;
    GameEnterSelectedNexusBattle(game);
}

static void DebugEnterCampaignBattle(Game *game) {
    char map_id[32] = "PVE_MAP_01";
    int step = 1;
    const char *node = getenv("HOD_NODE");
    if (node) sscanf(node, "%31[^:]:%d", map_id, &step);
    const char *arena = getenv("HOD_BATTLE_ARENA");
    BattleArenaUse(&game->battle.arena, arena ? arena : BattleArenaPick());
    BattleEnterNode(&game->battle, &game->player, map_id, step);
    BattleUiEnterNode(
        &game->battle_ui,
        &game->player,
        &game->battle.enemy_roster,
        CampaignFindNode(&game->map, map_id, step),
        map_id,
        step
    );
    const char *sim_seed = getenv("HOD_SIM");
    if (sim_seed) {
        static BattleSim sim;
        BattleSimRun(&sim, &game->player, &game->battle.enemy_roster, (unsigned)atoi(sim_seed));
        BattleSimDump(&sim);
    }
    const char *fight_seed = getenv("HOD_FIGHT");
    if (fight_seed && !BattlePlayActive(&game->battle_play)) {
        BattlePlayStart(&game->battle_play, &game->battle, &game->player, (unsigned)atoi(fight_seed));
        if (EnvFlag("HOD_FAST")) BattlePlayToggleSpeed(&game->battle_play);
        const char *splash = getenv("HOD_SPLASH");
        if (splash) {
            game->battle_play.won = strncmp(splash, "win", 3) == 0;
            game->battle_play.state = strstr(splash, "summary") ? BP_SUMMARY : BP_END_SPLASH;
            BattleUiSetNewMapOnWin(&game->battle_ui, EnvFlag("HOD_SPLASH_NEW_MAP"));
        }
    }
    if (EnvFlag("HOD_TACTICAL")) BattleUiSetTactical(&game->battle_ui, &game->battle, true);
    int plate_side = 0, plate_slot = 0;
    const char *plate = getenv("HOD_PLATE");
    if (plate && sscanf(plate, "%d,%d", &plate_side, &plate_slot) == 2 && plate_side >= 0 && plate_side < 2 &&
        plate_slot >= 0 && plate_slot < SQUAD_SLOT_COUNT && game->battle_ui.plates[plate_side][plate_slot].ch)
        BattleUiOpenPlateDetails(&game->battle_ui, &game->battle_ui.plates[plate_side][plate_slot]);
}

static BattleSquadLeveling DebugSquadLeveling(const Player *player, int xp) {
    BattleSquadLeveling leveling;
    BattleSquadLevelingSnapshotPre(&leveling, player);
    for (int i = 0; i < leveling.count; i++) {
        Character hero = player->roster[leveling.heroes[i].roster_index];
        ConsumeAwardHeroXp(&hero, xp);
        leveling.heroes[i].post = BattleHeroStatsOf(&hero);
    }
    return leveling;
}

static LevelPace DebugLevelPace(void) {
    return EnvFlag("HOD_CLASSIC") ? LEVEL_PACE_CLASSIC : LEVEL_PACE_ACCELERATED;
}

static BattleResultsPresentation DebugResultsPresentation(const DebugShot *shot, const Player *player) {
    bool loss = DebugShotIs(shot, "results_loss");
    BattleResultsPresentation presentation = {
        .victory = !loss,
        .xp = loss ? 0 : EnvInt("HOD_RESULTS_XP", DEBUG_RESULTS_XP),
        .bonus_xp = EnvInt("HOD_RESULTS_BONUS_XP", 0),
        .gold = loss ? 0 : EnvInt("HOD_RESULTS_GOLD", DEBUG_RESULTS_GOLD),
        .bonus_gold = EnvInt("HOD_RESULTS_BONUS_GOLD", 0),
        .trophy_delta = EnvInt("HOD_RESULTS_TROPHIES", 0),
        .completion_gold = loss ? 0 : DEBUG_RESULTS_GOLD,
        .completions_pre = 1,
        .completions_post = 2,
        .wins_to_master = DEBUG_WINS_TO_MASTER,
        .squad = DebugSquadLeveling(player, loss ? 0 : DEBUG_RESULTS_XP),
    };
    if (DebugShotIs(shot, "levelup")) {
        bool classic = DebugLevelPace() == LEVEL_PACE_CLASSIC;
        presentation.player_level_post = EnvInt("HOD_LEVEL", 2);
        presentation.player_level_pre = presentation.player_level_post - 1;
        presentation.energy_max_delta = 1;
        if (classic)
            presentation.level_payout =
                ClassicLevelPayout(presentation.player_level_pre, presentation.player_level_post);
        presentation.level_cap_title = classic && presentation.player_level_post == PLAYER_MAX_LEVEL;
    } else if (DebugShotIs(shot, "renown_rankup")) {
        presentation.renown_rank_post = EnvInt("HOD_RENOWN_RANK", DEBUG_RENOWN_RANK);
        presentation.renown_rank_pre = presentation.renown_rank_post - 1;
        presentation.renown_gems = RenownRankGems();
    } else if (DebugShotIs(shot, "completion")) {
        presentation.first_win = true;
        presentation.completions_pre = 0;
        presentation.completions_post = 1;
    } else if (DebugShotIs(shot, "completion_mastery")) {
        presentation.mastered = true;
        presentation.gems = CAMPAIGN_OFFLINE_MASTERY_GEMS;
        presentation.completion_mastery_gems = CAMPAIGN_OFFLINE_MASTERY_GEMS;
        presentation.completions_pre = DEBUG_WINS_TO_MASTER - 1;
        presentation.completions_post = DEBUG_WINS_TO_MASTER;
    } else if (DebugShotIs(shot, "results_repeat")) {
        presentation.completions_pre = DEBUG_WINS_TO_MASTER;
        presentation.completions_post = DEBUG_WINS_TO_MASTER + 1;
    } else if (DebugShotIs(shot, "results_challenge")) {
        char map_id[32] = "PVE_MAP_02";
        const char *node = getenv("HOD_NODE");
        if (node) sscanf(node, "%31[^:]", map_id);
        const char *drop = getenv("HOD_DROP");
        ChallengeDropKind kind = drop && !strncmp(drop, "UNIT_", 5) ? CHALLENGE_DROP_UNIT : CHALLENGE_DROP_RUNE;
        presentation.grind = true;
        presentation.challenge_drop.drop = ChallengeDropFind(ChallengeDropsForMap(map_id), kind, drop);
    }
    return presentation;
}

static void DebugSeedRenown(Player *player, int rank, int free_points);

static void DebugSeedPlayerDefense(PlayerPvp *pvp, const char *id, const char *name, bool won, bool event) {
    long long at = (long long)time(NULL) - DEBUG_PVP_PLAYER_ATTACK_AGO;
    PlayerPvpBattle line = {.at = at, .level = 100, .defense = true, .won = won, .event = event};
    if (!event) line.trophy_delta = won ? DEBUG_PVP_PLAYER_TROPHY_SWING : -DEBUG_PVP_PLAYER_TROPHY_SWING;
    StrCopy(line.opponent_id, sizeof(line.opponent_id), id);
    StrCopy(line.opponent, sizeof(line.opponent), name);
    PvpHistoryPush(pvp, &line);
}

static void DebugSeedPlayerAttacks(PlayerPvp *pvp, bool event) {
    PvpNoteAttack(pvp, "varric", (long long)time(NULL) - DEBUG_PVP_PLAYER_ATTACK_AGO);
    DebugSeedPlayerDefense(pvp, "varric", "Varric", true, event);
    DebugSeedPlayerDefense(pvp, "isabela", "Isabela", false, event);
}

static void DebugSeedLadderRivals(Game *game) {
    cJSON *reply = cJSON_Parse(TextFormat(DEBUG_LADDER_RIVALS, PvpEventCycle((long long)time(NULL))));
    PvpLadderAdopt(&pvp_ladder, reply);
    PvpEventLadderAdopt(&pvp_event_ladder, reply);
    cJSON_Delete(reply);
    PvpNoteAttack(&game->player.pvp, "varric", (long long)time(NULL) - DEBUG_PVP_PLAYER_ATTACK_AGO);
    DebugSeedRenown(&game->player, EnvInt("HOD_RENOWN_RANK", DEBUG_RENOWN_RANK), 0);
}

static void DebugOpenEnemyDetail(Game *game) {
    int slot = EnvInt("HOD_DETAIL", DEBUG_NO_DETAIL);
    BattleUi *ui = &game->battle_ui;
    if (slot < 0 || slot >= SQUAD_SLOT_COUNT || ui->detail_open || !ui->plates[1][slot].ch) return;
    BattleUiSetTacticalEx(ui, &game->battle, true, false);
    BattleUiOpenPlateDetails(ui, &ui->plates[1][slot]);
    ui->detail_gear_slot = EnvInt("HOD_DETAIL_GEAR", GEAR_NO_WORN_SLOT);
}

static bool DebugPrepareDuel(Game *game, DebugShot *shot) {
    if (!DebugShotIs(shot, "pvp_duel")) return false;
    game->screen = SCREEN_BATTLE;
    if (game->battle.squads_loaded) {
        DebugOpenEnemyDetail(game);
        return true;
    }
    cJSON *reply = cJSON_Parse(DEBUG_DUEL_RIVAL);
    GuildHandleDuel(&game->guild, reply);
    cJSON_Delete(reply);
    DebugSeedRenown(&game->player, EnvInt("HOD_RENOWN_RANK", DEBUG_RENOWN_RANK), 0);
    GameEnterFixedPvpBattle(game, GameDuelOpponent(game), -1, false, SCREEN_MISSIONS);
    return true;
}

static void DebugPinPvpEvent(const char *title_key) {
    if (!title_key || !title_key[0]) return;
    long long now = (long long)time(NULL);
    long long cycle = PvpEventCycle(now);
    for (long long step = 0; step < DEBUG_PVP_EVENT_SEARCH_CYCLES; step++) {
        if (strcasecmp(PvpEventForCycle(cycle + step)->title_key, title_key)) continue;
        ServerNowShift(PvpEventCycleStart(cycle + step) + DEBUG_PVP_EVENT_INTO_CYCLE - now);
        return;
    }
    TraceLog(LOG_WARNING, "Debug: no PvP event %s comes up", title_key);
}

static void DebugSeedLadderWeek(const DebugShot *shot) {
    int closed_rank = EnvInt("HOD_LADDER_CLOSED_RANK", DEBUG_LADDER_WEEK_CLOSED_RANK);
    int bracket = PvpLadderBracketForRank(closed_rank);
    bool claimed = DebugShotIs(shot, "goals_events_ladder_claimed");
    bool paid = (claimed || DebugShotIs(shot, "goals_events_ladder")) && bracket != PVP_LADDER_NO_BRACKET;
    cJSON *reply = cJSON_Parse(TextFormat(
        DEBUG_LADDER_WEEK_REPLY,
        (long long)DEBUG_LADDER_WEEK_LEFT,
        EnvInt("HOD_LADDER_RANK", DEBUG_LADDER_WEEK_RANK),
        closed_rank,
        paid ? PvpTableEnsure()->ladder_rewards.brackets[bracket].gems : 0,
        claimed ? "true" : "false"
    ));
    PvpLadderAdopt(&pvp_ladder, reply);
    cJSON_Delete(reply);
}

static void DebugPreparePvp(Game *game, DebugShot *shot) {
    if (DebugPrepareDuel(game, shot)) return;
    if (DebugShotIsAny(shot, (const char *const[]){"pvp_hub", "pvp_hub_online"}, 2)) {
        if (shot->frames_drawn == 0) GameOpenPvpHub(game);
        if (shot->frames_drawn == 0 && !DebugShotIs(shot, "pvp_hub")) DebugSeedLadderWeek(shot);
        game->screen = SCREEN_PVP_HUB;
        return;
    }
    static const struct {
        const char *screen;
        PvpEventTab tab;
    } event_shots[] = {
        {"pvp_event", PVP_EVENT_TAB_EVENT},
        {"pvp_event_banners", PVP_EVENT_TAB_BANNERS},
        {"pvp_event_rivals", PVP_EVENT_TAB_BANNERS},
        {"pvp_event_rewards", PVP_EVENT_TAB_REWARDS},
        {"pvp_event_battles", PVP_EVENT_TAB_BATTLES},
    };
    const PvpEventTab *event_tab = NULL;
    for (size_t i = 0; i < sizeof(event_shots) / sizeof(event_shots[0]); i++)
        if (DebugShotIs(shot, event_shots[i].screen)) event_tab = &event_shots[i].tab;
    if (event_tab) {
        if (shot->frames_drawn == 0) {
            DebugPinPvpEvent(getenv("HOD_PVP_EVENT"));
            PvpEventSync(&game->player.pvp, ServerNow());
            game->player.pvp.event.banners = DEBUG_PVP_BANNERS;
            game->player.pvp.event.milestones_paid = DEBUG_PVP_MILESTONES;
            if (DebugShotIs(shot, "pvp_event_rivals")) DebugSeedLadderRivals(game);
            GameOpenPvpEvent(game);
            game->pvp_event_view.tab = *event_tab;
            if (EnvFlag("HOD_PVP_RULE_NOTICE")) GameMatchPvp(game, true, GAME_PVP_MATCHMAKING, false, SCREEN_PVP_EVENT);
            if (*event_tab == PVP_EVENT_TAB_BATTLES) {
                long long now = ServerNow();
                PlayerPvp *pvp = &game->player.pvp;
                PvpOpponent opponent = PvpEventOpponentGenerate(
                    PlayerPvpLevel(&game->player), pvp->trophies, pvp->event.banners, now, 0, 1
                );
                PvpRecordEventAttack(pvp, &opponent, true, now);
                DebugSeedPlayerAttacks(pvp, true);
            }
        }
        game->screen = SCREEN_PVP_EVENT;
        return;
    }
    if (!DebugShotIsAny(
            shot,
            (const char *const[]){"pvp_match", "pvp_fight", "pvp_results", "pvp_event_match", "pvp_event_results"},
            5
        ))
        return;
    game->screen = SCREEN_BATTLE;
    if (!game->battle.squads_loaded) {
        game->player.pvp.trophies = DEBUG_PVP_TROPHIES;
        game->player.level = EnvInt("HOD_PLAYER_LEVEL", game->player.level);
        bool event = DebugShotIsAny(shot, (const char *const[]){"pvp_event_match", "pvp_event_results"}, 2);
        GameMatchPvp(game, event, EnvInt("HOD_PVP_BOT", GAME_PVP_MATCHMAKING), false, SCREEN_PVP_HUB);
        return;
    }
    DebugOpenEnemyDetail(game);
    const char *fight_seed = getenv("HOD_FIGHT");
    if (DebugShotIs(shot, "pvp_fight") && fight_seed && !BattlePlayActive(&game->battle_play))
        BattlePlayStart(&game->battle_play, &game->battle, &game->player, (unsigned)atoi(fight_seed));
    if (DebugShotIsAny(shot, (const char *const[]){"pvp_results", "pvp_event_results"}, 2) && !shot->flow_started) {
        BattlePlayStart(&game->battle_play, &game->battle, &game->player, DEBUG_PVP_FIGHT_SEED);
        GameCommitBattleOutcome(game, game->battle_play.sim.player_won);
        BattleResultsFlowStart(&game->battle_results, GameBattleResultsSnapshot(game));
        shot->flow_started = true;
    }
}

static void DebugPrepareBattle(Game *game, DebugShot *shot) {
    static const char *const names[] = {
        "battle",
        "levelup",
        "renown_rankup",
        "herolevel",
        "completion",
        "results",
        "completion_mastery",
        "results_repeat",
        "results_loss",
        "results_challenge"
    };
    if (!DebugShotIsAny(shot, names, sizeof(names) / sizeof(names[0]))) return;
    game->screen = SCREEN_BATTLE;
    if (!game->battle.squads_loaded) DebugEnterCampaignBattle(game);
    bool settled = shot->frames_drawn >= DEBUG_RESULTS_SETTLE_FRAMES;
    if (!shot->flow_started && !DebugShotIs(shot, "battle") && settled) {
        BattleResultsPresentation presentation = DebugResultsPresentation(shot, &game->player);
        game->player.gold += presentation.gold;
        game->player.gems += presentation.gems;
        BattleResultsFlowStart(&game->battle_results, presentation);
        while (!DebugShotIs(shot, "herolevel") && game->battle_results.stage == BATTLE_RESULTS_HERO_LEVEL)
            BattleResultsAdvance(&game->battle_results);
        shot->flow_started = true;
    }
    const char *splash = getenv("HOD_SPLASH");
    if (splash && !strstr(splash, "summary") && BattlePlayActive(&game->battle_play)) {
        game->battle_play.state = BP_END_SPLASH;
        game->battle_play.t = 1.0f;
    }
}

static void DebugOpenResourceDialog(Game *game, DebugShot *shot) {
    const char *resource = getenv("HOD_RESOURCE");
    if (!resource || shot->resource_opened) return;
    bool stamina = strcmp(resource, "stamina") == 0;
    EnergyDialogOpen(stamina ? &game->stamina_dialog : &game->energy_dialog);
    game->stamina_dialog_top = stamina;
    shot->resource_opened = true;
}

static void DebugBurstBattleFx(Game *game, const DebugShot *shot) {
    const char *effect = getenv("HOD_BFX");
    if (!effect || game->screen != SCREEN_BATTLE) return;
    if (shot->frames_drawn != shot->capture_frame - EnvInt("HOD_BFX_AGE", DEBUG_BFX_DEFAULT_AGE)) return;
    Vector3 target;
    const char *target_text = getenv("HOD_BFX_TARGET");
    if (target_text && sscanf(target_text, "%f,%f,%f", &target.x, &target.y, &target.z) == 3)
        BattleFxBurstDirected(&game->battle, effect, DEBUG_BFX_ORIGIN, target);
    else
        BattleFxBurst(&game->battle, effect, DEBUG_BFX_ORIGIN);
}

static void DebugPlayHeroMelee(Game *game, const DebugShot *shot) {
    if (!EnvFlag("HOD_HERO_MELEE") || game->screen != SCREEN_HEROES) return;
    if (shot->frames_drawn != shot->capture_frame - EnvInt("HOD_HERO_MELEE", 0)) return;
    for (int s = 0; s < SQUAD_SLOT_COUNT; s++) HomeSquadUnitPlayMelee(&game->heroes_scene.units[s]);
}

static void DebugSeedRunes(Player *player) {
    static const char *const ids[] = {
        "rune-power-5",
        "rune-power-5",
        "rune-health-6",
        "rune-knowledge-3",
        "rune-greed-2",
        "rune-guard-7",
        "rune-stealth-7",
        "rune-stun-6",
        "rune-slow-4",
        "rune-brave-targeting-6",
        "rune-initiative-5",
    };
    long long now = RuneNow();
    player->runes = (PlayerRunes){0};
    for (int i = 0; i < (int)(sizeof(ids) / sizeof(ids[0])); i++) RuneGrantById(&player->runes, ids[i], now);
}

static void DebugActivateBattleRunes(Game *game, DebugShot *shot) {
    if (!EnvFlag("HOD_RUNES") || shot->runes_seeded) return;
    shot->runes_seeded = true;
    Player *player = &game->player;
    DebugSeedRunes(player);
    uint64_t power = RuneGrantById(&player->runes, "rune-power-5", RuneNow());
    uint64_t health = RuneGrantById(&player->runes, "rune-health-6", RuneNow());
    RuneActivate(&player->runes, player->current_squad, 0, power, RuneNow());
    RuneActivate(&player->runes, player->current_squad, 1, health, RuneNow());
}

static void DebugOpenBattleRunes(Game *game, DebugShot *shot) {
    const char *view = getenv("HOD_BATTLE_RUNES");
    if (!view || game->screen != SCREEN_BATTLE || !game->battle.squads_loaded) return;
    Player *player = &game->player;
    if (!RunesPopupIsOpen(&game->runes) && shot->battle_runes_opened_frame == 0) {
        shot->battle_runes_opened_frame = shot->frames_drawn;
        if (!shot->runes_seeded) DebugSeedRunes(player);
        GameOpenBattleRunes(game);
        uint64_t sorted[RUNE_INVENTORY_CAPACITY];
        int count = RuneAvailableSorted(&player->runes, RuneNow(), true, sorted, RUNE_INVENTORY_CAPACITY);
        for (int i = 0; i < count && !strcmp(view, "power"); i++)
            if (RuneDefFor(RuneByUuidConst(&player->runes, sorted[i]))->buff == RUNE_BUFF_POWER)
                game->runes.pending[0] = sorted[i];
        if ((!strcmp(view, "fx") || !strcmp(view, "pending")) && count > 2) game->runes.pending[0] = sorted[2];
    }
    bool activates = !strcmp(view, "fx") || !strcmp(view, "power");
    if (activates && shot->frames_drawn == shot->battle_runes_opened_frame + DEBUG_RUNE_FX_START_FRAME)
        RunesBeginActivation(&game->runes, player);
}

static void DebugPrepareRunes(Game *game, DebugShot *shot) {
    if (!shot->screen || strncmp(shot->screen, "runes", 5) != 0) return;
    if (shot->flow_started) {
        game->screen = DebugShotIs(shot, "runes_store") ? SCREEN_STORE : SCREEN_RUNES;
        if (DebugShotIs(shot, "runes_fx") && shot->frames_drawn == DEBUG_RUNE_FX_START_FRAME)
            RunesBeginActivation(&game->runes, &game->player);
        return;
    }
    shot->flow_started = true;
    Player *player = &game->player;
    int squad = player->current_squad;
    DebugSeedRunes(player);
    RunesOpen(&game->runes, player);
    game->screen = SCREEN_RUNES;
    uint64_t sorted[RUNE_INVENTORY_CAPACITY];
    int count = RuneAvailableSorted(&player->runes, RuneNow(), true, sorted, RUNE_INVENTORY_CAPACITY);
    if (count == 0) return;
    if (DebugShotIs(shot, "runes_active")) {
        player->runes.prestige_unlocked[squad] = true;
        RuneActivate(&player->runes, squad, RUNE_PRESTIGE_SLOT, sorted[0], RuneNow());
        RuneActivate(&player->runes, squad, 0, sorted[2], RuneNow());
        game->runes.pending[1] = sorted[3];
    } else if (DebugShotIs(shot, "runes_fx")) {
        game->runes.pending[0] = sorted[2];
    } else if (DebugShotIs(shot, "runes_message")) {
        StrCopy(game->runes.message, sizeof(game->runes.message), LocGet("RUNE_NOT_CRAFTABLE"));
        game->runes.dialog = RUNES_DIALOG_MESSAGE;
    } else if (DebugShotIs(shot, "runes_replace")) {
        game->runes.dialog = RUNES_DIALOG_REPLACE;
    } else if (DebugShotIs(shot, "runes_prestige")) {
        game->runes.dialog = RUNES_DIALOG_PRESTIGE;
    } else if (DebugShotIs(shot, "runes_details")) {
        game->runes.details_uuid = sorted[0];
    } else if (DebugShotIs(shot, "runes_craft")) {
        game->runes.mode = RUNES_MODE_CRAFT;
        const PlayerRune *twin = NULL;
        for (int i = 0; i < player->runes.count && !twin; i++)
            if (!strcmp(RuneDefFor(&player->runes.items[i])->id, "rune-power-5")) twin = &player->runes.items[i];
        RunesDropCraft(&game->runes, &player->runes, 0, twin->uuid, RuneNow());
    } else if (DebugShotIs(shot, "runes_dialog")) {
        game->runes.mode = RUNES_MODE_CRAFT;
        const PlayerRune *twin = NULL;
        for (int i = 0; i < player->runes.count && !twin; i++)
            if (!strcmp(RuneDefFor(&player->runes.items[i])->id, "rune-power-5")) twin = &player->runes.items[i];
        RunesDropCraft(&game->runes, &player->runes, 0, twin->uuid, RuneNow());
        game->runes.dialog = RUNES_DIALOG_CRAFT_SINGLE;
    } else if (DebugShotIs(shot, "runes_store")) {
        StoreOpen(&game->store);
        StoreShowItems(&game->store);
        player->gems = DEBUG_PACK_FUNDS;
        game->store_return_screen = SCREEN_HEROES;
        game->screen = SCREEN_STORE;
    }
}

static void DebugSeedGoals(Game *game, DebugShot *shot) {
    if (shot->frames_drawn != 0) return;
    static const struct {
        const char *name;
        GoalsTab tab;
    } shots[] = {
        {"goals_trophies", GOALS_TAB_TROPHIES},
        {"goals_trophies_rivals", GOALS_TAB_TROPHIES},
        {"goals_battles", GOALS_TAB_BATTLES},
        {"goals_events", GOALS_TAB_EVENTS},
        {"goals_events_ladder", GOALS_TAB_EVENTS},
        {"goals_events_ladder_claimed", GOALS_TAB_EVENTS},
    };
    for (int i = 0; i < (int)(sizeof(shots) / sizeof(shots[0])); i++) {
        if (!DebugShotIs(shot, shots[i].name)) continue;
        PlayerPvp *pvp = &game->player.pvp;
        long long now = (long long)time(NULL);
        pvp->trophies = DEBUG_PVP_TROPHIES;
        for (unsigned seed = 1; seed <= DEBUG_PVP_BATTLES; seed++) {
            PvpOpponent o = PvpOpponentGenerate(PlayerPvpLevel(&game->player), pvp->trophies, PvpDay(now), seed);
            PvpRecordAttack(pvp, &o, seed % 3 != 0, now - seed * DEBUG_PVP_BATTLE_SPACING);
        }
        PvpSimulateDefense(&game->player, now + DEBUG_PVP_DEFENSE_DELAY);
        DebugSeedPlayerAttacks(pvp, false);
        pvp->event = (PlayerPvpEvent){.cycle = PvpEventCycle(now) - 1, .banners = DEBUG_PVP_BANNERS};
        if (DebugShotIs(shot, "goals_trophies_rivals")) DebugSeedLadderRivals(game);
        if (shots[i].tab == GOALS_TAB_EVENTS && !DebugShotIs(shot, "goals_events")) DebugSeedLadderWeek(shot);
        MissionsOpen(&game->missions, &game->player, shots[i].tab);
    }
}

static void DebugSeedMissions(Game *game, DebugShot *shot) {
    if (!DebugShotIsAny(shot, (const char *const[]){"missions", "missions_claim"}, 2)) return;
    if (shot->frames_drawn == 0) {
        PlayerMissions *m = &game->player.missions;
        m->counters[MISSION_STAT_SUMMONED] = DEBUG_MISSION_SUMMONS;
        m->counters[MISSION_STAT_CONSUMED] = DEBUG_MISSION_CONSUMES;
        m->counters[MISSION_STAT_GOLD_EARNED] = DEBUG_MISSION_GOLD;
        MissionsSync(&game->player, &game->map);
        for (int tier = 0; tier < DEBUG_MISSION_CLAIMED_TIERS; tier++)
            m->claimed[MissionSeriesTierAt(DEBUG_MISSION_SUMMON_SERIES, tier)] = true;
        MissionsOpen(&game->missions, &game->player, GOALS_TAB_MISSIONS);
        game->screen = SCREEN_MISSIONS;
    }
    if (DebugShotIs(shot, "missions_claim") && shot->frames_drawn == DEBUG_MISSION_CLAIM_FRAME) {
        Rectangle row = {DEBUG_MISSION_ROW_X, DEBUG_MISSION_ROW_Y, DEBUG_MISSION_ROW_WIDTH, MISSIONS_ROW_HEIGHT};
        MissionsBeginClaim(&game->missions, &game->hud, &game->player, game->missions.order[0], row);
    }
}

static void DebugSeedTimedQuests(Game *game, DebugShot *shot) {
    static const char *const shots[] = {"goals_daily", "goals_daily_weekly", "goals_daily_locked"};
    if (!DebugShotIsAny(shot, shots, 3) || shot->frames_drawn != 0) return;
    Player *p = &game->player;
    if (getenv("HOD_VAULT_LOCKED")) DebugSeedVault(p);
    if (DebugShotIs(shot, "goals_daily_locked")) {
        p->level = 1;
        MissionsOpen(&game->missions, p, GOALS_TAB_DAILY);
        return;
    }
    if (p->level < TimedQuestUnlockLevel()) p->level = TimedQuestUnlockLevel();
    long long now = ServerNow();
    PlayerTimedQuests *q = &p->timed_quests;
    TimedQuestsLoad(NULL, q);
    TimedQuestsRecordBattle(q, TIMED_QUEST_BATTLE_CAMPAIGN, true, DEBUG_QUEST_CRITS, true, now);
    for (int i = 1; i < DEBUG_QUEST_CAMPAIGN_WINS; i++)
        TimedQuestsRecordBattle(q, TIMED_QUEST_BATTLE_CAMPAIGN, true, 0, i % 2 == 0, now);
    TimedQuestsRecordBattle(q, TIMED_QUEST_BATTLE_PVP, true, 0, false, now);
    TimedQuestsCount(q, TIMED_QUEST_STAT_CONSUMED, DEBUG_QUEST_CONSUMED, now);
    TimedQuestsCount(q, TIMED_QUEST_STAT_SUMMONED, DEBUG_QUEST_CONSUMED, now);
    TimedQuestsCount(q, TIMED_QUEST_STAT_EXPEDITIONS_SENT, DEBUG_QUEST_CONSUMED, now);
    TimedQuestsCount(q, TIMED_QUEST_STAT_EXPEDITIONS_RETURNED, 1, now);
    TimedQuestsCount(q, TIMED_QUEST_STAT_DAILY_QUESTS, DEBUG_QUEST_WEEKLY_DAILIES, now);
    TimedQuestsCount(q, TIMED_QUEST_STAT_ACTIVE_DAYS, DEBUG_QUEST_ACTIVE_DAYS, now);
    int claimed = 0;
    for (int slot = 0; slot < TimedQuestSlotCount() && claimed < DEBUG_QUEST_DAILY_CLAIMED; slot++)
        claimed += TimedQuestClaimDaily(p, slot, now);
    TimedQuestClaimWeekly(p, 0, now);
    TimedQuestClaimWeekly(p, 1, now);
    MissionsOpen(&game->missions, p, GOALS_TAB_DAILY);
    if (DebugShotIs(shot, "goals_daily_weekly")) game->missions.scroll.offset = DEBUG_QUEST_WEEKLY_SCROLL;
}

static void DebugPrepareRosterMenu(Game *game, DebugShot *shot) {
    Roster *roster = &game->heroes.roster;
    int sort = EnvInt("HOD_ROSTER_SORT", -1);
    if (sort >= 0 && sort < ROSTER_SORT_COUNT && roster->sort != (RosterSort)sort) {
        roster->sort = (RosterSort)sort;
        RosterRefreshOrder(roster, &game->player);
    }
    int filter = EnvInt("HOD_ROSTER_FILTER", -1);
    if (filter >= 0 && filter < ROSTER_FILTER_FIXED_CHOICES && roster->filter != (RosterFilter)filter) {
        DebugPinPvpEvent(getenv("HOD_PVP_EVENT"));
        roster->filter = (RosterFilter)filter;
        RosterRefreshOrder(roster, &game->player);
    }
    if (roster->menu != ROSTER_MENU_NONE) return;
    if (DebugShotIs(shot, "heroes_filter")) RosterOpenMenu(roster, &game->player, ROSTER_MENU_FILTER);
    if (DebugShotIs(shot, "heroes_sort")) RosterOpenMenu(roster, &game->player, ROSTER_MENU_SORT);
}

static void DebugPrepareGallery(Game *game, DebugShot *shot) {
    bool show_unit = DebugShotIs(shot, "gallery_unit");
    if (!show_unit && !DebugShotIs(shot, "gallery")) return;
    game->screen = SCREEN_HEROES;
    if (shot->flow_started) return;
    Gallery *gallery = &game->gallery;
    gallery->selection.category =
        (GalleryCategory)Clamp(EnvInt("HOD_GALLERY_CATEGORY", GALLERY_CATEGORY_ALL), 0, GALLERY_CATEGORY_COUNT - 1);
    if (show_unit && gallery->selection.category == GALLERY_CATEGORY_ALL)
        gallery->selection.category = GALLERY_CATEGORY_RARITY;
    gallery->selection.rarity =
        (Rarity)Clamp(EnvInt("HOD_GALLERY_RARITY", RARITY_COMMON), RARITY_COMMON, RARITY_LEGENDARY);
    GalleryOpenPopup(gallery, &game->player);
    gallery->page = EnvInt("HOD_GALLERY_PAGE", 0);
    GalleryRefresh(gallery, &game->player, false);
    if (show_unit && gallery->match_count > 0) {
        GalleryPrepareUnitList(
            gallery, gallery->matches[(int)Clamp(EnvInt("HOD_GALLERY_UNIT", 0), 0, gallery->match_count - 1)]
        );
        GalleryClosePopup(gallery);
        GalleryScreenEnter(gallery, &game->player, &game->scene);
        gallery->selected_level = (Tier)Clamp(EnvInt("HOD_GALLERY_TIER", 0), 0, TIER_COUNT - 1);
        GalleryShowCurrentUnit(gallery, &game->player, &game->scene);
    }
    shot->flow_started = true;
}

static const Character *DebugConsumeDefinition(Game *game, const char *id, int *index) {
    cJSON *catalog_root = ProgressionLoadCharacterCatalog();
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(catalog_root, "characters");
    const cJSON *definition = CatalogFindCharacter(catalog, id);
    bool added = definition && PlayerRosterAppendDefinitions(&game->player, &definition, 1, index);
    cJSON_Delete(catalog_root);
    if (!added) TraceLog(LOG_FATAL, "Debug: cannot add %s", id);
    return &game->player.roster[*index];
}

static const int DEBUG_STAR_SHOWCASE_RANKS[] = {3, 8, 12, 15};
static const char *const DEBUG_STAR_SHOWCASE[] = {
    "UNIT_ABOMINATION", "UNIT_GREYWARDENMAGE", "UNIT_TEVINTERBATTLEMAGE", "UNIT_INFERNOGOLEM"
};

static int DebugAddStarHero(Game *game, const char *id, int rank) {
    int index = -1;
    DebugConsumeDefinition(game, id, &index);
    Character *ch = &game->player.roster[index];
    ch->tier = ch->max_tier;
    HeroStarsSetRank(ch, rank);
    ch->level = ch->stats[ch->tier].max_level;
    ch->xp = ConsumeHeroLevelXp(ch, ch->level);
    ConsumeNormalizeCharacter(ch);
    return index;
}

static void DebugPrepareFactionBonus(Game *game, DebugShot *shot) {
    if (!DebugShotIs(shot, "heroes_faction_bonus") || shot->flow_started) return;
    shot->flow_started = true;
    Player *player = &game->player;
    for (int slot = 0; slot < SQUAD_FACTION_HEROES; slot++) {
        int index = -1;
        DebugConsumeDefinition(game, DEBUG_FACTION_SQUAD[slot], &index);
        PlayerSquadPlace(player, player->current_squad, slot, index);
    }
    HeroesSyncRoster(&game->heroes, player);
    HeroesBackgroundReloadSquad(&game->heroes_scene, player);
    SquadFactionBonusStart(&game->faction_bonus, player, 0.0f);
}

static void DebugPrepareHeroStars(Game *game, DebugShot *shot) {
    bool merge = DebugShotIs(shot, "heroes_stars_merge"), help = DebugShotIs(shot, "heroes_stars_help");
    bool merge_all = DebugShotIs(shot, "heroes_stars_merge_all");
    bool gold_short = DebugShotIs(shot, "heroes_stars_gold_short");
    bool row = DebugShotIs(shot, "heroes_stars");
    if ((!merge && !merge_all && !gold_short && !help && !row) || shot->flow_started) return;
    shot->flow_started = true;
    const char *id = getenv("HOD_STAR_HERO") ? getenv("HOD_STAR_HERO") : DEBUG_STAR_HERO;
    int target = DebugAddStarHero(game, id, EnvInt("HOD_STAR_RANK", DEBUG_STAR_RANK));
    Character *hero = &game->player.roster[target];
    hero->tier = (Tier)EnvInt("HOD_STAR_TIER", (int)hero->tier);
    int needed = HeroStarCopiesFor(hero->star_rank);
    int copies = EnvInt("HOD_STAR_COPIES", help ? 0 : needed);
    for (int i = 0; i < copies; i++) {
        int copy = -1;
        DebugConsumeDefinition(game, id, &copy);
    }
    int count = (int)(sizeof(DEBUG_STAR_SHOWCASE_RANKS) / sizeof(DEBUG_STAR_SHOWCASE_RANKS[0]));
    for (int i = 0; i < count; i++) DebugAddStarHero(game, DEBUG_STAR_SHOWCASE[i], DEBUG_STAR_SHOWCASE_RANKS[i]);
    HeroesSyncRoster(&game->heroes, &game->player);
    for (int i = 0; i < game->player.roster_count; i++) HeroesRebuildCard(&game->heroes, &game->player, i);
    game->heroes.roster.sort = ROSTER_SORT_LEVEL;
    RosterRefreshOrder(&game->heroes.roster, &game->player);
    game->heroes.selected = target;
    game->player.gold = EnvInt("HOD_STAR_GOLD", DEBUG_PACK_FUNDS);
    if (merge) HeroStarsViewOpenDialog(&game->player, target);
    if (merge_all) HeroStarsViewPreview(&game->player, target, HeroStarsViewReachableRank(&game->player, target));
    if (gold_short) HeroStarsViewOpenGoldShort();
    if (help) HeroStarsViewOpenHelp(&game->player, target, copies, needed);
}

static int DebugGearHero(const Game *game) {
    for (int i = 0; i < game->player.roster_count; i++)
        if (GearHasTomeSlot(&game->player.roster[i])) return i;
    return 0;
}

static void DebugPrepareGear(Game *game, DebugShot *shot) {
    if (!shot->screen || strncmp(shot->screen, "gear", 4) != 0) return;
    game->screen = shot->gear_store ? SCREEN_STORE : SCREEN_HEROES;
    if (shot->flow_started) return;
    shot->flow_started = true;
    Player *player = &game->player;
    int hero = DebugGearHero(game);
    for (int i = 0; i < GearCatalogCount(); i += 3) GearGrant(&player->gear, i);
    player->gold = player->gems = DEBUG_PACK_FUNDS;
    GearGrant(&player->gear, GearDefIndex("red_iron_maul"));
    GearEquip(&player->gear, &player->roster[hero], 0, GearDefIndex("red_iron_maul"));
    game->heroes.selected = hero;
    if (DebugShotIs(shot, "gear_ascend") || DebugShotIs(shot, "gear_ascended")) {
        Character *ch = &player->roster[hero];
        ch->gear.defs[1] = (short)(GearDefIndex("lotherings_lament") + 1);
        ch->gear.defs[2] = (short)(GearDefIndex("defender_coat") + 1);
        player->gear.tomes = 1;
        gear_view.hero = hero;
        if (DebugShotIs(shot, "gear_ascend")) gear_view.dialog = GEAR_VIEW_DIALOG_ASCEND;
        if (DebugShotIs(shot, "gear_ascended")) {
            GearAscend(&player->gear, ch);
            HeroesRebuildCard(&game->heroes, player, hero);
        }
        return;
    }
    if (DebugShotIs(shot, "gear_slots")) return;
    if (DebugShotIs(shot, "gear_prestige")) {
        gear_view.hero = hero;
        gear_view.slot = GearSlotCount(&player->roster[hero]) - 1;
        gear_view.dialog = GEAR_VIEW_DIALOG_PRESTIGE;
        return;
    }
    if (DebugShotIs(shot, "gear_store") || DebugShotIs(shot, "gear_reveal")) {
        game->screen = SCREEN_STORE;
        StoreOpen(&game->store);
        StoreShowItems(&game->store);
        shot->gear_store = true;
        if (DebugShotIs(shot, "gear_reveal")) {
            player->gems = INT_MAX / 2;
            player->gold = INT_MAX / 2;
            StoreTryPurchase(&game->store, player, &game->heroes, EnvInt("HOD_PACK", game->store.pack_count - 1));
            DebugAdvanceItemReveal(&game->store);
        }
        return;
    }
    if (DebugShotIs(shot, "gear_inventory")) {
        game->heroes.selected = -1;
        GearViewOpenInventory();
        return;
    }
    if (DebugShotIs(shot, "gear_inventory_item") || DebugShotIs(shot, "gear_sell")) {
        game->heroes.selected = -1;
        GearViewOpenInventory();
        int owned[GEAR_CATALOG_CAPACITY];
        if (GearViewFilteredItems(player, gear_view.filter, false, owned) > 0) gear_view.selected = owned[0];
        if (DebugShotIs(shot, "gear_sell")) GearViewRequestSell();
        return;
    }
    if (DebugShotIs(shot, "gear_worn")) {
        GearViewShow(hero, 0);
        return;
    }
    GearViewShow(hero, 1);
    int items[GEAR_CATALOG_CAPACITY];
    if (DebugShotIs(shot, "gear_list")) return;
    if (GearViewFilteredItems(player, gear_view.filter, false, items) > 0) gear_view.selected = items[0];
    if (DebugShotIs(shot, "gear_filter")) gear_view.filter_open = true;
    if (DebugShotIs(shot, "gear_confirm") || DebugShotIs(shot, "gear_equipped")) GearViewRequestEquip(player);
    if (DebugShotIs(shot, "gear_equipped")) GearViewConfirm(player);
}

static void DebugPrepareConsume(Game *game, DebugShot *shot) {
    if (!shot->screen || strncmp(shot->screen, "consume", 7) != 0) return;
    if (shot->consume_opened) {
        if (game->screen == SCREEN_HEROES) game->screen = SCREEN_CONSUME;
        return;
    }
    shot->consume_opened = true;
    ConsumeScreen *c = &game->consume;
    int target = -1, duplicate = -1, seed_a = -1, seed_b = -1;
    if (!DebugShotIs(shot, "consume")) {
        const char *override = getenv("HOD_CONSUME_HERO");
        const char *hero = override ? override : game->player.roster[0].id;
        DebugConsumeDefinition(game, hero, &target);
        DebugConsumeDefinition(game, hero, &duplicate);
        DebugConsumeDefinition(game, "UNIT_ELVENMAGE", &seed_a);
        DebugConsumeDefinition(game, game->player.roster[0].id, &seed_b);
    }
    HeroesSyncRoster(&game->heroes, &game->player);
    GameOpenConsume(game);
    if (DebugShotIs(shot, "consume")) return;
    memset(c->warnings_disabled, 1, sizeof(c->warnings_disabled));
    ConsumePlaceUnit(c, &game->heroes_scene, &game->player, target);
    ConsumePlaceUnit(c, &game->heroes_scene, &game->player, duplicate);
    ConsumePlaceUnit(c, &game->heroes_scene, &game->player, seed_a);
    ConsumePlaceUnit(c, &game->heroes_scene, &game->player, seed_b);
    if (DebugShotIs(shot, "consume_squad"))
        ConsumePlaceUnit(c, &game->heroes_scene, &game->player, PlayerSquadUnitAt(&game->player, 0, 0));
    if (DebugShotIs(shot, "consume_ladder")) c->ladder_open = true;
    if (DebugShotIs(shot, "consume_multi")) c->dialog = CONSUME_DIALOG_MULTI_TYPE;
    if (DebugShotIs(shot, "consume_multi_confirm")) ConsumeMultiSelect(c, &game->player, CONSUME_MULTI_RARITY);
    if (DebugShotIs(shot, "consume_warning")) {
        memset(c->warnings_disabled, 0, sizeof(c->warnings_disabled));
        c->warning_disable = false;
        c->pending_seed = seed_a;
        c->dialog = CONSUME_DIALOG_RARITY_WARNING;
    }
    if (DebugShotIs(shot, "consume_results")) ConsumeBeginResults(c, &game->heroes, &game->player);
}

#define DEBUG_FORTIFY_CONSUME_LEVEL 18

static FortifyChild DebugFortifyChild(const char *id, Tier tier, bool ascended) {
    FortifyChild child = {.tier = tier, .ascended = ascended};
    StrCopy(child.id, sizeof(child.id), id);
    return child;
}

static void DebugPrepareFortify(Game *game, DebugShot *shot) {
    if (!shot->screen || strncmp(shot->screen, "fortify", 7) != 0) return;
    if (shot->fortify_opened) {
        if (game->screen == SCREEN_HEROES) game->screen = SCREEN_FORTIFY;
        return;
    }
    shot->fortify_opened = true;
    Player *p = &game->player;
    FortifyScreen *f = &game->fortify;
    int parent = -1, merged = -1, wanderer = -1, cassandra = -1;
    if (!DebugShotIs(shot, "fortify")) {
        Character *ch = (Character *)DebugConsumeDefinition(game, "UNIT_ELVENMAGE", &parent);
        ch->tier = TIER_III;
        ch->consume_xp = ConsumeXpForLevel(ConsumeProfileFor(ch)->consume_table, DEBUG_FORTIFY_CONSUME_LEVEL);
        ConsumeNormalizeCharacter(ch);
        ch->fortify[0] = DebugFortifyChild("UNIT_REDIRONMAGE", TIER_I, false);
        ch->fortify[1] = DebugFortifyChild("UNIT_OGRE", TIER_IV, true);
        DebugConsumeDefinition(game, "UNIT_REDIRONMAGE", &merged);
        DebugConsumeDefinition(game, "UNIT_APOSTATEWANDERER", &wanderer);
        DebugConsumeDefinition(game, "UNIT_CASSANDRAPENTAGHAST", &cassandra);
        p->gems = DEBUG_PACK_FUNDS;
    }
    HeroesSyncRoster(&game->heroes, p);
    if (parent >= 0) HeroesRebuildCard(&game->heroes, p, parent);
    GameOpenFortify(game);
    if (DebugShotIs(shot, "fortify")) return;
    FortifySelectParent(f, parent, true);
    if (DebugShotIs(shot, "fortify_parent")) return;
    if (DebugShotIs(shot, "fortify_remove_mode") || DebugShotIs(shot, "fortify_remove")) {
        f->remove_mode = true;
        f->remove_slot = 1;
        if (DebugShotIs(shot, "fortify_remove")) f->dialog = FORTIFY_DIALOG_REMOVE;
        return;
    }
    FortifyPlace(f, p, 2, wanderer);
    FortifyPlace(f, p, 3, cassandra);
    FortifyPlace(f, p, 0, merged);
    if (DebugShotIs(shot, "fortify_confirm")) f->dialog = FORTIFY_DIALOG_CONFIRM;
    if (DebugShotIs(shot, "fortify_celebration")) FortifyConfirm(f, &game->heroes, p);
}

static bool DebugPrepareTutorial(Game *game, DebugShot *shot) {
    if (!DebugShotIs(shot, "tutorial")) return false;
    int selected = EnvInt("HOD_SELECT", -1);
    if (shot->frames_drawn == DEBUG_TUTORIAL_SELECT_FRAME && selected >= 0 && selected < game->heroes.card_count) {
        game->heroes.selected = selected;
        TutorialRaise(TUTORIAL_EVENT_UNIT_DETAILS_SHOWING);
    }
    if (shot->frames_drawn > 0) return true;
    const char *step = getenv("HOD_TUTORIAL_STEP");
    const char *screen = getenv("HOD_TUTORIAL_SCREEN");
    if (step && !TutorialJumpTo(&game->tutorial, strtof(step, NULL)))
        TraceLog(LOG_WARNING, "Tutorial: no step %s", step);
    if (!step) TutorialResumeMain(&game->tutorial, &(PlayerTutorial){0});
    if (screen && !strcmp(screen, "map")) game->screen = SCREEN_MAP;
    if (screen && !strcmp(screen, "heroes")) game->screen = SCREEN_HEROES;
    if (screen && !strcmp(screen, "store")) GameOpenStore(game, SCREEN_HOME);
    if (screen && !strcmp(screen, "consume")) GameOpenConsume(game);
    bool fight = screen && !strcmp(screen, "fight");
    if (fight || (screen && !strcmp(screen, "battle"))) {
        game->battle_map_index = EnvInt("HOD_MAP", 1) - 1;
        game->battle_node_index = EnvInt("HOD_NODE", 1) - 1;
        GameEnterSelectedBattle(game);
        game->screen = SCREEN_BATTLE;
    }
    if (fight) GameStartBattlePlay(game, &game->player);
    if (screen && !strcmp(screen, "intro")) GameStartIntroBattle(game);
    return true;
}

static bool DebugPrepareNamePrompt(Game *game, DebugShot *shot) {
    if (!DebugShotIs(shot, "name_prompt")) return false;
    game->screen = SCREEN_HOME;
    if (shot->frames_drawn == 0) NamePromptOpen(&game->name_prompt);
    return true;
}

static bool DebugPrepareLevelPacePrompt(Game *game, DebugShot *shot) {
    if (!DebugShotIs(shot, "level_pace_prompt")) return false;
    game->screen = SCREEN_HOME;
    if (shot->frames_drawn > 0) return true;
    LevelPacePromptOpen(&game->level_pace_prompt);
    if (getenv("HOD_CLASSIC")) game->level_pace_prompt.selected = DebugLevelPace();
    return true;
}

static void DebugSeedClientRelease(const char *json) {
    ClientRelease release;
    ClientReleaseParse(json, &release);
    ClientUpdateAdopt(&release, false);
}

static bool DebugInstallIs(const char *name) {
    const char *wanted = getenv(DEBUG_INSTALL_ENV);
    return wanted && strcmp(wanted, name) == 0;
}

static void DebugSeedInstallPreview(void) {
    for (size_t i = 0; i < sizeof(debug_install_previews) / sizeof(debug_install_previews[0]); i++) {
        if (!DebugInstallIs(debug_install_previews[i].name)) continue;
        client_install_site = (ClientInstallSite){.supported = true};
        StrCopy(client_install_site.root, sizeof(client_install_site.root), DEBUG_INSTALL_PREVIEW_ROOT);
        client_install.progress = (ClientInstallProgress){
            .phase = debug_install_previews[i].phase,
            .total_bytes = DEBUG_INSTALL_PREVIEW_TOTAL_BYTES,
            .received_bytes = DEBUG_INSTALL_PREVIEW_RECEIVED_BYTES,
        };
        StrCopy(
            client_install.progress.version,
            sizeof(client_install.progress.version),
            ClientUpdateCurrentRelease().latest
        );
        client_install.progress.error = debug_install_previews[i].error;
    }
}

static void DebugClearInstallPreview(void) {
    client_install.progress = (ClientInstallProgress){0};
}

static bool DebugClientUpdateAnswered(void) {
    pthread_mutex_lock(&client_update.lock);
    bool answered = client_update.answered;
    pthread_mutex_unlock(&client_update.lock);
    return answered;
}

static bool DebugLiveInstallSettled(bool *started) {
    if (*started) return ClientInstallRestartPending() || !ClientInstallBusy();
    if (!DebugClientUpdateAnswered()) return false;
    if (!ClientInstallOffered()) return true;
    ClientInstallStart();
    *started = true;
    return false;
}

static bool DebugPrepareClientUpdate(Game *game, DebugShot *shot) {
    if (!DebugShotIs(shot, "update_required")) return false;
    game->screen = SCREEN_HOME;
    if (shot->frames_drawn == 0) {
        ClientUpdateNoteRefusal(CLIENT_UPDATE_HTTP_UPGRADE_REQUIRED, DEBUG_UPDATE_REQUIRED_RELEASE);
        DebugSeedInstallPreview();
    }
    return true;
}

static void DebugSeedMaintenance(Game *game, long long seconds_ahead) {
    ClientRelease release = {.server_time = (long long)time(NULL)};
    release.maintenance_at = release.server_time + seconds_ahead;
    ClientUpdateAdopt(&release, false);
    game->maintenance.offline_preview = true;
}

static bool DebugPrepareMaintenance(Game *game, DebugShot *shot) {
    bool strip = DebugShotIs(shot, "maintenance_strip");
    bool hold = DebugShotIs(shot, "maintenance_hold");
    bool live = DebugShotIs(shot, "maintenance_live");
    if (!strip && !hold && !live && !DebugShotIs(shot, "maintenance_notice")) return false;
    game->screen = SCREEN_HOME;
    if (live)
        ClientUpdateCheckStart(BackendUrlOverride());
    else if (shot->frames_drawn == 0)
        DebugSeedMaintenance(game, hold ? DEBUG_MAINTENANCE_HOLDING_SECONDS : DEBUG_MAINTENANCE_ANNOUNCED_SECONDS);
    if (strip) MaintenanceNoticeClose(&game->maintenance);
    return true;
}

static bool DebugRenderPlayMode(const char *screen_name, const char *output) {
    bool required = screen_name && strcmp(screen_name, "play_mode_update_required") == 0;
    bool available = screen_name && strcmp(screen_name, "play_mode_update") == 0;
    if (!required && !available) return false;
    bool live = DebugInstallIs(DEBUG_INSTALL_LIVE);
    if (live) {
        ClientUpdateCheckStart(BackendUrlOverride() ? BackendUrlOverride() : BackendDefaultUrl());
    } else {
        DebugSeedClientRelease(required ? DEBUG_UPDATE_REQUIRED_RELEASE : DEBUG_UPDATE_AVAILABLE_RELEASE);
        DebugSeedInstallPreview();
    }
    PlayModeScreen screen = {0};
    PlayModeScreenLoad(&screen);
    int frames = live ? DEBUG_INSTALL_LIVE_FRAME_LIMIT : EnvInt("HOD_SHOT_FRAMES", DEBUG_SHOT_DEFAULT_FRAMES);
    bool install_started = false;
    for (int frame = 0; frame < frames && !WindowShouldClose(); frame++) {
        bool last = frame + 1 == frames || (live && DebugLiveInstallSettled(&install_started));
        WindowBeginFrame();
        ClearBackground(BLACK);
        UiFrameBegin();
        PlayModeScreenDraw(&screen);
        UiFrameEnd();
        if (last && output) {
            rlDrawRenderBatchActive();
            TakeScreenshot(output);
        }
        WindowEndFrame();
        if (last) break;
    }
    PlayModeScreenUnload(&screen);
    if (!live) DebugClearInstallPreview();
    return true;
}

static bool DebugPrepareOptions(Game *game, DebugShot *shot) {
    bool language = DebugShotIs(shot, "options_language");
    bool update = DebugShotIs(shot, "options_update");
    if (!language && !update && !DebugShotIs(shot, "options")) return false;
    game->screen = SCREEN_HOME;
    if (shot->frames_drawn > 0) return true;
    if (update) DebugSeedClientRelease(DEBUG_UPDATE_AVAILABLE_RELEASE);
    OptionsPopupOpen(&game->options);
    OptionsScrollColumnTo(&game->options, OPTIONS_COLUMN_DISPLAY, EnvInt("HOD_OPTIONS_SCROLL", 0));
    if (language) OptionsShowLanguages(&game->options);
    return true;
}

static bool DebugPrepareProfile(Game *game, DebugShot *shot) {
    static const struct {
        const char *screen;
        AccountFormKind form;
    } forms[] = {
        {"profile_create_login", ACCOUNT_FORM_CREATE_LOGIN},
        {"profile_sign_in", ACCOUNT_FORM_SIGN_IN},
        {"profile_change_password", ACCOUNT_FORM_CHANGE_PASSWORD},
        {"profile_delete", ACCOUNT_FORM_DELETE},
        {"profile_delete_guest", ACCOUNT_FORM_DELETE_GUEST},
        {"profile_rename", ACCOUNT_FORM_RENAME},
    };
    const int form_count = (int)(sizeof(forms) / sizeof(forms[0]));
    int form = 0;
    while (form < form_count && !DebugShotIs(shot, forms[form].screen)) form++;
    bool signing_out = DebugShotIs(shot, "profile_sign_out");
    if (form == form_count && !signing_out && !DebugShotIs(shot, "profile")) return false;
    game->screen = SCREEN_HOME;
    if (shot->frames_drawn > 0) return true;
    if (getenv("HOD_RENOWN_RANK")) DebugSeedRenown(&game->player, EnvInt("HOD_RENOWN_RANK", 0), 0);
    ProfilePopupOpen(&game->profile);
    if (form < form_count) AccountFormOpen(&game->profile.form, forms[form].form);
    game->profile.confirming_sign_out = signing_out;
    return true;
}

static void DebugSeedRenown(Player *player, int rank, int free_points) {
    static const RenownPerk favourites[] = {
        RENOWN_PERK_POWER,
        RENOWN_PERK_GOLD,
        RENOWN_PERK_POWER,
        RENOWN_PERK_HEALTH,
        RENOWN_PERK_KEY,
        RENOWN_PERK_POWER,
        RENOWN_PERK_GOLD,
        RENOWN_PERK_ENERGY,
        RENOWN_PERK_HEALTH,
        RENOWN_PERK_POWER,
        RENOWN_PERK_GOLD,
        RENOWN_PERK_CRIT,
        RENOWN_PERK_STAMINA,
        RENOWN_PERK_VOUCHER,
        RENOWN_PERK_HERO_XP,
    };
    const int favourite_count = (int)(sizeof(favourites) / sizeof(favourites[0]));
    int rank_xp = ProgressionRenownRankXp(rank);
    int rank_span = ProgressionRenownRankXp(rank + 1) - rank_xp;
    player->experience = rank_xp + (int)((float)rank_span * DEBUG_RENOWN_RANK_PROGRESS);
    player->level_pace = DebugLevelPace();
    player->level = 1;
    ProgressionClimbToEarnedLevel(player);
    player->renown = (PlayerRenown){0};
    for (int point = 0; point < rank - free_points; point++)
        for (int attempt = 0; attempt < favourite_count; attempt++)
            if (ProgressionRenownUpgrade(player, favourites[(point + attempt) % favourite_count])) break;
    ProgressionSyncXpBounds(player);
    player->energy = player->energy_max;
    player->stamina = player->stamina_max;
}

static bool DebugPrepareRenown(Game *game, DebugShot *shot) {
    bool hud_only = DebugShotIs(shot, "renown_hud");
    if (!hud_only && !DebugShotIs(shot, "renown")) return false;
    game->screen = SCREEN_HOME;
    if (shot->frames_drawn > 0) return true;
    int rank = EnvInt("HOD_RENOWN_RANK", DEBUG_RENOWN_RANK);
    DebugSeedRenown(&game->player, rank, EnvInt("HOD_RENOWN_POINTS", DEBUG_RENOWN_FREE_POINTS));
    if (hud_only) return true;
    RenownViewOpen(&game->renown_view, &game->player);
    int selected = EnvInt("HOD_RENOWN_PERK", RENOWN_NONE);
    if (selected >= 0 && selected < RENOWN_PERK_COUNT) game->renown_view.selected = selected;
    return true;
}

static bool DebugRenderAccountGate(const char *screen_name, const char *output) {
    bool signing_in = screen_name && strcmp(screen_name, "account_gate_sign_in") == 0;
    bool signed_out = screen_name && strcmp(screen_name, "account_gate_signed_out") == 0;
    if (!signing_in && !signed_out && !(screen_name && strcmp(screen_name, "account_gate") == 0)) return false;
    LoadingScreenBegin();
    LocLoadPreferred();
    AssetsLoad();
    AccountGate gate;
    AccountGateInitialize(&gate, LoadingScreenSplash(), signed_out ? "HODA_ACCOUNT_SIGNED_OUT_MESSAGE" : NULL);
    if (signing_in) AccountFormOpen(&gate.form, ACCOUNT_FORM_SIGN_IN);
    int frames = EnvInt("HOD_SHOT_FRAMES", DEBUG_SHOT_DEFAULT_FRAMES);
    for (int frame = 0; frame < frames && !WindowShouldClose(); frame++) {
        bool last = frame + 1 == frames;
        WindowBeginFrame();
        ClearBackground(BLACK);
        UiFrameBegin();
        AccountGateDraw(&gate);
        UiFrameEnd();
        if (last && output) {
            rlDrawRenderBatchActive();
            TakeScreenshot(output);
        }
        WindowEndFrame();
    }
    LocUnload();
    AssetsUnload();
    LoadingScreenEnd();
    ResourceShutdown();
    return true;
}

static const char *const DEBUG_GUILD_MEMBERS[] = {
    "Hawke",
    "Varric",
    "Aveline",
    "Merrill",
    "Fenris",
    "Isabela",
    "Anders",
    "Sebastian",
};

static const int DEBUG_GUILD_RENOWN_RANKS[] = {12, 3, 0, 21, 1, 0, 34, 45};
static const int DEBUG_GUILD_APPLICANT_RENOWN_RANKS[] = {2, 0};
static const int DEBUG_GUILD_VAULT_TIERS[] = {2, 0, 1, 3, 0, 0, 1, 0};
static const int DEBUG_GUILD_APPLICANT_VAULT_TIERS[] = {0, 1};

static const char *const DEBUG_GUILD_CHAT[] = {
    "{\"id\":1,\"time\":%lld,\"title\":\"GUILD_CHAT_EVENT_GUILD_CREATION_TITLE\","
    "\"text\":\"GUILD_CHAT_EVENT_GUILD_CREATION_MESSAGE\",\"player_rank\":999,"
    "\"params\":[{\"text\":\"Hawke\",\"loc_key\":false}]}",
    "{\"id\":2,\"time\":%lld,\"title\":\"GUILD_CHAT_EVENT_MEMBER_JOINED_TITLE\","
    "\"text\":\"GUILD_CHAT_EVENT_MEMBER_JOINED_MESSAGE\",\"player_rank\":999,"
    "\"params\":[{\"text\":\"Varric\",\"loc_key\":false}]}",
    "{\"id\":3,\"time\":%lld,\"title\":\"GUILD_CHAT_EVENT_PROMOTION_TITLE\","
    "\"text\":\"GUILD_CHAT_EVENT_PROMOTION_MESSAGE\",\"player_rank\":999,"
    "\"params\":[{\"text\":\"Varric\",\"loc_key\":false},{\"text\":\"GUILD_RANK_OFFICER\",\"loc_key\":true},"
    "{\"text\":\"Hawke\",\"loc_key\":false}]}",
    "{\"id\":4,\"time\":%lld,\"text\":\"Кто идёт в Нексус сегодня вечером?\",\"player_name\":\"Hawke\","
    "\"player_level\":24,\"player_rank\":2,\"renown_rank\":12,\"vault_tier\":2}",
    "{\"id\":5,\"time\":%lld,\"text\":\"Я в деле, но сначала прокачаю рунами отряд. Ещё пару боёв на третьей карте, "
    "и можно выдвигаться всем вместе через главные ворота.\",\"player_name\":\"Varric\",\"player_level\":21,"
    "\"player_rank\":1,\"renown_rank\":3}",
    "{\"id\":6,\"time\":%lld,\"title\":\"GUILD_CHAT_EVENT_PLAYER_APPLICATION_TITLE\","
    "\"text\":\"GUILD_CHAT_EVENT_PLAYER_APPLICATION_MESSAGE\",\"player_rank\":999,"
    "\"params\":[{\"text\":\"Bethany\",\"loc_key\":false}]}",
    "{\"id\":7,\"time\":%lld,\"text\":\"Привет всем!\",\"player_name\":\"Merrill\",\"player_level\":12,"
    "\"player_rank\":0}",
};

static const char *const DEBUG_WORLD_CHAT[] = {
    "{\"id\":1,\"time\":%lld,\"text\":\"Ищу гильдию для Натиска, 30 "
    "уровень\",\"player_id\":\"isabela\",\"player_name\":\"Isabela\","
    "\"player_level\":30,\"player_rank\":999,\"renown_rank\":21,\"vault_tier\":3}",
    "{\"id\":2,\"time\":%lld,\"text\":\"Защитники набирают игроков, заявки открыты. Нужны активные бойцы для "
    "Натиска и арены, вступайте через поиск "
    "гильдий.\",\"player_id\":\"hawke\",\"player_name\":\"Hawke\",\"player_level\":24,"
    "\"player_rank\":2,\"renown_rank\":12,\"guild_name\":\"Защитники\"}",
    "{\"id\":3,\"time\":%lld,\"text\":\"Anyone beaten the level arena with a common squad?\","
    "\"player_id\":\"fenris\",\"player_name\":\"Fenris\",\"player_level\":17,\"player_rank\":0,\"guild_name\":"
    "\"Tevinter Fugitives\"}",
};

#define DEBUG_WORLD_CHAT_COUNT ((int)(sizeof(DEBUG_WORLD_CHAT) / sizeof(DEBUG_WORLD_CHAT[0])))
#define DEBUG_WORLD_GUEST_LEVEL (GUILD_WORLD_SPEAKER_LEVEL - 2)
#define DEBUG_GUILD_MEMBER_COUNT ((int)(sizeof(DEBUG_GUILD_MEMBERS) / sizeof(DEBUG_GUILD_MEMBERS[0])))
#define DEBUG_GUILD_CHAT_COUNT ((int)(sizeof(DEBUG_GUILD_CHAT) / sizeof(DEBUG_GUILD_CHAT[0])))
#define DEBUG_GUILD_CHAT_STEP_SECONDS 1700LL
#define DEBUG_GUILD_LOGIN_STEP_SECONDS 5400LL
#define DEBUG_GUILD_RECOMMENDED 6

static void DebugSeedGuildInfo(GuildInfo *info, const char *name, int icon, GuildStatus status, long long now) {
    memset(info, 0, sizeof(*info));
    snprintf(info->summary.id, sizeof(info->summary.id), "guild-%s", name);
    StrCopy(info->summary.name, sizeof(info->summary.name), name);
    StrCopy(
        info->summary.description,
        sizeof(info->summary.description),
        "Защитники Киркволла. Ежедневные походы в Нексус и PvP-события."
    );
    StrCopy(info->motd, sizeof(info->motd), "Штурм в субботу! Не забудьте прокачать руны.");
    StrCopy(info->summary.language, sizeof(info->summary.language), "ru");
    info->summary.icon = icon;
    info->summary.status = status;
    info->summary.required_level = 10;
    info->summary.max_members = GUILD_MAX_MEMBERS;
    for (int i = 0; i < DEBUG_GUILD_MEMBER_COUNT; i++) {
        GuildMember *m = &info->members[info->member_total++];
        snprintf(m->id, sizeof(m->id), "member-%d", i);
        StrCopy(m->name, sizeof(m->name), DEBUG_GUILD_MEMBERS[i]);
        m->rank = i == 0 ? GUILD_RANK_LEADER : (i < 3 ? GUILD_RANK_OFFICER : GUILD_RANK_MEMBER);
        m->level = 24 - i * 2;
        m->renown_rank = DEBUG_GUILD_RENOWN_RANKS[i];
        m->vault_tier = DEBUG_GUILD_VAULT_TIERS[i];
        m->last_login = now - i * i * DEBUG_GUILD_LOGIN_STEP_SECONDS;
    }
    info->summary.member_count = info->member_total;
    static const char *const applicants[] = {"Bethany", "Carver"};
    for (int i = 0; i < 2; i++) {
        GuildApplicant *a = &info->applicants[info->applicant_count++];
        snprintf(a->id, sizeof(a->id), "applicant-%d", i);
        StrCopy(a->name, sizeof(a->name), applicants[i]);
        a->level = 9 + i;
        a->renown_rank = DEBUG_GUILD_APPLICANT_RENOWN_RANKS[i];
        a->vault_tier = DEBUG_GUILD_APPLICANT_VAULT_TIERS[i];
        StrCopy(a->text, sizeof(a->text), "Возьмите меня, я умею лечить!");
    }
}

static void DebugSeedGuild(Game *game) {
    Guild *g = &game->guild;
    long long now = ServerNow();
    GuildInitialize(g);
    g->known = true;
    g->rank = GUILD_RANK_LEADER;
    DebugSeedGuildInfo(&g->mine, "Защитники", 7, GUILD_STATUS_APPLICATION_ONLY, now);
    StrCopy(g->mine.members[0].id, sizeof(g->mine.members[0].id), GuildPlayerId());
    DebugSeedGuildInfo(&g->observed, "Серые Стражи", 12, GUILD_STATUS_OPEN, now);
    g->observed_ready = true;
    static const char *const names[DEBUG_GUILD_RECOMMENDED] = {
        "Серые Стражи",
        "Храмовники",
        "Круг Магов",
        "Вороны Антивы",
        "Хартия",
        "Кунари",
    };
    for (int i = 0; i < DEBUG_GUILD_RECOMMENDED; i++) {
        GuildSummary *s = &g->list[g->list_count++];
        snprintf(s->id, sizeof(s->id), "guild-%d", i);
        StrCopy(s->name, sizeof(s->name), names[i]);
        StrCopy(s->description, sizeof(s->description), "Ищем активных игроков для Нексуса и PvP.");
        StrCopy(s->language, sizeof(s->language), i % 3 ? "ru" : "en");
        s->icon = 1 + i * 3;
        s->status = (GuildStatus)(i % GUILD_STATUS_COUNT);
        s->required_level = 5 + i * 3;
        s->member_count = 30 - i * 4;
    }
    g->list_ready = true;
    for (int i = 0; i < DEBUG_GUILD_CHAT_COUNT; i++) {
        cJSON *message = cJSON_Parse(
            TextFormat(DEBUG_GUILD_CHAT[i], now - (DEBUG_GUILD_CHAT_COUNT - i) * DEBUG_GUILD_CHAT_STEP_SECONDS)
        );
        GuildAppendChat(g, GUILD_CHANNEL_GUILD, message);
        cJSON_Delete(message);
    }
    for (int i = 0; i < DEBUG_WORLD_CHAT_COUNT; i++) {
        cJSON *message = cJSON_Parse(
            TextFormat(DEBUG_WORLD_CHAT[i], now - (DEBUG_WORLD_CHAT_COUNT - i) * DEBUG_GUILD_CHAT_STEP_SECONDS)
        );
        GuildAppendChat(g, GUILD_CHANNEL_WORLD, message);
        cJSON_Delete(message);
    }
    g->unread = 2;
    g->notices[g->notice_count++] = (GuildNotice){GUILD_NOTICE_PROMOTED, "Защитники", GUILD_RANK_OFFICER};
}

#define DEBUG_ONSLAUGHT_GUILDS 9
#define DEBUG_ONSLAUGHT_TOP_BANNERS 4200
#define DEBUG_ONSLAUGHT_BANNER_STEP 380
#define DEBUG_ONSLAUGHT_MEMBER_BANNERS 520
#define DEBUG_ONSLAUGHT_MY_RANK 2
#define DEBUG_ONSLAUGHT_RUNNING_FOR (36LL * 3600LL)
#define DEBUG_ONSLAUGHT_ENDED_FOR (12LL * 3600LL)
#define DEBUG_ONSLAUGHT_STARTS_IN (20LL * 3600LL)

typedef enum { DEBUG_WAR_CURRENT, DEBUG_WAR_PREVIOUS, DEBUG_WAR_NEXT } DebugWarPhase;

static void DebugSeedOnslaught(Guild *g, long long cycle, bool finished) {
    static const char *const names[DEBUG_ONSLAUGHT_GUILDS] = {
        "Серые Стражи",
        "Защитники",
        "Храмовники",
        "Круг Магов",
        "Вороны Антивы",
        "Хартия",
        "Кунари",
        "Инквизиция",
        "Долийцы",
    };
    GuildOnslaught *o = GuildOnslaughtFor(g, cycle);
    memset(o, 0, sizeof(*o));
    o->cycle = cycle;
    o->ready = true;
    o->finished = finished;
    o->total_guilds = DEBUG_ONSLAUGHT_GUILDS;
    for (int i = 0; i < DEBUG_ONSLAUGHT_GUILDS; i++) {
        GuildStanding *s = &o->guilds[o->guild_count++];
        snprintf(s->id, sizeof(s->id), "guild-%d", i);
        StrCopy(s->name, sizeof(s->name), names[i]);
        s->icon = i == DEBUG_ONSLAUGHT_MY_RANK - 1 ? g->mine.summary.icon : 2 + i * 2;
        s->banners = DEBUG_ONSLAUGHT_TOP_BANNERS - i * DEBUG_ONSLAUGHT_BANNER_STEP;
        s->rank = i + 1;
    }
    o->mine = o->guilds[DEBUG_ONSLAUGHT_MY_RANK - 1];
    o->has_mine = true;
    for (int i = 0; i < g->mine.member_total; i++) {
        GuildContribution *c = &o->members[o->member_count++];
        StrCopy(c->id, sizeof(c->id), g->mine.members[i].id);
        StrCopy(c->name, sizeof(c->name), g->mine.members[i].name);
        c->banners = DEBUG_ONSLAUGHT_MEMBER_BANNERS - i * i * 12;
        c->renown_rank = g->mine.members[i].renown_rank;
        c->vault_tier = g->mine.members[i].vault_tier;
    }
    GuildRankContributions(o);
    o->my_banners = o->members[0].banners;
    o->minimum_banners = PvpEventForCycle(cycle)->guild_minimum_banners;
    o->award_rank = finished ? DEBUG_ONSLAUGHT_MY_RANK : 0;
}

static void DebugPinOnslaughtClock(DebugWarPhase phase) {
    ServerNowShift(0);
    long long guild = PvpGuildCycleAfter(PvpEventCycle(ServerNow()));
    long long at = PvpEventCycleStart(guild) - DEBUG_ONSLAUGHT_STARTS_IN;
    if (phase == DEBUG_WAR_CURRENT) at = PvpEventCycleStart(guild) + DEBUG_ONSLAUGHT_RUNNING_FOR;
    if (phase == DEBUG_WAR_PREVIOUS) at = PvpEventCycleStart(guild + 1) + DEBUG_ONSLAUGHT_ENDED_FOR;
    ServerNowShift(at - (long long)time(NULL));
}

static bool DebugPrepareOnslaught(Game *game, DebugShot *shot) {
    static const struct {
        const char *screen;
        DebugWarPhase phase;
    } shots[] = {
        {"guild_war", DEBUG_WAR_CURRENT},
        {"guild_war_members", DEBUG_WAR_CURRENT},
        {"guild_war_help", DEBUG_WAR_CURRENT},
        {"guild_war_previous", DEBUG_WAR_PREVIOUS},
        {"guild_war_next", DEBUG_WAR_NEXT},
        {"goals_guild_award", DEBUG_WAR_PREVIOUS},
    };
    int match = -1;
    for (int i = 0; i < (int)(sizeof(shots) / sizeof(shots[0])); i++)
        if (DebugShotIs(shot, shots[i].screen)) match = i;
    if (match < 0) return false;
    if (shot->frames_drawn == 0) {
        DebugSeedGuild(game);
        DebugPinOnslaughtClock(shots[match].phase);
        if (game->player.level < GUILD_LEVEL_UNLOCK) game->player.level = GUILD_LEVEL_UNLOCK;
        GuildViewLoadEmblems(&game->guild_view);
        if (shots[match].phase == DEBUG_WAR_CURRENT)
            DebugSeedOnslaught(&game->guild, GuildCurrentOnslaughtCycle(), false);
        if (shots[match].phase == DEBUG_WAR_PREVIOUS)
            DebugSeedOnslaught(&game->guild, GuildPreviousOnslaughtCycle(), true);
        GuildViewShowWar(&game->guild_view, &game->guild);
        game->guild_view.war_board = DebugShotIs(shot, "guild_war_members") ? GUILD_WAR_MEMBERS : GUILD_WAR_GUILDS;
        game->guild_view.war_help = DebugShotIs(shot, "guild_war_help");
        if (DebugShotIs(shot, "goals_guild_award")) MissionsOpen(&game->missions, &game->player, GOALS_TAB_EVENTS);
    }
    game->screen = DebugShotIs(shot, "goals_guild_award") ? SCREEN_MISSIONS : SCREEN_GUILD;
    return true;
}

static bool DebugPrepareGuildDialogs(Game *game, DebugShot *shot) {
    bool report = DebugShotIs(shot, "guild_report");
    bool application = DebugShotIs(shot, "guild_report_application");
    bool review = DebugShotIs(shot, "guild_review");
    if (!report && !application && !review) return false;
    if (shot->frames_drawn == 0) {
        DebugSeedGuild(game);
        if (game->player.level < GUILD_LEVEL_UNLOCK) game->player.level = GUILD_LEVEL_UNLOCK;
        GuildView *v = &game->guild_view;
        GuildViewLoadEmblems(v);
        const GuildApplicant *a = &game->guild.mine.applicants[0];
        GuildViewShowHome(v, report ? GUILD_HOME_MEMBER : GUILD_HOME_APPLICATIONS);
        if (report) GuildViewOpenReport(v, GUILD_REPORT_GUILD, game->guild.mine.summary.id, "", "");
        if (application) GuildViewOpenReport(v, GUILD_REPORT_APPLICATION, a->id, a->name, a->text);
        if (report) v->report_choice = GUILD_ABUSE_SEXUAL;
        if (review) GuildViewReview(v, a);
    }
    game->screen = SCREEN_GUILD;
    return true;
}

static const GuildMember *DebugLiveDuelTarget(const Guild *g) {
    for (int i = 0; i < g->mine.member_total; i++)
        if (strcmp(g->mine.members[i].id, GuildPlayerId())) return &g->mine.members[i];
    return NULL;
}

static bool DebugPrepareLiveGuildFlow(Game *game, DebugShot *shot) {
    bool war = DebugShotIs(shot, "guild_live_war");
    bool duel = DebugShotIs(shot, "guild_live_duel");
    bool report = DebugShotIs(shot, "guild_live_report");
    bool claim = DebugShotIs(shot, "guild_live_claim");
    if (!war && !duel && !report && !claim) return false;
    static bool started = false;
    Guild *g = &game->guild;
    if (game->player.level < GUILD_LEVEL_UNLOCK) game->player.level = GUILD_LEVEL_UNLOCK;
    if (started) return true;
    game->screen = SCREEN_HOME;
    if (claim) BackendBeginProfileFetch();
    bool settled = g->known && !GuildBusy(g) && (!claim || (g->previous.ready && BackendProfileFetchSettled()));
    if (!settled) return true;
    started = true;
    if (claim) {
        char *text = NULL;
        long long revision = 0;
        if (BackendFetchProfile(&text, &revision) == BACKEND_PROFILE_FOUND) BackendAcceptProfile(revision);
        free(text);
        MissionsOpen(&game->missions, &game->player, GOALS_TAB_EVENTS);
        game->screen = SCREEN_MISSIONS;
        GuildClaimOnslaught(g, &game->player);
        return true;
    }
    GameOpenGuild(game, false);
    GuildView *v = &game->guild_view;
    if (war) GuildViewShowWar(v, g);
    const GuildMember *target = DebugLiveDuelTarget(g);
    if (duel && target) {
        GuildRequestDuel(g, target->id);
        GuildViewWait(v, GUILD_REQUEST_DUEL);
    }
    if (report) {
        GuildViewOpenReport(v, GUILD_REPORT_GUILD, g->mine.summary.id, "", "");
        v->report_choice = GUILD_ABUSE_HARASSMENT;
        GuildViewSubmitReport(v, g);
    }
    return true;
}

static void DebugPrepareGuild(Game *game, DebugShot *shot) {
    if (DebugPrepareOnslaught(game, shot) || DebugPrepareGuildDialogs(game, shot)) return;
    static const struct {
        const char *screen;
        GuildPage page;
        GuildHomeMode mode;
    } shots[] = {
        {"guild_find", GUILD_PAGE_FIND, GUILD_HOME_MEMBER},
        {"guild_create", GUILD_PAGE_CREATE, GUILD_HOME_MEMBER},
        {"guild_create_confirm", GUILD_PAGE_CREATE, GUILD_HOME_MEMBER},
        {"guild_home", GUILD_PAGE_HOME, GUILD_HOME_MEMBER},
        {"guild_observe", GUILD_PAGE_HOME, GUILD_HOME_OBSERVE},
        {"guild_applications", GUILD_PAGE_HOME, GUILD_HOME_APPLICATIONS},
        {"guild_chat", GUILD_PAGE_CHAT, GUILD_HOME_MEMBER},
        {"guild_world_chat", GUILD_PAGE_CHAT, GUILD_HOME_MEMBER},
        {"guild_world_chat_guest", GUILD_PAGE_CHAT, GUILD_HOME_MEMBER},
        {"guild_world_chat_report", GUILD_PAGE_CHAT, GUILD_HOME_MEMBER},
    };
    bool live_chat = DebugShotIs(shot, "guild_live_chat");
    if (live_chat || DebugShotIs(shot, "guild_live_home")) {
        static bool opened = false;
        if (game->player.level < GUILD_LEVEL_UNLOCK) game->player.level = GUILD_LEVEL_UNLOCK;
        if (!opened && game->guild.known && !GuildBusy(&game->guild)) {
            GameOpenGuild(game, live_chat);
            opened = true;
        }
        game->screen = opened ? SCREEN_GUILD : SCREEN_HOME;
        return;
    }
    bool home_buttons = DebugShotIs(shot, "guild_home_buttons");
    int match = -1;
    for (int i = 0; i < (int)(sizeof(shots) / sizeof(shots[0])); i++)
        if (DebugShotIs(shot, shots[i].screen)) match = i;
    if (match < 0 && !home_buttons) return;
    if (shot->frames_drawn == 0) {
        if (match >= 0 && shots[match].page == GUILD_PAGE_FIND)
            GuildViewShowFind(&game->guild_view, &game->guild, GUILD_FIND_RECOMMENDED);
        DebugSeedGuild(game);
        if (game->player.level < GUILD_LEVEL_UNLOCK) game->player.level = GUILD_LEVEL_UNLOCK;
        if (match >= 0) {
            GuildViewLoadEmblems(&game->guild_view);
            if (shots[match].page == GUILD_PAGE_FIND) {
                game->guild.rank = GUILD_RANK_NOT_MEMBER;
                game->guild.has_application = true;
                game->guild.applied = game->guild.list[1];
            } else if (shots[match].page == GUILD_PAGE_CREATE) {
                GuildViewShowCreate(&game->guild_view, &game->guild, false);
                game->guild_view.draft.icon = 7;
                TextFieldSet(&game->guild_view.name, "Защитники");
                if (DebugShotIs(shot, "guild_create_confirm")) {
                    game->guild.rank = GUILD_RANK_NOT_MEMBER;
                    game->player.gold = GUILD_CREATION_GOLD_COST;
                    GuildViewSubmitCreate(&game->guild_view, &game->guild, &game->player);
                }
            } else if (DebugShotIs(shot, "guild_world_chat_guest")) {
                game->guild.rank = GUILD_RANK_NOT_MEMBER;
                game->player.level = DEBUG_WORLD_GUEST_LEVEL;
                GuildViewShowChat(&game->guild_view, &game->guild);
            } else if (shots[match].page == GUILD_PAGE_CHAT) {
                GuildViewShowChat(&game->guild_view, &game->guild);
                bool report = DebugShotIs(shot, "guild_world_chat_report");
                if (report || DebugShotIs(shot, "guild_world_chat"))
                    GuildViewShowChannel(&game->guild_view, &game->guild, GUILD_CHANNEL_WORLD);
                const GuildChatLine *reported = &game->guild.channels[GUILD_CHANNEL_WORLD].lines[0];
                if (report)
                    GuildViewOpenReport(
                        &game->guild_view, GUILD_REPORT_WORLD_LINE, "1", reported->title, reported->text
                    );
                TextFieldSet(&game->guild_view.chat_input, "Встречаемся у ворот");
            } else if (shots[match].page == GUILD_PAGE_HOME) {
                GuildViewShowHome(&game->guild_view, shots[match].mode);
                if (shots[match].mode == GUILD_HOME_MEMBER) game->guild_view.expanded_member = 1;
            }
        }
    }
    game->screen = home_buttons ? SCREEN_HOME : SCREEN_GUILD;
}

static const char *const DEBUG_EXPEDITION_BENCH[] = {
    "UNIT_CARTATHUG",
    "UNIT_CARTASMUGGLER",
    "UNIT_CIRCLEAPPRENTICE",
    "UNIT_SKELETONMAGE",
    "UNIT_ELFBANDIT",
    "UNIT_BLACKSTONEIRREGULAR",
    "UNIT_FERELDANKNIGHT",
    "UNIT_ENRAGEDSPIRIT",
    "UNIT_COTERIETHUG",
    "UNIT_INFERNOGOLEM",
    "UNIT_ELVENMAGE",
    "UNIT_REDIRONMAGE",
};

static int DebugRosterIndexOf(const Player *p, const char *id) {
    for (int i = p->roster_count - 1; i >= 0; i--)
        if (!strcmp(p->roster[i].id, id)) return i;
    return -1;
}

static void DebugStartExpedition(Game *game, const char *id, const char *const *heroes, int count, long long ago) {
    Player *p = &game->player;
    int party[EXPEDITION_PARTY_CAPACITY];
    for (int i = 0; i < count; i++) party[i] = DebugRosterIndexOf(p, heroes[i]);
    if (!ExpeditionStart(p, ExpeditionIndexById(id), party, count, ServerNow() - ago))
        TraceLog(LOG_WARNING, "Debug: cannot start expedition %s", id);
}

static void DebugSendExpedition(Game *game, const char *id, long long ago) {
    Player *p = &game->player;
    int def = ExpeditionIndexById(id), party[EXPEDITION_PARTY_CAPACITY];
    int count = ExpeditionAutoFill(p, def, party);
    if (!ExpeditionStart(p, def, party, count, ServerNow() - ago))
        TraceLog(LOG_WARNING, "Debug: cannot send expedition %s", id);
}

static void DebugCompleteChapters(Player *p, const char *chain_id, int chapters) {
    for (int chain = 0; chain < ExpeditionChainCount(); chain++) {
        const ExpeditionChain *chronicle = ExpeditionChainAt(chain);
        if (strcmp(chronicle->id, chain_id) != 0) continue;
        for (int i = 0; i < chapters && i < chronicle->chapter_count; i++)
            p->expeditions.completed[chronicle->chapters[i]] = true;
    }
}

static void DebugPrepareExpeditionTabs(Game *game, const DebugShot *shot) {
    Player *p = &game->player;
    ExpeditionsView *v = &game->expeditions;
    long long now = ServerNow();
    if (DebugShotIs(shot, "expeditions_story")) {
        DebugCompleteChapters(p, "fifth_blight", DEBUG_EXPEDITION_CHAPTERS_DONE);
        DebugCompleteChapters(p, "tales_of_ferelden", EXPEDITION_CHAPTER_CAPACITY);
        DebugCompleteChapters(p, "awakening", 1);
        DebugSendExpedition(game, "aw_amaranthine", DEBUG_EXPEDITION_JUST_LEFT);
        ExpeditionsSelectTab(v, EXPEDITIONS_TAB_STORY);
    } else if (DebugShotIs(shot, "expeditions_timed")) {
        int daily[EXPEDITION_POOL_CAPACITY], weekly[EXPEDITION_POOL_CAPACITY];
        ExpeditionOffer(EXPEDITION_KIND_DAILY, now, daily);
        int weeklies = ExpeditionOffer(EXPEDITION_KIND_WEEKLY, now, weekly);
        DebugSendExpedition(game, ExpeditionAt(daily[0])->id, DEBUG_EXPEDITION_LONG_AGO * 4);
        if (weeklies > 1) p->expeditions.period_starts[weekly[1]] = now - DEBUG_EXPEDITION_JUST_LEFT;
        ExpeditionsSelectTab(v, EXPEDITIONS_TAB_TIMED);
    } else if (DebugShotIs(shot, "expeditions_mythic")) {
        p->level = EnvInt("HOD_EXPEDITION_LEVEL", DEBUG_EXPEDITION_MYTHIC_LEVEL);
        ExpeditionsSelectTab(v, EXPEDITIONS_TAB_BOARD);
        v->board_scroll.offset = DEBUG_EXPEDITION_SCROLL_TO_END;
    }
}

static void DebugRevealExpeditionRewards(Game *game, const DebugShot *shot) {
    Player *p = &game->player;
    ExpeditionsView *v = &game->expeditions;
    bool heroes = DebugShotIs(shot, "expeditions_reveal_hero");
    v->reward = (ExpeditionReward){.expeditions = 2, .great_successes = 1, .gold = 1240, .gems = 6, .hero_xp = 200};
    if (heroes) {
        v->reward.heroes[0] = DebugRosterIndexOf(p, "UNIT_INFERNOGOLEM");
        v->reward.hero_new[0] = true;
        v->reward.hero_count = 1;
    } else {
        for (int i = 0; i < GearCatalogCount() && v->reward.gear_count < 2; i++)
            if (GearDefAt(i)->rarity == v->reward.gear_count + 2) v->reward.gear[v->reward.gear_count++] = i;
        v->reward.runes[0] = RuneDefIndex("rune-power-2");
        v->reward.rune_new[0] = true;
        v->reward.rune_count = 1;
    }
    v->reveal_pending = true;
    ExpeditionsRevealRewards(v, &game->store);
    game->store_return_screen = SCREEN_EXPEDITIONS;
    if (heroes) {
        game->store.view = STORE_VIEW_RESULT;
        game->store.phase_time = STORE_OPEN_COMPLETE;
        game->store.result_time = 1.0f;
    } else {
        DebugAdvanceItemReveal(&game->store);
    }
}

static void DebugPrepareExpeditions(Game *game, DebugShot *shot) {
    if (!shot->screen || strncmp(shot->screen, "expeditions", strlen("expeditions")) != 0) return;
    bool reveal = strncmp(shot->screen, "expeditions_reveal", strlen("expeditions_reveal")) == 0;
    game->screen = DebugShotIs(shot, "expeditions_home")     ? SCREEN_HOME
                   : DebugShotIs(shot, "expeditions_roster") ? SCREEN_HEROES
                   : reveal                                  ? SCREEN_STORE
                                                             : SCREEN_EXPEDITIONS;
    if (shot->flow_started) return;
    shot->flow_started = true;
    Player *p = &game->player;
    p->level = EnvInt("HOD_EXPEDITION_LEVEL", DEBUG_EXPEDITION_LEVEL);
    p->expeditions = (PlayerExpeditions){0};
    int added = 0;
    for (int i = 0; i < (int)(sizeof(DEBUG_EXPEDITION_BENCH) / sizeof(DEBUG_EXPEDITION_BENCH[0])); i++)
        DebugConsumeDefinition(game, DEBUG_EXPEDITION_BENCH[i], &added);
    HeroesSyncRoster(&game->heroes, p);
    static const char *const patrol[] = {"UNIT_BLACKSTONEIRREGULAR"};
    static const char *const delvers[] = {"UNIT_CARTATHUG", "UNIT_CARTASMUGGLER", "UNIT_COTERIETHUG"};
    static const char *const gatherers[] = {"UNIT_ELFBANDIT", "UNIT_CIRCLEAPPRENTICE"};
    DebugStartExpedition(game, "lothering", patrol, 1, DEBUG_EXPEDITION_LONG_AGO);
    DebugStartExpedition(game, "deep_roads", delvers, 3, DEBUG_EXPEDITION_HALF_WAY);
    DebugStartExpedition(game, "hinterlands", gatherers, 2, DEBUG_EXPEDITION_JUST_LEFT);
    ExpeditionsOpen(&game->expeditions);
    ExpeditionsView *v = &game->expeditions;
    DebugPrepareExpeditionTabs(game, shot);
    if (DebugShotIs(shot, "expeditions_roster")) {
        game->heroes.roster.sort = ROSTER_SORT_NEWEST;
        game->heroes.roster.pin_squad = false;
        RosterRefreshOrder(&game->heroes.roster, p);
    }
    if (DebugShotIs(shot, "expeditions_party")) ExpeditionsOpenParty(v, p, ExpeditionIndexById("fade_rift"));
    if (DebugShotIs(shot, "expeditions_recall")) {
        v->selected = ExpeditionIndexById("deep_roads");
        v->dialog = EXPEDITIONS_DIALOG_RECALL;
    }
    if (reveal) DebugRevealExpeditionRewards(game, shot);
    if (DebugShotIs(shot, "expeditions_reward")) {
        int def = ExpeditionIndexById("lothering");
        v->reward = ExpeditionClaim(p, &def, 1, ServerNow());
        HeroesSyncRoster(&game->heroes, p);
        v->dialog = EXPEDITIONS_DIALOG_REWARD;
    }
}

static void DebugSeedKeys(Player *player) {
    const char *text = getenv("HOD_KEYS");
    for (int key = 0; text && *text && key < NEXUS_KEY_COUNT; key++) {
        char *end;
        long count = strtol(text, &end, 10);
        if (end == text) return;
        player->keys[key] = (int)Clamp((float)count, 0.0f, (float)NEXUS_KEY_MAX);
        text = *end == ',' ? end + 1 : end;
    }
}

static void DebugPrepareNotice(Game *game) {
    const char *notice = getenv("HOD_NOTICE");
    if (!notice || game->notice.open) return;
    if (strcmp(notice, "energy") == 0)
        GameOpenNotice(game, "REFRESH_ENERGY_MAX_CTA_TITLE", "REFRESH_ENERGY_MAX_CTA_MESSAGE");
    if (strcmp(notice, "retreat") == 0) GameOpenNotice(game, NULL, "BACK_BUTTON_DURING_BATTLE_MESSAGE");
    if (strcmp(notice, "revive") == 0) GameOpenNotice(game, "NEXUS_REVIVE_SUCCESS_TITLE", "NEXUS_REVIVE_SUCCESS_BODY");
}

static void DebugSelectSquad(Player *player) {
    int squad = EnvInt("HOD_SQUAD", 0) - 1;
    if (squad < 0 || squad >= PLAYER_MAX_SQUADS) return;
    if (PlayerSquadCount(player, squad) == 0)
        memcpy(player->squads[squad], player->squads[0], sizeof(player->squads[0]));
    PlayerSquadSelect(player, squad);
}

static void DebugShotPrepare(Game *game, DebugShot *shot) {
    DebugPrepareNotice(game);
    if (shot->frames_drawn == 0) DebugSelectSquad(&game->player);
    DebugSeedKeys(&game->player);
    if (DebugPrepareTutorial(game, shot) || DebugPrepareNamePrompt(game, shot) ||
        DebugPrepareLevelPacePrompt(game, shot))
        return;
    if (DebugPrepareOptions(game, shot) || DebugPrepareClientUpdate(game, shot)) return;
    if (DebugPrepareProfile(game, shot) || DebugPrepareRenown(game, shot)) return;
    if (DebugPrepareMaintenance(game, shot)) return;
    if (DebugPrepareLiveGuildFlow(game, shot)) return;
    game->screen = shot->consume_opened ? SCREEN_CONSUME : SCREEN_HEROES;
    if (DebugShotIs(shot, "home")) game->screen = SCREEN_HOME;
    if (DebugShotIs(shot, "quests")) game->screen = SCREEN_QUESTS;
    if (DebugShotIsAny(
            shot,
            (const char *const[]){
                "missions",
                "missions_claim",
                "goals_trophies",
                "goals_trophies_rivals",
                "goals_battles",
                "goals_events",
                "goals_events_ladder",
                "goals_events_ladder_claimed",
                "goals_daily",
                "goals_daily_weekly",
                "goals_daily_locked"
            },
            11
        ))
        game->screen = SCREEN_MISSIONS;
    DebugActivateBattleRunes(game, shot);
    DebugPrepareRunes(game, shot);
    DebugPrepareConsume(game, shot);
    DebugPrepareFortify(game, shot);
    DebugPrepareGear(game, shot);
    DebugPrepareGallery(game, shot);
    DebugPrepareFactionBonus(game, shot);
    DebugPrepareHeroStars(game, shot);
    DebugPrepareRosterMenu(game, shot);
    DebugSeedGoals(game, shot);
    DebugSeedMissions(game, shot);
    DebugSeedTimedQuests(game, shot);
    if (DebugShotIs(shot, "gallery_unit")) game->screen = SCREEN_GALLERY;
    DebugPrepareStore(game, shot);
    DebugPrepareNexus(game, shot);
    DebugPrepareNews(game, shot);
    DebugPrepareQuestLadder(game, shot);
    DebugPrepareCampaignMap(game, shot);
    DebugPrepareNexusBattle(game, shot);
    DebugPrepareBattle(game, shot);
    DebugPreparePvp(game, shot);
    DebugOpenBattleRunes(game, shot);
    DebugPrepareGuild(game, shot);
    DebugPrepareMapProgress(game, shot);
    DebugPrepareExpeditions(game, shot);
    int selected_hero = EnvInt("HOD_SELECT", -1);
    if (selected_hero >= 0 && selected_hero < game->heroes.card_count) game->heroes.selected = selected_hero;
    DebugOpenResourceDialog(game, shot);
    DebugBurstBattleFx(game, shot);
    DebugPlayHeroMelee(game, shot);
}

static bool DebugShotCapture(DebugShot *shot) {
    if (++shot->frames_drawn < shot->capture_frame) return false;
    rlDrawRenderBatchActive();
    TakeScreenshot(shot->output);
    return true;
}
