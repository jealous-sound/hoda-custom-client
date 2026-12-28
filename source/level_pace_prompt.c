#define LEVEL_PACE_ACTION_CHOOSE "level_pace_choose"
#define LEVEL_PACE_ACTION_FIELD "pace"
#define LEVEL_PACE_CARD_COUNT 2
#define LEVEL_PACE_TITLE_SIZE 30.0f
#define LEVEL_PACE_NAME_SIZE 26.0f
#define LEVEL_PACE_BODY_SIZE 20.0f
#define LEVEL_PACE_NOTE_SIZE 19.0f
#define LEVEL_PACE_CARD_WIDTH 0.475f
#define LEVEL_PACE_CARD_PADDING 0.9f
#define LEVEL_PACE_TEXT_COLOR ((Color){242, 236, 218, 255})
#define LEVEL_PACE_NOTE_COLOR ((Color){236, 196, 104, 255})
#define LEVEL_PACE_CARD_COLOR ((Color){18, 16, 14, 200})
#define LEVEL_PACE_CARD_SELECTED_COLOR ((Color){62, 46, 22, 235})
#define LEVEL_PACE_BORDER_COLOR ((Color){110, 94, 66, 255})
#define LEVEL_PACE_BORDER_SELECTED_COLOR ((Color){236, 196, 104, 255})

bool ProgressionChooseLevelPace(Player *player, LevelPace pace);

typedef struct {
    LevelPace pace;
    const char *name_key;
    const char *body_key;
} LevelPaceCard;

static const LevelPaceCard LEVEL_PACE_CARDS[LEVEL_PACE_CARD_COUNT] = {
    {LEVEL_PACE_ACCELERATED, "HODA_LEVEL_PACE_ACCELERATED", "HODA_LEVEL_PACE_ACCELERATED_BODY"},
    {LEVEL_PACE_CLASSIC, "HODA_LEVEL_PACE_CLASSIC", "HODA_LEVEL_PACE_CLASSIC_BODY"},
};

typedef struct {
    bool open;
    LevelPace selected;
    Button ok;
} LevelPacePrompt;

void LevelPacePromptInitialize(LevelPacePrompt *prompt) {
    *prompt = (LevelPacePrompt){.selected = LEVEL_PACE_CHOOSING};
    prompt->ok = ButtonLoadText(
        GUI_BTN_GOLD, GUI_BTN_GOLD_ON, LocGet("ENTER_NAME_OK_BUTTON"), GuiFont(FNT_COOL), (Vector2){0.5f, 0.5f}, 0.34f
    );
}

void LevelPacePromptOpen(LevelPacePrompt *prompt) {
    prompt->open = true;
    prompt->selected = LEVEL_PACE_CHOOSING;
}

bool LevelPacePromptIsOpen(const LevelPacePrompt *prompt) {
    return prompt->open;
}

static void LevelPacePromptDrawCard(LevelPacePrompt *prompt, const LevelPaceCard *card, Rectangle rect) {
    bool selected = prompt->selected == card->pace;
    bool hovered = CheckCollisionPointRec(UiMouse(), rect);
    DrawRectangleRec(rect, selected ? LEVEL_PACE_CARD_SELECTED_COLOR : LEVEL_PACE_CARD_COLOR);
    DrawRectangleLinesEx(
        rect, selected ? 3.0f : 2.0f, selected || hovered ? LEVEL_PACE_BORDER_SELECTED_COLOR : LEVEL_PACE_BORDER_COLOR
    );
    Rectangle text = UiRect(rect, 0.5f, 0.5f, LEVEL_PACE_CARD_PADDING, LEVEL_PACE_CARD_PADDING);
    Font name_font = GuiFont(FNT_COOL);
    const char *name = LocGet(card->name_key);
    UiDrawTextCentered(
        name_font,
        name,
        UiRect(text, 0.5f, 0.0f, 1.0f, 0.26f),
        RenownFittedTextSize(name_font, name, text.width, LEVEL_PACE_NAME_SIZE),
        LEVEL_PACE_NOTE_COLOR
    );
    MessagePopupDrawText(
        GuiFont(FNT_MENU),
        LocGet(card->body_key),
        UiRect(text, 0.5f, 1.0f, 1.0f, 0.72f),
        LEVEL_PACE_BODY_SIZE,
        LEVEL_PACE_TEXT_COLOR
    );
    if (hovered && !selected && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        prompt->selected = card->pace;
        GuiSoundPlay(SND_UI_TAB);
    }
}

LevelPace LevelPacePromptDraw(LevelPacePrompt *prompt) {
    if (!prompt->open) return LEVEL_PACE_CHOOSING;
    Rectangle popup = MessagePopupDrawFrame();
    Rectangle content = MessagePopupContent(popup);
    Font title_font = GuiFont(FNT_COOL);
    const char *title = LocGet("HODA_LEVEL_PACE_TITLE");
    UiDrawTextCentered(
        title_font,
        title,
        UiRect(content, 0.5f, 0.0f, 1.0f, 0.16f),
        RenownFittedTextSize(title_font, title, content.width, LEVEL_PACE_TITLE_SIZE),
        LEVEL_PACE_TEXT_COLOR
    );
    Rectangle row = UiRect(content, 0.5f, 0.42f, 1.0f, 0.52f);
    for (int i = 0; i < LEVEL_PACE_CARD_COUNT; i++)
        LevelPacePromptDrawCard(prompt, &LEVEL_PACE_CARDS[i], UiRect(row, (float)i, 0.5f, LEVEL_PACE_CARD_WIDTH, 1.0f));
    MessagePopupDrawText(
        GuiFont(FNT_MENU),
        LocGet("HODA_LEVEL_PACE_NOTE"),
        UiRect(content, 0.5f, 0.83f, 1.0f, 0.12f),
        LEVEL_PACE_NOTE_SIZE,
        LEVEL_PACE_NOTE_COLOR
    );
    bool picked = prompt->selected != LEVEL_PACE_CHOOSING;
    if (!picked || !ButtonDraw(&prompt->ok, MessagePopupOkButton(popup))) return LEVEL_PACE_CHOOSING;
    prompt->open = false;
    return prompt->selected;
}

cJSON *LevelPaceChooseAction(LevelPace pace) {
    cJSON *fields = ServerActionCreate(LEVEL_PACE_ACTION_CHOOSE);
    if (fields) cJSON_AddStringToObject(fields, LEVEL_PACE_ACTION_FIELD, LevelPaceId(pace));
    return fields;
}
