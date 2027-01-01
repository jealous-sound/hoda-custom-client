#define main hod_game_main
#include "../source/main.c"
#undef main

#include <assert.h>

#define TEST_EVERY_DROP (100 * STORE_ODDS_PERCENT_PER_WEIGHT)
#define TEST_ROUNDING_SLACK 1
#define TEST_GEAR_PACK_ID "journeyman"
#define TEST_GEAR_RARITY_UNCOMMON 2
#define TEST_GEAR_RARITY_RARE 3
#define TEST_GEAR_RARITY_EPIC 4
#define TEST_GEAR_RARITY_LEGENDARY 5
#define TEST_GEAR_RARITY_MYTHIC 6
#define TEST_RUNE_RARITY_RARE 3
#define TEST_RUNE_RARITY_LEGENDARY 5

static Store test_store;

static void TestStartCatalog(void) {
    memset(&test_store, 0, sizeof(test_store));
}

static int TestAddPack(StoreView page, int order) {
    StorePackDef *pack = &test_store.packs[test_store.pack_count];
    *pack = (StorePackDef){.page = page, .order = order, .voucher = -1, .gear_pack = -1};
    return test_store.pack_count++;
}

static void TestAlsoList(int pack, StoreView page, int order) {
    test_store.packs[pack].also_listed_page = page;
    test_store.packs[pack].also_listed_order = order;
}

static void TestPageShows(StoreView page, const int *packs, int count) {
    StoreRefreshVisible(&test_store, page);
    assert(test_store.visible_count == count);
    for (int i = 0; i < count; i++) assert(test_store.visible[i] == packs[i]);
}

static int TestDropTotal(StoreDropTable table) {
    int total = 0;
    for (int rarity = 0; rarity < STORE_DROP_RARITY_SLOTS; rarity++) total += table.weights[rarity];
    return total;
}

static void TestAPackListedTwiceShowsOnBothPages(void) {
    TestStartCatalog();
    int soldier = TestAddPack(STORE_VIEW_HEROES, 20);
    int champion = TestAddPack(STORE_VIEW_HEROES, 30);
    int legendary = TestAddPack(STORE_VIEW_FEATURED, 410);
    TestAlsoList(champion, STORE_VIEW_FEATURED, 408);
    TestPageShows(STORE_VIEW_HEROES, (int[]){soldier, champion}, 2);
    TestPageShows(STORE_VIEW_FEATURED, (int[]){champion, legendary}, 2);
    TestPageShows(STORE_VIEW_ITEMS, NULL, 0);
}

static void TestAPageFollowsItsOwnOrderNotTheCatalogOrder(void) {
    TestStartCatalog();
    int booster = TestAddPack(STORE_VIEW_HEROES, 180);
    int seasonal = TestAddPack(STORE_VIEW_HEROES, 360);
    int flash = TestAddPack(STORE_VIEW_FEATURED, 500);
    TestAlsoList(booster, STORE_VIEW_FEATURED, 520);
    TestAlsoList(seasonal, STORE_VIEW_FEATURED, 406);
    TestPageShows(STORE_VIEW_HEROES, (int[]){booster, seasonal}, 2);
    TestPageShows(STORE_VIEW_FEATURED, (int[]){seasonal, flash, booster}, 3);
}

static void TestAPackOpenedFromItsSecondPageReturnsThere(void) {
    TestStartCatalog();
    int champion = TestAddPack(STORE_VIEW_HEROES, 30);
    TestAlsoList(champion, STORE_VIEW_FEATURED, 408);
    test_store.browsed_page = STORE_VIEW_FEATURED;
    assert(StorePackReturnView(&test_store, &test_store.packs[champion]) == STORE_VIEW_FEATURED);
    test_store.browsed_page = STORE_VIEW_HEROES;
    assert(StorePackReturnView(&test_store, &test_store.packs[champion]) == STORE_VIEW_HEROES);
    test_store.browsed_page = STORE_VIEW_ITEMS;
    assert(StorePackReturnView(&test_store, &test_store.packs[champion]) == STORE_VIEW_HEROES);
}

static void TestAHeroPackShowsItsCatalogWeights(void) {
    StorePackDef pack = {.kind = STORE_KIND_HERO, .hero_count = 1};
    pack.weights[RARITY_RARE] = 8400;
    pack.weights[RARITY_EPIC] = 1500;
    pack.weights[RARITY_LEGENDARY] = 100;
    assert(StorePackRollsRarities(&pack));
    StoreDropTable table = StorePackDropTable(&pack);
    assert(table.weights[RARITY_RARE] == 8400);
    assert(table.weights[RARITY_EPIC] == 1500);
    assert(table.weights[RARITY_LEGENDARY] == 100);
    assert(TestDropTotal(table) == TEST_EVERY_DROP);
}

static void TestAPackOfGuaranteedHeroesHasNoOddsToShow(void) {
    StorePackDef pack = {.kind = STORE_KIND_HERO, .hero_count = 1, .guaranteed_legendary = 1};
    assert(!StorePackRollsRarities(&pack));
}

static int TestGearPack(const char *id) {
    for (int i = 0; i < GearPackCount(); i++)
        if (!strcmp(GearPackAt(i)->id, id)) return i;
    assert(false);
    return -1;
}

static void TestAGearPackShowsTheWeightsItRollsWith(void) {
    StorePackDef pack = {.kind = STORE_KIND_GEAR, .gear_pack = TestGearPack(TEST_GEAR_PACK_ID)};
    const GearPackDef *gear = GearPackAt(pack.gear_pack);
    assert(gear->min_rarity == TEST_GEAR_RARITY_UNCOMMON && gear->max_rarity == TEST_GEAR_RARITY_EPIC);
    assert(StorePackRollsRarities(&pack));
    StoreDropTable table = StorePackDropTable(&pack);
    assert(table.weights[TEST_GEAR_RARITY_UNCOMMON] == 5714);
    assert(table.weights[TEST_GEAR_RARITY_RARE] == 2857);
    assert(table.weights[TEST_GEAR_RARITY_EPIC] == 1429);
    assert(TestDropTotal(table) == TEST_EVERY_DROP);
}

static void TestAWeightedGearPackShowsItsCatalogWeights(void) {
    StorePackDef warrior = {.kind = STORE_KIND_GEAR, .gear_pack = TestGearPack("warrior")};
    StoreDropTable table = StorePackDropTable(&warrior);
    assert(table.weights[TEST_GEAR_RARITY_RARE] == 9000 && table.weights[TEST_GEAR_RARITY_EPIC] == 1000);
    assert(TestDropTotal(table) == TEST_EVERY_DROP);
    StorePackDef veteran = {.kind = STORE_KIND_GEAR, .gear_pack = TestGearPack("veteran")};
    table = StorePackDropTable(&veteran);
    assert(table.weights[TEST_GEAR_RARITY_EPIC] == 9000);
    assert(table.weights[TEST_GEAR_RARITY_LEGENDARY] == 800);
    assert(table.weights[TEST_GEAR_RARITY_MYTHIC] == 200);
    assert(TestDropTotal(table) == TEST_EVERY_DROP);
}

static void TestARunePackAveragesTheSharesOfItsSlots(void) {
    StorePackDef pack = {.kind = STORE_KIND_RUNE, .slot_count = 2};
    pack.slots[0] = (StoreRuneSlot){.min_rarity = TEST_RUNE_RARITY_LEGENDARY, .max_rarity = TEST_RUNE_RARITY_LEGENDARY};
    pack.slots[1] = (StoreRuneSlot){.min_rarity = RUNE_PRESTIGE_RARITY, .max_rarity = RUNE_PRESTIGE_RARITY};
    assert(StorePackRollsRarities(&pack));
    StoreDropTable table = StorePackDropTable(&pack);
    assert(table.weights[TEST_RUNE_RARITY_LEGENDARY] == TEST_EVERY_DROP / 2);
    assert(table.weights[RUNE_PRESTIGE_RARITY] == TEST_EVERY_DROP / 2);
    assert(table.weights[TEST_RUNE_RARITY_RARE] == 0);
}

static void TestARuneSlotSharesFollowHowManyRunesItCanRoll(void) {
    StorePackDef pack = {.kind = STORE_KIND_RUNE, .slot_count = 1};
    pack.slots[0] = (StoreRuneSlot){.min_rarity = TEST_RUNE_RARITY_RARE, .max_rarity = TEST_RUNE_RARITY_LEGENDARY};
    int rollable[STORE_DROP_RARITY_SLOTS] = {0};
    int total = 0;
    for (int i = 0; i < RuneCatalogCount(); i++) {
        const RuneDef *def = RuneDefAt(i);
        if (!RuneDefRollable(def) || def->rarity < TEST_RUNE_RARITY_RARE || def->rarity > TEST_RUNE_RARITY_LEGENDARY)
            continue;
        rollable[def->rarity]++;
        total++;
    }
    assert(total > 0);
    StoreDropTable table = StorePackDropTable(&pack);
    for (int rarity = 0; rarity < STORE_DROP_RARITY_SLOTS; rarity++)
        assert(table.weights[rarity] == (int)roundf((float)rollable[rarity] / total * TEST_EVERY_DROP));
    assert(abs(TestDropTotal(table) - TEST_EVERY_DROP) <= TEST_ROUNDING_SLACK * STORE_DROP_RARITY_SLOTS);
}

int main(void) {
    SetTraceLogLevel(LOG_WARNING);
    TestAPackListedTwiceShowsOnBothPages();
    TestAPageFollowsItsOwnOrderNotTheCatalogOrder();
    TestAPackOpenedFromItsSecondPageReturnsThere();
    TestAHeroPackShowsItsCatalogWeights();
    TestAPackOfGuaranteedHeroesHasNoOddsToShow();
    TestAGearPackShowsTheWeightsItRollsWith();
    TestAWeightedGearPackShowsItsCatalogWeights();
    TestARunePackAveragesTheSharesOfItsSlots();
    TestARuneSlotSharesFollowHowManyRunesItCanRoll();
    printf("store listing tests passed\n");
    return 0;
}
