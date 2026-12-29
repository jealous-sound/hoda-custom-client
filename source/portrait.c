#define PORTRAIT_SIZE 128
#define PORTRAIT_ART_LEFT 9
#define PORTRAIT_ART_TOP 9
#define PORTRAIT_ART_RIGHT 119
#define PORTRAIT_ART_BOTTOM 92
#define PORTRAIT_MYTHIC_STAR_TOP 77
#define PORTRAIT_FRAME_SAMPLE_X 4
#define PORTRAIT_STAR_MIN_GREEN 80
#define PORTRAIT_STAR_GREEN_LEAD 15
#define PORTRAIT_STAR_HALO 2
#define PORTRAIT_FILL_DIAGONAL_WEIGHT 0.7f
#define PORTRAIT_FILL_SMOOTHING_PASSES 24
#define PORTRAIT_OVERLAY_DIR EXTRA_ASSET_DIR "gui/portrait_frames/"
#define PORTRAIT_STAR_FILL_DIR EXTRA_ASSET_DIR "gui/portrait_star_fills/"
#define PORTRAIT_PAINTED_MAX_STARS 3
#define PORTRAIT_OVERLAY_OPAQUE_ALPHA 250
#define PORTRAIT_REF_CAPACITY 256

typedef struct {
    Rarity painted;
    Rarity played;
    int painted_stars;
} PortraitRarity;

typedef struct {
    Texture2D texture;
    Rarity frame;
    bool as_painted;
} FramedPortrait;

typedef struct {
    int left, top, right, bottom;
} PortraitZone;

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
    [RARITY_MYTHIC] = "mythic",
};

static const PortraitZone PORTRAIT_PAINTED_STAR_ZONES[PORTRAIT_PAINTED_MAX_STARS + 1] = {
    [1] = {53, 79, 75, PORTRAIT_ART_BOTTOM},
    [2] = {43, 79, 83, PORTRAIT_ART_BOTTOM},
    [3] = {33, 74, 95, PORTRAIT_ART_BOTTOM},
};

static PortraitOverlay portrait_overlays[RARITY_MYTHIC + 1];

PortraitRarity PortraitRarityOf(const Character *ch) {
    return (PortraitRarity){
        ch->original_rarity,
        CharacterPlayedRarity(ch),
        CharacterOriginalStars(ch),
    };
}

PortraitRarity PortraitRarityOfDefinition(const cJSON *def) {
    Rarity played = RarityFromString(JsonStr(def, "rarity"));
    const char *original = JsonStr(def, "original_rarity");
    Rarity painted = original[0] ? RarityFromString(original) : played;
    return (PortraitRarity){painted, played, OriginalStars(painted, JsonInt(def, "stars"))};
}

PortraitRarity PortraitRarityAsPainted(void) {
    return (PortraitRarity){0};
}

Rarity PortraitFrame(PortraitRarity rarity) {
    return RarityOnDisplay(rarity.played, rarity.painted);
}

bool PortraitShownAsPainted(PortraitRarity rarity) {
    return OriginalRarityShown() && PortraitFrame(rarity) == rarity.painted;
}

const char *PortraitOverlayRef(PortraitRarity rarity) {
    Rarity frame = PortraitFrame(rarity);
    if (frame < RARITY_COMMON || frame > RARITY_MYTHIC) return NULL;
    const char *name = PORTRAIT_OVERLAY_RARITY_NAMES[frame];
    return name ? TextFormat(PORTRAIT_OVERLAY_DIR "%s.png", name) : NULL;
}

static bool PortraitHasPaintedLayout(Image image) {
    return image.data && image.width == PORTRAIT_SIZE && image.height == PORTRAIT_SIZE &&
           image.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
}

static Color *PortraitPixel(Image image, int x, int y) {
    return &((Color *)image.data)[y * image.width + x];
}

static bool PortraitInsideArt(int x, int y) {
    return x >= PORTRAIT_ART_LEFT && x < PORTRAIT_ART_RIGHT && y >= PORTRAIT_ART_TOP && y < PORTRAIT_ART_BOTTOM;
}

static Rectangle PortraitArtRectAbove(int bottom) {
    int full_width = PORTRAIT_ART_RIGHT - PORTRAIT_ART_LEFT, full_height = PORTRAIT_ART_BOTTOM - PORTRAIT_ART_TOP;
    int height = bottom - PORTRAIT_ART_TOP;
    int width = (height * full_width + full_height / 2) / full_height;
    return (Rectangle){
        (float)(PORTRAIT_ART_LEFT + (full_width - width) / 2), PORTRAIT_ART_TOP, (float)width, (float)height
    };
}

Rectangle PortraitArtRect(Rarity painted) {
    return PortraitArtRectAbove(painted == RARITY_MYTHIC ? PORTRAIT_MYTHIC_STAR_TOP : PORTRAIT_ART_BOTTOM);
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

bool PortraitPaintedInFrameOf(Image portrait, Rarity rarity) {
    int green = 0;
    for (int y = PORTRAIT_ART_TOP; y < PORTRAIT_ART_BOTTOM; y++)
        green += PortraitIsLegendaryGreen(*PortraitPixel(portrait, PORTRAIT_FRAME_SAMPLE_X, y));
    bool legendary = green * 2 > PORTRAIT_ART_BOTTOM - PORTRAIT_ART_TOP;
    return legendary == (rarity == RARITY_LEGENDARY);
}

typedef struct {
    PortraitZone zone;
    bool covered[PORTRAIT_SIZE][PORTRAIT_SIZE];
    bool known[PORTRAIT_SIZE][PORTRAIT_SIZE];
    float color[PORTRAIT_SIZE][PORTRAIT_SIZE][3];
} PortraitStarFill;

static bool PortraitInsideZone(PortraitZone zone, int x, int y) {
    return x >= zone.left && x < zone.right && y >= zone.top && y < zone.bottom && PortraitInsideArt(x, y);
}

static void PortraitCoverStarPixel(PortraitStarFill *fill, int star_x, int star_y) {
    for (int y = star_y - PORTRAIT_STAR_HALO; y <= star_y + PORTRAIT_STAR_HALO; y++)
        for (int x = star_x - PORTRAIT_STAR_HALO; x <= star_x + PORTRAIT_STAR_HALO; x++)
            if (PortraitInsideZone(fill->zone, x, y)) fill->covered[y][x] = true;
}

static void PortraitFillPeelFromKnownArt(PortraitStarFill *fill) {
    static bool reached[PORTRAIT_SIZE][PORTRAIT_SIZE];
    bool progressed = true;
    while (progressed) {
        progressed = false;
        memset(reached, 0, sizeof(reached));
        for (int y = fill->zone.top; y < fill->zone.bottom; y++) {
            for (int x = fill->zone.left; x < fill->zone.right; x++) {
                if (!fill->covered[y][x] || fill->known[y][x]) continue;
                float sum[3] = {0}, weight = 0.0f;
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        int nx = x + dx, ny = y + dy;
                        if ((dx == 0 && dy == 0) || !PortraitInsideArt(nx, ny) || !fill->known[ny][nx]) continue;
                        float w = dx != 0 && dy != 0 ? PORTRAIT_FILL_DIAGONAL_WEIGHT : 1.0f;
                        for (int c = 0; c < 3; c++) sum[c] += fill->color[ny][nx][c] * w;
                        weight += w;
                    }
                }
                if (weight <= 0.0f) continue;
                for (int c = 0; c < 3; c++) fill->color[y][x][c] = sum[c] / weight;
                reached[y][x] = true;
            }
        }
        for (int y = fill->zone.top; y < fill->zone.bottom; y++) {
            for (int x = fill->zone.left; x < fill->zone.right; x++) {
                if (!reached[y][x]) continue;
                fill->known[y][x] = true;
                progressed = true;
            }
        }
    }
}

static void PortraitFillSmooth(PortraitStarFill *fill) {
    static const int STEPS[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for (int pass = 0; pass < PORTRAIT_FILL_SMOOTHING_PASSES; pass++) {
        for (int y = fill->zone.top; y < fill->zone.bottom; y++) {
            for (int x = fill->zone.left; x < fill->zone.right; x++) {
                if (!fill->covered[y][x]) continue;
                float sum[3] = {0};
                int count = 0;
                for (int i = 0; i < 4; i++) {
                    int nx = x + STEPS[i][0], ny = y + STEPS[i][1];
                    if (!PortraitInsideArt(nx, ny)) continue;
                    for (int c = 0; c < 3; c++) sum[c] += fill->color[ny][nx][c];
                    count++;
                }
                for (int c = 0; c < 3; c++) fill->color[y][x][c] = sum[c] / (float)count;
            }
        }
    }
}

void PortraitPaintOverPaintedStars(Image *portrait, int stars) {
    if (!PortraitHasPaintedLayout(*portrait) || stars < 1 || stars > PORTRAIT_PAINTED_MAX_STARS) return;
    static PortraitStarFill fill;
    memset(&fill, 0, sizeof(fill));
    fill.zone = PORTRAIT_PAINTED_STAR_ZONES[stars];
    for (int y = fill.zone.top; y < fill.zone.bottom; y++)
        for (int x = fill.zone.left; x < fill.zone.right; x++)
            if (PortraitIsLegendaryGreen(*PortraitPixel(*portrait, x, y))) PortraitCoverStarPixel(&fill, x, y);
    for (int y = PORTRAIT_ART_TOP; y < PORTRAIT_ART_BOTTOM; y++) {
        for (int x = PORTRAIT_ART_LEFT; x < PORTRAIT_ART_RIGHT; x++) {
            Color pixel = *PortraitPixel(*portrait, x, y);
            fill.color[y][x][0] = pixel.r;
            fill.color[y][x][1] = pixel.g;
            fill.color[y][x][2] = pixel.b;
            fill.known[y][x] = !fill.covered[y][x];
        }
    }
    PortraitFillPeelFromKnownArt(&fill);
    PortraitFillSmooth(&fill);
    for (int y = fill.zone.top; y < fill.zone.bottom; y++) {
        for (int x = fill.zone.left; x < fill.zone.right; x++) {
            if (!fill.covered[y][x] || !fill.known[y][x]) continue;
            Color *pixel = PortraitPixel(*portrait, x, y);
            pixel->r = (unsigned char)(fill.color[y][x][0] + 0.5f);
            pixel->g = (unsigned char)(fill.color[y][x][1] + 0.5f);
            pixel->b = (unsigned char)(fill.color[y][x][2] + 0.5f);
        }
    }
}

const char *PortraitStarFillRef(const char *icon) {
    return TextFormat(PORTRAIT_STAR_FILL_DIR "%s.png", icon);
}

bool PortraitPaintBakedStarFill(Image *portrait, Image fill) {
    if (!PortraitHasPaintedLayout(*portrait) || fill.width != PORTRAIT_SIZE || fill.height != PORTRAIT_SIZE)
        return false;
    Rectangle whole = {0, 0, PORTRAIT_SIZE, PORTRAIT_SIZE};
    ImageDraw(portrait, fill, whole, whole, WHITE);
    return true;
}

static void PortraitPaintOutLegendaryStars(Image *portrait, const char *icon, int stars) {
    const char *ref = PortraitStarFillRef(icon);
    if (ResourceExists(ref)) {
        Image fill = ResourceLoadImage(ref);
        ImageFormat(&fill, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        bool painted = PortraitPaintBakedStarFill(portrait, fill);
        UnloadImage(fill);
        if (painted) return;
    }
    PortraitPaintOverPaintedStars(portrait, stars);
}

Image PortraitCompose(Image portrait, Rectangle art, Image overlay, Rectangle window) {
    Image canvas = GenImageColor(overlay.width, overlay.height, BLANK);
    ImageDraw(&canvas, portrait, art, window, WHITE);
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
    PortraitOverlay *overlay = &portrait_overlays[PortraitFrame(rarity)];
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
        PortraitOverlay *overlay = &portrait_overlays[rarity];
        if (overlay->image.data) UnloadImage(overlay->image);
        *overlay = (PortraitOverlay){0};
    }
}

bool PortraitKeepsItsPaintedFrame(Image portrait, PortraitRarity rarity) {
    return PortraitShownAsPainted(rarity) && PortraitPaintedInFrameOf(portrait, rarity.painted);
}

static Texture2D
PortraitLoadFramed(const char *icon, const char *ref, PortraitRarity rarity, const PortraitOverlay *overlay) {
    Image image = ResourceLoadImage(ref);
    if (!image.data) return (Texture2D){0};
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    if (!PortraitHasPaintedLayout(image) || PortraitKeepsItsPaintedFrame(image, rarity)) {
        Texture2D painted = LoadTextureFromImage(image);
        UnloadImage(image);
        return painted;
    }
    if (rarity.painted == RARITY_LEGENDARY) PortraitPaintOutLegendaryStars(&image, icon, rarity.painted_stars);
    Image framed = PortraitCompose(image, PortraitArtRect(rarity.painted), overlay->image, overlay->window);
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
        case RARITY_MYTHIC:
            return GUI_GALLERY_SHADOW_MYTHIC;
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
    Texture2D t = overlay ? PortraitLoadFramed(icon, ref, rarity, overlay) : ResourceLoadTexture(ref);
    if (t.id == 0) TraceLog(LOG_FATAL, "Assets: failed to load portrait %s", ref);
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    return t;
}

FramedPortrait FramedPortraitLoad(const char *icon, PortraitRarity rarity) {
    return (FramedPortrait){GuiPortraitLoad(icon, rarity), PortraitFrame(rarity), PortraitShownAsPainted(rarity)};
}

void FramedPortraitUnload(FramedPortrait *held) {
    UnloadTexture(held->texture);
    *held = (FramedPortrait){0};
}

bool FramedPortraitFits(const FramedPortrait *held, PortraitRarity rarity) {
    return held->texture.id != 0 && held->frame == PortraitFrame(rarity) &&
           held->as_painted == PortraitShownAsPainted(rarity);
}

Texture2D FramedPortraitTexture(FramedPortrait *held, const char *icon, PortraitRarity rarity) {
    if (FramedPortraitFits(held, rarity)) return held->texture;
    FramedPortraitUnload(held);
    *held = FramedPortraitLoad(icon, rarity);
    return held->texture;
}
