#define main hod_game_main
#include "../source/main.c"
#undef main

#include <assert.h>

static const Rectangle TEST_LIST = {0.0f, 100.0f, 200.0f, 400.0f};
static const Vector2 TEST_INSIDE = {100.0f, 300.0f};
static const Vector2 TEST_OUTSIDE = {600.0f, 300.0f};
static const float TEST_START_OFFSET = 80.0f;
static const float TEST_WOBBLE = DRAG_SCROLL_THRESHOLD * 0.5f;
static const float TEST_SWIPE = DRAG_SCROLL_THRESHOLD * 5.0f;

typedef struct {
    DragScroll drag;
    float offset;
} TestList;

static TestList TestListAt(float offset) {
    return (TestList){.offset = offset};
}

static Vector2 TestMoved(Vector2 from, float dx, float dy) {
    return (Vector2){from.x + dx, from.y + dy};
}

static void TestPress(TestList *list, Vector2 at, bool interactive) {
    ButtonPointer pointer = {.position = at, .pressed = true, .down = true};
    DragScrollTrack(&list->drag, &list->offset, TEST_LIST, interactive, pointer);
}

static void TestHold(TestList *list, Vector2 at) {
    DragScrollTrack(&list->drag, &list->offset, TEST_LIST, true, (ButtonPointer){.position = at, .down = true});
}

static bool TestReleaseStillScrolling(TestList *list, Vector2 at) {
    DragScrollTrack(&list->drag, &list->offset, TEST_LIST, true, (ButtonPointer){.position = at, .released = true});
    bool scrolling = DragScrolling(&list->drag);
    DragScrollTrack(&list->drag, &list->offset, TEST_LIST, true, (ButtonPointer){.position = at});
    assert(!DragScrolling(&list->drag));
    return scrolling;
}

static void TestAnUpwardSwipeScrollsTheListDownByTheSameDistance(void) {
    TestList list = TestListAt(TEST_START_OFFSET);
    TestPress(&list, TEST_INSIDE, true);
    Vector2 up = TestMoved(TEST_INSIDE, 0.0f, -TEST_SWIPE);
    TestHold(&list, up);
    assert(DragScrolling(&list.drag));
    assert(list.offset == TEST_START_OFFSET + TEST_SWIPE);
    assert(TestReleaseStillScrolling(&list, up));
    assert(list.offset == TEST_START_OFFSET + TEST_SWIPE);
}

static void TestADownwardSwipeScrollsBackTowardsTheTop(void) {
    TestList list = TestListAt(TEST_START_OFFSET);
    TestPress(&list, TEST_INSIDE, true);
    TestHold(&list, TestMoved(TEST_INSIDE, 0.0f, TEST_SWIPE));
    assert(list.offset == TEST_START_OFFSET - TEST_SWIPE);
}

static void TestAWobbleUnderTheThresholdStaysATap(void) {
    TestList list = TestListAt(TEST_START_OFFSET);
    TestPress(&list, TEST_INSIDE, true);
    Vector2 wobble = TestMoved(TEST_INSIDE, TEST_WOBBLE, TEST_WOBBLE);
    TestHold(&list, wobble);
    assert(!DragScrolling(&list.drag));
    assert(!TestReleaseStillScrolling(&list, wobble));
    assert(list.offset == TEST_START_OFFSET);
}

static void TestASidewaysDragLeavesTheListForPickingUp(void) {
    TestList list = TestListAt(TEST_START_OFFSET);
    TestPress(&list, TEST_INSIDE, true);
    TestHold(&list, TestMoved(TEST_INSIDE, TEST_SWIPE, TEST_WOBBLE));
    TestHold(&list, TestMoved(TEST_INSIDE, TEST_SWIPE, TEST_SWIPE));
    assert(!DragScrolling(&list.drag));
    assert(list.offset == TEST_START_OFFSET);
}

static void TestAVerticalDragKeepsScrollingWhenItDriftsSideways(void) {
    TestList list = TestListAt(TEST_START_OFFSET);
    TestPress(&list, TEST_INSIDE, true);
    TestHold(&list, TestMoved(TEST_INSIDE, 0.0f, -TEST_SWIPE));
    TestHold(&list, TestMoved(TEST_INSIDE, TEST_SWIPE * 2.0f, -TEST_SWIPE));
    assert(DragScrolling(&list.drag));
    assert(list.offset == TEST_START_OFFSET + TEST_SWIPE);
}

static void TestAPressOutsideTheListDoesNotScrollIt(void) {
    TestList list = TestListAt(TEST_START_OFFSET);
    TestPress(&list, TEST_OUTSIDE, true);
    TestHold(&list, TestMoved(TEST_OUTSIDE, 0.0f, -TEST_SWIPE));
    assert(!DragScrolling(&list.drag));
    assert(list.offset == TEST_START_OFFSET);
}

static void TestABlockedListIgnoresTheDrag(void) {
    TestList list = TestListAt(TEST_START_OFFSET);
    TestPress(&list, TEST_INSIDE, false);
    TestHold(&list, TestMoved(TEST_INSIDE, 0.0f, -TEST_SWIPE));
    assert(!DragScrolling(&list.drag));
    assert(list.offset == TEST_START_OFFSET);
}

static void TestTheNextSwipeStartsFromWhereTheLastOneLeftOff(void) {
    TestList list = TestListAt(TEST_START_OFFSET);
    for (int swipe = 1; swipe <= 2; swipe++) {
        TestPress(&list, TEST_INSIDE, true);
        Vector2 up = TestMoved(TEST_INSIDE, 0.0f, -TEST_SWIPE);
        TestHold(&list, up);
        TestReleaseStillScrolling(&list, up);
        assert(list.offset == TEST_START_OFFSET + TEST_SWIPE * swipe);
    }
}

int main(void) {
    TestAnUpwardSwipeScrollsTheListDownByTheSameDistance();
    TestADownwardSwipeScrollsBackTowardsTheTop();
    TestAWobbleUnderTheThresholdStaysATap();
    TestASidewaysDragLeavesTheListForPickingUp();
    TestAVerticalDragKeepsScrollingWhenItDriftsSideways();
    TestAPressOutsideTheListDoesNotScrollIt();
    TestABlockedListIgnoresTheDrag();
    TestTheNextSwipeStartsFromWhereTheLastOneLeftOff();
    printf("drag scroll tests passed\n");
    return 0;
}
