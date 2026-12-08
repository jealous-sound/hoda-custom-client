#define PVP_LADDER_CAPACITY 250
#define PVP_LADDER_ROUTE "pvp/ladder"
#define PVP_LADDER_RIVAL_ROUTE_FORMAT PVP_LADDER_ROUTE "/%s"
#define PVP_EVENT_LADDER_ROUTE "pvp/event/ladder"
#define PVP_EVENT_LADDER_RIVAL_ROUTE_FORMAT PVP_EVENT_LADDER_ROUTE "/%s"
#define PVP_LADDER_TROPHIES_FIELD "trophies"
#define PVP_LADDER_BANNERS_FIELD "banners"
#define PVP_LADDER_WEEKLY_FIELD "weekly"
#define PVP_LADDER_FINISHED_WEEK_FIELD "finished"
#define PVP_LADDER_UNCLAIMED_REWARD_FIELD "reward"
#define PVP_LADDER_WEEK_CHECK_RETRY_SECONDS 600
#define PVP_LEADERBOARD_CAPACITY (PVP_BOT_CAPACITY + PVP_LADDER_CAPACITY + 1)

typedef struct {
    char id[PVP_DUEL_ID_CAP];
    char name[PLAYER_NAME_CAPACITY];
    int level;
    int score;
    int renown_rank;
    int vault_tier;
} PvpLadderPlayer;

typedef struct {
    long long week;
    int rank;
    int gems;
    bool claimed;
} PvpLadderWeekReward;

typedef struct {
    bool known;
    long long ends_at;
    int rank;
    PvpLadderWeekReward finished;
    long long claim_sent_for_week;
    long long check_at;
} PvpLadderWeekly;

typedef struct {
    PvpLadderPlayer players[PVP_LADDER_CAPACITY];
    int player_count;
    int revision;
    bool refresh_wanted;
    PvpLadderWeekly weekly;
} PvpLadder;

typedef struct {
    long long cycle;
    int rank;
} PvpEventStanding;

typedef struct {
    PvpLadder rivals;
    long long cycle;
    PvpEventStanding finished[PVP_EVENT_RESULT_CAPACITY];
    int finished_count;
} PvpEventLadder;

static PvpLadder pvp_ladder;
static PvpEventLadder pvp_event_ladder;

void PvpLadderRefresh(PvpLadder *ladder) {
    ladder->refresh_wanted = BackendEnabled();
}

bool PvpLadderTakeRefresh(PvpLadder *ladder) {
    bool wanted = ladder->refresh_wanted;
    ladder->refresh_wanted = false;
    return wanted;
}

static bool PvpLadderCanList(const char *id, const char *name) {
    return id[0] && strlen(id) < PVP_DUEL_ID_CAP && name[0];
}

static void PvpLadderAdoptPlayers(PvpLadder *ladder, const cJSON *reply, const char *score_field) {
    ladder->player_count = 0;
    const cJSON *listed;
    cJSON_ArrayForEach(listed, cJSON_GetObjectItemCaseSensitive(reply, "players")) {
        if (ladder->player_count >= PVP_LADDER_CAPACITY) break;
        const char *id = JsonStr(listed, "id");
        const char *name = JsonStr(listed, "name");
        if (!PvpLadderCanList(id, name)) continue;
        PvpLadderPlayer *player = &ladder->players[ladder->player_count++];
        StrCopy(player->id, sizeof(player->id), id);
        StrCopy(player->name, sizeof(player->name), name);
        player->level = JsonInt(listed, "level");
        player->score = JsonInt(listed, score_field);
        player->renown_rank = RenownRankOfListedPlayer(listed);
        player->vault_tier = VaultTierOfListedPlayer(listed);
    }
    ladder->revision++;
}

static const cJSON *PvpLadderFinishedWeekJson(const cJSON *weekly) {
    const cJSON *finished = cJSON_GetObjectItemCaseSensitive(weekly, PVP_LADDER_FINISHED_WEEK_FIELD);
    if (cJSON_IsObject(finished)) return finished;
    return cJSON_GetObjectItemCaseSensitive(weekly, PVP_LADDER_UNCLAIMED_REWARD_FIELD);
}

static void PvpLadderAdoptWeekly(PvpLadderWeekly *weekly, const cJSON *reply, long long now, bool claim_in_flight) {
    const cJSON *json = cJSON_GetObjectItemCaseSensitive(reply, PVP_LADDER_WEEKLY_FIELD);
    *weekly = (PvpLadderWeekly){.claim_sent_for_week = weekly->claim_sent_for_week, .check_at = weekly->check_at};
    if (!cJSON_IsObject(json)) return;
    weekly->known = true;
    weekly->ends_at = now + JsonInt(json, "seconds_left");
    if (weekly->ends_at > weekly->check_at) weekly->check_at = weekly->ends_at;
    weekly->rank = JsonInt(json, "rank");
    const cJSON *finished = PvpLadderFinishedWeekJson(json);
    PvpLadderWeekReward standing = {
        JsonInt(finished, "week"), JsonInt(finished, "rank"), JsonInt(finished, "gems"), JsonBool(finished, "claimed")
    };
    bool server_has_not_seen_the_claim = claim_in_flight && standing.week == weekly->claim_sent_for_week;
    if (server_has_not_seen_the_claim) standing.claimed = true;
    if (standing.gems > 0) weekly->finished = standing;
}

void PvpLadderAdoptAt(PvpLadder *ladder, const cJSON *reply, long long now, bool claim_in_flight) {
    PvpLadderAdoptWeekly(&ladder->weekly, reply, now, claim_in_flight);
    PvpLadderAdoptPlayers(ladder, reply, PVP_LADDER_TROPHIES_FIELD);
}

void PvpLadderAdopt(PvpLadder *ladder, const cJSON *reply) {
    PvpLadderAdoptAt(ladder, reply, ServerNow(), !ServerActionsDrained());
}

long long PvpLadderWeekEndsIn(const PvpLadder *ladder, long long now) {
    bool server_week_still_runs = ladder->weekly.known && ladder->weekly.ends_at > now;
    return server_week_still_runs ? ladder->weekly.ends_at - now : PvpLadderWeekRemaining(now);
}

int PvpLadderPaidRank(const PvpLadder *ladder) {
    return ladder->weekly.known ? ladder->weekly.rank : 0;
}

bool PvpLadderTakeWeekCheck(PvpLadder *ladder, long long now) {
    if (now < ladder->weekly.check_at) return false;
    ladder->weekly.check_at = now + PVP_LADDER_WEEK_CHECK_RETRY_SECONDS;
    return true;
}

bool PvpLadderFinishedWeekShown(const PvpLadder *ladder, long long now) {
    bool claim_window_still_runs = ladder->weekly.ends_at > now;
    return ladder->weekly.finished.gems > 0 && claim_window_still_runs;
}

bool PvpLadderRewardWaiting(const PvpLadder *ladder, long long now) {
    return PvpLadderFinishedWeekShown(ladder, now) && !ladder->weekly.finished.claimed;
}

PvpLadderWeekReward PvpLadderTakeReward(PvpLadder *ladder) {
    PvpLadderWeekReward *finished = &ladder->weekly.finished;
    if (finished->gems <= 0 || finished->claimed) return (PvpLadderWeekReward){0};
    finished->claimed = true;
    ladder->weekly.claim_sent_for_week = finished->week;
    return *finished;
}

static bool PvpEventResultListsBeforeLadderWeek(
    const PlayerPvpEventResult *result, const PvpLadderWeekReward *week, long long week_ended_at
) {
    bool result_claimable = !result->claimed, week_claimable = !week->claimed;
    if (result_claimable != week_claimable) return result_claimable;
    return PvpEventCycleStart(result->cycle + 1) > week_ended_at;
}

int PvpLadderWeekListSlot(const PvpLadder *ladder, const PlayerPvp *pvp) {
    long long week_ended_at = ladder->weekly.ends_at - PvpTableEnsure()->ladder_rewards.period_seconds;
    int slot = 0;
    while (slot < pvp->event_result_count &&
           PvpEventResultListsBeforeLadderWeek(&pvp->event_results[slot], &ladder->weekly.finished, week_ended_at))
        slot++;
    return slot;
}

void PvpEventLadderAdopt(PvpEventLadder *ladder, const cJSON *reply) {
    ladder->cycle = JsonInt(reply, "cycle");
    ladder->finished_count = 0;
    const cJSON *finished;
    cJSON_ArrayForEach(finished, cJSON_GetObjectItemCaseSensitive(reply, "results")) {
        if (ladder->finished_count == PVP_EVENT_RESULT_CAPACITY) break;
        PvpEventStanding standing = {.cycle = JsonInt(finished, "cycle"), .rank = JsonInt(finished, "rank")};
        if (standing.rank >= 1) ladder->finished[ladder->finished_count++] = standing;
    }
    PvpLadderAdoptPlayers(&ladder->rivals, reply, PVP_LADDER_BANNERS_FIELD);
}

const PvpLadderPlayer *PvpLadderPlayerAt(const PvpLadder *ladder, int rival) {
    return rival >= 0 && rival < ladder->player_count ? &ladder->players[rival] : NULL;
}

static int PvpLadderMerge(const PvpLadder *ladder, PvpRankEntry *out, int count) {
    for (int rival = 0; rival < ladder->player_count; rival++)
        out[count++] = (PvpRankEntry){.bot = PVP_RANK_RIVAL, .trophies = ladder->players[rival].score, .rival = rival};
    qsort(out, (size_t)count, sizeof(out[0]), PvpRankCompare);
    return count;
}

int PvpLadderBuild(const PvpLadder *ladder, PvpRankEntry *out, int trophies, long long day) {
    return PvpLadderMerge(ladder, out, PvpLeaderboardBuild(out, trophies, day));
}

int PvpEventLadderBuild(
    const PvpEventLadder *ladder, PvpRankEntry *out, int banners, long long cycle, long long elapsed
) {
    int count = PvpEventLeaderboardBuild(out, banners, cycle, elapsed);
    return ladder->cycle == cycle ? PvpLadderMerge(&ladder->rivals, out, count) : count;
}

int PvpEventRivalsAhead(long long cycle, int banners) {
    const PvpEventLadder *ladder = &pvp_event_ladder;
    if (ladder->cycle != cycle) return 0;
    int ahead = 0;
    for (int rival = 0; rival < ladder->rivals.player_count; rival++)
        ahead += ladder->rivals.players[rival].score > banners;
    return ahead;
}

void PvpEventLadderRankResults(const PvpEventLadder *ladder, PlayerPvp *pvp) {
    for (int i = 0; i < ladder->finished_count; i++) {
        const PvpEventStanding *standing = &ladder->finished[i];
        for (int r = 0; r < pvp->event_result_count; r++) {
            PlayerPvpEventResult *result = &pvp->event_results[r];
            bool ranked_here = result->cycle == standing->cycle && !result->claimed;
            if (ranked_here && result->rank != standing->rank) PvpEventResultRank(result, standing->rank);
        }
    }
}

NameBadges PvpLadderEntryBadges(const PvpLadder *ladder, const PvpRankEntry *entry, const Player *viewer) {
    if (entry->bot == PVP_RANK_PLAYER) return PlayerNameBadges(viewer);
    if (entry->bot == PVP_RANK_RIVAL)
        return (NameBadges){ladder->players[entry->rival].renown_rank, ladder->players[entry->rival].vault_tier};
    return (NameBadges){0};
}

const char *PvpLadderEntryName(const PvpLadder *ladder, const PvpRankEntry *entry) {
    if (entry->bot == PVP_RANK_PLAYER) return LocGet("HODA_PVP_YOU");
    if (entry->bot == PVP_RANK_RIVAL) return ladder->players[entry->rival].name;
    return PvpTableEnsure()->bots[entry->bot].name;
}
