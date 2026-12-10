#define PORTRAIT_SIZE 128
#define PORTRAIT_FRAME_BORDER 8
#define PORTRAIT_ART_BOTTOM 92
#define PORTRAIT_STAR_BAND_TOP 76
#define PORTRAIT_STAR_MIN_GREEN 80
#define PORTRAIT_STAR_GREEN_LEAD 15
#define PORTRAIT_STAR_HALO 2
#define PORTRAIT_OVERLAY_DIR EXTRA_ASSET_DIR "gui/portrait_frames/"
#define PORTRAIT_OVERLAY_MAX_STARS 3
#define PORTRAIT_OVERLAY_OPAQUE_ALPHA 250
#define PORTRAIT_REF_CAPACITY 256

typedef struct {
    Rarity painted;
    Rarity framed;
    int stars;
} PortraitRarity;

typedef struct {
    bool looked_up;
    Image image;
    Rectangle window;
} PortraitOverlay;

static const char *const PORTRAIT_OVERLAY_RARITY_NAMES[RARITY_MYTHIC + 1] = {
    [RARITY_COMMON] = "common",
    [RARITY_UNCOMMON] = "uncommon",
    [RARITY_RARE] = "rare",
    [RARITY_EPIC] = "epic",
    [RARITY_LEGENDARY] = "legendary",
};

static PortraitOverlay portrait_overlays[RARITY_MYTHIC + 1][PORTRAIT_OVERLAY_MAX_STARS + 1];

static int PortraitCardStars(Rarity painted, int stars) {
    return painted == RARITY_LEGENDARY ? stars : 0;
}

PortraitRarity PortraitRarityOf(const Character *ch) {
    return (PortraitRarity){
        ch->original_rarity,
        ch->ascended ? RARITY_MYTHIC : ch->rarity,
        PortraitCardStars(ch->original_rarity, ch->stars),
    };
}

PortraitRarity PortraitRarityOfDefinition(const cJSON *def) {
    Rarity played = RarityFromString(JsonStr(def, "rarity"));
    const char *original = JsonStr(def, "original_rarity");
    Rarity painted = original[0] ? RarityFromString(original) : played;
    return (PortraitRarity){painted, played, PortraitCardStars(painted, JsonInt(def, "stars"))};
}

PortraitRarity PortraitRarityAsPainted(void) {
    return (PortraitRarity){0};
}

const char *PortraitOverlayRef(PortraitRarity rarity) {
    if (rarity.framed < RARITY_COMMON || rarity.framed > RARITY_MYTHIC) return NULL;
    const char *name = PORTRAIT_OVERLAY_RARITY_NAMES[rarity.framed];
    if (!name || rarity.stars < 0 || rarity.stars > PORTRAIT_OVERLAY_MAX_STARS) return NULL;
    return TextFormat(PORTRAIT_OVERLAY_DIR "%s_%d.png", name, rarity.stars);
}

static bool PortraitHasPaintedLayout(Image image) {
    return image.data && image.width == PORTRAIT_SIZE && image.height == PORTRAIT_SIZE &&
           image.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
}

static Color *PortraitPixel(Image image, int x, int y) {
    return &((Color *)image.data)[y * image.width + x];
}

static bool PortraitInsideArt(int x, int y) {
    return x >= PORTRAIT_FRAME_BORDER && x < PORTRAIT_SIZE - PORTRAIT_FRAME_BORDER && y >= PORTRAIT_FRAME_BORDER &&
           y < PORTRAIT_ART_BOTTOM;
}

static Rectangle PortraitArtRect(void) {
    return (Rectangle){
        PORTRAIT_FRAME_BORDER,
        PORTRAIT_FRAME_BORDER,
        PORTRAIT_SIZE - 2 * PORTRAIT_FRAME_BORDER,
        PORTRAIT_ART_BOTTOM - PORTRAIT_FRAME_BORDER
    };
}

Rectangle PortraitOverlayWindow(Image overlay) {
    int left = overlay.width, top = overlay.height, right = -1, bottom = -1;
    for (int y = 0; y < overlay.height; y++) {
        for (int x = 0; x < overlay.width; x++) {
            if (PortraitPixel(overlay, x, y)->a >= PORTRAIT_OVERLAY_OPAQUE_ALPHA) continue;
            if (x < left) left = x;
            if (x > right) right = x;
            if (y < top) top = y;
            if (y > bottom) bottom = y;
        }
    }
    if (right < 0) return (Rectangle){0};
    return (Rectangle){(float)left, (float)top, (float)(right - left + 1), (float)(bottom - top + 1)};
}

static bool PortraitIsLegendaryGreen(Color pixel) {
    return pixel.g >= PORTRAIT_STAR_MIN_GREEN && pixel.g - pixel.r >= PORTRAIT_STAR_GREEN_LEAD &&
           pixel.g - pixel.b >= PORTRAIT_STAR_GREEN_LEAD;
}

typedef struct {
    bool covered[PORTRAIT_ART_BOTTOM][PORTRAIT_SIZE];
} PortraitStarMask;

static bool PortraitInsideStarBand(int x, int y) {
    return y >= PORTRAIT_STAR_BAND_TOP && PortraitInsideArt(x, y);
}

static void PortraitStarMaskCoverHalo(PortraitStarMask *mask, int star_x, int star_y) {
    for (int y = star_y - PORTRAIT_STAR_HALO; y <= star_y + PORTRAIT_STAR_HALO; y++)
        for (int x = star_x - PORTRAIT_STAR_HALO; x <= star_x + PORTRAIT_STAR_HALO; x++)
            if (PortraitInsideStarBand(x, y)) mask->covered[y][x] = true;
}

static bool PortraitIsCleanArt(const PortraitStarMask *mask, int x, int y) {
    return PortraitInsideArt(x, y) && !mask->covered[y][x];
}

typedef struct {
    float red, green, blue, weight;
} PortraitBlend;

static void PortraitBlendNearestCleanArt(
    PortraitBlend *blend, Image portrait, const PortraitStarMask *mask, int x, int y, int step_x, int step_y
) {
    int distance = 1;
    while (PortraitInsideArt(x + step_x * distance, y + step_y * distance) &&
           !PortraitIsCleanArt(mask, x + step_x * distance, y + step_y * distance))
        distance++;
    if (!PortraitIsCleanArt(mask, x + step_x * distance, y + step_y * distance)) return;
    Color pixel = *PortraitPixel(portrait, x + step_x * distance, y + step_y * distance);
    float weight = 1.0f / (float)distance;
    blend->red += pixel.r * weight;
    blend->green += pixel.g * weight;
    blend->blue += pixel.b * weight;
    blend->weight += weight;
}

void PortraitPaintOverPaintedStars(Image *portrait) {
    if (!PortraitHasPaintedLayout(*portrait)) return;
    static PortraitStarMask mask;
    mask = (PortraitStarMask){0};
    for (int y = PORTRAIT_STAR_BAND_TOP; y < PORTRAIT_ART_BOTTOM; y++)
        for (int x = PORTRAIT_FRAME_BORDER; x < PORTRAIT_SIZE - PORTRAIT_FRAME_BORDER; x++)
            if (PortraitIsLegendaryGreen(*PortraitPixel(*portrait, x, y))) PortraitStarMaskCoverHalo(&mask, x, y);
    Image clean = ImageCopy(*portrait);
    for (int y = PORTRAIT_STAR_BAND_TOP; y < PORTRAIT_ART_BOTTOM; y++) {
        for (int x = PORTRAIT_FRAME_BORDER; x < PORTRAIT_SIZE - PORTRAIT_FRAME_BORDER; x++) {
            if (!mask.covered[y][x]) continue;
            PortraitBlend blend = {0};
            PortraitBlendNearestCleanArt(&blend, clean, &mask, x, y, -1, 0);
            PortraitBlendNearestCleanArt(&blend, clean, &mask, x, y, 1, 0);
            PortraitBlendNearestCleanArt(&blend, clean, &mask, x, y, 0, -1);
            if (blend.weight <= 0.0f) continue;
            Color *pixel = PortraitPixel(*portrait, x, y);
            pixel->r = (unsigned char)(blend.red / blend.weight + 0.5f);
            pixel->g = (unsigned char)(blend.green / blend.weight + 0.5f);
            pixel->b = (unsigned char)(blend.blue / blend.weight + 0.5f);
        }
    }
    UnloadImage(clean);
}

Image PortraitCompose(Image portrait, Image overlay, Rectangle window) {
    Image canvas = GenImageColor(overlay.width, overlay.height, BLANK);
    ImageDraw(&canvas, portrait, PortraitArtRect(), window, WHITE);
    ImageDraw(
        &canvas,
        overlay,
        (Rectangle){0, 0, (float)overlay.width, (float)overlay.height},
        (Rectangle){0, 0, (float)overlay.width, (float)overlay.height},
        WHITE
    );
    return canvas;
}

static const PortraitOverlay *PortraitOverlayFor(PortraitRarity rarity) {
    const char *ref = PortraitOverlayRef(rarity);
    if (!ref) return NULL;
    PortraitOverlay *overlay = &portrait_overlays[rarity.framed][rarity.stars];
    if (!overlay->looked_up) {
        overlay->looked_up = true;
        if (ResourceExists(ref)) overlay->image = ResourceLoadImage(ref);
        if (overlay->image.data) {
            ImageFormat(&overlay->image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            overlay->window = PortraitOverlayWindow(overlay->image);
        }
    }
    return overlay->image.data && overlay->window.width > 0 ? overlay : NULL;
}

void PortraitOverlaysUnload(void) {
    for (int rarity = 0; rarity <= RARITY_MYTHIC; rarity++) {
        for (int stars = 0; stars <= PORTRAIT_OVERLAY_MAX_STARS; stars++) {
            PortraitOverlay *overlay = &portrait_overlays[rarity][stars];
            if (overlay->image.data) UnloadImage(overlay->image);
            *overlay = (PortraitOverlay){0};
        }
    }
}

static Texture2D PortraitLoadFramed(const char *ref, PortraitRarity rarity, const PortraitOverlay *overlay) {
    Image image = ResourceLoadImage(ref);
    if (!image.data) return (Texture2D){0};
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    if (!PortraitHasPaintedLayout(image)) {
        Texture2D painted = LoadTextureFromImage(image);
        UnloadImage(image);
        return painted;
    }
    if (rarity.painted == RARITY_LEGENDARY) PortraitPaintOverPaintedStars(&image);
    Image framed = PortraitCompose(image, overlay->image, overlay->window);
    UnloadImage(image);
    Texture2D texture = LoadTextureFromImage(framed);
    UnloadImage(framed);
    return texture;
}

GuiId PortraitHiddenTile(Rarity rarity) {
    switch (rarity) {
        case RARITY_COMMON:
            return GUI_GALLERY_SHADOW_COMMON;
        case RARITY_UNCOMMON:
            return GUI_GALLERY_SHADOW_UNCOMMON;
        case RARITY_RARE:
            return GUI_GALLERY_SHADOW_RARE;
        case RARITY_EPIC:
            return GUI_GALLERY_SHADOW_EPIC;
        default:
            return GUI_GALLERY_SHADOW_LEGENDARY;
    }
}

const char *GuiPortraitRef(const char *icon) {
    const char *original = TextFormat(CACHE_RESOURCE("%s"), icon);
    return ResourceExists(original) ? original : TextFormat(POST_4_4_PORTRAIT_DIR "%s.png", icon);
}

Texture2D GuiPortraitLoad(const char *icon, PortraitRarity rarity) {
    char ref[PORTRAIT_REF_CAPACITY];
    StrCopy(ref, sizeof(ref), GuiPortraitRef(icon));
    if (!ResourceExists(ref)) TraceLog(LOG_FATAL, "Assets: missing portrait %s", icon);
    const PortraitOverlay *overlay = PortraitOverlayFor(rarity);
    Texture2D t = overlay ? PortraitLoadFramed(ref, rarity, overlay) : ResourceLoadTexture(ref);
    if (t.id == 0) TraceLog(LOG_FATAL, "Assets: failed to load portrait %s", ref);
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    return t;
}
