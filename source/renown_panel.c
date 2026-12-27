#define RENOWN_PANEL_TEXT ((Color){235, 232, 220, 255})
#define RENOWN_PANEL_DIM ((Color){182, 178, 168, 255})
#define RENOWN_PANEL_GOLD ((Color){236, 200, 120, 255})
#define RENOWN_PANEL_GREEN ((Color){132, 214, 112, 255})
#define RENOWN_PANEL_LINE ((Color){120, 104, 76, 160})
#define RENOWN_PANEL_SHADE ((Color){0, 0, 0, 130})
#define RENOWN_PANEL_CARD_SHADE ((Color){0, 0, 0, 110})
#define RENOWN_PANEL_SELECTED_SHADE ((Color){60, 46, 20, 170})
#define RENOWN_PANEL_BAR_TOP ((Color){226, 176, 64, 255})
#define RENOWN_PANEL_BAR_BOTTOM ((Color){150, 96, 22, 255})
#define RENOWN_PANEL_PIP_SOURCE_WIDTH 64.0f
#define RENOWN_PANEL_PIP_SOURCE_HEIGHT 32.0f
#define RENOWN_PANEL_WRAPPED_LINES 4
#define RENOWN_PANEL_SHRINK_STEP 0.5f

static Rectangle RenownPanelPlace(Rectangle panel, Rectangle design) {
    return (Rectangle){panel.x + design.x, panel.y + design.y, design.width, design.height};
}

static void RenownPanelTextCentered(Font font, const char *text, Rectangle rect, float size, Color color) {
    UiDrawTextCentered(font, text, rect, RenownFittedTextSize(font, text, rect.width, size), color);
}

static void RenownPanelTextLeft(Font font, const char *text, Rectangle rect, float size, Color color) {
    UiDrawTextLeftMiddle(font, text, rect, RenownFittedTextSize(font, text, rect.width, size), color);
}

static void RenownPanelTextRight(Font font, const char *text, Rectangle rect, float size, Color color) {
    UiDrawTextRight(font, text, rect, RenownFittedTextSize(font, text, rect.width, size), color);
}

static void RenownPanelTextWrapped(Font font, const char *text, Rectangle rect, float size, bool centred, Color color) {
    char lines[RENOWN_PANEL_WRAPPED_LINES + 1][MESSAGE_POPUP_TEXT_CAP];
    int count = 0;
    for (;; size -= RENOWN_PANEL_SHRINK_STEP) {
        count = MessagePopupWrap(font, text, rect.width, size, lines, RENOWN_PANEL_WRAPPED_LINES + 1);
        bool fits = count * size * UI_WRAPPED_LINE_HEIGHT <= rect.height;
        if (fits || size <= RENOWN_PANEL_SHRINK_STEP) break;
    }
    float line_height = size * UI_WRAPPED_LINE_HEIGHT;
    float y = rect.y + (rect.height - count * line_height) * 0.5f;
    for (int i = 0; i < count; i++) {
        Rectangle line = {rect.x, y + i * line_height, rect.width, line_height};
        if (centred)
            RenownPanelTextCentered(font, lines[i], line, size, color);
        else
            RenownPanelTextLeft(font, lines[i], line, size, color);
    }
}

static void RenownPanelDrawBox(Rectangle box, bool selected) {
    DrawRectangleRec(box, selected ? RENOWN_PANEL_SELECTED_SHADE : RENOWN_PANEL_SHADE);
    DrawRectangleLinesEx(box, selected ? 2.0f : 1.0f, selected ? RENOWN_PANEL_GOLD : RENOWN_PANEL_LINE);
}

static void RenownPanelDrawCard(Rectangle card) {
    DrawRectangleRec(card, RENOWN_PANEL_CARD_SHADE);
    DrawRectangleLinesEx(card, 1.0f, RENOWN_PANEL_LINE);
}

static void RenownPanelDrawBar(Rectangle bar, float fraction, const char *label) {
    UiDrawTexture(GuiTex(GUI_MISSION_PROGRESS), bar, WHITE);
    Rectangle fill = UiRect(bar, 0.5f, 0.5f, bar.width * GOALS_BAR_INNER_WIDTH, bar.height * GOALS_BAR_INNER_HEIGHT);
    fill.width *= Clamp(fraction, 0.0f, 1.0f);
    DrawRectangleGradientV(
        (int)fill.x, (int)fill.y, (int)fill.width, (int)fill.height, RENOWN_PANEL_BAR_TOP, RENOWN_PANEL_BAR_BOTTOM
    );
    RenownPanelTextCentered(GuiFont(FNT_MENU), label, bar, 15.0f, WHITE);
}

static void RenownPanelDrawPips(Vector2 at, Vector2 pip_size, int rank, int max_rank, bool preview_next, Color tint) {
    for (int pip = 0; pip < max_rank; pip++) {
        bool lit = pip < rank;
        bool next = preview_next && pip == rank;
        GuiId sheet = lit ? GUI_FORTIFY_TIER_4 : next ? GUI_RENOWN_PIP_NEXT : GUI_FORTIFY_TIER_1;
        Rectangle source = {
            lit ? 0.0f : RENOWN_PANEL_PIP_SOURCE_WIDTH,
            0.0f,
            RENOWN_PANEL_PIP_SOURCE_WIDTH,
            RENOWN_PANEL_PIP_SOURCE_HEIGHT,
        };
        Rectangle target = {at.x + pip * pip_size.x, at.y, pip_size.x, pip_size.y};
        DrawTexturePro(GuiTex(sheet), source, target, (Vector2){0}, 0.0f, tint);
    }
}
