#define MUSIC_RETURN_DELAY_SECONDS 5.0f
#define MUSIC_FADE_OUT_SECONDS 1.0f
#define MUSIC_AMBIENCE_VOLUME 0.5f
#define MUSIC_NO_TRACK (-1)

typedef enum { MUSIC_MODE_NONE, MUSIC_MODE_MENUS, MUSIC_MODE_PACK_OPENING, MUSIC_MODE_BATTLE } MusicMode;

typedef struct {
    MusicMode mode;
    int track;
    float level;
    float delay;
} MusicPlayer;

static Music MusicModeAmbience(MusicMode mode) {
    if (mode == MUSIC_MODE_MENUS) return GuiMusic(MUS_AMBIENCE_WIND);
    if (mode == MUSIC_MODE_PACK_OPENING) return GuiMusic(MUS_AMBIENCE_FIRE);
    return (Music){0};
}

static void MusicPlayerUpdateAmbience(MusicMode mode) {
    Music ambience = MusicModeAmbience(mode);
    if (!IsMusicValid(ambience)) return;
    if (!IsMusicStreamPlaying(ambience)) PlayMusicStream(ambience);
    SetMusicVolume(ambience, MUSIC_AMBIENCE_VOLUME * AudioSoundGain());
    UpdateMusicStream(ambience);
}

static void MusicPlayerPlayNext(MusicPlayer *mp) {
    int next = GetRandomValue(0, MUS_HOME_COUNT - 1);
    while (next == mp->track) next = GetRandomValue(0, MUS_HOME_COUNT - 1);
    mp->track = next;
    mp->level = 1.0f;
    PlayMusicStream(GuiMusic(mp->track));
}

static void MusicPlayerStopTrack(MusicPlayer *mp) {
    if (mp->track != MUSIC_NO_TRACK) StopMusicStream(GuiMusic(mp->track));
    mp->level = 0.0f;
}

static void MusicPlayerEnter(MusicPlayer *mp, MusicMode mode) {
    bool returning = mode == MUSIC_MODE_MENUS && mp->mode != MUSIC_MODE_NONE;
    StopMusicStream(MusicModeAmbience(mp->mode));
    if (mode != MUSIC_MODE_BATTLE) MusicPlayerStopTrack(mp);
    if (returning) GuiSoundPlay(SND_MUSIC_RETURN);
    mp->delay = returning ? MUSIC_RETURN_DELAY_SECONDS : 0.0f;
    mp->mode = mode;
}

static void MusicPlayerFadeOut(MusicPlayer *mp, float dt) {
    if (mp->level <= 0.0f) return;
    mp->level -= dt / MUSIC_FADE_OUT_SECONDS;
    if (mp->level <= 0.0f) MusicPlayerStopTrack(mp);
}

void MusicPlayerInitialize(MusicPlayer *mp) {
    *mp = (MusicPlayer){.track = MUSIC_NO_TRACK};
}

void MusicPlayerUpdate(MusicPlayer *mp, MusicMode mode, float dt) {
    if (mode != mp->mode) MusicPlayerEnter(mp, mode);
    MusicPlayerUpdateAmbience(mode);
    if (mode != MUSIC_MODE_MENUS) {
        MusicPlayerFadeOut(mp, dt);
    } else if (mp->delay > 0.0f) {
        mp->delay -= dt;
    } else if (mp->level <= 0.0f || !IsMusicStreamPlaying(GuiMusic(mp->track))) {
        MusicPlayerPlayNext(mp);
    }
    if (mp->level > 0.0f) AudioUpdateMusic(GuiMusic(mp->track), mp->level);
}
