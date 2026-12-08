#define main hod_game_main
#include "../source/main.c"
#undef main

#include <assert.h>

#define TEST_TOLERANCE 1e-5f
#define TEST_HALF_ONE 0x3C00u
#define TEST_HALF_MINUS_TWO 0xC000u
#define TEST_HALF_SMALLEST_SUBNORMAL 0x0001u
#define TEST_HALF_INFINITY 0x7C00u
#define TEST_SMALLEST_SUBNORMAL_EXPONENT (-24)

static bool TestClose(float a, float b) {
    return fabsf(a - b) < TEST_TOLERANCE;
}

static void TestPackedValuesReadLeastSignificantBitFirstAcrossBytes(void) {
    static const unsigned char data[] = {0xB5, 0x03};
    UnityPackedVector v = {.count = 2, .data = data, .data_size = sizeof(data), .bits = 5};
    assert(UnityPackedFits(&v));
    assert(UnityPackedValue(&v, 0) == 21);
    assert(UnityPackedValue(&v, 1) == 29);
    v.count = 4;
    assert(!UnityPackedFits(&v));
}

static void TestPackedFloatsSpreadEvenlyFromStartToStartPlusRange(void) {
    static const unsigned char data[] = {0xE4};
    UnityPackedVector v = {
        .count = 4, .range = 2.0f, .start = -1.0f, .data = data, .data_size = sizeof(data), .bits = 2
    };
    assert(TestClose(UnityPackedFloat(&v, 0), -1.0f));
    assert(TestClose(UnityPackedFloat(&v, 1), -1.0f / 3.0f));
    assert(TestClose(UnityPackedFloat(&v, 2), 1.0f / 3.0f));
    assert(TestClose(UnityPackedFloat(&v, 3), 1.0f));
    v.bits = 0;
    assert(UnityPackedFloat(&v, 3) == -1.0f);
}

static void TestCompressedColorsAreLittleEndianRgbaWords(void) {
    static const unsigned char data[] = {0x11, 0x22, 0x33, 0x44, 0xAA, 0xBB, 0xCC, 0xDD};
    UnityPackedVector v = {.count = 2, .data = data, .data_size = sizeof(data), .bits = 32};
    unsigned char *colors = UnityUnpackColors(&v, 2);
    assert(colors);
    assert(memcmp(colors, data, sizeof(data)) == 0);
    MemFree(colors);
    assert(UnityUnpackColors(&v, 3) == NULL);
}

static void TestCompressedNormalsRebuildZFromItsSign(void) {
    static const unsigned char xy_data[] = {0x09};
    static const unsigned char sign_data[] = {0x01};
    UnityPackedVector xy = {.count = 4, .range = 0.6f, .data = xy_data, .data_size = sizeof(xy_data), .bits = 1};
    UnityPackedVector signs = {.count = 2, .data = sign_data, .data_size = sizeof(sign_data), .bits = 1};
    float *normals = UnityUnpackNormals(&xy, &signs, 2);
    assert(TestClose(normals[0], 0.6f) && TestClose(normals[1], 0.0f) && TestClose(normals[2], 0.8f));
    assert(TestClose(normals[3], 0.0f) && TestClose(normals[4], 0.6f) && TestClose(normals[5], -0.8f));
    MemFree(normals);
}

static void TestHalfFloatsCoverNormalSubnormalAndInfiniteValues(void) {
    assert(UnityHalfToFloat(TEST_HALF_ONE) == 1.0f);
    assert(UnityHalfToFloat(TEST_HALF_MINUS_TWO) == -2.0f);
    assert(UnityHalfToFloat(TEST_HALF_SMALLEST_SUBNORMAL) == ldexpf(1.0f, TEST_SMALLEST_SUBNORMAL_EXPONENT));
    assert(isinf(UnityHalfToFloat(TEST_HALF_INFINITY)));
}

static void TestStripsBecomeTrianglesWithAlternatingWindingAndNoDegenerates(void) {
    unsigned short indices[] = {0, 1, 2, 3, 3, 4};
    UnityMesh mesh = {.vertex_count = 5, .index_count = 6, .indices = indices};
    UnitySubMesh strip = {.first_index = 0, .index_count = 6, .topology = UNITY_TOPOLOGY_STRIP};
    unsigned short triangles[12];
    assert(BattleArenaStripTriangles(&mesh, &strip, triangles) == 6);
    static const unsigned short expected[] = {0, 1, 2, 2, 1, 3};
    assert(memcmp(triangles, expected, sizeof(expected)) == 0);
}

static void TestWeightedRollsWalkThePoolInOrder(void) {
    BattleArenaPoolLoad();
    assert(battle_arena_pool.count > 1 && battle_arena_pool.total_weight > 0);
    const BattleArenaPoolEntry *first = &battle_arena_pool.entries[0];
    const BattleArenaPoolEntry *second = &battle_arena_pool.entries[1];
    const BattleArenaPoolEntry *last = &battle_arena_pool.entries[battle_arena_pool.count - 1];
    assert(strcmp(BattleArenaPickWeighted(0), first->name) == 0);
    assert(strcmp(BattleArenaPickWeighted(first->weight - 1), first->name) == 0);
    assert(strcmp(BattleArenaPickWeighted(first->weight), second->name) == 0);
    assert(strcmp(BattleArenaPickWeighted(battle_arena_pool.total_weight - 1), last->name) == 0);
    assert(strcmp(BattleArenaPickWeighted(battle_arena_pool.total_weight), BattleArenaDefault()) == 0);
}

static void TestEveryPickHasABakedScene(void) {
    BattleArenaPoolLoad();
    for (int i = 0; i < battle_arena_pool.count; i++)
        assert(FileExists(TextFormat(BATTLE_ARENA_SCENE_PATH, battle_arena_pool.entries[i].name)));
    assert(FileExists(TextFormat(BATTLE_ARENA_SCENE_PATH, BattleArenaDefault())));
}

static void TestNexusEnvironmentsNameTheirArenaWithoutThePrefix(void) {
    assert(strcmp(BattleArenaForEnvironment("env.bg_city_01_pre"), "bg_city_01_pre") == 0);
    assert(strcmp(BattleArenaForEnvironment("bg_cave_01_pre"), "bg_cave_01_pre") == 0);
}

int main(void) {
    SetTraceLogLevel(LOG_ERROR);
    TestPackedValuesReadLeastSignificantBitFirstAcrossBytes();
    TestPackedFloatsSpreadEvenlyFromStartToStartPlusRange();
    TestCompressedColorsAreLittleEndianRgbaWords();
    TestCompressedNormalsRebuildZFromItsSign();
    TestHalfFloatsCoverNormalSubnormalAndInfiniteValues();
    TestStripsBecomeTrianglesWithAlternatingWindingAndNoDegenerates();
    TestWeightedRollsWalkThePoolInOrder();
    TestEveryPickHasABakedScene();
    TestNexusEnvironmentsNameTheirArenaWithoutThePrefix();
    printf("battle arena tests passed\n");
    return 0;
}
