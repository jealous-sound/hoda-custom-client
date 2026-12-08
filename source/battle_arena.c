#define BATTLE_ARENA_POOL_PATH "data/battle_arenas.json"
#define BATTLE_ARENA_SCENE_PATH "data/battle_scenes/%s.json"
#define BATTLE_ARENA_SCENE_VERSION 1
#define BATTLE_ARENA_ENVIRONMENT_PREFIX "env."
#define BATTLE_ARENA_DEFAULT_TEXTURE_PREFIX "default:"
#define BATTLE_ARENA_NAME_MAX 64
#define BATTLE_ARENA_POOL_MAX 64
#define BATTLE_ARENA_REF_MAX 128
#define BATTLE_ARENA_SLOTS 5
#define BATTLE_ARENA_LIGHTMAP_SLOT BATTLE_ARENA_SLOTS
#define BATTLE_ARENA_PARAMS 4
#define BATTLE_ARENA_WIND_PARAMS 9
#define BATTLE_ARENA_LAST_OPAQUE_QUEUE 2500
#define BATTLE_ARENA_EMITTER_QUEUE 3000
#define BATTLE_ARENA_NO_CUTOFF (-1.0f)
#define BATTLE_ARENA_AMBIENCE_VOLUME 0.5f
#define BATTLE_ARENA_ANISOTROPY TEXTURE_FILTER_ANISOTROPIC_8X
#define BATTLE_ARENA_UNITY_BACK_FACE RL_CULL_FACE_FRONT
#define BATTLE_ARENA_MIRRORED_UNITY_BACK_FACE RL_CULL_FACE_BACK
#define BATTLE_ARENA_FIRST_UV_CHANNEL 0

static const char *const BATTLE_ARENA_VS = SHADER_GLSL_HEADER
    "in vec3 vertexPosition; in vec2 vertexTexCoord; in vec2 vertexTexCoord2; in vec3 vertexNormal; in vec4 "
    "vertexColor;\n"
    "uniform mat4 mvp; uniform mat4 matModel;\n"
    "out vec2 uv; out vec2 lightmapUv; out vec4 vertColor; out vec3 worldNormal;\n"
    "void main(){\n"
    "  uv = vertexTexCoord; lightmapUv = vertexTexCoord2; vertColor = vertexColor;\n"
    "  worldNormal = mat3(matModel)*vertexNormal;\n"
    "  gl_Position = mvp*vec4(vertexPosition, 1.0);\n"
    "}\n";

#define BATTLE_ARENA_FS_HEADER                                                                                         \
    SHADER_GLSL_HEADER                                                                                                 \
    "in vec2 uv; in vec2 lightmapUv; in vec4 vertColor; in vec3 worldNormal;\n"                                        \
    "uniform sampler2D texture0; uniform sampler2D texture1; uniform sampler2D texture2;\n"                            \
    "uniform sampler2D texture3; uniform sampler2D texture4; uniform sampler2D texture5;\n"                            \
    "uniform vec4 st0; uniform vec4 st1; uniform vec4 st2; uniform vec4 st3; uniform vec4 st4;\n"                      \
    "uniform vec4 lightmapSt; uniform vec4 tint; uniform vec3 light; uniform float lightmapped;\n"                     \
    "uniform float cutoff; uniform float vertexTinted; uniform vec4 params; uniform float lightmapFirstUv;\n"          \
    "out vec4 finalColor;\n"                                                                                           \
    "vec2 Placed(vec4 s, vec2 at){ vec2 t = at*s.xy + s.zw; return vec2(t.x, 1.0 - t.y); }\n"                          \
    "vec3 Lighting(){\n"                                                                                               \
    "  if (lightmapped < 0.5) return light;\n"                                                                         \
    "  return 2.0*texture(texture5, Placed(lightmapSt, mix(lightmapUv, uv, lightmapFirstUv))).rgb*light;\n"            \
    "}\n"

static const char *const BATTLE_ARENA_FS_LIT = BATTLE_ARENA_FS_HEADER
    "void main(){\n"
    "  vec4 c = texture(texture0, Placed(st0, uv))*tint*mix(vec4(1.0), vertColor, vertexTinted);\n"
    "  if (c.a < cutoff) discard;\n"
    "  finalColor = vec4(c.rgb*Lighting(), c.a);\n"
    "}\n";

static const char *const BATTLE_ARENA_FS_SELF_ILLUMINATED =
    BATTLE_ARENA_FS_HEADER "void main(){\n"
                           "  vec4 c = texture(texture0, Placed(st0, uv))*tint;\n"
                           "  float glow = texture(texture1, Placed(st1, uv)).a;\n"
                           "  finalColor = vec4(c.rgb*Lighting() + c.rgb*glow, c.a);\n"
                           "}\n";

static const char *const BATTLE_ARENA_FS_SPLAT_RGB =
    BATTLE_ARENA_FS_HEADER "void main(){\n"
                           "  vec3 m = texture(texture2, Placed(st2, uv)).rgb;\n"
                           "  vec3 c = texture(texture0, Placed(st0, uv)).rgb;\n"
                           "  c = mix(c, texture(texture1, Placed(st1, uv)).rgb, m.r);\n"
                           "  c = mix(c, texture(texture3, Placed(st3, uv)).rgb, m.g);\n"
                           "  c = mix(c, texture(texture4, Placed(st4, uv)).rgb, m.b);\n"
                           "  finalColor = vec4(c*params.x*tint.rgb*Lighting(), 1.0);\n"
                           "}\n";

static const char *const BATTLE_ARENA_FS_SPLAT_MASK =
    BATTLE_ARENA_FS_HEADER "void main(){\n"
                           "  vec4 first = texture(texture0, Placed(st0, uv));\n"
                           "  vec4 second = texture(texture1, Placed(st1, uv));\n"
                           "  vec4 mask = texture(texture2, Placed(st2, uv));\n"
                           "  vec4 c = params.x*mix(first, second, clamp(mask*params.z + params.y, 0.0, 1.0))*tint;\n"
                           "  finalColor = vec4(c.rgb*Lighting(), 1.0);\n"
                           "}\n";

static const char *const BATTLE_ARENA_FS_NORMAL_BLEND =
    BATTLE_ARENA_FS_HEADER "void main(){\n"
                           "  vec4 base = texture(texture0, Placed(st0, uv));\n"
                           "  vec4 detail = texture(texture1, Placed(st1, uv));\n"
                           "  vec4 bumped = vec4(texture(texture2, Placed(st2, uv)).xyz*2.0 - 1.0, 1.0);\n"
                           "  vec4 facing = vec4(normalize(worldNormal), 1.0);\n"
                           "  float hardness = params.y;\n"
                           "  vec3 blended = mix(bumped, vec4(params.x) + (vec4(1.0) - facing), vec4(hardness)).xyz;\n"
                           "  float weight = clamp(dot(vec3(0.0, hardness, 0.0), blended), 0.0, 1.0);\n"
                           "  vec4 c = clamp(params.z*base, 0.0, 1.0)*mix(detail, base, weight);\n"
                           "  finalColor = vec4(c.rgb*Lighting(), 1.0);\n"
                           "}\n";

static const char *const BATTLE_ARENA_FS_VERTEX_COLOR =
    BATTLE_ARENA_FS_HEADER "void main(){\n"
                           "  finalColor = vertColor*tint*texture(texture0, Placed(st0, uv));\n"
                           "}\n";

static const char *const BATTLE_ARENA_FS_SCROLL_ALPHA =
    BATTLE_ARENA_FS_HEADER "void main(){\n"
                           "  vec4 c = clamp(texture(texture0, Placed(st0, uv))*tint*params.x, 0.0, 1.0);\n"
                           "  finalColor = vec4(c.rgb*Lighting(), vertColor.a);\n"
                           "}\n";

static const char *const BATTLE_ARENA_FS_SCROLL_MASK =
    BATTLE_ARENA_FS_HEADER "void main(){\n"
                           "  vec3 surface = texture(texture0, Placed(st0, uv)).rgb;\n"
                           "  vec3 mask = texture(texture1, Placed(st1, uv)).rgb;\n"
                           "  vec3 scrolled = texture(texture2, Placed(st2, uv)).rgb;\n"
                           "  finalColor = vec4(surface + surface*mask*params.x*pow(scrolled, vec3(params.y)), 1.0);\n"
                           "}\n";

typedef enum {
    BATTLE_ARENA_LIT,
    BATTLE_ARENA_SELF_ILLUMINATED,
    BATTLE_ARENA_SPLAT_RGB,
    BATTLE_ARENA_SPLAT_MASK,
    BATTLE_ARENA_NORMAL_BLEND,
    BATTLE_ARENA_VERTEX_COLOR,
    BATTLE_ARENA_SCROLL_ALPHA,
    BATTLE_ARENA_SCROLL_MASK,
    BATTLE_ARENA_WIND,
    BATTLE_ARENA_PROGRAM_COUNT,
} BattleArenaProgram;

static const char *const BATTLE_ARENA_PROGRAM_NAMES[BATTLE_ARENA_PROGRAM_COUNT] = {
    "lit",
    "self_illuminated",
    "splat_rgb",
    "splat_mask",
    "normal_blend",
    "vertex_color",
    "scroll_alpha",
    "scroll_mask",
    "wind",
};

static const char *const BATTLE_ARENA_PROGRAM_FS[BATTLE_ARENA_PROGRAM_COUNT] = {
    BATTLE_ARENA_FS_LIT,
    BATTLE_ARENA_FS_SELF_ILLUMINATED,
    BATTLE_ARENA_FS_SPLAT_RGB,
    BATTLE_ARENA_FS_SPLAT_MASK,
    BATTLE_ARENA_FS_NORMAL_BLEND,
    BATTLE_ARENA_FS_VERTEX_COLOR,
    BATTLE_ARENA_FS_SCROLL_ALPHA,
    BATTLE_ARENA_FS_SCROLL_MASK,
    MAP_SCENE_FS_WIND,
};

typedef enum {
    BATTLE_ARENA_OPAQUE,
    BATTLE_ARENA_CUTOUT,
    BATTLE_ARENA_ALPHA,
    BATTLE_ARENA_ADDITIVE,
    BATTLE_ARENA_BLEND_COUNT,
} BattleArenaBlend;

static const char *const BATTLE_ARENA_BLEND_NAMES[BATTLE_ARENA_BLEND_COUNT] = {"opaque", "cutout", "alpha", "additive"};

typedef enum {
    BATTLE_ARENA_PARAM_WIND_X,
    BATTLE_ARENA_PARAM_WIND_Y,
    BATTLE_ARENA_PARAM_WIND_Z,
    BATTLE_ARENA_PARAM_WIND_STRENGTH,
    BATTLE_ARENA_PARAM_WIND_PHASE,
    BATTLE_ARENA_PARAM_WIND_FLUTTER,
    BATTLE_ARENA_PARAM_WIND_FLUTTER_FREQUENCY,
    BATTLE_ARENA_PARAM_WIND_COLOR_SCALE,
    BATTLE_ARENA_PARAM_WIND_COLOR_SHIFT,
} BattleArenaWindParam;

typedef enum {
    BATTLE_ARENA_PARAM_SCROLL_ALPHA_U = 1,
    BATTLE_ARENA_PARAM_SCROLL_ALPHA_V = 2,
} BattleArenaScrollAlphaParam;

typedef enum {
    BATTLE_ARENA_PARAM_SCROLL_MASK_U = 2,
    BATTLE_ARENA_PARAM_SCROLL_MASK_V = 3,
} BattleArenaScrollMaskParam;

typedef enum {
    BATTLE_ARENA_SCROLLED_MAIN = 0,
    BATTLE_ARENA_SCROLLED_MASK_LAYER = 2,
} BattleArenaScrolledSlot;

typedef struct {
    Shader shader;
    Material material;
    int st_loc[BATTLE_ARENA_SLOTS];
    int lightmap_st_loc, lightmap_first_uv_loc, tint_loc, light_loc, lightmapped_loc, cutoff_loc, vertex_tinted_loc,
        params_loc;
    int time_loc, wind_loc, phase_loc, flutter_loc, frequency_loc, color_scale_loc, color_shift_loc;
} BattleArenaShader;

typedef struct {
    char ref[BATTLE_ARENA_REF_MAX];
    bool clamped;
    Texture2D texture;
} BattleArenaTexture;

typedef struct {
    int mesh;
    BattleArenaProgram program;
    BattleArenaBlend blend;
    int queue;
    bool depth_write, vertex_tinted, scrolls, double_sided, mirrored, lightmap_first_uv;
    int texture_count;
    int textures[BATTLE_ARENA_SLOTS];
    Vector4 st[BATTLE_ARENA_SLOTS];
    Vector4 tint;
    Vector3 light;
    int lightmap;
    Vector4 lightmap_st;
    float cutoff;
    float params[BATTLE_ARENA_WIND_PARAMS];
    Vector2 scroll;
    Matrix transform;
    Vector3 centre;
} BattleArenaDraw;

typedef struct {
    bool emitter;
    int index;
    int queue;
    float distance;
} BattleArenaSortItem;

typedef struct {
    char name[BATTLE_ARENA_NAME_MAX];
    int weight;
} BattleArenaPoolEntry;

typedef struct {
    bool loaded;
    char default_arena[BATTLE_ARENA_NAME_MAX];
    BattleArenaPoolEntry entries[BATTLE_ARENA_POOL_MAX];
    int count;
    int total_weight;
} BattleArenaPool;

typedef struct {
    BattleArenaShader shaders[BATTLE_ARENA_PROGRAM_COUNT];
    bool loaded;
    char name[BATTLE_ARENA_NAME_MAX];
    float time;
    Mesh *meshes;
    int mesh_count;
    BattleArenaTexture *textures;
    int texture_count;
    BattleArenaDraw *draws;
    int draw_count;
    BattleArenaSortItem *sorted;
    MapSceneParticles particles;
    Music ambience;
    bool has_ambience;
} BattleArena;

static BattleArenaPool battle_arena_pool;

static void BattleArenaPoolLoad(void) {
    if (battle_arena_pool.loaded) return;
    battle_arena_pool.loaded = true;
    cJSON *root = JsonLoadFile(BATTLE_ARENA_POOL_PATH);
    if (!root) TraceLog(LOG_FATAL, "BattleArena: missing %s", BATTLE_ARENA_POOL_PATH);
    StrCopy(battle_arena_pool.default_arena, sizeof(battle_arena_pool.default_arena), JsonStr(root, "default"));
    const cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, cJSON_GetObjectItemCaseSensitive(root, "pool")) {
        if (battle_arena_pool.count >= BATTLE_ARENA_POOL_MAX)
            TraceLog(
                LOG_FATAL, "BattleArena: more than %d arenas in %s", BATTLE_ARENA_POOL_MAX, BATTLE_ARENA_POOL_PATH
            );
        BattleArenaPoolEntry *slot = &battle_arena_pool.entries[battle_arena_pool.count++];
        StrCopy(slot->name, sizeof(slot->name), JsonStr(entry, "arena"));
        slot->weight = JsonInt(entry, "weight");
        if (slot->weight > 0) battle_arena_pool.total_weight += slot->weight;
    }
    cJSON_Delete(root);
}

const char *BattleArenaDefault(void) {
    BattleArenaPoolLoad();
    return battle_arena_pool.default_arena;
}

const char *BattleArenaPickWeighted(int roll) {
    BattleArenaPoolLoad();
    for (int i = 0; i < battle_arena_pool.count; i++) {
        const BattleArenaPoolEntry *entry = &battle_arena_pool.entries[i];
        if (entry->weight <= 0) continue;
        if (roll < entry->weight) return entry->name;
        roll -= entry->weight;
    }
    return battle_arena_pool.default_arena;
}

const char *BattleArenaPick(void) {
    BattleArenaPoolLoad();
    if (battle_arena_pool.total_weight <= 0) return battle_arena_pool.default_arena;
    return BattleArenaPickWeighted(GetRandomValue(0, battle_arena_pool.total_weight - 1));
}

const char *BattleArenaForEnvironment(const char *environment) {
    if (!environment || !environment[0]) return BattleArenaPick();
    size_t prefix = strlen(BATTLE_ARENA_ENVIRONMENT_PREFIX);
    return strncmp(environment, BATTLE_ARENA_ENVIRONMENT_PREFIX, prefix) == 0 ? environment + prefix : environment;
}

static void BattleArenaShaderLoad(BattleArenaShader *s, BattleArenaProgram program) {
    const char *vs = program == BATTLE_ARENA_WIND ? MAP_SCENE_VS_WIND : BATTLE_ARENA_VS;
    s->shader = LoadShaderFromMemory(vs, BATTLE_ARENA_PROGRAM_FS[program]);
    for (int i = 0; i <= BATTLE_ARENA_LIGHTMAP_SLOT; i++)
        s->shader.locs[SHADER_LOC_MAP_ALBEDO + i] = GetShaderLocation(s->shader, TextFormat("texture%d", i));
    for (int i = 0; i < BATTLE_ARENA_SLOTS; i++) s->st_loc[i] = GetShaderLocation(s->shader, TextFormat("st%d", i));
    s->lightmap_st_loc = GetShaderLocation(s->shader, "lightmapSt");
    s->lightmap_first_uv_loc = GetShaderLocation(s->shader, "lightmapFirstUv");
    s->tint_loc = GetShaderLocation(s->shader, "tint");
    s->light_loc = GetShaderLocation(s->shader, "light");
    s->lightmapped_loc = GetShaderLocation(s->shader, "lightmapped");
    s->cutoff_loc = GetShaderLocation(s->shader, "cutoff");
    s->vertex_tinted_loc = GetShaderLocation(s->shader, "vertexTinted");
    s->params_loc = GetShaderLocation(s->shader, "params");
    s->time_loc = GetShaderLocation(s->shader, "time");
    s->wind_loc = GetShaderLocation(s->shader, "wind");
    s->phase_loc = GetShaderLocation(s->shader, "phase");
    s->flutter_loc = GetShaderLocation(s->shader, "flutter");
    s->frequency_loc = GetShaderLocation(s->shader, "flutterFrequency");
    s->color_scale_loc = GetShaderLocation(s->shader, "colorScale");
    s->color_shift_loc = GetShaderLocation(s->shader, "colorShift");
    s->material = LoadMaterialDefault();
    s->material.shader = s->shader;
}

void BattleArenaInitialize(BattleArena *a) {
    memset(a, 0, sizeof(*a));
    for (int i = 0; i < BATTLE_ARENA_PROGRAM_COUNT; i++) BattleArenaShaderLoad(&a->shaders[i], (BattleArenaProgram)i);
}

static int BattleArenaNamed(const char *const *names, int count, const char *name, const char *what) {
    for (int i = 0; i < count; i++)
        if (strcmp(names[i], name) == 0) return i;
    TraceLog(LOG_WARNING, "BattleArena: unknown %s %s", what, name);
    return 0;
}

static Vector4 BattleArenaJsonVec4(const cJSON *array, Vector4 fallback) {
    return cJSON_IsArray(array) ? MapSceneJsonVec4(array) : fallback;
}

static Vector3 BattleArenaJsonVec3(const cJSON *array) {
    return (Vector3){MapSceneJsonNumber(array, 0), MapSceneJsonNumber(array, 1), MapSceneJsonNumber(array, 2)};
}

static int BattleArenaTextureSlot(BattleArena *a, const char *ref, int *capacity) {
    for (int i = 0; i < a->texture_count; i++)
        if (strcmp(a->textures[i].ref, ref) == 0) return i;
    if (a->texture_count == *capacity) {
        *capacity = *capacity ? *capacity * 2 : 32;
        a->textures = MemRealloc(a->textures, sizeof(*a->textures) * (size_t)*capacity);
    }
    BattleArenaTexture *entry = &a->textures[a->texture_count];
    *entry = (BattleArenaTexture){0};
    StrCopy(entry->ref, sizeof(entry->ref), ref);
    return a->texture_count++;
}

static Image BattleArenaDefaultImage(const char *name) {
    Color color = WHITE;
    if (strcmp(name, "black") == 0) color = (Color){0, 0, 0, 0};
    if (strcmp(name, "gray") == 0) color = (Color){128, 128, 128, 128};
    if (strcmp(name, "bump") == 0) color = (Color){128, 128, 255, 128};
    return GenImageColor(1, 1, color);
}

static bool BattleArenaIsDefaultTexture(const char *ref) {
    return strncmp(ref, BATTLE_ARENA_DEFAULT_TEXTURE_PREFIX, strlen(BATTLE_ARENA_DEFAULT_TEXTURE_PREFIX)) == 0;
}

static void BattleArenaTexturesLoad(BattleArena *a) {
    const char **refs = MemAlloc(sizeof(*refs) * (size_t)(a->texture_count > 0 ? a->texture_count : 1));
    Image *images = MemAlloc(sizeof(*images) * (size_t)(a->texture_count > 0 ? a->texture_count : 1));
    int cached = 0;
    for (int i = 0; i < a->texture_count; i++)
        if (!BattleArenaIsDefaultTexture(a->textures[i].ref)) refs[cached++] = a->textures[i].ref;
    ResourceLoadImages(refs, cached, images);
    for (int i = 0, next = 0; i < a->texture_count; i++) {
        BattleArenaTexture *entry = &a->textures[i];
        Image image = {0};
        if (BattleArenaIsDefaultTexture(entry->ref)) {
            image = BattleArenaDefaultImage(entry->ref + strlen(BATTLE_ARENA_DEFAULT_TEXTURE_PREFIX));
        } else {
            image = images[next++];
            if (!image.data) {
                TraceLog(LOG_WARNING, "BattleArena: %s has no texture %s", a->name, entry->ref);
                image = GenImageColor(1, 1, WHITE);
            }
        }
        entry->texture = LoadTextureFromImage(image);
        UnloadImage(image);
        GenTextureMipmaps(&entry->texture);
        if (entry->texture.mipmaps > 1) {
            SetTextureFilter(entry->texture, TEXTURE_FILTER_TRILINEAR);
            SetTextureFilter(entry->texture, BATTLE_ARENA_ANISOTROPY);
        }
        SetTextureWrap(entry->texture, entry->clamped ? TEXTURE_WRAP_CLAMP : TEXTURE_WRAP_REPEAT);
    }
    MemFree(images);
    MemFree(refs);
}

static int BattleArenaStripTriangles(const UnityMesh *source, const UnitySubMesh *sub, unsigned short *out) {
    int count = 0;
    const unsigned short *strip = source->indices + sub->first_index;
    for (unsigned int i = 0; i + 2 < sub->index_count; i++) {
        unsigned short a = strip[i], b = strip[i + 1], c = strip[i + 2];
        if (a == b || b == c || a == c) continue;
        out[count++] = i % 2 ? b : a;
        out[count++] = i % 2 ? a : b;
        out[count++] = c;
    }
    return count;
}

static Vector3 BattleArenaTurnNormal(Matrix inverse, Vector3 normal) {
    Vector3 turned = {
        inverse.m0 * normal.x + inverse.m1 * normal.y + inverse.m2 * normal.z,
        inverse.m4 * normal.x + inverse.m5 * normal.y + inverse.m6 * normal.z,
        inverse.m8 * normal.x + inverse.m9 * normal.y + inverse.m10 * normal.z,
    };
    return Vector3Normalize(turned);
}

static Mesh BattleArenaSubmesh(const UnityMesh *source, int submesh, const BattleArenaDraw *wind, const Matrix *bake) {
    const UnitySubMesh *sub = &source->submeshes[submesh];
    unsigned short *triangles = MemAlloc(sizeof(unsigned short) * (sub->index_count > 0 ? sub->index_count * 3 : 1));
    int index_count = 0;
    if (sub->topology == UNITY_TOPOLOGY_STRIP) {
        index_count = BattleArenaStripTriangles(source, sub, triangles);
    } else {
        index_count = (int)sub->index_count - (int)sub->index_count % 3;
        memcpy(triangles, source->indices + sub->first_index, sizeof(unsigned short) * (size_t)index_count);
    }
    int low = source->vertex_count, high = -1;
    for (int i = 0; i < index_count; i++) {
        if (triangles[i] < low) low = triangles[i];
        if (triangles[i] > high) high = triangles[i];
    }
    if (high < low) low = high = 0;
    int vertices = high - low + 1;
    Mesh mesh = {0};
    mesh.vertexCount = vertices;
    mesh.triangleCount = index_count / 3;
    mesh.vertices = MemAlloc(sizeof(float) * 3 * (size_t)vertices);
    mesh.texcoords = MemAlloc(sizeof(float) * 2 * (size_t)vertices);
    mesh.texcoords2 = MemAlloc(sizeof(float) * 2 * (size_t)vertices);
    mesh.normals = MemAlloc(sizeof(float) * 3 * (size_t)vertices);
    mesh.colors = MemAlloc(4 * (size_t)vertices);
    mesh.indices = MemAlloc(sizeof(unsigned short) * (size_t)(index_count > 0 ? index_count : 1));
    Matrix normal_inverse = bake ? MatrixInvert(*bake) : MatrixIdentity();
    for (int v = 0; v < vertices; v++) {
        int at = low + v;
        Vector3 position = {source->positions[at * 3], source->positions[at * 3 + 1], source->positions[at * 3 + 2]};
        Vector3 normal =
            source->normals
                ? (Vector3){source->normals[at * 3], source->normals[at * 3 + 1], source->normals[at * 3 + 2]}
                : (Vector3){0.0f, 1.0f, 0.0f};
        Vector2 uv0 = source->uv0 ? (Vector2){source->uv0[at * 2], source->uv0[at * 2 + 1]} : (Vector2){0};
        Vector2 uv1 = source->uv1 ? (Vector2){source->uv1[at * 2], source->uv1[at * 2 + 1]} : uv0;
        if (bake) {
            position = Vector3Transform(position, *bake);
            normal = BattleArenaTurnNormal(normal_inverse, normal);
            Vector4 st = wind->st[0];
            uv0 = (Vector2){uv0.x * st.x + st.z, 1.0f - (uv0.y * st.y + st.w)};
        }
        memcpy(&mesh.vertices[v * 3], &position, sizeof(position));
        memcpy(&mesh.normals[v * 3], &normal, sizeof(normal));
        memcpy(&mesh.texcoords[v * 2], &uv0, sizeof(uv0));
        memcpy(&mesh.texcoords2[v * 2], &uv1, sizeof(uv1));
        if (source->colors)
            memcpy(&mesh.colors[v * 4], &source->colors[at * 4], 4);
        else
            memset(&mesh.colors[v * 4], UCHAR_MAX, 4);
    }
    for (int i = 0; i < index_count; i++) mesh.indices[i] = (unsigned short)(triangles[i] - low);
    MemFree(triangles);
    UploadMesh(&mesh, false);
    return mesh;
}

static bool BattleArenaMirroredInUnity(Matrix flipped_z_transform) {
    return MatrixDeterminant(flipped_z_transform) > 0.0f;
}

static void BattleArenaReadDraw(BattleArena *a, BattleArenaDraw *d, const cJSON *json, int *capacity) {
    d->program = (BattleArenaProgram)BattleArenaNamed(
        BATTLE_ARENA_PROGRAM_NAMES, BATTLE_ARENA_PROGRAM_COUNT, JsonStr(json, "program"), "program"
    );
    d->blend = (BattleArenaBlend)BattleArenaNamed(
        BATTLE_ARENA_BLEND_NAMES, BATTLE_ARENA_BLEND_COUNT, JsonStr(json, "blend"), "blend"
    );
    d->queue = JsonInt(json, "queue");
    d->depth_write = cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(json, "depth_write"));
    d->vertex_tinted = cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(json, "vertex_color"));
    d->double_sided = cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(json, "double_sided"));
    d->tint = BattleArenaJsonVec4(cJSON_GetObjectItemCaseSensitive(json, "color"), (Vector4){1.0f, 1.0f, 1.0f, 1.0f});
    d->light = BattleArenaJsonVec3(cJSON_GetObjectItemCaseSensitive(json, "light"));
    const cJSON *cutoff = cJSON_GetObjectItemCaseSensitive(json, "cutoff");
    d->cutoff = cJSON_IsNumber(cutoff) ? (float)cutoff->valuedouble : BATTLE_ARENA_NO_CUTOFF;
    const cJSON *params = cJSON_GetObjectItemCaseSensitive(json, "params");
    for (int i = 0; i < BATTLE_ARENA_WIND_PARAMS && i < cJSON_GetArraySize(params); i++)
        d->params[i] = MapSceneJsonNumber(params, i);
    const cJSON *scroll = cJSON_GetObjectItemCaseSensitive(json, "scroll");
    d->scrolls = cJSON_IsArray(scroll);
    if (d->scrolls) d->scroll = (Vector2){MapSceneJsonNumber(scroll, 0), MapSceneJsonNumber(scroll, 1)};
    const cJSON *textures = cJSON_GetObjectItemCaseSensitive(json, "textures");
    const cJSON *sts = cJSON_GetObjectItemCaseSensitive(json, "st");
    d->texture_count = cJSON_GetArraySize(textures);
    if (d->texture_count > BATTLE_ARENA_SLOTS) d->texture_count = BATTLE_ARENA_SLOTS;
    for (int i = 0; i < d->texture_count; i++) {
        d->textures[i] = BattleArenaTextureSlot(a, cJSON_GetArrayItem(textures, i)->valuestring, capacity);
        d->st[i] = BattleArenaJsonVec4(cJSON_GetArrayItem(sts, i), (Vector4){1.0f, 1.0f, 0.0f, 0.0f});
    }
    const cJSON *lightmap = cJSON_GetObjectItemCaseSensitive(json, "lightmap");
    d->lightmap = cJSON_IsString(lightmap) ? BattleArenaTextureSlot(a, lightmap->valuestring, capacity) : -1;
    if (d->lightmap >= 0) a->textures[d->lightmap].clamped = true;
    d->lightmap_st =
        BattleArenaJsonVec4(cJSON_GetObjectItemCaseSensitive(json, "lightmap_st"), (Vector4){1.0f, 1.0f, 0.0f, 0.0f});
    const cJSON *lightmap_uv = cJSON_GetObjectItemCaseSensitive(json, "lightmap_uv");
    d->lightmap_first_uv = cJSON_IsNumber(lightmap_uv) && lightmap_uv->valueint == BATTLE_ARENA_FIRST_UV_CHANNEL;
    d->transform = MapSceneJsonMatrix(cJSON_GetObjectItemCaseSensitive(json, "matrix"));
    d->mirrored = BattleArenaMirroredInUnity(d->transform);
}

static UnityMesh *BattleArenaDecodeMeshes(const BattleArena *a, const cJSON *meshes, int *count) {
    *count = cJSON_GetArraySize(meshes);
    UnityMesh *decoded = MemAlloc(sizeof(*decoded) * (size_t)(*count > 0 ? *count : 1));
    ResourceBundleObject *objects = MemAlloc(sizeof(*objects) * (size_t)(*count > 0 ? *count : 1));
    const char *bundle = NULL;
    for (int i = 0; i < *count; i++) {
        const cJSON *entry = cJSON_GetArrayItem(meshes, i);
        const char *owner = JsonStr(entry, "bundle");
        if (bundle && strcmp(bundle, owner) != 0)
            TraceLog(LOG_FATAL, "BattleArena: %s spreads its meshes over %s and %s", a->name, bundle, owner);
        bundle = owner;
        objects[i].path_id = (int)cJSON_GetObjectItemCaseSensitive(entry, "path_id")->valuedouble;
    }
    if (*count > 0 && !ResourceReadBundleObjects(bundle, objects, *count))
        TraceLog(LOG_WARNING, "BattleArena: %s could not read every mesh of %s", a->name, bundle);
    for (int i = 0; i < *count; i++) {
        if (!objects[i].data || !UnityDecodeMesh(objects[i].data, objects[i].size, &decoded[i]))
            decoded[i] = (UnityMesh){0};
        MemFree(objects[i].data);
    }
    MemFree(objects);
    return decoded;
}

static int BattleArenaMeshSlot(int *keys, int *key_count, int mesh, int submesh, int submesh_limit) {
    int key = mesh * submesh_limit + submesh;
    for (int i = 0; i < *key_count; i++)
        if (keys[i] == key) return i;
    keys[*key_count] = key;
    return (*key_count)++;
}

static void BattleArenaBuildMeshes(BattleArena *a, const cJSON *draws, const UnityMesh *decoded, int decoded_count) {
    int submesh_limit = 1;
    for (int i = 0; i < decoded_count; i++)
        if (decoded[i].submesh_count > submesh_limit) submesh_limit = decoded[i].submesh_count;
    int *keys = MemAlloc(sizeof(int) * (size_t)(a->draw_count > 0 ? a->draw_count : 1));
    int key_count = 0;
    a->meshes = MemAlloc(sizeof(Mesh) * (size_t)(a->draw_count > 0 ? a->draw_count : 1));
    int kept = 0;
    for (int i = 0; i < a->draw_count; i++) {
        const cJSON *json = cJSON_GetArrayItem(draws, i);
        BattleArenaDraw d = a->draws[i];
        int mesh = JsonInt(json, "mesh"), submesh = JsonInt(json, "submesh");
        if (mesh < 0 || mesh >= decoded_count || submesh < 0 || submesh >= decoded[mesh].submesh_count) {
            TraceLog(LOG_WARNING, "BattleArena: %s skips %s without a decoded mesh", a->name, JsonStr(json, "name"));
            continue;
        }
        if (d.program == BATTLE_ARENA_WIND) {
            Matrix bake = MapSceneJsonMatrix(cJSON_GetObjectItemCaseSensitive((cJSON *)json, "bake"));
            d.mesh = key_count;
            keys[key_count++] = -1;
            a->meshes[d.mesh] = BattleArenaSubmesh(&decoded[mesh], submesh, &d, &bake);
            d.mirrored = BattleArenaMirroredInUnity(MatrixMultiply(bake, d.transform));
        } else {
            int previous = key_count;
            d.mesh = BattleArenaMeshSlot(keys, &key_count, mesh, submesh, submesh_limit);
            if (key_count > previous) a->meshes[d.mesh] = BattleArenaSubmesh(&decoded[mesh], submesh, &d, NULL);
        }
        BoundingBox bounds = GetMeshBoundingBox(a->meshes[d.mesh]);
        d.centre = Vector3Transform(Vector3Scale(Vector3Add(bounds.min, bounds.max), 0.5f), d.transform);
        a->draws[kept++] = d;
    }
    a->draw_count = kept;
    a->mesh_count = key_count;
    MemFree(keys);
}

static void BattleArenaUnload(BattleArena *a) {
    if (!a->loaded) return;
    if (a->has_ambience) {
        StopMusicStream(a->ambience);
        ResourceUnloadMusic(a->ambience);
    }
    MapSceneParticlesUnload(&a->particles);
    for (int i = 0; i < a->mesh_count; i++) UnloadMesh(a->meshes[i]);
    for (int i = 0; i < a->texture_count; i++) UnloadTexture(a->textures[i].texture);
    MemFree(a->meshes);
    MemFree(a->textures);
    MemFree(a->draws);
    MemFree(a->sorted);
    a->meshes = NULL;
    a->textures = NULL;
    a->draws = NULL;
    a->sorted = NULL;
    a->mesh_count = a->texture_count = a->draw_count = 0;
    a->has_ambience = false;
    a->loaded = false;
    a->name[0] = '\0';
}

static cJSON *BattleArenaSceneJson(const char *name) {
    cJSON *scene = JsonLoadFile(TextFormat(BATTLE_ARENA_SCENE_PATH, name));
    if (scene && JsonInt(scene, "version") != BATTLE_ARENA_SCENE_VERSION) {
        TraceLog(LOG_WARNING, "BattleArena: %s has scene version %d", name, JsonInt(scene, "version"));
        cJSON_Delete(scene);
        return NULL;
    }
    return scene;
}

void BattleArenaUse(BattleArena *a, const char *name) {
    if (a->loaded && strcmp(a->name, name) == 0) return;
    cJSON *scene = BattleArenaSceneJson(name);
    if (!scene && strcmp(name, BattleArenaDefault()) != 0) {
        TraceLog(LOG_WARNING, "BattleArena: no scene for %s, using %s", name, BattleArenaDefault());
        BattleArenaUse(a, BattleArenaDefault());
        return;
    }
    if (!scene) TraceLog(LOG_FATAL, "BattleArena: missing the default arena %s", name);
    BattleArenaUnload(a);
    StrCopy(a->name, sizeof(a->name), name);
    a->time = 0.0f;
    const cJSON *draws = cJSON_GetObjectItemCaseSensitive(scene, "draws");
    a->draw_count = cJSON_GetArraySize(draws);
    a->draws = MemAlloc(sizeof(*a->draws) * (size_t)(a->draw_count > 0 ? a->draw_count : 1));
    int capacity = 0;
    for (int i = 0; i < a->draw_count; i++)
        BattleArenaReadDraw(a, &a->draws[i], cJSON_GetArrayItem(draws, i), &capacity);
    BattleArenaTexturesLoad(a);
    int decoded_count = 0;
    UnityMesh *decoded = BattleArenaDecodeMeshes(a, cJSON_GetObjectItemCaseSensitive(scene, "meshes"), &decoded_count);
    BattleArenaBuildMeshes(a, draws, decoded, decoded_count);
    for (int i = 0; i < decoded_count; i++) UnityMeshFree(&decoded[i]);
    MemFree(decoded);
    const cJSON *emitters = cJSON_GetObjectItemCaseSensitive(scene, "emitters");
    MapSceneParticlesLoad(&a->particles, name, emitters);
    a->sorted = MemAlloc(sizeof(*a->sorted) * (size_t)(a->draw_count + a->particles.count + 1));
    const char *ambience = JsonStr(scene, "ambience");
    if (ambience && ambience[0]) {
        a->ambience = ResourceLoadMusic(ambience);
        a->has_ambience = IsMusicValid(a->ambience);
    }
    cJSON_Delete(scene);
    a->loaded = true;
    TraceLog(
        LOG_INFO,
        "BattleArena: loaded %s with %d draws, %d meshes, %d textures and %d emitters",
        a->name,
        a->draw_count,
        a->mesh_count,
        a->texture_count,
        a->particles.count
    );
}

void BattleArenaUpdate(BattleArena *a, float dt) {
    if (!a->loaded) return;
    a->time += dt;
    MapSceneParticlesUpdate(&a->particles, dt);
}

void BattleArenaUpdateAmbience(BattleArena *a, float gain) {
    if (!a->has_ambience) return;
    if (!IsMusicStreamPlaying(a->ambience)) PlayMusicStream(a->ambience);
    SetMusicVolume(a->ambience, BATTLE_ARENA_AMBIENCE_VOLUME * gain);
    UpdateMusicStream(a->ambience);
}

void BattleArenaStopAmbience(BattleArena *a) {
    if (a->has_ambience) StopMusicStream(a->ambience);
}

static float BattleArenaScrollOffset(float speed, float time) {
    float offset = speed * time;
    return offset - floorf(offset);
}

static void BattleArenaSetUniforms(const BattleArena *a, const BattleArenaShader *s, const BattleArenaDraw *d) {
    Vector4 st[BATTLE_ARENA_SLOTS];
    memcpy(st, d->st, sizeof(st));
    if (d->scrolls) {
        st[BATTLE_ARENA_SCROLLED_MAIN].z = BattleArenaScrollOffset(d->scroll.x, a->time);
        st[BATTLE_ARENA_SCROLLED_MAIN].w = BattleArenaScrollOffset(d->scroll.y, a->time);
    }
    if (d->program == BATTLE_ARENA_SCROLL_ALPHA) {
        st[BATTLE_ARENA_SCROLLED_MAIN].z +=
            BattleArenaScrollOffset(d->params[BATTLE_ARENA_PARAM_SCROLL_ALPHA_U], a->time);
        st[BATTLE_ARENA_SCROLLED_MAIN].w +=
            BattleArenaScrollOffset(d->params[BATTLE_ARENA_PARAM_SCROLL_ALPHA_V], a->time);
    }
    if (d->program == BATTLE_ARENA_SCROLL_MASK) {
        st[BATTLE_ARENA_SCROLLED_MASK_LAYER].z +=
            BattleArenaScrollOffset(d->params[BATTLE_ARENA_PARAM_SCROLL_MASK_U], a->time);
        st[BATTLE_ARENA_SCROLLED_MASK_LAYER].w +=
            BattleArenaScrollOffset(d->params[BATTLE_ARENA_PARAM_SCROLL_MASK_V], a->time);
    }
    for (int i = 0; i < BATTLE_ARENA_SLOTS; i++) SetShaderValue(s->shader, s->st_loc[i], &st[i], SHADER_UNIFORM_VEC4);
    float lightmapped = d->lightmap >= 0 ? 1.0f : 0.0f;
    float vertex_tinted = d->vertex_tinted ? 1.0f : 0.0f;
    float lightmap_first_uv = d->lightmap_first_uv ? 1.0f : 0.0f;
    SetShaderValue(s->shader, s->lightmap_st_loc, &d->lightmap_st, SHADER_UNIFORM_VEC4);
    SetShaderValue(s->shader, s->lightmap_first_uv_loc, &lightmap_first_uv, SHADER_UNIFORM_FLOAT);
    SetShaderValue(s->shader, s->tint_loc, &d->tint, SHADER_UNIFORM_VEC4);
    SetShaderValue(s->shader, s->light_loc, &d->light, SHADER_UNIFORM_VEC3);
    SetShaderValue(s->shader, s->lightmapped_loc, &lightmapped, SHADER_UNIFORM_FLOAT);
    SetShaderValue(s->shader, s->cutoff_loc, &d->cutoff, SHADER_UNIFORM_FLOAT);
    SetShaderValue(s->shader, s->vertex_tinted_loc, &vertex_tinted, SHADER_UNIFORM_FLOAT);
    SetShaderValue(s->shader, s->params_loc, d->params, SHADER_UNIFORM_VEC4);
    if (d->program != BATTLE_ARENA_WIND) return;
    Vector4 wind = {
        d->params[BATTLE_ARENA_PARAM_WIND_X],
        d->params[BATTLE_ARENA_PARAM_WIND_Y],
        d->params[BATTLE_ARENA_PARAM_WIND_Z],
        d->params[BATTLE_ARENA_PARAM_WIND_STRENGTH],
    };
    SetShaderValue(s->shader, s->time_loc, &a->time, SHADER_UNIFORM_FLOAT);
    SetShaderValue(s->shader, s->wind_loc, &wind, SHADER_UNIFORM_VEC4);
    SetShaderValue(s->shader, s->phase_loc, &d->params[BATTLE_ARENA_PARAM_WIND_PHASE], SHADER_UNIFORM_FLOAT);
    SetShaderValue(s->shader, s->flutter_loc, &d->params[BATTLE_ARENA_PARAM_WIND_FLUTTER], SHADER_UNIFORM_FLOAT);
    SetShaderValue(
        s->shader, s->frequency_loc, &d->params[BATTLE_ARENA_PARAM_WIND_FLUTTER_FREQUENCY], SHADER_UNIFORM_FLOAT
    );
    SetShaderValue(
        s->shader, s->color_scale_loc, &d->params[BATTLE_ARENA_PARAM_WIND_COLOR_SCALE], SHADER_UNIFORM_FLOAT
    );
    SetShaderValue(
        s->shader, s->color_shift_loc, &d->params[BATTLE_ARENA_PARAM_WIND_COLOR_SHIFT], SHADER_UNIFORM_FLOAT
    );
}

static void BattleArenaDrawOne(const BattleArena *a, const BattleArenaDraw *d) {
    BattleArenaShader *s = (BattleArenaShader *)&a->shaders[d->program];
    for (int i = 0; i <= BATTLE_ARENA_LIGHTMAP_SLOT; i++)
        s->material.maps[MATERIAL_MAP_ALBEDO + i].texture = (Texture2D){0};
    for (int i = 0; i < d->texture_count; i++)
        s->material.maps[MATERIAL_MAP_ALBEDO + i].texture = a->textures[d->textures[i]].texture;
    if (d->lightmap >= 0)
        s->material.maps[MATERIAL_MAP_ALBEDO + BATTLE_ARENA_LIGHTMAP_SLOT].texture = a->textures[d->lightmap].texture;
    BattleArenaSetUniforms(a, s, d);
    bool blended = d->blend == BATTLE_ARENA_ALPHA || d->blend == BATTLE_ARENA_ADDITIVE;
    if (blended) {
        BeginBlendMode(d->blend == BATTLE_ARENA_ADDITIVE ? BLEND_ADDITIVE : BLEND_ALPHA);
    } else {
        rlDrawRenderBatchActive();
        rlDisableColorBlend();
    }
    if (d->depth_write)
        rlEnableDepthMask();
    else
        rlDisableDepthMask();
    if (!d->double_sided) {
        rlEnableBackfaceCulling();
        rlSetCullFace(d->mirrored ? BATTLE_ARENA_MIRRORED_UNITY_BACK_FACE : BATTLE_ARENA_UNITY_BACK_FACE);
    }
    DrawMesh(a->meshes[d->mesh], s->material, d->transform);
    rlDisableBackfaceCulling();
    rlSetCullFace(RL_CULL_FACE_BACK);
    if (blended)
        EndBlendMode();
    else
        rlEnableColorBlend();
    rlEnableDepthMask();
}

void BattleArenaDrawOpaque(const BattleArena *a) {
    if (!a->loaded) return;
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < a->draw_count; i++) {
            const BattleArenaDraw *d = &a->draws[i];
            if (d->queue > BATTLE_ARENA_LAST_OPAQUE_QUEUE || (d->blend == BATTLE_ARENA_CUTOUT) != (pass == 1)) continue;
            BattleArenaDrawOne(a, d);
        }
}

static int BattleArenaSortCompare(const void *left, const void *right) {
    const BattleArenaSortItem *a = left, *b = right;
    if (a->queue != b->queue) return a->queue - b->queue;
    return (a->distance < b->distance) - (a->distance > b->distance);
}

void BattleArenaDrawTransparent(BattleArena *a, Camera3D camera) {
    if (!a->loaded) return;
    int count = 0;
    for (int i = 0; i < a->draw_count; i++) {
        const BattleArenaDraw *d = &a->draws[i];
        if (d->queue <= BATTLE_ARENA_LAST_OPAQUE_QUEUE) continue;
        a->sorted[count++] = (BattleArenaSortItem){false, i, d->queue, Vector3DistanceSqr(camera.position, d->centre)};
    }
    for (int i = 0; i < a->particles.count; i++)
        a->sorted[count++] = (BattleArenaSortItem){
            true, i, BATTLE_ARENA_EMITTER_QUEUE, Vector3DistanceSqr(camera.position, a->particles.emitters[i].origin)
        };
    qsort(a->sorted, (size_t)count, sizeof(*a->sorted), BattleArenaSortCompare);
    for (int i = 0; i < count; i++) {
        if (a->sorted[i].emitter)
            MapSceneParticlesDraw(&a->particles, a->sorted[i].index, camera);
        else
            BattleArenaDrawOne(a, &a->draws[a->sorted[i].index]);
    }
    rlEnableDepthMask();
}

void BattleArenaDestroy(BattleArena *a) {
    BattleArenaUnload(a);
    for (int i = 0; i < BATTLE_ARENA_PROGRAM_COUNT; i++) {
        RL_FREE(a->shaders[i].material.maps);
        UnloadShader(a->shaders[i].shader);
    }
}
