#define main hod_game_main
#include "../source/main.c"
#undef main

#include <limits.h>
#include <unistd.h>

#include "zip_fixture.h"

#define TEST_TEMPORARY_TEMPLATE "hod-content-XXXXXX"
#define TEST_EMPTY_SHA256 "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
#define TEST_ABC_SHA256 "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
#define TEST_TWO_BLOCK_MESSAGE "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"
#define TEST_TWO_BLOCK_SHA256 "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"
#define TEST_MILLION_A_BYTES 1000000
#define TEST_MILLION_A_SHA256 "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"
#define TEST_ODD_CHUNK_BYTES 7
#define TEST_WRONG_SHA256 "0000000000000000000000000000000000000000000000000000000000000000"

typedef struct {
    char root[TEST_PATH_CAP];
    char server[TEST_PATH_CAP];
    char install[TEST_PATH_CAP];
    char url[TEST_PATH_CAP];
} TestSite;

static char test_base[TEST_PATH_CAP];
static int test_site_count;

static TestSite TestSiteCreate(void) {
    TestSite site;
    TestFormat(site.root, sizeof(site.root), "%s/site%d", test_base, test_site_count++);
    TestFormat(site.server, sizeof(site.server), "%s/server", site.root);
    TestFormat(site.install, sizeof(site.install), "%s/install", site.root);
    TestFormat(site.url, sizeof(site.url), "file://%s", site.server);
    char packs[TEST_PATH_CAP];
    TestFormat(packs, sizeof(packs), "%s/packs", site.server);
    assert(ContentMakeDirectories(packs));
    assert(ContentMakeDirectories(site.install));
    assert(ChangeDirectory(site.install));
    return site;
}

static ContentPack TestPublishPack(const TestSite *site, const char *name, const TestEntry *entries, int count) {
    ContentPack pack = {0};
    StrCopy(pack.name, sizeof(pack.name), name);
    TestFormat(pack.file, sizeof(pack.file), "packs/%s.zip", name);
    char path[TEST_PATH_CAP];
    TestFormat(path, sizeof(path), "%s/%s", site->server, pack.file);
    TestWriteZip(path, entries, count);
    assert(ContentFileDigest(path, &pack.size, pack.sha256));
    return pack;
}

static void
TestPublishManifest(const TestSite *site, int format, const char *version, const ContentPack *packs, int count) {
    cJSON *root = cJSON_CreateObject();
    cJSON_AddNumberToObject(root, "format", format);
    cJSON_AddStringToObject(root, "version", version);
    cJSON *list = cJSON_AddArrayToObject(root, "packs");
    for (int i = 0; i < count; i++) {
        cJSON *pack = cJSON_CreateObject();
        cJSON_AddStringToObject(pack, "name", packs[i].name);
        cJSON_AddStringToObject(pack, "file", packs[i].file);
        cJSON_AddStringToObject(pack, "sha256", packs[i].sha256);
        cJSON_AddNumberToObject(pack, "size", (double)packs[i].size);
        cJSON_AddItemToArray(list, pack);
    }
    char *text = cJSON_Print(root);
    char path[TEST_PATH_CAP];
    TestFormat(path, sizeof(path), "%s/%s", site->server, CONTENT_MANIFEST_FILE);
    assert(SaveFileText(path, text));
    cJSON_free(text);
    cJSON_Delete(root);
}

static void TestRemoveServerPacks(const TestSite *site, const ContentPack *packs, int count) {
    for (int i = 0; i < count; i++) {
        char path[TEST_PATH_CAP];
        TestFormat(path, sizeof(path), "%s/%s", site->server, packs[i].file);
        assert(remove(path) == 0);
    }
}

static ContentProgress TestRunUpdate(const char *url) {
    ContentUpdate update;
    ContentUpdateBegin(&update, url);
    ContentUpdateExecute(&update);
    ContentProgress progress = ContentUpdatePoll(&update);
    ContentUpdateEnd(&update);
    return progress;
}

static bool TestFileHolds(const char *path, const char *text) {
    if (!FileExists(path)) return false;
    char *loaded = LoadFileText(path);
    bool same = loaded && strcmp(loaded, text) == 0;
    UnloadFileText(loaded);
    return same;
}

static int TestInstalledPackCount(void) {
    cJSON *state = ContentStateLoad();
    int count = cJSON_GetArraySize(ContentStatePacks(state));
    cJSON_Delete(state);
    return count;
}

static const TestEntry rules_v1[] = {
    {"data/a.json", "{\"version\": 1, \"padding\": \"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\"}", true},
    {"data/b.json", "{\"b\": true}", false},
};
static const TestEntry rules_v2[] = {
    {"data/a.json", "{\"version\": 2}", true},
    {"data/c.json", "{\"c\": true}", true},
};
static const TestEntry core_entries[] = {
    {HOD_CACHE "characters.json", "[]", false},
    {HOD_CACHE "extra/gui/button.txt", "button", true},
};
static const TestEntry apk_entries[] = {
    {HOD_CACHE "original.apk", "apk", false},
};

static void TestHashText(const char *text, char *hex) {
    Sha256 hash;
    Sha256Begin(&hash);
    Sha256Update(&hash, text, strlen(text));
    Sha256FinishHex(&hash, hex);
}

static void TestSha256MatchesTheStandardVectors(void) {
    char hex[SHA256_HEX_CAP];
    TestHashText("", hex);
    assert(strcmp(hex, TEST_EMPTY_SHA256) == 0);
    TestHashText("abc", hex);
    assert(strcmp(hex, TEST_ABC_SHA256) == 0);
    TestHashText(TEST_TWO_BLOCK_MESSAGE, hex);
    assert(strcmp(hex, TEST_TWO_BLOCK_SHA256) == 0);

    Sha256 hash;
    Sha256Begin(&hash);
    char chunk[TEST_ODD_CHUNK_BYTES];
    memset(chunk, 'a', sizeof(chunk));
    for (int fed = 0; fed < TEST_MILLION_A_BYTES; fed += TEST_ODD_CHUNK_BYTES) {
        int left = TEST_MILLION_A_BYTES - fed;
        Sha256Update(&hash, chunk, left < TEST_ODD_CHUNK_BYTES ? (size_t)left : sizeof(chunk));
    }
    Sha256FinishHex(&hash, hex);
    assert(strcmp(hex, TEST_MILLION_A_SHA256) == 0);
}

static void TestFileDigestReadsLargeFilesInChunks(void) {
    TestSiteCreate();
    FILE *file = fopen("million.bin", "wb");
    assert(file);
    for (int i = 0; i < TEST_MILLION_A_BYTES; i++) fputc('a', file);
    fclose(file);
    long long size = 0;
    char hex[SHA256_HEX_CAP];
    assert(ContentFileDigest("million.bin", &size, hex));
    assert(size == TEST_MILLION_A_BYTES && strcmp(hex, TEST_MILLION_A_SHA256) == 0);
}

static void TestEntryPathsStayInsideTheGameData(void) {
    assert(ContentEntryPathSafe("data/gear.json"));
    assert(ContentEntryPathSafe(HOD_CACHE "char_pack/Hero/skin.png"));
    assert(!ContentEntryPathSafe("account.dat"));
    assert(!ContentEntryPathSafe("data/../account.dat"));
    assert(!ContentEntryPathSafe("data/./gear.json"));
    assert(!ContentEntryPathSafe("data//gear.json"));
    assert(!ContentEntryPathSafe("data/"));
    assert(!ContentEntryPathSafe("data\\gear.json"));
    assert(!ContentEntryPathSafe("/data/gear.json"));
    assert(!ContentEntryPathSafe("C:data/gear.json"));
}

static void TestManifestRejectsUnsafePackFields(void) {
    char text[TEST_PATH_CAP];
    TestFormat(
        text,
        sizeof(text),
        "{\"format\":%d,\"version\":\"v\",\"packs\":[{\"name\":\"../x\",\"file\":\"packs/x.zip\","
        "\"sha256\":\"" TEST_ABC_SHA256 "\",\"size\":3}]}",
        CONTENT_MANIFEST_FORMAT
    );
    cJSON *root = cJSON_Parse(text);
    ContentManifest manifest;
    assert(!ContentManifestParse(root, &manifest));
    cJSON_Delete(root);
}

static void TestFreshInstallUnpacksEveryPack(void) {
    TestSite site = TestSiteCreate();
    ContentPack packs[] = {
        TestPublishPack(&site, "rules", rules_v1, 2), TestPublishPack(&site, "core", core_entries, 2)
    };
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 2);
    ContentProgress progress = TestRunUpdate(site.url);
    assert(progress.phase == CONTENT_PHASE_READY);
    assert(progress.packs_total == 2 && progress.packs_done == 2);
    assert(progress.received_bytes == packs[0].size + packs[1].size);
    for (int i = 0; i < 2; i++) {
        assert(TestFileHolds(rules_v1[i].name, rules_v1[i].text));
        assert(TestFileHolds(core_entries[i].name, core_entries[i].text));
    }
    assert(TestInstalledPackCount() == 2);
    char download[TEST_PATH_CAP];
    ContentPackDownloadPath(&packs[0], download, sizeof(download));
    assert(!FileExists(download));
    assert(!FileExists(CONTENT_MANIFEST_DOWNLOAD));
}

static void TestCurrentInstallDownloadsNothing(void) {
    TestSite site = TestSiteCreate();
    ContentPack packs[] = {TestPublishPack(&site, "rules", rules_v1, 2)};
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 1);
    assert(TestRunUpdate(site.url).phase == CONTENT_PHASE_READY);
    TestRemoveServerPacks(&site, packs, 1);
    ContentProgress progress = TestRunUpdate(site.url);
    assert(progress.phase == CONTENT_PHASE_READY);
    assert(progress.packs_total == 0);
}

static void TestUpdateReplacesChangedPacksAndRetiresOldFiles(void) {
    TestSite site = TestSiteCreate();
    ContentPack first[] = {
        TestPublishPack(&site, "rules", rules_v1, 2), TestPublishPack(&site, "core", core_entries, 2)
    };
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", first, 2);
    assert(TestRunUpdate(site.url).phase == CONTENT_PHASE_READY);

    ContentPack second[] = {TestPublishPack(&site, "rules", rules_v2, 2)};
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v2", second, 1);
    ContentProgress progress = TestRunUpdate(site.url);
    assert(progress.phase == CONTENT_PHASE_READY);
    assert(progress.packs_total == 1);
    assert(TestFileHolds("data/a.json", rules_v2[0].text));
    assert(TestFileHolds("data/c.json", rules_v2[1].text));
    assert(!FileExists("data/b.json"));
    assert(!FileExists(core_entries[0].name));
    assert(!FileExists(core_entries[1].name));
    assert(TestInstalledPackCount() == 1);
}

static void TestMissingFileIsDownloadedAgain(void) {
    TestSite site = TestSiteCreate();
    ContentPack packs[] = {TestPublishPack(&site, "rules", rules_v1, 2)};
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 1);
    assert(TestRunUpdate(site.url).phase == CONTENT_PHASE_READY);
    assert(remove("data/b.json") == 0);
    ContentProgress progress = TestRunUpdate(site.url);
    assert(progress.phase == CONTENT_PHASE_READY && progress.packs_total == 1);
    assert(TestFileHolds("data/b.json", rules_v1[1].text));
}

static void TestUnreachableServerFallsBackToInstalledData(void) {
    TestSite site = TestSiteCreate();
    char missing[TEST_PATH_CAP];
    TestFormat(missing, sizeof(missing), "%s/nowhere", site.url);
    ContentProgress offline = TestRunUpdate(missing);
    assert(offline.phase == CONTENT_PHASE_FAILED && offline.error == CONTENT_ERROR_OFFLINE);

    ContentPack packs[] = {TestPublishPack(&site, "rules", rules_v1, 2)};
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 1);
    assert(TestRunUpdate(site.url).phase == CONTENT_PHASE_READY);
    assert(TestRunUpdate(missing).phase == CONTENT_PHASE_READY);
}

static void TestDamagedPackIsDiscarded(void) {
    TestSite site = TestSiteCreate();
    ContentPack packs[] = {TestPublishPack(&site, "rules", rules_v1, 2)};
    StrCopy(packs[0].sha256, sizeof(packs[0].sha256), TEST_WRONG_SHA256);
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 1);
    ContentProgress progress = TestRunUpdate(site.url);
    assert(progress.phase == CONTENT_PHASE_FAILED && progress.error == CONTENT_ERROR_CORRUPT);
    assert(!FileExists("data/a.json"));
    char download[TEST_PATH_CAP];
    ContentPackDownloadPath(&packs[0], download, sizeof(download));
    assert(!FileExists(download));
    assert(TestInstalledPackCount() == 0);
}

static void TestPackWritingOutsideTheGameDataIsRejected(void) {
    TestSite site = TestSiteCreate();
    const TestEntry hostile[] = {{"data/a.json", "{}", false}, {BACKEND_DEFAULT_ACCOUNT_PATH, "stolen", false}};
    ContentPack packs[] = {TestPublishPack(&site, "rules", hostile, 2)};
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 1);
    ContentProgress progress = TestRunUpdate(site.url);
    assert(progress.phase == CONTENT_PHASE_FAILED && progress.error == CONTENT_ERROR_CORRUPT);
    assert(!FileExists(BACKEND_DEFAULT_ACCOUNT_PATH));
    assert(!FileExists("data/a.json"));
}

static void TestNewerManifestFormatAsksForANewClient(void) {
    TestSite site = TestSiteCreate();
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT + 1, "v9", NULL, 0);
    ContentProgress progress = TestRunUpdate(site.url);
    assert(progress.phase == CONTENT_PHASE_FAILED && progress.error == CONTENT_ERROR_CLIENT_TOO_OLD);
    ContentAlert alert = ContentAlertFor(CONTENT_ERROR_CLIENT_TOO_OLD);
    assert(alert.quits && strcmp(alert.title_key, "HODA_CONTENT_CLIENT_TOO_OLD_TITLE") == 0);
}

static void TestOlderManifestFormatIsTheServersFault(void) {
    TestSite site = TestSiteCreate();
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT - 1, "v0", NULL, 0);
    ContentProgress progress = TestRunUpdate(site.url);
    assert(progress.phase == CONTENT_PHASE_FAILED && progress.error == CONTENT_ERROR_SERVER);
    assert(!ContentAlertFor(CONTENT_ERROR_SERVER).quits);
}

static void TestInstalledDataOfAnotherFormatIsNotPlayedOffline(void) {
    TestSite site = TestSiteCreate();
    ContentPack packs[] = {TestPublishPack(&site, "rules", rules_v1, 2)};
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 1);
    assert(TestRunUpdate(site.url).phase == CONTENT_PHASE_READY);
    cJSON *state = ContentStateLoad();
    cJSON_ReplaceItemInObjectCaseSensitive(state, "format", cJSON_CreateNumber(CONTENT_MANIFEST_FORMAT - 1));
    assert(ContentStateSave(state) == CONTENT_ERROR_NONE);
    cJSON_Delete(state);
    char missing[TEST_PATH_CAP];
    TestFormat(missing, sizeof(missing), "%s/nowhere", site.url);
    ContentProgress offline = TestRunUpdate(missing);
    assert(offline.phase == CONTENT_PHASE_FAILED && offline.error == CONTENT_ERROR_OFFLINE);
    assert(TestRunUpdate(site.url).phase == CONTENT_PHASE_READY);
    assert(TestRunUpdate(missing).phase == CONTENT_PHASE_READY);
}

static void TestBuildWithoutContentUrlReportsIt(void) {
    TestSiteCreate();
    ContentProgress progress = TestRunUpdate("");
    assert(progress.phase == CONTENT_PHASE_FAILED && progress.error == CONTENT_ERROR_NOT_CONFIGURED);
}

static void TestWritePartialDownload(const TestSite *site, const ContentPack *pack, long long bytes, bool garbage) {
    char source[TEST_PATH_CAP], target[TEST_PATH_CAP];
    TestFormat(source, sizeof(source), "%s/%s", site->server, pack->file);
    ContentPackDownloadPath(pack, target, sizeof(target));
    assert(ContentMakeDirectories(CONTENT_DOWNLOAD_DIR));
    int size = 0;
    unsigned char *data = LoadFileData(source, &size);
    assert(data && bytes <= size * 2);
    FILE *file = fopen(target, "wb");
    assert(file);
    for (long long i = 0; i < bytes; i++) fputc(garbage ? 'x' : data[i % size], file);
    fclose(file);
    UnloadFileData(data);
}

static void TestInterruptedDownloadResumes(void) {
    TestSite site = TestSiteCreate();
    ContentPack packs[] = {TestPublishPack(&site, "rules", rules_v1, 2)};
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 1);
    TestWritePartialDownload(&site, &packs[0], packs[0].size / 2, false);
    assert(TestRunUpdate(site.url).phase == CONTENT_PHASE_READY);
    assert(TestFileHolds("data/a.json", rules_v1[0].text));
}

static void TestOversizedPartialDownloadStartsOver(void) {
    TestSite site = TestSiteCreate();
    ContentPack packs[] = {TestPublishPack(&site, "rules", rules_v1, 2)};
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 1);
    TestWritePartialDownload(&site, &packs[0], packs[0].size + packs[0].size / 2, true);
    assert(TestRunUpdate(site.url).phase == CONTENT_PHASE_READY);
    assert(TestFileHolds("data/b.json", rules_v1[1].text));
}

static void TestBackgroundUpdateFinishes(void) {
    TestSite site = TestSiteCreate();
    ContentPack packs[] = {TestPublishPack(&site, "rules", rules_v1, 2)};
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 1);
    ContentUpdate update;
    ContentUpdateStart(&update, site.url);
    ContentProgress progress;
    do {
        progress = ContentUpdatePoll(&update);
    } while (progress.phase != CONTENT_PHASE_READY && progress.phase != CONTENT_PHASE_FAILED);
    ContentUpdateStop(&update, false);
    assert(progress.phase == CONTENT_PHASE_READY);
}

static void TestLoaderShowsFlooredPercentAndTheBarTrackFromZero(void) {
    ContentProgress progress = {.total_bytes = 1000, .received_bytes = 999};
    assert(ContentPercent(&progress) == 99);
    progress.received_bytes = 5;
    assert(ContentPercent(&progress) == 0);
    assert(ContentBarVisible(0) && ContentBarVisible(1) && ContentBarVisible(99) && !ContentBarVisible(100));
    assert(!LoadingFillVisible(0) && LoadingFillVisible(1) && LoadingFillVisible(99));
    progress.total_bytes = 0;
    assert(ContentPercent(&progress) == 0);
}

static void TestStartupBarHidesWhenEmptyAndFullLikeTheOriginal(void) {
    assert(!LoadingBarVisible(0) && LoadingBarVisible(1) && LoadingBarVisible(99) && !LoadingBarVisible(100));
}

static void TestStartupBarFollowsTheHeroPortraits(void) {
    assert(LoadingPercentBetween(STARTUP_BATTLE, STARTUP_HERO_PORTRAITS, 0, 4) == STARTUP_BATTLE);
    assert(LoadingPercentBetween(STARTUP_BATTLE, STARTUP_HERO_PORTRAITS, 2, 4) == 55);
    assert(LoadingPercentBetween(STARTUP_BATTLE, STARTUP_HERO_PORTRAITS, 4, 4) == STARTUP_HERO_PORTRAITS);
    assert(LoadingPercentBetween(STARTUP_BATTLE, STARTUP_HERO_PORTRAITS, 0, 0) == STARTUP_HERO_PORTRAITS);
}

static void TestSplashKeepsItsShapeInAnyWindow(void) {
    Texture2D splash = {.width = 1024, .height = 576};
    Rectangle same = UiCoverSource(splash, (Rectangle){0, 0, 1280, 720});
    assert(same.x == 0.0f && same.y == 0.0f && same.width == 1024.0f && same.height == 576.0f);
    Rectangle narrow = UiCoverSource(splash, (Rectangle){0, 0, 720, 720});
    assert(narrow.width == 576.0f && narrow.height == 576.0f && narrow.x == 224.0f && narrow.y == 0.0f);
    Rectangle wide = UiCoverSource(splash, (Rectangle){0, 0, 2048, 576});
    assert(wide.width == 1024.0f && wide.height == 288.0f && wide.x == 0.0f && wide.y == 144.0f);
}

static void TestFreshInstallMeasuresTheBootPacksApart(void) {
    TestSite site = TestSiteCreate();
    ContentPack packs[] = {
        TestPublishPack(&site, "apk", apk_entries, 1),
        TestPublishPack(&site, "core", core_entries, 2),
        TestPublishPack(&site, "rules", rules_v1, 2),
    };
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 3);
    ContentProgress progress = TestRunUpdate(site.url);
    assert(progress.phase == CONTENT_PHASE_READY);
    assert(progress.boot_bytes == packs[0].size + packs[1].size);
    assert(progress.total_bytes == progress.boot_bytes + packs[2].size);

    ContentPack changed[] = {packs[0], packs[1], TestPublishPack(&site, "rules", rules_v2, 2)};
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v2", changed, 3);
    ContentProgress update = TestRunUpdate(site.url);
    assert(update.phase == CONTENT_PHASE_READY && update.packs_total == 1 && update.boot_bytes == 0);
}

static void TestBlankScreenFillsOverTheBootPacksAndStaysFullAfterThem(void) {
    ContentProgress progress = {.total_bytes = 1000, .boot_bytes = 40, .received_bytes = 10, .packs_total = 3};
    assert(ContentBootPercent(&progress) == 25);
    progress.received_bytes = 40;
    assert(ContentBootPercent(&progress) == 100);
    progress.received_bytes = 500;
    assert(ContentBootPercent(&progress) == 100);
    progress.boot_bytes = 0;
    assert(ContentBootPercent(&progress) == 50);
}

static void TestBlankScreenSweepCrossesTheTrackAndStaysInside(void) {
    Rectangle track = {100.0f, 50.0f, 200.0f, 4.0f};
    double sweep_seconds = 1.0 / CONTENT_BLANK_SWEEPS_PER_SECOND;
    Rectangle entering = ContentSweepSegment(track, 0.0);
    assert(entering.x == track.x && entering.width == 0.0f);
    Rectangle crossing = ContentSweepSegment(track, sweep_seconds * 0.5);
    assert(crossing.x > track.x && crossing.x + crossing.width < track.x + track.width);
    assert(fabsf(crossing.width - track.width * CONTENT_BLANK_SWEEP_SHARE) < 0.01f);
    Rectangle leaving = ContentSweepSegment(track, sweep_seconds * 0.99);
    assert(leaving.width < crossing.width && fabsf(leaving.x + leaving.width - (track.x + track.width)) < 0.01f);
}

static void TestMegabytesUseTheLocalizedDecimalSeparator(void) {
    char text[CONTENT_LABEL_CAP];
    ContentFormatMegabytes(1572864, ",", text, sizeof(text));
    assert(strcmp(text, "1,5") == 0);
    ContentFormatMegabytes(0, ".", text, sizeof(text));
    assert(strcmp(text, "0.0") == 0);
}

static void TestLoaderMessageFollowsTheOriginalModes(void) {
    ContentProgress checking = {.phase = CONTENT_PHASE_CHECKING};
    assert(strcmp(ContentLoadingMessageKey(&checking), "LOADING_MESSAGE_CHECKING_UPDATES") == 0);
    ContentProgress welcome = {.phase = CONTENT_PHASE_DOWNLOADING, .packs_total = 3, .first_install = true};
    assert(strcmp(ContentLoadingMessageKey(&welcome), "LOADING_MESSAGE_WELCOME") == 0);
    ContentProgress update = {.phase = CONTENT_PHASE_DOWNLOADING, .packs_total = 1};
    assert(strcmp(ContentLoadingMessageKey(&update), "LOADING_MESSAGE_DOWNLOADING_UPDATES") == 0);
}

static void TestErrorsUseTheOriginalPopups(void) {
    assert(strcmp(ContentAlertFor(CONTENT_ERROR_OFFLINE).title_key, "CONNECTION_ERROR_TITLE") == 0);
    assert(strcmp(ContentAlertFor(CONTENT_ERROR_CORRUPT).title_key, "ASSET_DOWNLOAD_ERROR_TITLE_TU5") == 0);
    assert(strcmp(ContentAlertFor(CONTENT_ERROR_DISK_FULL).message_key, "ERROR_INSUFFICIENT_DEVICE_STORAGE") == 0);
    assert(strcmp(ContentAlertFor(CONTENT_ERROR_DISK).title_key, "ASSET_DOWNLOAD_ERROR_TITLE_TU5") == 0);
}

static void TestUnpackingStagesEveryFileUnderOneShortName(void) {
    TestSite site = TestSiteCreate();
    char deep[CONTENT_PATH_CAP];
    size_t used = (size_t)snprintf(deep, sizeof(deep), "%sbundles/", HOD_CACHE);
    size_t name_length = (size_t)NAME_MAX - strlen(CONTENT_PARTIAL_SUFFIX) + 1;
    memset(deep + used, 'n', name_length);
    deep[used + name_length] = '\0';
    assert(strlen(GetFileName(deep)) + strlen(CONTENT_PARTIAL_SUFFIX) > (size_t)NAME_MAX);
    TestEntry entries[] = {{deep, "bundle"}};
    ContentPack packs[] = {TestPublishPack(&site, "deep", entries, 1)};
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 1);
    ContentProgress progress = TestRunUpdate(site.url);
    assert(progress.phase == CONTENT_PHASE_READY);
    assert(TestFileHolds(deep, "bundle"));
    assert(!FileExists(CONTENT_UNPACKING_PATH));
}

static void TestFolderInThePlaceOfAFileIsAWriteFailureNotAFullDisk(void) {
    TestSite site = TestSiteCreate();
    assert(ContentMakeDirectories(rules_v1[0].name));
    ContentPack packs[] = {TestPublishPack(&site, "rules", rules_v1, 2)};
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 1);
    ContentProgress progress = TestRunUpdate(site.url);
    assert(progress.phase == CONTENT_PHASE_FAILED && progress.error == CONTENT_ERROR_DISK);
    assert(!FileExists(CONTENT_UNPACKING_PATH));
}

static void TestEarlierInstallIsAdoptedExceptTheLauncherBuilds(void) {
    TestSite site = TestSiteCreate();
    char earlier[TEST_PATH_CAP], save[TEST_PATH_CAP], build[TEST_PATH_CAP], kept[TEST_PATH_CAP], bundle[TEST_PATH_CAP];
    TestFormat(earlier, sizeof(earlier), "%s/earlier", site.root);
    TestFormat(save, sizeof(save), "%s/player_save.dat", earlier);
    TestFormat(kept, sizeof(kept), "%s/settings.json", earlier);
    TestFormat(bundle, sizeof(bundle), "%s/%sbundle", earlier, HOD_CACHE);
    TestFormat(build, sizeof(build), "%s/%s/v1/game", earlier, CONTENT_LAUNCHER_ENTRY);
    assert(ContentWriteFile(save, "save", 4) && ContentWriteFile(kept, "old", 3));
    assert(ContentWriteFile(bundle, "data", 4) && ContentWriteFile(build, "exe", 3));
    assert(ContentWriteFile("settings.json", "new", 3));
    ContentAdoptEarlierInstall(earlier, site.install);
    assert(TestFileHolds("player_save.dat", "save") && !FileExists(save));
    assert(TestFileHolds(HOD_CACHE "bundle", "data") && !FileExists(bundle));
    assert(TestFileHolds("settings.json", "new") && FileExists(kept));
    assert(FileExists(build));
    ContentAdoptEarlierInstall(site.install, site.install);
    assert(TestFileHolds("player_save.dat", "save"));
}

static void TestFirstInstallIsReportedOnlyBeforeAnythingIsInstalled(void) {
    TestSite site = TestSiteCreate();
    ContentPack packs[] = {TestPublishPack(&site, "rules", rules_v1, 2)};
    TestPublishManifest(&site, CONTENT_MANIFEST_FORMAT, "v1", packs, 1);
    assert(TestRunUpdate(site.url).first_install);
    assert(remove("data/a.json") == 0);
    assert(!TestRunUpdate(site.url).first_install);
}

int main(void) {
    SetTraceLogLevel(LOG_ERROR);
    const char *temporary = getenv("TMPDIR");
    TestFormat(
        test_base, sizeof(test_base), "%s/%s", temporary && temporary[0] ? temporary : "/tmp", TEST_TEMPORARY_TEMPLATE
    );
    assert(mkdtemp(test_base));

    TestSha256MatchesTheStandardVectors();
    TestFileDigestReadsLargeFilesInChunks();
    TestEntryPathsStayInsideTheGameData();
    TestManifestRejectsUnsafePackFields();
    TestFreshInstallUnpacksEveryPack();
    TestCurrentInstallDownloadsNothing();
    TestUpdateReplacesChangedPacksAndRetiresOldFiles();
    TestMissingFileIsDownloadedAgain();
    TestUnreachableServerFallsBackToInstalledData();
    TestDamagedPackIsDiscarded();
    TestPackWritingOutsideTheGameDataIsRejected();
    TestNewerManifestFormatAsksForANewClient();
    TestOlderManifestFormatIsTheServersFault();
    TestInstalledDataOfAnotherFormatIsNotPlayedOffline();
    TestBuildWithoutContentUrlReportsIt();
    TestInterruptedDownloadResumes();
    TestOversizedPartialDownloadStartsOver();
    TestBackgroundUpdateFinishes();
    TestLoaderShowsFlooredPercentAndTheBarTrackFromZero();
    TestStartupBarHidesWhenEmptyAndFullLikeTheOriginal();
    TestStartupBarFollowsTheHeroPortraits();
    TestSplashKeepsItsShapeInAnyWindow();
    TestFreshInstallMeasuresTheBootPacksApart();
    TestBlankScreenFillsOverTheBootPacksAndStaysFullAfterThem();
    TestBlankScreenSweepCrossesTheTrackAndStaysInside();
    TestMegabytesUseTheLocalizedDecimalSeparator();
    TestLoaderMessageFollowsTheOriginalModes();
    TestErrorsUseTheOriginalPopups();
    TestUnpackingStagesEveryFileUnderOneShortName();
    TestFolderInThePlaceOfAFileIsAWriteFailureNotAFullDisk();
    TestEarlierInstallIsAdoptedExceptTheLauncherBuilds();
    TestFirstInstallIsReportedOnlyBeforeAnythingIsInstalled();

    char cleanup[TEST_PATH_CAP + 16];
    TestFormat(cleanup, sizeof(cleanup), "rm -rf '%s'", test_base);
    assert(system(cleanup) == 0);
    printf("content_update_test: all tests passed\n");
    return 0;
}
