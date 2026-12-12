#define WINTER_SCENES_PATH "data/winter_scenes.json"

MapSceneParticles *WinterSnowLoad(const char *scene_key) {
    if (!FileExists(WINTER_SCENES_PATH)) {
        TraceLog(LOG_WARNING, "WinterSnow: %s is missing, so the %s scene has no snow", WINTER_SCENES_PATH, scene_key);
        return NULL;
    }
    cJSON *root = JsonLoadFile(WINTER_SCENES_PATH);
    const cJSON *scene = cJSON_GetObjectItemCaseSensitive(root, scene_key);
    MapSceneParticles *snow = NULL;
    if (cJSON_IsObject(scene)) {
        snow = MemAlloc(sizeof(*snow));
        MapSceneParticlesLoad(snow, scene_key, cJSON_GetObjectItemCaseSensitive((cJSON *)scene, "emitters"));
    } else {
        TraceLog(LOG_WARNING, "WinterSnow: %s has no %s scene", WINTER_SCENES_PATH, scene_key);
    }
    cJSON_Delete(root);
    return snow;
}

void WinterSnowUpdate(MapSceneParticles *snow, float dt) {
    if (snow) MapSceneParticlesUpdate(snow, dt);
}

void WinterSnowDraw(const MapSceneParticles *snow, Camera3D camera) {
    if (!snow) return;
    for (int i = 0; i < snow->count; i++) MapSceneParticlesDraw(snow, i, camera);
    rlEnableDepthMask();
}

void WinterSnowUnload(MapSceneParticles *snow) {
    if (!snow) return;
    MapSceneParticlesUnload(snow);
    MemFree(snow);
}
