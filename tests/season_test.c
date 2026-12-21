#define main hod_game_main
#include "../source/main.c"
#undef main

#include <assert.h>
#include <unistd.h>

#define TEST_SEASONS_PATH "/tmp/hoda-season-test.json"
#define TEST_TEMPORARY_TEMPLATE "/tmp/hoda-season-test-XXXXXX"
#define TEST_PATH_CAP 1024
#define TEST_YEAR 2026
#define TEST_WINTER_JSON "{\"winter\":{\"from\":\"12-01\",\"until\":\"03-01\"}}"

static char shipped_seasons_path[TEST_PATH_CAP];

static const SeasonWindow TEST_WINTER = {{12, 1}, {3, 1}};
static const SeasonWindow TEST_SUMMER = {{6, 1}, {9, 1}};

static long long TestUtcNoon(int year, int month, int day) {
    struct tm utc = {.tm_year = year - 1900, .tm_mon = month - 1, .tm_mday = day, .tm_hour = 12};
    return (long long)PlatformTimeFromUtc(&utc);
}

static bool TestWinterOn(const char *json, int month, int day) {
    if (json)
        assert(SaveFileText(TEST_SEASONS_PATH, (char *)json));
    else
        unlink(TEST_SEASONS_PATH);
    SeasonLoad(TEST_SEASONS_PATH, TestUtcNoon(TEST_YEAR, month, day));
    return SeasonWinter();
}

static void TestAWindowThatWrapsTheNewYearHoldsOnBothSides(void) {
    assert(SeasonWindowHolds(TEST_WINTER, (SeasonDay){12, 1}));
    assert(SeasonWindowHolds(TEST_WINTER, (SeasonDay){12, 31}));
    assert(SeasonWindowHolds(TEST_WINTER, (SeasonDay){1, 15}));
    assert(SeasonWindowHolds(TEST_WINTER, (SeasonDay){2, 29}));
    assert(!SeasonWindowHolds(TEST_WINTER, (SeasonDay){3, 1}));
    assert(!SeasonWindowHolds(TEST_WINTER, (SeasonDay){11, 30}));
    assert(!SeasonWindowHolds(TEST_WINTER, (SeasonDay){7, 4}));
}

static void TestAWindowInsideOneYearEndsBeforeItsUntilDay(void) {
    assert(SeasonWindowHolds(TEST_SUMMER, (SeasonDay){6, 1}));
    assert(SeasonWindowHolds(TEST_SUMMER, (SeasonDay){8, 31}));
    assert(!SeasonWindowHolds(TEST_SUMMER, (SeasonDay){9, 1}));
    assert(!SeasonWindowHolds(TEST_SUMMER, (SeasonDay){5, 31}));
    assert(!SeasonWindowHolds(TEST_SUMMER, (SeasonDay){12, 25}));
}

static void TestTheSeasonsFileTurnsWinterOnByServerDate(void) {
    const char *json = TEST_WINTER_JSON;
    assert(TestWinterOn(json, 12, 11));
    assert(TestWinterOn(json, 2, 28));
    assert(!TestWinterOn(json, 3, 1));
    assert(!TestWinterOn(json, 7, 1));
}

static void TestNoUsableWindowMeansNoWinter(void) {
    assert(!TestWinterOn(NULL, 12, 25));
    assert(!TestWinterOn("{}", 12, 25));
    assert(!TestWinterOn("{\"winter\":{\"from\":\"13-01\",\"until\":\"03-01\"}}", 12, 25));
    assert(!TestWinterOn("{\"winter\":{\"from\":\"12-01\"}}", 12, 25));
    assert(!TestWinterOn("{\"winter\":\"12-01\"}", 12, 25));
}

static void TestThePlayerCanTurnWinterOffInsideTheWindow(void) {
    SettingsSetSwitch(SETTINGS_SWITCH_WINTER_SCENERY, false);
    assert(!TestWinterOn(TEST_WINTER_JSON, 12, 25));
    assert(SeasonWinterWindowOpen());
    SettingsSetSwitch(SETTINGS_SWITCH_WINTER_SCENERY, true);
    assert(SeasonWinter());
}

static void TestTheOverrideBeatsTheCalendar(void) {
    const char *json = TEST_WINTER_JSON;
    setenv(SEASON_OVERRIDE_ENV, SEASON_WINTER_KEY, 1);
    assert(TestWinterOn(json, 7, 1));
    assert(TestWinterOn(NULL, 7, 1));
    setenv(SEASON_OVERRIDE_ENV, "summer", 1);
    assert(!TestWinterOn(json, 12, 25));
    unsetenv(SEASON_OVERRIDE_ENV);
}

static void TestTheShippedSeasonsCoverTheHolidays(void) {
    SeasonLoad(shipped_seasons_path, TestUtcNoon(TEST_YEAR, 12, 25));
    assert(SeasonWinter());
    SeasonLoad(shipped_seasons_path, TestUtcNoon(TEST_YEAR, 7, 1));
    assert(!SeasonWinter());
}

int main(void) {
    char previous[TEST_PATH_CAP];
    assert(getcwd(previous, sizeof(previous)));
    snprintf(shipped_seasons_path, sizeof(shipped_seasons_path), "%s/%s", previous, SEASONS_PATH);
    char directory[] = TEST_TEMPORARY_TEMPLATE;
    assert(mkdtemp(directory));
    assert(chdir(directory) == 0);
    SetTraceLogLevel(LOG_WARNING);
    unsetenv(SEASON_OVERRIDE_ENV);
    TestAWindowThatWrapsTheNewYearHoldsOnBothSides();
    TestAWindowInsideOneYearEndsBeforeItsUntilDay();
    TestTheSeasonsFileTurnsWinterOnByServerDate();
    TestNoUsableWindowMeansNoWinter();
    TestThePlayerCanTurnWinterOffInsideTheWindow();
    TestTheOverrideBeatsTheCalendar();
    TestTheShippedSeasonsCoverTheHolidays();
    unlink(TEST_SEASONS_PATH);
    unlink(SETTINGS_PATH);
    assert(chdir(previous) == 0);
    rmdir(directory);
    printf("season_test: all passed\n");
    return 0;
}
