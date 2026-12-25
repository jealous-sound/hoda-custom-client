#define HOME_PAD_SINK 0.054f
#define HOME_PAD_HALF_THICK 0.0739f
#define HOME_FAC_HEIGHT 0.115f
#define HOME_FAC_DIAMETER 0.85f

#define SQUAD_SHADOW_SX 1.8892f
#define SQUAD_SHADOW_SZ 1.8434f
#define SQUAD_SHADOW_OX 0.0147f
#define SQUAD_SHADOW_OZ 0.0048f
#define SQUAD_SHADOW_DROP 0.0684f
#define SQUAD_SHADOW_LIFT 0.006f

#define SQUAD_PAD_STAR_RATINGS 3
#define SQUAD_PAD_ART_DIR EXTRA_ASSET_DIR "bases/"
#define SQUAD_PAD_EPIC_GLOW_BRIGHTNESS 1.98f
#define SQUAD_PAD_DEEP_GLOW_BRIGHTNESS 2.0f
#define SQUAD_PAD_GOLD_GLOW {0.5411765f, 0.5215687f, 0.2705882f}
#define SQUAD_PAD_TEAL_GLOW {0.2705882f, 0.4851927f, 0.5411765f}

#define SQUAD_PAD_BEAM_PARTICLES 15
#define SQUAD_PAD_BEAM_LIFE_MIN 1.0f
#define SQUAD_PAD_BEAM_LIFE_MAX 2.0f
#define SQUAD_PAD_BEAM_SPEED_MIN 0.001f
#define SQUAD_PAD_BEAM_SPEED_MAX 0.08f
#define SQUAD_PAD_BEAM_SIZE_MIN 0.2f
#define SQUAD_PAD_BEAM_SIZE_MAX 0.3f
#define SQUAD_PAD_BEAM_LENGTH_SCALE 1.54f
#define SQUAD_PAD_BEAM_LOOP_SECONDS 2.0f
#define SQUAD_PAD_BEAM_COLOR_GAIN "2.0"
#define UNITY_GRADIENT_TIME_MAX 65535.0f
#define UNITY_GRADIENT_TIME(key) ((float)(key) / UNITY_GRADIENT_TIME_MAX)

#define SQUAD_PAD_HASH_MIX_A 0x7feb352dU
#define SQUAD_PAD_HASH_MIX_B 0x846ca68bU
#define SQUAD_PAD_HASH_GOLDEN 0x9e3779b9U
#define SQUAD_PAD_HASH_UNIT_BITS 24
#define SQUAD_PAD_SEED_GRID 1000.0f

typedef enum {
    SQUAD_PAD_MESH_PLAIN,
    SQUAD_PAD_MESH_CRACKED,
    SQUAD_PAD_MESH_CRACKED_DEEP,
    SQUAD_PAD_MESH_COUNT
} SquadPadMesh;

typedef struct {
    SquadPadMesh mesh;
    const char *texture;
    Vector3 glow;
    float glow_brightness;
    bool beams;
} SquadPadStyle;

static const SquadPadStyle SQUAD_PAD_PLAIN_STYLES[RARITY_MYTHIC + 1] = {
    [RARITY_COMMON] = {.texture = CACHE_BUNDLE_RESOURCE("shared_resourcecontainer", "base_T1")},
    [RARITY_UNCOMMON] = {.texture = CACHE_RESOURCE("base_T2")},
    [RARITY_RARE] = {.texture = CACHE_RESOURCE("base_T3")},
    [RARITY_EPIC] = {.texture = CACHE_RESOURCE("base_T4")},
    [RARITY_LEGENDARY] = {.texture = CACHE_RESOURCE("base_T5")},
    [RARITY_MYTHIC] = {.texture = CACHE_RESOURCE("base_T6"), .beams = true},
};
static const SquadPadStyle SQUAD_PAD_RARE_STYLE = {
    .mesh = SQUAD_PAD_MESH_CRACKED,
    .texture = SQUAD_PAD_ART_DIR "Charbase_T3_Cracked.png",
};
static const SquadPadStyle SQUAD_PAD_EPIC_STYLE = {
    .mesh = SQUAD_PAD_MESH_CRACKED,
    .texture = SQUAD_PAD_ART_DIR "Charbase_T4_Cracked.png",
    .glow = SQUAD_PAD_GOLD_GLOW,
    .glow_brightness = SQUAD_PAD_EPIC_GLOW_BRIGHTNESS,
};
static const SquadPadStyle SQUAD_PAD_LEGENDARY_STYLE = {
    .mesh = SQUAD_PAD_MESH_CRACKED_DEEP,
    .texture = SQUAD_PAD_ART_DIR "Charbase_T5_Cracked.png",
    .glow = SQUAD_PAD_GOLD_GLOW,
    .glow_brightness = SQUAD_PAD_DEEP_GLOW_BRIGHTNESS,
};
static const SquadPadStyle SQUAD_PAD_MYTHIC_STYLE = {
    .mesh = SQUAD_PAD_MESH_CRACKED_DEEP,
    .texture = SQUAD_PAD_ART_DIR "Charbase_T6_Cracked.png",
    .glow = SQUAD_PAD_TEAL_GLOW,
    .glow_brightness = SQUAD_PAD_DEEP_GLOW_BRIGHTNESS,
    .beams = true,
};

static const char *const SQUAD_PAD_MESH_ART[SQUAD_PAD_MESH_COUNT] = {
    [SQUAD_PAD_MESH_CRACKED] = SQUAD_PAD_ART_DIR "charbase_cracked.obj",
    [SQUAD_PAD_MESH_CRACKED_DEEP] = SQUAD_PAD_ART_DIR "charbase_cracked_deep.obj",
};
static const char *const SQUAD_PAD_STAR_ART[SQUAD_PAD_STAR_RATINGS] = {
    SQUAD_PAD_ART_DIR "charbase_stars_1.obj",
    SQUAD_PAD_ART_DIR "charbase_stars_2.obj",
    SQUAD_PAD_ART_DIR "charbase_stars_3.obj",
};
static const char *const SQUAD_PAD_GLOW_ART = SQUAD_PAD_ART_DIR "Charbase_Cracked_GlowParticle.png";
static const char *const SQUAD_PAD_CRACKED_ART[] = {
    SQUAD_PAD_ART_DIR "charbase_cracked.obj",
    SQUAD_PAD_ART_DIR "charbase_cracked_deep.obj",
    SQUAD_PAD_ART_DIR "Charbase_T3_Cracked.png",
    SQUAD_PAD_ART_DIR "Charbase_T4_Cracked.png",
    SQUAD_PAD_ART_DIR "Charbase_T5_Cracked.png",
    SQUAD_PAD_ART_DIR "Charbase_T6_Cracked.png",
    SQUAD_PAD_ART_DIR "Charbase_Cracked_GlowParticle.png",
};

typedef struct {
    Vector3 center, size;
} SquadPadBeamBox;
static const SquadPadBeamBox SQUAD_PAD_BEAM_BOXES[] = {
    {{-0.71f, 0.024f, -0.024f}, {0.2493f, 1.0821f, 0.2721f}},
    {{0.654f, 0.024f, -0.024f}, {0.2493f, 0.9507f, 0.2721f}},
};
static const Vector3 SQUAD_PAD_BEAM_DRIFT = {0.0f, 0.0f, -1.0f};

typedef struct {
    float time;
    Vector3 rgb;
} SquadPadColorKey;
typedef struct {
    float time;
    float alpha;
} SquadPadAlphaKey;
static const SquadPadColorKey SQUAD_PAD_BEAM_BIRTH_COLORS[] = {
    {UNITY_GRADIENT_TIME(0), {0.3137255f, 0.1960784f, 0.9490196f}},
    {UNITY_GRADIENT_TIME(10110), {0.4823529f, 0.01568628f, 0.7294118f}},
    {UNITY_GRADIENT_TIME(65535), {0.3176471f, 0.2941177f, 0.9490196f}},
};
static const SquadPadColorKey SQUAD_PAD_BEAM_LIFE_COLORS[] = {
    {UNITY_GRADIENT_TIME(0), {1.0f, 1.0f, 1.0f}},
    {UNITY_GRADIENT_TIME(32189), {0.282353f, 0.254902f, 0.5058824f}},
    {UNITY_GRADIENT_TIME(65269), {0.0f, 0.0f, 0.0f}},
};
static const SquadPadAlphaKey SQUAD_PAD_BEAM_LIFE_ALPHAS[] = {
    {UNITY_GRADIENT_TIME(0), 0.0f},
    {UNITY_GRADIENT_TIME(21395), 0.3058824f},
    {UNITY_GRADIENT_TIME(42598), 0.4666667f},
    {UNITY_GRADIENT_TIME(65535), 0.0f},
};

typedef enum {
    SQUAD_PAD_ROLL_LIFE,
    SQUAD_PAD_ROLL_PHASE,
    SQUAD_PAD_ROLL_SPEED,
    SQUAD_PAD_ROLL_SIZE,
    SQUAD_PAD_ROLL_X,
    SQUAD_PAD_ROLL_Y,
    SQUAD_PAD_ROLL_Z,
} SquadPadRoll;

static const char *const SQUAD_PAD_VS =
    SHADER_GLSL_HEADER "in vec3 vertexPosition; in vec2 vertexTexCoord; in vec4 vertexColor;\n"
                       "uniform mat4 mvp;\n"
                       "out vec2 fragTexCoord; out vec4 fragColor;\n"
                       "void main(){ fragTexCoord=vertexTexCoord; fragColor=vertexColor;\n"
                       "  gl_Position = mvp*vec4(vertexPosition,1.0);}\n";
static const char *const SQUAD_PAD_GLOW_FS =
    SHADER_GLSL_HEADER "in vec2 fragTexCoord;\n"
                       "uniform sampler2D texture0; uniform vec3 glow;\n"
                       "out vec4 finalColor;\n"
                       "void main(){ finalColor = vec4(texture(texture0, fragTexCoord).rgb * glow, 0.0); }\n";
static const char *const SQUAD_PAD_BEAM_FS =
    SHADER_GLSL_HEADER "in vec2 fragTexCoord; in vec4 fragColor;\n"
                       "uniform sampler2D texture0;\n"
                       "out vec4 finalColor;\n"
                       "void main(){ finalColor = clamp(" SQUAD_PAD_BEAM_COLOR_GAIN
                       " * fragColor * texture(texture0, fragTexCoord), 0.0, 1.0); }\n";

typedef struct {
    Model meshes[SQUAD_PAD_MESH_COUNT];
    Texture2D plain_tex;
    Material pad_mat;
    Shader glow_sh;
    int glow_loc;
    Texture2D glow_tex;
    Material glow_mat;
    Model stars[SQUAD_PAD_STAR_RATINGS];
    Texture2D star_tex;
    Material star_mat;
    Texture2D beam_tex;
    Shader beam_sh;
    Model fac_model;
    Material fac_mat;
} SquadPadAssets;

typedef struct {
    Texture2D tex;
    const SquadPadStyle *style;
    Rarity played, original, shown;
    int original_stars;
} SquadPad;

static bool SquadPadCrackedArtPresent(void) {
    static int present = -1;
    if (present < 0) {
        present = 1;
        for (size_t i = 0; i < sizeof(SQUAD_PAD_CRACKED_ART) / sizeof(SQUAD_PAD_CRACKED_ART[0]); i++)
            if (!ResourceExists(SQUAD_PAD_CRACKED_ART[i])) present = 0;
        if (!present)
            TraceLog(LOG_WARNING, "SquadPad: %s is incomplete; every hero stands on a 4.4.0 base", SQUAD_PAD_ART_DIR);
    }
    return present == 1;
}

static int RarityBaseTier(Rarity r) {
    return (r >= RARITY_COMMON && r <= RARITY_MYTHIC) ? (int)r : RARITY_COMMON;
}

static const SquadPadStyle *SquadPadStyleFor(Rarity rarity, bool cracked_art) {
    int tier = RarityBaseTier(rarity);
    if (!cracked_art) return &SQUAD_PAD_PLAIN_STYLES[tier];
    switch (tier) {
        case RARITY_RARE:
            return &SQUAD_PAD_RARE_STYLE;
        case RARITY_EPIC:
            return &SQUAD_PAD_EPIC_STYLE;
        case RARITY_LEGENDARY:
            return &SQUAD_PAD_LEGENDARY_STYLE;
        case RARITY_MYTHIC:
            return &SQUAD_PAD_MYTHIC_STYLE;
        default:
            return &SQUAD_PAD_PLAIN_STYLES[tier];
    }
}

static SquadPad SquadPadLoad(Rarity rarity) {
    const SquadPadStyle *style = SquadPadStyleFor(rarity, SquadPadCrackedArtPresent());
    return (SquadPad){.tex = LoadSprite(style->texture), .style = style};
}

static SquadPad SquadPadPlain(Texture2D tex) {
    return (SquadPad){.tex = tex, .style = &SQUAD_PAD_PLAIN_STYLES[RARITY_COMMON]};
}

static SquadPad SquadPadForHero(Rarity played, Rarity original, int original_stars) {
    Rarity shown = RarityOnDisplay(played, original);
    SquadPad pad = SquadPadLoad(shown);
    pad.played = played;
    pad.original = original;
    pad.shown = shown;
    pad.original_stars = original_stars;
    return pad;
}

static void SquadPadRarityLoad(const Character *ch, SquadPad *pad) {
    *pad = SquadPadForHero(CharacterPlayedRarity(ch), ch->original_rarity, CharacterOriginalStars(ch));
}

static void SquadPadUnload(SquadPad *pad) {
    SceneTexUnload(pad->tex);
    *pad = (SquadPad){0};
}

static bool SquadPadShowsItsRarity(const SquadPad *pad) {
    return pad->shown == RarityOnDisplay(pad->played, pad->original);
}

static void SquadPadFollowShownRarity(SquadPad *pad) {
    if (SquadPadShowsItsRarity(pad)) return;
    SquadPad followed = SquadPadForHero(pad->played, pad->original, pad->original_stars);
    SquadPadUnload(pad);
    *pad = followed;
}

static int SquadPadStarsShown(const SquadPad *pad) {
    bool starred_mesh = pad->style && pad->style->mesh == SQUAD_PAD_MESH_CRACKED_DEEP;
    return starred_mesh && OriginalRarityShown() ? pad->original_stars : 0;
}

static Model SquadPadArtModel(const char *path) {
    return ResourceExists(path) ? LoadModel(path) : (Model){0};
}

static Material SquadPadMaterialWith(Shader shader, Texture2D tex) {
    Material mat = LoadMaterialDefault();
    mat.shader = shader;
    mat.maps[MATERIAL_MAP_DIFFUSE].texture = tex;
    return mat;
}

static SquadPadAssets SquadPadAssetsLoad(const char *mesh_dir, Shader pad_shader) {
    SquadPadAssets a = {0};
    if (!IsShaderValid(pad_shader)) pad_shader = (Shader){rlGetShaderIdDefault(), rlGetShaderLocsDefault()};

    a.meshes[SQUAD_PAD_MESH_PLAIN] = LoadModel(TextFormat("%s/charbase_t1_pre/char_base.obj", mesh_dir));
    a.plain_tex = LoadSprite(SQUAD_PAD_PLAIN_STYLES[RARITY_COMMON].texture);
    a.pad_mat = SquadPadMaterialWith(pad_shader, a.plain_tex);
    a.beam_tex = LoadSprite(CACHE_RESOURCE("Beam_004"));
    a.beam_sh = LoadShaderFromMemory(SQUAD_PAD_VS, SQUAD_PAD_BEAM_FS);
    a.fac_model = LoadModel(TextFormat("%s/charbase_t1_pre/plane_primitive.obj", mesh_dir));
    a.fac_mat = SquadPadMaterialWith(pad_shader, (Texture2D){0});
    if (!SquadPadCrackedArtPresent()) return a;

    for (int m = SQUAD_PAD_MESH_CRACKED; m < SQUAD_PAD_MESH_COUNT; m++)
        a.meshes[m] = SquadPadArtModel(SQUAD_PAD_MESH_ART[m]);
    for (int i = 0; i < SQUAD_PAD_STAR_RATINGS; i++) a.stars[i] = SquadPadArtModel(SQUAD_PAD_STAR_ART[i]);
    a.star_tex = LoadSprite(CACHE_RESOURCE("base_gold_star"));
    a.star_mat = SquadPadMaterialWith(pad_shader, a.star_tex);
    a.glow_tex = LoadSprite(SQUAD_PAD_GLOW_ART);
    a.glow_sh = LoadShaderFromMemory(SQUAD_PAD_VS, SQUAD_PAD_GLOW_FS);
    a.glow_loc = GetShaderLocation(a.glow_sh, "glow");
    a.glow_mat = SquadPadMaterialWith(a.glow_sh, a.glow_tex);
    return a;
}

static bool SquadPadReady(const SquadPadAssets *a) {
    return a->meshes[SQUAD_PAD_MESH_PLAIN].meshCount > 0;
}

static Matrix SquadPadShadowXform(Vector3 pad_origin, float k) {
    return MatrixMultiply(
        MatrixScale(SQUAD_SHADOW_SX * k, 1.0f, SQUAD_SHADOW_SZ * k),
        MatrixTranslate(
            pad_origin.x + SQUAD_SHADOW_OX * k,
            pad_origin.y - SQUAD_SHADOW_DROP * k + SQUAD_SHADOW_LIFT,
            pad_origin.z + SQUAD_SHADOW_OZ * k
        )
    );
}

static void SquadPadPlaceAtFeet(Vector3 feet, float k, Matrix *pad, Matrix *fac, Matrix *shadow) {
    float pad_y = feet.y - HOME_PAD_HALF_THICK * k;
    if (pad)
        *pad = MatrixMultiply(
            MatrixMultiply(MatrixScale(k, k, k), MatrixRotateX(-PI / 2.0f)), MatrixTranslate(feet.x, pad_y, feet.z)
        );
    if (fac) {
        float d = HOME_FAC_DIAMETER * k;
        float fac_y = feet.y + (HOME_FAC_HEIGHT - HOME_PAD_SINK - HOME_PAD_HALF_THICK) * k;
        *fac = MatrixMultiply(MatrixScale(d, 1.0f, d), MatrixTranslate(feet.x, fac_y, feet.z));
    }
    if (shadow) *shadow = SquadPadShadowXform((Vector3){feet.x, pad_y, feet.z}, k);
}

static void
SquadPadPlaceOnGround(Vector3 ground, float k, float yaw, float unit_scale, Matrix *pad, Matrix *fac, Matrix *unit) {
    if (pad)
        *pad = MatrixMultiply(
            MatrixMultiply(MatrixScale(k, k, k), MatrixRotateX(-PI / 2.0f)),
            MatrixTranslate(ground.x, ground.y + HOME_PAD_SINK * k, ground.z)
        );
    if (fac) {
        float d = HOME_FAC_DIAMETER * k;
        *fac = MatrixMultiply(
            MatrixScale(d, 1.0f, d), MatrixTranslate(ground.x, ground.y + HOME_FAC_HEIGHT * k, ground.z)
        );
    }
    if (unit) {
        float top_y = ground.y + (HOME_PAD_SINK + HOME_PAD_HALF_THICK) * k;
        *unit = MatrixMultiply(
            MatrixMultiply(MatrixScale(unit_scale, unit_scale, unit_scale), MatrixRotateY(yaw)),
            MatrixTranslate(ground.x, top_y, ground.z)
        );
    }
}

static void SquadPadGlowDraw(SquadPadAssets *a, const SquadPadStyle *style, Mesh mesh, Matrix xform) {
    if (style->glow_brightness <= 0.0f || !IsShaderValid(a->glow_sh) || a->glow_tex.id == 0) return;
    Vector3 glow = Vector3Scale(style->glow, style->glow_brightness);
    SetShaderValue(a->glow_sh, a->glow_loc, &glow, SHADER_UNIFORM_VEC3);
    rlDrawRenderBatchActive();
    BeginBlendMode(BLEND_ADD_COLORS);
    rlDisableDepthMask();
    DrawMesh(mesh, a->glow_mat, xform);
    EndBlendMode();
    rlEnableDepthMask();
}

static bool SquadPadDrawBase(SquadPadAssets *a, SquadPad pad, Matrix xform) {
    const SquadPadStyle *style = pad.style ? pad.style : &SQUAD_PAD_PLAIN_STYLES[RARITY_COMMON];
    Model *model = &a->meshes[style->mesh];
    if (model->meshCount <= 0) return false;
    a->pad_mat.maps[MATERIAL_MAP_DIFFUSE].texture = pad.tex.id ? pad.tex : a->plain_tex;
    DrawMesh(model->meshes[0], a->pad_mat, xform);
    SquadPadGlowDraw(a, style, model->meshes[0], xform);
    return true;
}

static void SquadPadStarsDraw(SquadPadAssets *a, const SquadPad *pad, Matrix xform) {
    int stars = SquadPadStarsShown(pad);
    if (stars < 1 || stars > SQUAD_PAD_STAR_RATINGS) return;
    const Model *row = &a->stars[stars - 1];
    if (row->meshCount > 0) DrawMesh(row->meshes[0], a->star_mat, xform);
}

static unsigned int SquadPadHash(unsigned int x) {
    x ^= x >> 16;
    x *= SQUAD_PAD_HASH_MIX_A;
    x ^= x >> 15;
    x *= SQUAD_PAD_HASH_MIX_B;
    x ^= x >> 16;
    return x;
}

static float SquadPadRandom(unsigned int seed, unsigned int particle, unsigned int cycle, SquadPadRoll roll) {
    unsigned int h = SquadPadHash(cycle * SQUAD_PAD_HASH_GOLDEN + (unsigned int)roll);
    h = SquadPadHash(seed ^ SquadPadHash(particle * SQUAD_PAD_HASH_GOLDEN ^ h));
    return (float)(h >> (32 - SQUAD_PAD_HASH_UNIT_BITS)) / (float)(1u << SQUAD_PAD_HASH_UNIT_BITS);
}

static unsigned int SquadPadSeed(Matrix xform) {
    unsigned int x = (unsigned int)(int)roundf(xform.m12 * SQUAD_PAD_SEED_GRID);
    unsigned int z = (unsigned int)(int)roundf(xform.m14 * SQUAD_PAD_SEED_GRID);
    return SquadPadHash(x ^ SquadPadHash(z));
}

static Vector3 SquadPadGradientColor(const SquadPadColorKey *keys, int count, float t) {
    if (t <= keys[0].time) return keys[0].rgb;
    for (int i = 1; i < count; i++)
        if (t <= keys[i].time) {
            float f = (t - keys[i - 1].time) / (keys[i].time - keys[i - 1].time);
            return Vector3Lerp(keys[i - 1].rgb, keys[i].rgb, f);
        }
    return keys[count - 1].rgb;
}

static float SquadPadGradientAlpha(const SquadPadAlphaKey *keys, int count, float t) {
    if (t <= keys[0].time) return keys[0].alpha;
    for (int i = 1; i < count; i++)
        if (t <= keys[i].time) {
            float f = (t - keys[i - 1].time) / (keys[i].time - keys[i - 1].time);
            return Lerp(keys[i - 1].alpha, keys[i].alpha, f);
        }
    return keys[count - 1].alpha;
}

static Vector3 SquadPadBeamSpawn(int system, unsigned int seed, unsigned int particle, unsigned int cycle) {
    const SquadPadBeamBox *box = &SQUAD_PAD_BEAM_BOXES[system];
    return (Vector3){
        box->center.x + (SquadPadRandom(seed, particle, cycle, SQUAD_PAD_ROLL_X) - 0.5f) * box->size.x,
        box->center.y + (SquadPadRandom(seed, particle, cycle, SQUAD_PAD_ROLL_Y) - 0.5f) * box->size.y,
        box->center.z + (SquadPadRandom(seed, particle, cycle, SQUAD_PAD_ROLL_Z) - 0.5f) * box->size.z,
    };
}

static void SquadPadBeamQuad(Vector3 head, Vector3 tail, Vector3 eye, float width, Vector3 rgb, float alpha) {
    Vector3 across = Vector3CrossProduct(Vector3Subtract(tail, head), Vector3Subtract(eye, head));
    across = Vector3Scale(Vector3Normalize(across), width * 0.5f);
    rlColor4ub(
        (unsigned char)(Clamp(rgb.x, 0.0f, 1.0f) * 255.0f),
        (unsigned char)(Clamp(rgb.y, 0.0f, 1.0f) * 255.0f),
        (unsigned char)(Clamp(rgb.z, 0.0f, 1.0f) * 255.0f),
        (unsigned char)(Clamp(alpha, 0.0f, 1.0f) * 255.0f)
    );
    Vector3 corners[4] = {
        Vector3Subtract(head, across), Vector3Add(head, across), Vector3Add(tail, across), Vector3Subtract(tail, across)
    };
    const Vector2 uvs[4] = {{0.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}};
    for (int i = 0; i < 4; i++) {
        rlTexCoord2f(uvs[i].x, uvs[i].y);
        rlVertex3f(corners[i].x, corners[i].y, corners[i].z);
    }
}

static void SquadPadBeamsDraw(SquadPadAssets *a, const SquadPadStyle *style, Matrix xform) {
    if (!style || !style->beams || a->beam_tex.id == 0 || !IsShaderValid(a->beam_sh)) return;
    int systems = (int)(sizeof(SQUAD_PAD_BEAM_BOXES) / sizeof(SQUAD_PAD_BEAM_BOXES[0]));
    Matrix camera = MatrixInvert(rlGetMatrixModelview());
    Vector3 eye = {camera.m12, camera.m13, camera.m14};
    unsigned int seed = SquadPadSeed(xform);
    double now = GetTime();
    int birth_keys = (int)(sizeof(SQUAD_PAD_BEAM_BIRTH_COLORS) / sizeof(SQUAD_PAD_BEAM_BIRTH_COLORS[0]));
    int life_keys = (int)(sizeof(SQUAD_PAD_BEAM_LIFE_COLORS) / sizeof(SQUAD_PAD_BEAM_LIFE_COLORS[0]));
    int alpha_keys = (int)(sizeof(SQUAD_PAD_BEAM_LIFE_ALPHAS) / sizeof(SQUAD_PAD_BEAM_LIFE_ALPHAS[0]));

    rlDrawRenderBatchActive();
    BeginShaderMode(a->beam_sh);
    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    rlSetTexture(a->beam_tex.id);
    rlBegin(RL_QUADS);
    for (int system = 0; system < systems; system++) {
        for (int p = 0; p < SQUAD_PAD_BEAM_PARTICLES; p++) {
            unsigned int particle = (unsigned int)(system * SQUAD_PAD_BEAM_PARTICLES + p);
            float life = Lerp(
                SQUAD_PAD_BEAM_LIFE_MIN, SQUAD_PAD_BEAM_LIFE_MAX, SquadPadRandom(seed, particle, 0, SQUAD_PAD_ROLL_LIFE)
            );
            double local = now + SquadPadRandom(seed, particle, 0, SQUAD_PAD_ROLL_PHASE) * life;
            unsigned int cycle = (unsigned int)(local / life);
            float age = (float)(local - (double)cycle * life);
            float speed = Lerp(
                SQUAD_PAD_BEAM_SPEED_MIN,
                SQUAD_PAD_BEAM_SPEED_MAX,
                SquadPadRandom(seed, particle, cycle, SQUAD_PAD_ROLL_SPEED)
            );
            float size = Lerp(
                SQUAD_PAD_BEAM_SIZE_MIN,
                SQUAD_PAD_BEAM_SIZE_MAX,
                SquadPadRandom(seed, particle, cycle, SQUAD_PAD_ROLL_SIZE)
            );
            Vector3 spawn = SquadPadBeamSpawn(system, seed, particle, cycle);
            Vector3 local_head = Vector3Add(spawn, Vector3Scale(SQUAD_PAD_BEAM_DRIFT, speed * age));
            Vector3 head = Vector3Transform(local_head, xform);
            Vector3 rise =
                Vector3Subtract(Vector3Transform(Vector3Subtract(local_head, SQUAD_PAD_BEAM_DRIFT), xform), head);
            Vector3 tail = Vector3Add(head, Vector3Scale(Vector3Normalize(rise), size * SQUAD_PAD_BEAM_LENGTH_SCALE));
            float born = fmodf((float)(now - age), SQUAD_PAD_BEAM_LOOP_SECONDS) / SQUAD_PAD_BEAM_LOOP_SECONDS;
            float t = age / life;
            Vector3 rgb = Vector3Multiply(
                SquadPadGradientColor(SQUAD_PAD_BEAM_BIRTH_COLORS, birth_keys, born),
                SquadPadGradientColor(SQUAD_PAD_BEAM_LIFE_COLORS, life_keys, t)
            );
            SquadPadBeamQuad(
                head, tail, eye, size, rgb, SquadPadGradientAlpha(SQUAD_PAD_BEAM_LIFE_ALPHAS, alpha_keys, t)
            );
        }
    }
    rlEnd();
    rlSetTexture(0);
    rlDrawRenderBatchActive();
    EndBlendMode();
    EndShaderMode();
    rlEnableDepthMask();
}

static void SquadPadDraw(SquadPadAssets *a, SquadPad pad, Matrix pad_xform, Texture2D fac_tex, Matrix fac_xform) {
    if (!SquadPadDrawBase(a, pad, pad_xform)) return;
    SquadPadStarsDraw(a, &pad, pad_xform);
    if (fac_tex.id > 0 && a->fac_model.meshCount > 0) {
        a->fac_mat.maps[MATERIAL_MAP_DIFFUSE].texture = fac_tex;
        DrawMesh(a->fac_model.meshes[0], a->fac_mat, fac_xform);
    }
    SquadPadBeamsDraw(a, pad.style, pad_xform);
}

static void SquadPadAssetsDestroy(SquadPadAssets *a) {
    SceneMaterialUnload(a->fac_mat);
    UnloadModel(a->fac_model);
    if (IsShaderValid(a->beam_sh)) UnloadShader(a->beam_sh);
    SceneTexUnload(a->beam_tex);
    if (a->star_mat.maps) SceneMaterialUnload(a->star_mat);
    SceneTexUnload(a->star_tex);
    for (int i = 0; i < SQUAD_PAD_STAR_RATINGS; i++) UnloadModel(a->stars[i]);
    if (a->glow_mat.maps) SceneMaterialUnload(a->glow_mat);
    SceneTexUnload(a->glow_tex);
    if (IsShaderValid(a->glow_sh)) UnloadShader(a->glow_sh);
    SceneMaterialUnload(a->pad_mat);
    SceneTexUnload(a->plain_tex);
    for (int m = 0; m < SQUAD_PAD_MESH_COUNT; m++) UnloadModel(a->meshes[m]);
    *a = (SquadPadAssets){0};
}
