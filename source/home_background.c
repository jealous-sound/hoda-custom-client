#define SCENE_WIND_DISP \
    "vec3 windDisplace(vec3 P, float w){\n" \
    "  vec3 d = P - uPhaseOrigin;\n" \
    "  float wave = sin(6.2831853*uWind.w*uTime    + dot(uPhaseA.xyz, d) + uPhaseA.w);\n" \
    "  float flut = sin(6.2831853*uFlutterHz*uTime + dot(uPhaseB.xyz, d) + uPhaseB.w);\n" \
    "  return P + uWind.xyz * (wave + flut*uFlutter*0.05) * w;\n" \
    "}\n"

static const char *const VS_UNLIT =
    SHADER_GLSL_HEADER
    "in vec3 vertexPosition; in vec2 vertexTexCoord; in vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "out vec2 fragTexCoord; out vec4 fragColor;\n"
    "void main(){ fragTexCoord=vertexTexCoord; fragColor=vertexColor;\n"
    "  gl_Position = mvp*vec4(vertexPosition,1.0);}\n";
static const char *const VS_LIT =
    SHADER_GLSL_HEADER
    "in vec3 vertexPosition; in vec3 vertexNormal; in vec2 vertexTexCoord; in vec4 vertexColor;\n"
    "uniform mat4 mvp; uniform mat4 matModel;\n"
    "out vec2 fragTexCoord; out vec4 fragColor; out vec3 fragNormal;\n"
    "void main(){ fragTexCoord=vertexTexCoord; fragColor=vertexColor;\n"
    "  fragNormal = mat3(matModel)*vertexNormal;\n"
    "  gl_Position = mvp*vec4(vertexPosition,1.0);}\n";
static const char *const FS_PLAIN =
    SHADER_GLSL_HEADER
    "in vec2 fragTexCoord;\n"
    "uniform sampler2D texture0; uniform float brightness;\n"
    "uniform vec4 colDiffuse;\n"
    "out vec4 finalColor;\n"
    "void main(){ vec4 t=texture(texture0,fragTexCoord);\n"
    "  if (t.a < 0.5) discard;\n"
    "  finalColor=vec4(t.rgb*colDiffuse.rgb*brightness, t.a*colDiffuse.a);}\n";
static const char *const FS_MULTIPLY =
    SHADER_GLSL_HEADER
    "in vec2 fragTexCoord; in vec4 fragColor;\n"
    "uniform sampler2D texture0;\n"
    "out vec4 finalColor;\n"
    "void main(){ vec4 t = texture(texture0, fragTexCoord);\n"
    "  finalColor = vec4(mix(vec3(1.0), t.rgb, t.a), 1.0); }\n";
static const char *const VS_WIND =
    SHADER_GLSL_HEADER
    "in vec3 vertexPosition; in vec2 vertexTexCoord; in vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "uniform vec4 uWind, uPhaseA, uPhaseB; uniform vec3 uPhaseOrigin;\n"
    "uniform float uFlutter, uFlutterHz, uTime;\n"
    "out vec2 fragTexCoord; out vec4 fragColor;\n"
    SCENE_WIND_DISP
    "void main(){\n"
    "  fragTexCoord=vertexTexCoord; fragColor=vertexColor;\n"
    "  gl_Position = mvp*vec4(windDisplace(vertexPosition, vertexColor.a), 1.0);\n"
    "}\n";

static const char *const FS_HOME_MIX =
    SHADER_GLSL_HEADER
    "in vec2 fragTexCoord; in vec4 fragColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform sampler2D texture1;\n"
    "uniform sampler2D texture2;\n"
    "uniform float uBright;\n"
    "out vec4 finalColor;\n"
    "void main(){\n"
    "  vec3 st = texture(texture0, fragTexCoord*3.0).rgb;\n"
    "  vec3 g = texture(texture1, fragTexCoord*4.0).rgb;\n"
    "  float m = texture(texture2, fragTexCoord).r;\n"
    "  finalColor = vec4(mix(st, g, m) * (10.0*(fragColor.rgb + 0.05)) * uBright, 1.0);\n"
    "}\n";
static const char *const FS_HOME_ROCK =
    SHADER_GLSL_HEADER
    "in vec2 fragTexCoord; in vec4 fragColor; in vec3 fragNormal;\n"
    "uniform sampler2D texture0;\n"
    "uniform sampler2D texture1;\n"
    "uniform float uBright;\n"
    "out vec4 finalColor;\n"
    "void main(){\n"
    "  float f = clamp((1.0 - normalize(fragNormal).y - 0.4148) * 1.9724, 0.0, 1.0);\n"
    "  vec3 top = texture(texture0, fragTexCoord*1.5).rgb;\n"
    "  vec3 side = texture(texture1, fragTexCoord*1.5).rgb;\n"
    "  finalColor = vec4(mix(top, side, f) * (16.0*(fragColor.rgb - 0.02)) * uBright, 1.0);\n"
    "}\n";
static const char *const FS_SNOW_BLEND =
    SHADER_GLSL_HEADER
    "in vec2 fragTexCoord; in vec4 fragColor; in vec3 fragNormal;\n"
    "uniform sampler2D texture0;\n"
    "uniform sampler2D texture1;\n"
    "uniform sampler2D texture2;\n"
    "uniform vec4 uBlend; uniform vec3 uTiling; uniform float uBright;\n"
    "out vec4 finalColor;\n"
    "void main(){\n"
    "  float bump = texture(texture2, fragTexCoord*uTiling.z).g*2.0 - 1.0;\n"
    "  float steep = clamp(uBlend.x*mix(bump, uBlend.y + 1.0 - normalize(fragNormal).y, uBlend.x), 0.0, 1.0);\n"
    "  vec3 top = texture(texture0, fragTexCoord*uTiling.x).rgb;\n"
    "  vec3 flank = texture(texture1, fragTexCoord*uTiling.y).rgb;\n"
    "  finalColor = vec4(mix(top, flank, steep) * (uBlend.z*(uBlend.w + fragColor.rgb)) * uBright, 1.0);\n"
    "}\n";
static const char *const FS_HOME_DIFF =
    SHADER_GLSL_HEADER
    "in vec2 fragTexCoord; in vec4 fragColor;\n"
    "uniform sampler2D texture0; uniform float uBright;\n"
    "out vec4 finalColor;\n"
    "void main(){\n"
    "  finalColor = vec4(texture(texture0, fragTexCoord).rgb * (10.0*(fragColor.rgb + 0.1)) * uBright, 1.0);\n"
    "}\n";
static const char *const FS_HOME_WIND =
    SHADER_GLSL_HEADER
    "in vec2 fragTexCoord; in vec4 fragColor;\n"
    "uniform sampler2D texture0; uniform vec3 uTint; uniform float uCutoff, uVcScale, uVcShift;\n"
    "out vec4 finalColor;\n"
    "void main(){ vec4 c = texture(texture0, fragTexCoord); if (c.a < uCutoff) discard;\n"
    "  finalColor = vec4(c.rgb * uTint * (fragColor.rgb*uVcScale + uVcShift), c.a);\n"
    "}\n";

typedef struct {
    float wind[4];
    float phase_a[4], phase_b[4];
    float gain, flutter, flutter_hz, cutoff, vc_scale, vc_shift;
    float tint[3];
} SceneWind;

static const SceneWind SCENE_WIND_GRASS = {
    {-0.20f, 0.0f, -0.27f, 0.30f}, {1,0,-1,0}, {1,1,-1,0},
    0.33f, 3.78f, 3.0f, 0.276f, 1.4f, 0.2f, {0.8811f, 0.9412f, 0.7543f},
};
static const SceneWind SCENE_WIND_FERN = {
    {-0.12f, 0.0f, 0.0f, 0.20f}, {1,0,-1,0}, {1,1,-1,0},
    0.33f, 3.00f, 2.0f, 0.679f, 3.0f, 0.1f, {1,1,1},
};
static const SceneWind SCENE_WIND_CLOTH1 = {
    {-0.06532f, 0.02383f, 0.0f, 1.5f},
    {8.1729f, 64.3763f, -64.8935f, 2734.061f}, {72.5492f, 56.2035f, -64.8940f, 15593.565f},
    1.0f, 65.0f, 2.0f, 0.328f, 1.0f, 0.0f, {1,1,1},
};
static const SceneWind SCENE_WIND_CLOTH2 = {
    {-0.05498f, 0.01234f, 0.0f, 1.5f},
    {-0.2119f, 80.0773f, -80.0772f, 1929.756f}, {79.8656f, 80.2891f, -80.0770f, 18532.308f},
    1.0f, 65.0f, 2.0f, 0.328f, 1.0f, 0.0f, {1,1,1},
};

static const SceneWind SCENE_WIND_FLAG = {
    {-0.126f, 0.0f, -0.126f, 0.30f},
    {2.4f, 0, -2.4f, 0},
    {2.4f, 2.4f, -2.4f, 0},
    1.0f,
    12.0f,
    1.5f,
    0.328f,
    1.0f,
    0.0f,
    {1, 1, 1},
};

static const SceneWind SCENE_WIND_WINTER_GRASS = {
    {-0.20f, 0.0f, -0.27f, 0.30f}, {1,0,-1,0}, {1,1,-1,0},
    0.33f, 3.78f, 3.0f, 0.276f, 1.4f, 0.2f, {1,1,1},
};

#define WINTER_ART_DIR EXTRA_ASSET_DIR "winter/"
#define WINTER_FERN_ATLAS WINTER_ART_DIR "plant_atlas_winter.png"
#define WINTER_GRASS CACHE_RESOURCE("grass_02_winter")
#define WINTER_SNOW_COVER CACHE_RESOURCE("terrain_snow_dif")

typedef struct {
    const char *top, *flank, *flank_normal;
    float hardness, ratio, vc_scale, vc_shift;
    float top_tiling, flank_tiling, normal_tiling;
} SnowBlend;

static const SnowBlend SNOW_ON_STONE = {
    .top = WINTER_SNOW_COVER,
    .flank = CACHE_RESOURCE("background_layer_stone_03"),
    .flank_normal = CACHE_RESOURCE("background_layer_stone_03_N.tga"),
    .hardness = 1.972446f,
    .ratio = -0.4147532f,
    .vc_scale = 16.0f,
    .vc_shift = -0.02f,
    .top_tiling = 1.5f,
    .flank_tiling = 1.5f,
    .normal_tiling = 1.5f,
};

static Shader SnowBlendShader(const SnowBlend *blend)
{
    Shader sh = LoadShaderFromMemory(VS_LIT, FS_SNOW_BLEND);
    float params[4] = { blend->hardness, blend->ratio, blend->vc_scale, blend->vc_shift };
    float tiling[3] = { blend->top_tiling, blend->flank_tiling, blend->normal_tiling };
    SetShaderValue(sh, GetShaderLocation(sh, "uBlend"), params, SHADER_UNIFORM_VEC4);
    SetShaderValue(sh, GetShaderLocation(sh, "uTiling"), tiling, SHADER_UNIFORM_VEC3);
    return sh;
}

static void SnowBlendTexturesLoad(Material *material, const SnowBlend *blend)
{
    material->maps[MATERIAL_MAP_DIFFUSE].texture  = LoadTiled(blend->top);
    material->maps[MATERIAL_MAP_SPECULAR].texture = LoadTiled(blend->flank);
    material->maps[MATERIAL_MAP_NORMAL].texture   = LoadTiled(blend->flank_normal);
}

static void SnowBlendTexturesUnload(Material material)
{
    SceneTexUnload(material.maps[MATERIAL_MAP_DIFFUSE].texture);
    SceneTexUnload(material.maps[MATERIAL_MAP_SPECULAR].texture);
    SceneTexUnload(material.maps[MATERIAL_MAP_NORMAL].texture);
}

typedef struct {
    const char *ply, *tex, *winter_tex;
    bool mixer;
    const SceneWind *wind, *winter_wind;
} ScenePiece;
static const ScenePiece SCENE_PIECES[] = {
    { "main_screen_scene_pre/ply_vertexcolor/ground.ply",              NULL,                                       NULL,              true,  NULL,               NULL },
    { "main_screen_scene_pre/ply_vertexcolor/main_terrain_top_04.ply", NULL,                                       NULL,              true,  NULL,               NULL },
    { "main_screen_scene_pre/ply_vertexcolor/rocks.ply",               CACHE_RESOURCE("background_layer_stone_03"), NULL,              false, NULL,               NULL },
    { "main_screen_scene_pre/ply_vertexcolor/spikes.ply",              CACHE_RESOURCE("Sticks_barricade_Tex"),      NULL,              false, NULL,               NULL },
    { "main_screen_scene_pre/ply_vertexcolor/grass_a.ply",             CACHE_RESOURCE("grass_01"),                  WINTER_GRASS,      false, &SCENE_WIND_GRASS,  &SCENE_WIND_WINTER_GRASS },
    { "main_screen_scene_pre/ply_vertexcolor/ferns.ply",               CACHE_RESOURCE("plant_atlas_UI"),            WINTER_FERN_ATLAS, false, &SCENE_WIND_FERN,   NULL },
    { "main_screen_scene_pre/ply_vertexcolor/env_flag_cloth1.ply",     CACHE_RESOURCE("flag_Txture"),               NULL,              false, &SCENE_WIND_CLOTH1, NULL },
    { "main_screen_scene_pre/ply_vertexcolor/env_flag_cloth2.ply",     CACHE_RESOURCE("flag_Txture"),               NULL,              false, &SCENE_WIND_CLOTH2, NULL },
};
#define SCENE_PIECE_COUNT ((int)(sizeof(SCENE_PIECES)/sizeof(SCENE_PIECES[0])))
#define SCENE_ROCK_PIECE 2
#define HOME_LIGHT_GAIN 0.25f

static const char *ScenePieceTexture(const ScenePiece *piece, bool winter)
{
    return winter && piece->winter_tex ? piece->winter_tex : piece->tex;
}

static const SceneWind *ScenePieceWind(const ScenePiece *piece, bool winter)
{
    return winter && piece->winter_wind ? piece->winter_wind : piece->wind;
}

typedef struct {
    int wind, phase_a, phase_b, origin, flutter, freq, time, cutoff, vc_scale, vc_shift, tint;
} WindLocs;

static WindLocs WindLocsGet(Shader sh)
{
    return (WindLocs){
        .wind     = GetShaderLocation(sh, "uWind"),
        .phase_a  = GetShaderLocation(sh, "uPhaseA"),
        .phase_b  = GetShaderLocation(sh, "uPhaseB"),
        .origin   = GetShaderLocation(sh, "uPhaseOrigin"),
        .flutter  = GetShaderLocation(sh, "uFlutter"),
        .freq     = GetShaderLocation(sh, "uFlutterHz"),
        .time     = GetShaderLocation(sh, "uTime"),
        .cutoff   = GetShaderLocation(sh, "uCutoff"),
        .vc_scale = GetShaderLocation(sh, "uVcScale"),
        .vc_shift = GetShaderLocation(sh, "uVcShift"),
        .tint     = GetShaderLocation(sh, "uTint"),
    };
}

static void WindPhaseAt(const float phase[4], Vector3 centre, float out[4])
{
    out[0] = phase[0]; out[1] = phase[1]; out[2] = phase[2];
    out[3] = fmodf(phase[0]*centre.x + phase[1]*centre.y + phase[2]*centre.z + phase[3], 2.0f*PI);
}

static void SetWindUniforms(Shader sh, WindLocs locs, const SceneWind *w, Vector3 centre, float time)
{
    float a[4], b[4];
    WindPhaseAt(w->phase_a, centre, a);
    WindPhaseAt(w->phase_b, centre, b);
    float wind[4] = {w->wind[0]*w->gain, w->wind[1]*w->gain, w->wind[2]*w->gain, w->wind[3]};
    SetShaderValue(sh, locs.wind,     wind,         SHADER_UNIFORM_VEC4);
    SetShaderValue(sh, locs.phase_a,  a,            SHADER_UNIFORM_VEC4);
    SetShaderValue(sh, locs.phase_b,  b,            SHADER_UNIFORM_VEC4);
    SetShaderValue(sh, locs.origin,   &centre,      SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, locs.flutter,  &w->flutter,  SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, locs.freq,     &w->flutter_hz, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, locs.time,     &time,        SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, locs.cutoff,   &w->cutoff,   SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, locs.vc_scale, &w->vc_scale, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, locs.vc_shift, &w->vc_shift, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, locs.tint,     w->tint,      SHADER_UNIFORM_VEC3);
}

static void DrawWindMeshInstance(Shader sh, WindLocs locs, const SceneWind *w, Mesh mesh, Material material,
                                 Matrix placement, Vector3 mesh_centre, float time)
{
    SetWindUniforms(sh, locs, w, Vector3Transform(mesh_centre, placement), time);
    SetShaderValue(sh, locs.origin, &mesh_centre, SHADER_UNIFORM_VEC3);
    DrawMesh(mesh, material, placement);
}

static Vector3 MeshBoundsCentre(Mesh mesh)
{
    BoundingBox bounds = GetMeshBoundingBox(mesh);
    return Vector3Scale(Vector3Add(bounds.min, bounds.max), 0.5f);
}

static Mesh LoadPlyMesh(const char *path)
{
    Mesh mesh = {0};
    FILE *f = fopen(path, "r");
    if (!f) TraceLog(LOG_FATAL, "PLY: cannot open %s", path);

    char line[512];
    int vertex_count = 0, face_count = 0; bool has_normals = false;
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "element vertex %d", &vertex_count) == 1) continue;
        if (sscanf(line, "element face %d", &face_count) == 1) continue;
        if (strncmp(line, "property float nx", 17) == 0) { has_normals = true; continue; }
        if (strncmp(line, "end_header", 10) == 0) break;
    }

    float         *in_pos = malloc(sizeof(float) * 3 * (size_t)vertex_count);
    float         *in_nrm = malloc(sizeof(float) * 3 * (size_t)vertex_count);
    float         *in_uv  = malloc(sizeof(float) * 2 * (size_t)vertex_count);
    unsigned char *in_col = malloc(4 * (size_t)vertex_count);
    if (!in_pos || !in_nrm || !in_uv || !in_col) TraceLog(LOG_FATAL, "PLY: out of memory for %s", path);

    for (int i = 0; i < vertex_count; i++) {
        float x=0,y=0,z=0,s=0,t=0, nx=0.0f,ny=0.0f,nz=0.0f; int r=0,g=0,b=0,a=0; int ok = 0;
        if (fgets(line, sizeof(line), f)) {
            if (has_normals) ok = (sscanf(line, "%f %f %f %d %d %d %d %f %f %f %f %f",
                                   &x,&y,&z,&r,&g,&b,&a,&nx,&ny,&nz,&s,&t) == 12);
            else      ok = (sscanf(line, "%f %f %f %d %d %d %d %f %f",
                                   &x,&y,&z,&r,&g,&b,&a,&s,&t) == 9);
        }
        if (!ok) TraceLog(LOG_FATAL, "PLY: bad vertex %d in %s", i, path);
        in_pos[i*3+0]=x; in_pos[i*3+1]=y; in_pos[i*3+2]=-z;
        in_nrm[i*3+0]=nx; in_nrm[i*3+1]=ny; in_nrm[i*3+2]=-nz;
        in_uv[i*2+0]=s; in_uv[i*2+1]=1.0f - t;
        in_col[i*4+0]=(unsigned char)r; in_col[i*4+1]=(unsigned char)g;
        in_col[i*4+2]=(unsigned char)b; in_col[i*4+3]=(unsigned char)a;
    }

    int capacity = face_count * 4, index_count = 0;
    int *indices = malloc(sizeof(int) * (size_t)capacity);
    if (!indices) TraceLog(LOG_FATAL, "PLY: out of memory for %s", path);
    for (int i = 0; i < face_count; i++) {
        if (!fgets(line, sizeof(line), f)) break;
        char *cursor = line; int corner_count = (int)strtol(cursor, &cursor, 10);
        if (corner_count < 3) continue;
        if (corner_count > 16) corner_count = 16;
        int corner[16];
        for (int k = 0; k < corner_count; k++) corner[k] = (int)strtol(cursor, &cursor, 10);
        for (int k = 1; k + 1 < corner_count; k++) {
            if (corner[0] < 0 || corner[0] >= vertex_count || corner[k] < 0 || corner[k] >= vertex_count ||
                corner[k+1] < 0 || corner[k+1] >= vertex_count) continue;
            if (index_count + 3 > capacity) {
                capacity *= 2;
                indices = realloc(indices, sizeof(int) * (size_t)capacity);
                if (!indices) TraceLog(LOG_FATAL, "PLY: out of memory for %s", path);
            }
            indices[index_count++] = corner[0]; indices[index_count++] = corner[k]; indices[index_count++] = corner[k+1];
        }
    }
    fclose(f);
    if (index_count <= 0) TraceLog(LOG_FATAL, "PLY: no faces in %s", path);

    mesh.vertexCount   = index_count;
    mesh.triangleCount = index_count / 3;
    mesh.vertices  = malloc(sizeof(float) * 3 * (size_t)index_count);
    mesh.normals   = malloc(sizeof(float) * 3 * (size_t)index_count);
    mesh.texcoords = malloc(sizeof(float) * 2 * (size_t)index_count);
    mesh.colors    = malloc(4 * (size_t)index_count);
    if (!mesh.vertices || !mesh.normals || !mesh.texcoords || !mesh.colors) TraceLog(LOG_FATAL, "PLY: out of memory for %s", path);
    for (int i = 0; i < index_count; i++) {
        int src = indices[i];
        mesh.vertices [i*3+0]=in_pos[src*3+0]; mesh.vertices [i*3+1]=in_pos[src*3+1]; mesh.vertices[i*3+2]=in_pos[src*3+2];
        mesh.normals  [i*3+0]=in_nrm[src*3+0]; mesh.normals  [i*3+1]=in_nrm[src*3+1]; mesh.normals [i*3+2]=in_nrm[src*3+2];
        mesh.texcoords[i*2+0]=in_uv[src*2+0]; mesh.texcoords[i*2+1]=in_uv[src*2+1];
        mesh.colors[i*4+0]=in_col[src*4+0]; mesh.colors[i*4+1]=in_col[src*4+1];
        mesh.colors[i*4+2]=in_col[src*4+2]; mesh.colors[i*4+3]=in_col[src*4+3];
    }
    if (!has_normals) {
        for (int tri = 0; tri + 2 < index_count; tri += 3) {
            float *v0 = &mesh.vertices[tri*3], *v1 = &mesh.vertices[(tri+1)*3], *v2 = &mesh.vertices[(tri+2)*3];
            float ux=v1[0]-v0[0], uy=v1[1]-v0[1], uz=v1[2]-v0[2], wx=v2[0]-v0[0], wy=v2[1]-v0[1], wz=v2[2]-v0[2];
            float fx=uy*wz-uz*wy, fy=uz*wx-ux*wz, fz=ux*wy-uy*wx;
            float len=sqrtf(fx*fx+fy*fy+fz*fz); if (len > 1e-8f) { fx/=len; fy/=len; fz/=len; }
            for (int q=0;q<3;q++){ mesh.normals[(tri+q)*3+0]=fx; mesh.normals[(tri+q)*3+1]=fy; mesh.normals[(tri+q)*3+2]=fz; }
        }
    }
    free(in_pos); free(in_nrm); free(in_uv); free(in_col); free(indices);
    UploadMesh(&mesh, false);
    return mesh;
}

static float frand01(void) { return (float)GetRandomValue(0, 100000) / 100000.0f; }

typedef struct { float x, z, rx, rz, rot_deg, alpha; } SceneShadowAnchor;

static const SceneShadowAnchor SCENE_SHADOW_ANCHORS[] = {
    { -196.3f, 11.5f,  2.6f, 1.6f,  0.0f, 135.0f },
    { -198.2f, 11.9f,  1.8f, 1.3f,  0.0f, 115.0f },
    { -196.8f, 17.2f,  2.5f, 1.6f,  0.0f, 120.0f },
    { -201.3f, 22.6f,  2.6f, 1.6f,  8.0f, 100.0f },
    { -200.4f, 13.6f,  1.8f, 1.3f,  0.0f,  90.0f },
    { -194.1f, 18.6f,  1.5f, 1.4f,  0.0f, 110.0f },
    { -193.4f, 18.2f,  3.0f, 2.2f,  0.0f,  82.0f },
    { -200.0f, 15.0f,  3.0f, 2.1f,  6.0f,  80.0f },
    { -204.5f, 15.3f,  3.2f, 2.2f, 12.0f,  85.0f },
};
#define SCENE_SHADOW_COUNT ((int)(sizeof(SCENE_SHADOW_ANCHORS)/sizeof(SCENE_SHADOW_ANCHORS[0])))

static Texture2D MakeShadowTexture(void)
{
    Image img = GenImageGradientRadial(128, 128, 0.40f, (Color){0,0,0,255}, (Color){0,0,0,0});
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    return tex;
}

static Texture2D LoadSpriteX2(const char *ref)
{
    Image img = ResourceLoadImage(ref);
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    unsigned char *px = img.data;
    for (int i = 0; i < img.width*img.height*4; i++) px[i] = px[i] > 127 ? 255 : px[i]*2;
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureWrap(tex, TEXTURE_WRAP_CLAMP);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    return tex;
}

static float Polyline(const float *t, const float *v, int n, float u)
{
    if (u <= t[0]) return v[0];
    for (int i = 1; i < n; i++)
        if (u < t[i]) return v[i-1] + (v[i]-v[i-1]) * ((u - t[i-1]) / (t[i] - t[i-1]));
    return v[n-1];
}

static float Hash01(unsigned int x)
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return (float)(x & 0xFFFFFF) / 16777216.0f;
}

typedef struct { Vector3 p, v0, lam; float life; int cell, em; } SceneDust;
#define SCENE_DUST_COUNT 30
#define SCENE_DUST_LIFE  10.0f
static const Vector3 SCENE_DUST_CENTER[2] = { {-203.2703f, 2.5745f, 16.1765f},
                                              {-195.4792f, 2.6314f, 18.5911f} };

static float DustWander(float u, float lam)
{
    static const float TMAX[5] = {0.0f, 0.384f, 0.447f, 0.485f, 0.816f};
    static const float VMAX[5] = {0.0f, -0.5833f, -0.0459f, 0.3125f, 0.9048f};
    static const float TMIN[4] = {0.011f, 0.416f, 0.514f, 0.853f};
    static const float VMIN[4] = {0.1964f, 0.631f, -0.2132f, -0.5f};
    float lo = Polyline(TMIN, VMIN, 4, u), hi = Polyline(TMAX, VMAX, 5, u);
    return lo + (hi - lo)*lam;
}
static void DustSpawn(SceneDust *d, int em)
{
    Vector3 c = SCENE_DUST_CENTER[em];
    d->p  = (Vector3){ c.x + (frand01()-0.5f)*10.3043f,
                       c.y + (frand01()-0.5f)*3.48f,
                       c.z + (frand01()-0.5f)*8.32f };
    float th = frand01()*2.0f*PI, ph = acosf(frand01()*2.0f - 1.0f);
    d->v0 = (Vector3){ 0.23f*sinf(ph)*cosf(th), 0.23f*cosf(ph), 0.23f*sinf(ph)*sinf(th) };
    d->lam  = (Vector3){ frand01(), frand01(), frand01() };
    d->cell = GetRandomValue(0, 3) * 4;
    d->em   = em;
}
static void DustInit(SceneDust *dust)
{
    for (int i = 0; i < SCENE_DUST_COUNT; i++) {
        DustSpawn(&dust[i], i < 10 ? 0 : 1);
        dust[i].life = frand01()*SCENE_DUST_LIFE;
    }
}
static void DustUpdate(SceneDust *dust, float dt)
{
    for (int i = 0; i < SCENE_DUST_COUNT; i++) {
        SceneDust *d = &dust[i];
        d->life += dt;
        if (d->life >= SCENE_DUST_LIFE) { DustSpawn(d, d->em); d->life = 0.0f; }
        float u = d->life / SCENE_DUST_LIFE;
        Vector3 v = { d->v0.x + DustWander(u, d->lam.x),
                      d->v0.y + DustWander(u, d->lam.y),
                      d->v0.z + DustWander(u, d->lam.z) };
        if (d->em == 1) {
            v.x += -1.0f*d->life; v.y += 0.3f*d->life; v.z += 0.96f*d->life;
        }
        d->p = Vector3Add(d->p, Vector3Scale(v, dt));
    }
}
static void DustDraw(Camera cam, Texture2D tex, SceneDust *dust)
{
    float cs = tex.width / 4.0f;
    for (int i = 0; i < SCENE_DUST_COUNT; i++) {
        float u = dust[i].life / SCENE_DUST_LIFE;
        float fade = u < 0.221f ? u / 0.221f : u < 0.724f ? 1.0f : u < 0.95f ? (0.95f - u) / 0.226f : 0.0f;
        Rectangle src = { (dust[i].cell%4)*cs + 0.5f, (dust[i].cell/4)*cs + 0.5f, cs - 1.0f, cs - 1.0f };
        DrawBillboardRec(cam, tex, src, dust[i].p, (Vector2){0.09f, 0.09f},
                         (Color){255,255,255,(unsigned char)(fade*255.0f)});
    }
}

static void HomeFxQuad(Vector3 c, Vector3 ax1, Vector3 ax2, Color col)
{
    rlColor4ub(col.r, col.g, col.b, col.a);
    rlTexCoord2f(0, 1); rlVertex3f(c.x - ax1.x - ax2.x, c.y - ax1.y - ax2.y, c.z - ax1.z - ax2.z);
    rlTexCoord2f(1, 1); rlVertex3f(c.x + ax1.x - ax2.x, c.y + ax1.y - ax2.y, c.z + ax1.z - ax2.z);
    rlTexCoord2f(1, 0); rlVertex3f(c.x + ax1.x + ax2.x, c.y + ax1.y + ax2.y, c.z + ax1.z + ax2.z);
    rlTexCoord2f(0, 0); rlVertex3f(c.x - ax1.x + ax2.x, c.y - ax1.y + ax2.y, c.z - ax1.z + ax2.z);
}

typedef struct { Vector3 p; float life, max, size; } SceneSmoke;
#define SCENE_SMOKE_COUNT 13
static void SmokeSpawn(SceneSmoke *smoke)
{
    smoke->max  = 18.0f;
    smoke->p    = (Vector3){ -193.02f + (frand01()-0.5f)*17.15f, 1.9f + frand01()*1.0f, 35.59f + (frand01()-0.5f)*4.57f };
    smoke->size = 7.0f + frand01()*7.0f;
}
static void SmokeInit(SceneSmoke *smokes)
{
    for (int i = 0; i < SCENE_SMOKE_COUNT; i++) { SmokeSpawn(&smokes[i]); smokes[i].life = frand01()*smokes[i].max; }
}
static void SmokeUpdate(SceneSmoke *smokes, float dt)
{
    for (int i = 0; i < SCENE_SMOKE_COUNT; i++) {
        smokes[i].life += dt;
        if (smokes[i].life >= smokes[i].max) { SmokeSpawn(&smokes[i]); smokes[i].life = 0.0f; }
        smokes[i].p.x -= 0.7f * dt;
    }
}
static void SmokeDraw(Camera cam, Texture2D tex, SceneSmoke *smokes)
{
    Rectangle src = {0, 0, (float)tex.width, (float)tex.height};
    for (int i = 0; i < SCENE_SMOKE_COUNT; i++) {
        float u = smokes[i].life / smokes[i].max;
        float fade = u < 0.307f ? u / 0.307f : u < 0.707f ? 1.0f : (1.0f - u) / 0.293f;
        unsigned char alpha = (unsigned char)(fade*105.0f);
        DrawBillboardRec(cam, tex, src, smokes[i].p, (Vector2){smokes[i].size, smokes[i].size}, (Color){170,166,150,alpha});
    }
}

static void DrawFarBolt(Camera cam, Texture2D tex, float t, Vector3 base, Vector2 size, int seed)
{
    float period = 6.5f;
    float cycle = (t + seed*2.3f) / period;
    int   slot  = (int)cycle;
    float phase = (cycle - (float)slot) * period;
    unsigned hash = ((unsigned)slot*2654435761u + (unsigned)seed*40503u) >> 9;
    if ((hash & 3u) != 0u) return;
    if (phase > 0.5f) return;
    float envelope = expf(-phase*6.0f) * (0.55f + 0.45f*sinf(phase*55.0f));
    int   cell = (slot + seed) & 3;
    float cell_size = tex.width / 2.0f;
    Rectangle src = { (cell%2)*cell_size, (cell/2)*cell_size, cell_size, cell_size };
    if ((slot + seed) & 1) src.width = -src.width;
    unsigned char alpha = (unsigned char)(fminf(1.0f, envelope)*205.0f);
    DrawBillboardRec(cam, tex, src, base, size, (Color){236, 240, 255, alpha});
}

static void DrawBirdFlight(Camera cam, Texture2D tex, float t, int seed)
{
    float period = 16.0f;
    float cycle = (t + seed*5.7f) / period;
    int   slot  = (int)cycle;
    float phase = (cycle - (float)slot) * period;
    unsigned hash = (unsigned)slot*2654435761u + (unsigned)seed*2246822519u;
    if (((hash >> 13) & 3u) != 0u) return;
    float flight_dur = 7.0f;
    if (phase > flight_dur) return;
    float progress = phase / flight_dur;
    float rand_y = (float)((hash >> 3)  & 255) / 255.0f;
    float rand_z = (float)((hash >> 11) & 255) / 255.0f;
    int   dir = (int)((hash >> 1) & 1u);
    float x0  = dir ? -232.0f : -188.0f, x1 = dir ? -188.0f : -232.0f;
    float x   = x0 + (x1 - x0)*progress;
    float y   = 7.5f + rand_y*8.5f + sinf(t*1.2f + seed)*0.8f;
    float z   = 40.0f + rand_z*22.0f;
    float cell_size = tex.width / 4.0f;
    int   cell = 8 + ((int)(t*8.0f + seed*3) & 7);
    Rectangle src = { (cell%4)*cell_size + 0.5f, (cell/4)*cell_size + 0.5f, cell_size - 1.0f, cell_size - 1.0f };
    if (dir) { src.x += src.width; src.width = -src.width; }
    float fade = fminf(1.0f, sinf(progress*PI)*2.5f);
    unsigned char alpha = (unsigned char)(fade*230.0f);
    DrawBillboardRec(cam, tex, src, (Vector3){x,y,z}, (Vector2){1.4f, 1.4f}, (Color){48,48,56,alpha});
}

typedef struct {
    Shader mix_sh, plain_sh, rock_sh, diff_sh, wind_sh, mult_sh;
    WindLocs wind_loc;
    bool winter;
    MapSceneParticles *snow;

    Texture2D stone, ground_cover, mask;
    Mesh     meshes[SCENE_PIECE_COUNT];
    Material mats[SCENE_PIECE_COUNT];
    Vector3  centre[SCENE_PIECE_COUNT];

    Model bg_model;     Texture2D bg_tex;     Matrix bg_xform;
    Model castle_model; Texture2D castle_tex; Matrix castle_xform;

    Texture2D tex_godray, tex_bird, tex_shine, tex_fluff, tex_arc, tex_smoke, tex_banner;
    Vector3 sun_pos, ray_ground;
    SceneDust  dust[SCENE_DUST_COUNT];
    SceneSmoke smoke[SCENE_SMOKE_COUNT];
    Vector3 bolt_pos[3];

    Mesh pole_mesh; Material pole_mat;

    Texture2D shadow_tex;
    Color     shadow_tint;
    SceneShadowDecal shadow_decals[SCENE_SHADOW_COUNT];

    HomeSquad squad;
    const char *mesh_dir, *char_dir;

    Camera3D cam;

    Shader gallery_shadow_sh;
    const Player *squad_player;
    bool squad_stale;
    HomeSquadUnit gallery_unit;
    SquadPad gallery_pad;
    Texture2D gallery_fac_tex;
    Matrix gallery_pad_xform, gallery_fac_xform;
    Vector3 gallery_stand;
    float gallery_unit_scale, gallery_pad_scale;
    Camera3D gallery_cam;
    bool gallery_view;
} HomeBackground;

#define GALLERY_UNIT_YAW (PI + 0.175f)
#define GALLERY_TALL_UNIT_TOP 3.0f
#define GALLERY_GIANT_PAD_SCALE 1.55f
#define GALLERY_SILHOUETTE_BRIGHTNESS 0.04f
#define GALLERY_CAMERA_LOOK_DISTANCE 8.0f

typedef struct {
    Vector3 position, forward, up;
} GalleryCameraMarker;

static const Vector3 GALLERY_UNIT_MARKER = {-199.83f, 0.593f, 15.65f};
static const GalleryCameraMarker GALLERY_CAM_DEFAULT = {
    {-197.80f, 2.400f, 12.29f}, {-0.273f, -0.233f, 0.933f}, {-0.066f, 0.972f, 0.224f}
};
static const GalleryCameraMarker GALLERY_CAM_TALL = {
    {-197.68f, 2.770f, 11.89f}, {-0.269f, -0.216f, 0.939f}, {-0.043f, 0.976f, 0.212f}
};
static const GalleryCameraMarker GALLERY_CAM_GIANT = {
    {-197.509f, 4.178f, 9.50f}, {-0.186f, -0.233f, 0.955f}, {-0.079f, 0.972f, 0.222f}
};

#define SCENE_GROUND_COUNT 2
#define SCENE_TERRAIN_COUNT 3
static void HomeBackgroundTerrain(const HomeBackground *scene, Mesh *out) {
    for (int i = 0; i < SCENE_TERRAIN_COUNT; i++) out[i] = scene->meshes[i];
}

static float HomeBackgroundGain(void)
{
    return EnvFloat("HOD_GAIN", HOME_LIGHT_GAIN);
}

static void HomeBackgroundSeasonLoad(HomeBackground *scene, bool winter)
{
    scene->winter  = winter;
    scene->rock_sh = winter ? SnowBlendShader(&SNOW_ON_STONE) : LoadShaderFromMemory(VS_LIT, FS_HOME_ROCK);
    float gain = HomeBackgroundGain();
    SetShaderValue(scene->rock_sh, GetShaderLocation(scene->rock_sh, "uBright"), &gain, SHADER_UNIFORM_FLOAT);
    scene->ground_cover = LoadTiled(winter ? WINTER_SNOW_COVER : CACHE_RESOURCE("background_grass_01"));

    Material *rock = &scene->mats[SCENE_ROCK_PIECE];
    rock->shader = scene->rock_sh;
    if (winter) {
        SnowBlendTexturesLoad(rock, &SNOW_ON_STONE);
    } else {
        rock->maps[MATERIAL_MAP_DIFFUSE].texture  = LoadTiled(CACHE_RESOURCE("background_main_stone_02"));
        rock->maps[MATERIAL_MAP_SPECULAR].texture = LoadTiled(SCENE_PIECES[SCENE_ROCK_PIECE].tex);
    }
    for (int i = 0; i < SCENE_PIECE_COUNT; i++) {
        if (SCENE_PIECES[i].mixer) scene->mats[i].maps[MATERIAL_MAP_SPECULAR].texture = scene->ground_cover;
        if (SCENE_PIECES[i].winter_tex)
            scene->mats[i].maps[MATERIAL_MAP_DIFFUSE].texture = LoadTiled(ScenePieceTexture(&SCENE_PIECES[i], winter));
    }
    scene->snow = winter ? WinterSnowLoad("home") : NULL;
}

static void HomeBackgroundSeasonRelease(HomeBackground *scene)
{
    Material *rock = &scene->mats[SCENE_ROCK_PIECE];
    if (scene->winter) {
        SnowBlendTexturesUnload(*rock);
    } else {
        SceneTexUnload(rock->maps[MATERIAL_MAP_DIFFUSE].texture);
        SceneTexUnload(rock->maps[MATERIAL_MAP_SPECULAR].texture);
    }
    rock->maps[MATERIAL_MAP_DIFFUSE].texture  = (Texture2D){0};
    rock->maps[MATERIAL_MAP_SPECULAR].texture = (Texture2D){0};
    rock->maps[MATERIAL_MAP_NORMAL].texture   = (Texture2D){0};
    UnloadShader(scene->rock_sh);
    SceneTexUnload(scene->ground_cover);
    for (int i = 0; i < SCENE_PIECE_COUNT; i++)
        if (SCENE_PIECES[i].winter_tex) SceneTexUnload(scene->mats[i].maps[MATERIAL_MAP_DIFFUSE].texture);
    WinterSnowUnload(scene->snow);
    scene->snow = NULL;
}

static void HomeBackgroundFollowSeason(HomeBackground *scene)
{
    if (scene->winter == SeasonWinter()) return;
    HomeBackgroundSeasonRelease(scene);
    HomeBackgroundSeasonLoad(scene, SeasonWinter());
}

void HomeBackgroundInitialize(HomeBackground *scene, const char *mesh_dir, const char *char_dir, const Player *player)
{
    scene->mix_sh   = LoadShaderFromMemory(VS_UNLIT, FS_HOME_MIX);
    scene->diff_sh  = LoadShaderFromMemory(VS_UNLIT, FS_HOME_DIFF);
    scene->wind_sh  = LoadShaderFromMemory(VS_WIND, FS_HOME_WIND);
    scene->plain_sh = LoadShaderFromMemory(VS_UNLIT, FS_PLAIN);
    scene->mult_sh  = LoadShaderFromMemory(VS_UNLIT, FS_MULTIPLY);
    scene->wind_loc = WindLocsGet(scene->wind_sh);

    float gain = HomeBackgroundGain();
    Shader gain_shaders[] = { scene->mix_sh, scene->diff_sh };
    for (int i = 0; i < (int)(sizeof(gain_shaders) / sizeof(gain_shaders[0])); i++)
        SetShaderValue(gain_shaders[i], GetShaderLocation(gain_shaders[i], "uBright"), &gain, SHADER_UNIFORM_FLOAT);
    float plain_bright = 1.0f;
    SetShaderValue(scene->plain_sh, GetShaderLocation(scene->plain_sh, "brightness"), &plain_bright, SHADER_UNIFORM_FLOAT);

    scene->stone    = LoadTiled(CACHE_RESOURCE("background_layer_stone"));
    scene->mask     = LoadTiled(CACHE_RESOURCE("background_platform_01_mask"));

    for (int i = 0; i < SCENE_PIECE_COUNT; i++) {
        scene->meshes[i] = LoadPlyMesh(TextFormat("%s/%s", mesh_dir, SCENE_PIECES[i].ply));
        BoundingBox bounds = GetMeshBoundingBox(scene->meshes[i]);
        scene->centre[i] = Vector3Scale(Vector3Add(bounds.min, bounds.max), 0.5f);
        scene->mats[i]   = LoadMaterialDefault();
        if (SCENE_PIECES[i].mixer) {
            scene->mats[i].shader = scene->mix_sh;
            scene->mats[i].maps[MATERIAL_MAP_DIFFUSE].texture  = scene->stone;
            scene->mats[i].maps[MATERIAL_MAP_NORMAL].texture   = scene->mask;
        } else if (SCENE_PIECES[i].wind) {
            scene->mats[i].shader = scene->wind_sh;
            if (!SCENE_PIECES[i].winter_tex)
                scene->mats[i].maps[MATERIAL_MAP_DIFFUSE].texture = LoadTiled(SCENE_PIECES[i].tex);
        } else if (i != SCENE_ROCK_PIECE) {
            scene->mats[i].shader = scene->diff_sh;
            scene->mats[i].maps[MATERIAL_MAP_DIFFUSE].texture  = LoadTiled(SCENE_PIECES[i].tex);
        }
    }
    HomeBackgroundSeasonLoad(scene, SeasonWinter());

    scene->bg_model = LoadModel(TextFormat("%s/main_screen_scene_pre/pPlane1.obj", mesh_dir));
    scene->bg_tex   = LoadSprite(CACHE_RESOURCE("woodfort_background"));
    if (scene->bg_model.meshCount > 0) {
        scene->bg_model.materials[0].shader = scene->plain_sh;
        scene->bg_model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = scene->bg_tex;
    }
    scene->bg_xform = MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixMultiply(
        MatrixRotateY(PI),
        MatrixScale(17.7927f, 13.4522f, 15.5323f)),
        QuaternionToMatrix((Quaternion){0.0f, 0.75386f, 0.0f, 0.65703f})),
        MatrixTranslate(-216.5435f, 21.4172f, -121.0702f)),
        MatrixScale(1.0f, 1.0f, -1.0f));

    scene->castle_model = LoadModel(TextFormat("%s/main_screen_scene_pre/pPlane1_1.obj", mesh_dir));
    scene->castle_tex   = LoadSprite(CACHE_RESOURCE("Castle3"));
    if (scene->castle_model.meshCount > 0) {
        scene->castle_model.materials[0].shader = scene->plain_sh;
        scene->castle_model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = scene->castle_tex;
        scene->castle_model.materials[0].maps[MATERIAL_MAP_DIFFUSE].color = (Color){141, 137, 131, 255};
    }
    scene->castle_xform = MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixMultiply(
        MatrixRotateY(PI),
        MatrixScale(215.1939f, 152.242f, 181.0211f)),
        QuaternionToMatrix((Quaternion){0.0f, 0.0f, -0.0117f, 0.99993f})),
        MatrixTranslate(-212.6689f, 1.6166f, -61.3985f)),
        MatrixScale(1.0f, 1.0f, -1.0f));

    scene->tex_godray = LoadSpriteX2(CACHE_RESOURCE("mask_godray2_c"));
    scene->tex_bird   = LoadSprite(CACHE_RESOURCE("vfx_bird_01"));
    scene->tex_shine  = LoadSprite(CACHE_RESOURCE("shine"));
    scene->tex_fluff  = LoadSpriteX2(CACHE_RESOURCE("vfx_fire_ring_fb"));
    scene->tex_arc    = LoadSprite(CACHE_RESOURCE("vfx_lightning_2"));
    scene->tex_smoke  = LoadSprite(CACHE_RESOURCE("DustPoof"));
    scene->tex_banner = LoadSprite(CACHE_RESOURCE("flag_Txture"));

    scene->sun_pos    = (Vector3){ -202.0074f, 20.1058f, 55.7182f };
    scene->ray_ground = (Vector3){ -204.0965f, 5.8276f, 43.0511f };
    DustInit(scene->dust);
    SmokeInit(scene->smoke);
    scene->bolt_pos[0] = (Vector3){ -233.0f, 21.0f, 78.0f };
    scene->bolt_pos[1] = (Vector3){ -245.0f, 18.0f, 84.0f };
    scene->bolt_pos[2] = (Vector3){ -226.0f, 24.0f, 72.0f };

    scene->pole_mesh = LoadPlyMesh(TextFormat("%s/main_screen_scene_pre/ply_vertexcolor/env_flag_poles.ply", mesh_dir));
    scene->pole_mat = LoadMaterialDefault();
    scene->pole_mat.shader = scene->plain_sh;
    scene->pole_mat.maps[MATERIAL_MAP_DIFFUSE].texture = scene->tex_banner;
    scene->pole_mat.maps[MATERIAL_MAP_DIFFUSE].color = (Color){38, 31, 24, 255};

    scene->shadow_tex  = MakeShadowTexture();
    scene->shadow_tint = (Color){ 10, 9, 12, 255 };
    Mesh terrain_meshes[SCENE_TERRAIN_COUNT];
    HomeBackgroundTerrain(scene, terrain_meshes);
    for (int i = 0; i < SCENE_SHADOW_COUNT; i++) {
        const SceneShadowAnchor *anchor = &SCENE_SHADOW_ANCHORS[i];
        float ground_y = TerrainHeightAt(anchor->x, anchor->z, terrain_meshes, SCENE_GROUND_COUNT, 0.0f);
        scene->shadow_decals[i] = (SceneShadowDecal){
            .c = (Vector3){ anchor->x, ground_y + 0.05f, anchor->z },
            .rx = anchor->rx, .rz = anchor->rz, .rot = anchor->rot_deg*DEG2RAD,
            .a = (unsigned char)(anchor->alpha*0.45f),
        };
    }

    Quaternion cam_rot   = {0.01139f, 0.99505f, -0.01239f, -0.09789f};
    Vector3 cam_pos    = {-198.0811f, 1.8075f, -9.0828f};
    Vector3 cam_fwd    = Vector3RotateByQuaternion((Vector3){0,0,1}, cam_rot);
    Vector3 cam_target = Vector3Add(cam_pos, cam_fwd);
    cam_pos.z    = -cam_pos.z;
    cam_target.z = -cam_target.z;
    scene->cam = (Camera3D){0};
    scene->cam.position = cam_pos; scene->cam.target = cam_target; scene->cam.up = (Vector3){0,1,0};
    scene->cam.fovy = 60.0f; scene->cam.projection = CAMERA_PERSPECTIVE;

    scene->mesh_dir = mesh_dir;
    scene->char_dir = char_dir;
    scene->squad_player = player;
    HomeSquadLoad(&scene->squad, player, mesh_dir, char_dir, terrain_meshes, SCENE_TERRAIN_COUNT,
                  scene->plain_sh, scene->plain_sh, scene->mult_sh);

    float silhouette = GALLERY_SILHOUETTE_BRIGHTNESS;
    scene->gallery_shadow_sh = LoadShaderFromMemory(VS_UNLIT, FS_PLAIN);
    SetShaderValue(scene->gallery_shadow_sh, GetShaderLocation(scene->gallery_shadow_sh, "brightness"), &silhouette,
                   SHADER_UNIFORM_FLOAT);
    scene->gallery_stand = (Vector3){
        GALLERY_UNIT_MARKER.x,
        TerrainHeightAt(GALLERY_UNIT_MARKER.x, GALLERY_UNIT_MARKER.z, terrain_meshes, SCENE_TERRAIN_COUNT,
                        GALLERY_UNIT_MARKER.y),
        GALLERY_UNIT_MARKER.z
    };
    scene->gallery_cam = scene->cam;
}

static void HomeBackgroundGalleryFrame(HomeBackground *scene, const GalleryCameraMarker *marker)
{
    scene->gallery_cam.position = marker->position;
    scene->gallery_cam.target = Vector3Add(marker->position, Vector3Scale(marker->forward, GALLERY_CAMERA_LOOK_DISTANCE));
    scene->gallery_cam.up = marker->up;
}

void HomeBackgroundGallerySetYaw(HomeBackground *scene, float yaw)
{
    if (!scene->gallery_unit.active) return;
    SquadPadPlaceOnGround(scene->gallery_stand, scene->gallery_pad_scale, GALLERY_UNIT_YAW + yaw, scene->gallery_unit_scale,
                          NULL, NULL, &scene->gallery_unit.xform);
}

void HomeBackgroundGalleryClear(HomeBackground *scene)
{
    HomeSquadUnitDestroy(&scene->gallery_unit);
    SceneTexUnload(scene->gallery_fac_tex);
    scene->gallery_fac_tex = (Texture2D){0};
    SquadPadUnload(&scene->gallery_pad);
}

bool HomeBackgroundGalleryShow(HomeBackground *scene, const Character *ch, bool silhouette, float yaw)
{
    HomeBackgroundGalleryClear(scene);
    char path[512];
    const char *prefab = HomeSquadResolvePrefab(scene->char_dir, ch, path, sizeof(path));
    if (!prefab) {
        TraceLog(LOG_WARNING, "Gallery: %s has no baked model", ch->id);
        HomeBackgroundGalleryFrame(scene, &GALLERY_CAM_DEFAULT);
        return false;
    }
    scene->gallery_unit_scale = UnitDisplayScale(prefab) * (ch->giant ? 2.0f : 1.0f);
    scene->gallery_pad_scale = ch->giant ? GALLERY_GIANT_PAD_SCALE : 1.0f;
    Matrix unit_xform;
    SquadPadPlaceOnGround(scene->gallery_stand, scene->gallery_pad_scale, GALLERY_UNIT_YAW + yaw, scene->gallery_unit_scale,
                          &scene->gallery_pad_xform, &scene->gallery_fac_xform, &unit_xform);
    HomeSquadUnitLoad(&scene->gallery_unit, path, silhouette ? scene->gallery_shadow_sh : scene->plain_sh, unit_xform, 0);
    SquadPadRarityLoad(ch, &scene->gallery_pad);
    scene->gallery_fac_tex = SquadFacTexLoad(ch->faction);

    BoundingBox bounds = GetModelBoundingBox(scene->gallery_unit.model);
    float top = scene->gallery_stand.y + bounds.max.y * scene->gallery_unit_scale;
    const GalleryCameraMarker *marker = ch->giant ? &GALLERY_CAM_GIANT
                                        : top > GALLERY_TALL_UNIT_TOP ? &GALLERY_CAM_TALL
                                                                      : &GALLERY_CAM_DEFAULT;
    HomeBackgroundGalleryFrame(scene, marker);
    return true;
}

bool HomeBackgroundGalleryPlayMelee(HomeBackground *scene)
{
    return HomeSquadUnitPlayMelee(&scene->gallery_unit);
}

void HomeBackgroundSetGalleryView(HomeBackground *scene, bool active)
{
    scene->gallery_view = active;
}

Camera3D HomeBackgroundViewCamera(const HomeBackground *scene)
{
    return scene->gallery_view ? scene->gallery_cam : scene->cam;
}

void HomeBackgroundMarkSquadStale(HomeBackground *scene)
{
    scene->squad_stale = true;
}

static void HomeBackgroundReloadSquad(HomeBackground *scene)
{
    scene->squad_stale = false;
    HomeSquadUnitsClear(&scene->squad);
    Mesh terrain_meshes[SCENE_TERRAIN_COUNT];
    HomeBackgroundTerrain(scene, terrain_meshes);
    HomeSquadUnitsLoad(&scene->squad, scene->squad_player, scene->char_dir, terrain_meshes, SCENE_TERRAIN_COUNT,
                       scene->plain_sh);
}

void HomeBackgroundUpdate(HomeBackground *scene, float dt)
{
    if (scene->squad_stale) HomeBackgroundReloadSquad(scene);
    DustUpdate(scene->dust, dt);
    SmokeUpdate(scene->smoke, dt);
    WinterSnowUpdate(scene->snow, dt);
    HomeSquadUpdate(&scene->squad, dt);
    HomeSquadUnitUpdate(&scene->gallery_unit, dt);
    SquadPadFollowShownRarity(&scene->gallery_pad);
}

bool HomeBackgroundSquadClick(HomeBackground *scene, Vector2 screen_position)
{
    return HomeSquadPlayAttackAt(&scene->squad, GetScreenToWorldRay(screen_position, scene->cam));
}

void HomeBackgroundDraw(HomeBackground *scene)
{
    float tnow = (float)GetTime();
    int   n    = SCENE_PIECE_COUNT;
    Camera3D home_cam = scene->cam;
    scene->cam = HomeBackgroundViewCamera(scene);
    HomeBackgroundFollowSeason(scene);

    ClearBackground(BLACK);
    BeginMode3D(scene->cam);
        rlDisableBackfaceCulling();
        if (scene->bg_model.meshCount > 0)
            DrawMesh(scene->bg_model.meshes[0], scene->bg_model.materials[0], scene->bg_xform);
        if (scene->castle_model.meshCount > 0)
            DrawMesh(scene->castle_model.meshes[0], scene->castle_model.materials[0], scene->castle_xform);
        rlEnableBackfaceCulling();
        rlSetCullFace(RL_CULL_FACE_FRONT);
        for (int i = 0; i < n; i++) {
            if (!SCENE_PIECES[i].mixer) continue;
            DrawMesh(scene->meshes[i], scene->mats[i], MatrixIdentity());
        }
        rlDisableBackfaceCulling();
        BeginBlendMode(BLEND_ALPHA);
        rlDisableDepthTest();
        rlDisableDepthMask();
        for (int i = 0; i < SCENE_SHADOW_COUNT; i++) DrawGroundDecal(scene->shadow_tex, scene->shadow_decals[i], scene->shadow_tint);
        rlDrawRenderBatchActive();
        rlEnableDepthMask();
        rlEnableDepthTest();
        EndBlendMode();
        rlEnableBackfaceCulling();
        rlSetCullFace(RL_CULL_FACE_FRONT);
        for (int i = 0; i < n; i++) {
            if (SCENE_PIECES[i].mixer || SCENE_PIECES[i].wind) continue;
            DrawMesh(scene->meshes[i], scene->mats[i], MatrixIdentity());
        }
        DrawMesh(scene->pole_mesh, scene->pole_mat, MatrixIdentity());
        rlDisableBackfaceCulling();
        if (scene->gallery_view) {
            if (scene->gallery_unit.active)
                SquadPadDraw(&scene->squad.pads, scene->gallery_pad, scene->gallery_pad_xform, scene->gallery_fac_tex,
                             scene->gallery_fac_xform);
        } else {
            HomeSquadDrawShadows(&scene->squad);
            HomeSquadDrawPads(&scene->squad);
        }
        rlEnableBackfaceCulling();
        rlSetCullFace(RL_CULL_FACE_BACK);
        if (scene->gallery_view)
            HomeSquadUnitDraw(&scene->gallery_unit);
        else
            HomeSquadDrawUnits(&scene->squad);
        rlDisableBackfaceCulling();
        BeginBlendMode(BLEND_ALPHA);
        for (int i = 0; i < n; i++) {
            if (!SCENE_PIECES[i].wind) continue;
            SetWindUniforms(scene->wind_sh, scene->wind_loc, ScenePieceWind(&SCENE_PIECES[i], scene->winter), scene->centre[i], tnow);
            DrawMesh(scene->meshes[i], scene->mats[i], MatrixIdentity());
        }
        EndBlendMode();

        rlDisableDepthMask();
        BeginBlendMode(BLEND_ALPHA);
            SmokeDraw(scene->cam, scene->tex_smoke, scene->smoke);
        EndBlendMode();
        WinterSnowDraw(scene->snow, scene->cam);
        rlDisableDepthMask();
        BeginBlendMode(BLEND_ADDITIVE);
            Vector3 cam_fwd   = Vector3Normalize(Vector3Subtract(scene->cam.target, scene->cam.position));
            Vector3 cam_right = Vector3Normalize(Vector3CrossProduct(cam_fwd, scene->cam.up));
            Vector3 cam_up    = Vector3CrossProduct(cam_right, cam_fwd);
            {
                float life = fmodf(tnow, 18.0f);
                unsigned int cyc = (unsigned int)(tnow / 18.0f);
                float a = life < 5.53f ? 0.655f * (life / 5.53f)
                          : life < 12.73f ? 0.66f
                                          : 0.66f * ((18.0f - life) / 5.27f);
                float rot = Hash01(cyc)*2.0f*PI + DEG2RAD*life;
                float sz = 20.0f + 6.0f*Hash01(cyc + 77u);
                float w = life / 18.0f;
                Color col = { (unsigned char)(186 - 15*w), (unsigned char)(178 - 21*w),
                              (unsigned char)(153 - 18*w), (unsigned char)(a*255.0f) };
                float h = sz * 0.5f, cr = cosf(rot), sr = sinf(rot);
                Vector3 ax1 = Vector3Add(Vector3Scale(cam_right, h*cr), Vector3Scale(cam_up, h*sr));
                Vector3 ax2 = Vector3Add(Vector3Scale(cam_right, -h*sr), Vector3Scale(cam_up, h*cr));
                rlSetTexture(scene->tex_shine.id);
                rlBegin(RL_QUADS);
                HomeFxQuad(scene->sun_pos, ax1, ax2, col);
                rlEnd();
                rlSetTexture(0);
            }
            if (!scene->winter) {
                static const float RAY_SAND_T[4]  = {0.0f, 0.209f, 0.438f, 1.0f};
                static const float RAY_SAND_A[4]  = {0.0f, 24.0f, 24.0f, 0.0f};
                static const float RAY_WHITE_T[6] = {0.0f, 0.191f, 0.271f, 0.385f, 0.482f, 1.0f};
                static const float RAY_WHITE_A[6] = {0.0f, 36.0f, 33.0f, 49.0f, 19.0f, 0.0f};
                static const float RAY_SZMAX_T[3] = {0.0f, 0.442f, 1.0f};
                static const float RAY_SZMAX_V[3] = {0.3339f, 0.5054f, 0.1688f};
                static const float RAY_SZMIN_T[2] = {0.0f, 1.0f};
                static const float RAY_SZMIN_V[2] = {0.3321f, 0.1346f};
                Vector3 to_ray = Vector3Subtract(scene->ray_ground, scene->cam.position);
                float sz_cap = Vector3DotProduct(to_ray, cam_fwd) * 1.1547f * 0.5f;
                rlSetTexture(scene->tex_godray.id);
                rlBegin(RL_QUADS);
                for (int c = 0; c < 3; c++) {
                    float tt = tnow + c*6.0f;
                    float u = fmodf(tt, 18.0f) / 18.0f;
                    unsigned int cyc = ((unsigned int)(tt / 18.0f)*3u + (unsigned int)c) * 8u;
                    float a;
                    Color col;
                    if (Hash01(cyc) < 0.5f) {
                        a   = Polyline(RAY_SAND_T, RAY_SAND_A, 4, u);
                        col = (Color){ 187, 181, 123, 0 };
                    } else {
                        a   = Polyline(RAY_WHITE_T, RAY_WHITE_A, 6, u);
                        col = WHITE;
                    }
                    col.a = (unsigned char)(a * 2.0f);
                    float smax = Polyline(RAY_SZMAX_T, RAY_SZMAX_V, 3, u);
                    float smin = Polyline(RAY_SZMIN_T, RAY_SZMIN_V, 2, u);
                    float sz = 17.36f * 3.0f * (smin + (smax - smin)*Hash01(cyc + 1u));
                    if (sz > sz_cap) sz = sz_cap;
                    float rot = DEG2RAD * (4.04f + (2.0f + 1.1f*Hash01(cyc + 2u)) * u * 18.0f);
                    float t_live = u * 18.0f;
                    Vector3 p = scene->ray_ground;
                    p.x += (Hash01(cyc + 3u) - 0.5f) * 0.05f * t_live * t_live;
                    p.z += (Hash01(cyc + 4u) - 0.5f) * 0.05f * t_live * t_live;
                    float h = sz * 0.5f, cr = cosf(rot), sr = sinf(rot);
                    Vector3 ax1 = Vector3Add(Vector3Scale(cam_right, h*cr), Vector3Scale(cam_up, h*sr));
                    Vector3 ax2 = Vector3Add(Vector3Scale(cam_right, -h*sr), Vector3Scale(cam_up, h*cr));
                    HomeFxQuad(p, ax1, ax2, col);
                }
                rlEnd();
                rlSetTexture(0);
            }
            if (!scene->winter) DustDraw(scene->cam, scene->tex_fluff, scene->dust);
            for (int i = 0; i < 3; i++)
                DrawFarBolt(scene->cam, scene->tex_arc, tnow, scene->bolt_pos[i], (Vector2){13.0f, 19.0f}, i);
        EndBlendMode();
        BeginBlendMode(BLEND_ALPHA);
            for (int i = 0; i < 3; i++) DrawBirdFlight(scene->cam, scene->tex_bird, tnow, i);
        EndBlendMode();
    EndMode3D();
    rlEnableDepthMask();
    rlSetCullFace(RL_CULL_FACE_BACK);
    rlEnableBackfaceCulling();
    scene->cam = home_cam;
}

void HomeBackgroundDestroy(HomeBackground *scene)
{
    HomeBackgroundGalleryClear(scene);
    UnloadShader(scene->gallery_shadow_sh);
    HomeSquadDestroy(&scene->squad);
    HomeBackgroundSeasonRelease(scene);
    SceneTexUnload(scene->stone); SceneTexUnload(scene->mask);
    for (int i = 0; i < SCENE_PIECE_COUNT; i++) {
        bool own_diffuse = !SCENE_PIECES[i].mixer && !SCENE_PIECES[i].winter_tex && i != SCENE_ROCK_PIECE;
        if (own_diffuse) SceneTexUnload(scene->mats[i].maps[MATERIAL_MAP_DIFFUSE].texture);
        SceneMaterialUnload(scene->mats[i]);
        UnloadMesh(scene->meshes[i]);
    }
    UnloadMesh(scene->pole_mesh);
    SceneMaterialUnload(scene->pole_mat);
    UnloadTexture(scene->shadow_tex);
    UnloadTexture(scene->tex_godray); SceneTexUnload(scene->tex_bird); SceneTexUnload(scene->tex_shine);
    UnloadTexture(scene->tex_fluff); SceneTexUnload(scene->tex_arc); SceneTexUnload(scene->tex_smoke);
    SceneTexUnload(scene->tex_banner);
    SceneTexUnload(scene->bg_tex);
    UnloadModel(scene->bg_model);
    SceneTexUnload(scene->castle_tex);
    UnloadModel(scene->castle_model);
    UnloadShader(scene->mix_sh); UnloadShader(scene->plain_sh);
    UnloadShader(scene->diff_sh); UnloadShader(scene->wind_sh); UnloadShader(scene->mult_sh);
}
