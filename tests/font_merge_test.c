#define main hod_game_main
#include "../source/main.c"
#undef main

#include <assert.h>

#define TEST_HEAD_AT 64
#define TEST_HHEA_AT 128
#define TEST_FONT_BYTES 192
#define TEST_UNITS_PER_EM 1000
#define TEST_TEXT_SIZE 40

static void TestWrite16(unsigned char *at, int value) {
    at[0] = (unsigned char)(value >> 8);
    at[1] = (unsigned char)value;
}

static void TestWriteTable(unsigned char *record, const char *tag, int offset) {
    memcpy(record, tag, 4);
    TestWrite16(record + 10, offset);
}

static FontFile TestFont(unsigned char data[TEST_FONT_BYTES], int ascent, int descent) {
    memset(data, 0, TEST_FONT_BYTES);
    TestWrite16(data + 4, 2);
    TestWriteTable(data + FONT_MERGE_OFFSET_TABLE_BYTES, "head", TEST_HEAD_AT);
    TestWriteTable(data + FONT_MERGE_OFFSET_TABLE_BYTES + FONT_MERGE_TABLE_RECORD_BYTES, "hhea", TEST_HHEA_AT);
    TestWrite16(data + TEST_HEAD_AT + FONT_MERGE_UNITS_PER_EM_AT, TEST_UNITS_PER_EM);
    TestWrite16(data + TEST_HHEA_AT + FONT_MERGE_ASCENT_AT, ascent);
    TestWrite16(data + TEST_HHEA_AT + FONT_MERGE_DESCENT_AT, descent);
    return (FontFile){.data = data, .size = TEST_FONT_BYTES};
}

static void TestATallerFontIsDrawnLargerOnTheSameBaseline(void) {
    unsigned char game_data[TEST_FONT_BYTES], tall_data[TEST_FONT_BYTES];
    FontFile game = TestFont(game_data, 800, -200), tall = TestFont(tall_data, 1200, -300);
    FontFit fit = FontFitToPrimary(&game, &tall, TEST_TEXT_SIZE);
    assert(fit.size == TEST_TEXT_SIZE * 3 / 2);
    assert(TEST_TEXT_SIZE * 8 / 10 == fit.size * 8 / 10 + fit.drop);
}

static void TestTheGameFontKeepsItsSize(void) {
    unsigned char data[TEST_FONT_BYTES];
    FontFile game = TestFont(data, 800, -200);
    FontFit fit = FontFitToPrimary(&game, &game, TEST_TEXT_SIZE);
    assert(fit.size == TEST_TEXT_SIZE && fit.drop == 0);
}

static void TestAFontWithoutMeasuresKeepsTheAskedSize(void) {
    unsigned char game_data[TEST_FONT_BYTES], bare_data[TEST_FONT_BYTES] = {0};
    FontFile game = TestFont(game_data, 800, -200), bare = {.data = bare_data, .size = TEST_FONT_BYTES};
    FontFit fit = FontFitToPrimary(&game, &bare, TEST_TEXT_SIZE);
    assert(fit.size == TEST_TEXT_SIZE && fit.drop == 0);
}

static void TestALetterDrawnByTheSystemStandsOnTheBaseline(void) {
    const unsigned char coverage[] = {0, 0, 0, 0, 10, 20, 30, 40, 50, 60};
    PlatformGlyph drawn = {.first_pixel = 4, .width = 3, .height = 2, .left = 1, .above_baseline = 9, .advance = 20};
    GlyphInfo glyph = FontSystemGlyph(0x9519, &drawn, coverage, 32);
    assert(glyph.value == 0x9519 && glyph.offsetX == 1 && glyph.offsetY == 32 - 9 && glyph.advanceX == 20);
    assert(glyph.image.width == 3 && glyph.image.height == 2);
    assert(!memcmp(glyph.image.data, coverage + 4, 6));
    UnloadImage(glyph.image);
}

static void TestLettersWithoutAnyFontGoBackToTheGameFont(void) {
    int owners[] = {FONT_MERGE_PRIMARY_OWNER, FONT_MERGE_UNOWNED, 1};
    FontLeaveToPrimary(owners, 3, 1);
    assert(owners[0] == FONT_MERGE_PRIMARY_OWNER && owners[1] == FONT_MERGE_PRIMARY_OWNER && owners[2] == 1);
}

int main(void) {
    SetTraceLogLevel(LOG_ERROR);
    TestATallerFontIsDrawnLargerOnTheSameBaseline();
    TestTheGameFontKeepsItsSize();
    TestAFontWithoutMeasuresKeepsTheAskedSize();
    TestALetterDrawnByTheSystemStandsOnTheBaseline();
    TestLettersWithoutAnyFontGoBackToTheGameFont();
    printf("font merge tests passed\n");
    return 0;
}
