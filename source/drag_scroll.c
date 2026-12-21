#define DRAG_SCROLL_THRESHOLD 12.0f

typedef enum { DRAG_SCROLL_IDLE, DRAG_SCROLL_UNDECIDED, DRAG_SCROLL_VERTICAL, DRAG_SCROLL_SIDEWAYS } DragScrollPhase;

typedef struct {
    DragScrollPhase phase;
    Vector2 press;
    float press_offset;
} DragScroll;

static DragScrollPhase DragScrollDirection(Vector2 press, Vector2 now) {
    if (Vector2Distance(press, now) < DRAG_SCROLL_THRESHOLD) return DRAG_SCROLL_UNDECIDED;
    return fabsf(now.y - press.y) > fabsf(now.x - press.x) ? DRAG_SCROLL_VERTICAL : DRAG_SCROLL_SIDEWAYS;
}

void DragScrollTrack(DragScroll *drag, float *offset, Rectangle view, bool interactive, ButtonPointer pointer) {
    if (!interactive) {
        drag->phase = DRAG_SCROLL_IDLE;
        return;
    }
    if (pointer.pressed && CheckCollisionPointRec(pointer.position, view))
        *drag = (DragScroll){DRAG_SCROLL_UNDECIDED, pointer.position, *offset};
    if (drag->phase == DRAG_SCROLL_UNDECIDED) drag->phase = DragScrollDirection(drag->press, pointer.position);
    if (drag->phase == DRAG_SCROLL_VERTICAL) *offset = drag->press_offset - (pointer.position.y - drag->press.y);
    if (!pointer.down && !pointer.released) drag->phase = DRAG_SCROLL_IDLE;
}

void DragScrollUpdate(DragScroll *drag, float *offset, Rectangle view, bool interactive) {
    DragScrollTrack(drag, offset, view, interactive, ButtonPointerNow());
}

bool DragScrolling(const DragScroll *drag) {
    return drag->phase == DRAG_SCROLL_VERTICAL;
}
