#define SEASONS_PATH "data/seasons.json"
#define SEASON_WINTER_KEY "winter"
#define SEASON_OVERRIDE_ENV "HOD_SEASON"
#define SEASON_MONTH_STRIDE 32
#define SEASON_FIRST_MONTH 1
#define SEASON_LAST_MONTH 12
#define SEASON_FIRST_DAY 1
#define SEASON_LAST_DAY 31

typedef struct {
    int month, day;
} SeasonDay;

typedef struct {
    SeasonDay from, until;
} SeasonWindow;

typedef struct MapSceneParticles MapSceneParticles;

MapSceneParticles *WinterSnowLoad(const char *scene_key);
void WinterSnowUpdate(MapSceneParticles *snow, float dt);
void WinterSnowDraw(const MapSceneParticles *snow, Camera3D camera);
void WinterSnowUnload(MapSceneParticles *snow);

static bool season_window_open;
static bool season_forced;
static bool season_forced_winter;

static int SeasonDayOrder(SeasonDay day) {
    return day.month * SEASON_MONTH_STRIDE + day.day;
}

static bool SeasonWindowHolds(SeasonWindow window, SeasonDay day) {
    int at = SeasonDayOrder(day), from = SeasonDayOrder(window.from), until = SeasonDayOrder(window.until);
    if (from <= until) return at >= from && at < until;
    return at >= from || at < until;
}

static bool SeasonDayParse(const char *text, SeasonDay *out) {
    if (!text || sscanf(text, "%d-%d", &out->month, &out->day) != 2) return false;
    return out->month >= SEASON_FIRST_MONTH && out->month <= SEASON_LAST_MONTH && out->day >= SEASON_FIRST_DAY &&
           out->day <= SEASON_LAST_DAY;
}

static bool SeasonWindowRead(const cJSON *json, SeasonWindow *out) {
    if (!cJSON_IsObject(json)) return false;
    return SeasonDayParse(JsonStr(json, "from"), &out->from) && SeasonDayParse(JsonStr(json, "until"), &out->until);
}

static SeasonDay SeasonDayAt(long long unix_seconds) {
    time_t moment = (time_t)unix_seconds;
    struct tm *utc = gmtime(&moment);
    if (!utc) return (SeasonDay){0};
    return (SeasonDay){utc->tm_mon + 1, utc->tm_mday};
}

static bool SeasonWinterFromJson(const cJSON *root, long long now) {
    SeasonWindow window;
    if (!SeasonWindowRead(cJSON_GetObjectItemCaseSensitive((cJSON *)root, SEASON_WINTER_KEY), &window)) return false;
    return SeasonWindowHolds(window, SeasonDayAt(now));
}

void SeasonLoad(const char *path, long long now) {
    const char *forced = getenv(SEASON_OVERRIDE_ENV);
    season_forced = forced != NULL;
    season_forced_winter = forced && strcmp(forced, SEASON_WINTER_KEY) == 0;
    season_window_open = false;
    if (season_forced || !FileExists(path)) return;
    cJSON *root = JsonLoadFile(path);
    season_window_open = SeasonWinterFromJson(root, now);
    cJSON_Delete(root);
}

bool SeasonWinterWindowOpen(void) {
    return season_window_open;
}

bool SeasonWinter(void) {
    if (season_forced) return season_forced_winter;
    return season_window_open && SettingsSwitchOn(SETTINGS_SWITCH_WINTER_SCENERY);
}
