static void GauntletGrant(Player *player, const PvpPayout *loot) {
    if (!PvpGrantUnits(player, loot)) TraceLog(LOG_WARNING, "Gauntlet: could not grant the won heroes");
    PvpGrantItems(player, loot);
    player->gold = ProgressionSaturatingAdd(player->gold, loot->gold);
    player->gems = ProgressionSaturatingAdd(player->gems, loot->gems);
}

void GauntletResultAddLoot(BattleRewardResult *result, const PvpPayout *loot) {
    result->event_payout = *loot;
    result->gold_reward = ProgressionSaturatingAdd(result->gold_reward, loot->gold);
    result->gems_reward = ProgressionSaturatingAdd(result->gems_reward, loot->gems);
}

static bool GauntletFirstClearFits(const Player *player, const GauntletMap *map, int step) {
    return GauntletFirstClearDue(&player->gauntlet, map, step) &&
           PvpRosterRoom(player) >= GauntletHeroesAtStake(GauntletNodeAt(map, step), true);
}

static void
GauntletAwardNode(Player *player, const GauntletMap *map, int step, bool first_clear, BattleRewardResult *result) {
    const GauntletNode *node = GauntletNodeAt(map, step);
    GauntletDrops drops = GauntletRoll(map, step, &player->store_rng_state);
    if (PvpRosterRoom(player) < GAUNTLET_NODE_HEROES) drops.hero = NULL;
    PvpPayout loot = GauntletPayoutOf(node, drops, first_clear);
    GauntletGrant(player, &loot);
    GauntletResultAddLoot(result, &loot);
}

static void GauntletCommitRun(PlayerGauntlet *gauntlet, const GauntletMap *map) {
    PlayerNexusRun *run = &gauntlet->run;
    if (run->committed) return;
    *run = (PlayerNexusRun){
        .event_index = NEXUS_GAUNTLET_EVENT,
        .difficulty_index = GauntletMapIndex(map->id),
        .current_node_step = 1,
        .selected_node_step = 1,
        .committed = true,
    };
    StrCopy(run->map_id, sizeof(run->map_id), map->id);
    if (gauntlet->remaining_runs > 0) gauntlet->remaining_runs--;
}

static void GauntletAdvance(PlayerGauntlet *gauntlet, const GauntletMap *map, int step) {
    PlayerGauntletMap *record = PlayerGauntletMapEnsure(gauntlet, map->id);
    if (record && step > record->best_step) record->best_step = step;
    if (step < map->node_count) {
        gauntlet->run.current_node_step = gauntlet->run.selected_node_step = step + 1;
        return;
    }
    if (record && record->completions < INT_MAX) record->completions++;
    gauntlet->run = (PlayerNexusRun){0};
}

BattleRewardResult GauntletResolveBattle(
    Player *player, const GauntletMap *map, int step, bool won, int crit_gold, GauntletLootSource source
) {
    BattleRewardResult result = {.won = won, .node_index = step - 1};
    const GauntletNode *node = GauntletNodeAt(map, step);
    PlayerGauntlet *gauntlet = &player->gauntlet;
    if (!node || step != (gauntlet->run.committed ? gauntlet->run.current_node_step : 1)) return result;
    if (gauntlet->run.committed && strcmp(gauntlet->run.map_id, map->id) != 0) return result;

    BattleRewardSnapshotPre(&result, player);
    result.resolved = true;
    result.wins_to_master = 1;
    result.map_index = result.next_map_index = NEXUS_GAUNTLET_EVENT;
    result.next_node_index = step - 1;
    GauntletCommitRun(gauntlet, map);
    if (!won) {
        BattleRewardSnapshotPost(&result, player);
        return result;
    }

    result.completions_post = 1;
    result.default_gold_reward = node->gold;
    result.crit_gold_reward = crit_gold > 0 ? crit_gold : 0;
    result.gold_reward = ProgressionSaturatingAdd(result.default_gold_reward, result.crit_gold_reward);
    bool first_clear = GauntletFirstClearFits(player, map, step);
    result.xp_reward = node->xp + (first_clear ? node->first_clear_xp : 0);
    ProgressionApplyRewardBonuses(player, &result);
    StoreAwardWinDrops(player);
    player->gold = ProgressionSaturatingAdd(player->gold, result.gold_reward);
    if (source == GAUNTLET_LOOT_ROLLED_HERE)
        GauntletAwardNode(player, map, step, first_clear, &result);
    else
        result.gauntlet_loot_pending = true;
    ProgressionAwardBattleXp(player, result.xp_reward);

    result.advanced = step < map->node_count;
    if (result.advanced) result.next_node_index = step;
    GauntletAdvance(gauntlet, map, step);
    BattleRewardSnapshotPost(&result, player);
    return result;
}

bool GauntletUnlock(Player *player, long long now) {
    const GauntletCatalog *catalog = GauntletCatalogGet();
    if (!catalog->loaded) return false;
    player->gauntlet.run = (PlayerNexusRun){0};
    player->gauntlet.unlocked_at = now;
    player->gauntlet.remaining_runs = catalog->max_runs;
    return true;
}

void GauntletResetRun(Player *player) {
    player->gauntlet.run = (PlayerNexusRun){0};
}
