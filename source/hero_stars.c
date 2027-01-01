#define HERO_STARS_PER_TIER 5
#define HERO_STAR_TIERS 3
#define HERO_STAR_RANK_MAX (HERO_STAR_TIERS * HERO_STARS_PER_TIER)
#define HERO_STAR_COPIES_TO_MAX (HERO_STARS_PER_TIER * HERO_STAR_TIERS * (HERO_STAR_TIERS + 1) / 2)
#define HERO_STARS_KEPT_KEY "HODA_HERO_STARS_KEPT"
#define HERO_STAR_ART CACHE_BUNDLE_RESOURCE("MissionLineSmart", "star")

typedef enum {
    HERO_STAR_TIER_NONE,
    HERO_STAR_TIER_BRONZE,
    HERO_STAR_TIER_SILVER,
    HERO_STAR_TIER_GOLD,
} HeroStarTier;

typedef struct {
    int target;
    int rank_before;
    int rank_after;
    int copies[HERO_STAR_COPIES_TO_MAX];
    int copy_count;
    int new_target;
} HeroStarsMerge;

typedef struct {
    float hue;
    float saturation_scale;
    float value_scale;
} HeroStarTint;

static const HeroStarTint HERO_STAR_TINTS[HERO_STAR_TIERS + 1] = {
    [HERO_STAR_TIER_BRONZE] = {22.0f, 0.7f, 0.9f},
    [HERO_STAR_TIER_SILVER] = {215.0f, 0.08f, 1.04f},
    [HERO_STAR_TIER_GOLD] = {46.0f, 0.88f, 1.12f},
};

static const char *const HERO_STAR_TIER_KEYS[HERO_STAR_TIERS + 1] = {
    [HERO_STAR_TIER_BRONZE] = "HODA_HERO_STARS_TIER_BRONZE",
    [HERO_STAR_TIER_SILVER] = "HODA_HERO_STARS_TIER_SILVER",
    [HERO_STAR_TIER_GOLD] = "HODA_HERO_STARS_TIER_GOLD",
};

static const int HERO_STAR_GOLD_COST[HERO_STAR_TIERS + 1] = {
    [HERO_STAR_TIER_BRONZE] = 500,
    [HERO_STAR_TIER_SILVER] = 1000,
    [HERO_STAR_TIER_GOLD] = 1500,
};

static const float HERO_STARS_ROW_STAR_OVERLAP = 0.95f;
static const float HERO_STAR_PORTRAIT_SIZE = 20.0f;
static const float HERO_STAR_PORTRAIT_SIDE_GAP = 2.0f;
static const float HERO_STAR_PORTRAIT_TOP_GAP = 1.0f;
static const float HERO_STAR_PORTRAIT_CLEAR_ABOVE_TIP = 1.4f;
static const float HERO_STAR_PORTRAIT_SPACING = 0.76f;
static const float HERO_STAR_PORTRAIT_TILT_DEGREES = -12.0f;
static const Color HERO_STAR_EMPTY_TINT = {74, 76, 80, 235};
static const double HERO_STAR_EARNING_PULSE_HZ = 1.25;
static const float HERO_STAR_EARNING_MIN_ALPHA = 0.2f;
static const float HERO_STAR_EARNING_GROWTH = 0.22f;

static Texture2D hero_star_textures[HERO_STAR_TIERS + 1];

int HeroStarClampRank(int rank) {
    return rank < 0 ? 0 : rank > HERO_STAR_RANK_MAX ? HERO_STAR_RANK_MAX : rank;
}

HeroStarTier HeroStarTierOf(int rank) {
    rank = HeroStarClampRank(rank);
    return rank == 0 ? HERO_STAR_TIER_NONE : (HeroStarTier)((rank - 1) / HERO_STARS_PER_TIER + 1);
}

int HeroStarsLit(int rank) {
    rank = HeroStarClampRank(rank);
    return rank == 0 ? 0 : (rank - 1) % HERO_STARS_PER_TIER + 1;
}

int HeroStarCopiesFor(int rank) {
    if (rank < 0 || rank >= HERO_STAR_RANK_MAX) return 0;
    return rank / HERO_STARS_PER_TIER + 1;
}

int HeroStarBonusLevels(int rank) {
    int levels = 0;
    for (int below = 0; below < HeroStarClampRank(rank); below++) levels += HeroStarCopiesFor(below);
    return levels;
}

int HeroStarRankWithCopies(int rank, int copies) {
    rank = HeroStarClampRank(rank);
    while (rank < HERO_STAR_RANK_MAX && copies >= HeroStarCopiesFor(rank)) copies -= HeroStarCopiesFor(rank++);
    return rank;
}

int HeroStarCopiesBetween(int rank, int reached) {
    return HeroStarBonusLevels(reached) - HeroStarBonusLevels(rank);
}

int HeroStarGoldBetween(int rank, int reached) {
    int gold = 0;
    for (int next = HeroStarClampRank(rank) + 1; next <= HeroStarClampRank(reached); next++)
        gold += HERO_STAR_GOLD_COST[HeroStarTierOf(next)];
    return gold;
}

int HeroStarRankWithGold(int rank, int reached, int gold) {
    while (reached > rank && HeroStarGoldBetween(rank, reached) > gold) reached--;
    return reached;
}

int HeroStarsLitBefore(int rank, int reached) {
    return HeroStarTierOf(rank) == HeroStarTierOf(reached) ? HeroStarsLit(rank) : 0;
}

const char *HeroStarTierName(HeroStarTier tier) {
    return tier > HERO_STAR_TIER_NONE && tier <= HERO_STAR_TIERS ? LocGet(HERO_STAR_TIER_KEYS[tier]) : "";
}

void HeroStarsSetRank(Character *ch, int rank) {
    rank = HeroStarClampRank(rank);
    int added = HeroStarBonusLevels(rank) - HeroStarBonusLevels(ch->star_rank);
    for (int tier = 0; tier < TIER_COUNT; tier++) ch->stats[tier].max_level += added;
    ch->star_rank = rank;
}

bool HeroStarsEarnable(const Character *ch) {
    return ch->stats[ch->max_tier].catalog_max_level > 1;
}

bool HeroStarsTargetReady(const Character *ch) {
    return HeroStarsEarnable(ch) && ch->tier == ch->max_tier && ch->star_rank < HERO_STAR_RANK_MAX;
}

bool HeroStarsRaisedToTopTier(const Character *ch) {
    if (ch->tier != ch->max_tier) return false;
    for (int lower = 0; lower < (int)ch->max_tier; lower++)
        if (ch->has_tier[lower]) return true;
    return false;
}

static Color HeroStarRecolor(Color pixel, HeroStarTint tint) {
    Vector3 hsv = ColorToHSV(pixel);
    float value = Clamp(hsv.z * tint.value_scale, 0.0f, 1.0f);
    Color out = ColorFromHSV(tint.hue, Clamp(hsv.y * tint.saturation_scale, 0.0f, 1.0f), value);
    out.a = pixel.a;
    return out;
}

static Texture2D HeroStarTextureLoad(HeroStarTier tier) {
    Image image = ResourceLoadImage(HERO_STAR_ART);
    if (!image.data) TraceLog(LOG_FATAL, "HeroStars: missing star art");
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Color *pixels = (Color *)image.data;
    for (int i = 0; i < image.width * image.height; i++) pixels[i] = HeroStarRecolor(pixels[i], HERO_STAR_TINTS[tier]);
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    GenTextureMipmaps(&texture);
    SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
    return texture;
}

static Texture2D HeroStarTexture(HeroStarTier tier) {
    if (tier <= HERO_STAR_TIER_NONE || tier > HERO_STAR_TIERS) tier = HERO_STAR_TIER_GOLD;
    if (hero_star_textures[tier].id == 0) hero_star_textures[tier] = HeroStarTextureLoad(tier);
    return hero_star_textures[tier];
}

void HeroStarsUnload(void) {
    for (int tier = 0; tier <= HERO_STAR_TIERS; tier++) {
        if (hero_star_textures[tier].id) UnloadTexture(hero_star_textures[tier]);
        hero_star_textures[tier] = (Texture2D){0};
    }
}

static Rectangle HeroStarSlot(Vector2 centre, float left, float spacing, float size, int index) {
    return (Rectangle){left + spacing * (float)index - size * 0.5f, centre.y - size * 0.5f, size, size};
}

static void HeroStarsDrawRowWith(
    int rank, int earned, Vector2 centre, float size, float spacing, bool show_empty, Color tint, float pulse
) {
    int lit = HeroStarsLit(rank);
    int shown = show_empty ? HERO_STARS_PER_TIER : lit;
    if (shown == 0) return;
    Texture2D star = HeroStarTexture(HeroStarTierOf(rank));
    Texture2D empty = HeroStarTexture(HERO_STAR_TIER_SILVER);
    float left = centre.x - spacing * (float)(shown - 1) * 0.5f;
    for (int i = 0; i < shown; i++) {
        Rectangle dst = HeroStarSlot(centre, left, spacing, size, i);
        if (i >= earned) UiDrawTexture(empty, dst, HERO_STAR_EMPTY_TINT);
        if (i >= lit) continue;
        if (i < earned) {
            UiDrawTexture(star, dst, tint);
            continue;
        }
        float grown = size * (1.0f + HERO_STAR_EARNING_GROWTH * pulse);
        Color fade = Fade(tint, HERO_STAR_EARNING_MIN_ALPHA + (1.0f - HERO_STAR_EARNING_MIN_ALPHA) * pulse);
        UiDrawTexture(star, HeroStarSlot(centre, left, spacing, grown, i), fade);
    }
}

void HeroStarsDrawRow(int rank, Vector2 centre, float size, float spacing, bool show_empty, Color tint) {
    HeroStarsDrawRowWith(rank, HeroStarsLit(rank), centre, size, spacing, show_empty, tint, 0.0f);
}

float HeroStarsEarningPulse(double seconds) {
    return 0.5f + 0.5f * sinf((float)(seconds * HERO_STAR_EARNING_PULSE_HZ * 2.0 * PI));
}

void HeroStarsDrawEarning(int rank, int reached, Vector2 centre, float size, float spacing, float pulse) {
    int earned = HeroStarsLitBefore(rank, reached);
    HeroStarsDrawRowWith(reached, earned, centre, size, spacing, true, WHITE, Clamp(pulse, 0.0f, 1.0f));
}

static float HeroStarsRowStarSize(Rectangle row) {
    return row.width / (HERO_STARS_ROW_STAR_OVERLAP * (float)(HERO_STARS_PER_TIER - 1) + 1.0f);
}

static Vector2 HeroStarsRowCentre(Rectangle row) {
    return (Vector2){row.x + row.width * 0.5f, row.y + row.height * 0.5f};
}

void HeroStarsDrawInRow(int rank, Rectangle row) {
    float size = HeroStarsRowStarSize(row);
    HeroStarsDrawRow(rank, HeroStarsRowCentre(row), size, size * HERO_STARS_ROW_STAR_OVERLAP, true, WHITE);
}

void HeroStarsDrawEarningInRow(int rank, int reached, Rectangle row, float pulse) {
    float size = HeroStarsRowStarSize(row);
    HeroStarsDrawEarning(rank, reached, HeroStarsRowCentre(row), size, size * HERO_STARS_ROW_STAR_OVERLAP, pulse);
}

Rectangle HeroStarsPortraitArea(Rectangle portrait, float left_limit) {
    float unit = portrait.width / (float)PORTRAIT_SIZE;
    float left = fmaxf(portrait.x + (PORTRAIT_ART_LEFT + HERO_STAR_PORTRAIT_SIDE_GAP) * unit, left_limit);
    float right = portrait.x + (PORTRAIT_ART_RIGHT - HERO_STAR_PORTRAIT_SIDE_GAP) * unit;
    float tips = PORTRAIT_ART_TOP + HERO_STAR_PORTRAIT_TOP_GAP;
    float top = portrait.y + (tips - HERO_STAR_PORTRAIT_CLEAR_ABOVE_TIP) * unit;
    return (Rectangle){left, top, right - left, HERO_STAR_PORTRAIT_SIZE * unit};
}

Rectangle HeroStarsPortraitRow(int rank, Rectangle portrait, float left_limit) {
    Rectangle area = HeroStarsPortraitArea(portrait, left_limit);
    float stars_wide = HERO_STAR_PORTRAIT_SPACING * (float)(HeroStarsLit(rank) - 1) + 1.0f;
    float size = fminf(area.height, area.width / stars_wide);
    float width = size * stars_wide;
    float centred = portrait.x + (portrait.width - width) * 0.5f;
    float left = Clamp(centred, area.x, area.x + area.width - width);
    return (Rectangle){left, area.y + (area.height - size) * 0.5f, width, size};
}

static void HeroStarDrawTilted(Texture2D star, Vector2 centre, float size, Color tint) {
    Rectangle src = {0.0f, 0.0f, (float)star.width, (float)star.height};
    Rectangle dst = {centre.x, centre.y, size, size};
    DrawTexturePro(star, src, dst, (Vector2){size * 0.5f, size * 0.5f}, HERO_STAR_PORTRAIT_TILT_DEGREES, tint);
}

void HeroStarsDrawOnPortrait(int rank, Rectangle portrait, float left_limit, Color tint) {
    int lit = HeroStarsLit(rank);
    if (lit == 0) return;
    Rectangle row = HeroStarsPortraitRow(rank, portrait, left_limit);
    float size = row.height;
    Vector2 first = {row.x + size * 0.5f, row.y + size * 0.5f};
    Texture2D star = HeroStarTexture(HeroStarTierOf(rank));
    for (int i = 0; i < lit; i++)
        HeroStarDrawTilted(
            star, (Vector2){first.x + size * HERO_STAR_PORTRAIT_SPACING * (float)i, first.y}, size, tint
        );
}
