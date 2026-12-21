#define HERO_STARS_PER_TIER 5
#define HERO_STAR_TIERS 3
#define HERO_STAR_RANK_MAX (HERO_STAR_TIERS * HERO_STARS_PER_TIER)
#define HERO_STAR_MAX_COPIES_PER_STAR HERO_STAR_TIERS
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
    int copies[HERO_STAR_MAX_COPIES_PER_STAR];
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

static const float HERO_STAR_PORTRAIT_CENTRE_Y = 83.0f / 128.0f;
static const float HERO_STAR_PORTRAIT_SIZE = 20.0f / 128.0f;
static const float HERO_STAR_PORTRAIT_SPACING = 19.0f / 128.0f;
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
    int rank, Vector2 centre, float size, float spacing, bool show_empty, Color tint, float earning_pulse
) {
    int lit = HeroStarsLit(rank);
    int shown = show_empty ? HERO_STARS_PER_TIER : lit;
    if (shown == 0) return;
    Texture2D star = HeroStarTexture(HeroStarTierOf(rank));
    Texture2D empty = HeroStarTexture(HERO_STAR_TIER_SILVER);
    float left = centre.x - spacing * (float)(shown - 1) * 0.5f;
    int earning = earning_pulse >= 0.0f ? lit - 1 : -1;
    for (int i = 0; i < shown; i++) {
        Rectangle dst = HeroStarSlot(centre, left, spacing, size, i);
        if (i >= lit || i == earning) UiDrawTexture(empty, dst, HERO_STAR_EMPTY_TINT);
        if (i >= lit) continue;
        if (i != earning) {
            UiDrawTexture(star, dst, tint);
            continue;
        }
        float grown = size * (1.0f + HERO_STAR_EARNING_GROWTH * earning_pulse);
        Color fade = Fade(tint, HERO_STAR_EARNING_MIN_ALPHA + (1.0f - HERO_STAR_EARNING_MIN_ALPHA) * earning_pulse);
        UiDrawTexture(star, HeroStarSlot(centre, left, spacing, grown, i), fade);
    }
}

void HeroStarsDrawRow(int rank, Vector2 centre, float size, float spacing, bool show_empty, Color tint) {
    HeroStarsDrawRowWith(rank, centre, size, spacing, show_empty, tint, -1.0f);
}

float HeroStarsEarningPulse(double seconds) {
    return 0.5f + 0.5f * sinf((float)(seconds * HERO_STAR_EARNING_PULSE_HZ * 2.0 * PI));
}

void HeroStarsDrawEarning(int rank, Vector2 centre, float size, float spacing, float pulse) {
    HeroStarsDrawRowWith(rank, centre, size, spacing, true, WHITE, Clamp(pulse, 0.0f, 1.0f));
}

void HeroStarsDrawOnPortrait(int rank, Rectangle portrait, Color tint) {
    Vector2 centre = {portrait.x + portrait.width * 0.5f, portrait.y + portrait.height * HERO_STAR_PORTRAIT_CENTRE_Y};
    HeroStarsDrawRow(
        rank, centre, portrait.width * HERO_STAR_PORTRAIT_SIZE, portrait.width * HERO_STAR_PORTRAIT_SPACING, false, tint
    );
}
