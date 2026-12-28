#define SQUAD_TABS_DRAG_THRESHOLD 10.0f
#define SQUAD_TABS_ARROW_ZONE 0.34f
#define SQUAD_TABS_ARROW_HEIGHT 0.42f
#define SQUAD_TABS_ARROW_SHADE ((Color){0, 0, 0, 205})

typedef struct {
    int followed_squad;
    float scroll;
    float drag_start, scroll_start;
    bool dragging, dragged;
} SquadTabs;

typedef struct {
    Rectangle view;
    float tab_width, stride, number_size;
} SquadTabsLayout;

void SquadTabsFollowCurrent(SquadTabs *tabs) {
    *tabs = (SquadTabs){.followed_squad = -1, .scroll = tabs->scroll};
}

static float SquadTabsMaxScroll(const SquadTabsLayout *layout) {
    float content = layout->tab_width + (PLAYER_MAX_SQUADS - 1) * layout->stride;
    return fmaxf(content - layout->view.width, 0.0f);
}

static float SquadTabsClampScroll(const SquadTabsLayout *layout, float scroll) {
    return fminf(fmaxf(scroll, 0.0f), SquadTabsMaxScroll(layout));
}

static float SquadTabsScrollShowing(const SquadTabsLayout *layout, float scroll, int squad) {
    float zone = layout->tab_width * SQUAD_TABS_ARROW_ZONE;
    float first = squad * layout->stride - zone;
    float last = squad * layout->stride + layout->tab_width + zone - layout->view.width;
    return SquadTabsClampScroll(layout, fmaxf(fminf(scroll, first), last));
}

static float SquadTabsPage(const SquadTabsLayout *layout, float scroll, int direction) {
    int tabs_per_page = (int)(layout->view.width / layout->stride + 0.5f);
    return SquadTabsClampScroll(layout, scroll + direction * tabs_per_page * layout->stride);
}

static Rectangle SquadTabsArrowZone(const SquadTabsLayout *layout, float scroll, int direction) {
    bool more = direction < 0 ? scroll > 0.5f : scroll < SquadTabsMaxScroll(layout) - 0.5f;
    if (!more) return (Rectangle){0};
    float width = layout->tab_width * SQUAD_TABS_ARROW_ZONE;
    float x = direction < 0 ? layout->view.x : layout->view.x + layout->view.width - width;
    return (Rectangle){x, layout->view.y, width, layout->view.height};
}

static void SquadTabsDrawArrow(Rectangle zone, int direction, bool hovered) {
    if (zone.width <= 0.0f) return;
    Color clear = Fade(SQUAD_TABS_ARROW_SHADE, 0.0f), shade = SQUAD_TABS_ARROW_SHADE;
    Color left = direction < 0 ? shade : clear, right = direction < 0 ? clear : shade;
    DrawRectangleGradientEx(zone, left, left, right, right);
    Texture2D arrow = GuiTex(hovered ? GUI_GUILD_ARROW_ON : GUI_GUILD_ARROW);
    float height = zone.height * SQUAD_TABS_ARROW_HEIGHT;
    float width = fminf(height * (float)arrow.width / (float)arrow.height, zone.width);
    Rectangle source = {0.0f, 0.0f, (float)arrow.width * direction, (float)arrow.height};
    DrawTexturePro(arrow, source, UiRect(zone, 0.5f, 0.5f, width, height), (Vector2){0}, 0.0f, WHITE);
}

static void SquadTabsDrawTab(const SquadTabsLayout *layout, int squad, bool active, Rectangle rect) {
    SquadBadgeDrawTab(squad, active, rect);
    UiDrawTextCentered(GuiFont(FNT_MENU), TextFormat("%d", squad + 1), rect, layout->number_size, WHITE);
}

int SquadTabsDraw(SquadTabs *tabs, const SquadTabsLayout *layout, int current_squad, bool interactive) {
    Rectangle view = layout->view;
    Vector2 mouse = UiMouse();
    bool over = interactive && CheckCollisionPointRec(mouse, view);
    if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        tabs->dragging = true;
        tabs->dragged = false;
        tabs->drag_start = mouse.x;
        tabs->scroll_start = tabs->scroll;
    }
    if (tabs->dragging) {
        float moved = mouse.x - tabs->drag_start;
        if (fabsf(moved) > SQUAD_TABS_DRAG_THRESHOLD) tabs->dragged = true;
        if (tabs->dragged) tabs->scroll = tabs->scroll_start - moved;
    }
    if (over) tabs->scroll -= GetMouseWheelMove() * layout->stride;
    tabs->scroll = SquadTabsClampScroll(layout, tabs->scroll);
    if (tabs->followed_squad != current_squad) {
        tabs->followed_squad = current_squad;
        tabs->scroll = SquadTabsScrollShowing(layout, tabs->scroll, current_squad);
    }

    bool released = interactive && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    bool tapped = released && tabs->dragging && !tabs->dragged && over;
    float scroll = tabs->scroll;
    Rectangle back = SquadTabsArrowZone(layout, scroll, -1), forward = SquadTabsArrowZone(layout, scroll, 1);
    bool over_back = over && CheckCollisionPointRec(mouse, back);
    bool over_forward = over && CheckCollisionPointRec(mouse, forward);

    int requested = -1;
    float ui = UiScale();
    BeginScissorMode((int)(view.x * ui), (int)(view.y * ui), (int)(view.width * ui), (int)(view.height * ui));
    for (int squad = 0; squad < PLAYER_MAX_SQUADS; squad++) {
        Rectangle rect = {view.x + squad * layout->stride - scroll, view.y, layout->tab_width, view.height};
        bool active = squad == current_squad;
        SquadTabsDrawTab(layout, squad, active, rect);
        if (tapped && !active && !over_back && !over_forward && CheckCollisionPointRec(mouse, rect)) requested = squad;
    }
    SquadTabsDrawArrow(back, -1, over_back);
    SquadTabsDrawArrow(forward, 1, over_forward);
    EndScissorMode();

    if (tapped && (over_back || over_forward)) {
        GuiClickSoundPlay();
        tabs->scroll = SquadTabsPage(layout, scroll, over_back ? -1 : 1);
    }
    if (released || !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) tabs->dragging = false;
    return requested;
}
