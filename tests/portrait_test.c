#define main hod_game_main
#include "../source/main.c"
#undef main

#include <assert.h>

#define TEST_OVERLAY_SIZE 256
#define TEST_WINDOW_LEFT 18
#define TEST_WINDOW_TOP 16
#define TEST_WINDOW_RIGHT 240
#define TEST_WINDOW_BOTTOM 184
#define TEST_STAR_LEFT 58
#define TEST_STAR_RIGHT 70
#define TEST_STAR_TOP 82
#define TEST_STAR_BOTTOM 90
#define TEST_GREEN_ART_LEFT 14
#define TEST_GREEN_ART_RIGHT 30
#define TEST_SHADING_BASE 60
#define TEST_SHADING_TOLERANCE 4

static const Color TEST_ART = {150, 90, 70, 255};
static const Color TEST_OLD_FRAME = {89, 140, 85, 255};
static const Color TEST_PAINTED_STAR = {140, 215, 90, 255};
static const Color TEST_NEW_FRAME = {190, 137, 46, 255};

static bool TestSameColor(Color a, Color b) {
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

static bool TestCloseColor(Color a, Color b) {
    return abs(a.r - b.r) <= 2 && abs(a.g - b.g) <= 2 && abs(a.b - b.b) <= 2;
}

static Image TestPortrait(void) {
    Image portrait = GenImageColor(PORTRAIT_SIZE, PORTRAIT_SIZE, TEST_OLD_FRAME);
    for (int y = 0; y < PORTRAIT_SIZE; y++)
        for (int x = 0; x < PORTRAIT_SIZE; x++)
            if (PortraitInsideArt(x, y)) *PortraitPixel(portrait, x, y) = TEST_ART;
    return portrait;
}

static bool TestInsideWindow(int x, int y) {
    return x >= TEST_WINDOW_LEFT && x < TEST_WINDOW_RIGHT && y >= TEST_WINDOW_TOP && y < TEST_WINDOW_BOTTOM;
}

static Image TestOverlay(void) {
    Image overlay = GenImageColor(TEST_OVERLAY_SIZE, TEST_OVERLAY_SIZE, TEST_NEW_FRAME);
    for (int y = 0; y < TEST_OVERLAY_SIZE; y++)
        for (int x = 0; x < TEST_OVERLAY_SIZE; x++)
            if (TestInsideWindow(x, y)) *PortraitPixel(overlay, x, y) = BLANK;
    return overlay;
}

static void TestShowOriginalRarity(bool on) {
    settings.switches[SETTINGS_SWITCH_ORIGINAL_RARITY] = on;
}

static void TestAHeroIsFramedAtItsPlayedRarityWithoutStars(void) {
    Character demoted = {.rarity = RARITY_RARE, .original_rarity = RARITY_LEGENDARY, .stars = 2};
    Character epic = {.rarity = RARITY_EPIC, .original_rarity = RARITY_EPIC};
    Character legendary = {.rarity = RARITY_LEGENDARY, .original_rarity = RARITY_LEGENDARY, .stars = 3};
    Character ascended = {.rarity = RARITY_RARE, .original_rarity = RARITY_LEGENDARY, .stars = 3, .ascended = true};
    Character banner = {.rarity = RARITY_MYTHIC, .original_rarity = RARITY_MYTHIC, .stars = 1};
    PortraitRarity from_demoted = PortraitRarityOf(&demoted);
    PortraitRarity from_ascended = PortraitRarityOf(&ascended);
    assert(PortraitFrame(from_demoted) == RARITY_RARE && from_demoted.painted_stars == 2);
    assert(PortraitFrame(from_ascended) == RARITY_MYTHIC && from_ascended.painted_stars == 3);
    assert(!strcmp(PortraitOverlayRef(from_demoted), PORTRAIT_OVERLAY_DIR "rare.png"));
    assert(!strcmp(PortraitOverlayRef(PortraitRarityOf(&epic)), PORTRAIT_OVERLAY_DIR "epic.png"));
    assert(!strcmp(PortraitOverlayRef(PortraitRarityOf(&legendary)), PORTRAIT_OVERLAY_DIR "legendary.png"));
    assert(!strcmp(PortraitOverlayRef(from_ascended), PORTRAIT_OVERLAY_DIR "mythic.png"));
    assert(!strcmp(PortraitOverlayRef(PortraitRarityOf(&banner)), PORTRAIT_OVERLAY_DIR "mythic.png"));
    assert(PortraitRarityOf(&banner).painted_stars == 0);
    assert(!PortraitOverlayRef(PortraitRarityAsPainted()));
}

static void TestACatalogEntryNamesItsFrameAndPaintedStars(void) {
    cJSON *demoted = cJSON_Parse("{\"rarity\":\"Uncommon\",\"original_rarity\":\"Legendary\",\"stars\":3}");
    cJSON *older = cJSON_Parse("{\"rarity\":\"Rare\",\"stars\":1}");
    PortraitRarity from_demoted = PortraitRarityOfDefinition(demoted);
    PortraitRarity from_older = PortraitRarityOfDefinition(older);
    assert(PortraitFrame(from_demoted) == RARITY_UNCOMMON && from_demoted.painted_stars == 3);
    assert(PortraitFrame(from_older) == RARITY_RARE && from_older.painted_stars == 0);
    cJSON_Delete(older);
    cJSON_Delete(demoted);
}

static void TestOriginalRarityShowsTheCardAsItWasPainted(void) {
    Character demoted = {.rarity = RARITY_RARE, .original_rarity = RARITY_LEGENDARY, .stars = 2};
    Character ascended = {.rarity = RARITY_RARE, .original_rarity = RARITY_LEGENDARY, .stars = 3, .ascended = true};
    Character banner = {.rarity = RARITY_MYTHIC, .original_rarity = RARITY_MYTHIC, .stars = 1};
    cJSON *entry = cJSON_Parse("{\"rarity\":\"Uncommon\",\"original_rarity\":\"Epic\",\"stars\":1}");
    PortraitRarity from_entry = PortraitRarityOfDefinition(entry);
    TestShowOriginalRarity(true);
    Image green = GenImageColor(PORTRAIT_SIZE, PORTRAIT_SIZE, (Color){70, 130, 70, 255});
    Image orange = GenImageColor(PORTRAIT_SIZE, PORTRAIT_SIZE, (Color){190, 80, 45, 255});
    assert(PortraitFrame(PortraitRarityOf(&demoted)) == RARITY_LEGENDARY && PortraitFrame(from_entry) == RARITY_EPIC);
    assert(PortraitKeepsItsPaintedFrame(green, PortraitRarityOf(&demoted)));
    assert(PortraitKeepsItsPaintedFrame(orange, from_entry));
    assert(PortraitKeepsItsPaintedFrame(orange, PortraitRarityOf(&banner)));
    assert(!PortraitKeepsItsPaintedFrame(green, PortraitRarityOf(&ascended)));
    assert(!strcmp(PortraitOverlayRef(PortraitRarityOf(&ascended)), PORTRAIT_OVERLAY_DIR "mythic.png"));

    assert(!PortraitKeepsItsPaintedFrame(orange, PortraitRarityOf(&demoted)));
    assert(!strcmp(PortraitOverlayRef(PortraitRarityOf(&demoted)), PORTRAIT_OVERLAY_DIR "legendary.png"));
    assert(!PortraitOverlayRef(PortraitRarityAsPainted()));
    TestShowOriginalRarity(false);
    assert(!PortraitKeepsItsPaintedFrame(green, PortraitRarityOf(&demoted)));
    UnloadImage(orange);
    UnloadImage(green);
    cJSON_Delete(entry);
}

static void TestAHeldPortraitIsReplacedOnlyWhenItsLookChanges(void) {
    Character demoted = {.rarity = RARITY_RARE, .original_rarity = RARITY_LEGENDARY, .stars = 2};
    Character legendary = {.rarity = RARITY_LEGENDARY, .original_rarity = RARITY_LEGENDARY, .stars = 3};
    Character ascended = {.rarity = RARITY_RARE, .original_rarity = RARITY_LEGENDARY, .stars = 3, .ascended = true};
    FramedPortrait empty = {0};
    FramedPortrait rare = {.texture = {.id = 1}, .frame = RARITY_RARE};
    FramedPortrait starless = {.texture = {.id = 2}, .frame = RARITY_LEGENDARY};
    FramedPortrait painted = {.texture = {.id = 3}, .frame = RARITY_LEGENDARY, .as_painted = true};
    FramedPortrait mythic = {.texture = {.id = 4}, .frame = RARITY_MYTHIC};
    assert(!FramedPortraitFits(&empty, PortraitRarityOf(&demoted)));
    assert(FramedPortraitFits(&rare, PortraitRarityOf(&demoted)));
    assert(FramedPortraitFits(&starless, PortraitRarityOf(&legendary)));
    assert(!FramedPortraitFits(&painted, PortraitRarityOf(&legendary)));
    TestShowOriginalRarity(true);
    assert(!FramedPortraitFits(&rare, PortraitRarityOf(&demoted)));
    assert(!FramedPortraitFits(&starless, PortraitRarityOf(&legendary)));
    assert(FramedPortraitFits(&painted, PortraitRarityOf(&legendary)));
    assert(FramedPortraitFits(&mythic, PortraitRarityOf(&ascended)));
    TestShowOriginalRarity(false);
}

static void TestTheWindowIsTheSeeThroughPartOfTheOverlay(void) {
    Image overlay = TestOverlay();
    Rectangle window = PortraitOverlayWindow(overlay);
    assert(window.x == TEST_WINDOW_LEFT && window.y == TEST_WINDOW_TOP);
    assert(window.width == TEST_WINDOW_RIGHT - TEST_WINDOW_LEFT);
    assert(window.height == TEST_WINDOW_BOTTOM - TEST_WINDOW_TOP);
    UnloadImage(overlay);
}

static void TestTheNewFrameCoversTheOldOneAndTheArtFillsTheWindow(void) {
    Image portrait = TestPortrait();
    Image overlay = TestOverlay();
    Image framed = PortraitCompose(portrait, PortraitArtRect(RARITY_EPIC), overlay, PortraitOverlayWindow(overlay));
    assert(framed.width == TEST_OVERLAY_SIZE && framed.height == TEST_OVERLAY_SIZE);
    for (int y = 0; y < TEST_OVERLAY_SIZE; y++) {
        for (int x = 0; x < TEST_OVERLAY_SIZE; x++) {
            Color pixel = *PortraitPixel(framed, x, y);
            assert(!TestCloseColor(pixel, TEST_OLD_FRAME));
            if (TestInsideWindow(x, y))
                assert(TestCloseColor(pixel, TEST_ART));
            else
                assert(TestSameColor(pixel, TEST_NEW_FRAME));
        }
    }
    UnloadImage(framed);
    UnloadImage(overlay);
    UnloadImage(portrait);
}

static void TestMythicArtIsCutAbovePaintedStarsKeepingItsShape(void) {
    Rectangle full = PortraitArtRect(RARITY_LEGENDARY);
    Rectangle mythic = PortraitArtRect(RARITY_MYTHIC);
    assert(full.x == PORTRAIT_ART_LEFT && full.y == PORTRAIT_ART_TOP);
    assert(
        full.width == PORTRAIT_ART_RIGHT - PORTRAIT_ART_LEFT && full.height == PORTRAIT_ART_BOTTOM - PORTRAIT_ART_TOP
    );
    assert(mythic.y == PORTRAIT_ART_TOP && mythic.y + mythic.height == PORTRAIT_MYTHIC_STAR_TOP);
    assert(fabsf(mythic.width / mythic.height - full.width / full.height) < 0.02f);
    assert(fabsf((mythic.x + mythic.width / 2) - (full.x + full.width / 2)) <= 1.0f);
}

static void TestAMythicPortraitLeavesItsPaintedStarsOutOfTheWindow(void) {
    Image portrait = TestPortrait();
    for (int y = PORTRAIT_MYTHIC_STAR_TOP; y < PORTRAIT_ART_BOTTOM; y++)
        for (int x = PORTRAIT_ART_LEFT; x < PORTRAIT_ART_RIGHT; x++) *PortraitPixel(portrait, x, y) = TEST_PAINTED_STAR;
    Image overlay = TestOverlay();
    Image framed = PortraitCompose(portrait, PortraitArtRect(RARITY_MYTHIC), overlay, PortraitOverlayWindow(overlay));
    for (int y = TEST_WINDOW_TOP; y < TEST_WINDOW_BOTTOM; y++)
        for (int x = TEST_WINDOW_LEFT; x < TEST_WINDOW_RIGHT; x++)
            assert(TestCloseColor(*PortraitPixel(framed, x, y), TEST_ART));
    UnloadImage(framed);
    UnloadImage(overlay);
    UnloadImage(portrait);
}

static void TestPaintedStarsArePaintedOutOfTheArt(void) {
    Image portrait = TestPortrait();
    for (int y = TEST_STAR_TOP; y < TEST_STAR_BOTTOM; y++)
        for (int x = TEST_STAR_LEFT; x < TEST_STAR_RIGHT; x++) *PortraitPixel(portrait, x, y) = TEST_PAINTED_STAR;
    PortraitPaintOverPaintedStars(&portrait, 1);
    for (int y = TEST_STAR_TOP; y < TEST_STAR_BOTTOM; y++)
        for (int x = TEST_STAR_LEFT; x < TEST_STAR_RIGHT; x++)
            assert(TestCloseColor(*PortraitPixel(portrait, x, y), TEST_ART));
    UnloadImage(portrait);
}

static void TestABakedFillRepaintsOnlyItsOwnPixels(void) {
    Image portrait = TestPortrait();
    for (int y = TEST_STAR_TOP; y < TEST_STAR_BOTTOM; y++)
        for (int x = TEST_STAR_LEFT; x < TEST_STAR_RIGHT; x++) *PortraitPixel(portrait, x, y) = TEST_PAINTED_STAR;
    Image fill = GenImageColor(PORTRAIT_SIZE, PORTRAIT_SIZE, (Color){255, 0, 255, 0});
    for (int y = TEST_STAR_TOP; y < TEST_STAR_BOTTOM; y++)
        for (int x = TEST_STAR_LEFT; x < TEST_STAR_RIGHT; x++) *PortraitPixel(fill, x, y) = TEST_ART;
    assert(PortraitPaintBakedStarFill(&portrait, fill));
    for (int y = 0; y < PORTRAIT_SIZE; y++) {
        for (int x = 0; x < PORTRAIT_SIZE; x++) {
            Color expected = PortraitInsideArt(x, y) ? TEST_ART : TEST_OLD_FRAME;
            assert(TestSameColor(*PortraitPixel(portrait, x, y), expected));
        }
    }
    UnloadImage(fill);
    UnloadImage(portrait);
}

static void TestABakedFillOfAnotherSizeIsRefused(void) {
    Image portrait = TestPortrait();
    Image fill = GenImageColor(PORTRAIT_SIZE / 2, PORTRAIT_SIZE / 2, TEST_PAINTED_STAR);
    assert(!PortraitPaintBakedStarFill(&portrait, fill));
    assert(TestSameColor(*PortraitPixel(portrait, PORTRAIT_ART_LEFT, PORTRAIT_ART_TOP), TEST_ART));
    UnloadImage(fill);
    UnloadImage(portrait);
}

static void TestGreenArtAwayFromThePaintedStarsIsKept(void) {
    Image portrait = TestPortrait();
    for (int y = TEST_STAR_TOP; y < TEST_STAR_BOTTOM; y++)
        for (int x = TEST_GREEN_ART_LEFT; x < TEST_GREEN_ART_RIGHT; x++)
            *PortraitPixel(portrait, x, y) = TEST_PAINTED_STAR;
    PortraitPaintOverPaintedStars(&portrait, 1);
    for (int y = TEST_STAR_TOP; y < TEST_STAR_BOTTOM; y++)
        for (int x = TEST_GREEN_ART_LEFT; x < TEST_GREEN_ART_RIGHT; x++)
            assert(TestSameColor(*PortraitPixel(portrait, x, y), TEST_PAINTED_STAR));
    UnloadImage(portrait);
}

static unsigned char TestShadingAt(int x) {
    return (unsigned char)(TEST_SHADING_BASE + x);
}

static void TestTheFillFollowsTheSurroundingShading(void) {
    Image portrait = TestPortrait();
    for (int y = 0; y < PORTRAIT_SIZE; y++)
        for (int x = 0; x < PORTRAIT_SIZE; x++)
            if (PortraitInsideArt(x, y)) *PortraitPixel(portrait, x, y) = (Color){TestShadingAt(x), 90, 70, 255};
    for (int y = TEST_STAR_TOP; y < TEST_STAR_BOTTOM; y++)
        for (int x = TEST_STAR_LEFT; x < TEST_STAR_RIGHT; x++) *PortraitPixel(portrait, x, y) = TEST_PAINTED_STAR;
    PortraitPaintOverPaintedStars(&portrait, 1);
    for (int y = TEST_STAR_TOP; y < TEST_STAR_BOTTOM; y++) {
        for (int x = TEST_STAR_LEFT; x < TEST_STAR_RIGHT; x++) {
            Color pixel = *PortraitPixel(portrait, x, y);
            assert(abs(pixel.r - TestShadingAt(x)) <= TEST_SHADING_TOLERANCE);
            assert(abs(pixel.g - 90) <= 2 && abs(pixel.b - 70) <= 2);
        }
    }
    UnloadImage(portrait);
}

static void TestALockedHeroShowsTheShadowTileOfItsFrame(void) {
    assert(PortraitHiddenTile(RARITY_COMMON) == GUI_GALLERY_SHADOW_COMMON);
    assert(PortraitHiddenTile(RARITY_EPIC) == GUI_GALLERY_SHADOW_EPIC);
    assert(PortraitHiddenTile(RARITY_LEGENDARY) == GUI_GALLERY_SHADOW_LEGENDARY);
    assert(PortraitHiddenTile(RARITY_MYTHIC) == GUI_GALLERY_SHADOW_LEGENDARY);
}

static void TestAPortraitOfAnotherSizeKeepsItsPaintedStars(void) {
    Image portrait = GenImageColor(PORTRAIT_SIZE / 2, PORTRAIT_SIZE / 2, TEST_PAINTED_STAR);
    PortraitPaintOverPaintedStars(&portrait, 1);
    assert(TestSameColor(GetImageColor(portrait, 0, 0), TEST_PAINTED_STAR));
    UnloadImage(portrait);
}

int main(void) {
    SetTraceLogLevel(LOG_WARNING);
    settings = SettingsDefaults();
    TestAHeroIsFramedAtItsPlayedRarityWithoutStars();
    TestACatalogEntryNamesItsFrameAndPaintedStars();
    TestOriginalRarityShowsTheCardAsItWasPainted();
    TestAHeldPortraitIsReplacedOnlyWhenItsLookChanges();
    TestTheWindowIsTheSeeThroughPartOfTheOverlay();
    TestTheNewFrameCoversTheOldOneAndTheArtFillsTheWindow();
    TestMythicArtIsCutAbovePaintedStarsKeepingItsShape();
    TestAMythicPortraitLeavesItsPaintedStarsOutOfTheWindow();
    TestPaintedStarsArePaintedOutOfTheArt();
    TestABakedFillRepaintsOnlyItsOwnPixels();
    TestABakedFillOfAnotherSizeIsRefused();
    TestGreenArtAwayFromThePaintedStarsIsKept();
    TestTheFillFollowsTheSurroundingShading();
    TestAPortraitOfAnotherSizeKeepsItsPaintedStars();
    TestALockedHeroShowsTheShadowTileOfItsFrame();
    printf("portrait tests passed\n");
    return 0;
}
