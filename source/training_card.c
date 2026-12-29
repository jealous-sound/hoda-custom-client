#define TRAINING_STEP_TIME 2.0f
#define TRAINING_BAR_DELAY 0.5f
#define TRAINING_PULSE_LEG_TIME 0.5f
#define TRAINING_EASE_BACK_OVERSHOOT 1.70158f

typedef struct {
    int level;
    int power;
    int health;
    int crit;
    float xp_frac;
} TrainingStats;

typedef struct {
    HeroCard card;
    TrainingStats before, after;
    float time;
} TrainingCard;

static float TrainingEaseInQuad(float t) {
    return t * t;
}

static float TrainingEaseInBack(float t) {
    return t * t * ((TRAINING_EASE_BACK_OVERSHOOT + 1.0f) * t - TRAINING_EASE_BACK_OVERSHOOT);
}

static float TrainingPulse(float time) {
    if (time < TRAINING_PULSE_LEG_TIME) return TrainingEaseInBack(time / TRAINING_PULSE_LEG_TIME);
    float back = time / TRAINING_PULSE_LEG_TIME - 1.0f;
    return back < 1.0f ? 1.0f - TrainingEaseInBack(back) : 0.0f;
}

static int TrainingLevelsGained(const TrainingCard *t) {
    return t->after.level > t->before.level ? t->after.level - t->before.level : 0;
}

static int TrainingStepAt(const TrainingCard *t) {
    int step = (int)(t->time / TRAINING_STEP_TIME), last = TrainingLevelsGained(t);
    return step < last ? step : last;
}

static int TrainingStatAtStep(int before, int after, int step, int levels) {
    return levels > 0 ? before + (int)lroundf((float)step / (float)levels * (float)(after - before)) : before;
}

static float TrainingBarAtStep(const TrainingCard *t, int step, float step_time) {
    float delay = step > 0 ? TRAINING_BAR_DELAY : 0.0f;
    float from = step > 0 ? 0.0f : t->before.xp_frac;
    float to = step < TrainingLevelsGained(t) ? 1.0f : t->after.xp_frac;
    float moved = Clamp((step_time - delay) / (TRAINING_STEP_TIME - delay), 0.0f, 1.0f);
    return Lerp(from, to, TrainingEaseInQuad(moved));
}

static void TrainingCardRefresh(TrainingCard *t) {
    int levels = TrainingLevelsGained(t), step = TrainingStepAt(t);
    float step_time = t->time - (float)step * TRAINING_STEP_TIME;
    t->card.level = t->before.level + step;
    t->card.power = TrainingStatAtStep(t->before.power, t->after.power, step, levels);
    t->card.health = TrainingStatAtStep(t->before.health, t->after.health, step, levels);
    t->card.crit = t->after.crit;
    t->card.xp_frac = step > 0 ? 0.0f : t->before.xp_frac;
    t->card.training = (HeroCardTraining){
        .shown = true,
        .levelled = levels > 0,
        .gained_frac = TrainingBarAtStep(t, step, step_time),
        .level_pulse = step > 0 ? TrainingPulse(step_time) : 0.0f,
        .crit_pulse = t->after.crit > t->before.crit ? TrainingPulse(t->time) : 0.0f,
    };
}

static TrainingStats TrainingStatsOf(const HeroCard *card) {
    return (TrainingStats){
        .level = card->level,
        .power = card->power,
        .health = card->health,
        .crit = card->crit,
        .xp_frac = card->xp_frac,
    };
}

void TrainingCardStart(TrainingCard *t, const Character *before, const HeroCard *after) {
    HeroCard old = {0};
    HeroCardBuild(&old, before);
    t->card = *after;
    t->before = TrainingStatsOf(&old);
    t->after = TrainingStatsOf(after);
    t->time = 0.0f;
    TrainingCardRefresh(t);
}

void TrainingCardAdvance(TrainingCard *t, Tier reached, float dt) {
    t->time += dt;
    TrainingCardRefresh(t);
    t->card.name = CharacterTierName(t->card.ch, reached);
}
