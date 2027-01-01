
bool ProgressionSave(const Player *player);
bool ProgressionNeedsServer(void);
bool ProgressionAdoptServerProfile(Player *player, const cJSON *response);
Color GearRarityColor(int rarity);
void GearDrawTile(const GearDef *def, Rectangle r, bool selected);

#define STORE_PACK_COUNT 4
#define STORE_PACK_CAPACITY 72
#define STORE_MAX_RESULTS 10
#define STORE_MAX_PACK_BONUSES (STORE_MAX_RESULTS + 1)
#define STORE_PACK_BONUS_POSITIONS 3

typedef struct {
    bool rune;
    int def;
} StorePackBonus;
#define STORE_GEM_SKU_COUNT 7
#define STORE_PACK_BULLET_MAX 4
#define STORE_VOUCHER_BULLETS 2
#define STORE_VOUCHER_WIN_DROP_PCT 5
#define STORE_RUNE_PACK_SLOTS 3
#define STORE_RUNE_SLOT_FAMILIES 8
#define STORE_POOL_TAG_CAPACITY 16
#define STORE_ROTATION_GROUP_CAPACITY 16
#define STORE_UNIQUE_HERO_REROLLS 32
#define STORE_LEGENDARY_STAR_MIN 1
#define STORE_LEGENDARY_STAR_MAX 3
#define STORE_STAR_GUARANTEE_LOWEST_STARS 2
#define STORE_DEFAULT_POOL_EXCLUDED_TAG "WISP"
#define STORE_NEVER_SOLD_TAG "BANNER"
#define STORE_HERO_REWARD_POOL_FIELD "reward_pool"
#define STORE_DEFAULT_REWARD_POOL ""
#define STORE_WEIGHT_TOTAL 10000
#define STORE_MAX_ITEM_RESULTS                                                                                         \
    (GEAR_PACK_MAX_ROLLS > STORE_RUNE_PACK_SLOTS ? GEAR_PACK_MAX_ROLLS : STORE_RUNE_PACK_SLOTS)
#define STORE_PACK_UNAVAILABLE (-1LL)
#define STORE_PACK_ALWAYS 0LL
#define STORE_SECONDS_PER_DAY 86400LL
#define STORE_BULLET_DISPLAY_SECONDS 3.0f
#define STORE_BULLET_FADE_SECONDS 1.0f
#define STORE_BULLET_CYCLE_SECONDS 5.0f
#define STORE_DIALOG_TEXT_CAPACITY 512
#define STORE_PURCHASE_ROUTE "store/purchases"
#define STORE_NO_SERVER_PURCHASE (-1)
#define STORE_NO_GLOWING_PACK (-1)
#define STORE_DIALOG_TEXT_SIZE 26.0f
#define STORE_GEM_CONFIRM_ASPECT 1.56f
#define STORE_PLATE_TOP 76.0f
#define STORE_PLATE_HEIGHT 633.0f
#define STORE_PLATE_ASPECT 1.482f
#define STORE_CELL_ASPECT 0.582f
#define STORE_SCROLL_STEP_OF_LIST 0.7645f
#define STORE_ARROW_ASPECT 0.928f

static const Rectangle STORE_CELL_HEADER = {0.0244f, 0.0229f, 0.9385f, 0.1013f};
static const Rectangle STORE_CELL_CARD = {0.0393f, 0.1468f, 0.9193f, 0.661f};
static const Rectangle STORE_CELL_ICON = {0.0993f, 0.1918f, 0.7989f, 0.464f};
static const Rectangle STORE_CELL_INFO = {0.7817f, 0.1541f, 0.16f, 0.0935f};
static const Rectangle STORE_CELL_BULLET = {0.06f, 0.705f, 0.88f, 0.06f};
static const Rectangle STORE_CELL_BUY = {0.0244f, 0.8219f, 0.953f, 0.1013f};
static const Rectangle STORE_CELL_TAP_AREA = {0.0f, 0.0f, 1.0f, 0.81f};
static const Rectangle STORE_CELL_TIMER = {0.2f, 0.135f, 0.6f, 0.065f};
static const Rectangle STORE_GEM_CARD = {0.5f, 0.0f, 0.9f, 0.75f};
static const Rectangle STORE_GEM_ICON = {0.5f, 0.19f, 0.85f, 0.7f};
static const Rectangle STORE_GEM_QUANTITY = {0.26f, 1.05f, 0.35f, 0.27f};
static const Rectangle STORE_GEM_COIN = {0.64f, 0.94f, 0.15f, 0.15f};
static const Rectangle STORE_GEM_BUY = {0.0f, 1.27f, 1.0f, 0.22f};
static const Rectangle STORE_GEM_BANNER = {0.5f, 0.73f, 0.85f, 0.28f};
static const Rectangle STORE_GEM_QUEST_INFO = {0.64f, 1.39f, 1.0f, 0.44f};
static const Rectangle STORE_PROCESSING_PAYMENT_ICON = {0.35f, 0.038f, 0.04f, 0.0855f};
static const Rectangle STORE_GEM_PAYMENT_SPINNER = {0.4f, 0.16f, 0.2f, 0.36f};
static const Rectangle STORE_GEM_PAYMENT_TITLE = {0.08f, 0.54f, 0.84f, 0.17f};
static const Rectangle STORE_GEM_PAYMENT_SUMMARY = {0.08f, 0.71f, 0.84f, 0.14f};
static const Rectangle STORE_GEM_CONGRATS_TITLE = {0.0f, 0.0f, 1.0f, 0.18f};
static const Rectangle STORE_GEM_CONGRATS_REWARD = {0.0f, 0.22f, 1.0f, 0.36f};
static const Rectangle STORE_GEM_CONGRATS_MESSAGE = {0.0f, 0.6f, 1.0f, 0.17f};
#define STORE_TIMER_BANNER_COLOR ((Color){176, 28, 24, 255})
#define STORE_INFO_PADDING 7.0f
#define STORE_INFO_FRAME_BEVEL 14.0f
#define STORE_INFO_TEXT_SIZE 16.0f
#define STORE_INFO_MIN_TEXT_SIZE 10.0f
#define STORE_INFO_FIT_STEP 0.5f
#define STORE_INFO_LINES 8
#define STORE_INFO_LINE_OF_TEXT 1.2f
#define STORE_INFO_GAP_OF_TEXT 0.5f
#define STORE_INFO_ROW_OF_TEXT 1.35f
#define STORE_INFO_ICON_OF_TEXT 1.1f
#define STORE_INFO_ICON_GAP_OF_TEXT 0.4f
#define STORE_INFO_BAR_OF_TEXT 0.6f
#define STORE_INFO_NOTE_OF_TEXT 0.85f
#define STORE_INFO_TEXT_COLOR ((Color){236, 232, 220, 255})
#define STORE_INFO_HEADING_COLOR ((Color){236, 206, 140, 255})
#define STORE_INFO_NOTE_COLOR ((Color){178, 172, 158, 255})
#define STORE_INFO_ICON_CLEARANCE 3.0f
#define STORE_DROP_RARITY_SLOTS (RUNE_PRESTIGE_RARITY + 1)
#define STORE_GOLD_FRAME_TINT ((Color){255, 214, 128, 255})
#define STORE_GOLD_FRAME_SHINE ((Color){150, 92, 0, 255})
#define STORE_PITY_FILL_TINT ((Color){72, 200, 64, 255})
#define STORE_PITY_TRACK_EDGE ((Color){118, 110, 94, 255})
#define STORE_PITY_TRACK_EDGE_WIDTH 1.0f
#define STORE_ODDS_PERCENT_PER_WEIGHT 100
#define STORE_ODDS_TEXT_CAPACITY 32
#define STORE_SCROLL_LINE_GAP 4.0f

typedef enum {
    STORE_TILE_FEATURED,
    STORE_TILE_HEROES,
    STORE_TILE_ITEMS,
    STORE_TILE_GEMS,
    STORE_TILE_VAULT,
    STORE_TILE_COUNT,
} StoreTile;

static const Rectangle STORE_LANDING_TILES[STORE_TILE_COUNT] = {
    [STORE_TILE_FEATURED] = {0.064f, 0.039f, 0.347f, 0.922f},
    [STORE_TILE_HEROES] = {0.426f, 0.039f, 0.245f, 0.429f},
    [STORE_TILE_ITEMS] = {0.698f, 0.039f, 0.245f, 0.429f},
    [STORE_TILE_GEMS] = {0.426f, 0.532f, 0.245f, 0.429f},
    [STORE_TILE_VAULT] = {0.698f, 0.532f, 0.245f, 0.429f},
};
#define STORE_TILE_ART_INSET_X 0.05f
#define STORE_TILE_ART_HEIGHT 0.76f
#define STORE_TILE_LABEL_HEIGHT 28.0f
#define STORE_TILE_LABEL_BOTTOM_OF_FEATURED_TILE 0.065f
#define STORE_TILE_LABEL_BOTTOM_OF_SQUARE_TILE 0.032f
#define STORE_TILE_LABEL_SIZE 26.0f
#define STORE_FEATURED_FRAME_TINT ((Color){255, 196, 92, 255})
#define STORE_TILE_LABEL_INSET_X 0.105f
#define STORE_5X_FEATURED_FRAME_OPENING                                                                                \
    ((Rectangle){29.0f / 512.0f, 55.0f / 1024.0f, 455.0f / 512.0f, 833.0f / 1024.0f})
#define STORE_5X_FEATURED_FRAME_LABEL_BAR_CENTRE (954.0f / 1024.0f)
#define STORE_5X_FEATURED_ART_ABOVE_LETTERING (940.0f / 1024.0f)

typedef struct {
    Rectangle art;
    Rectangle label;
} StoreTileLayout;

#define STORE_REVEAL_SECONDS_BETWEEN_ITEMS 0.5f
#define STORE_REVEAL_BURST_SCALE 2.4f
#define STORE_REVEAL_NOT_STARTED (-1.0f)
#define STORE_TOME_ICON_NAME "tex.Ico_Gear_TomeOfAscension"
#define STORE_REVEAL_MIN_VISIBLE_SCALE 0.02f
#define STORE_REVEAL_CARD_WIDTH 140.0f
#define STORE_REVEAL_CARD_GAP 12.0f
#define STORE_REVEAL_CARD_ASPECT 0.985f
#define STORE_REVEAL_LEFT 256.0f
#define STORE_REVEAL_AREA_WIDTH 780.0f
#define STORE_REVEAL_CENTER_Y 383.0f
#define STORE_REVEAL_AGAIN_RECT ((Rectangle){520.0f, 606.0f, 259.0f, 58.0f})
#define STORE_REVEAL_DONE_RECT ((Rectangle){789.0f, 606.0f, 259.0f, 58.0f})
#define STORE_HEADER_TEXT_OF_CELL 0.052f
#define STORE_BULLET_TEXT_OF_CELL 0.04f
#define STORE_BULLET_ICON_GAP_OF_ICON 0.3f
#define STORE_PRICE_TEXT_OF_BAR 0.66f
#define STORE_CURRENCY_GAP_OF_BAR 0.2f
#define STORE_CURRENCY_SIZE_OF_BAR 0.8f
#define STORE_TITLE_TEXT_OF_PLATE 0.088f
#define STORE_GEM_SUBTEXT_HEIGHT 21.0f
#define STORE_PLATE_INNER_TOP_OF_PLATE 0.133f
#define STORE_PLATE_INNER_BOTTOM_OF_PLATE 0.929f
#define STORE_GEM_FRAME_MARGIN 8.0f
#define STORE_GEM_CELLS_PER_ROW 4
#define STORE_GEM_CELL_OF_GRID_WIDTH 0.245f
#define STORE_GEM_CELL_OF_GRID_HEIGHT 0.5f
#define STORE_GEM_CARD_ASPECT 1.04f
#define STORE_GEM_LABEL_TEXT_SIZE 27.0f
#define STORE_GEM_PRICE_ROOM_OF_BAR 0.78f
#define STORE_GEM_BANNER_TEXT_SIZE 21.0f
#define STORE_GEM_QUEST_TEXT_SIZE 22.0f
#define STORE_GEM_FOOTER_TEXT_SIZE 19.0f
#define STORE_GEM_INFO_FRAME_BORDER 14.0f
#define STORE_GEM_INFO_FRAME_MEASURED_SIDE 256.0f
#define STORE_GEM_INFO_PADDING 16.0f
#define STORE_GEM_BUSY_OPACITY 0.5f
#define STORE_GEM_LABEL_COLOR ((Color){235, 232, 220, 255})
#define STORE_GEM_FOOTER_COLOR ((Color){206, 202, 190, 255})
#define STORE_GEM_STAMINA_NOTE_COLOR ((Color){255, 0, 255, 255})
#define STORE_DIALOG_TITLE_COLOR ((Color){242, 236, 218, 255})
#define STORE_SPINNER_DEGREES_PER_SECOND 360.0f
#define STORE_GEM_PAYMENT_SECONDS 2.6f
#define STORE_GEM_PAYMENT_FADE_SECONDS 0.25f
#define STORE_GEM_PAYMENT_SCRIM_ALPHA 0.45f
#define STORE_GEM_PAYMENT_PANEL_WIDTH 480.0f
#define STORE_GEM_PAYMENT_PANEL_HEIGHT 225.0f
#define STORE_GEM_PAYMENT_TITLE_SIZE 28.0f
#define STORE_GEM_PAYMENT_SUMMARY_SIZE 24.0f
#define STORE_GEM_PAYMENT_SUMMARY_GAP_OF_TEXT 1.0f
#define STORE_GEM_AMOUNT_COIN_OF_TEXT 1.1f
#define STORE_GEM_AMOUNT_GAP_OF_TEXT 0.15f
#define STORE_GEM_CONGRATS_TITLE_SIZE 34.0f
#define STORE_GEM_CONGRATS_AMOUNT_SIZE 44.0f
#define STORE_GEM_CONGRATS_COUNT_SECONDS 0.8f
#define STORE_GEM_CONGRATS_GAP 36.0f
#define STORE_GEM_CONGRATS_BRUSH_PADDING 26.0f
#define STORE_GEM_CONGRATS_BRUSH_OF_TEXT 1.7f
#define STORE_GEM_NOTICE_WIDTH_OF_LIST 0.64f
#define STORE_PARAGRAPH_BALANCE_STEPS 8
#define STORE_GEM_NOTICE_TITLE_SIZE 44.0f
#define STORE_GEM_NOTICE_BODY_SIZE 25.0f
#define STORE_GEM_NOTICE_BODY_MIN_SIZE 16.0f
#define STORE_GEM_NOTICE_GAP 34.0f
#define STORE_GEM_NOTICE_RULE_OF_WIDTH 0.42f
#define STORE_GEM_NOTICE_RULE_THICKNESS 2.0f
#define STORE_GEM_NOTICE_TITLE_COLOR ((Color){236, 206, 140, 255})
#define STORE_GEM_NOTICE_RULE_COLOR ((Color){236, 206, 140, 110})
#define STORE_GEM_NOTICE_BODY_COLOR ((Color){226, 222, 210, 255})
#define STORE_REVEAL_RUNE_CARD_HEIGHT 480.0f
#define STORE_REVEAL_RUNE_CARD_TOP 150.0f
#define STORE_REVEAL_GEAR_CARD_SIZE 440.0f
#define STORE_REVEAL_GEAR_CARD_TOP 150.0f

typedef enum {
    STORE_PACK_RECRUIT,
    STORE_PACK_SOLDIER,
    STORE_PACK_CHAMPION,
    STORE_PACK_GRAND_CHAMPION,
} StorePackId;

typedef struct {
    float image_down;
    float image_up;
    float burst_wait;
    float burst_up;
    float burst_hold;
    float burst_down;
    float burst_spin_degrees;
} StoreRevealFanfare;

static const StoreRevealFanfare STORE_FANFARE_NORMAL = {0.3f, 0.3f, 0.0f, 0.2f, 0.0f, 0.4f, 80.0f};
static const StoreRevealFanfare STORE_FANFARE_NEWLY_OWNED = {0.5f, 0.4f, 0.5f, 0.4f, 0.5f, 0.4f, 100.0f};

typedef struct {
    int def;
    bool newly_owned;
    bool details_shown;
    float age;
} StoreItemResult;

typedef enum {
    STORE_REWARD_STAGE_HEROES,
    STORE_REWARD_STAGE_GEAR,
    STORE_REWARD_STAGE_RUNES,
    STORE_REWARD_STAGE_DONE,
} StoreRewardStage;

typedef struct {
    bool active;
    StoreRewardStage stage;
    int heroes[STORE_MAX_RESULTS];
    int hero_count;
    StoreItemResult gear[STORE_MAX_ITEM_RESULTS];
    int gear_count;
    StoreItemResult runes[STORE_MAX_ITEM_RESULTS];
    int rune_count;
} StoreRewardReveal;

typedef enum {
    STORE_VIEW_LANDING,
    STORE_VIEW_HEROES,
    STORE_VIEW_ITEMS,
    STORE_VIEW_FEATURED,
    STORE_VIEW_VAULT,
    STORE_VIEW_GEMS,
    STORE_VIEW_OPENING,
    STORE_VIEW_RESULT,
    STORE_VIEW_ITEM_REVEAL,
} StoreView;

typedef enum {
    STORE_ACTION_NONE,
    STORE_ACTION_CLOSE,
    STORE_ACTION_PURCHASED,
    STORE_ACTION_GOTO_MAP,
    STORE_ACTION_GOTO_SQUAD,
    STORE_ACTION_GOTO_CONSUME,
    STORE_ACTION_GOTO_RUNES,
    STORE_ACTION_REWARDS_SHOWN,
} StoreAction;

typedef enum {
    STORE_DIALOG_NONE,
    STORE_DIALOG_CANT_AFFORD,
    STORE_DIALOG_ROSTER_FULL,
    STORE_DIALOG_VOUCHER,
    STORE_DIALOG_CONFIRM_GEMS,
    STORE_DIALOG_VAULT_DEPOSIT,
    STORE_DIALOG_VAULT_WITHDRAW,
} StoreDialog;

typedef enum {
    STORE_GEM_PURCHASE_IDLE,
    STORE_GEM_PURCHASE_PROCESSING,
    STORE_GEM_PURCHASE_COMPLETE,
} StoreGemPurchase;

typedef enum {
    STORE_KIND_HERO,
    STORE_KIND_RUNE,
    STORE_KIND_GEAR,
} StorePackKind;

typedef struct {
    const char *text;
    int rarity;
} StoreBullet;

typedef struct {
    const char *families[STORE_RUNE_SLOT_FAMILIES];
    int family_count;
    int min_rarity;
    int max_rarity;
} StoreRuneSlot;

typedef struct {
    int voucher;
    bool gems;
    int price;
} StoreOffer;

typedef struct {
    char id[32];
    const char *name;
    const char *info;
    const char *header;
    Color header_tint;
    const char *header_art;
    const char *icon;
    StoreBullet bullets[STORE_PACK_BULLET_MAX];
    int bullet_count;
    StorePackKind kind;
    StoreView page;
    int order;
    StoreView also_listed_page;
    int also_listed_order;
    bool gold_frame;
    StoreOffer paid;
    bool has_paid_offer;
    int voucher;
    int schedule_start;
    int schedule_end;
    char rotation_group[STORE_ROTATION_GROUP_CAPACITY];
    int rotation_index;
    int rotation_count;
    int opened_counter;
    int hero_count;
    Rarity minimum_rarity;
    int guaranteed_legendary;
    int guaranteed_epic;
    int guaranteed_rare;
    const char *fixed_heroes[STORE_MAX_RESULTS];
    int fixed_hero_count;
    char pool_tag[STORE_POOL_TAG_CAPACITY];
    bool unique_heroes;
    int legendary_pity_packs;
    int weights[RARITY_LEGENDARY + 1];
    int legendary_star_weights[STORE_LEGENDARY_STAR_MAX + 1];
    bool legendary_no_dupe_across_stars;
    int legendary_star_guarantee_packs[STORE_LEGENDARY_STAR_MAX + 1];
    int rune_chance_pct;
    int rune_count;
    int rune_min_rarity;
    int rune_max_rarity;
    int gear_chance_pct;
    int gear_min_rarity;
    int gear_max_rarity;
    StoreRuneSlot slots[STORE_RUNE_PACK_SLOTS];
    int slot_count;
    int gear_pack;
    bool tutorial_only;
} StorePackDef;

typedef struct {
    const char *cost;
    const char *banner;
    int gems;
    int icon;
} StoreGemSku;

typedef struct {
    cJSON *config_root;
    cJSON *catalog_root;
    const cJSON *catalog;
    const cJSON **rarity_pool[RARITY_LEGENDARY + 1];
    int rarity_pool_count[RARITY_LEGENDARY + 1];
    StorePackDef packs[STORE_PACK_CAPACITY];
    int pack_count;
    const char *voucher_icons[PLAYER_VOUCHER_CAPACITY];
    int voucher_count;
    int rotation_days;
    StoreGemSku gem_skus[STORE_GEM_SKU_COUNT];
    PackScene opening_scene;
    PackFx opening_fx;
    PackHero opening_hero;

    Texture2D card;
    Texture2D plate;
    Texture2D category_frame;
    Texture2D category_frame_featured;
    bool category_frame_featured_is_5x;
    Texture2D category_art[STORE_TILE_COUNT];
    Texture2D timer_banner;
    Texture2D timer_icon;
    Texture2D scroll_arrow;
    Texture2D currency_gold;
    Texture2D currency_gems;
    Texture2D gem_card;
    Texture2D gem_coin;
    Texture2D gem_quest;
    Texture2D gem_info_frame;
    Texture2D banner_tex;
    Texture2D gem_icons[STORE_GEM_SKU_COUNT];
    Texture2D info_icon;
    Texture2D info_icon_on;
    Font title_font;
    Font body_font;

    Button close;
    Button back;
    Button buy[STORE_PACK_CAPACITY];
    Button next;
    Button skip;
    Button done;
    Button buy_again;
    Button item_done;
    Button item_again;
    Button dialog_ok;
    Button dialog_cancel;
    Button gem_confirm;
    Button gem_cancel;
    Button gem_claim;
    Button nav_train, nav_runes, nav_squad;
    bool nav_consume_clicked;
    bool nav_runes_clicked;
    Camera3D opening_camera;

    StoreView view;
    StoreView return_view;
    StoreView browsed_page;
    int visible[STORE_PACK_CAPACITY];
    int visible_count;
    long long clock_override;
    int selected_pack;
    int pending_pack;
    int awaiting_pack;
    int awaiting_ticket;
    int info_pack;
    int glowing_pack;
    float scroll;
    bool dragging;
    bool drag_scrolled;
    float drag_start_x;
    float scroll_start;
    float bullet_time;
    StoreDialog dialog;
    bool dialog_press_armed;
    StoreGemPurchase gem_purchase;
    int gem_purchase_sku;
    float gem_purchase_time;
    StoreItemResult item_results[STORE_MAX_ITEM_RESULTS];
    int item_result_count;
    StorePackKind item_kind;
    int item_details;
    int item_details_pending;
    bool item_details_armed;
    int item_reveal_next;
    float item_reveal_wait;
    StorePackBonus pack_bonuses[STORE_MAX_PACK_BONUSES];
    int pack_bonus_count;
    int result_roster_indices[STORE_MAX_RESULTS];
    int result_count;
    StoreRewardReveal reward_reveal;
    int reveal_index;
    int loaded_reveal_index;
    float phase_time;
    float result_time;
    bool sequence_sound_played;
    bool rarity_sound_played;
    bool melee_played;
    int reveal_hitch_guard_frames;
    float status_time;
    char status[192];
} Store;

void VaultViewDraw(Store *store, Player *player);
void VaultViewDialogText(const Store *store, const Player *player, char *header, char *body, size_t size);
bool VaultViewConfirm(Player *player, StoreDialog dialog);

static bool StoreGemPurchaseActive(const Store *store) {
    return store->gem_purchase != STORE_GEM_PURCHASE_IDLE;
}

#define STORE_OPEN_ROULETTE_END 3.06f
#define STORE_OPEN_CAMERA_END 4.06f
#define STORE_OPEN_SEQUENCE_START 4.80f
#define STORE_OPEN_COMPLETE 8.0503f
#define STORE_PACK_RUNE_RECT ((Rectangle){1074.0f, 88.0f, 206.0f, 206.0f})
#define STORE_PACK_BONUS_STEP 180.0f
#define STORE_RESULT_CORNER_BUTTON ((Rectangle){1044.0f, 654.0f, 236.0f, 59.0f})
#define STORE_RESULT_BUY_AGAIN_BUTTON ((Rectangle){808.0f, 654.0f, 236.0f, 59.0f})
#define STORE_PACK_RUNE_ICON_SCALE 0.78f
#define STORE_PACK_RUNE_BURST_SCALE 1.2f
#define STORE_PACK_RUNE_FADE_IN 0.8f
#define STORE_PACK_RUNE_BURST_DELAY 1.8f
#define STORE_PACK_RUNE_BURST_DURATION 2.0f
#define STORE_PACK_RUNE_BURST_SWELL_DURATION 1.0f
#define STORE_PACK_RUNE_BURST_SWELL_RETURN_DELAY 2.8f
#define STORE_PACK_RUNE_BURST_SPIN_DEGREES 90.0f
#define STORE_PACK_RUNE_BURST_PEAK_BASE 1.6f
#define STORE_PACK_RUNE_BURST_PEAK_PER_RARITY 0.1f

static int store_voucher_kinds;

static Rectangle StoreScaledAround(Rectangle rect, float scale);

static void StoreDrawCenteredFit(Font font, const char *text, Rectangle rect, float size, Color color) {
    Vector2 measured = MeasureTextEx(font, text, size, 1.0f);
    if (measured.x > rect.width && measured.x > 0.0f) size *= rect.width / measured.x;
    UiDrawTextCentered(font, text, rect, size, color);
}

static void StoreDrawLeftFit(Font font, const char *text, Rectangle rect, float size, Color color) {
    Vector2 measured = MeasureTextEx(font, text, size, 1.0f);
    if (measured.x > rect.width && measured.x > 0.0f) size *= rect.width / measured.x;
    UiDrawTextLeftMiddle(font, text, rect, size, color);
}

static uint32_t StoreRngNext(uint32_t *state) {
    uint32_t x = *state;
    if (x == 0) x = 0x6D2B79F5u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static int StoreRngRange(uint32_t *state, int count) {
    return count > 0 ? (int)(StoreRngNext(state) % (uint32_t)count) : 0;
}

static Rarity StoreRollRarity(const StorePackDef *pack, uint32_t *rng) {
    int total = 0;
    for (int rarity = RARITY_COMMON; rarity <= RARITY_LEGENDARY; rarity++) total += pack->weights[rarity];
    if (total <= 0) return pack->minimum_rarity;
    int roll = StoreRngRange(rng, total);
    for (int rarity = RARITY_COMMON; rarity <= RARITY_LEGENDARY; rarity++) {
        if (roll < pack->weights[rarity]) return (Rarity)rarity;
        roll -= pack->weights[rarity];
    }
    return RARITY_LEGENDARY;
}

static SoundId StoreRevealSound(Rarity rarity) {
    if (rarity >= RARITY_LEGENDARY) return SND_PACK_LEGENDARY;
    if (rarity == RARITY_EPIC) return SND_PACK_EPIC;
    if (rarity == RARITY_RARE) return SND_PACK_RARE;
    if (rarity == RARITY_UNCOMMON) return SND_PACK_UNCOMMON;
    return SND_PACK_COMMON;
}

static HeroCard *StoreCurrentCard(const Store *store, Heroes *heroes) {
    if (store->reveal_index < 0 || store->reveal_index >= store->result_count) return NULL;
    int roster_index = store->result_roster_indices[store->reveal_index];
    if (roster_index < 0 || roster_index >= heroes->card_count) return NULL;
    return &heroes->cards[roster_index];
}

static PackReveal StoreCurrentReveal(const Store *store, Heroes *heroes) {
    PackReveal reveal = {
        .rarity = RARITY_COMMON,
        .faction = FACTION_ALL,
        .base_scale = PackSceneBaseScale(),
    };
    const HeroCard *card = StoreCurrentCard(store, heroes);
    if (!card) return reveal;
    const Character *ch = card->ch;
    reveal.rarity = CharacterShownRarity(ch);
    reveal.original_stars = CharacterOriginalStars(ch);
    reveal.faction = ch->faction;
    reveal.base_scale = PackSceneBaseScale();
    reveal.tall = PackHeroIsTall(&store->opening_hero);
    return reveal;
}

static void StorePlayCurrentRaritySound(const Store *store, Heroes *heroes) {
    const HeroCard *card = StoreCurrentCard(store, heroes);
    if (card) GuiSoundPlay(StoreRevealSound(CharacterShownRarity(card->ch)));
}

static void StoreSetStatus(Store *store, const char *message) {
    StrCopy(store->status, sizeof(store->status), message);
    store->status_time = 3.5f;
}

static long long StoreNow(const Store *store) {
    return store->clock_override ? store->clock_override : RuneNow();
}

static int StoreParseMonthDay(const char *text) {
    int month = 0, day = 0;
    return sscanf(text, "%d-%d", &month, &day) == 2 ? month * 100 + day : 0;
}

long long StorePackSecondsLeft(const StorePackDef *pack, int rotation_days, long long now) {
    if (pack->rotation_count > 0) {
        if (rotation_days <= 0) return STORE_PACK_UNAVAILABLE;
        long long span = rotation_days * STORE_SECONDS_PER_DAY;
        long long period = now / span;
        if ((int)(period % pack->rotation_count) != pack->rotation_index) return STORE_PACK_UNAVAILABLE;
        return (period + 1) * span - now;
    }
    if (!pack->schedule_start) return STORE_PACK_ALWAYS;
    time_t stamp = (time_t)now;
    struct tm date = *gmtime(&stamp);
    int today = (date.tm_mon + 1) * 100 + date.tm_mday;
    bool wraps = pack->schedule_start > pack->schedule_end;
    bool active = wraps ? today >= pack->schedule_start || today <= pack->schedule_end
                        : today >= pack->schedule_start && today <= pack->schedule_end;
    if (!active) return STORE_PACK_UNAVAILABLE;
    struct tm end = date;
    end.tm_year += wraps && today >= pack->schedule_start ? 1 : 0;
    end.tm_mon = pack->schedule_end / 100 - 1;
    end.tm_mday = pack->schedule_end % 100 + 1;
    end.tm_hour = end.tm_min = end.tm_sec = 0;
    return (long long)PlatformTimeFromUtc(&end) - now;
}

static StoreOffer StoreActiveOffer(const StorePackDef *pack, const Player *player) {
    if (pack->voucher >= 0 && (player->pack_vouchers[pack->voucher] > 0 || !pack->has_paid_offer))
        return (StoreOffer){.voucher = pack->voucher, .price = 1};
    return pack->paid;
}

static bool StoreOfferAffordable(StoreOffer offer, const Player *player) {
    if (offer.voucher >= 0) return player->pack_vouchers[offer.voucher] >= offer.price;
    return offer.gems ? player->gems >= offer.price : player->gold >= offer.price;
}

static void StoreOfferPay(StoreOffer offer, Player *player) {
    bool spent = true;
    if (offer.voucher >= 0)
        player->pack_vouchers[offer.voucher] -= offer.price;
    else
        spent = offer.gems ? PlayerSpendGems(player, offer.price) : PlayerSpendGold(player, offer.price);
    if (!spent) TraceLog(LOG_FATAL, "Store: validated currency spend failed");
}

static int StoreVoucherIndex(const Store *store, const cJSON *config, const char *id) {
    int index = 0;
    const cJSON *row = NULL;
    cJSON_ArrayForEach(row, cJSON_GetObjectItemCaseSensitive((cJSON *)config, "vouchers")) {
        if (!strcmp(JsonStr(row, "id"), id)) return index;
        index++;
    }
    TraceLog(LOG_FATAL, "Store: unknown voucher %s", id);
    return -1;
}

static void StoreLoadOffers(Store *store, StorePackDef *pack, const cJSON *json) {
    pack->voucher = -1;
    pack->paid.voucher = -1;
    const cJSON *row = NULL;
    cJSON_ArrayForEach(row, cJSON_GetObjectItemCaseSensitive((cJSON *)json, "offers")) {
        const char *currency = JsonStr(row, "currency");
        if (!strcmp(currency, "voucher")) {
            pack->voucher = StoreVoucherIndex(store, store->config_root, JsonStr(row, "voucher"));
            continue;
        }
        pack->paid.gems = !strcmp(currency, "gems");
        pack->paid.price = JsonInt(row, "price");
        pack->has_paid_offer = true;
    }
    if (!pack->has_paid_offer && pack->voucher < 0) TraceLog(LOG_FATAL, "Store: pack %s has no offer", pack->id);
}

static Color StoreParseTint(const char *hex, const char *pack_id) {
    if (!hex[0]) return WHITE;
    unsigned int rgb = 0;
    if (hex[0] != '#' || strlen(hex) != 7 || sscanf(hex + 1, "%6x", &rgb) != 1)
        TraceLog(LOG_FATAL, "Store: %s has an invalid tint %s", pack_id, hex);
    return (Color){(unsigned char)(rgb >> 16), (unsigned char)(rgb >> 8), (unsigned char)rgb, 255};
}

static bool StorePackListedOn(const StorePackDef *pack, StoreView page) {
    return pack->page == page || pack->also_listed_page == page;
}

static int StorePackOrderOn(const StorePackDef *pack, StoreView page) {
    return pack->page == page ? pack->order : pack->also_listed_order;
}

static StoreView StorePackReturnView(const Store *store, const StorePackDef *pack) {
    return StorePackListedOn(pack, store->browsed_page) ? store->browsed_page : pack->page;
}

static int StorePackGuaranteedSlots(const StorePackDef *pack) {
    return pack->fixed_hero_count + pack->guaranteed_legendary + pack->guaranteed_epic + pack->guaranteed_rare;
}

static const char *StorePackPityCounter(const StorePackDef *pack) {
    return pack->rotation_group[0] ? pack->rotation_group : pack->id;
}

static bool StorePackPityDue(const StorePackDef *pack, int packs_since_legendary) {
    return pack->legendary_pity_packs > 0 && packs_since_legendary >= pack->legendary_pity_packs - 1;
}

static int StorePacksSinceLegendaryAfter(int packs_since_legendary, const Rarity *rarities, int count) {
    for (int i = 0; i < count; i++)
        if (rarities[i] == RARITY_LEGENDARY) return 0;
    return packs_since_legendary + 1;
}

int StorePackPullsUntilLegendary(const StorePackDef *pack, const Player *player) {
    if (pack->kind != STORE_KIND_HERO || pack->legendary_pity_packs <= 0) return 0;
    int left = pack->legendary_pity_packs - PlayerPacksSinceLegendary(player, StorePackPityCounter(pack));
    return left < 1 ? 1 : left;
}

typedef struct {
    int packs_since_fired[STORE_LEGENDARY_STAR_MAX + 1];
} StoreStarCounters;

static bool StorePackHasStarGuarantee(const StorePackDef *pack, int lowest_stars) {
    return pack->legendary_star_guarantee_packs[lowest_stars] > 0;
}

static StoreStarCounters StoreReadStarCounters(const StorePackDef *pack, const Player *player) {
    StoreStarCounters counters = {0};
    for (int stars = STORE_STAR_GUARANTEE_LOWEST_STARS; stars <= STORE_LEGENDARY_STAR_MAX; stars++)
        counters.packs_since_fired[stars] = PlayerPacksSinceStarGuarantee(player, StorePackPityCounter(pack), stars);
    return counters;
}

static bool StoreCanTrackStarCounters(const StorePackDef *pack, const Player *player) {
    for (int stars = STORE_STAR_GUARANTEE_LOWEST_STARS; stars <= STORE_LEGENDARY_STAR_MAX; stars++)
        if (StorePackHasStarGuarantee(pack, stars) &&
            !PlayerCanTrackStarGuarantee(player, StorePackPityCounter(pack), stars))
            return false;
    return true;
}

static void StoreWriteStarCounters(const StorePackDef *pack, Player *player, StoreStarCounters counters) {
    for (int stars = STORE_STAR_GUARANTEE_LOWEST_STARS; stars <= STORE_LEGENDARY_STAR_MAX; stars++)
        if (StorePackHasStarGuarantee(pack, stars))
            PlayerSetPacksSinceStarGuarantee(
                player, StorePackPityCounter(pack), stars, counters.packs_since_fired[stars]
            );
}

static bool StoreStarGuaranteeDue(const StorePackDef *pack, StoreStarCounters counters, int lowest_stars) {
    int every = pack->legendary_star_guarantee_packs[lowest_stars];
    return every > 0 && counters.packs_since_fired[lowest_stars] >= every - 1;
}

static int StoreDueStarGuarantee(const StorePackDef *pack, StoreStarCounters counters) {
    for (int stars = STORE_LEGENDARY_STAR_MAX; stars >= STORE_STAR_GUARANTEE_LOWEST_STARS; stars--)
        if (StoreStarGuaranteeDue(pack, counters, stars)) return stars;
    return 0;
}

static StoreStarCounters StoreStarCountersAfter(const StorePackDef *pack, StoreStarCounters counters, int fired_stars) {
    for (int stars = STORE_STAR_GUARANTEE_LOWEST_STARS; stars <= STORE_LEGENDARY_STAR_MAX; stars++) {
        int every = pack->legendary_star_guarantee_packs[stars];
        int *packs = &counters.packs_since_fired[stars];
        if (every <= 0) continue;
        if (stars == fired_stars)
            *packs = 0;
        else
            *packs = *packs < every - 1 ? *packs + 1 : every - 1;
    }
    return counters;
}

int StorePackPullsUntilStarGuarantee(const StorePackDef *pack, const Player *player, int lowest_stars) {
    if (pack->kind != STORE_KIND_HERO || lowest_stars < STORE_STAR_GUARANTEE_LOWEST_STARS ||
        lowest_stars > STORE_LEGENDARY_STAR_MAX || !StorePackHasStarGuarantee(pack, lowest_stars))
        return 0;
    int every = pack->legendary_star_guarantee_packs[lowest_stars];
    int left = every - PlayerPacksSinceStarGuarantee(player, StorePackPityCounter(pack), lowest_stars);
    return left < 1 ? 1 : left;
}

int StorePackNextStarGuarantee(const StorePackDef *pack, const Player *player, int *packs_left) {
    int next = 0;
    *packs_left = 0;
    for (int stars = STORE_LEGENDARY_STAR_MAX; stars >= STORE_STAR_GUARANTEE_LOWEST_STARS; stars--) {
        int left = StorePackPullsUntilStarGuarantee(pack, player, stars);
        if (left > 0 && (!next || left < *packs_left)) {
            next = stars;
            *packs_left = left;
        }
    }
    return next;
}

static bool StorePackRollsOpenLegendary(const StorePackDef *pack) {
    return !pack->pool_tag[0] && (pack->weights[RARITY_LEGENDARY] > 0 || pack->guaranteed_legendary > 0);
}

static const char *StoreStarKey(int stars) {
    return TextFormat("%d", stars);
}

static int StoreStarWeightFrom(const StorePackDef *pack, int lowest_stars) {
    int total = 0;
    for (int stars = lowest_stars; stars <= STORE_LEGENDARY_STAR_MAX; stars++)
        total += pack->legendary_star_weights[stars];
    return total;
}

static void StoreLoadStarGuarantees(StorePackDef *pack, const cJSON *json) {
    const cJSON *guarantees = cJSON_GetObjectItemCaseSensitive((cJSON *)json, "legendary_star_guarantees");
    for (int stars = STORE_STAR_GUARANTEE_LOWEST_STARS; stars <= STORE_LEGENDARY_STAR_MAX; stars++) {
        int every = JsonInt(guarantees, StoreStarKey(stars));
        pack->legendary_star_guarantee_packs[stars] = every;
        if (every < 0 || (every > 0 && (pack->legendary_pity_packs <= 0 || StoreStarWeightFrom(pack, stars) <= 0)))
            TraceLog(LOG_FATAL, "Store: %s has a %d-star guarantee it cannot roll", pack->id, stars);
    }
}

static void StoreLoadLegendaryStars(StorePackDef *pack, const cJSON *json) {
    const cJSON *weights = cJSON_GetObjectItemCaseSensitive((cJSON *)json, "legendary_star_weights");
    pack->legendary_no_dupe_across_stars = JsonBool(json, "legendary_no_dupe_across_stars");
    int total = 0;
    for (int stars = STORE_LEGENDARY_STAR_MIN; stars <= STORE_LEGENDARY_STAR_MAX; stars++) {
        pack->legendary_star_weights[stars] = JsonInt(weights, StoreStarKey(stars));
        if (pack->legendary_star_weights[stars] < 0)
            TraceLog(LOG_FATAL, "Store: %s has a negative Legendary star weight", pack->id);
        total += pack->legendary_star_weights[stars];
    }
    if (StorePackRollsOpenLegendary(pack) ? total != STORE_WEIGHT_TOTAL : total != 0)
        TraceLog(LOG_FATAL, "Store: %s Legendary star weights do not suit its Legendary rolls", pack->id);
    StoreLoadStarGuarantees(pack, json);
}

static void StoreLoadHeroContents(StorePackDef *pack, const cJSON *json) {
    pack->opened_counter = JsonInt(json, "opened_counter");
    pack->hero_count = JsonInt(json, "hero_count");
    pack->minimum_rarity = RarityFromString(JsonStr(json, "minimum_rarity"));
    pack->guaranteed_legendary = JsonInt(json, "guaranteed_legendary");
    pack->guaranteed_epic = JsonInt(json, "guaranteed_epic");
    pack->guaranteed_rare = JsonInt(json, "guaranteed_rare");
    StrCopy(pack->pool_tag, sizeof(pack->pool_tag), JsonStr(json, "pool_tag"));
    pack->unique_heroes = JsonBool(json, "unique_heroes");
    const cJSON *fixed = NULL;
    cJSON_ArrayForEach(fixed, cJSON_GetObjectItemCaseSensitive((cJSON *)json, "fixed_heroes")) {
        if (!cJSON_IsString(fixed) || pack->fixed_hero_count >= STORE_MAX_RESULTS)
            TraceLog(LOG_FATAL, "Store: invalid fixed heroes in %s", pack->id);
        pack->fixed_heroes[pack->fixed_hero_count++] = fixed->valuestring;
    }
    pack->legendary_pity_packs = JsonInt(json, "legendary_pity_packs");
    pack->rune_chance_pct = JsonInt(json, "rune_chance_pct");
    pack->rune_count = JsonInt(json, "rune_count");
    pack->rune_min_rarity = JsonInt(json, "rune_min_rarity");
    pack->rune_max_rarity = JsonInt(json, "rune_max_rarity");
    pack->gear_chance_pct = JsonInt(json, "gear_chance_pct");
    pack->gear_min_rarity = JsonInt(json, "gear_min_rarity");
    pack->gear_max_rarity = JsonInt(json, "gear_max_rarity");

    const cJSON *weights = cJSON_GetObjectItemCaseSensitive((cJSON *)json, "weights");
    static const char *const keys[] = {"", "Common", "Uncommon", "Rare", "Epic", "Legendary"};
    int total = 0;
    for (int rarity = RARITY_COMMON; rarity <= RARITY_LEGENDARY; rarity++) {
        pack->weights[rarity] = JsonInt(weights, keys[rarity]);
        total += pack->weights[rarity];
        if (rarity < pack->minimum_rarity && pack->weights[rarity] != 0)
            TraceLog(LOG_FATAL, "Store: %s assigns weight below its minimum rarity", pack->id);
    }
    if (pack->hero_count <= 0 || pack->hero_count > STORE_MAX_RESULTS || pack->guaranteed_legendary < 0 ||
        pack->guaranteed_epic < 0 || pack->guaranteed_rare < 0 || StorePackGuaranteedSlots(pack) > pack->hero_count ||
        pack->opened_counter < 0 || pack->opened_counter >= PLAYER_STORE_PACK_COUNT || total != STORE_WEIGHT_TOTAL ||
        pack->legendary_pity_packs < 0)
        TraceLog(LOG_FATAL, "Store: invalid hero pack %s", pack->id);
    if (pack->legendary_pity_packs > 0 &&
        (StorePackGuaranteedSlots(pack) == pack->hero_count || pack->weights[RARITY_LEGENDARY] == 0))
        TraceLog(LOG_FATAL, "Store: %s has a Legendary pity but no rolled slot that can be Legendary", pack->id);
    StoreLoadLegendaryStars(pack, json);
}

static void StoreLoadRuneContents(StorePackDef *pack, const cJSON *json) {
    const cJSON *slot = NULL;
    cJSON_ArrayForEach(slot, cJSON_GetObjectItemCaseSensitive((cJSON *)json, "slots")) {
        if (pack->slot_count >= STORE_RUNE_PACK_SLOTS)
            TraceLog(LOG_FATAL, "Store: pack %s has too many slots", pack->id);
        StoreRuneSlot *rune_slot = &pack->slots[pack->slot_count++];
        rune_slot->min_rarity = JsonInt(slot, "min_rarity");
        rune_slot->max_rarity = JsonInt(slot, "max_rarity");
        const cJSON *family = NULL;
        cJSON_ArrayForEach(family, cJSON_GetObjectItemCaseSensitive((cJSON *)slot, "families")) {
            if (rune_slot->family_count < STORE_RUNE_SLOT_FAMILIES)
                rune_slot->families[rune_slot->family_count++] = family->valuestring;
        }
    }
    if (pack->slot_count == 0) TraceLog(LOG_FATAL, "Store: rune pack %s has no slots", pack->id);
}

static void StoreLoadGearContents(StorePackDef *pack) {
    for (int i = 0; i < GearPackCount(); i++)
        if (!strcmp(GearPackAt(i)->id, pack->id)) pack->gear_pack = i;
    if (pack->gear_pack < 0) TraceLog(LOG_FATAL, "Store: gear pack %s did not load", pack->id);
}

static StoreView StorePageFromCategory(const char *category) {
    if (!strcmp(category, "ITEMS")) return STORE_VIEW_ITEMS;
    if (!strcmp(category, "FEATURED")) return STORE_VIEW_FEATURED;
    return STORE_VIEW_HEROES;
}

static void StoreLoadPack(Store *store, StorePackDef *pack, const cJSON *json) {
    StrCopy(pack->id, sizeof(pack->id), JsonStr(json, "id"));
    pack->name = LocGet(JsonStr(json, "name_key"));
    pack->info = LocGet(JsonStr(json, "info_key"));
    pack->header = JsonStr(json, "header");
    pack->header_tint = StoreParseTint(JsonStr(json, "header_tint"), pack->id);
    pack->header_art = JsonStr(json, "header_art");
    pack->icon = JsonStr(json, "icon");
    pack->page = StorePageFromCategory(JsonStr(json, "category"));
    pack->order = JsonInt(json, "order");
    const cJSON *also_listed = cJSON_GetObjectItemCaseSensitive((cJSON *)json, "also_listed");
    if (cJSON_IsObject(also_listed)) {
        pack->also_listed_page = StorePageFromCategory(JsonStr(also_listed, "category"));
        pack->also_listed_order = JsonInt(also_listed, "order");
    }
    pack->gold_frame = JsonBool(json, "gold_frame");
    pack->tutorial_only = JsonBool(json, "tutorial_only");
    StoreLoadOffers(store, pack, json);

    pack->gear_pack = -1;
    const cJSON *schedule = cJSON_GetObjectItemCaseSensitive((cJSON *)json, "schedule");
    if (cJSON_IsObject(schedule)) {
        pack->schedule_start = StoreParseMonthDay(JsonStr(schedule, "start"));
        pack->schedule_end = StoreParseMonthDay(JsonStr(schedule, "end"));
    }
    const cJSON *rotation = cJSON_GetObjectItemCaseSensitive((cJSON *)json, "rotation");
    if (cJSON_IsObject(rotation)) {
        StrCopy(pack->rotation_group, sizeof(pack->rotation_group), JsonStr(rotation, "group"));
        pack->rotation_index = JsonInt(rotation, "index");
    }

    const char *description_key = JsonStr(json, "description_key");
    if (description_key[0]) pack->bullets[pack->bullet_count++] = (StoreBullet){LocGet(description_key), 0};
    const cJSON *bullet = NULL;
    cJSON_ArrayForEach(bullet, cJSON_GetObjectItemCaseSensitive((cJSON *)json, "bullets")) {
        if (pack->bullet_count < STORE_PACK_BULLET_MAX)
            pack->bullets[pack->bullet_count++] =
                (StoreBullet){LocGet(JsonStr(bullet, "text_key")), JsonInt(bullet, "rarity")};
    }

    const char *kind = JsonStr(json, "kind");
    if (!strcmp(kind, "rune")) {
        pack->kind = STORE_KIND_RUNE;
        StoreLoadRuneContents(pack, json);
    } else if (!strcmp(kind, "gear")) {
        pack->kind = STORE_KIND_GEAR;
        StoreLoadGearContents(pack);
    } else {
        pack->kind = STORE_KIND_HERO;
        StoreLoadHeroContents(pack, json);
    }
    bool bullets_resolved = pack->bullet_count > 0;
    for (int i = 0; i < pack->bullet_count; i++) bullets_resolved &= pack->bullets[i].text[0] != '\0';
    if (!pack->name[0] || !pack->info[0] || !bullets_resolved)
        TraceLog(LOG_FATAL, "Store: invalid pack definition %s", pack->id);
}

static void StoreLoadGemSku(StoreGemSku *sku, const cJSON *json, int index) {
    char cost_key[64];
    snprintf(cost_key, sizeof(cost_key), "%s_cost", JsonStr(json, "id"));
    sku->cost = LocGet(cost_key);
    sku->gems = JsonInt(json, "gems");
    sku->icon = JsonInt(json, "icon");
    const char *banner_key = JsonStr(json, "banner");
    sku->banner = banner_key[0] ? LocGet(banner_key) : NULL;
    if (!sku->cost[0] || sku->gems <= 0 || sku->icon < 0 || sku->icon >= STORE_GEM_SKU_COUNT ||
        (sku->banner && !sku->banner[0]))
        TraceLog(LOG_FATAL, "Store: invalid gem sku at index %d", index);
}

static bool StoreHeroDefinitionHasPlayableTier(const cJSON *entry) {
    const cJSON *tier = NULL;
    cJSON_ArrayForEach(tier, cJSON_GetObjectItemCaseSensitive((cJSON *)entry, "tiers")) {
        if (JsonInt(tier, "max_level") >= 1) return true;
    }
    return false;
}

static bool StoreHeroDefinitionSellable(const cJSON *entry) {
    if (!JsonBool(entry, "obtainable") || !StoreHeroDefinitionHasPlayableTier(entry)) return false;
    if (strstr(JsonStr(entry, "id"), STORE_NEVER_SOLD_TAG)) return false;
    Rarity rarity = RarityFromString(JsonStr(entry, "rarity"));
    return rarity >= RARITY_COMMON && rarity <= RARITY_LEGENDARY;
}

static bool StoreHeroDefinitionInRewardPool(const cJSON *entry, const char *pool) {
    return StoreHeroDefinitionSellable(entry) && !strcmp(JsonStr(entry, STORE_HERO_REWARD_POOL_FIELD), pool);
}

static bool StoreHeroDefinitionEligible(const cJSON *entry) {
    return StoreHeroDefinitionInRewardPool(entry, STORE_DEFAULT_REWARD_POOL) &&
           !strstr(JsonStr(entry, "id"), STORE_DEFAULT_POOL_EXCLUDED_TAG);
}

static bool StoreHeroDefinitionInPool(const cJSON *entry, const char *tag, Rarity rarity) {
    return StoreHeroDefinitionSellable(entry) && strstr(JsonStr(entry, "id"), tag) &&
           RarityFromString(JsonStr(entry, "rarity")) == rarity;
}

static int StoreTaggedPoolCount(const Store *store, const char *tag, Rarity rarity) {
    int count = 0;
    const cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, (cJSON *)store->catalog) count += StoreHeroDefinitionInPool(entry, tag, rarity);
    return count;
}

static int StoreDefinitionStars(const cJSON *definition) {
    return JsonInt(definition, "stars");
}

static int StoreLegendaryStarCount(const Store *store, int stars) {
    int count = 0;
    for (int i = 0; i < store->rarity_pool_count[RARITY_LEGENDARY]; i++)
        count += StoreDefinitionStars(store->rarity_pool[RARITY_LEGENDARY][i]) == stars;
    return count;
}

static void StoreValidateLegendaryStars(const Store *store) {
    int starred = 0;
    for (int stars = 1; stars <= STORE_LEGENDARY_STAR_MAX; stars++) starred += StoreLegendaryStarCount(store, stars);
    if (starred != store->rarity_pool_count[RARITY_LEGENDARY])
        TraceLog(LOG_FATAL, "Store: a Legendary in the pack pool has no 1 to %d star rating", STORE_LEGENDARY_STAR_MAX);
    for (int i = 0; i < store->pack_count; i++) {
        const StorePackDef *pack = &store->packs[i];
        for (int stars = 1; stars <= STORE_LEGENDARY_STAR_MAX; stars++)
            if (pack->legendary_star_weights[stars] > 0 && StoreLegendaryStarCount(store, stars) == 0)
                TraceLog(LOG_FATAL, "Store: %s weights %d-star Legendaries but the pool has none", pack->id, stars);
    }
}

static void StoreValidateHeroPools(const Store *store) {
    StoreValidateLegendaryStars(store);
    for (int i = 0; i < store->pack_count; i++) {
        const StorePackDef *pack = &store->packs[i];
        if (pack->kind != STORE_KIND_HERO) continue;
        for (int f = 0; f < pack->fixed_hero_count; f++)
            if (!CatalogFindCharacter(store->catalog, pack->fixed_heroes[f]))
                TraceLog(LOG_FATAL, "Store: %s fixes unknown hero %s", pack->id, pack->fixed_heroes[f]);
        if (!pack->pool_tag[0]) continue;
        for (int rarity = RARITY_COMMON; rarity <= RARITY_LEGENDARY; rarity++) {
            bool needed = pack->weights[rarity] > 0 || (rarity == RARITY_LEGENDARY && pack->guaranteed_legendary) ||
                          (rarity == RARITY_EPIC && pack->guaranteed_epic) ||
                          (rarity == RARITY_RARE && pack->guaranteed_rare);
            if (needed && StoreTaggedPoolCount(store, pack->pool_tag, (Rarity)rarity) == 0)
                TraceLog(LOG_FATAL, "Store: %s has no %s heroes of rarity %d", pack->id, pack->pool_tag, rarity);
        }
    }
}

static void StoreBuildRarityPools(Store *store) {
    cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, (cJSON *)store->catalog) {
        if (!StoreHeroDefinitionEligible(entry)) continue;
        Rarity rarity = RarityFromString(JsonStr(entry, "rarity"));
        store->rarity_pool_count[rarity]++;
    }
    for (int rarity = RARITY_COMMON; rarity <= RARITY_LEGENDARY; rarity++) {
        int count = store->rarity_pool_count[rarity];
        if (count <= 0) TraceLog(LOG_FATAL, "Store: no obtainable heroes of rarity %d", rarity);
        store->rarity_pool[rarity] = (const cJSON **)MemAlloc((size_t)count * sizeof(cJSON *));
        store->rarity_pool_count[rarity] = 0;
    }
    cJSON_ArrayForEach(entry, (cJSON *)store->catalog) {
        if (!StoreHeroDefinitionEligible(entry)) continue;
        Rarity rarity = RarityFromString(JsonStr(entry, "rarity"));
        store->rarity_pool[rarity][store->rarity_pool_count[rarity]++] = entry;
    }
}

static void StoreCountRotations(Store *store) {
    for (int i = 0; i < store->pack_count; i++) {
        StorePackDef *pack = &store->packs[i];
        if (!pack->rotation_group[0]) continue;
        for (int other = 0; other < store->pack_count; other++)
            if (strcmp(store->packs[other].rotation_group, pack->rotation_group) == 0) pack->rotation_count++;
    }
}

static void StoreValidatePityCounters(const Store *store) {
    int distinct = 0;
    for (int i = 0; i < store->pack_count; i++) {
        const StorePackDef *pack = &store->packs[i];
        if (pack->legendary_pity_packs <= 0) continue;
        bool seen = false;
        for (int earlier = 0; earlier < i && !seen; earlier++)
            seen = store->packs[earlier].legendary_pity_packs > 0 &&
                   !strcmp(StorePackPityCounter(&store->packs[earlier]), StorePackPityCounter(pack));
        distinct += !seen;
    }
    if (distinct > PLAYER_PACK_PITY_CAPACITY)
        TraceLog(LOG_FATAL, "Store: %d pity counters do not fit a save", distinct);
}

static bool StoreStarCounterSeenBefore(const Store *store, int pack_index, int stars) {
    const char *counter = StorePackPityCounter(&store->packs[pack_index]);
    for (int earlier = 0; earlier < pack_index; earlier++)
        if (StorePackHasStarGuarantee(&store->packs[earlier], stars) &&
            !strcmp(StorePackPityCounter(&store->packs[earlier]), counter))
            return true;
    return false;
}

static void StoreValidateStarGuaranteeCounters(const Store *store) {
    int distinct = 0;
    for (int i = 0; i < store->pack_count; i++)
        for (int stars = STORE_STAR_GUARANTEE_LOWEST_STARS; stars <= STORE_LEGENDARY_STAR_MAX; stars++)
            distinct +=
                StorePackHasStarGuarantee(&store->packs[i], stars) && !StoreStarCounterSeenBefore(store, i, stars);
    if (distinct > PLAYER_STAR_GUARANTEE_CAPACITY)
        TraceLog(LOG_FATAL, "Store: %d star guarantee counters do not fit a save", distinct);
}

void StoreInitialize(Store *store, const char *config_path, const char *catalog_path) {
    memset(store, 0, sizeof(*store));
    store->config_root = JsonLoadFile(config_path);
    if (JsonInt(store->config_root, "version") != 3) TraceLog(LOG_FATAL, "Store: unsupported config version");
    store->rotation_days = JsonInt(store->config_root, "flash_days");
    const cJSON *voucher = NULL;
    cJSON_ArrayForEach(voucher, cJSON_GetObjectItemCaseSensitive(store->config_root, "vouchers")) {
        if (store->voucher_count >= PLAYER_VOUCHER_CAPACITY) TraceLog(LOG_FATAL, "Store: too many vouchers");
        store->voucher_icons[store->voucher_count++] = JsonStr(voucher, "icon");
    }
    store_voucher_kinds = store->voucher_count;
    const cJSON *pack = NULL;
    cJSON_ArrayForEach(pack, cJSON_GetObjectItemCaseSensitive(store->config_root, "packs")) {
        if (store->pack_count >= STORE_PACK_CAPACITY) TraceLog(LOG_FATAL, "Store: too many packs in %s", config_path);
        StoreLoadPack(store, &store->packs[store->pack_count++], pack);
    }
    StoreCountRotations(store);
    StoreValidatePityCounters(store);
    StoreValidateStarGuaranteeCounters(store);
    const cJSON *gem_skus = cJSON_GetObjectItemCaseSensitive(store->config_root, "gem_skus");
    if (!cJSON_IsArray(gem_skus) || cJSON_GetArraySize(gem_skus) != STORE_GEM_SKU_COUNT)
        TraceLog(LOG_FATAL, "Store: expected %d gem skus in %s", STORE_GEM_SKU_COUNT, config_path);
    for (int i = 0; i < STORE_GEM_SKU_COUNT; i++)
        StoreLoadGemSku(&store->gem_skus[i], cJSON_GetArrayItem(gem_skus, i), i);

    store->catalog_root = CharacterCatalogAddCustomHeroes(JsonLoadFile(catalog_path));
    store->catalog = cJSON_GetObjectItemCaseSensitive(store->catalog_root, "characters");
    if (!cJSON_IsArray(store->catalog)) TraceLog(LOG_FATAL, "Store: catalog has no characters array");
    StoreBuildRarityPools(store);
    StoreValidateHeroPools(store);
    PackSceneInitialize(&store->opening_scene);
    PackFxInitialize(&store->opening_fx);
    PackHeroInitialize(&store->opening_hero, HOD_CACHE "char_pack");

    store->card = GuiTex(GUI_STORE_CARD);
    store->plate = GuiTex(GUI_STORE_PLATE);
    store->category_frame = GuiTex(GUI_STORE_CATEGORY_FRAME);
    store->category_frame_featured = GuiTex(GUI_STORE_CATEGORY_FRAME_FEATURED);
    store->category_frame_featured_is_5x = GuiTexFrom5x(GUI_STORE_CATEGORY_FRAME_FEATURED);
    store->category_art[STORE_TILE_FEATURED] = GuiTex(GUI_STORE_CATEGORY_FEATURED);
    store->category_art[STORE_TILE_HEROES] = GuiTex(GUI_STORE_CATEGORY_HEROES);
    store->category_art[STORE_TILE_ITEMS] = GuiTex(GUI_STORE_CATEGORY_ITEMS);
    store->category_art[STORE_TILE_GEMS] = GuiTex(GUI_STORE_CATEGORY_GEMS);
    store->category_art[STORE_TILE_VAULT] = GuiTex(GUI_STORE_CATEGORY_VAULT);
    store->timer_banner = GuiTex(GUI_STORE_TIMER_BANNER);
    store->timer_icon = GuiTex(GUI_STORE_TIMER_ICON);
    store->scroll_arrow = GuiTex(GUI_STORE_SCROLL_ARROW);
    store->currency_gold = GuiTex(GUI_HUD_GOLD);
    store->currency_gems = GuiTex(GUI_STORE_CURRENCY_GEMS);
    store->gem_card = GuiTex(GUI_STORE_GEM_CARD);
    store->gem_coin = GuiTex(GUI_STORE_GEM_COIN);
    store->gem_quest = GuiTex(GUI_STORE_GEM_QUEST);
    store->gem_info_frame = GuiTex(GUI_STORE_GEM_INFO_FRAME);
    store->banner_tex = GuiTex(GUI_STORE_BANNER);
    for (int i = 0; i < STORE_GEM_SKU_COUNT; i++) store->gem_icons[i] = GuiTex(GUI_STORE_GEM_ICON_0 + i);
    store->info_icon = GuiTex(GUI_STORE_INFO_ICON);
    store->info_icon_on = GuiTex(GUI_STORE_INFO_ICON_ON);
    store->title_font = GuiFont(FNT_COOL);
    store->body_font = GuiFont(FNT_MENU);

    store->close = ButtonLoad(GUI_BTN_CLOSE, GUI_BTN_CLOSE);
    ButtonSetClickSound(&store->close, SND_UI_POPUP_CLOSE);
    store->back = ButtonLoad(GUI_STORE_BACK, GUI_STORE_BACK);
    ButtonSetClickSound(&store->back, SND_UI_TAB);
    for (int i = 0; i < store->pack_count; i++) {
        store->buy[i] = ButtonLoad(GUI_STORE_BUY, GUI_STORE_BUY_ON);
        ButtonDisableClickSound(&store->buy[i]);
    }
    store->item_details = -1;
    store->pack_bonus_count = 0;
    store->next =
        ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, LocGet("NEXT"), store->title_font, (Vector2){0.5f, 0.5f}, 0.34f);
    store->skip =
        ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, LocGet("SKIP"), store->title_font, (Vector2){0.5f, 0.5f}, 0.29f);
    store->done =
        ButtonLoadText(GUI_BTN_GREY, GUI_BTN_GREY_ON, LocGet("DONE"), store->title_font, (Vector2){0.5f, 0.5f}, 0.34f);
    store->buy_again = ButtonLoadText(
        GUI_BTN_GOLD, GUI_BTN_GOLD_ON, LocGet("BUY_ANOTHER"), store->title_font, (Vector2){0.5f, 0.5f}, 0.27f
    );
    store->item_done = ButtonLoadText(
        GUI_BTN_GOLD, GUI_BTN_GOLD_ON, LocGet("RUNE_REVEAL_DONE"), store->title_font, (Vector2){0.5f, 0.5f}, 0.4f
    );
    store->item_again = ButtonLoadText(
        GUI_BTN_GREY,
        GUI_BTN_GREY_ON,
        LocGet("RUNE_REVEAL_BUY_ANOTHER"),
        store->title_font,
        (Vector2){0.5f, 0.5f},
        0.36f
    );
    store->nav_train = ButtonLoad(GUI_BTN_PACK_TRAIN, GUI_BTN_PACK_TRAIN_ON);
    store->nav_runes = ButtonLoad(GUI_BTN_PACK_RUNES, GUI_BTN_PACK_RUNES_ON);
    store->nav_squad = ButtonLoad(GUI_BTN_PACK_SQUAD, GUI_BTN_PACK_SQUAD_ON);
    store->dialog_ok = ButtonLoadText(
        GUI_BTN_GOLD, GUI_BTN_GOLD_ON, LocGet("MAIN_MESSAGE_DIALOG_OK"), store->title_font, (Vector2){0.5f, 0.5f}, 0.34f
    );
    store->dialog_cancel = ButtonLoadText(
        GUI_BTN_GREY, GUI_BTN_GREY_ON, LocGet("FORTIFY_CANCEL_BUTTON"), store->title_font, (Vector2){0.5f, 0.5f}, 0.3f
    );
    store->gem_confirm = ButtonLoadText(
        GUI_BTN_GOLD,
        GUI_BTN_GOLD_ON,
        LocGet("MAIN_MESSAGE_DIALOG_CONFIRM"),
        store->title_font,
        (Vector2){0.5f, 0.5f},
        0.34f
    );
    store->gem_cancel = ButtonLoadText(
        GUI_BTN_GREY, GUI_BTN_GREY_ON, LocGet("FORTIFY_CANCEL_BUTTON"), store->title_font, (Vector2){0.5f, 0.5f}, 0.34f
    );
    store->gem_claim = ButtonLoadText(
        GUI_BTN_GOLD,
        GUI_BTN_GOLD_ON,
        LocGet("ALLY_CODE_INCENTIVE_CLAIM_BUTTON"),
        store->title_font,
        (Vector2){0.5f, 0.5f},
        0.34f
    );
    ButtonDisableClickSound(&store->gem_claim);
    store->view = STORE_VIEW_LANDING;
    store->return_view = STORE_VIEW_HEROES;
    store->info_pack = -1;
    store->glowing_pack = STORE_NO_GLOWING_PACK;
    store->awaiting_pack = STORE_NO_SERVER_PURCHASE;
    store->awaiting_ticket = BACKEND_NO_TICKET;
}

void StoreDestroy(Store *store) {
    PackHeroDestroy(&store->opening_hero);
    PackFxDestroy(&store->opening_fx);
    PackSceneDestroy(&store->opening_scene);
    for (int rarity = RARITY_COMMON; rarity <= RARITY_LEGENDARY; rarity++) {
        if (store->rarity_pool[rarity]) MemFree((void *)store->rarity_pool[rarity]);
        store->rarity_pool[rarity] = NULL;
        store->rarity_pool_count[rarity] = 0;
    }
    cJSON_Delete(store->catalog_root);
    cJSON_Delete(store->config_root);
    store->catalog_root = NULL;
    store->config_root = NULL;
}

void StoreOpen(Store *store) {
    store->view = STORE_VIEW_LANDING;
    store->scroll = 0.0f;
    store->dragging = false;
    store->drag_scrolled = false;
    store->bullet_time = 0.0f;
    store->dialog = STORE_DIALOG_NONE;
    store->gem_purchase = STORE_GEM_PURCHASE_IDLE;
    store->info_pack = -1;
    store->glowing_pack = STORE_NO_GLOWING_PACK;
    PackHeroClear(&store->opening_hero);
    store->phase_time = 0.0f;
    store->reveal_hitch_guard_frames = 0;
    store->status_time = 0.0f;
    store->status[0] = '\0';
    store->reward_reveal.active = false;
    GuiSoundPlay(SND_STORE_OPEN);
}

static void StoreEnterPage(Store *store, StoreView target) {
    if (store->view == STORE_VIEW_OPENING || store->view == STORE_VIEW_RESULT) PackHeroClear(&store->opening_hero);
    store->view = target;
    store->scroll = 0.0f;
    store->info_pack = -1;
    store->glowing_pack = STORE_NO_GLOWING_PACK;
    store->dialog = STORE_DIALOG_NONE;
    store->gem_purchase = STORE_GEM_PURCHASE_IDLE;
    store->status_time = 0.0f;
    store->item_details = -1;
}

void StoreShowPage(Store *store, bool gems_page) {
    StoreView target = gems_page ? STORE_VIEW_GEMS : STORE_VIEW_HEROES;
    if (store->view != target) StoreEnterPage(store, target);
}

void StoreShowHeroes(Store *store) {
    StoreEnterPage(store, STORE_VIEW_HEROES);
}

void StoreShowItems(Store *store) {
    StoreEnterPage(store, STORE_VIEW_ITEMS);
}

bool StoreShowsPackOpening(const Store *store) {
    return store->view == STORE_VIEW_OPENING || store->view == STORE_VIEW_RESULT;
}

bool StoreDialogOpen(const Store *store) {
    return store->dialog != STORE_DIALOG_NONE || StoreGemPurchaseActive(store);
}

bool StoreIsOnGemsPage(const Store *store) {
    return store->view == STORE_VIEW_GEMS;
}

bool StoreTopHudVisible(const Store *store) {
    (void)store;
    return true;
}

bool StoreTopHudHomeActive(const Store *store) {
    if (store->view != STORE_VIEW_OPENING && store->view != STORE_VIEW_RESULT) return true;
    return store->view == STORE_VIEW_RESULT && store->reveal_index + 1 >= store->result_count;
}

bool StoreUsesHomeBackground(const Store *store) {
    return store->view != STORE_VIEW_OPENING && store->view != STORE_VIEW_RESULT;
}

static float StoreCameraMix(const Store *store) {
    if (store->view == STORE_VIEW_RESULT) return 1.0f;
    return Clamp(
        (store->phase_time - STORE_OPEN_ROULETTE_END) / (STORE_OPEN_CAMERA_END - STORE_OPEN_ROULETTE_END), 0.0f, 1.0f
    );
}

void StoreDrawWorld(Store *store, Heroes *heroes) {
    bool final = store->view == STORE_VIEW_RESULT;
    PackHeroSetVisible(&store->opening_hero, final);

    float camera_mix = StoreCameraMix(store);
    PackReveal reveal = StoreCurrentReveal(store, heroes);
    PackSceneDraw(&store->opening_scene, camera_mix, store->phase_time, reveal);

    Camera3D camera = PackSceneCamera(camera_mix, reveal.tall);
    float fx_time = final ? STORE_OPEN_COMPLETE + store->result_time : store->phase_time;
    PackFxDraw(&store->opening_fx, camera, fx_time, final, reveal.rarity);
    store->opening_camera = camera;
    PackHeroDraw(&store->opening_hero, camera);
}

static void StoreBeginCurrentResult(Store *store);
static void StoreFinishCurrentResult(Store *store, Heroes *heroes, bool skipped);
static StoreAction StoreFinishRewardStage(Store *store);

StoreAction StoreHandleBack(Store *store, Heroes *heroes) {
    if (StoreGemPurchaseActive(store)) return STORE_ACTION_NONE;
    if (store->dialog != STORE_DIALOG_NONE) {
        store->dialog = STORE_DIALOG_NONE;
        store->dialog_press_armed = false;
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        return STORE_ACTION_NONE;
    }
    switch (store->view) {
        case STORE_VIEW_HEROES:
        case STORE_VIEW_ITEMS:
        case STORE_VIEW_FEATURED:
        case STORE_VIEW_VAULT:
        case STORE_VIEW_GEMS:
            store->view = STORE_VIEW_LANDING;
            store->info_pack = -1;
            GuiSoundPlay(SND_UI_POPUP_CLOSE);
            return STORE_ACTION_NONE;
        case STORE_VIEW_ITEM_REVEAL:
            GuiSoundPlay(SND_UI_POPUP_CLOSE);
            if (store->item_details >= 0) {
                store->item_details = -1;
                return STORE_ACTION_NONE;
            }
            if (store->reward_reveal.active) return StoreFinishRewardStage(store);
            store->view = StorePackReturnView(store, &store->packs[store->selected_pack]);
            return STORE_ACTION_NONE;
        case STORE_VIEW_OPENING:
            StoreFinishCurrentResult(store, heroes, true);
            return STORE_ACTION_NONE;
        case STORE_VIEW_RESULT:
            if (store->reveal_index + 1 < store->result_count) {
                store->reveal_index++;
                store->loaded_reveal_index = -1;
                StoreBeginCurrentResult(store);
            } else if (store->reward_reveal.active) {
                PackHeroClear(&store->opening_hero);
                GuiSoundPlay(SND_UI_POPUP_CLOSE);
                return StoreFinishRewardStage(store);
            } else {
                store->view = store->return_view;
                PackHeroClear(&store->opening_hero);
                GuiSoundPlay(SND_UI_POPUP_CLOSE);
            }
            return STORE_ACTION_NONE;
        case STORE_VIEW_LANDING:
        default:
            GuiSoundPlay(SND_UI_POPUP_CLOSE);
            return STORE_ACTION_CLOSE;
    }
}

static const cJSON *StoreRandomDefinition(Store *store, Rarity rarity, uint32_t *rng) {
    int count = store->rarity_pool_count[rarity];
    return count > 0 ? store->rarity_pool[rarity][StoreRngRange(rng, count)] : NULL;
}

static const cJSON *StoreRandomTaggedDefinition(const Store *store, const char *tag, Rarity rarity, uint32_t *rng) {
    int pick = StoreRngRange(rng, StoreTaggedPoolCount(store, tag, rarity));
    const cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, (cJSON *)store->catalog) {
        if (!StoreHeroDefinitionInPool(entry, tag, rarity)) continue;
        if (pick-- == 0) return entry;
    }
    return NULL;
}

static bool StoreDefinitionAlreadyRolled(const cJSON *definition, const cJSON *const *definitions, int count) {
    for (int i = 0; i < count; i++)
        if (definitions[i] == definition) return true;
    return false;
}

static bool
StoreHeroOwnedOrRolled(const Player *player, const cJSON *definition, const cJSON *const *rolled, int rolled_count) {
    if (StoreDefinitionAlreadyRolled(definition, rolled, rolled_count)) return true;
    const char *id = JsonStr(definition, "id");
    for (int i = 0; i < player->roster_count; i++)
        if (!strcmp(player->roster[i].id, id)) return true;
    return false;
}

typedef struct {
    const Player *player;
    const cJSON *const *rolled;
    int rolled_count;
} StoreRollHistory;

static bool StoreLegendaryCandidate(const cJSON *definition, int stars, bool unowned_only, StoreRollHistory history) {
    if (StoreDefinitionStars(definition) != stars) return false;
    return !unowned_only || !StoreHeroOwnedOrRolled(history.player, definition, history.rolled, history.rolled_count);
}

static int StoreLegendaryCandidateCount(const Store *store, int stars, bool unowned_only, StoreRollHistory history) {
    int count = 0;
    for (int i = 0; i < store->rarity_pool_count[RARITY_LEGENDARY]; i++)
        count += StoreLegendaryCandidate(store->rarity_pool[RARITY_LEGENDARY][i], stars, unowned_only, history);
    return count;
}

typedef struct {
    Rarity rarity;
    int lowest_stars;
} StoreHeroSlot;

static int StoreRollLegendaryStars(
    const Store *store, const StorePackDef *pack, StoreRollHistory history, int lowest_stars, uint32_t *rng
) {
    int allowed[STORE_LEGENDARY_STAR_MAX + 1] = {0};
    int weights[STORE_LEGENDARY_STAR_MAX + 1] = {0};
    int total = 0;
    for (int stars = lowest_stars; stars <= STORE_LEGENDARY_STAR_MAX; stars++) {
        allowed[stars] = pack->legendary_star_weights[stars];
        bool open =
            !pack->legendary_no_dupe_across_stars || StoreLegendaryCandidateCount(store, stars, true, history) > 0;
        weights[stars] = open ? allowed[stars] : 0;
        total += weights[stars];
    }
    if (total == 0) {
        memcpy(weights, allowed, sizeof(weights));
        total = StoreStarWeightFrom(pack, lowest_stars);
    }
    int roll = StoreRngRange(rng, total);
    for (int stars = STORE_LEGENDARY_STAR_MIN; stars <= STORE_LEGENDARY_STAR_MAX; stars++) {
        if (roll < weights[stars]) return stars;
        roll -= weights[stars];
    }
    return STORE_LEGENDARY_STAR_MAX;
}

static const cJSON *StoreRandomLegendary(
    Store *store, const StorePackDef *pack, StoreRollHistory history, int lowest_stars, uint32_t *rng
) {
    int stars = StoreRollLegendaryStars(store, pack, history, lowest_stars, rng);
    bool unowned_only = StoreLegendaryCandidateCount(store, stars, true, history) > 0;
    int pick = StoreRngRange(rng, StoreLegendaryCandidateCount(store, stars, unowned_only, history));
    for (int i = 0; i < store->rarity_pool_count[RARITY_LEGENDARY]; i++) {
        const cJSON *definition = store->rarity_pool[RARITY_LEGENDARY][i];
        if (StoreLegendaryCandidate(definition, stars, unowned_only, history) && pick-- == 0) return definition;
    }
    return NULL;
}

static const cJSON *StorePackDefinition(
    Store *store,
    const StorePackDef *pack,
    const Player *player,
    StoreHeroSlot slot,
    const cJSON *const *rolled,
    int rolled_count,
    uint32_t *rng
) {
    if (pack->pool_tag[0]) return StoreRandomTaggedDefinition(store, pack->pool_tag, slot.rarity, rng);
    if (slot.rarity == RARITY_LEGENDARY)
        return StoreRandomLegendary(
            store, pack, (StoreRollHistory){player, rolled, rolled_count}, slot.lowest_stars, rng
        );
    return StoreRandomDefinition(store, slot.rarity, rng);
}

static const cJSON *StoreRollPackDefinition(
    Store *store,
    const StorePackDef *pack,
    const Player *player,
    StoreHeroSlot slot,
    const cJSON *const *rolled,
    int count,
    uint32_t *rng
) {
    const cJSON *definition = StorePackDefinition(store, pack, player, slot, rolled, count, rng);
    for (int attempt = 0; pack->unique_heroes && attempt < STORE_UNIQUE_HERO_REROLLS &&
                          StoreDefinitionAlreadyRolled(definition, rolled, count);
         attempt++)
        definition = StorePackDefinition(store, pack, player, slot, rolled, count, rng);
    return definition;
}

static int StorePackSlotLowestStars(const StorePackDef *pack, int rolled_slot, int guaranteed_stars) {
    bool pity_slot = rolled_slot == StorePackGuaranteedSlots(pack) - pack->fixed_hero_count;
    return guaranteed_stars && pity_slot ? guaranteed_stars : STORE_LEGENDARY_STAR_MIN;
}

static Rarity StorePackSlotRarity(const StorePackDef *pack, int rolled_slot, bool pity, uint32_t *rng) {
    int legendary_end = pack->guaranteed_legendary;
    int epic_end = legendary_end + pack->guaranteed_epic;
    int rare_end = epic_end + pack->guaranteed_rare;
    if (rolled_slot < legendary_end || (pity && rolled_slot == rare_end)) return RARITY_LEGENDARY;
    if (rolled_slot < epic_end) return RARITY_EPIC;
    if (rolled_slot < rare_end) return RARITY_RARE;
    return StoreRollRarity(pack, rng);
}

static bool StoreRuneFamilyMatches(const RuneDef *def, const StoreRuneSlot *slot) {
    for (int i = 0; i < slot->family_count; i++)
        if (!strcmp(def->family, slot->families[i])) return true;
    return slot->family_count == 0;
}

static bool StoreRuneSlotAccepts(const StoreRuneSlot *slot, const RuneDef *def) {
    return RuneDefRollable(def) && def->rarity >= slot->min_rarity && def->rarity <= slot->max_rarity &&
           StoreRuneFamilyMatches(def, slot);
}

int StoreRollRune(const StoreRuneSlot *slot, uint32_t *rng) {
    int candidates[RUNE_CATALOG_CAPACITY];
    int count = 0;
    for (int i = 0; i < RuneCatalogCount(); i++)
        if (StoreRuneSlotAccepts(slot, RuneDefAt(i))) candidates[count++] = i;
    return count > 0 ? candidates[StoreRngRange(rng, count)] : -1;
}

static void StoreAddPackBonus(Store *store, bool rune, int def) {
    if (def < 0 || store->pack_bonus_count >= STORE_MAX_PACK_BONUSES) return;
    store->pack_bonuses[store->pack_bonus_count++] = (StorePackBonus){.rune = rune, .def = def};
}

static void
StoreRollPackRunes(Store *store, const StorePackDef *pack, uint32_t *rng, PlayerRunes *runes, long long now) {
    StoreRuneSlot slot = {.min_rarity = pack->rune_min_rarity, .max_rarity = pack->rune_max_rarity};
    for (int i = 0; i < pack->rune_count; i++) {
        if (StoreRngRange(rng, 100) >= pack->rune_chance_pct) continue;
        int def = StoreRollRune(&slot, rng);
        if (def >= 0 && RuneGrant(runes, def, now)) StoreAddPackBonus(store, true, def);
    }
}

static int StoreRollBonusGear(const StorePackDef *pack, uint32_t *rng) {
    if (StoreRngRange(rng, 100) >= pack->gear_chance_pct) return -1;
    GearPackDef roll = {.min_rarity = pack->gear_min_rarity, .max_rarity = pack->gear_max_rarity};
    return GearRollFromPack(&roll, rng);
}

static void StoreRollWinVoucher(Player *player) {
    if (store_voucher_kinds <= 0) return;
    int chance_pct = STORE_VOUCHER_WIN_DROP_PCT + RenownPerkValue(&player->renown, RENOWN_PERK_VOUCHER);
    if (StoreRngRange(&player->store_rng_state, 100) >= chance_pct) return;
    int voucher = StoreRngRange(&player->store_rng_state, store_voucher_kinds);
    if (player->pack_vouchers[voucher] < INT_MAX) player->pack_vouchers[voucher]++;
}

static void StoreRollWinKey(Player *player) {
    int chance_pct = RenownPerkValue(&player->renown, RENOWN_PERK_KEY);
    if (chance_pct <= 0 || StoreRngRange(&player->store_rng_state, 100) >= chance_pct) return;
    PlayerAddKey(player, StoreRngRange(&player->store_rng_state, NEXUS_KEY_COUNT));
}

void StoreAwardWinDrops(Player *player) {
    StoreRollWinVoucher(player);
    StoreRollWinKey(player);
}

static void StoreOpenDialog(Store *store, StoreDialog dialog) {
    store->dialog = dialog;
    store->dialog_press_armed = false;
    GuiSoundPlay(SND_STORE_ERROR);
}

static int StoreItemRarity(const Store *store, int def) {
    if (store->item_kind == STORE_KIND_RUNE) return RuneDefAt(def)->rarity;
    return def == GEAR_ROLL_TOME ? GEAR_RARITY_COUNT : GearDefAt(def)->rarity;
}

static const char *StoreItemIconName(const Store *store, int def) {
    if (store->item_kind == STORE_KIND_RUNE) return RuneDefAt(def)->icon;
    return def == GEAR_ROLL_TOME ? STORE_TOME_ICON_NAME : GearDefAt(def)->icon;
}

static int StoreCompareItemResults(const Store *store, const StoreItemResult *a, const StoreItemResult *b) {
    int rarity = StoreItemRarity(store, a->def) - StoreItemRarity(store, b->def);
    if (rarity != 0) return rarity;
    if (a->newly_owned != b->newly_owned) return a->newly_owned ? 1 : -1;
    return strcmp(StoreItemIconName(store, a->def), StoreItemIconName(store, b->def));
}

static void StoreSortItemResults(Store *store) {
    for (int i = 1; i < store->item_result_count; i++) {
        StoreItemResult result = store->item_results[i];
        int j = i - 1;
        while (j >= 0 && StoreCompareItemResults(store, &store->item_results[j], &result) > 0) {
            store->item_results[j + 1] = store->item_results[j];
            j--;
        }
        store->item_results[j + 1] = result;
    }
}

static void StoreBeginItemReveal(Store *store, int pack_index, StorePackKind kind, int count) {
    store->selected_pack = pack_index;
    store->item_kind = kind;
    store->item_result_count = count;
    StoreSortItemResults(store);
    for (int i = 0; i < count; i++) {
        store->item_results[i].details_shown = false;
        store->item_results[i].age = STORE_REVEAL_NOT_STARTED;
    }
    store->item_details = -1;
    store->item_details_pending = -1;
    store->item_details_armed = false;
    store->item_reveal_next = 0;
    store->item_reveal_wait = 0.0f;
    store->view = STORE_VIEW_ITEM_REVEAL;
    GuiSoundPlay(SND_PACK_RARE);
}

static void StorePurchaseSaveFailed(Store *store) {
    StoreSetStatus(store, LocGet("HODA_STORE_PURCHASE_SAVE_FAILED"));
    GuiSoundPlay(SND_STORE_ERROR);
}

static bool StoreRuneDefOwned(const PlayerRunes *runes, int def) {
    for (int i = 0; i < runes->count; i++)
        if (runes->items[i].def == def) return true;
    return false;
}

static bool StoreTryBuyRunePack(Store *store, Player *player, int pack_index) {
    const StorePackDef *pack = &store->packs[pack_index];
    StoreOffer offer = StoreActiveOffer(pack, player);
    if (RUNE_INVENTORY_CAPACITY - player->runes.count < pack->slot_count) {
        StoreOpenDialog(store, STORE_DIALOG_ROSTER_FULL);
        return false;
    }
    if (!StoreOfferAffordable(offer, player)) {
        StoreOpenDialog(store, STORE_DIALOG_CANT_AFFORD);
        return false;
    }
    static PlayerRunes old_runes;
    static Player old_wallet;
    old_runes = player->runes;
    old_wallet = *player;
    uint32_t rng = player->store_rng_state;
    long long now = RuneNow();
    int defs[STORE_RUNE_PACK_SLOTS];
    for (int i = 0; i < pack->slot_count; i++) {
        defs[i] = StoreRollRune(&pack->slots[i], &rng);
        if (defs[i] < 0 || !RuneGrant(&player->runes, defs[i], now)) {
            player->runes = old_runes;
            StoreSetStatus(store, LocGet("HODA_STORE_PACK_UNAVAILABLE"));
            GuiSoundPlay(SND_STORE_ERROR);
            return false;
        }
    }
    StoreOfferPay(offer, player);
    player->store_rng_state = rng;
    if (!ProgressionSave(player)) {
        *player = old_wallet;
        StorePurchaseSaveFailed(store);
        return false;
    }
    for (int i = 0; i < pack->slot_count; i++)
        store->item_results[i] = (StoreItemResult){defs[i], !StoreRuneDefOwned(&old_runes, defs[i]), false, 0.0f};
    StoreBeginItemReveal(store, pack_index, STORE_KIND_RUNE, pack->slot_count);
    return true;
}

static int StoreCopyGearResults(Store *store, const GearPackDef *pack, const int *rolled) {
    int count = 0;
    for (int i = 0; i < GEAR_PACK_MAX_ROLLS && i <= pack->count; i++)
        if (rolled[i] != GEAR_ROLL_NONE) store->item_results[count++] = (StoreItemResult){rolled[i], true, false, 0.0f};
    return count;
}

static bool StoreTryBuyGearPack(Store *store, Player *player, int pack_index) {
    const GearPackDef *pack = GearPackAt(store->packs[pack_index].gear_pack);
    int old_gold = player->gold, old_gems = player->gems, old_tomes = player->gear.tomes;
    uint32_t old_rng = player->store_rng_state;
    int rolled[GEAR_PACK_MAX_ROLLS];
    if (!PlayerBuyGearPack(player, pack, rolled)) {
        StoreOpenDialog(store, STORE_DIALOG_CANT_AFFORD);
        return false;
    }
    if (!ProgressionSave(player)) {
        for (int i = 0; i < pack->count; i++) player->gear.counts[rolled[i]]--;
        player->gear.tomes = old_tomes;
        player->gold = old_gold;
        player->gems = old_gems;
        player->store_rng_state = old_rng;
        StorePurchaseSaveFailed(store);
        return false;
    }
    StoreBeginItemReveal(store, pack_index, STORE_KIND_GEAR, StoreCopyGearResults(store, pack, rolled));
    return true;
}

static void StoreSortResults(const cJSON **definitions, Rarity *rarities, int count) {
    for (int i = 1; i < count; i++) {
        const cJSON *definition = definitions[i];
        Rarity rarity = rarities[i];
        int j = i - 1;
        while (j >= 0 && rarities[j] > rarity) {
            definitions[j + 1] = definitions[j];
            rarities[j + 1] = rarities[j];
            j--;
        }
        definitions[j + 1] = definition;
        rarities[j + 1] = rarity;
    }
}

static bool StoreScriptedDefinitions(
    const Store *store, const TutorialPackReward *reward, int count, const cJSON **definitions, Rarity *rarities
) {
    if (!reward || reward->hero_count != count) return false;
    for (int i = 0; i < count; i++) {
        definitions[i] = CatalogFindCharacter(store->catalog, reward->heroes[i]);
        if (!definitions[i]) {
            TraceLog(LOG_WARNING, "Store: tutorial hero %s is not in the catalog", reward->heroes[i]);
            return false;
        }
        rarities[i] = RarityFromString(JsonStr(definitions[i], "rarity"));
    }
    return true;
}

static int StoreGrantScriptedRune(const TutorialPackReward *reward, PlayerRunes *runes) {
    if (!reward->rune[0]) return -1;
    int def = RuneDefIndex(reward->rune);
    return def >= 0 && RuneGrant(runes, def, RuneNow()) ? def : -1;
}

static void StoreBeginHeroRevealOf(Store *store, int pack_index, const int *roster_indices, int count) {
    store->selected_pack = pack_index;
    store->return_view = pack_index >= 0 ? StorePackReturnView(store, &store->packs[pack_index]) : STORE_VIEW_HEROES;
    store->result_count = count;
    for (int i = 0; i < count; i++) store->result_roster_indices[i] = roster_indices[i];
    store->reveal_index = 0;
    store->loaded_reveal_index = -1;
    store->status_time = 0.0f;
    StoreBeginCurrentResult(store);
}

static void StoreBeginHeroReveal(Store *store, int pack_index, int first_index, int count) {
    int roster_indices[STORE_MAX_RESULTS];
    for (int i = 0; i < count; i++) roster_indices[i] = first_index + i;
    StoreBeginHeroRevealOf(store, pack_index, roster_indices, count);
}

void StoreRevealGrantedHeroes(Store *store, int first_index, int count) {
    store->pack_bonus_count = 0;
    store->reward_reveal.active = false;
    StoreBeginHeroReveal(store, -1, first_index, count);
}

static bool StoreBeginNextRewardStage(Store *store) {
    StoreRewardReveal *reveal = &store->reward_reveal;
    while (reveal->active && reveal->stage < STORE_REWARD_STAGE_DONE) {
        StoreRewardStage stage = reveal->stage++;
        if (stage == STORE_REWARD_STAGE_HEROES) {
            if (reveal->hero_count == 0) continue;
            store->pack_bonus_count = 0;
            StoreBeginHeroRevealOf(store, -1, reveal->heroes, reveal->hero_count);
            return true;
        }
        bool gear = stage == STORE_REWARD_STAGE_GEAR;
        int count = gear ? reveal->gear_count : reveal->rune_count;
        if (count == 0) continue;
        memcpy(store->item_results, gear ? reveal->gear : reveal->runes, (size_t)count * sizeof(StoreItemResult));
        StoreBeginItemReveal(store, -1, gear ? STORE_KIND_GEAR : STORE_KIND_RUNE, count);
        return true;
    }
    reveal->active = false;
    return false;
}

static StoreAction StoreFinishRewardStage(Store *store) {
    if (StoreBeginNextRewardStage(store)) return STORE_ACTION_NONE;
    store->view = STORE_VIEW_LANDING;
    return STORE_ACTION_REWARDS_SHOWN;
}

static int StoreRewardItems(StoreItemResult *results, const int *defs, const bool *newly_owned, int count) {
    int kept = count < STORE_MAX_ITEM_RESULTS ? count : STORE_MAX_ITEM_RESULTS;
    for (int i = 0; i < kept; i++) results[i] = (StoreItemResult){defs[i], newly_owned[i], false, 0.0f};
    return kept;
}

bool StoreRevealRewards(
    Store *store,
    const int *heroes,
    int hero_count,
    const int *gear,
    const bool *gear_new,
    int gear_count,
    const int *runes,
    const bool *runes_new,
    int rune_count
) {
    StoreRewardReveal *reveal = &store->reward_reveal;
    *reveal = (StoreRewardReveal){.active = true, .stage = STORE_REWARD_STAGE_HEROES};
    reveal->hero_count = hero_count < STORE_MAX_RESULTS ? hero_count : STORE_MAX_RESULTS;
    memcpy(reveal->heroes, heroes, (size_t)reveal->hero_count * sizeof(int));
    reveal->gear_count = StoreRewardItems(reveal->gear, gear, gear_new, gear_count);
    reveal->rune_count = StoreRewardItems(reveal->runes, runes, runes_new, rune_count);
    store->dialog = STORE_DIALOG_NONE;
    store->status_time = 0.0f;
    return StoreBeginNextRewardStage(store);
}

static bool StoreTryBuyHeroPack(Store *store, Player *player, Heroes *heroes, int pack_index) {
    const StorePackDef *pack = &store->packs[pack_index];
    StoreOffer offer = StoreActiveOffer(pack, player);
    int counter = pack->opened_counter;
    if (!PlayerRosterHasCapacity(player, pack->hero_count)) {
        StoreOpenDialog(store, STORE_DIALOG_ROSTER_FULL);
        return false;
    }
    if (!StoreOfferAffordable(offer, player)) {
        StoreOpenDialog(store, STORE_DIALOG_CANT_AFFORD);
        return false;
    }
    const char *pity_counter = StorePackPityCounter(pack);
    if (player->store_opened_total == INT_MAX || player->store_opened_by_pack[counter] == INT_MAX ||
        (pack->legendary_pity_packs > 0 && !PlayerCanTrackPackPity(player, pity_counter)) ||
        !StoreCanTrackStarCounters(pack, player)) {
        StoreSetStatus(store, LocGet("HODA_STORE_COUNTER_LIMIT"));
        GuiSoundPlay(SND_STORE_ERROR);
        return false;
    }

    uint32_t rng = player->store_rng_state;
    int old_roster_count = player->roster_count;
    uint64_t old_next_instance_id = player->next_instance_id;
    int old_gold = player->gold;
    int old_gems = player->gems;
    uint32_t old_rng = player->store_rng_state;
    int old_opened_total = player->store_opened_total;
    int old_opened_pack = player->store_opened_by_pack[counter];
    int old_packs_since_legendary = PlayerPacksSinceLegendary(player, pity_counter);
    StoreStarCounters old_star_counters = StoreReadStarCounters(pack, player);
    int old_vouchers[PLAYER_VOUCHER_CAPACITY];
    memcpy(old_vouchers, player->pack_vouchers, sizeof(old_vouchers));
    const cJSON *definitions[STORE_MAX_RESULTS] = {0};
    Rarity rarities[STORE_MAX_RESULTS] = {0};
    int guaranteed_stars = StoreDueStarGuarantee(pack, old_star_counters);
    bool legendary_due = StorePackPityDue(pack, old_packs_since_legendary) || guaranteed_stars;
    for (int i = 0; i < pack->hero_count; i++) {
        if (i < pack->fixed_hero_count) {
            definitions[i] = CatalogFindCharacter(store->catalog, pack->fixed_heroes[i]);
            rarities[i] = definitions[i] ? RarityFromString(JsonStr(definitions[i], "rarity")) : RARITY_COMMON;
        } else {
            int rolled_slot = i - pack->fixed_hero_count;
            rarities[i] = StorePackSlotRarity(pack, rolled_slot, legendary_due, &rng);
            StoreHeroSlot slot = {rarities[i], StorePackSlotLowestStars(pack, rolled_slot, guaranteed_stars)};
            definitions[i] = StoreRollPackDefinition(store, pack, player, slot, definitions, i, &rng);
        }
        if (!definitions[i]) {
            StoreSetStatus(store, LocGet("HODA_STORE_PACK_UNAVAILABLE"));
            GuiSoundPlay(SND_STORE_ERROR);
            return false;
        }
    }
    const TutorialPackReward *scripted = TutorialScriptedPack(pack->id);
    if (!StoreScriptedDefinitions(store, scripted, pack->hero_count, definitions, rarities)) scripted = NULL;
    bool tracks_pity = !scripted && pack->legendary_pity_packs > 0;
    int packs_since_legendary = StorePacksSinceLegendaryAfter(old_packs_since_legendary, rarities, pack->hero_count);
    StoreStarCounters star_counters = StoreStarCountersAfter(pack, old_star_counters, guaranteed_stars);
    if (pack->hero_count > 1) StoreSortResults(definitions, rarities, pack->hero_count);

    int first_index = -1;
    if (!PlayerRosterAppendDefinitions(player, definitions, pack->hero_count, &first_index)) {
        StoreSetStatus(store, LocGet("HODA_STORE_ROSTER_ADD_FAILED"));
        GuiSoundPlay(SND_STORE_ERROR);
        return false;
    }
    if (scripted) TutorialRecordMockStorePurchase(player, first_index, pack->hero_count);
    StoreOfferPay(offer, player);
    static PlayerRunes old_runes;
    old_runes = player->runes;
    store->pack_bonus_count = 0;
    if (scripted)
        StoreAddPackBonus(store, true, StoreGrantScriptedRune(scripted, &player->runes));
    else
        StoreRollPackRunes(store, pack, &rng, &player->runes, RuneNow());
    int pack_gear = scripted ? -1 : StoreRollBonusGear(pack, &rng);
    if (pack_gear >= 0) GearGrant(&player->gear, pack_gear);
    StoreAddPackBonus(store, false, pack_gear);

    player->store_rng_state = rng;
    player->store_opened_total++;
    player->missions.counters[MISSION_STAT_SUMMONED] += pack->hero_count;
    TimedQuestsCount(&player->timed_quests, TIMED_QUEST_STAT_SUMMONED, pack->hero_count, ServerNow());
    player->store_opened_by_pack[counter]++;
    if (tracks_pity) PlayerSetPacksSinceLegendary(player, pity_counter, packs_since_legendary);
    if (!scripted) StoreWriteStarCounters(pack, player, star_counters);

    if (!ProgressionSave(player)) {
        PlayerRosterClearRange(player, old_roster_count, player->roster_count);
        player->runes = old_runes;
        if (pack_gear >= 0) player->gear.counts[pack_gear]--;
        store->pack_bonus_count = 0;
        player->roster_count = old_roster_count;
        player->next_instance_id = old_next_instance_id;
        player->gold = old_gold;
        player->gems = old_gems;
        memcpy(player->pack_vouchers, old_vouchers, sizeof(old_vouchers));
        player->store_rng_state = old_rng;
        player->store_opened_total = old_opened_total;
        player->store_opened_by_pack[counter] = old_opened_pack;
        if (tracks_pity) PlayerSetPacksSinceLegendary(player, pity_counter, old_packs_since_legendary);
        if (!scripted) StoreWriteStarCounters(pack, player, old_star_counters);
        StorePurchaseSaveFailed(store);
        return false;
    }

    if (!HeroesSyncRoster(heroes, player)) TraceLog(LOG_FATAL, "Store: persisted roster cannot sync to Heroes");
    StoreBeginHeroReveal(store, pack_index, first_index, pack->hero_count);
    TutorialRaise(TUTORIAL_EVENT_UNIT_PURCHASE_SUCCEEDED);
    return true;
}

static const char *StoreOfferCurrency(StoreOffer offer) {
    if (offer.voucher >= 0) return "voucher";
    return offer.gems ? "gems" : "gold";
}

static bool StoreServerPurchaseFits(Store *store, const Player *player, const StorePackDef *pack, StoreOffer offer) {
    bool fits = true;
    if (pack->kind == STORE_KIND_HERO) fits = PlayerRosterHasCapacity(player, pack->hero_count);
    if (pack->kind == STORE_KIND_RUNE) fits = RUNE_INVENTORY_CAPACITY - player->runes.count >= pack->slot_count;
    if (!fits) {
        StoreOpenDialog(store, STORE_DIALOG_ROSTER_FULL);
        return false;
    }
    if (!StoreOfferAffordable(offer, player)) {
        StoreOpenDialog(store, STORE_DIALOG_CANT_AFFORD);
        return false;
    }
    return true;
}

static PlayerRunes store_runes_before_purchase;

static bool StoreRequestServerPurchase(Store *store, Player *player, int pack_index) {
    if (store->awaiting_pack != STORE_NO_SERVER_PURCHASE) return false;
    const StorePackDef *pack = &store->packs[pack_index];
    StoreOffer offer = StoreActiveOffer(pack, player);
    if (!StoreServerPurchaseFits(store, player, pack, offer)) return false;
    if (!ProgressionSave(player)) {
        StorePurchaseSaveFailed(store);
        return false;
    }
    cJSON *fields = cJSON_CreateObject();
    cJSON_AddStringToObject(fields, "pack", pack->id);
    cJSON_AddStringToObject(fields, "currency", StoreOfferCurrency(offer));
    cJSON_AddNumberToObject(fields, "price", offer.price);
    cJSON_AddBoolToObject(fields, "scripted", pack->kind == STORE_KIND_HERO && TutorialScriptedPack(pack->id));
    store->awaiting_ticket = BackendBeginAction(STORE_PURCHASE_ROUTE, fields);
    cJSON_Delete(fields);
    if (store->awaiting_ticket == BACKEND_NO_TICKET) {
        StoreSetStatus(store, LocGet("HODA_STORE_SERVER_BUSY"));
        GuiSoundPlay(SND_STORE_ERROR);
        return false;
    }
    store_runes_before_purchase = player->runes;
    store->awaiting_pack = pack_index;
    return false;
}

static int StoreRosterIndexOfInstance(const Player *player, uint64_t instance_id) {
    for (int i = 0; i < player->roster_count; i++)
        if (player->roster[i].instance_id == instance_id) return i;
    return -1;
}

static int StoreGrantedDef(const cJSON *granted, const char *list, int index, bool rune) {
    const char *id = cJSON_GetStringValue(cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(granted, list), index));
    if (!id) return -1;
    return rune ? RuneDefIndex(id) : GearDefIndex(id);
}

static bool
StoreRevealServerHeroes(Store *store, Player *player, Heroes *heroes, int pack_index, const cJSON *granted) {
    const cJSON *granted_heroes = cJSON_GetObjectItemCaseSensitive(granted, "heroes");
    int count = cJSON_GetArraySize(granted_heroes);
    const cJSON *first = cJSON_GetArrayItem(granted_heroes, 0);
    const cJSON *first_id = cJSON_GetObjectItemCaseSensitive(first, "instance_id");
    int first_index =
        cJSON_IsNumber(first_id) ? StoreRosterIndexOfInstance(player, (uint64_t)first_id->valuedouble) : -1;
    if (count <= 0 || count > STORE_MAX_RESULTS || first_index < 0 || first_index + count > player->roster_count) {
        StoreSetStatus(store, LocGet("HODA_STORE_ROSTER_ADD_FAILED"));
        GuiSoundPlay(SND_STORE_ERROR);
        return false;
    }
    if (!HeroesSyncRoster(heroes, player)) TraceLog(LOG_FATAL, "Store: persisted roster cannot sync to Heroes");
    store->pack_bonus_count = 0;
    for (int i = 0; i < cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(granted, "runes")); i++)
        StoreAddPackBonus(store, true, StoreGrantedDef(granted, "runes", i, true));
    for (int i = 0; i < cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(granted, "gear")); i++)
        StoreAddPackBonus(store, false, StoreGrantedDef(granted, "gear", i, false));
    StoreBeginHeroReveal(store, pack_index, first_index, count);
    TutorialRaise(TUTORIAL_EVENT_UNIT_PURCHASE_SUCCEEDED);
    return true;
}

static void StoreRevealServerItems(Store *store, int pack_index, const cJSON *granted) {
    bool runes = store->packs[pack_index].kind == STORE_KIND_RUNE;
    const cJSON *list = cJSON_GetObjectItemCaseSensitive(granted, runes ? "runes" : "gear");
    int count = 0;
    for (int i = 0; i < cJSON_GetArraySize(list) && count < STORE_MAX_ITEM_RESULTS; i++) {
        int def = StoreGrantedDef(granted, runes ? "runes" : "gear", i, runes);
        if (def < 0) continue;
        bool newly_owned = !runes || !StoreRuneDefOwned(&store_runes_before_purchase, def);
        store->item_results[count++] = (StoreItemResult){def, newly_owned, false, 0.0f};
    }
    if (!runes && cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(granted, "tome")) && count < STORE_MAX_ITEM_RESULTS)
        store->item_results[count++] = (StoreItemResult){GEAR_ROLL_TOME, true, false, 0.0f};
    StoreBeginItemReveal(store, pack_index, runes ? STORE_KIND_RUNE : STORE_KIND_GEAR, count);
}

static void StoreShowServerRefusal(Store *store, int pack_index, const cJSON *response) {
    const char *code = JsonStr(response, "code");
    if (!strcmp(code, "unavailable") && TutorialScriptedPack(store->packs[pack_index].id)) {
        TutorialRaise(TUTORIAL_EVENT_PACK_ALREADY_GIVEN);
        return;
    }
    if (!strcmp(code, "cant_afford")) {
        StoreOpenDialog(store, STORE_DIALOG_CANT_AFFORD);
        return;
    }
    if (!strcmp(code, "inventory_full")) {
        StoreOpenDialog(store, STORE_DIALOG_ROSTER_FULL);
        return;
    }
    if (!strcmp(code, "counter_limit"))
        StoreSetStatus(store, LocGet("HODA_STORE_COUNTER_LIMIT"));
    else if (!strcmp(code, "offer_changed"))
        StoreSetStatus(store, LocGet("HODA_STORE_PRICE_CHANGED"));
    else
        StoreSetStatus(store, LocGet("HODA_STORE_PACK_UNAVAILABLE"));
    GuiSoundPlay(SND_STORE_ERROR);
}

static bool StorePollServerPurchase(Store *store, Player *player, Heroes *heroes) {
    if (store->awaiting_pack == STORE_NO_SERVER_PURCHASE) return false;
    cJSON *response = NULL;
    BackendActionState state = BackendPollAction(store->awaiting_ticket, &response);
    if (state == BACKEND_ACTION_PENDING) return false;
    int pack_index = store->awaiting_pack;
    store->awaiting_ticket = BACKEND_NO_TICKET;
    store->awaiting_pack = STORE_NO_SERVER_PURCHASE;
    bool purchased = false;
    if (state == BACKEND_ACTION_APPLIED) {
        const cJSON *granted = cJSON_GetObjectItemCaseSensitive(response, "granted");
        if (!ProgressionAdoptServerProfile(player, response)) {
            StorePurchaseSaveFailed(store);
        } else if (store->packs[pack_index].kind == STORE_KIND_HERO) {
            purchased = StoreRevealServerHeroes(store, player, heroes, pack_index, granted);
        } else {
            StoreRevealServerItems(store, pack_index, granted);
            purchased = true;
        }
    } else if (state == BACKEND_ACTION_REFUSED) {
        StoreShowServerRefusal(store, pack_index, response);
    } else {
        StoreSetStatus(
            store, LocGet(state == BACKEND_ACTION_CONFLICT ? "HODA_STORE_PROFILE_CHANGED" : "CONNECTION_ERROR_TITLE")
        );
        GuiSoundPlay(SND_STORE_ERROR);
    }
    cJSON_Delete(response);
    return purchased;
}

static bool StoreTryPurchase(Store *store, Player *player, Heroes *heroes, int pack_index) {
    if (pack_index < 0 || pack_index >= store->pack_count) return false;
    if (ProgressionNeedsServer()) return StoreRequestServerPurchase(store, player, pack_index);
    switch (store->packs[pack_index].kind) {
        case STORE_KIND_RUNE:
            return StoreTryBuyRunePack(store, player, pack_index);
        case STORE_KIND_GEAR:
            return StoreTryBuyGearPack(store, player, pack_index);
        default:
            return StoreTryBuyHeroPack(store, player, heroes, pack_index);
    }
}

bool StoreAwaitsServer(const Store *store) {
    return store->awaiting_pack != STORE_NO_SERVER_PURCHASE;
}

bool StoreCanAffordPack(const Store *store, const Player *player, const char *pack_id) {
    for (int i = 0; i < store->pack_count; i++)
        if (!strcmp(store->packs[i].id, pack_id))
            return StoreOfferAffordable(StoreActiveOffer(&store->packs[i], player), player);
    return false;
}

static bool StoreRequestPurchase(Store *store, Player *player, Heroes *heroes, int pack_index) {
    StoreOffer offer = StoreActiveOffer(&store->packs[pack_index], player);
    store->pending_pack = pack_index;
    if (TutorialScriptedPack(store->packs[pack_index].id)) return StoreTryPurchase(store, player, heroes, pack_index);
    if (offer.voucher >= 0 && !StoreOfferAffordable(offer, player)) {
        StoreOpenDialog(store, STORE_DIALOG_VOUCHER);
        return false;
    }
    if (offer.voucher < 0 && offer.gems && StoreOfferAffordable(offer, player)) {
        store->dialog = STORE_DIALOG_CONFIRM_GEMS;
        store->dialog_press_armed = false;
        GuiSoundPlay(SND_STORE_INFO);
        return false;
    }
    return StoreTryPurchase(store, player, heroes, pack_index);
}

static bool StoreInputBlocked(const Store *store) {
    bool details_open = store->view == STORE_VIEW_ITEM_REVEAL && store->item_details >= 0;
    return store->dialog != STORE_DIALOG_NONE || StoreGemPurchaseActive(store) || store->drag_scrolled || details_open;
}

static bool StoreReleasedOn(const Store *store, Rectangle rect) {
    return !StoreInputBlocked(store) && CheckCollisionPointRec(UiMouse(), rect) &&
           IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

static Rectangle StorePlateRect(void) {
    float width = STORE_PLATE_HEIGHT * STORE_PLATE_ASPECT;
    return (Rectangle){(UiWidth() - width) * 0.5f, UiCentredY(STORE_PLATE_TOP), width, STORE_PLATE_HEIGHT};
}

static Rectangle StoreListRect(void) {
    return UiRect(StorePlateRect(), 0.51f, 0.63f, 0.87f, 0.73f);
}

static float StoreCellStride(void) {
    return StoreListRect().height * STORE_CELL_ASPECT;
}

static Rectangle StoreArrowRect(bool left) {
    Rectangle plate = StorePlateRect();
    float height = plate.height * 0.15f;
    return UiRect(plate, left ? 0.0f : 1.0f, 0.5f, height * STORE_ARROW_ASPECT, height);
}

static Rectangle StoreCellPart(Rectangle cell, Rectangle part) {
    return (Rectangle){
        cell.x + part.x * cell.width, cell.y + part.y * cell.height, part.width * cell.width, part.height * cell.height
    };
}

static int StoreDrawPopupChrome(Store *store, const char *title, bool show_back) {
    DrawRectangle(0, 72, (int)UiWidth(), (int)UiHeight() - 72, (Color){0, 0, 0, 132});
    Rectangle popup = StorePlateRect();
    UiDrawTexture(store->plate, popup, WHITE);

    Rectangle title_rect = UiRect(popup, 0.51f, 0.02f, 0.37f, 0.1f);
    StoreDrawCenteredFit(
        store->title_font, title, title_rect, popup.height * STORE_TITLE_TEXT_OF_PLATE, (Color){242, 240, 228, 255}
    );

    float back_size = popup.height * 0.1f;
    float close_size = popup.height * 0.113f;
    int action = 0;
    bool interactive = !StoreInputBlocked(store);
    if (show_back && ButtonDrawEx(&store->back, UiRect(popup, 0.02f, 0.075f, back_size, back_size), interactive))
        action = 2;
    if (ButtonDrawEx(&store->close, UiRect(popup, 0.985f, 0.065f, close_size, close_size), interactive)) action = 1;
    if (!action && UiMouse().y > 72.0f && !CheckCollisionPointRec(UiMouse(), popup) &&
        StoreReleasedOn(store, (Rectangle){0.0f, 72.0f, UiWidth(), UiHeight() - 72.0f})) {
        GuiSoundPlay(SND_UI_POPUP_CLOSE);
        action = 1;
    }
    return action;
}

static void StoreDrawToast(Store *store) {
    if (store->status_time <= 0.0f || !store->status[0]) return;
    float y = store->view == STORE_VIEW_RESULT ? UiBottomY(596.0f) : UiCentredY(660.0f);
    Rectangle toast = {390.0f, y, 500.0f, 42.0f};
    DrawRectangleRounded(toast, 0.24f, 6, (Color){70, 19, 17, 242});
    DrawRectangleLinesEx(toast, 2.0f, (Color){196, 92, 66, 255});
    StoreDrawCenteredFit(store->body_font, store->status, toast, 19.0f, WHITE);
}

static Rectangle StoreTileLabelRect(Rectangle rect, float top) {
    return (Rectangle){
        rect.x + STORE_TILE_LABEL_INSET_X * rect.width,
        top,
        (1.0f - 2.0f * STORE_TILE_LABEL_INSET_X) * rect.width,
        STORE_TILE_LABEL_HEIGHT
    };
}

static StoreTileLayout StoreTileLayoutIn44Frame(Rectangle rect, float label_bottom) {
    Rectangle art = {
        rect.x + rect.width * STORE_TILE_ART_INSET_X,
        rect.y + rect.width * STORE_TILE_ART_INSET_X,
        rect.width * (1.0f - 2.0f * STORE_TILE_ART_INSET_X),
        rect.height * STORE_TILE_ART_HEIGHT
    };
    float label_top = rect.y + rect.height * (1.0f - label_bottom) - STORE_TILE_LABEL_HEIGHT;
    return (StoreTileLayout){art, StoreTileLabelRect(rect, label_top)};
}

static StoreTileLayout StoreTileLayoutIn5xFeaturedFrame(Rectangle rect) {
    Rectangle opening = STORE_5X_FEATURED_FRAME_OPENING;
    Rectangle art = {
        rect.x + rect.width * opening.x,
        rect.y + rect.height * opening.y,
        rect.width * opening.width,
        rect.height * opening.height
    };
    float bar_centre = rect.y + rect.height * STORE_5X_FEATURED_FRAME_LABEL_BAR_CENTRE;
    return (StoreTileLayout){art, StoreTileLabelRect(rect, bar_centre - 0.5f * STORE_TILE_LABEL_HEIGHT)};
}

static void StoreDrawTileArt(const Store *store, int tile, Rectangle dst) {
    Texture2D art = store->category_art[tile];
    if (tile != STORE_TILE_FEATURED || !GuiTexFrom5x(GUI_STORE_CATEGORY_FEATURED)) {
        UiDrawTextureCover(art, dst, WHITE);
        return;
    }
    Rectangle above_lettering = {0.0f, 0.0f, (float)art.width, art.height * STORE_5X_FEATURED_ART_ABOVE_LETTERING};
    DrawTexturePro(art, above_lettering, dst, (Vector2){0}, 0.0f, WHITE);
}

static bool StoreDrawCategoryTile(
    Store *store, Rectangle rect, int tile, const char *label, Texture2D frame, Color tint, StoreTileLayout layout
) {
    bool hover = !StoreInputBlocked(store) && CheckCollisionPointRec(UiMouse(), rect);
    StoreDrawTileArt(store, tile, layout.art);
    UiDrawTexture(frame, rect, hover ? ColorBrightness(tint, 0.12f) : tint);
    StoreDrawCenteredFit(store->title_font, label, layout.label, STORE_TILE_LABEL_SIZE, (Color){244, 241, 225, 255});
    return StoreReleasedOn(store, rect);
}

static Rectangle StoreLandingTileRect(int tile) {
    Rectangle list = StoreListRect();
    Rectangle part = STORE_LANDING_TILES[tile];
    return (Rectangle){
        list.x + part.x * list.width, list.y + part.y * list.height, part.width * list.width, part.height * list.height
    };
}

static StoreAction StoreDrawLanding(Store *store) {
    int chrome = StoreDrawPopupChrome(store, LocGet("STORE_TITLE"), false);
    if (chrome == 1) return STORE_ACTION_CLOSE;
    static const StoreView targets[STORE_TILE_COUNT] = {
        STORE_VIEW_FEATURED, STORE_VIEW_HEROES, STORE_VIEW_ITEMS, STORE_VIEW_GEMS, STORE_VIEW_VAULT
    };
    const char *labels[STORE_TILE_COUNT] = {
        LocGet("BUTTON_STORE_FEATURED_TAB"),
        LocGet("BUTTON_STORE_HERO_TAB"),
        LocGet("HODA_STORE_ITEMS_TAB"),
        LocGet("BUTTON_STORE_GEMS_TAB"),
        LocGet("HODA_STORE_VAULT_TAB"),
    };
    for (int tile = 0; tile < STORE_TILE_COUNT; tile++) {
        Rectangle rect = StoreLandingTileRect(tile);
        bool featured = tile == STORE_TILE_FEATURED;
        bool gold_5x_frame = featured && store->category_frame_featured_is_5x;
        Texture2D frame = featured ? store->category_frame_featured : store->category_frame;
        Color tint = featured && !gold_5x_frame ? STORE_FEATURED_FRAME_TINT : WHITE;
        StoreTileLayout layout =
            gold_5x_frame
                ? StoreTileLayoutIn5xFeaturedFrame(rect)
                : StoreTileLayoutIn44Frame(
                      rect, featured ? STORE_TILE_LABEL_BOTTOM_OF_FEATURED_TILE : STORE_TILE_LABEL_BOTTOM_OF_SQUARE_TILE
                  );
        if (StoreDrawCategoryTile(store, rect, tile, labels[tile], frame, tint, layout)) {
            StoreEnterPage(store, targets[tile]);
            GuiSoundPlay(SND_UI_TAB);
            break;
        }
    }
    StoreDrawToast(store);
    return STORE_ACTION_NONE;
}

static void StoreDrawInkCentered(Font font, const char *text, Vector2 left_middle, float size, Color color) {
    Vector2 ink = UiTextInkSpan(font, text, size);
    DrawTextEx(font, text, (Vector2){left_middle.x, left_middle.y - (ink.x + ink.y) * 0.5f}, size, 1.0f, color);
}

static void StoreDrawBuyPrice(Store *store, StoreOffer offer, const Player *player, Rectangle bar) {
    Color color = {235, 232, 220, 255};
    if (offer.voucher >= 0 || offer.price == 0) {
        const char *key = offer.voucher < 0                          ? "STORE_PACK_FREE"
                          : player->pack_vouchers[offer.voucher] > 0 ? "ALLY_CODE_INCENTIVE_CLAIM_BUTTON"
                                                                     : "STORE_FIND_BUTTON";
        StoreDrawCenteredFit(store->title_font, LocGet(key), bar, bar.height * STORE_PRICE_TEXT_OF_BAR, color);
        return;
    }
    char price[16];
    snprintf(price, sizeof(price), "%d", offer.price);
    float size = bar.height * STORE_PRICE_TEXT_OF_BAR;
    float text_width = MeasureTextEx(store->title_font, price, size, 1.0f).x;
    float icon_size = bar.height * STORE_CURRENCY_SIZE_OF_BAR;
    float gap = bar.height * STORE_CURRENCY_GAP_OF_BAR;
    float left = bar.x + (bar.width - (text_width + gap + icon_size)) * 0.5f;
    float middle = bar.y + bar.height * 0.5f;
    StoreDrawInkCentered(store->title_font, price, (Vector2){left, middle}, size, color);
    Texture2D icon = offer.gems ? store->currency_gems : store->currency_gold;
    UiDrawTexture(icon, (Rectangle){left + text_width + gap, middle - icon_size * 0.5f, icon_size, icon_size}, WHITE);
}

static Texture2D StoreRarityTile(StorePackKind kind, int rarity) {
    switch (kind) {
        case STORE_KIND_RUNE:
            return RuneRarityTile(rarity);
        case STORE_KIND_GEAR:
            return GearRarityTile(rarity);
        default:
            return HeroRarityTile(rarity);
    }
}

static void StoreDrawRarityIcon(StorePackKind kind, Rectangle rect, int rarity, Color tint) {
    UiDrawTexture(StoreRarityTile(kind, rarity), rect, tint);
}

static int StoreVoucherBulletCount(const StorePackDef *pack, const Player *player) {
    bool claimable = pack->voucher >= 0 && player->pack_vouchers[pack->voucher] > 0;
    return claimable ? STORE_VOUCHER_BULLETS : 0;
}

static int StoreBulletCount(const StorePackDef *pack, const Player *player) {
    bool pity = StorePackPullsUntilLegendary(pack, player) > 0;
    return StoreVoucherBulletCount(pack, player) + pack->bullet_count + (pity ? 1 : 0);
}

static StoreBullet StorePityBullet(const StorePackDef *pack, const Player *player) {
    static char text[STORE_DIALOG_TEXT_CAPACITY];
    int left = StorePackPullsUntilLegendary(pack, player);
    if (left == 1) return (StoreBullet){LocGet("HODA_STORE_BULLET_PITY_NEXT"), 0};
    LocFormatInt(text, sizeof(text), "HODA_STORE_BULLET_PITY", left);
    return (StoreBullet){text, 0};
}

static StoreBullet StoreBulletAt(const StorePackDef *pack, const Player *player, int index) {
    int vouchers = StoreVoucherBulletCount(pack, player);
    if (index >= vouchers + pack->bullet_count) return StorePityBullet(pack, player);
    if (index >= vouchers) return pack->bullets[index - vouchers];
    if (index == 1) return (StoreBullet){LocGet("FREE!"), 0};
    return (StoreBullet){TextFormat("%d %s", player->pack_vouchers[pack->voucher], LocGet("AVAILABLE")), 0};
}

static const char *StoreHeroRarityName(Rarity rarity) {
    static const char *const keys[] = {
        [RARITY_COMMON] = "RARITY_COMMON",
        [RARITY_UNCOMMON] = "RARITY_UNCOMMON",
        [RARITY_RARE] = "RARITY_RARE",
        [RARITY_EPIC] = "RARITY_EPIC",
        [RARITY_LEGENDARY] = "RARITY_LEGENDARY",
    };
    return LocGet(keys[rarity]);
}

static void StoreFormatOdds(int weight, char *out, size_t size) {
    int whole = weight / STORE_ODDS_PERCENT_PER_WEIGHT;
    int hundredths = weight % STORE_ODDS_PERCENT_PER_WEIGHT;
    const char *separator = LocGetOr("NUMBER_DECIMAL_SEPARATOR", ".");
    char number[STORE_ODDS_TEXT_CAPACITY];
    if (hundredths == 0)
        snprintf(number, sizeof(number), "%d", whole);
    else if (hundredths % 10 == 0)
        snprintf(number, sizeof(number), "%d%s%d", whole, separator, hundredths / 10);
    else
        snprintf(number, sizeof(number), "%d%s%02d", whole, separator, hundredths);
    LocFormat1(out, size, "HODA_STORE_ODDS_PERCENT", number);
}

static float
StoreInfoParagraph(Font font, const char *text, Vector2 at, float width, float size, Color color, bool draw) {
    char lines[STORE_INFO_LINES][MESSAGE_POPUP_TEXT_CAP];
    int count = MessagePopupWrap(font, text, width, size, lines, STORE_INFO_LINES);
    float line_height = size * STORE_INFO_LINE_OF_TEXT;
    for (int i = 0; draw && i < count; i++) {
        Color current = color;
        MessagePopupRichRun(font, lines[i], (Vector2){at.x, at.y + i * line_height}, size, color, &current, true);
    }
    return count * line_height;
}

typedef struct {
    int weights[STORE_DROP_RARITY_SLOTS];
} StoreDropTable;

static StoreDropTable StoreDropTableFromShares(const float *shares) {
    StoreDropTable table = {0};
    for (int rarity = 0; rarity < STORE_DROP_RARITY_SLOTS; rarity++)
        table.weights[rarity] = (int)roundf(shares[rarity] * 100.0f * STORE_ODDS_PERCENT_PER_WEIGHT);
    return table;
}

static StoreDropTable StoreHeroDropTable(const StorePackDef *pack) {
    StoreDropTable table = {0};
    for (int rarity = RARITY_COMMON; rarity <= RARITY_LEGENDARY; rarity++)
        table.weights[rarity] = pack->weights[rarity];
    return table;
}

static StoreDropTable StoreRuneDropTable(const StorePackDef *pack) {
    float shares[STORE_DROP_RARITY_SLOTS] = {0};
    for (int slot = 0; slot < pack->slot_count; slot++) {
        int counts[STORE_DROP_RARITY_SLOTS] = {0};
        int total = 0;
        for (int i = 0; i < RuneCatalogCount(); i++) {
            const RuneDef *def = RuneDefAt(i);
            if (def->rarity >= STORE_DROP_RARITY_SLOTS || !StoreRuneSlotAccepts(&pack->slots[slot], def)) continue;
            counts[def->rarity]++;
            total++;
        }
        for (int rarity = 0; total > 0 && rarity < STORE_DROP_RARITY_SLOTS; rarity++)
            shares[rarity] += (float)counts[rarity] / total / pack->slot_count;
    }
    return StoreDropTableFromShares(shares);
}

static StoreDropTable StoreGearDropTable(const StorePackDef *pack) {
    const GearPackDef *gear = GearPackAt(pack->gear_pack);
    float shares[STORE_DROP_RARITY_SLOTS] = {0};
    for (int item = 0; item < gear->count; item++) {
        int total = 0;
        for (int rarity = 0; rarity < STORE_DROP_RARITY_SLOTS; rarity++)
            total += GearPackItemRarityWeight(gear, item, rarity);
        for (int rarity = 0; total > 0 && rarity < STORE_DROP_RARITY_SLOTS; rarity++)
            shares[rarity] += (float)GearPackItemRarityWeight(gear, item, rarity) / total / gear->count;
    }
    return StoreDropTableFromShares(shares);
}

static bool StorePackRollsRarities(const StorePackDef *pack) {
    if (pack->kind == STORE_KIND_RUNE) return pack->slot_count > 0;
    if (pack->kind == STORE_KIND_GEAR) return pack->gear_pack >= 0;
    return StorePackGuaranteedSlots(pack) < pack->hero_count;
}

static StoreDropTable StorePackDropTable(const StorePackDef *pack) {
    if (pack->kind == STORE_KIND_RUNE) return StoreRuneDropTable(pack);
    if (pack->kind == STORE_KIND_GEAR) return StoreGearDropTable(pack);
    return StoreHeroDropTable(pack);
}

static const char *StorePackRarityName(StorePackKind kind, int rarity) {
    if (kind == STORE_KIND_RUNE) return RuneRarityLabel(rarity);
    if (kind == STORE_KIND_GEAR) return GearViewRarityText(rarity);
    return StoreHeroRarityName((Rarity)rarity);
}

static const char *StorePackOddsHeading(const StorePackDef *pack) {
    if (pack->kind == STORE_KIND_RUNE) return LocGet("HODA_STORE_ODDS_EACH_RUNE");
    if (pack->kind == STORE_KIND_GEAR) return LocGet("HODA_STORE_ODDS_EACH_GEAR");
    return LocGet(StorePackGuaranteedSlots(pack) > 0 ? "HODA_STORE_ODDS_OTHER_HEROES" : "HODA_STORE_ODDS_EACH_HERO");
}

static void StoreInfoRarityName(Font font, const char *text, Rectangle box, float size) {
    Color color = STORE_INFO_TEXT_COLOR;
    float width = MessagePopupRichWidth(font, text, size);
    if (width > box.width) size *= box.width / width;
    Vector2 at = {box.x, box.y + (box.height - size) * 0.5f};
    MessagePopupRichRun(font, text, at, size, STORE_INFO_TEXT_COLOR, &color, true);
}

static float StoreInfoOddsRows(const Store *store, const StorePackDef *pack, Rectangle area, float size, bool draw) {
    float row_height = size * STORE_INFO_ROW_OF_TEXT;
    float icon = size * STORE_INFO_ICON_OF_TEXT;
    float gap = size * STORE_INFO_ICON_GAP_OF_TEXT;
    float height = 0.0f;
    StoreDropTable table = StorePackDropTable(pack);
    for (int rarity = STORE_DROP_RARITY_SLOTS - 1; rarity >= RARITY_COMMON; rarity--) {
        if (table.weights[rarity] <= 0) continue;
        Rectangle row = {area.x, area.y + height, area.width, row_height};
        height += row_height;
        if (!draw) continue;
        StoreDrawRarityIcon(
            pack->kind, (Rectangle){row.x, row.y + (row_height - icon) * 0.5f, icon, icon}, rarity, WHITE
        );
        char odds[STORE_ODDS_TEXT_CAPACITY];
        StoreFormatOdds(table.weights[rarity], odds, sizeof(odds));
        UiDrawTextRight(store->body_font, odds, row, size, STORE_INFO_TEXT_COLOR);
        float odds_width = MeasureTextEx(store->body_font, odds, size, 1.0f).x;
        Rectangle name = {row.x + icon + gap, row.y, row.width - icon - gap * 2.0f - odds_width, row_height};
        StoreInfoRarityName(store->body_font, StorePackRarityName(pack->kind, rarity), name, size);
    }
    return height;
}

static void StoreDrawGuaranteeBar(Rectangle bar, int packs_left, int every) {
    UiDrawTexture(GuiTex(GUI_CARD_BAR_BG), bar, WHITE);
    DrawRectangleLinesEx(bar, STORE_PITY_TRACK_EDGE_WIDTH, STORE_PITY_TRACK_EDGE);
    float done = 1.0f - (float)(packs_left - 1) / every;
    Rectangle fill = {bar.x + 1.0f, bar.y + 1.0f, (bar.width - 2.0f) * Clamp(done, 0.0f, 1.0f), bar.height - 2.0f};
    if (fill.width > 0.0f) UiDrawTexture(GuiTex(GUI_STORE_PITY_FILL), fill, STORE_PITY_FILL_TINT);
}

static const char *StorePityText(const StorePackDef *pack, const Player *player, char *out, size_t size) {
    int left = StorePackPullsUntilLegendary(pack, player);
    if (left == 1) return LocGet("HODA_STORE_PITY_NEXT_PACK");
    LocFormatInt(out, size, "HODA_STORE_PITY_PACKS_LEFT", left);
    return out;
}

static const char *StoreStarGuaranteeText(int lowest_stars, int packs_left, char *out, size_t size) {
    static const char *const packs_left_keys[STORE_LEGENDARY_STAR_MAX + 1] = {
        [2] = "HODA_STORE_STAR_GUARANTEE_TWO_PACKS_LEFT",
        [3] = "HODA_STORE_STAR_GUARANTEE_THREE_PACKS_LEFT",
    };
    static const char *const next_pack_keys[STORE_LEGENDARY_STAR_MAX + 1] = {
        [2] = "HODA_STORE_STAR_GUARANTEE_TWO_NEXT_PACK",
        [3] = "HODA_STORE_STAR_GUARANTEE_THREE_NEXT_PACK",
    };
    if (packs_left == 1) return LocGet(next_pack_keys[lowest_stars]);
    LocFormatInt(out, size, packs_left_keys[lowest_stars], packs_left);
    return out;
}

static float StoreInfoStarGuarantee(
    Font font, const StorePackDef *pack, const Player *player, Vector2 at, float width, float size, bool draw
) {
    int packs_left = 0;
    int lowest_stars = StorePackNextStarGuarantee(pack, player, &packs_left);
    if (!lowest_stars) return 0.0f;
    char text[STORE_DIALOG_TEXT_CAPACITY];
    float y = at.y + size * STORE_INFO_GAP_OF_TEXT;
    const char *guarantee = StoreStarGuaranteeText(lowest_stars, packs_left, text, sizeof(text));
    y += StoreInfoParagraph(font, guarantee, (Vector2){at.x, y}, width, size, STORE_INFO_HEADING_COLOR, draw);
    float bar_height = size * STORE_INFO_BAR_OF_TEXT;
    int every = pack->legendary_star_guarantee_packs[lowest_stars];
    if (draw) StoreDrawGuaranteeBar((Rectangle){at.x, y, width, bar_height}, packs_left, every);
    return y + bar_height - at.y;
}

static float StoreDrawPackInfoAt(
    const Store *store,
    const StorePackDef *pack,
    const Player *player,
    Rectangle area,
    float text_width,
    float size,
    bool draw
) {
    Font font = store->body_font;
    float gap = size * STORE_INFO_GAP_OF_TEXT;
    float y = area.y;
    y += StoreInfoParagraph(font, pack->info, (Vector2){area.x, y}, text_width, size, STORE_INFO_TEXT_COLOR, draw);
    if (!StorePackRollsRarities(pack)) return y - area.y;

    y += gap;
    const char *heading = StorePackOddsHeading(pack);
    y += StoreInfoParagraph(font, heading, (Vector2){area.x, y}, area.width, size, STORE_INFO_HEADING_COLOR, draw);
    y += StoreInfoOddsRows(store, pack, (Rectangle){area.x, y, area.width, 0.0f}, size, draw);
    if (pack->kind != STORE_KIND_HERO || StorePackPullsUntilLegendary(pack, player) <= 0) return y - area.y;

    y += gap;
    char pity[STORE_DIALOG_TEXT_CAPACITY];
    const char *pity_text = StorePityText(pack, player, pity, sizeof(pity));
    y += StoreInfoParagraph(font, pity_text, (Vector2){area.x, y}, area.width, size, STORE_INFO_HEADING_COLOR, draw);
    float bar_height = size * STORE_INFO_BAR_OF_TEXT;
    int pity_left = StorePackPullsUntilLegendary(pack, player);
    if (draw)
        StoreDrawGuaranteeBar((Rectangle){area.x, y, area.width, bar_height}, pity_left, pack->legendary_pity_packs);
    y += bar_height;
    y += StoreInfoStarGuarantee(font, pack, player, (Vector2){area.x, y}, area.width, size, draw);
    if (!pack->rotation_group[0]) return y - area.y;
    float note = size * STORE_INFO_NOTE_OF_TEXT;
    y += gap * 0.5f;
    y += StoreInfoParagraph(
        font, LocGet("HODA_STORE_PITY_SHARED"), (Vector2){area.x, y}, area.width, note, STORE_INFO_NOTE_COLOR, draw
    );
    return y - area.y;
}

static void StoreDrawPackInfo(
    const Store *store, const StorePackDef *pack, const Player *player, Rectangle art, Rectangle info_icon
) {
    Rectangle area = {
        art.x + STORE_INFO_PADDING,
        art.y + STORE_INFO_PADDING,
        art.width - STORE_INFO_PADDING * 2.0f,
        art.height - STORE_INFO_PADDING - STORE_INFO_FRAME_BEVEL
    };
    float text_width = fminf(area.width, info_icon.x - STORE_INFO_ICON_CLEARANCE - area.x);
    float size = STORE_INFO_TEXT_SIZE;
    while (size > STORE_INFO_MIN_TEXT_SIZE &&
           StoreDrawPackInfoAt(store, pack, player, area, text_width, size, false) > area.height)
        size -= STORE_INFO_FIT_STEP;
    StoreDrawPackInfoAt(store, pack, player, area, text_width, size, true);
}

static void
StoreDrawPackBullets(Store *store, const StorePackDef *pack, const Player *player, Rectangle rect, float size) {
    int index = 0;
    float alpha = 1.0f;
    int count = StoreBulletCount(pack, player);
    if (count > 1) {
        int step = (int)(store->bullet_time / STORE_BULLET_CYCLE_SECONDS);
        float phase = store->bullet_time - step * STORE_BULLET_CYCLE_SECONDS;
        index = step % count;
        if (phase >= STORE_BULLET_DISPLAY_SECONDS + STORE_BULLET_FADE_SECONDS) {
            index = (index + 1) % count;
            alpha = phase - STORE_BULLET_DISPLAY_SECONDS - STORE_BULLET_FADE_SECONDS;
        } else if (phase >= STORE_BULLET_DISPLAY_SECONDS) {
            alpha = 1.0f - (phase - STORE_BULLET_DISPLAY_SECONDS);
        }
    }
    StoreBullet bullet = StoreBulletAt(pack, player, index);
    Color color = {239, 234, 218, (unsigned char)(alpha * 255.0f)};
    if (bullet.rarity <= 0) {
        StoreDrawCenteredFit(store->title_font, bullet.text, rect, size, color);
        return;
    }
    float icon = rect.height;
    float gap = icon * STORE_BULLET_ICON_GAP_OF_ICON;
    StoreDrawRarityIcon(pack->kind, (Rectangle){rect.x, rect.y, icon, icon}, bullet.rarity, Fade(WHITE, alpha));
    Rectangle text = {rect.x + icon + gap, rect.y, rect.width - icon - gap, rect.height};
    StoreDrawLeftFit(store->title_font, bullet.text, text, size, color);
}

static void StoreDrawCardFrame(const Store *store, Rectangle card, bool gold) {
    UiDrawTexture(store->card, card, gold ? STORE_GOLD_FRAME_TINT : WHITE);
    if (!gold) return;
    BeginBlendMode(BLEND_ADDITIVE);
    UiDrawTexture(store->card, card, STORE_GOLD_FRAME_SHINE);
    EndBlendMode();
}

static const char *StoreTimeParts(long long major, const char *major_key, long long minor, const char *minor_key) {
    if (minor <= 0) return TextFormat("%d%s", (int)major, LocGet(major_key));
    return TextFormat("%d%s %d%s", (int)major, LocGet(major_key), (int)minor, LocGet(minor_key));
}

static const char *StoreShortTime(long long seconds) {
    long long minutes = seconds / 60;
    long long hours = minutes / 60;
    long long days = hours / 24;
    if (days > 0) return StoreTimeParts(days, "DAY_SHORT", hours % 24, "HOUR_SHORT");
    if (hours > 0) return StoreTimeParts(hours, "HOUR_SHORT", minutes % 60, "MINUTE_SHORT");
    return StoreTimeParts(minutes > 0 ? minutes : 1, "MINUTE_SHORT", 0, NULL);
}

static void StoreDrawTimerBanner(Store *store, Rectangle cell, long long seconds) {
    Rectangle banner = StoreCellPart(cell, STORE_CELL_TIMER);
    DrawRectangleRec(banner, STORE_TIMER_BANNER_COLOR);
    float icon = banner.height * 0.72f;
    UiDrawTexture(
        store->timer_icon, (Rectangle){banner.x + 5.0f, banner.y + (banner.height - icon) * 0.5f, icon, icon}, WHITE
    );
    Rectangle text = {banner.x + icon + 7.0f, banner.y, banner.width - icon - 11.0f, banner.height};
    StoreDrawCenteredFit(store->body_font, StoreShortTime(seconds), text, banner.height * 0.62f, WHITE);
}

static TutorialAnchor StoreTutorialCard(const StorePackDef *pack) {
    if (!strcmp(pack->id, TUTORIAL_SOLDIER_PACK_ID)) return TUTORIAL_ANCHOR_STORE_SOLDIER_CARD;
    if (!strcmp(pack->id, TUTORIAL_CHAMPION_PACK_ID)) return TUTORIAL_ANCHOR_STORE_CHAMPION_CARD;
    return TUTORIAL_ANCHOR_NONE;
}

static bool StoreTutorialSpotlightsAnotherCard(const StorePackDef *pack) {
    bool spotlit = TutorialSpotlights(TUTORIAL_ANCHOR_STORE_SOLDIER_CARD) ||
                   TutorialSpotlights(TUTORIAL_ANCHOR_STORE_CHAMPION_CARD);
    return spotlit && !TutorialSpotlights(StoreTutorialCard(pack));
}

static void StorePublishTutorialAnchors(const StorePackDef *pack, Rectangle cell, Rectangle buy) {
    if (!strcmp(pack->id, TUTORIAL_SOLDIER_PACK_ID)) {
        TutorialAnchorSet(TUTORIAL_ANCHOR_STORE_SOLDIER_CARD, cell);
        TutorialAnchorSet(TUTORIAL_ANCHOR_STORE_SOLDIER_BUY, buy);
    } else if (!strcmp(pack->id, TUTORIAL_CHAMPION_PACK_ID)) {
        TutorialAnchorSet(TUTORIAL_ANCHOR_STORE_CHAMPION_CARD, cell);
        TutorialAnchorSet(TUTORIAL_ANCHOR_STORE_CHAMPION_BUY, buy);
    } else if (!strcmp(pack->id, TUTORIAL_CONSUME_PACK_ID)) {
        TutorialAnchorSet(TUTORIAL_ANCHOR_STORE_TUTORIAL_PACK_BUY, buy);
    }
}

static void StoreDrawPackHeader(const StorePackDef *pack, Rectangle top) {
    Texture2D art = pack->header_art[0] ? RuneIconLoad(pack->header_art) : (Texture2D){0};
    if (art.id != 0) {
        UiDrawTexture(art, top, WHITE);
        return;
    }
    Texture2D header = RuneIconLoad(pack->header);
    if (header.id != 0) UiDrawTexture(header, top, pack->header_tint);
}

static bool StoreDrawPackCard(
    Store *store, Player *player, Heroes *heroes, int pack_index, Rectangle cell, long long seconds_left
) {
    const StorePackDef *pack = &store->packs[pack_index];
    bool show_info = store->info_pack == pack_index;
    Vector2 mouse = UiMouse();
    bool in_viewport = CheckCollisionPointRec(mouse, StoreListRect()) &&
                       !CheckCollisionPointRec(mouse, StoreArrowRect(true)) &&
                       !CheckCollisionPointRec(mouse, StoreArrowRect(false));
    Rectangle art = StoreCellPart(cell, STORE_CELL_ICON);
    DrawRectangleRec(art, BLACK);
    Texture2D icon = RuneIconLoad(pack->icon);
    if (!show_info && icon.id != 0) UiDrawTextureCover(icon, art, WHITE);
    StoreDrawCardFrame(store, StoreCellPart(cell, STORE_CELL_CARD), pack->gold_frame);

    Rectangle top = StoreCellPart(cell, STORE_CELL_HEADER);
    if (TutorialSpotlights(StoreTutorialCard(pack)))
        TutorialDrawGlow(GUI_FTUE_GLOW_PACK_HEADER, UiRect(top, 0.5f, 0.5f, 1.055f, 1.25f));
    StoreDrawPackHeader(pack, top);
    StoreDrawCenteredFit(
        store->title_font,
        pack->name,
        (Rectangle){top.x + top.width * 0.06f, top.y, top.width * 0.88f, top.height},
        cell.height * STORE_HEADER_TEXT_OF_CELL,
        WHITE
    );

    Rectangle info = StoreCellPart(cell, STORE_CELL_INFO);
    if (show_info) StoreDrawPackInfo(store, pack, player, art, info);

    if (seconds_left > 0) StoreDrawTimerBanner(store, cell, seconds_left);

    bool info_hover = !StoreInputBlocked(store) && CheckCollisionPointRec(mouse, info);
    UiDrawTexture(info_hover || show_info ? store->info_icon_on : store->info_icon, info, WHITE);

    StoreDrawPackBullets(
        store, pack, player, StoreCellPart(cell, STORE_CELL_BULLET), cell.height * STORE_BULLET_TEXT_OF_CELL
    );

    Rectangle buy = StoreCellPart(cell, STORE_CELL_BUY);
    StorePublishTutorialAnchors(pack, cell, buy);
    bool clicked = ButtonDrawEx(&store->buy[pack_index], buy, !StoreInputBlocked(store) && in_viewport);
    if (store->glowing_pack == pack_index)
        UiDrawTexture(GuiTex(GUI_STORE_BUY_GLOW), UiRect(buy, 0.57f, 0.43f, 1.06f, 1.3f), WHITE);
    StoreDrawBuyPrice(store, StoreActiveOffer(pack, player), player, buy);
    if (StoreTutorialSpotlightsAnotherCard(pack)) TutorialDrawDim(cell);

    if (in_viewport && StoreReleasedOn(store, StoreCellPart(cell, STORE_CELL_TAP_AREA))) {
        store->info_pack = show_info ? -1 : pack_index;
        GuiSoundPlay(SND_STORE_INFO);
    }
    if (!clicked) return false;
    if (pack->kind == STORE_KIND_HERO) store->return_view = StorePackReturnView(store, pack);
    return StoreRequestPurchase(store, player, heroes, pack_index);
}

static Rectangle StoreRevealCardRect(const Store *store, int index) {
    float width =
        fminf(STORE_REVEAL_CARD_WIDTH, (STORE_REVEAL_AREA_WIDTH / store->item_result_count) - STORE_REVEAL_CARD_GAP);
    float height = width * STORE_REVEAL_CARD_ASPECT;
    return (Rectangle){
        STORE_REVEAL_LEFT + index * (width + STORE_REVEAL_CARD_GAP),
        UiCentredY(STORE_REVEAL_CENTER_Y) - height * 0.5f,
        width,
        height
    };
}

static const StoreRevealFanfare *StoreItemFanfare(const StoreItemResult *result) {
    return result->newly_owned ? &STORE_FANFARE_NEWLY_OWNED : &STORE_FANFARE_NORMAL;
}

static float StoreFanfareBurstSeconds(const StoreRevealFanfare *fanfare) {
    return fanfare->burst_wait + fanfare->burst_up + fanfare->burst_hold + fanfare->burst_down;
}

static float StoreFanfareSeconds(const StoreRevealFanfare *fanfare) {
    return fmaxf(fanfare->image_down + fanfare->image_up, StoreFanfareBurstSeconds(fanfare));
}

static bool StoreItemDetailsAlreadyShown(const Store *store, int def) {
    for (int i = 0; i < store->item_result_count; i++)
        if (store->item_results[i].def == def && store->item_results[i].details_shown) return true;
    return false;
}

static void StoreShowItemDetails(Store *store, int result) {
    store->item_details = result;
    store->item_details_armed = false;
    store->item_results[result].details_shown = true;
    GuiSoundPlay(SND_STORE_INFO);
}

static void StoreDismissItemDetails(Store *store) {
    store->item_details = -1;
    store->item_details_armed = false;
}

static void StoreStartNextItemReveal(Store *store) {
    StoreItemResult *result = &store->item_results[store->item_reveal_next];
    result->age = 0.0f;
    if (result->newly_owned && !StoreItemDetailsAlreadyShown(store, result->def))
        store->item_details_pending = store->item_reveal_next;
    store->item_reveal_next++;
    store->item_reveal_wait = STORE_REVEAL_SECONDS_BETWEEN_ITEMS;
}

static void StoreAdvanceItemReveal(Store *store, float dt) {
    for (int i = 0; i < store->item_reveal_next; i++) store->item_results[i].age += dt;
    int pending = store->item_details_pending;
    if (pending >= 0 && store->dialog == STORE_DIALOG_NONE &&
        store->item_results[pending].age >= StoreFanfareSeconds(StoreItemFanfare(&store->item_results[pending]))) {
        store->item_details_pending = -1;
        StoreShowItemDetails(store, pending);
    }
    if (store->item_details >= 0 || store->item_details_pending >= 0) return;
    if (store->item_reveal_next >= store->item_result_count) return;
    store->item_reveal_wait -= dt;
    if (store->item_reveal_wait <= 0.0f) StoreStartNextItemReveal(store);
}

static float StoreFanfareBurstScale(const StoreRevealFanfare *fanfare, float age) {
    float time = age - fanfare->burst_wait;
    if (time < 0.0f) return 0.0f;
    if (time < fanfare->burst_up) return time / fanfare->burst_up;
    time -= fanfare->burst_up;
    if (time < fanfare->burst_hold) return 1.0f;
    time -= fanfare->burst_hold;
    return time < fanfare->burst_down ? 1.0f - time / fanfare->burst_down : 0.0f;
}

static void StoreDrawRevealBurst(const StoreItemResult *result, Rectangle card) {
    const StoreRevealFanfare *fanfare = StoreItemFanfare(result);
    float scale = StoreFanfareBurstScale(fanfare, result->age);
    if (scale <= 0.0f) return;
    float remaining = 1.0f - result->age / StoreFanfareBurstSeconds(fanfare);
    Rectangle burst = StoreScaledAround(card, STORE_REVEAL_BURST_SCALE * scale);
    Texture2D texture = GuiTex(GUI_RESULTS_STARBURST);
    DrawTexturePro(
        texture,
        (Rectangle){0.0f, 0.0f, (float)texture.width, (float)texture.height},
        (Rectangle){burst.x + burst.width * 0.5f, burst.y + burst.height * 0.5f, burst.width, burst.height},
        (Vector2){burst.width * 0.5f, burst.height * 0.5f},
        fanfare->burst_spin_degrees * remaining,
        WHITE
    );
}

static void StoreDrawRevealedItem(const Store *store, int def, Rectangle card) {
    if (store->item_kind == STORE_KIND_RUNE)
        RunesDrawTile(RuneDefAt(def), card, false);
    else if (def == GEAR_ROLL_TOME)
        UiDrawTexture(GearTomeIconLoad(), card, WHITE);
    else
        GearDrawTile(GearDefAt(def), card, false);
}

static void StoreDrawRevealCard(const Store *store, const StoreItemResult *result, Rectangle card) {
    const StoreRevealFanfare *fanfare = StoreItemFanfare(result);
    if (result->age < fanfare->image_down) {
        float scale = result->age < 0.0f ? 1.0f : 1.0f - result->age / fanfare->image_down;
        Rectangle hidden = StoreScaledAround(card, scale);
        StoreDrawRarityIcon(store->item_kind, hidden, StoreItemRarity(store, result->def), WHITE);
        return;
    }
    float scale = fminf((result->age - fanfare->image_down) / fanfare->image_up, 1.0f);
    if (scale >= STORE_REVEAL_MIN_VISIBLE_SCALE)
        StoreDrawRevealedItem(store, result->def, StoreScaledAround(card, scale));
}

static void StoreDrawItemDetails(Store *store) {
    int def = store->item_results[store->item_details].def;
    float cx = StorePlateRect().x + StorePlateRect().width * 0.5f;
    if (store->item_kind == STORE_KIND_RUNE) {
        float width = STORE_REVEAL_RUNE_CARD_HEIGHT * 0.78f;
        Rectangle card = {cx - width * 0.5f, STORE_REVEAL_RUNE_CARD_TOP, width, STORE_REVEAL_RUNE_CARD_HEIGHT};
        RunesDrawCard(RuneDefAt(def), NULL, card, 0);
    } else {
        Rectangle card = {
            cx - STORE_REVEAL_GEAR_CARD_SIZE * 0.5f,
            STORE_REVEAL_GEAR_CARD_TOP,
            STORE_REVEAL_GEAR_CARD_SIZE,
            STORE_REVEAL_GEAR_CARD_SIZE
        };
        GearDrawRevealCard(def == GEAR_ROLL_TOME ? NULL : GearDefAt(def), card);
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) store->item_details_armed = true;
    if (store->item_details_armed && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) StoreDismissItemDetails(store);
}

static StoreAction StoreDrawItemReveal(Store *store, Player *player, Heroes *heroes, float dt) {
    int chrome = StoreDrawPopupChrome(
        store,
        store->item_kind == STORE_KIND_RUNE ? LocGet("RUNE_REVEAL_WINDOW_TITLE")
                                            : LocGet("HODA_GEAR_REVEAL_WINDOW_TITLE"),
        false
    );
    if (chrome == 1) return STORE_ACTION_CLOSE;
    StoreAdvanceItemReveal(store, dt);
    for (int i = 0; i < store->item_result_count; i++)
        if (store->item_results[i].age >= 0.0f)
            StoreDrawRevealBurst(&store->item_results[i], StoreRevealCardRect(store, i));
    for (int i = 0; i < store->item_result_count; i++) {
        Rectangle card = StoreRevealCardRect(store, i);
        StoreDrawRevealCard(store, &store->item_results[i], card);
        if (store->item_results[i].age >= 0.0f && StoreReleasedOn(store, card)) StoreShowItemDetails(store, i);
    }
    bool interactive = !StoreInputBlocked(store);
    bool again = store->selected_pack >= 0 &&
                 ButtonDrawEx(&store->item_again, UiCentredRect(STORE_REVEAL_AGAIN_RECT), interactive);
    bool done = ButtonDrawEx(&store->item_done, UiCentredRect(STORE_REVEAL_DONE_RECT), interactive);
    if (store->item_details >= 0) StoreDrawItemDetails(store);
    if (done && store->reward_reveal.active) return StoreFinishRewardStage(store);
    if (done) store->view = StorePackReturnView(store, &store->packs[store->selected_pack]);
    if (again && StoreRequestPurchase(store, player, heroes, store->selected_pack)) return STORE_ACTION_PURCHASED;
    StoreDrawToast(store);
    return STORE_ACTION_NONE;
}

static void StoreDrawScrollArrow(Store *store, Rectangle rect, bool left) {
    Rectangle src = {0.0f, 0.0f, (float)store->scroll_arrow.width, (float)store->scroll_arrow.height};
    if (left) {
        src.x = (float)store->scroll_arrow.width;
        src.width = -(float)store->scroll_arrow.width;
    }
    Color tint = WHITE;
    if (!StoreInputBlocked(store) && CheckCollisionPointRec(UiMouse(), rect)) tint = (Color){255, 224, 133, 255};
    DrawTexturePro(store->scroll_arrow, src, rect, (Vector2){0}, 0.0f, tint);
}

static float StoreMaxScroll(const Store *store) {
    float content = store->visible_count * StoreCellStride();
    float visible = StoreListRect().width;
    return content > visible ? content - visible : 0.0f;
}

static void StoreUpdateScrollInput(Store *store) {
    Rectangle viewport = StoreListRect();
    Vector2 mouse = UiMouse();
    if (store->dialog == STORE_DIALOG_NONE) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, viewport)) {
            store->dragging = true;
            store->drag_start_x = mouse.x;
            store->scroll_start = store->scroll;
        }
        if (store->dragging) {
            float delta = mouse.x - store->drag_start_x;
            if (fabsf(delta) > 13.0f) store->drag_scrolled = true;
            if (store->drag_scrolled) store->scroll = store->scroll_start - delta;
            if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) store->dragging = false;
        } else if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            store->drag_scrolled = false;
        }
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f && CheckCollisionPointRec(mouse, viewport)) store->scroll -= wheel * 160.0f;
    }
    store->scroll = Clamp(store->scroll, 0.0f, StoreMaxScroll(store));
}

static void StoreRefreshVisible(Store *store, StoreView page) {
    store->visible_count = 0;
    long long now = StoreNow(store);
    for (int i = 0; i < store->pack_count; i++) {
        const StorePackDef *pack = &store->packs[i];
        if (!StorePackListedOn(pack, page)) continue;
        if (pack->tutorial_only && !TutorialScriptedPack(pack->id)) continue;
        if (StorePackSecondsLeft(pack, store->rotation_days, now) == STORE_PACK_UNAVAILABLE) continue;
        int slot = store->visible_count++;
        while (slot > 0 &&
               StorePackOrderOn(&store->packs[store->visible[slot - 1]], page) > StorePackOrderOn(pack, page)) {
            store->visible[slot] = store->visible[slot - 1];
            slot--;
        }
        store->visible[slot] = i;
    }
}

bool StoreShowVoucherPack(Store *store, int voucher) {
    for (int i = 0; i < store->pack_count; i++) {
        if (store->packs[i].voucher != voucher) continue;
        StoreView page = store->packs[i].page;
        StoreRefreshVisible(store, page);
        for (int slot = 0; slot < store->visible_count; slot++) {
            if (store->visible[slot] != i) continue;
            StoreOpen(store);
            StoreEnterPage(store, page);
            float centred = slot * StoreCellStride() - (StoreListRect().width - StoreCellStride()) * 0.5f;
            store->scroll = Clamp(centred, 0.0f, StoreMaxScroll(store));
            store->glowing_pack = i;
            return true;
        }
    }
    return false;
}

static void StoreDrawScrollLine(const Store *store, Rectangle list) {
    float max_scroll = StoreMaxScroll(store);
    if (max_scroll <= 0.0f) return;
    float width = list.width * list.width / (list.width + max_scroll);
    float x = list.x + (list.width - width) * (store->scroll / max_scroll);
    float y = list.y + list.height + STORE_SCROLL_LINE_GAP;
    DrawRectangleRec((Rectangle){list.x, y, list.width, 1.0f}, (Color){70, 68, 62, 255});
    DrawRectangleRec((Rectangle){x, y, width, 1.0f}, (Color){176, 172, 158, 255});
}

static StoreAction StoreDrawPackPage(Store *store, Player *player, Heroes *heroes, const char *title) {
    int chrome = StoreDrawPopupChrome(store, title, true);
    if (chrome == 1) return STORE_ACTION_CLOSE;
    if (chrome == 2) {
        StoreEnterPage(store, STORE_VIEW_LANDING);
        return STORE_ACTION_NONE;
    }

    StoreView page = store->view;
    store->browsed_page = page;
    StoreRefreshVisible(store, page);
    StoreUpdateScrollInput(store);

    Rectangle list = StoreListRect();
    float scroll_step = list.width * STORE_SCROLL_STEP_OF_LIST;
    Rectangle arrow_left = StoreArrowRect(true);
    Rectangle arrow_right = StoreArrowRect(false);
    bool can_left = store->scroll > 0.0f;
    bool can_right = store->scroll < StoreMaxScroll(store);
    if (can_left && StoreReleasedOn(store, arrow_left)) {
        store->scroll -= scroll_step;
        GuiSoundPlay(SND_UI_TAB);
    }
    if (can_right && StoreReleasedOn(store, arrow_right)) {
        store->scroll += scroll_step;
        GuiSoundPlay(SND_UI_TAB);
    }
    store->scroll = Clamp(store->scroll, 0.0f, StoreMaxScroll(store));

    StoreAction action = STORE_ACTION_NONE;
    long long now = StoreNow(store);
    float scale = UiScale();
    BeginScissorMode(
        (int)(list.x * scale), (int)(list.y * scale), (int)(list.width * scale), (int)(list.height * scale)
    );
    for (int slot = 0; slot < store->visible_count; slot++) {
        float stride = StoreCellStride();
        float cell_x = list.x + slot * stride - store->scroll;
        if (cell_x + stride < list.x || cell_x > list.x + list.width) continue;
        Rectangle card = {cell_x, list.y, stride, list.height};
        int pack = store->visible[slot];
        long long left = StorePackSecondsLeft(&store->packs[pack], store->rotation_days, now);
        if (StoreDrawPackCard(store, player, heroes, pack, card, left)) {
            action = STORE_ACTION_PURCHASED;
            break;
        }
        if (store->view != page) break;
    }
    EndScissorMode();
    if (store->view != page) return action;
    StoreDrawScrollLine(store, list);
    if (store->scroll > 0.0f) StoreDrawScrollArrow(store, arrow_left, true);
    if (store->scroll < StoreMaxScroll(store)) StoreDrawScrollArrow(store, arrow_right, false);
    StoreDrawToast(store);
    return action;
}

static StoreAction StoreDrawVaultPage(Store *store, Player *player) {
    int chrome = StoreDrawPopupChrome(store, LocGet("HODA_STORE_VAULT_TAB"), true);
    if (chrome == 1) return STORE_ACTION_CLOSE;
    if (chrome == 2) {
        StoreEnterPage(store, STORE_VIEW_LANDING);
        return STORE_ACTION_NONE;
    }
    VaultViewDraw(store, player);
    StoreDrawToast(store);
    return STORE_ACTION_NONE;
}

static bool StoreGemTraderDead(void) {
    return BackendEnabled();
}

static float StoreParagraphHeight(Font font, const char *text, float width, float size) {
    char lines[MESSAGE_POPUP_LINES][MESSAGE_POPUP_TEXT_CAP];
    int count = MessagePopupWrap(font, text, width, size, lines, MESSAGE_POPUP_LINES);
    return count < MESSAGE_POPUP_LINES ? count * size * MESSAGE_POPUP_LINE_SPACING : INFINITY;
}

static float StoreFitParagraphSize(Font font, const char *text, Vector2 box, float size, float min_size) {
    while (size > min_size && StoreParagraphHeight(font, text, box.x, size) > box.y) size -= 0.5f;
    return size;
}

static float StoreBalancedParagraphWidth(Font font, const char *text, float width, float size) {
    float height = StoreParagraphHeight(font, text, width, size);
    float too_narrow = width * 0.5f;
    for (int step = 0; step < STORE_PARAGRAPH_BALANCE_STEPS; step++) {
        float trial = (too_narrow + width) * 0.5f;
        if (StoreParagraphHeight(font, text, trial, size) > height)
            too_narrow = trial;
        else
            width = trial;
    }
    return width;
}

static void StoreDrawGemTraderNotice(Store *store, Rectangle area) {
    const char *story = LocGet("HODA_STORE_GEM_TRADER_DEAD_BODY");
    float width = area.width * STORE_GEM_NOTICE_WIDTH_OF_LIST;
    float x = area.x + (area.width - width) * 0.5f;
    Vector2 room = {width, area.height - STORE_GEM_NOTICE_TITLE_SIZE - STORE_GEM_NOTICE_GAP};
    float size = StoreFitParagraphSize(
        store->body_font, story, room, STORE_GEM_NOTICE_BODY_SIZE, STORE_GEM_NOTICE_BODY_MIN_SIZE
    );
    float body_height = fminf(StoreParagraphHeight(store->body_font, story, width, size), room.y);
    float body_width = StoreBalancedParagraphWidth(store->body_font, story, width, size);
    float top = area.y + (area.height - STORE_GEM_NOTICE_TITLE_SIZE - STORE_GEM_NOTICE_GAP - body_height) * 0.5f;

    StoreDrawCenteredFit(
        store->title_font,
        LocGet("HODA_STORE_GEM_TRADER_DEAD_TITLE"),
        (Rectangle){x, top, width, STORE_GEM_NOTICE_TITLE_SIZE},
        STORE_GEM_NOTICE_TITLE_SIZE,
        STORE_GEM_NOTICE_TITLE_COLOR
    );
    float rule_width = width * STORE_GEM_NOTICE_RULE_OF_WIDTH;
    DrawRectangleRec(
        (Rectangle){
            x + (width - rule_width) * 0.5f,
            top + STORE_GEM_NOTICE_TITLE_SIZE + (STORE_GEM_NOTICE_GAP - STORE_GEM_NOTICE_RULE_THICKNESS) * 0.5f,
            rule_width,
            STORE_GEM_NOTICE_RULE_THICKNESS
        },
        STORE_GEM_NOTICE_RULE_COLOR
    );
    MessagePopupDrawText(
        store->body_font,
        story,
        (Rectangle){
            x + (width - body_width) * 0.5f,
            top + STORE_GEM_NOTICE_TITLE_SIZE + STORE_GEM_NOTICE_GAP,
            body_width,
            body_height
        },
        size,
        STORE_GEM_NOTICE_BODY_COLOR
    );
}

static Rectangle StoreIgui(Rectangle parent, Rectangle part) {
    return UiRect(parent, part.x, part.y, part.width, part.height);
}

static void StoreDrawContained(Texture2D texture, Rectangle box, Color tint) {
    float fit = fminf(box.width / texture.width, box.height / texture.height);
    float width = texture.width * fit, height = texture.height * fit;
    UiDrawTexture(
        texture,
        (Rectangle){box.x + (box.width - width) * 0.5f, box.y + (box.height - height) * 0.5f, width, height},
        tint
    );
}

typedef struct {
    Rectangle grid;
    Rectangle subtext;
    Rectangle stamina_note;
} StoreGemLayout;

static StoreGemLayout StoreGemPageLayout(void) {
    Rectangle plate = StorePlateRect();
    Rectangle list = StoreListRect();
    float inner_top = plate.y + plate.height * STORE_PLATE_INNER_TOP_OF_PLATE;
    float inner_bottom = plate.y + plate.height * STORE_PLATE_INNER_BOTTOM_OF_PLATE;
    float note_y = inner_bottom - STORE_GEM_FRAME_MARGIN - STORE_GEM_SUBTEXT_HEIGHT;
    float subtext_y = note_y - STORE_GEM_SUBTEXT_HEIGHT;
    float grid_y = inner_top + STORE_GEM_FRAME_MARGIN;
    return (StoreGemLayout){
        .grid = {list.x, grid_y, list.width, subtext_y - STORE_GEM_FRAME_MARGIN - grid_y},
        .subtext = {list.x, subtext_y, list.width, STORE_GEM_SUBTEXT_HEIGHT},
        .stamina_note = {list.x, note_y, list.width, STORE_GEM_SUBTEXT_HEIGHT},
    };
}

static Rectangle StoreGemCell(Rectangle grid, int slot) {
    float width = grid.width * STORE_GEM_CELL_OF_GRID_WIDTH;
    float height = grid.height * STORE_GEM_CELL_OF_GRID_HEIGHT;
    int column = slot % STORE_GEM_CELLS_PER_ROW, row = slot / STORE_GEM_CELLS_PER_ROW;
    return (Rectangle){grid.x + column * width, grid.y + row * height, width, height};
}

static bool StoreDrawGemQuestCell(Store *store, Rectangle cell) {
    Rectangle card = StoreIgui(cell, STORE_GEM_CARD);
    UiDrawTexture(store->gem_card, card, WHITE);
    UiDrawTextureCover(store->gem_quest, StoreIgui(card, STORE_GEM_ICON), WHITE);
    Rectangle info = StoreIgui(card, STORE_GEM_QUEST_INFO);
    UiDrawNineSlice(
        store->gem_info_frame, info, STORE_GEM_INFO_FRAME_BORDER, STORE_GEM_INFO_FRAME_MEASURED_SIDE, WHITE
    );
    Rectangle label =
        UiRect(info, 0.5f, 0.5f, info.width - STORE_GEM_INFO_PADDING, info.height - STORE_GEM_INFO_PADDING);
    const char *text = LocGet("STORE_QUEST_FOR_GEMS");
    float size = StoreFitParagraphSize(
        store->body_font,
        text,
        (Vector2){label.width, label.height},
        STORE_GEM_QUEST_TEXT_SIZE,
        STORE_GEM_FOOTER_TEXT_SIZE
    );
    MessagePopupDrawText(store->body_font, text, label, size, STORE_GEM_LABEL_COLOR);
    if (!StoreReleasedOn(store, cell)) return false;
    GuiSoundPlay(SND_UI_TAB);
    return true;
}

static void StoreBeginGemPurchase(Store *store, int sku) {
    store->gem_purchase = STORE_GEM_PURCHASE_PROCESSING;
    store->gem_purchase_sku = sku;
    store->gem_purchase_time = 0.0f;
    GuiSoundPlay(SND_GEM_PURCHASE);
}

static void StoreAdvanceGemPurchase(Store *store, float dt) {
    if (!StoreGemPurchaseActive(store)) return;
    store->gem_purchase_time += dt;
    if (store->gem_purchase != STORE_GEM_PURCHASE_PROCESSING || store->gem_purchase_time < STORE_GEM_PAYMENT_SECONDS)
        return;
    store->gem_purchase = STORE_GEM_PURCHASE_COMPLETE;
    store->gem_purchase_time = 0.0f;
    GuiSoundPlay(SND_TALLY_GEM);
}

static void StoreDrawGemSkuCell(Store *store, Rectangle cell, int index) {
    const StoreGemSku *sku = &store->gem_skus[index];
    Rectangle card = StoreIgui(cell, STORE_GEM_CARD);
    UiDrawTexture(store->gem_card, card, WHITE);
    UiDrawTextureCover(store->gem_icons[sku->icon], StoreIgui(card, STORE_GEM_ICON), WHITE);
    char quantity[16];
    snprintf(quantity, sizeof(quantity), "%d", sku->gems);
    Rectangle label = StoreIgui(card, STORE_GEM_QUANTITY);
    Rectangle coin = StoreIgui(card, STORE_GEM_COIN);
    float label_width = MeasureTextEx(store->title_font, quantity, STORE_GEM_LABEL_TEXT_SIZE, 1.0f).x;
    StoreDrawInkCentered(
        store->title_font,
        quantity,
        (Vector2){label.x + label.width - label_width, coin.y + coin.height * 0.5f},
        STORE_GEM_LABEL_TEXT_SIZE,
        WHITE
    );
    StoreDrawContained(store->gem_coin, coin, WHITE);
    if (sku->banner) {
        Rectangle ribbon = StoreIgui(card, STORE_GEM_BANNER);
        UiDrawTexture(store->banner_tex, ribbon, WHITE);
        StoreDrawCenteredFit(
            store->body_font, sku->banner, UiRect(ribbon, 0.5f, 0.45f, 0.86f, 0.5f), STORE_GEM_BANNER_TEXT_SIZE, WHITE
        );
    }

    float opacity = StoreGemPurchaseActive(store) ? STORE_GEM_BUSY_OPACITY : 1.0f;
    Rectangle bar = StoreIgui(card, STORE_GEM_BUY);
    UiDrawTexture(GuiTex(GUI_STORE_BUY), bar, Fade(WHITE, opacity));
    float size = bar.height * STORE_PRICE_TEXT_OF_BAR;
    float room = bar.width * STORE_GEM_PRICE_ROOM_OF_BAR;
    float width = MeasureTextEx(store->title_font, sku->cost, size, 1.0f).x;
    if (width > room) {
        size *= room / width;
        width = room;
    }
    StoreDrawInkCentered(
        store->title_font,
        sku->cost,
        (Vector2){bar.x + (bar.width - width) * 0.5f, bar.y + bar.height * 0.5f},
        size,
        Fade(STORE_GEM_LABEL_COLOR, opacity)
    );
    if (StoreReleasedOn(store, cell)) StoreBeginGemPurchase(store, index);
}

static void StoreDrawGemFooter(Store *store, const StoreGemLayout *layout) {
    StoreDrawCenteredFit(
        store->body_font,
        LocGet("STORE_SUBTEXT_GEMS"),
        layout->subtext,
        STORE_GEM_FOOTER_TEXT_SIZE,
        STORE_GEM_FOOTER_COLOR
    );
    const char *stamina_note = LocGet("GEM_STORE_STAMINA_REFRESH_DESC");
    char stripped[256];
    StrCopy(stripped, sizeof(stripped), stamina_note);
    char *tag_open = strstr(stripped, ">");
    char *tag_close = strstr(stripped, "</color>");
    const char *display = stamina_note;
    if (tag_open && tag_close) {
        *tag_close = '\0';
        display = tag_open + 1;
    }
    StoreDrawCenteredFit(
        store->body_font, display, layout->stamina_note, STORE_GEM_FOOTER_TEXT_SIZE, STORE_GEM_STAMINA_NOTE_COLOR
    );
}

static StoreAction StoreDrawGemsPage(Store *store) {
    int chrome = StoreDrawPopupChrome(store, LocGet("BUTTON_STORE_GEMS_TAB"), true);
    if (chrome == 1) return STORE_ACTION_CLOSE;
    if (chrome == 2) {
        store->view = STORE_VIEW_LANDING;
        return STORE_ACTION_NONE;
    }
    if (StoreGemTraderDead()) {
        StoreDrawGemTraderNotice(store, StoreListRect());
        StoreDrawToast(store);
        return STORE_ACTION_NONE;
    }

    StoreGemLayout layout = StoreGemPageLayout();
    bool quest = StoreDrawGemQuestCell(store, StoreGemCell(layout.grid, 0));
    for (int i = 0; i < STORE_GEM_SKU_COUNT; i++) StoreDrawGemSkuCell(store, StoreGemCell(layout.grid, i + 1), i);
    StoreDrawGemFooter(store, &layout);
    StoreDrawToast(store);
    return quest ? STORE_ACTION_GOTO_MAP : STORE_ACTION_NONE;
}

static void StoreDrawSpinner(Rectangle box, float seconds, Color tint) {
    Texture2D ring = GuiTex(GUI_LOADING_RING);
    float size = fminf(box.width, box.height);
    DrawTexturePro(
        ring,
        (Rectangle){0.0f, 0.0f, (float)ring.width, (float)ring.height},
        (Rectangle){box.x + box.width * 0.5f, box.y + box.height * 0.5f, size, size},
        (Vector2){size * 0.5f, size * 0.5f},
        seconds * STORE_SPINNER_DEGREES_PER_SECOND,
        tint
    );
}

static float StoreDrawGemAmount(Store *store, const char *amount, Vector2 at, float size, Color tint) {
    Vector2 measured = MeasureTextEx(store->title_font, amount, size, 1.0f);
    StoreDrawInkCentered(store->title_font, amount, at, size, tint);
    float coin = size * STORE_GEM_AMOUNT_COIN_OF_TEXT;
    float coin_x = at.x + measured.x + size * STORE_GEM_AMOUNT_GAP_OF_TEXT;
    UiDrawTexture(store->gem_coin, (Rectangle){coin_x, at.y - coin * 0.5f, coin, coin}, tint);
    return coin_x + coin - at.x;
}

static float StoreGemAmountWidth(Store *store, const char *amount, float size) {
    float coin = size * STORE_GEM_AMOUNT_COIN_OF_TEXT;
    return MeasureTextEx(store->title_font, amount, size, 1.0f).x + size * STORE_GEM_AMOUNT_GAP_OF_TEXT + coin;
}

static void StoreDrawPaymentProcessing(Store *store) {
    const StoreGemSku *sku = &store->gem_skus[store->gem_purchase_sku];
    float time = store->gem_purchase_time;
    float fade = fminf(1.0f, time / STORE_GEM_PAYMENT_FADE_SECONDS);
    DrawRectangle(0, 72, (int)UiWidth(), (int)UiHeight() - 72, Fade(BLACK, STORE_GEM_PAYMENT_SCRIM_ALPHA * fade));
    StoreDrawSpinner(StoreIgui(StorePlateRect(), STORE_PROCESSING_PAYMENT_ICON), time, WHITE);

    Rectangle panel = UiRect(UiRoot(), 0.5f, 0.55f, STORE_GEM_PAYMENT_PANEL_WIDTH, STORE_GEM_PAYMENT_PANEL_HEIGHT);
    UiDrawTexture(GuiTex(GUI_STORE_OVERLAY), panel, Fade(WHITE, fade));
    StoreDrawSpinner(StoreCellPart(panel, STORE_GEM_PAYMENT_SPINNER), time, Fade(WHITE, fade));
    StoreDrawCenteredFit(
        store->title_font,
        LocGet("HODA_STORE_PROCESSING_PAYMENT"),
        StoreCellPart(panel, STORE_GEM_PAYMENT_TITLE),
        STORE_GEM_PAYMENT_TITLE_SIZE,
        Fade(STORE_DIALOG_TITLE_COLOR, fade)
    );

    Rectangle summary = StoreCellPart(panel, STORE_GEM_PAYMENT_SUMMARY);
    char amount[16];
    snprintf(amount, sizeof(amount), "%d", sku->gems);
    float size = STORE_GEM_PAYMENT_SUMMARY_SIZE;
    float amount_width = StoreGemAmountWidth(store, amount, size);
    float price_width = MeasureTextEx(store->body_font, sku->cost, size, 1.0f).x;
    float gap = size * STORE_GEM_PAYMENT_SUMMARY_GAP_OF_TEXT;
    float x = summary.x + (summary.width - amount_width - gap - price_width) * 0.5f;
    float mid = summary.y + summary.height * 0.5f;
    x += StoreDrawGemAmount(store, amount, (Vector2){x, mid}, size, Fade(WHITE, fade)) + gap;
    StoreDrawInkCentered(store->body_font, sku->cost, (Vector2){x, mid}, size, Fade(STORE_GEM_FOOTER_COLOR, fade));
}

static bool StoreClaimGemPurchase(Store *store, Player *player) {
    int old_gems = player->gems, old_stamina = player->stamina;
    float old_regen = player->stamina_regen_timer;
    PlayerCreditGemPurchase(player, store->gem_skus[store->gem_purchase_sku].gems);
    store->gem_purchase = STORE_GEM_PURCHASE_IDLE;
    if (!ProgressionSave(player)) {
        player->gems = old_gems;
        player->stamina = old_stamina;
        player->stamina_regen_timer = old_regen;
        StorePurchaseSaveFailed(store);
        return false;
    }
    GuiSoundPlay(SND_STAMINA_REFRESH);
    return true;
}

static float StoreEaseOutCubic(float t) {
    float rest = 1.0f - Clamp(t, 0.0f, 1.0f);
    return 1.0f - rest * rest * rest;
}

static bool StoreDrawGemPurchaseComplete(Store *store, Player *player) {
    const StoreGemSku *sku = &store->gem_skus[store->gem_purchase_sku];
    float time = store->gem_purchase_time;
    Color tint = Fade(WHITE, Clamp(time / STORE_GEM_PAYMENT_FADE_SECONDS, 0.0f, 1.0f));
    DrawRectangle(0, 0, (int)UiWidth(), (int)UiHeight(), (Color){0, 0, 0, 150});
    Rectangle plate = MessagePopupRect();
    UiDrawTexture(GuiTex(GUI_STORE_OVERLAY), plate, tint);
    Rectangle content = UiRect(plate, 0.5f, 0.5f, 0.8f, 0.8f);
    StoreDrawCenteredFit(
        store->title_font,
        LocGet("ADD_ALLY_INCENTIVE_CONGRATS"),
        StoreCellPart(content, STORE_GEM_CONGRATS_TITLE),
        STORE_GEM_CONGRATS_TITLE_SIZE,
        Fade(STORE_DIALOG_TITLE_COLOR, tint.a / 255.0f)
    );

    Rectangle reward = StoreCellPart(content, STORE_GEM_CONGRATS_REWARD);
    char amount[16];
    int shown = (int)lrintf(sku->gems * StoreEaseOutCubic(time / STORE_GEM_CONGRATS_COUNT_SECONDS));
    snprintf(amount, sizeof(amount), "+%d", shown);
    char final_amount[16];
    snprintf(final_amount, sizeof(final_amount), "+%d", sku->gems);
    float size = STORE_GEM_CONGRATS_AMOUNT_SIZE;
    float card_width = reward.height * STORE_GEM_CARD_ASPECT;
    float amount_width = StoreGemAmountWidth(store, final_amount, size);
    float gap = STORE_GEM_CONGRATS_GAP;
    float x = reward.x + (reward.width - card_width - gap - amount_width) * 0.5f;
    Rectangle card = {x, reward.y, card_width, reward.height};
    UiDrawTexture(store->gem_card, card, tint);
    UiDrawTextureCover(store->gem_icons[sku->icon], StoreIgui(card, STORE_GEM_ICON), tint);
    float mid = reward.y + reward.height * 0.5f;
    Rectangle brush = {
        x + card_width + gap - STORE_GEM_CONGRATS_BRUSH_PADDING,
        mid - size * STORE_GEM_CONGRATS_BRUSH_OF_TEXT * 0.5f,
        amount_width + STORE_GEM_CONGRATS_BRUSH_PADDING * 2.0f,
        size * STORE_GEM_CONGRATS_BRUSH_OF_TEXT,
    };
    UiDrawTexture(GuiTex(GUI_REWARD_BRUSH), brush, tint);
    StoreDrawGemAmount(store, amount, (Vector2){x + card_width + gap, mid}, size, tint);

    MessagePopupDrawText(
        store->body_font,
        LocGet("STORE_PURCHASE_SUCCESSFUL_MESSAGE"),
        StoreCellPart(content, STORE_GEM_CONGRATS_MESSAGE),
        STORE_DIALOG_TEXT_SIZE,
        tint
    );
    return ButtonDraw(&store->gem_claim, MessagePopupOkButton(plate)) && StoreClaimGemPurchase(store, player);
}

static bool StoreDrawGemPurchase(Store *store, Player *player) {
    if (store->gem_purchase == STORE_GEM_PURCHASE_PROCESSING) StoreDrawPaymentProcessing(store);
    return store->gem_purchase == STORE_GEM_PURCHASE_COMPLETE && StoreDrawGemPurchaseComplete(store, player);
}

static void StoreEnsureCurrentHero(Store *store, Heroes *heroes) {
    if (store->loaded_reveal_index == store->reveal_index) return;
    HeroCard *card = StoreCurrentCard(store, heroes);
    if (card)
        PackHeroSetCharacter(&store->opening_hero, card->ch);
    else
        PackHeroClear(&store->opening_hero);
    store->loaded_reveal_index = store->reveal_index;
    if (store->view == STORE_VIEW_OPENING) store->reveal_hitch_guard_frames = 2;
}

static void StoreBeginCurrentResult(Store *store) {
    store->view = STORE_VIEW_OPENING;
    store->phase_time = 0.0f;
    store->result_time = 0.0f;
    store->sequence_sound_played = false;
    store->rarity_sound_played = false;
    store->melee_played = false;
    store->reveal_hitch_guard_frames = 0;
    GuiSoundPlay(SND_PACK_SHUFFLE);
}

static void StoreFinishCurrentResult(Store *store, Heroes *heroes, bool skipped) {
    if (skipped) {
        GuiSoundStop(SND_PACK_SHUFFLE);
        GuiSoundStop(SND_PACK_REVEAL);
    }
    store->view = STORE_VIEW_RESULT;
    store->phase_time = STORE_OPEN_COMPLETE;
    store->result_time = 0.0f;
    bool last = store->reveal_index + 1 >= store->result_count;
    TutorialRaise(last ? TUTORIAL_EVENT_UNIT_PURCHASE_FINISHED : TUTORIAL_EVENT_UNIT_PURCHASE_NEXT_BUTTON_APPEARED);
    PackHeroSetVisible(&store->opening_hero, true);
    if (!store->rarity_sound_played) {
        StorePlayCurrentRaritySound(store, heroes);
        store->rarity_sound_played = true;
    }
    if (!store->melee_played) {
        PackHeroPlayMelee(&store->opening_hero);
        store->melee_played = true;
    }
}

static Rectangle StoreFromRightEdge(Rectangle design) {
    design.x += UiWidth() - UI_DESIGN_W;
    return design;
}

static Rectangle StoreFromBottomRight(Rectangle design) {
    return UiBottomRect(StoreFromRightEdge(design));
}

static StoreAction StoreDrawOpening(Store *store, Heroes *heroes) {
    if (ButtonDraw(&store->skip, StoreFromBottomRight(STORE_RESULT_CORNER_BUTTON)))
        StoreFinishCurrentResult(store, heroes, true);
    return STORE_ACTION_NONE;
}

static bool StoreDrawResultNavigation(Store *store, bool last) {
    if (!last) return false;
    Rectangle consume = UiBottomRect((Rectangle){4.0f, 662.0f, 106.0f, 49.5f});
    Rectangle squad = UiBottomRect((Rectangle){236.0f, 662.0f, 106.0f, 49.5f});
    TutorialAnchorSet(TUTORIAL_ANCHOR_PACK_CONSUME, consume);
    TutorialAnchorSet(TUTORIAL_ANCHOR_PACK_SQUAD, squad);
    store->nav_consume_clicked = ButtonDrawEx(&store->nav_train, consume, !StoreInputBlocked(store));
    store->nav_runes_clicked = ButtonDrawEx(
        &store->nav_runes, UiBottomRect((Rectangle){120.0f, 662.0f, 106.0f, 49.5f}), !StoreInputBlocked(store)
    );
    return ButtonDrawEx(&store->nav_squad, squad, !StoreInputBlocked(store));
}

static Rectangle StoreScaledAround(Rectangle rect, float scale) {
    float width = rect.width * scale, height = rect.height * scale;
    return (Rectangle){rect.x + (rect.width - width) * 0.5f, rect.y + (rect.height - height) * 0.5f, width, height};
}

static float StoreClamp01(float value) {
    return Clamp(value, 0.0f, 1.0f);
}

static void StoreDrawPackBonus(const Store *store, Texture2D icon, int rarity, int position) {
    float time = store->result_time;
    Rectangle slot = StoreFromRightEdge(STORE_PACK_RUNE_RECT);
    slot.y += (float)position * STORE_PACK_BONUS_STEP;

    float burst_time = time - STORE_PACK_RUNE_BURST_DELAY;
    if (burst_time >= 0.0f && burst_time < STORE_PACK_RUNE_BURST_DURATION) {
        float fade = StoreClamp01(burst_time / STORE_PACK_RUNE_BURST_DURATION);
        float peak = STORE_PACK_RUNE_BURST_PEAK_BASE * (1.0f + STORE_PACK_RUNE_BURST_PEAK_PER_RARITY * (float)rarity);
        float swell =
            burst_time < STORE_PACK_RUNE_BURST_SWELL_DURATION
                ? Lerp(1.0f, peak, StoreClamp01(burst_time / STORE_PACK_RUNE_BURST_SWELL_DURATION))
                : Lerp(
                      peak,
                      1.0f,
                      StoreClamp01(
                          (burst_time - (STORE_PACK_RUNE_BURST_SWELL_RETURN_DELAY - STORE_PACK_RUNE_BURST_DELAY)) /
                          STORE_PACK_RUNE_BURST_SWELL_DURATION
                      )
                  );
        Rectangle burst = StoreScaledAround(slot, STORE_PACK_RUNE_BURST_SCALE * swell);
        Texture2D texture = GuiTex(GUI_RESULTS_STARBURST);
        DrawTexturePro(
            texture,
            (Rectangle){0.0f, 0.0f, (float)texture.width, (float)texture.height},
            (Rectangle){burst.x + burst.width * 0.5f, burst.y + burst.height * 0.5f, burst.width, burst.height},
            (Vector2){burst.width * 0.5f, burst.height * 0.5f},
            STORE_PACK_RUNE_BURST_SPIN_DEGREES * (burst_time / STORE_PACK_RUNE_BURST_DURATION),
            Fade(WHITE, 1.0f - fade * fade * fade)
        );
    }

    UiDrawTexture(
        icon,
        StoreScaledAround(slot, STORE_PACK_RUNE_ICON_SCALE),
        Fade(WHITE, StoreClamp01(time / STORE_PACK_RUNE_FADE_IN))
    );
}

static void StoreDrawPackBonuses(const Store *store, bool last) {
    int first_bonus = store->reveal_index;
    int shown_until = last ? store->pack_bonus_count : first_bonus + 1;
    if (shown_until > store->pack_bonus_count) shown_until = store->pack_bonus_count;
    if (shown_until > first_bonus + STORE_PACK_BONUS_POSITIONS) shown_until = first_bonus + STORE_PACK_BONUS_POSITIONS;
    for (int b = first_bonus; b < shown_until; b++) {
        StorePackBonus bonus = store->pack_bonuses[b];
        int position = b - first_bonus;
        if (bonus.rune) {
            const RuneDef *rune = RuneDefAt(bonus.def);
            Rectangle slot = StoreFromRightEdge(STORE_PACK_RUNE_RECT);
            if (position == 0 && TutorialSpotlights(TUTORIAL_ANCHOR_PACK_RUNE))
                TutorialDrawGlow(GUI_FTUE_GLOW_RUNE, HudFitRect(slot, 0.5f, 0.5f, 1.1f, 1.1f, 0.828f));
            StoreDrawPackBonus(store, RuneIconLoad(rune->icon), rune->rarity, position);
            if (position == 0) TutorialAnchorSet(TUTORIAL_ANCHOR_PACK_RUNE, slot);
        } else {
            const GearDef *gear = GearDefAt(bonus.def);
            StoreDrawPackBonus(store, GearIconLoad(gear), gear->rarity, position);
        }
    }
}

static StoreAction StoreDrawResultControls(Store *store, Player *player, Heroes *heroes, bool last) {
    bool squad = StoreDrawResultNavigation(store, last);

    bool interactive = !StoreInputBlocked(store);
    if (!last) {
        Rectangle next = StoreFromBottomRight(STORE_RESULT_CORNER_BUTTON);
        TutorialAnchorSet(TUTORIAL_ANCHOR_PACK_NEXT, next);
        if (ButtonDrawEx(&store->next, next, interactive)) {
            store->reveal_index++;
            store->loaded_reveal_index = -1;
            StoreBeginCurrentResult(store);
        }
        return STORE_ACTION_NONE;
    }

    bool again = store->selected_pack >= 0 &&
                 ButtonDrawEx(&store->buy_again, StoreFromBottomRight(STORE_RESULT_BUY_AGAIN_BUTTON), interactive);
    if (ButtonDrawEx(&store->done, StoreFromBottomRight(STORE_RESULT_CORNER_BUTTON), interactive)) {
        if (store->reward_reveal.active) {
            PackHeroClear(&store->opening_hero);
            return StoreFinishRewardStage(store);
        }
        store->view = store->return_view;
        store->info_pack = -1;
        PackHeroClear(&store->opening_hero);
        return STORE_ACTION_NONE;
    }
    if (squad) {
        PackHeroClear(&store->opening_hero);
        return STORE_ACTION_GOTO_SQUAD;
    }
    if (store->nav_consume_clicked) {
        PackHeroClear(&store->opening_hero);
        return STORE_ACTION_GOTO_CONSUME;
    }
    if (store->nav_runes_clicked) {
        PackHeroClear(&store->opening_hero);
        return STORE_ACTION_GOTO_RUNES;
    }
    if (again && StoreRequestPurchase(store, player, heroes, store->selected_pack)) return STORE_ACTION_PURCHASED;
    StoreDrawToast(store);
    return STORE_ACTION_NONE;
}

static StoreAction StoreDrawResult(Store *store, Player *player, Heroes *heroes) {
    HeroCard *card = StoreCurrentCard(store, heroes);
    bool last = store->reveal_index + 1 >= store->result_count;
    if (card && store->result_time >= 0.08f) HeroesDrawDetailsAt(card, (Rectangle){17.0f, 91.0f, 433.0f, 555.0f});
    StoreAction action = StoreDrawResultControls(store, player, heroes, last);
    if (TutorialSpotlights(TUTORIAL_ANCHOR_PACK_RUNE)) TutorialDrawDim(UiRoot());
    StoreDrawPackBonuses(store, last);
    return action;
}

static void StoreFormatPackName(char *out, size_t size, const char *format, const char *name) {
    const char *slot = strstr(format, "{0}");
    if (!slot) {
        StrCopy(out, size, format);
        return;
    }
    snprintf(out, size, "%.*s%s%s", (int)(slot - format), format, name, slot + strlen("{0}"));
}

static bool StoreDialogIsVault(StoreDialog dialog) {
    return dialog == STORE_DIALOG_VAULT_DEPOSIT || dialog == STORE_DIALOG_VAULT_WITHDRAW;
}

static void StoreDialogText(const Store *store, const Player *player, char *header, char *body, size_t size) {
    if (StoreDialogIsVault(store->dialog)) {
        VaultViewDialogText(store, player, header, body, size);
        return;
    }
    const char *name = store->packs[store->pending_pack].name;
    if (store->dialog == STORE_DIALOG_VOUCHER) {
        StoreFormatPackName(header, size, LocGet("VOUCHER_PACK_UNAVAILABLE_TITLE"), name);
        StrCopy(body, size, LocGet("VOUCHER_PACK_UNAVAILABLE_BODY"));
    } else {
        bool afford = store->dialog == STORE_DIALOG_CANT_AFFORD;
        StrCopy(header, size, LocGet(afford ? "MESSAGE_CANT_AFFORD_HEADER" : "MESSAGE_TOO_MANY_HEADER"));
        StrCopy(body, size, LocGet(afford ? "MESSAGE_CANT_AFFORD_BODY" : "MESSAGE_TOO_MANY_BODY_NEW_CONSUME"));
    }
}

typedef struct {
    bool cancelled;
    bool accepted;
} StoreDialogAnswer;

static StoreDialogAnswer StoreDrawGemConfirm(Store *store, Rectangle plate, int price) {
    UiDrawTexture(GuiTex(GUI_STORE_OVERLAY), plate, WHITE);
    Rectangle content = UiRect(plate, 0.5f, 0.15f, 0.86f, 0.4f);
    StoreDrawCenteredFit(
        store->title_font,
        LocGet("HODA_STORE_GEM_CONFIRM_TITLE"),
        UiRect(content, 0.5f, 0.05f, 0.85f, 0.39f),
        MESSAGE_POPUP_TITLE_SIZE,
        MESSAGE_POPUP_TEXT_COLOR
    );
    Rectangle body = UiRect(content, 0.5f, 1.0f, 0.95f, 0.5f);
    const char *question = LocGet("HODA_STORE_GEM_CONFIRM_BODY");
    float size = MessagePopupFitSize(store->body_font, question, body, MESSAGE_POPUP_MESSAGE_SIZE);
    MessagePopupDrawText(store->body_font, question, body, size, MESSAGE_POPUP_TEXT_COLOR);
    MessagePopupDrawPrice(
        UiRect(plate, 0.65f, 0.625f, 0.2f, 0.15f), LocGet("REFRESH_COST"), GUI_STORE_CURRENCY_GEMS, price, WHITE
    );
    Rectangle row = UiRect(plate, 0.5f, 0.85f, 0.8f, 0.17f);
    return (StoreDialogAnswer){
        .cancelled = ButtonDraw(&store->gem_cancel, UiRect(row, 0.1f, 0.5f, 0.4f, 0.9f)),
        .accepted = ButtonDraw(&store->gem_confirm, UiRect(row, 0.95f, 0.5f, 0.4f, 0.9f)),
    };
}

static StoreDialogAnswer StoreDrawMessageDialog(Store *store, const Player *player, Rectangle plate) {
    char header[STORE_DIALOG_TEXT_CAPACITY];
    char body[STORE_DIALOG_TEXT_CAPACITY];
    StoreDialogText(store, player, header, body, sizeof(header));
    UiDrawTexture(GuiTex(GUI_STORE_OVERLAY), plate, WHITE);
    Rectangle content = UiRect(plate, 0.5f, 0.5f, 0.8f, 0.8f);
    StoreDrawCenteredFit(
        store->title_font, header, UiRect(content, 0.5f, 0.0f, 1.0f, 0.2f), 30.0f, (Color){242, 236, 218, 255}
    );
    MessagePopupDrawText(
        store->body_font, body, UiRect(content, 0.5f, 0.5f, 1.0f, 0.4f), STORE_DIALOG_TEXT_SIZE, WHITE
    );
    if (!StoreDialogIsVault(store->dialog))
        return (StoreDialogAnswer){.accepted = ButtonDraw(&store->dialog_ok, MessagePopupOkButton(plate))};
    Rectangle row = MessagePopupChoiceRow(plate);
    return (StoreDialogAnswer){
        .cancelled = ButtonDraw(&store->dialog_cancel, UiRect(row, 0.0f, 0.0f, 0.5f, 1.0f)),
        .accepted = ButtonDraw(&store->dialog_ok, UiRect(row, 1.0f, 0.0f, 0.5f, 1.0f)),
    };
}

static bool StoreDrawDialog(Store *store, Player *player, Heroes *heroes) {
    if (store->dialog == STORE_DIALOG_NONE) return false;
    bool gems = store->dialog == STORE_DIALOG_CONFIRM_GEMS;
    MessagePopupDrawScrim();
    Rectangle plate = gems ? MessagePopupRectShaped(1.0f, STORE_GEM_CONFIRM_ASPECT) : MessagePopupRect();
    StoreDialogAnswer answer =
        gems ? StoreDrawGemConfirm(store, plate, StoreActiveOffer(&store->packs[store->pending_pack], player).price)
             : StoreDrawMessageDialog(store, player, plate);
    if (answer.cancelled) {
        store->dialog = STORE_DIALOG_NONE;
        return false;
    }
    if (answer.accepted) {
        StoreDialog dialog = store->dialog;
        store->dialog = STORE_DIALOG_NONE;
        store->dialog_press_armed = false;
        if (dialog == STORE_DIALOG_CANT_AFFORD) StoreShowPage(store, true);
        if (StoreDialogIsVault(dialog)) return VaultViewConfirm(player, dialog);
        return gems && StoreTryPurchase(store, player, heroes, store->pending_pack);
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) store->dialog_press_armed = true;
    if (!store->dialog_press_armed || CheckCollisionPointRec(UiMouse(), plate) ||
        !IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
        return false;
    store->dialog = STORE_DIALOG_NONE;
    store->dialog_press_armed = false;
    GuiSoundPlay(SND_UI_POPUP_CLOSE);
    return false;
}

StoreAction StoreDraw(Store *store, Player *player, Heroes *heroes, float dt) {
    if (dt < 0.0f) dt = 0.0f;
    bool server_purchased = StorePollServerPurchase(store, player, heroes);
    if (store->status_time > 0.0f) store->status_time = fmaxf(0.0f, store->status_time - dt);
    StoreAdvanceGemPurchase(store, dt);
    if (store->view == STORE_VIEW_HEROES || store->view == STORE_VIEW_ITEMS || store->view == STORE_VIEW_FEATURED) {
        store->bullet_time += dt;
    } else {
        store->dragging = false;
        store->drag_scrolled = false;
    }

    if (store->view == STORE_VIEW_OPENING || store->view == STORE_VIEW_RESULT) {
        StoreEnsureCurrentHero(store, heroes);
        PackHeroUpdate(&store->opening_hero, dt);
        PackSceneUpdate(&store->opening_scene, dt);
    }
    if (store->view == STORE_VIEW_OPENING) {
        float phase_dt = dt;
        if (store->reveal_hitch_guard_frames > 0) {
            store->reveal_hitch_guard_frames--;
            if (phase_dt > 0.20f) phase_dt = 0.05f;
        }
        float previous = store->phase_time;
        store->phase_time += phase_dt;
        if (!store->sequence_sound_played && previous < STORE_OPEN_SEQUENCE_START &&
            store->phase_time >= STORE_OPEN_SEQUENCE_START) {
            GuiSoundPlay(SND_PACK_REVEAL);
            store->sequence_sound_played = true;
        }
        if (store->phase_time >= STORE_OPEN_COMPLETE) StoreFinishCurrentResult(store, heroes, false);
    } else if (store->view == STORE_VIEW_RESULT) {
        store->result_time += dt;
    }

    StoreAction action = STORE_ACTION_NONE;
    switch (store->view) {
        case STORE_VIEW_LANDING:
            action = StoreDrawLanding(store);
            break;
        case STORE_VIEW_HEROES:
            action = StoreDrawPackPage(store, player, heroes, LocGet("BUTTON_STORE_HERO_TAB"));
            break;
        case STORE_VIEW_ITEMS:
            action = StoreDrawPackPage(store, player, heroes, LocGet("HODA_STORE_ITEMS_TAB"));
            break;
        case STORE_VIEW_FEATURED:
            action = StoreDrawPackPage(store, player, heroes, LocGet("BUTTON_STORE_FEATURED_TAB"));
            break;
        case STORE_VIEW_VAULT:
            action = StoreDrawVaultPage(store, player);
            break;
        case STORE_VIEW_GEMS:
            action = StoreDrawGemsPage(store);
            break;
        case STORE_VIEW_OPENING:
            action = StoreDrawOpening(store, heroes);
            break;
        case STORE_VIEW_RESULT:
            action = StoreDrawResult(store, player, heroes);
            break;
        case STORE_VIEW_ITEM_REVEAL:
            action = StoreDrawItemReveal(store, player, heroes, dt);
            break;
    }
    if (StoreDrawGemPurchase(store, player)) action = STORE_ACTION_PURCHASED;
    if (StoreDrawDialog(store, player, heroes) || server_purchased) action = STORE_ACTION_PURCHASED;
    return action;
}
