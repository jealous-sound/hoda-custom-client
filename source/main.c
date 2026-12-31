#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#include "platform.h"
#include "release_signature.h"
#include "client_version.h"

#define APP_NAME "Heroes of Dragon Age"
#define APP_COMPACT_NAME "HoDA"

#ifndef HOD_CACHE
#define HOD_CACHE "client-additional-data/"
#endif

#ifndef HOD_RESOURCE_INDEX
#define HOD_RESOURCE_INDEX ""
#endif

#define RESOURCE_INDEX_OUT_ENV "HOD_RESOURCE_INDEX_OUT"

#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
#define SHADER_GLSL_HEADER "#version 300 es\nprecision highp float;\n"
#else
#define SHADER_GLSL_HEADER "#version 330\n"
#endif

#include "config.c"
#include "window.c"
#include "vendors/cJSON.c"
#include "unity_texture.c"
#include "unity_asset.c"
#include "apk_archive.c"
#include "resource.c"
#include "app_bundle.c"
#include "utils.c"
#include "sha256.c"
#include "settings.c"
#include "content_update.c"
#include "client_update.c"
#include "client_install.c"
#include "backend.c"
#include "server_actions.c"
#include "ui.c"
#include "loc.c"
#include "font_merge.c"
#include "assets.c"
#include "loading_screen.c"
#include "character.c"
#include "portrait.c"
#include "consume.c"
#include "passive.c"
#include "rune.c"
#include "gear.c"
#include "rarity_tiles.c"
#include "hero_stars.c"
#include "gallery.c"
#include "mission.c"
#include "expedition.c"
#include "timed_quest.c"
#include "pvp_state.c"
#include "renown.c"
#include "vault.c"
#include "news_claims.c"
#include "player.c"
#include "fortify.c"
#include "tutorial_hooks.c"
#include "button.c"
#include "drag_scroll.c"
#include "energy_dialog.c"
#include "options_popup.c"
#include "renown_art.c"
#include "hud.c"
#include "squad_badge.c"
#include "squad_tabs.c"
#include "home_ui.c"
#include "gltf_joint_bridge.c"
#include "squad_pad.c"
#include "home_squad.c"
#include "season.c"
#include "home_background.c"
#include "consume_background.c"
#include "heroes_background.c"
#include "stat_budget.c"
#include "battle_squad.c"
#include "battle_sim.c"
#include "pvp.c"
#include "classic_levels.c"
#include "pvp_ladder.c"
#include "guild_boss.c"
#include "map_scene.c"
#include "winter_snow.c"
#include "battle_arena.c"
#include "battle.c"
#include "music_player.c"
#include "heroes.c"
#include "squad_faction_bonus.c"
#include "training_card.c"
#include "message_popup.c"
#include "client_install_prompt.c"
#include "content_screen.c"
#include "play_mode_screen.c"
#include "name_prompt.c"
#include "level_pace_prompt.c"
#include "maintenance_notice.c"
#include "runes.c"
#include "gear_view.c"
#include "hero_stars_view.c"
#include "consume_view.c"
#include "fortify_view.c"
#include "gallery_view.c"
#include "pack_scene.c"
#include "pack_fx.c"
#include "pack_hero.c"
#include "store.c"
#include "challenge_drops.c"
#include "gauntlet.c"
#include "result_splash.c"
#include "campaign.c"
#include "gauntlet_info.c"
#include "nexus_background.c"
#include "nexus.c"
#include "nexus_recap.c"
#include "quests.c"
#include "vault_view.c"
#include "news.c"
#include "progression.c"
#include "gauntlet_rules.c"
#include "expedition_rules.c"
#include "timed_quest_rules.c"
#include "mission_progress.c"
#include "battle_play.c"
#include "battle_replay.c"
#include "battle_ui.c"
#include "battle_results.c"
#include "goals_tabs.c"
#include "timed_quest_view.c"
#include "mission_view.c"
#include "pvp_hub.c"
#include "pvp_event_view.c"
#include "text_field.c"
#include "account_form.c"
#include "profile_popup.c"
#include "renown_view.c"
#include "account_gate.c"
#include "guild.c"
#include "guild_view.c"
#include "expedition_view.c"
#include "tutorial.c"
#include "game.c"
#include "debug_harness.c"

static bool RunLoadedGame(Game *game) {
    DebugShot shot = DebugShotFromEnvironment();
    float mouse_x = 0.0f, mouse_y = 0.0f;
    bool mouse_override = DebugMousePosition(&mouse_x, &mouse_y);

    while (!WindowShouldClose()) {
        bool server_wait = GameBusyOverlayUpdate(game, GetFrameTime());
        if (!server_wait && WindowBackPressed() && !GameHandlePopupBack(game)) break;
        if (mouse_override) SetMousePosition((int)(mouse_x * UiScale()), (int)(mouse_y * UiScale()));
        if (shot.output) DebugShotPrepare(game, &shot);

        WindowBeginFrame();
        GameDraw(game);
        GameBusyOverlayDraw();
        if (!shot.output) OptionsFrameRateCounterDraw();
        bool captured = shot.output && DebugShotCapture(&shot);
        WindowEndFrame();

        if (captured || game->restart_requested || game->quit_requested) break;
    }

    bool restart = game->restart_requested;
    GameDestroy(game);
    return restart;
}

static bool RunGameSession(void) {
    Game *game = MemAlloc(sizeof(*game));
    bool restart = GameInitialize(game) && RunLoadedGame(game);
    MemFree(game);
    return restart;
}

static void RunGame(void) {
    while (RunGameSession()) {}
}

static void RunSelectedMode(void) {
    if (EnvFlag("HOD_LOADTEST")) {
        DebugRunModelLoadTest(getenv("HOD_LOADTEST"));
    } else if (EnvFlag("HOD_NEXUS_SCENE")) {
        DebugRenderNexusScene(getenv("HOD_NEXUS_SCENE"));
    } else if (DebugRenderPlayMode(getenv("HOD_SHOT_SCREEN"), getenv("HOD_SHOT"))) {
        return;
    } else if (DebugRenderAccountGate(getenv("HOD_SHOT_SCREEN"), getenv("HOD_SHOT"))) {
        return;
    } else if (PlayModeScreenRun()) {
        RunGame();
    }
}

int main(void) {
    if (!PlatformPrepareGameFiles()) return 1;
    AppBundleEnterParentDirectory();
    if (getenv(RESOURCE_INDEX_OUT_ENV)) return ResourceWriteIndex(getenv(RESOURCE_INDEX_OUT_ENV)) ? 0 : 1;
    if (ClientInstallHandOver()) return 0;
    bool screenshot_mode = EnvFlag("HOD_SHOT");
    if (screenshot_mode) SetTraceLogLevel(LOG_WARNING);
    int win_w = config.game_width, win_h = config.game_height;
    const char *win = getenv("HOD_WINDOW");
    if (win) sscanf(win, "%dx%d", &win_w, &win_h);

    bool player_window = !win && !screenshot_mode;
    unsigned int flags = WINDOW_SAMPLING_FLAGS | WINDOW_RESIZE_FLAGS | WINDOW_PIXEL_DENSITY_FLAGS;
    if (screenshot_mode) flags |= FLAG_WINDOW_HIDDEN | FLAG_WINDOW_UNFOCUSED;
    if (!screenshot_mode && SettingsSwitchOn(SETTINGS_SWITCH_VSYNC)) flags |= FLAG_VSYNC_HINT;
    SetConfigFlags(flags);
    WindowOpen(win_w, win_h);
    if (player_window) WindowFitToDisplay();
    UiSetChosenScale(screenshot_mode ? EnvFloat("HOD_UI_SCALE", SETTINGS_FULL_UI_SCALE) : SettingsUiScale());
    if (player_window && SettingsSwitchOn(SETTINGS_SWITCH_FULLSCREEN)) WindowSetFullscreen(true);
    SetExitKey(KEY_NULL);
    InitAudioDevice();
    if (screenshot_mode || EnvFlag("HOD_MUTE")) SetMasterVolume(0.0f);
    WindowSetFrameRateLimit(screenshot_mode ? SETTINGS_DEFAULT_FRAME_RATE : SettingsFrameRateLimit());
    ClientInstallConfirmLaunch();

    if (!screenshot_mode) ClientUpdateCheckStart(BackendUrlOverride() ? BackendUrlOverride() : BackendDefaultUrl());
    if (ContentScreenRun()) RunSelectedMode();

    if (player_window && WindowFullscreen() != SettingsSwitchOn(SETTINGS_SWITCH_FULLSCREEN))
        SettingsSetSwitch(SETTINGS_SWITCH_FULLSCREEN, WindowFullscreen());
    SettingsSaveAdjustments();
    CloseAudioDevice();
    CloseWindow();
    ClientInstallRestart();
    return 0;
}
