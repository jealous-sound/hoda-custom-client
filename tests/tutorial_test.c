#define main hod_game_main
#include "../source/main.c"
#undef main

#include <assert.h>

#define TEST_FRAME_SECONDS (1.0f / 60.0f)
#define TEST_MAP_ENTER_STEP 10.0f
#define TEST_CHAMPION_PACK_STEP 44.0f
#define TEST_HEROES_STEP 47.0f
#define TEST_TRAINING_PACK_STEP 122.0f
#define TEST_AFTER_TRAINING_PACK_STEP 124.0f
#define TEST_LATER_STEP 36.75f
#define TEST_RESTORE_BEFORE_LATER_STEP 30

static Tutorial tutorial;

static TutorialFrame TestFrameOn(TutorialSignal screen) {
    return (TutorialFrame){.signal = screen};
}

static void TestStandOn(float step) {
    tutorial.request_count = 0;
    tutorial.missed_presses = 0;
    assert(TutorialJumpTo(&tutorial, step));
}

static void TestPressOn(TutorialSignal screen) {
    TutorialPress press = {.unanswered = true, .step_index = tutorial.index, .screen = screen};
    TutorialAdvance(&tutorial, &(Player){0});
    tutorial.press = press;
    tutorial.request_count = 0;
}

static void TestWait(Player *player, TutorialFrame frame, float seconds) {
    for (float passed = 0.0f; passed < seconds; passed += TEST_FRAME_SECONDS)
        TutorialFollowPress(&tutorial, player, &frame, TEST_FRAME_SECONDS);
}

static bool TestAsksFor(TutorialSignal screen) {
    TutorialRequest request;
    while (TutorialTakeRequest(&tutorial, &request))
        if (request.kind == TUTORIAL_REQUEST_OPEN_SCREEN && request.screen == screen) return true;
    return false;
}

static bool TestLeads(TutorialFrame frame, TutorialSignal wanted) {
    tutorial.request_count = 0;
    TutorialLeadToStepScreen(&tutorial, TutorialCurrent(&tutorial), &frame);
    return TestAsksFor(wanted);
}

static void TestAPressThatDidNothingBringsItsStepBack(void) {
    Player player = {0};
    TestStandOn(TEST_MAP_ENTER_STEP);
    TestPressOn(TUTORIAL_SIGNAL_BATTLE_MAP);
    assert(TutorialCurrent(&tutorial)->step > TEST_MAP_ENTER_STEP);
    TestWait(&player, TestFrameOn(TUTORIAL_SIGNAL_BATTLE_MAP), TUTORIAL_PRESS_ANSWER_TIME * 2.0f);
    assert(TutorialCurrent(&tutorial)->step == TEST_MAP_ENTER_STEP);
    assert(player.tutorial.restore_step == (int)TEST_MAP_ENTER_STEP);
}

static void TestAPressThatWorkedKeepsTheNextStep(void) {
    Player player = {0};
    TestStandOn(TEST_MAP_ENTER_STEP);
    TestPressOn(TUTORIAL_SIGNAL_BATTLE_MAP);
    float next = TutorialCurrent(&tutorial)->step;
    TestWait(&player, TestFrameOn(TUTORIAL_SIGNAL_BATTLE_MATCHMAKING), TUTORIAL_PRESS_ANSWER_TIME * 2.0f);
    assert(TutorialCurrent(&tutorial)->step == next);
    assert(!tutorial.press.unanswered);
}

static void TestAPressWaitsForTheServerBeforeItCountsAsMissed(void) {
    Player player = {0};
    TestStandOn(TEST_CHAMPION_PACK_STEP);
    TestPressOn(TUTORIAL_SIGNAL_STORE);
    TutorialFrame buying = {.signal = TUTORIAL_SIGNAL_STORE, .waiting_for_server = true};
    TestWait(&player, buying, TUTORIAL_PRESS_ANSWER_TIME * 4.0f);
    assert(TutorialCurrent(&tutorial)->step > TEST_CHAMPION_PACK_STEP);
    TestWait(&player, TestFrameOn(TUTORIAL_SIGNAL_STORE), TUTORIAL_PRESS_ANSWER_TIME * 2.0f);
    assert(TutorialCurrent(&tutorial)->step == TEST_CHAMPION_PACK_STEP);
}

static void TestAPlayerWhoComesBackIsLedToTheStepsScreen(void) {
    TestStandOn(TEST_MAP_ENTER_STEP);
    assert(TestLeads(TestFrameOn(TUTORIAL_SIGNAL_MAIN_SCREEN), TUTORIAL_SIGNAL_BATTLE_MAP));
    assert(TestLeads(TestFrameOn(TUTORIAL_SIGNAL_BATTLE_MATCHMAKING), TUTORIAL_SIGNAL_BATTLE_MAP));
    assert(!TestLeads(TestFrameOn(TUTORIAL_SIGNAL_BATTLE_MAP), TUTORIAL_SIGNAL_BATTLE_MAP));
    assert(!TestLeads(TestFrameOn(TUTORIAL_SIGNAL_BATTLE), TUTORIAL_SIGNAL_BATTLE_MAP));
    TestStandOn(TEST_CHAMPION_PACK_STEP);
    assert(TestLeads(TestFrameOn(TUTORIAL_SIGNAL_MAIN_SCREEN), TUTORIAL_SIGNAL_STORE));
    TestStandOn(TEST_HEROES_STEP);
    assert(TestLeads(TestFrameOn(TUTORIAL_SIGNAL_MAIN_SCREEN), TUTORIAL_SIGNAL_EDIT_FORMATION));
}

static void TestNobodyIsLedAwayFromAQuestionOrAPackTheyCannotPay(void) {
    TestStandOn(TEST_CHAMPION_PACK_STEP);
    TutorialFrame asking = {.signal = TUTORIAL_SIGNAL_MAIN_SCREEN, .dialog_open = true};
    TutorialFrame poor = {.signal = TUTORIAL_SIGNAL_MAIN_SCREEN, .pack_too_expensive = true};
    assert(!TestLeads(asking, TUTORIAL_SIGNAL_STORE));
    assert(!TestLeads(poor, TUTORIAL_SIGNAL_STORE));
}

static void TestOnlyBattlesAndRewardsLeaveTheScreenToThePlayer(void) {
    TestStandOn(TEST_MAP_ENTER_STEP);
    const TutorialStep *step = TutorialCurrent(&tutorial);
    assert(!TutorialPlayerActsWhileWaiting(step, TUTORIAL_SIGNAL_MAIN_SCREEN));
    assert(!TutorialPlayerActsWhileWaiting(step, TUTORIAL_SIGNAL_STORE));
    assert(!TutorialPlayerActsWhileWaiting(step, TUTORIAL_SIGNAL_EDIT_FORMATION));
    assert(TutorialPlayerActsWhileWaiting(step, TUTORIAL_SIGNAL_BATTLE));
    assert(TutorialPlayerActsWhileWaiting(step, TUTORIAL_SIGNAL_PACK_OPENING));
}

static void TestTheTutorialPacksAreTheOnesTheStepsBuy(void) {
    TestStandOn(TEST_CHAMPION_PACK_STEP);
    assert(!strcmp(TutorialWantedPackId(&tutorial), TUTORIAL_CHAMPION_PACK_ID));
    TestStandOn(TEST_MAP_ENTER_STEP);
    assert(!TutorialWantedPackId(&tutorial));
}

static void TestAPackGivenBeforeTheRestartIsPassed(void) {
    Player player = {0};
    TestStandOn(TEST_TRAINING_PACK_STEP);
    TestPressOn(TUTORIAL_SIGNAL_STORE);
    tutorial.pack_already_given = true;
    TutorialPassGivenPack(&tutorial, &player);
    assert(TutorialCurrent(&tutorial)->step == TEST_AFTER_TRAINING_PACK_STEP);
    assert(TestLeads(TestFrameOn(TUTORIAL_SIGNAL_STORE), TUTORIAL_SIGNAL_CONSUME));
}

static void TestAButtonThatNeverAnswersStopsHoldingThePlayer(void) {
    Player player = {0};
    TutorialFrame map = TestFrameOn(TUTORIAL_SIGNAL_BATTLE_MAP);
    TestStandOn(TEST_MAP_ENTER_STEP);
    for (int miss = 0; miss < TUTORIAL_MISSED_PRESS_LIMIT; miss++) {
        assert(!TutorialPaused(&tutorial, &map));
        TestPressOn(TUTORIAL_SIGNAL_BATTLE_MAP);
        TestWait(&player, map, TUTORIAL_PRESS_ANSWER_TIME * 2.0f);
    }
    assert(TutorialPaused(&tutorial, &map));
    assert(!TestLeads(TestFrameOn(TUTORIAL_SIGNAL_MAIN_SCREEN), TUTORIAL_SIGNAL_BATTLE_MAP));
}

static void TestALockedButtonIsKnownUntilItOpens(void) {
    TutorialHooksBeginFrame();
    TutorialAnchorSetLockable(TUTORIAL_ANCHOR_MAP_ENTER, (Rectangle){0}, true);
    assert(TutorialAnchorLocked(TUTORIAL_ANCHOR_MAP_ENTER));
    TutorialAnchorSetLockable(TUTORIAL_ANCHOR_MAP_ENTER, (Rectangle){0}, false);
    assert(!TutorialAnchorLocked(TUTORIAL_ANCHOR_MAP_ENTER));
}

static void TestTheRestorePointIsTheLastOneReached(void) {
    TestStandOn(TEST_LATER_STEP);
    assert(TutorialLastRestorePoint(&tutorial) == TEST_RESTORE_BEFORE_LATER_STEP);
}

int main(void) {
    SetTraceLogLevel(LOG_WARNING);
    TutorialLoad(&tutorial);
    TestAPressThatDidNothingBringsItsStepBack();
    TestAPressThatWorkedKeepsTheNextStep();
    TestAPressWaitsForTheServerBeforeItCountsAsMissed();
    TestAPlayerWhoComesBackIsLedToTheStepsScreen();
    TestNobodyIsLedAwayFromAQuestionOrAPackTheyCannotPay();
    TestOnlyBattlesAndRewardsLeaveTheScreenToThePlayer();
    TestTheTutorialPacksAreTheOnesTheStepsBuy();
    TestAPackGivenBeforeTheRestartIsPassed();
    TestAButtonThatNeverAnswersStopsHoldingThePlayer();
    TestALockedButtonIsKnownUntilItOpens();
    TestTheRestorePointIsTheLastOneReached();
    printf("tutorial tests passed\n");
    return 0;
}
