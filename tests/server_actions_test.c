#define main hod_game_main
#include "../source/main.c"
#undef main

#include <assert.h>

#define TEST_UNREACHABLE_SERVER "http://127.0.0.1:1"
#define TEST_LOADED_REVISION 1LL
#define TEST_SQUAD_BEFORE_EDIT "before the edit"
#define TEST_SQUAD_AFTER_EDIT "after the edit"
#define TEST_PROFILE_BEFORE_EDIT "{\"squad\":\"" TEST_SQUAD_BEFORE_EDIT "\"}"
#define TEST_PROFILE_AFTER_EDIT "{\"squad\":\"" TEST_SQUAD_AFTER_EDIT "\"}"
#define TEST_REPLY_BEFORE_EDIT "{\"profile\":" TEST_PROFILE_BEFORE_EDIT "}"
#define TEST_REPLY_AFTER_EDIT "{\"profile\":" TEST_PROFILE_AFTER_EDIT "}"

static void TestStartOnlineWithoutANetworkWorker(void) {
    unsetenv("HOD_SHOT");
    unsetenv("HOD_NO_SAVE");
    assert(BackendConnect(TEST_UNREACHABLE_SERVER));
    BackendWorker *w = &backend_worker;
    free(w->upload_text);
    free(w->fetch_text);
    free(w->action_text);
    free(w->action_body);
    w->upload_text = w->fetch_text = w->action_text = w->action_body = NULL;
    w->started = true;
    w->revision = TEST_LOADED_REVISION;
    w->fetch_wanted = w->fetch_ready = w->action_wanted = false;
    w->action_state = BACKEND_ACTION_IDLE;
    ServerActionsForget();
}

static void TestSendAction(void) {
    ServerActionSubmit(ServerActionCreate("pvp_match"));
    ServerActionsPump();
    assert(backend_worker.action_wanted);
}

static void TestServerAnswersAction(const char *reply) {
    BackendWorker *w = &backend_worker;
    assert(w->action_wanted);
    w->action_wanted = false;
    free(w->action_body);
    w->action_body = NULL;
    w->action_text = BackendCopyText(reply);
    w->action_state = BACKEND_ACTION_APPLIED;
    w->revision++;
    ServerActionsPump();
}

static void TestSaveLocally(void) {
    assert(ServerActionsStoreProfile(TEST_PROFILE_AFTER_EDIT));
    assert(BackendUploadPending());
}

static void TestServerStoresUpload(void) {
    BackendWorker *w = &backend_worker;
    assert(w->upload_text);
    free(w->upload_text);
    w->upload_text = NULL;
    w->revision++;
}

static void TestServerAnswersFetch(const char *profile, long long revision) {
    BackendWorker *w = &backend_worker;
    assert(w->fetch_wanted);
    w->fetch_wanted = false;
    w->fetch_text = BackendCopyText(profile);
    w->fetch_revision = revision;
    w->fetch_result = BACKEND_PROFILE_FOUND;
    w->fetch_ready = true;
}

static void TestNothingIsAdoptedYet(void) {
    cJSON *adopted = ServerActionsTakeAdoption();
    assert(!adopted);
}

static void TestAdopts(const char *squad) {
    cJSON *adopted = ServerActionsTakeAdoption();
    assert(adopted);
    const cJSON *profile = cJSON_GetObjectItemCaseSensitive(adopted, "profile");
    assert(strcmp(JsonStr(profile, "squad"), squad) == 0);
    cJSON_Delete(adopted);
    TestNothingIsAdoptedYet();
    assert(!backend_worker.fetch_wanted);
}

static void TestFetchesAFreshProfileInstead(void) {
    TestNothingIsAdoptedYet();
    assert(backend_worker.fetch_wanted);
    long long revision = backend_worker.revision;
    TestServerAnswersFetch(TEST_PROFILE_AFTER_EDIT, revision);
    TestAdopts(TEST_SQUAD_AFTER_EDIT);
    assert(backend_worker.revision == revision);
}

static void TestAReplyIsAdoptedWhenNothingWasSavedSince(void) {
    TestStartOnlineWithoutANetworkWorker();
    TestSendAction();
    TestServerAnswersAction(TEST_REPLY_BEFORE_EDIT);
    TestAdopts(TEST_SQUAD_BEFORE_EDIT);
}

static void TestASaveMadeBeforeTheActionIsSentKeepsItsReply(void) {
    TestStartOnlineWithoutANetworkWorker();
    TestSaveLocally();
    TestSendAction();
    TestServerStoresUpload();
    TestServerAnswersAction(TEST_REPLY_AFTER_EDIT);
    TestAdopts(TEST_SQUAD_AFTER_EDIT);
}

static void TestAReplyToAnActionSentBeforeALocalSaveIsNotAdopted(void) {
    TestStartOnlineWithoutANetworkWorker();
    TestSendAction();
    TestSaveLocally();
    TestServerAnswersAction(TEST_REPLY_BEFORE_EDIT);
    TestServerStoresUpload();
    TestFetchesAFreshProfileInstead();
}

static void TestAReplyHeldBackIsDroppedByALaterLocalSave(void) {
    TestStartOnlineWithoutANetworkWorker();
    TestSendAction();
    TestServerAnswersAction(TEST_REPLY_BEFORE_EDIT);
    TestSaveLocally();
    TestServerStoresUpload();
    TestFetchesAFreshProfileInstead();
}

static void TestNothingIsAdoptedWhileTheSaveIsStillUploading(void) {
    TestStartOnlineWithoutANetworkWorker();
    TestSendAction();
    TestSaveLocally();
    TestServerAnswersAction(TEST_REPLY_BEFORE_EDIT);
    TestNothingIsAdoptedYet();
    assert(!backend_worker.fetch_wanted);
    TestServerStoresUpload();
    TestFetchesAFreshProfileInstead();
}

static void TestAFetchBegunBeforeALocalSaveIsFetchedAgain(void) {
    TestStartOnlineWithoutANetworkWorker();
    TestSendAction();
    TestServerAnswersAction(TEST_REPLY_BEFORE_EDIT);
    TestSaveLocally();
    TestServerStoresUpload();
    TestNothingIsAdoptedYet();
    assert(backend_worker.fetch_wanted);

    long long stale_revision = backend_worker.revision;
    TestSaveLocally();
    TestServerAnswersFetch(TEST_PROFILE_BEFORE_EDIT, stale_revision);
    TestServerStoresUpload();
    assert(backend_worker.revision == stale_revision + 1);
    TestNothingIsAdoptedYet();
    assert(backend_worker.revision == stale_revision + 1);
    TestFetchesAFreshProfileInstead();
}

static void TestAFetchOvertakenByANewerReplyIsDiscarded(void) {
    TestStartOnlineWithoutANetworkWorker();
    TestSendAction();
    TestServerAnswersAction(TEST_REPLY_BEFORE_EDIT);
    TestSaveLocally();
    TestServerStoresUpload();
    TestNothingIsAdoptedYet();
    assert(backend_worker.fetch_wanted);

    long long fetched_revision = backend_worker.revision;
    TestSendAction();
    TestServerAnswersFetch(TEST_PROFILE_BEFORE_EDIT, fetched_revision);
    TestServerAnswersAction(TEST_REPLY_AFTER_EDIT);
    TestNothingIsAdoptedYet();
    assert(backend_worker.revision == fetched_revision + 1);
    TestAdopts(TEST_SQUAD_AFTER_EDIT);
}

static void TestATalentBuildIsSentWholeForItsSquad(void) {
    enum { SQUAD = PLAYER_MAX_SQUADS - 1, EMPTY_SQUAD = 3 };
    assert(TalentCatalogLoad(TALENT_PATH));
    TalentBuild build = {0};
    build.ranks[TalentFromId("battle_fury")] = 3;
    build.ranks[TalentFromId("thick_plate")] = 1;
    TestStartOnlineWithoutANetworkWorker();
    ServerActionSubmit(TalentsSetAction(SQUAD, &build));
    ServerActionSubmit(TalentsSetAction(EMPTY_SQUAD, &(TalentBuild){0}));
    ServerActionsPump();
    cJSON *sent = cJSON_Parse(backend_worker.action_body);
    const cJSON *talents = cJSON_GetObjectItemCaseSensitive(sent, TALENT_BUILD_FIELD);
    assert(!strcmp(JsonStr(sent, "action"), "talents_set") && JsonInt(sent, "squad") == SQUAD);
    assert(cJSON_GetArraySize(talents) == 2 && JsonInt(talents, "battle_fury") == 3);
    cJSON_Delete(sent);

    TestServerAnswersAction(TEST_REPLY_BEFORE_EDIT);
    sent = cJSON_Parse(backend_worker.action_body);
    talents = cJSON_GetObjectItemCaseSensitive(sent, TALENT_BUILD_FIELD);
    assert(JsonInt(sent, "squad") == EMPTY_SQUAD && cJSON_IsObject(talents) && cJSON_GetArraySize(talents) == 0);
    cJSON_Delete(sent);
    TestServerAnswersAction(TEST_REPLY_AFTER_EDIT);
    TestAdopts(TEST_SQUAD_AFTER_EDIT);
}

static Player TestPlayerWithTalentPoints(int points) {
    assert(TalentCatalogLoad(TALENT_PATH));
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    player.experience = TalentPointXp(points);
    return player;
}

static TalentBuild TestPlateBuild(int ranks) {
    TalentBuild build = {0};
    build.ranks[TalentFromId("thick_plate")] = (unsigned char)ranks;
    return build;
}

static void TestEditPlate(TalentsView *v, Player *player, int ranks, double now) {
    TalentBuild build = TestPlateBuild(ranks);
    TalentsViewStore(v, player, &build);
    v->edited_at = now;
}

static int TestPlateRanks(const Player *player, int squad) {
    return TalentRank(&player->talents.squads[squad], TalentFromId("thick_plate"));
}

static bool TestOnlyPlateBuildQueued(int squad, int ranks) {
    TalentBuild build = TestPlateBuild(ranks);
    cJSON *expected = TalentsSetAction(squad, &build);
    bool same = server_actions.count == 1 && cJSON_Compare(server_actions.queue[0].fields, expected, true);
    cJSON_Delete(expected);
    return same;
}

static void TestAChangedBuildIsSentOnceThePlayerPauses(void) {
    enum { SQUAD = 1, POINTS = 5 };
    const double pause = TALENTS_VIEW_IDLE_SEND_SECONDS;
    TestStartOnlineWithoutANetworkWorker();
    static Player player;
    player = TestPlayerWithTalentPoints(POINTS);
    player.current_squad = SQUAD;
    TalentsView v = {0};
    TalentsViewOpen(&v, &player);

    TalentsViewUpdate(&v, &player, 100.0);
    assert(server_actions.count == 0);
    TestEditPlate(&v, &player, 1, 100.0);
    TestEditPlate(&v, &player, 2, 101.0);
    TalentsViewUpdate(&v, &player, 100.0 + pause);
    assert(server_actions.count == 0);
    TalentsViewUpdate(&v, &player, 101.0 + pause);
    assert(TestOnlyPlateBuildQueued(SQUAD, 2));
    TalentsViewUpdate(&v, &player, 150.0);
    assert(server_actions.count == 1 && !BackendUploadPending());
}

static void TestABuildChangedBeforeAFightIsSentAheadOfIt(void) {
    enum { SQUAD = PLAYER_MAX_SQUADS - 1 };
    TestStartOnlineWithoutANetworkWorker();
    static Game game;
    game.player = TestPlayerWithTalentPoints(1);
    game.player.current_squad = SQUAD;
    TalentsView *v = &game.renown_view.talents;
    TalentsViewOpen(v, &game.player);
    TalentBuild build = TestPlateBuild(1);
    TalentsViewStore(v, &game.player, &build);
    GameRequestBattleStart(&game);
    assert(server_actions.count == 2);
    const cJSON *first = server_actions.queue[0].fields, *second = server_actions.queue[1].fields;
    assert(!strcmp(JsonStr(first, "action"), TALENTS_ACTION_SET) && JsonInt(first, "squad") == SQUAD);
    assert(!strcmp(JsonStr(second, "action"), "battle_start") && JsonInt(second, "squad_index") == SQUAD);
    PlayerUnloadRoster(&game.player);
}

static void TestTapsMadeWhileABuildIsOnItsWayAreSentAfterIt(void) {
    enum { SQUAD = 0, POINTS = 5 };
    TestStartOnlineWithoutANetworkWorker();
    static Player player;
    player = TestPlayerWithTalentPoints(POINTS);
    TalentsView v = {0};
    TalentsViewOpen(&v, &player);
    TestEditPlate(&v, &player, 2, 100.0);
    TalentsViewSend(&v, &player);
    TestEditPlate(&v, &player, 3, 200.0);
    TalentsViewUpdate(&v, &player, 210.0);
    assert(TestOnlyPlateBuildQueued(SQUAD, 2));

    ServerActionsPop(&server_actions);
    player.talents.squads[SQUAD] = TestPlateBuild(2);
    TalentsViewUpdate(&v, &player, 200.5);
    assert(TestPlateRanks(&player, SQUAD) == 3 && server_actions.count == 0);
    TalentsViewUpdate(&v, &player, 210.0);
    assert(TestOnlyPlateBuildQueued(SQUAD, 3));

    ServerActionsPop(&server_actions);
    player.talents.squads[SQUAD] = TestPlateBuild(2);
    TalentsViewUpdate(&v, &player, 300.0);
    assert(TestPlateRanks(&player, SQUAD) == 2 && server_actions.count == 0);
}

static void TestABuildChangedBackIsNotSent(void) {
    TestStartOnlineWithoutANetworkWorker();
    static Player player;
    player = TestPlayerWithTalentPoints(1);
    TalentsView v = {0};
    TalentsViewOpen(&v, &player);
    TestEditPlate(&v, &player, 1, 100.0);
    TestEditPlate(&v, &player, 0, 101.0);
    TalentsViewUpdate(&v, &player, 200.0);
    TalentsViewSend(&v, &player);
    assert(server_actions.count == 0);
}

static void TestLeavingAnAccountForgetsItsUnsentActions(void) {
    TestStartOnlineWithoutANetworkWorker();
    TestSendAction();
    ServerActionSubmit(ServerActionCreate("pvp_match"));
    ServerActionsForget();
    assert(ServerActionsDrained() && !server_actions.adopt && !server_actions.reply);
}

static void TestEveryRequestNamesTheBuildAndPlatform(void) {
    char storage[BACKEND_HEADER_SLOTS][BACKEND_HEADER_CAP];
    const char *headers[BACKEND_HEADER_SLOTS];
    BackendState signed_in = {.session_open = true};
    int count = BackendRequestHeaders(&signed_in, TEST_LOADED_REVISION, storage, headers);
    assert(count == BACKEND_HEADER_SLOTS);
    int tagged = 0;
    for (int i = 0; i < count; i++) {
        if (strcmp(headers[i], "X-Hod-Client: HeroesOfDragonAge/" HOD_VERSION " " HOD_PLATFORM) == 0) tagged++;
    }
    assert(tagged == 1);
    assert(strstr("web macos windows linux other", HOD_PLATFORM));
}

int main(void) {
    SetTraceLogLevel(LOG_WARNING);
    TestEveryRequestNamesTheBuildAndPlatform();
    TestAReplyIsAdoptedWhenNothingWasSavedSince();
    TestASaveMadeBeforeTheActionIsSentKeepsItsReply();
    TestAReplyToAnActionSentBeforeALocalSaveIsNotAdopted();
    TestAReplyHeldBackIsDroppedByALaterLocalSave();
    TestNothingIsAdoptedWhileTheSaveIsStillUploading();
    TestAFetchBegunBeforeALocalSaveIsFetchedAgain();
    TestAFetchOvertakenByANewerReplyIsDiscarded();
    TestATalentBuildIsSentWholeForItsSquad();
    TestAChangedBuildIsSentOnceThePlayerPauses();
    TestABuildChangedBeforeAFightIsSentAheadOfIt();
    TestTapsMadeWhileABuildIsOnItsWayAreSentAfterIt();
    TestABuildChangedBackIsNotSent();
    TestLeavingAnAccountForgetsItsUnsentActions();
    backend_state.enabled = false;
    printf("server actions: ok\n");
    return 0;
}
