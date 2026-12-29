#define MESSAGE_POPUP_TEXT_CAP 256
#define MESSAGE_POPUP_LINES 8
#define MESSAGE_POPUP_HEIGHT 0.625f
#define MESSAGE_POPUP_ASPECT 2.13f
#define MESSAGE_POPUP_COMPACT_SCALE 0.8f
#define MESSAGE_POPUP_BACK_BAR_Y (-0.09f)
#define MESSAGE_POPUP_BACK_BAR_HEIGHT 0.2f
#define MESSAGE_POPUP_BACK_HEIGHT 0.76f
#define MESSAGE_POPUP_BACK_ASPECT (75.0f / 58.0f)

#define MESSAGE_POPUP_SPACING 1.0f
#define MESSAGE_POPUP_LINE_SPACING 1.25f
#define MESSAGE_POPUP_TITLE_SIZE 30.0f
#define MESSAGE_POPUP_MESSAGE_SIZE 22.0f
#define MESSAGE_POPUP_PRICE_LABEL_SIZE 22.0f
#define MESSAGE_POPUP_PRICE_AMOUNT_SIZE 26.0f
#define MESSAGE_POPUP_PRICE_LABEL_GAP 12.0f
#define MESSAGE_POPUP_PRICE_ICON_GAP 10.0f
#define MESSAGE_POPUP_MINIMUM_FIT_SIZE 10.0f
#define MESSAGE_POPUP_FIT_STEP 1.0f
#define MESSAGE_POPUP_TEXT_COLOR ((Color){242, 236, 218, 255})
#define MESSAGE_POPUP_FADE_TIME 0.3f

static UiFadeIn message_popup_fade;

static float
MessagePopupRichRun(Font font, const char *line, Vector2 at, float size, Color base, Color *color, bool draw) {
    float x = 0.0f;
    for (const char *c = line;;) {
        HeroesRichToken token = HeroesRichNextToken(c, base);
        if (token.kind == HEROES_RICH_END) break;
        if (token.kind == HEROES_RICH_COLOR_OPEN) *color = token.color;
        if (token.kind == HEROES_RICH_COLOR_CLOSE) *color = base;
        if (token.kind == HEROES_RICH_SPACE || token.kind == HEROES_RICH_TEXT) {
            char piece[MESSAGE_POPUP_TEXT_CAP];
            snprintf(piece, sizeof(piece), "%.*s", token.bytes, c);
            if (draw) DrawTextEx(font, piece, (Vector2){at.x + x, at.y}, size, MESSAGE_POPUP_SPACING, *color);
            x += MeasureTextEx(font, piece, size, MESSAGE_POPUP_SPACING).x + MESSAGE_POPUP_SPACING;
        }
        c += token.bytes;
    }
    return x > 0.0f ? x - MESSAGE_POPUP_SPACING : 0.0f;
}

static float MessagePopupRichWidth(Font font, const char *line, float size) {
    Color unused = WHITE;
    return MessagePopupRichRun(font, line, (Vector2){0.0f, 0.0f}, size, WHITE, &unused, false);
}

static void
MessagePopupDrawLine(Font font, const char *line, Rectangle rect, float y, float size, Color base, Color *color) {
    float width = MessagePopupRichWidth(font, line, size);
    MessagePopupRichRun(font, line, (Vector2){rect.x + (rect.width - width) * 0.5f, y}, size, base, color, true);
}

static int
MessagePopupWrap(Font font, const char *text, float width, float size, char lines[][MESSAGE_POPUP_TEXT_CAP], int cap) {
    int count = 0, used = 0;
    bool spaced = false;
    char line[MESSAGE_POPUP_TEXT_CAP] = "";
    for (const char *c = text;;) {
        bool hard_break = c[0] == '\n' || (c[0] == '\\' && c[1] == 'n');
        if (c[0] == '\0' || hard_break) {
            if (count < cap) StrCopy(lines[count++], MESSAGE_POPUP_TEXT_CAP, line);
            line[0] = '\0';
            used = 0;
            spaced = false;
            if (c[0] == '\0') break;
            c += c[0] == '\n' ? 1 : 2;
            continue;
        }
        if (c[0] == ' ') {
            spaced = true;
            c++;
            continue;
        }
        const char *end = UiBreakUnitEnd(c);
        char candidate[MESSAGE_POPUP_TEXT_CAP];
        snprintf(candidate, sizeof(candidate), "%s%s%.*s", line, used && spaced ? " " : "", (int)(end - c), c);
        if (used && MessagePopupRichWidth(font, candidate, size) > width) {
            if (count < cap) StrCopy(lines[count++], MESSAGE_POPUP_TEXT_CAP, line);
            snprintf(candidate, sizeof(candidate), "%.*s", (int)(end - c), c);
        }
        StrCopy(line, sizeof(line), candidate);
        used = 1;
        spaced = false;
        c = end;
    }
    return count;
}

static float MessagePopupFitSize(Font font, const char *text, Rectangle box, float size) {
    char lines[MESSAGE_POPUP_LINES][MESSAGE_POPUP_TEXT_CAP];
    while (size > MESSAGE_POPUP_MINIMUM_FIT_SIZE) {
        int count = MessagePopupWrap(font, text, box.width, size, lines, MESSAGE_POPUP_LINES);
        if (count < MESSAGE_POPUP_LINES && count * size * MESSAGE_POPUP_LINE_SPACING <= box.height) break;
        size -= MESSAGE_POPUP_FIT_STEP;
    }
    return size;
}

static void MessagePopupDrawText(Font font, const char *text, Rectangle rect, float size, Color color) {
    char lines[MESSAGE_POPUP_LINES][MESSAGE_POPUP_TEXT_CAP];
    int count = MessagePopupWrap(font, text, rect.width, size, lines, MESSAGE_POPUP_LINES);
    float line_h = size * MESSAGE_POPUP_LINE_SPACING;
    float y = rect.y + (rect.height - count * line_h) * 0.5f;
    Color current = color;
    for (int i = 0; i < count; i++) MessagePopupDrawLine(font, lines[i], rect, y + i * line_h, size, color, &current);
}

static void MessagePopupDrawPrice(Rectangle currency, const char *label, GuiId icon, int amount, Color amount_color) {
    float middle = currency.y + currency.height * 0.5f;
    UiDrawTextRight(
        GuiFont(FNT_MENU),
        label,
        (Rectangle){0.0f, middle, currency.x - MESSAGE_POPUP_PRICE_LABEL_GAP, 0.0f},
        MESSAGE_POPUP_PRICE_LABEL_SIZE,
        WHITE
    );
    UiDrawTexture(GuiTex(GUI_REWARD_BRUSH), currency, WHITE);
    Rectangle coin = UiRect(currency, 0.9f, 0.4f, currency.height * 0.9f, currency.height * 0.9f);
    UiDrawTexture(GuiTex(icon), coin, WHITE);
    UiDrawTextRight(
        GuiFont(FNT_COOL),
        TextFormat("%d", amount),
        (Rectangle){0.0f, middle, coin.x - MESSAGE_POPUP_PRICE_ICON_GAP, 0.0f},
        MESSAGE_POPUP_PRICE_AMOUNT_SIZE,
        amount_color
    );
}

static void MessagePopupFadeIn(void) {
    UiFadeInBegin(&message_popup_fade, MESSAGE_POPUP_FADE_TIME);
}

static void MessagePopupDrawScrim(void) {
    MessagePopupFadeIn();
    DrawRectangle(0, 0, (int)UiWidth() + 1, (int)UiHeight() + 1, (Color){0, 0, 0, 150});
}

static Rectangle MessagePopupRectShaped(float scale, float aspect) {
    float height = UI_DESIGN_H * MESSAGE_POPUP_HEIGHT * scale;
    float width = fminf(height * aspect, UiFullScaleWidth());
    return (Rectangle){(UiWidth() - width) * 0.5f, (UiHeight() - height) * 0.5f, width, height};
}

static Rectangle MessagePopupRectScaled(float scale) {
    return MessagePopupRectShaped(scale, MESSAGE_POPUP_ASPECT);
}

static Rectangle MessagePopupRect(void) {
    return MessagePopupRectScaled(1.0f);
}

static Rectangle MessagePopupCompactRect(void) {
    return MessagePopupRectScaled(MESSAGE_POPUP_COMPACT_SCALE);
}

static Rectangle MessagePopupChoiceRow(Rectangle popup) {
    return UiRect(UiRect(popup, 0.0f, 0.9f, 1.0f, 0.187f), 0.5f, 0.5f, 0.56f, 0.8f);
}

static Rectangle MessagePopupOkButton(Rectangle popup) {
    return UiRect(UiRect(popup, 0.0f, 0.9f, 1.0f, 0.187f), 0.5f, 0.5f, 0.28f, 0.8f);
}

static Rectangle MessagePopupBackButton(Rectangle popup) {
    Rectangle bar = UiRect(popup, 0.5f, MESSAGE_POPUP_BACK_BAR_Y, 1.0f, MESSAGE_POPUP_BACK_BAR_HEIGHT);
    float height = bar.height * MESSAGE_POPUP_BACK_HEIGHT;
    return UiRect(bar, 0.0f, 0.5f, height * MESSAGE_POPUP_BACK_ASPECT, height);
}

static Rectangle MessagePopupContent(Rectangle popup) {
    return UiRect(popup, 0.5f, 0.5f, 0.8f, 0.8f);
}

static Rectangle MessagePopupDrawFrameAt(Texture2D frame, Rectangle popup) {
    MessagePopupDrawScrim();
    UiDrawTexture(frame, popup, WHITE);
    return popup;
}

static Rectangle MessagePopupDrawFrameWith(Texture2D frame) {
    return MessagePopupDrawFrameAt(frame, MessagePopupRect());
}

static Rectangle MessagePopupDrawFrame(void) {
    return MessagePopupDrawFrameWith(GuiTex(GUI_STORE_OVERLAY));
}

static Rectangle MessagePopupDrawMessageAt(
    Rectangle popup, Texture2D frame, Font title_font, Font body_font, const char *title, const char *message
) {
    MessagePopupDrawFrameAt(frame, popup);
    Rectangle content = MessagePopupContent(popup);
    UiDrawTextCentered(
        title_font, title, UiRect(content, 0.5f, 0.0f, 1.0f, 0.22f), MESSAGE_POPUP_TITLE_SIZE, MESSAGE_POPUP_TEXT_COLOR
    );
    MessagePopupDrawText(
        body_font,
        message,
        UiRect(content, 0.5f, 0.55f, 1.0f, 0.6f),
        MESSAGE_POPUP_MESSAGE_SIZE,
        MESSAGE_POPUP_TEXT_COLOR
    );
    return popup;
}

static Rectangle
MessagePopupDrawMessage(Texture2D frame, Font title_font, Font body_font, const char *title, const char *message) {
    return MessagePopupDrawMessageAt(MessagePopupRect(), frame, title_font, body_font, title, message);
}

static Rectangle MessagePopupDrawCompactMessage(
    Texture2D frame, Font title_font, Font body_font, const char *title, const char *message
) {
    return MessagePopupDrawMessageAt(MessagePopupCompactRect(), frame, title_font, body_font, title, message);
}

static bool MessagePopupDrawAlert(
    Texture2D frame, Font title_font, Font body_font, const char *title, const char *message, Button *button
) {
    Rectangle popup = MessagePopupDrawMessage(frame, title_font, body_font, title, message);
    bool pressed = ButtonDraw(button, MessagePopupOkButton(popup));
    return pressed || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
}

typedef enum {
    MESSAGE_POPUP_CHOICE_NONE,
    MESSAGE_POPUP_CHOICE_DECLINE,
    MESSAGE_POPUP_CHOICE_ACCEPT,
} MessagePopupChoice;

static MessagePopupChoice MessagePopupDrawChoice(
    Texture2D frame,
    Font title_font,
    Font body_font,
    const char *title,
    const char *message,
    Button *decline,
    Button *accept
) {
    Rectangle popup = MessagePopupDrawMessage(frame, title_font, body_font, title, message);
    Rectangle row = MessagePopupChoiceRow(popup);
    bool declined = ButtonDraw(decline, UiRect(row, 0.0f, 0.0f, 0.5f, 1.0f));
    bool accepted = ButtonDraw(accept, UiRect(row, 1.0f, 0.0f, 0.5f, 1.0f));
    if (accepted || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) return MESSAGE_POPUP_CHOICE_ACCEPT;
    return declined ? MESSAGE_POPUP_CHOICE_DECLINE : MESSAGE_POPUP_CHOICE_NONE;
}
