#define main hod_game_main
#include "../source/main.c"
#undef main

#include <assert.h>

#include "squad_meta.h"

static HomeSquadUnit PooledTestUnit(const char *path) {
    HomeSquadUnit unit = {.active = true, .phase = 7, .frame_time = 3.0f};
    StrCopy(unit.path, sizeof(unit.path), path);
    return unit;
}

static void TestUnitPoolReusesReleasedUnits(void) {
    HomeSquadUnit unit = PooledTestUnit("a.glb");
    HomeSquadUnitDestroy(&unit);
    assert(!unit.active);
    assert(unit_pool_count == 1);

    HomeSquadUnit taken = {0};
    assert(!UnitPoolTake(&taken, "b.glb"));
    assert(UnitPoolTake(&taken, "a.glb"));
    assert(taken.active && taken.phase == 7 && taken.frame_time == 3.0f);
    assert(unit_pool_count == 0);
    assert(!UnitPoolTake(&taken, "a.glb"));

    HomeSquadUnit first = PooledTestUnit("first.glb");
    UnitPoolPut(&first);
    for (int i = 1; i < UNIT_POOL_CAPACITY; i++) {
        HomeSquadUnit filler = PooledTestUnit(TextFormat("filler%d.glb", i));
        UnitPoolPut(&filler);
    }
    assert(unit_pool_count == UNIT_POOL_CAPACITY);
    HomeSquadUnit newest = PooledTestUnit("newest.glb");
    UnitPoolPut(&newest);
    assert(unit_pool_count == UNIT_POOL_CAPACITY);
    assert(!UnitPoolTake(&taken, "first.glb"));
    assert(UnitPoolTake(&taken, "filler1.glb"));
    assert(UnitPoolTake(&taken, "newest.glb"));
    UnitPoolClear();
    assert(unit_pool_count == 0);
}

static void TestWispIdleDriftsLikeTheOriginalFx(void) {
    assert(WispDriftProgress(0.0f) == 0.0f);
    assert(fabsf(WispDriftProgress(0.25f) - 0.15625f) < 1e-5f);
    assert(fabsf(WispDriftProgress(0.5f) - 0.5f) < 1e-5f);
    assert(fabsf(WispDriftProgress(1.0f) - 1.0f) < 1e-5f);
    assert(fabsf(WispDriftProgress(1.75f) - 0.15625f) < 1e-5f);

    Quaternion chest_rest = QuaternionNormalize((Quaternion){0.4669f, 0.5310f, 0.4669f, 0.5310f});
    Vector3 reach = WispDriftReach(chest_rest);
    assert(Vector3Distance(reach, (Vector3){0.2f, -0.1856f, 0.1248f}) < 1e-3f);

    HomeSquadUnit wisp = {.active = true, .wisp_fx = "fx_wispchar_t1_pre", .wisp_bone = -1, .wisp_drift_reach = reach};
    wisp.xform = MatrixMultiply(
        MatrixMultiply(MatrixScale(2.0f, 2.0f, 2.0f), MatrixRotateY(PI / 2.0f)), MatrixTranslate(10.0f, 0.0f, 0.0f)
    );
    Vector3 rest = HomeSquadWispPosition(&wisp);
    HomeSquadUnitUpdate(&wisp, 1.0f);
    Vector3 turned_reach =
        Vector3RotateByQuaternion(reach, QuaternionFromAxisAngle((Vector3){0.0f, 1.0f, 0.0f}, PI / 2.0f));
    assert(Vector3Distance(Vector3Subtract(HomeSquadWispPosition(&wisp), rest), turned_reach) < 1e-4f);
    HomeSquadUnitUpdate(&wisp, 1.0f);
    assert(Vector3Distance(HomeSquadWispPosition(&wisp), rest) < 1e-4f);
}

static void TestCharacter(
    Character *ch, Ability *ability, const char *id, const char *key, TargetPattern target, int power, int health
) {
    memset(ch, 0, sizeof(*ch));
    memset(ability, 0, sizeof(*ability));
    StrCopy(ch->id, sizeof(ch->id), id);
    StrCopy(ability->key, sizeof(ability->key), key);
    ability->target = target;
    ch->ability = ability;
    ch->tier = TIER_I;
    ch->level = 1;
    ch->speed = SPEED_NORMAL;
    ch->stats[TIER_I].base_power = power;
    ch->stats[TIER_I].base_health = health;
}

static void SimUnitInitWithAura(BattleSim *s, int side, int slot, const Character *ch) {
    SimUnitsInit(s->units, side, slot, ch, NULL);
}

static void SimUnitInit(BattleSim *s, int side, int slot, const Character *ch) {
    SimUnitInitWithAura(s, side, slot, ch);
    s->units[side * SQUAD_SLOT_COUNT + slot].aura = NULL;
}

static void SimApplyBattleStartPassives(BattleSim *s) {
    SimUnitsBattleStartPassives(s->units, NULL);
}

static void SimApplyFormationBonus(BattleSim *s, int side) {
    SimUnitsFormationBonus(s->units, side, &s->formation_faction[side], &s->formation_bonus_pct[side], NULL);
}

static void TestSquadSlotReferenceLayout(void) {
    const int expected_position[SQUAD_SLOT_COUNT] = {2, 0, 3, 1, -1};
    const int expected_x[SQUAD_SLOT_COUNT] = {1, 0, 1, 0, -1};
    const int expected_y[SQUAD_SLOT_COUNT] = {0, 0, 1, 1, -1};
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        assert(SquadSlotReferencePosition(slot) == expected_position[slot]);
        assert(SquadSlotReferenceX(slot) == expected_x[slot]);
        assert(SquadSlotReferenceY(slot) == expected_y[slot]);
        assert(SquadSlotIsFront(slot) == (slot == 1 || slot == 3));
        assert(SquadSlotIsBack(slot) == (slot == 0 || slot == 2));
    }
    assert(SquadSlotReferencePosition(-1) == -1);
    assert(SquadSlotReferenceX(SQUAD_SLOT_COUNT) == -1);
    assert(SquadSlotReferenceY(SQUAD_SLOT_COUNT) == -1);
    assert(!SquadSlotIsFront(-1) && !SquadSlotIsBack(-1));
    assert(!SquadSlotIsFront(SQUAD_SLOT_COUNT) && !SquadSlotIsBack(SQUAD_SLOT_COUNT));
}

static void TestBattleRowBonuses(void) {
    BattleSim s = {0};
    Character characters[SQUAD_SLOT_COUNT];
    Ability abilities[SQUAD_SLOT_COUNT];
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        TestCharacter(&characters[slot], &abilities[slot], "row_bonus", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 1001);
        characters[slot].giant = slot == SQUAD_SLOT_LARGE;
        SimUnitInit(&s, 0, slot, &characters[slot]);
    }

    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        const SimUnit *unit = &s.units[slot];
        int expected_health = SquadSlotIsFront(slot) ? 1502 : 1001;
        float expected_crit = SquadSlotIsBack(slot) ? 1.5f : 1.0f;
        assert(unit->max_health == expected_health);
        assert(unit->health == expected_health);
        assert(fabsf(unit->crit_pct - expected_crit) < 0.001f);
    }
}

static void TestHeroRowBonusReferencePresentation(void) {
    const int front_slots[] = {1, 3};
    const int back_slots[] = {0, 2};
    for (int i = 0; i < 2; i++) {
        HeroRowBonusSpec front = HeroRowBonusForSlot(front_slots[i]);
        assert(front.effect == HFX_HEAL);
        assert(strcmp(front.vfx_name, "vfx.fx_heal_pre") == 0);
        assert(front.texture == GUI_HEROES_ROW_HEALTH && front.percent == 50);

        HeroRowBonusSpec back = HeroRowBonusForSlot(back_slots[i]);
        assert(back.effect == HFX_CRIT);
        assert(strcmp(back.vfx_name, "vfx.fx_crit_pre") == 0);
        assert(back.texture == GUI_HEROES_ROW_CRIT && back.percent == 50);
    }
    HeroRowBonusSpec none = HeroRowBonusForSlot(SQUAD_SLOT_LARGE);
    assert(none.effect == HFX_NONE && none.vfx_name == NULL && none.texture == GUI_COUNT && none.percent == 0);

    static const char *const health_ref = CACHE_RESOURCE("tex.rowbonus_front_health");
    static const char *const crit_ref = CACHE_RESOURCE("tex.rowbonus_back_critchance");
    assert(strcmp(gui_paths[GUI_HEROES_ROW_HEALTH], health_ref) == 0);
    assert(strcmp(gui_paths[GUI_HEROES_ROW_CRIT], crit_ref) == 0);
    assert(ResourceExists(health_ref) && ResourceExists(crit_ref));
    Image health = ResourceLoadImage(health_ref), crit = ResourceLoadImage(crit_ref);
    assert(health.data && health.width == 512 && health.height == 512);
    assert(crit.data && crit.width == 512 && crit.height == 512);
    UnloadImage(health);
    UnloadImage(crit);

    assert(HERO_ROW_BONUS_MOVE_TIME == 0.5f);
    assert(HERO_ROW_BONUS_DISPLAY_TIME == 2.0f);
    assert(HERO_ROW_BONUS_FADE_TIME == 0.375f);
    assert(HeroRowBonusAlphaAt(0.0f) == 0.0f);
    assert(HeroRowBonusAlphaAt(0.25f) > 0.0f && HeroRowBonusAlphaAt(0.25f) < 1.0f);
    assert(HeroRowBonusAlphaAt(0.5f) == 1.0f);
    assert(HeroRowBonusAlphaAt(2.0f) == 1.0f);
    assert(HeroRowBonusAlphaAt(2.1875f) > 0.0f && HeroRowBonusAlphaAt(2.1875f) < 1.0f);
    assert(HeroRowBonusAlphaAt(2.375f) == 0.0f);
    const HeroFxHermiteKey reference_curve[] = {{0, 1, 0, 0}, {1, 0, -2, -2}};
    assert(fabsf(HeroFxHermiteCurve(reference_curve, 2, 0.25f) - 0.9375f) < 0.000001f);
    assert(fabsf(HeroFxHermiteCurve(reference_curve, 2, 0.5f) - 0.75f) < 0.000001f);
    Rectangle start = HeroRowBonusRectAt(0.0f, 1280.0f, 720.0f);
    Rectangle target = HeroRowBonusRectAt(0.5f, 1280.0f, 720.0f);
    assert(start.y > target.y && target.y == 73.0f);
    assert(target.width == 404.0f && target.height == 202.0f);

    HeroesBackground scene = {0};
    HeroRowBonusStart(&scene, 1);
    assert(scene.fx_effect == HFX_HEAL && scene.row_bonus_effect == HFX_HEAL);
    assert(Vector3Distance(scene.fx_origin, HERO_FORMATION_SLOTS[1].pos) < 0.000001f);
    scene.fx[0].alive = true;
    HeroRowBonusStart(&scene, 0);
    assert(scene.fx_effect == HFX_CRIT && scene.row_bonus_effect == HFX_CRIT && !scene.fx[0].alive);
    assert(Vector3Distance(scene.fx_origin, HERO_FORMATION_SLOTS[0].pos) < 0.000001f);
    HeroRowBonusStart(&scene, SQUAD_SLOT_LARGE);
    assert(scene.fx_effect == HFX_NONE && scene.row_bonus_effect == HFX_NONE);
    HeroRowBonusStart(&scene, 1);
    HeroesBackgroundClearRowBonus(&scene);
    assert(scene.fx_effect == HFX_NONE && scene.row_bonus_effect == HFX_NONE && scene.row_bonus_time == 0.0f);

    HeroFxStart(&scene, HFX_HEAL, (Vector3){0});
    HeroFxUpdate(&scene, 0.01f);
    int heal_dots = 0;
    for (int i = 0; i < HERO_FX_MAX; i++) heal_dots += scene.fx[i].alive && scene.fx[i].kind == HFXP_HEAL_DOT;
    assert(heal_dots == 6);

    HeroFxStart(&scene, HFX_CRIT, (Vector3){0});
    HeroFxUpdate(&scene, 0.001f);
    int smoke = 0;
    for (int i = 0; i < HERO_FX_MAX; i++) {
        if (!scene.fx[i].alive || scene.fx[i].kind != HFXP_CRIT_SMOKE) continue;
        assert(scene.fx[i].frame == 1 || scene.fx[i].frame == 3);
        smoke++;
    }
    assert(smoke == 8);

    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
    assert(strcmp(LocGet("SQUAD_ROW_BONUS"), "Бонус шеренги!") == 0);
    LocUnload();
}

static int RecordedPowerDelta(const BattleSim *s, int unit) {
    int total = 0;
    for (int i = 0; i < s->action_count; i++)
        for (int t = 0; t < s->actions[i].target_count; t++)
            if (s->actions[i].targets[t].unit == unit) total += s->actions[i].targets[t].power_delta;
    return total;
}

static void TestFormationBonusMetadata(void) {
    BattleSim s = {0};
    Character units[10];
    Ability abilities[10];
    const Rarity rarity[4] = {RARITY_COMMON, RARITY_UNCOMMON, RARITY_RARE, RARITY_EPIC};
    for (int side = 0; side < 2; side++) {
        for (int slot = 0; slot < 4; slot++) {
            int i = side * 5 + slot;
            TestCharacter(&units[i], &abilities[i], "formation", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 1000);
            units[i].rarity = side == 0 ? rarity[slot] : RARITY_LEGENDARY;
            units[i].faction = side == 0 ? FACTION_WHITE : FACTION_BLACK;
            SimUnitInit(&s, side, slot, &units[i]);
        }
        int i = side * 5 + 4;
        TestCharacter(&units[i], &abilities[i], "giant", "ABILITY_DAMAGE_ONE", TARGET_ONE, 500, 5000);
        units[i].rarity = RARITY_LEGENDARY;
        units[i].giant = true;
        units[i].faction = FACTION_LARGE;
        SimUnitInit(&s, side, 4, &units[i]);
        SimApplyFormationBonus(&s, side);
    }

    assert(s.formation_faction[0] == 2u);
    assert(fabsf(s.formation_bonus_pct[0] - 10.0f) < 0.001f);
    assert(s.units[0].power == 110 && s.units[3].power == 110);
    assert(s.units[4].power == 500);

    assert(s.formation_faction[1] == 1u);
    assert(fabsf(s.formation_bonus_pct[1] - 20.0f) < 0.001f);
    assert(s.units[SQUAD_SLOT_COUNT].power == 120);

    BattlePlay bp = {.sim = s};
    static const BattleRoster no_runes = {0};
    BpBuildIntroEvents(&bp, &no_runes);
    assert(bp.intro_event_count == 2);
    assert(bp.intro_events[0].side == 0 && bp.intro_events[0].affected_slots == 0x0fu);
    assert(strcmp(BpFactionFx(bp.intro_events[0].faction), "fx_eff_faction_charge_pre") == 0);
    assert(bp.intro_events[1].side == 1 && bp.intro_events[1].affected_slots == 0x0fu);

    bp.sim.formation_bonus_pct[0] = 0.0f;
    bp.sim.formation_bonus_pct[1] = 0.0f;
    BpBuildIntroEvents(&bp, &no_runes);
    assert(bp.intro_event_count == 0 && bp.intro_event == -1);
}

static void TestFormationBonusRequiresSharedFaction(void) {
    BattleSim s = {0};
    Character units[4];
    Ability abilities[4];
    const Faction faction[4] = {FACTION_WHITE, FACTION_WHITE_RED, FACTION_WHITE_BLUE, FACTION_BLACK};
    for (int slot = 0; slot < 4; slot++) {
        TestCharacter(&units[slot], &abilities[slot], "formation", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 1000);
        units[slot].rarity = RARITY_LEGENDARY;
        units[slot].faction = faction[slot];
        SimUnitInit(&s, 0, slot, &units[slot]);
    }
    SimApplyFormationBonus(&s, 0);
    assert(s.formation_faction[0] == 0u && s.formation_bonus_pct[0] == 0.0f);
    for (int slot = 0; slot < 4; slot++) assert(s.units[slot].power == 100);
}

static void TestIntroQueueShowsBothFactionBonusesAfterBothSidesRunes(void) {
    BattlePlay bp = {0};
    Character characters[8] = {0};
    for (int side = 0; side < 2; side++) {
        for (int slot = 0; slot < 4; slot++) {
            SimUnit *unit = &bp.sim.units[side * SQUAD_SLOT_COUNT + slot];
            unit->present = true;
            unit->ch = &characters[side * 4 + slot];
        }
    }

    bp.sim.formation_faction[0] = 2u;
    bp.sim.formation_faction[1] = 1u;
    bp.sim.formation_bonus_pct[0] = 10.0f;
    bp.sim.formation_bonus_pct[1] = 20.0f;
    bp.sim.rune_defs[0] = 7;
    bp.sim.rune_def_count = 1;
    static const BattleRoster enemy = {.rune_defs = {3, 5}, .rune_def_count = 2};

    BpBuildIntroEvents(&bp, &enemy);

    assert(bp.intro_event_count == 5);
    assert(bp.intro_events[0].side == 0 && bp.intro_events[0].rune_def == 7);
    assert(bp.intro_events[1].side == 1 && bp.intro_events[1].rune_def == 3);
    assert(bp.intro_events[2].side == 1 && bp.intro_events[2].rune_def == 5);
    assert(bp.intro_events[3].side == 0 && bp.intro_events[3].faction == 2u && bp.intro_events[3].rune_def < 0);
    assert(bp.intro_events[4].side == 1 && bp.intro_events[4].faction == 1u && bp.intro_events[4].rune_def < 0);
}

static void TestProjectileTrailFollowsFlight(Battle *battle) {
    const Vector3 flight = {24, 0, 0};
    const FxEmitter *lance = &BattleFxFindPreset(battle, "vfx_sentinellance_pre")->em[1];
    assert(lance->count > 0 && lance->orient == 2 && !lance->follows_emitter);
    FxParticle lance_particle = {.em = lance};
    FxTrailParticleLaunch(&lance_particle, flight);
    assert(fabsf(lance_particle.vel.x - 168.0f) < 0.1f);

    const FxEmitter *bolt = &BattleFxFindPreset(battle, "fx_Duke_prjctl_pre")->em[1];
    assert(bolt->count > 0 && bolt->orient == 2 && bolt->follows_emitter);
    FxParticle bolt_particle = {.em = bolt};
    FxTrailParticleLaunch(&bolt_particle, flight);
    assert(bolt_particle.carried_vel.x == flight.x && bolt_particle.vel.x == 0.0f);

    battle->fxp_count = 2;
    battle->fxp[0] = (FxParticle){.serial = 7};
    battle->fxp[1] = (FxParticle){.serial = 8};
    BattleFxTrailEnd(battle, 7);
    assert(battle->fxp_count == 1 && battle->fxp[0].serial == 8);
    battle->fxp_count = 0;
}

static void TestBreathStartsAtTheJawBone(Battle *battle) {
    BattleWiresLoad(battle, "data/unit_vfx.json");
    const BattleVfxWire *dragon = BattleUnitWire(battle, "UNIT_HIGHDRAGON", TIER_IV);
    assert(dragon && strcmp(dragon->muzzle_bone, "HighDragon_Jaw") == 0);
    assert(Vector3Length(dragon->muzzle_offset) < 0.2f);
    const BattleVfxWire *storm = BattleUnitWire(battle, "UNIT_GAMORDANSTORMRIDER", TIER_III);
    assert(storm && storm->muzzle_bone[0] && Vector3Length(storm->muzzle_offset) < 1.0f);
    const BattleVfxWire *archer = BattleUnitWire(battle, "UNIT_SENTINELARCHER", TIER_IV);
    assert(archer && !archer->muzzle_bone[0]);

    BoneInfo bones[2] = {{.name = "Root"}, {.name = "HighDragon_Jaw"}};
    Transform pose[2] = {
        {.rotation = QuaternionIdentity()},
        {.translation = {1, 2, 3}, .rotation = QuaternionFromAxisAngle((Vector3){0, 1, 0}, PI / 2.0f)},
    };
    HomeSquadUnit unit = {
        .active = true,
        .pose_ready = true,
        .pose = pose,
        .pose_bone_count = 2,
        .model = {.bones = bones},
        .xform = MatrixTranslate(10, 0, 0),
    };
    Vector3 position, aim;
    assert(HomeSquadUnitBoneAnchor(&unit, "HighDragon_Jaw", (Vector3){0, 0, 1}, (Vector3){0, 0, 1}, &position, &aim));
    assert(Vector3Distance(position, (Vector3){12, 2, 3}) < 0.001f);
    assert(Vector3Distance(aim, (Vector3){13, 2, 3}) < 0.001f);
    assert(!HomeSquadUnitBoneAnchor(&unit, "Missing", Vector3Zero(), Vector3Zero(), &position, &aim));
}

static void TestFactionIntroAssetsAndText(void) {
    assert(BATTLE_UI_FACTION_INTRO_ICON == GUI_DETAILS_POWER);
    assert(ResourceExists(CACHE_RESOURCE("tex.Ico_Power")));
    assert(strcmp(gui_paths[GUI_DETAILS_POWER], CACHE_RESOURCE("tex.Ico_Power")) == 0);
    Battle *battle = calloc(1, sizeof(*battle));
    assert(battle != NULL);
    BattleFxRegistryLoad(battle, "data/fx_presets.json");
    static const char *const names[] = {
        "fx_eff_faction_charge_pre",
        "fx_eff_redfaction_charge_pre",
        "fx_eff_bluefaction_charge_pre",
        "fx_eff_blackfaction_charge_pre",
    };
    for (int i = 0; i < 4; i++) {
        const FxPreset *preset = BattleFxFindPreset(battle, names[i]);
        assert(preset && preset->em_count > 0 && preset->length >= 0.7f);
    }
    battle->rings[0][2].pos = (Vector3){1, 2, 3};
    BattleFxUnitBurst(battle, names[1], 0, 2, (Vector3){0, 0, 0});
    int instance = -1;
    for (int i = 0; i < FX_MAX_INSTANCES; i++)
        if (battle->fxi[i].alive) {
            instance = i;
            break;
        }
    assert(instance >= 0);
    assert(battle->fxi[instance].anchor == 2 && !battle->fxi[instance].loop);
    TestProjectileTrailFollowsFlight(battle);
    TestBreathStartsAtTheJawBone(battle);

    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
    BpIntroEvent event = {.value = 10.0f};
    char text[128];
    BattleUiIntroText(&event, text, sizeof(text));
    assert(strcmp(text, "Бонус за фракцию! +10 %") == 0);
    LocUnload();

    if (battle->fx_reg) MemFree(battle->fx_reg);
    if (battle->fx_alias) MemFree(battle->fx_alias);
    free(battle);
}

#define AOE_PLANE_MESH_WIDTH 0.05f
#define CHAR_BASE_MESH_WIDTH 1.6139f
#define FACTION_LOGO_TEXTURE "faction_white_icon"

static const FxEmitter *FactionLogoEmitter(const FxPreset *preset) {
    for (int i = 0; i < preset->em_count; i++)
        if (preset->em[i].tex && strstr(preset->em[i].tex, FACTION_LOGO_TEXTURE)) return &preset->em[i];
    return NULL;
}

static void TestDoubledRigScaleCoversEveryTierOfTheFamily(void) {
    static const char *const doubled[] = {
        "unit.em_mw_fenharel_t3_pre",
        "unit.em_mw_solas_t3_pre",
        "unit.hm_mw_rion_t2_pre",
        "unit.hm_tw_gurdharofsen_t3_pre",
        "unit.em_bw_sentinelarcher_t2_pre",
    };
    for (int i = 0; i < (int)(sizeof(doubled) / sizeof(doubled[0])); i++) {
        char base[128];
        HomeSquadBaseName(base, sizeof(base), doubled[i]);
        assert(UnitRigScaleDoubled(base));
        assert(UnitDisplayScale(doubled[i]) == UNIT_PREFAB_SCALE);
    }
    assert(!UnitRigScaleDoubled("em_mw_fenharelbanner_t3"));
    assert(!UnitRigScaleDoubled("c_architect_t2"));
}

static void TestFactionChargeLogoLiesOnItsBase(void) {
    Battle *battle = calloc(1, sizeof(*battle));
    assert(battle != NULL);
    BattleFxRegistryLoad(battle, "data/fx_presets.json");
    static const unsigned factions[] = {1u, 2u, 4u, 8u};
    float feet = BattleFeetY(1.0f);
    for (int i = 0; i < (int)(sizeof(factions) / sizeof(factions[0])); i++) {
        memset(battle->fxi, 0, sizeof(battle->fxi));
        battle->rings[1][3].pos = (Vector3){3, feet, 5};
        BpBurstFactionFx(battle, factions[i], 1, 3);
        const FxInstance *burst = NULL;
        for (int k = 0; k < FX_MAX_INSTANCES && !burst; k++)
            if (battle->fxi[k].alive) burst = &battle->fxi[k];
        assert(burst != NULL && burst->anchor == SQUAD_SLOT_COUNT + 3);
        const FxEmitter *logo = FactionLogoEmitter(burst->pre);
        assert(logo != NULL && logo->orient == 1);
        assert(fabsf(logo->render_scale - AOE_PLANE_MESH_WIDTH) < 0.0001f);
        assert(logo->size0 * logo->render_scale < CHAR_BASE_MESH_WIDTH);
        float logo_y = burst->pos.y + burst->offset.y + logo->offset.y;
        assert(logo_y >= feet && logo_y - feet < HOME_PAD_HALF_THICK);
    }
    if (battle->fx_reg) MemFree(battle->fx_reg);
    if (battle->fx_alias) MemFree(battle->fx_alias);
    free(battle);
}

static void TestPowerDrain(void) {
    BattleSim s = {.rng = 7};
    Character actor, enemy_a, enemy_b;
    Ability actor_ability, enemy_a_ability, enemy_b_ability;
    TestCharacter(&actor, &actor_ability, "actor", "attack_all_drain65_crit7", TARGET_ALL, 200, 10000);
    TestCharacter(&enemy_a, &enemy_a_ability, "enemy-a", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy_b, &enemy_b_ability, "enemy-b", "ABILITY_DAMAGE_ONE", TARGET_ONE, 300, 10000);
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 1, 0, &enemy_a);
    SimUnitInit(&s, 1, 1, &enemy_b);

    const AbilityRecipe *recipe = SimRecipe(&actor);
    SimAttack(&s, 0, recipe, &recipe->hit, true, true);

    assert(s.units[SQUAD_SLOT_COUNT].power == 0);
    assert(s.units[SQUAD_SLOT_COUNT + 1].power == 170);
    assert(RecordedPowerDelta(&s, SQUAD_SLOT_COUNT) == -100);
    assert(RecordedPowerDelta(&s, SQUAD_SLOT_COUNT + 1) == -130);
}

static void TestAHealOnAHugeHealthPoolStopsAtTheMaximum(void) {
    BattleSim s = {.rng = 7};
    Character boss;
    Ability boss_ability;
    TestCharacter(&boss, &boss_ability, "boss", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 1, 0, &boss);
    SimUnit *unit = &s.units[SQUAD_SLOT_COUNT];
    unit->max_health = INT_MAX - 5;
    unit->health = INT_MAX - 50;
    BattleSimAction *action = SimEmit(&s, SQUAD_SLOT_COUNT);
    SimApplyTarget(&s, action, &(BattleSimTarget){.unit = SQUAD_SLOT_COUNT, .health_delta = 1000000});
    assert(unit->alive && unit->health == INT_MAX - 5);
    unit->health = 10;
    SimApplyTarget(
        &s,
        action,
        &(BattleSimTarget){.unit = SQUAD_SLOT_COUNT, .health_delta = INT_MIN + 1, .health_faction_delta = -100}
    );
    assert(!unit->alive && unit->health == 0);
}

static void TestAllyPowerGain(void) {
    BattleSim s = {.rng = 11};
    Character actor, ally_a, ally_b, enemy;
    Ability actor_ability, ally_a_ability, ally_b_ability, enemy_ability;
    TestCharacter(&actor, &actor_ability, "actor", "attack_all_slow_allypowergain20", TARGET_ALL, 200, 10000);
    TestCharacter(&ally_a, &ally_a_ability, "ally-a", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&ally_b, &ally_b_ability, "ally-b", "ABILITY_DAMAGE_ONE", TARGET_ONE, 150, 10000);
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 0, 1, &ally_a);
    SimUnitInit(&s, 0, 2, &ally_b);
    SimUnitInit(&s, 1, 0, &enemy);
    s.units[2].curse_power = true;

    const AbilityRecipe *recipe = SimRecipe(&actor);
    SimAttack(&s, 0, recipe, &recipe->hit, true, true);

    assert(s.units[0].power == 200);
    assert(s.units[1].power == 120);
    assert(s.units[2].power == 150);
    assert(RecordedPowerDelta(&s, 1) == 20);
    assert(RecordedPowerDelta(&s, 2) == 0);
}

static void TestAllySlow(void) {
    BattleSim s = {.rng = 12};
    Character actor, ally, enemy;
    Ability actor_ability, ally_ability, enemy_ability;
    TestCharacter(&actor, &actor_ability, "actor", "attack_column_slow_all_slow_ally", TARGET_COLUMN, 200, 10000);
    TestCharacter(&ally, &ally_ability, "ally", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 0, 1, &ally);
    SimUnitInit(&s, 1, 0, &enemy);

    const AbilityRecipe *recipe = SimRecipe(&actor);
    SimAttack(&s, 0, recipe, &recipe->hit, true, true);

    assert(s.units[0].cur_initiative == 0);
    assert(s.units[1].cur_initiative == -50);
    assert(s.action_count == 2);
    assert(s.actions[1].target_count == 1);
    assert(s.actions[1].targets[0].initiative_delta == -50);
}

static void TestAllyCritGain(void) {
    BattleSim s = {.rng = 14};
    Character actor, ally, enemy;
    Ability actor_ability, ally_ability, enemy_ability;
    TestCharacter(
        &actor,
        &actor_ability,
        "UNIT_MOTHERGISELLE",
        "ability_heal_allies_crit_boost_allies5_no_attack",
        TARGET_ALL,
        200,
        10000
    );
    TestCharacter(&ally, &ally_ability, "ally", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    actor_ability.mechanics = ABILITY_ATTACK_NONE | ABILITY_HEAL_ALLIES | ABILITY_GAIN_CRIT_ALLIES;
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 0, 1, &ally);
    SimUnitInit(&s, 1, 0, &enemy);

    SimTakeTurn(&s, 0);

    assert(fabsf(s.units[0].crit_pct - 1.5f) < 0.001f);
    assert(fabsf(s.units[1].crit_pct - 6.0f) < 0.001f);
    assert(s.action_count == 1 && s.actions[0].target_count == 1);
    assert(fabsf(s.actions[0].targets[0].crit_delta - 5.0f) < 0.001f);
}

static void TestSlowCarriesIntoNextRound(void) {
    BattleSim s = {.rng = 12};
    Character slowed, enemy;
    Ability slowed_ability, enemy_ability;
    TestCharacter(&slowed, &slowed_ability, "slowed", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &slowed);
    SimUnitInit(&s, 1, 0, &enemy);

    s.units[0].cur_initiative = -50;
    SimTakeTurn(&s, 0);
    assert(s.units[0].cur_initiative == -50);

    s.units[0].stunned = true;
    SimTakeTurn(&s, 0);
    assert(s.units[0].cur_initiative == -50);

    int order[SIM_UNIT_COUNT];
    assert(SimRollRoundOrder(&s, order) == 2);
    assert(order[0] == SQUAD_SLOT_COUNT && order[1] == 0);
    assert(s.units[0].cur_initiative == 0);
}

static void TestTwoRoundCurse(void) {
    BattleSim s = {.rng = 16};
    Character actor, enemy;
    Ability actor_ability, enemy_ability;
    TestCharacter(
        &actor,
        &actor_ability,
        "UNIT_XENONTHEANTIQUARIAN",
        "heals_and_powergains_allies_15_and_curses_enemies_2_rounds_no_attack",
        TARGET_ALL,
        200,
        10000
    );
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 1, 0, &enemy);

    const AbilityRecipe *recipe = SimRecipe(&actor);
    AttackRecipe hit = recipe->hit;
    hit.status_only = true;
    SimAttack(&s, 0, recipe, &hit, true, false);
    int target = SQUAD_SLOT_COUNT;
    assert(s.units[target].curse_power && s.units[target].curse_health);
    assert(s.units[target].curse_power_turns == 2 && s.units[target].curse_health_turns == 2);

    SimExpireAilments(&s, target, false);
    assert(s.units[target].curse_power && s.units[target].curse_health);
    assert(s.units[target].curse_power_turns == 1 && s.units[target].curse_health_turns == 1);

    SimExpireAilments(&s, target, false);
    assert(!s.units[target].curse_power && !s.units[target].curse_health);
    assert(
        (s.actions[s.action_count - 1].ailments & (AIL_UNCURSE_POWER | AIL_UNCURSE_HEALTH)) ==
        (AIL_UNCURSE_POWER | AIL_UNCURSE_HEALTH)
    );
}

static void TestBackRowCurse(void) {
    BattleSim s = {.rng = 18};
    Character actor, enemies[4];
    Ability actor_ability, enemy_abilities[4];
    TestCharacter(
        &actor,
        &actor_ability,
        "UNIT_FERELDENBANNER",
        "slows_all_curse_power_backrow_stun_column",
        TARGET_ALL,
        200,
        10000
    );
    SimUnitInit(&s, 0, 0, &actor);
    for (int slot = 0; slot < 4; slot++) {
        TestCharacter(&enemies[slot], &enemy_abilities[slot], "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
        SimUnitInit(&s, 1, slot, &enemies[slot]);
    }

    const AbilityRecipe *recipe = SimRecipe(&actor);
    SimAttack(&s, 0, recipe, &recipe->effect, true, false);

    assert(s.units[SQUAD_SLOT_COUNT + 0].curse_power);
    assert(!s.units[SQUAD_SLOT_COUNT + 1].curse_power);
    assert(s.units[SQUAD_SLOT_COUNT + 2].curse_power);
    assert(!s.units[SQUAD_SLOT_COUNT + 3].curse_power);
}

static void TestFallbackSelfCosts(void) {
    BattleSim s = {.rng = 20};
    Character actor, enemy;
    Ability actor_ability, enemy_ability;
    TestCharacter(&actor, &actor_ability, "actor", "unknown_self_cost", TARGET_ONE, 200, 10000);
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    actor_ability.mechanics = ABILITY_ATTACK | ABILITY_DAMAGE_SELF | ABILITY_LOSE_POWER_SELF;
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 1, 0, &enemy);

    SimTakeTurn(&s, 0);

    assert(s.units[0].health == 9990);
    assert(s.units[0].power == 180);
}

static void TestCombinedAilments(void) {
    BattleSim s = {.rng = 13};
    Character actor, enemy;
    Ability actor_ability, enemy_ability;
    TestCharacter(&actor, &actor_ability, "actor", "test", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 1, 0, &enemy);
    AbilityRecipe recipe = {
        .key = "test",
        .hit = {.stun_pct = 100, .curse_power_pct = 100, .curse_health_pct = 100},
    };

    SimAttack(&s, 0, &recipe, &recipe.hit, true, true);

    const SimUnit *target = &s.units[SQUAD_SLOT_COUNT];
    assert(target->stunned && target->curse_power && target->curse_health);
    assert(s.action_count == 1);
    assert(
        (s.actions[0].ailments & (AIL_STUNNED | AIL_CURSE_POWER | AIL_CURSE_HEALTH)) ==
        (AIL_STUNNED | AIL_CURSE_POWER | AIL_CURSE_HEALTH)
    );
}

static void TestMarkLandsOnStruckTargets(void) {
    BattleSim s = {.rng = 23};
    Character actor, enemies[SQUAD_SLOT_COUNT];
    Ability actor_ability, enemy_abilities[SQUAD_SLOT_COUNT];
    TestCharacter(&actor, &actor_ability, "actor", "test_mark_row", TARGET_ROW, 200, 10000);
    SimUnitInit(&s, 0, 0, &actor);
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        TestCharacter(&enemies[slot], &enemy_abilities[slot], "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
        if (slot == SQUAD_SLOT_LARGE) enemies[slot].giant = true;
        SimUnitInit(&s, 1, slot, &enemies[slot]);
    }
    AbilityRecipe recipe = {.key = "test_mark_row", .hit = {.mark_pct = 20}};

    SimAttack(&s, 0, &recipe, &recipe.hit, true, true);

    bool struck[SQUAD_SLOT_COUNT] = {false};
    int struck_count = 0;
    for (int i = 0; i < s.action_count; i++)
        for (int t = 0; t < s.actions[i].target_count; t++)
            if (s.actions[i].targets[t].unit >= SQUAD_SLOT_COUNT)
                struck[s.actions[i].targets[t].unit - SQUAD_SLOT_COUNT] = true;
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        if (struck[slot]) struck_count++;
        assert(s.units[SQUAD_SLOT_COUNT + slot].marked == (struck[slot] ? 20 : 0));
    }
    assert(struck_count == 2);
    assert(s.units[SQUAD_SLOT_COUNT + SQUAD_SLOT_LARGE].marked == 0);

    BattleSim plain_sim = {.rng = 23};
    SimUnitInit(&plain_sim, 0, 0, &actor);
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) SimUnitInit(&plain_sim, 1, slot, &enemies[slot]);
    AbilityRecipe plain = {.key = "test_mark_row"};
    SimAttack(&plain_sim, 0, &plain, &plain.hit, true, true);
    assert(plain_sim.rng == s.rng);
    assert(plain_sim.action_count == s.action_count);
    for (int i = 0; i < s.action_count; i++) {
        assert(plain_sim.actions[i].target_count == s.actions[i].target_count);
        for (int t = 0; t < s.actions[i].target_count; t++)
            assert(plain_sim.actions[i].targets[t].health_delta == s.actions[i].targets[t].health_delta);
    }

    BattleSim f = {.rng = 29};
    Character follow_actor, follow_enemies[4];
    Ability follow_actor_ability, follow_enemy_abilities[4];
    TestCharacter(
        &follow_actor,
        &follow_actor_ability,
        "actor",
        "damage_all_drainpower_25_and_slow_50_followup_single_followup_mark",
        TARGET_ALL,
        200,
        10000
    );
    SimUnitInit(&f, 0, 0, &follow_actor);
    for (int slot = 0; slot < 4; slot++) {
        TestCharacter(
            &follow_enemies[slot], &follow_enemy_abilities[slot], "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000
        );
        SimUnitInit(&f, 1, slot, &follow_enemies[slot]);
    }
    const AbilityRecipe *r = SimRecipe(&follow_actor);
    AttackRecipe followup = SimFollowupAttack(r, 0);
    SimAttack(&f, 0, r, &followup, true, false);
    assert(f.action_count == 1 && f.actions[0].target_count == 1);
    int struck_unit = f.actions[0].targets[0].unit;
    for (int slot = 0; slot < 4; slot++) {
        int idx = SQUAD_SLOT_COUNT + slot;
        assert(f.units[idx].marked == (idx == struck_unit ? 30 : 0));
    }
}

static void TestSplitAilmentSwing(void) {
    BattleSim s = {.rng = 2};
    Character actor, enemies[4];
    Ability actor_ability, enemy_abilities[4];
    TestCharacter(&actor, &actor_ability, "actor", "test", TARGET_ALL, 100, 10000);
    SimUnitInit(&s, 0, 0, &actor);
    for (int i = 0; i < 4; i++) {
        TestCharacter(&enemies[i], &enemy_abilities[i], "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
        SimUnitInit(&s, 1, i, &enemies[i]);
    }
    AbilityRecipe recipe = {
        .key = "test",
        .hit = {.stun_pct = 50, .target = RECIPE_TARGET_ALL, .status_only = true},
    };

    SimAttack(&s, 0, &recipe, &recipe.hit, true, false);

    assert(s.action_count == 2);
    assert(!s.actions[0].same_swing && s.actions[1].same_swing);
    bool recorded[SIM_UNIT_COUNT] = {false};
    for (int i = 0; i < s.action_count; i++) {
        const BattleSimAction *a = &s.actions[i];
        assert(a->actor == 0 && !a->replay_attack);
        for (int t = 0; t < a->target_count; t++) {
            int unit = a->targets[t].unit;
            assert(!recorded[unit]);
            recorded[unit] = true;
            assert(s.units[unit].stunned == !!(a->ailments & AIL_STUNNED));
        }
    }

    int targets[SIM_MAX_TARGETS];
    int target_count = BpCollectSwingTargets(&s, 0, targets);
    assert(target_count == 4);
    bool collected[SIM_UNIT_COUNT] = {false};
    for (int i = 0; i < target_count; i++) {
        assert(!collected[targets[i]]);
        collected[targets[i]] = true;
    }
    for (int i = 0; i < 4; i++) {
        int unit = SQUAD_SLOT_COUNT + i;
        assert(recorded[unit] && collected[unit]);
    }

    for (int i = 0; i < s.action_count; i++) {
        s.actions[i].crit = true;
        for (int t = 0; t < s.actions[i].target_count; t++) {
            s.actions[i].targets[t].health_delta = -10;
            s.actions[i].targets[t].health_faction_delta = -2;
        }
    }
    BattlePlay bp = {.sim = s};
    BattleSummary summary;
    BattlePlaySummary(&bp, &summary);
    assert(summary.dmg[0] == 48);
    assert(summary.crits[0] == 1);
    assert(summary.fac_hits[0] == 1);
    assert(BattlePlayCriticalGold(&bp) == BP_CRIT_GOLD_REWARD);
}

static void TestCurseLastsThroughTurn(void) {
    BattleSim s = {.rng = 17};
    Character actor, enemy;
    Ability actor_ability, enemy_ability;
    TestCharacter(&actor, &actor_ability, "actor", "ABILITY_DAMAGE_ONE_INCREASE_POWER", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 1, 0, &enemy);
    s.units[0].curse_power = true;

    SimTakeTurn(&s, 0);

    assert(s.units[0].power == 100);
    assert(!s.units[0].curse_power);
    assert(s.actions[s.action_count - 1].ailments & AIL_UNCURSE_POWER);
}

static void TestNecromancerDorianCurse(void) {
    BattleSim s = {.rng = 23};
    Character dorian, enemy_a, enemy_b;
    Ability dorian_ability, enemy_a_ability, enemy_b_ability;
    TestCharacter(
        &dorian, &dorian_ability, "UNIT_NECROMANCERDORIAN", "damage_all_cursehealth_chance_stun", TARGET_ALL, 100, 10000
    );
    TestCharacter(&enemy_a, &enemy_a_ability, "enemy-a", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy_b, &enemy_b_ability, "enemy-b", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &dorian);
    SimUnitInit(&s, 1, 0, &enemy_a);
    SimUnitInit(&s, 1, 1, &enemy_b);

    const AbilityRecipe *recipe = SimRecipe(&dorian);
    SimAttack(&s, 0, recipe, &recipe->hit, true, true);

    assert(s.units[SQUAD_SLOT_COUNT].curse_health);
    assert(s.units[SQUAD_SLOT_COUNT + 1].curse_health);
    assert(s.actions[0].ailments & AIL_CURSE_HEALTH);
}

static void TestCurseFx(void) {
    static Battle b;
    memset(&b, 0, sizeof(b));

    const FxPreset *power = BattleFxFindPreset(&b, "fx_status_curse_power_pre");
    const FxPreset *health = BattleFxFindPreset(&b, "fx_status_curse_health_pre");
    assert(power && health);

    assert(strcmp(health->em[0].tex, CACHE_BUNDLE_RESOURCE("fx_status_burning_pre", "fire_u_02")) == 0);
    assert(health->em[0].cols == 0 && health->em[0].rows == 0);
    assert(strcmp(health->em[1].tex, CACHE_BUNDLE_RESOURCE("fx_status_burning_pre", "fx_flamefb01")) == 0);
    assert(health->em[1].cols == 4 && health->em[1].rows == 4);
    assert(fabsf(health->em[1].sheet_cycles - 2.0f) < 0.001f);
    assert(health->em[0].one_shot && health->em[1].one_shot);
    assert(power->em[0].one_shot && !power->em[1].one_shot);
    assert(health->em[0].box.z > health->em[0].box.x);
    assert(power->em[0].box.x > 0.6f && power->em[0].size_curve.count == 2);

    FxEmitter inert = {.life0 = 2.0f, .life1 = 2.0f};
    b.rings[0][0].pos = (Vector3){1, 2, 3};
    b.fxp[0] = (FxParticle){
        .em = &inert,
        .pre = health,
        .pos = {1.25f, 2.5f, 3.75f},
        .anchor_pos = {1, 2, 3},
        .life = 2.0f,
        .anchor = 0,
    };
    b.fxp_count = 1;
    b.rings[0][0].pos = (Vector3){2, 4, 6};
    BattleFxUpdate(&b, 0.1f);
    assert(fabsf(b.fxp[0].pos.x - 2.25f) < 0.001f);
    assert(fabsf(b.fxp[0].pos.y - 4.5f) < 0.001f);
    assert(fabsf(b.fxp[0].pos.z - 6.75f) < 0.001f);

    b.fxi[0] = (FxInstance){.pre = health, .alive = true, .loop = true, .anchor = 0, .aura_slot = FX_AURA_CURSE_HEALTH};
    b.fxp[0].pre = health;
    b.fxp[0].aura_slot = FX_AURA_CURSE_HEALTH;
    b.fxp[1] = (FxParticle){.pre = power, .anchor = 0, .aura_slot = FX_AURA_CURSE_POWER};
    b.fxp_count = 2;
    BattleFxStatusClear(&b, FX_AURA_CURSE_HEALTH, 0, 0);
    assert(!b.fxi[0].alive);
    assert(b.fxp_count == 1 && b.fxp[0].pre == power);
}

static void TestSlowFx(void) {
    static Battle b;
    memset(&b, 0, sizeof(b));

    const FxPreset *slow = BattleFxFindPreset(&b, "eff_initiativedown_pre");
    assert(slow && slow->em_count == 5);
    assert(fabsf(slow->length - 5.0f) < 0.001f);

    assert(slow->em[0].orient == 3);
    assert(slow->em[1].orient == 1);
    assert(slow->em[4].orient == 1);
    assert(slow->em[2].one_shot && slow->em[3].one_shot);
    assert(slow->em[0].prewarm && slow->em[0].sheet_cycles == 6.0f);
    assert(slow->em[1].max_screen_size == 0.5f && slow->em[1].size0 == 40.0f);
    assert(fabsf(slow->em[1].render_scale - 0.05f) < 0.001f);
    assert(fabsf(slow->em[1].size0 * slow->em[1].render_scale - 2.0f) < 0.001f);
    assert(slow->em[4].size0 == 50.0f && slow->em[4].size1 == 60.0f);
    assert(fabsf(slow->em[4].render_scale - 0.05f) < 0.001f);
    assert(fabsf(slow->em[4].size0 * slow->em[4].render_scale - 2.5f) < 0.001f);
    assert(fabsf(slow->em[4].size1 * slow->em[4].render_scale - 3.0f) < 0.001f);
    assert(slow->em[1].alpha_curve.count == 4 && slow->em[4].alpha_curve.count == 4);
    assert(slow->em[4].spin_curve.count == 2);

    Vector3 seam = FxCylinderRingPoint(1.0f, 0.0f, 0);
    Vector3 next = FxCylinderRingPoint(1.0f, 0.0f, 1);
    assert(fabsf(seam.x - 0.309017f) < 0.00001f && fabsf(seam.z - 0.951057f) < 0.00001f);
    assert(fabsf(next.x - 0.587785f) < 0.00001f && fabsf(next.z - 0.809017f) < 0.00001f);
    assert(fabsf(FX_CYLINDER_U[0] - 0.003064275f) < 0.0000001f);
    assert(fabsf(FX_CYLINDER_U[1] - 0.065215617f) < 0.0000001f);

    FxPreset warm = {
        .name = "test_slow_prewarm",
        .em_count = 1,
        .em = {
            {.prewarm = 1,
             .max_particles = 16,
             .rate = 4.0f,
             .duration = 0.6f,
             .period = 0.6f,
             .life0 = 1.0f,
             .life1 = 1.0f,
             .dir = {0, 1, 0}}
        },
    };
    static Battle warmed;
    memset(&warmed, 0, sizeof(warmed));
    warmed.fxi[0] = (FxInstance){.pre = &warm, .alive = true, .loop = true, .anchor = -1, .serial = 1};
    warmed.fxi[0].accum[0] = 1.0f;
    BattleFxUpdate(&warmed, 0.0f);
    assert(warmed.fxi[0].prewarm_done[0]);
    assert(warmed.fxp_count == 2);
    assert(warmed.fxp[0].age <= warm.em[0].duration && warmed.fxp[1].age <= warm.em[0].duration);
    assert(fabsf(warmed.fxi[0].accum[0] - 0.4f) < 0.001f);
    BattleFxUpdate(&warmed, 0.14f);
    assert(warmed.fxp_count == 2);
    BattleFxUpdate(&warmed, 0.02f);
    assert(warmed.fxp_count == 3);
}

static void TestStatusPrefabCabParameters(void) {
    static Battle b;
    memset(&b, 0, sizeof(b));
    const FxPreset *up = BattleFxFindPreset(&b, "vfx_powerup_pre");
    const FxPreset *down = BattleFxFindPreset(&b, "vfx_powerdown_pre");
    const FxPreset *stun = BattleFxFindPreset(&b, "vfx_stunned_pre");
    const FxPreset *heal = BattleFxFindPreset(&b, "fx_heal_pre");
    assert(up && down && stun && heal);

    assert(up->em_count == 2);
    assert(up->em[0].one_shot && up->em[1].one_shot);
    assert(fabsf(up->em[0].offset.y - 0.5904f) < 0.0001f);
    assert(fabsf(up->em[1].offset.y - 0.8225f) < 0.0001f);
    assert(fabsf(FxCurveSample(&up->em[0].size_curve, 0.4158f, 0) - 1.8464f) < 0.0001f);
    assert(up->em[1].color_curve.count == 2);

    assert(down->em_count == 3);
    assert(fabsf(down->em[0].offset.y - 1.0833f) < 0.0001f);
    assert(strcmp(down->em[2].tex, CACHE_BUNDLE_RESOURCE("shared_resourcecontainer", "vfx_lightning_2")) == 0);
    assert(down->em[2].cols == 2 && down->em[2].rows == 2 && !down->em[2].sheet_once);
    assert(down->em[0].alpha_curve.count == 2 && down->em[0].color_curve.count == 2);

    assert(stun->em_count == 2 && stun->em[0].prewarm && stun->em[1].prewarm);
    assert(stun->em[0].rate == 12 && stun->em[1].rate == 20);
    assert(fabsf(stun->em[0].offset.y - 2.0642f) < 0.0001f);
    assert(fabsf(stun->em[1].offset.y - 2.1716f) < 0.0001f);
    assert(stun->em[0].spin_bias_deg == -300.0f && stun->em[0].spin_deg == 0);
    assert(stun->em[0].alpha_curve.count == 4 && stun->em[0].color_curve.count == 3);
    assert(stun->em[1].alpha_curve.count == 4 && stun->em[1].color_curve.count == 2);

    assert(heal->em_count == 3);
    assert(strcmp(heal->em[1].tex, CACHE_BUNDLE_RESOURCE("shared_resourcecontainer", "chargespark")) == 0);
    assert(heal->em[0].additive && heal->em[0].orient == 1);
    assert(heal->em[1].max_particles == 60 && heal->em[2].orient == 1);
    assert(heal->em[0].alpha_curve.count == 2 && heal->em[0].alpha_curve.key[1][1] == 1);
    assert(heal->em[1].alpha_curve.count == 2 && heal->em[1].alpha_curve.key[1][1] == 1);
}

static void TestCriticalFxAndReward(void) {
    static Battle b;
    memset(&b, 0, sizeof(b));

    const FxPreset *crit = BattleFxFindPreset(&b, "fx_crit_pre");
    assert(crit && crit->em_count == 6);
    const FxEmitter *arc = &crit->em[0];
    assert(strcmp(arc->tex, CACHE_BUNDLE_RESOURCE("fx_crit_pre", "ARC_Strip003")) == 0);
    assert(arc->additive && arc->orient == 2 && arc->cols == 1 && arc->rows == 4);
    assert(arc->max_particles == 6 && fabsf(arc->rate - 30.0f) < 0.001f);
    assert(arc->birth_emitter[0] == 5 && arc->birth_emitter[1] == 6);
    assert(arc->dir.y == -1.0f && arc->size0 == 1.5f && arc->size1 == 2.0f);
    assert(fabsf(arc->stretch_length - 3.0f) < 0.001f);
    assert(fabsf(arc->offset.y - 0.894454f) < 0.000001f);
    assert(arc->alpha_curve.count == 8 && arc->color_curve.count == 2);

    const FxEmitter *glow = &crit->em[1];
    assert(glow->max_particles == 3 && glow->count == 1);
    assert(fabsf(glow->rate - 5.0f) < 0.001f && glow->rate_curve.count == 3);
    assert(fabsf(glow->life0 - 0.4f) < 0.001f && glow->size0 == 6.0f && glow->size1 == 10.0f);
    assert(glow->size_curve.count == 5 && glow->alpha_curve.count == 2 && glow->color_curve.count == 3);

    const FxEmitter *sparks = &crit->em[2];
    assert(sparks->orient == 2 && sparks->max_particles == 100 && sparks->count == 100);
    assert(fabsf(sparks->delay - 0.04f) < 0.001f && sparks->life0 == 0.3f && sparks->life1 == 0.8f);
    assert(sparks->speed0 == 10.0f && sparks->speed1 == 30.0f && sparks->gravity > 12.7f);
    assert(sparks->stretch_length == 0.0f && fabsf(sparks->stretch_velocity - 0.05f) < 0.001f);
    assert(fabsf(sparks->offset.y - 0.934932f) < 0.000001f);
    assert(sparks->alpha_curve.count == 4 && sparks->color_curve.count == 3);

    const FxEmitter *smoke = &crit->em[3];
    assert(smoke->max_particles == 8 && smoke->count == 8 && smoke->cols == 2 && smoke->rows == 2);
    assert(smoke->life0 == 0.7f && smoke->life1 == 1.2f && smoke->speed0 == 5.0f && smoke->speed1 == 10.0f);
    assert(fabsf(smoke->gravity + 2.943f) < 0.001f && smoke->size_curve.count == 5);
    assert(smoke->tint.r == 152 && smoke->tint.g == 182 && smoke->tint.b == 255 && smoke->tint.a == 209);

    const FxEmitter *arc_glow = &crit->em[4];
    assert(arc_glow->orient == 1 && arc_glow->max_particles == 4 && arc_glow->count == 0);
    assert(arc_glow->life0 == 0.12f && arc_glow->size0 == 4.0f && arc_glow->size1 == 5.0f);
    assert(arc_glow->color_curve.count == 5 && arc_glow->spin_bias_deg == 50.0f && arc_glow->spin_deg == 50.0f);

    const FxEmitter *radial = &crit->em[5];
    assert(radial->max_particles == 4 && radial->count == 0 && radial->life0 == 0.12f);
    assert(radial->size0 == 6.0f && radial->size1 == 8.0f && radial->size_curve.count == 9);
    assert(radial->color_curve.count == 5 && radial->rot_bias_deg == 180.0f && radial->rot_deg == 180.0f);

    FxPreset nested = {
        .name = "test_birth_subemitters",
        .em_count = 3,
        .em = {
            {.birth_emitter = {2, 3}, .life0 = 1, .life1 = 1, .dir = {0, 1, 0}, .offset = {0.2f, 0.3f, 0.4f}},
            {.max_particles = 4, .life0 = 0.12f, .life1 = 0.12f, .dir = {0, 1, 0}, .offset = {7, 8, 9}},
            {.max_particles = 4, .life0 = 0.12f, .life1 = 0.12f, .dir = {0, 1, 0}, .offset = {-7, -8, -9}},
        },
    };
    static Battle nested_battle;
    memset(&nested_battle, 0, sizeof(nested_battle));
    FxInstance nested_instance = {
        .pre = &nested, .anchor = -1, .serial = 77, .pos = {1, 2, 3}, .offset = {0.1f, 0.2f, 0.3f}
    };
    FxParticle *parent = FxEmitOne(&nested_battle, &nested_instance, &nested.em[0]);
    assert(parent && nested_battle.fxp_count == 3);
    assert(nested_battle.fxp[1].em == &nested.em[1] && nested_battle.fxp[2].em == &nested.em[2]);
    assert(Vector3Distance(nested_battle.fxp[1].pos, parent->pos) < 0.000001f);
    assert(Vector3Distance(nested_battle.fxp[2].pos, parent->pos) < 0.000001f);
    assert(FxEmitOne(&nested_battle, &nested_instance, &nested.em[0]));
    assert(nested_battle.fxp_count == 6);

    BattleSfx silent[2] = {0};
    StrCopy(silent[0].name, sizeof(silent[0].name), "vfx_critical_hit");
    StrCopy(silent[1].name, sizeof(silent[1].name), "gui_add_gold1");
    b.sfx = silent;
    b.sfx_count = b.sfx_capacity = 2;

    BattlePlay bp = {0};
    bp.units[1][0] = (BpUnit){.health = 100, .max_health = 100, .pos = {2.0f, 0.45f, 3.0f}};
    bp.units[1][1] = (BpUnit){.health = 100, .max_health = 100, .pos = {4.0f, 0.45f, 5.0f}};
    BattleSimAction action = {
        .actor = 0,
        .crit = true,
        .replay_attack = true,
        .target_count = 2,
        .targets = {
            {.unit = SQUAD_SLOT_COUNT, .health_delta = -10}, {.unit = SQUAD_SLOT_COUNT + 1, .health_delta = -10}
        },
    };
    BpApplyAction(&bp, &b, &action);

    int strike_count = 0;
    for (int i = 0; i < FX_MAX_INSTANCES; i++) {
        const FxInstance *ins = &b.fxi[i];
        if (!ins->alive || ins->pre != crit) continue;
        assert(ins->anchor == -1);
        Vector3 expected = bp.units[1][strike_count].pos;
        assert(Vector3Distance(ins->pos, expected) < 0.001f);
        strike_count++;
    }
    assert(strike_count == 2);
    assert(bp.message_count == 2);
    assert(bp.messages[0].order_key == BP_MSG_DAMAGE);
    assert(bp.messages[1].order_key == BP_MSG_CRIT_REWARD);
    assert(bp.messages[1].icon == GUI_MSG_CRIT_REWARD);
    assert(bp.messages[1].gold_reward == BP_CRIT_GOLD_REWARD);

    BpRevealMessageAt(&bp, &b, 1);
    BpRevealMessageAt(&bp, &b, 1);
    assert(bp.total_bonus_gold == BP_CRIT_GOLD_REWARD);
    assert(bp.messages[1].reward_applied);

    BattlePlay enemy_bp = {0};
    enemy_bp.units[0][0] = (BpUnit){.health = 100, .max_health = 100, .pos = {-2, 0.45f, -1}};
    BattleSimAction enemy_action = {
        .actor = SQUAD_SLOT_COUNT,
        .crit = true,
        .replay_attack = true,
        .target_count = 1,
        .targets = {{.unit = 0, .health_delta = -10}},
    };
    BpApplyAction(&enemy_bp, &b, &enemy_action);
    assert(enemy_bp.message_count == 1 && enemy_bp.messages[0].gold_reward == 0);
}

static void TestBattleMessageDictionary(void) {
    BattlePlay bp = {0};
    Color white = WHITE;
    assert(BpQueueMessage(&bp, BP_MSG_CURSE_HEALTH, 2, -1, "health curse", NULL, white, 1.0f));
    assert(BpQueueMessage(&bp, BP_MSG_DAMAGE, 2, -1, "first damage", NULL, white, 1.0f));
    assert(BpQueueMessage(&bp, BP_MSG_POWER_DOWN, 2, -1, "power down", NULL, white, 1.0f));
    assert(BpQueueMessage(&bp, BP_MSG_DAMAGE, 1, -1, "last damage", NULL, white, 1.7f));

    assert(bp.message_count == 3);
    assert(bp.messages[0].order_key == BP_MSG_DAMAGE);
    assert(bp.messages[1].order_key == BP_MSG_POWER_DOWN);
    assert(bp.messages[2].order_key == BP_MSG_CURSE_HEALTH);
    assert(strcmp(bp.messages[0].text, "last damage") == 0);
    assert(bp.messages[0].slot == 1 && fabsf(bp.messages[0].big - 1.7f) < 0.001f);

    for (int key = 20; bp.message_count < BP_MAX_MESSAGES; key++)
        assert(BpQueueMessage(&bp, key, 0, -1, "filler", NULL, white, 1.0f));
    assert(BpQueueMessage(&bp, BP_MSG_DAMAGE, 0, -1, "replacement", NULL, white, 1.0f));
    assert(strcmp(bp.messages[0].text, "replacement") == 0);
    assert(!BpQueueMessage(&bp, 1000, 0, -1, "overflow", NULL, white, 1.0f));
}

static void TestBattleRewardMessageTiming(void) {
    Rectangle actor = BattleUiCombatMessageRect(1280.0f, 0, 0.0f);
    Rectangle actor_raised = BattleUiCombatMessageRect(1280.0f, 0, 72.0f);
    assert(fabsf(actor.x - 424.0f) < 0.001f && fabsf(actor.y - 270.0f) < 0.001f);
    assert(fabsf(actor_raised.y - 198.0f) < 0.001f);

    Vector2 start = BattleUiRewardCoinStart(1280.0f);
    Vector2 wide_start = BattleUiRewardCoinStart(1600.0f);
    assert(fabsf(start.x - 642.0f) < 0.001f && fabsf(start.y - 258.75f) < 0.001f);
    assert(fabsf(wide_start.x - 762.0f) < 0.001f && fabsf(wide_start.y - 258.75f) < 0.001f);

    assert(fabsf(BP_REWARD_ANIM_TIME - 0.9f) < 0.001f);
    assert(BattleUiRewardCoinAlpha(0.0f) == 0.0f);
    assert(fabsf(BattleUiRewardCoinAlpha(0.075f) - 0.5f) < 0.001f);
    assert(BattleUiRewardCoinAlpha(0.15f) == 1.0f);
    assert(BattleUiRewardCoinAlpha(0.45f) == 1.0f);
    assert(fabsf(BattleUiRewardCoinAlpha(0.475f) - 0.5f) < 0.001f);
    assert(BattleUiRewardCoinAlpha(0.5f) == 0.0f);

    BattleSfx silent = {0};
    StrCopy(silent.name, sizeof(silent.name), "gui_add_gold1");
    Battle b = {.sfx = &silent, .sfx_count = 1, .sfx_capacity = 1};
    BattlePlay bp = {.message_count = 2};
    bp.messages[0].order_key = BP_MSG_DAMAGE;
    bp.messages[1] = (BpMessage){.order_key = BP_MSG_CRIT_REWARD, .gold_reward = BP_CRIT_GOLD_REWARD};
    BpRevealMessagesBetween(&bp, &b, 0.25f, BP_MESSAGE_TIME * 2.5f);
    assert(bp.total_bonus_gold == BP_CRIT_GOLD_REWARD);
    assert(bp.messages[1].reward_applied && bp.reward_anim_active);
    BpRevealMessagesBetween(&bp, &b, 0.0f, BP_MESSAGE_TIME * 3.0f);
    assert(bp.total_bonus_gold == BP_CRIT_GOLD_REWARD);

    BattlePlay timing = {
        .state = BP_INTRO,
        .slowmo = 0.5f,
        .speed_mult = 1.0f,
        .reward_anim_active = true,
    };
    BattlePlayUpdate(&timing, &b, 0.2f);
    assert(fabsf(timing.reward_anim_t - 0.1f) < 0.001f);
}

static void TestBattleCameraTransitions(void) {
    Battle b = {0};
    b.cam_matchmaking = (Camera3D){
        .position = {8, 7, 6}, .target = {8, 7, -4}, .up = {0, 1, 0}, .fovy = 37, .projection = CAMERA_PERSPECTIVE
    };
    b.cam_tactical = (Camera3D){
        .position = {0, 11, 7}, .target = {0, 1, 7}, .up = {0, 0, -1}, .fovy = 40, .projection = CAMERA_PERSPECTIVE
    };
    b.cam_base = (Camera3D){
        .position = {0, 7, 4},
        .target = {0, 1, -10},
        .up = {0, 0.919145f, -0.393919f},
        .fovy = 40,
        .projection = CAMERA_PERSPECTIVE
    };
    b.cam = b.cam_matchmaking;

    BattleSetTactical(&b, true);
    BattleCameraUpdatePose(&b, 0.25f);
    assert(fabsf(b.tac_t - 0.5f) < 0.001f);
    assert(
        Vector3Distance(b.cam.position, Vector3Lerp(b.cam_matchmaking.position, b.cam_tactical.position, 0.5f)) < 0.001f
    );
    assert(fabsf(b.cam.fovy - 38.5f) < 0.001f);

    Camera3D transition_from = b.cam;
    BattleBeginCombatCamera(&b);
    assert(b.combat_camera && !b.tactical && b.combat_cam_t == 0);
    BattleCameraUpdatePose(&b, 0.25f);
    assert(Vector3Distance(b.cam.position, Vector3Lerp(transition_from.position, b.cam_base.position, 0.5f)) < 0.001f);
    BattleCameraUpdatePose(&b, 0.25f);
    assert(Vector3Distance(b.cam.position, b.cam_base.position) < 0.001f);
    assert(Vector3Distance(b.cam.target, b.cam_base.target) < 0.001f);
    assert(Vector3Distance(b.cam.up, b.cam_base.up) < 0.001f);
    assert(fabsf(b.cam.fovy - 40.0f) < 0.001f);

    BattleSetTactical(&b, true);
    assert(!b.tactical);
}

static FxInstance *TestStatusInstance(Battle *b, int anchor, FxAuraSlot aura_slot) {
    for (int i = 0; i < FX_MAX_INSTANCES; i++) {
        FxInstance *ins = &b->fxi[i];
        if (ins->alive && ins->loop && ins->anchor == anchor && ins->aura_slot == aura_slot) return ins;
    }
    return NULL;
}

static void TestStatusDeltaFxRules(void) {
    BpUnit power = {.health = 100, .power = 100, .start_power = 100};
    assert(BpApplyPowerDelta(&power, 20) == BP_STAT_FX_POWER_UP && power.power == 120);
    assert(BpApplyPowerDelta(&power, -10) == BP_STAT_FX_NONE && power.power == 110);
    assert(BpApplyPowerDelta(&power, -10) == BP_STAT_FX_NONE && power.power == 100);
    assert(BpApplyPowerDelta(&power, -1) == BP_STAT_FX_POWER_DOWN && power.power == 99);
    assert(BpApplyPowerDelta(&power, 1) == BP_STAT_FX_NONE && power.power == 100);
    assert(BpApplyPowerDelta(&power, 1) == BP_STAT_FX_POWER_UP && power.power == 101);

    BpUnit initiative = {.health = 100};
    assert(BpApplyInitiativeDelta(&initiative, -20) == BP_STAT_FX_INIT_DOWN);
    assert(BpApplyInitiativeDelta(&initiative, 10) == BP_STAT_FX_NONE);
    assert(BpApplyInitiativeDelta(&initiative, -10) == BP_STAT_FX_INIT_DOWN);
    assert(BpApplyInitiativeDelta(&initiative, 20) == BP_STAT_FX_NONE);
    assert(initiative.current_initiative == 0);
    assert(BpApplyInitiativeDelta(&initiative, 1) == BP_STAT_FX_INIT_UP);

    power.health = 0;
    assert(BpApplyPowerDelta(&power, -200) == BP_STAT_FX_NONE);
    assert(power.power == -99);
    initiative.health = 0;
    assert(BpApplyInitiativeDelta(&initiative, -10) == BP_STAT_FX_NONE);
}

static void TestStatusAuraSlots(void) {
    static Battle b;
    memset(&b, 0, sizeof(b));
    b.rings[0][0].pos = (Vector3){1, 2, 3};

    BattleFxStatusSet(&b, FX_AURA_POWER, "vfx_powerup_pre", 0, 0, (Vector3){0});
    BattleFxStatusSet(&b, FX_AURA_INITIATIVE, "vfx_powerup_pre", 0, 0, (Vector3){0});
    FxInstance *power = TestStatusInstance(&b, 0, FX_AURA_POWER);
    FxInstance *initiative = TestStatusInstance(&b, 0, FX_AURA_INITIATIVE);
    assert(power && initiative && power != initiative && power->pre == initiative->pre);
    unsigned initiative_serial = initiative->serial;

    b.fxp[0] = (FxParticle){.pre = power->pre, .anchor = 0, .aura_slot = FX_AURA_POWER, .serial = power->serial};
    b.fxp[1] = (FxParticle){
        .pre = initiative->pre, .anchor = 0, .aura_slot = FX_AURA_INITIATIVE, .serial = initiative->serial
    };
    b.fxp_count = 2;
    BattleFxStatusSet(&b, FX_AURA_POWER, "vfx_powerdown_pre", 0, 0, (Vector3){0});
    power = TestStatusInstance(&b, 0, FX_AURA_POWER);
    initiative = TestStatusInstance(&b, 0, FX_AURA_INITIATIVE);
    assert(power && strcmp(power->pre->name, "vfx_powerdown_pre") == 0);
    assert(initiative && initiative->serial == initiative_serial);
    assert(b.fxp_count == 1 && b.fxp[0].aura_slot == FX_AURA_INITIATIVE);

    BattleFxStatusClear(&b, FX_AURA_INITIATIVE, 0, 0);
    assert(!TestStatusInstance(&b, 0, FX_AURA_INITIATIVE));
    assert(TestStatusInstance(&b, 0, FX_AURA_POWER));
    assert(b.fxp_count == 0);
}

static void TestStatusOffsetsAndShake(void) {
    static Battle b;
    memset(&b, 0, sizeof(b));
    BattleSfx silent[4] = {0};
    static const char *const names[] = {"gui_fx_power_down", "gui_fx_init_down", "gui_fx_stun", "gui_fx_power_up"};
    for (int i = 0; i < 4; i++) StrCopy(silent[i].name, sizeof(silent[i].name), names[i]);
    b.sfx = silent;
    b.sfx_count = b.sfx_capacity = 4;

    BattlePlay bp = {0};
    Character normal = {0};
    bp.sim.units[0] = (SimUnit){.present = true, .alive = true, .ch = &normal};
    bp.units[0][0] = (BpUnit){.health = 100, .max_health = 100, .power = 100, .start_power = 100};
    BattleSimAction action = {
        .actor = 1,
        .ailments = AIL_STUNNED | AIL_CURSE_POWER | AIL_CURSE_HEALTH,
        .target_count = 1,
        .targets = {{.unit = 0, .power_delta = -1, .initiative_delta = -1}},
    };
    BpApplyAction(&bp, &b, &action);

    static const FxAuraSlot slots[] = {
        FX_AURA_POWER,
        FX_AURA_INITIATIVE,
        FX_AURA_STUN,
        FX_AURA_CURSE_POWER,
        FX_AURA_CURSE_HEALTH,
    };
    for (int i = 0; i < 5; i++) {
        FxInstance *ins = TestStatusInstance(&b, 0, slots[i]);
        assert(ins);
        assert(ins->offset.x == 0 && ins->offset.y == 0 && ins->offset.z == 0);
    }
    assert(fabsf(bp.units[0][0].damage_shake_left - BP_DAMAGE_SHAKE_TIME) < 0.001f);

    Character giant = {.giant = true};
    bp.sim.units[0].ch = &giant;
    bp.units[0][0].damage_shake_left = 0;
    BattleSimAction stun = {.actor = 1, .ailments = AIL_STUNNED, .target_count = 1, .targets = {{.unit = 0}}};
    BpApplyAction(&bp, &b, &stun);
    FxInstance *giant_stun = TestStatusInstance(&b, 0, FX_AURA_STUN);
    assert(giant_stun && fabsf(giant_stun->offset.y - 1.0f) < 0.001f);
    assert(fabsf(bp.units[0][0].damage_shake_left - BP_DAMAGE_SHAKE_TIME) < 0.001f);

    bp.units[0][0] = (BpUnit){.health = 100, .max_health = 100, .power = 150, .start_power = 100};
    BattleFxStatusSet(&b, FX_AURA_POWER, "vfx_powerup_pre", 0, 0, (Vector3){0});
    unsigned serial = TestStatusInstance(&b, 0, FX_AURA_POWER)->serial;
    BattleSimAction partial = {.actor = 1, .target_count = 1, .targets = {{.unit = 0, .power_delta = -10}}};
    BpApplyAction(&bp, &b, &partial);
    assert(bp.units[0][0].power == 140 && bp.units[0][0].damage_shake_left == 0);
    assert(TestStatusInstance(&b, 0, FX_AURA_POWER)->serial == serial);
}

static int HealBurstsAlive(const Battle *b) {
    int bursts = 0;
    for (int i = 0; i < FX_MAX_INSTANCES; i++)
        if (b->fxi[i].alive && !strcmp(b->fxi[i].pre->name, "fx_heal_pre")) bursts++;
    return bursts;
}

static void TestHealsShowOnlyTheHealthRegained(void) {
    static Battle b;
    memset(&b, 0, sizeof(b));
    BattleSfx silent[2] = {0};
    StrCopy(silent[0].name, sizeof(silent[0].name), "gui_fx_heal");
    StrCopy(silent[1].name, sizeof(silent[1].name), "gui_fx_power_up");
    b.sfx = silent;
    b.sfx_count = b.sfx_capacity = 2;

    BattlePlay bp = {0};
    bp.units[0][0] = (BpUnit){.health = 100, .max_health = 100};
    bp.units[0][1] = (BpUnit){.health = 70, .max_health = 100};
    bp.units[0][2] = (BpUnit){.health = 20, .max_health = 100};

    BattleSimAction full = {.actor = 0, .target_count = 1, .targets = {{.unit = 0, .health_delta = 50}}};
    BpApplyAction(&bp, &b, &full);
    assert(bp.message_count == 0 && HealBurstsAlive(&b) == 0);
    assert(bp.units[0][0].health == 100);

    BattleSimAction overheal = {.actor = 0, .target_count = 1, .targets = {{.unit = 1, .health_delta = 50}}};
    BpApplyAction(&bp, &b, &overheal);
    assert(bp.message_count == 1 && bp.messages[0].order_key == BP_MSG_HEAL);
    assert(!strcmp(bp.messages[0].text, "+30") && HealBurstsAlive(&b) == 1);
    assert(bp.units[0][1].health == 100);

    bp.message_count = 0;
    BattleSimAction squad_heal = {
        .actor = 1,
        .target_count = 2,
        .targets = {{.unit = 2, .health_delta = 50}, {.unit = 0, .health_delta = 50, .power_delta = 10}},
    };
    BpApplyAction(&bp, &b, &squad_heal);
    assert(bp.message_count == 2 && bp.messages[0].order_key == BP_MSG_HEAL);
    assert(!strcmp(bp.messages[0].text, "+50") && HealBurstsAlive(&b) == 2);
    assert(bp.messages[1].order_key == BP_MSG_POWER_UP);
}

static const BpMessage *ShownMessage(const BattlePlay *bp, int order_key) {
    for (int i = 0; i < bp->message_count; i++)
        if (bp->messages[i].order_key == order_key) return &bp->messages[i];
    return NULL;
}

static void TestBoostsMarksAndResistsAreShown(void) {
    static Battle b;
    memset(&b, 0, sizeof(b));
    BattleSfx silent[1] = {0};
    StrCopy(silent[0].name, sizeof(silent[0].name), "gui_fx_power_up");
    b.sfx = silent;
    b.sfx_count = b.sfx_capacity = 1;

    BattlePlay bp = {0};
    bp.units[0][0] = (BpUnit){.health = 100, .max_health = 100};
    bp.units[1][0] = (BpUnit){.health = 100, .max_health = 100};
    bp.units[1][1] = (BpUnit){.health = 5, .max_health = 100};

    BattleSimAction boost = {
        .actor = 0, .target_count = 1, .targets = {{.unit = 0, .crit_delta = 5.0f, .damage_bonus_delta = 10.0f}}
    };
    BpApplyAction(&bp, &b, &boost);
    assert(bp.message_count == 2);
    assert(ShownMessage(&bp, BP_MSG_CRIT_UP)->icon == GUI_MSG_CRIT_UP);
    assert(ShownMessage(&bp, BP_MSG_DAMAGE_UP)->icon == GUI_MSG_DAMAGE_UP);

    bp.message_count = 0;
    BattleSimAction mark = {
        .actor = 0,
        .target_count = 1,
        .targets = {{.unit = SQUAD_SLOT_COUNT, .health_delta = -10, .newly_marked = true, .resisted_effect = true}},
    };
    BpApplyAction(&bp, &b, &mark);
    assert(ShownMessage(&bp, BP_MSG_MARKED) && !ShownMessage(&bp, BP_MSG_RESISTED));
    assert(!strcmp(ShownMessage(&bp, BP_MSG_DAMAGE)->bonus, LocGet("HODA_BATTLE_RESISTED")));
    assert(TestStatusInstance(&b, SQUAD_SLOT_COUNT, FX_AURA_MARK));
    BpUnstageAction(&b);
    assert(TestStatusInstance(&b, SQUAD_SLOT_COUNT, FX_AURA_MARK));

    bp.message_count = 0;
    BattleSimAction faction_hit = {
        .actor = 0,
        .target_count = 1,
        .targets = {{
            .unit = SQUAD_SLOT_COUNT, .health_delta = -10, .health_faction_delta = -2, .resisted_effect = true
        }},
    };
    BpApplyAction(&bp, &b, &faction_hit);
    assert(!strcmp(ShownMessage(&bp, BP_MSG_DAMAGE)->bonus, "+2") && ShownMessage(&bp, BP_MSG_RESISTED));

    bp.message_count = 0;
    BattleSimAction only_resisted = {
        .actor = 0, .target_count = 1, .targets = {{.unit = SQUAD_SLOT_COUNT, .resisted_effect = true}}
    };
    BpApplyAction(&bp, &b, &only_resisted);
    assert(bp.message_count == 1 && ShownMessage(&bp, BP_MSG_RESISTED)->icon == GUI_MSG_RESISTED);

    bp.message_count = 0;
    BattleSimAction killing_blow = {
        .actor = 0,
        .target_count = 1,
        .targets = {{.unit = SQUAD_SLOT_COUNT + 1, .health_delta = -10, .newly_marked = true, .resisted_effect = true}},
    };
    bp.units[1][1].dying = true;
    BpApplyAction(&bp, &b, &killing_blow);
    assert(bp.message_count == 1 && ShownMessage(&bp, BP_MSG_DAMAGE));
    BpClearUnitStatusFx(&b, 1, 0);
    assert(!TestStatusInstance(&b, SQUAD_SLOT_COUNT, FX_AURA_MARK));
}

static void TestActionsWithoutMessagesDoNotPause(void) {
    static Battle b;
    memset(&b, 0, sizeof(b));
    static BattlePlay bp;
    memset(&bp, 0, sizeof(bp));
    bp.speed_mult = bp.slowmo = 1.0f;
    bp.units[0][0] = (BpUnit){.health = 100, .max_health = 100};
    bp.sim.action_count = 2;
    bp.sim.actions[0] = bp.sim.actions[1] = (BattleSimAction){.actor = 0, .target_count = 1, .targets = {{.unit = 0}}};
    bp.state = BP_ACT_MESSAGES;
    BattlePlayUpdate(&bp, &b, 0.001f);
    assert(bp.action == 1 && bp.state == BP_ACT_MESSAGES);

    bp.action = 0;
    bp.message_t = 0.0f;
    bp.message_count = 1;
    BattlePlayUpdate(&bp, &b, BP_MESSAGE_TIME * 0.9f);
    assert(bp.action == 0);
    BattlePlayUpdate(&bp, &b, BP_MESSAGE_TIME * 0.2f);
    assert(bp.action == 1);
}

static void TestDisplayFlagsStayOutOfTheReplayDigest(void) {
    static BattleSim sim;
    memset(&sim, 0, sizeof(sim));
    sim.action_count = 1;
    sim.actions[0] = (BattleSimAction){.actor = 0, .target_count = 1, .targets = {{.unit = 5, .health_delta = -10}}};
    char plain[BATTLE_REPLAY_DIGEST_HEX], flagged[BATTLE_REPLAY_DIGEST_HEX];
    BattleReplayDigest(&sim, plain);
    sim.actions[0].targets[0].newly_marked = sim.actions[0].targets[0].resisted_effect = true;
    BattleReplayDigest(&sim, flagged);
    assert(!strcmp(plain, flagged));
}

static void TestAttacksReportNewMarksAndResistedEffects(void) {
    static BattleSim s;
    memset(&s, 0, sizeof(s));
    s.rng = 7;
    Character hero = {0};
    static const int fighters[] = {0, SQUAD_SLOT_LARGE + SQUAD_SLOT_COUNT};
    for (int i = 0; i < 2; i++) {
        int idx = fighters[i];
        s.units[idx] = (SimUnit){
            .ch = &hero,
            .present = true,
            .alive = true,
            .side = idx / SQUAD_SLOT_COUNT,
            .slot = idx % SQUAD_SLOT_COUNT,
            .power = 10,
            .start_power = 10,
            .health = 1000,
            .max_health = 1000,
        };
    }
    s.units[fighters[1]].gear.stun_immune = true;
    AbilityRecipe recipe = {0};
    AttackRecipe hit = {.target = RECIPE_TARGET_ONE, .stun_pct = 100, .mark_pct = 20};

    SimAttack(&s, 0, &recipe, &hit, true, false);
    assert(s.action_count == 1 && s.actions[0].ailments == AIL_NONE);
    assert(s.actions[0].targets[0].resisted_effect && s.actions[0].targets[0].newly_marked);
    assert(s.units[fighters[1]].marked == 20 && !s.units[fighters[1]].stunned);

    s.units[fighters[1]].gear.stun_immune = false;
    SimAttack(&s, 0, &recipe, &hit, true, false);
    assert(s.actions[1].ailments == AIL_STUNNED);
    assert(!s.actions[1].targets[0].resisted_effect && !s.actions[1].targets[0].newly_marked);
}

static void TestInitiativeAndStatusCleanup(void) {
    static Battle b;
    memset(&b, 0, sizeof(b));
    BattlePlay bp = {0};
    bp.units[0][0].current_initiative = 25;
    BattleFxStatusSet(&b, FX_AURA_POWER, "vfx_powerup_pre", 0, 0, (Vector3){0});
    BattleFxStatusSet(&b, FX_AURA_INITIATIVE, "vfx_powerup_pre", 0, 0, (Vector3){0});
    BpResetInitiative(&bp, &b, 0);
    assert(bp.units[0][0].current_initiative == 0);
    assert(!TestStatusInstance(&b, 0, FX_AURA_INITIATIVE));
    assert(TestStatusInstance(&b, 0, FX_AURA_POWER));

    BattleFxStatusSet(&b, FX_AURA_INITIATIVE, "eff_initiativedown_pre", 0, 0, (Vector3){0});
    BattleFxStatusSet(&b, FX_AURA_STUN, "vfx_stunned_pre", 0, 0, (Vector3){0});
    BattleFxStatusSet(&b, FX_AURA_CURSE_POWER, "fx_status_curse_power_pre", 0, 0, (Vector3){0});
    BattleFxStatusSet(&b, FX_AURA_CURSE_HEALTH, "fx_status_curse_health_pre", 0, 0, (Vector3){0});
    const FxPreset *world = BattleFxFindPreset(&b, "fx_heal_pre");
    b.fxi[FX_MAX_INSTANCES - 1] =
        (FxInstance){.pre = world, .alive = true, .anchor = -1, .serial = ++b.fx_serial, .pos = {9, 9, 9}};
    BpCleanupStatusFx(&b);
    for (int slot = FX_AURA_POWER; slot <= FX_AURA_CURSE_HEALTH; slot++)
        assert(!TestStatusInstance(&b, 0, (FxAuraSlot)slot));
    assert(b.fxi[FX_MAX_INSTANCES - 1].alive && !b.fxi[FX_MAX_INSTANCES - 1].loop);
}

static void TestInitiativeBannerFollowsModifier(void) {
    static BattlePlay bp;
    memset(&bp, 0, sizeof(bp));
    bp.sim.units[0].init_class = SIM_INIT_CLASS_MEDIUM;
    assert(BpInitiativeClass(&bp, 0) == SIM_INIT_CLASS_MEDIUM);
    bp.units[0][0].current_initiative = -50;
    assert(BpInitiativeClass(&bp, 0) == SIM_INIT_CLASS_SLOW);
    bp.units[0][0].current_initiative = 50;
    assert(BpInitiativeClass(&bp, 0) == SIM_INIT_CLASS_FAST);
    bp.sim.units[0].init_class = SIM_INIT_CLASS_FAST;
    bp.units[0][0].current_initiative = -40;
    assert(BpInitiativeClass(&bp, 0) == SIM_INIT_CLASS_MEDIUM);
}

static void TestFollowupTarget(void) {
    BattleSim s = {.rng = 19};
    Character actor, enemy_a, enemy_b;
    Ability actor_ability, enemy_a_ability, enemy_b_ability;
    TestCharacter(&actor, &actor_ability, "actor", "attack_single_drain_power_and_attack_all", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy_a, &enemy_a_ability, "enemy-a", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy_b, &enemy_b_ability, "enemy-b", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 1, 0, &enemy_a);
    SimUnitInit(&s, 1, 1, &enemy_b);

    const AbilityRecipe *recipe = SimRecipe(&actor);
    SimAttack(&s, 0, recipe, &recipe->hit, true, true);
    int first_count = s.action_count;
    SimAttack(&s, 0, recipe, &recipe->followup, true, false);

    assert(recipe->followup.target == RECIPE_TARGET_ALL);
    assert(s.action_count == first_count + 1);
    assert(s.actions[first_count].target_count == 2);
}

static int RecordedAttackDamage(const BattleSim *s, int actor, int target, int out[], int cap) {
    int count = 0;
    for (int i = 0; i < s->action_count; i++) {
        const BattleSimAction *a = &s->actions[i];
        if (a->actor != actor || !a->replay_attack) continue;
        for (int t = 0; t < a->target_count; t++) {
            const BattleSimTarget *bt = &a->targets[t];
            if (bt->unit != target || bt->health_delta >= 0) continue;
            if (count < cap) out[count] = -bt->health_delta;
            count++;
        }
    }
    return count;
}

static void TestRedJennySeraFinalHit(void) {
    BattleSim s = {.rng = 43};
    Character sera, enemy;
    Ability sera_ability, enemy_ability;
    TestCharacter(&sera, &sera_ability, "UNIT_REDJENNYSERA", "damage_one_5x_150", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &sera);
    SimUnitInit(&s, 1, 0, &enemy);
    s.units[0].crit_pct = 0.0f;

    SimTakeTurn(&s, 0);

    int damage[5] = {0};
    assert(RecordedAttackDamage(&s, 0, SQUAD_SLOT_COUNT, damage, 5) == 5);
    assert(damage[0] == 100 && damage[1] == 100 && damage[2] == 100 && damage[3] == 100);
    assert(damage[4] == 150);
}

static void TestColeProfanePerHitGrowth(void) {
    BattleSim s = {.rng = 47};
    Character actor, enemy;
    Ability actor_ability, enemy_ability;
    TestCharacter(
        &actor,
        &actor_ability,
        "UNIT_COLE",
        "damage_one_10x_heal5_crit2_small_chance_neg_ailment",
        TARGET_ONE,
        100,
        10000
    );
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 1, 0, &enemy);
    s.units[0].health = 8000;
    s.units[0].crit_pct = 0.0f;

    const AbilityRecipe *recipe = SimRecipe(&actor);
    SimAttack(&s, 0, recipe, &recipe->hit, true, true);
    SimAttack(&s, 0, recipe, &recipe->followup, true, false);

    assert(s.units[0].health == 9000);
    assert(fabsf(s.units[0].crit_pct - 4.0f) < 0.001f);
    int per_hit_packets = 0;
    for (int i = 0; i < s.action_count; i++) {
        const BattleSimAction *a = &s.actions[i];
        for (int t = 0; t < a->target_count; t++) {
            const BattleSimTarget *bt = &a->targets[t];
            if (bt->unit == 0 && bt->health_delta == 500 && fabsf(bt->crit_delta - 2.0f) < 0.001f) per_hit_packets++;
        }
    }
    assert(per_hit_packets == 2);
}

static void TestVivienneIncreasingFollowups(void) {
    BattleSim s = {.rng = 53};
    Character vivienne, enemy;
    Ability vivienne_ability, enemy_ability;
    TestCharacter(
        &vivienne,
        &vivienne_ability,
        "UNIT_KNIGHT-ENCHANTERVIVIENNE",
        "damage_single_heal_all_medium_chance_followup3x_plus_damage",
        TARGET_ONE,
        100,
        10000
    );
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &vivienne);
    SimUnitInit(&s, 1, 0, &enemy);
    s.units[0].crit_pct = 0.0f;

    const AbilityRecipe *recipe = SimRecipe(&vivienne);
    SimAttack(&s, 0, recipe, &recipe->hit, true, true);
    for (int i = 0; i < recipe->followup_count; i++) {
        AttackRecipe hit = SimFollowupAttack(recipe, i);
        SimAttack(&s, 0, recipe, &hit, true, false);
    }

    int damage[4] = {0};
    assert(RecordedAttackDamage(&s, 0, SQUAD_SLOT_COUNT, damage, 4) == 4);
    assert(damage[0] == 100 && damage[1] == 150 && damage[2] == 200 && damage[3] == 250);
}

static void TestRiverDanePersistentAllyDamage(void) {
    BattleSim s = {.rng = 59};
    Character river, ally, enemy;
    Ability river_ability, ally_ability, enemy_ability;
    TestCharacter(
        &river,
        &river_ability,
        "UNIT_HEROOFRIVERDANE",
        "attack_one_levy50_stun_crit5all_bnsdmg3all_assassinate15",
        TARGET_ONE,
        100,
        10000
    );
    TestCharacter(&ally, &ally_ability, "ally", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &river);
    SimUnitInit(&s, 0, 1, &ally);
    SimUnitInit(&s, 1, 0, &enemy);
    s.units[0].crit_pct = 0.0f;
    s.units[1].crit_pct = 0.0f;

    AbilityRecipe river_recipe = *SimRecipe(&river);
    river_recipe.hit.assassinate_pct = 0;
    SimAttack(&s, 0, &river_recipe, &river_recipe.hit, true, true);

    assert(fabsf(s.units[1].crit_pct - 5.0f) < 0.001f);
    assert(fabsf(s.units[1].damage_bonus_pct - 3.0f) < 0.001f);
    bool recorded = false;
    for (int i = 0; i < s.action_count; i++) {
        for (int t = 0; t < s.actions[i].target_count; t++) {
            const BattleSimTarget *bt = &s.actions[i].targets[t];
            if (bt->unit == 1 && fabsf(bt->damage_bonus_delta - 3.0f) < 0.001f) recorded = true;
        }
    }
    assert(recorded);

    int enemy_health = s.units[SQUAD_SLOT_COUNT].health;
    const AbilityRecipe *ally_recipe = SimRecipe(&ally);
    SimAttack(&s, 1, ally_recipe, &ally_recipe->hit, true, true);
    assert(enemy_health - s.units[SQUAD_SLOT_COUNT].health == 103);
}

static void TestBonusDamageRecipes(void) {
    Character actor, ally, enemy;
    Ability actor_ability, ally_ability, enemy_ability;
    TestCharacter(
        &actor,
        &actor_ability,
        "UNIT_THEGRANDOAK",
        "attack_single_levy35_heal40all_2bnsdmgall_damage5all",
        TARGET_ONE,
        100,
        10000
    );
    TestCharacter(&ally, &ally_ability, "ally", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    BattleSim s = {.rng = 61};
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 0, 1, &ally);
    SimUnitInit(&s, 1, 0, &enemy);
    const AbilityRecipe *recipe = SimRecipe(&actor);
    SimAttack(&s, 0, recipe, &recipe->hit, true, true);
    assert(fabsf(s.units[1].damage_bonus_pct - 2.0f) < 0.001f);

    TestCharacter(
        &actor, &actor_ability, "UNIT_CILLIAN", "attack_row_drain10self_stun50all_gain5bnsdmg", TARGET_ROW, 100, 10000
    );
    memset(&s, 0, sizeof(s));
    s.rng = 67;
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 1, 0, &enemy);
    recipe = SimRecipe(&actor);
    SimAttack(&s, 0, recipe, &recipe->hit, true, true);
    assert(s.units[0].power == 90);
    assert(fabsf(s.units[0].damage_bonus_pct - 5.0f) < 0.001f);

    TestCharacter(
        &actor,
        &actor_ability,
        "UNIT_ZITHER",
        "attack_all_chance75_slow_drain35_5bnsdmgall_gain5critall",
        TARGET_ALL,
        100,
        10000
    );
    recipe = SimRecipe(&actor);
    assert(recipe->hit.slow_pct == 75 && recipe->hit.drain_pct == 35 && recipe->hit.drain_chance == 75);
    assert(recipe->fx.ally_crit_pct == 5 && recipe->fx.ally_damage_bonus_pct == 5);
}

static void TestMechanicsFallback(void) {
    Character actor;
    Ability ability;
    TestCharacter(&actor, &ability, "fallback", "unknown_hoda_key", TARGET_ALL, 100, 10000);
    ability.mechanics =
        ABILITY_ATTACK | ABILITY_POWER_DRAIN | ABILITY_STUN | ABILITY_CURSE_HEALTH | ABILITY_GAIN_POWER_ALLIES;

    const AbilityRecipe *recipe = SimRecipe(&actor);
    assert(recipe != &SIM_RECIPE_DEFAULT);
    assert(recipe->hit.drain_pct > 0);
    assert(recipe->hit.stun_pct > 0);
    assert(recipe->hit.curse_health_pct > 0);
    assert(recipe->fx.ally_power_pct > 0);
}

static void TestNoAttackFallback(void) {
    BattleSim s = {.rng = 37};
    Character actor, ally, enemy_a, enemy_b;
    Ability actor_ability, ally_ability, enemy_a_ability, enemy_b_ability;
    TestCharacter(&actor, &actor_ability, "banner", "unknown_status_banner", TARGET_ALL, 200, 10000);
    TestCharacter(&ally, &ally_ability, "ally", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy_a, &enemy_a_ability, "enemy-a", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy_b, &enemy_b_ability, "enemy-b", "ABILITY_DAMAGE_ONE", TARGET_ONE, 300, 10000);
    actor_ability.mechanics =
        ABILITY_ATTACK_NONE | ABILITY_POWER_DRAIN | ABILITY_SLOW | ABILITY_CURSE_HEALTH | ABILITY_GAIN_POWER_ALLIES;
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 0, 1, &ally);
    SimUnitInit(&s, 1, 0, &enemy_a);
    SimUnitInit(&s, 1, 1, &enemy_b);
    int health_a = s.units[SQUAD_SLOT_COUNT].health;
    int health_b = s.units[SQUAD_SLOT_COUNT + 1].health;

    SimTakeTurn(&s, 0);

    assert(s.units[SQUAD_SLOT_COUNT].health == health_a);
    assert(s.units[SQUAD_SLOT_COUNT + 1].health == health_b);
    assert(s.units[SQUAD_SLOT_COUNT].power == 50);
    assert(s.units[SQUAD_SLOT_COUNT + 1].power == 250);
    assert(s.units[SQUAD_SLOT_COUNT].cur_initiative == -50);
    assert(s.units[SQUAD_SLOT_COUNT + 1].cur_initiative == -50);
    assert(s.units[SQUAD_SLOT_COUNT].curse_health && s.units[SQUAD_SLOT_COUNT + 1].curse_health);
    assert(s.units[1].power == 125);
    for (int i = 0; i < s.action_count; i++) {
        assert(!s.actions[i].replay_attack);
        for (int t = 0; t < s.actions[i].target_count; t++) assert(s.actions[i].targets[t].health_delta == 0);
    }
}

static void TestNoAttackCompoundTargets(void) {
    BattleSim s = {.rng = 41};
    Character vaea, enemy_a, enemy_b;
    Ability vaea_ability, enemy_a_ability, enemy_b_ability;
    TestCharacter(
        &vaea, &vaea_ability, "UNIT_VAEA", "stun_single_drain_all25_critgain10_allies_no_attack", TARGET_ONE, 200, 10000
    );
    TestCharacter(&enemy_a, &enemy_a_ability, "enemy-a", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy_b, &enemy_b_ability, "enemy-b", "ABILITY_DAMAGE_ONE", TARGET_ONE, 300, 10000);
    vaea_ability.mechanics = ABILITY_ATTACK_NONE | ABILITY_POWER_DRAIN | ABILITY_STUN;
    SimUnitInit(&s, 0, 0, &vaea);
    SimUnitInit(&s, 1, 0, &enemy_a);
    SimUnitInit(&s, 1, 1, &enemy_b);
    int health_a = s.units[SQUAD_SLOT_COUNT].health;
    int health_b = s.units[SQUAD_SLOT_COUNT + 1].health;

    SimTakeTurn(&s, 0);

    assert(s.units[SQUAD_SLOT_COUNT].health == health_a);
    assert(s.units[SQUAD_SLOT_COUNT + 1].health == health_b);
    assert(s.units[SQUAD_SLOT_COUNT].power == 50);
    assert(s.units[SQUAD_SLOT_COUNT + 1].power == 250);
    assert(s.units[SQUAD_SLOT_COUNT].stunned != s.units[SQUAD_SLOT_COUNT + 1].stunned);
}

static void TestStatusOnlyTargetPacket(void) {
    BattleSim s = {.rng = 29};
    Character actor, enemy_a, enemy_b;
    Ability actor_ability, enemy_a_ability, enemy_b_ability;
    TestCharacter(
        &actor,
        &actor_ability,
        "actor",
        "attack_row_slowall_stun50column_attack_ally5_chance10heal80self",
        TARGET_ROW,
        100,
        10000
    );
    TestCharacter(&enemy_a, &enemy_a_ability, "enemy-a", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy_b, &enemy_b_ability, "enemy-b", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 1, 0, &enemy_a);
    SimUnitInit(&s, 1, 1, &enemy_b);

    const AbilityRecipe *recipe = SimRecipe(&actor);
    SimAttack(&s, 0, recipe, &recipe->effect, true, false);

    assert(s.units[SQUAD_SLOT_COUNT].health == 10000);
    assert(s.units[SQUAD_SLOT_COUNT + 1].health == 15000);
    assert(s.units[SQUAD_SLOT_COUNT].cur_initiative == -50);
    assert(s.units[SQUAD_SLOT_COUNT + 1].cur_initiative == -50);
    assert(s.action_count == 1 && !s.actions[0].replay_attack);
}

static void TestRandomAllyAttack(void) {
    BattleSim s = {.rng = 31};
    Character actor, ally_a, ally_b, enemy;
    Ability actor_ability, ally_a_ability, ally_b_ability, enemy_ability;
    TestCharacter(
        &actor,
        &actor_ability,
        "actor",
        "attack_row_cursepower_drain50_followup25random50_followup25ally50",
        TARGET_ROW,
        100,
        10000
    );
    TestCharacter(&ally_a, &ally_a_ability, "ally-a", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&ally_b, &ally_b_ability, "ally-b", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 0, 1, &ally_a);
    SimUnitInit(&s, 0, 2, &ally_b);
    SimUnitInit(&s, 1, 0, &enemy);

    const AbilityRecipe *recipe = SimRecipe(&actor);
    SimAttack(&s, 0, recipe, &recipe->effect, true, false);

    assert(s.action_count == 1 && s.actions[0].target_count == 1);
    int target = s.actions[0].targets[0].unit;
    assert(target == 1 || target == 2);
    assert(s.actions[0].targets[0].health_delta == -50);
    assert(s.units[SQUAD_SLOT_COUNT].health == 10000);
}

static void TestGeneratedCorypheusRecipe(void) {
    Character actor, enemy;
    Ability actor_ability, enemy_ability;
    TestCharacter(
        &actor,
        &actor_ability,
        "UNIT_CORYPHEUS",
        "damage_all_and_drainpower_and_10pctchance_attackagain",
        TARGET_ALL,
        200,
        10000
    );
    actor_ability.mechanics = ABILITY_ATTACK | ABILITY_POWER_DRAIN | ABILITY_MULTIATTACK;
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 300, 10000);

    const AbilityRecipe *recipe = SimRecipe(&actor);
    assert(recipe->generated && recipe->generated_step_count == 2);
    assert(recipe->generated_steps[0].attack.target == RECIPE_TARGET_ALL);
    assert(recipe->generated_steps[0].attack.drain_pct == 50);
    assert(recipe->generated_steps[1].chance_pct == 10);
    assert(recipe->generated_steps[1].attack.drain_pct == 50);

    bool saw_followup = false;
    for (unsigned seed = 1; seed < 1000 && !saw_followup; seed++) {
        BattleSim s = {.rng = seed};
        SimUnitInit(&s, 0, 0, &actor);
        SimUnitInit(&s, 1, 0, &enemy);
        SimTakeTurn(&s, 0);
        if (s.units[SQUAD_SLOT_COUNT].health == 9600) {
            assert(s.units[SQUAD_SLOT_COUNT].power == 100);
            saw_followup = true;
        }
    }
    assert(saw_followup);
}

static void TestGeneratedLoghainRecipes(void) {
    Character actor, enemy_a, enemy_b;
    Ability actor_ability, enemy_a_ability, enemy_b_ability;
    TestCharacter(
        &actor,
        &actor_ability,
        "UNIT_LOGHAINMACTIR",
        "attack_one_levy25_drain75_followup35_column_stun",
        TARGET_ONE,
        200,
        10000
    );
    actor_ability.mechanics = ABILITY_ATTACK | ABILITY_POWER_DRAIN | ABILITY_STUN | ABILITY_MULTIATTACK | ABILITY_LEVY;
    TestCharacter(&enemy_a, &enemy_a_ability, "enemy-a", "ABILITY_DAMAGE_ONE", TARGET_ONE, 200, 10000);
    TestCharacter(&enemy_b, &enemy_b_ability, "enemy-b", "ABILITY_DAMAGE_ONE", TARGET_ONE, 300, 10000);

    const AbilityRecipe *recipe = SimRecipe(&actor);
    assert(recipe->generated && recipe->generated_step_count == 2);
    assert(recipe->generated_steps[0].attack.target == RECIPE_TARGET_ONE);
    assert(recipe->generated_steps[0].attack.levy_pct == 25);
    assert(recipe->generated_steps[0].attack.drain_pct == 75);
    assert(recipe->generated_steps[1].chance_pct == 35);
    assert(recipe->generated_steps[1].attack.target == RECIPE_TARGET_COLUMN);
    assert(recipe->generated_steps[1].attack.stun_pct == 100);

    bool saw_column_stun = false;
    for (unsigned seed = 1; seed < 1000 && !saw_column_stun; seed++) {
        BattleSim s = {.rng = seed};
        SimUnitInit(&s, 0, 0, &actor);
        SimUnitInit(&s, 1, 0, &enemy_a);
        SimUnitInit(&s, 1, 1, &enemy_b);
        SimTakeTurn(&s, 0);
        if (s.units[SQUAD_SLOT_COUNT].stunned || s.units[SQUAD_SLOT_COUNT + 1].stunned) {
            assert(s.units[SQUAD_SLOT_COUNT].power == 50 || s.units[SQUAD_SLOT_COUNT + 1].power == 150);
            saw_column_stun = true;
        }
    }
    assert(saw_column_stun);

    TestCharacter(
        &actor,
        &actor_ability,
        "UNIT_GREYWARDENLOGHAIN",
        "attack_row_stun75_followup30_single200_drain40",
        TARGET_ROW,
        200,
        10000
    );
    actor_ability.mechanics = ABILITY_ATTACK | ABILITY_POWER_DRAIN | ABILITY_STUN | ABILITY_MULTIATTACK;
    recipe = SimRecipe(&actor);
    assert(recipe->generated && recipe->generated_step_count == 2);
    assert(recipe->generated_steps[0].attack.target == RECIPE_TARGET_ROW);
    assert(recipe->generated_steps[0].attack.stun_pct == 75);
    assert(recipe->generated_steps[1].chance_pct == 30);
    assert(recipe->generated_steps[1].attack.target == RECIPE_TARGET_ONE);
    assert(recipe->generated_steps[1].attack.dmg_pct == 200);
    assert(recipe->generated_steps[1].attack.drain_pct == 40);

    recipe = SimGeneratedRecipe("attackcolumn_20pwrdrn_secondattack30stun_heal20all");
    assert(recipe->generated && recipe->generated_step_count == 2);
    assert(recipe->generated_steps[0].attack.drain_pct == 20);
    assert(recipe->generated_steps[0].fx.ally_heal_pct == 20);
    assert(recipe->generated_steps[1].chance_pct == 30);
    assert(recipe->generated_steps[1].attack.target == RECIPE_TARGET_COLUMN);
    assert(recipe->generated_steps[1].attack.stun_pct == 100);
}

static void TestGeneratedChanceGroup(void) {
    Character actor, enemy_a, enemy_b;
    Ability actor_ability, enemy_a_ability, enemy_b_ability;
    TestCharacter(
        &actor,
        &actor_ability,
        "UNIT_KALTENZAHN",
        "attack_all_curse_followup50_single_slow_all_chance25_heal50",
        TARGET_ALL,
        200,
        10000
    );
    actor_ability.mechanics = ABILITY_ATTACK | ABILITY_SLOW | ABILITY_CURSE_POWER | ABILITY_CURSE_HEALTH |
                              ABILITY_HEAL_SELF | ABILITY_MULTIATTACK;
    TestCharacter(&enemy_a, &enemy_a_ability, "enemy-a", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&enemy_b, &enemy_b_ability, "enemy-b", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);

    const AbilityRecipe *recipe = SimRecipe(&actor);
    assert(recipe->generated && recipe->generated_step_count == 4);
    assert(recipe->generated_steps[1].chance_group == 1);
    assert(recipe->generated_steps[2].chance_group == 1);

    bool saw_proc = false, saw_skip = false;
    for (unsigned seed = 1; seed < 300; seed++) {
        BattleSim s = {.rng = seed};
        SimUnitInit(&s, 0, 0, &actor);
        SimUnitInit(&s, 1, 0, &enemy_a);
        SimUnitInit(&s, 1, 1, &enemy_b);
        SimTakeTurn(&s, 0);
        int damaging_actions = 0;
        for (int action = 0; action < s.action_count; action++) {
            bool damaged = false;
            for (int target = 0; target < s.actions[action].target_count; target++)
                damaged |= s.actions[action].targets[target].health_delta < 0;
            damaging_actions += damaged;
        }
        bool attacked = damaging_actions == 2;
        bool slowed =
            s.units[SQUAD_SLOT_COUNT].cur_initiative == -50 && s.units[SQUAD_SLOT_COUNT + 1].cur_initiative == -50;
        assert(attacked == slowed);
        saw_proc |= attacked;
        saw_skip |= !attacked;
        if (saw_proc && saw_skip) break;
    }
    assert(saw_proc && saw_skip);
}

static void TestTimelineCapacity(void) {
    BattleSim s = {.rng = 1};
    Character actor, enemy;
    Ability actor_ability, enemy_ability;
    TestCharacter(&actor, &actor_ability, "actor", "ABILITY_DAMAGE_ONE", TARGET_ONE, 1, 10000);
    TestCharacter(&enemy, &enemy_ability, "enemy", "ABILITY_DAMAGE_ONE", TARGET_ONE, 1, 100000);
    SimUnitInit(&s, 0, 0, &actor);
    SimUnitInit(&s, 1, 0, &enemy);

    AbilityRecipe recipe = {
        .generated = true,
        .generated_step_count = 1,
        .generated_steps = {{
            .attack = {.self_crit_pct = 1},
            .chance_pct = 100,
            .repeat = 10,
        }},
    };
    for (int turn = 0; turn < 100; turn++) {
        SimGeneratedTakeTurn(&s, 0, &recipe, false);
        s.units[0].curse_power = true;
        s.units[0].curse_power_turns = 1;
        SimExpireAilments(&s, 0, false);
    }
    for (int round = 1; round < 10; round++) {
        BattleSimAction *action = SimEmit(&s, -1);
        action->newround = true;
    }

    assert(s.action_count == 2109);
}

static void TestSquadPadStyles(void) {
    for (int r = RARITY_COMMON; r <= RARITY_MYTHIC; r++) {
        const SquadPadStyle *plain = SquadPadStyleFor((Rarity)r, false);
        assert(plain->mesh == SQUAD_PAD_MESH_PLAIN);
        assert(plain->glow_brightness == 0.0f);
        assert(plain->beams == (r == RARITY_MYTHIC));
        assert(SquadPadStyleFor((Rarity)r, true)->beams == (r == RARITY_MYTHIC));
    }
    assert(SquadPadStyleFor(RARITY_COMMON, true)->mesh == SQUAD_PAD_MESH_PLAIN);
    assert(SquadPadStyleFor(RARITY_UNCOMMON, true)->mesh == SQUAD_PAD_MESH_PLAIN);
    assert(SquadPadStyleFor(RARITY_RARE, true)->mesh == SQUAD_PAD_MESH_CRACKED);
    assert(SquadPadStyleFor(RARITY_RARE, true)->glow_brightness == 0.0f);
    assert(SquadPadStyleFor(RARITY_EPIC, true)->mesh == SQUAD_PAD_MESH_CRACKED);
    assert(SquadPadStyleFor(RARITY_EPIC, true)->glow_brightness == SQUAD_PAD_EPIC_GLOW_BRIGHTNESS);
    assert(SquadPadStyleFor(RARITY_LEGENDARY, true)->mesh == SQUAD_PAD_MESH_CRACKED_DEEP);
    assert(SquadPadStyleFor(RARITY_LEGENDARY, true)->glow_brightness == SQUAD_PAD_DEEP_GLOW_BRIGHTNESS);
    assert(SquadPadStyleFor(RARITY_MYTHIC, true)->mesh == SQUAD_PAD_MESH_CRACKED_DEEP);
    assert(SquadPadStyleFor((Rarity)0, true) == &SQUAD_PAD_PLAIN_STYLES[RARITY_COMMON]);

    int alphas = (int)(sizeof(SQUAD_PAD_BEAM_LIFE_ALPHAS) / sizeof(SQUAD_PAD_BEAM_LIFE_ALPHAS[0]));
    assert(SquadPadGradientAlpha(SQUAD_PAD_BEAM_LIFE_ALPHAS, alphas, 0.0f) == 0.0f);
    assert(SquadPadGradientAlpha(SQUAD_PAD_BEAM_LIFE_ALPHAS, alphas, 1.0f) == 0.0f);
    assert(SquadPadGradientAlpha(SQUAD_PAD_BEAM_LIFE_ALPHAS, alphas, 0.5f) > 0.3f);
    for (unsigned int particle = 0; particle < 64; particle++) {
        float roll = SquadPadRandom(SquadPadSeed(MatrixTranslate(1.0f, 0.0f, 2.0f)), particle, 7, SQUAD_PAD_ROLL_SIZE);
        assert(roll >= 0.0f && roll < 1.0f);
    }

    if (!SquadPadCrackedArtPresent()) return;
    for (size_t i = 0; i < sizeof(SQUAD_PAD_CRACKED_ART) / sizeof(SQUAD_PAD_CRACKED_ART[0]); i++)
        assert(ResourceExists(SQUAD_PAD_CRACKED_ART[i]));
    for (int i = 0; i < SQUAD_PAD_STAR_RATINGS; i++) assert(ResourceExists(SQUAD_PAD_STAR_ART[i]));
    assert(ResourceExists(CACHE_RESOURCE("base_gold_star")));
    for (int r = RARITY_COMMON; r <= RARITY_MYTHIC; r++)
        assert(ResourceExists(SquadPadStyleFor((Rarity)r, true)->texture));
}

static void TestBasesFollowThePortraitFrame(void) {
    static const struct {
        Rarity drawn, played;
        bool ascended;
        const SquadPadStyle *base;
    } cases[] = {
        {RARITY_LEGENDARY, RARITY_RARE, false, &SQUAD_PAD_RARE_STYLE},
        {RARITY_LEGENDARY, RARITY_EPIC, false, &SQUAD_PAD_EPIC_STYLE},
        {RARITY_LEGENDARY, RARITY_LEGENDARY, false, &SQUAD_PAD_LEGENDARY_STYLE},
        {RARITY_LEGENDARY, RARITY_RARE, true, &SQUAD_PAD_MYTHIC_STYLE},
        {RARITY_EPIC, RARITY_UNCOMMON, false, &SQUAD_PAD_PLAIN_STYLES[RARITY_UNCOMMON]},
        {RARITY_MYTHIC, RARITY_MYTHIC, false, &SQUAD_PAD_MYTHIC_STYLE},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        Character ch = {
            .original_rarity = cases[i].drawn, .rarity = cases[i].played, .ascended = cases[i].ascended, .stars = 1
        };
        assert(PortraitFrame(PortraitRarityOf(&ch)) == CharacterShownRarity(&ch));
        assert(SquadPadStyleFor(CharacterShownRarity(&ch), true) == cases[i].base);
    }
}

static void TestShowOriginalRarity(bool on) {
    settings.switches[SETTINGS_SWITCH_ORIGINAL_RARITY] = on;
}

static void TestOriginalRarityChangesTheCardButNotTheStatsOrTheRules(void) {
    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    PvpSquadRules epics = {.max_rarity = RARITY_MYTHIC, .rarity_mask = PvpRarityBit(RARITY_EPIC)};
    ExpeditionTrait epic_or_better = {.kind = EXPEDITION_TRAIT_RARITY, .rarity = RARITY_EPIC, .count = 1};
    int redrawn = 0;
    const cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, catalog) {
        Character ch;
        Ability ability;
        CharacterParse(entry, &ch, &ability);
        ch.tier = GalleryLowestTier(&ch);
        ch.level = 1;
        int power = CharacterStatPower(&ch), health = CharacterStatHealth(&ch);
        bool pvp_epic = PvpRarityAllowed(&epics, &ch);
        bool expedition_epic = ExpeditionTraitMatches(&epic_or_better, &ch);
        assert(CharacterShownRarity(&ch) == ch.rarity);

        TestShowOriginalRarity(true);
        assert(CharacterShownRarity(&ch) == ch.original_rarity);
        assert(CharacterPlayedRarity(&ch) == ch.rarity);
        assert(CharacterStatPower(&ch) == power && CharacterStatHealth(&ch) == health);
        assert(PvpRarityAllowed(&epics, &ch) == pvp_epic && pvp_epic == (ch.rarity == RARITY_EPIC));
        assert(ExpeditionTraitMatches(&epic_or_better, &ch) == expedition_epic);
        assert(expedition_epic == (ch.rarity >= RARITY_EPIC));
        redrawn += ch.rarity != ch.original_rarity;
        ch.ascended = true;
        assert(CharacterShownRarity(&ch) == RARITY_MYTHIC);
        TestShowOriginalRarity(false);
    }
    assert(redrawn > 0);
    cJSON_Delete(root);
}

static void TestABaseStopsFittingItsHeroWhenOriginalRarityIsSwitched(void) {
    SquadPad demoted = {.played = RARITY_RARE, .original = RARITY_LEGENDARY, .shown = RARITY_RARE};
    SquadPad epic = {.played = RARITY_EPIC, .original = RARITY_EPIC, .shown = RARITY_EPIC};
    SquadPad empty = {0};
    assert(SquadPadShowsItsRarity(&demoted) && SquadPadShowsItsRarity(&epic) && SquadPadShowsItsRarity(&empty));
    TestShowOriginalRarity(true);
    assert(!SquadPadShowsItsRarity(&demoted) && SquadPadShowsItsRarity(&epic) && SquadPadShowsItsRarity(&empty));
    TestShowOriginalRarity(false);
}

static void TestBasesCarryTheOriginalStarsOnlyWithOriginalRarity(void) {
    static const struct {
        Rarity played, drawn;
        int stars;
        bool ascended;
        int shown;
    } cases[] = {
        {RARITY_RARE, RARITY_LEGENDARY, 1, false, 1},
        {RARITY_EPIC, RARITY_LEGENDARY, 2, false, 2},
        {RARITY_LEGENDARY, RARITY_LEGENDARY, 3, false, 3},
        {RARITY_RARE, RARITY_LEGENDARY, 2, true, 2},
        {RARITY_LEGENDARY, RARITY_EPIC, 0, false, 0},
        {RARITY_MYTHIC, RARITY_MYTHIC, 1, false, 0},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        Character ch = {
            .rarity = cases[i].played,
            .original_rarity = cases[i].drawn,
            .stars = cases[i].stars,
            .ascended = cases[i].ascended,
        };
        for (int original = 0; original < 2; original++) {
            TestShowOriginalRarity(original);
            SquadPad pad = {
                .style = SquadPadStyleFor(CharacterShownRarity(&ch), true),
                .original_stars = CharacterOriginalStars(&ch),
            };
            assert(SquadPadStarsShown(&pad) == (original ? cases[i].shown : 0));
            pad.style = SquadPadStyleFor(CharacterShownRarity(&ch), false);
            assert(SquadPadStarsShown(&pad) == 0);
        }
    }
    TestShowOriginalRarity(false);
}

static void TestLegendaryStars(void) {
    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    static const struct {
        const char *id;
        int stars;
    } cases[] = {
        {"UNIT_AVVARGOATLEGENDARY", 1},
        {"UNIT_KINGMARIC", 2},
        {"UNIT_GARAHEL", 3},
    };

    for (int i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++) {
        Character ch;
        Ability ability;
        CharacterParse(CatalogFindCharacter(catalog, cases[i].id), &ch, &ability);
        assert(ch.rarity == RARITY_LEGENDARY);
        assert(ch.stars == cases[i].stars);
    }

    assert(RarityBaseTier(RARITY_LEGENDARY) == 5);
    assert(RarityBaseTier(RARITY_MYTHIC) == 6);
    assert(RarityBaseTier(RARITY_EPIC) == 4);

    int ratings[4] = {0};
    cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, catalog) {
        Character ch;
        Ability ability;
        CharacterParse(entry, &ch, &ability);
        if (ch.original_rarity != RARITY_LEGENDARY) continue;
        assert(ch.stars >= 1 && ch.stars <= 3);
        ratings[ch.stars]++;
    }
    assert(ratings[1] > 0 && ratings[2] > 0 && ratings[3] > 0);
    cJSON_Delete(root);
}

static void TestCatalogStatGrowth(void) {
    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    Character ch;
    Ability ability;

    CharacterParse(CatalogFindCharacter(catalog, "UNIT_CARTASMUGGLER"), &ch, &ability);
    ch.tier = TIER_II;
    ch.level = 20;
    assert(CharacterStatPower(&ch) == 278);
    assert(CharacterStatHealth(&ch) == 534);

    CharacterParse(CatalogFindCharacter(catalog, "UNIT_ELVENMAGE"), &ch, &ability);
    ch.tier = TIER_II;
    ch.level = 25;
    assert(CharacterStatPower(&ch) == 395);
    assert(CharacterStatHealth(&ch) == 1278);

    cJSON_Delete(root);
}

static void TestLegendaryLevelCapsFollowTheirStars(void) {
    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    static const struct {
        const char *id;
        int tier_i_cap;
    } legendaries[] = {{"UNIT_SISTERNIGHTINGALE", 70}, {"UNIT_MERRILL", 75}, {"UNIT_VIVIENNE", 80}};
    for (size_t i = 0; i < sizeof(legendaries) / sizeof(legendaries[0]); i++) {
        Character ch;
        Ability ability;
        CharacterParse(CatalogFindCharacter(catalog, legendaries[i].id), &ch, &ability);
        for (int tier = TIER_I; tier <= TIER_IV; tier++) {
            const TierStats *st = &ch.stats[tier];
            assert(st->max_level == legendaries[i].tier_i_cap + 5 * tier);
            assert(TierPowerAtLevel(st, 1) == st->base_power && TierHealthAtLevel(st, 1) == st->base_health);
            assert(TierPowerAtLevel(st, st->max_level) == st->max_power);
            assert(TierHealthAtLevel(st, st->max_level) == st->max_health);
        }
    }
    cJSON_Delete(root);
}

static void TestTierStatsGrowEvenlyToTheCapAndOnThroughAscension(void) {
    Character hero;
    Ability ability;
    TestCharacter(&hero, &ability, "grower", "ABILITY_DAMAGE_ONE", TARGET_ONE, 0, 100);
    hero.stats[TIER_I].max_power = 10;
    hero.stats[TIER_I].max_health = 130;
    hero.stats[TIER_I].max_level = hero.stats[TIER_I].catalog_max_level = 4;
    static const int powers[] = {0, 3, 7, 10}, healths[] = {100, 110, 120, 130};
    for (int level = 1; level <= 4; level++) {
        hero.level = level;
        assert(CharacterLevelPower(&hero) == powers[level - 1] && CharacterLevelHealth(&hero) == healths[level - 1]);
    }

    GearApplyAscension(&hero);
    hero.level = hero.stats[TIER_I].max_level;
    assert(hero.level == 9 && CharacterLevelPower(&hero) == 27 && CharacterLevelHealth(&hero) == 180);
}

static const StatBudget TEST_STAT_BUDGET = {
    .scale_stats = true,
    .budget = 3000,
    .health_per_power = 5,
    .giant_budget_pct = 150,
    .pattern_power_cost_pct = {[TARGET_ONE] = 100, [TARGET_ROW] = 200, [TARGET_COLUMN] = 200, [TARGET_ALL] = 300},
    .aura_cost_pct = 50,
    .self_aura_share_pct = 20,
    .aura_matching_allies = 2,
    .aura_cap_pct = 100,
    .gear_cap_pct = 100,
    .formation_bonus_pct_per_hero = 5,
    .changer_cap_pct = 25,
    .rune_stat_share_pct = 100,
    .rune_initiative_share_pct = 100,
    .flat_resist_per_pct = 250,
    .gear_item_cap_pct = 1000,
    .gear_trigger_cap_pct = 1000,
    .rarity_budget_pct = {
        [RARITY_COMMON] = 50,
        [RARITY_UNCOMMON] = 60,
        [RARITY_RARE] = 70,
        [RARITY_EPIC] = 85,
        [RARITY_LEGENDARY] = 100,
        [RARITY_MYTHIC] = 110
    },
};

static void TestStatBudgetApply(bool giant, TargetPattern pattern, int aura_points, int *power, int *health) {
    StatBudgetKit kit = {
        .giant = giant,
        .pattern = pattern,
        .aura_points = aura_points,
        .hero_pct = STAT_BUDGET_NEUTRAL_HERO_PCT,
        .rarity_pct = STAT_BUDGET_NEUTRAL_RARITY_PCT,
    };
    StatBudgetStats grown = {.power = *power, .health = *health};
    StatBudgetApplyKit(&TEST_STAT_BUDGET, &kit, grown, power, health);
}

static void TestStatBudgetPricesEveryGrownHeroAtOneCostAndKeepsItsShape(void) {
    int weak_power = 100, weak_health = 500;
    int strong_power = 2000, strong_health = 20000;
    int giant_power = 100, giant_health = 500;
    int statless_power = 0, statless_health = 0;

    TestStatBudgetApply(false, TARGET_ONE, 0, &weak_power, &weak_health);
    TestStatBudgetApply(false, TARGET_ONE, 0, &strong_power, &strong_health);
    TestStatBudgetApply(true, TARGET_ONE, 0, &giant_power, &giant_health);
    TestStatBudgetApply(false, TARGET_ONE, 0, &statless_power, &statless_health);

    assert(weak_power == 300 && weak_health == 1500);
    assert(strong_power == 200 && strong_health == 2000);
    assert(giant_power == 450 && giant_health == 2250);
    assert(statless_power == 0 && statless_health == 0);
}

static void TestStatBudgetChargesPowerMoreTheMoreEnemiesItHits(void) {
    int single_power = 100, single_health = 500;
    int everyone_power = 100, everyone_health = 500;

    TestStatBudgetApply(false, TARGET_ONE, 0, &single_power, &single_health);
    TestStatBudgetApply(false, TARGET_ALL, 0, &everyone_power, &everyone_health);

    assert(single_power == 300 && single_health == 1500);
    assert(everyone_power == 150 && everyone_health == 750);
}

static void TestStatBudgetChargesForAuras(void) {
    PassiveMatchTerm no_terms[1] = {0};
    PassiveEffect effects[] = {
        {.kind = PASSIVE_STAT_PERCENT,
         .stats = PASSIVE_STAT_HEALTH | PASSIVE_STAT_POWER,
         .value_pct = 40,
         .recipient = {.scope = PASSIVE_SCOPE_ALLIES, .terms = no_terms}},
        {.kind = PASSIVE_STAT_PERCENT,
         .stats = PASSIVE_STAT_POWER,
         .value_pct = 100,
         .recipient = {.scope = PASSIVE_SCOPE_SELF, .terms = no_terms}},
        {.kind = PASSIVE_STAT_PERCENT_PER_MATCHING_ALLY,
         .stats = PASSIVE_STAT_HEALTH,
         .value_pct = 10,
         .recipient = {.scope = PASSIVE_SCOPE_ALLIES, .terms = no_terms}},
        {.kind = PASSIVE_INCOMING_TARGET_WEIGHT, .value_pct = 500},
    };
    PassiveCharacter passives = {.effects = effects, .effect_count = 4};
    assert(StatBudgetAuraPoints(&TEST_STAT_BUDGET, &passives) == (80 + 20 + 20) / 2);
    assert(StatBudgetAuraPoints(&TEST_STAT_BUDGET, NULL) == 0);

    effects[0].recipient.scope = PASSIVE_SCOPE_ENEMIES;
    passives.effect_count = 1;
    assert(StatBudgetAuraPoints(&TEST_STAT_BUDGET, &passives) == 0);

    int plain_power = 100, plain_health = 500;
    int aura_power = 100, aura_health = 500;
    TestStatBudgetApply(false, TARGET_ONE, 0, &plain_power, &plain_health);
    TestStatBudgetApply(false, TARGET_ONE, 100, &aura_power, &aura_health);
    assert(plain_power == 300 && plain_health == 1500);
    assert(aura_power == 200 && aura_health == 1000);
}

static void TestStatBudgetHandicapScalesOneHero(void) {
    static StatBudget budget;
    budget = TEST_STAT_BUDGET;
    budget.hero_count = 2;
    StrCopy(budget.heroes[0].id, sizeof(budget.heroes[0].id), "UNIT_A");
    StrCopy(budget.heroes[1].id, sizeof(budget.heroes[1].id), "UNIT_C");
    budget.heroes[0].budget_pct = 80;
    budget.heroes[1].budget_pct = 150;
    assert(StatBudgetHeroPct(&budget, "UNIT_A") == 80);
    assert(StatBudgetHeroPct(&budget, "UNIT_B") == STAT_BUDGET_NEUTRAL_HERO_PCT);
    assert(StatBudgetHeroPct(&budget, "UNIT_C") == 150);

    Character handicapped, unlisted;
    Ability handicapped_ability, unlisted_ability;
    TestCharacter(&handicapped, &handicapped_ability, "UNIT_C", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 500);
    TestCharacter(&unlisted, &unlisted_ability, "UNIT_B", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 500);
    int handicapped_power = 100, handicapped_health = 500;
    int unlisted_power = 100, unlisted_health = 500;
    StatBudgetApply(&budget, &handicapped, &handicapped_power, &handicapped_health);
    StatBudgetApply(&budget, &unlisted, &unlisted_power, &unlisted_health);
    assert(handicapped_power == 450 && handicapped_health == 2250);
    assert(unlisted_power == 300 && unlisted_health == 1500);

    Character weakened;
    Ability weakened_ability;
    TestCharacter(&weakened, &weakened_ability, "UNIT_A", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 500);
    assert(StatBudgetPotencyCutPct(&budget, &weakened) == 20);
    assert(StatBudgetPotencyCutPct(&budget, &handicapped) == 0);
    assert(StatBudgetPotencyCutPct(&budget, &unlisted) == 0);
}

static void TestPotencyCutWeakensStatusChancesAndAllyGrantsOnly(void) {
    Character stunner, drainer;
    Ability stunner_ability, drainer_ability;
    TestCharacter(&stunner, &stunner_ability, "stunner", "ABILITY_DAMAGE_HIGH_STUN_CHANCE", TARGET_ONE, 100, 500);
    TestCharacter(&drainer, &drainer_ability, "drainer", "attack_all_drain65_crit7", TARGET_ALL, 100, 500);
    SimUnit full_stunner = {.ch = &stunner};
    SimUnit cut_stunner = {.ch = &stunner, .potency_cut_pct = 50};
    SimUnit cut_drainer = {.ch = &drainer, .potency_cut_pct = 50};

    assert(SimUnitRecipe(&full_stunner) == SimRecipe(&stunner));
    assert(SimRecipe(&stunner)->hit.stun_pct == 75);
    assert(SimUnitRecipe(&cut_stunner)->hit.stun_pct == 38);

    const AbilityRecipe *cut = SimUnitRecipe(&cut_drainer);
    assert(cut->hit.drain_pct == 65);
    assert(SimRecipe(&drainer)->fx.ally_crit_pct == 7 && cut->fx.ally_crit_pct == 4);
}

static void TestStatBudgetHandicapTableIsSortedAndBounded(void) {
    const StatBudget *budget = StatBudgetEnsure();
    for (int i = 0; i < budget->hero_count; i++) {
        assert(i == 0 || strcmp(budget->heroes[i - 1].id, budget->heroes[i].id) < 0);
        assert(budget->heroes[i].budget_pct >= STAT_BUDGET_HERO_MIN_PCT);
        assert(budget->heroes[i].budget_pct <= STAT_BUDGET_HERO_MAX_PCT);
    }
}

static void TestStatBudgetCapsWhatAurasAdd(void) {
    static StatBudget capped;
    capped = TEST_STAT_BUDGET;
    capped.aura_cap_pct = 50;
    assert(StatBudgetCappedAuraPct(&capped, 85.0f) == 50.0f);
    assert(StatBudgetCappedAuraPct(&capped, 20.0f) == 20.0f);
    assert(StatBudgetCappedAuraPct(&capped, -30.0f) == -30.0f);

    PassiveMatchTerm no_terms[1] = {0};
    PassiveEffect effects[] = {
        {.kind = PASSIVE_STAT_PERCENT,
         .stats = PASSIVE_STAT_HEALTH | PASSIVE_STAT_POWER,
         .value_pct = 90,
         .recipient = {.scope = PASSIVE_SCOPE_ALLIES, .terms = no_terms}},
    };
    PassiveCharacter passives = {.effects = effects, .effect_count = 1};
    assert(StatBudgetAuraPoints(&TEST_STAT_BUDGET, &passives) == 90);
    assert(StatBudgetAuraPoints(&capped, &passives) == 50);

    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    static Character abelas;
    static Ability ability;
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    CharacterParse(CatalogFindCharacter((cJSON *)catalog, "UNIT_ABELAS"), &abelas, &ability);
    abelas.tier = abelas.max_tier;
    abelas.level = 1;
    static SimUnit units[SIM_UNIT_COUNT];
    PassiveManifestEnsure();
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        SimUnitsInit(units, 0, slot, slot == 0 ? &abelas : NULL, NULL);
        SimUnitsInit(units, 1, slot, NULL, NULL);
    }
    int own_power = units[0].power;
    SimUnitsBattleStartPassives(units, NULL);
    assert(units[0].power > own_power * 3 / 2);

    SimUnitsInit(units, 0, 0, &abelas, NULL);
    SimUnitsBattleStartPassives(units, &capped);
    assert(units[0].power == (int)lroundf(own_power * 1.5f));
    cJSON_Delete(root);
}

static void TestStatBudgetCountsAShareOfStatRunes(void) {
    static StatBudget shared;
    shared = TEST_STAT_BUDGET;
    shared.rune_stat_share_pct = 8;
    shared.rune_initiative_share_pct = 20;
    assert(StatBudgetRuneStat(&shared, 1000, 100) == 1080);
    assert(StatBudgetRuneStat(&shared, 1000, 50) == 1040);
    assert(StatBudgetRuneStat(&shared, 10000, 5) == 10040);
    assert(StatBudgetRuneStat(&shared, 1000, 0) == 1000 && StatBudgetRuneStat(&shared, 0, 100) == 0);
    assert(StatBudgetRuneStat(&shared, 3210, 100) > StatBudgetRuneStat(&shared, 3210, 50));
    assert(StatBudgetRuneStat(&TEST_STAT_BUDGET, 1234, 40) == RuneApplyPct(1234, 40));

    RuneBonus bonus = {.damage_shield = 10000, .damage_resist_pct = 75, .power_pct = 100, .stun_resist_pct = 60};
    StatBudgetLimitRuneBonus(&shared, &bonus);
    assert(bonus.damage_shield == 0 && bonus.damage_resist_pct == 6);
    assert(bonus.power_pct == 100 && bonus.stun_resist_pct == 60);

    assert(StatBudgetRuneInitiative(&shared, SIM_INIT_CLASS_SPAN) == 8);
    assert(StatBudgetRuneInitiative(&TEST_STAT_BUDGET, SIM_INIT_CLASS_SPAN) == SIM_INIT_CLASS_SPAN);
    static BattleSim plain, limited;
    memset(&plain, 0, sizeof(plain));
    memset(&limited, 0, sizeof(limited));
    plain.rng = limited.rng = 7;
    plain.units[0].init_class = limited.units[0].init_class = SIM_INIT_CLASS_MEDIUM;
    plain.rune_bonus[0].initiative_steps = limited.rune_bonus[0].initiative_steps = 1;
    limited.stat_budget = &shared;
    int whole_step = SimRollInitiative(&plain, &plain.units[0]);
    assert(whole_step - SimRollInitiative(&limited, &limited.units[0]) == SIM_INIT_CLASS_SPAN - 8);
}

static void TestStatBudgetCountsStatRunesAndDropsOnlyTheFlatShield(void) {
    RuneBonus bonus = {
        .power_pct = 100,
        .health_pct = 60,
        .damage_shield = 10000,
        .damage_resist_pct = 75,
        .retaliation_pct = 5,
        .initiative_steps = 1,
        .stun_resist_pct = 60,
        .slow_resist_pct = 50,
        .drain_resist_pct = 40,
        .gold_pct = 100,
        .curse_power_immune = true,
        .stealth = true,
        .perceptive = true,
    };
    bonus.target_level[0] = 6;
    StatBudgetLimitRuneBonus(&TEST_STAT_BUDGET, &bonus);
    assert(bonus.damage_shield == 0);
    assert(bonus.power_pct == 100 && bonus.health_pct == 60);
    assert(bonus.damage_resist_pct == 75 && bonus.retaliation_pct == 5);
    assert(bonus.initiative_steps == 1 && bonus.target_level[0] == 6 && bonus.gold_pct == 100);
    assert(bonus.stun_resist_pct == 60 && bonus.slow_resist_pct == 50 && bonus.drain_resist_pct == 40);
    assert(bonus.curse_power_immune && bonus.stealth && bonus.perceptive);

    int power_rune = -1, shield_rune = -1;
    for (int def = 0; def < RuneCatalogCount(); def++) {
        if (power_rune < 0 && RuneDefAt(def)->buff == RUNE_BUFF_POWER) power_rune = def;
        if (shield_rune < 0 && RuneDefAt(def)->buff == RUNE_BUFF_DAMAGE_SHIELD) shield_rune = def;
    }
    assert(power_rune >= 0 && shield_rune >= 0);
    static Player player;
    static BattleRoster roster;
    static SimUnit plain[SIM_UNIT_COUNT], runed[SIM_UNIT_COUNT];
    static BattleSim sim;
    memset(&player, 0, sizeof(player));
    memset(&roster, 0, sizeof(roster));
    for (int q = 0; q < PLAYER_MAX_SQUADS; q++)
        for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) player.squads[q][slot] = -1;
    Ability ability = {0};
    TestCharacter(&roster.chars[0], &ability, "UNIT_A", "ABILITY_DAMAGE", TARGET_ONE, 100, 500);
    roster.present[0] = true;
    roster.stat_budget = &TEST_STAT_BUDGET;
    BattleSimPreview(plain, &player, &roster);
    roster.rune_defs[0] = power_rune;
    roster.rune_defs[1] = shield_rune;
    roster.rune_def_count = 2;
    BattleSimPreview(runed, &player, &roster);
    assert(RuneDefAt(power_rune)->value > 0);
    assert(runed[SQUAD_SLOT_COUNT].power == RuneApplyPct(plain[SQUAD_SLOT_COUNT].power, RuneDefAt(power_rune)->value));

    BattleSimSetup(&sim, &player, &roster);
    assert(sim.rune_bonus[1].power_pct == RuneDefAt(power_rune)->value && sim.rune_bonus[1].damage_shield == 0);
    roster.stat_budget = NULL;
    BattleSimSetup(&sim, &player, &roster);
    assert(sim.rune_bonus[1].damage_shield == RuneDefAt(shield_rune)->value);
}

static void TestStatBudgetKeepsTheShareOfGrowthAHeroHasEarned(void) {
    Character hero;
    Ability ability;
    TestCharacter(&hero, &ability, "grower", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 500);
    hero.has_tier[TIER_I] = hero.has_tier[TIER_II] = true;
    hero.max_tier = TIER_II;
    hero.stats[TIER_I].max_power = 190;
    hero.stats[TIER_I].max_health = 950;
    hero.stats[TIER_I].max_level = hero.stats[TIER_I].catalog_max_level = 10;
    hero.stats[TIER_II] = (TierStats){
        .base_power = 200,
        .base_health = 1000,
        .max_power = 400,
        .max_health = 2000,
        .max_level = 11,
        .catalog_max_level = 11
    };
    StatBudgetStats grown = StatBudgetGrownStats(&hero);
    assert(grown.power == 400 && grown.health == 2000);

    static const struct {
        Tier tier;
        int level, power, health;
    } stages[] = {{TIER_I, 1, 75, 375}, {TIER_I, 10, 143, 713}, {TIER_II, 1, 150, 750}, {TIER_II, 11, 300, 1500}};
    for (size_t stage = 0; stage < sizeof(stages) / sizeof(stages[0]); stage++) {
        hero.tier = stages[stage].tier;
        hero.level = stages[stage].level;
        int power = CharacterStatPower(&hero), health = CharacterStatHealth(&hero);
        StatBudgetApply(&TEST_STAT_BUDGET, &hero, &power, &health);
        assert(power == stages[stage].power && health == stages[stage].health);
    }

    GearApplyAscension(&hero);
    assert(StatBudgetGrownStats(&hero).power == grown.power && StatBudgetGrownStats(&hero).health == grown.health);
    hero.level = hero.stats[TIER_II].max_level;
    int ascended_power = CharacterStatPower(&hero), ascended_health = CharacterStatHealth(&hero);
    StatBudgetApply(&TEST_STAT_BUDGET, &hero, &ascended_power, &ascended_health);
    assert(ascended_power == 375 && ascended_health == 1875);
}

static void TestStatBudgetGivesEachRarityItsShare(void) {
    static const struct {
        Rarity rarity;
        int power, health;
    } shares[] = {
        {RARITY_COMMON, 150, 750},
        {RARITY_UNCOMMON, 180, 900},
        {RARITY_RARE, 210, 1050},
        {RARITY_EPIC, 255, 1275},
        {RARITY_LEGENDARY, 300, 1500},
        {RARITY_MYTHIC, 330, 1650},
    };
    for (size_t i = 0; i < sizeof(shares) / sizeof(shares[0]); i++) {
        Character hero;
        Ability ability;
        TestCharacter(&hero, &ability, "ranked", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 500);
        hero.rarity = shares[i].rarity;
        int power = 100, health = 500;
        StatBudgetApply(&TEST_STAT_BUDGET, &hero, &power, &health);
        assert(power == shares[i].power && health == shares[i].health);
        assert(StatBudgetRarityPct(&TEST_STAT_BUDGET, hero.rarity) == TEST_STAT_BUDGET.rarity_budget_pct[hero.rarity]);
    }
}

static void TestStatBudgetGivesEveryRarityTheSameFormationBonus(void) {
    static SimUnit units[SIM_UNIT_COUNT];
    Character commons[4];
    Ability abilities[4];
    for (int levelled = 0; levelled < 2; levelled++) {
        memset(units, 0, sizeof(units));
        for (int slot = 0; slot < 4; slot++) {
            TestCharacter(&commons[slot], &abilities[slot], "common", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 1000);
            commons[slot].rarity = RARITY_COMMON;
            commons[slot].faction = FACTION_WHITE;
            SimUnitsInit(units, 0, slot, &commons[slot], NULL);
        }
        unsigned faction = 0;
        float bonus_pct = 0.0f;
        SimUnitsFormationBonus(units, 0, &faction, &bonus_pct, levelled ? &TEST_STAT_BUDGET : NULL);
        assert(fabsf(bonus_pct - (levelled ? 20.0f : 4.0f)) < 0.001f);
        assert(units[0].power == (levelled ? 120 : 104));
    }
}

static void TestStatBudgetCapsEventBuffs(void) {
    static SimUnit units[SIM_UNIT_COUNT];
    Character featured;
    Ability ability;
    BattleGameChanger changer = {.effect_count = 1, .effects[0] = {.health_pct = 300, .power_pct = 300}};
    for (int levelled = 0; levelled < 2; levelled++) {
        memset(units, 0, sizeof(units));
        TestCharacter(&featured, &ability, "featured", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 1000);
        featured.giant = true;
        SimUnitsInit(units, 0, SQUAD_SLOT_LARGE, &featured, NULL);
        SimUnitsGameChanger(units, &changer, levelled ? &TEST_STAT_BUDGET : NULL);
        assert(units[SQUAD_SLOT_LARGE].power == (levelled ? 125 : 400));
        assert(units[SQUAD_SLOT_LARGE].max_health == (levelled ? 1250 : 4000));
        assert(units[SQUAD_SLOT_LARGE].game_changer_applied);
    }
    assert(StatBudgetCappedChangerPct(&TEST_STAT_BUDGET, 10) == 10);
    assert(StatBudgetCappedChangerPct(&TEST_STAT_BUDGET, -50) == -50);
}

static void TestStatBudgetOnTheEnemyRosterLevelsBothSides(void) {
    static BattleRoster player, enemy;
    static BattleSim sim;
    memset(&player, 0, sizeof(player));
    memset(&enemy, 0, sizeof(enemy));
    TestCharacter(&player.chars[0], &player.abilities[0], "weak", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 500);
    TestCharacter(&enemy.chars[0], &enemy.abilities[0], "strong", "ABILITY_DAMAGE_ONE", TARGET_ONE, 2000, 20000);
    player.present[0] = enemy.present[0] = true;

    BattleSimRunRosters(&sim, &player, &enemy, 1);
    assert(sim.units[0].start_power == 100 && sim.units[SQUAD_SLOT_COUNT].start_power == 2000);

    enemy.stat_budget = &TEST_STAT_BUDGET;
    BattleSimRunRosters(&sim, &player, &enemy, 1);
    assert(sim.units[0].start_power == 300 && sim.units[SQUAD_SLOT_COUNT].start_power == 200);
    assert(sim.units[0].max_health * 2000 == sim.units[SQUAD_SLOT_COUNT].max_health * 1500);
}

static void TestOriginalStatsRulesTrimOnlyTheListedHeroes(void) {
    static StatBudget rules;
    rules = TEST_STAT_BUDGET;
    rules.scale_stats = false;
    rules.hero_count = 1;
    StrCopy(rules.heroes[0].id, sizeof(rules.heroes[0].id), "trimmed");
    rules.heroes[0].budget_pct = 80;
    assert(!StatBudgetIfScaling(&rules) && !StatBudgetIfScaling(NULL));
    assert(StatBudgetIfScaling(&TEST_STAT_BUDGET) == &TEST_STAT_BUDGET);

    static BattleRoster player, enemy;
    static BattleSim sim;
    memset(&player, 0, sizeof(player));
    memset(&enemy, 0, sizeof(enemy));
    TestCharacter(&player.chars[0], &player.abilities[0], "trimmed", "ABILITY_DAMAGE_ONE", TARGET_ONE, 105, 505);
    TestCharacter(&enemy.chars[0], &enemy.abilities[0], "strong", "ABILITY_DAMAGE_ONE", TARGET_ONE, 2000, 20000);
    player.present[0] = enemy.present[0] = true;

    int power = 105, health = 505;
    StatBudgetApply(&rules, &player.chars[0], &power, &health);
    assert(power == 84 && health == 404);
    power = 2000;
    health = 20000;
    StatBudgetApply(&rules, &enemy.chars[0], &power, &health);
    assert(power == 2000 && health == 20000);

    enemy.stat_budget = &rules;
    BattleSimRunRosters(&sim, &player, &enemy, 1);
    const SimUnit *trimmed = &sim.units[0], *strong = &sim.units[SQUAD_SLOT_COUNT];
    assert(trimmed->start_power == 84 && strong->start_power == 2000);
    assert(trimmed->potency_cut_pct == 20 && trimmed->passive_cut_pct == 20);
    assert(strong->potency_cut_pct == 0 && strong->passive_cut_pct == 0);
    assert(!sim.stat_budget);

    PassiveEffect aura = {.value_pct = 50.0f};
    assert(SimPassiveValuePct(strong, &aura) == 50.0f && SimPassiveValuePct(trimmed, &aura) == 40.0f);
    rules.scale_stats = true;
    assert(StatBudgetPassiveCutPct(&rules, &player.chars[0]) == 0);
    assert(StatBudgetPotencyCutPct(&rules, &player.chars[0]) == 20);
}

static void TestOriginalStatsRulesLeaveRunesAurasAndEventBuffsAlone(void) {
    static StatBudget rules;
    rules = TEST_STAT_BUDGET;
    rules.scale_stats = false;
    int shield_rune = -1;
    for (int def = 0; def < RuneCatalogCount() && shield_rune < 0; def++)
        if (RuneDefAt(def)->buff == RUNE_BUFF_DAMAGE_SHIELD) shield_rune = def;
    assert(shield_rune >= 0);

    static Player player;
    static BattleRoster roster;
    static BattleSim original, plain;
    memset(&player, 0, sizeof(player));
    memset(&roster, 0, sizeof(roster));
    for (int q = 0; q < PLAYER_MAX_SQUADS; q++)
        for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) player.squads[q][slot] = -1;
    Ability ability = {0};
    TestCharacter(&roster.chars[0], &ability, "UNIT_A", "ABILITY_DAMAGE", TARGET_ONE, 100, 500);
    roster.chars[0].rarity = RARITY_LEGENDARY;
    roster.present[0] = true;
    roster.rune_defs[0] = shield_rune;
    roster.rune_def_count = 1;

    BattleSimSetup(&plain, &player, &roster);
    roster.stat_budget = &rules;
    BattleSimSetup(&original, &player, &roster);
    assert(original.rune_bonus[1].damage_shield == RuneDefAt(shield_rune)->value);
    assert(original.formation_bonus_pct[1] == plain.formation_bonus_pct[1]);
    assert(original.units[SQUAD_SLOT_COUNT].power == plain.units[SQUAD_SLOT_COUNT].power);
    assert(original.units[SQUAD_SLOT_COUNT].max_health == plain.units[SQUAD_SLOT_COUNT].max_health);
}

static void TestStatBudgetTableLoads(void) {
    const StatBudget *budget = StatBudgetEnsure();
    assert(budget->budget > 0 && budget->giant_budget_pct >= 100);
    assert(budget->pattern_power_cost_pct[TARGET_ALL] >= budget->pattern_power_cost_pct[TARGET_ONE]);
}

#define TEST_SQUAD_META_SQUADS 3
#define TEST_SQUAD_META_WEIGHT_TOLERANCE 0.03

static SquadMeta test_squad_meta;

static void TestSquadMetaSolveCycle(float first_beats_second, float second_beats_third, float third_beats_first) {
    memset(&test_squad_meta, 0, sizeof(test_squad_meta));
    for (int squad = 0; squad < TEST_SQUAD_META_SQUADS; squad++) SquadMetaAdd(&test_squad_meta);
    SquadMetaRecord(&test_squad_meta, 0, 1, first_beats_second);
    SquadMetaRecord(&test_squad_meta, 1, 2, second_beats_third);
    SquadMetaRecord(&test_squad_meta, 2, 0, third_beats_first);
    SquadMetaSolve(&test_squad_meta);
}

static bool TestSquadMetaWeighs(int squad, double weight) {
    return fabs(test_squad_meta.weight[squad] - weight) < TEST_SQUAD_META_WEIGHT_TOLERANCE;
}

static void TestSquadMetaSplitsEvenlyWhenEverySquadHasAnEqualCounter(void) {
    TestSquadMetaSolveCycle(1.0f, 1.0f, 1.0f);
    assert(TestSquadMetaWeighs(0, 1.0 / 3.0) && TestSquadMetaWeighs(1, 1.0 / 3.0) && TestSquadMetaWeighs(2, 1.0 / 3.0));
    assert(SquadMetaBestWinShare(&test_squad_meta) <= SQUAD_META_EVEN_SHARE + SQUAD_META_SOLVER_TOLERANCE);
}

static void TestSquadMetaLeansOnTheCounterOfTheMostLopsidedMatchup(void) {
    TestSquadMetaSolveCycle(0.9f, 0.6f, 0.6f);
    assert(TestSquadMetaWeighs(0, 1.0 / 6.0) && TestSquadMetaWeighs(1, 1.0 / 6.0) && TestSquadMetaWeighs(2, 2.0 / 3.0));
    assert(SquadMetaBestWinShare(&test_squad_meta) <= SQUAD_META_EVEN_SHARE + SQUAD_META_SOLVER_TOLERANCE);
}

static void TestSquadMetaSettlesOnASquadNothingBeats(void) {
    TestSquadMetaSolveCycle(0.8f, 0.5f, 0.3f);
    assert(TestSquadMetaWeighs(0, 1.0) && TestSquadMetaWeighs(1, 0.0) && TestSquadMetaWeighs(2, 0.0));
}

static void TestSquadMetaWeighsEvenlyOverTheFirstSquadsOnly(void) {
    TestSquadMetaSolveCycle(1.0f, 1.0f, 1.0f);
    SquadMetaWeighEvenly(&test_squad_meta, 2);
    assert(test_squad_meta.weight[0] == 0.5 && test_squad_meta.weight[1] == 0.5 && test_squad_meta.weight[2] == 0.0);
    assert(fabs(SquadMetaWinShare(&test_squad_meta, 2) - 0.5) < 1e-9);
    assert(fabs(SquadMetaWinShare(&test_squad_meta, 0) - 0.75) < 1e-9);
}

static bool TestConsumeProfilesMatch(const ConsumeProfile *a, const ConsumeProfile *b) {
    return a->level_table == b->level_table && a->consume_table == b->consume_table &&
           a->progression == b->progression && a->archetype == b->archetype &&
           !memcmp(a->worth, b->worth, sizeof(a->worth));
}

static void TestCustomHeroesSoundLikeTheirLookDonorAndGrowLikeTheirStatDonor(void) {
    Battle *battle = calloc(1, sizeof(*battle));
    assert(battle);
    BattleAudioManifestLoad(battle, "data/unit_audio.json");
    PassiveManifestEnsure();
    cJSON *custom_root = JsonLoadFile(CUSTOM_HERO_CATALOG_PATH);
    cJSON *root = CharacterCatalogAddCustomHeroes(JsonLoadFile(HOD_CACHE "characters.json"));
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    int heroes = 0;
    cJSON *hero = NULL;
    cJSON_ArrayForEach(hero, cJSON_GetObjectItemCaseSensitive(custom_root, "characters")) {
        Character custom, base;
        Ability custom_ability, base_ability;
        const cJSON *custom_definition = CatalogFindCharacter(catalog, JsonStr(hero, "id"));
        assert(custom_definition);
        CharacterParse(custom_definition, &custom, &custom_ability);
        const cJSON *base_definition = CatalogFindCharacter(catalog, custom.based_on);
        assert(base_definition);
        CharacterParse(base_definition, &base, &base_ability);
        Character donor;
        Ability donor_ability;
        const cJSON *donor_definition = CatalogFindCharacter(catalog, JsonStr(custom_definition, "stats_from"));
        assert(donor_definition);
        CharacterParse(donor_definition, &donor, &donor_ability);
        assert(!base.based_on[0]);
        assert(!strcmp(CharacterDataId(&base), base.id));
        assert(!strcmp(CharacterDataId(&custom), base.id));
        custom.level = base.level = donor.level = 1;
        for (int tier = 0; tier < TIER_COUNT; tier++) {
            if (!custom.has_tier[tier]) continue;
            custom.tier = base.tier = donor.tier = (Tier)tier;
            assert(strcmp(custom.model_prefab[tier], base.model_prefab[tier]) != 0);
            assert(strcmp(custom.icon_prefab[tier], base.icon_prefab[tier]) != 0);
            assert(TestConsumeProfilesMatch(ConsumeProfileFor(&custom), ConsumeProfileFor(&donor)));

            SimUnit units[2 * SQUAD_SLOT_COUNT];
            SimUnitsInit(units, 0, 0, &custom, NULL);
            assert(units[0].passives == PassiveManifestFind(custom.id));

            assert(BattleAudioBindUnit(battle, 0, 0, &custom) == BattleAudioBindUnit(battle, 1, 0, &base));
            assert(!strcmp(battle->unit_audio[0][0].unit, custom.id));
            assert(!strcmp(battle->unit_audio[0][0].profile, battle->unit_audio[1][0].profile));
            assert(battle->unit_audio[0][0].attack_capable == battle->unit_audio[1][0].attack_capable);
        }
        heroes++;
    }
    assert(heroes > 0);
    cJSON_Delete(root);
    cJSON_Delete(custom_root);
    BattleAudioManifestUnload(battle);
    free(battle);
}

static Campaign *TestOneNodeCampaign(int xp) {
    Campaign *campaign = calloc(1, sizeof(*campaign));
    assert(campaign);
    campaign->map_count = 1;
    campaign->maps[0].node_count = 1;
    campaign->maps[0].nodes[0].xp = xp;
    campaign->maps[0].nodes[0].wins_to_master = 3;
    return campaign;
}

static Player TestStarterPlayer(void) {
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", "data/new_player.json");
    assert(player.roster_count > 0);
    return player;
}

static void TestBattlesGrantTheirXpToEverySquadHero(void) {
    enum { NODE_XP = 20, LEVEL_TWO_FLOOR = 11, LEVEL_THREE_FLOOR = 36 };
    Player player = TestStarterPlayer();
    Campaign *campaign = TestOneNodeCampaign(NODE_XP);
    int squad_size = PlayerSquadCount(&player, player.current_squad);
    assert(squad_size > 0);

    BattleRewardResult loss = CampaignResolveBattle(&player, campaign, 0, 0, false, 0);
    assert(loss.resolved && loss.squad_leveling.count == squad_size);
    for (int i = 0; i < loss.squad_leveling.count; i++) {
        const BattleHeroLeveling *hero = &loss.squad_leveling.heroes[i];
        assert(hero->post.xp == hero->pre.xp && hero->post.level == hero->pre.level);
    }

    BattleRewardResult win = CampaignResolveBattle(&player, campaign, 0, 0, true, 0);
    assert(win.resolved && win.xp_reward == NODE_XP && win.squad_leveling.count == squad_size);
    for (int i = 0; i < win.squad_leveling.count; i++) {
        const BattleHeroLeveling *hero = &win.squad_leveling.heroes[i];
        const Character *ch = &player.roster[hero->roster_index];
        assert(PlayerSquadUnitAt(&player, player.current_squad, hero->slot) == hero->roster_index);
        assert(hero->pre.level == 1 && hero->pre.xp == 0);
        assert(hero->post.xp == NODE_XP && ch->xp == NODE_XP);
        assert(hero->post.level == 2 && ch->level == 2);
        assert(hero->post.band_low == LEVEL_TWO_FLOOR && hero->post.band_high == LEVEL_THREE_FLOOR);
        assert(hero->post.power == CharacterStatPower(ch) && hero->post.power > hero->pre.power);
        assert(hero->post.health == CharacterStatHealth(ch) && hero->post.health > hero->pre.health);
    }

    BattleResultsFlow flow;
    BattleResultsFlowInitialize(&flow);
    BattleResultsFlowStart(
        &flow,
        (BattleResultsPresentation){
            .victory = true,
            .first_win = win.first_win,
            .player_level_pre = win.player_level_pre,
            .player_level_post = win.player_level_post,
            .squad = win.squad_leveling,
        }
    );
    assert(flow.stage == BATTLE_RESULTS_PLAYER_LEVEL);
    BattleResultsAdvance(&flow);
    for (int i = 0; i < squad_size; i++) {
        const BattleHeroLeveling *shown = BattleResultsFlowLevelUpHero(&flow);
        assert(flow.stage == BATTLE_RESULTS_HERO_LEVEL && shown == &flow.presentation.squad.heroes[i]);
        assert(flow.hero_level.value == 0.0f && flow.hero_level.max == LEVEL_TWO_FLOOR);
        int ease_steps = (int)(HERO_LEVEL_XP_EASE_SECONDS / 0.1f) + 1;
        for (int step = 0; step < ease_steps; step++) BattleResultsFlowUpdate(&flow, 0.1f, false);
        assert(flow.hero_level.crossed_level && flow.hero_level.min == LEVEL_TWO_FLOOR);
        for (int step = 0; step < ease_steps; step++) BattleResultsFlowUpdate(&flow, 0.1f, false);
        assert(flow.hero_level.value == NODE_XP && flow.hero_level.max == LEVEL_THREE_FLOOR);
        BattleResultsAdvance(&flow);
    }
    assert(flow.stage == BATTLE_RESULTS_NODE_COMPLETION && !BattleResultsFlowLevelUpHero(&flow));

    Character *capped = &player.roster[win.squad_leveling.heroes[0].roster_index];
    capped->level = capped->stats[capped->tier].max_level;
    capped->xp = ConsumeHeroLevelXp(capped, capped->level);
    int capped_xp = capped->xp;
    BattleRewardResult repeat = CampaignResolveBattle(&player, campaign, 0, 0, true, 0);
    assert(repeat.squad_leveling.heroes[0].post.maxed);
    assert(capped->xp == capped_xp && capped->level == capped->stats[capped->tier].max_level);

    free(campaign);
    PlayerUnloadRoster(&player);
}

static void TestFxPresetLiveEmitterSizes(void) {
    cJSON *root = JsonLoadFile("data/fx_presets.json");
    assert(root);
    cJSON *presets = cJSON_GetObjectItemCaseSensitive(root, "presets");
    assert(cJSON_IsArray(presets));

    int checked = 0;
    cJSON *preset = NULL;
    cJSON_ArrayForEach(preset, presets) {
        cJSON *emitters = cJSON_GetObjectItemCaseSensitive(preset, "emitters");
        assert(cJSON_IsArray(emitters));
        cJSON *emitter = NULL;
        cJSON_ArrayForEach(emitter, emitters) {
            if (JsonInt(emitter, "count") <= 0 && JsonFloat(emitter, "rate") <= 0) continue;
            float size0 = JsonFloat(emitter, "size0");
            float size1 = JsonFloat(emitter, "size1");
            assert(size0 > 0 || size1 > 0);
            checked++;
        }
    }
    assert(checked > 0);
    cJSON_Delete(root);
}

static void TestGeneratedFxCurvesAndDragonJet(void) {
    Battle *battle = calloc(1, sizeof(*battle));
    assert(battle);
    BattleFxRegistryLoad(battle, "data/fx_presets.json");

    const FxPreset *dragon = BattleFxFindPreset(battle, "vfx_dragonfire_pre");
    assert(dragon);
    const FxEmitter *fire = NULL, *beam = NULL;
    for (int i = 0; i < dragon->em_count; i++) {
        const FxEmitter *emitter = &dragon->em[i];
        if (strstr(emitter->tex, "Fire_Still01")) fire = emitter;
        if (emitter->box.z > 0.9f && emitter->orient == 2) beam = emitter;
    }
    assert(fire && fire->size0 == 8.0f && fire->size1 == 12.0f);
    assert(fire->size_end == 0.0f && fire->size_curve.count == 3);
    assert(fabsf(FxCurveSample(&fire->size_curve, 0.0f, 1.0f) - 0.023579f) < 0.00001f);
    assert(fire->size1 * FxCurveSample(&fire->size_curve, 1.0f, 1.0f) < 7.5f);
    assert(beam && beam->dir.z < -0.9f && beam->size_curve.count == 2);

    BattleFxBurstDirected(battle, "vfx_dragonfire_pre", (Vector3){0}, (Vector3){1, 0, 0});
    int directed_instance = -1;
    for (int i = 0; i < FX_MAX_INSTANCES; i++)
        if (battle->fxi[i].alive && battle->fxi[i].directed) directed_instance = i;
    assert(directed_instance >= 0);
    Vector3 facing = Vector3RotateByQuaternion((Vector3){0, 0, -1}, battle->fxi[directed_instance].rotation);
    assert(facing.x > 0.999f && fabsf(facing.y) < 0.001f && fabsf(facing.z) < 0.001f);

    const FxPreset *inquisitor = BattleFxFindPreset(battle, "fx_abelas_pre");
    assert(inquisitor);
    bool found_keyout_smoke = false;
    for (int i = 0; i < inquisitor->em_count; i++) {
        const FxEmitter *emitter = &inquisitor->em[i];
        if (emitter->keyout == 1) {
            found_keyout_smoke = true;
            assert(emitter->alpha_curve.count >= 2 && emitter->max_screen_size > 0.0f);
        }
    }
    assert(found_keyout_smoke);

    for (int p = 0; p < battle->fx_reg_count; p++)
        for (int e = 0; e < battle->fx_reg[p].pre.em_count; e++) {
            const FxEmitter *emitter = &battle->fx_reg[p].pre.em[e];
            assert(emitter->size_end <= 8.0f);
            assert(emitter->size_curve.count <= FX_MAX_CURVE_KEYS);
            assert(emitter->alpha_curve.count <= FX_MAX_CURVE_KEYS);
            assert(emitter->color_curve.count <= FX_MAX_CURVE_KEYS);
            assert(emitter->rate_curve.count <= FX_MAX_CURVE_KEYS);
        }

    if (battle->fx_reg) MemFree(battle->fx_reg);
    if (battle->fx_alias) MemFree(battle->fx_alias);
    free(battle);
}

static bool TestPortraitHasPaintedStars(const char *ref, int stars) {
    Image painted = ResourceLoadImage(ref);
    ImageFormat(&painted, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Image filled = ImageCopy(painted);
    PortraitPaintOverPaintedStars(&filled, stars);
    size_t bytes = (size_t)painted.width * (size_t)painted.height * sizeof(Color);
    bool changed = memcmp(painted.data, filled.data, bytes) != 0;
    if (changed) fprintf(stderr, "portrait with painted stars has no baked star fill: %s\n", ref);
    UnloadImage(filled);
    UnloadImage(painted);
    return changed;
}

static void TestPortraitCoverage(void) {
    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    assert(root);
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    assert(cJSON_IsArray(catalog));

    int checked = 0;
    cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, catalog) {
        Character ch;
        Ability ability;
        CharacterParse(entry, &ch, &ability);
        const char *overlay = PortraitOverlayRef(PortraitRarityOf(&ch));
        if (overlay && !ResourceExists(overlay)) fprintf(stderr, "missing portrait frame: %s\n", overlay);
        assert(!overlay || ResourceExists(overlay));
        if (overlay) {
            const PortraitOverlay *frame = PortraitOverlayFor(PortraitRarityOf(&ch));
            Rectangle art = PortraitArtRect(RARITY_COMMON);
            assert(frame && frame->window.x == art.x && frame->window.y == art.y);
            assert(frame->window.width == art.width && frame->window.height == art.height);
        }
        for (int tier = 0; tier < TIER_COUNT; tier++) {
            assert(ch.icon_prefab[tier][0]);
            const char *ref = GuiPortraitRef(ch.icon_prefab[tier]);
            if (!ResourceExists(ref)) fprintf(stderr, "missing portrait: %s\n", ref);
            assert(ResourceExists(ref));
            if (PortraitRarityOf(&ch).painted == RARITY_LEGENDARY &&
                !ResourceExists(PortraitStarFillRef(ch.icon_prefab[tier])))
                assert(!TestPortraitHasPaintedStars(ref, PortraitRarityOf(&ch).painted_stars));
            checked++;
        }
    }

    assert(checked == cJSON_GetArraySize(catalog) * TIER_COUNT);
    cJSON_Delete(root);
}

static const char *TestLocaleFile(const char *locale) {
    const LocLanguage *language = LocLanguageForLocale(locale);
    return language ? language->file : NULL;
}

static void TestSystemLocalesPickTheirOriginalLocalization(void) {
    assert(!strcmp(TestLocaleFile("en-US"), "Loc_ENG_US.txt"));
    assert(!strcmp(TestLocaleFile("fr_FR.UTF-8"), "Loc_FRE_FR.txt"));
    assert(!strcmp(TestLocaleFile("de"), "Loc_GER_DE.txt"));
    assert(!strcmp(TestLocaleFile("pt-BR"), "Loc_POR_BR.txt"));
    assert(!strcmp(TestLocaleFile("ru-RU"), "Loc_RUS_RU.txt"));
    assert(!strcmp(TestLocaleFile("ja-JP"), "Loc_JPN_JP.txt"));
    assert(!strcmp(TestLocaleFile("zh-Hans-CN"), "Loc_CHS_CN.txt"));
    assert(!strcmp(TestLocaleFile("zh-Hant-TW"), "Loc_CHT_CN.txt"));
    assert(!strcmp(TestLocaleFile("zh_TW"), "Loc_CHT_CN.txt"));
    assert(!strcmp(TestLocaleFile("zh-CN"), "Loc_CHS_CN.txt"));
    assert(TestLocaleFile("sv-SE") == NULL);
    assert(TestLocaleFile("english") == NULL);
}

static void TestFontCoversEveryGlyphOfTheLoadedLanguage(void) {
    Loc saved = loc;
    loc = (Loc){0};
    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_JPN_JP.txt");
    static int codepoints[FONT_GLYPH_CAP];
    int count = FontCodepoints(codepoints, FNT_MENU);
    assert(count > FONT_DENSE_GLYPHS && count < FONT_GLYPH_CAP);
    bool found = false;
    for (int i = 0; i < count; i++) found |= codepoints[i] == 0x30AD;
    assert(found);
    LocUnload();
    loc = saved;
}

static void TestLocalizationLayersProjectStringsOverTheOriginalTable(void) {
    Loc saved = loc;
    loc = (Loc){0};
    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_ENG_US.txt");
    assert(!strcmp(LocGet("OPTIONS_MORE_TITLE"), "More"));
    assert(!strcmp(LocGet("options_more_title"), "More"));
    assert(!strcmp(LocGet("HODA_OPTIONS_LANGUAGE"), "Language"));
    assert(!strcmp(LocGet("HODA_NO_SUCH_KEY"), ""));
    char text[64];
    LocFormat1(text, sizeof(text), "OPTIONS_PLAYER_ID", "42");
    assert(!strcmp(text, "Player ID: 42"));
    LocUnload();
    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_GER_DE.txt");
    assert(!strcmp(LocGet("HODA_OPTIONS_LANGUAGE"), "Sprache"));
    LocUnload();
    loc = saved;
}

static bool HasNonAscii(const char *text) {
    for (const unsigned char *c = (const unsigned char *)text; *c; c++)
        if (*c >= 0x80) return true;
    return false;
}

static bool TestFontIncludesCodepoint(int codepoint) {
    static int codepoints[FONT_GLYPH_CAP];
    static int count;
    static const LocEntry *collected_from;
    static int collected_count;
    static bool collected;
    if (!collected || collected_from != loc.entries || collected_count != loc.count) {
        count = FontCodepoints(codepoints, FNT_MENU);
        collected = true;
        collected_from = loc.entries;
        collected_count = loc.count;
    }
    for (int i = 0; i < count; i++)
        if (codepoints[i] == codepoint) return true;
    return false;
}

static int TestUtf8Codepoint(const unsigned char *text, int *bytes) {
    unsigned char a = text[0];
    if (a < 0x80) {
        *bytes = 1;
        return a;
    }
    int n = a < 0xE0 ? 2 : a < 0xF0 ? 3 : a < 0xF8 ? 4 : 0;
    if (!n) return -1;
    int value = a & (0x7F >> n);
    for (int i = 1; i < n; i++) {
        if ((text[i] & 0xC0) != 0x80) return -1;
        value = (value << 6) | (text[i] & 0x3F);
    }
    *bytes = n;
    return value;
}

static void TestRichText(const char *text) {
    const char *cursor = text;
    int steps = 0;
    while (*cursor) {
        HeroesRichToken token = HeroesRichNextToken(cursor, WHITE);
        assert(token.kind != HEROES_RICH_END && token.bytes > 0);
        assert(!(token.kind == HEROES_RICH_TEXT && *cursor == '<'));
        cursor += token.bytes;
        assert(++steps <= (int)strlen(text));
    }

    for (const unsigned char *c = (const unsigned char *)text; *c;) {
        int bytes = 0;
        int codepoint = TestUtf8Codepoint(c, &bytes);
        assert(codepoint >= 0 && codepoint != 0xFFFD);
        if (codepoint >= 0x80) assert(TestFontIncludesCodepoint(codepoint));
        c += bytes;
    }
}

static void TestRichTextParserFallback(void) {
    HeroesRichToken token = HeroesRichNextToken("<Color=green>text</Color>", WHITE);
    assert(token.kind == HEROES_RICH_COLOR_OPEN && token.bytes == 13);
    assert(ColorIsEqual(token.color, HEROES_RICH_GREEN_ON_DARK));
    token = HeroesRichNextToken("<color=\"orange\">text", WHITE);
    assert(token.kind == HEROES_RICH_COLOR_OPEN && token.color.r == 255 && token.color.g == 165);
    token = HeroesRichNextToken("<unknown>", WHITE);
    assert(token.kind == HEROES_RICH_TEXT && token.bytes == 1);

    assert(TestFontIncludesCodepoint(0x00A0));
    assert(TestFontIncludesCodepoint(0x00AB));
    assert(TestFontIncludesCodepoint(0x00BB));
    assert(TestFontIncludesCodepoint(0x2212));
}

static void TestCharacterTextResolvesInEveryLanguage(void) {
    cJSON *root = CharacterCatalogAddCustomHeroes(JsonLoadFile(HOD_CACHE "characters.json"));
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    for (int language = 0; language < LocLanguageCount(); language++) {
        char path[LOC_PATH_CAP];
        LocLanguagePath(LocLanguageAt(language), path, sizeof(path));
        LocLoad(path);
        cJSON *entry = NULL;
        cJSON_ArrayForEach(entry, catalog) {
            Character ch;
            Ability ability;
            CharacterParse(entry, &ch, &ability);
            for (int tier = 0; tier < TIER_COUNT; tier++)
                if (ch.has_tier[tier]) assert(CharacterTierName(&ch, (Tier)tier) != ch.name);
            assert(CharacterAbilityText(&ability) != ability.text);
            if (ch.equipped_rune[0]) assert(CharacterLocText(ch.equipped_rune)[0]);
            if (ch.target_weight[0]) assert(CharacterLocText(ch.target_weight)[0]);
            for (int g = 0; g < ch.group_count; g++) assert(CharacterGroupTitle(ch.groups[g]) != ch.groups[g]);
            ch.tier = ch.max_tier;
            ch.level = 1;
            HeroCard card = {0};
            HeroCardBuild(&card, &ch);
            size_t description = strlen(CharacterAbilityText(&ability)) + 2 +
                                 strlen(CharacterLocText(ch.equipped_rune)) + 2 +
                                 strlen(CharacterLocText(ch.target_weight));
            assert(description < sizeof(card.description));
        }
        LocUnload();
    }
    cJSON_Delete(root);
}

static void TestCharacterTextCoverage(void) {
    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    assert(root && JsonInt(root, "version") >= 2);
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    assert(cJSON_IsArray(catalog) && cJSON_GetArraySize(catalog) == 676);

    int checked = 0;
    cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, catalog) {
        Character ch;
        Ability ability;
        CharacterParse(entry, &ch, &ability);
        assert(ch.id[0] && ch.name[0] && HasNonAscii(CharacterTierName(&ch, ch.max_tier)));
        assert(ability.key[0] && ability.text[0] && HasNonAscii(CharacterAbilityText(&ability)));
        assert(ability.mechanics != 0);
        assert(!!(ability.mechanics & ABILITY_ATTACK) != !!(ability.mechanics & ABILITY_ATTACK_NONE));
        ch.tier = TIER_I;
        ch.level = 1;
        HeroCard card = {0};
        HeroCardBuild(&card, &ch);
        TestRichText(card.info);
        TestRichText(card.description);
        checked++;
    }
    assert(checked == 676);
    LocUnload();

    Character ch;
    Ability ability;
    CharacterParse(CatalogFindCharacter(catalog, "UNIT_SHAPESHIFTERMORRIGANI"), &ch, &ability);
    assert(ability.mechanics & ABILITY_POWER_DRAIN);
    CharacterParse(CatalogFindCharacter(catalog, "UNIT_SHAPESHIFTERMORRIGANII"), &ch, &ability);
    assert(!(ability.mechanics & ABILITY_POWER_DRAIN));
    assert(ability.mechanics & ABILITY_GAIN_POWER_ALLIES);
    CharacterParse(CatalogFindCharacter(catalog, "UNIT_NECROMANCERDORIAN"), &ch, &ability);
    assert((ability.mechanics & (ABILITY_CURSE_HEALTH | ABILITY_STUN)) == (ABILITY_CURSE_HEALTH | ABILITY_STUN));
    assert(!(ability.mechanics & ABILITY_POWER_DRAIN));
    CharacterParse(CatalogFindCharacter(catalog, "UNIT_LAMBERTVANREEVES"), &ch, &ability);
    assert(ability.mechanics & ABILITY_GAIN_POWER_ALLIES);
    CharacterParse(CatalogFindCharacter(catalog, "UNIT_THORNTON"), &ch, &ability);
    assert(
        (ability.mechanics & (ABILITY_CURSE_POWER | ABILITY_MULTIATTACK)) == (ABILITY_CURSE_POWER | ABILITY_MULTIATTACK)
    );
    assert(strstr(ability.text, "Chance for second attack"));

    cJSON_Delete(root);
}

static void TestAbilityMechanicParsing(void) {
    static const struct {
        const char *name;
        unsigned mechanic;
    } cases[] = {
        {"ATTACK", ABILITY_ATTACK},
        {"ATTACK_NONE", ABILITY_ATTACK_NONE},
        {"POWER_DRAIN", ABILITY_POWER_DRAIN},
        {"STUN", ABILITY_STUN},
        {"SLOW", ABILITY_SLOW},
        {"CURSE_POWER", ABILITY_CURSE_POWER},
        {"CURSE_HEALTH", ABILITY_CURSE_HEALTH},
        {"HEAL_ALLIES", ABILITY_HEAL_ALLIES},
        {"HEAL_SELF", ABILITY_HEAL_SELF},
        {"GAIN_POWER_ALLIES", ABILITY_GAIN_POWER_ALLIES},
        {"GAIN_POWER_SELF", ABILITY_GAIN_POWER_SELF},
        {"MULTIATTACK", ABILITY_MULTIATTACK},
        {"MARK", ABILITY_MARK},
        {"LEVY", ABILITY_LEVY},
        {"ASSASSINATE", ABILITY_ASSASSINATE},
        {"ATTACK_FRIENDLY", ABILITY_ATTACK_FRIENDLY},
        {"DAMAGE_SELF", ABILITY_DAMAGE_SELF},
        {"LOSE_POWER_SELF", ABILITY_LOSE_POWER_SELF},
        {"SLOW_ALLIES", ABILITY_SLOW_ALLIES},
        {"GAIN_CRIT_ALLIES", ABILITY_GAIN_CRIT_ALLIES},
        {"CURSE_TWO_ROUNDS", ABILITY_CURSE_TWO_ROUNDS},
        {"GAIN_DAMAGE_ALLIES", ABILITY_GAIN_DAMAGE_ALLIES},
        {"GAIN_DAMAGE_SELF", ABILITY_GAIN_DAMAGE_SELF},
    };
    for (int i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++)
        assert(AbilityMechanicFromString(cases[i].name) == cases[i].mechanic);
    assert(AbilityMechanicFromString("UNKNOWN") == 0);
}

static unsigned RecipeMechanics(const AbilityRecipe *recipe) {
    unsigned mechanics = ABILITY_ATTACK;
    if (recipe->hit.drain_pct || recipe->effect.drain_pct || recipe->followup.drain_pct)
        mechanics |= ABILITY_POWER_DRAIN;
    if (recipe->hit.stun_pct || recipe->effect.stun_pct || recipe->followup.stun_pct) mechanics |= ABILITY_STUN;
    if (recipe->hit.slow_pct || recipe->effect.slow_pct || recipe->followup.slow_pct) mechanics |= ABILITY_SLOW;
    if (recipe->hit.curse_power_pct || recipe->effect.curse_power_pct || recipe->followup.curse_power_pct)
        mechanics |= ABILITY_CURSE_POWER;
    if (recipe->hit.curse_health_pct || recipe->effect.curse_health_pct || recipe->followup.curse_health_pct)
        mechanics |= ABILITY_CURSE_HEALTH;
    if (recipe->fx.ally_heal_pct) mechanics |= ABILITY_HEAL_ALLIES;
    if (recipe->fx.self_heal_pct || recipe->hit.self_heal_pct || recipe->effect.self_heal_pct ||
        recipe->followup.self_heal_pct)
        mechanics |= ABILITY_HEAL_SELF;
    if (recipe->fx.ally_power_pct || recipe->fx.ally_power_from_actor_pct) mechanics |= ABILITY_GAIN_POWER_ALLIES;
    if (recipe->fx.self_power_pct > 0) mechanics |= ABILITY_GAIN_POWER_SELF;
    if (recipe->fx.self_power_pct < 0) mechanics |= ABILITY_LOSE_POWER_SELF;
    if (recipe->fx.self_damage_pct < 0) mechanics |= ABILITY_DAMAGE_SELF;
    if (recipe->fx.ally_slow_amt < 0) mechanics |= ABILITY_SLOW_ALLIES;
    if (recipe->fx.ally_crit_pct > 0) mechanics |= ABILITY_GAIN_CRIT_ALLIES;
    if (recipe->fx.ally_damage_bonus_pct > 0) mechanics |= ABILITY_GAIN_DAMAGE_ALLIES;
    if (recipe->fx.self_damage_bonus_pct > 0) mechanics |= ABILITY_GAIN_DAMAGE_SELF;
    if (recipe->hit.curse_turns > 1 || recipe->effect.curse_turns > 1 || recipe->followup.curse_turns > 1)
        mechanics |= ABILITY_CURSE_TWO_ROUNDS;
    if (recipe->followup_count && !recipe->followup.status_only) mechanics |= ABILITY_MULTIATTACK;
    if (recipe->hit.mark_pct || recipe->effect.mark_pct || recipe->followup.mark_pct) mechanics |= ABILITY_MARK;
    if (recipe->hit.levy_pct || recipe->effect.levy_pct || recipe->followup.levy_pct) mechanics |= ABILITY_LEVY;
    if (recipe->hit.assassinate_pct || recipe->effect.assassinate_pct || recipe->followup.assassinate_pct)
        mechanics |= ABILITY_ASSASSINATE;
    if (recipe->fx.ally_damage_pct || recipe->effect.target == RECIPE_TARGET_ONE_ALLY ||
        recipe->followup.target == RECIPE_TARGET_ONE_ALLY)
        mechanics |= ABILITY_ATTACK_FRIENDLY;
    return mechanics;
}

static void TestExactRecipesMatchDescriptions(void) {
    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    unsigned core = ABILITY_POWER_DRAIN | ABILITY_STUN | ABILITY_SLOW | ABILITY_CURSE_POWER | ABILITY_CURSE_HEALTH |
                    ABILITY_HEAL_ALLIES | ABILITY_HEAL_SELF | ABILITY_GAIN_POWER_ALLIES | ABILITY_GAIN_POWER_SELF |
                    ABILITY_MULTIATTACK | ABILITY_MARK | ABILITY_LEVY | ABILITY_ASSASSINATE | ABILITY_ATTACK_FRIENDLY |
                    ABILITY_DAMAGE_SELF | ABILITY_LOSE_POWER_SELF | ABILITY_SLOW_ALLIES | ABILITY_GAIN_CRIT_ALLIES |
                    ABILITY_CURSE_TWO_ROUNDS | ABILITY_GAIN_DAMAGE_ALLIES | ABILITY_GAIN_DAMAGE_SELF;
    cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, catalog) {
        Character ch;
        Ability ability;
        CharacterParse(entry, &ch, &ability);
        const AbilityRecipe *recipe = SimExactRecipe(&ch);
        if (recipe == &SIM_RECIPE_DEFAULT) continue;
        unsigned expected = ability.mechanics & core;
        unsigned implemented = RecipeMechanics(recipe) & core;
        unsigned missing = expected & ~implemented;
        unsigned extra = implemented & ~expected;
        if (missing) fprintf(stderr, "recipe missing mechanics: %s (%s) mask=%u\n", ch.id, ability.key, missing);
        if (extra) fprintf(stderr, "recipe has extra mechanics: %s (%s) mask=%u\n", ch.id, ability.key, extra);
        assert(missing == 0);
        assert(extra == 0);
    }
    cJSON_Delete(root);
}

static void TestGeneratedRecipeCoverage(void) {
    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    char keys[421][128] = {{0}};
    int key_count = 0, generated_count = 0;
    cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, catalog) {
        Character ch;
        Ability ability;
        CharacterParse(entry, &ch, &ability);
        bool seen = false;
        for (int i = 0; i < key_count; i++)
            if (!strcmp(keys[i], ability.key)) seen = true;
        if (seen) continue;
        assert(key_count < 421);
        StrCopy(keys[key_count++], sizeof(keys[0]), ability.key);
        const AbilityRecipe *recipe = SimRecipe(&ch);
        assert(recipe != &SIM_RECIPE_DEFAULT);
        if (recipe->generated) generated_count++;
    }
    assert(key_count == 421);
    assert(generated_count >= 300);
    cJSON_Delete(root);
}

static void CheckExactRecipe(const cJSON *catalog, const char *id, int *checked) {
    cJSON *def = CatalogFindCharacter(catalog, id);
    assert(def != NULL);
    Character ch;
    Ability ability;
    CharacterParse(def, &ch, &ability);
    assert(SimExactRecipe(&ch) != &SIM_RECIPE_DEFAULT);
    (*checked)++;
}

static void TestRecipeCoverage(void) {
    cJSON *catalog_root = JsonLoadFile(HOD_CACHE "characters.json");
    cJSON *player_root = JsonLoadFile(HOD_CACHE "player_starter.json");
    cJSON *campaign_root = JsonLoadFile("data/campaign_rosters.json");
    assert(catalog_root && player_root && campaign_root);
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(catalog_root, "characters");
    int checked = 0;

    cJSON *squads = cJSON_GetObjectItemCaseSensitive(player_root, "squads");
    cJSON *squad = cJSON_GetArrayItem(squads, JsonInt(player_root, "current_squad"));
    cJSON *id = NULL;
    cJSON_ArrayForEach(id, squad) {
        if (cJSON_IsString(id)) CheckExactRecipe(catalog, id->valuestring, &checked);
    }
    cJSON *campaign = NULL;
    cJSON_ArrayForEach(campaign, cJSON_GetObjectItemCaseSensitive(campaign_root, "campaigns")) {
        cJSON *node = NULL;
        cJSON_ArrayForEach(node, cJSON_GetObjectItemCaseSensitive(campaign, "nodes")) {
            cJSON *unit = NULL;
            cJSON_ArrayForEach(unit, cJSON_GetObjectItemCaseSensitive(node, "roster")) {
                if (cJSON_IsObject(unit)) CheckExactRecipe(catalog, JsonStr(unit, "id"), &checked);
            }
        }
    }
    assert(checked > 45);
    cJSON_Delete(campaign_root);
    cJSON_Delete(player_root);
    cJSON_Delete(catalog_root);
}

static void TestAttackPresentationBindings(void) {
    Battle *battle = calloc(1, sizeof(*battle));
    assert(battle != NULL);

    BattleWiresLoad(battle, "data/unit_vfx.json");
    assert(battle->wire_count == 676 * TIER_COUNT);

    const BattleVfxWire *nug_i = BattleUnitWire(battle, "UNIT_CHOCOLATENUG", TIER_I);
    const BattleVfxWire *nug_ii = BattleUnitWire(battle, "UNIT_CHOCOLATENUG", TIER_II);
    assert(nug_i && nug_ii);
    assert(strcmp(nug_i->ability, "vfx_fangs_pre") == 0);
    assert(strcmp(nug_ii->ability, "fx_NugShmooples_pre") == 0);

    const BattleVfxWire *wisp = BattleUnitWire(battle, "UNIT_COMMONWHITEWISP", TIER_I);
    assert(wisp && wisp->vfx_type == 0);
    assert(wisp->ability[0] == '\0');
    assert(strcmp(wisp->muzzle, "fx_wispchar_t1_imp_pre") == 0);

    const BattleVfxWire *sandal = BattleUnitWire(battle, "UNIT_SANDAL", TIER_I);
    const BattleVfxWire *meredith = BattleUnitWire(battle, "UNIT_REDLYRIUMMEREDITH", TIER_IV);
    const BattleVfxWire *josephine = BattleUnitWire(battle, "UNIT_JOSEPHINE", TIER_I);
    assert(sandal && sandal->ability_type == 6 && sandal->vfx_type == 2 && sandal->cone_delay == 5.0f);
    assert(meredith && meredith->ability_type == 6 && meredith->vfx_type == 2 && meredith->cone_delay == 2.5f);
    assert(josephine && josephine->ability_type == 0 && josephine->vfx_type == 1 && josephine->cone_delay == 2.5f);
    assert(BpConeImpactDelay(sandal) == 5.0f && BpConeImpactDelay(meredith) == 2.5f);
    assert(BpConeImpactDelay(josephine) == 0.0f);

    BattleAudioManifestLoad(battle, "data/unit_audio.json");
    assert(battle->unit_audio_character_count == 676);
    const char *faction_sound = BattleAudioSourceRef(battle, "gui_bonus_faction");
    assert(strcmp(faction_sound, CACHE_RESOURCE("gui_bonus_faction")) == 0);
    assert(ResourceExists(faction_sound));
    const char *dwarf_vox = BattleAudioSourceRef(battle, "Dark_Dwarves_Attack_VOX_01");
    assert(strcmp(dwarf_vox, CACHE_RESOURCE("Dark_Dwarves_Attack_VOX_01")) == 0);
    Character unit = {0};
    StrCopy(unit.id, sizeof(unit.id), "UNIT_NECROMANCERDORIAN");
    unit.tier = TIER_IV;
    assert(BattleAudioBindUnit(battle, 0, 0, &unit));
    const BattleAudioPool *dorian = &battle->unit_audio[0][0].pools[UNIT_SFX_ATTACK];
    assert(dorian->count == 1);
    assert(strcmp(dorian->clips[0], "vfx_NecroDorian_01") == 0);

    StrCopy(unit.id, sizeof(unit.id), "UNIT_SEEKERCASSANDRA");
    unit.tier = TIER_I;
    assert(BattleAudioBindUnit(battle, 0, 0, &unit));
    unit.tier = TIER_II;
    assert(BattleAudioBindUnit(battle, 0, 1, &unit));
    const char *cassandra_i = battle->unit_audio[0][0].pools[UNIT_SFX_ATTACK].clips[0];
    const char *cassandra_ii = battle->unit_audio[0][1].pools[UNIT_SFX_ATTACK].clips[0];
    assert(strcmp(cassandra_i, "vfx_Aveline_01") == 0);
    assert(strcmp(cassandra_ii, "vfx_Leliana_Imp_01") == 0);

    BattleAudioManifestUnload(battle);
    MemFree(battle->wires);
    free(battle);
}

static void TestConeDelayDefersImpact(void) {
    Battle *battle = calloc(1, sizeof(*battle));
    assert(battle);
    BattleVfxWire wire = {
        .tier = TIER_I,
        .vfx_type = 2,
        .ability_type = 6,
        .cone_delay = 0.5f,
    };
    StrCopy(wire.unit, sizeof(wire.unit), "TEST_DELAYED_CONE");
    StrCopy(wire.ability, sizeof(wire.ability), "test_missing_cone_pre");
    battle->wires = &wire;
    battle->wire_count = 1;
    battle->unit_audio[0][0].bound = true;

    Character actor = {.tier = TIER_I};
    Character target = {.tier = TIER_I};
    StrCopy(actor.id, sizeof(actor.id), wire.unit);
    BattlePlay bp = {
        .state = BP_ACT_WINDUP,
        .t = 0.2f,
        .speed_mult = 1.0f,
        .slowmo = 0.5f,
    };
    bp.sim.action_count = 1;
    bp.sim.units[0] = (SimUnit){.present = true, .alive = true, .ch = &actor};
    bp.sim.units[SQUAD_SLOT_COUNT] = (SimUnit){.present = true, .alive = true, .ch = &target};
    bp.sim.actions[0] = (BattleSimAction){
        .actor = 0,
        .replay_attack = true,
        .target_count = 1,
        .targets = {{.unit = SQUAD_SLOT_COUNT, .health_delta = -25}},
    };
    bp.units[0][0] = (BpUnit){.health = 100, .max_health = 100, .pos = {0, BATTLE_MARKER_Y, 0}};
    bp.units[1][0] = (BpUnit){.health = 100, .max_health = 100, .pos = {2, BATTLE_MARKER_Y, 2}};

    BpFire(&bp, battle);
    assert(bp.state == BP_ACT_CONE_DELAY);
    assert(bp.cone_impact_at == 0.5f);
    assert(bp.units[1][0].health == 100 && bp.message_count == 0);

    BattlePlayUpdate(&bp, battle, 0.58f);
    assert(bp.state == BP_ACT_CONE_DELAY && bp.units[1][0].health == 100);
    BattlePlayUpdate(&bp, battle, 0.04f);
    assert(bp.state == BP_ACT_MESSAGES && bp.units[1][0].health == 75);
    assert(bp.message_count == 1 && bp.cone_impact_at == 0.0f);

    battle->wires = NULL;
    free(battle);
}

static void TestGiantAttackStart(Battle *battle, BattlePlay *bp, Character *giant) {
    *bp = (BattlePlay){.state = BP_ACT_START, .speed_mult = 1.0f, .slowmo = 1.0f};
    bp->sim.action_count = 1;
    bp->sim.units[SQUAD_SLOT_LARGE] = (SimUnit){.present = true, .alive = true, .ch = giant};
    bp->sim.actions[0] = (BattleSimAction){
        .actor = SQUAD_SLOT_LARGE,
        .crit = true,
        .target_count = 1,
        .targets = {{.unit = SQUAD_SLOT_COUNT}},
    };
    Vector3 home = {BATTLE_PLAYER_SPOTS[SQUAD_SLOT_LARGE].x, BATTLE_MARKER_Y, BATTLE_PLAYER_SPOTS[SQUAD_SLOT_LARGE].z};
    bp->units[0][SQUAD_SLOT_LARGE] = (BpUnit){.health = 100, .max_health = 100, .pos = home, .home = home};
    BattlePlayUpdate(bp, battle, 0.01f);
}

static void TestConeGiantsAttackFromHomeAndLeapersShakeTheStage(void) {
    Battle *battle = calloc(1, sizeof(*battle));
    assert(battle);
    BattleVfxWire wires[2] = {
        {.tier = TIER_IV, .vfx_type = 2, .ability_type = BATTLE_ABILITY_TYPE_CONE_AOE},
        {.tier = TIER_IV, .vfx_type = 1, .ability_type = 1},
    };
    StrCopy(wires[0].unit, sizeof(wires[0].unit), "TEST_CONE_GIANT");
    StrCopy(wires[1].unit, sizeof(wires[1].unit), "TEST_LEAPING_GIANT");
    battle->wires = wires;
    battle->wire_count = 2;
    battle->unit_audio[0][SQUAD_SLOT_LARGE].bound = true;

    Character cone = {.tier = TIER_IV, .giant = true};
    Character leaper = {.tier = TIER_IV, .giant = true};
    StrCopy(cone.id, sizeof(cone.id), wires[0].unit);
    StrCopy(leaper.id, sizeof(leaper.id), wires[1].unit);
    BattlePlay bp;

    TestGiantAttackStart(battle, &bp, &cone);
    BpUnit *caster = &bp.units[0][SQUAD_SLOT_LARGE];
    assert(bp.state == BP_ACT_WINDUP && caster->phase == BPU_WINDUP);
    assert(Vector3Distance(caster->pos, caster->home) < 0.001f);
    assert(bp.slowmo == 1.0f && bp.shake_dur == 0.0f);

    TestGiantAttackStart(battle, &bp, &leaper);
    assert(bp.state == BP_ACT_LEAP);
    for (int i = 0; i < 200 && bp.state == BP_ACT_LEAP; i++) BattlePlayUpdate(&bp, battle, 0.02f);
    BpUnit *jumper = &bp.units[0][SQUAD_SLOT_LARGE];
    assert(bp.state == BP_ACT_WINDUP && jumper->phase == BPU_WINDUP);
    assert(Vector3Distance(jumper->pos, jumper->home) > 1.0f);
    assert(bp.slowmo == BP_CRIT_TIMESCALE);
    assert(bp.shake_dur == BP_GIANT_LANDING_SHAKE_TIME);
    assert(Vector3Distance(bp.shake_amount, BP_GIANT_LANDING_SHAKE_AMOUNT) < 0.001f);

    battle->wires = NULL;
    free(battle);
}

static void TestBattleFovyKeepsTheDesignWidth(void) {
    assert(BattleFovyKeepingDesignWidth(40.0f, BATTLE_DESIGN_ASPECT) == 40.0f);
    assert(BattleFovyKeepingDesignWidth(40.0f, 21.0f / 9.0f) == 40.0f);
    float macbook_aspect = 1300.0f / 840.0f;
    float widened = BattleFovyKeepingDesignWidth(40.0f, macbook_aspect);
    assert(widened > 40.0f);
    float design_half_width = tanf(DEG2RAD * 20.0f) * BATTLE_DESIGN_ASPECT;
    float widened_half_width = tanf(DEG2RAD * widened * 0.5f) * macbook_aspect;
    assert(fabsf(widened_half_width - design_half_width) < 0.0001f);
}

static void TestGiantChestFollowsTheFigure(void) {
    static Battle b;
    BattlePlay bp = {0};
    Character giant = {.giant = true};
    Character hero = {0};
    int giant_idx = SQUAD_SLOT_LARGE, hero_idx = 0;
    bp.sim.units[giant_idx] = (SimUnit){.present = true, .alive = true, .ch = &giant};
    bp.sim.units[hero_idx] = (SimUnit){.present = true, .alive = true, .ch = &hero};
    BpUnit at_origin = {0};

    assert(fabsf(BpChest(&bp, &b, &at_origin, hero_idx).y - BP_CHEST_HEIGHT) < 0.001f);
    assert(fabsf(BpChest(&bp, &b, &at_origin, giant_idx).y - BP_CHEST_HEIGHT * BATTLE_GIANT_SCALE) < 0.001f);
    b.squads.figure_height[0][SQUAD_SLOT_LARGE] = 6.0f;
    assert(fabsf(BpChest(&bp, &b, &at_origin, giant_idx).y - 1.5f) < 0.001f);
    b.squads.figure_height[0][SQUAD_SLOT_LARGE] = 0.0f;
}

static void TestAddGroup(Character *ch, const char *group) {
    assert(ch->group_count < MAX_GROUPS);
    StrCopy(ch->groups[ch->group_count++], sizeof(ch->groups[0]), group);
}

static void TestAddSpecialty(Character *ch, Specialty specialty) {
    assert(ch->specialty_count < MAX_SPECIALTIES);
    ch->specialties[ch->specialty_count++] = specialty;
}

static void TestBattlePreviewUsesFinalSetupStats(void) {
    Character characters[4];
    Ability abilities[4];
    BattleRoster enemy = {0};
    for (int slot = 0; slot < 4; slot++) {
        char id[32];
        snprintf(id, sizeof(id), "preview-demon-%d", slot);
        TestCharacter(&characters[slot], &abilities[slot], id, "test", TARGET_ONE, 100, 1000);
        characters[slot].faction = FACTION_BLACK;
        characters[slot].rarity = RARITY_COMMON;
        TestAddGroup(&characters[slot], "Demon");

        snprintf(id, sizeof(id), "preview-enemy-%d", slot);
        TestCharacter(&enemy.chars[slot], &enemy.abilities[slot], id, "test", TARGET_ONE, 120, 1000);
        enemy.chars[slot].faction = FACTION_BLACK;
        enemy.chars[slot].rarity = RARITY_COMMON;
        enemy.present[slot] = true;
    }
    StrCopy(characters[0].id, sizeof(characters[0].id), "UNIT_ENVYDEMON");

    Player player = {.roster = characters, .roster_abilities = abilities, .roster_count = 4};
    for (int squad = 0; squad < PLAYER_MAX_SQUADS; squad++)
        for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) player.squads[squad][slot] = -1;
    for (int slot = 0; slot < 4; slot++) player.squads[0][slot] = slot;

    BattleSim *setup = (BattleSim *)calloc(1, sizeof(*setup));
    assert(setup != NULL);
    BattleSimSetup(setup, &player, &enemy);
    assert(setup->units[0].start_power == 156 && setup->units[0].max_health == 1500);
    assert(setup->units[1].start_power == 156 && setup->units[1].max_health == 2250);
    assert(setup->units[SQUAD_SLOT_COUNT].start_power == 125);
    assert(setup->formation_faction[0] == 1u && setup->formation_bonus_pct[0] == 4.0f);

    SimUnit preview[SIM_UNIT_COUNT];
    BattleSimPreview(preview, &player, &enemy);
    assert(memcmp(preview, setup->units, sizeof(preview)) == 0);

    float ratio = BattleUiDifficultyRatio(preview);
    assert(ratio < 0.85f);
    assert(strcmp(BattleUiDifficultyKey(ratio), "PVE_COLORED_EASY") == 0);
    assert(strcmp(BattleUiDifficultyKey(1.2f), "PVE_COLORED_MEDIUM") == 0);

    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
    BattleUi ui = {0};
    BattleUiEnterNode(&ui, &player, &enemy, NULL, "PVE_MAP_01", 1);
    assert(ui.plates[0][0].power == 156 && ui.plates[0][0].health == 1500);
    assert(ui.plates[0][1].power == 156 && ui.plates[0][1].health == 2250);
    assert(ui.plates[1][0].power == 125 && ui.plates[1][0].health == 1000);

    char easy[64];
    Color easy_color = WHITE;
    BattleUiParseColored(LocGet("PVE_COLORED_EASY"), easy, sizeof(easy), &easy_color);
    assert(strcmp(ui.diff_value, easy) == 0);

    BattleUiOpenPlateDetails(&ui, &ui.plates[0][1]);
    assert(ui.detail_open);
    assert(ui.detail_card.power == 100 && ui.detail_card.health == 1000);
    assert(ui.detail_card.power != ui.plates[0][1].power);
    assert(ui.detail_card.health != ui.plates[0][1].health);
    LocUnload();
    free(setup);
}

static void TestIntrinsicPassiveManifest(void) {
    PassiveManifestEnsure();
    assert(passive_manifest.loaded);
    assert(passive_manifest.character_count >= 500);
    const PassiveCharacter *envy = PassiveManifestFind("UNIT_ENVYDEMON");
    assert(envy && envy->effect_count == 7);
    assert(envy->effects[0].kind == PASSIVE_STAT_PERCENT);
    assert(envy->effects[0].stats == PASSIVE_STAT_HEALTH);
    assert(envy->effects[0].value_pct == 50.0f);
    assert(envy->effects[3].kind == PASSIVE_INCOMING_TARGET_WEIGHT);
    assert(envy->effects[3].value_multiplier == 0.25f);
    assert(envy->effects[4].kind == PASSIVE_HEAL_PERCENT_MAX_HEALTH);
    assert(envy->effects[5].kind == PASSIVE_BONUS_DAMAGE_PERCENT);
    assert(envy->effects[6].selector == PASSIVE_SELECTOR_LOWEST_HEALTH_PERCENT);
}

static void TestEnvyBattleStartAuras(void) {
    PassiveManifestEnsure();
    BattleSim s = {0};
    Character envy, demon_red, red, lucius, plain;
    Ability abilities[5];
    TestCharacter(&envy, &abilities[0], "UNIT_ENVYDEMON", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&demon_red, &abilities[1], "demon-red", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&red, &abilities[2], "red", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&lucius, &abilities[3], "UNIT_LUCIUSCORIN", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&plain, &abilities[4], "plain", "test", TARGET_ONE, 100, 1000);
    TestAddGroup(&envy, "Demon");
    TestAddGroup(&demon_red, "Demon");
    TestAddGroup(&demon_red, "Red_Lyrium");
    TestAddGroup(&red, "Red_Lyrium");
    SimUnitInit(&s, 0, 0, &envy);
    SimUnitInit(&s, 0, 1, &demon_red);
    SimUnitInit(&s, 0, 2, &red);
    SimUnitInit(&s, 0, 3, &lucius);
    SimUnitInit(&s, 0, 4, &plain);

    SimApplyBattleStartPassives(&s);

    assert(s.units[0].max_health == 1500 && s.units[0].power == 150);
    assert(s.units[1].max_health == 2250 && s.units[1].power == 150);
    assert(s.units[2].max_health == 1000 && s.units[2].power == 150);
    assert(s.units[3].max_health == 1500 && s.units[3].power == 125);
    assert(s.units[4].max_health == 1000 && s.units[4].power == 100);
}

static void TestAvvarWarNugCompositionHealth(void) {
    PassiveManifestEnsure();
    Character characters[4];
    Ability abilities[4];
    TestCharacter(&characters[0], &abilities[0], "UNIT_AVVARWARNUG", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&characters[1], &abilities[1], "avvar-a", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&characters[2], &abilities[2], "avvar-b", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&characters[3], &abilities[3], "plain", "test", TARGET_ONE, 100, 1000);
    characters[0].giant = true;
    TestAddGroup(&characters[0], "Avvar");
    TestAddGroup(&characters[1], "Avvar");
    TestAddGroup(&characters[2], "Avvar");

    Player player = {.roster = characters, .roster_abilities = abilities, .roster_count = 4};
    for (int squad = 0; squad < PLAYER_MAX_SQUADS; squad++)
        for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) player.squads[squad][slot] = -1;
    player.squads[0][SQUAD_SLOT_LARGE] = 0;
    player.squads[0][0] = 1;
    player.squads[0][2] = 2;
    player.squads[0][1] = 3;

    BattleRoster enemy = {0};
    BattleSim *setup = calloc(1, sizeof(*setup));
    assert(setup != NULL);
    BattleSimSetup(setup, &player, &enemy);

    assert(setup->units[SQUAD_SLOT_LARGE].max_health == 2300);
    assert(setup->units[0].max_health == 1600);
    assert(setup->units[2].max_health == 1600);

    player.squads[0][0] = player.squads[0][1] = player.squads[0][2] = -1;
    BattleSimSetup(setup, &player, &enemy);
    assert(setup->units[SQUAD_SLOT_LARGE].max_health == 1600);
    free(setup);
}

static void TestPowerVsTargetDamage(void) {
    PassiveManifestEnsure();
    static const struct {
        const char *unit_id;
        const char *group;
        const char *second_group;
        int value_pct;
    } cases[] = {
        {"UNIT_MALIPHANT", "Inquisition", NULL, 35},
        {"UNIT_NIGHTMAREASPECT", "Mage", "Spirit", 15},
        {"UNIT_THELOST", "Blight", NULL, 30},
    };

    for (int i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++) {
        BattleSim s = {.rng = (unsigned)(100 + i)};
        Character attacker, matching, plain;
        Ability abilities[3];
        TestCharacter(&attacker, &abilities[0], cases[i].unit_id, "test", TARGET_ONE, 100, 1000);
        TestCharacter(&matching, &abilities[1], "matching", "test", TARGET_ONE, 100, 1000);
        TestCharacter(&plain, &abilities[2], "plain", "test", TARGET_ONE, 100, 1000);
        TestAddGroup(&matching, cases[i].group);
        if (cases[i].second_group) TestAddGroup(&matching, cases[i].second_group);
        SimUnitInit(&s, 0, 0, &attacker);
        SimUnitInit(&s, 1, 0, &matching);
        SimUnitInit(&s, 1, 2, &plain);

        assert(
            fabsf(SimPassiveBonusDamagePct(&s, &s.units[0], &s.units[SQUAD_SLOT_COUNT]) - cases[i].value_pct) < 0.001f
        );
        assert(fabsf(SimPassiveBonusDamagePct(&s, &s.units[0], &s.units[SQUAD_SLOT_COUNT + 2])) < 0.001f);

        s.units[0].crit_pct = 0.0f;
        s.units[SQUAD_SLOT_COUNT + 2].alive = false;
        AbilityRecipe recipe = {.key = "test"};
        SimAttack(&s, 0, &recipe, &recipe.hit, true, false);
        int damage = (int)lroundf(100.0f * (1.0f + cases[i].value_pct / 100.0f));
        assert(s.units[0].start_power == 100 && s.units[0].power == 100);
        assert(s.units[SQUAD_SLOT_COUNT].health == 1000 - damage);
        assert(s.actions[0].targets[0].health_delta == -damage);
    }
}

static void TestStackingAuraMatchMode(void) {
    PassiveManifestEnsure();
    BattleSim s = {0};
    Character solas, triple_match, single_match;
    Ability abilities[3];
    TestCharacter(&solas, &abilities[0], "UNIT_APOSTATESOLAS", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&triple_match, &abilities[1], "triple", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&single_match, &abilities[2], "single", "test", TARGET_ONE, 100, 1000);
    TestAddGroup(&triple_match, "Spirit");
    TestAddGroup(&triple_match, "Elves");
    triple_match.faction = FACTION_BLUE;
    TestAddGroup(&single_match, "Spirit");
    SimUnitInit(&s, 0, 0, &solas);
    SimUnitInit(&s, 0, 2, &triple_match);
    SimUnitInit(&s, 0, 4, &single_match);

    SimApplyBattleStartPassives(&s);

    assert(s.units[0].max_health == 1000 && s.units[0].power == 100);
    assert(s.units[2].max_health == 1450 && s.units[2].power == 145);
    assert(s.units[4].max_health == 1150 && s.units[4].power == 115);
}

static void TestPassivePredicatesAndSignedEnemyAura(void) {
    PassiveManifestEnsure();
    Character target;
    Ability ability;
    TestCharacter(&target, &ability, "UNIT_TARGET", "test", TARGET_ONE, 100, 1000);
    TestAddGroup(&target, "Demon");
    TestAddSpecialty(&target, SPEC_POWERGAIN);
    target.faction = FACTION_BLUE_BLACK;
    target.rarity = RARITY_LEGENDARY;
    target.stars = 3;
    assert(SimPassiveTermMatches(&(PassiveMatchTerm){PASSIVE_TERM_GROUP, "Demon"}, &target));
    assert(SimPassiveTermMatches(&(PassiveMatchTerm){PASSIVE_TERM_FACTION, "Blue"}, &target));
    assert(SimPassiveTermMatches(&(PassiveMatchTerm){PASSIVE_TERM_CHARACTER_ID, "UNIT_TARGET"}, &target));
    assert(SimPassiveTermMatches(&(PassiveMatchTerm){PASSIVE_TERM_SPECIALTY, "POWERGAIN"}, &target));
    assert(SimPassiveTermMatches(&(PassiveMatchTerm){PASSIVE_TERM_RARITY, "Legendary"}, &target));
    target.speed = SPEED_QUICK;
    assert(SimPassiveTermMatches(&(PassiveMatchTerm){PASSIVE_TERM_SPEED, "Quick"}, &target));
    assert(!SimPassiveTermMatches(&(PassiveMatchTerm){PASSIVE_TERM_SPEED, "Slow"}, &target));
    assert(SimPassiveTermMatches(&(PassiveMatchTerm){PASSIVE_TERM_TAG, "3STAR"}, &target));
    target.giant = true;
    assert(SimPassiveTermMatches(&(PassiveMatchTerm){PASSIVE_TERM_TAG, "GIANT"}, &target));
    target.giant = false;

    BattleSim s = {0};
    Character source;
    Ability source_ability;
    TestCharacter(&source, &source_ability, "source", "test", TARGET_ONE, 100, 1000);
    SimUnitInit(&s, 0, 0, &source);
    SimUnitInit(&s, 1, 0, &target);
    PassiveEffect effect = {
        .kind = PASSIVE_STAT_PERCENT,
        .trigger = PASSIVE_TRIGGER_BATTLE_START,
        .stats = PASSIVE_STAT_HEALTH | PASSIVE_STAT_POWER,
        .value_pct = -200.0f,
        .recipient = {.scope = PASSIVE_SCOPE_ENEMIES, .include_source = true},
        .additive = true,
    };
    PassiveCharacter passives = {.effects = &effect, .effect_count = 1};
    s.units[0].passives = &passives;

    SimApplyBattleStartPassives(&s);

    assert(s.units[SQUAD_SLOT_COUNT].max_health == 1);
    assert(s.units[SQUAD_SLOT_COUNT].health == 1);
    assert(s.units[SQUAD_SLOT_COUNT].power == 0);

    BattleSim reference = {0};
    Character dragon, demon, plain;
    Ability reference_abilities[3];
    TestCharacter(&dragon, &reference_abilities[0], "UNIT_ABYSSALHIGHDRAGON", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&demon, &reference_abilities[1], "demon", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&plain, &reference_abilities[2], "plain", "test", TARGET_ONE, 100, 1000);
    TestAddGroup(&demon, "Demon");
    SimUnitInit(&reference, 0, 0, &dragon);
    SimUnitInit(&reference, 1, 0, &demon);
    SimUnitInit(&reference, 1, 2, &plain);

    SimApplyBattleStartPassives(&reference);

    assert(reference.units[SQUAD_SLOT_COUNT].power == 85);
    assert(reference.units[SQUAD_SLOT_COUNT + 2].power == 100);

    BattleSim hivernal_battle = {0};
    Character hivernal, quick, normal;
    Ability speed_abilities[3];
    TestCharacter(&hivernal, &speed_abilities[0], "UNIT_HIVERNAL", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&quick, &speed_abilities[1], "quick", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&normal, &speed_abilities[2], "normal", "test", TARGET_ONE, 100, 1000);
    quick.speed = SPEED_QUICK;
    normal.speed = SPEED_NORMAL;
    SimUnitInit(&hivernal_battle, 0, 0, &hivernal);
    SimUnitInit(&hivernal_battle, 1, 0, &quick);
    SimUnitInit(&hivernal_battle, 1, 2, &normal);

    SimApplyBattleStartPassives(&hivernal_battle);

    assert(hivernal_battle.units[SQUAD_SLOT_COUNT].power == 85);
    assert(hivernal_battle.units[SQUAD_SLOT_COUNT + 2].power == 100);
}

static void TestAurasAddAcrossSources(void) {
    PassiveManifestEnsure();
    BattleSim s = {0};
    Character envy_a, envy_b, demon;
    Ability abilities[3];
    TestCharacter(&envy_a, &abilities[0], "UNIT_ENVYDEMON", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&envy_b, &abilities[1], "UNIT_ENVYDEMON", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&demon, &abilities[2], "demon", "test", TARGET_ONE, 100, 1000);
    TestAddGroup(&envy_a, "Demon");
    TestAddGroup(&envy_b, "Demon");
    TestAddGroup(&demon, "Demon");
    SimUnitInit(&s, 0, 0, &envy_a);
    SimUnitInit(&s, 0, 2, &envy_b);
    SimUnitInit(&s, 0, 4, &demon);

    SimApplyBattleStartPassives(&s);

    for (int i = 0; i <= 4; i += 2) {
        assert(s.units[i].max_health == 2000);
        assert(s.units[i].power == 200);
    }
}

static void TestPassivePrecedesFormationRounding(void) {
    Character characters[4];
    Ability abilities[4];
    for (int i = 0; i < 4; i++) {
        char id[32];
        snprintf(id, sizeof(id), "black-%d", i);
        TestCharacter(&characters[i], &abilities[i], id, "test", TARGET_ONE, 9, 1000);
        characters[i].faction = FACTION_BLACK;
        characters[i].rarity = RARITY_COMMON;
    }
    StrCopy(characters[0].id, sizeof(characters[0].id), "UNIT_ENVYDEMON");
    TestAddGroup(&characters[0], "Demon");

    Player player = {.roster = characters, .roster_abilities = abilities, .roster_count = 4};
    for (int squad = 0; squad < PLAYER_MAX_SQUADS; squad++)
        for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) player.squads[squad][slot] = -1;
    for (int slot = 0; slot < 4; slot++) player.squads[0][slot] = slot;
    BattleRoster enemy = {0};
    BattleSim s;

    BattleSimSetup(&s, &player, &enemy);

    assert(s.units[0].start_power == 15);
    assert(s.formation_bonus_pct[0] == 4.0f);
    assert(s.action_count == 0 && s.rounds == 0);
}

static void TestEnvyTargetWeights(void) {
    PassiveManifestEnsure();
    BattleSim s = {0};
    Character envy, attacker, high, low;
    Ability abilities[4];
    TestCharacter(&envy, &abilities[0], "UNIT_ENVYDEMON", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&attacker, &abilities[1], "attacker", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&high, &abilities[2], "high", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&low, &abilities[3], "low", "test", TARGET_ONE, 100, 1000);
    TestAddSpecialty(&envy, SPEC_ELUSIVE);
    SimUnitInit(&s, 0, 0, &envy);
    SimUnitInit(&s, 0, 2, &attacker);
    SimUnitInit(&s, 1, 0, &high);
    SimUnitInit(&s, 1, 2, &low);
    s.units[SQUAD_SLOT_COUNT + 0].health = 900;
    s.units[SQUAD_SLOT_COUNT + 2].health = 200;

    assert(fabsf(SimTargetWeight(&s, &s.units[2], &s.units[0]) - 0.25f) < 0.001f);
    assert(fabsf(SimTargetWeight(&s, &s.units[0], &s.units[SQUAD_SLOT_COUNT + 0]) - 1.0f) < 0.001f);
    assert(fabsf(SimTargetWeight(&s, &s.units[0], &s.units[SQUAD_SLOT_COUNT + 2]) - 2.0f) < 0.001f);
}

static void TestEnvyDamageAndEnemyDeathHeal(void) {
    PassiveManifestEnsure();
    BattleSim s = {.rng = 99};
    Character envy, power_gainer;
    Ability abilities[2];
    TestCharacter(&envy, &abilities[0], "UNIT_ENVYDEMON", "test", TARGET_ONE, 100, 1000);
    TestCharacter(&power_gainer, &abilities[1], "power-gainer", "test", TARGET_ONE, 100, 1000);
    TestAddSpecialty(&power_gainer, SPEC_POWERGAIN);
    SimUnitInit(&s, 0, 0, &envy);
    SimUnitInit(&s, 1, 0, &power_gainer);
    s.units[0].crit_pct = 0.0f;
    s.units[0].health = 500;
    s.units[SQUAD_SLOT_COUNT].health = 100;
    AbilityRecipe recipe = {.key = "test"};

    SimAttack(&s, 0, &recipe, &recipe.hit, true, false);

    assert(!s.units[SQUAD_SLOT_COUNT].alive);
    assert(s.units[0].health == 750);
    assert(s.action_count == 1 && s.actions[0].target_count == 2);
    assert(s.actions[0].targets[0].health_delta == -135);
    assert(s.actions[0].targets[1].unit == 0 && s.actions[0].targets[1].health_delta == 250);

    assert(!BpPassiveHealEntry(&s.actions[0].targets[0]));
    assert(BpPassiveHealEntry(&s.actions[0].targets[1]));
    int targets[SIM_MAX_TARGETS];
    int swing_count = BpCollectSwingTargets(&s, 0, targets);
    assert(swing_count == 1 && targets[0] == SQUAD_SLOT_COUNT);

    BattleSim h = {.action_count = 1};
    h.actions[0].actor = 0;
    h.actions[0].target_count = 2;
    h.actions[0].targets[0] = (BattleSimTarget){.unit = 1, .health_delta = 120};
    h.actions[0].targets[1] = (BattleSimTarget){.unit = 2, .health_delta = 80};
    assert(BpCollectSwingTargets(&h, 0, targets) == 2 && targets[0] == 1 && targets[1] == 2);
}

static void TestBattleClipAliases(void) {
    BattleSquads squads = {0};
    ModelAnimation clips[4] = {0};
    StrCopy(clips[0].name, sizeof(clips[0].name), "TwoHanded_GetHit");
    clips[0].frameCount = 20;
    StrCopy(clips[1].name, sizeof(clips[1].name), "ProjectileAbility");
    clips[1].frameCount = 30;
    StrCopy(clips[2].name, sizeof(clips[2].name), "hit");
    clips[2].frameCount = 10;
    StrCopy(clips[3].name, sizeof(clips[3].name), "death");
    clips[3].frameCount = 0;
    squads.clips[0][0] = clips;
    squads.clip_counts[0][0] = 4;

    assert(BattleSquadClip(&squads, 0, 0, "hit") == &clips[2]);
    clips[2].frameCount = 0;
    assert(BattleSquadClip(&squads, 0, 0, "hit") == &clips[0]);
    assert(BattleSquadClip(&squads, 0, 0, "attack") == &clips[1]);
    assert(BattleSquadClip(&squads, 0, 0, "death") == NULL);
}

static void TestTierlessWispModelAlias(void) {
    char path[512];
    assert(HomeSquadModelPath(path, sizeof(path), HOD_CACHE "char_pack", "unit.c_wisp_common_pre"));
    assert(strstr(path, "/c_wisp_common/c_wisp_common_t0_rl.glb") != NULL);
}

static void TestExactTierModelResolution(void) {
    Character ch = {.tier = TIER_I};
    StrCopy(ch.model_prefab[TIER_I], sizeof(ch.model_prefab[TIER_I]), "unit.missing_t1_pre");
    StrCopy(ch.model_prefab[TIER_IV], sizeof(ch.model_prefab[TIER_IV]), "unit.hm_sw_alistairking_t4_pre");
    char path[512];
    assert(HomeSquadResolvePrefab(HOD_CACHE "char_pack", &ch, path, sizeof(path)) == ch.model_prefab[TIER_IV]);
    assert(strstr(path, "hm_sw_alistairking_t4_rl.glb") != NULL);

    ch.tier = TIER_II;
    StrCopy(ch.model_prefab[TIER_I], sizeof(ch.model_prefab[TIER_I]), "unit.hm_sw_alistairking_t1_pre");
    StrCopy(ch.model_prefab[TIER_II], sizeof(ch.model_prefab[TIER_II]), "unit.missing_t2_pre");
    assert(HomeSquadResolvePrefab(HOD_CACHE "char_pack", &ch, path, sizeof(path)) == ch.model_prefab[TIER_I]);
    assert(strstr(path, "hm_sw_alistairking_t1_rl.glb") != NULL);
}

static void TestDisplayScaleManifestIsFullyLoaded(void) {
    cJSON *root = JsonLoadFile(HOD_CACHE "anim_tools/display_scales.json");
    assert(root);
    int expected = cJSON_GetArraySize(root);
    assert(fabsf(UnitDisplayScale("unit.c_titanheartguardian_t1_pre") - 0.65f) < 0.0001f);
    assert(unit_scale_count == expected);
    float tierless_wisp = (float)cJSON_GetNumberValue(
        cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(root, "c_wisp_epic_t0"), "scale")
    );
    assert(tierless_wisp > 0.0f && UnitDisplayScale("unit.c_wisp_epic_pre") == tierless_wisp);
    assert(UnitDisplayScale("unit.c_wisp_epic_t9_pre") == 1.2885f);
    cJSON_Delete(root);
}

static void TestDamageShakeFallback(void) {
    BpUnit unit = {.damage_shake_left = BP_DAMAGE_SHAKE_TIME};
    Vector3 start = BpDamageShakeOffset(&unit, 0);
    assert(fabsf(start.x) <= 0.25f && fabsf(start.z) <= 1.0f);
    assert(fabsf(start.x) + fabsf(start.z) > 0.01f);

    unit.damage_shake_left = BP_DAMAGE_SHAKE_TIME * 0.5f;
    Vector3 half = BpDamageShakeOffset(&unit, 0);
    assert(fabsf(half.x) <= 0.1251f && fabsf(half.z) <= 0.5001f);

    unit.damage_shake_left = 0.0f;
    Vector3 done = BpDamageShakeOffset(&unit, 0);
    assert(done.x == 0.0f && done.y == 0.0f && done.z == 0.0f);
}

static void TestAttackClipReturnsToIdle(void) {
    ModelAnimation attack = {.frameCount = 12};
    BpUnit windup = {
        .phase = BPU_WINDUP,
        .clip = &attack,
        .clip_time = 10.0f,
        .clip_speed = 1.0f,
    };
    BpAdvanceClip(&windup, 1.0f / BP_CLIP_FPS);
    assert(windup.clip == NULL);

    BpUnit returning = windup;
    returning.phase = BPU_RETURN;
    returning.clip = &attack;
    returning.clip_time = 10.0f;
    BpAdvanceClip(&returning, 1.0f / BP_CLIP_FPS);
    assert(returning.clip == NULL);

    BpUnit death = {
        .phase = BPU_RETURN,
        .clip = &attack,
        .clip_time = 10.0f,
        .clip_speed = 1.0f,
        .clip_hold = true,
    };
    BpAdvanceClip(&death, 1.0f / BP_CLIP_FPS);
    assert(death.clip == &attack);
    assert(death.clip_time == 11.0f);

    HomeSquadUnit rendered = {.anim_override = true, .last_frame = 11};
    BpSetAnimationOverride(&rendered, false);
    assert(!rendered.anim_override && rendered.last_frame == -1);
}

static Campaign TestProgressionCampaign(void) {
    Campaign campaign = {.map_count = 2};
    campaign.maps[0].node_count = 4;
    campaign.maps[0].nodes[0] =
        (CampaignNode){.gold = 55, .xp = 5, .first_win_gems = 3, .mastery_gems = 2, .wins_to_master = 3};
    campaign.maps[0].nodes[1] =
        (CampaignNode){.gold = 80, .xp = 100, .first_win_gems = 4, .mastery_gems = 1, .wins_to_master = 5};
    campaign.maps[0].nodes[2] =
        (CampaignNode){.gold = 140, .xp = 20, .first_win_gems = 10, .mastery_gems = 1, .wins_to_master = 7};
    campaign.maps[0].nodes[3] = (CampaignNode){
        .gold = 280,
        .xp = 40,
        .challenge_gold = 17,
        .challenge_xp = 9,
        .challenge_gems = 2,
        .grind_gold = 5,
        .grind_xp = 3,
        .grind_gems = 1,
        .grind = true,
    };
    campaign.maps[1].node_count = 3;
    campaign.maps[1].nodes[0] = (CampaignNode){.gold = 110, .xp = 15, .mastery_gems = 1, .wins_to_master = 3};
    campaign.maps[1].nodes[1] =
        (CampaignNode){.gold = 280, .xp = 40, .first_win_gems = 10, .mastery_gems = 1, .wins_to_master = 5};
    campaign.maps[1].nodes[2] = (CampaignNode){.gold = 560, .xp = 80, .grind = true};
    return campaign;
}

static void TestCriticalGoldCommitOnce(void) {
    static Game g;
    memset(&g, 0, sizeof(g));
    g.map = TestProgressionCampaign();
    ProgressionInitializePlayerDefaults(&g.player);
    g.battle_map_index = 0;
    g.battle_node_index = 0;
    g.battle_play.sim.action_count = 1;
    g.battle_play.sim.actions[0] = (BattleSimAction){
        .actor = 0,
        .crit = true,
        .replay_attack = true,
        .target_count = 1,
        .targets = {{.unit = SQUAD_SLOT_COUNT, .health_delta = -10}},
    };

    char previous[32] = {0};
    const char *old_no_save = getenv("HOD_NO_SAVE");
    if (old_no_save) StrCopy(previous, sizeof(previous), old_no_save);
    setenv("HOD_NO_SAVE", "1", 1);

    int gold_before = g.player.gold;
    GameCommitBattleOutcome(&g, true);
    assert(g.battle_outcome_committed);
    assert(g.battle_reward.crit_gold_reward == BP_CRIT_GOLD_REWARD);
    assert(g.battle_reward.gold_reward == 55 + BP_CRIT_GOLD_REWARD);
    assert(g.player.gold == gold_before + 55 + BP_CRIT_GOLD_REWARD);
    BattleResultsPresentation snapshot = GameBattleResultsSnapshot(&g);
    assert(snapshot.gold == 55 + BP_CRIT_GOLD_REWARD);

    int committed_gold = g.player.gold;
    GameCommitBattleOutcome(&g, true);
    assert(g.player.gold == committed_gold);
    assert(g.battle_reward.gold_reward == 55 + BP_CRIT_GOLD_REWARD);

    memset(&g, 0, sizeof(g));
    g.map = TestProgressionCampaign();
    ProgressionInitializePlayerDefaults(&g.player);
    g.battle_map_index = 0;
    g.battle_node_index = 0;
    g.battle_play.sim.action_count = 1;
    g.battle_play.sim.actions[0] = (BattleSimAction){
        .actor = 0,
        .crit = true,
        .replay_attack = true,
        .target_count = 1,
        .targets = {{.unit = SQUAD_SLOT_COUNT, .health_delta = -10}},
    };
    assert(BattlePlayCriticalGold(&g.battle_play) == BP_CRIT_GOLD_REWARD);
    gold_before = g.player.gold;
    GameCommitBattleOutcome(&g, false);
    assert(g.battle_reward.resolved);
    assert(g.battle_reward.crit_gold_reward == 0);
    assert(g.battle_reward.gold_reward == 0);
    assert(g.player.gold == gold_before);

    if (old_no_save)
        setenv("HOD_NO_SAVE", previous, 1);
    else
        unsetenv("HOD_NO_SAVE");
}

static void TestCampaignOpenerCanBeWon(void) {
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");

    BattleRoster enemy = {0};
    BattleRosterLoad(&enemy, "data/campaign_rosters.json", HOD_CACHE "characters.json", "PVE_MAP_01", 1);
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        if (enemy.present[slot]) assert(enemy.chars[slot].level <= 2);
    }

    BattleSim *sim = (BattleSim *)calloc(1, sizeof(*sim));
    assert(sim != NULL);
    int wins = 0;
    for (unsigned seed = 1; seed <= 32; seed++) {
        BattleSimRun(sim, &player, &enemy, seed);
        wins += sim->player_won;
    }
    assert(wins > 0);

    free(sim);
    PlayerUnloadRoster(&player);
}

static void
TestCatalogSquad(BattleRoster *r, const cJSON *catalog, const char *const ids[SQUAD_SLOT_COUNT], int level) {
    memset(r, 0, sizeof(*r));
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        cJSON *def = CatalogFindCharacter(catalog, ids[slot]);
        assert(def != NULL);
        CharacterParse(def, &r->chars[slot], &r->abilities[slot]);
        r->chars[slot].tier = TIER_I;
        assert(level <= r->chars[slot].stats[TIER_I].max_level);
        r->chars[slot].level = level;
        r->present[slot] = true;
    }
}

static int TestCampaignNodeWins(BattleSim *sim, const BattleRoster *squad, const char *map_id, int step, int seeds) {
    BattleRoster enemy = {0};
    BattleRosterLoad(&enemy, "data/campaign_rosters.json", HOD_CACHE "characters.json", map_id, step);
    int wins = 0;
    for (unsigned seed = 1; seed <= (unsigned)seeds; seed++) {
        BattleSimRunRosters(sim, squad, &enemy, seed);
        wins += sim->player_won;
    }
    return wins;
}

static void TestZathriansCurseBossFitsAPostTutorialSquad(void) {
    static const char *const post_tutorial_squad[SQUAD_SLOT_COUNT] = {
        "UNIT_GREYWARDENMAGE",
        "UNIT_GREYWARDENWARRIOR",
        "UNIT_ASHAAD",
        "UNIT_FERELDANASHWARRIOR",
        "UNIT_BEAR",
    };
    enum { SEEDS = 32, CURSED_RUINS = 4, LADY_OF_THE_FOREST = 5 };
    cJSON *catalog_root = JsonLoadFile(HOD_CACHE "characters.json");
    assert(catalog_root != NULL);
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(catalog_root, "characters");
    BattleSim *sim = (BattleSim *)calloc(1, sizeof(*sim));
    assert(sim != NULL);

    BattleRoster squad;
    TestCatalogSquad(&squad, catalog, post_tutorial_squad, 10);
    assert(TestCampaignNodeWins(sim, &squad, "PVE_MAP_02", CURSED_RUINS, SEEDS) == SEEDS);
    int boss_wins_at_10 = TestCampaignNodeWins(sim, &squad, "PVE_MAP_02", LADY_OF_THE_FOREST, SEEDS);
    assert(boss_wins_at_10 >= SEEDS / 4 && boss_wins_at_10 < SEEDS);

    TestCatalogSquad(&squad, catalog, post_tutorial_squad, 15);
    assert(TestCampaignNodeWins(sim, &squad, "PVE_MAP_02", LADY_OF_THE_FOREST, SEEDS) >= SEEDS * 3 / 4);

    free(sim);
    cJSON_Delete(catalog_root);
}

static void TestMapSceneCurvesAndGradients(void) {
    MapSceneCurve curve = {.count = 2, .time = {0.0f, 1.0f}, .low = {0.0f, 2.0f}, .high = {1.0f, 4.0f}};
    assert(fabsf(MapSceneCurveSample(&curve, 0.5f, 0.0f) - 1.0f) < 1e-5f);
    assert(fabsf(MapSceneCurveSample(&curve, 0.5f, 1.0f) - 2.5f) < 1e-5f);
    assert(fabsf(MapSceneCurveSample(&curve, -1.0f, 0.5f) - 0.5f) < 1e-5f);
    assert(fabsf(MapSceneCurveSample(&curve, 2.0f, 0.5f) - 3.0f) < 1e-5f);

    MapSceneGradient gradient = {
        .color_count = 2,
        .color_time = {0.0f, 1.0f},
        .color = {{1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
        .alpha_count = 3,
        .alpha_time = {0.0f, 0.5f, 1.0f},
        .alpha = {0.0f, 1.0f, 0.0f},
    };
    Vector4 middle = MapSceneGradientSample(&gradient, 0.5f);
    assert(fabsf(middle.x - 0.5f) < 1e-5f && fabsf(middle.z - 0.5f) < 1e-5f && fabsf(middle.w - 1.0f) < 1e-5f);
    assert(fabsf(MapSceneGradientSample(&gradient, 0.25f).w - 0.5f) < 1e-5f);
}

static void TestMapSceneSheetFrames(void) {
    MapSceneEmitter sheet = {
        .has_sheet = true,
        .tiles_x = 4,
        .tiles_y = 4,
        .row = MAP_SCENE_WHOLE_SHEET,
        .cycles = 1.0f,
        .frame = {.count = 1, .time = {0.0f}, .low = {0.0f}, .high = {1.0f}},
    };
    MapSceneParticle last = {.frame_random = 0.999f};
    Rectangle frame = MapSceneParticleFrame(&sheet, &last, 0.0f);
    assert(fabsf(frame.x - 0.75f) < 1e-5f && fabsf(frame.y - 0.75f) < 1e-5f && fabsf(frame.width - 0.25f) < 1e-5f);
    assert(fabsf(MapSceneParticleFrame(&sheet, &last, 0.7f).x - frame.x) < 1e-5f);

    sheet.row = MAP_SCENE_RANDOM_ROW;
    sheet.tiles_y = 2;
    MapSceneParticle second_row = {.frame_random = 0.3f, .row = 1};
    Rectangle row = MapSceneParticleFrame(&sheet, &second_row, 0.0f);
    assert(fabsf(row.x - 0.25f) < 1e-5f && fabsf(row.y - 0.5f) < 1e-5f && fabsf(row.height - 0.5f) < 1e-5f);
}

static void TestMapSceneEmitterKeepsItsRate(void) {
    MapSceneParticles *fx = calloc(1, sizeof(*fx));
    fx->random_state = 1u;
    MapSceneParticle particles[17];
    MapSceneEmitter emitter = {
        .rate = 1.0f,
        .lifetime = {16.0f, 16.0f},
        .size = {1.0f, 1.0f},
        .colors = {{1.0f, 1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}},
        .axes = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
        .shape_axes = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
        .particles = particles,
        .capacity = 17,
    };
    MapSceneEmitterAdvance(fx, &emitter, 5.0f);
    assert(emitter.particle_count == 5);
    MapSceneEmitterAdvance(fx, &emitter, 30.0f);
    assert(emitter.particle_count == 16);
    free(fx);
}

static void TestMapSceneStartColourFollowsTheSystemLoop(void) {
    MapSceneParticles *fx = calloc(1, sizeof(*fx));
    fx->random_state = 1u;
    MapSceneEmitter emitter = {
        .duration = 10.0f,
        .time = 12.5f,
        .colors = {{1.0f, 1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}},
        .has_start_gradient = true,
        .start_gradient = {.alpha_count = 2, .alpha_time = {0.0f, 1.0f}, .alpha = {0.0f, 1.0f}},
    };
    assert(fabsf(MapSceneStartColor(fx, &emitter).w - 0.25f) < 1e-5f);
    free(fx);
}

static void TestMapSceneOverLifeColourPicksBetweenTwoGradients(void) {
    MapSceneEmitter emitter = {
        .has_gradient = true,
        .has_gradient_low = true,
        .gradient = {.alpha_count = 1, .alpha_time = {0.0f}, .alpha = {1.0f}},
        .gradient_low = {.alpha_count = 1, .alpha_time = {0.0f}, .alpha = {0.0f}},
    };
    MapSceneParticle particle = {.gradient_random = 0.25f};
    assert(fabsf(MapSceneOverLifeColor(&emitter, &particle, 0.5f).w - 0.25f) < 1e-5f);
    emitter.has_gradient_low = false;
    assert(fabsf(MapSceneOverLifeColor(&emitter, &particle, 0.5f).w - 1.0f) < 1e-5f);
}

static void TestCampaignProgressionPanEnd(void) {
    Campaign same_map_pan = {.progression_from_map = 0, .progression_to_map = 0};
    Campaign map_change_pan = {.progression_from_map = 0, .progression_to_map = 1};
    assert(CampaignProgressionPanEnd(&same_map_pan) == 2.0f);
    assert(CampaignProgressionPanEnd(&map_change_pan) == 3.5f);
}

static void TestCampaignMapRewardSchema(void) {
    cJSON *maps = JsonLoadFile("data/campaign_maps.json");
    assert(cJSON_IsArray(maps));
    assert(cJSON_GetArraySize(maps) == CAMPAIGN_MAX_MAPS);
    for (int map = 0; map < cJSON_GetArraySize(maps); map++) {
        cJSON *chapter = cJSON_GetArrayItem(maps, map);
        cJSON *nodes = cJSON_GetObjectItemCaseSensitive(chapter, "nodes");
        int node_count = cJSON_GetArraySize(nodes);
        assert(node_count == JsonInt(chapter, "node_count"));
        cJSON *last = cJSON_GetArrayItem(nodes, node_count - 1);
        cJSON *boss = cJSON_GetArrayItem(nodes, node_count - (map == 0 ? 1 : 2));
        assert(JsonInt(boss, "gems") == 10);
        if (map == 0) {
            assert(!JsonBool(last, "grind"));
        } else {
            assert(JsonBool(last, "grind"));
            assert(JsonInt(last, "gems") == 0);
        }
        int story_count = node_count - (JsonBool(last, "grind") ? 1 : 0);
        for (int node = 0; node < story_count; node++) {
            int override = JsonInt(cJSON_GetArrayItem(nodes, node), "wins_to_master");
            int wins_to_master = override > 0 ? override : CampaignOfflineWinsToMaster(node);
            static const int expected[] = {3, 5, 7, 10, 12};
            assert(wins_to_master == expected[node % 5]);
        }
    }
    cJSON_Delete(maps);
}

static void TestCampaignAndNexusTextResolves(void) {
    if (loc.count == 0) LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
    static const char *const node_fields[] = {"NAME", "DESCRIPTION", "CTA"};
    cJSON *maps = JsonLoadFile("data/campaign_maps.json");
    cJSON *chapter = NULL;
    cJSON_ArrayForEach(chapter, maps) {
        const char *id = JsonStr(chapter, "id");
        assert(LocGet(TextFormat(CAMPAIGN_HEADER_KEY_FORMAT, id))[0] != '\0');
        cJSON *node = NULL;
        cJSON_ArrayForEach(node, cJSON_GetObjectItemCaseSensitive(chapter, "nodes")) {
            for (size_t field = 0; field < sizeof(node_fields) / sizeof(node_fields[0]); field++)
                assert(LocGet(TextFormat(CAMPAIGN_NODE_KEY_FORMAT, id, JsonInt(node, "step"), node_fields[field]))[0]);
        }
    }
    cJSON_Delete(maps);
    cJSON *events = JsonLoadFile("data/nexus_maps.json");
    cJSON *event = NULL;
    cJSON_ArrayForEach(event, events) assert(LocGet(JsonStr(event, "name_key"))[0] != '\0');
    cJSON_Delete(events);
    CampaignNode node = {.wins_to_master = 12};
    char label[64];
    CampaignNodeMasteryLabel(&node, 11, label, sizeof(label));
    assert(strcmp(label, "Закрыто (11 / 12)") == 0);
}

static void TestCampaignProgressionRewards(void) {
    Campaign campaign = TestProgressionCampaign();
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    player.energy = 2;
    player.stamina = 3;

    const int historical_mastery[] = {3, 5, 7, 10, 12, 3, 5, 7, 10, 12};
    for (int node = 0; node < 10; node++) assert(CampaignOfflineWinsToMaster(node) == historical_mastery[node]);

    assert(ProgressionXpForNextLevel(LEVEL_PACE_ACCELERATED, 1) == 20);
    assert(ProgressionXpForCurrentLevel(LEVEL_PACE_ACCELERATED, 4) == 90);
    assert(ProgressionXpForNextLevel(LEVEL_PACE_ACCELERATED, 4) == 140);
    assert(ProgressionEnergyMaxForLevel(1) == 12);
    assert(ProgressionEnergyMaxForLevel(4) == 15);
    Player max_level_player = {0};
    ProgressionInitializePlayerDefaults(&max_level_player);
    max_level_player.level = 100;
    max_level_player.experience_min = ProgressionXpForCurrentLevel(LEVEL_PACE_ACCELERATED, max_level_player.level);
    max_level_player.experience_max = ProgressionXpForNextLevel(LEVEL_PACE_ACCELERATED, max_level_player.level);
    max_level_player.experience = max_level_player.experience_max;
    assert(max_level_player.experience_min == max_level_player.experience_max);
    assert(HudDisplayedXpMinimum(&max_level_player) == 0);
    assert(CampaignMapUnlocked(&campaign, &player.campaign_progress, 0));
    assert(!CampaignMapUnlocked(&campaign, &player.campaign_progress, 1));
    assert(CampaignFrontierForMap(&campaign, &player.campaign_progress, 0) == 0);
    assert(CampaignBossNodeIndex(&campaign, 0) == 2);
    assert(CampaignBossNodeIndex(&campaign, 1) == 1);
    Campaign no_grind = {.map_count = 1};
    no_grind.maps[0].node_count = 5;
    assert(CampaignBossNodeIndex(&no_grind, 0) == 4);

    BattleRewardResult loss = CampaignResolveBattle(&player, &campaign, 0, 0, false, 0);
    assert(loss.resolved && !loss.won && !loss.first_win);
    assert(loss.gold_reward == 0 && loss.xp_reward == 0 && loss.gems_reward == 0);
    assert(player.gold == 1725 && player.experience == 0);
    assert(player.campaign_progress.node_completions[0][0] == 0);

    BattleRewardResult locked = CampaignResolveBattle(&player, &campaign, 0, 1, true, 0);
    assert(!locked.resolved);
    assert(player.campaign_progress.node_completions[0][1] == 0);

    BattleRewardResult first = CampaignResolveBattle(&player, &campaign, 0, 0, true, 0);
    assert(first.resolved && first.won && first.first_win && first.advanced && !first.unlocked_map);
    assert(first.gold_reward == 55 && first.xp_reward == 5);
    assert(first.first_win_gems_reward == 3 && first.mastery_gems_reward == 0 && first.gems_reward == 3);
    assert(first.next_map_index == 0 && first.next_node_index == 1);
    PlayerCampaignAnimation first_animation = GamePendingCampaignAnimation(&campaign, &first);
    assert(first_animation.active && first_animation.unlock_next);
    assert(first_animation.from_map == 0 && first_animation.from_node == 0);
    assert(first_animation.to_map == 0 && first_animation.to_node == 1);
    assert(player.campaign_progress.node_index == 1);
    assert(player.gold == 1780 && player.gems == 44 && player.experience == 5);

    BattleRewardResult replay = CampaignResolveBattle(&player, &campaign, 0, 0, true, 0);
    assert(replay.resolved && replay.won && !replay.first_win && !replay.advanced);
    assert(replay.gold_reward == 55 && replay.xp_reward == 5 && replay.gems_reward == 0);
    assert(replay.next_node_index == 1);
    assert(!GamePendingCampaignAnimation(&campaign, &replay).active);
    assert(player.campaign_progress.node_completions[0][0] == 2);
    assert(player.gold == 1835 && player.gems == 44 && player.experience == 10);

    BattleRewardResult levels = CampaignResolveBattle(&player, &campaign, 0, 1, true, 0);
    assert(levels.first_win && levels.levels_gained == 3);
    assert(levels.player_level_pre == 1 && levels.player_level_post == 4);
    assert(levels.player_xp_pre == 10 && levels.player_xp_post == 110);
    assert(levels.player_xp_min_post == 90 && levels.player_xp_max_post == 140);
    assert(levels.energy_max_pre == 12 && levels.energy_max_post == 15);
    assert(levels.energy_post == 15 && levels.stamina_post == 8);
    assert(levels.first_win_gems_reward == 4 && levels.gems_reward == 4);
    assert(player.gems == 48);
    assert(player.campaign_progress.node_index == 2);

    BattleRewardResult boss = CampaignResolveBattle(&player, &campaign, 0, 2, true, 0);
    assert(boss.first_win && boss.advanced && boss.unlocked_map);
    assert(boss.first_win_gems_reward == 10 && boss.mastery_gems_reward == 0 && boss.gems_reward == 10);
    assert(boss.next_map_index == 0 && boss.next_node_index == 3);
    PlayerCampaignAnimation boss_animation = GamePendingCampaignAnimation(&campaign, &boss);
    assert(boss_animation.active && boss_animation.unlock_next && boss_animation.from_node == 2);
    assert(boss_animation.to_map == 0 && boss_animation.to_node == 3);
    assert(CampaignMapUnlocked(&campaign, &player.campaign_progress, 1));
    assert(CampaignFrontierForMap(&campaign, &player.campaign_progress, 0) == 3);
    assert(player.campaign_progress.campaign_index == 0);

    BattleRewardResult boss_replay = CampaignResolveBattle(&player, &campaign, 0, 2, true, 0);
    assert(!boss_replay.first_win && !boss_replay.advanced && boss_replay.gems_reward == 0);
    assert(boss_replay.next_map_index == 0 && boss_replay.next_node_index == 3);

    BattleRewardResult grind = CampaignResolveBattle(&player, &campaign, 0, 3, true, 0);
    assert(grind.resolved && grind.won && grind.first_win && grind.grind);
    assert(!grind.mastered && grind.advanced && !grind.unlocked_map);
    assert(grind.wins_to_master == 0 && grind.gold_reward == 297 && grind.xp_reward == 49);
    assert(grind.challenge_gold_reward == 17 && grind.challenge_xp_reward == 9);
    assert(grind.challenge_gems_reward == 2 && grind.gems_reward == 2);
    assert(grind.next_map_index == 1 && grind.next_node_index == 0);
    player.campaign_progress.node_completions[0][3] = 99;
    player.campaign_progress.campaign_index = 0;
    BattleRewardResult grind_replay = CampaignResolveBattle(&player, &campaign, 0, 3, true, 0);
    assert(grind_replay.resolved && !grind_replay.mastered);
    assert(grind_replay.gold_reward == 285 && grind_replay.xp_reward == 43 && grind_replay.gems_reward == 1);
    assert(grind_replay.grind_gold_reward == 5 && grind_replay.grind_xp_reward == 3);
    assert(grind_replay.grind_gems_reward == 1);
    assert(!grind_replay.advanced && grind_replay.next_map_index == 0 && grind_replay.next_node_index == 3);

    Player mastery_player = {0};
    ProgressionInitializePlayerDefaults(&mastery_player);
    mastery_player.campaign_progress.node_completions[0][0] = campaign.maps[0].nodes[0].wins_to_master - 1;
    BattleRewardResult mastery = CampaignResolveBattle(&mastery_player, &campaign, 0, 0, true, 0);
    assert(mastery.resolved && mastery.mastered && !mastery.first_win && !mastery.advanced);
    assert(mastery.completions_post == campaign.maps[0].nodes[0].wins_to_master);
    assert(mastery.first_win_gems_reward == 0 && mastery.mastery_gems_reward == 2);
    assert(mastery.gems_reward == 2 && mastery_player.gems == 43);
    PlayerCampaignAnimation mastery_animation = GamePendingCampaignAnimation(&campaign, &mastery);
    assert(mastery_animation.active && !mastery_animation.unlock_next);
    assert(mastery_animation.from_node == 0 && mastery_animation.to_node == 1);

    Campaign final_mastery_campaign = {.map_count = 2};
    final_mastery_campaign.maps[0].node_count = 1;
    final_mastery_campaign.maps[0].nodes[0] = (CampaignNode){.gold = 10, .mastery_gems = 1, .wins_to_master = 3};
    final_mastery_campaign.maps[1].node_count = 1;
    final_mastery_campaign.maps[1].nodes[0] = (CampaignNode){.gold = 20, .wins_to_master = 3};
    Player final_mastery_player = {0};
    ProgressionInitializePlayerDefaults(&final_mastery_player);
    final_mastery_player.campaign_progress.node_completions[0][0] = 2;
    BattleRewardResult final_mastery =
        CampaignResolveBattle(&final_mastery_player, &final_mastery_campaign, 0, 0, true, 0);
    assert(final_mastery.mastered && !final_mastery.first_win);
    assert(!final_mastery.advanced && !final_mastery.unlocked_map);
    assert(final_mastery.next_map_index == 1 && final_mastery.next_node_index == 0);
    assert(final_mastery_player.campaign_progress.campaign_index == 1);
    assert(final_mastery_player.campaign_progress.node_index == 0);
    assert(!GamePendingCampaignAnimation(&final_mastery_campaign, &final_mastery).active);

    CampaignNode gem_node = {.default_gems = 2, .first_win_gems = 10, .mastery_gems = 1, .wins_to_master = 12};
    BattleUi preview = {.node = &gem_node};
    BattleUiSetNodeWins(&preview, 0);
    assert(preview.gems == 12);
    BattleUiSetNodeWins(&preview, 1);
    assert(preview.gems == 2);
    BattleUiSetNodeWins(&preview, 11);
    assert(preview.gems == 3);
    assert(strcmp(preview.mastery, "Закрыто (11 / 12)") == 0);
    BattleUiSetNodeWins(&preview, 12);
    assert(preview.gems == 2);
    CampaignNode grind_node = {
        .gold = 10,
        .xp = 4,
        .default_gems = 3,
        .challenge_gold = 5,
        .challenge_xp = 3,
        .challenge_gems = 2,
        .grind_gold = 7,
        .grind_xp = 6,
        .grind_gems = 1,
        .grind = true,
    };
    preview = (BattleUi){.node = &grind_node};
    BattleUiSetNodeWins(&preview, 0);
    assert(preview.gold == 15 && preview.xp == 7 && preview.gems == 5 && preview.mastery[0] == '\0');
    BattleUiSetNodeWins(&preview, 1);
    assert(preview.gold == 17 && preview.xp == 10 && preview.gems == 4 && preview.mastery[0] == '\0');

    Campaign bucket_campaign = {.map_count = 1};
    bucket_campaign.maps[0].node_count = 1;
    bucket_campaign.maps[0].nodes[0] = (CampaignNode){
        .gold = 10,
        .xp = 4,
        .default_gems = 3,
        .first_win_gold = 5,
        .first_win_xp = 3,
        .mastery_gold = 7,
        .mastery_xp = 6,
        .first_win_gems = 2,
        .mastery_gems = 1,
        .wins_to_master = 3,
    };
    Player bucket_player = {0};
    ProgressionInitializePlayerDefaults(&bucket_player);
    BattleRewardResult bucket_first = CampaignResolveBattle(&bucket_player, &bucket_campaign, 0, 0, true, 0);
    assert(bucket_first.gold_reward == 15 && bucket_first.xp_reward == 7 && bucket_first.gems_reward == 5);
    assert(bucket_first.default_gold_reward == 10);
    assert(bucket_first.default_gems_reward == 3);
    assert(bucket_first.first_win_gold_reward == 5 && bucket_first.first_win_xp_reward == 3);
    BattleRewardResult bucket_replay = CampaignResolveBattle(&bucket_player, &bucket_campaign, 0, 0, true, 0);
    assert(bucket_replay.gold_reward == 10 && bucket_replay.xp_reward == 4 && bucket_replay.gems_reward == 3);

    Player bucket_mastery_player = {0};
    ProgressionInitializePlayerDefaults(&bucket_mastery_player);
    bucket_mastery_player.campaign_progress.node_completions[0][0] = 2;
    BattleRewardResult bucket_mastery = CampaignResolveBattle(&bucket_mastery_player, &bucket_campaign, 0, 0, true, 0);
    assert(bucket_mastery.mastered);
    assert(bucket_mastery.gold_reward == 17 && bucket_mastery.xp_reward == 10 && bucket_mastery.gems_reward == 4);
    assert(bucket_mastery.mastery_gold_reward == 7 && bucket_mastery.mastery_xp_reward == 6);

    BattleUi bucket_preview = {.node = &bucket_campaign.maps[0].nodes[0]};
    BattleUiSetNodeWins(&bucket_preview, 0);
    assert(bucket_preview.gold == 15 && bucket_preview.xp == 7 && bucket_preview.gems == 5);
    BattleUiSetNodeWins(&bucket_preview, 1);
    assert(bucket_preview.gold == 10 && bucket_preview.xp == 4 && bucket_preview.gems == 3);
    BattleUiSetNodeWins(&bucket_preview, 2);
    assert(bucket_preview.gold == 17 && bucket_preview.xp == 10 && bucket_preview.gems == 4);

    Campaign one_win = {.map_count = 1};
    one_win.maps[0].node_count = 1;
    one_win.maps[0].nodes[0] = (CampaignNode){
        .gold = 10,
        .first_win_gold = 5,
        .mastery_gold = 7,
        .first_win_gems = 2,
        .mastery_gems = 1,
        .wins_to_master = 1,
    };
    Player one_win_player = {0};
    ProgressionInitializePlayerDefaults(&one_win_player);
    BattleRewardResult one_win_result = CampaignResolveBattle(&one_win_player, &one_win, 0, 0, true, 0);
    assert(one_win_result.first_win && !one_win_result.mastered);
    assert(one_win_result.gold_reward == 15 && one_win_result.gems_reward == 2);
    assert(one_win_result.mastery_gold_reward == 0 && one_win_result.mastery_gems_reward == 0);

    player.campaign_progress.campaign_index = 15;
    player.campaign_progress.node_index = 11;
    CampaignProgressSync(&campaign, &player.campaign_progress);
    assert(player.campaign_progress.campaign_index == 1);
    assert(player.campaign_progress.node_index == 0);
}

static void TestLevelPacePaintingsFillEveryWindowShape(void) {
    const Texture2D painting = {.id = 1, .width = 1024, .height = 512};
    const float window_widths[] = {960.0f, 1114.0f, 1280.0f, 1560.0f, 1720.0f};
    for (int i = 0; i < (int)(sizeof(window_widths) / sizeof(window_widths[0])); i++) {
        for (int index = 0; index < LEVEL_PACE_SIDE_COUNT; index++) {
            const LevelPaceSide *side = &LEVEL_PACE_SIDES[index];
            Rectangle rect = {0.0f, 0.0f, window_widths[i] * 0.5f, 720.0f};
            Rectangle crop = LevelPacePaintingCrop(painting, side, rect, side->zoom);
            assert(crop.x >= 0.0f && crop.x + crop.width <= (float)painting.width + 0.01f);
            assert(crop.y >= 0.0f && crop.y + crop.height <= (float)painting.height + 0.01f);
            assert(fabsf(crop.width / crop.height - rect.width / rect.height) < 0.001f);
        }
    }
    assert(LEVEL_PACE_SIDES[0].pace == LEVEL_PACE_ACCELERATED && LEVEL_PACE_SIDES[1].pace == LEVEL_PACE_CLASSIC);
}

static void TestClassicLevelsCostWhatTheOriginalGameRecorded(void) {
    const int recorded[][2] = {{5, 760}, {7, 1300}, {10, 2400}, {14, 5850}, {16, 9830}, {56, 406390}};
    for (int i = 0; i < (int)(sizeof(recorded) / sizeof(recorded[0])); i++)
        assert(ProgressionXpForNextLevel(LEVEL_PACE_CLASSIC, recorded[i][0]) == recorded[i][1]);
    int previous_cost = 0;
    for (int level = 1; level < PLAYER_MAX_LEVEL; level++) {
        int cost = ClassicXpToFinishLevel(level) - ClassicXpToFinishLevel(level - 1);
        assert(cost > previous_cost);
        previous_cost = cost;
    }
    assert(ProgressionXpForNextLevel(LEVEL_PACE_CHOOSING, 1) == ProgressionXpForNextLevel(LEVEL_PACE_ACCELERATED, 1));
}

static Player LevelPaceTestPlayer(LevelPace pace, int experience) {
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    player.level_pace = pace;
    ProgressionAwardAccountXp(&player, experience);
    player.energy_max = ProgressionEnergyMax(player.level, &player.renown);
    return player;
}

static void TestOnlyClassicLevelsPayGoldAndPacks(void) {
    assert(ClassicLevelPayout(7, 7).gold == 0 && ClassicLevelPayout(7, 7).prize_count == 0);
    PvpPayout plain = ClassicLevelPayout(1, 2), two = ClassicLevelPayout(8, 10);
    assert(plain.gold == 200 && plain.prize_count == 0);
    assert(two.gold == 1900 && two.prize_count == 1);
    for (int level = 2; level <= PLAYER_MAX_LEVEL; level++)
        assert((ClassicLevelPayout(level - 1, level).prize_count > 0) == (level % 10 == 0));

    Player classic = LevelPaceTestPlayer(LEVEL_PACE_CLASSIC, ClassicXpToFinishLevel(9) - 1);
    int gold = classic.gold, voucher = two.prizes[0]->index, held = classic.pack_vouchers[voucher];
    assert(classic.level == 9);
    ProgressionAwardBattleXp(&classic, 1);
    assert(
        classic.level == 10 && classic.gold == gold + 1000 && classic.energy_max == ProgressionEnergyMaxForLevel(10)
    );
    assert(classic.pack_vouchers[voucher] == held + two.prizes[0]->count);
    ProgressionAwardBattleXp(&classic, 1);
    assert(classic.level == 10 && classic.gold == gold + 1000);

    Player accelerated = LevelPaceTestPlayer(LEVEL_PACE_ACCELERATED, 0);
    gold = accelerated.gold;
    ProgressionAwardBattleXp(&accelerated, ClassicXpToFinishLevel(9));
    assert(accelerated.level > 10 && accelerated.gold == gold && accelerated.pack_vouchers[voucher] == held);
}

static void TestTheLevelPaceIsChosenOnce(void) {
    enum { XP_AFTER_THE_TUTORIAL = 90 };
    Player classic = LevelPaceTestPlayer(LEVEL_PACE_CHOOSING, XP_AFTER_THE_TUTORIAL), accelerated = classic;
    classic.energy = classic.energy_max;
    assert(classic.level == 4 && !ProgressionChooseLevelPace(&classic, LEVEL_PACE_CHOOSING));
    int gold = classic.gold;
    assert(ProgressionChooseLevelPace(&classic, LEVEL_PACE_CLASSIC));
    assert(classic.level == 2 && classic.experience == XP_AFTER_THE_TUTORIAL && classic.gold == gold + 200);
    assert(classic.experience_min == 80 && classic.experience_max == 200);
    assert(classic.energy_max == 13 && classic.energy == 13);
    assert(!ProgressionChooseLevelPace(&classic, LEVEL_PACE_ACCELERATED) && classic.level_pace == LEVEL_PACE_CLASSIC);

    assert(ProgressionChooseLevelPace(&accelerated, LEVEL_PACE_ACCELERATED));
    assert(accelerated.level == 4 && accelerated.gold == gold && accelerated.experience_max == 140);
    assert(!ProgressionChooseLevelPace(&accelerated, LEVEL_PACE_CLASSIC));
}

static void TestClassicPlayersFightPvpAndRankUpLikeAccelerated(void) {
    const int samples[] = {0, 90, 5000, 49490, 60000, 3000000};
    for (int i = 0; i < (int)(sizeof(samples) / sizeof(samples[0])); i++) {
        Player classic = LevelPaceTestPlayer(LEVEL_PACE_CLASSIC, samples[i]);
        Player accelerated = LevelPaceTestPlayer(LEVEL_PACE_ACCELERATED, samples[i]);
        assert(classic.level <= accelerated.level && PlayerPvpLevel(&classic) == accelerated.level);
        assert(PlayerPvpLevel(&accelerated) == accelerated.level);
        assert(RenownRank(classic.experience) == RenownRank(accelerated.experience));
    }
}

static void TestOnlyAClassicPlayerAtTheCapHoldsTheTitle(void) {
    int cap = ClassicXpToFinishLevel(PLAYER_MAX_LEVEL - 1);
    Player classic = LevelPaceTestPlayer(LEVEL_PACE_CLASSIC, cap);
    Player almost = LevelPaceTestPlayer(LEVEL_PACE_CLASSIC, cap - 1);
    Player accelerated = LevelPaceTestPlayer(LEVEL_PACE_ACCELERATED, cap);
    assert(classic.level == PLAYER_MAX_LEVEL && PlayerHasLevelCapTitle(&classic));
    assert(almost.level == PLAYER_MAX_LEVEL - 1 && !PlayerHasLevelCapTitle(&almost));
    assert(accelerated.level == PLAYER_MAX_LEVEL && !PlayerHasLevelCapTitle(&accelerated));
}

static void TestTheLevelPaceSurvivesSaveAndLoad(void) {
    const char *path = "tests/level_pace_save_test.dat";
    const LevelPace paces[] = {LEVEL_PACE_ACCELERATED, LEVEL_PACE_CLASSIC, LEVEL_PACE_CHOOSING};
    for (int i = 0; i < LEVEL_PACE_COUNT; i++) {
        Player source = LevelPaceTestPlayer(paces[i], 5000), loaded = {0};
        assert(ProgressionSaveToPath(&source, path));
        char *json = LoadFileText(path);
        bool written = strstr(json, "\"" PROGRESSION_LEVEL_PACE_KEY "\"") != NULL;
        assert(written == (paces[i] != LEVEL_PACE_ACCELERATED));
        UnloadFileText(json);
        ProgressionInitializePlayerDefaults(&loaded);
        loaded.level_pace = LEVEL_PACE_CLASSIC;
        assert(ProgressionLoadFromPath(&loaded, path));
        assert(loaded.level_pace == paces[i] && loaded.level == source.level && loaded.experience == 5000);
        assert(loaded.experience_min == source.experience_min && loaded.experience_max == source.experience_max);
    }
    remove(path);
}

static void TestProgressionPersistence(void) {
    const char *path = "tests/progression_save_test.dat";
    const char *temporary = "tests/progression_save_test.dat.tmp";
    remove(path);
    remove(temporary);

    Player source = {0};
    ProgressionInitializePlayerDefaults(&source);
    source.level = 4;
    source.experience = 109;
    source.experience_min = ProgressionXpForCurrentLevel(LEVEL_PACE_ACCELERATED, source.level);
    source.experience_max = ProgressionXpForNextLevel(LEVEL_PACE_ACCELERATED, source.level);
    source.energy_max = ProgressionEnergyMaxForLevel(source.level);
    source.energy = 7;
    source.energy_regen_timer = 123.5f;
    source.stamina = 5;
    source.stamina_regen_timer = 42.25f;
    source.gold = 9876;
    source.gems = 77;
    source.store_rng_state = 0x1234abcdu;
    source.store_opened_total = 10;
    source.store_opened_by_pack[0] = 1;
    source.store_opened_by_pack[1] = 2;
    source.store_opened_by_pack[2] = 3;
    source.store_opened_by_pack[3] = 4;
    assert(PlayerSetPacksSinceLegendary(&source, "champion", 2));
    source.campaign_progress.campaign_index = 1;
    source.campaign_progress.node_index = 1;
    source.campaign_progress.node_completions[0][0] = 3;
    source.campaign_progress.node_completions[0][2] = 1;
    source.campaign_progress.node_completions[1][0] = 2;
    source.campaign_progress.node_losses[1][2] = 4;
    source.campaign_progress.pending_animation = (PlayerCampaignAnimation){
        .active = true,
        .unlock_next = false,
        .from_map = 0,
        .from_node = 0,
        .to_map = 0,
        .to_node = 1,
    };
    assert(ProgressionSaveToPath(&source, path));
    assert(FileExists(path) && !FileExists(temporary));

    char *json = LoadFileText(path);
    assert(json && strstr(json, "\"version\"") && strstr(json, "\"completions\""));
    assert(strstr(json, "\"roster\"") && strstr(json, "\"store\""));
    assert(strstr(json, "\"" PROGRESSION_RELEASED_CLIENT_PITY_KEY "\":\t0"));
    UnloadFileText(json);

    Character sentinel_roster = {0};
    Player loaded = {.roster = &sentinel_roster, .roster_count = 1};
    assert(ProgressionLoadFromPath(&loaded, path));
    assert(loaded.roster == &sentinel_roster && loaded.roster_count == 1);
    assert(loaded.level == 4 && loaded.experience == 109);
    assert(loaded.experience_min == 90 && loaded.experience_max == 140);
    assert(loaded.energy == 7 && loaded.energy_max == 15);
    assert(fabsf(loaded.energy_regen_timer - 123.5f) < 0.001f);
    assert(loaded.stamina == 5 && fabsf(loaded.stamina_regen_timer - 42.25f) < 0.001f);
    assert(loaded.gold == 9876 && loaded.gems == 77);
    assert(loaded.store_rng_state == 0x1234abcdu && loaded.store_opened_total == 10);
    assert(loaded.store_opened_by_pack[0] == 1 && loaded.store_opened_by_pack[3] == 4);
    assert(loaded.pack_pity_count == 1 && PlayerPacksSinceLegendary(&loaded, "champion") == 2);
    assert(PlayerPacksSinceLegendary(&loaded, "knight") == 0);
    assert(loaded.campaign_progress.node_completions[0][0] == 3);
    assert(loaded.campaign_progress.node_completions[1][0] == 2);
    assert(loaded.campaign_progress.node_losses[1][2] == 4);
    assert(loaded.campaign_progress.pending_animation.active);
    assert(!loaded.campaign_progress.pending_animation.unlock_next);
    assert(loaded.campaign_progress.pending_animation.from_map == 0);
    assert(loaded.campaign_progress.pending_animation.from_node == 0);
    assert(loaded.campaign_progress.pending_animation.to_map == 0);
    assert(loaded.campaign_progress.pending_animation.to_node == 1);

    json = LoadFileText(path);
    cJSON *legacy_root = cJSON_Parse(json);
    UnloadFileText(json);
    cJSON_ReplaceItemInObjectCaseSensitive(legacy_root, "version", cJSON_CreateNumber(2));
    cJSON *legacy_campaign = cJSON_GetObjectItemCaseSensitive(legacy_root, "campaign");
    cJSON_DeleteItemFromObjectCaseSensitive(legacy_campaign, "pending_animation");
    cJSON_DeleteItemFromObjectCaseSensitive(legacy_root, "store");
    cJSON_DeleteItemFromObjectCaseSensitive(legacy_root, "roster");
    cJSON_DeleteItemFromObjectCaseSensitive(legacy_root, "squads");
    cJSON_DeleteItemFromObjectCaseSensitive(legacy_root, "current_squad");
    char *legacy_json = cJSON_Print(legacy_root);
    cJSON_Delete(legacy_root);
    assert(legacy_json && SaveFileText(path, legacy_json));
    cJSON_free(legacy_json);
    Player legacy_loaded = {0};
    ProgressionInitializePlayerDefaults(&legacy_loaded);
    uint32_t legacy_rng = legacy_loaded.store_rng_state;
    assert(ProgressionLoadFromPath(&legacy_loaded, path));
    assert(legacy_loaded.level == 4 && legacy_loaded.campaign_progress.node_completions[0][0] == 3);
    assert(!legacy_loaded.campaign_progress.pending_animation.active);
    assert(legacy_loaded.store_rng_state == legacy_rng && legacy_loaded.store_opened_total == 0);

    char corrupt[] = "{\"version\":999,\"account\":{},\"campaign\":{}}";
    assert(SaveFileText(path, corrupt));
    Player before = loaded;
    assert(!ProgressionLoadFromPath(&loaded, path));
    assert(memcmp(&before, &loaded, sizeof(loaded)) == 0);

    remove(path);
    remove(temporary);
}

static void TestChallengeDropTablesCoverTheGrindMaps(void) {
    assert(ChallengeDropsLoad(CHALLENGE_DROPS_PATH, CHALLENGE_DROPS_CHARACTERS_PATH));
    assert(!ChallengeDropsForMap("PVE_MAP_01"));
    for (int map = 2; map <= CAMPAIGN_MAX_MAPS; map++) {
        const ChallengeDropTable *table = ChallengeDropsForMap(TextFormat("PVE_MAP_%02d", map));
        assert(table && table->drop_count > 0 && table->preview_count > 0);
        int total = 0;
        for (int i = 0; i < table->drop_count; i++) {
            const ChallengeDrop *drop = &table->drops[i];
            total += drop->weight;
            if (drop->kind == CHALLENGE_DROP_UNIT) assert(ResourceExists(GuiPortraitRef(drop->icon)));
        }
        assert(total > 0 && total < challenge_drops.roll_total);
    }

    const ChallengeDropTable *brecilian = ChallengeDropsForMap("PVE_MAP_02");
    const ChallengeDrop *bear = ChallengeDropFind(brecilian, CHALLENGE_DROP_UNIT, "UNIT_BEAR");
    assert(bear && bear->weight == 9601 && bear->rarity == RARITY_COMMON && bear->icon[0]);
    const ChallengeDrop *health = ChallengeDropFind(brecilian, CHALLENGE_DROP_RUNE, "rune-health-2");
    assert(health && health->rarity == RARITY_UNCOMMON && health->icon[0]);
    ChallengeDropPreview expected[] = {
        {CHALLENGE_DROP_UNIT, RARITY_COMMON},
        {CHALLENGE_DROP_UNIT, RARITY_UNCOMMON},
        {CHALLENGE_DROP_UNIT, RARITY_EPIC},
        {CHALLENGE_DROP_RUNE, RARITY_COMMON},
        {CHALLENGE_DROP_RUNE, RARITY_UNCOMMON},
    };
    assert(brecilian->preview_count == (int)(sizeof(expected) / sizeof(expected[0])));
    for (int i = 0; i < brecilian->preview_count; i++)
        assert(brecilian->previews[i].kind == expected[i].kind && brecilian->previews[i].rarity == expected[i].rarity);
}

static void TestChallengeDropsStayOffWithoutTheTable(void) {
    assert(!ChallengeDropsLoad("data/missing_challenge_drops.json", CHALLENGE_DROPS_CHARACTERS_PATH));
    assert(!ChallengeDropsForMap("PVE_MAP_02"));
    uint32_t rng = 2;
    assert(!ChallengeDropRoll(NULL, &rng) && rng == 2);
    assert(ChallengeDropsLoad(CHALLENGE_DROPS_PATH, CHALLENGE_DROPS_CHARACTERS_PATH));
}

static void TestChallengeDropRollsOneStoreStreamStep(void) {
    const ChallengeDropTable *brecilian = ChallengeDropsForMap("PVE_MAP_02");
    struct {
        uint32_t state;
        const char *id;
    } pinned[] = {{1, NULL}, {2, "UNIT_BEAR"}, {3, "rune-health-1"}};
    for (int i = 0; i < (int)(sizeof(pinned) / sizeof(pinned[0])); i++) {
        uint32_t rng = pinned[i].state, stepped = pinned[i].state;
        StoreRngNext(&stepped);
        const ChallengeDrop *drop = ChallengeDropRoll(brecilian, &rng);
        assert(rng == stepped);
        assert(pinned[i].id ? drop && !strcmp(drop->id, pinned[i].id) : !drop);
    }

    enum { ROLLS = 200000 };
    const ChallengeDropTable *dalish = ChallengeDropsForMap("PVE_MAP_08");
    int hits[CHALLENGE_DROPS_PER_MAP] = {0};
    uint32_t rng = 0x5eed;
    for (int n = 0; n < ROLLS; n++) {
        const ChallengeDrop *drop = ChallengeDropRoll(dalish, &rng);
        if (drop) hits[drop - dalish->drops]++;
    }
    for (int i = 0; i < dalish->drop_count; i++) {
        double expected = (double)ROLLS * dalish->drops[i].weight / challenge_drops.roll_total;
        assert(fabs(hits[i] - expected) <= 5.0 * sqrt(expected) + 2.0);
    }
}

static void TestChallengeNodeWinsGrantTheRolledDrop(void) {
    Player player = TestStarterPlayer();
    Campaign campaign = TestProgressionCampaign();
    CampaignNode *grind = &campaign.maps[0].nodes[3];
    grind->drops = ChallengeDropsForMap("PVE_MAP_02");
    for (int node = 0; node < 3; node++) player.campaign_progress.node_completions[0][node] = 1;

    BattleRewardResult loss = CampaignResolveBattle(&player, &campaign, 0, 3, false, 0);
    assert(!CampaignChallengeDropDue(&loss, grind));
    BattleRewardResult story = CampaignResolveBattle(&player, &campaign, 0, 0, true, 0);
    assert(!CampaignChallengeDropDue(&story, &campaign.maps[0].nodes[0]));

    int roster = player.roster_count;
    BattleRewardResult hero = CampaignResolveBattle(&player, &campaign, 0, 3, true, 0);
    player.store_rng_state = 2;
    CampaignAwardChallengeDrop(&player, grind, &hero, 1000);
    assert(hero.challenge_drop.drop && !strcmp(hero.challenge_drop.drop->id, "UNIT_BEAR"));
    assert(player.roster_count == roster + 1 && !strcmp(player.roster[roster].id, "UNIT_BEAR"));
    assert(player.roster[roster].level == 1);

    int runes = player.runes.count;
    BattleRewardResult rune = CampaignResolveBattle(&player, &campaign, 0, 3, true, 0);
    player.store_rng_state = 3;
    CampaignAwardChallengeDrop(&player, grind, &rune, 1000);
    assert(rune.challenge_drop.drop && rune.challenge_drop.drop->kind == CHALLENGE_DROP_RUNE);
    assert(player.runes.count == runes + 1);
    assert(!strcmp(RuneDefFor(&player.runes.items[runes])->id, "rune-health-1"));

    BattleRewardResult nothing = CampaignResolveBattle(&player, &campaign, 0, 3, true, 0);
    player.store_rng_state = 1;
    CampaignAwardChallengeDrop(&player, grind, &nothing, 1000);
    assert(!nothing.challenge_drop.drop && player.roster_count == roster + 1 && player.runes.count == runes + 1);

    int capacity = player.roster_capacity;
    player.roster_capacity = player.roster_count;
    BattleRewardResult full = CampaignResolveBattle(&player, &campaign, 0, 3, true, 0);
    player.store_rng_state = 2;
    CampaignAwardChallengeDrop(&player, grind, &full, 1000);
    assert(!full.challenge_drop.drop && player.roster_count == roster + 1);
    player.roster_capacity = capacity;
}

static void TestChallengeDropAwardReadsTheServerReply(void) {
    const ChallengeDropTable *brecilian = ChallengeDropsForMap("PVE_MAP_02");
    cJSON *hero = cJSON_Parse(
        "{\"granted\":{\"won\":true,\"granted\":{\"heroes\":[{\"id\":\"UNIT_WOLF\",\"instance_id\":77}]}}}"
    );
    ChallengeDropAward from_hero = ChallengeDropAwardFromReply(brecilian, hero);
    assert(!from_hero.pending && from_hero.drop && !strcmp(from_hero.drop->id, "UNIT_WOLF"));
    cJSON *rune = cJSON_Parse("{\"granted\":{\"granted\":{\"runes\":[\"rune-wounded-targeting-1\"]}}}");
    ChallengeDropAward from_rune = ChallengeDropAwardFromReply(brecilian, rune);
    assert(from_rune.drop && from_rune.drop->kind == CHALLENGE_DROP_RUNE);
    cJSON *empty = cJSON_Parse("{\"granted\":{\"granted\":{\"vouchers\":{\"0\":1}}}}");
    assert(!ChallengeDropAwardFromReply(brecilian, empty).drop);
    assert(!ChallengeDropAwardFromReply(brecilian, NULL).drop);
    cJSON_Delete(hero);
    cJSON_Delete(rune);
    cJSON_Delete(empty);
}

static void TestChallengeDropPreviewsCycleLikeTheOriginal(void) {
    assert(ChallengeDropPreviewAlpha(0.0f, 3) == 0.0f);
    assert(ChallengeDropPreviewAlpha(0.125f, 3) == 0.5f);
    assert(ChallengeDropPreviewAlpha(1.0f, 3) == 1.0f);
    assert(ChallengeDropPreviewAlpha(1.875f, 3) == 0.5f);
    assert(ChallengeDropPreviewAlpha(2.1f, 3) == 0.0f);
    assert(ChallengeDropPreviewAlpha(5.0f, 1) == 1.0f);
    assert(ChallengeDropPreviewIndex(0.0f, 3) == 0);
    assert(ChallengeDropPreviewIndex(2.3f, 3) == 1);
    assert(ChallengeDropPreviewIndex(6.8f, 3) == 0);
    assert(ChallengeDropPreviewIndex(9.0f, 1) == 0);
}

static void TestChallengeNodeStaysHiddenUntilTheBossFalls(void) {
    Campaign campaign = TestProgressionCampaign();
    PlayerCampaignProgress progress = {0};
    assert(CampaignNodeRevealed(&campaign, &progress, 0, 2));
    assert(!CampaignNodeRevealed(&campaign, &progress, 0, 3));
    progress.node_completions[0][2] = 1;
    assert(CampaignNodeRevealed(&campaign, &progress, 0, 3));
    assert(!CampaignNodeRevealed(&campaign, &progress, 1, 2));

    assert(CampaignProgressionRevealsChallenge(&campaign, 0, 2, 0, 3));
    assert(!CampaignProgressionRevealsChallenge(&campaign, 0, 1, 0, 2));
    assert(!CampaignProgressionRevealsChallenge(&campaign, 0, 2, 1, 0));
    Campaign no_grind = {.map_count = 1};
    no_grind.maps[0].node_count = 3;
    assert(!CampaignProgressionRevealsChallenge(&no_grind, 0, 2, 0, 2));
    assert(CampaignNodeRevealed(&no_grind, &progress, 0, 2));

    Campaign *animated = calloc(1, sizeof(*animated));
    assert(animated);
    *animated = campaign;
    CampaignBeginProgressionAnimation(animated, 0, 2, 0, 3);
    assert(animated->progression_reveals_challenge);
    CampaignBeginMasteryAnimation(animated, 0, 2, 3);
    assert(!animated->progression_reveals_challenge);
    free(animated);
}

static void TestRosterInstancesAndPersistence(void) {
    const char *path = "tests/roster_save_test.dat";
    const char *temporary = "tests/roster_save_test.dat.tmp";
    remove(path);
    remove(temporary);

    Player source = {0};
    ProgressionInitializePlayerDefaults(&source);
    PlayerLoadRoster(&source, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    assert(source.roster_capacity == PLAYER_ROSTER_CAPACITY);
    assert(source.starter_roster_count == source.roster_count);
    assert(source.roster_capacity >= source.starter_roster_count + 100);
    for (int i = 0; i < source.roster_count; i++) {
        assert(source.roster[i].instance_id == (uint64_t)i + 1);
        assert(source.roster[i].ability == &source.roster_abilities[i]);
    }

    cJSON *catalog_root = JsonLoadFile(HOD_CACHE "characters.json");
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(catalog_root, "characters");
    cJSON *def = CatalogFindCharacter(catalog, "UNIT_ELVENMAGE");
    assert(def);
    int definition_count = PlayerRosterDefinitionCount(&source, "UNIT_ELVENMAGE");
    int initial_count = source.roster_count;
    uint64_t initial_next = source.next_instance_id;
    const cJSON *defs[2] = {def, def};
    int first = -1;
    assert(PlayerRosterHasCapacity(&source, 2));
    assert(PlayerRosterAppendDefinitions(&source, defs, 2, &first));
    assert(first == initial_count && source.roster_count == initial_count + 2);
    assert(source.next_instance_id == initial_next + 2);
    assert(source.roster[first].instance_id == initial_next);
    assert(source.roster[first + 1].instance_id == initial_next + 1);
    assert(source.roster[first].instance_id != source.roster[first + 1].instance_id);
    assert(source.roster[first].ability == &source.roster_abilities[first]);
    assert(PlayerRosterDefinitionCount(&source, "UNIT_ELVENMAGE") == definition_count + 2);

    cJSON *invalid = cJSON_CreateObject();
    const cJSON *bad_defs[2] = {def, invalid};
    int count_before_failure = source.roster_count;
    uint64_t next_before_failure = source.next_instance_id;
    int first_bad = 123;
    assert(!PlayerRosterAppendDefinitions(&source, bad_defs, 2, &first_bad));
    assert(first_bad == -1);
    assert(source.roster_count == count_before_failure && source.next_instance_id == next_before_failure);
    cJSON_Delete(invalid);

    int gold = source.gold;
    int gems = source.gems;
    assert(PlayerSpendGold(&source, 25) && source.gold == gold - 25);
    assert(PlayerSpendGems(&source, 3) && source.gems == gems - 3);
    gold = source.gold;
    gems = source.gems;
    assert(!PlayerSpendGold(&source, -1) && !PlayerSpendGold(&source, gold + 1));
    assert(!PlayerSpendGems(&source, -1) && !PlayerSpendGems(&source, gems + 1));
    assert(source.gold == gold && source.gems == gems);

    source.store_rng_state = 0x76543210u;
    source.store_opened_total = 10;
    source.store_opened_by_pack[0] = 1;
    source.store_opened_by_pack[1] = 2;
    source.store_opened_by_pack[2] = 3;
    source.store_opened_by_pack[3] = 4;
    assert(PlayerSetPacksSinceLegendary(&source, "champion", 2));
    assert(PlayerSquadPlace(&source, 2, 0, first));
    PlayerSquadSelect(&source, 2);
    assert(ProgressionSaveToPath(&source, path));
    assert(FileExists(path) && !FileExists(temporary));

    Player loaded = {0};
    ProgressionInitializePlayerDefaults(&loaded);
    PlayerLoadRoster(&loaded, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    assert(ProgressionLoadFromPath(&loaded, path));
    assert(loaded.roster_count == source.roster_count);
    assert(loaded.starter_roster_count == 0);
    assert(loaded.next_instance_id == source.next_instance_id);
    assert(loaded.roster[first].instance_id == source.roster[first].instance_id);
    assert(loaded.roster[first + 1].instance_id == source.roster[first + 1].instance_id);
    assert(strcmp(loaded.roster[first].id, "UNIT_ELVENMAGE") == 0);
    assert(loaded.roster[first].ability == &loaded.roster_abilities[first]);
    assert(PlayerRosterDefinitionCount(&loaded, "UNIT_ELVENMAGE") == definition_count + 2);
    assert(loaded.store_rng_state == source.store_rng_state && loaded.store_opened_total == 10);
    assert(loaded.store_opened_by_pack[2] == 3 && PlayerPacksSinceLegendary(&loaded, "champion") == 2);
    assert(loaded.current_squad == 2 && loaded.squads[2][0] == first);

    Character addition_before = loaded.roster[first];
    Player player_before = loaded;
    char *json = LoadFileText(path);
    cJSON *corrupt_root = cJSON_Parse(json);
    UnloadFileText(json);
    cJSON *corrupt_roster = cJSON_GetObjectItemCaseSensitive(corrupt_root, "roster");
    cJSON *corrupt_additions = cJSON_GetObjectItemCaseSensitive(corrupt_roster, "additions");
    cJSON *corrupt_entry = cJSON_GetArrayItem(corrupt_additions, 0);
    cJSON_ReplaceItemInObjectCaseSensitive(corrupt_entry, "id", cJSON_CreateString("UNIT_DOES_NOT_EXIST"));
    char *corrupt_json = cJSON_Print(corrupt_root);
    cJSON_Delete(corrupt_root);
    assert(corrupt_json && SaveFileText(path, corrupt_json));
    cJSON_free(corrupt_json);
    assert(!ProgressionLoadFromPath(&loaded, path));
    assert(memcmp(&player_before, &loaded, sizeof(loaded)) == 0);
    assert(memcmp(&addition_before, &loaded.roster[first], sizeof(addition_before)) == 0);

    cJSON_Delete(catalog_root);
    PlayerUnloadRoster(&loaded);
    PlayerUnloadRoster(&source);
    remove(path);
    remove(temporary);
}

static Player SquadTestLoadedStarter(void) {
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    return player;
}

static int SquadTestSmallHero(const Player *player) {
    for (int i = 0; i < player->roster_count; i++)
        if (!player->roster[i].giant) return i;
    return -1;
}

static void TestEverySquadSurvivesASaveOlderClientsCanRead(void) {
    enum { LAST_SQUAD = PLAYER_MAX_SQUADS - 1, OLDER_CLIENT_SQUADS = 4 };
    Player source = SquadTestLoadedStarter(), loaded = SquadTestLoadedStarter();
    int hero = SquadTestSmallHero(&source);
    assert(PLAYER_MAX_SQUADS == 12 && PlayerSquadPlace(&source, LAST_SQUAD, 0, hero));
    PlayerSquadSelect(&source, LAST_SQUAD);
    source.runes.prestige_unlocked[LAST_SQUAD] = true;
    char *json = ProgressionSerialize(&source);
    cJSON *root = cJSON_Parse(json);
    cJSON *runes = cJSON_GetObjectItemCaseSensitive(root, "runes");
    assert(cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(root, "squads")) == OLDER_CLIENT_SQUADS);
    assert(cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(runes, "squads")) == OLDER_CLIENT_SQUADS);
    assert(JsonInt(root, "current_squad") < OLDER_CLIENT_SQUADS);
    assert(ProgressionLoadFromText(&loaded, json, "twelve squads"));
    assert(loaded.current_squad == LAST_SQUAD && loaded.squads[LAST_SQUAD][0] == hero);
    assert(loaded.runes.prestige_unlocked[LAST_SQUAD] && !loaded.runes.prestige_unlocked[0]);
    assert(memcmp(loaded.squads, source.squads, sizeof(loaded.squads)) == 0);

    cJSON_DeleteItemFromObjectCaseSensitive(root, "extra_squads");
    cJSON_DeleteItemFromObjectCaseSensitive(root, "selected_squad");
    cJSON_DeleteItemFromObjectCaseSensitive(runes, "extra_squads");
    cJSON_ReplaceItemInObjectCaseSensitive(root, "current_squad", cJSON_CreateNumber(2));
    char *older = cJSON_Print(root);
    assert(ProgressionLoadFromText(&loaded, older, "a save of an older client"));
    assert(loaded.current_squad == 2 && PlayerSquadCount(&loaded, LAST_SQUAD) == 0);
    assert(!loaded.runes.prestige_unlocked[LAST_SQUAD]);
    assert(memcmp(loaded.squads, source.squads, OLDER_CLIENT_SQUADS * sizeof(loaded.squads[0])) == 0);

    cJSON_free(older);
    cJSON_free(json);
    cJSON_Delete(root);
    PlayerUnloadRoster(&loaded);
    PlayerUnloadRoster(&source);
}

static void TestAHeroSpentOnAnOlderClientOnlyLeavesItsExtraSquad(void) {
    enum { EXTRA_SQUAD = 6, SPENT_HERO = 900000 };
    Player source = SquadTestLoadedStarter(), loaded = SquadTestLoadedStarter();
    int hero = SquadTestSmallHero(&source);
    assert(PlayerSquadPlace(&source, EXTRA_SQUAD, 0, hero) && PlayerSquadPlace(&source, EXTRA_SQUAD, 1, hero + 1));
    int kept_slot = PlayerSquadFindUnit(&source, EXTRA_SQUAD, hero);
    char *json = ProgressionSerialize(&source);
    cJSON *root = cJSON_Parse(json);
    cJSON *extra = cJSON_GetObjectItemCaseSensitive(root, "extra_squads");
    cJSON *cells = cJSON_GetArrayItem(extra, EXTRA_SQUAD - PLAYER_SQUADS_EVERY_CLIENT_READS);
    cJSON_ReplaceItemInArray(cells, 1, cJSON_CreateNumber(SPENT_HERO));
    char *stale = cJSON_Print(root);
    assert(ProgressionLoadFromText(&loaded, stale, "a spent hero in squad 7"));
    assert(loaded.squads[EXTRA_SQUAD][kept_slot] == hero && loaded.squads[EXTRA_SQUAD][1] == -1);
    cJSON_free(stale);

    cJSON *first = cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(root, "squads"), 0);
    cJSON_ReplaceItemInArray(first, 0, cJSON_CreateNumber(SPENT_HERO));
    char *corrupt = cJSON_Print(root);
    assert(!ProgressionLoadFromText(&loaded, corrupt, "a spent hero in squad 1"));
    cJSON_free(corrupt);
    cJSON_free(json);
    cJSON_Delete(root);
    PlayerUnloadRoster(&loaded);
    PlayerUnloadRoster(&source);
}

static void TestSquadTabsScrollToEverySquad(void) {
    const SquadTabsLayout layouts[] = {
        {.view = {8.0f, 644.0f, 246.0f, 64.0f}, .tab_width = 64.0f, .stride = 61.0f},
        {.view = {8.0f, 612.0f, 216.0f, 64.0f}, .tab_width = 64.0f, .stride = 61.0f},
        {.view = {26.0f, 504.0f, 240.0f, 60.0f}, .tab_width = 60.0f, .stride = 60.0f},
        TalentsViewSquadTabs(TALENTS_VIEW_SQUADS),
    };
    for (int i = 0; i < (int)(sizeof(layouts) / sizeof(layouts[0])); i++) {
        const SquadTabsLayout *layout = &layouts[i];
        float width = layout->view.width;
        assert(SquadTabsClampScroll(layout, -50.0f) == 0.0f);
        assert(SquadTabsArrowZone(layout, 0.0f, -1).width == 0.0f && SquadTabsArrowZone(layout, 0.0f, 1).width > 0.0f);
        float end = SquadTabsMaxScroll(layout);
        assert(SquadTabsArrowZone(layout, end, -1).width > 0.0f && SquadTabsArrowZone(layout, end, 1).width == 0.0f);
        for (int squad = 0; squad < PLAYER_MAX_SQUADS; squad++) {
            float left = squad * layout->stride;
            float from_start = SquadTabsScrollShowing(layout, 0.0f, squad);
            float from_end = SquadTabsScrollShowing(layout, end, squad);
            assert(left >= from_start && left + layout->tab_width <= from_start + width + 0.01f);
            assert(left >= from_end && left + layout->tab_width <= from_end + width + 0.01f);
        }
        float scroll = 0.0f;
        int pages = 0;
        while (scroll < end) {
            scroll = SquadTabsPage(layout, scroll, 1);
            pages++;
        }
        assert(pages == 2 || pages == 3);
    }
}

#define ROSTER_TEST_FULL_CAPACITY 2048

static void TestFullRosterSurvivesASave(void) {
    const char *path = "tests/full_roster_save_test.dat";
    const char *temporary = "tests/full_roster_save_test.dat.tmp";
    remove(path);
    remove(temporary);
    static Player source, loaded;
    memset(&source, 0, sizeof(source));
    ProgressionInitializePlayerDefaults(&source);
    PlayerLoadRoster(&source, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    assert(source.roster_capacity == ROSTER_TEST_FULL_CAPACITY);

    cJSON *catalog_root = JsonLoadFile(HOD_CACHE "characters.json");
    const cJSON *def =
        CatalogFindCharacter(cJSON_GetObjectItemCaseSensitive(catalog_root, "characters"), "UNIT_ELVENMAGE");
    static const cJSON *defs[ROSTER_TEST_FULL_CAPACITY];
    int room = source.roster_capacity - source.roster_count;
    for (int i = 0; i < room; i++) defs[i] = def;
    int first = -1;
    assert(def && PlayerRosterAppendDefinitions(&source, defs, room, &first));
    assert(source.roster_count == ROSTER_TEST_FULL_CAPACITY);
    assert(PlayerRosterHasCapacity(&source, 0) && !PlayerRosterHasCapacity(&source, 1));
    assert(ProgressionSaveToPath(&source, path));

    memset(&loaded, 0, sizeof(loaded));
    ProgressionInitializePlayerDefaults(&loaded);
    PlayerLoadRoster(&loaded, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    assert(ProgressionLoadFromPath(&loaded, path));
    assert(loaded.roster_count == ROSTER_TEST_FULL_CAPACITY && !PlayerRosterHasCapacity(&loaded, 1));
    assert(
        loaded.roster[ROSTER_TEST_FULL_CAPACITY - 1].instance_id ==
        source.roster[ROSTER_TEST_FULL_CAPACITY - 1].instance_id
    );

    cJSON_Delete(catalog_root);
    PlayerUnloadRoster(&loaded);
    PlayerUnloadRoster(&source);
    remove(path);
    remove(temporary);
}

static Character *ConsumeTestAdd(Player *player, const cJSON *catalog, const char *id, int *index) {
    const cJSON *definition = CatalogFindCharacter(catalog, id);
    assert(definition && PlayerRosterAppendDefinitions(player, &definition, 1, index));
    return &player->roster[*index];
}

static const char *ConsumeTestFirstId(const cJSON *catalog, const char *rarity, bool giant, bool full_tiers) {
    const cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, (cJSON *)catalog) {
        const cJSON *tiers = cJSON_GetObjectItemCaseSensitive((cJSON *)entry, "tiers");
        if (strcmp(JsonStr(entry, "rarity"), rarity) == 0 && JsonBool(entry, "giant") == giant &&
            (cJSON_GetArraySize((cJSON *)tiers) == TIER_COUNT) == full_tiers)
            return JsonStr(entry, "id");
    }
    assert(false);
    return NULL;
}

static void TestConsumeTablesAndCurves(void) {
    ConsumeXpTable table = {.xp = {0, 10, 30, 60}, .count = 4};
    assert(ConsumeXpForLevel(&table, 1) == 0 && ConsumeXpForLevel(&table, 4) == 60);
    assert(ConsumeLevelForXp(&table, 0) == 1 && ConsumeLevelForXp(&table, 9) == 1);
    assert(ConsumeLevelForXp(&table, 10) == 2 && ConsumeLevelForXp(&table, 60) == 4);
    assert(ConsumeLevelForXp(&table, 999) == 4);
    assert(fabsf(ConsumeBandFraction(&table, 2, 20) - 0.5f) < 0.001f);
    assert(ConsumeBandFraction(&table, 4, 60) == 1.0f);

    ConsumeCatalogEnsure();
    const ConsumeProgression *standard = ConsumeFindProgression("standard");
    ConsumeProfile profile = {.progression = standard};
    assert(ConsumeUnlockKindAt(&profile, 1) == CONSUME_UNLOCK_CRIT);
    assert(ConsumeUnlockKindAt(&profile, 3) == CONSUME_UNLOCK_FORTIFY);
    assert(ConsumeUnlockKindAt(&profile, 13) == CONSUME_UNLOCK_PROMOTION);
    assert(ConsumeProgressionLevelOfTier(&profile, 1) == 13);
    assert(ConsumeProgressionLevelOfTier(&profile, 3) == 32);
    assert(ConsumeUnlockedTotal(&profile, 1, CONSUME_UNLOCK_CRIT) == 1);
    assert(ConsumeUnlockedTotal(&profile, 2, CONSUME_UNLOCK_CRIT) == 2);
    assert(ConsumeUnlockKindAt(&profile, standard->count) == CONSUME_UNLOCK_NONE);
}

static void TestConsumeSeedWorthAndBonuses(void) {
    cJSON *root = ProgressionLoadCharacterCatalog();
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    const char *common = ConsumeTestFirstId(catalog, "Common", false, true);
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    int target_index, seed_index;
    Character *target = ConsumeTestAdd(&player, catalog, common, &target_index);
    Character *seed = ConsumeTestAdd(&player, catalog, common, &seed_index);
    assert(target->consume_level == 1 && target->crit_chance == CONSUME_BASE_CRIT_CHANCE && target->xp == 0);

    const Character *seeds[] = {seed};
    ConsumeOutcome outcome = ConsumeCompute(target, seeds, 1);
    const ConsumeProfile *profile = ConsumeProfileFor(target);
    int combine = ConsumeXpForLevel(profile->consume_table, 14);
    int expected_worth = (int)rint(100.0f * profile->worth[TIER_I] * (1.0f + CONSUME_SAME_FACTION_BONUS));
    assert(outcome.consume_xp == combine + expected_worth);
    assert(outcome.tier == TIER_II);
    ConsumeSeedPreview preview = ConsumePreviewSeed(target, seed);
    assert(preview.same_group && preview.shares_faction);
    assert(preview.tier_bonus_pct == 0 && preview.faction_bonus_pct == 20 && preview.combine_bonus_pct == 0);
    assert(preview.xp_gain == (int)rint(rint(100.0f * profile->worth[TIER_I]) * CONSUME_HERO_XP_SHARE_OF_WORTH));

    PlayerUnloadRoster(&player);
    cJSON_Delete(root);
}

static void TestConsumeCommitCompactsRoster(void) {
    cJSON *root = ProgressionLoadCharacterCatalog();
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    const char *rare = ConsumeTestFirstId(catalog, "Rare", false, true);
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    int squad_unit = player.squads[0][0];
    uint64_t squad_instance = player.roster[squad_unit].instance_id;
    int count = player.roster_count;
    int seed_a, target, seed_b;
    ConsumeTestAdd(&player, catalog, rare, &seed_a);
    ConsumeTestAdd(&player, catalog, rare, &target);
    ConsumeTestAdd(&player, catalog, rare, &seed_b);
    assert(PlayerSquadPlace(&player, 2, 0, target));
    uint64_t target_instance = player.roster[target].instance_id;

    int blocked[] = {squad_unit};
    assert(!PlayerConsumeSeedAllowed(&player, target, squad_unit));
    assert(PlayerConsumeUnits(&player, target, blocked, 1) == -1);
    int self[] = {target};
    assert(PlayerConsumeUnits(&player, target, self, 1) == -1);
    int repeated[] = {seed_a, seed_a};
    assert(PlayerConsumeUnits(&player, target, repeated, 2) == -1);
    assert(player.roster_count == count + 3);

    int seeds[] = {seed_a, seed_b};
    int moved = PlayerConsumeUnits(&player, target, seeds, 2);
    assert(moved == count);
    assert(player.roster_count == count + 1);
    assert(player.roster[moved].instance_id == target_instance);
    assert(player.roster[moved].ability == &player.roster_abilities[moved]);
    assert(player.roster[moved].tier == TIER_III);
    assert(player.squads[2][0] == moved);
    assert(player.roster[player.squads[0][0]].instance_id == squad_instance);
    assert(player.roster[count + 1].instance_id == 0);

    const char *path = "tests/consume_save_test.dat";
    player.next_instance_id = PlayerRosterNextAvailableInstanceId(&player);
    assert(ProgressionSaveToPath(&player, path));
    Player loaded = {0};
    ProgressionInitializePlayerDefaults(&loaded);
    PlayerLoadRoster(&loaded, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    assert(ProgressionLoadFromPath(&loaded, path));
    assert(loaded.roster_count == player.roster_count);
    const Character *a = &player.roster[moved], *b = &loaded.roster[moved];
    assert(b->tier == a->tier && b->level == a->level && b->xp == a->xp && b->consume_xp == a->consume_xp);
    assert(b->consume_level == a->consume_level && b->crit_chance == a->crit_chance);
    assert(loaded.squads[2][0] == moved);
    remove(path);
    PlayerUnloadRoster(&loaded);
    PlayerUnloadRoster(&player);
    cJSON_Delete(root);
}

static void TestGalleryShowsTiersACombineSkips(void) {
    cJSON *root = ProgressionLoadCharacterCatalog();
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    const char *rare = ConsumeTestFirstId(catalog, "Rare", false, true);
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    int target, seed;
    ConsumeTestAdd(&player, catalog, rare, &target);
    ConsumeTestAdd(&player, catalog, rare, &seed);
    for (int i = 0; i < 2; i++) {
        Character *copy = &player.roster[i ? seed : target];
        copy->tier = TIER_II;
        ConsumeNormalizeCharacter(copy);
    }
    GalleryRecordOwned(&player.gallery, rare, TIER_II, false);
    const GalleryRecord *record = GalleryRecordFind(&player.gallery, rare);
    assert(!GalleryRecordShowsTier(record, TIER_III));

    int seeds[] = {seed};
    int moved = PlayerConsumeUnits(&player, target, seeds, 1);
    assert(moved >= 0 && player.roster[moved].tier == TIER_IV);
    record = GalleryRecordFind(&player.gallery, rare);
    assert(!(record->owned_tiers & (1u << TIER_III)));
    assert(GalleryRecordShowsTier(record, TIER_II) && GalleryRecordShowsTier(record, TIER_III));
    assert(GalleryRecordShowsTier(record, TIER_IV) && !GalleryRecordShowsTier(record, TIER_I));
    assert(!GalleryRecordShowsTier(NULL, TIER_I));

    PlayerUnloadRoster(&player);
    cJSON_Delete(root);
}

static void TestWispWorthFollowsReferenceMultipliers(void) {
    Character wisp = {.rarity = RARITY_RARE, .tier = TIER_I};
    StrCopy(wisp.id, sizeof(wisp.id), "UNIT_RAREWHITEWISP");
    Character hero = {.rarity = RARITY_RARE, .tier = TIER_I};
    StrCopy(hero.id, sizeof(hero.id), "UNIT_ELVENMAGE");
    float wisp_worth = ConsumeSeedBaseWorth(&wisp);
    assert(wisp_worth == rint(600.0f * 2.5f * 1.15f));
    wisp.tier = TIER_IV;
    assert(fabsf(ConsumeSeedBaseWorth(&wisp) - wisp_worth * 4.0f) < 4.0f);
    assert(ConsumeSeedBaseWorth(&hero) < wisp_worth);
}

static void TestEveryHeroLevelsToItsAscendedCap(void) {
    cJSON *root = ProgressionLoadCharacterCatalog();
    int checked = 0;
    const cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, cJSON_GetObjectItemCaseSensitive(root, "characters")) {
        Character hero;
        Ability ability;
        CharacterParse(entry, &hero, &ability);
        if (!ConsumeCharacterHasProfile(&hero)) continue;
        GearApplyAscension(&hero);
        for (int tier = 0; tier < TIER_COUNT; tier++) {
            if (!hero.has_tier[tier] || hero.stats[tier].catalog_max_level <= 1) continue;
            hero.tier = (Tier)tier;
            int cap = hero.stats[tier].max_level;
            assert(!ConsumeHeroAtLevelCap(&hero, cap - 1) && ConsumeHeroAtLevelCap(&hero, cap));
            assert(ConsumeHeroLevelXp(&hero, cap) > ConsumeHeroLevelXp(&hero, cap - 1));
            checked++;
        }
    }
    assert(checked > 0);
    cJSON_Delete(root);
}

static void TestConsumeRespectsCaps(void) {
    cJSON *root = ProgressionLoadCharacterCatalog();
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");

    int unique_index, seed_index;
    const char *unique = ConsumeTestFirstId(catalog, "Legendary", false, false);
    Character *target = ConsumeTestAdd(&player, catalog, unique, &unique_index);
    Character *seed = ConsumeTestAdd(&player, catalog, unique, &seed_index);
    const Character *seeds[] = {seed};
    Tier before = target->tier;
    assert(ConsumeCompute(target, seeds, 1).tier == before);

    const ConsumeProfile *profile = ConsumeProfileFor(target);
    target->consume_xp = ConsumeXpForLevel(profile->consume_table, profile->consume_table->count);
    target->level = target->stats[target->tier].max_level;
    target->xp = ConsumeXpForLevel(profile->level_table, target->level);
    ConsumeNormalizeCharacter(target);
    assert(ConsumeCharacterMaxed(target));
    ConsumeOutcome outcome = ConsumeCompute(target, seeds, 1);
    assert(outcome.consume_xp == target->consume_xp && outcome.xp == target->xp && outcome.level == target->level);
    assert(outcome.crit_chance == 30);

    int tiered_index;
    Character *tiered =
        ConsumeTestAdd(&player, catalog, ConsumeTestFirstId(catalog, "Rare", false, true), &tiered_index);
    tiered->tier = TIER_II;
    tiered->consume_xp = 0;
    ConsumeNormalizeCharacter(tiered);
    assert(tiered->consume_level == 14 && tiered->crit_chance == 10);

    for (int i = 0; i < player.roster_count; i++) assert(ConsumeProfileFor(&player.roster[i]));
    PlayerUnloadRoster(&player);
    cJSON_Delete(root);
}

static void TestSimUsesConsumedCritChance(void) {
    Character ch = {.crit_chance = 12};
    Ability ability = {0};
    ch.ability = &ability;
    SimUnit units[SQUAD_SLOT_COUNT * 2];
    int front_slot = 1;
    assert(SquadSlotIsFront(front_slot));
    SimUnitsInit(units, 0, front_slot, &ch, NULL);
    assert(units[front_slot].crit_pct == 12.0f);
    ch.crit_chance = 0;
    SimUnitsInit(units, 0, front_slot, &ch, NULL);
    assert(units[front_slot].crit_pct == 1.0f);
}

static void TestAllCampaignMapsAdvance(void) {
    Campaign campaign = {.map_count = CAMPAIGN_MAX_MAPS};
    for (int map = 0; map < CAMPAIGN_MAX_MAPS; map++) {
        campaign.maps[map].node_count = 1;
        campaign.maps[map].nodes[0] = (CampaignNode){.gold = 1, .xp = 1};
    }
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);

    for (int map = 0; map < CAMPAIGN_MAX_MAPS; map++) {
        assert(CampaignMapUnlocked(&campaign, &player.campaign_progress, map));
        BattleRewardResult result = CampaignResolveBattle(&player, &campaign, map, 0, true, 0);
        assert(result.resolved && result.first_win);
        if (map + 1 < CAMPAIGN_MAX_MAPS) {
            assert(result.advanced && result.unlocked_map);
            assert(result.next_map_index == map + 1 && result.next_node_index == 0);
        } else {
            assert(!result.advanced && !result.unlocked_map);
            assert(result.next_map_index == map && result.next_node_index == 0);
        }
    }
}

static void TestEnergyAndStaminaPools(void) {
    Player player = {
        .energy = 1,
        .energy_max = 3,
        .stamina = 2,
        .stamina_max = 4,
        .energy_regen_timer = 299.0f,
        .stamina_regen_timer = 298.0f,
        .gems = ENERGY_REFILL_GEM_COST + STAMINA_REFILL_GEM_COST,
    };

    assert(fabsf(PlayerEnergyRegenRemaining(&player) - 1.0f) < 0.001f);
    assert(fabsf(PlayerStaminaRegenRemaining(&player) - 2.0f) < 0.001f);
    PlayerUpdate(&player, 2.0f);
    assert(player.energy == 2 && fabsf(player.energy_regen_timer - 1.0f) < 0.001f);
    assert(player.stamina == 3 && fabsf(player.stamina_regen_timer) < 0.001f);

    assert(PlayerRefillEnergy(&player));
    assert(player.energy == player.energy_max && player.energy_regen_timer == 0.0f);
    assert(PlayerRefillStamina(&player));
    assert(player.stamina == player.stamina_max && player.stamina_regen_timer == 0.0f);
    assert(player.gems == 0);
    assert(!PlayerRefillEnergy(&player) && !PlayerRefillStamina(&player));
    assert(PlayerEnergyRegenRemaining(&player) == 0.0f);
    assert(PlayerStaminaRegenRemaining(&player) == 0.0f);
    player.stamina = 0;
    player.gems = STAMINA_REFILL_GEM_COST - 1;
    assert(!PlayerRefillStamina(&player) && player.stamina == 0 && player.gems == STAMINA_REFILL_GEM_COST - 1);
}

static void TestFxKeyoutPreservesSourceTransparency(void) {
    Color transparent_grey = {128, 128, 128, 0};
    Color white_key = FxKeyoutPixel(transparent_grey, 1);
    Color black_key = FxKeyoutPixel(transparent_grey, 2);
    assert(white_key.a == 0 && black_key.a == 0);

    Color opaque_grey = {128, 128, 128, 255};
    white_key = FxKeyoutPixel(opaque_grey, 1);
    black_key = FxKeyoutPixel(opaque_grey, 2);
    assert(white_key.a == 127 && black_key.a == 128);
}

static unsigned int ImageFnv(Image image) {
    unsigned int hash = 2166136261u;
    const unsigned char *pixels = image.data;
    for (int i = 0; i < image.width * image.height * 4; i++) hash = (hash ^ pixels[i]) * 16777619u;
    return hash;
}

static void TestOriginalResourcesDecodeLikeUnityPy(void) {
    static const struct {
        const char *ref;
        int width, height;
        unsigned int unitypy_hash;
    } textures[] = {
        {CACHE_RESOURCE("Bg_PlayerRow"), 32, 32, 0x975c18aau},
        {CACHE_RESOURCE("SmallButtonDarkBlue"), 35, 31, 0xce5ffbddu},
        {CACHE_RESOURCE("Default-Particle"), 64, 64, 0x7d8d4582u},
        {CACHE_RESOURCE("tex.c_abomination_t1_pt"), 128, 128, 0xbe28c1fau},
        {CACHE_RESOURCE("tex.Btn_MapPVE_map_08"), 256, 256, 0xafb8507cu},
        {APK_RESOURCE("Btn_CTA_gold_cost"), 256, 64, 0xb57fbb67u},
        {APK_RESOURCE("Btn_CTA_gold"), 256, 64, 0x1d6ea15cu},
    };
    for (int i = 0; i < (int)(sizeof(textures) / sizeof(textures[0])); i++) {
        Image image = ResourceLoadImage(textures[i].ref);
        assert(image.data && image.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        assert(image.width == textures[i].width && image.height == textures[i].height);
        assert(ImageFnv(image) == textures[i].unitypy_hash);
        UnloadImage(image);
    }

    Wave wave = ResourceLoadWave(CACHE_RESOURCE("gui_bonus_faction"));
    assert(IsWaveValid(wave));
    UnloadWave(wave);

    unsigned int object_size = 0;
    unsigned char *font = ResourceLoadObject(APK_RESOURCE("inquisition"), UNITY_CLASS_FONT, &object_size);
    int ttf_size = 0;
    const unsigned char *ttf = font ? UnityFontData(font, object_size, &ttf_size) : NULL;
    static const unsigned char truetype_magic[4] = {0x00, 0x01, 0x00, 0x00};
    assert(ttf && ttf_size == 98036 && memcmp(ttf, truetype_magic, sizeof(truetype_magic)) == 0);
    MemFree(font);

    assert(ResourceExists(CACHE_BUNDLE_RESOURCE("shared_resourcecontainer", "base_T1")));
    assert(!ResourceExists(CACHE_BUNDLE_RESOURCE("PackOpening_pre", "base_T2")));
    assert(!ResourceExists(CACHE_RESOURCE("no_such_texture")));
}

static void TestSameNamedCacheTexturesResolveToTheFirstInTheirBundle(void) {
    static const int full_maps_with_label_plate_size = 128;
    Image maps = ResourceLoadImage(gui_paths[GUI_BTN_MAPS]);
    assert(maps.data && maps.width == full_maps_with_label_plate_size);
    assert(maps.height == full_maps_with_label_plate_size);
    UnloadImage(maps);
}

static void TestMapTrayFollowsTheOriginalPrefab(void) {
    CampaignTrayLayout layout = CampaignTrayLayoutFor(1280.0f, 720.0f);
    float item = CampaignTrayItemSize(&layout);
    assert(item == ceilf(layout.list.height * 1.3f) && item > layout.list.height);
    Rectangle row = CampaignTrayButtonRow(&layout);
    assert(row.y + row.height * 0.5f == layout.list.y + layout.list.height * 0.5f);

    Texture2D texture = {.width = 64, .height = 32};
    Rectangle background = CampaignMirroredSource(texture, CAMPAIGN_TRAY_BACKGROUND_SCALE);
    assert(background.width == 64.0f && background.height == -32.0f);
    Rectangle back = CampaignMirroredSource(texture, CAMPAIGN_TRAY_BACK_ARROW_SCALE);
    assert(back.width == -64.0f && back.height == 32.0f);

    static Campaign campaign;
    enum { FEW_MAPS = 3, MANY_MAPS = 12 };
    campaign.tray_scroll_target = 0.0f;
    assert(!CampaignTrayCanScrollBack(&campaign) && !CampaignTrayCanScrollForward(&campaign, &layout, FEW_MAPS));
    assert(!CampaignTrayCanScrollBack(&campaign) && CampaignTrayCanScrollForward(&campaign, &layout, MANY_MAPS));
    campaign.tray_scroll_target = CampaignTrayMaxScroll(&layout, MANY_MAPS);
    assert(CampaignTrayCanScrollBack(&campaign) && !CampaignTrayCanScrollForward(&campaign, &layout, MANY_MAPS));
}

static void TestMapTrayKeepsItsPrefabSizeAtTheSmallestUiScale(void) {
    CampaignTrayLayout full = CampaignTrayLayoutFor(UI_DESIGN_W, UI_DESIGN_H);
    float small_w = UI_DESIGN_W / SETTINGS_MINIMUM_UI_SCALE, small_h = UI_DESIGN_H / SETTINGS_MINIMUM_UI_SCALE;
    UiSetChosenScale(SETTINGS_MINIMUM_UI_SCALE);
    CampaignTrayLayout small = CampaignTrayLayoutFor(small_w, small_h);
    UiSetChosenScale(SETTINGS_FULL_UI_SCALE);

    assert(CampaignTrayItemSize(&small) == CampaignTrayItemSize(&full));
    assert(small.list.height == full.list.height);
    assert(small.list.y + small.list.height - small_h == full.list.y + full.list.height - UI_DESIGN_H);
    assert(roundf(small.back_arrow.x) == full.back_arrow.x && full.back_arrow.x > 0.0f);
    assert(small.list.x + small.list.width > full.list.x + full.list.width);
    assert(small.background.x == 0.0f && small.background.width == small_w);
    assert(full.background.width >= UI_DESIGN_W);
}

static void TestEveryReferencedResourceResolves(void) {
    for (int i = 0; i < GUI_COUNT; i++) assert(ResourceExists(gui_paths[i]));
    for (int i = 0; i < SND_COUNT; i++) assert(ResourceExists(sound_paths[i]));
    for (int i = 0; i < MUS_COUNT; i++) assert(ResourceExists(music_defs[i].path));
    for (int i = 0; i < FNT_COUNT; i++) assert(ResourceExists(font_paths[i]));
    for (int r = RARITY_COMMON; r <= RARITY_MYTHIC; r++) assert(ResourceExists(SQUAD_PAD_PLAIN_STYLES[r].texture));
    assert(ResourceExists(CACHE_RESOURCE("Beam_004")));
    for (int f = FACTION_LARGE; f < FACTION_ALL; f++) {
        const char *emblem = HomeFactionTexName((Faction)f);
        if (emblem) assert(ResourceExists(TextFormat(CACHE_RESOURCE("%s"), emblem)));
    }

    cJSON *root = JsonLoadFile("data/fx_presets.json");
    int textures = 0;
    cJSON *preset = NULL;
    cJSON_ArrayForEach(preset, cJSON_GetObjectItemCaseSensitive(root, "presets")) {
        cJSON *emitter = NULL;
        cJSON_ArrayForEach(emitter, cJSON_GetObjectItemCaseSensitive(preset, "emitters")) {
            const char *tex = JsonStr(emitter, "tex");
            if (!tex[0]) continue;
            if (!ResourceExists(tex)) fprintf(stderr, "unresolved fx texture: %s\n", tex);
            assert(ResourceExists(tex));
            textures++;
        }
    }
    assert(textures > 2000);
    cJSON_Delete(root);

    for (int i = 0; i < (int)(sizeof(FX_PRESETS) / sizeof(FX_PRESETS[0])); i++)
        for (int e = 0; e < FX_PRESETS[i].em_count; e++) {
            const char *tex = FX_PRESETS[i].em[e].tex;
            if (!tex || !tex[0]) continue;
            if (!ResourceExists(tex)) fprintf(stderr, "unresolved hand fx texture: %s\n", tex);
            assert(ResourceExists(tex));
        }
}

static void TestRuneCatalogCraftChains(void) {
    assert(RuneCatalogCount() == 122);
    const char *const chain[] = {
        "rune-health-1",
        "rune-health-2",
        "rune-health-3",
        "rune-health-4",
        "rune-health-5",
        "rune-health-6",
        "rune-health-6-2",
        "rune-health-6-4",
        "rune-health-6-8",
    };
    int count = (int)(sizeof(chain) / sizeof(chain[0]));
    for (int i = 0; i + 1 < count; i++)
        assert(RuneDefAt(RuneDefIndex(chain[i]))->craft_to == RuneDefIndex(chain[i + 1]));
    assert(!RuneCanCraft(RuneDefAt(RuneDefIndex(chain[count - 1]))));
    assert(!RuneCanCraft(RuneDefAt(RuneDefIndex("rune-guard-7"))));
    assert(!RuneCanCraft(RuneDefAt(RuneDefIndex("rune-knowledge-Special"))));
    assert(RuneDefAt(RuneDefIndex("rune-health-6-8"))->duration_minutes == 480);
    Loc saved = loc;
    loc = (Loc){0};
    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
    assert(!strcmp(RuneName(RuneDefAt(RuneDefIndex("rune-guard-7"))), "Руна охраны"));
    assert(!strcmp(RuneValueText(RuneDefAt(RuneDefIndex("rune-guard-7"))), "+75 %"));
    assert(!strcmp(RuneValueText(RuneDefAt(RuneDefIndex("rune-brave-targeting-1"))), "Ур. 1"));
    assert(!strcmp(RuneValueText(RuneDefAt(RuneDefIndex("rune-dispel-7"))), "Иммунный"));
    assert(!strcmp(RuneRarityLabel(RUNE_PRESTIGE_RARITY), "Престижный"));
    char expiration[32];
    RuneFormatExpiration(3 * NEXUS_SECONDS_PER_DAY + 5, expiration, sizeof(expiration));
    assert(!strcmp(expiration, "3 дн."));
    for (int i = 0; i < RuneCatalogCount(); i++) {
        const RuneDef *def = RuneDefAt(i);
        assert(RuneName(def)[0] && RuneDescription(def)[0] && RuneBuffLabel(def)[0] && RuneValueText(def)[0]);
        assert(ResourceExists(TextFormat(
            strncmp(def->icon, RUNE_RESOURCE_CACHE_PREFIX, strlen(RUNE_RESOURCE_CACHE_PREFIX)) ? EXTRA_ASSET_DIR "%s"
                                                                                               : "%s",
            def->icon
        )));
    }
    LocUnload();
    loc = saved;
}

static void TestRuneSlotRulesAndReplacement(void) {
    static PlayerRunes runes;
    runes = (PlayerRunes){0};
    long long now = 1000;
    uint64_t power = RuneGrantById(&runes, "rune-power-5", now);
    uint64_t health = RuneGrantById(&runes, "rune-health-5", now);
    uint64_t guard = RuneGrantById(&runes, "rune-guard-7", now);

    assert(RuneActivate(&runes, 0, RUNE_PRESTIGE_SLOT, power, now) == RUNE_ASSIGN_SLOT_LOCKED);
    assert(RuneActivate(&runes, 0, 0, guard, now) == RUNE_ASSIGN_NEEDS_NORMAL_SLOT);
    runes.prestige_unlocked[0] = true;
    assert(RuneActivate(&runes, 0, RUNE_PRESTIGE_SLOT, power, now) == RUNE_ASSIGN_NEEDS_PRESTIGE_RUNE);
    assert(RuneActivate(&runes, 0, RUNE_PRESTIGE_SLOT, guard, now) == RUNE_ASSIGN_OK);
    assert(RuneByUuid(&runes, guard)->expire_at == now + 30 * RUNE_SECONDS_PER_MINUTE);

    assert(RuneActivate(&runes, 0, 0, power, now) == RUNE_ASSIGN_OK);
    assert(RuneAvailableCount(&runes, now) == 1);
    assert(RuneActivate(&runes, 1, 0, power, now) == RUNE_ASSIGN_NOT_AVAILABLE);
    assert(RuneActivate(&runes, 0, 0, health, now) == RUNE_ASSIGN_OK);
    assert(!RuneByUuid(&runes, power));
    assert(RuneInSlot(&runes, 0, 0)->uuid == health);
}

static void TestRuneExpiry(void) {
    static PlayerRunes runes;
    runes = (PlayerRunes){0};
    long long now = 1000;
    uint64_t active = RuneGrantById(&runes, "rune-power-1", now);
    uint64_t idle = RuneGrantById(&runes, "rune-health-1", now);
    RuneActivate(&runes, 2, 1, active, now);

    assert(RuneExpire(&runes, now + 5 * RUNE_SECONDS_PER_MINUTE) == 0);
    assert(RuneExpire(&runes, now + 5 * RUNE_SECONDS_PER_MINUTE + 1) == 1);
    assert(!RuneInSlot(&runes, 2, 1));
    assert(RuneByUuid(&runes, idle));
    assert(RuneExpire(&runes, now + RUNE_INVENTORY_LIFETIME_SECONDS + 1) == 1);
    assert(runes.count == 0);
}

static void TestRuneCrafting(void) {
    static PlayerRunes runes;
    runes = (PlayerRunes){0};
    long long now = 1000;
    uint64_t a = RuneGrantById(&runes, "rune-power-1", now);
    uint64_t b = RuneGrantById(&runes, "rune-power-1", now);
    uint64_t other = RuneGrantById(&runes, "rune-health-1", now);
    uint64_t top = RuneGrantById(&runes, "rune-power-6-8", now);
    uint64_t top_twin = RuneGrantById(&runes, "rune-power-6-8", now);

    assert(RuneCraft(&runes, a, other, now, NULL) == RUNE_CRAFT_MISMATCH);
    assert(RuneCraft(&runes, a, a, now, NULL) == RUNE_CRAFT_RUNES_NOT_FOUND);
    assert(RuneCraft(&runes, top, top_twin, now, NULL) == RUNE_CRAFT_NO_UPGRADE);
    int crafted = -1;
    assert(RuneCraft(&runes, a, b, now, &crafted) == RUNE_CRAFT_SUCCESS);
    assert(crafted == RuneDefIndex("rune-power-2"));
    assert(runes.count == 4);

    uint64_t active = RuneGrantById(&runes, "rune-stun-1", now);
    uint64_t idle = RuneGrantById(&runes, "rune-stun-1", now);
    RuneActivate(&runes, 0, 0, active, now);
    assert(RuneCraft(&runes, active, idle, now, NULL) == RUNE_CRAFT_ALREADY_ASSIGNED);

    runes = (PlayerRunes){0};
    for (int i = 0; i < 5; i++) RuneGrantById(&runes, "rune-power-1", now);
    for (int i = 0; i < 2; i++) RuneGrantById(&runes, "rune-health-1", now);
    static RuneCraftLog log;
    log.count = 0;
    assert(RuneCraftAll(&runes, RUNE_CRAFT_MODE_TYPE, RuneDefIndex("rune-power-1"), now, &log) == 2);
    assert(runes.count == 5);
    assert(log.count == 2 && log.pairs[0][0] == 1 && log.pairs[0][1] == 2 && log.pairs[1][0] == 3);
    assert(RuneCraftAll(&runes, RUNE_CRAFT_MODE_RARITY, RuneDefIndex("rune-health-1"), now, NULL) == 1);
    assert(runes.count == 4);
}

static void TestNexusAwardReadsTheServerReply(void) {
    static Player player;
    memset(&player, 0, sizeof(player));
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    const Character *last = &player.roster[player.roster_count - 1];
    char text[256];
    snprintf(
        text,
        sizeof(text),
        "{\"granted\":{\"gold\":500,\"granted\":{\"heroes\":[{\"id\":\"%s\",\"instance_id\":%llu},"
        "{\"id\":\"UNIT_X\",\"instance_id\":999999}]}}}",
        last->id,
        (unsigned long long)last->instance_id
    );
    cJSON *reply = cJSON_Parse(text);
    NexusAward award = GameNexusAwardFromReply(&player, reply, 2);
    assert(award.gold == 500 && award.potions == 2 && award.unit_count == 1);
    assert(award.unit_roster[0] == player.roster_count - 1);
    cJSON_Delete(reply);
}

static bool TestNexusRecapTap(NexusRecap *recap, int pressed_on, int released_on) {
    bool opened = NexusRecapTouch(recap, pressed_on, (ButtonPointer){.pressed = true, .down = true});
    opened |= NexusRecapTouch(recap, released_on, (ButtonPointer){.released = true});
    return opened;
}

static void TestNexusRecapTapOpensOnlyARevealedHeroCard(void) {
    NexusRecap recap = {
        .award = {.unit_count = 3, .unit_roster = {5, 7, 9}},
        .tile_finished = {true, true, false},
        .detail_card = -1,
        .pressed_tile = NEXUS_RECAP_NO_TILE,
    };
    assert(TestNexusRecapTap(&recap, 1, 1) && recap.detail_card == 7);
    assert(!TestNexusRecapTap(&recap, 1, 1) && recap.detail_card == -1);
    assert(!TestNexusRecapTap(&recap, 2, 2) && recap.detail_card == -1);
    assert(!TestNexusRecapTap(&recap, 0, 1) && recap.detail_card == -1);
    assert(!TestNexusRecapTap(&recap, NEXUS_RECAP_NO_TILE, 0) && recap.detail_card == -1);
    assert(TestNexusRecapTap(&recap, 0, 0) && recap.detail_card == 5);
    assert(!TestNexusRecapTap(&recap, NEXUS_RECAP_NO_TILE, NEXUS_RECAP_NO_TILE) && recap.detail_card == -1);

    NexusRecapTouch(&recap, 0, (ButtonPointer){.pressed = true, .down = true});
    recap.detail_card = 9;
    NexusRecapTouch(&recap, 0, (ButtonPointer){.released = true});
    assert(recap.detail_card == 9);
}

static void TestMessagePopupBackArrowStraddlesTheTopLeftCorner(void) {
    Rectangle popup = {160.0f, 135.0f, 958.5f, 450.0f};
    Rectangle back = MessagePopupBackButton(popup);
    assert(back.x == popup.x);
    assert(back.y < popup.y && back.y + back.height > popup.y);
    assert(back.width > back.height && back.width < popup.width * 0.1f);
}

static void TestQuestsEnterMapNeedsRosterRoom(void) {
    static Quests q;
    static Player player;
    q = (Quests){.selected_event = -1, .selected_difficulty = -1};
    player.roster_capacity = 2;
    player.roster_count = 2;
    assert(!QuestsEnterMap(&q, &player, 3, 1));
    assert(q.dialog.kind == QUESTS_DIALOG_MESSAGE && q.selected_event == -1 && q.selected_difficulty == -1);
    QuestsDialogClose(&q);
    player.roster_count = 1;
    assert(QuestsEnterMap(&q, &player, 3, 1));
    assert(q.dialog.kind == QUESTS_DIALOG_NONE && q.selected_event == 3 && q.selected_difficulty == 1);
}

static void TestNexusAwardGrantsHeroesAtTheRarityTheyShow(void) {
    static Player player;
    memset(&player, 0, sizeof(player));
    ProgressionInitializePlayerDefaults(&player);
    const Rarity escrowed[] = {RARITY_COMMON, RARITY_UNCOMMON, RARITY_RARE, RARITY_EPIC, RARITY_EPIC};
    const int escrowed_count = (int)(sizeof(escrowed) / sizeof(escrowed[0]));
    for (uint32_t seed = 1; seed <= 20; seed++) {
        PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
        int roster_before = player.roster_count;
        player.store_rng_state = seed;
        player.nexus_run = (PlayerNexusRun){.committed = true};
        for (int n = 0; n < escrowed_count; n++) player.nexus_run.escrow_units[escrowed[n]]++;
        NexusAward award = NexusAwardEscrow(&player, NULL);
        assert(award.unit_count == escrowed_count && player.roster_count == roster_before + escrowed_count);
        for (int n = 0; n < award.unit_count; n++) {
            const Character *hero = &player.roster[award.unit_roster[n]];
            assert(hero->rarity == escrowed[n]);
        }
    }
}

static void TestAnUnclaimedLegendaryRollStillGrantsTheBestHeroTheEventHas(void) {
    static Player player;
    memset(&player, 0, sizeof(player));
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    player.nexus_run = (PlayerNexusRun){.committed = true};
    player.nexus_run.escrow_units[RARITY_LEGENDARY] = 2;
    NexusAward award = NexusAwardEscrow(&player, NULL);
    assert(award.unit_count == 2);
    for (int n = 0; n < award.unit_count; n++) assert(player.roster[award.unit_roster[n]].rarity == RARITY_EPIC);
}

static void TestMissionsCountHeroesAtTheRarityTheyPlayAt(void) {
    Character heroes[] = {
        {.id = "UNIT_A", .tier = TIER_IV, .level = 40},
        {.id = "UNIT_A", .tier = TIER_IV, .level = 40, .ascended = true},
        {.id = "UNIT_B", .tier = TIER_IV, .level = 60, .ascended = true},
    };
    static Player player;
    player.roster = heroes;
    player.roster_count = (int)(sizeof(heroes) / sizeof(heroes[0]));
    for (int i = 0; i < player.roster_count; i++) {
        heroes[i].rarity = RARITY_RARE;
        heroes[i].original_rarity = RARITY_LEGENDARY;
    }
    assert(MissionCollected(&player, RARITY_RARE, TIER_IV) == 2);
    assert(MissionCollected(&player, RARITY_LEGENDARY, TIER_IV) == 0);
    assert(MissionCollected(&player, RARITY_MYTHIC, TIER_IV) == 0);
    assert(MissionHighestHeroLevel(&player, &(MissionDef){.rarity = RARITY_RARE}) == 60);
    assert(MissionHighestHeroLevel(&player, &(MissionDef){.rarity = RARITY_LEGENDARY}) == 0);
}

static void TestExpeditionRarityNeedsReadThePanel(void) {
    ExpeditionTrait epic_or_better = {.kind = EXPEDITION_TRAIT_RARITY, .rarity = RARITY_EPIC, .count = 1};
    Character hero = {.rarity = RARITY_RARE, .original_rarity = RARITY_LEGENDARY};
    assert(!ExpeditionTraitMatches(&epic_or_better, &hero));
    hero.ascended = true;
    assert(ExpeditionTraitMatches(&epic_or_better, &hero));
    Character epic = {.rarity = RARITY_EPIC, .original_rarity = RARITY_EPIC};
    assert(ExpeditionTraitMatches(&epic_or_better, &epic));
}

static void TestFactionDailiesOnlyAwardHeroesOfTheirFaction(void) {
    static const struct {
        const char *event_id;
        Faction faction;
    } dailies[] = {
        {"DailyMonday", FACTION_RED},
        {"DailyTuesday", FACTION_BLUE},
        {"DailyWednesday", FACTION_BLACK},
        {"DailyThursday", FACTION_WHITE},
    };
    static Player player;
    cJSON *maps = JsonLoadFile("data/nexus_maps.json");
    assert(cJSON_IsArray(maps));
    int faction_events = 0;
    const cJSON *map = NULL;
    cJSON_ArrayForEach(map, maps) {
        NexusEvent event = {0};
        StrCopy(event.id, sizeof(event.id), JsonStr(map, "id"));
        NexusEventLoadRewardPool(&event, map);
        Faction expected = FACTION_LARGE;
        for (size_t d = 0; d < sizeof(dailies) / sizeof(dailies[0]); d++)
            if (!strcmp(event.id, dailies[d].event_id)) expected = dailies[d].faction;
        assert(event.rewards_one_faction == (expected != FACTION_LARGE));
        if (!event.rewards_one_faction) continue;
        assert(event.reward_faction == expected);
        faction_events++;
        for (uint32_t seed = 1; seed <= 10; seed++) {
            memset(&player, 0, sizeof(player));
            ProgressionInitializePlayerDefaults(&player);
            PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
            player.store_rng_state = seed;
            player.nexus_run = (PlayerNexusRun){.committed = true};
            for (int rarity = RARITY_COMMON; rarity <= RARITY_LEGENDARY; rarity++)
                player.nexus_run.escrow_units[rarity] = 1;
            NexusAward award = NexusAwardEscrow(&player, &event);
            assert(award.unit_count == RARITY_LEGENDARY - RARITY_COMMON + 1);
            for (int n = 0; n < award.unit_count; n++) {
                const Character *hero = &player.roster[award.unit_roster[n]];
                assert(!hero->giant && FactionsOverlap(hero->faction, expected));
            }
        }
    }
    assert(faction_events == (int)(sizeof(dailies) / sizeof(dailies[0])));
    cJSON_Delete(maps);
}

static void TestTheWispDailyAwardsOnlyWispsLegendaryIncluded(void) {
    static Player player;
    cJSON *maps = JsonLoadFile("data/nexus_maps.json");
    assert(cJSON_IsArray(maps));
    NexusEvent saturday = {0};
    int wisp_events = 0;
    const cJSON *map = NULL;
    cJSON_ArrayForEach(map, maps) {
        NexusEvent event = {0};
        StrCopy(event.id, sizeof(event.id), JsonStr(map, "id"));
        NexusEventLoadRewardPool(&event, map);
        if (!event.rewards_wisps) continue;
        wisp_events++;
        saturday = event;
    }
    cJSON_Delete(maps);
    assert(wisp_events == 1 && !strcmp(saturday.id, "DailySaturday") && !saturday.rewards_one_faction);
    bool legendary_seen = false;
    for (uint32_t seed = 1; seed <= 10; seed++) {
        memset(&player, 0, sizeof(player));
        ProgressionInitializePlayerDefaults(&player);
        PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
        player.store_rng_state = seed;
        player.nexus_run = (PlayerNexusRun){.committed = true};
        for (int rarity = RARITY_COMMON; rarity <= RARITY_LEGENDARY; rarity++)
            player.nexus_run.escrow_units[rarity] = 1;
        NexusAward award = NexusAwardEscrow(&player, &saturday);
        assert(award.unit_count == RARITY_LEGENDARY - RARITY_COMMON + 1);
        for (int n = 0; n < award.unit_count; n++) {
            const Character *hero = &player.roster[award.unit_roster[n]];
            assert(strstr(hero->id, NEXUS_WISP_ID_TAG));
            assert(hero->rarity == RARITY_COMMON + n);
            legendary_seen = legendary_seen || hero->rarity == RARITY_LEGENDARY;
        }
    }
    assert(legendary_seen);
}

static int NexusRollsOf(const cJSON *node, Rarity rarity) {
    int rolls = 0;
    const cJSON *rolled = NULL;
    cJSON_ArrayForEach(rolled, cJSON_GetObjectItemCaseSensitive(node, "reward_rarity")) rolls +=
        rolled->valueint == (int)rarity;
    return rolls;
}

static void TestLegendaryCowsDropOnlyFromTheHardestBossesAndRarely(void) {
    const struct {
        const char *difficulty;
        int legendary_one_in;
    } bosses[] = {{"medium", 0}, {"hard", 0}, {"insane", 6}, {"nightmare", 4}};
    cJSON *maps = JsonLoadFile("data/nexus_maps.json");
    const cJSON *cow_level = NULL, *map = NULL;
    cJSON_ArrayForEach(map, maps) if (!strcmp(JsonStr(map, "id"), "SecretCowLevel")) cow_level = map;
    const cJSON *difficulties = cJSON_GetObjectItemCaseSensitive(cow_level, "difficulties");
    assert(cJSON_GetArraySize(difficulties) == (int)(sizeof(bosses) / sizeof(bosses[0])));
    for (int d = 0; d < cJSON_GetArraySize(difficulties); d++) {
        const cJSON *difficulty = cJSON_GetArrayItem(difficulties, d), *node = NULL;
        assert(!strcmp(JsonStr(difficulty, "difficulty"), bosses[d].difficulty));
        cJSON_ArrayForEach(node, cJSON_GetObjectItemCaseSensitive(difficulty, "nodes")) {
            bool legendary_here = JsonBool(node, "boss") && bosses[d].legendary_one_in;
            assert(NexusRollsOf(node, RARITY_LEGENDARY) == (legendary_here ? 1 : 0));
            if (legendary_here)
                assert(
                    cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(node, "reward_rarity")) ==
                    bosses[d].legendary_one_in
                );
        }
    }
    cJSON_Delete(maps);
}

static void TestTheCowLevelAwardsOnlyCowsLegendaryIncluded(void) {
    static const Rarity cow_rarities[] = {RARITY_COMMON, RARITY_RARE, RARITY_EPIC, RARITY_LEGENDARY};
    const int cow_rarity_count = (int)(sizeof(cow_rarities) / sizeof(cow_rarities[0]));
    static Player player;
    cJSON *maps = JsonLoadFile("data/nexus_maps.json");
    assert(cJSON_IsArray(maps));
    NexusEvent cow_level = {0};
    int pool_events = 0;
    const cJSON *map = NULL;
    cJSON_ArrayForEach(map, maps) {
        NexusEvent event = {0};
        StrCopy(event.id, sizeof(event.id), JsonStr(map, "id"));
        NexusEventLoadRewardPool(&event, map);
        if (!event.reward_pool[0]) continue;
        pool_events++;
        cow_level = event;
    }
    cJSON_Delete(maps);
    assert(pool_events == 1 && !strcmp(cow_level.id, "SecretCowLevel") && !strcmp(cow_level.reward_pool, "cows"));
    assert(!cow_level.rewards_wisps && !cow_level.rewards_one_faction);
    bool legendary_seen = false;
    for (uint32_t seed = 1; seed <= 10; seed++) {
        memset(&player, 0, sizeof(player));
        ProgressionInitializePlayerDefaults(&player);
        PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
        player.store_rng_state = seed;
        player.nexus_run = (PlayerNexusRun){.committed = true};
        for (int n = 0; n < cow_rarity_count; n++) player.nexus_run.escrow_units[cow_rarities[n]] = 1;
        NexusAward award = NexusAwardEscrow(&player, &cow_level);
        assert(award.unit_count == cow_rarity_count);
        for (int n = 0; n < award.unit_count; n++) {
            const Character *hero = &player.roster[award.unit_roster[n]];
            assert(CharacterInGroup(hero, "Cow") && !hero->giant);
            assert(hero->rarity == cow_rarities[n]);
            legendary_seen = legendary_seen || hero->rarity == RARITY_LEGENDARY;
        }
    }
    assert(legendary_seen);
    for (uint32_t seed = 1; seed <= 40; seed++) {
        memset(&player, 0, sizeof(player));
        ProgressionInitializePlayerDefaults(&player);
        PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
        player.store_rng_state = seed;
        player.nexus_run = (PlayerNexusRun){.committed = true};
        for (int n = 0; n < cow_rarity_count - 1; n++) player.nexus_run.escrow_units[cow_rarities[n]] = 1;
        NexusAward award = NexusAwardEscrow(&player, NULL);
        for (int n = 0; n < award.unit_count; n++)
            assert(!CharacterInGroup(&player.roster[award.unit_roster[n]], "Cow"));
    }
}

static int TestNexusRewardHeroesAt(const NexusEvent *event, Rarity rarity) {
    cJSON *catalog_root = ProgressionLoadCharacterCatalog();
    int count = NexusRewardPoolCount(cJSON_GetObjectItemCaseSensitive(catalog_root, "characters"), rarity, event);
    cJSON_Delete(catalog_root);
    return count;
}

static void TestKeyedEventsAwardOnlyTheHeroesTheyList(void) {
    static const char *listing[] = {"BanishedPlane", "Giants2302", "GiantWisps2304"};
    static Player player;
    cJSON *maps = JsonLoadFile("data/nexus_maps.json");
    assert(cJSON_IsArray(maps));
    int listed_events = 0;
    const cJSON *map = NULL;
    cJSON_ArrayForEach(map, maps) {
        NexusEvent event = {0};
        StrCopy(event.id, sizeof(event.id), JsonStr(map, "id"));
        NexusEventLoadRewardPool(&event, map);
        bool expected = false;
        for (size_t i = 0; i < sizeof(listing) / sizeof(listing[0]); i++)
            expected = expected || !strcmp(event.id, listing[i]);
        assert((event.reward_hero_count > 0) == expected);
        if (!expected) continue;
        listed_events++;
        assert(!event.rewards_wisps && !event.rewards_one_faction);
        int wanted = 0, droppable = 0;
        bool rolls[RARITY_MYTHIC + 1] = {0};
        for (int rarity = RARITY_COMMON; rarity <= RARITY_MYTHIC; rarity++) {
            int heroes = TestNexusRewardHeroesAt(&event, (Rarity)rarity);
            droppable += heroes;
            rolls[rarity] = heroes > 0;
            wanted += rolls[rarity];
        }
        assert(droppable == event.reward_hero_count);
        for (uint32_t seed = 1; seed <= 10; seed++) {
            memset(&player, 0, sizeof(player));
            ProgressionInitializePlayerDefaults(&player);
            PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
            player.store_rng_state = seed;
            player.nexus_run = (PlayerNexusRun){.committed = true};
            for (int rarity = RARITY_COMMON; rarity <= RARITY_MYTHIC; rarity++)
                player.nexus_run.escrow_units[rarity] = rolls[rarity];
            NexusAward award = NexusAwardEscrow(&player, &event);
            assert(award.unit_count == wanted);
            for (int n = 0; n < award.unit_count; n++)
                assert(NexusEventListsRewardHero(&event, player.roster[award.unit_roster[n]].id));
        }
    }
    cJSON_Delete(maps);
    assert(listed_events == (int)(sizeof(listing) / sizeof(listing[0])));
}

static void TestNexusLootRowsStayInsideTheLorePanelBody(void) {
    Rectangle lore = {0.0f, NEXUS_LORE_PANEL_Y, 400.0f, 360.0f};
    for (int rows = 1; rows <= 4; rows++) {
        float previous_bottom = lore.y + NEXUS_LOOT_AREA_TOP;
        for (int row = 0; row < rows; row++) {
            Rectangle icon = NexusLootIconRect(lore, row, rows);
            assert(icon.y >= previous_bottom && icon.width == icon.height);
            assert(icon.height >= NEXUS_LOOT_ICON_SIZE - NEXUS_LOOT_ICON_GAP);
            previous_bottom = icon.y + icon.height;
        }
        assert(previous_bottom <= lore.y + NEXUS_LOOT_AREA_BOTTOM);
    }
}

static int TestNexusFlyersOfKind(const Nexus *nexus, NexusLootKind kind) {
    int count = 0;
    for (int i = 0; i < nexus->flyer_count; i++) count += nexus->flyers[i].kind == kind;
    return count;
}

static void TestNexusLootFliesOnlyWhatTheBattleWon(void) {
    static Nexus nexus;
    memset(&nexus, 0, sizeof(nexus));
    PlayerNexusRun run = {.escrow_gold = 1400, .escrow_xp = 400};
    run.escrow_units[RARITY_RARE] = 1;
    assert(NexusLaunchLootFlight(&nexus, &run, 1) == 0);

    NexusRememberLoot(&nexus, &run);
    run.escrow_gold += 1400;
    run.escrow_xp += 400;
    run.escrow_units[RARITY_RARE]++;
    run.escrow_units[RARITY_EPIC]++;
    run.escrow_potions = 2;
    assert(NexusLaunchLootFlight(&nexus, &run, 1) == 2 + 2 + NEXUS_LOOT_FLY_COINS);
    assert(TestNexusFlyersOfKind(&nexus, NEXUS_LOOT_HEROES) == 2);
    assert(TestNexusFlyersOfKind(&nexus, NEXUS_LOOT_POTIONS) == 2);
    assert(TestNexusFlyersOfKind(&nexus, NEXUS_LOOT_GOLD) == NEXUS_LOOT_FLY_COINS);
    assert(nexus.flyers[0].rarity == RARITY_RARE && nexus.flyers[1].rarity == RARITY_EPIC);
    assert(nexus.flyers[1].delay == NEXUS_LOOT_FLY_STAGGER);

    float longest = NEXUS_LOOT_FLY_ITEM_TIME + NEXUS_LOOT_FLY_STAGGER;
    NexusUpdateLootFlight(&nexus, longest - 0.05f);
    assert(nexus.flyer_count > 0);
    NexusUpdateLootFlight(&nexus, 0.1f);
    assert(nexus.flyer_count == 0);

    NexusRememberLoot(&nexus, &run);
    run.escrow_xp += 400;
    assert(NexusLaunchLootFlight(&nexus, &run, 2) == 0);
    assert(NexusLaunchLootFlight(&nexus, &run, 2) == 0);
}

static void TestNexusQuitScreenListsWonLootInOrder(void) {
    PlayerNexusRun run = {0};
    assert(NexusQuitLootOf(&run, 0.0f).count == 0);

    run.escrow_gold = 2800;
    run.escrow_xp = 800;
    run.escrow_units[RARITY_RARE] = 1;
    run.escrow_units[RARITY_EPIC] = 2;
    NexusQuitLoot loot = NexusQuitLootOf(&run, 0.0f);
    assert(loot.count == 3 && loot.counts[0] == 1 && loot.counts[1] == 2800 && loot.counts[2] == 800);
    loot = NexusQuitLootOf(&run, NEXUS_PREVIEW_PERIOD + NEXUS_PREVIEW_FADE_TIME);
    assert(loot.counts[0] == 2 && loot.alphas[0] == 1.0f);

    run.escrow_potions = 3;
    loot = NexusQuitLootOf(&run, 0.0f);
    assert(loot.count == NEXUS_QUIT_LOOT_MAX && loot.counts[1] == 3 && loot.counts[3] == 800);
}

static void TestServerActionsStayLocalWithoutABackend(void) {
    ServerActionSubmit(ServerActionCreate("battle"));
    assert(ServerActionsDrained());
    cJSON *reply = NULL;
    assert(!ServerActionsTakeReply(SERVER_REPLY_NEXUS_AWARD, &reply) && !reply);
}

static void TestRuneBonusStacksAndScalesRewards(void) {
    static PlayerRunes runes;
    runes = (PlayerRunes){0};
    long long now = 1000;
    RuneActivate(&runes, 0, 0, RuneGrantById(&runes, "rune-power-3", now), now);
    RuneActivate(&runes, 0, 1, RuneGrantById(&runes, "rune-power-5", now), now);
    RuneBonus bonus = RuneSquadBonus(&runes, 0, now);
    assert(bonus.power_pct == 70);
    assert(RuneSquadBonus(&runes, 1, now).power_pct == 0);
    assert(RuneApplyPct(100, 70) == 170);
    assert(RuneApplyPct(100, 0) == 100);
    assert(RuneSquadBonus(&runes, 0, now + 11 * RUNE_SECONDS_PER_MINUTE).power_pct == 50);

    runes = (PlayerRunes){0};
    runes.prestige_unlocked[0] = true;
    RuneActivate(&runes, 0, RUNE_PRESTIGE_SLOT, RuneGrantById(&runes, "rune-dispel-7", now), now);
    assert(RuneSquadBonus(&runes, 0, now).curse_power_immune);
}

static void TestRuneMitigationAndRetaliation(void) {
    assert(SimDamageAfterResist(1000, 600, 0) == 400);
    assert(SimDamageAfterResist(100, 600, 0) == SIM_RUNE_SHIELDED_HIT_MIN_DAMAGE);
    assert(SimDamageAfterResist(1000, 0, 75) == 250);
    assert(SimDamageAfterResist(1000, 0, 0) == 1000);
    assert(SimDamageAfterResist(1000, 0, 125) == SIM_RUNE_SHIELDED_HIT_MIN_DAMAGE);

    BattleSim s = {0};
    Character attacker, target;
    Ability attacker_ability, target_ability;
    TestCharacter(&attacker, &attacker_ability, "rune_attacker", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&target, &target_ability, "rune_target", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &attacker);
    SimUnitInit(&s, 1, 0, &target);
    s.rng = 7;
    s.rune_bonus[1].retaliation_pct = 10;
    int health = s.units[0].health;
    SimAttack(&s, 0, &SIM_RECIPE_DEFAULT, &(AttackRecipe){.target = RECIPE_TARGET_ABILITY}, true, false);
    int dealt = s.units[SQUAD_SLOT_COUNT].max_health - s.units[SQUAD_SLOT_COUNT].health;
    assert(dealt > 0);
    assert(s.units[0].health == health - (int)lroundf(dealt * 0.1f));

    int after = s.units[0].health;
    s.rune_bonus[0].stealth = true;
    SimAttack(&s, 0, &SIM_RECIPE_DEFAULT, &(AttackRecipe){.target = RECIPE_TARGET_ABILITY}, true, false);
    assert(s.units[0].health == after);
    s.rune_bonus[1].perceptive = true;
    SimAttack(&s, 0, &SIM_RECIPE_DEFAULT, &(AttackRecipe){.target = RECIPE_TARGET_ABILITY}, true, false);
    assert(s.units[0].health < after);
}

static void TestRuneResistsBlockAilments(void) {
    BattleSim s = {0};
    Character attacker, target;
    Ability attacker_ability, target_ability;
    TestCharacter(&attacker, &attacker_ability, "rune_attacker", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    TestCharacter(&target, &target_ability, "rune_target", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 10000);
    SimUnitInit(&s, 0, 0, &attacker);
    SimUnitInit(&s, 1, 0, &target);
    s.rng = 11;
    s.rune_bonus[1] = (RuneBonus){
        .stun_resist_pct = 100, .slow_resist_pct = 100, .drain_resist_pct = 100, .curse_power_immune = true
    };
    AttackRecipe hit = {
        .target = RECIPE_TARGET_ABILITY,
        .stun_pct = 100,
        .slow_pct = 100,
        .slow_amt = -50,
        .drain_pct = 50,
        .curse_power_pct = 100
    };
    SimAttack(&s, 0, &SIM_RECIPE_DEFAULT, &hit, true, false);
    const SimUnit *t = &s.units[SQUAD_SLOT_COUNT];
    assert(!t->stunned && !t->curse_power);
    assert(t->cur_initiative == 0 && t->power == t->start_power);

    s.rune_bonus[1] = (RuneBonus){0};
    SimAttack(&s, 0, &SIM_RECIPE_DEFAULT, &hit, true, false);
    assert(t->stunned && t->curse_power);
    assert(t->cur_initiative == -50 && t->power < t->start_power);
}

static void TestRuneStatsAndTargeting(void) {
    BattleSim s = {0};
    Character attacker, weak, strong;
    Ability a0, a1, a2;
    TestCharacter(&attacker, &a0, "rune_attacker", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 1000);
    TestCharacter(&weak, &a1, "rune_weak", "ABILITY_DAMAGE_ONE", TARGET_ONE, 50, 1000);
    TestCharacter(&strong, &a2, "rune_strong", "ABILITY_DAMAGE_ONE", TARGET_ONE, 500, 1000);
    SimUnitInit(&s, 0, 0, &attacker);
    SimUnitInit(&s, 1, 0, &weak);
    SimUnitInit(&s, 1, 2, &strong);
    int power = s.units[0].power, health = s.units[0].max_health;
    RuneBonus stats = {.power_pct = 50, .health_pct = 20};
    SimUnitsRuneBonus(s.units, 0, &stats, NULL);
    assert(s.units[0].power == RuneApplyPct(power, 50) && s.units[0].start_power == s.units[0].power);
    assert(s.units[0].max_health == RuneApplyPct(health, 20) && s.units[0].health == s.units[0].max_health);

    const SimUnit *weak_unit = &s.units[SQUAD_SLOT_COUNT], *strong_unit = &s.units[SQUAD_SLOT_COUNT + 2];
    float base_weak = SimTargetWeight(&s, &s.units[0], weak_unit);
    float base_strong = SimTargetWeight(&s, &s.units[0], strong_unit);
    s.rune_bonus[0].target_level[RUNE_TARGET_HIGHEST_POWER] = 6;
    assert(SimTargetWeight(&s, &s.units[0], weak_unit) == base_weak);
    assert(SimTargetWeight(&s, &s.units[0], strong_unit) == base_strong * 4.0f);

    s.rng = 3;
    s.rune_bonus[0] = (RuneBonus){.initiative_steps = 1};
    int roll = SimRollInitiative(&s, &s.units[0]);
    assert(roll >= (s.units[0].init_class + 1) * SIM_INIT_CLASS_SPAN);
}

static void TestRuneSaveRoundTrip(void) {
    static Player source, loaded;
    source = (Player){0};
    ProgressionInitializePlayerDefaults(&source);
    long long now = RuneNow();
    uint64_t power = RuneGrantById(&source.runes, "rune-power-6-2", now);
    uint64_t idle = RuneGrantById(&source.runes, "rune-greed-3", now);
    source.runes.prestige_unlocked[1] = true;
    assert(RuneActivate(&source.runes, 3, 1, power, now) == RUNE_ASSIGN_OK);
    source.runes.seen = 1;

    const char *path = "tests/rune_save_test.dat";
    assert(ProgressionSaveToPath(&source, path));
    loaded = (Player){0};
    ProgressionInitializePlayerDefaults(&loaded);
    assert(ProgressionLoadFromPath(&loaded, path));
    assert(loaded.runes.count == 2 && loaded.runes.seen == 1);
    assert(loaded.runes.next_uuid == source.runes.next_uuid);
    assert(loaded.runes.prestige_unlocked[1] && !loaded.runes.prestige_unlocked[0]);
    assert(RuneInSlot(&loaded.runes, 3, 1)->uuid == power);
    assert(RuneInSlot(&loaded.runes, 3, 1)->expire_at == source.runes.items[0].expire_at);
    assert(RuneDefFor(RuneByUuid(&loaded.runes, idle)) == RuneDefAt(RuneDefIndex("rune-greed-3")));
    remove(path);
}

static Game *RunePopupTestBattle(void) {
    static Game game;
    memset(&game, 0, sizeof(game));
    ProgressionInitializePlayerDefaults(&game.player);
    memset(game.player.squads, -1, sizeof(game.player.squads));
    game.screen = SCREEN_BATTLE;
    return &game;
}

static void TestTheBattleRunePopupClosesBackToTheSameBattle(void) {
    Game *g = RunePopupTestBattle();
    GameOpenBattleRunes(g);
    assert(RunesPopupIsOpen(&g->runes) && g->screen == SCREEN_BATTLE);
    assert(GameHandleBattleBack(g) && g->runes.leave_done == RUNES_LEAVE_RETURN);
    GameHandleBattleRunesLeave(g, g->runes.leave_done);
    assert(!RunesPopupIsOpen(&g->runes) && g->screen == SCREEN_BATTLE);

    GameOpenBattleRunes(g);
    RunesOpen(&g->runes, &g->player);
    assert(!RunesPopupIsOpen(&g->runes));
}

static void TestClosingTheBattleRunePopupShowsTheBoostedPower(void) {
    Game *g = RunePopupTestBattle();
    Character hero;
    Ability ability;
    TestCharacter(&hero, &ability, "rune-popup-hero", "test", TARGET_ONE, 100, 1000);
    g->player.roster = &hero;
    g->player.roster_abilities = &ability;
    g->player.roster_count = 1;
    g->player.squads[0][0] = 0;
    BattleUiShowSquads(&g->battle_ui, &g->player, &g->battle.enemy_roster);
    int plain_power = g->battle_ui.plates[0][0].power;
    assert(plain_power > 0);

    long long now = RuneNow();
    GameOpenBattleRunes(g);
    uint64_t power = RuneGrantById(&g->player.runes, "rune-power-5", now);
    assert(RuneActivate(&g->player.runes, 0, 0, power, now) == RUNE_ASSIGN_OK);
    GameHandleBattleRunesLeave(g, RUNES_LEAVE_RETURN);

    int power_pct = RuneSquadBonus(&g->player.runes, 0, now).power_pct;
    assert(power_pct > 0 && g->battle_ui.plates[0][0].power == RuneApplyPct(plain_power, power_pct));
}

static void TestTheBattleRunePopupAsksBeforeDroppingAnUnusedRune(void) {
    Game *g = RunePopupTestBattle();
    uint64_t power = RuneGrantById(&g->player.runes, "rune-power-5", RuneNow());
    GameOpenBattleRunes(g);
    g->runes.pending[0] = power;
    assert(GameHandleBattleBack(g));
    assert(g->runes.dialog == RUNES_DIALOG_APPLY_CHANGES && g->runes.leave_done == RUNES_LEAVE_NONE);
    setenv("HOD_NO_SAVE", "1", 1);
    RunesApplyConfirm(&g->runes, &g->player, g->runes.dialog, true);
    unsetenv("HOD_NO_SAVE");
    assert(RuneInSlot(&g->player.runes, 0, 0)->uuid == power);
    assert(g->runes.leave_done == RUNES_LEAVE_RETURN && RunesTakeActivationFx(&g->runes));
}

static void TestTheBattleRunePopupKeepsTheSquadWhenTheOtherIsEmpty(void) {
    Game *g = RunePopupTestBattle();
    GameOpenBattleRunes(g);
    g->runes.leave_squad = 1;
    assert(PlayerSquadCount(&g->player, 1) == 0);
    GameHandleBattleRunesLeave(g, RUNES_LEAVE_SELECT_SQUAD);
    assert(g->player.current_squad == 0 && RunesPopupIsOpen(&g->runes));
}

static void TestRuneActivationFx(void) {
    RunesScreen runes = {0};
    assert(!RunesTakeActivationFx(&runes));
    RunesPlayActivationStep(&runes);
    assert(RunesTakeActivationFx(&runes));
    assert(!RunesTakeActivationFx(&runes));

    cJSON *root = JsonLoadFile("data/fx_presets.json");
    bool activation = false, aura = false;
    const cJSON *preset = NULL;
    cJSON_ArrayForEach(preset, cJSON_GetObjectItemCaseSensitive(root, "presets")) {
        activation = activation || !strcmp(JsonStr(preset, "name"), RUNE_ACTIVATION_FX);
        aura = aura || !strcmp(JsonStr(preset, "name"), BATTLE_FX[BATTLE_FX_RUNE_AURA]);
    }
    cJSON_Delete(root);
    assert(activation && aura);
}

static void TestPrestigeSlotCostsGems(void) {
    static Player player;
    player = (Player){.gems = RUNE_PRESTIGE_UNLOCK_GEMS - 1};
    assert(!PlayerUnlockPrestigeRuneSlot(&player, 0));
    player.gems = RUNE_PRESTIGE_UNLOCK_GEMS;
    assert(PlayerUnlockPrestigeRuneSlot(&player, 0));
    assert(player.gems == 0 && player.runes.prestige_unlocked[0]);
    assert(!PlayerUnlockPrestigeRuneSlot(&player, 0));
}

static void TestGalleryRecordsTrackDiscoveryAndBadge(void) {
    PlayerGallery gallery = {0};
    GalleryRecordOwned(&gallery, "UNIT_A", TIER_I, true);
    assert(gallery.badge == 0);
    const GalleryRecord *record = GalleryRecordFind(&gallery, "UNIT_A");
    assert(record && record->owned_tiers == 1 && !record->new_owned);

    GalleryRecordOwned(&gallery, "UNIT_A", TIER_I, false);
    assert(gallery.badge == 0);
    GalleryRecordOwned(&gallery, "UNIT_A", TIER_III, false);
    record = GalleryRecordFind(&gallery, "UNIT_A");
    assert(gallery.badge == 1 && record->owned_tiers == 5 && record->new_owned);

    GalleryRecordBattleUnit(&gallery, "UNIT_B", false);
    assert(gallery.badge == 2);
    GalleryRecordBattleUnit(&gallery, "UNIT_B", false);
    assert(gallery.badge == 2);
    GalleryRecordBattleUnit(&gallery, "UNIT_B", true);
    record = GalleryRecordFind(&gallery, "UNIT_B");
    assert(gallery.badge == 3 && record->fought && record->defeated && record->new_defeated);

    assert(GalleryRecordClearNew(&gallery, "UNIT_B"));
    assert(!GalleryRecordClearNew(&gallery, "UNIT_B"));
    assert(gallery.badge == 3);
    GalleryFree(&gallery);
}

static void TestGalleryCatalogMatchesReferenceRules(void) {
    GalleryCatalog catalog;
    GalleryCatalogLoad(&catalog, HOD_CACHE "characters.json");
    assert(catalog.count > 0 && catalog.group_count > 0 && catalog.specialty_count > 0);
    for (int i = 0; i < catalog.count; i++) {
        const Character *unit = &catalog.units[i];
        assert(unit->rarity != RARITY_MYTHIC);
        assert(unit->ability->key[0] == '\0' || unit->ability == &catalog.abilities[i]);
        if (i == 0) continue;
        const Character *previous = &catalog.units[i - 1];
        assert(CharacterShownRarity(previous) >= CharacterShownRarity(unit));
        if (CharacterShownRarity(previous) == CharacterShownRarity(unit))
            assert(
                previous->stats[GalleryLowestTier(previous)].base_power >=
                unit->stats[GalleryLowestTier(unit)].base_power
            );
    }
    for (int g = 1; g < catalog.group_count; g++) assert(strcasecmp(catalog.groups[g - 1], catalog.groups[g]) < 0);

    PlayerGallery gallery = {0};
    int *matches = (int *)MemAlloc((unsigned int)catalog.count * sizeof(int));
    GalleryProgress progress;
    GallerySelection selection = {.category = GALLERY_CATEGORY_RARITY, .rarity = RARITY_COMMON};
    int commons = GalleryQuery(&catalog, &gallery, &selection, GALLERY_FILTER_NONE, matches, &progress);
    assert(commons > 0 && progress.total == commons && progress.owned == 0);
    const char *first_id = catalog.units[matches[0]].id;

    GalleryRecordOwned(&gallery, first_id, GalleryLowestTier(&catalog.units[matches[0]]), false);
    GalleryRecordBattleUnit(&gallery, first_id, true);
    assert(GalleryQuery(&catalog, &gallery, &selection, GALLERY_FILTER_OWNED, matches, &progress) == 1);
    assert(progress.total == commons && progress.owned == 1 && progress.defeated == 1 && progress.new_owned);
    assert(GalleryQuery(&catalog, &gallery, &selection, GALLERY_FILTER_DEFEATED, matches, &progress) == 1);

    GalleryTotals totals = GalleryTotalsCompute(&catalog, &gallery);
    assert(totals.total == catalog.count && totals.owned == 1);
    assert(totals.rarity_owned[RARITY_COMMON - RARITY_COMMON] == 1);

    selection = (GallerySelection){.category = GALLERY_CATEGORY_FACTION, .faction = GALLERY_FACTION_DUAL};
    assert(GalleryQuery(&catalog, &gallery, &selection, GALLERY_FILTER_NONE, matches, &progress) > 0);
    for (int i = 0; i < progress.total; i++) assert(catalog.units[matches[i]].faction >= FACTION_WHITE_RED);

    char key[GALLERY_KEY_CAP];
    GallerySubcategoryTitleKey(key, sizeof(key), &catalog, &selection);
    assert(!strcmp(key, "GALLERY_DUAL_TITLE"));

    assert(GalleryRarityStep(RARITY_LEGENDARY, 1) == RARITY_COMMON);
    assert(GalleryRarityStep(RARITY_COMMON, -1) == RARITY_LEGENDARY);
    assert(GalleryFactionStep(GALLERY_FACTION_BLACK, -1) == GALLERY_FACTION_DUAL);
    assert(GalleryCategoryStep(GALLERY_CATEGORY_SPECIALTY, 1) == GALLERY_CATEGORY_ALL);
    assert(GalleryCategoryStep(GALLERY_CATEGORY_ALL, -1) == GALLERY_CATEGORY_SPECIALTY);

    MemFree(matches);
    GalleryFree(&gallery);
    GalleryCatalogUnload(&catalog);
}

static void TestGalleryRecordsBattleCasualties(void) {
    static BattleRoster enemies;
    static BattleSim sim;
    memset(&enemies, 0, sizeof(enemies));
    memset(&sim, 0, sizeof(sim));
    StrCopy(enemies.chars[0].id, sizeof(enemies.chars[0].id), "UNIT_FALLEN");
    StrCopy(enemies.chars[1].id, sizeof(enemies.chars[1].id), "UNIT_STANDING");
    enemies.present[0] = enemies.present[1] = true;
    sim.units[SQUAD_SLOT_COUNT + 1].health = 10;

    PlayerGallery gallery = {0};
    GalleryRecordBattle(&gallery, &enemies, &sim);
    assert(gallery.count == 2);
    assert(GalleryRecordFind(&gallery, "UNIT_FALLEN")->defeated);
    assert(GalleryRecordFind(&gallery, "UNIT_STANDING")->fought);
    assert(!GalleryRecordFind(&gallery, "UNIT_STANDING")->defeated);
    GalleryFree(&gallery);
}

#define ROSTER_TEST_HERO_STRIDE 2

static void RosterTestLoadCatalogRoster(Player *player) {
    memset(player, 0, sizeof(*player));
    ProgressionInitializePlayerDefaults(player);
    PlayerLoadRoster(player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    cJSON *catalog_root = ProgressionLoadCharacterCatalog();
    static const cJSON *definitions[PLAYER_ROSTER_CAPACITY];
    int count = 0, seen = 0;
    const cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, cJSON_GetObjectItemCaseSensitive(catalog_root, "characters")) {
        if (!StoreHeroDefinitionEligible(entry) || seen++ % ROSTER_TEST_HERO_STRIDE) continue;
        if (player->roster_count + count < PLAYER_ROSTER_CAPACITY) definitions[count++] = entry;
    }
    int first = -1;
    assert(count > 0 && PlayerRosterAppendDefinitions(player, definitions, count, &first));
    for (int i = 0; i < player->roster_count; i++) {
        Character *hero = &player->roster[i];
        hero->level = 1 + i % hero->stats[hero->tier].max_level;
    }
    cJSON_Delete(catalog_root);
}

static void TestRosterFiltersFindHeroesByFactionRarityAndGroup(void) {
    static Player player;
    static Roster roster;
    RosterTestLoadCatalogRoster(&player);
    memset(&roster, 0, sizeof(roster));

    roster.filter = ROSTER_FILTER_DUAL_FACTION;
    RosterRefreshOrder(&roster, &player);
    assert(roster.order_count > 0);
    for (int i = 0; i < roster.order_count; i++) {
        const Character *hero = &player.roster[roster.order[i]];
        int factions = FactionIsWhite(hero->faction) + FactionIsRed(hero->faction) + FactionIsBlue(hero->faction) +
                       FactionIsBlack(hero->faction);
        assert(!hero->giant && factions == 2);
    }

    int by_rarity = 0;
    for (RosterFilter filter = ROSTER_FILTER_COMMON; filter <= ROSTER_FILTER_MYTHIC; filter++) {
        roster.filter = filter;
        RosterRefreshOrder(&roster, &player);
        for (int i = 0; i < roster.order_count; i++)
            assert(
                CharacterShownRarity(&player.roster[roster.order[i]]) == RARITY_COMMON + (filter - ROSTER_FILTER_COMMON)
            );
        by_rarity += roster.order_count;
    }
    assert(by_rarity == player.roster_count);

    RosterOpenMenu(&roster, &player, ROSTER_MENU_FILTER);
    assert(roster.filter_row_count > ROSTER_FILTER_FIXED_CHOICES);
    assert(roster.filter_rows[ROSTER_FILTER_ALL].count == player.roster_count);
    for (int row = ROSTER_FILTER_FIXED_CHOICES; row < roster.filter_row_count; row++) {
        const RosterFilterRow *group = &roster.filter_rows[row];
        assert(group->filter == ROSTER_FILTER_GROUP && group->count > 0);
        if (row > ROSTER_FILTER_FIXED_CHOICES)
            assert(strcasecmp(CharacterGroupTitle(group[-1].group), CharacterGroupTitle(group->group)) <= 0);
        for (int other = ROSTER_FILTER_FIXED_CHOICES; other < row; other++)
            assert(strcmp(roster.filter_rows[other].group, group->group) != 0);
        RosterPickFilter(&roster, &player, group);
        assert(roster.order_count == group->count && roster.menu == ROSTER_MENU_NONE);
        for (int i = 0; i < roster.order_count; i++)
            assert(CharacterInGroup(&player.roster[roster.order[i]], group->group));
        RosterOpenMenu(&roster, &player, ROSTER_MENU_FILTER);
    }
}

static bool RosterTestShows(const Roster *roster, int index) {
    for (int i = 0; i < roster->order_count; i++)
        if (roster->order[i] == index) return true;
    return false;
}

static bool RosterTestSquadCanEnterWith(const PvpEvent *event, const Character *hero) {
    const Character *alone[SQUAD_SLOT_COUNT] = {hero};
    return PvpSquadRulesJudge(&event->rules, alone, PVP_RULE_ANY_SIDE).kind == PVP_SQUAD_ALLOWED;
}

static bool RosterTestBattleBoosts(const PvpEvent *event, const Character *hero) {
    static SimUnit units[SIM_UNIT_COUNT];
    memset(units, 0, sizeof(units));
    units[0] = (SimUnit){.present = true, .ch = hero, .power = 100, .max_health = 100};
    SimUnitsGameChanger(units, &event->changer, NULL);
    return units[0].power > 100 || units[0].max_health > 100;
}

static void TestRosterEventFilterFollowsTheLivePvpEvent(void) {
    static Player player;
    static Roster roster;
    RosterTestLoadCatalogRoster(&player);
    memset(&roster, 0, sizeof(roster));
    roster.filter = ROSTER_FILTER_EVENT;

    const PvpEventRules *rules = &PvpTableEnsure()->events;
    long long shift_before = server_now_shift;
    long long first = PvpEventCycle(ServerNow());
    int boosting = 0, restricting = 0, neither = 0;
    for (long long step = 0; step < rules->guild_every_cycles * rules->catalog_count; step++) {
        const PvpEvent *event = PvpEventForCycle(first + step);
        RosterSyncEvent(&roster, &player);
        assert(roster.event_cycle == first + step);
        for (int i = 0; i < player.roster_count; i++) {
            const Character *hero = &player.roster[i];
            bool expected = event->changer.effect_count > 0
                                ? RosterTestBattleBoosts(event, hero)
                                : event->rules.active && RosterTestSquadCanEnterWith(event, hero);
            assert(RosterTestShows(&roster, i) == expected);
        }
        RosterOpenMenu(&roster, &player, ROSTER_MENU_FILTER);
        assert(roster.filter_rows[ROSTER_FILTER_EVENT].count == roster.order_count);
        bool boosts = event->changer.effect_count > 0;
        assert((roster.order_count > 0) == (boosts || event->rules.active));
        boosting += boosts;
        restricting += !boosts && event->rules.active;
        neither += !boosts && !event->rules.active;
        ServerNowShift(server_now_shift + rules->duration_seconds);
    }
    assert(boosting > 0 && restricting > 0 && neither > 0);
    ServerNowShift(shift_before);
}

static void TestRosterDuplicatesFilterShowsEveryCopyOfARepeatedHero(void) {
    static Player player;
    static Roster roster;
    RosterTestLoadCatalogRoster(&player);
    memset(&roster, 0, sizeof(roster));
    int last = player.roster_count - 1;
    Character *copy = &player.roster[last];
    StrCopy(copy->id, sizeof(copy->id), player.roster[0].id);
    copy->tier = player.roster[0].tier == TIER_I ? TIER_II : TIER_I;

    roster.filter = ROSTER_FILTER_DUPLICATES;
    RosterRefreshOrder(&roster, &player);
    for (int i = 0; i < player.roster_count; i++)
        assert(RosterTestShows(&roster, i) == (PlayerRosterDefinitionCount(&player, player.roster[i].id) > 1));
    assert(RosterTestShows(&roster, 0) && RosterTestShows(&roster, last));
    assert(roster.order_count < player.roster_count);
    RosterOpenMenu(&roster, &player, ROSTER_MENU_FILTER);
    assert(roster.filter_rows[ROSTER_FILTER_DUPLICATES].count == roster.order_count);

    player.roster_count = 1;
    RosterRefreshOrder(&roster, &player);
    assert(roster.order_count == 0);
}

static long long RosterTestSortValue(RosterSort sort, const Character *hero) {
    switch (sort) {
        case ROSTER_SORT_NEWEST:
            return (long long)hero->instance_id;
        case ROSTER_SORT_LEVEL:
            return hero->level;
        case ROSTER_SORT_POWER:
            return CharacterStatPower(hero);
        case ROSTER_SORT_HEALTH:
            return CharacterStatHealth(hero);
        case ROSTER_SORT_INITIATIVE:
            return hero->speed;
        default:
            return CharacterShownRarity(hero);
    }
}

static void TestRosterSortsOrderHeroesAndTapAgainReverses(void) {
    static Player player;
    static Roster roster;
    RosterTestLoadCatalogRoster(&player);
    memset(&roster, 0, sizeof(roster));
    for (RosterSort sort = ROSTER_SORT_RARITY; sort < ROSTER_SORT_COUNT; sort++) {
        roster.sort = (RosterSort)((sort + 1) % ROSTER_SORT_COUNT);
        roster.sort_reversed = true;
        for (int pass = 0; pass < 2; pass++) {
            RosterOpenMenu(&roster, &player, ROSTER_MENU_SORT);
            RosterPickSort(&roster, &player, sort);
            assert(roster.sort == sort && roster.sort_reversed == (pass == 1));
            assert(roster.order_count == player.roster_count && roster.menu == ROSTER_MENU_NONE);
            for (int i = 1; i < roster.order_count; i++) {
                const Character *before = &player.roster[roster.order[i - 1]];
                const Character *after = &player.roster[roster.order[i]];
                int order = sort == ROSTER_SORT_NAME
                                ? strcasecmp(CharacterName(before), CharacterName(after))
                                : (RosterTestSortValue(sort, before) < RosterTestSortValue(sort, after)) -
                                      (RosterTestSortValue(sort, before) > RosterTestSortValue(sort, after));
                assert(roster.sort_reversed ? order >= 0 : order <= 0);
            }
        }
    }

    int squad_hero = PlayerSquadUnitAt(&player, player.current_squad, 0);
    assert(squad_hero >= 0);
    roster.pin_squad = true;
    RosterPickSort(&roster, &player, ROSTER_SORT_NAME);
    bool squad_seen_last = false;
    for (int i = 0; i < roster.order_count; i++) {
        bool in_squad = PlayerSquadFindUnit(&player, player.current_squad, roster.order[i]) >= 0;
        assert(!(in_squad && squad_seen_last));
        squad_seen_last = !in_squad;
    }
}

static void TestGalleryPersistence(void) {
    Player source = {0}, loaded = {0};
    ProgressionInitializePlayerDefaults(&source);
    ProgressionInitializePlayerDefaults(&loaded);
    GalleryRecordOwned(&source.gallery, "UNIT_A", TIER_II, false);
    GalleryRecordBattleUnit(&source.gallery, "UNIT_B", true);
    const char *path = "/tmp/hod_gallery_save_test.dat";
    assert(ProgressionSaveToPath(&source, path));
    assert(ProgressionLoadFromPath(&loaded, path));
    remove(path);

    assert(loaded.gallery.seeded && loaded.gallery.badge == 2 && loaded.gallery.count == 2);
    const GalleryRecord *owned = GalleryRecordFind(&loaded.gallery, "UNIT_A");
    const GalleryRecord *fought = GalleryRecordFind(&loaded.gallery, "UNIT_B");
    assert(owned && owned->owned_tiers == 2 && owned->new_owned);
    assert(fought && fought->fought && fought->defeated && fought->new_fought && fought->new_defeated);
    GalleryFree(&source.gallery);
    GalleryFree(&loaded.gallery);
}

static const char *const MISSION_TEST_TABLE =
    "{\"missions\":["
    "{\"series\":0,\"tier\":0,\"id\":\"a51\",\"stat\":\"faction_hits\",\"target\":1,\"gold\":0,\"gems\":2},"
    "{\"series\":0,\"tier\":1,\"id\":\"a52\",\"stat\":\"squad_faction\",\"target\":1,\"gold\":500,\"gems\":0},"
    "{\"series\":0,\"tier\":2,\"id\":\"a53\",\"stat\":\"squad_faction\",\"target\":1,\"gold\":0,\"gems\":3,"
    "\"faction\":1},"
    "{\"series\":1,\"tier\":0,\"id\":\"a19\",\"stat\":\"gold_earned\",\"target\":100,\"gold\":500,\"gems\":0}"
    "]}";

static void MissionTestLoadTable(void) {
    const char *path = "/tmp/hoda_mission_test.json";
    assert(SaveFileText(path, (char *)MISSION_TEST_TABLE));
    assert(MissionCatalogLoad(path));
    assert(MissionCount() == 4 && MissionSeriesCount() == 2);
    assert(MissionSeriesTierCount(0) == 3 && MissionSeriesTierCount(1) == 1);
    remove(path);
}

static void TestMissionSeriesPicksTheClaimableTier(void) {
    MissionTestLoadTable();
    PlayerMissions m = {0};
    assert(MissionSeriesCurrent(&m, 0) == 0);
    assert(!MissionSeriesNeedsCollection(&m, 0));

    MissionRaiseProgress(&m, 1, 1);
    assert(MissionSeriesNeedsCollection(&m, 0));
    assert(MissionSeriesCurrent(&m, 0) == 1);
    assert(MissionUnseenClaimableCount(&m) == 1);
    MissionMarkAllSeen(&m);
    assert(MissionUnseenClaimableCount(&m) == 0);

    m.claimed[0] = m.claimed[1] = m.claimed[2] = true;
    assert(MissionSeriesCurrent(&m, 0) == 2);
}

static void TestMissionProgressNeverDrops(void) {
    MissionTestLoadTable();
    PlayerMissions m = {0};
    MissionRaiseProgress(&m, 3, 40);
    MissionRaiseProgress(&m, 3, 10);
    assert(m.progress[3] == 40);
}

static void TestMissionClaimPaysOnce(void) {
    MissionTestLoadTable();
    static Player player;
    memset(&player, 0, sizeof(player));
    assert(!MissionsClaim(&player, 3));
    MissionRaiseProgress(&player.missions, 3, 100);
    player.gold = 7;
    assert(MissionsClaim(&player, 3));
    assert(player.gold == 507 && player.missions.claimed[3]);
    assert(!MissionsClaim(&player, 3));
    assert(player.gold == 507);
    assert(!MissionsClaim(&player, MISSION_CAPACITY));

    MissionTotals totals = MissionComputeTotals(&player.missions);
    assert(totals.claimed == 1 && totals.total == 4);
    assert(totals.gold_claimed == 500 && totals.gold_total == 1000);
    assert(totals.gems_claimed == 0 && totals.gems_total == 5);
}

static void TestMissionGoldTrackerIgnoresSpendingAndClaims(void) {
    static Player player;
    memset(&player, 0, sizeof(player));
    player.gold = 100;
    MissionTrackEarnedGold(&player);
    assert(player.missions.counters[MISSION_STAT_GOLD_EARNED] == 0);
    player.gold = 160;
    MissionTrackEarnedGold(&player);
    assert(player.missions.counters[MISSION_STAT_GOLD_EARNED] == 60);
    player.gold = 10;
    MissionTrackEarnedGold(&player);
    assert(player.missions.counters[MISSION_STAT_GOLD_EARNED] == 60);
}

static void TestMissionBattleRecording(void) {
    MissionTestLoadTable();
    static Player player;
    static BattleSim sim;
    memset(&player, 0, sizeof(player));
    memset(&sim, 0, sizeof(sim));
    sim.action_count = 2;
    sim.actions[0].actor = 0;
    sim.actions[0].target_count = 2;
    sim.actions[0].targets[0] =
        (BattleSimTarget){.unit = SQUAD_SLOT_COUNT, .health_delta = -100, .health_faction_delta = -20};
    sim.actions[0].targets[1] = (BattleSimTarget){.unit = 1, .health_delta = 50};
    sim.actions[1].actor = SQUAD_SLOT_COUNT;
    sim.actions[1].target_count = 1;
    sim.actions[1].targets[0] = (BattleSimTarget){.unit = 0, .health_delta = -999};

    long long first_day = 1700000000LL;
    MissionsRecordBattle(&player, &sim, 3, true, first_day);
    MissionsRecordBattle(&player, &sim, 2, false, first_day);
    PlayerMissions *m = &player.missions;
    assert(m->counters[MISSION_STAT_CRITS] == 5);
    assert(m->counters[MISSION_STAT_BATTLE_DAMAGE] == 120);
    assert(m->counters[MISSION_STAT_CHALLENGE_ATTEMPTS] == 1);
    assert(m->counters[MISSION_STAT_FACTION_HITS] == 2);
    assert(m->counters[MISSION_STAT_BATTLE_DAYS] == 1);
    MissionsRecordBattle(&player, &sim, 0, false, first_day + 2 * NEXUS_SECONDS_PER_DAY);
    assert(m->counters[MISSION_STAT_BATTLE_DAYS] == 2);
}

static void TestHudCurrencyTallyHoldsThenTicksUp(void) {
    HudCurrencyTally tally = {0};
    HudCurrencyTallyUpdate(&tally, 100, 0.016f);
    assert(tally.shown == 100.0);

    HudCurrencyTallyHold(&tally);
    HudCurrencyTallyUpdate(&tally, 325, 1.0f);
    assert(tally.shown == 100.0);

    assert(HudCurrencyTallyRelease(&tally, 325));
    assert(!tally.held && tally.ticking);
    HudCurrencyTallyUpdate(&tally, 325, HUD_TALLY_TIME * 0.5f);
    assert(tally.ticking && fabs(tally.shown - 212.5) < 0.01);
    HudCurrencyTallyUpdate(&tally, 325, HUD_TALLY_TIME);
    assert(!tally.ticking && tally.shown == 325.0);

    HudCurrencyTallyUpdate(&tally, 50, 0.016f);
    assert(tally.shown == 50.0);
}

static void TestHudCurrencyTallyReleaseWithoutGainSnaps(void) {
    HudCurrencyTally tally = {.initialized = true, .shown = 40.0};
    assert(!HudCurrencyTallyRelease(&tally, 40));
    HudCurrencyTallyHold(&tally);
    assert(!HudCurrencyTallyRelease(&tally, 40));
    assert(!tally.held && !tally.ticking);
}

static void TestMissionSaveRoundTrip(void) {
    MissionTestLoadTable();
    PlayerMissions saved = {0};
    saved.counters[MISSION_STAT_GOLD_EARNED] = 2500000000LL;
    saved.last_battle_day = 125300;
    MissionRaiseProgress(&saved, 3, 100);
    saved.claimed[3] = true;
    MissionRaiseProgress(&saved, 0, 1);

    cJSON *json = ProgressionSaveMissions(&saved);
    assert(json);
    PlayerMissions loaded;
    ProgressionLoadMissions(json, &loaded);
    assert(loaded.counters[MISSION_STAT_GOLD_EARNED] == 2500000000LL);
    assert(loaded.last_battle_day == 125300);
    assert(loaded.claimed[3] && !loaded.claimed[0] && MissionClaimable(&loaded, 0));
    cJSON_Delete(json);

    ProgressionLoadMissions(NULL, &loaded);
    assert(loaded.progress[3] == 0 && !loaded.claimed[3]);
}

#define GEAR_TEST_MAX_EFFECTS 16

static GearEffect gear_test_effects[GEAR_TEST_MAX_EFFECTS];
static PassiveMatchTerm gear_test_terms[GEAR_TEST_MAX_EFFECTS];
static int gear_test_effect_count;

static void GearTestReset(void) {
    GearCatalogEnsure();
    static int shipped_count;
    if (!shipped_count) shipped_count = gear_catalog.count;
    gear_catalog.count = shipped_count;
    gear_test_effect_count = 0;
}

static int GearTestDef(GearStat stat, int value, GearTrigger on, PassiveScope scope, GearBasis basis) {
    assert(gear_test_effect_count < GEAR_TEST_MAX_EFFECTS && gear_catalog.count < GEAR_CATALOG_CAPACITY);
    GearEffect *effect = &gear_test_effects[gear_test_effect_count++];
    *effect = (GearEffect){.stat = stat, .value = value, .on = on, .basis = basis};
    effect->recipient.scope = scope;
    effect->recipient.include_source = true;
    effect->wearer.scope = PASSIVE_SCOPE_SELF;
    GearDef *def = &gear_catalog.defs[gear_catalog.count];
    memset(def, 0, sizeof(*def));
    snprintf(def->id, sizeof(def->id), "test_gear_%d", gear_catalog.count);
    def->rarity = 1;
    def->effects = effect;
    def->effect_count = 1;
    return gear_catalog.count++;
}

static PassiveFilter GearTestGroupFilter(const char *group) {
    PassiveMatchTerm *term = &gear_test_terms[gear_test_effect_count];
    term->kind = PASSIVE_TERM_GROUP;
    StrCopy(term->value, sizeof(term->value), group);
    return (PassiveFilter){.has_match = true, .terms = term, .term_count = 1, .include_source = true};
}

static void GearTestUnit(BattleSim *s, Character *ch, Ability *ability, int side, int slot, int health) {
    char id[32];
    snprintf(id, sizeof(id), "gear_unit_%d_%d", side, slot);
    GearLoadout loadout = ch->gear;
    TestCharacter(ch, ability, id, "ABILITY_DAMAGE_ONE", TARGET_ONE, 1000, health);
    ch->gear = loadout;
    SimUnitInit(s, side, slot, ch);
}

static void GearTestSwing(BattleSim *s, int actor) {
    SimAttack(s, actor, &SIM_RECIPE_DEFAULT, &(AttackRecipe){.target = RECIPE_TARGET_ABILITY}, true, false);
}

static void TestGearSlotCountDecidesPrestigeSlot(void) {
    Character ch = {.gear_slots = 4, .has_prestige_slot = true};
    assert(GearSlotCount(&ch) == 4 && GearHasPrestigeSlot(&ch));
    assert(!GearSlotIsPrestige(&ch, 2) && GearSlotIsPrestige(&ch, 3));
    ch.gear_slots = 5;
    assert(GearSlotIsPrestige(&ch, 4) && !GearSlotIsPrestige(&ch, 3));
    ch.gear_slots = 3;
    assert(!GearHasPrestigeSlot(&ch) && !GearSlotIsPrestige(&ch, 2));
    ch.gear_slots = 0;
    assert(GearSlotCount(&ch) == 0);
}

static void TestGearEquipRules(void) {
    GearTestReset();
    PlayerGear gear = {0};
    Character warrior = {.gear_slots = 4, .has_prestige_slot = true, .group_count = 1};
    StrCopy(warrior.groups[0], sizeof(warrior.groups[0]), "Warrior");

    int shield = GearDefIndex("templar_shield");
    int plate = GearDefIndex("winterweight");
    int warden_plate = GearDefIndex("griffon_plate");
    int common = GearDefIndex("red_iron_maul");
    assert(shield >= 0 && plate >= 0 && warden_plate >= 0 && common >= 0);

    assert(GearCheckEquip(&gear, &warrior, 0, common) == GEAR_EQUIP_NOT_OWNED);
    gear.counts[common] = 2;
    gear.counts[shield] = gear.counts[plate] = gear.counts[warden_plate] = 1;
    assert(GearCheckEquip(&gear, &warrior, 9, common) == GEAR_EQUIP_INVALID_SLOT);
    assert(GearCheckEquip(&gear, &warrior, 0, warden_plate) == GEAR_EQUIP_CATEGORY);

    assert(GearEquip(&gear, &warrior, 0, common) == GEAR_EQUIP_OK);
    assert(gear.counts[common] == 1);
    assert(GearCheckEquip(&gear, &warrior, 1, common) == GEAR_EQUIP_DUPLICATE);
    assert(GearCheckEquip(&gear, &warrior, 0, common) == GEAR_EQUIP_OK);

    assert(GearEquip(&gear, &warrior, 1, shield) == GEAR_EQUIP_OK);
    assert(GearCheckEquip(&gear, &warrior, 2, plate) == GEAR_EQUIP_AURAS_CANNOT_STACK);
    assert(GearEquip(&gear, &warrior, 1, plate) == GEAR_EQUIP_OK);
    assert(GearInSlot(&warrior, 1) == GearDefAt(plate));
    assert(gear.counts[shield] == 0);

    warrior.specialties[warrior.specialty_count++] = SPEC_DEFENDER;
    Character defender = warrior;
    memset(&defender.gear, 0, sizeof(defender.gear));
    gear.counts[plate] = 1;
    assert(GearCheckEquip(&gear, &defender, 0, plate) == GEAR_EQUIP_AURAS_CANNOT_STACK);

    int legendary = GearDefIndex("fadesbane");
    int low = GearDefIndex("lotherings_lament");
    gear.counts[legendary] = gear.counts[low] = 1;
    assert(GearCheckEquip(&gear, &warrior, 3, low) == GEAR_EQUIP_PRESTIGE_LOCKED);
    warrior.gear.prestige_unlocked = true;
    assert(GearCheckEquip(&gear, &warrior, 3, low) == GEAR_EQUIP_INVALID_PRESTIGE);
    assert(GearCheckEquip(&gear, &warrior, 3, legendary) == GEAR_EQUIP_OK);
}

static void TestGearCategoriesUseOrAndAllSemantics(void) {
    GearTestReset();
    const GearDef *bianca = GearDefAt(GearDefIndex("bianca"));
    assert(bianca && bianca->categories_all && bianca->category_count == 2);
    Character dwarf = {.faction = FACTION_RED, .group_count = 1};
    StrCopy(dwarf.groups[0], sizeof(dwarf.groups[0]), "Dwarf");
    assert(GearUnitCanWear(&dwarf, bianca));
    dwarf.faction = FACTION_BLUE;
    assert(!GearUnitCanWear(&dwarf, bianca));

    const GearDef *maul = GearDefAt(GearDefIndex("maul_of_tacitus"));
    assert(maul && !maul->categories_all && maul->category_count == 2);
    Character tevinter = {.group_count = 1};
    StrCopy(tevinter.groups[0], sizeof(tevinter.groups[0]), "Tevinter");
    assert(GearUnitCanWear(&tevinter, maul));
}

static void TestGearLimitsNameEveryCategory(void) {
    char limits[192];
    GearFormatLimits(GearDefAt(GearDefIndex("helm_of_the_dragon_hunter")), limits, sizeof(limits));
    assert(strstr(limits, "Human, ") && !strstr(limits, ", ,") && !strstr(limits, "</color>, "));
    GearFormatLimits(GearDefAt(GearDefIndex("crow_shield")), limits, sizeof(limits));
    assert(strstr(limits, LocGet("INITIATIVE_FAST")));
    GearFormatLimits(GearDefAt(GearDefIndex("the_ancestors_greaves")), limits, sizeof(limits));
    assert(strstr(limits, LocGet("INITIATIVE_SLOW")) && strstr(limits, LocGet("INITIATIVE_MEDIUM")));
}

static void TestGearSellValueAndPrestigeUnlock(void) {
    GearTestReset();
    Player p = {.gems = GearPrestigeSlotGemCost() - 1};
    Character legend = {.gear_slots = 4, .has_prestige_slot = true};
    assert(!PlayerUnlockPrestigeGearSlot(&p, &legend) && !legend.gear.prestige_unlocked);
    p.gems = GearPrestigeSlotGemCost();
    assert(PlayerUnlockPrestigeGearSlot(&p, &legend) && legend.gear.prestige_unlocked && p.gems == 0);
    assert(!PlayerUnlockPrestigeGearSlot(&p, &legend));

    int item = GearDefIndex("red_iron_maul");
    assert(!PlayerSellGear(&p, item));
    p.gear.counts[item] = 1;
    assert(PlayerSellGear(&p, item) && p.gear.counts[item] == 0);
    assert(p.gold == GearSellValue(GearDefAt(item)) && p.gold > 0);
}

static void TestGearPacksRollInsideTheirRarityRange(void) {
    GearTestReset();
    assert(GearPackCount() == GEAR_PACK_CAPACITY);
    uint32_t rng = 12345;
    for (int p = 0; p < GearPackCount(); p++) {
        const GearPackDef *pack = GearPackAt(p);
        for (int roll = 0; roll < 200; roll++) {
            const GearDef *def = GearDefAt(GearRollFromPack(pack, &rng));
            assert(def && def->rarity >= pack->min_rarity && def->rarity <= pack->max_rarity);
        }
    }
    Player broke = {.gold = 0};
    int rolled[GEAR_PACK_MAX_ROLLS];
    assert(!PlayerBuyGearPack(&broke, GearPackAt(0), rolled));
    Player rich = {.gold = GearPackAt(0)->price, .store_rng_state = 9};
    assert(PlayerBuyGearPack(&rich, GearPackAt(0), rolled));
    assert(rich.gold == 0 && GearInventoryTotal(&rich.gear) == GearPackAt(0)->count);
}

static const GearPackDef *GearTestPack(const char *id) {
    for (int p = 0; p < GearPackCount(); p++)
        if (!strcmp(GearPackAt(p)->id, id)) return GearPackAt(p);
    return NULL;
}

static void TestGuaranteedGearPacksAlwaysGiveALegendary(void) {
    GearTestReset();
    const char *legendary_packs[] = {"masterwork", "armory"};
    for (int i = 0; i < (int)(sizeof(legendary_packs) / sizeof(*legendary_packs)); i++) {
        const GearPackDef *pack = GearTestPack(legendary_packs[i]);
        assert(pack && pack->guaranteed_rarity == RARITY_LEGENDARY);
        assert(GearPackItemGuaranteed(pack, pack->count - 1) && !GearPackItemGuaranteed(pack, 0));
        int below_guarantee = 0;
        for (int seed = 1; seed <= 400; seed++) {
            Player p = {.gems = pack->price, .store_rng_state = (uint32_t)seed};
            int rolled[GEAR_PACK_MAX_ROLLS];
            assert(PlayerBuyGearPack(&p, pack, rolled));
            assert(GearDefAt(rolled[pack->count - 1])->rarity >= RARITY_LEGENDARY);
            for (int item = 0; item < pack->count - 1; item++)
                below_guarantee += GearDefAt(rolled[item])->rarity < RARITY_LEGENDARY;
        }
        assert(below_guarantee > 0);
    }
    const GearPackDef *journeyman = GearTestPack("journeyman");
    assert(
        journeyman && journeyman->guaranteed_rarity == 0 && !GearPackItemGuaranteed(journeyman, journeyman->count - 1)
    );
}

static void TestGearStatAurasAddThenMultiply(void) {
    GearTestReset();
    int a = GearTestDef(GEAR_STAT_POWER, 10, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int b = GearTestDef(GEAR_STAT_POWER, 10, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int weaken = GearTestDef(GEAR_STAT_HEALTH, -50, GEAR_ON_BATTLE, PASSIVE_SCOPE_ENEMIES, GEAR_BASIS_BASE);
    int crit = GearTestDef(GEAR_STAT_CRIT, 7, GEAR_ON_BATTLE, PASSIVE_SCOPE_ALLIES, GEAR_BASIS_BASE);

    BattleSim s = {0};
    Character wearer = {0}, ally = {0}, enemy = {0};
    Ability abilities[3];
    wearer.gear.defs[0] = (short)(a + 1);
    wearer.gear.defs[1] = (short)(b + 1);
    wearer.gear.defs[2] = (short)(weaken + 1);
    wearer.gear.defs[3] = (short)(crit + 1);
    GearTestUnit(&s, &wearer, &abilities[0], 0, 2, 10000);
    GearTestUnit(&s, &ally, &abilities[1], 0, 3, 10000);
    GearTestUnit(&s, &enemy, &abilities[2], 1, 2, 10000);
    float ally_crit = s.units[3].crit_pct;
    SimUnitsBattleStartPassives(s.units, NULL);

    assert(s.units[2].power == 1200 && s.units[2].start_power == 1200);
    assert(s.units[3].power == 1000);
    assert(s.units[SQUAD_SLOT_COUNT + 2].health == s.units[SQUAD_SLOT_COUNT + 2].max_health);
    assert(s.units[SQUAD_SLOT_COUNT + 2].max_health == CharacterStatHealth(&enemy) / 2);
    assert(s.units[3].crit_pct == ally_crit + 7.0f);
    GearTestReset();
}

static void TestGearAuraRespectsGroupAndWearerFilters(void) {
    GearTestReset();
    int aura = GearTestDef(GEAR_STAT_POWER, 50, GEAR_ON_BATTLE, PASSIVE_SCOPE_ALLIES, GEAR_BASIS_BASE);
    gear_test_effects[gear_test_effect_count - 1].recipient =
        (PassiveFilter){.scope = PASSIVE_SCOPE_ALLIES, .include_source = true};
    PassiveFilter dwarves = GearTestGroupFilter("Dwarf");
    dwarves.scope = PASSIVE_SCOPE_ALLIES;
    gear_test_effects[gear_test_effect_count - 1].recipient = dwarves;

    BattleSim s = {0};
    Character wearer = {0}, dwarf = {0};
    Ability abilities[2];
    wearer.gear.defs[0] = (short)(aura + 1);
    GearTestUnit(&s, &wearer, &abilities[0], 0, 2, 10000);
    GearTestUnit(&s, &dwarf, &abilities[1], 0, 3, 10000);
    dwarf.group_count = 1;
    StrCopy(dwarf.groups[0], sizeof(dwarf.groups[0]), "Dwarf");
    SimUnitsBattleStartPassives(s.units, NULL);
    assert(s.units[2].power == 1000 && s.units[3].power == 1500);

    int personal = GearTestDef(GEAR_STAT_POWER, 50, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    PassiveFilter dwarf_only = GearTestGroupFilter("Dwarf");
    gear_test_effects[gear_test_effect_count - 1].wearer = dwarf_only;
    BattleSim second = {0};
    Character human = {0};
    Ability human_ability;
    human.gear.defs[0] = (short)(personal + 1);
    GearTestUnit(&second, &human, &human_ability, 0, 2, 10000);
    SimUnitsBattleStartPassives(second.units, NULL);
    assert(second.units[2].power == 1000);
    GearTestReset();
}

static void TestGearDamageMitigationAndVersus(void) {
    GearTestReset();
    int resist = GearTestDef(GEAR_STAT_DAMAGE_RESIST, 50, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int raw = GearTestDef(GEAR_STAT_RAW_DAMAGE_RESIST, 100, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int versus = GearTestDef(GEAR_STAT_BONUS_DAMAGE, 40, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    gear_test_effects[gear_test_effect_count - 1].versus = GearTestGroupFilter("Mage");

    BattleSim s = {0};
    Character attacker = {0}, target = {0};
    Ability abilities[2];
    attacker.gear.defs[0] = (short)(versus + 1);
    target.gear.defs[0] = (short)(resist + 1);
    target.gear.defs[1] = (short)(raw + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 10000);
    GearTestUnit(&s, &target, &abilities[1], 1, 2, 10000);
    SimUnitsBattleStartPassives(s.units, NULL);
    s.units[2].crit_pct = 0.0f;
    s.rng = 11;

    int idx = SQUAD_SLOT_COUNT + 2;
    assert(SimMitigatedDamage(&s, &s.units[2], &s.units[idx], 1000) == 450);
    int before = s.units[idx].health;
    GearTestSwing(&s, 2);
    assert(before - s.units[idx].health == 450);

    target.group_count = 1;
    StrCopy(target.groups[0], sizeof(target.groups[0]), "Mage");
    before = s.units[idx].health;
    GearTestSwing(&s, 2);
    assert(before - s.units[idx].health == 650);
    GearTestReset();
}

static int MitigatedDamageAgainst(int universal_pct, int versus_mage_pct, int rune_pct, bool mage) {
    GearTestReset();
    int universal =
        GearTestDef(GEAR_STAT_DAMAGE_RESIST, universal_pct, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int versus =
        GearTestDef(GEAR_STAT_DAMAGE_RESIST, versus_mage_pct, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    gear_test_effects[gear_test_effect_count - 1].versus = GearTestGroupFilter("Mage");

    BattleSim s = {0};
    Character attacker = {0}, target = {0};
    Ability abilities[2];
    target.gear.defs[0] = (short)(universal + 1);
    target.gear.defs[1] = (short)(versus + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 10000);
    GearTestUnit(&s, &target, &abilities[1], 1, 2, 10000);
    if (mage) {
        attacker.group_count = 1;
        StrCopy(attacker.groups[0], sizeof(attacker.groups[0]), "Mage");
    }
    SimUnitsBattleStartPassives(s.units, NULL);
    s.rune_bonus[1].damage_resist_pct = rune_pct;
    int damage = SimMitigatedDamage(&s, &s.units[2], &s.units[SQUAD_SLOT_COUNT + 2], 1000);
    GearTestReset();
    return damage;
}

static void TestUniversalDamageResistStopsAt75Pct(void) {
    bool mage = true;
    assert(MitigatedDamageAgainst(50, 0, 0, !mage) == 500);
    assert(MitigatedDamageAgainst(75, 0, 0, !mage) == 250);
    assert(MitigatedDamageAgainst(100, 0, 0, !mage) == 250);
    assert(MitigatedDamageAgainst(50, 0, 75, !mage) == 250);
}

static void TestDamageResistVersusAGroupHasNoCap(void) {
    bool mage = true;
    assert(MitigatedDamageAgainst(0, 90, 0, mage) == 100);
    assert(MitigatedDamageAgainst(100, 15, 0, mage) == 100);
    assert(MitigatedDamageAgainst(100, 15, 0, !mage) == 250);
    assert(MitigatedDamageAgainst(75, 50, 0, mage) == SIM_RUNE_SHIELDED_HIT_MIN_DAMAGE);
}

static void TestGearResistsScaleAilments(void) {
    GearTestReset();
    int immune = GearTestDef(GEAR_STAT_STUN_RESIST, 100, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int fragile = GearTestDef(GEAR_STAT_STUN_RESIST, -50, GEAR_ON_BATTLE, PASSIVE_SCOPE_ENEMIES, GEAR_BASIS_BASE);
    BattleSim s = {.rng = 3};
    bool resisted = false;
    for (int i = 0; i < 200; i++) assert(SimEffectLands(&s, 50, 100, &resisted) == false);
    assert(resisted);
    resisted = false;
    for (int i = 0; i < 200; i++) assert(SimEffectLands(&s, 50, -50, &resisted) == true);
    assert(!SimEffectLands(&s, 0, -50, &resisted));
    assert(!resisted);

    Character attacker = {0}, target = {0};
    Ability abilities[2];
    attacker.gear.defs[0] = (short)(fragile + 1);
    target.gear.defs[0] = (short)(immune + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 10000);
    GearTestUnit(&s, &target, &abilities[1], 1, 2, 10000);
    SimUnitsBattleStartPassives(s.units, NULL);
    assert(s.units[SQUAD_SLOT_COUNT + 2].gear.stun_resist_pct == 50);
    GearTestReset();
}

static void TestGearOnHitReactionsAndStealth(void) {
    GearTestReset();
    int power = GearTestDef(GEAR_STAT_POWER, 10, GEAR_ON_SELF_HIT, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int convert = GearTestDef(GEAR_STAT_HEALTH, 50, GEAR_ON_SELF_HIT, PASSIVE_SCOPE_SELF, GEAR_BASIS_DAMAGE);
    int stealth = GearTestDef(GEAR_STAT_STEALTH, 1, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int perceptive = GearTestDef(GEAR_STAT_PERCEPTIVE, 1, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);

    BattleSim s = {.rng = 5};
    Character attacker = {0}, target = {0};
    Ability abilities[2];
    target.gear.defs[0] = (short)(power + 1);
    target.gear.defs[1] = (short)(convert + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 100000);
    GearTestUnit(&s, &target, &abilities[1], 1, 2, 100000);
    SimUnitsBattleStartPassives(s.units, NULL);
    s.units[2].crit_pct = 0.0f;
    int idx = SQUAD_SLOT_COUNT + 2;

    GearTestSwing(&s, 2);
    assert(s.units[idx].power == 1100);
    assert(s.units[idx].max_health - s.units[idx].health == 500);

    attacker.gear.defs[0] = (short)(stealth + 1);
    SimUnitsGearAuras(s.units, (float[SIM_UNIT_COUNT]){0}, (float[SIM_UNIT_COUNT]){0}, NULL);
    GearTestSwing(&s, 2);
    assert(s.units[idx].power == 1100);

    target.gear.defs[2] = (short)(perceptive + 1);
    attacker.gear.defs[0] = 0;
    s.units[idx].gear.perceptive = true;
    s.units[2].gear.stealth = true;
    GearTestSwing(&s, 2);
    assert(s.units[idx].power == 1200);
    GearTestReset();
}

static void TestAnAttackerKilledByReflectedDamageStaysDown(void) {
    GearTestReset();
    int reflect = GearTestDef(GEAR_STAT_DAMAGE, 100, GEAR_ON_SELF_HIT, PASSIVE_SCOPE_ENEMIES, GEAR_BASIS_DAMAGE);
    BattleSim s = {.rng = 5};
    Character attacker = {0}, ally = {0}, target = {0};
    Ability abilities[3];
    target.gear.defs[0] = (short)(reflect + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 100000);
    GearTestUnit(&s, &ally, &abilities[1], 0, 3, 100000);
    GearTestUnit(&s, &target, &abilities[2], 1, 2, 100000);
    SimUnitsBattleStartPassives(s.units, NULL);
    s.units[2].crit_pct = 0.0f;
    s.units[2].health = 1;
    s.units[3].health = 50000;

    AbilityRecipe recipe = {.fx = {.self_power_pct = 20, .self_heal_pct = 30, .ally_heal_pct = 10}};
    AttackRecipe hit = {.target = RECIPE_TARGET_ONE};
    SimAttack(&s, 2, &recipe, &hit, true, true);

    assert(!s.units[2].alive && s.units[2].health == 0 && s.units[2].power == 1000);
    assert(s.units[3].alive && s.units[3].health > 40000);
    const BattleSimAction *secondary = &s.actions[s.action_count - 1];
    assert(secondary->target_count == 1 && secondary->targets[0].unit == 3 && secondary->targets[0].health_delta == 100);
    GearTestReset();
}

typedef struct {
    int stun, slow, drain;
} EffectResists;

static EffectResists EffectResistsUnderCuts(int own_pct, int rune_pct, int enemy_cut_pct) {
    GearTestReset();
    const GearStat stats[] = {GEAR_STAT_STUN_RESIST, GEAR_STAT_SLOW_RESIST, GEAR_STAT_DRAIN_RESIST};
    BattleSim s = {0};
    Character enemy = {0}, hero = {0};
    Ability abilities[2];
    for (int i = 0; i < 3; i++) {
        int own = GearTestDef(stats[i], own_pct, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
        int cut = GearTestDef(stats[i], -enemy_cut_pct, GEAR_ON_BATTLE, PASSIVE_SCOPE_ENEMIES, GEAR_BASIS_BASE);
        hero.gear.defs[i] = (short)(own + 1);
        enemy.gear.defs[i] = (short)(cut + 1);
    }
    GearTestUnit(&s, &enemy, &abilities[0], 0, 2, 10000);
    GearTestUnit(&s, &hero, &abilities[1], 1, 2, 10000);
    SimUnitsBattleStartPassives(s.units, NULL);
    s.rune_bonus[1] =
        (RuneBonus){.stun_resist_pct = rune_pct, .slow_resist_pct = rune_pct, .drain_resist_pct = rune_pct};
    const SimUnit *target = &s.units[SQUAD_SLOT_COUNT + 2];
    EffectResists resists = {SimStunResistPct(&s, target), SimSlowResistPct(&s, target), SimDrainResistPct(&s, target)};
    GearTestReset();
    return resists;
}

static void AssertEffectResists(EffectResists resists, int stun, int slow, int drain) {
    assert(resists.stun == stun && resists.slow == slow && resists.drain == drain);
}

static void TestEnemyAurasStopAtTheResistFloors(void) {
    AssertEffectResists(EffectResistsUnderCuts(0, 0, 40), 0, -40, -40);
    AssertEffectResists(EffectResistsUnderCuts(0, 0, 80), 0, -50, -80);
    AssertEffectResists(EffectResistsUnderCuts(0, 0, 160), 0, -50, -100);
    AssertEffectResists(EffectResistsUnderCuts(30, 0, 50), 0, -20, -20);
    AssertEffectResists(EffectResistsUnderCuts(30, 40, 50), 20, 20, 20);
}

static void TestOwnResistDrawbackReachesBelowTheAuraFloors(void) {
    AssertEffectResists(EffectResistsUnderCuts(-25, 0, 0), -25, -25, -25);
    AssertEffectResists(EffectResistsUnderCuts(-25, 0, 50), -25, -50, -75);
    AssertEffectResists(EffectResistsUnderCuts(-25, 40, 50), 0, -35, -35);
    AssertEffectResists(EffectResistsUnderCuts(-120, 0, 50), -120, -120, -120);
}

typedef struct {
    int stuns, slows, drained;
} EffectsLanded;

static EffectsLanded EffectsLandedUnderEnemyCut(int enemy_cut_pct) {
    GearTestReset();
    const GearStat stats[] = {GEAR_STAT_STUN_RESIST, GEAR_STAT_SLOW_RESIST, GEAR_STAT_DRAIN_RESIST};
    BattleSim s = {.rng = 9};
    Character attacker = {0}, hero = {0};
    Ability abilities[2];
    for (int i = 0; i < 3; i++) {
        int cut = GearTestDef(stats[i], -enemy_cut_pct, GEAR_ON_BATTLE, PASSIVE_SCOPE_ENEMIES, GEAR_BASIS_BASE);
        attacker.gear.defs[i] = (short)(cut + 1);
    }
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 100000);
    GearTestUnit(&s, &hero, &abilities[1], 1, 2, 100000);
    SimUnitsBattleStartPassives(s.units, NULL);
    SimUnit *target = &s.units[SQUAD_SLOT_COUNT + 2];
    AttackRecipe hit = {
        .target = RECIPE_TARGET_ABILITY,
        .stun_pct = 30,
        .slow_pct = 30,
        .slow_amt = -50,
        .drain_pct = 10,
        .drain_chance = 30,
        .status_only = true
    };
    EffectsLanded landed = {0};
    for (int swing = 0; swing < 200; swing++) {
        SimAttack(&s, 2, &SIM_RECIPE_DEFAULT, &hit, true, false);
        landed.stuns += target->stunned;
        landed.slows += target->cur_initiative != 0;
        landed.drained += target->start_power - target->power;
        target->stunned = false;
        target->cur_initiative = 0;
        target->power = target->start_power;
        s.action_count = 0;
    }
    GearTestReset();
    return landed;
}

static void TestResistFloorsCapHowOftenEffectsLand(void) {
    EffectsLanded uncut = EffectsLandedUnderEnemyCut(0), at_slow_floor = EffectsLandedUnderEnemyCut(50),
                  far_below = EffectsLandedUnderEnemyCut(300);
    assert(uncut.stuns > 0 && uncut.slows > 0 && uncut.drained > 0);
    assert(at_slow_floor.stuns == uncut.stuns && far_below.stuns == uncut.stuns);
    assert(at_slow_floor.slows > uncut.slows && far_below.slows == at_slow_floor.slows);
    assert(at_slow_floor.drained == uncut.drained && far_below.drained == uncut.drained);
}

static void TestResistCutsFromHitsStopAtTheFloor(void) {
    GearTestReset();
    int sludge = GearTestDef(GEAR_STAT_SLOW_RESIST, -30, GEAR_ON_SELF_HIT, PASSIVE_SCOPE_ENEMIES, GEAR_BASIS_BASE);
    int jolt = GearTestDef(GEAR_STAT_STUN_RESIST, -30, GEAR_ON_SELF_HIT, PASSIVE_SCOPE_ENEMIES, GEAR_BASIS_BASE);
    BattleSim s = {.rng = 5};
    Character attacker = {0}, target = {0};
    Ability abilities[2];
    target.gear.defs[0] = (short)(sludge + 1);
    target.gear.defs[1] = (short)(jolt + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 100000);
    GearTestUnit(&s, &target, &abilities[1], 1, 2, 100000);
    SimUnitsBattleStartPassives(s.units, NULL);
    const int slow_resist_after_hit[] = {-30, SIM_SLOW_RESIST_AURA_FLOOR_PCT, SIM_SLOW_RESIST_AURA_FLOOR_PCT};
    for (int hit = 0; hit < 3; hit++) {
        GearTestSwing(&s, 2);
        assert(SimSlowResistPct(&s, &s.units[2]) == slow_resist_after_hit[hit]);
        assert(SimStunResistPct(&s, &s.units[2]) == SIM_STUN_RESIST_AURA_FLOOR_PCT);
    }
    GearTestReset();
}

static void HeroAuraTestUnit(BattleSim *s, Character *ch, Ability *ability, const char *id, int side, int slot) {
    TestCharacter(ch, ability, id, "ABILITY_DAMAGE_ONE", TARGET_ONE, 1000, 100000);
    SimUnitInitWithAura(s, side, slot, ch);
}

static int HeroAuraEffectValue(const char *id, GearStat stat, GearTrigger on) {
    const GearDef *aura = HeroAuraFind(id);
    assert(aura);
    for (int e = 0; e < aura->effect_count; e++)
        if (aura->effects[e].stat == stat && aura->effects[e].on == on) return aura->effects[e].value;
    assert(!"hero aura lacks the effect");
    return 0;
}

static int HeroAuraHitPowerGain(const char *attacker_id, const char *squadmate_id, bool squadmate_sees_stealth) {
    GearTestReset();
    int perceptive = GearTestDef(GEAR_STAT_PERCEPTIVE, 1, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    BattleSim s = {.rng = 5};
    Character attacker, target, squadmate;
    Ability abilities[3];
    HeroAuraTestUnit(&s, &attacker, &abilities[0], attacker_id, 0, 2);
    HeroAuraTestUnit(&s, &target, &abilities[1], "UNIT_CARTAASSASSIN", 1, 2);
    if (squadmate_sees_stealth) {
        squadmate = (Character){0};
        squadmate.gear.defs[0] = (short)(perceptive + 1);
        GearTestUnit(&s, &squadmate, &abilities[2], 1, 3, 100000);
    } else if (squadmate_id) {
        HeroAuraTestUnit(&s, &squadmate, &abilities[2], squadmate_id, 1, 3);
    }
    SimUnitsBattleStartPassives(s.units, NULL);
    int idx = SQUAD_SLOT_COUNT + 2;
    int before = s.units[idx].power;
    SimGearReactToAttack(&s, 2, &(BattleSimTarget){.unit = idx, .health_delta = -100}, 1, false);
    GearTestReset();
    return s.units[idx].power - before;
}

static void TestHeroAuraTriggersFireWhenHit(void) {
    BattleSim s = {.rng = 5};
    Character attacker, carta;
    Ability abilities[2];
    HeroAuraTestUnit(&s, &attacker, &abilities[0], "aura_attacker", 0, 2);
    HeroAuraTestUnit(&s, &carta, &abilities[1], "UNIT_CARTAASSASSIN", 1, 2);
    SimUnitsBattleStartPassives(s.units, NULL);
    s.units[2].crit_pct = 0.0f;
    int idx = SQUAD_SLOT_COUNT + 2;
    int start = s.units[idx].start_power;
    int gain_pct = HeroAuraEffectValue("UNIT_CARTAASSASSIN", GEAR_STAT_POWER, GEAR_ON_SELF_HIT);
    assert(gain_pct > 0);
    GearTestSwing(&s, 2);
    assert(s.units[idx].health < s.units[idx].max_health);
    assert(s.units[idx].power == start + (int)lroundf(start * (gain_pct / 100.0f)));
}

static void TestHeroAuraDefenderAbsorbsItsStatedShare(void) {
    int stated_pct = HeroAuraEffectValue("UNIT_FERELDANKNIGHT", GEAR_STAT_DEFENDER, GEAR_ON_BATTLE);
    assert(stated_pct > SIM_DEFENDER_ABSORB_PCT);
    const char *defenders[] = {"UNIT_FERELDANKNIGHT", "unstated_defender"};
    const int absorbed_pct[] = {stated_pct, SIM_DEFENDER_ABSORB_PCT};
    for (int i = 0; i < 2; i++) {
        BattleSim s = {.rng = 5};
        Character attacker, defender, ally;
        Ability abilities[3];
        HeroAuraTestUnit(&s, &attacker, &abilities[0], "aura_attacker", 0, 2);
        TestCharacter(&defender, &abilities[1], defenders[i], "ABILITY_DAMAGE_ONE", TARGET_ONE, 1000, 100000);
        defender.specialties[defender.specialty_count++] = SPEC_DEFENDER;
        SimUnitInitWithAura(&s, 1, 1, &defender);
        HeroAuraTestUnit(&s, &ally, &abilities[2], "aura_ally", 1, 3);
        SimUnitsBattleStartPassives(s.units, NULL);
        s.units[2].crit_pct = 0.0f;
        int defender_idx = SQUAD_SLOT_COUNT + 1, ally_idx = SQUAD_SLOT_COUNT + 3;
        int power = s.units[2].power;
        SimAttack(&s, 2, &SIM_RECIPE_DEFAULT, &(AttackRecipe){.target = RECIPE_TARGET_ALL}, true, false);
        int moved = power * absorbed_pct[i] / 100;
        assert(s.units[ally_idx].max_health - s.units[ally_idx].health == power - moved);
        assert(s.units[defender_idx].max_health - s.units[defender_idx].health == power + moved);
    }
}

static void TestAshaBellanarAnswersWitherfangsHit(void) {
    BattleSim s = {.rng = 5};
    Character witherfang, asha;
    Ability abilities[2];
    HeroAuraTestUnit(&s, &witherfang, &abilities[0], "UNIT_WITHERFANG", 0, 2);
    HeroAuraTestUnit(&s, &asha, &abilities[1], "UNIT_ASHA'BELLANAR", 1, 2);
    SimUnitsBattleStartPassives(s.units, NULL);
    SimUnit *attacker = &s.units[2], *target = &s.units[SQUAD_SLOT_COUNT + 2];
    attacker->crit_pct = 0.0f;
    target->health = target->max_health / 2;
    int attacker_power = attacker->power, attacker_health = attacker->health;
    int target_power = target->power, target_health = target->health;

    GearTestSwing(&s, 2);

    int dealt = 0;
    for (int i = 0; i < s.action_count; i++) {
        const BattleSimAction *a = &s.actions[i];
        if (!a->replay_attack) continue;
        for (int t = 0; t < a->target_count; t++)
            if (a->targets[t].unit == SQUAD_SLOT_COUNT + 2)
                dealt -= a->targets[t].health_delta + a->targets[t].health_faction_delta;
    }
    assert(dealt > 0);
    int gain_pct = HeroAuraEffectValue("UNIT_ASHA'BELLANAR", GEAR_STAT_POWER, GEAR_ON_SELF_HIT);
    int heal_pct = HeroAuraEffectValue("UNIT_ASHA'BELLANAR", GEAR_STAT_HEALTH, GEAR_ON_SELF_HIT);
    int revert_pct = HeroAuraEffectValue("UNIT_ASHA'BELLANAR", GEAR_STAT_DAMAGE, GEAR_ON_SELF_HIT);
    int drain_pct = HeroAuraEffectValue("UNIT_ASHA'BELLANAR", GEAR_STAT_DRAIN, GEAR_ON_ALLY_HIT);
    assert(gain_pct == 30 && heal_pct == 30 && revert_pct == 15 && drain_pct == 3);
    assert(target->power == target_power + (int)lroundf(target->start_power * 0.30f));
    assert(target->health == target_health - dealt + (int)lroundf(target->max_health * 0.30f));
    assert(attacker->health == attacker_health - (int)lroundf(dealt * 0.15f));
    assert(attacker->power == attacker_power - (int)lroundf(attacker->start_power * 0.03f));
}

static void TestPvpTrimCutsTheHeroAuraByItsPassiveShare(void) {
    int stated_pct = HeroAuraEffectValue("UNIT_FERELDANKNIGHT", GEAR_STAT_DEFENDER, GEAR_ON_BATTLE);
    int gain_pct = HeroAuraEffectValue("UNIT_CARTAASSASSIN", GEAR_STAT_POWER, GEAR_ON_SELF_HIT);
    const int cut_pct = 40;
    BattleSim s = {.rng = 5};
    Character attacker, knight, carta;
    Ability abilities[3];
    HeroAuraTestUnit(&s, &attacker, &abilities[0], "aura_attacker", 0, 2);
    HeroAuraTestUnit(&s, &knight, &abilities[1], "UNIT_FERELDANKNIGHT", 1, 1);
    HeroAuraTestUnit(&s, &carta, &abilities[2], "UNIT_CARTAASSASSIN", 1, 2);
    s.units[SQUAD_SLOT_COUNT + 1].passive_cut_pct = cut_pct;
    s.units[SQUAD_SLOT_COUNT + 2].passive_cut_pct = cut_pct;
    SimUnitsBattleStartPassives(s.units, NULL);
    assert(s.units[SQUAD_SLOT_COUNT + 1].gear.defender_pct == stated_pct * (100 - cut_pct) / 100);

    SimUnit *hit = &s.units[SQUAD_SLOT_COUNT + 2];
    int before = hit->power;
    SimGearReactToAttack(&s, 2, &(BattleSimTarget){.unit = SQUAD_SLOT_COUNT + 2, .health_delta = -100}, 1, false);
    int cut_gain = gain_pct * (100 - cut_pct) / 100;
    assert(hit->power - before == (int)lroundf(hit->start_power * (cut_gain / 100.0f)));
}

static void TestStealthHidesHitsUntilAnySquadmateIsPerceptive(void) {
    const GearDef *nug = HeroAuraFind("UNIT_SHADOWNUG");
    bool stealthy = false;
    for (int e = 0; nug && e < nug->effect_count; e++) stealthy |= nug->effects[e].stat == GEAR_STAT_STEALTH;
    assert(stealthy);
    int plain_gain = HeroAuraHitPowerGain("aura_attacker", NULL, false);
    assert(plain_gain > 0);
    assert(HeroAuraHitPowerGain("UNIT_SHADOWNUG", NULL, false) == 0);
    assert(HeroAuraHitPowerGain("UNIT_SHADOWNUG", "aura_squadmate", false) == 0);
    assert(HeroAuraHitPowerGain("UNIT_SHADOWNUG", "UNIT_ABELAS", false) == plain_gain);
    assert(HeroAuraHitPowerGain("UNIT_SHADOWNUG", NULL, true) == plain_gain);
}

static void AuraTestPlainUnit(BattleSim *s, Character *ch, Ability *ability, const char *id, int side, int slot) {
    TestCharacter(ch, ability, id, "ABILITY_DAMAGE_ONE", TARGET_ONE, 1000, 100000);
    SimUnitInit(s, side, slot, ch);
}

static int FenHarelStunsAndSlowsLanded(bool immune) {
    const int pvp_trim_cut_pct = 28;
    GearTestReset();
    int brittle = GearTestDef(GEAR_STAT_STUN_RESIST, -50, GEAR_ON_BATTLE, PASSIVE_SCOPE_ENEMIES, GEAR_BASIS_BASE);
    int sluggish = GearTestDef(GEAR_STAT_SLOW_RESIST, -50, GEAR_ON_BATTLE, PASSIVE_SCOPE_ENEMIES, GEAR_BASIS_BASE);
    BattleSim s = {.rng = 9};
    Character attacker = {0}, wolf;
    Ability abilities[2];
    attacker.gear.defs[0] = (short)(brittle + 1);
    attacker.gear.defs[1] = (short)(sluggish + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 100000);
    HeroAuraTestUnit(&s, &wolf, &abilities[1], "UNIT_FEN'HAREL", 1, 2);
    SimUnit *fen = &s.units[SQUAD_SLOT_COUNT + 2];
    fen->passive_cut_pct = pvp_trim_cut_pct;
    SimUnitsBattleStartPassives(s.units, NULL);
    assert(fen->gear.stun_immune && fen->gear.slow_immune && fen->gear.stun_resist_pct < 0);
    fen->gear.stun_immune = fen->gear.slow_immune = immune;
    if (!immune) fen->gear.stun_resist_pct = fen->gear.slow_resist_pct = 100 * (100 - pvp_trim_cut_pct) / 100 - 50;
    AttackRecipe stun_and_slow = {
        .target = RECIPE_TARGET_ABILITY, .stun_pct = 100, .slow_pct = 100, .slow_amt = -50, .status_only = true
    };
    int landed = 0;
    for (int swing = 0; swing < 50; swing++) {
        SimAttack(&s, 2, &SIM_RECIPE_DEFAULT, &stun_and_slow, true, false);
        landed += fen->stunned + (fen->cur_initiative != 0);
        fen->stunned = false;
        fen->cur_initiative = 0;
    }
    GearTestReset();
    return landed;
}

static void TestImmunitiesOutlastTrimsAndEnemyResistCuts(void) {
    assert(HeroAuraEffectValue("UNIT_FEN'HAREL", GEAR_STAT_STUN_IMMUNE, GEAR_ON_BATTLE) == 1);
    assert(HeroAuraEffectValue("UNIT_FEN'HAREL", GEAR_STAT_SLOW_IMMUNE, GEAR_ON_BATTLE) == 1);
    assert(SimResistOrImmune(true, -35) == SIM_IMMUNE_RESIST_PCT);
    assert(SimResistOrImmune(true, 150) == 150 && SimResistOrImmune(false, -35) == -35);
    assert(FenHarelStunsAndSlowsLanded(true) == 0);
    assert(FenHarelStunsAndSlowsLanded(false) > 0);
}

static void TestLessLikelyTargetsHalveTheirWeight(void) {
    BattleSim s = {.rng = 5};
    Character danyla, elf, human;
    Ability abilities[3];
    HeroAuraTestUnit(&s, &danyla, &abilities[0], "UNIT_DANYLA", 0, 2);
    AuraTestPlainUnit(&s, &elf, &abilities[1], "aura_elf", 1, 1);
    AuraTestPlainUnit(&s, &human, &abilities[2], "aura_human", 1, 3);
    TestAddGroup(&elf, "Elves");
    SimUnitsBattleStartPassives(s.units, NULL);
    float elf_weight = SimTargetWeight(&s, &s.units[2], &s.units[SQUAD_SLOT_COUNT + 1]);
    float human_weight = SimTargetWeight(&s, &s.units[2], &s.units[SQUAD_SLOT_COUNT + 3]);
    assert(elf_weight == human_weight * SIM_GEAR_AVOID_TARGET_WEIGHT);
}

static void TestSquadTargetPreferencesReachEveryMatchingAlly(void) {
    BattleSim s = {.rng = 5};
    Character gatekeeper, werewolf, outsider, human, plain;
    Ability abilities[5];
    HeroAuraTestUnit(&s, &gatekeeper, &abilities[0], "UNIT_GATEKEEPER", 0, 0);
    AuraTestPlainUnit(&s, &werewolf, &abilities[1], "aura_werewolf", 0, 1);
    AuraTestPlainUnit(&s, &outsider, &abilities[2], "aura_outsider", 0, 3);
    AuraTestPlainUnit(&s, &human, &abilities[3], "aura_human", 1, 1);
    AuraTestPlainUnit(&s, &plain, &abilities[4], "aura_plain", 1, 3);
    TestAddGroup(&werewolf, "Werewolves");
    TestAddGroup(&human, "Human");
    SimUnitsBattleStartPassives(s.units, NULL);
    SimUnit *human_unit = &s.units[SQUAD_SLOT_COUNT + 1], *plain_unit = &s.units[SQUAD_SLOT_COUNT + 3];
    assert(
        SimTargetWeight(&s, &s.units[1], human_unit) ==
        SimTargetWeight(&s, &s.units[1], plain_unit) * SIM_GEAR_TARGET_WEIGHT
    );
    assert(SimTargetWeight(&s, &s.units[3], human_unit) == SimTargetWeight(&s, &s.units[3], plain_unit));
}

static void TestRowPreferencesFollowTheAura(void) {
    BattleSim s = {.rng = 5};
    Character varric, carver, front, back;
    Ability abilities[4];
    HeroAuraTestUnit(&s, &varric, &abilities[0], "UNIT_ARTIFICERVARRIC", 0, 1);
    HeroAuraTestUnit(&s, &carver, &abilities[1], "UNIT_CARVERHAWKE", 0, 3);
    carver.specialties[carver.specialty_count++] = SPEC_FLANK;
    AuraTestPlainUnit(&s, &front, &abilities[2], "aura_front", 1, 1);
    AuraTestPlainUnit(&s, &back, &abilities[3], "aura_back", 1, 2);
    SimUnitsBattleStartPassives(s.units, NULL);
    SimUnit *front_unit = &s.units[SQUAD_SLOT_COUNT + 1], *back_unit = &s.units[SQUAD_SLOT_COUNT + 2];
    assert(SimRowWeight(&s.units[1], front_unit) == SIM_GEAR_TARGET_WEIGHT);
    assert(SimRowWeight(&s.units[1], back_unit) == 1.0f);
    assert(SimRowWeight(&s.units[3], front_unit) == 1.0f && SimRowWeight(&s.units[3], back_unit) == 1.0f);
}

static int PerAllyAuraTotal(const char *id, const char *squadmate_id, const char *group, int squadmates, bool power) {
    BattleSim s = {.rng = 5};
    Character holder, squadmate[2];
    Ability abilities[3];
    HeroAuraTestUnit(&s, &holder, &abilities[0], id, 0, 2);
    if (group) TestAddGroup(&holder, group);
    for (int i = 0; i < squadmates; i++) {
        AuraTestPlainUnit(&s, &squadmate[i], &abilities[i + 1], squadmate_id, 0, i == 0 ? 1 : 3);
        if (group) TestAddGroup(&squadmate[i], group);
    }
    SimUnitsBattleStartPassives(s.units, NULL);
    return power ? s.units[2].power : s.units[2].gear.damage_resist_pct;
}

static void TestPerAllyAurasCountTheirSquadmates(void) {
    int mistral_pct = HeroAuraEffectValue("UNIT_GREATERMISTRALDRAGONLING", GEAR_STAT_DAMAGE_RESIST, GEAR_ON_BATTLE);
    int guard_pct = HeroAuraEffectValue("UNIT_DIVINEGUARD", GEAR_STAT_DAMAGE_RESIST, GEAR_ON_BATTLE);
    int nug_king_pct = HeroAuraEffectValue("UNIT_NUGKING", GEAR_STAT_POWER, GEAR_ON_BATTLE);
    for (int mates = 0; mates <= 2; mates++) {
        assert(
            PerAllyAuraTotal("UNIT_GREATERMISTRALDRAGONLING", "UNIT_DRAGONLING", NULL, mates, false) ==
            mistral_pct * (1 + mates)
        );
        assert(PerAllyAuraTotal("UNIT_DIVINEGUARD", "UNIT_DIVINELELIANA", NULL, mates, false) == guard_pct * mates);
        assert(
            PerAllyAuraTotal("UNIT_NUGKING", "aura_nug", "Nug", mates, true) == 1000 + 10 * nug_king_pct * (1 + mates)
        );
    }
}

static void TestTriggerFiltersCheckWhoSetItOff(void) {
    GearTestReset();
    int rally = GearTestDef(GEAR_STAT_POWER, 10, GEAR_ON_ALLY_ATTACK, PASSIVE_SCOPE_ALLIES, GEAR_BASIS_BASE);
    gear_test_effects[gear_test_effect_count - 1].by = GearTestGroupFilter("Inquisition");
    BattleSim s = {.rng = 5};
    Character wearer = {0}, inquisitor = {0}, outsider = {0}, target = {0};
    Ability abilities[4];
    wearer.gear.defs[0] = (short)(rally + 1);
    GearTestUnit(&s, &wearer, &abilities[0], 0, 1, 100000);
    GearTestUnit(&s, &inquisitor, &abilities[1], 0, 2, 100000);
    GearTestUnit(&s, &outsider, &abilities[2], 0, 3, 100000);
    GearTestUnit(&s, &target, &abilities[3], 1, 2, 100000);
    TestAddGroup(&inquisitor, "Inquisition");
    BattleSimTarget hit = {.unit = SQUAD_SLOT_COUNT + 2, .health_delta = -100};
    SimGearReactToAttack(&s, 3, &hit, 1, false);
    assert(s.units[1].power == 1000 && s.units[2].power == 1000 && s.units[3].power == 1000);
    SimGearReactToAttack(&s, 2, &hit, 1, false);
    assert(s.units[1].power == 1100 && s.units[2].power == 1100 && s.units[3].power == 1100);
    GearTestReset();
}

static void TestOpposingFactionBonusFollowsFactionAdvantage(void) {
    BattleSim s = {.rng = 5};
    Character cassandra, red, blue;
    Ability abilities[3];
    TestCharacter(
        &cassandra, &abilities[0], "UNIT_LADYSEEKERCASSANDRA", "ABILITY_DAMAGE_ONE", TARGET_ONE, 1000, 100000
    );
    cassandra.faction = FACTION_WHITE;
    SimUnitInitWithAura(&s, 0, 2, &cassandra);
    TestCharacter(&red, &abilities[1], "aura_red", "ABILITY_DAMAGE_ONE", TARGET_ONE, 1000, 100000);
    red.faction = FACTION_RED;
    SimUnitInit(&s, 1, 1, &red);
    TestCharacter(&blue, &abilities[2], "aura_blue", "ABILITY_DAMAGE_ONE", TARGET_ONE, 1000, 100000);
    blue.faction = FACTION_BLUE;
    SimUnitInit(&s, 1, 3, &blue);
    SimUnitsBattleStartPassives(s.units, NULL);
    int bonus_pct = HeroAuraEffectValue("UNIT_LADYSEEKERCASSANDRA", GEAR_STAT_BONUS_DAMAGE, GEAR_ON_BATTLE);
    assert(bonus_pct > 0);
    assert(SimGearVersusStat(&s, &s.units[2], &s.units[SQUAD_SLOT_COUNT + 1], GEAR_STAT_BONUS_DAMAGE) == bonus_pct);
    assert(SimGearVersusStat(&s, &s.units[2], &s.units[SQUAD_SLOT_COUNT + 3], GEAR_STAT_BONUS_DAMAGE) == 0);
}

static float AssassinationsPerTurn(const char *id, int foe_count) {
    static BattleSim s;
    static SimUnit fresh_units[SIM_UNIT_COUNT];
    memset(&s, 0, sizeof(s));
    s.rng = 41;
    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    cJSON *entry = CatalogFindCharacter(cJSON_GetObjectItemCaseSensitive(root, "characters"), id);
    assert(entry);
    Character assassin, foes[SQUAD_SLOT_LARGE];
    Ability assassin_ability, foe_abilities[SQUAD_SLOT_LARGE];
    CharacterParse(entry, &assassin, &assassin_ability);
    cJSON_Delete(root);
    SimUnitInit(&s, 0, 0, &assassin);
    s.units[0].passives = NULL;
    s.units[0].power = 1;
    for (int slot = 0; slot < foe_count; slot++)
        AuraTestPlainUnit(&s, &foes[slot], &foe_abilities[slot], "assassination_foe", 1, slot);
    memcpy(fresh_units, s.units, sizeof(fresh_units));

    const int turns = 40000;
    int kills = 0;
    for (int turn = 0; turn < turns; turn++) {
        memcpy(s.units, fresh_units, sizeof(fresh_units));
        s.action_count = 0;
        SimTakeTurn(&s, 0);
        for (int slot = 0; slot < foe_count; slot++) kills += !s.units[SQUAD_SLOT_COUNT + slot].alive;
    }
    return (float)kills / turns;
}

static void TestAssassinationChancesMatchTheirAbilityKeys(void) {
    const float tolerance = 0.008f;
    assert(fabsf(AssassinationsPerTurn("UNIT_ARGENT", SQUAD_SLOT_LARGE) - 0.10f) < tolerance);
    assert(fabsf(AssassinationsPerTurn("UNIT_ARCHONRADONIS", SQUAD_SLOT_LARGE) - 3 * 0.07f) < tolerance);
    float marius_kills_per_foe = 1.0f - 0.95f * 0.95f;
    assert(fabsf(AssassinationsPerTurn("UNIT_MARIUS", 1) - marius_kills_per_foe) < tolerance);
    assert(fabsf(AssassinationsPerTurn("UNIT_MARIUS", SQUAD_SLOT_LARGE) - 2 * marius_kills_per_foe) < tolerance);
}

static void TestAssassinateEachRollsForEveryTargetButTheGiant(void) {
    BattleSim s = {.rng = 5};
    Character assassin, foes[SQUAD_SLOT_COUNT];
    Ability assassin_ability, foe_abilities[SQUAD_SLOT_COUNT];
    AuraTestPlainUnit(&s, &assassin, &assassin_ability, "assassin", 0, 0);
    int picked[SQUAD_SLOT_COUNT];
    unsigned everyone_but_the_giant = 0;
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        AuraTestPlainUnit(&s, &foes[slot], &foe_abilities[slot], "assassination_foe", 1, slot);
        foes[slot].giant = slot == SQUAD_SLOT_LARGE;
        picked[slot] = SQUAD_SLOT_COUNT + slot;
        if (!foes[slot].giant) everyone_but_the_giant |= SimUnitBit(picked[slot]);
    }
    AttackRecipe hit = {.assassinate_pct = 100, .assassinate_each = true};
    assert(SimRollAssassinations(&s, &s.units[0], &hit, picked, SQUAD_SLOT_COUNT) == everyone_but_the_giant);
    hit.assassinate_each = false;
    unsigned lone_victim = SimRollAssassinations(&s, &s.units[0], &hit, picked, SQUAD_SLOT_COUNT);
    assert(lone_victim && !(lone_victim & (lone_victim - 1)));
    assert(!(lone_victim & ~everyone_but_the_giant));
}

static void TestAssassinsPreferTheirStatedPrey(void) {
    BattleSim s = {.rng = 5};
    Character dowager, plain_assassin, noble, commoner;
    Ability abilities[4];
    HeroAuraTestUnit(&s, &dowager, &abilities[0], "UNIT_THEDOWAGER", 0, 2);
    AuraTestPlainUnit(&s, &plain_assassin, &abilities[1], "aura_assassin", 0, 3);
    AuraTestPlainUnit(&s, &noble, &abilities[2], "aura_noble", 1, 1);
    AuraTestPlainUnit(&s, &commoner, &abilities[3], "aura_commoner", 1, 3);
    TestAddGroup(&noble, "Nobility");
    SimUnitsBattleStartPassives(s.units, NULL);
    int choices[] = {SQUAD_SLOT_COUNT + 1, SQUAD_SLOT_COUNT + 3};
    const int trials = 4000;
    int dowager_nobles = 0, plain_nobles = 0;
    for (int i = 0; i < trials; i++) {
        dowager_nobles += SimPickAssassinationVictim(&s, &s.units[2], choices, 2) == choices[0];
        plain_nobles += SimPickAssassinationVictim(&s, &s.units[3], choices, 2) == choices[0];
    }
    float preferred_share = SIM_GEAR_ASSASSINATE_MATCH_WEIGHT / (SIM_GEAR_ASSASSINATE_MATCH_WEIGHT + 1.0f);
    assert(fabsf((float)dowager_nobles / trials - preferred_share) < 0.05f);
    assert(fabsf((float)plain_nobles / trials - 0.5f) < 0.05f);
}

static void TestGearReactionsRespectCurses(void) {
    GearTestReset();
    int power = GearTestDef(GEAR_STAT_POWER, 10, GEAR_ON_SELF_HIT, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    BattleSim s = {.rng = 5};
    Character attacker = {0}, target = {0};
    Ability abilities[2];
    target.gear.defs[0] = (short)(power + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 100000);
    GearTestUnit(&s, &target, &abilities[1], 1, 2, 100000);
    s.units[2].crit_pct = 0.0f;
    s.units[SQUAD_SLOT_COUNT + 2].curse_power = true;
    GearTestSwing(&s, 2);
    assert(s.units[SQUAD_SLOT_COUNT + 2].power == 1000);
    GearTestReset();
}

static void TestGearDeathTriggersFireForDeadWearer(void) {
    GearTestReset();
    int heal = GearTestDef(GEAR_STAT_HEALTH, 60, GEAR_ON_SELF_DEATH, PASSIVE_SCOPE_ALLIES, GEAR_BASIS_BASE);
    int vengeful = GearTestDef(GEAR_STAT_POWER, 25, GEAR_ON_ALLY_DEATH, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);

    BattleSim s = {.rng = 5};
    Character attacker = {0}, doomed = {0}, ally = {0};
    Ability abilities[3];
    doomed.gear.defs[0] = (short)(heal + 1);
    ally.gear.defs[0] = (short)(vengeful + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 100000);
    GearTestUnit(&s, &doomed, &abilities[1], 1, 2, 10);
    GearTestUnit(&s, &ally, &abilities[2], 1, 3, 10000);
    s.units[2].crit_pct = 0.0f;
    int ally_idx = SQUAD_SLOT_COUNT + 3;
    s.units[ally_idx].health = 1000;
    GearTestSwing(&s, 2);

    assert(!s.units[SQUAD_SLOT_COUNT + 2].alive);
    assert(s.units[ally_idx].health == 1000 + s.units[ally_idx].max_health * 60 / 100);
    assert(s.units[ally_idx].power == 1250);
    assert(s.gear_pending_deaths == 0);
    GearTestReset();
}

static void TestGearReactionDamageCanEndAChain(void) {
    GearTestReset();
    int explode = GearTestDef(GEAR_STAT_DAMAGE, 100, GEAR_ON_ENEMY_HIT, PASSIVE_SCOPE_ENEMIES, GEAR_BASIS_DAMAGE);
    int chain = GearTestDef(GEAR_STAT_DAMAGE, 100, GEAR_ON_ENEMY_DEATH, PASSIVE_SCOPE_ENEMIES, GEAR_BASIS_DAMAGE);
    BattleSim s = {.rng = 5};
    Character attacker = {0}, first = {0}, second = {0};
    Ability abilities[3];
    attacker.gear.defs[0] = (short)(explode + 1);
    attacker.gear.defs[1] = (short)(chain + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 100000);
    GearTestUnit(&s, &first, &abilities[1], 1, 2, 10);
    GearTestUnit(&s, &second, &abilities[2], 1, 3, 10);
    s.units[2].crit_pct = 0.0f;
    GearTestSwing(&s, 2);
    assert(SimTeamDead(&s, 1));
    GearTestReset();
}

static void TestGearDefenderAbsorbsAoeShare(void) {
    GearTestReset();
    int absorb = GearTestDef(GEAR_STAT_DEFENDER, 10, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    BattleSim s = {.rng = 5};
    Character attacker = {0}, tank = {0}, squishy = {0};
    Ability abilities[3];
    tank.gear.defs[0] = (short)(absorb + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 100000);
    GearTestUnit(&s, &tank, &abilities[1], 1, 2, 100000);
    GearTestUnit(&s, &squishy, &abilities[2], 1, 3, 100000);
    SimUnitsBattleStartPassives(s.units, NULL);
    s.units[2].crit_pct = 0.0f;
    abilities[0].target = TARGET_ALL;
    GearTestSwing(&s, 2);
    assert(s.units[SQUAD_SLOT_COUNT + 2].max_health - s.units[SQUAD_SLOT_COUNT + 2].health == 1100);
    assert(s.units[SQUAD_SLOT_COUNT + 3].max_health - s.units[SQUAD_SLOT_COUNT + 3].health == 900);
    GearTestReset();
}

static void TestGearTargetPreferences(void) {
    GearTestReset();
    int flank = GearTestDef(GEAR_STAT_TARGET_BACK_ROW, 1, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int reduce = GearTestDef(GEAR_STAT_FLANK_REDUCTION, 1, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int haste = GearTestDef(GEAR_STAT_HASTE, 1, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    BattleSim s = {.rng = 21};
    Character attacker = {0}, back = {0};
    Ability abilities[2];
    attacker.gear.defs[0] = (short)(flank + 1);
    attacker.gear.defs[1] = (short)(haste + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 10000);
    GearTestUnit(&s, &back, &abilities[1], 1, 2, 10000);
    assert(SquadSlotIsBack(2));
    SimUnitsBattleStartPassives(s.units, NULL);
    assert(SimRowWeight(&s.units[2], &s.units[SQUAD_SLOT_COUNT + 2]) == SIM_GEAR_FLANK_WEIGHT);
    back.gear.defs[0] = (short)(reduce + 1);
    s.units[SQUAD_SLOT_COUNT + 2].gear.flank_reduction = true;
    assert(SimRowWeight(&s.units[2], &s.units[SQUAD_SLOT_COUNT + 2]) < SIM_GEAR_FLANK_WEIGHT);

    long hasted = 0, plain = 0;
    SimUnit normal = s.units[2];
    normal.gear.haste = false;
    for (int i = 0; i < 2000; i++) {
        hasted += SimRollInitiative(&s, &s.units[2]);
        plain += SimRollInitiative(&s, &normal);
    }
    assert(hasted > plain);
    GearTestReset();
}

static void TestGearlessFightsAreUntouched(void) {
    BattleSim s = {.rng = 5};
    Character attacker = {0}, target = {0};
    Ability abilities[2];
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 100000);
    GearTestUnit(&s, &target, &abilities[1], 1, 2, 100000);
    s.units[2].crit_pct = 0.0f;
    GearTestSwing(&s, 2);
    assert(s.action_count == 1);
}

static void TestEveryCatalogItemFightsCleanly(void) {
    GearTestReset();
    for (int def = 0; def < GearCatalogCount(); def++) {
        BattleSim s = {.rng = (unsigned)def + 1};
        Character attacker = {0}, target = {0}, ally = {0};
        Ability abilities[3];
        attacker.gear.defs[0] = (short)(def + 1);
        target.gear.defs[0] = (short)(def + 1);
        GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 100000);
        GearTestUnit(&s, &target, &abilities[1], 1, 2, 100000);
        GearTestUnit(&s, &ally, &abilities[2], 1, 3, 100000);
        SimUnitsBattleStartPassives(s.units, NULL);
        for (int swing = 0; swing < 4; swing++) {
            GearTestSwing(&s, 2);
            GearTestSwing(&s, SQUAD_SLOT_COUNT + 2);
        }
        for (int i = 0; i < SIM_UNIT_COUNT; i++) {
            const SimUnit *u = &s.units[i];
            assert(u->health >= 0 && u->health <= u->max_health && u->power >= 0);
            assert(u->crit_pct == u->crit_pct && u->damage_bonus_pct == u->damage_bonus_pct);
        }
    }
}

static void TestRichTextReadsHexColors(void) {
    Color color = HeroesRichColor("#ff751a", WHITE);
    assert(color.r == 255 && color.g == 117 && color.b == 26);
    color = HeroesRichColor("#ffa500ff", WHITE);
    assert(color.r == 255 && color.g == 165 && color.b == 0);
    color = HeroesRichColor("#bad", WHITE);
    assert(color.r == 255 && color.g == 255 && color.b == 255);
}

static void TestGearTextFitsItsBuffersInEveryLanguage(void) {
    Loc saved = loc;
    char aura[GEAR_VIEW_AURA_CAPACITY];
    char details[GEAR_VIEW_DETAILS_CAPACITY];
    char limits[192];
    for (int language = 0; language < LocLanguageCount(); language++) {
        loc = (Loc){0};
        LocLoad(TextFormat("%s/%s", ORIGINAL_LOCALIZATION_DIR, LocLanguageAt(language)->file));
        const char *message = LocGet("HODA_GEAR_PRESTIGE_MESSAGE");
        assert(message[0] && strlen(message) < GEAR_VIEW_MESSAGE_CAPACITY);
        assert(LocGet("HODA_RARITY_MYTHIC")[0] && LocGet("HODA_GEAR_REVEAL_WINDOW_TITLE")[0]);
        for (int i = 0; i < GearCatalogCount(); i++) {
            const GearDef *def = GearDefAt(i);
            GearFormatAura(def, aura, sizeof(aura));
            assert(GearTitle(def)[0] && GearDescription(def)[0] && aura[0] && strlen(aura) < sizeof(aura) - 1);
            GearInfoText info = GearViewInfoTextFor(def, limits, sizeof(limits), details, sizeof(details));
            assert(strlen(info.description) < sizeof(details) - 1);
        }
        LocUnload();
    }
    loc = (Loc){0};
    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
    const GearDef *hammer = GearDefAt(GearDefIndex("aeducans_hammer"));
    assert(!strcmp(GearTitle(hammer), "Молот Эдукана"));
    assert(!strcmp(LocGet("HODA_RARITY_MYTHIC"), "Мифический"));
    LocUnload();
    loc = saved;
}

static void TestGearCatalogIsComplete(void) {
    GearTestReset();
    assert(GearCatalogCount() == 266);
    for (int i = 0; i < GearCatalogCount(); i++) {
        const GearDef *def = GearDefAt(i);
        assert(def->title_key[0] && def->description_key[0] && def->aura_key_count > 0 && def->icon[0]);
        assert(def->rarity >= 1 && def->rarity <= GEAR_RARITY_COUNT);
        assert(GearSellValue(def) > 0);
    }
    assert(GearDefIndex("no_such_gear") == -1);
}

static void TestConsumeWarnsAboutEquippedGear(void) {
    ConsumeScreen c = {0};
    Character plain = {.rarity = RARITY_COMMON}, geared = {.rarity = RARITY_COMMON};
    assert(!ConsumeSeedNeedsWarning(&c, &plain));
    geared.gear.defs[0] = 1;
    assert(ConsumeSeedNeedsWarning(&c, &geared));
    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
    assert(!strcmp(ConsumeSeedWarning(&c, &geared), "Снаряжение этого героя будет уничтожено. Вы уверены?"));
    LocUnload();

    Character fortified = plain;
    StrCopy(fortified.fortify[3].id, sizeof(fortified.fortify[3].id), "UNIT_OGRE");
    assert(ConsumeSeedNeedsWarning(&c, &fortified));
    assert(ConsumeSeedWarning(&c, &fortified) == LocGet("CONSUME_CONFIRMATION_FORTIFIED_WARNING"));
    c.fortified_warning_disabled = true;
    assert(!ConsumeSeedNeedsWarning(&c, &fortified));
}

static void TestGearViewEquipFlow(void) {
    GearTestReset();
    setenv("HOD_NO_SAVE", "1", 1);
    Loc saved = loc;
    loc = (Loc){0};
    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
    Character roster[1];
    memset(roster, 0, sizeof(roster));
    roster[0].gear_slots = 2;
    Player p = {.roster = roster, .roster_count = 1};
    int cheap = GearDefIndex("red_iron_maul");
    int other = GearDefIndex("lotherings_lament");
    p.gear.counts[cheap] = p.gear.counts[other] = 1;
    int items[GEAR_CATALOG_CAPACITY];

    GearViewShow(0, 0);
    assert(gear_view.filter == GEAR_FILTER_EQUIPPABLE);
    assert(GearViewFilteredItems(&p, GEAR_FILTER_EQUIPPABLE, false, items) == 2);
    assert(GearViewFilteredItems(&p, GEAR_FILTER_MYTHIC, false, items) == 0);
    gear_view.selected = cheap;
    GearViewRequestEquip(&p);
    assert(gear_view.dialog == GEAR_VIEW_DIALOG_EQUIP);
    GearViewConfirm(&p);
    assert(GearInSlot(&roster[0], 0) == GearDefAt(cheap) && !gear_view.open);

    GearViewShow(0, 0);
    gear_view.selected = other;
    GearViewRequestEquip(&p);
    assert(gear_view.dialog == GEAR_VIEW_DIALOG_EQUIP && strstr(gear_view.message, "Молот Кровавых Клинков"));
    GearViewConfirm(&p);
    assert(GearInSlot(&roster[0], 0) == GearDefAt(other) && p.gear.counts[cheap] == 0);

    GearViewOpenInventory();
    assert(gear_view.filter == GEAR_FILTER_ALL);
    assert(GearViewFilteredItems(&p, GEAR_FILTER_EQUIPPABLE, false, items) == 0);
    GearViewClose();
    assert(!GearViewIsOpen());
    LocUnload();
    loc = saved;
    unsetenv("HOD_NO_SAVE");
}

static void GearTestLegend(Character *ch) {
    memset(ch, 0, sizeof(*ch));
    ch->rarity = RARITY_LEGENDARY;
    ch->gear_slots = 4;
    ch->has_prestige_slot = true;
    ch->stats[TIER_I].max_level = 80;
    ch->stats[TIER_IV].max_level = 90;
    ch->has_tier[TIER_I] = true;
}

static void TestAscensionRequiresFilledSlotsAndTome(void) {
    GearTestReset();
    Character legend;
    GearTestLegend(&legend);
    PlayerGear gear = {.tomes = 1};
    assert(GearHasTomeSlot(&legend) && !GearCanAscend(&legend));
    assert(!GearAscend(&gear, &legend) && gear.tomes == 1 && legend.rarity == RARITY_LEGENDARY);

    legend.gear.defs[0] = 1;
    legend.gear.defs[1] = 2;
    assert(!GearCanAscend(&legend));
    legend.gear.defs[2] = 3;
    assert(GearCanAscend(&legend));
    gear.tomes = 0;
    assert(!GearAscend(&gear, &legend) && legend.rarity == RARITY_LEGENDARY);
}

static void TestEveryGearWearerAscendsAndKeepsItsRarity(void) {
    GearTestReset();
    for (int rarity = RARITY_COMMON; rarity <= RARITY_LEGENDARY; rarity++) {
        Character hero;
        GearTestLegend(&hero);
        hero.rarity = (Rarity)rarity;
        for (int slot = 0; slot < GEAR_NORMAL_SLOT_MAX; slot++) hero.gear.defs[slot] = (short)(slot + 1);
        PlayerGear gear = {.tomes = 1};
        assert(GearHasTomeSlot(&hero) && GearAscend(&gear, &hero));
        assert(gear.tomes == 0 && hero.ascended && hero.rarity == (Rarity)rarity && GearSlotCount(&hero) == 5);
        assert(!GearHasTomeSlot(&hero));
    }

    Character born_mythic;
    GearTestLegend(&born_mythic);
    born_mythic.rarity = RARITY_MYTHIC;
    born_mythic.gear_slots = 5;
    assert(!GearHasTomeSlot(&born_mythic));

    Character wisp;
    GearTestLegend(&wisp);
    wisp.gear_slots = 0;
    wisp.has_prestige_slot = false;
    assert(!GearHasTomeSlot(&wisp));
}

static void TestAscensionRaisesLevelCapAndMovesPrestigeGear(void) {
    GearTestReset();
    Character legend;
    GearTestLegend(&legend);
    PlayerGear gear = {.tomes = 2};
    legend.gear.prestige_unlocked = true;
    for (int slot = 0; slot < 4; slot++) legend.gear.defs[slot] = (short)(slot + 1);

    assert(GearAscend(&gear, &legend));
    assert(gear.tomes == 1 && legend.ascended && legend.rarity == RARITY_LEGENDARY);
    assert(GearSlotCount(&legend) == 5 && !GearHasTomeSlot(&legend));
    assert(legend.stats[TIER_I].max_level == 85 && legend.stats[TIER_IV].max_level == 95);
    assert(GearSlotIsPrestige(&legend, 4) && !GearSlotIsPrestige(&legend, 3));
    assert(legend.gear.defs[4] == 4 && legend.gear.defs[3] == GEAR_EMPTY_SLOT);
    assert(!GearAscend(&gear, &legend) && gear.tomes == 1);

    GearApplyAscension(&legend);
    assert(legend.stats[TIER_I].max_level == 85 && GearSlotCount(&legend) == 5);
}

static void TestAscensionSurvivesSave(void) {
    GearTestReset();
    Character roster[1];
    GearTestLegend(&roster[0]);
    roster[0].instance_id = 7;
    for (int slot = 0; slot < 3; slot++) roster[0].gear.defs[slot] = (short)(slot + 1);
    Player saved = {.roster = roster, .roster_count = 1, .gear = {.tomes = 3}};
    assert(GearAscend(&saved.gear, &roster[0]));

    cJSON *json = ProgressionSaveGear(&saved);
    assert(json);
    GearTestLegend(&roster[0]);
    roster[0].instance_id = 7;
    saved.gear.tomes = 0;
    ProgressionLoadGear(json, &saved);
    cJSON_Delete(json);
    assert(saved.gear.tomes == 2 && roster[0].ascended && roster[0].rarity == RARITY_LEGENDARY);
    assert(roster[0].stats[TIER_I].max_level == 85);
}

static void TestGearLoadReturnsASecondCopyOnOneHeroToTheInventory(void) {
    GearTestReset();
    Character roster[1];
    GearTestLegend(&roster[0]);
    roster[0].instance_id = 7;
    roster[0].gear.defs[0] = roster[0].gear.defs[2] = 1;
    roster[0].gear.defs[1] = 2;
    Player saved = {.roster = roster, .roster_count = 1};
    saved.gear.counts[0] = 3;

    cJSON *json = ProgressionSaveGear(&saved);
    assert(json);
    ProgressionLoadGear(json, &saved);
    cJSON_Delete(json);
    assert(roster[0].gear.defs[0] == 1 && roster[0].gear.defs[1] == 2);
    assert(roster[0].gear.defs[2] == GEAR_EMPTY_SLOT && saved.gear.counts[0] == 4);
}

static void TestGearPackBundlesATome(void) {
    GearTestReset();
    GearPackDef pack = *GearPackAt(GearPackCount() - 1);
    assert(pack.tome_chance_pct > 0);
    pack.tome_chance_pct = 100;
    Player p = {.gems = pack.price, .store_rng_state = 9};
    int rolled[GEAR_PACK_MAX_ROLLS];
    assert(PlayerBuyGearPack(&p, &pack, rolled));
    assert(p.gear.tomes == 1 && p.gems == 0 && rolled[pack.count] == GEAR_ROLL_TOME);
    assert(GearInventoryTotal(&p.gear) == pack.count);
    pack.tome_chance_pct = 0;
    p.gems = pack.price;
    assert(PlayerBuyGearPack(&p, &pack, rolled));
    assert(p.gear.tomes == 1 && rolled[pack.count] == GEAR_ROLL_NONE);
}

static void TestSeasonalPackFollowsTheCalendar(void) {
    StorePackDef winter = {.schedule_start = 1210, .schedule_end = 115};
    struct tm inside = {.tm_year = 126, .tm_mon = 11, .tm_mday = 20, .tm_hour = 12, .tm_isdst = -1};
    struct tm january = {.tm_year = 127, .tm_mon = 0, .tm_mday = 10, .tm_hour = 12, .tm_isdst = -1};
    struct tm outside = {.tm_year = 126, .tm_mon = 5, .tm_mday = 1, .tm_hour = 12, .tm_isdst = -1};
    long long december_left = StorePackSecondsLeft(&winter, 7, (long long)mktime(&inside));
    assert(december_left > 26 * STORE_SECONDS_PER_DAY && december_left < 28 * STORE_SECONDS_PER_DAY);
    assert(StorePackSecondsLeft(&winter, 7, (long long)mktime(&january)) > 0);
    assert(StorePackSecondsLeft(&winter, 7, (long long)mktime(&outside)) == STORE_PACK_UNAVAILABLE);
    StorePackDef always = {0};
    assert(StorePackSecondsLeft(&always, 7, (long long)mktime(&outside)) == STORE_PACK_ALWAYS);
}

static void TestFlashPacksRotateOnePerPeriod(void) {
    long long span = 7 * STORE_SECONDS_PER_DAY;
    long long now = span * 25 + 100;
    int active = 0;
    for (int index = 0; index < 12; index++) {
        StorePackDef flash = {.rotation_index = index, .rotation_count = 12};
        long long left = StorePackSecondsLeft(&flash, 7, now);
        if (left != STORE_PACK_UNAVAILABLE) {
            active++;
            assert(left == span - 100);
        }
    }
    assert(active == 1);
}

#define TEST_LEGEND_CAPACITY 64
#define TEST_LEGEND_SEEDS 40

static void TestLoadLegendaryPool(Store *store) {
    memset(store, 0, sizeof(*store));
    store->catalog_root = CharacterCatalogAddCustomHeroes(JsonLoadFile(HOD_CACHE "characters.json"));
    store->catalog = cJSON_GetObjectItemCaseSensitive(store->catalog_root, "characters");
    StoreBuildRarityPools(store);
    assert(store->rarity_pool_count[RARITY_LEGENDARY] <= TEST_LEGEND_CAPACITY);
}

static void TestUnloadLegendaryPool(Store *store) {
    for (int rarity = RARITY_COMMON; rarity <= RARITY_LEGENDARY; rarity++) MemFree((void *)store->rarity_pool[rarity]);
    cJSON_Delete(store->catalog_root);
}

static int TestLegendsOfStars(const Store *store, int stars, const cJSON **out) {
    int count = 0;
    for (int i = 0; i < store->rarity_pool_count[RARITY_LEGENDARY]; i++)
        if (StoreDefinitionStars(store->rarity_pool[RARITY_LEGENDARY][i]) == stars)
            out[count++] = store->rarity_pool[RARITY_LEGENDARY][i];
    return count;
}

static void TestGiveLegendsOfStars(Player *player, const Store *store, int stars, int left_out) {
    const cJSON *legends[TEST_LEGEND_CAPACITY];
    int count = TestLegendsOfStars(store, stars, legends) - left_out;
    int first = -1;
    assert(count >= 0 && PlayerRosterAppendDefinitions(player, legends, count, &first));
}

static const cJSON *TestRollLegendOfAtLeast(
    Store *store,
    const StorePackDef *pack,
    const Player *player,
    int lowest_stars,
    const cJSON *const *rolled,
    int rolled_count,
    uint32_t seed
) {
    uint32_t rng = seed;
    StoreHeroSlot slot = {RARITY_LEGENDARY, lowest_stars};
    const cJSON *hero = StoreRollPackDefinition(store, pack, player, slot, rolled, rolled_count, &rng);
    assert(hero && RarityFromString(JsonStr(hero, "rarity")) == RARITY_LEGENDARY);
    return hero;
}

static const cJSON *TestRollLegend(
    Store *store,
    const StorePackDef *pack,
    const Player *player,
    const cJSON *const *rolled,
    int rolled_count,
    uint32_t seed
) {
    return TestRollLegendOfAtLeast(store, pack, player, STORE_LEGENDARY_STAR_MIN, rolled, rolled_count, seed);
}

static void TestLegendaryStarWeightsChooseTheStarTier(void) {
    static Store store;
    TestLoadLegendaryPool(&store);
    Player player = TestStarterPlayer();
    for (int stars = 1; stars <= STORE_LEGENDARY_STAR_MAX; stars++) {
        StorePackDef pack = {0};
        pack.legendary_star_weights[stars] = STORE_WEIGHT_TOTAL;
        for (uint32_t seed = 1; seed <= TEST_LEGEND_SEEDS; seed++)
            assert(StoreDefinitionStars(TestRollLegend(&store, &pack, &player, NULL, 0, seed)) == stars);
    }
    PlayerUnloadRoster(&player);
    TestUnloadLegendaryPool(&store);
}

static void TestLegendaryNoDupeHoldsWithinTheRolledStarTier(void) {
    static Store store;
    TestLoadLegendaryPool(&store);
    const cJSON *three_stars[TEST_LEGEND_CAPACITY];
    int three_count = TestLegendsOfStars(&store, 3, three_stars);
    assert(three_count > 1);
    const cJSON *missing = three_stars[three_count - 1];
    Player player = TestStarterPlayer();
    TestGiveLegendsOfStars(&player, &store, 2, 0);
    TestGiveLegendsOfStars(&player, &store, 3, 1);

    StorePackDef two_star_pack = {.legendary_star_weights = {0, 0, STORE_WEIGHT_TOTAL, 0}};
    StorePackDef three_star_pack = {.legendary_star_weights = {0, 0, 0, STORE_WEIGHT_TOTAL}};
    for (uint32_t seed = 1; seed <= TEST_LEGEND_SEEDS; seed++) {
        assert(StoreDefinitionStars(TestRollLegend(&store, &two_star_pack, &player, NULL, 0, seed)) == 2);
        assert(TestRollLegend(&store, &three_star_pack, &player, NULL, 0, seed) == missing);
    }

    const cJSON *rolled[] = {missing};
    bool repeated_an_owned_legend = false;
    for (uint32_t seed = 1; seed <= TEST_LEGEND_SEEDS; seed++) {
        const cJSON *again = TestRollLegend(&store, &three_star_pack, &player, rolled, 1, seed);
        assert(StoreDefinitionStars(again) == 3);
        repeated_an_owned_legend |= again != missing;
    }
    assert(repeated_an_owned_legend);
    PlayerUnloadRoster(&player);
    TestUnloadLegendaryPool(&store);
}

static void TestAcrossStarNoDupeFindsTheLastMissingLegendary(void) {
    static Store store;
    TestLoadLegendaryPool(&store);
    const cJSON *three_stars[TEST_LEGEND_CAPACITY];
    const cJSON *missing = three_stars[TestLegendsOfStars(&store, 3, three_stars) - 1];
    Player player = TestStarterPlayer();
    TestGiveLegendsOfStars(&player, &store, 1, 0);
    TestGiveLegendsOfStars(&player, &store, 2, 0);
    TestGiveLegendsOfStars(&player, &store, 3, 1);

    StorePackDef bloodstone = {
        .legendary_star_weights = {0, STORE_WEIGHT_TOTAL - 1, 0, 1}, .legendary_no_dupe_across_stars = true
    };
    StorePackDef per_star = bloodstone;
    per_star.legendary_no_dupe_across_stars = false;
    const cJSON *rolled[] = {missing};
    for (uint32_t seed = 1; seed <= TEST_LEGEND_SEEDS; seed++) {
        assert(TestRollLegend(&store, &bloodstone, &player, NULL, 0, seed) == missing);
        assert(StoreDefinitionStars(TestRollLegend(&store, &per_star, &player, NULL, 0, seed)) == 1);
        assert(StoreDefinitionStars(TestRollLegend(&store, &bloodstone, &player, rolled, 1, seed)) == 1);
    }
    PlayerUnloadRoster(&player);
    TestUnloadLegendaryPool(&store);
}

static void TestShippedPacksMakeThreeStarLegendariesTheRarest(void) {
    static Store store;
    TestLoadLegendaryPool(&store);
    cJSON *root = JsonLoadFile("data/store_packs.json");
    int starred = 0;
    bool iron_skips_three_stars = false;
    bool bloodstone_spans_every_star = false;
    const cJSON *json = NULL;
    cJSON_ArrayForEach(json, cJSON_GetObjectItemCaseSensitive(root, "packs")) {
        if (strcmp(JsonStr(json, "kind"), "hero")) continue;
        assert(store.pack_count < STORE_PACK_CAPACITY);
        StorePackDef *pack = &store.packs[store.pack_count++];
        StrCopy(pack->id, sizeof(pack->id), JsonStr(json, "id"));
        StoreLoadHeroContents(pack, json);
        if (!StorePackRollsOpenLegendary(pack)) continue;
        starred++;
        const int *weights = pack->legendary_star_weights;
        assert(weights[3] < weights[1] && weights[3] < weights[2]);
        iron_skips_three_stars |= !strcmp(pack->id, "iron") && weights[3] == 0;
        bloodstone_spans_every_star |= !strcmp(pack->id, "bloodstone") && pack->legendary_no_dupe_across_stars;
        assert(pack->legendary_no_dupe_across_stars == !strcmp(pack->id, "bloodstone"));
    }
    assert(starred > 0 && iron_skips_three_stars && bloodstone_spans_every_star);
    StoreValidateLegendaryStars(&store);
    cJSON_Delete(root);
    TestUnloadLegendaryPool(&store);
}

static void TestStarGuaranteesRollOnlyTheirTiers(void) {
    static Store store;
    TestLoadLegendaryPool(&store);
    Player player = TestStarterPlayer();
    StorePackDef standard = {.legendary_star_weights = {0, 2000, 7000, 1000}};
    StorePackDef no_three_star = {.legendary_star_weights = {0, STORE_WEIGHT_TOTAL - 1, 1, 0}};
    bool rolled_two_stars = false;
    bool rolled_three_stars = false;
    for (uint32_t seed = 1; seed <= TEST_LEGEND_SEEDS; seed++) {
        int stars = StoreDefinitionStars(TestRollLegendOfAtLeast(&store, &standard, &player, 2, NULL, 0, seed));
        assert(stars >= 2);
        rolled_two_stars |= stars == 2;
        rolled_three_stars |= stars == 3;
        assert(StoreDefinitionStars(TestRollLegendOfAtLeast(&store, &standard, &player, 3, NULL, 0, seed)) == 3);
        assert(StoreDefinitionStars(TestRollLegendOfAtLeast(&store, &no_three_star, &player, 2, NULL, 0, seed)) == 2);
    }
    assert(rolled_two_stars && rolled_three_stars);

    TestGiveLegendsOfStars(&player, &store, 3, 0);
    StorePackDef across_stars = {
        .legendary_star_weights = {0, 2000, 6500, 1500}, .legendary_no_dupe_across_stars = true
    };
    for (uint32_t seed = 1; seed <= TEST_LEGEND_SEEDS; seed++)
        assert(StoreDefinitionStars(TestRollLegendOfAtLeast(&store, &across_stars, &player, 3, NULL, 0, seed)) == 3);
    PlayerUnloadRoster(&player);
    TestUnloadLegendaryPool(&store);
}

static void TestStarGuaranteesFireEveryNthPackAndDeferTheLesserOne(void) {
    StorePackDef pack = {
        .id = "champion",
        .kind = STORE_KIND_HERO,
        .hero_count = 1,
        .legendary_pity_packs = 2,
        .legendary_star_guarantee_packs = {0, 0, 4, 8}
    };
    enum { OPENED = 25 };
    static const int fired_on[OPENED + 1] = {
        [4] = 2, [8] = 3, [9] = 2, [13] = 2, [16] = 3, [17] = 2, [21] = 2, [24] = 3
    };
    StoreStarCounters counters = {0};
    for (int opened = 1; opened <= OPENED; opened++) {
        int fired = StoreDueStarGuarantee(&pack, counters);
        assert(fired == (opened == OPENED ? 2 : fired_on[opened]));
        counters = StoreStarCountersAfter(&pack, counters, fired);
    }

    Player player = {0};
    int left = 0;
    assert(StorePackNextStarGuarantee(&pack, &player, &left) == 2 && left == 4);
    assert(PlayerSetPacksSinceStarGuarantee(&player, "champion", 2, 3));
    assert(PlayerSetPacksSinceStarGuarantee(&player, "champion", 3, 7));
    assert(StorePackNextStarGuarantee(&pack, &player, &left) == 3 && left == 1);
    assert(StorePackPullsUntilStarGuarantee(&pack, &player, 2) == 1);
    StoreStarCounters read = StoreReadStarCounters(&pack, &player);
    assert(StoreDueStarGuarantee(&pack, read) == 3);
    StoreWriteStarCounters(&pack, &player, StoreStarCountersAfter(&pack, read, 3));
    assert(PlayerPacksSinceStarGuarantee(&player, "champion", 3) == 0);
    assert(StorePackNextStarGuarantee(&pack, &player, &left) == 2 && left == 1);
    assert(PlayerSetPacksSinceStarGuarantee(&player, "champion", 2, 40));
    assert(StorePackPullsUntilStarGuarantee(&pack, &player, 2) == 1);
    assert(StoreStarCountersAfter(&pack, StoreReadStarCounters(&pack, &player), 3).packs_since_fired[2] == 3);

    StorePackDef recruit = {.id = "recruit", .kind = STORE_KIND_HERO, .hero_count = 1};
    assert(StorePackNextStarGuarantee(&recruit, &player, &left) == 0 && left == 0);
    assert(StoreDueStarGuarantee(&recruit, StoreReadStarCounters(&recruit, &player)) == 0);
}

static void TestDueStarGuaranteeTakesThePitySlot(void) {
    StorePackDef grand = {
        .id = "grand_champion",
        .kind = STORE_KIND_HERO,
        .hero_count = 4,
        .guaranteed_epic = 1,
        .legendary_pity_packs = 10,
        .weights = {[RARITY_RARE] = STORE_WEIGHT_TOTAL},
        .legendary_star_guarantee_packs = {0, 0, 13, 64}
    };
    for (uint32_t seed = 1; seed <= 20; seed++) {
        uint32_t rng = seed;
        for (int slot = 0; slot < grand.hero_count; slot++) {
            Rarity rarity = StorePackSlotRarity(&grand, slot, true, &rng);
            int lowest_stars = StorePackSlotLowestStars(&grand, slot, 3);
            assert((rarity == RARITY_LEGENDARY) == (slot == 1));
            assert(lowest_stars == (slot == 1 ? 3 : STORE_LEGENDARY_STAR_MIN));
            assert(StorePackSlotLowestStars(&grand, slot, 0) == STORE_LEGENDARY_STAR_MIN);
        }
    }
}

static void TestShippedStarGuaranteesWaitLongerThanThePity(void) {
    static Store store;
    cJSON *root = JsonLoadFile("data/store_packs.json");
    int guaranteed = 0;
    const cJSON *json = NULL;
    cJSON_ArrayForEach(json, cJSON_GetObjectItemCaseSensitive(root, "packs")) {
        if (strcmp(JsonStr(json, "kind"), "hero")) continue;
        assert(store.pack_count < STORE_PACK_CAPACITY);
        StorePackDef *pack = &store.packs[store.pack_count++];
        StrCopy(pack->id, sizeof(pack->id), JsonStr(json, "id"));
        StoreLoadHeroContents(pack, json);
        const int *every = pack->legendary_star_guarantee_packs;
        if (!StorePackHasStarGuarantee(pack, 2) && !StorePackHasStarGuarantee(pack, 3)) continue;
        guaranteed++;
        assert(!strcmp(pack->id, "champion") || !strcmp(pack->id, "grand_champion"));
        assert(pack->legendary_pity_packs < every[2] && every[2] < every[3]);
    }
    assert(guaranteed == 2);
    StoreValidateStarGuaranteeCounters(&store);
    cJSON_Delete(root);
}

static char *TestProfileWithStarGuarantees(cJSON *root, cJSON *counters) {
    cJSON *store = cJSON_GetObjectItemCaseSensitive(root, "store");
    cJSON_DeleteItemFromObjectCaseSensitive(store, PROGRESSION_STAR_GUARANTEE_KEY);
    if (counters) cJSON_AddItemToObject(store, PROGRESSION_STAR_GUARANTEE_KEY, counters);
    return cJSON_PrintUnformatted(root);
}

static cJSON *TestChampionStarCounters(const char *tier, double packs) {
    cJSON *counters = cJSON_CreateObject();
    cJSON *champion = cJSON_AddObjectToObject(counters, "champion");
    cJSON_AddNumberToObject(champion, "2", 12);
    cJSON_AddNumberToObject(champion, tier, packs);
    return counters;
}

static bool TestLoadsStarGuarantees(cJSON *root, cJSON *counters, Player *loaded) {
    char *text = TestProfileWithStarGuarantees(root, counters);
    ProgressionInitializePlayerDefaults(loaded);
    bool ok = ProgressionLoadFromText(loaded, text, "star guarantee test");
    cJSON_free(text);
    return ok;
}

static void TestStarGuaranteeCountersSurviveASave(void) {
    Player saved = {0};
    ProgressionInitializePlayerDefaults(&saved);
    assert(PlayerSetPacksSinceStarGuarantee(&saved, "champion", 2, 12));
    assert(PlayerSetPacksSinceStarGuarantee(&saved, "champion", 3, 412));
    assert(PlayerSetPacksSinceStarGuarantee(&saved, "grand_champion", 3, 5));
    char *text = ProgressionSerialize(&saved);
    assert(text);
    cJSON *root = cJSON_Parse(text);
    const cJSON *store = cJSON_GetObjectItemCaseSensitive(root, "store");
    const cJSON *champion = cJSON_GetObjectItemCaseSensitive(
        cJSON_GetObjectItemCaseSensitive(store, PROGRESSION_STAR_GUARANTEE_KEY), "champion"
    );
    assert(JsonInt(champion, "2") == 12 && JsonInt(champion, "3") == 412);
    Player loaded = {0};
    ProgressionInitializePlayerDefaults(&loaded);
    assert(ProgressionLoadFromText(&loaded, text, "star guarantee test"));
    cJSON_free(text);
    assert(loaded.star_guarantee_count == 3);
    assert(PlayerPacksSinceStarGuarantee(&loaded, "champion", 2) == 12);
    assert(PlayerPacksSinceStarGuarantee(&loaded, "champion", 3) == 412);
    assert(PlayerPacksSinceStarGuarantee(&loaded, "grand_champion", 3) == 5);
    assert(PlayerPacksSinceStarGuarantee(&loaded, "grand_champion", 2) == 0);

    assert(TestLoadsStarGuarantees(root, NULL, &loaded) && loaded.star_guarantee_count == 0);
    assert(TestLoadsStarGuarantees(root, TestChampionStarCounters("9", 4), &loaded));
    assert(loaded.star_guarantee_count == 1 && PlayerPacksSinceStarGuarantee(&loaded, "champion", 2) == 12);
    assert(!TestLoadsStarGuarantees(root, TestChampionStarCounters("3", -1), &loaded));
    assert(!TestLoadsStarGuarantees(root, TestChampionStarCounters("3", 1.5), &loaded));
    cJSON *flat = cJSON_CreateObject();
    cJSON_AddNumberToObject(flat, "champion", 4);
    assert(!TestLoadsStarGuarantees(root, flat, &loaded));
    assert(!TestLoadsStarGuarantees(root, cJSON_CreateArray(), &loaded));
    cJSON_Delete(root);

    Player full = {0};
    for (int i = 0; i < PLAYER_STAR_GUARANTEE_CAPACITY; i++)
        assert(PlayerSetPacksSinceStarGuarantee(&full, TextFormat("pack_%d", i), 3, i));
    assert(!PlayerCanTrackStarGuarantee(&full, "pack_0", 2));
    assert(PlayerSetPacksSinceStarGuarantee(&full, "pack_4", 3, 40));
    assert(PlayerPacksSinceStarGuarantee(&full, "pack_4", 3) == 40);
}

static void TestStoreDialogTextFitsRussianPackNames(void) {
    char header[STORE_DIALOG_TEXT_CAPACITY];
    StoreFormatPackName(header, sizeof(header), "{0}: недоступно", "Усилитель \"черных\" и \"белых\" героев");
    assert(!strcmp(header, "Усилитель \"черных\" и \"белых\" героев: недоступно"));
    StoreFormatPackName(header, sizeof(header), "без подстановки", "Набор");
    assert(!strcmp(header, "без подстановки"));
}

static void TestVoucherOfferWinsOnlyWhenOwned(void) {
    StorePackDef pack = {.has_paid_offer = true, .paid = {.voucher = -1, .gems = true, .price = 30}, .voucher = 3};
    Player player = {0};
    assert(StoreActiveOffer(&pack, &player).voucher == -1);
    player.pack_vouchers[3] = 1;
    assert(StoreActiveOffer(&pack, &player).voucher == 3);
    StoreOfferPay(StoreActiveOffer(&pack, &player), &player);
    assert(player.pack_vouchers[3] == 0);
    pack.has_paid_offer = false;
    StoreOffer find = StoreActiveOffer(&pack, &player);
    assert(find.voucher == 3 && !StoreOfferAffordable(find, &player));
}

static void TestPackPityCountsPacksOnEachPacksOwnCounter(void) {
    StorePackDef champion = {.id = "champion", .kind = STORE_KIND_HERO, .hero_count = 1, .legendary_pity_packs = 100};
    StorePackDef booster = {
        .id = "booster_giant",
        .rotation_group = "booster",
        .kind = STORE_KIND_HERO,
        .hero_count = 1,
        .legendary_pity_packs = 100
    };
    StorePackDef recruit = {.id = "recruit", .kind = STORE_KIND_HERO, .hero_count = 1};
    assert(!strcmp(StorePackPityCounter(&champion), "champion") && !strcmp(StorePackPityCounter(&booster), "booster"));

    Player player = {0};
    assert(StorePackPullsUntilLegendary(&champion, &player) == 100);
    assert(PlayerSetPacksSinceLegendary(&player, "champion", 97));
    assert(StorePackPullsUntilLegendary(&champion, &player) == 3);
    assert(StorePackPullsUntilLegendary(&booster, &player) == 100);
    assert(StorePackPullsUntilLegendary(&recruit, &player) == 0 && !StorePackPityDue(&recruit, 1000));
    assert(!StorePackPityDue(&champion, 98) && StorePackPityDue(&champion, 99));
    assert(PlayerSetPacksSinceLegendary(&player, "champion", 140));
    assert(StorePackPullsUntilLegendary(&champion, &player) == 1 && player.pack_pity_count == 1);

    Rarity missed[] = {RARITY_RARE, RARITY_EPIC, RARITY_RARE};
    Rarity found[] = {RARITY_RARE, RARITY_LEGENDARY};
    assert(StorePacksSinceLegendaryAfter(5, missed, 3) == 6);
    assert(StorePacksSinceLegendaryAfter(5, found, 2) == 0);

    Player full = {0};
    for (int i = 0; i < PLAYER_PACK_PITY_CAPACITY; i++)
        assert(PlayerSetPacksSinceLegendary(&full, TextFormat("pack_%d", i), i));
    assert(!PlayerCanTrackPackPity(&full, "one_more") && !PlayerSetPacksSinceLegendary(&full, "one_more", 1));
    assert(PlayerSetPacksSinceLegendary(&full, "pack_3", 30) && PlayerPacksSinceLegendary(&full, "pack_3") == 30);
}

static void TestDuePackHoldsALegendaryInItsFirstRolledSlot(void) {
    StorePackDef flash = {
        .id = "flash",
        .kind = STORE_KIND_HERO,
        .hero_count = 3,
        .guaranteed_epic = 1,
        .legendary_pity_packs = 4,
        .weights = {[RARITY_RARE] = STORE_WEIGHT_TOTAL}
    };
    for (uint32_t seed = 1; seed <= 20; seed++) {
        uint32_t due_rng = seed, early_rng = seed;
        Rarity due[3], early[3];
        for (int slot = 0; slot < 3; slot++) {
            due[slot] = StorePackSlotRarity(&flash, slot, StorePackPityDue(&flash, 3), &due_rng);
            early[slot] = StorePackSlotRarity(&flash, slot, StorePackPityDue(&flash, 2), &early_rng);
        }
        assert(due[0] == RARITY_EPIC && due[1] == RARITY_LEGENDARY && due[2] == RARITY_RARE);
        assert(early[0] == RARITY_EPIC && early[1] == RARITY_RARE && early[2] == RARITY_RARE);
    }
}

static char *TestProfileWithPackPity(cJSON *root, cJSON *counters) {
    cJSON *store = cJSON_GetObjectItemCaseSensitive(root, "store");
    cJSON_DeleteItemFromObjectCaseSensitive(store, PROGRESSION_PACK_PITY_KEY);
    if (counters) cJSON_AddItemToObject(store, PROGRESSION_PACK_PITY_KEY, counters);
    return cJSON_PrintUnformatted(root);
}

static void TestPackPityLoadsFromServerProfilesAndOlderSaves(void) {
    Player defaults = {0};
    ProgressionInitializePlayerDefaults(&defaults);
    char *text = ProgressionSerialize(&defaults);
    assert(text);
    cJSON *root = cJSON_Parse(text);
    cJSON_free(text);
    cJSON_DeleteItemFromObjectCaseSensitive(
        cJSON_GetObjectItemCaseSensitive(root, "store"), PROGRESSION_RELEASED_CLIENT_PITY_KEY
    );

    char *older = TestProfileWithPackPity(root, NULL);
    Player from_older = {0};
    ProgressionInitializePlayerDefaults(&from_older);
    assert(ProgressionLoadFromText(&from_older, older, "pity test") && from_older.pack_pity_count == 0);
    cJSON_free(older);

    cJSON *counters = cJSON_CreateObject();
    cJSON_AddNumberToObject(counters, "flash", 63);
    cJSON_AddNumberToObject(counters, "grand_champion", 9);
    char *server = TestProfileWithPackPity(root, counters);
    Player from_server = {0};
    ProgressionInitializePlayerDefaults(&from_server);
    assert(ProgressionLoadFromText(&from_server, server, "pity test"));
    assert(PlayerPacksSinceLegendary(&from_server, "flash") == 63);
    assert(PlayerPacksSinceLegendary(&from_server, "grand_champion") == 9);
    cJSON_free(server);

    cJSON *negative_counters = cJSON_CreateObject();
    cJSON_AddNumberToObject(negative_counters, "flash", -1);
    char *negative = TestProfileWithPackPity(root, negative_counters);
    Player rejected = {0};
    ProgressionInitializePlayerDefaults(&rejected);
    assert(!ProgressionLoadFromText(&rejected, negative, "pity test") && rejected.pack_pity_count == 0);
    cJSON_free(negative);

    char *listed = TestProfileWithPackPity(root, cJSON_CreateArray());
    assert(!ProgressionLoadFromText(&rejected, listed, "pity test"));
    cJSON_free(listed);
    cJSON_Delete(root);
}

static void TestAscendedHeroLoadsAboveTheOldLevelCap(void) {
    GearTestReset();
    const char *path = "tests/ascension_save_test.dat";
    remove(path);
    Player source = {0};
    ProgressionInitializePlayerDefaults(&source);
    PlayerLoadRoster(&source, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    cJSON *catalog_root = JsonLoadFile(HOD_CACHE "characters.json");
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(catalog_root, "characters");
    const cJSON *entry = NULL, *legend = NULL;
    cJSON_ArrayForEach(entry, catalog) {
        if (!legend && !strcmp(JsonStr(entry, "rarity"), "Legendary") && JsonInt(entry, "gear_slots") == 4)
            legend = entry;
    }
    assert(legend);
    const cJSON *defs[1] = {legend};
    int index = -1;
    assert(PlayerRosterAppendDefinitions(&source, defs, 1, &index));
    Character *hero = &source.roster[index];
    int old_cap = hero->stats[hero->tier].max_level;
    GearApplyAscension(hero);
    hero->gear.defs[0] = 1;
    const ConsumeProfile *profile = ConsumeProfileFor(hero);
    assert(profile);
    hero->level = old_cap + 3;
    hero->consume_xp = ConsumeXpForLevel(profile->level_table, hero->level);
    hero->xp = hero->consume_xp;
    ConsumeNormalizeCharacter(hero);
    int saved_level = hero->level;
    assert(saved_level > old_cap);
    assert(ProgressionSaveToPath(&source, path));

    Player loaded = {0};
    ProgressionInitializePlayerDefaults(&loaded);
    PlayerLoadRoster(&loaded, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    assert(ProgressionLoadFromPath(&loaded, path));
    const Character *restored = &loaded.roster[index];
    assert(restored->ascended && restored->rarity == RARITY_LEGENDARY && GearSlotCount(restored) == 5);
    assert(restored->level == saved_level && restored->stats[restored->tier].max_level == old_cap + 5);
    assert(restored->gear.defs[0] == 1);
    cJSON_Delete(catalog_root);
    remove(path);
}

static int StarTestLevelTableRows(const char *hero_id) {
    Character hero = {0};
    StrCopy(hero.id, sizeof(hero.id), hero_id);
    const ConsumeProfile *profile = ConsumeProfileFor(&hero);
    assert(profile);
    for (int i = 1; i < profile->level_table->count; i++)
        assert(profile->level_table->xp[i] >= profile->level_table->xp[i - 1]);
    return profile->level_table->count;
}

static void TestHeroLevelTablesCoverGoldStars(void) {
    assert(CONSUME_ASCENSION_LEVELS == GEAR_ASCENSION_BONUS_LEVELS);
    assert(HeroStarBonusLevels(HERO_STAR_RANK_MAX) == CONSUME_STAR_RANK_LEVELS);
    assert(StarTestLevelTableRows("UNIT_MERRILL") == 130);
    assert(StarTestLevelTableRows("UNIT_INFERNOGOLEM") == 131);
    assert(StarTestLevelTableRows("UNIT_ELVENMAGE") == 81);
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    cJSON *root = ProgressionLoadCharacterCatalog();
    const cJSON *entry = NULL;
    int checked = 0, top_level = 0;
    cJSON_ArrayForEach(entry, cJSON_GetObjectItemCaseSensitive(root, "characters")) {
        int index = -1;
        if (!PlayerRosterAppendDefinitions(&player, &entry, 1, &index)) continue;
        Character *ch = &player.roster[index];
        if (ConsumeCharacterHasProfile(ch)) {
            ch->tier = ch->max_tier;
            int catalog_top = ch->stats[ch->tier].max_level;
            if (catalog_top > top_level) top_level = catalog_top;
            GearApplyAscension(ch);
            HeroStarsSetRank(ch, HERO_STAR_RANK_MAX);
            ch->level = 1000;
            ConsumeNormalizeCharacter(ch);
            assert(ch->level == catalog_top + CONSUME_ASCENSION_LEVELS + CONSUME_STAR_RANK_LEVELS);
            checked++;
        }
        player.roster_count--;
    }
    assert(checked > 600 && top_level == CONSUME_CATALOG_TOP_LEVEL);
    cJSON_Delete(root);
    PlayerUnloadRoster(&player);
}

static void AssertLevelStepsKeepGrowing(const char *id, int last_original_level) {
    Character ch = {0};
    StrCopy(ch.id, sizeof(ch.id), id);
    const ConsumeXpTable *table = ConsumeProfileFor(&ch)->level_table;
    const int *row = table->xp + last_original_level - 1;
    int step = row[0] - row[-1], growth = step - (row[-1] - row[-2]);
    assert(step > 0 && growth >= 0);
    for (int level = last_original_level + 1; level <= table->count; level++) {
        step += growth;
        assert(ConsumeXpForLevel(table, level) - ConsumeXpForLevel(table, level - 1) == step);
    }
}

static void TestLevelsPastTheCatalogCapKeepTheUsualXpGrowth(void) {
    AssertLevelStepsKeepGrowing("UNIT_MERRILL", CONSUME_CATALOG_TOP_LEVEL);
    AssertLevelStepsKeepGrowing("UNIT_INFERNOGOLEM", 131 - CONSUME_STAR_RANK_LEVELS);
    AssertLevelStepsKeepGrowing("UNIT_ELVENMAGE", 81 - CONSUME_STAR_RANK_LEVELS);
}

static float RectRight(Rectangle r) {
    return r.x + r.width;
}

static void TestHeroPanelRowsShareTheXpBarColumn(void) {
    Rectangle bar = HEROES_DETAILS_XP_BAR, action = HEROES_DETAILS_STAR_ACTION;
    assert(action.x == bar.x && action.width == bar.width && HEROES_DETAILS_TIER_PIPS.x == bar.x);
    assert(fabsf(RectRight(HEROES_DETAILS_TIER_NAME) - RectRight(bar)) < 0.01f);
    assert(fabsf(RectRight(HEROES_DETAILS_STAT_CELLS[1]) - RectRight(bar)) < 0.01f);
    assert(HEROES_DETAILS_STARS.y == action.y && HEROES_DETAILS_STARS.height == action.height);
    assert(RectRight(HEROES_DETAILS_STARS) < action.x);

    Rectangle art = HeroStarsViewButtonAroundPlate(action);
    float texel = art.width / HERO_STARS_VIEW_BUTTON_ART_WIDTH;
    assert(fabsf(art.x + HERO_STARS_VIEW_BUTTON_PLATE_LEFT * texel - bar.x) < 0.01f);
    assert(fabsf(art.x + HERO_STARS_VIEW_BUTTON_PLATE_RIGHT * texel - RectRight(bar)) < 0.01f);

    Rectangle bounds = {10.0f, 20.0f, 220.0f, 220.0f / HEROES_DETAILS_ASPECT};
    Rectangle body = HeroesDetailsBody(bounds), plaque = HeroesDetailsPlaque(bounds);
    assert(fabsf(body.y + body.height - (bounds.y + bounds.height)) < 0.01f);
    assert(fabsf(plaque.x + plaque.width * 0.5f - (bounds.x + bounds.width * 0.5f)) < 0.01f);
    Rectangle half = HeroesDetailsPart(body, action);
    assert(fabsf(half.width - action.width * 0.5f) < 0.01f && fabsf(half.x - body.x - action.x * 0.5f) < 0.01f);
}

static void TestWispsEarnNoStars(void) {
    cJSON *root = ProgressionLoadCharacterCatalog();
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    int wisp, spare;
    ConsumeTestAdd(&player, catalog, "UNIT_LEGENDARYWHITEWISP", &wisp);
    ConsumeTestAdd(&player, catalog, "UNIT_LEGENDARYWHITEWISP", &spare);
    assert(player.roster[wisp].tier == player.roster[wisp].max_tier);
    assert(!HeroStarsEarnable(&player.roster[wisp]) && !PlayerStarTargetAllowed(&player, wisp));
    assert(PlayerStarMerge(&player, wisp, &spare, 1) == -1);
    cJSON_Delete(root);
    PlayerUnloadRoster(&player);
}

static void TestHeroStarRanksClimbBronzeSilverGold(void) {
    const int copies[] = {1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 0};
    const int bonus[] = {0, 1, 2, 3, 4, 5, 7, 9, 11, 13, 15, 18, 21, 24, 27, 30};
    const HeroStarTier tiers[] = {
        HERO_STAR_TIER_NONE,
        HERO_STAR_TIER_BRONZE,
        HERO_STAR_TIER_BRONZE,
        HERO_STAR_TIER_BRONZE,
        HERO_STAR_TIER_BRONZE,
        HERO_STAR_TIER_BRONZE,
        HERO_STAR_TIER_SILVER,
        HERO_STAR_TIER_SILVER,
        HERO_STAR_TIER_SILVER,
        HERO_STAR_TIER_SILVER,
        HERO_STAR_TIER_SILVER,
        HERO_STAR_TIER_GOLD,
        HERO_STAR_TIER_GOLD,
        HERO_STAR_TIER_GOLD,
        HERO_STAR_TIER_GOLD,
        HERO_STAR_TIER_GOLD,
    };
    const int lit[] = {0, 1, 2, 3, 4, 5, 1, 2, 3, 4, 5, 1, 2, 3, 4, 5};
    for (int rank = 0; rank <= HERO_STAR_RANK_MAX; rank++) {
        assert(HeroStarCopiesFor(rank) == copies[rank]);
        assert(HeroStarBonusLevels(rank) == bonus[rank]);
        assert(HeroStarTierOf(rank) == tiers[rank]);
        assert(HeroStarsLit(rank) == lit[rank]);
    }
    assert(HeroStarClampRank(-4) == 0 && HeroStarClampRank(99) == HERO_STAR_RANK_MAX);
    for (int step = 0; step < 40; step++) {
        float pulse = HeroStarsEarningPulse(step * 0.05);
        assert(pulse >= 0.0f && pulse <= 1.0f);
    }
    assert(fabsf(HeroStarsEarningPulse(0.0) - 0.5f) < 0.001f);
}

static void TestStarsCostMoreGoldInEachTier(void) {
    const struct {
        int rank, reached, gold;
    } costs[] = {
        {0, 1, 500},
        {4, 5, 500},
        {5, 6, 1000},
        {9, 10, 1000},
        {10, 11, 1500},
        {14, 15, 1500},
        {0, 5, 2500},
        {5, 10, 5000},
        {10, 15, 7500},
        {4, 6, 1500},
        {0, 15, 15000},
        {3, 3, 0},
        {6, 5, 0},
        {15, 16, 0},
        {-1, 1, 500},
    };
    for (size_t i = 0; i < sizeof(costs) / sizeof(costs[0]); i++)
        assert(HeroStarGoldBetween(costs[i].rank, costs[i].reached) == costs[i].gold);
    assert(HeroStarRankWithGold(0, 15, 15000) == 15 && HeroStarRankWithGold(0, 15, 14999) == 14);
    assert(HeroStarRankWithGold(4, 7, 1500) == 6 && HeroStarRankWithGold(4, 7, 1499) == 5);
    assert(HeroStarRankWithGold(4, 7, 499) == 4 && HeroStarRankWithGold(4, 4, 99999) == 4);
}

static void TestSpareCopiesReachSeveralStarsAtOnce(void) {
    const struct {
        int rank, copies, reached;
    } cases[] = {
        {0, 0, 0}, {0, 1, 1}, {0, 5, 5}, {0, 6, 5}, {0, 7, 6}, {3, 48, 15}, {0, 29, 14}, {0, 30, 15}, {10, 2, 10}
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
        assert(HeroStarRankWithCopies(cases[i].rank, cases[i].copies) == cases[i].reached);
    assert(HeroStarCopiesBetween(0, HERO_STAR_RANK_MAX) == HERO_STAR_COPIES_TO_MAX);
    assert(HeroStarCopiesBetween(4, 6) == 3);
    assert(HeroStarsLitBefore(1, 4) == 1 && HeroStarsLitBefore(0, 4) == 0 && HeroStarsLitBefore(5, 6) == 0);
    assert(HeroStarsLitBefore(3, HERO_STAR_RANK_MAX) == 0 && HeroStarsLitBefore(11, 13) == 1);
}

static const char *StarTestUnownedRare(const cJSON *catalog, const Player *player) {
    const cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, (cJSON *)catalog) {
        const char *id = JsonStr(entry, "id");
        bool owned = false;
        for (int i = 0; i < player->roster_count && !owned; i++) owned = !strcmp(player->roster[i].id, id);
        if (!owned && !strcmp(JsonStr(entry, "rarity"), "Rare") && !JsonBool(entry, "giant") &&
            cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive((cJSON *)entry, "tiers")) == TIER_COUNT)
            return id;
    }
    assert(false);
    return NULL;
}

static void TestMergingEveryCopyMatchesMergingStarByStar(void) {
    cJSON *root = ProgressionLoadCharacterCatalog();
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    enum { SPARE_COPIES = 48, EVERY_STAR_GOLD = 15000 };
    int xp[2], level[2], left[2];
    for (int at_once = 0; at_once < 2; at_once++) {
        GearTestReset();
        Player player = {0};
        ProgressionInitializePlayerDefaults(&player);
        PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
        const char *rare = StarTestUnownedRare(catalog, &player);
        int target, copy;
        Character *hero = ConsumeTestAdd(&player, catalog, rare, &target);
        hero->tier = hero->max_tier;
        for (int i = 0; i < SPARE_COPIES; i++) ConsumeTestAdd(&player, catalog, rare, &copy);
        int count = player.roster_count;
        player.gold = EVERY_STAR_GOLD;
        while (PlayerStarTargetAllowed(&player, target)) {
            int rank = player.roster[target].star_rank, copies[HERO_STAR_COPIES_TO_MAX];
            int owned = PlayerStarCopies(&player, target, NULL, 0);
            int reached = at_once ? HeroStarRankWithCopies(rank, owned) : rank + 1;
            int spent = HeroStarCopiesBetween(rank, reached);
            PlayerStarCopies(&player, target, copies, spent);
            target = PlayerStarMerge(&player, target, copies, spent);
            assert(target >= 0 && player.roster[target].star_rank == reached);
        }
        assert(player.roster[target].star_rank == HERO_STAR_RANK_MAX && player.gold == 0);
        xp[at_once] = player.roster[target].xp;
        level[at_once] = player.roster[target].level;
        left[at_once] = PlayerStarCopies(&player, target, NULL, 0);
        assert(player.roster_count == count - HERO_STAR_COPIES_TO_MAX);
        PlayerUnloadRoster(&player);
    }
    assert(left[0] == SPARE_COPIES - HERO_STAR_COPIES_TO_MAX && left[1] == left[0]);
    assert(xp[1] == xp[0] && level[1] == level[0]);
    cJSON_Delete(root);
}

static void TestStarMergeTakesOnlySpareCopies(void) {
    GearTestReset();
    cJSON *root = ProgressionLoadCharacterCatalog();
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    const char *rare = StarTestUnownedRare(catalog, &player);
    int count = player.roster_count;
    int target, squad_copy, geared_copy, high_copy, low_copy, other;
    Character *hero = ConsumeTestAdd(&player, catalog, rare, &target);
    ConsumeTestAdd(&player, catalog, rare, &squad_copy);
    ConsumeTestAdd(&player, catalog, rare, &geared_copy);
    ConsumeTestAdd(&player, catalog, rare, &high_copy)->level = 12;
    ConsumeTestAdd(&player, catalog, rare, &low_copy);
    ConsumeTestAdd(&player, catalog, ConsumeTestFirstId(catalog, "Epic", false, true), &other);
    assert(!PlayerStarTargetAllowed(&player, target));
    hero->tier = hero->max_tier;
    int base_cap = hero->stats[hero->tier].max_level;
    uint64_t target_instance = hero->instance_id, low_instance = player.roster[low_copy].instance_id;
    assert(PlayerSquadPlace(&player, 2, 0, squad_copy));
    player.roster[geared_copy].gear.defs[0] = 1;
    assert(PlayerStarTargetAllowed(&player, target));
    assert(!PlayerStarCopyAllowed(&player, target, target) && !PlayerStarCopyAllowed(&player, target, other));

    int cheapest[HERO_STAR_COPIES_TO_MAX];
    assert(PlayerStarCopies(&player, target, cheapest, 1) == 2);
    assert(cheapest[0] == low_copy);
    int twice[] = {low_copy, low_copy};
    assert(PlayerStarMerge(&player, target, twice, 2) == -1 && PlayerStarMerge(&player, target, twice, 0) == -1);
    int squad[] = {squad_copy};
    assert(PlayerStarMerge(&player, target, squad, 1) == -1);
    int geared[] = {geared_copy};
    assert(PlayerStarMerge(&player, target, geared, 1) == -1);
    assert(player.roster_count == count + 6);

    player.roster[low_copy].xp = 400;
    int consumed = player.missions.counters[MISSION_STAT_CONSUMED];
    int combined = player.missions.counters[MISSION_STAT_COMBINED];
    player.gold = 499;
    assert(PlayerStarMerge(&player, target, cheapest, 1) == -1);
    assert(player.gold == 499 && player.roster_count == count + 6 && player.roster[target].star_rank == 0);
    player.gold = 700;
    int moved = PlayerStarMerge(&player, target, cheapest, 1);
    assert(moved >= 0 && player.roster_count == count + 5 && player.gold == 200);
    hero = &player.roster[moved];
    assert(hero->xp >= 400);
    assert(player.missions.counters[MISSION_STAT_CONSUMED] == consumed + 1);
    assert(player.missions.counters[MISSION_STAT_COMBINED] == combined + 1);
    assert(hero->instance_id == target_instance && hero->star_rank == 1);
    assert(hero->stats[hero->tier].max_level == base_cap + 1);
    for (int i = 0; i < player.roster_count; i++) assert(player.roster[i].instance_id != low_instance);

    int remaining = -1;
    for (int i = 0; i < player.roster_count; i++)
        if (PlayerStarCopyAllowed(&player, moved, i)) remaining = i;
    assert(remaining >= 0);
    assert(!PlayerConsumeSeedAllowed(&player, remaining, moved));
    assert(!FortifyPlacementAllowed(&player, remaining, 0, moved));
    assert(!PlayerStarCopyAllowed(&player, remaining, moved));

    const char *path = "tests/star_rank_save_test.dat";
    remove(path);
    const ConsumeProfile *profile = ConsumeProfileFor(hero);
    hero->level = base_cap + 1;
    hero->xp = ConsumeXpForLevel(profile->level_table, hero->level);
    ConsumeNormalizeCharacter(hero);
    assert(hero->level == base_cap + 1);
    player.next_instance_id = PlayerRosterNextAvailableInstanceId(&player);
    assert(ProgressionSaveToPath(&player, path));
    Player loaded = {0};
    ProgressionInitializePlayerDefaults(&loaded);
    PlayerLoadRoster(&loaded, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    assert(ProgressionLoadFromPath(&loaded, path));
    const Character *restored = &loaded.roster[moved];
    assert(restored->instance_id == target_instance && restored->star_rank == 1);
    assert(restored->level == base_cap + 1 && restored->stats[restored->tier].max_level == base_cap + 1);
    assert(loaded.roster[remaining].star_rank == 0);
    remove(path);
    PlayerUnloadRoster(&loaded);
    PlayerUnloadRoster(&player);
    cJSON_Delete(root);
}

static void TestBattleHeroBuildCarriesStarRank(void) {
    cJSON *root = ProgressionLoadCharacterCatalog();
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    int plain, starred;
    ConsumeTestAdd(&player, catalog, "UNIT_MERRILL", &plain);
    ConsumeTestAdd(&player, catalog, "UNIT_MERRILL", &starred);
    cJSON *unit = cJSON_CreateObject();
    cJSON_AddNumberToObject(unit, BATTLE_UNIT_STAR_RANK_KEY, 12);
    BattleHeroBuild build;
    assert(BattleHeroBuildLoad(&build, unit) && build.star_rank == 12);
    Character *a = &player.roster[plain], *b = &player.roster[starred];
    a->tier = b->tier = a->max_tier;
    a->level = b->level = 1000;
    BattleHeroBuild none = {0};
    assert(BattleHeroBuildApply(a, &none) && BattleHeroBuildApply(b, &build));
    assert(b->level == a->level + HeroStarBonusLevels(12) && b->star_rank == 12);
    assert(CharacterLevelPower(b) > CharacterLevelPower(a));

    cJSON *echoed = BattleReplayUnitJson(b, 0, false, true);
    assert(JsonInt(echoed, BATTLE_UNIT_STAR_RANK_KEY) == 12);
    cJSON *bare = BattleReplayUnitJson(a, 0, false, true);
    assert(!cJSON_GetObjectItemCaseSensitive(bare, BATTLE_UNIT_STAR_RANK_KEY));
    cJSON_ReplaceItemInObjectCaseSensitive(unit, BATTLE_UNIT_STAR_RANK_KEY, cJSON_CreateNumber(40));
    assert(BattleHeroBuildLoad(&build, unit) && build.star_rank == HERO_STAR_RANK_MAX);
    cJSON_Delete(echoed);
    cJSON_Delete(bare);
    cJSON_Delete(unit);
    PlayerUnloadRoster(&player);
    cJSON_Delete(root);
}

static void TestBoardIgnoresClicksBehindGearAndDetails(void) {
    Heroes heroes = {.selected = -1};
    GearViewClose();
    assert(!HeroesBoardInputBlocked(&heroes));
    heroes.selected = 0;
    assert(HeroesBoardInputBlocked(&heroes));
    heroes.selected = -1;
    GearViewOpenInventory();
    assert(HeroesBoardInputBlocked(&heroes));
    GearViewClose();
    gear_view.dialog = GEAR_VIEW_DIALOG_PRESTIGE;
    assert(HeroesBoardInputBlocked(&heroes));
    GearViewClose();
    assert(!HeroesBoardInputBlocked(&heroes));
}

static void TestGearSaveRoundTrip(void) {
    GearTestReset();
    Character roster[2];
    memset(roster, 0, sizeof(roster));
    roster[0].instance_id = 41;
    roster[1].instance_id = 42;
    Player saved = {.roster = roster, .roster_count = 2};
    int item = GearDefIndex("red_iron_maul");
    int worn = GearDefIndex("fadesbane");
    saved.gear.counts[item] = 3;
    roster[1].gear.defs[2] = (short)(worn + 1);
    roster[1].gear.prestige_unlocked = true;

    cJSON *json = ProgressionSaveGear(&saved);
    assert(json);
    memset(roster, 0, sizeof(roster));
    roster[0].instance_id = 41;
    roster[1].instance_id = 42;
    saved.gear.counts[item] = 0;
    ProgressionLoadGear(json, &saved);
    assert(saved.gear.counts[item] == 3);
    assert(GearInSlot(&roster[1], 2) == GearDefAt(worn) && roster[1].gear.prestige_unlocked);
    assert(!GearHasEquipped(&roster[0]));
    cJSON_Delete(json);

    ProgressionLoadGear(NULL, &saved);
    assert(saved.gear.counts[item] == 0 && !GearHasEquipped(&roster[1]));
}

static void TestNexusGameChangerBoostsMatchingUnitsOnBothSides(void) {
    Player player = {0};
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    BattleRoster enemy = {0};
    BattleRosterLoad(&enemy, "data/campaign_rosters.json", HOD_CACHE "characters.json", "PVE_MAP_01", 1);
    SimUnit *base = (SimUnit *)calloc(SIM_UNIT_COUNT, sizeof(*base));
    SimUnit *boosted = (SimUnit *)calloc(SIM_UNIT_COUNT, sizeof(*boosted));
    assert(base != NULL && boosted != NULL);
    BattleSimPreview(base, &player, &enemy);

    int matched = -1;
    for (int i = 0; i < SIM_UNIT_COUNT && matched < 0; i++)
        if (base[i].present && base[i].ch->group_count > 0) matched = i;
    assert(matched >= 0);
    BattleGameChanger changer = {.effect_count = 1};
    changer.effects[0] = (BattleChangerEffect){.group_count = 1, .health_pct = 150, .power_pct = 100};
    StrCopy(changer.effects[0].groups[0], sizeof(changer.effects[0].groups[0]), base[matched].ch->groups[0]);
    enemy.game_changer = &changer;
    BattleSimPreview(boosted, &player, &enemy);

    bool matched_side[2] = {false, false};
    for (int i = 0; i < SIM_UNIT_COUNT; i++) {
        if (!base[i].present) continue;
        bool matches = SimPassiveHasGroup(base[i].ch, changer.effects[0].groups[0]);
        assert(boosted[i].game_changer_applied == matches);
        int health = matches ? (int)lroundf(base[i].max_health * 2.5f) : base[i].max_health;
        int power = matches ? base[i].power * 2 : base[i].power;
        assert(boosted[i].max_health == health);
        assert(boosted[i].health == health);
        assert(boosted[i].power == power);
        assert(boosted[i].start_power == power);
        if (matches) matched_side[base[i].side] = true;
    }
    assert(matched_side[0] || matched_side[1]);
    free(base);
    free(boosted);
}

static void TestNexusGameChangerNarrowsByFactionAndUnit(void) {
    Character character;
    Ability ability;
    TestCharacter(&character, &ability, "changer_target", "ABILITY_DAMAGE_ONE", TARGET_ONE, 100, 1000);
    character.faction = FACTION_WHITE;
    BattleChangerEffect faction = {.faction_mask = SimFactionMask(FACTION_WHITE)};
    BattleChangerEffect other_faction = {.faction_mask = SimFactionMask(FACTION_RED)};
    assert(SimChangerEffectMatches(&faction, &character));
    assert(!SimChangerEffectMatches(&other_faction, &character));
    character.giant = true;
    assert(!SimChangerEffectMatches(&faction, &character));
    character.giant = false;
    BattleChangerEffect wrong_unit = {.unit_count = 1};
    StrCopy(wrong_unit.units[0], sizeof(wrong_unit.units[0]), "UNIT_SOMEONE_ELSE");
    assert(!SimChangerEffectMatches(&wrong_unit, &character));
    BattleChangerEffect same_unit = {.unit_count = 1};
    StrCopy(same_unit.units[0], sizeof(same_unit.units[0]), character.id);
    assert(SimChangerEffectMatches(&same_unit, &character));
}

static void TestNexusGameChangerTableAffectsRealRosters(void) {
    Nexus *nexus = (Nexus *)calloc(1, sizeof(*nexus));
    assert(nexus != NULL);
    cJSON *table = JsonLoadFile(NEXUS_GAME_CHANGERS_PATH);
    assert(cJSON_IsArray(table));
    cJSON *maps = JsonLoadFile("data/nexus_maps.json");
    assert(cJSON_IsArray(maps));
    int event_index = 0;
    cJSON *map = NULL;
    cJSON_ArrayForEach(map, maps) {
        StrCopy(nexus->events[event_index].id, sizeof(nexus->events[0].id), JsonStr(map, "id"));
        event_index++;
    }
    nexus->event_count = event_index;
    if (loc.count == 0) LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
    NexusGameChangersLoad(nexus, NEXUS_GAME_CHANGERS_PATH);
    int loaded = 0;
    for (int event = 0; event < nexus->event_count; event++) {
        const BattleGameChanger *changer = NexusEventGameChanger(nexus, event);
        if (!changer) continue;
        loaded++;
        assert(changer->text_key[0] != '\0' && NexusGameChangerText(changer)[0] != '\0');
        for (int e = 0; e < changer->effect_count; e++)
            assert(changer->effects[e].health_pct > 0 || changer->effects[e].power_pct > 0);
    }
    assert(loaded == cJSON_GetArraySize(table));
    cJSON_Delete(maps);
    cJSON_Delete(table);
    free(nexus);
}

static void TestPvpEventLeaderboardMatchesRank(void) {
    static PvpRankEntry entries[PVP_BOT_CAPACITY + 1];
    const int cycle = 7, elapsed = 100000;
    const int banners[] = {0, 320, 1500, 100000};
    for (size_t i = 0; i < sizeof(banners) / sizeof(banners[0]); i++) {
        int count = PvpEventLeaderboardBuild(entries, banners[i], cycle, elapsed);
        assert(count == PvpTableEnsure()->bot_count + 1);
        assert(PvpLeaderboardRank(entries, count) == PvpEventRankAt(banners[i], cycle, elapsed));
        for (int row = 1; row < count; row++) assert(entries[row - 1].trophies >= entries[row].trophies);
    }
}

static void TestPvpOpponentsAreDeterministic(void) {
    for (unsigned seed = 1; seed < 40; seed++) {
        PvpOpponent a = PvpOpponentGenerate(18, 400, 20000, seed);
        PvpOpponent b = PvpOpponentGenerate(18, 400, 20000, seed);
        assert(memcmp(&a, &b, sizeof(a)) == 0);
    }
    PvpOpponent first = PvpOpponentGenerate(18, 400, 20000, 1);
    bool varied = false;
    for (unsigned seed = 2; seed < 40; seed++) {
        PvpOpponent other = PvpOpponentGenerate(18, 400, 20000, seed);
        varied = varied || other.bot != first.bot || other.squad != first.squad;
    }
    assert(varied);
}

static double PvpTestMeanSquadStrength(int level, int trophies) {
    const PvpTable *table = PvpTableEnsure();
    double total = 0.0;
    for (unsigned seed = 1; seed <= 200; seed++)
        total += table->squads[PvpOpponentGenerate(level, trophies, 20000, seed).squad].strength;
    return total / 200.0;
}

static void PvpTestListRanksWeakestFirst(const PvpSquadList *list) {
    const PvpTable *table = PvpTableEnsure();
    bool ranked[PVP_SQUAD_CAPACITY] = {0};
    for (int rank = 0; rank < list->count; rank++) {
        int squad = list->squads[rank];
        assert(squad >= 0 && squad < table->squad_count && !ranked[squad]);
        ranked[squad] = true;
        if (rank == 0) continue;
        int weaker = list->squads[rank - 1];
        bool elite = table->squads[squad].elite, after_elite = table->squads[weaker].elite;
        assert(elite || !after_elite);
        if (elite != after_elite) continue;
        int gap = table->squads[squad].strength - table->squads[weaker].strength;
        assert(gap > 0 || (gap == 0 && squad > weaker));
    }
}

static void TestPvpSquadsRankFromWeakestToStrongest(void) {
    const PvpTable *table = PvpTableEnsure();
    PvpTestListRanksWeakestFirst(&table->ladder);
    assert(table->squads[table->ladder.squads[table->ladder.count - 1]].elite);
    assert(!table->squads[table->ladder.squads[0]].elite);
    assert(PvpBotStrengthRank(0) == 0);
    assert(PvpBotStrengthRank(table->bot_count - 1) == table->ladder.count - 1);
}

static void TestPvpLadderLeavesEventOnlySquadsToTheEvents(void) {
    const PvpTable *table = PvpTableEnsure();
    int events_only = 0;
    for (int squad = 0; squad < table->squad_count; squad++) events_only += table->squads[squad].events_only;
    assert(events_only > 0 && table->ladder.count + events_only == table->squad_count);
    for (int rank = 0; rank < table->ladder.count; rank++)
        assert(!table->squads[table->ladder.squads[rank]].events_only);
    for (int squad = 0; squad < table->ladder.count; squad++) assert(!table->squads[squad].events_only);
    for (unsigned seed = 1; seed <= 200; seed++)
        assert(!table->squads[PvpOpponentGenerate(30, (int)seed * 30, 20000, seed).squad].events_only);
}

static void TestPvpOpponentsGrowStrongerUpTheLadder(void) {
    double previous = -1.0;
    int trophies[] = {0, 500, 1500, 3000, 6000};
    for (int i = 0; i < 5; i++) {
        double strength = PvpTestMeanSquadStrength(30, trophies[i]);
        assert(strength > previous);
        previous = strength;
    }
    for (unsigned seed = 1; seed <= 40; seed++)
        assert(PvpOpponentGenerate(1, 1500, 20000, seed).squad == PvpOpponentGenerate(100, 1500, 20000, seed).squad);
    PvpOpponent o = PvpOpponentGenerate(1, 0, 20000, 7);
    assert(o.level >= 1 && o.level <= 3 && o.rune_count == 0);
    PvpOpponent veteran = PvpOpponentGenerate(100, 3000, 20000, 7);
    assert(veteran.level <= PVP_LOCAL_MAX_LEVEL && veteran.rune_count > 0 && veteran.rune_count <= RUNE_SLOT_COUNT);
}

static void TestPvpBotRunesComeWithTheSquadNotTheViewersLevel(void) {
    for (unsigned seed = 1; seed <= 40; seed++) {
        PvpOpponent novice = PvpOpponentGenerate(1, 3000, 20000, seed);
        PvpOpponent veteran = PvpOpponentGenerate(100, 3000, 20000, seed);
        assert(novice.squad == veteran.squad && novice.rune_count == veteran.rune_count);
        assert(!memcmp(novice.rune_defs, veteran.rune_defs, sizeof(novice.rune_defs)));
    }
}

static bool TestRosterWearsGear(const BattleRoster *roster) {
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++)
        if (roster->present[slot] && GearHasEquipped(&roster->chars[slot])) return true;
    return false;
}

static void TestPvpTopBotFieldsMaxedHeroesInMythicGear(void) {
    static BattleRoster roster;
    const PvpTable *table = PvpTableEnsure();
    for (unsigned seed = 1; seed <= 12; seed++) {
        PvpOpponent o = PvpOpponentFromBot(table->bot_count - 1, 10, 0, 20000, seed);
        PvpOpponentRoster(&roster, &o);
        assert(o.rune_count == RUNE_SLOT_COUNT);
        for (int i = 0; i < RUNE_NORMAL_SLOT_COUNT; i++) assert(RuneDefAt(o.rune_defs[i])->rarity == RARITY_MYTHIC);
        assert(RuneDefAt(o.rune_defs[RUNE_PRESTIGE_SLOT])->rarity == RUNE_PRESTIGE_RARITY);
        for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
            const Character *ch = &roster.chars[slot];
            assert(roster.present[slot] && ch->ascended && ch->rarity >= RARITY_EPIC);
            assert(GearSlotCount(ch) == GEAR_SLOT_CAPACITY);
            for (int g = 0; g < GearSlotCount(ch); g++) assert(GearInSlot(ch, g)->rarity == RARITY_MYTHIC);
        }
        PvpOpponent newcomer = PvpOpponentFromBot(0, 10, 0, 20000, seed);
        PvpOpponentRoster(&roster, &newcomer);
        assert(newcomer.rune_count == 0 && !TestRosterWearsGear(&roster));
    }
}

static bool TestRectInside(Rectangle inner, Rectangle outer) {
    const float slack = 0.01f;
    return inner.x >= outer.x - slack && inner.y >= outer.y - slack &&
           inner.x + inner.width <= outer.x + outer.width + slack &&
           inner.y + inner.height <= outer.y + outer.height + slack;
}

static void TestMergeStarsStayInsideTheArtClearOfTheOriginalStarsAndTheBadge(void) {
    const Rectangle cell = {100.0f, 50.0f, 128.0f, 128.0f};
    Rectangle portrait = RosterCardPortrait(cell);
    float unit = portrait.width / PORTRAIT_SIZE;
    float side_gap = HERO_STAR_PORTRAIT_SIDE_GAP * unit;
    float row_top = PORTRAIT_ART_TOP + HERO_STAR_PORTRAIT_TOP_GAP - HERO_STAR_PORTRAIT_CLEAR_ABOVE_TIP;
    float painted_top = PORTRAIT_PAINTED_STAR_ZONES[PORTRAIT_PAINTED_MAX_STARS].top;
    Rectangle clear_art = {
        portrait.x + PORTRAIT_ART_LEFT * unit + side_gap,
        portrait.y + row_top * unit,
        (PORTRAIT_ART_RIGHT - PORTRAIT_ART_LEFT) * unit - side_gap * 2.0f,
        (painted_top - row_top) * unit,
    };
    RosterCardState free_card = {0}, squad_card = {.in_squad = true}, away_card = {.away = true};
    Rectangle badge = RosterCardCornerBadge(cell);
    for (int rank = 1; rank <= HERO_STAR_RANK_MAX; rank++) {
        Rectangle free_row = HeroStarsPortraitRow(rank, portrait, RosterCardStarsLeftLimit(cell, &free_card));
        Rectangle squad_row = HeroStarsPortraitRow(rank, portrait, RosterCardStarsLeftLimit(cell, &squad_card));
        Rectangle away_row = HeroStarsPortraitRow(rank, portrait, RosterCardStarsLeftLimit(cell, &away_card));
        assert(TestRectInside(free_row, clear_art) && TestRectInside(squad_row, clear_art));
        assert(fabsf(free_row.x + free_row.width * 0.5f - (portrait.x + portrait.width * 0.5f)) < 0.01f);
        assert(squad_row.x >= badge.x + badge.width - 0.01f && away_row.x == squad_row.x);
        assert(fabsf(squad_row.height - free_row.height) < 0.01f);
    }
}

static void TestTheGalleryAndRosterSortAndFilterByTheRarityOnTheFrame(void) {
    static GalleryCatalog catalog;
    GalleryCatalogLoad(&catalog, HOD_CACHE "characters.json");
    PlayerGallery gallery = {0};
    int *matches = (int *)MemAlloc((unsigned int)catalog.count * sizeof(int));
    GalleryProgress progress;
    static Player player;
    memset(&player, 0, sizeof(player));
    player.roster = catalog.units;
    player.roster_count = catalog.count;
    static Roster roster;
    memset(&roster, 0, sizeof(roster));

    int legendaries[2];
    for (int original = 0; original < 2; original++) {
        TestShowOriginalRarity(original);
        GallerySelection all = {.category = GALLERY_CATEGORY_ALL};
        GallerySelection legendary = {.category = GALLERY_CATEGORY_RARITY, .rarity = RARITY_LEGENDARY};
        GalleryQuery(&catalog, &gallery, &all, GALLERY_FILTER_NONE, matches, &progress);
        legendaries[original] = GalleryQuery(&catalog, &gallery, &legendary, GALLERY_FILTER_NONE, matches, &progress);
        GalleryTotals totals = GalleryTotalsCompute(&catalog, &gallery);
        assert(totals.rarity_total[RARITY_LEGENDARY - RARITY_COMMON] == legendaries[original]);
        for (int i = 1; i < legendaries[original]; i++)
            assert(GalleryCompareUnits(&catalog.units[matches[i - 1]], &catalog.units[matches[i]]) <= 0);

        roster.filter = ROSTER_FILTER_ALL;
        RosterRefreshOrder(&roster, &player);
        assert(roster.shows_original_rarity == (original != 0) && roster.order_count == catalog.count);
        for (int i = 1; i < roster.order_count; i++)
            assert(
                CharacterShownRarity(&catalog.units[roster.order[i - 1]]) >=
                CharacterShownRarity(&catalog.units[roster.order[i]])
            );
        roster.filter = ROSTER_FILTER_LEGENDARY;
        RosterRefreshOrder(&roster, &player);
        assert(roster.order_count == legendaries[original]);
    }
    TestShowOriginalRarity(false);
    assert(legendaries[1] > legendaries[0]);
    MemFree(matches);
    GalleryCatalogUnload(&catalog);
}

static void TestPanelNamesTheRarityOnTheFrame(void) {
    static const char *const names[] = {
        "", "RARITY_COMMON", "RARITY_UNCOMMON", "RARITY_RARE", "RARITY_EPIC", "RARITY_LEGENDARY"
    };
    static GalleryCatalog catalog;
    static HeroCard card;
    GalleryCatalogLoad(&catalog, HOD_CACHE "characters.json");
    bool checked[RARITY_MYTHIC + 1][RARITY_MYTHIC + 1] = {0};
    int demoted = 0;
    for (int i = 0; i < catalog.count; i++) {
        const Character *unit = &catalog.units[i];
        Rarity framed = PortraitFrame(PortraitRarityOf(unit));
        if (framed > RARITY_LEGENDARY || checked[unit->original_rarity][framed]) continue;
        checked[unit->original_rarity][framed] = true;
        demoted += framed < unit->original_rarity;

        memset(&card, 0, sizeof(card));
        HeroCardBuild(&card, unit);
        assert(!strcmp(HeroRarityName(card.ch), LocGet(names[framed])));

        Store store = {.reveal_index = 0, .result_count = 1, .result_roster_indices = {0}};
        Heroes heroes = {.cards = &card, .card_count = 1};
        assert(StoreCurrentReveal(&store, &heroes).rarity == framed);
    }
    assert(demoted > 0);
    GalleryCatalogUnload(&catalog);
}

static void TestAscendedHeroesShowAsMythic(void) {
    Character plain = {.rarity = RARITY_LEGENDARY, .original_rarity = RARITY_LEGENDARY};
    assert(CharacterShownRarity(&plain) == RARITY_LEGENDARY);
    GearApplyAscension(&plain);
    assert(CharacterShownRarity(&plain) == RARITY_MYTHIC && plain.original_rarity == RARITY_LEGENDARY);

    static BattleRoster roster;
    static HeroCard card;
    PvpOpponent top = PvpOpponentFromBot(PvpTableEnsure()->bot_count - 1, 10, 0, 20000, 3);
    PvpOpponentRoster(&roster, &top);
    HeroCardBuild(&card, &roster.chars[0]);
    assert(!strcmp(HeroRarityName(card.ch), LocGet("HODA_RARITY_MYTHIC")));
}

static void TestPvpBotGearTravelsInTheReplay(void) {
    static BattleRoster roster, loaded;
    PvpOpponent o = PvpOpponentFromBot(PvpTableEnsure()->bot_count - 1, 10, 0, 20000, 5);
    PvpOpponentRoster(&roster, &o);
    cJSON *json = BattleReplayRosterJson(&roster, false);
    assert(!cJSON_GetObjectItemCaseSensitive(json, BATTLE_HERO_BUILDS_FIELD));
    cJSON *catalog_root = BattleReplayCatalogLoad();
    assert(BattleReplayRosterLoad(&loaded, cJSON_GetObjectItemCaseSensitive(catalog_root, "characters"), json, false));
    assert(!loaded.hero_builds && loaded.rune_def_count == roster.rune_def_count);
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        const Character *sent = &roster.chars[slot], *read = &loaded.chars[slot];
        assert(read->ascended == sent->ascended && read->level == sent->level);
        assert(!memcmp(read->gear.defs, sent->gear.defs, sizeof(sent->gear.defs)));
    }
    cJSON_Delete(catalog_root);
    cJSON_Delete(json);
}

static void TestPvpMatchingStaysInTheTrophyWindow(void) {
    const PvpRules *rules = &PvpTableEnsure()->rules;
    for (unsigned seed = 1; seed < 100; seed++) {
        PvpOpponent o = PvpOpponentGenerate(30, 2000, 20000, seed);
        assert(o.trophies >= 2000 - rules->window_below && o.trophies <= 2000 + rules->window_above);
    }
    PvpOpponent past_the_top = PvpOpponentGenerate(30, 900000, 20000, 3);
    assert(past_the_top.bot >= 0 && past_the_top.bot < PvpTableEnsure()->bot_count);
}

typedef struct {
    int win, loss;
} PvpTestOffer;

static bool PvpTestSomeOpponentOffers(PvpTestOffer offer) {
    for (int opponent = 0; opponent <= 4000; opponent++)
        if (PvpTrophyGain(2000, opponent) == offer.win && PvpTrophyLoss(2000, opponent) == offer.loss) return true;
    return false;
}

static void TestPvpTrophyStakesMatchOffersFilmedInTheOriginal(void) {
    const PvpTestOffer filmed_below_1900_trophies[] = {
        {28, 11}, {23, 16}, {10, 29}, {26, 13}, {11, 28}, {13, 26}, {22, 17}, {7, 32}, {2, 37}
    };
    for (int i = 0; i < (int)(sizeof(filmed_below_1900_trophies) / sizeof(filmed_below_1900_trophies[0])); i++)
        assert(PvpTestSomeOpponentOffers(filmed_below_1900_trophies[i]));
}

static void TestPvpTrophyStakesDependOnlyOnTheTrophyGap(void) {
    const struct {
        int gap, win, loss;
    } stakes[] = {{-1000, 1, 39}, {-400, 3, 36}, {-200, 9, 30}, {0, 20, 20}, {200, 30, 9}, {400, 36, 3}, {1000, 39, 1}};
    for (int i = 0; i < (int)(sizeof(stakes) / sizeof(stakes[0])); i++) {
        for (int trophies = 1000; trophies <= 7000; trophies += 1500) {
            assert(PvpTrophyGain(trophies, trophies + stakes[i].gap) == stakes[i].win);
            assert(PvpTrophyLoss(trophies, trophies + stakes[i].gap) == stakes[i].loss);
        }
    }
}

static void TestPvpTrophyBounds(void) {
    const PvpRules *rules = &PvpTableEnsure()->rules;
    assert(PvpTrophyGain(0, 1000000) == rules->pot && PvpTrophyLoss(0, 1000000) == rules->min_loss);
    assert(PvpTrophyGain(1000000, 0) == rules->min_gain && PvpTrophyLoss(1000000, 0) == rules->pot);
    assert(rules->min_gain > 0 && rules->min_loss > 0);

    PlayerPvp pvp = {.trophies = 3};
    PvpOpponent o = PvpOpponentGenerate(10, 3, 20000, 5);
    PlayerPvpBattle lost = PvpRecordAttack(&pvp, &o, false, 1000);
    assert(pvp.trophies == 0 && lost.trophy_delta == -3 && pvp.losses == 1);
    PlayerPvpBattle won = PvpRecordAttack(&pvp, &o, true, 2000);
    assert(pvp.trophies == o.gain && won.trophy_delta == o.gain);
    assert(pvp.best_trophies == o.gain && pvp.win_streak == 1);
    assert(pvp.history_count == 2 && pvp.history[0].at == 2000 && pvp.history[1].at == 1000);
    PvpRecordAttack(&pvp, &o, false, 3000);
    assert(pvp.best_trophies == o.gain && pvp.win_streak == 0);
    assert(PvpGoldReward(&o, true) > PvpGoldReward(&o, false));
}

static void TestPvpAHeldBotDefenceAlwaysPaysATrophy(void) {
    const PvpRules *rules = &PvpTableEnsure()->rules;
    const int defender = 7070;
    for (int bot = 0; bot <= defender; bot += 70) {
        int half_the_bots_loss = PvpTrophyLoss(bot, defender) * rules->defense_loss_share_pct / 100;
        int won = PvpBotDefenseTrophies(bot, defender, false);
        assert(won > 0);
        assert(half_the_bots_loss > 0 ? won == half_the_bots_loss : won == rules->min_loss);
    }
    assert(PvpBotDefenseTrophies(defender, defender, false) == rules->pot * rules->defense_loss_share_pct / 200);
}

static void TestPvpNextsResetDaily(void) {
    PlayerPvp pvp = {0};
    long long day = 20000 * NEXUS_SECONDS_PER_DAY;
    int limit = PvpNextsRemaining(&pvp, day);
    assert(limit > 0);
    for (int i = 0; i < limit; i++) assert(PvpSpendNext(&pvp, day + i));
    assert(PvpNextsRemaining(&pvp, day) == 0 && !PvpSpendNext(&pvp, day));
    assert(PvpNextsRemaining(&pvp, day + NEXUS_SECONDS_PER_DAY) == limit);
    assert(PvpSpendNext(&pvp, day + NEXUS_SECONDS_PER_DAY));
    assert(PvpNextsRemaining(&pvp, day + NEXUS_SECONDS_PER_DAY) == limit - 1);
}

typedef struct {
    Character heroes[2];
    Ability abilities[2];
} TestDefenders;

static void TestDefenderSquads(Player *player, TestDefenders *defenders, int strong_squad) {
    memset(player, 0, sizeof(*player));
    TestCharacter(&defenders->heroes[0], &defenders->abilities[0], "UNIT_A", "ABILITY_DAMAGE", TARGET_ONE, 1, 1);
    TestCharacter(
        &defenders->heroes[1], &defenders->abilities[1], "UNIT_B", "ABILITY_DAMAGE", TARGET_ALL, 1000000, 100000000
    );
    player->roster = defenders->heroes;
    player->roster_count = 2;
    player->level = 10;
    for (int q = 0; q < PLAYER_MAX_SQUADS; q++)
        for (int s = 0; s < SQUAD_SLOT_COUNT; s++) player->squads[q][s] = -1;
    player->squads[0][0] = strong_squad == 0;
    player->squads[1][0] = strong_squad == 1;
    player->current_squad = 1;
}

static void TestPvpDefenseLogWaitsForFirstBattleAndCapsAttacks(void) {
    const PvpRules *rules = &PvpTableEnsure()->rules;
    long long now = 20000 * NEXUS_SECONDS_PER_DAY;
    static Player player, copy;
    static TestDefenders defenders, copied;
    TestDefenderSquads(&player, &defenders, 0);
    assert(PvpSimulateDefense(&player, now) == 0 && player.pvp.history_count == 0);

    PlayerPvp *pvp = &player.pvp;
    pvp->trophies = 500;
    PvpOpponent o = PvpOpponentGenerate(10, 500, PvpDay(now), 9);
    PvpRecordAttack(pvp, &o, true, now);
    assert(pvp->defense_checked_at == now);
    assert(PvpSimulateDefense(&player, now + rules->attack_interval_seconds - 1) == 0);
    long long later = now + 100LL * rules->attack_interval_seconds;
    assert(PvpSimulateDefense(&player, later) == rules->max_attacks_per_login);
    assert(pvp->history_count == 1 + rules->max_attacks_per_login);
    assert(pvp->defense_wins + pvp->defense_losses == rules->max_attacks_per_login);
    assert(pvp->history[0].defense && pvp->history[0].at == later);
    assert(PvpSimulateDefense(&player, later) == 0);

    TestDefenderSquads(&copy, &copied, 0);
    copy.pvp.trophies = 500;
    PvpRecordAttack(&copy.pvp, &o, true, now);
    PvpSimulateDefense(&copy, later);
    assert(memcmp(&copy.pvp, pvp, sizeof(copy.pvp)) == 0);
}

static void TestPvpTheSecondSquadDefendsTheProvingGrounds(void) {
    const PvpRules *rules = &PvpTableEnsure()->rules;
    long long now = 20000 * NEXUS_SECONDS_PER_DAY;
    long long later = now + 100LL * rules->attack_interval_seconds;
    static Player player;
    static TestDefenders defenders;
    struct {
        int strong_squad;
        bool second_squad_empty;
        bool held;
    } cases[] = {
        {PVP_LADDER_DEFENSE_SQUAD, false, true},
        {PVP_EVENT_DEFENSE_SQUAD, false, false},
        {PVP_EVENT_DEFENSE_SQUAD, true, true},
    };
    for (int c = 0; c < (int)(sizeof(cases) / sizeof(cases[0])); c++) {
        TestDefenderSquads(&player, &defenders, cases[c].strong_squad);
        if (cases[c].second_squad_empty) player.squads[PVP_LADDER_DEFENSE_SQUAD][0] = -1;
        player.pvp.trophies = 500;
        PvpOpponent o = PvpOpponentGenerate(10, 500, PvpDay(now), 9);
        PvpRecordAttack(&player.pvp, &o, true, now);
        int trophies = player.pvp.trophies;
        assert(PvpSimulateDefense(&player, later) == rules->max_attacks_per_login);
        bool held = cases[c].held;
        assert(player.pvp.defense_wins == (held ? rules->max_attacks_per_login : 0));
        const PlayerPvpBattle *first = &player.pvp.history[rules->max_attacks_per_login - 1];
        assert(first->won == held);
        assert(first->trophy_delta == PvpBotDefenseTrophies(first->opponent_trophies, trophies, !held));
        assert(held ? first->trophy_delta >= 0 : first->trophy_delta < 0);
    }
}

static void TestPvpTheFirstSquadStandsInForAnEmptySecondSquad(void) {
    static Player player;
    static TestDefenders defenders;
    TestDefenderSquads(&player, &defenders, PVP_LADDER_DEFENSE_SQUAD);
    assert(PvpLadderDefenseSquad(&player) == PVP_LADDER_DEFENSE_SQUAD);
    player.squads[PVP_LADDER_DEFENSE_SQUAD][0] = -1;
    assert(PvpLadderDefenseSquad(&player) == PVP_EVENT_DEFENSE_SQUAD);
}

static void TestPvpRevengeRebuildsTheSameOpponent(void) {
    PvpOpponent o = PvpOpponentGenerate(40, 800, 20000, 11);
    PlayerPvpBattle battle = {
        .bot = o.bot,
        .squad = o.squad,
        .level = o.level,
        .opponent_trophies = o.trophies,
        .seed = o.seed,
        .defense = true,
    };
    assert(PvpCanRevenge(&battle));
    PvpOpponent rebuilt = PvpOpponentFromBattle(&battle, 800);
    assert(memcmp(&rebuilt, &o, sizeof(o)) == 0);
    battle.revenged = true;
    assert(!PvpCanRevenge(&battle));
    battle.revenged = false;
    battle.won = true;
    assert(PvpCanRevenge(&battle) && !PvpRevengesAPlayer(&battle));
    StrCopy(battle.opponent_id, sizeof(battle.opponent_id), "attacker");
    assert(!PvpCanRevenge(&battle) && PvpRevengesAPlayer(&battle));
    battle.defense = false;
    assert(!PvpRevengesAPlayer(&battle));
}

static void TestPvpTheSamePlayerCanBeAttackedOncePerDay(void) {
    PlayerPvp pvp = {0};
    long long now = 20000 * NEXUS_SECONDS_PER_DAY;
    PvpOpponent rival = PvpOpponentFromDuel("rival", "Rival", 10, 900, 0, 3);
    PlayerPvpBattle attack = PvpRecordAttack(&pvp, &rival, true, now);
    assert(!strcmp(attack.opponent_id, "rival") && !strcmp(attack.opponent, "Rival") && !attack.event);
    assert(PvpAttackCooldownLeft(&pvp, "rival", now + 60) == PVP_REPEAT_ATTACK_SECONDS - 60);
    assert(PvpAttackCooldownLeft(&pvp, "rival", now + PVP_REPEAT_ATTACK_SECONDS) == 0);
    assert(PvpAttackCooldownLeft(&pvp, "someone else", now) == 0);
    PlayerPvpBattle event = PvpRecordEventAttack(&pvp, &rival, true, now + 10);
    assert(event.event && !strcmp(event.opponent_id, "rival") && event.banners > 0);
    assert(pvp.attacked_count == 1 && pvp.attacked[0].at == now + 10);

    for (int i = 0; i < PVP_ATTACKED_CAPACITY + 2; i++) PvpNoteAttack(&pvp, TextFormat("player-%d", i), now + 20 + i);
    assert(pvp.attacked_count == PVP_ATTACKED_CAPACITY);
    assert(PvpAttackCooldownLeft(&pvp, "rival", now + 100) == 0);
    assert(PvpAttackCooldownLeft(&pvp, TextFormat("player-%d", PVP_ATTACKED_CAPACITY + 1), now + 100) > 0);
    PvpNoteAttack(&pvp, "late", now + PVP_REPEAT_ATTACK_SECONDS + 100);
    assert(pvp.attacked_count == 1 && !strcmp(pvp.attacked[0].id, "late"));
}

static void TestPvpCooldownMessageNamesTheTimeLeft(void) {
    char hours[GOALS_TEXT_SIZE], expected[GOALS_TEXT_SIZE], message[GOALS_TEXT_SIZE];
    StrReplaceToken(hours, sizeof(hours), LocGet("HOURS"), "[number]", "5");
    StrReplaceToken(expected, sizeof(expected), LocGet("LEADERBOARD_DOUBLE_TAP_MESSAGE"), "{0}", hours);
    GoalsCooldownMessage(message, sizeof(message), "LEADERBOARD_DOUBLE_TAP_MESSAGE", 5 * GOALS_HOUR + 10);
    assert(!strcmp(message, expected) && strstr(message, "{0}") == NULL);
    char minute[GOALS_TEXT_SIZE], span[GOALS_TEXT_SIZE];
    StrReplaceToken(minute, sizeof(minute), LocGet("MINUTE"), "[number]", "1");
    GoalsTimeSpanText(span, sizeof(span), GOALS_MINUTE + 59);
    assert(!strcmp(span, minute));
}

static void TestPvpEveryPooledSquadFights(void) {
    static Player player;
    static BattleRoster roster;
    static BattleSim sim;
    memset(&player, 0, sizeof(player));
    Character ch = {0};
    Ability ability = {0};
    TestCharacter(&ch, &ability, "UNIT_A", "ABILITY_DAMAGE", TARGET_ONE, 50, 500);
    player.roster = &ch;
    player.roster_count = 1;
    for (int q = 0; q < PLAYER_MAX_SQUADS; q++)
        for (int s = 0; s < SQUAD_SLOT_COUNT; s++) player.squads[q][s] = -1;
    player.squads[0][0] = 0;
    const PvpTable *table = PvpTableEnsure();
    int stride = table->squad_count / 12;
    for (int squad = 0; squad < table->squad_count; squad += stride) {
        PvpOpponent o = {.squad = squad, .level = 50, .seed = 3};
        PvpOpponentDerive(&o, 0);
        PvpOpponentRoster(&roster, &o);
        for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
            const PvpSquadCell *cell = &table->squads[squad].cells[slot];
            assert(roster.present[slot] == cell->present);
            if (!cell->present) continue;
            assert(roster.chars[slot].giant == (slot == SQUAD_SLOT_LARGE));
            assert(roster.chars[slot].has_tier[roster.chars[slot].tier]);
        }
        BattleSimRun(&sim, &player, &roster, 77);
        assert(sim.rounds >= 1);
    }
}

static void TestNewsFeedLeadsWithAnnouncementsWhileTheyRun(void) {
    static News news;
    static Nexus no_events;
    static Player player;
    memset(&news, 0, sizeof(news));
    memset(&no_events, 0, sizeof(no_events));
    memset(&player, 0, sizeof(player));
    NewsLoadAnnouncements(&news, "tests/no_such_announcements.json");
    assert(news.announcement_count == 0);

    NewsLoadAnnouncements(&news, NEWS_ANNOUNCEMENTS_PATH);
    assert(news.announcement_count >= 1);
    const NewsAnnouncement *first = &news.announcements[0];
    assert(first->starts_at > 0 && first->ends_at > first->starts_at);
    for (int i = 1; i < news.announcement_count; i++) assert(news.announcements[i].starts_at <= first->starts_at);

    NewsCollect(&news, &no_events, &player, first->starts_at);
    assert(news.message_count >= 1 && news.featured_count >= 1 && news.unseen_count >= 1);
    assert(NewsIsAnnouncement(&news.messages[0]));
    assert(NewsMessageText(&news, &news.messages[0]) == &first->text);

    player.news_seen_at = first->starts_at;
    NewsCollect(&news, &no_events, &player, first->starts_at + 1);
    assert(news.message_count >= 1 && news.unseen_count == 0);

    news.announcement_count = 1;
    player.news_seen_at = 0;
    NewsCollect(&news, &no_events, &player, first->starts_at - 1);
    assert(news.message_count == 0 && news.unseen_count == 0);
    NewsCollect(&news, &no_events, &player, first->ends_at);
    assert(news.message_count == 0);
}

static void TestAnnouncementsAndTheEventBuffCapReadInEveryLanguage(void) {
    static const char *const languages[] = {
        "Loc_ENG_US.txt",
        "Loc_FRE_FR.txt",
        "Loc_GER_DE.txt",
        "Loc_ITA_IT.txt",
        "Loc_SPA_XM.txt",
        "Loc_POR_BR.txt",
        "Loc_DUT_NL.txt",
        "Loc_RUS_RU.txt",
        "Loc_JPN_JP.txt",
        "Loc_KOR_KR.txt",
        "Loc_CHS_CN.txt",
        "Loc_CHT_CN.txt",
    };
    static News news;
    memset(&news, 0, sizeof(news));
    NewsLoadAnnouncements(&news, NEWS_ANNOUNCEMENTS_PATH);
    Loc saved = loc;
    PvpTableEnsure();
    StatBudgetEnsure();
    bool shipped = pvp_table.rules.stat_budget, shipped_scaling = stat_budget_table.scale_stats;
    const PvpEvent *event = &pvp_table.events.catalog[0];
    for (int language = 0; language < (int)(sizeof(languages) / sizeof(languages[0])); language++) {
        loc = (Loc){0};
        LocLoad(TextFormat("%s/%s", ORIGINAL_LOCALIZATION_DIR, languages[language]));
        for (int i = 0; i < news.announcement_count; i++) {
            const NewsText *text = &news.announcements[i].text;
            assert(LocGet(text->title)[0] && LocGet(text->subtitle)[0]);
            assert(LocGet(text->summary)[0] && LocGet(text->message)[0]);
        }
        char plain[PVP_EVENT_VIEW_RULE_CAPACITY * 2], capped[PVP_EVENT_VIEW_RULE_CAPACITY * 2];
        char original[PVP_EVENT_VIEW_RULE_CAPACITY * 2];
        pvp_table.rules.stat_budget = false;
        PvpEventViewRuleText(plain, sizeof(plain), event);
        pvp_table.rules.stat_budget = true;
        stat_budget_table.scale_stats = false;
        PvpEventViewRuleText(original, sizeof(original), event);
        stat_budget_table.scale_stats = true;
        PvpEventViewRuleText(capped, sizeof(capped), event);
        assert(!strcmp(plain, NexusGameChangerText(&event->changer)) && !strcmp(original, plain));
        assert(strlen(capped) > strlen(plain));
        assert(strstr(capped, TextFormat("+%d", StatBudgetEnsure()->changer_cap_pct)));
        LocUnload();
    }
    pvp_table.rules.stat_budget = shipped;
    stat_budget_table.scale_stats = shipped_scaling;
    loc = saved;
}

static void TestPvpOpponentsFightUnderTheStatBudgetOnlyWhenTheRuleIsOn(void) {
    PvpTableEnsure();
    bool shipped = pvp_table.rules.stat_budget;
    PvpOpponent opponent = PvpOpponentFromBot(0, 10, 0, 0, 1);
    static BattleRoster roster;

    pvp_table.rules.stat_budget = false;
    PvpOpponentRoster(&roster, &opponent);
    assert(roster.stat_budget == NULL);

    pvp_table.rules.stat_budget = true;
    PvpOpponentRoster(&roster, &opponent);
    assert(roster.stat_budget == StatBudgetEnsure());

    pvp_table.rules.stat_budget = shipped;
}

static void TestPvpOpponentRunesApplyToTheEnemySide(void) {
    int power_rune = -1;
    for (int def = 0; def < RuneCatalogCount() && power_rune < 0; def++)
        if (RuneDefAt(def)->buff == RUNE_BUFF_POWER) power_rune = def;
    assert(power_rune >= 0);
    static Player player;
    static BattleRoster roster;
    static SimUnit plain[SIM_UNIT_COUNT], buffed[SIM_UNIT_COUNT];
    memset(&player, 0, sizeof(player));
    memset(&roster, 0, sizeof(roster));
    for (int q = 0; q < PLAYER_MAX_SQUADS; q++)
        for (int s = 0; s < SQUAD_SLOT_COUNT; s++) player.squads[q][s] = -1;
    Ability ability = {0};
    TestCharacter(&roster.chars[0], &ability, "UNIT_A", "ABILITY_DAMAGE", TARGET_ONE, 100, 500);
    roster.present[0] = true;
    BattleSimPreview(plain, &player, &roster);
    roster.rune_defs[0] = power_rune;
    roster.rune_def_count = 1;
    BattleSimPreview(buffed, &player, &roster);
    int enemy = SQUAD_SLOT_COUNT;
    assert(buffed[enemy].power > plain[enemy].power);
    assert(buffed[enemy].max_health == plain[enemy].max_health);
}

static void TestPvpSaveRoundTrip(void) {
    static Player saved, loaded;
    memset(&saved, 0, sizeof(saved));
    memset(&loaded, 0, sizeof(loaded));
    ProgressionInitializePlayerDefaults(&saved);
    ProgressionInitializePlayerDefaults(&loaded);
    for (int q = 0; q < PLAYER_MAX_SQUADS; q++) {
        for (int s = 0; s < SQUAD_SLOT_COUNT; s++) saved.squads[q][s] = loaded.squads[q][s] = -1;
    }
    PvpOpponent o = PvpOpponentGenerate(5, 0, 20000, 21);
    PvpRecordAttack(&saved.pvp, &o, true, 1700000000);
    saved.pvp.history[0].revenged = true;
    PvpOpponent rival = PvpOpponentFromDuel("rival", "Rival", 10, 900, 0, 3);
    PvpRecordEventAttack(&saved.pvp, &rival, true, 1700000100);
    PlayerPvpBattle defended = {.at = 1700000200, .level = 12, .defense = true, .won = true, .event = true};
    StrCopy(defended.opponent, sizeof(defended.opponent), "Hawke");
    StrCopy(defended.opponent_id, sizeof(defended.opponent_id), "attacker");
    PvpHistoryPush(&saved.pvp, &defended);
    saved.pvp.nexts_used = 2;
    saved.pvp.nexts_day = 20000;
    saved.pvp.event = (PlayerPvpEvent){.cycle = 700, .banners = 90, .milestones_paid = 1, .buffed = true};
    saved.pvp.event_result_count = 1;
    saved.pvp.event_results[0] = (PlayerPvpEventResult){.cycle = 699, .banners = 40, .rank = 12, .gold = 5, .gems = 2};
    const char *path = "/tmp/hod_pvp_save_test.json";
    assert(ProgressionSaveToPath(&saved, path));
    assert(ProgressionLoadFromPath(&loaded, path));
    assert(memcmp(&saved.pvp, &loaded.pvp, sizeof(saved.pvp)) == 0);

    char *text = LoadFileText(path);
    cJSON *root = cJSON_Parse(text);
    UnloadFileText(text);
    cJSON_DeleteItemFromObjectCaseSensitive(root, "pvp");
    cJSON_ReplaceItemInObjectCaseSensitive(root, "version", cJSON_CreateNumber(PROGRESSION_FIRST_PVP_VERSION - 1));
    char *legacy = cJSON_Print(root);
    assert(SaveFileText(path, legacy));
    cJSON_free(legacy);
    cJSON_Delete(root);
    assert(ProgressionLoadFromPath(&loaded, path));
    assert(loaded.pvp.trophies == 0 && loaded.pvp.history_count == 0);

    cJSON *bad_root = NULL;
    assert(ProgressionSaveToPath(&saved, path));
    text = LoadFileText(path);
    bad_root = cJSON_Parse(text);
    UnloadFileText(text);
    cJSON_DeleteItemFromObjectCaseSensitive(bad_root, "pvp");
    char *corrupt = cJSON_Print(bad_root);
    assert(SaveFileText(path, corrupt));
    cJSON_free(corrupt);
    cJSON_Delete(bad_root);
    assert(!ProgressionLoadFromPath(&loaded, path));
    remove(path);

    saved.pvp.history_count = 1;
    saved.pvp.history[0].bot = 1000000;
    PvpHistorySanitize(&saved.pvp);
    assert(saved.pvp.history_count == 0);
}

static void TestPvpLeaderboardRanksThePlayer(void) {
    static PvpRankEntry entries[PVP_BOT_CAPACITY + 1];
    int count = PvpLeaderboardBuild(entries, 1000000, 20000);
    assert(count == PvpTableEnsure()->bot_count + 1);
    assert(PvpLeaderboardRank(entries, count) == 1);
    for (int i = 1; i < count; i++) assert(entries[i - 1].trophies >= entries[i].trophies);
    count = PvpLeaderboardBuild(entries, 0, 20000);
    assert(PvpLeaderboardRank(entries, count) > 1);
}

#define TEST_LADDER_DAY 20000
#define TEST_LADDER_TROPHIES_ABOVE_EVERY_BOT 1000000
#define TEST_LADDER_REPLY                                                                                              \
    "{\"players\":[{\"id\":\"champion\",\"name\":\"Varric\",\"level\":40,\"trophies\":1000000},"                       \
    "{\"id\":\"newcomer\",\"name\":\"Merrill\",\"level\":3,\"trophies\":0}]}"
#define TEST_RIVAL_SQUAD_REPLY                                                                                         \
    "{\"id\":\"champion\",\"name\":\"Varric\",\"level\":40,\"trophies\":1000000,"                                      \
    "\"units\":[{\"slot\":0,\"id\":\"UNIT_VIVIENNE\",\"tier\":\"II\",\"level\":9}],\"runes\":[]}"

static void TestLadderAdopt(PvpLadder *ladder, const char *reply_text) {
    cJSON *reply = cJSON_Parse(reply_text);
    assert(reply);
    PvpLadderAdopt(ladder, reply);
    cJSON_Delete(reply);
}

static void TestPvpLadderRanksRealPlayersAmongTheBots(void) {
    static PvpLadder ladder;
    memset(&ladder, 0, sizeof(ladder));
    TestLadderAdopt(&ladder, TEST_LADDER_REPLY);
    assert(ladder.player_count == 2 && ladder.revision == 1);
    assert(!strcmp(PvpLadderPlayerAt(&ladder, 1)->id, "newcomer") && !PvpLadderPlayerAt(&ladder, 2));

    static PvpRankEntry entries[PVP_LEADERBOARD_CAPACITY];
    int trophies_below_only_the_champion = TEST_LADDER_TROPHIES_ABOVE_EVERY_BOT / 2;
    int count = PvpLadderBuild(&ladder, entries, trophies_below_only_the_champion, TEST_LADDER_DAY);
    assert(count == PvpTableEnsure()->bot_count + 3);
    for (int i = 1; i < count; i++) assert(entries[i - 1].trophies >= entries[i].trophies);
    assert(entries[0].bot == PVP_RANK_RIVAL && !strcmp(PvpLadderEntryName(&ladder, &entries[0]), "Varric"));
    assert(PvpLeaderboardRank(entries, count) == 2);
    assert(!strcmp(PvpLadderEntryName(&ladder, &entries[1]), LocGet("HODA_PVP_YOU")));
    assert(!strcmp(PvpLadderEntryName(&ladder, &entries[2]), PvpTableEnsure()->bots[entries[2].bot].name));
    int newcomer = 0;
    while (entries[newcomer].bot != PVP_RANK_RIVAL || entries[newcomer].rival != 1) newcomer++;
    assert(newcomer > 2 && !strcmp(PvpLadderEntryName(&ladder, &entries[newcomer]), "Merrill"));
}

static void TestPvpLadderWithoutRealPlayersIsTheBotLeaderboard(void) {
    static PvpLadder ladder;
    memset(&ladder, 0, sizeof(ladder));
    static PvpRankEntry merged[PVP_LEADERBOARD_CAPACITY], bots[PVP_BOT_CAPACITY + 1];
    int count = PvpLadderBuild(&ladder, merged, 1200, TEST_LADDER_DAY);
    assert(count == PvpLeaderboardBuild(bots, 1200, TEST_LADDER_DAY));
    for (int i = 0; i < count; i++) assert(merged[i].bot == bots[i].bot && merged[i].trophies == bots[i].trophies);
}

static void TestPvpLadderKeepsOnlyPlayersItCanChallengeUpToItsCapacity(void) {
    char unstorable_id[PVP_DUEL_ID_CAP + 1];
    memset(unstorable_id, 'a', PVP_DUEL_ID_CAP);
    unstorable_id[PVP_DUEL_ID_CAP] = '\0';
    cJSON *reply = cJSON_CreateObject();
    cJSON *players = cJSON_AddArrayToObject(reply, "players");
    const char *ids[] = {unstorable_id, "", "nameless"};
    const char *names[] = {"Fenris", "Anders", ""};
    int surplus = 5;
    for (int i = 0; i < 3 + PVP_LADDER_CAPACITY + surplus; i++) {
        cJSON *player = cJSON_CreateObject();
        cJSON_AddStringToObject(player, "id", i < 3 ? ids[i] : TextFormat("rival-%d", i));
        cJSON_AddStringToObject(player, "name", i < 3 ? names[i] : TextFormat("Rival %d", i));
        cJSON_AddNumberToObject(player, "trophies", 100);
        cJSON_AddItemToArray(players, player);
    }
    static PvpLadder ladder;
    memset(&ladder, 0, sizeof(ladder));
    PvpLadderAdopt(&ladder, reply);
    cJSON_Delete(reply);
    assert(ladder.player_count == PVP_LADDER_CAPACITY && !strcmp(ladder.players[0].id, "rival-3"));

    TestLadderAdopt(&ladder, "{\"players\":[]}");
    assert(ladder.player_count == 0 && ladder.revision == 2);
}

static void TestChallengingALadderRivalWaitsForItsSquad(void) {
    static Game game;
    Game *g = &game;
    memset(g, 0, sizeof(*g));
    GuildInitialize(&g->guild);
    bool backend_was_enabled = backend_state.enabled;
    backend_state.enabled = true;
    static PvpLadder ladder_before;
    ladder_before = pvp_ladder;
    TestLadderAdopt(&pvp_ladder, TEST_LADDER_REPLY);

    g->screen = SCREEN_MISSIONS;
    GameChallengeRival(g, pvp_ladder.player_count);
    assert(!g->pvp_rival_waiting && g->guild.queue_count == 0);
    GameChallengeRival(g, 0);
    GameChallengeRival(g, 1);
    assert(g->pvp_rival_waiting && g->guild.queue_count == 1);
    assert(g->guild.queue[0].kind == GUILD_REQUEST_RIVAL && !strcmp(g->guild.queue[0].route, "pvp/ladder/champion"));
    GamePollRival(g);
    assert(g->pvp_rival_waiting);

    GuildHandleAnswer(&g->guild, GUILD_REQUEST_RIVAL, GUILD_HTTP_NOT_FOUND, NULL);
    GamePollRival(g);
    assert(!g->pvp_rival_waiting && g->screen == SCREEN_MISSIONS && !g->battle_is_pvp);

    GameChallengeRival(g, 0);
    g->screen = SCREEN_HOME;
    cJSON *squad = cJSON_Parse(TEST_RIVAL_SQUAD_REPLY);
    GuildHandleAnswer(&g->guild, GUILD_REQUEST_RIVAL, GUILD_HTTP_OK, squad);
    cJSON_Delete(squad);
    assert(!strcmp(g->guild.duel.id, "champion") && g->guild.duel.unit_count == 1);
    GuildResult told_to_the_guild_screen;
    assert(!GuildTakeResult(&g->guild, &told_to_the_guild_screen));
    GamePollRival(g);
    assert(!g->pvp_rival_waiting && g->screen == SCREEN_HOME && !g->battle_is_pvp);
    assert(GuildTakeRival(&g->guild) == GUILD_RIVAL_NOT_ASKED);

    pvp_ladder = ladder_before;
    backend_state.enabled = backend_was_enabled;
}

static void TestTheLadderIsFetchedOnlyWhenAScreenAsksOnline(void) {
    static Guild guild;
    GuildInitialize(&guild);
    static PvpLadder ladder_before;
    ladder_before = pvp_ladder;
    bool backend_was_enabled = backend_state.enabled;

    backend_state.enabled = false;
    PvpLadderRefresh(&pvp_ladder);
    assert(!PvpLadderTakeRefresh(&pvp_ladder));

    backend_state.enabled = true;
    PvpLadderRefresh(&pvp_ladder);
    assert(PvpLadderTakeRefresh(&pvp_ladder) && !PvpLadderTakeRefresh(&pvp_ladder));
    GuildRequestLadder(&guild);
    GuildRequestLadder(&guild);
    assert(guild.queue_count == 1 && guild.queue[0].kind == GUILD_REQUEST_LADDER);
    assert(!strcmp(guild.queue[0].method, "GET") && !strcmp(guild.queue[0].route, "pvp/ladder"));

    cJSON *reply = cJSON_Parse(TEST_LADDER_REPLY);
    int revision = pvp_ladder.revision;
    GuildHandleAnswer(&guild, GUILD_REQUEST_LADDER, GUILD_HTTP_OK, reply);
    cJSON_Delete(reply);
    assert(pvp_ladder.player_count == 2 && pvp_ladder.revision == revision + 1);
    GuildHandleAnswer(&guild, GUILD_REQUEST_LADDER, GUILD_HTTP_NOT_FOUND, NULL);
    assert(pvp_ladder.player_count == 2 && pvp_ladder.revision == revision + 1);
    GuildResult told_to_the_guild_screen;
    assert(!GuildTakeResult(&guild, &told_to_the_guild_screen));

    pvp_ladder = ladder_before;
    backend_state.enabled = backend_was_enabled;
}

#define TEST_MONDAY_2026_12_07_MIDNIGHT_UTC 1796601600LL
#define TEST_LADDER_FINISHED_WEEK 2969
#define TEST_LADDER_WEEK_REPLY                                                                                         \
    "{\"players\":[],\"weekly\":{\"week\":2970,\"seconds_left\":3600,\"rank\":51,"                                     \
    "\"reward\":{\"week\":2969,\"rank\":250,\"gems\":75},"                                                             \
    "\"finished\":{\"week\":2969,\"rank\":250,\"gems\":75,\"claimed\":false}}}"
#define TEST_LADDER_WEEK_PAID_REPLY                                                                                    \
    "{\"players\":[],\"weekly\":{\"week\":2970,\"seconds_left\":3600,\"rank\":51,"                                     \
    "\"finished\":{\"week\":2969,\"rank\":250,\"gems\":75,\"claimed\":true}}}"
#define TEST_LADDER_WEEK_REWARD_ONLY_REPLY                                                                             \
    "{\"players\":[],\"weekly\":{\"week\":2970,\"seconds_left\":3600,\"rank\":51,"                                     \
    "\"reward\":{\"week\":2969,\"rank\":250,\"gems\":75}}}"

static void TestWeeklyLadderGemsFollowTheOriginalBrackets(void) {
    static const PvpLadderBracket original[] = {
        {1, 50, 150},
        {51, 100, 115},
        {101, 250, 75},
        {251, 500, 55},
        {501, 750, 40},
        {751, 1000, 20},
    };
    const PvpLadderRewards *rewards = &PvpTableEnsure()->ladder_rewards;
    assert(rewards->bracket_count == (int)(sizeof(original) / sizeof(original[0])));
    for (int i = 0; i < rewards->bracket_count; i++) {
        const PvpLadderBracket *bracket = &rewards->brackets[i];
        assert(bracket->first == original[i].first && bracket->last == original[i].last);
        assert(bracket->gems == original[i].gems);
        assert(PvpLadderBracketForRank(bracket->first) == i && PvpLadderBracketForRank(bracket->last) == i);
    }
    int unranked = 0;
    int below_the_table = original[rewards->bracket_count - 1].last + 1;
    assert(PvpLadderBracketForRank(unranked) == PVP_LADDER_NO_BRACKET);
    assert(PvpLadderBracketForRank(below_the_table) == PVP_LADDER_NO_BRACKET);
}

static void TestTheLadderWeekTurnsOnMondayMidnightUTC(void) {
    long long monday = TEST_MONDAY_2026_12_07_MIDNIGHT_UTC;
    long long week = PvpTableEnsure()->ladder_rewards.period_seconds;
    assert(week == 7 * NEXUS_SECONDS_PER_DAY);
    assert(PvpLadderWeekRemaining(monday - 1) == 1);
    assert(PvpLadderWeekRemaining(monday) == week);
    assert(PvpLadderWeekRemaining(monday + week - 1) == 1);
}

static void TestTheLadderReplyBringsTheWeekAndItsUnclaimedReward(void) {
    static PvpLadder ladder;
    memset(&ladder, 0, sizeof(ladder));
    long long now = TEST_MONDAY_2026_12_07_MIDNIGHT_UTC + 100;
    assert(PvpLadderPaidRank(&ladder) == 0 && !PvpLadderRewardWaiting(&ladder, now));
    assert(PvpLadderWeekEndsIn(&ladder, now) == PvpLadderWeekRemaining(now));

    cJSON *reply = cJSON_Parse(TEST_LADDER_WEEK_REPLY);
    assert(reply);
    bool claim_in_flight = false;
    PvpLadderAdoptAt(&ladder, reply, now, claim_in_flight);
    assert(PvpLadderPaidRank(&ladder) == 51 && PvpLadderWeekEndsIn(&ladder, now + 600) == 3000);
    assert(PvpLadderWeekEndsIn(&ladder, now + 3600) == PvpLadderWeekRemaining(now + 3600));
    assert(PvpLadderRewardWaiting(&ladder, now) && ladder.weekly.finished.week == TEST_LADDER_FINISHED_WEEK);
    assert(ladder.weekly.finished.rank == 250 && ladder.weekly.finished.gems == 75);
    long long next_week = now + 3600;
    assert(!PvpLadderRewardWaiting(&ladder, next_week) && !PvpLadderFinishedWeekShown(&ladder, next_week));

    PvpLadderWeekReward taken = PvpLadderTakeReward(&ladder);
    assert(taken.week == TEST_LADDER_FINISHED_WEEK && taken.gems == 75 && !PvpLadderRewardWaiting(&ladder, now));
    assert(PvpLadderFinishedWeekShown(&ladder, now) && ladder.weekly.finished.claimed);
    assert(PvpLadderTakeReward(&ladder).gems == 0);

    claim_in_flight = true;
    PvpLadderAdoptAt(&ladder, reply, now, claim_in_flight);
    assert(!PvpLadderRewardWaiting(&ladder, now) && PvpLadderPaidRank(&ladder) == 51);
    assert(PvpLadderFinishedWeekShown(&ladder, now));
    bool claim_never_reached_the_server = true;
    PvpLadderAdoptAt(&ladder, reply, now, !claim_never_reached_the_server);
    assert(PvpLadderRewardWaiting(&ladder, now));
    cJSON_Delete(reply);

    TestLadderAdopt(&ladder, TEST_LADDER_REPLY);
    assert(PvpLadderPaidRank(&ladder) == 0 && !PvpLadderRewardWaiting(&ladder, now));
    assert(!PvpLadderFinishedWeekShown(&ladder, now));
    assert(PvpLadderWeekEndsIn(&ladder, now) == PvpLadderWeekRemaining(now));
}

static void TestLadderWeekAdoptAt(PvpLadder *ladder, const char *reply_text, long long now) {
    cJSON *reply = cJSON_Parse(reply_text);
    assert(reply);
    bool claim_in_flight = false;
    PvpLadderAdoptAt(ladder, reply, now, claim_in_flight);
    cJSON_Delete(reply);
}

static void TestALadderWeekTheServerPaidStaysListedAsDone(void) {
    static PvpLadder ladder;
    memset(&ladder, 0, sizeof(ladder));
    long long now = TEST_MONDAY_2026_12_07_MIDNIGHT_UTC + 100;
    TestLadderWeekAdoptAt(&ladder, TEST_LADDER_WEEK_PAID_REPLY, now);
    assert(PvpLadderFinishedWeekShown(&ladder, now) && !PvpLadderRewardWaiting(&ladder, now));
    assert(ladder.weekly.finished.rank == 250 && ladder.weekly.finished.gems == 75);
    assert(PvpLadderTakeReward(&ladder).gems == 0);
}

static void TestAnOlderServersUnclaimedRewardStillLists(void) {
    static PvpLadder ladder;
    memset(&ladder, 0, sizeof(ladder));
    long long now = TEST_MONDAY_2026_12_07_MIDNIGHT_UTC + 100;
    TestLadderWeekAdoptAt(&ladder, TEST_LADDER_WEEK_REWARD_ONLY_REPLY, now);
    assert(PvpLadderRewardWaiting(&ladder, now) && ladder.weekly.finished.week == TEST_LADDER_FINISHED_WEEK);
    assert(ladder.weekly.finished.rank == 250 && ladder.weekly.finished.gems == 75);
}

static void TestTheFinishedLadderWeekListsAmongTheEventResults(void) {
    static PvpLadder ladder;
    memset(&ladder, 0, sizeof(ladder));
    long long now = TEST_MONDAY_2026_12_07_MIDNIGHT_UTC + 100;
    TestLadderWeekAdoptAt(&ladder, TEST_LADDER_WEEK_REPLY, now);
    long long week_ended_at = ladder.weekly.ends_at - PvpTableEnsure()->ladder_rewards.period_seconds;
    long long ended_after_the_week = PvpEventCycle(week_ended_at);
    long long ended_before_the_week = ended_after_the_week - 1;
    static PlayerPvp pvp;
    memset(&pvp, 0, sizeof(pvp));
    pvp.event_results[pvp.event_result_count++] = (PlayerPvpEventResult){.cycle = ended_after_the_week, .rank = 3};
    pvp.event_results[pvp.event_result_count++] = (PlayerPvpEventResult){.cycle = ended_before_the_week, .rank = 3};
    pvp.event_results[pvp.event_result_count++] =
        (PlayerPvpEventResult){.cycle = ended_after_the_week, .rank = 3, .claimed = true};
    PvpEventSortResults(&pvp);
    int after_the_newer_unclaimed_event = 1;
    assert(PvpLadderWeekListSlot(&ladder, &pvp) == after_the_newer_unclaimed_event);

    PvpLadderTakeReward(&ladder);
    int after_every_unclaimed_and_the_newer_claimed_event = 3;
    assert(PvpLadderWeekListSlot(&ladder, &pvp) == after_every_unclaimed_and_the_newer_claimed_event);
    pvp.event_results[2].cycle = ended_before_the_week;
    int after_every_unclaimed_event = 2;
    assert(PvpLadderWeekListSlot(&ladder, &pvp) == after_every_unclaimed_event);
}

static void TestTheLadderWeekIsAskedForOnlineAndAgainWhenItTurns(void) {
    static PvpLadder ladder;
    memset(&ladder, 0, sizeof(ladder));
    long long now = TEST_MONDAY_2026_12_07_MIDNIGHT_UTC + 100;
    assert(PvpLadderTakeWeekCheck(&ladder, now));
    assert(!PvpLadderTakeWeekCheck(&ladder, now + 1));
    assert(PvpLadderTakeWeekCheck(&ladder, now + PVP_LADDER_WEEK_CHECK_RETRY_SECONDS));

    TestLadderWeekAdoptAt(&ladder, TEST_LADDER_WEEK_REPLY, now);
    long long week_turns = ladder.weekly.ends_at;
    assert(!PvpLadderTakeWeekCheck(&ladder, week_turns - 1));
    assert(PvpLadderTakeWeekCheck(&ladder, week_turns));
}

static void TestClaimingALadderWeekPaysItsGemsOnce(void) {
    static Player player;
    memset(&player, 0, sizeof(player));
    ProgressionInitializePlayerDefaults(&player);
    static PvpLadder ladder;
    memset(&ladder, 0, sizeof(ladder));
    cJSON *reply = cJSON_Parse(TEST_LADDER_WEEK_REPLY);
    assert(reply);
    PvpLadderAdoptAt(&ladder, reply, TEST_MONDAY_2026_12_07_MIDNIGHT_UTC, false);
    cJSON_Delete(reply);

    char previous[32] = {0};
    const char *old_no_save = getenv("HOD_NO_SAVE");
    if (old_no_save) StrCopy(previous, sizeof(previous), old_no_save);
    setenv("HOD_NO_SAVE", "1", 1);
    int gems = player.gems;
    assert(PvpLadderClaimWeek(&player, &ladder) && player.gems == gems + 75);
    assert(!PvpLadderClaimWeek(&player, &ladder) && player.gems == gems + 75);
    if (old_no_save)
        setenv("HOD_NO_SAVE", previous, 1);
    else
        unsetenv("HOD_NO_SAVE");

    cJSON *action = PvpLadderClaimAction(TEST_LADDER_FINISHED_WEEK);
    assert(!strcmp(JsonStr(action, "action"), "pvp_ladder_claim"));
    assert(JsonInt(action, "week") == TEST_LADDER_FINISHED_WEEK);
    cJSON_Delete(action);
}

#define TEST_EVENT_LADDER_CYCLE 7000
#define TEST_EVENT_LADDER_BANNERS 500
#define TEST_EVENT_LADDER_REPLY                                                                                        \
    "{\"cycle\":7000,\"players\":[{\"id\":\"leader\",\"name\":\"Varric\",\"banners\":1000000},"                        \
    "{\"id\":\"level\",\"name\":\"Isabela\",\"banners\":500},"                                                         \
    "{\"id\":\"trailing\",\"name\":\"Merrill\",\"banners\":1}],"                                                       \
    "\"results\":[{\"cycle\":6999,\"rank\":4},{\"cycle\":6997,\"rank\":9},{\"cycle\":6990,\"rank\":0}]}"

static void TestEventLadderAdopt(PvpEventLadder *ladder, const char *reply_text) {
    cJSON *reply = cJSON_Parse(reply_text);
    assert(reply);
    PvpEventLadderAdopt(ladder, reply);
    cJSON_Delete(reply);
}

static void TestPvpEventLadderRanksRealPlayersAmongTheBots(void) {
    static PvpEventLadder ladder_before;
    ladder_before = pvp_event_ladder;
    memset(&pvp_event_ladder, 0, sizeof(pvp_event_ladder));
    long long cycle = TEST_EVENT_LADDER_CYCLE, elapsed = PvpTableEnsure()->events.duration_seconds / 2;
    int banners = TEST_EVENT_LADDER_BANNERS;
    int against_bots = PvpEventRankAt(banners, cycle, elapsed);
    int next_event_against_bots = PvpEventRankAt(banners, cycle + 1, elapsed);

    TestEventLadderAdopt(&pvp_event_ladder, TEST_EVENT_LADDER_REPLY);
    assert(pvp_event_ladder.cycle == cycle && pvp_event_ladder.rivals.player_count == 3);
    int only_the_leader_is_ahead = against_bots + 1;
    assert(PvpEventRankAt(banners, cycle, elapsed) == only_the_leader_is_ahead);

    static PvpRankEntry entries[PVP_LEADERBOARD_CAPACITY];
    const PvpLadder *rivals = &pvp_event_ladder.rivals;
    int count = PvpEventLadderBuild(&pvp_event_ladder, entries, banners, cycle, elapsed);
    assert(count == PvpTableEnsure()->bot_count + 4);
    for (int i = 1; i < count; i++) assert(entries[i - 1].trophies >= entries[i].trophies);
    assert(entries[0].bot == PVP_RANK_RIVAL && !strcmp(PvpLadderEntryName(rivals, &entries[0]), "Varric"));
    int mine = PvpLeaderboardRank(entries, count) - 1;
    assert(mine + 1 == only_the_leader_is_ahead);
    const PvpRankEntry *level_rival = &entries[mine + 1];
    assert(level_rival->bot == PVP_RANK_RIVAL && !strcmp(PvpLadderEntryName(rivals, level_rival), "Isabela"));

    assert(PvpEventRankAt(banners, cycle + 1, elapsed) == next_event_against_bots);
    count = PvpEventLadderBuild(&pvp_event_ladder, entries, banners, cycle + 1, elapsed);
    assert(count == PvpTableEnsure()->bot_count + 1);
    pvp_event_ladder = ladder_before;
}

static void TestAnEventRankBelowTheRewardTablePaysItsLastTier(void) {
    long long every_event_twice =
        2LL * PvpTableEnsure()->events.catalog_count * PvpTableEnsure()->events.guild_every_cycles;
    for (long long cycle = 0; cycle < every_event_twice; cycle++) {
        const PvpEvent *event = PvpEventForCycle(cycle);
        const PvpEventRankReward *last_tier = &event->rank_rewards[event->rank_reward_count - 1];
        assert(PvpEventRewardForRank(event, 1) == &event->rank_rewards[0]);
        assert(PvpEventRewardForRank(event, last_tier->last) == last_tier);
        assert(PvpEventRewardForRank(event, last_tier->last + PVP_LADDER_CAPACITY) == last_tier);
        assert(!PvpEventRewardForRank(event, 0));
        bool a_full_ladder_still_finds_the_tier = PVP_LADDER_CAPACITY >= last_tier->first;
        assert(a_full_ladder_still_finds_the_tier);
    }
}

static void TestServerStandingsCorrectTheRankOfUnclaimedEventResults(void) {
    static PvpEventLadder ladder;
    memset(&ladder, 0, sizeof(ladder));
    TestEventLadderAdopt(&ladder, TEST_EVENT_LADDER_REPLY);
    assert(ladder.finished_count == 2);

    static PlayerPvp pvp;
    memset(&pvp, 0, sizeof(pvp));
    pvp.event_result_count = 3;
    pvp.event_results[0] = (PlayerPvpEventResult){.cycle = 6999, .banners = 900};
    pvp.event_results[1] = (PlayerPvpEventResult){.cycle = 6997, .banners = 700, .claimed = true};
    pvp.event_results[2] = (PlayerPvpEventResult){.cycle = 6996, .banners = 600};
    for (int i = 0; i < pvp.event_result_count; i++) PvpEventResultRank(&pvp.event_results[i], 1);
    int champion_gold = pvp.event_results[0].gold;

    PvpEventLadderRankResults(&ladder, &pvp);
    const PvpReward *fourth_place = &PvpEventRewardForRank(PvpEventForCycle(6999), 4)->reward;
    const PlayerPvpEventResult *corrected = &pvp.event_results[0];
    assert(corrected->rank == 4 && corrected->gold == fourth_place->gold && corrected->gems == fourth_place->gems);
    assert(corrected->gold < champion_gold);
    assert(pvp.event_results[1].rank == 1 && pvp.event_results[2].rank == 1);
}

static void TestTheEventLadderIsFetchedWhenAnEventScreenAsks(void) {
    static Guild guild;
    GuildInitialize(&guild);
    static PvpEventLadder ladder_before;
    ladder_before = pvp_event_ladder;
    bool backend_was_enabled = backend_state.enabled;
    backend_state.enabled = true;
    PvpLadder *rivals = &pvp_event_ladder.rivals;

    static PvpEventView view;
    PvpEventViewOpen(&view);
    assert(PvpLadderTakeRefresh(rivals) && !PvpLadderTakeRefresh(rivals));
    static MissionsScreen goals;
    static Player player;
    MissionsSelectTab(&goals, &player, GOALS_TAB_EVENTS);
    assert(PvpLadderTakeRefresh(rivals));
    MissionsSelectTab(&goals, &player, GOALS_TAB_BATTLES);
    assert(!PvpLadderTakeRefresh(rivals));

    GuildRequestEventLadder(&guild);
    GuildRequestEventLadder(&guild);
    assert(guild.queue_count == 1 && guild.queue[0].kind == GUILD_REQUEST_EVENT_LADDER);
    assert(!strcmp(guild.queue[0].method, "GET") && !strcmp(guild.queue[0].route, "pvp/event/ladder"));

    cJSON *reply = cJSON_Parse(TEST_EVENT_LADDER_REPLY);
    int revision = rivals->revision;
    GuildHandleAnswer(&guild, GUILD_REQUEST_EVENT_LADDER, GUILD_HTTP_OK, reply);
    cJSON_Delete(reply);
    assert(pvp_event_ladder.cycle == TEST_EVENT_LADDER_CYCLE && rivals->player_count == 3);
    assert(rivals->revision == revision + 1);
    GuildHandleAnswer(&guild, GUILD_REQUEST_EVENT_LADDER, GUILD_HTTP_NOT_FOUND, NULL);
    assert(rivals->player_count == 3 && rivals->revision == revision + 1);
    GuildResult told_to_the_guild_screen;
    assert(!GuildTakeResult(&guild, &told_to_the_guild_screen));

    pvp_event_ladder = ladder_before;
    backend_state.enabled = backend_was_enabled;
}

static void TestGemPurchaseCreditsGemsAndRefreshesStamina(void) {
    Player player = {.gems = 41, .stamina = 3, .stamina_max = 12, .stamina_regen_timer = 120.0f};
    PlayerCreditGemPurchase(&player, 121);
    assert(player.gems == 162);
    assert(player.stamina == 12 && player.stamina_regen_timer == 0.0f);

    player.stamina = 15;
    PlayerCreditGemPurchase(&player, 22);
    assert(player.gems == 184 && player.stamina == 15);

    player.gems = INT_MAX - 10;
    PlayerCreditGemPurchase(&player, 1600);
    assert(player.gems == INT_MAX);
}

static void TestPvpTrophiesHeldNeedsAWeekAboveTheLine(void) {
    PlayerPvp pvp = {.trophies = 490};
    long long start = 1700000000;
    PvpOpponent o = PvpOpponentGenerate(10, 490, 20000, 2);
    PvpRecordAttack(&pvp, &o, true, start);
    assert(pvp.trophies > 500 && pvp.held_since[0] == start);
    assert(PvpTrophiesHeld(&pvp, start + PVP_HOLD_SECONDS - 1) == 0);
    assert(PvpTrophiesHeld(&pvp, start + PVP_HOLD_SECONDS) == 500);
    pvp.trophies = 480;
    PvpHoldUpdate(&pvp, start + 1);
    assert(pvp.held_since[0] == 0 && PvpTrophiesHeld(&pvp, start + 2 * PVP_HOLD_SECONDS) == 0);
}

static void TestPvpAchievementsFollowTheLadder(void) {
    static Player player;
    memset(&player, 0, sizeof(player));
    Campaign campaign = {0};
    MissionCatalogLoad("data/missions.json");
    player.level = 1;
    player.pvp.wins = 25;
    player.pvp.best_win_streak = 5;
    player.pvp.trophies_won = 500;
    MissionsSync(&player, &campaign);
    assert(MissionCompleted(&player.missions, MissionIndexById("a11")));
    assert(MissionCompleted(&player.missions, MissionIndexById("a12")));
    assert(!MissionCompleted(&player.missions, MissionIndexById("a13")));
    assert(MissionCompleted(&player.missions, MissionIndexById("a59")));
    assert(MissionCompleted(&player.missions, MissionIndexById("a5")));
    assert(MissionCompleted(&player.missions, MissionIndexById("a34")));
    assert(!MissionCompleted(&player.missions, MissionIndexById("a35")));
}

static void TestPvpResolveBattlePaysAndMarksRevenge(void) {
    static Player player;
    memset(&player, 0, sizeof(player));
    ProgressionInitializePlayerDefaults(&player);
    player.gold = 100;
    PvpOpponent o = PvpOpponentGenerate(10, 0, 20000, 4);
    player.pvp.history_count = 1;
    player.pvp.history[0] = (PlayerPvpBattle){.bot = o.bot, .defense = true};
    BattleRewardResult win = PvpResolveBattle(&player, &o, true, 0, 12, 1700000000, false);
    assert(win.resolved && win.won && win.trophy_delta == o.gain);
    assert(win.gold_reward == PvpGoldReward(&o, true) + 12);
    assert(player.gold == 100 + win.gold_reward);
    assert(player.experience == win.xp_reward && win.xp_reward == PvpXpReward(&o, true));
    assert(player.pvp.history_count == 2 && player.pvp.history[1].revenged);
    assert(!PvpCanRevenge(&player.pvp.history[1]));

    int gold = player.gold;
    BattleRewardResult loss = PvpResolveBattle(&player, &o, false, -1, 0, 1700000100, false);
    assert(!loss.won && loss.trophy_delta < 0 && loss.gold_reward == PvpGoldReward(&o, false));
    assert(player.gold == gold + loss.gold_reward && player.pvp.losses == 1);
}

static void TestPvpSpendsStaminaNotEnergy(void) {
    Player player = {.stamina = 1, .energy = 5};
    assert(PlayerSpendStamina(&player, PVP_STAMINA_COST));
    assert(player.stamina == 0 && player.energy == 5);
    assert(!PlayerSpendStamina(&player, PVP_STAMINA_COST));
}

static void TestPvpEventRotatesThroughTheCatalog(void) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    long long duration = rules->duration_seconds;
    long long start = 1700000000 / duration * duration;
    assert(PvpEventRemaining(start) == duration);
    assert(PvpEventRemaining(start + duration - 1) == 1);
    long long cycle = PvpEventCycle(start);
    assert(PvpEventForCycle(cycle) != PvpEventForCycle(cycle + 1));
    assert(PvpEventForCycle(cycle) == PvpEventForCycle(cycle + rules->catalog_count));
    for (int i = 0; i < rules->catalog_count; i++)
        assert(rules->catalog[i].changer.effect_count > 0 || rules->catalog[i].rules.active);
}

static void TestOnslaughtReplacesEveryFewPvpEvents(void) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    assert(rules->guild_catalog_count > 0 && rules->guild_every_cycles > 1);
    long long cycles = rules->guild_every_cycles * rules->guild_catalog_count;
    int guild_cycles = 0;
    for (long long cycle = 1; cycle <= cycles; cycle++) {
        const PvpEvent *event = PvpEventForCycle(cycle);
        assert(event->guild == PvpEventIsGuildCycle(cycle));
        long long before = PvpGuildCycleBefore(cycle), after = PvpGuildCycleAfter(cycle);
        assert(PvpEventIsGuildCycle(before) && before < cycle && cycle - before <= rules->guild_every_cycles);
        assert(PvpEventIsGuildCycle(after) && after > cycle && after - cycle <= rules->guild_every_cycles);
        if (!event->guild) continue;
        guild_cycles++;
        assert(event->guild_minimum_banners > 0 && event->rank_reward_count > 0);
        const PvpEventRankReward *first = PvpGuildRewardForRank(event, 1);
        assert(first && first->reward.gems > 0 && PvpGuildRewardForRank(event, 0) == NULL);
    }
    assert(guild_cycles == rules->guild_catalog_count);
}

static void TestDuelOpponentFightsTheMembersSquad(void) {
    PvpOpponent o = PvpOpponentFromDuel("ally", "Varric", 22, 340, 100, 5);
    assert(o.duel && !strcmp(PvpOpponentName(&o), "Varric") && o.level == 22 && o.trophies == 340);
    assert(o.gain == PvpTrophyGain(100, 340) && o.loss == PvpTrophyLoss(100, 340));
    assert(PvpOpponentAddDuelUnit(&o, 0, "UNIT_VIVIENNE", TIER_II, 9, NULL));
    assert(PvpOpponentAddDuelUnit(&o, 2, "UNIT_NOT_IN_THE_CATALOG", TIER_I, 3, NULL));
    assert(!PvpOpponentAddDuelUnit(&o, SQUAD_SLOT_COUNT, "UNIT_VIVIENNE", TIER_I, 1, NULL));
    PvpOpponentAddDuelRune(&o, "rune-power-1");
    PvpOpponentAddDuelRune(&o, "rune-that-does-not-exist");
    static BattleRoster roster;
    PvpOpponentRoster(&roster, &o);
    assert(roster.present[0] && !roster.present[2] && roster.chars[0].level == 9 && roster.chars[0].tier == TIER_II);
    assert(roster.rune_def_count == 1 && roster.rune_defs[0] == RuneDefIndex("rune-power-1"));
    PlayerPvp pvp = {.trophies = 100};
    PlayerPvpBattle battle = PvpRecordAttack(&pvp, &o, true, 1700000000);
    assert(!strcmp(battle.opponent, "Varric") && battle.bot == 0 && pvp.trophies == 100 + o.gain);
    assert(battle.gold == PvpGoldReward(&o, true));
}

static void TestPvpEventBannersMilestonesAndClaim(void) {
    static Player player;
    memset(&player, 0, sizeof(player));
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    long long duration = rules->duration_seconds;
    long long start = 1700000000 / duration * duration;
    PlayerPvp *pvp = &player.pvp;
    PvpOpponent o = PvpOpponentGenerate(10, 0, PvpDay(start), 8);

    PvpEventSync(pvp, start);
    assert(pvp->event.cycle == PvpEventCycle(start) && pvp->event_result_count == 0);
    const PvpEvent *event = PvpEventForCycle(pvp->event.cycle);
    pvp->event.banners = event->milestones[0].banners - 1;
    int gold = player.gold;
    int expected_banners = PvpEventBannerReward(&o, pvp->event.banners, true);
    BattleRewardResult win = PvpResolveBattle(&player, &o, true, -1, 0, start + 10, true);
    assert(win.trophy_delta == 0 && pvp->trophies == 0);
    assert(win.banner_delta == expected_banners);
    assert(pvp->event.banners == event->milestones[0].banners - 1 + win.banner_delta);
    assert(pvp->event.milestones_paid == 1);
    assert(player.gold >= gold + event->milestones[0].reward.gold);
    assert(pvp->history[0].banners == win.banner_delta);
    int banners_before_loss = pvp->event.banners;
    BattleRewardResult loss = PvpResolveBattle(&player, &o, false, -1, 0, start + 20, true);
    assert(loss.banner_delta == 0 && pvp->event.banners == banners_before_loss);

    int banners = pvp->event.banners;
    PvpEventSync(pvp, start + duration + 1);
    assert(pvp->event.banners == 0 && pvp->event.milestones_paid == 0);
    assert(pvp->event_result_count == 1 && PvpEventUnclaimedCount(pvp) == 1);
    PlayerPvpEventResult *result = &pvp->event_results[0];
    assert(result->banners == banners && result->rank >= 1);
    const PvpEventRankReward *reward = PvpEventRewardForRank(event, result->rank);
    assert(reward && result->gold == reward->reward.gold && result->gems == reward->reward.gems);
    gold = player.gold;
    assert(PvpEventClaim(&player, 0));
    assert(player.gold == gold + result->gold);
    assert(!PvpEventClaim(&player, 0) && PvpEventUnclaimedCount(pvp) == 0);

    PvpEventSync(pvp, start + 3 * duration);
    assert(pvp->event_result_count == 1);
    PlayerUnloadRoster(&player);
}

static int TestRosterCount(const Player *player, const char *id) {
    int count = 0;
    for (int i = 0; i < player->roster_count; i++) count += strcmp(player->roster[i].id, id) == 0;
    return count;
}

static void TestPvpEventPrizesAreOwnableAndHaveArt(void) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    for (int i = 0; i < rules->catalog_count; i++) {
        const PvpEvent *event = &rules->catalog[i];
        assert(event->milestones[event->milestone_count - 1].banners == rules->ladder_banners);
        for (int tier = 0; tier < event->rank_reward_count; tier++) {
            const PvpReward *reward = &event->rank_rewards[tier].reward;
            assert(reward->prize_count > 0 || reward->gold > 0);
            for (int prize = 0; prize < reward->prize_count; prize++) {
                const PvpPrize *item = &reward->prizes[prize];
                assert(item->count > 0 && item->id[0]);
                if (item->kind == PVP_PRIZE_UNIT) assert(ResourceExists(GuiPortraitRef(item->icon)));
                if (item->kind == PVP_PRIZE_GEAR) assert(GearDefAt(item->index));
                if (item->kind == PVP_PRIZE_VOUCHER) {
                    assert(item->index >= 0 && item->index < PLAYER_VOUCHER_CAPACITY);
                    assert(ResourceExists(item->icon));
                }
            }
        }
    }
}

static void TestPvpMilestonesShowTheirWholePrize(const PvpEvent *events, int count) {
    enum { GEM_STEP_BANNERS = 500, GEM_STEP_GEMS = 5 };
    for (int i = 0; i < count; i++) {
        bool gem_step_seen = false;
        for (int step = 0; step < events[i].milestone_count; step++) {
            const PvpEventMilestone *milestone = &events[i].milestones[step];
            const PvpReward *reward = &milestone->reward;
            assert((reward->gold > 0) + (reward->gems > 0) + reward->prize_count == 1);
            int paid = reward->gold + reward->gems + (reward->prize_count ? reward->prizes[0].count : 0);
            assert(PvpEventViewHeadlineAmount(reward) == paid);
            if (milestone->banners != GEM_STEP_BANNERS) continue;
            gem_step_seen = true;
            assert(reward->gems == GEM_STEP_GEMS && paid == GEM_STEP_GEMS);
        }
        assert(gem_step_seen);
    }
}

static void TestPvpEventMilestonesShowTheAmountTheyPay(void) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    TestPvpMilestonesShowTheirWholePrize(rules->catalog, rules->catalog_count);
    TestPvpMilestonesShowTheirWholePrize(rules->guild_catalog, rules->guild_catalog_count);
}

static const PvpEvent *TestPvpEventNamed(const char *key) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    for (int i = 0; i < rules->catalog_count; i++)
        if (!strcmp(rules->catalog[i].title_key, key)) return &rules->catalog[i];
    assert(false);
    return NULL;
}

static long long TestPvpCycleOf(const PvpEvent *event) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    long long cycle = 700 - 700 % rules->catalog_count + (long long)(event - rules->catalog);
    while (PvpEventIsGuildCycle(cycle)) cycle += rules->catalog_count;
    return cycle;
}

static const PvpEventMilestone *TestMilestoneWith(const PvpEvent *event, PvpPrizeKind kind, int *index) {
    for (int i = 0; i < event->milestone_count; i++) {
        const PvpReward *reward = &event->milestones[i].reward;
        if (reward->prize_count > 0 && reward->prizes[0].kind == kind) {
            *index = i;
            return &event->milestones[i];
        }
    }
    assert(false);
    return NULL;
}

static void TestPvpEventMilestonesPayWispGearAndTome(void) {
    static Player player;
    memset(&player, 0, sizeof(player));
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    const PvpEvent *event = TestPvpEventNamed("PVP_AVVAR_AND_DRAGONS_JUN_27_TITLE_KEY");
    long long duration = PvpTableEnsure()->events.duration_seconds;
    long long start = TestPvpCycleOf(event) * duration;
    PlayerPvp *pvp = &player.pvp;
    PvpOpponent o = PvpOpponentGenerate(10, 0, PvpDay(start), 8);
    PvpEventSync(pvp, start);
    assert(PvpEventForCycle(pvp->event.cycle) == event);

    int index = 0;
    const PvpEventMilestone *wisp = TestMilestoneWith(event, PVP_PRIZE_UNIT, &index);
    pvp->event.banners = wisp->banners;
    pvp->event.milestones_paid = index;
    const char *wisp_id = wisp->reward.prizes[0].id;
    int wisps = TestRosterCount(&player, wisp_id);
    int roster = player.roster_count;
    player.roster_count = player.roster_capacity;
    BattleRewardResult full = PvpResolveBattle(&player, &o, true, -1, 0, start + 10, true);
    assert(full.event_payout.prize_count == 0 && pvp->event.milestones_paid == index);
    player.roster_count = roster;
    BattleRewardResult paid = PvpResolveBattle(&player, &o, true, -1, 0, start + 20, true);
    assert(paid.event_payout.prize_count == 1 && paid.event_payout.prizes[0] == &wisp->reward.prizes[0]);
    assert(TestRosterCount(&player, wisp_id) == wisps + 1);

    const PvpEventMilestone *tome = TestMilestoneWith(event, PVP_PRIZE_TOME, &index);
    pvp->event.banners = tome->banners;
    pvp->event.milestones_paid = index;
    int tomes = player.gear.tomes;
    PvpResolveBattle(&player, &o, true, -1, 0, start + 30, true);
    assert(player.gear.tomes == tomes + 1 && pvp->event.milestones_paid == event->milestone_count);
    PlayerUnloadRoster(&player);
}

static void TestPvpEventClaimPaysWholeBundleOnce(void) {
    static Player player;
    memset(&player, 0, sizeof(player));
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    const PvpEvent *event = TestPvpEventNamed("PVP_AVVAR_AND_DRAGONS_JUN_27_TITLE_KEY");
    const PvpReward *top = &event->rank_rewards[0].reward;
    assert(top->prize_count == 4 && PvpRewardUnitCount(top) == 3 && top->gems == 175 && top->gold == 100000);
    assert(top->prizes[0].kind == PVP_PRIZE_VOUCHER && top->prizes[1].kind == PVP_PRIZE_UNIT);
    const char *id = top->prizes[1].id;
    int owned = TestRosterCount(&player, id);
    player.gold = 0;
    player.gems = 0;
    player.pvp.event_result_count = 1;
    player.pvp.event_results[0] = (PlayerPvpEventResult){
        .cycle = TestPvpCycleOf(event), .banners = 3000, .rank = 1, .gold = top->gold, .gems = top->gems
    };
    int roster = player.roster_count;
    player.roster_count = player.roster_capacity;
    assert(!PvpEventClaim(&player, 0) && !player.pvp.event_results[0].claimed && player.gold == 0);
    player.roster_count = roster;
    assert(PvpEventClaim(&player, 0));
    assert(player.roster_count == roster + 3);
    assert(TestRosterCount(&player, id) == owned + 1);
    assert(player.gold == top->gold && player.gems == top->gems);
    assert(!PvpEventClaim(&player, 0) && player.roster_count == roster + 3);
    PlayerUnloadRoster(&player);
}

static void TestPvpEventClaimPaysPackVouchers(void) {
    static Player player;
    memset(&player, 0, sizeof(player));
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    const PvpEvent *event = TestPvpEventNamed("PVP_AVVAR_AND_DRAGONS_JUN_27_TITLE_KEY");
    int tier = 8;
    const PvpReward *reward = &event->rank_rewards[tier].reward;
    assert(reward->prizes[0].kind == PVP_PRIZE_VOUCHER && !strcmp(reward->prizes[0].id, "iron"));
    int voucher = reward->prizes[0].index;
    int before = player.pack_vouchers[voucher];
    player.pvp.event_result_count = 1;
    player.pvp.event_results[0] =
        (PlayerPvpEventResult){.cycle = TestPvpCycleOf(event), .rank = event->rank_rewards[tier].first};
    assert(PvpEventClaim(&player, 0));
    assert(player.pack_vouchers[voucher] == before + reward->prizes[0].count);
    PlayerUnloadRoster(&player);
}

static void TestPvpEventRankRisesWithBannersAndCoversEveryone(void) {
    long long cycle = 5000;
    int duration = PvpTableEnsure()->events.duration_seconds;
    assert(PvpEventRankAt(0, cycle, duration) > PvpEventRankAt(2000, cycle, duration));
    assert(PvpEventRankAt(1000000, cycle, duration) == 1);
    assert(PvpEventRankAt(0, cycle, 0) == 1);
    int last = PvpTableEnsure()->bot_count + 1;
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    for (int i = 0; i < rules->catalog_count; i++)
        for (int rank = 1; rank <= last; rank++) assert(PvpEventRewardForRank(&rules->catalog[i], rank));
}

static void TestPvpEventSquadBuffCountsOncePerEvent(void) {
    static Player player;
    static BattleSim sim;
    memset(&player, 0, sizeof(player));
    memset(&sim, 0, sizeof(sim));
    sim.units[0].present = sim.units[1].present = true;
    sim.units[0].game_changer_applied = true;
    MissionsRecordEventBattle(&player, &sim, 30);
    assert(player.missions.counters[MISSION_STAT_EVENT_BANNERS] == 30);
    assert(player.missions.counters[MISSION_STAT_EVENT_BUFFED_SQUADS] == 0);
    sim.units[1].game_changer_applied = true;
    MissionsRecordEventBattle(&player, &sim, 0);
    MissionsRecordEventBattle(&player, &sim, 0);
    assert(player.missions.counters[MISSION_STAT_EVENT_BUFFED_SQUADS] == 1);
}

#define PVP_ORIGINAL_LADDER_BANNERS 4000

static void TestPvpBannerCurvePeaksAtTheLadderMidpoint(void) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    int ladder = rules->ladder_banners;
    int start = rules->win_banners_start, peak = start + rules->win_banners_peak_bonus;
    assert(PvpEventMaxBannersPerWin(0) == start);
    assert(PvpEventMaxBannersPerWin(ladder / rules->win_banners_steps_to_peak) == start + 1);
    assert(PvpEventMaxBannersPerWin(ladder / 2) == peak);
    for (int banners = ladder / 2; banners <= ladder * 5; banners += 50)
        assert(PvpEventMaxBannersPerWin(banners + 50) <= PvpEventMaxBannersPerWin(banners));
}

static void TestPvpBannerMaximumFallsAsItDidInTheOriginal(void) {
    const struct {
        int banners, max_per_win;
    } original[] = {{3557, 20}, {3984, 18}, {5203, 14}, {10000, 8}, {17000, 4}};
    for (int i = 0; i < (int)(sizeof(original) / sizeof(original[0])); i++) {
        int ladder = PvpTableEnsure()->events.ladder_banners;
        int banners = original[i].banners * ladder / PVP_ORIGINAL_LADDER_BANNERS;
        assert(abs(PvpEventMaxBannersPerWin(banners) - original[i].max_per_win) <= 1);
    }
}

static void TestPvpBannerStakeShrinksWithTheLeadOverTheOpponent(void) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    int banners = rules->ladder_banners / 2, peak = PvpEventMaxBannersPerWin(banners);
    PvpOpponent equal = {.banners = banners}, ahead = {.banners = banners * 3};
    PvpOpponent behind = {.banners = banners - rules->win_banners_floor_lead / 2};
    PvpOpponent far_behind = {.banners = 0};
    PvpOpponent richer_in_trophies = {.banners = banners, .trophies = 7000, .gain = 39};
    assert(PvpEventBannerReward(&equal, banners, true) == peak);
    assert(PvpEventBannerReward(&ahead, banners, true) == peak);
    assert(PvpEventBannerReward(&richer_in_trophies, banners, true) == peak);
    assert(PvpEventBannerReward(&far_behind, banners, true) == peak * rules->win_banners_floor_pct / 100);
    assert(PvpEventBannerReward(&behind, banners, true) < peak);
    assert(PvpEventBannerReward(&behind, banners, true) > PvpEventBannerReward(&far_behind, banners, true));
    assert(PvpEventBannerReward(&ahead, banners, false) == 0);
}

static void TestPvpLeaderboardAttacksWinFewerBannersUntilNone(void) {
    int ladder = PvpTableEnsure()->events.ladder_banners;
    PvpOpponent picked = {.banners = ladder * 2, .from_leaderboard = true};
    assert(PvpEventBannerReward(&picked, 0, true) == 10);
    assert(PvpEventBannerReward(&picked, ladder / 2, true) == 5);
    assert(PvpEventBannerReward(&picked, ladder, true) == 0);
    assert(PvpEventBannerReward(&picked, ladder * 3, true) == 0);
    assert(PvpOpponentFromDuel("rival", "Rival", 10, 900, 0, 3).from_leaderboard);
    assert(!PvpOpponentGenerate(10, 0, 20000, 8).from_leaderboard);
}

static void TestPvpEventResultsKeepNineteenUnclaimedFirst(void) {
    PlayerPvp pvp = {0};
    long long duration = PvpTableEnsure()->events.duration_seconds;
    for (long long cycle = 100; cycle < 100 + PVP_EVENT_RESULT_CAPACITY + 1; cycle++) {
        pvp.event = (PlayerPvpEvent){.cycle = cycle, .banners = 10};
        PvpEventSync(&pvp, (cycle + 1) * duration);
    }
    assert(pvp.event_result_count == PVP_EVENT_RESULT_CAPACITY && PVP_EVENT_RESULT_CAPACITY == 19);
    assert(pvp.event_results[0].cycle == 100 + PVP_EVENT_RESULT_CAPACITY);
    assert(pvp.event_results[PVP_EVENT_RESULT_CAPACITY - 1].cycle == 101);
    pvp.event_results[0].claimed = true;
    PvpEventSortResults(&pvp);
    assert(!pvp.event_results[0].claimed && pvp.event_results[PVP_EVENT_RESULT_CAPACITY - 1].claimed);
    assert(pvp.event_results[0].cycle == 100 + PVP_EVENT_RESULT_CAPACITY - 1);
}

static void TestPvpEventMatchmakingFollowsBanners(void) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    long long duration = rules->duration_seconds;
    long long now = 1700000000 / duration * duration + duration - 1;
    long long cycle = PvpEventCycle(now), elapsed = now % duration;
    for (unsigned seed = 1; seed < 60; seed++) {
        PvpOpponent o = PvpEventOpponentGenerate(30, 500, 900, now, 0, seed);
        assert(abs(PvpBotBanners(o.bot, cycle, elapsed) - 900) <= rules->matchmaking_banner_window);
        assert(o.banners == PvpBotBanners(o.bot, cycle, elapsed) && o.banners == PvpEventBotStanding(o.bot, now));
        PvpOpponent again = PvpEventOpponentGenerate(30, 500, 900, now, 0, seed);
        assert(memcmp(&o, &again, sizeof(o)) == 0);
    }
}

static void TestPvpEventMatchmakingOffersEveryBotInTheBannerWindow(void) {
    const PvpTable *table = PvpTableEnsure();
    long long duration = table->events.duration_seconds, cycle = 1700000000 / duration;
    for (int banners = 200; banners <= 2400; banners += 200) {
        int bots[PVP_BOT_CAPACITY], in_window = 0;
        int in_reach = PvpEventBotsInReach(bots, banners, cycle, duration - 1);
        for (int bot = 0; bot < table->bot_count; bot++) {
            int distance = abs(PvpBotBanners(bot, cycle, duration - 1) - banners);
            if (distance > table->events.matchmaking_banner_window) continue;
            assert(in_window < in_reach && bots[in_window] == bot);
            in_window++;
        }
        assert(in_window > 0 && in_window == in_reach);
    }
}

static int PvpTestTopBotBanners(long long cycle, long long elapsed) {
    int top = 0;
    for (int bot = 0; bot < PvpTableEnsure()->bot_count; bot++) {
        int banners = PvpBotBanners(bot, cycle, elapsed);
        if (banners > top) top = banners;
    }
    return top;
}

static void TestPvpEventLeadersMeetTheNearestBotsForTheSameStake(void) {
    const PvpTable *table = PvpTableEnsure();
    long long duration = table->events.duration_seconds, cycle = 1700000000 / duration;
    for (long long elapsed = duration / 4; elapsed < duration; elapsed += duration / 4) {
        int banners = PvpTestTopBotBanners(cycle, elapsed) + table->events.win_banners_floor_lead;
        int bots[PVP_BOT_CAPACITY];
        int in_reach = PvpEventBotsInReach(bots, banners, cycle, elapsed);
        assert(in_reach >= table->events.matchmaking_nearest_bots && in_reach < table->bot_count / 2);
        int farthest = 0;
        bool offered[PVP_BOT_CAPACITY] = {0};
        for (int i = 0; i < in_reach; i++) {
            PvpOpponent o = {.bot = bots[i], .banners = PvpBotBanners(bots[i], cycle, elapsed)};
            offered[o.bot] = true;
            if (banners - o.banners > farthest) farthest = banners - o.banners;
            int floor_stake = PvpEventMaxBannersPerWin(banners) * table->events.win_banners_floor_pct / 100;
            assert(PvpEventBannerReward(&o, banners, true) == floor_stake);
        }
        for (int bot = 0; bot < table->bot_count; bot++)
            assert(offered[bot] || banners - PvpBotBanners(bot, cycle, elapsed) > farthest);
    }
}

static void TestPvpEventBotsDrawMoreSquadsOnlyFromLargePools(void) {
    const PvpTable *table = PvpTableEnsure();
    PvpSquadList small = {.count = 64};
    assert(PvpEventSquadCandidates(&small) == table->rules.squad_candidates);
    assert(PvpEventSquadCandidates(&table->ladder) == table->ladder.count * table->events.squad_pool_pct / 100);
    assert(PvpEventSquadCandidates(&table->ladder) > 3 * table->rules.squad_candidates);
}

#define PVP_TEST_EVENT_POOL_MIN_SQUADS 64
#define PVP_TEST_EVENT_START_OFFSET 60

static Character PvpTestHero(const char *id, Rarity rarity, Faction faction, bool giant, const char *group) {
    Character ch = {0};
    StrCopy(ch.id, sizeof(ch.id), id);
    ch.rarity = rarity;
    ch.original_rarity = rarity;
    ch.faction = faction;
    ch.giant = giant;
    if (group) StrCopy(ch.groups[ch.group_count++], sizeof(ch.groups[0]), group);
    return ch;
}

static PvpSquadRules PvpTestRules(const char *json) {
    cJSON *root = cJSON_Parse(json);
    assert(root);
    PvpSquadRules rules = {0};
    PvpSquadRulesParse(&rules, root);
    cJSON_Delete(root);
    return rules;
}

static PvpSquadVerdict PvpTestJudge(
    const PvpSquadRules *rules,
    const Character *a,
    const Character *b,
    const Character *c,
    const Character *giant,
    int side
) {
    const Character *heroes[SQUAD_SLOT_COUNT] = {a, b, c, NULL, giant};
    return PvpSquadRulesJudge(rules, heroes, side);
}

static void TestPvpSquadRulesCapAndListRarities(void) {
    PvpSquadRules capped = PvpTestRules(
        "{\"max_rarity\":\"Uncommon\",\"rarities\":[],\"unique_heroes\":false,"
        "\"members\":{\"factions\":[],\"groups\":[]},\"sides\":[]}"
    );
    Character common = PvpTestHero("UNIT_A", RARITY_COMMON, FACTION_RED, false, NULL);
    Character uncommon = PvpTestHero("UNIT_B", RARITY_UNCOMMON, FACTION_BLUE, false, NULL);
    Character rare = PvpTestHero("UNIT_C", RARITY_RARE, FACTION_RED, false, NULL);
    Character legendary_giant = PvpTestHero("UNIT_D", RARITY_LEGENDARY, FACTION_LARGE, true, NULL);
    assert(PvpTestJudge(&capped, &common, &uncommon, &common, NULL, PVP_RULE_ANY_SIDE).kind == PVP_SQUAD_ALLOWED);
    PvpSquadVerdict verdict = PvpTestJudge(&capped, &common, NULL, &rare, NULL, PVP_RULE_ANY_SIDE);
    assert(verdict.kind == PVP_SQUAD_RARITY && verdict.slot == 2);
    verdict = PvpTestJudge(&capped, &common, NULL, NULL, &legendary_giant, PVP_RULE_ANY_SIDE);
    assert(verdict.kind == PVP_SQUAD_RARITY && verdict.slot == SQUAD_SLOT_COUNT - 1);

    PvpSquadRules rares = PvpTestRules(
        "{\"max_rarity\":\"\",\"rarities\":[\"Rare\"],\"unique_heroes\":true,"
        "\"members\":{\"factions\":[],\"groups\":[]},\"sides\":[]}"
    );
    Character other_rare = PvpTestHero("UNIT_E", RARITY_RARE, FACTION_WHITE, false, NULL);
    assert(PvpTestJudge(&rares, &rare, &other_rare, NULL, NULL, PVP_RULE_ANY_SIDE).kind == PVP_SQUAD_ALLOWED);
    assert(PvpTestJudge(&rares, &rare, &common, NULL, NULL, PVP_RULE_ANY_SIDE).kind == PVP_SQUAD_RARITY);
    verdict = PvpTestJudge(&rares, &rare, &other_rare, &rare, NULL, PVP_RULE_ANY_SIDE);
    assert(verdict.kind == PVP_SQUAD_DUPLICATE && verdict.slot == 2);

    PvpSquadRules open = {0};
    assert(PvpTestJudge(&open, &rare, &rare, &legendary_giant, NULL, PVP_RULE_ANY_SIDE).kind == PVP_SQUAD_ALLOWED);
    assert(PvpTestJudge(&capped, NULL, NULL, NULL, NULL, PVP_RULE_ANY_SIDE).kind == PVP_SQUAD_EMPTY);
}

static void TestPvpSquadRulesJudgeTheRarityOnThePanel(void) {
    PvpSquadRules rares = PvpTestRules(
        "{\"max_rarity\":\"\",\"rarities\":[\"Rare\"],\"unique_heroes\":false,"
        "\"members\":{\"factions\":[],\"groups\":[]},\"sides\":[]}"
    );
    Character drawn_legendary = PvpTestHero("UNIT_A", RARITY_RARE, FACTION_RED, false, NULL);
    drawn_legendary.original_rarity = RARITY_LEGENDARY;
    Character drawn_rare = PvpTestHero("UNIT_B", RARITY_EPIC, FACTION_RED, false, NULL);
    drawn_rare.original_rarity = RARITY_RARE;
    assert(PvpTestJudge(&rares, &drawn_legendary, NULL, NULL, NULL, PVP_RULE_ANY_SIDE).kind == PVP_SQUAD_ALLOWED);
    assert(PvpTestJudge(&rares, &drawn_rare, NULL, NULL, NULL, PVP_RULE_ANY_SIDE).kind == PVP_SQUAD_RARITY);
    drawn_legendary.ascended = true;
    assert(PvpTestJudge(&rares, &drawn_legendary, NULL, NULL, NULL, PVP_RULE_ANY_SIDE).kind == PVP_SQUAD_RARITY);
}

static void TestPvpSquadRulesFactionsLetLargeCreaturesJoinButGroupsDoNot(void) {
    PvpSquadRules red = PvpTestRules(
        "{\"max_rarity\":\"\",\"rarities\":[],\"unique_heroes\":false,"
        "\"members\":{\"factions\":[\"Red\"],\"groups\":[]},\"sides\":[]}"
    );
    Character red_hero = PvpTestHero("UNIT_A", RARITY_RARE, FACTION_RED, false, NULL);
    Character dual = PvpTestHero("UNIT_B", RARITY_RARE, FACTION_WHITE_RED, false, NULL);
    Character blue = PvpTestHero("UNIT_C", RARITY_RARE, FACTION_BLUE, false, "Warden");
    Character every = PvpTestHero("UNIT_D", RARITY_MYTHIC, FACTION_ALL, false, NULL);
    Character giant = PvpTestHero("UNIT_E", RARITY_RARE, FACTION_LARGE, true, NULL);
    assert(PvpTestJudge(&red, &red_hero, &dual, &every, &giant, PVP_RULE_ANY_SIDE).kind == PVP_SQUAD_ALLOWED);
    PvpSquadVerdict verdict = PvpTestJudge(&red, &red_hero, &blue, NULL, &giant, PVP_RULE_ANY_SIDE);
    assert(verdict.kind == PVP_SQUAD_MEMBER && verdict.slot == 1);

    PvpSquadRules wardens = PvpTestRules(
        "{\"max_rarity\":\"\",\"rarities\":[],\"unique_heroes\":false,"
        "\"members\":{\"factions\":[],\"groups\":[\"Warden\"]},\"sides\":[]}"
    );
    Character warden_giant = PvpTestHero("UNIT_F", RARITY_RARE, FACTION_LARGE, true, "Warden");
    assert(PvpTestJudge(&wardens, &blue, NULL, NULL, &warden_giant, PVP_RULE_ANY_SIDE).kind == PVP_SQUAD_ALLOWED);
    verdict = PvpTestJudge(&wardens, &blue, NULL, NULL, &giant, PVP_RULE_ANY_SIDE);
    assert(verdict.kind == PVP_SQUAD_MEMBER && verdict.slot == SQUAD_SLOT_COUNT - 1);
}

static void TestPvpSquadRulesSidesPickTheFirstSideTheWholeSquadFits(void) {
    PvpSquadRules wars = PvpTestRules(
        "{\"max_rarity\":\"\",\"rarities\":[],\"unique_heroes\":false,\"members\":{\"factions\":[],\"groups\":[]},"
        "\"sides\":[{\"factions\":[\"Red\"],\"groups\":[]},{\"factions\":[\"Blue\"],\"groups\":[]}]}"
    );
    assert(wars.side_count == 2);
    Character red = PvpTestHero("UNIT_A", RARITY_EPIC, FACTION_RED, false, NULL);
    Character blue = PvpTestHero("UNIT_B", RARITY_EPIC, FACTION_BLUE, false, NULL);
    Character dual = PvpTestHero("UNIT_C", RARITY_EPIC, FACTION_RED_BLUE, false, NULL);
    Character giant = PvpTestHero("UNIT_D", RARITY_EPIC, FACTION_LARGE, true, NULL);
    PvpSquadVerdict verdict = PvpTestJudge(&wars, &red, &red, &dual, &giant, PVP_RULE_ANY_SIDE);
    assert(verdict.kind == PVP_SQUAD_ALLOWED && verdict.side == 0);
    verdict = PvpTestJudge(&wars, &dual, &blue, NULL, &giant, PVP_RULE_ANY_SIDE);
    assert(verdict.kind == PVP_SQUAD_ALLOWED && verdict.side == 1);
    verdict = PvpTestJudge(&wars, &red, &blue, &red, NULL, PVP_RULE_ANY_SIDE);
    assert(verdict.kind == PVP_SQUAD_SIDE && verdict.side == 0 && verdict.slot == 1);
    verdict = PvpTestJudge(&wars, &red, &red, NULL, NULL, 1);
    assert(verdict.kind == PVP_SQUAD_SIDE && verdict.side == 1 && verdict.slot == 0);
    assert(PvpTestJudge(&wars, &dual, &dual, NULL, NULL, 1).kind == PVP_SQUAD_ALLOWED);
}

static void PvpTestFieldPooledSquad(
    const cJSON *catalog, int squad, Character heroes[SQUAD_SLOT_COUNT], const Character *fielded[SQUAD_SLOT_COUNT]
) {
    static Ability ability;
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        const PvpSquadCell *cell = &PvpTableEnsure()->squads[squad].cells[slot];
        fielded[slot] = NULL;
        if (!cell->present) continue;
        const cJSON *def = CatalogFindCharacter(catalog, cell->id);
        assert(def);
        CharacterParse(def, &heroes[slot], &ability);
        heroes[slot].ascended = cell->ascended;
        fielded[slot] = &heroes[slot];
    }
}

static void PvpTestEventPoolDefendsByItsRule(const cJSON *catalog, const PvpEvent *event) {
    static Character heroes[SQUAD_SLOT_COUNT];
    const Character *fielded[SQUAD_SLOT_COUNT];
    int pools = event->rules.side_count > 0 ? event->rules.side_count : 1;
    for (int side = 0; side < pools; side++) {
        const PvpSquadList *pool = PvpEventSquadPool(event, side);
        assert(pool->count >= PVP_TEST_EVENT_POOL_MIN_SQUADS);
        PvpTestListRanksWeakestFirst(pool);
        for (int rank = 0; rank < pool->count; rank++) {
            PvpTestFieldPooledSquad(catalog, pool->squads[rank], heroes, fielded);
            if (event->rules.side_count == 0) {
                assert(PvpSquadRulesJudge(&event->rules, fielded, PVP_RULE_ANY_SIDE).kind == PVP_SQUAD_ALLOWED);
                continue;
            }
            assert(PvpSquadRulesJudge(&event->rules, fielded, side).kind != PVP_SQUAD_ALLOWED);
            PvpSquadVerdict verdict = PvpSquadRulesJudge(&event->rules, fielded, PVP_RULE_ANY_SIDE);
            assert(verdict.kind == PVP_SQUAD_ALLOWED && verdict.side != side);
        }
    }
}

static void TestPvpRuleEventBotsDefendWithSquadsTheRuleAllows(void) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    cJSON *root = CharacterCatalogAddCustomHeroes(JsonLoadFile(PVP_CATALOG_PATH));
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    int restricted = 0, sided = 0;
    for (int i = 0; i < rules->catalog_count; i++) {
        const PvpEvent *event = &rules->catalog[i];
        if (!event->rules.active) {
            assert(PvpEventSquadPool(event, 0) == &PvpTableEnsure()->ladder);
            continue;
        }
        restricted++;
        sided += event->rules.side_count > 0;
        assert(event->changer.effect_count == 0);
        PvpTestEventPoolDefendsByItsRule(catalog, event);
    }
    cJSON_Delete(root);
    assert(restricted > 0 && sided > 0);
}

static long long PvpTestEventStart(const PvpEvent *wanted) {
    long long cycle = PvpEventCycle(1700000000);
    for (long long step = 0; step < 1000; step++)
        if (PvpEventForCycle(cycle + step) == wanted) return PvpEventCycleStart(cycle + step);
    assert(false);
    return 0;
}

#define PVP_TEST_LEADER_FIGHTS 30

static void TestPvpEventLeadersRarelyMeetTheSameSquadAgain(void) {
    const PvpTable *table = PvpTableEnsure();
    long long duration = table->events.duration_seconds;
    long long now = PvpTestEventStart(&table->events.catalog[0]) + duration / 2;
    bool met_bot[PVP_BOT_CAPACITY] = {0}, met_squad[PVP_SQUAD_CAPACITY] = {0};
    int bots = 0, squads = 0;
    for (unsigned seed = 1; seed <= PVP_TEST_LEADER_FIGHTS; seed++) {
        PvpOpponent o = PvpEventOpponentGenerate(100, 500, 5000, now, 0, seed);
        bots += !met_bot[o.bot];
        squads += !met_squad[o.squad];
        met_bot[o.bot] = met_squad[o.squad] = true;
    }
    assert(bots >= 8 && squads >= 20);
}

static void TestPvpRuleEventOpponentsComeFromTheEventPool(void) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    for (int i = 0; i < rules->catalog_count; i++) {
        const PvpEvent *event = &rules->catalog[i];
        if (!event->rules.active) continue;
        long long now = PvpTestEventStart(event) + PvpTableEnsure()->events.duration_seconds / 2;
        int pools = event->rules.side_count > 0 ? event->rules.side_count : 1;
        for (int side = 0; side < pools; side++) {
            const PvpSquadList *pool = PvpEventSquadPool(event, side);
            for (unsigned seed = 1; seed <= 40; seed++) {
                PvpOpponent o = PvpEventOpponentGenerate(30, 500, (int)seed * 40, now, side, seed);
                PvpOpponent chosen = PvpEventOpponentFromBot(o.bot, 30, 500, now, side, seed);
                assert(o.squad == chosen.squad);
                bool pooled = false;
                for (int rank = 0; rank < pool->count; rank++) pooled |= pool->squads[rank] == o.squad;
                assert(pooled);
            }
            int weakest_pick = PvpEventOpponentFromBot(0, 30, 500, now, side, 1).squad;
            int rank = 0;
            while (pool->squads[rank] != weakest_pick) rank++;
            assert(rank < PvpEventSquadCandidates(pool));
        }
    }
}

static void TestPvpRuleEventsComeUpEveryFewEvents(void) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    int count = rules->catalog_count;
    for (int i = 0; i < count; i++) {
        bool here = rules->catalog[i].rules.active;
        bool next = rules->catalog[(i + 1) % count].rules.active;
        bool after = rules->catalog[(i + 2) % count].rules.active;
        assert(!(here && next));
        assert(here || next || after);
    }
}

static void TestPvpRuleTextNamesEveryRule(void) {
    Loc saved = loc;
    loc = (Loc){0};
    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_ENG_US.txt");
    char text[PVP_EVENT_VIEW_RULE_CAPACITY * 2];
    PvpSquadRules peasants = PvpTestRules(
        "{\"max_rarity\":\"Uncommon\",\"rarities\":[],\"unique_heroes\":true,"
        "\"members\":{\"factions\":[],\"groups\":[\"Warden\"]},\"sides\":[]}"
    );
    PvpSquadRulesText(text, sizeof(text), &peasants);
    assert(strstr(text, "Allowed rarities: Common, Uncommon") && !strstr(text, "Rare"));
    assert(strstr(text, "Wardens") && strstr(text, LocGet("HODA_PVP_RULE_UNIQUE")));
    PvpSquadRules wars = PvpTestRules(
        "{\"max_rarity\":\"\",\"rarities\":[],\"unique_heroes\":false,\"members\":{\"factions\":[],\"groups\":[]},"
        "\"sides\":[{\"factions\":[\"Red\"],\"groups\":[]},{\"factions\":[\"Blue\"],\"groups\":[]}]}"
    );
    PvpSquadRulesText(text, sizeof(text), &wars);
    assert(strstr(text, "Red, Blue") && !strstr(text, "Allowed rarities"));
    PvpSquadRules open = {0};
    PvpSquadRulesText(text, sizeof(text), &open);
    assert(text[0] == '\0');
    LocUnload();
    loc = saved;
}

static Character pvp_test_roster[3];

static void PvpTestGameWithSquad(Game *g, const Character *a, const Character *b) {
    memset(g, 0, sizeof(*g));
    ProgressionInitializePlayerDefaults(&g->player);
    pvp_test_roster[0] = *a;
    pvp_test_roster[1] = *b;
    g->player.roster = pvp_test_roster;
    g->player.roster_count = 2;
    for (int q = 0; q < PLAYER_MAX_SQUADS; q++)
        for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) g->player.squads[q][slot] = -1;
    g->player.current_squad = 0;
    g->player.squads[0][0] = 0;
    g->player.squads[0][1] = 1;
}

static const PvpEvent *PvpTestSidedEvent(void) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    for (int i = 0; i < rules->catalog_count; i++)
        if (rules->catalog[i].rules.side_count > 1) return &rules->catalog[i];
    assert(false);
    return NULL;
}

static void TestAnIllegalSquadIsStoppedBeforeTheServer(void) {
    static Game game;
    Game *g = &game;
    const PvpEvent *wars = PvpTestSidedEvent();
    ServerNowShift(PvpTestEventStart(wars) + PVP_TEST_EVENT_START_OFFSET - (long long)time(NULL));
    bool backend_was_enabled = backend_state.enabled;
    backend_state.enabled = true;

    Character red = PvpTestHero("UNIT_A", RARITY_EPIC, FACTION_RED, false, NULL);
    Character blue = PvpTestHero("UNIT_B", RARITY_EPIC, FACTION_BLUE, false, NULL);
    PvpTestGameWithSquad(g, &red, &blue);
    PvpRuleNoticeInitialize(&g->pvp_rule_notice);
    g->screen = SCREEN_PVP_EVENT;
    GameMatchPvp(g, true, GAME_PVP_MATCHMAKING, false, SCREEN_PVP_EVENT);
    assert(!g->pvp_match_waiting && server_actions.count == 0 && PvpRuleNoticeIsOpen(&g->pvp_rule_notice));
    assert(strstr(g->pvp_rule_notice.message, LocGet("HODA_PVP_RULE_CHANGE_SQUAD")));
    PvpRuleNoticeClose(&g->pvp_rule_notice);

    Character other_blue = PvpTestHero("UNIT_C", RARITY_EPIC, FACTION_BLUE, false, NULL);
    PvpTestGameWithSquad(g, &other_blue, &blue);
    PvpRuleNoticeInitialize(&g->pvp_rule_notice);
    g->screen = SCREEN_PVP_EVENT;
    GameMatchPvp(g, true, GAME_PVP_MATCHMAKING, false, SCREEN_PVP_EVENT);
    assert(g->pvp_match_waiting && server_actions.count == 1 && !PvpRuleNoticeIsOpen(&g->pvp_rule_notice));
    int blue_side = 0;
    while (!(wars->rules.sides[blue_side].faction_mask & SimFactionMask(FACTION_BLUE))) blue_side++;
    assert(JsonInt(server_actions.queue[0].fields, "side") == blue_side);
    assert(g->pvp_match_request.side == blue_side);
    ServerActionsPop(&server_actions);

    g->pvp_match_waiting = false;
    g->battle_is_pvp = true;
    g->pvp_event = true;
    g->pvp_match = (GamePvpMatch){.id = 1, .at = ServerNow(), .side = blue_side};
    assert(GameBattleSquadEnters(g) && !PvpRuleNoticeIsOpen(&g->pvp_rule_notice));
    pvp_test_roster[0] = red;
    pvp_test_roster[1] = red;
    assert(!GameBattleSquadEnters(g) && PvpRuleNoticeIsOpen(&g->pvp_rule_notice));
    g->pvp_event = false;
    PvpRuleNoticeClose(&g->pvp_rule_notice);
    assert(GameBattleSquadEnters(g));

    backend_state.enabled = backend_was_enabled;
    ServerNowShift(0);
}

static void TestBattleFeetSitOnPadsWhoseBottomsShareOnePlane(void) {
    float small_feet = BattleFeetY(1.0f);
    float giant_feet = BattleFeetY(2.0f);
    assert(fabsf(small_feet - (BATTLE_MARKER_Y - BATTLE_PREFAB_BASE_DROP + HOME_PAD_HALF_THICK)) < 0.0001f);
    assert(fabsf((small_feet - 2.0f * HOME_PAD_HALF_THICK) - BATTLE_PAD_BOTTOM_Y) < 0.0001f);
    assert(fabsf((giant_feet - 4.0f * HOME_PAD_HALF_THICK) - BATTLE_PAD_BOTTOM_Y) < 0.0001f);
}

static void TestCreatureClipFramesStayOnIdleGround(void) {
    BoneInfo bones[2] = {{.name = "Dragon_Foot", .parent = -1}, {.name = "Dragon_Tail04", .parent = -1}};
    Transform idle_frame[2] = {{.translation = {0.0f, 0.2f, 0.0f}}, {.translation = {0.0f, 0.0f, 0.0f}}};
    Transform jump_frame[2] = {{.translation = {0.0f, 0.9f, 0.0f}}, {.translation = {0.0f, 0.5f, 0.0f}}};
    Transform *idle_poses[1] = {idle_frame};
    Transform *jump_poses[1] = {jump_frame};
    ModelAnimation idle = {.boneCount = 2, .frameCount = 1, .bones = bones, .framePoses = idle_poses};
    ModelAnimation jump = {.boneCount = 2, .frameCount = 1, .bones = bones, .framePoses = jump_poses};
    ClipHoldGroundOfIdle(jump, idle);
    assert(fabsf(jump_frame[0].translation.y - 0.2f) < 0.0001f);
    assert(fabsf(jump_frame[1].translation.y + 0.2f) < 0.0001f);
    assert(UnitClipsHoldGround("client-additional-data/char_pack/c_giant/c_giant_t1_rl.glb"));
    assert(UnitClipsHoldGround("mnt_sw_greywardenknight_t1_rl.glb"));
    assert(!UnitClipsHoldGround("client-additional-data/char_pack/x/hm_sw_advisorcullen_t1_rl.glb"));
    assert(!UnitClipsHoldGround("c_wisp_common_t1_rl.glb"));
}

static void TestBootsSkinnedToTheShinStillStandOnTheGround(void) {
    BoneInfo bones[3] = {
        {.name = "HumanFemale_LeftUpperLeg", .parent = -1},
        {.name = "HumanFemale_LeftLowerLeg", .parent = 0},
        {.name = "HumanFemale_LeftFoot", .parent = 1},
    };
    float rest[9] = {0.0f, 0.9f, 0.0f, 0.0f, 0.4f, 0.0f, 0.0f, 0.0f, 0.1f};
    float idle[9] = {0.0f, 0.8f, 0.0f, 0.0f, 0.3f, 0.0f, 0.0f, -0.1f, 0.1f};
    unsigned char bone_ids[12] = {0, 0, 0, 0, 1, 0, 0, 0, 1, 2, 0, 0};
    float bone_weights[12] = {1, 0, 0, 0, 1, 0, 0, 0, 0.8f, 0.2f, 0, 0};
    Mesh mesh = {
        .vertexCount = 3, .vertices = rest, .animVertices = idle, .boneIds = bone_ids, .boneWeights = bone_weights
    };
    Model model = {.meshCount = 1, .meshes = &mesh, .boneCount = 3, .bones = bones};
    assert(isinf(UnitLowestVertexY(model, false, UnitBoneIsFoot)));
    assert(UnitLowestSoleY(model, false) == 0.0f);
    assert(UnitLowestSoleY(model, true) == -0.1f);
    assert(UnitGroundContactY(model) == -0.1f);

    idle[4] = -0.2f;
    bone_weights[8] = 0.2f;
    bone_weights[9] = 0.8f;
    assert(UnitLowestSoleY(model, true) == -0.1f);

    BoneInfo creature_bones[3] = {
        {.name = "Ogre_Hips", .parent = -1}, {.name = "Ogre_Calf", .parent = 0}, {.name = "Ogre_Claw", .parent = 1}
    };
    model.bones = creature_bones;
    assert(isinf(UnitLowestSoleY(model, true)));
}

static void TestGalleryFxPlayOnTheGalleryCamera(void) {
    HomeBackground scene = {0};
    scene.cam.position = (Vector3){-0.53f, 1.87f, 15.89f};
    scene.gallery_cam.position = (Vector3){-197.80f, 2.40f, 12.29f};
    assert(Vector3Equals(HomeBackgroundViewCamera(&scene).position, scene.cam.position));
    HomeBackgroundSetGalleryView(&scene, true);
    assert(Vector3Equals(HomeBackgroundViewCamera(&scene).position, scene.gallery_cam.position));
}

static void TestStillRootHandsItsSkinToTheMovingHips(void) {
    BoneInfo bones[3] = {
        {.name = "DwarfMale_Root", .parent = -1},
        {.name = "DwarfMale_Pelvis", .parent = 0},
        {.name = "DwarfMale_LeftUpperLeg", .parent = 1},
    };
    Transform rest[3] = {{.rotation = {0, 0, 0, 1}}, {.rotation = {0, 0, 0, 1}}, {.rotation = {0, 0, 0, 1}}};
    Transform crouch[3] = {
        {.rotation = {0, 0, 0, 1}},
        {.translation = {0.0f, -0.4f, 0.0f}, .rotation = {0, 0, 0, 1}},
        {.translation = {0.0f, -0.4f, 0.0f}, .rotation = {0, 0, 0, 1}},
    };
    Transform *idle_poses[2] = {rest, crouch};
    ModelAnimation idle = {.boneCount = 3, .frameCount = 2, .bones = bones, .framePoses = idle_poses};
    unsigned char bone_ids[12] = {0, 1, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0};
    float bone_weights[12] = {0.6f, 0.4f, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};
    Mesh mesh = {.vertexCount = 3, .boneIds = bone_ids, .boneWeights = bone_weights};
    Model model = {.meshCount = 1, .meshes = &mesh, .boneCount = 3, .bones = bones};

    UnitStillRootSkinFollowsItsChild(model, &idle, 1);
    assert(bone_ids[0] == 1 && bone_ids[1] == 1 && bone_ids[4] == 1 && bone_ids[8] == 2);

    bone_ids[0] = 0;
    Transform root_steps[3] = {{.translation = {0.1f, 0, 0}, .rotation = {0, 0, 0, 1}}, crouch[1], crouch[2]};
    Transform *step_poses[2] = {rest, root_steps};
    ModelAnimation step = {.boneCount = 3, .frameCount = 2, .bones = bones, .framePoses = step_poses};
    ModelAnimation clips[2] = {idle, step};
    UnitStillRootSkinFollowsItsChild(model, clips, 2);
    assert(bone_ids[0] == 0);

    bones[2].parent = 0;
    UnitStillRootSkinFollowsItsChild(model, &idle, 1);
    assert(bone_ids[0] == 0);
}

static int TestGlbAssemble(unsigned char *out, const char *json, const float *floats, int float_count) {
    int json_len = (int)strlen(json), json_padded = (json_len + 3) & ~3;
    int bin_len = float_count * (int)sizeof(float);
    int total = GLB_HEADER_SIZE + GLB_CHUNK_HEADER_SIZE + json_padded + GLB_CHUNK_HEADER_SIZE + bin_len;
    uint32_t header[3] = {GLB_MAGIC, 2, (uint32_t)total};
    uint32_t json_chunk[2] = {(uint32_t)json_padded, GLB_JSON_CHUNK};
    uint32_t bin_chunk[2] = {(uint32_t)bin_len, GLB_BIN_CHUNK};
    int at = 0;
    memcpy(out + at, header, sizeof(header));
    at += sizeof(header);
    memcpy(out + at, json_chunk, sizeof(json_chunk));
    at += sizeof(json_chunk);
    memset(out + at, ' ', (size_t)json_padded);
    memcpy(out + at, json, (size_t)json_len);
    at += json_padded;
    memcpy(out + at, bin_chunk, sizeof(bin_chunk));
    at += sizeof(bin_chunk);
    memcpy(out + at, floats, (size_t)bin_len);
    return total;
}

static void TestJointsBehindPlainNodesFollowTheirAnimatedChain(void) {
    static const char *const json =
        "{\"nodes\":[{\"name\":\"Chest\",\"children\":[1]},"
        "{\"name\":\"Neck\",\"translation\":[0,1,0],\"children\":[2]},"
        "{\"name\":\"Head\",\"translation\":[1,0,0],\"children\":[3]},"
        "{\"name\":\"Jaw\",\"translation\":[0,0,1]}],"
        "\"skins\":[{\"joints\":[0,2,3]}],"
        "\"animations\":[{\"channels\":[{\"sampler\":0,\"target\":{\"node\":1,\"path\":\"rotation\"}}],"
        "\"samplers\":[{\"input\":0,\"output\":1,\"interpolation\":\"LINEAR\"}]}],"
        "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\"},"
        "{\"bufferView\":1,\"componentType\":5126,\"count\":2,\"type\":\"VEC4\"}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":8},"
        "{\"buffer\":0,\"byteOffset\":8,\"byteLength\":32}]}";
    float half_turn = sqrtf(0.5f);
    float floats[10] = {0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, half_turn, half_turn};
    unsigned char glb[1024];
    int size = TestGlbAssemble(glb, json, floats, 10);

    GltfSkinDoc doc;
    assert(GltfSkinDocParse(&doc, glb, size));
    assert(doc.bridge_count == 1 && doc.bridges[0].bone == 1 && doc.bridges[0].anchor == 0);

    BoneInfo bones[3] = {{.name = "Chest", .parent = -1}, {.name = "Head", .parent = -1}, {.name = "Jaw", .parent = 1}};
    Quaternion level = QuaternionIdentity();
    Transform first[3] = {
        {Vector3Zero(), level, Vector3One()}, {{1, 0, 0}, level, Vector3One()}, {{1, 0, 1}, level, Vector3One()}
    };
    Transform last[3] = {first[0], first[1], first[2]};
    Transform *poses[60] = {0};
    Transform middle[58][3];
    for (int f = 0; f < 60; f++) poses[f] = f == 0 ? first : f == 59 ? last : middle[f - 1];
    for (int f = 1; f < 59; f++) memcpy(middle[f - 1], first, sizeof(first));
    ModelAnimation clip = {.boneCount = 3, .frameCount = 60, .bones = bones, .framePoses = poses};
    ClipsBridgeJoints(&doc, &clip, 1);

    assert(bones[1].parent == 0 && bones[2].parent == 1);
    assert(Vector3Distance(first[1].translation, (Vector3){1, 1, 0}) < 1e-4f);
    assert(Vector3Distance(first[2].translation, (Vector3){1, 1, 1}) < 1e-4f);
    assert(Vector3Distance(last[1].translation, (Vector3){0, 2, 0}) < 1e-4f);
    assert(Vector3Distance(last[2].translation, (Vector3){0, 2, 1}) < 1e-4f);

    BoneInfo model_bones[3] = {{.parent = -1}, {.parent = -1}, {.parent = 1}};
    BonesBridgeAnchors(&doc, model_bones, 3);
    assert(model_bones[1].parent == 0);
    GltfSkinDocFree(&doc);

    static const char *const chained = "{\"nodes\":[{\"children\":[1]},{}],\"skins\":[{\"joints\":[0,1]}]}";
    size = TestGlbAssemble(glb, chained, floats, 0);
    assert(GltfSkinDocParse(&doc, glb, size) && doc.bridge_count == 0);
    GltfSkinDocFree(&doc);
    assert(!GltfSkinDocParse(&doc, (const unsigned char *)"not a glb file at all", 21));
}

static void TestHangingIdleFeetArePlantedOnTheGround(void) {
    BoneInfo bones[7] = {
        {.name = "DwarfMale_Pelvis", .parent = -1},
        {.name = "DwarfMale_LeftUpperLeg", .parent = 0},
        {.name = "DwarfMale_LeftLowerLeg", .parent = 1},
        {.name = "DwarfMale_LeftFoot", .parent = 2},
        {.name = "DwarfMale_RightUpperLeg", .parent = 0},
        {.name = "DwarfMale_RightLowerLeg", .parent = 4},
        {.name = "DwarfMale_RightFoot", .parent = 5},
    };
    Quaternion level = QuaternionIdentity();
    Transform bind[7] = {
        {{0.0f, 1.0f, 0.0f}, level, {1, 1, 1}},
        {{0.1f, 1.0f, 0.0f}, level, {1, 1, 1}},
        {{0.1f, 0.55f, 0.0f}, level, {1, 1, 1}},
        {{0.1f, 0.1f, 0.0f}, level, {1, 1, 1}},
        {{-0.1f, 1.0f, 0.0f}, level, {1, 1, 1}},
        {{-0.1f, 0.55f, 0.0f}, level, {1, 1, 1}},
        {{-0.1f, 0.1f, 0.0f}, level, {1, 1, 1}},
    };
    Quaternion toes_down = QuaternionFromAxisAngle((Vector3){1.0f, 0.0f, 0.0f}, 0.7f);
    Transform hop[7] = {
        bind[0],
        bind[1],
        {{0.1f, 0.6f, 0.2f}, level, {1, 1, 1}},
        {{0.1f, 0.25f, 0.0f}, toes_down, {1, 1, 1}},
        bind[4],
        {{-0.1f, 0.62f, -0.1f}, level, {1, 1, 1}},
        {{-0.1f, 0.4f, -0.35f}, toes_down, {1, 1, 1}},
    };
    Model model = {.boneCount = 7, .bones = bones, .bindPose = bind};
    UnitLeg legs[2];
    assert(UnitLegFind(model, "Left", 0.0f, &legs[0]) && UnitLegFind(model, "Right", 0.0f, &legs[1]));
    assert(fabsf(legs[0].ankle_height - 0.1f) < 1e-5f && fabsf(legs[0].thigh - 0.45f) < 1e-5f);

    Transform *bind_poses[1] = {bind};
    ModelAnimation standing = {.boneCount = 7, .frameCount = 1, .bones = bones, .framePoses = bind_poses};
    assert(!UnitIdleFootHangs(standing, legs, 0.0f));
    Transform *hop_poses[1] = {hop};
    ModelAnimation hopping = {.boneCount = 7, .frameCount = 1, .bones = bones, .framePoses = hop_poses};
    assert(UnitIdleFootHangs(hopping, legs, 0.0f));

    int bone_order[7] = {0, 1, 2, 3, 4, 5, 6};
    UnitPlantIdleFeet(hopping, bone_order, legs, 0.0f);
    for (int side = 0; side < 2; side++) {
        Transform hip = hop[legs[side].hip], knee = hop[legs[side].knee], ankle = hop[legs[side].ankle];
        assert(fabsf(Vector3Distance(hip.translation, knee.translation) - legs[side].thigh) < 1e-4f);
        assert(fabsf(Vector3Distance(knee.translation, ankle.translation) - legs[side].shin) < 1e-4f);
        assert(fabsf(ankle.rotation.w) > 0.99999f);
    }
    assert(fabsf(hop[3].translation.y - 0.1f) < 0.002f);
    assert(hop[6].translation.y < 0.2f && hop[6].translation.z < -0.3f);

    assert(UnitIsHumanoidRace("client-additional-data/char_pack/dm_dw_cartathug/dm_dw_cartathug_t4_rl.glb"));
    assert(UnitIsHumanoidRace("hf_mw_bethanyhawke_t1_rl.glb"));
    assert(!UnitIsHumanoidRace("client-additional-data/char_pack/c_werewolf/c_werewolf_t4_rl.glb"));
}

static const TutorialStep *TutorialStepAt(Tutorial *t, float step) {
    assert(TutorialJumpTo(t, step));
    return TutorialCurrent(t);
}

static void TestTutorialScriptCoversBothFunnels(void) {
    static Tutorial t;
    if (loc.count == 0) LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
    TutorialLoad(&t);
    assert(t.step_count[TUTORIAL_FUNNEL_MAIN] == 78);
    assert(t.step_count[TUTORIAL_FUNNEL_CONSUME] == 10);
    for (int funnel = 0; funnel < TUTORIAL_FUNNEL_COUNT; funnel++) {
        for (int i = 0; i < t.step_count[funnel]; i++) {
            const TutorialStep *step = &t.steps[funnel][i];
            assert(step->signal != TUTORIAL_SIGNAL_UNSUPPORTED);
            assert(step->event != TUTORIAL_EVENT_COUNT);
            assert(step->action != TUTORIAL_ACTION_UNSUPPORTED);
            assert(
                !step->highlight_required || step->highlight != TUTORIAL_ANCHOR_NONE ||
                step->action == TUTORIAL_ACTION_ABOUT_SCREEN
            );
            assert(!step->text[0] || LocGet(step->text)[0]);
            if (i > 0) assert(step->step > t.steps[funnel][i - 1].step);
        }
    }
    assert(TutorialStepAt(&t, 0.2f)->action == TUTORIAL_ACTION_START_INTRO_BATTLE);
    assert(TutorialStepAt(&t, 1.3f)->highlight == TUTORIAL_ANCHOR_HOME_QUESTS);
    assert(TutorialStepAt(&t, 6.0f)->hold_battle && TutorialStepAt(&t, 6.0f)->highlight_position == 2);
    assert(TutorialStepAt(&t, 103.0f)->funnel_end == TUTORIAL_FUNNEL_END_MAIN);
    assert(TutorialStepAt(&t, 128.0f)->funnel_end == TUTORIAL_FUNNEL_END_CONSUME);
    assert(!TutorialJumpTo(&t, 63.0f));
}

static void TestTutorialScriptsTheTwoLostBattles(void) {
    static Tutorial t;
    TutorialLoad(&t);
    float wins[] = {5.0f, 11.75f, 31.0f, 36.0f, 57.0f, 93.0f};
    float losses[] = {16.0f, 41.0f};
    for (int i = 0; i < (int)(sizeof(wins) / sizeof(wins[0])); i++) {
        TutorialStepAt(&t, wins[i]);
        assert(TutorialWantsVictory(&t));
    }
    for (int i = 0; i < (int)(sizeof(losses) / sizeof(losses[0])); i++) {
        TutorialStepAt(&t, losses[i]);
        assert(!TutorialWantsVictory(&t));
    }
}

static void TestTutorialResumesAtTheSavedRestorePoint(void) {
    static Tutorial t;
    TutorialLoad(&t);
    TutorialResumeMain(&t, &(PlayerTutorial){.restore_step = 19});
    assert(TutorialCurrent(&t)->step == 19.0f);
    TutorialResumeMain(&t, &(PlayerTutorial){0});
    assert(TutorialCurrent(&t)->step == 0.2f);
    TutorialResumeMain(&t, &(PlayerTutorial){.restore_step = 63});
    assert(TutorialCurrent(&t)->step == 0.2f);
}

static void TestTutorialPackRewardsResolve(void) {
    static Tutorial t;
    TutorialLoad(&t);
    cJSON *catalog_root = ProgressionLoadCharacterCatalog();
    cJSON *catalog = cJSON_GetObjectItemCaseSensitive(catalog_root, "characters");
    const char *packs[] = {TUTORIAL_SOLDIER_PACK_ID, TUTORIAL_CHAMPION_PACK_ID, TUTORIAL_CONSUME_PACK_ID};
    for (int i = 0; i < 3; i++) {
        const TutorialPackReward *reward = TutorialPackRewardFor(&t, packs[i]);
        assert(reward && reward->hero_count > 0);
        for (int h = 0; h < reward->hero_count; h++) assert(CatalogFindCharacter(catalog, reward->heroes[h]));
        assert(!reward->rune[0] || RuneDefIndex(reward->rune) >= 0);
    }
    assert(CatalogFindCharacter(catalog, t.giant) && JsonBool(CatalogFindCharacter(catalog, t.giant), "giant"));
    assert(t.gem_pack_gems > 0 && t.gift_hero_count > 0);
    cJSON_Delete(catalog_root);
}

static void TestPlayerNameFollowsTheOriginalRule(void) {
    assert(PlayerNameValid("Knight-Commander Meredith"));
    assert(PlayerNameValid("Морриган"));
    assert(PlayerNameValid("Hawke 2"));
    assert(!PlayerNameValid(""));
    assert(!PlayerNameValid(" Hawke"));
    assert(!PlayerNameValid("Hawke "));
    assert(!PlayerNameValid("Grey_Warden"));
    assert(!PlayerNameValid("Hawke!"));
    assert(!PlayerNameValid("abcdefghijklmnopqrstuvwxyz"));
}

static void TestProgressionKeepsNameAndTutorialState(void) {
    static Player saved, loaded;
    memset(&saved, 0, sizeof(saved));
    memset(&loaded, 0, sizeof(loaded));
    ProgressionInitializePlayerDefaults(&saved);
    ProgressionInitializePlayerDefaults(&loaded);
    for (int q = 0; q < PLAYER_MAX_SQUADS; q++) {
        for (int s = 0; s < SQUAD_SLOT_COUNT; s++) saved.squads[q][s] = loaded.squads[q][s] = -1;
    }
    StrCopy(saved.name, sizeof(saved.name), "Морриган");
    saved.tutorial = (PlayerTutorial){.main_complete = false, .consume_complete = false, .restore_step = 44};
    saved.fast_battles = true;
    const char *path = "/tmp/hod_tutorial_save_test.json";
    assert(ProgressionSaveToPath(&saved, path));
    assert(ProgressionLoadFromPath(&loaded, path));
    assert(!strcmp(loaded.name, "Морриган"));
    assert(!loaded.tutorial.main_complete && !loaded.tutorial.consume_complete && loaded.tutorial.restore_step == 44);
    assert(loaded.fast_battles);

    char *text = LoadFileText(path);
    cJSON *root = cJSON_Parse(text);
    UnloadFileText(text);
    cJSON_DeleteItemFromObjectCaseSensitive(root, "tutorial");
    cJSON_DeleteItemFromObjectCaseSensitive(cJSON_GetObjectItemCaseSensitive(root, "account"), "name");
    char *older = cJSON_Print(root);
    assert(SaveFileText(path, older));
    cJSON_free(older);
    cJSON_Delete(root);
    assert(ProgressionLoadFromPath(&loaded, path));
    assert(loaded.tutorial.main_complete && loaded.tutorial.consume_complete && !loaded.name[0]);
    remove(path);
}

static cJSON *ServerPurchaseResponse(const Player *player, const char *hero, uint64_t instance_id) {
    char *text = ProgressionSerialize(player);
    cJSON *profile = cJSON_Parse(text);
    cJSON_free(text);
    cJSON *account = cJSON_GetObjectItemCaseSensitive(profile, "account");
    cJSON_ReplaceItemInObjectCaseSensitive(account, "gems", cJSON_CreateNumber(player->gems - 30));
    cJSON *roster = cJSON_GetObjectItemCaseSensitive(profile, "roster");
    cJSON *addition = cJSON_CreateObject();
    cJSON_AddStringToObject(addition, "id", hero);
    cJSON_AddNumberToObject(addition, "instance_id", (double)instance_id);
    cJSON_AddStringToObject(addition, "tier", "I");
    cJSON_AddNumberToObject(addition, "level", 1);
    cJSON_AddNumberToObject(addition, "xp", 0);
    cJSON_AddBoolToObject(addition, "ascended", false);
    cJSON_AddNumberToObject(addition, "consume_xp", 0);
    cJSON_AddItemToArray(cJSON_GetObjectItemCaseSensitive(roster, "additions"), addition);
    cJSON_ReplaceItemInObjectCaseSensitive(roster, "next_instance_id", cJSON_CreateNumber((double)instance_id + 1));
    cJSON *runes = cJSON_GetObjectItemCaseSensitive(profile, "runes");
    uint64_t uuid = (uint64_t)cJSON_GetObjectItemCaseSensitive(runes, "next_uuid")->valuedouble;
    if (!uuid) uuid = 1;
    cJSON *rune = cJSON_CreateObject();
    cJSON_AddNumberToObject(rune, "uuid", (double)uuid);
    cJSON_AddStringToObject(rune, "def", "rune-power-2");
    cJSON_AddNumberToObject(rune, "expire_at", 0);
    cJSON_AddNumberToObject(rune, "inventory_expire_at", 4102444800.0);
    cJSON_AddItemToArray(cJSON_GetObjectItemCaseSensitive(runes, "items"), rune);
    cJSON_ReplaceItemInObjectCaseSensitive(runes, "next_uuid", cJSON_CreateNumber((double)uuid + 1));
    cJSON *inventory = cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(profile, "gear"), "inventory");
    cJSON_AddNumberToObject(inventory, GearDefAt(0)->id, 1);
    cJSON *response = cJSON_CreateObject();
    cJSON_AddItemToObject(response, "profile", profile);
    return response;
}

static cJSON *ServerProfileWithHeroLevel(const Player *player, uint64_t instance_id, int level) {
    char *text = ProgressionSerialize(player);
    cJSON *profile = cJSON_Parse(text);
    cJSON_free(text);
    cJSON *roster = cJSON_GetObjectItemCaseSensitive(profile, "roster");
    const char *lists[] = {"starters", "additions"};
    for (int list = 0; list < 2; list++) {
        cJSON *entry;
        cJSON_ArrayForEach(entry, cJSON_GetObjectItemCaseSensitive(roster, lists[list])) {
            if ((uint64_t)cJSON_GetObjectItemCaseSensitive(entry, "instance_id")->valuedouble == instance_id)
                cJSON_ReplaceItemInObjectCaseSensitive(entry, "level", cJSON_CreateNumber(level));
        }
    }
    cJSON *response = cJSON_CreateObject();
    cJSON_AddItemToObject(response, "profile", profile);
    return response;
}

static void ServerActionsTestReset(void) {
    while (server_actions.count > 0) ServerActionsPop(&server_actions);
    cJSON_Delete(server_actions.adopt);
    server_actions.adopt = NULL;
    server_actions.ticket = BACKEND_NO_TICKET;
    server_actions.fetching = false;
    server_actions.refetch = false;
}

static void TestReturnAndTheTopBarWaitForTheBattleStartReply(void) {
    static Game game;
    Game *g = &game;
    memset(g, 0, sizeof(*g));
    bool leave = true;
    HudAction hud = HUD_HOME;
    GameKeepBattleWhileStarting(g, &leave, &hud);
    assert(leave && hud == HUD_HOME && !g->notice.open);

    g->battle_start_waiting = true;
    GameKeepBattleWhileStarting(g, &leave, &hud);
    assert(!leave && hud == HUD_NONE && g->notice.open);
    assert(!strcmp(g->notice.message_key, "BACK_BUTTON_DURING_BATTLE_MESSAGE"));
}

static void TestAStartThatSettledAnUnplayedBattleTakesTheServersHeroesBeforeTheNextFight(void) {
    cJSON *plain = cJSON_Parse("{\"granted\":{\"battle_id\":2,\"seed\":9}}");
    cJSON *settling = cJSON_Parse("{\"granted\":{\"battle_id\":2,\"seed\":9,\"settled\":{\"battle_id\":1}}}");
    assert(!GameBattleStartSettledAnUnplayedBattle(plain) && GameBattleStartSettledAnUnplayedBattle(settling));
    assert(!GameBattleStartSettledAnUnplayedBattle(NULL));
    cJSON_Delete(plain);
    cJSON_Delete(settling);

    static Game game;
    Game *g = &game;
    memset(g, 0, sizeof(*g));
    ProgressionInitializePlayerDefaults(&g->player);
    PlayerLoadRoster(&g->player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    const Character *fighter = PlayerSquadCharacter(&g->player, 0);
    assert(fighter);
    uint64_t instance_id = fighter->instance_id;
    int level = fighter->level;
    g->heroes.card_count = g->heroes.card_capacity = g->player.roster_count;

    ServerActionsTestReset();
    server_actions.adopt = ServerProfileWithHeroLevel(&g->player, instance_id, level + 1);
    GameCatchUpSettledBattle(g);
    assert(server_actions.adopt && PlayerSquadCharacter(&g->player, 0)->level == level);

    g->settled_battle_unseen = true;
    g->battle_play.state = BP_SUMMARY;
    GameCatchUpSettledBattle(g);
    assert(g->settled_battle_unseen && server_actions.adopt && PlayerSquadCharacter(&g->player, 0)->level == level);

    g->battle_play.state = BP_OFF;
    GameCatchUpSettledBattle(g);
    assert(!g->settled_battle_unseen && !server_actions.adopt);
    fighter = PlayerSquadCharacter(&g->player, 0);
    assert(fighter->instance_id == instance_id && fighter->level == level + 1);
    assert(g->battle_squad_index == g->player.current_squad);
    ServerActionsTestReset();
    PlayerUnloadRoster(&g->player);
}

static void TestServerPurchaseProfileReplacesThePlayer(void) {
    static Player player;
    memset(&player, 0, sizeof(player));
    ProgressionInitializePlayerDefaults(&player);
    PlayerLoadRoster(&player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    player.gems = 100;
    int roster_before = player.roster_count;
    int runes_before = player.runes.count;
    uint64_t instance_id = player.next_instance_id + 5;
    cJSON *response = ServerPurchaseResponse(&player, "UNIT_ELVENMAGE", instance_id);

    assert(ProgressionAdoptServerProfile(&player, response));
    assert(player.gems == 70);
    assert(player.roster_count == roster_before + 1);
    const Character *added = &player.roster[player.roster_count - 1];
    assert(!strcmp(added->id, "UNIT_ELVENMAGE") && added->instance_id == instance_id && added->level == 1);
    assert(player.next_instance_id == instance_id + 1);
    assert(player.runes.count == runes_before + 1);
    assert(player.runes.items[player.runes.count - 1].def == RuneDefIndex("rune-power-2"));
    assert(player.gear.counts[0] == 1);
    cJSON_Delete(response);

    cJSON *broken = cJSON_CreateObject();
    assert(!ProgressionAdoptServerProfile(&player, broken));
    assert(player.gems == 70);
    cJSON_Delete(broken);
    PlayerUnloadRoster(&player);
}

static void AssertBattleStartReplaysTheBattle(Game *g, unsigned seed) {
    cJSON *fields = GameBattleStartFields(g);
    assert(fields);
    cJSON *replay = cJSON_CreateObject();
    cJSON_AddNumberToObject(replay, "seed", seed);
    cJSON_AddItemToObject(replay, "player", cJSON_Duplicate(cJSON_GetObjectItemCaseSensitive(fields, "squad"), true));
    cJSON_AddItemToObject(replay, "enemy", cJSON_Duplicate(cJSON_GetObjectItemCaseSensitive(fields, "enemy"), true));
    cJSON_AddItemToObject(
        replay, "changer", cJSON_Duplicate(cJSON_GetObjectItemCaseSensitive(fields, "changer"), true)
    );
    if (g->battle.enemy_roster.stat_budget) cJSON_AddBoolToObject(replay, "stat_budget", true);
    cJSON *catalog_root = BattleReplayCatalogLoad();
    BattleReplayOutcome outcome;
    assert(BattleReplayRun(cJSON_GetObjectItemCaseSensitive(catalog_root, "characters"), replay, &outcome));

    static BattleSim played;
    BattleSimRun(&played, &g->player, &g->battle.enemy_roster, seed);
    char timeline[BATTLE_REPLAY_DIGEST_HEX];
    BattleReplayDigest(&played, timeline);
    assert(outcome.won == played.player_won && outcome.actions == played.action_count);
    assert(!strcmp(outcome.timeline, timeline));

    cJSON_Delete(catalog_root);
    cJSON_Delete(replay);
    cJSON_Delete(fields);
}

static Character FortifyTestHero(const cJSON *catalog, const char *id, Tier tier) {
    static Ability ability;
    Character ch;
    CharacterParse(CatalogFindCharacter(catalog, id), &ch, &ability);
    ch.tier = tier;
    ch.level = 1;
    ConsumeNormalizeCharacter(&ch);
    return ch;
}

static FortifyChild FortifyTestChild(const char *id, Tier tier, bool ascended) {
    FortifyChild child = {.tier = tier, .ascended = ascended};
    StrCopy(child.id, sizeof(child.id), id);
    return child;
}

static void AssertFortifyBonus(
    const Character *parent, int slot, FortifyChild child, FortifyStat stat, int rarity, int faction, int tier
) {
    FortifyBonus bonus = FortifySlotBonus(parent, slot, &child);
    assert(FortifySlotDefAt(parent, slot)->stat == stat);
    assert(bonus.rarity == rarity && bonus.faction == faction && bonus.tier == tier);
}

static void TestFortifyTablesCarryThe544Rules(void) {
    FortifyCatalogEnsure();
    assert(fortify_catalog.faction_bonus == 0.125f);
    assert(fortify_catalog.rarity_tier_bonus[RARITY_LEGENDARY - 1][TIER_IV] == 1.0f);
    assert(fortify_catalog.rarity_tier_bonus[RARITY_MYTHIC - 1][TIER_IV] == 1.24f);
    static const int remove_costs[RARITY_MYTHIC] = {5, 5, 5, 5, 15, 30};
    assert(memcmp(fortify_catalog.remove_gem_cost, remove_costs, sizeof(remove_costs)) == 0);
    assert(FortifyHeroFind("UNIT_ELVENMAGE") && !FortifyHeroFind("UNIT_DOES_NOT_EXIST"));
}

static void TestFortifyBonusesFollowThe544Calculator(void) {
    cJSON *root = CharacterCatalogAddCustomHeroes(JsonLoadFile(HOD_CACHE "characters.json"));
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");

    Character elven_mage = FortifyTestHero(catalog, "UNIT_ELVENMAGE", TIER_IV);
    AssertFortifyBonus(
        &elven_mage, 0, FortifyTestChild("UNIT_REDIRONMAGE", TIER_II, false), FORTIFY_STAT_HEALTH, 68, 0, 7
    );
    elven_mage = FortifyTestHero(catalog, "UNIT_ELVENMAGE", TIER_II);
    for (int ascended = 0; ascended <= 1; ascended++)
        AssertFortifyBonus(
            &elven_mage, 1, FortifyTestChild("UNIT_ELVENMAGE", TIER_IV, ascended), FORTIFY_STAT_POWER, 16, 3, 5
        );
    Character wanderer = FortifyTestHero(catalog, "UNIT_APOSTATEWANDERER", TIER_III);
    AssertFortifyBonus(
        &wanderer, 3, FortifyTestChild("UNIT_CASSANDRAPENTAGHAST", TIER_I, false), FORTIFY_STAT_POWER, 49, 0, 0
    );
    Character golem = FortifyTestHero(catalog, "UNIT_INFERNOGOLEM", TIER_IV);
    GearApplyAscension(&golem);
    AssertFortifyBonus(&golem, 2, FortifyTestChild("UNIT_OGRE", TIER_III, false), FORTIFY_STAT_HEALTH, 218, 33, 44);

    int power = CharacterStatPower(&golem), health = CharacterStatHealth(&golem);
    golem.fortify[2] = FortifyTestChild("UNIT_OGRE", TIER_III, false);
    golem.fortify[1] = FortifyTestChild("UNIT_ELVENMAGE", TIER_I, false);
    int power_bonus = FortifyBonusTotal(FortifySlotBonus(&golem, 1, &golem.fortify[1]));
    assert(power_bonus > 0 && FortifyBonusPower(&golem) == power_bonus && FortifyBonusHealth(&golem) == 295);
    assert(CharacterStatPower(&golem) == power + power_bonus && CharacterStatHealth(&golem) == health + 295);
    assert(CharacterLevelPower(&golem) == power && CharacterLevelHealth(&golem) == health);
    cJSON_Delete(root);
}

static void TestStatBudgetCountsFortifyOnTopOfAGrownHero(void) {
    cJSON *root = CharacterCatalogAddCustomHeroes(JsonLoadFile(HOD_CACHE "characters.json"));
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    Character golem = FortifyTestHero(catalog, "UNIT_INFERNOGOLEM", TIER_IV);
    golem.tier = golem.max_tier;
    golem.level = golem.stats[golem.tier].max_level;
    int grown_power = CharacterStatPower(&golem), grown_health = CharacterStatHealth(&golem);
    int plain_power = grown_power, plain_health = grown_health;
    StatBudgetApply(&TEST_STAT_BUDGET, &golem, &plain_power, &plain_health);

    golem.fortify[2] = FortifyTestChild("UNIT_OGRE", TIER_III, false);
    golem.fortify[1] = FortifyTestChild("UNIT_ELVENMAGE", TIER_I, false);
    int fortified_power = CharacterStatPower(&golem), fortified_health = CharacterStatHealth(&golem);
    assert(fortified_power > grown_power && fortified_health > grown_health);
    StatBudgetStats grown = StatBudgetGrownStats(&golem);
    assert(grown.power == grown_power && grown.health == grown_health);
    int power = fortified_power, health = fortified_health;
    StatBudgetApply(&TEST_STAT_BUDGET, &golem, &power, &health);
    assert(power > plain_power && health > plain_health);
    assert(abs(power * grown_power - plain_power * fortified_power) <= fortified_power + grown_power);
    assert(abs(health * grown_health - plain_health * fortified_health) <= fortified_health + grown_health);
    cJSON_Delete(root);
}

static void TestStatBudgetCapsGearApartFromAuras(void) {
    static StatBudget capped;
    capped = TEST_STAT_BUDGET;
    capped.aura_cap_pct = 50;
    capped.gear_cap_pct = 30;
    assert(StatBudgetCappedGearPct(&capped, 80.0f) == 30.0f);
    assert(StatBudgetCappedGearPct(&capped, 20.0f) == 20.0f);
    assert(StatBudgetCappedGearPct(&capped, -20.0f) == -20.0f);
    assert(StatBudgetCappedGearPct(&capped, -40.0f) == -30.0f);

    GearTestReset();
    int power_item = GearTestDef(GEAR_STAT_POWER, 80, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int health_item = GearTestDef(GEAR_STAT_HEALTH, 20, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    static Character abelas;
    static Ability ability;
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    CharacterParse(CatalogFindCharacter((cJSON *)catalog, "UNIT_ABELAS"), &abelas, &ability);
    abelas.tier = abelas.max_tier;
    abelas.level = 1;
    abelas.gear.defs[0] = (short)(power_item + 1);
    abelas.gear.defs[1] = (short)(health_item + 1);
    static SimUnit units[SIM_UNIT_COUNT];
    PassiveManifestEnsure();
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        SimUnitsInit(units, 0, slot, slot == 0 ? &abelas : NULL, NULL);
        SimUnitsInit(units, 1, slot, NULL, NULL);
    }
    int own_power = units[0].power, own_health = units[0].max_health;
    SimUnitsBattleStartPassives(units, &capped);
    assert(units[0].power == (int)lroundf(own_power * (1.0f + (50.0f + 30.0f) / 100.0f)));
    assert(units[0].max_health >= (int)lroundf(own_health * 1.2f));

    SimUnitsInit(units, 0, 0, &abelas, NULL);
    SimUnitsBattleStartPassives(units, NULL);
    assert(units[0].power > (int)lroundf(own_power * (1.0f + (50.0f + 80.0f) / 100.0f)));
    cJSON_Delete(root);
    GearTestReset();
}

static void TestStatBudgetTurnsFlatResistIntoPercent(void) {
    assert(StatBudgetFlatResistPct(&TEST_STAT_BUDGET, 2500) == 10);
    assert(StatBudgetFlatResistPct(&TEST_STAT_BUDGET, 1000) == 4);
    assert(StatBudgetFlatResistPct(&TEST_STAT_BUDGET, 249) == 0);

    GearTestReset();
    int plate = GearTestDef(GEAR_STAT_RAW_DAMAGE_RESIST, 2500, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int ward = GearTestDef(GEAR_STAT_DAMAGE_RESIST, 15, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    BattleSim s = {.rng = 5};
    Character attacker = {0}, target = {0};
    Ability abilities[2];
    target.gear.defs[0] = (short)(plate + 1);
    target.gear.defs[1] = (short)(ward + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 10000);
    GearTestUnit(&s, &target, &abilities[1], 1, 2, 10000);
    SimUnitsBattleStartPassives(s.units, NULL);
    int idx = SQUAD_SLOT_COUNT + 2;
    assert(SimMitigatedDamage(&s, &s.units[2], &s.units[idx], 3000) == 425);
    assert(SimMitigatedDamage(&s, &s.units[2], &s.units[idx], 2000) == SIM_RUNE_SHIELDED_HIT_MIN_DAMAGE);
    s.stat_budget = &TEST_STAT_BUDGET;
    assert(SimMitigatedDamage(&s, &s.units[2], &s.units[idx], 3000) == 2250);
    assert(SimMitigatedDamage(&s, &s.units[2], &s.units[idx], 2000) == 1500);
    GearTestReset();
}

static void TestStatBudgetSharesOutWhatOneItemGivesAtBattleStart(void) {
    static StatBudget capped;
    capped = TEST_STAT_BUDGET;
    capped.gear_item_cap_pct = 40;
    GearTestReset();
    int banner = GearTestDef(GEAR_STAT_POWER, 10, GEAR_ON_BATTLE, PASSIVE_SCOPE_ALLIES, GEAR_BASIS_BASE);
    int blade = GearTestDef(GEAR_STAT_POWER, 30, GEAR_ON_BATTLE, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int hex = GearTestDef(GEAR_STAT_POWER, -20, GEAR_ON_BATTLE, PASSIVE_SCOPE_ENEMIES, GEAR_BASIS_BASE);
    int aegis = GearTestDef(GEAR_STAT_RAW_DAMAGE_RESIST, 2500, GEAR_ON_BATTLE, PASSIVE_SCOPE_ALLIES, GEAR_BASIS_BASE);
    int charm = GearTestDef(GEAR_STAT_STUN_RESIST, 30, GEAR_ON_BATTLE, PASSIVE_SCOPE_ALLIES, GEAR_BASIS_BASE);

    static BattleSim s;
    static Character allies[SQUAD_SLOT_LARGE], foes[SQUAD_SLOT_LARGE];
    static Ability abilities[2 * SQUAD_SLOT_LARGE];
    memset(&s, 0, sizeof(s));
    memset(allies, 0, sizeof(allies));
    memset(foes, 0, sizeof(foes));
    allies[0].gear.defs[0] = (short)(banner + 1);
    allies[1].gear.defs[0] = (short)(blade + 1);
    allies[2].gear.defs[0] = (short)(hex + 1);
    allies[3].gear.defs[0] = (short)(aegis + 1);
    allies[3].gear.defs[1] = (short)(charm + 1);
    for (int slot = 0; slot < SQUAD_SLOT_LARGE; slot++) {
        GearTestUnit(&s, &allies[slot], &abilities[slot], 0, slot, 10000);
        GearTestUnit(&s, &foes[slot], &abilities[SQUAD_SLOT_LARGE + slot], 1, slot, 10000);
    }
    SimUnitsBattleStartPassives(s.units, &capped);
    assert(s.units[0].power == 1100 && s.units[2].power == 1100 && s.units[3].power == 1100);
    assert(s.units[1].power == 1400);
    assert(s.units[SQUAD_SLOT_COUNT].power == 900 && s.units[SQUAD_SLOT_COUNT + 3].power == 900);
    assert(s.units[0].gear.raw_damage_resist == 2500 && s.units[3].gear.raw_damage_resist == 2500);
    assert(s.units[0].gear.stun_resist_pct == 30);

    static Character fifth;
    static Ability fifth_ability;
    memset(&fifth, 0, sizeof(fifth));
    GearTestUnit(&s, &fifth, &fifth_ability, 0, SQUAD_SLOT_LARGE, 10000);
    for (int slot = 0; slot < SQUAD_SLOT_LARGE; slot++)
        GearTestUnit(&s, &allies[slot], &abilities[slot], 0, slot, 10000);
    SimUnitsBattleStartPassives(s.units, &capped);
    assert(s.units[0].power == 1080 && s.units[SQUAD_SLOT_LARGE].power == 1080);
    assert(s.units[1].power == 1380);
    assert(s.units[0].gear.raw_damage_resist == 2000 && s.units[0].gear.stun_resist_pct == 30);

    for (int slot = 0; slot < SQUAD_SLOT_LARGE; slot++)
        GearTestUnit(&s, &allies[slot], &abilities[slot], 0, slot, 10000);
    GearTestUnit(&s, &fifth, &fifth_ability, 0, SQUAD_SLOT_LARGE, 10000);
    SimUnitsBattleStartPassives(s.units, NULL);
    assert(s.units[0].power == 1100 && s.units[1].power == 1400);
    assert(s.units[0].gear.raw_damage_resist == 2500);
    GearTestReset();
}

static void TestStatBudgetMetersWhatOneItemsTriggersGive(void) {
    static StatBudget metered;
    metered = TEST_STAT_BUDGET;
    metered.gear_trigger_cap_pct = 30;
    GearTestReset();
    int salve = GearTestDef(GEAR_STAT_HEALTH, 25, GEAR_ON_SELF_HIT, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    int rally = GearTestDef(GEAR_STAT_POWER, 20, GEAR_ON_ALLY_HIT, PASSIVE_SCOPE_ALLIES, GEAR_BASIS_BASE);

    static BattleSim s;
    static Character attacker, target, friend;
    static Ability abilities[3];
    memset(&s, 0, sizeof(s));
    memset(&attacker, 0, sizeof(attacker));
    memset(&target, 0, sizeof(target));
    memset(&friend, 0, sizeof(friend));
    s.rng = 5;
    target.gear.defs[0] = (short)(salve + 1);
    friend.gear.defs[0] = (short)(rally + 1);
    GearTestUnit(&s, &attacker, &abilities[0], 0, 2, 100000);
    GearTestUnit(&s, &target, &abilities[1], 1, 2, 100000);
    GearTestUnit(&s, &friend, &abilities[2], 1, 3, 100000);
    abilities[0].target = TARGET_ALL;
    s.units[2].crit_pct = 0.0f;
    s.stat_budget = &metered;
    int hit_idx = SQUAD_SLOT_COUNT + 2, friend_idx = SQUAD_SLOT_COUNT + 3;
    s.units[hit_idx].health = 40000;

    GearTestSwing(&s, 2);
    assert(s.units[hit_idx].health == 40000 - 1000 + 25000);
    assert(s.units[hit_idx].power == 1150 && s.units[friend_idx].power == 1150);
    GearTestSwing(&s, 2);
    assert(s.units[hit_idx].health == 64000 - 1000 + 5000);
    assert(s.units[hit_idx].power == 1150 && s.units[friend_idx].power == 1150);
    GearTestSwing(&s, 2);
    assert(s.units[hit_idx].health == 68000 - 1000);

    GearTestUnit(&s, &target, &abilities[1], 1, 2, 100000);
    GearTestUnit(&s, &friend, &abilities[2], 1, 3, 100000);
    s.units[hit_idx].health = 99500;
    GearTestSwing(&s, 2);
    assert(s.units[hit_idx].health == 100000);
    assert(s.units[hit_idx].gear_trigger_worth[0] == StatBudgetShareOfStat(1500, 100000));

    GearTestUnit(&s, &target, &abilities[1], 1, 2, 100000);
    GearTestUnit(&s, &friend, &abilities[2], 1, 3, 100000);
    s.stat_budget = NULL;
    s.units[hit_idx].health = 40000;
    GearTestSwing(&s, 2);
    GearTestSwing(&s, 2);
    assert(s.units[hit_idx].health == 40000 - 2000 + 50000);
    assert(s.units[hit_idx].power == 1800 && s.units[friend_idx].power == 1800);
    GearTestReset();
}

static void TestFortifyMaximaMatchThe5xCatalog(void) {
    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    int checked = 0;
    const cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, (cJSON *)catalog) {
        const cJSON *tiers = cJSON_GetObjectItemCaseSensitive((cJSON *)entry, "tiers");
        for (int tier = 0; tier < TIER_COUNT; tier++) {
            const cJSON *row = cJSON_GetObjectItemCaseSensitive((cJSON *)tiers, TIER_NAMES[tier]);
            const cJSON *max_power = cJSON_GetObjectItemCaseSensitive((cJSON *)row, "max_fortify_power");
            const cJSON *max_health = cJSON_GetObjectItemCaseSensitive((cJSON *)row, "max_fortify_health");
            if (!cJSON_IsNumber(max_power) || !cJSON_IsNumber(max_health)) continue;
            Character ch = FortifyTestHero(catalog, JsonStr(entry, "id"), (Tier)tier);
            assert(FortifyMaxBonus(&ch, FORTIFY_STAT_POWER) == max_power->valueint);
            assert(FortifyMaxBonus(&ch, FORTIFY_STAT_HEALTH) == max_health->valueint);
            checked++;
        }
    }
    assert(checked > 2000);
    cJSON_Delete(root);
}

static void TestFortifyMergesTiersLikeThe544Slot(void) {
    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    Character parent = FortifyTestHero(catalog, "UNIT_ELVENMAGE", TIER_IV);
    Character same = FortifyTestHero(catalog, "UNIT_REDIRONMAGE", TIER_I);
    Character other = FortifyTestHero(catalog, "UNIT_OGRE", TIER_II);

    FortifyChild placed = FortifyMergedChild(&parent, 0, &same);
    assert(!strcmp(placed.id, "UNIT_REDIRONMAGE") && placed.tier == TIER_I && !placed.ascended);
    parent.fortify[0] = placed;
    assert(FortifyMergedChild(&parent, 0, &same).tier == TIER_II);
    parent.fortify[0].tier = TIER_II;
    assert(FortifyMergedChild(&parent, 0, &same).tier == TIER_III);
    FortifyChild replaced = FortifyMergedChild(&parent, 0, &other);
    assert(!strcmp(replaced.id, "UNIT_OGRE") && replaced.tier == TIER_II);

    Character ascended = same;
    GearApplyAscension(&ascended);
    FortifyChild merged = FortifyMergedChild(&parent, 0, &ascended);
    assert(merged.tier == TIER_III && merged.ascended);
    parent.fortify[0] = merged;
    assert(FortifyMergedChild(&parent, 0, &same).ascended);

    parent.fortify[0].tier = TIER_IV;
    assert(FortifyReplacementBlocked(&parent, 0, &same) && FortifyReplacementBlocked(&parent, 0, &ascended));
    assert(!FortifyReplacementBlocked(&parent, 0, &other));
    cJSON_Delete(root);
}

static void TestFortifySlotsUnlockWithConsumeLevel(void) {
    cJSON *root = JsonLoadFile(HOD_CACHE "characters.json");
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    Character ch = FortifyTestHero(catalog, "UNIT_ELVENMAGE", TIER_I);
    assert(ch.consume_level == 1 && FortifySlotsUnlocked(&ch) == 2);
    const ConsumeProfile *profile = ConsumeProfileFor(&ch);
    ch.consume_xp = ConsumeXpForLevel(profile->consume_table, 4);
    ConsumeNormalizeCharacter(&ch);
    assert(FortifySlotsUnlocked(&ch) == 3);
    ch.consume_xp = ConsumeXpForLevel(profile->consume_table, profile->consume_table->count);
    ConsumeNormalizeCharacter(&ch);
    assert(FortifySlotsUnlocked(&ch) == FORTIFY_SLOT_COUNT);
    cJSON_Delete(root);
}

static void TestPlayerFortifyConsumesTheChildren(void) {
    Player player = TestStarterPlayer();
    cJSON *root = CharacterCatalogAddCustomHeroes(JsonLoadFile(HOD_CACHE "characters.json"));
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    int parent = -1, first_child = -1, second_child = -1, locked_child = -1;
    ConsumeTestAdd(&player, catalog, "UNIT_ELVENMAGE", &parent);
    ConsumeTestAdd(&player, catalog, "UNIT_REDIRONMAGE", &first_child);
    ConsumeTestAdd(&player, catalog, "UNIT_OGRE", &second_child);
    ConsumeTestAdd(&player, catalog, "UNIT_APOSTATEWANDERER", &locked_child);
    int squad_member = PlayerSquadUnitAt(&player, player.current_squad, 0);
    assert(squad_member >= 0);
    uint64_t parent_id = player.roster[parent].instance_id;
    int roster_before = player.roster_count;

    FortifyPlacement squad[] = {{0, squad_member}};
    assert(PlayerFortify(&player, parent, squad, 1) < 0);
    FortifyPlacement locked[] = {{2, locked_child}};
    assert(PlayerFortify(&player, parent, locked, 1) < 0);
    FortifyPlacement twice[] = {{0, first_child}, {1, first_child}};
    assert(PlayerFortify(&player, parent, twice, 2) < 0);
    assert(player.roster_count == roster_before);

    FortifyPlacement placements[] = {{0, first_child}, {1, second_child}};
    cJSON *action = FortifyServerAction(&player, parent, placements, 2);
    assert(!strcmp(JsonStr(action, "action"), "fortify"));
    assert((uint64_t)cJSON_GetObjectItemCaseSensitive(action, "parent")->valuedouble == parent_id);
    const cJSON *slots = cJSON_GetObjectItemCaseSensitive(action, "slots");
    assert(cJSON_GetArraySize(slots) == 2 && JsonInt(cJSON_GetArrayItem(slots, 1), "index") == 1);
    assert(
        (uint64_t)cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(slots, 1), "unit")->valuedouble ==
        player.roster[second_child].instance_id
    );
    cJSON_Delete(action);

    int power = CharacterStatPower(&player.roster[parent]), health = CharacterStatHealth(&player.roster[parent]);
    int kept = PlayerFortify(&player, parent, placements, 2);
    assert(kept >= 0 && player.roster[kept].instance_id == parent_id && player.roster_count == roster_before - 2);
    const Character *fortified = &player.roster[kept];
    assert(!strcmp(fortified->fortify[0].id, "UNIT_REDIRONMAGE") && !strcmp(fortified->fortify[1].id, "UNIT_OGRE"));
    assert(FortifyHasChildren(fortified) && FortifyFilledCount(fortified) == 2);
    assert(
        CharacterStatHealth(fortified) == health + FortifyBonusHealth(fortified) && FortifyBonusHealth(fortified) > 0
    );
    assert(CharacterStatPower(fortified) == power + FortifyBonusPower(fortified) && FortifyBonusPower(fortified) > 0);
    for (int i = 0; i < player.roster_count; i++) assert(strcmp(player.roster[i].id, "UNIT_OGRE") != 0);

    cJSON_Delete(root);
    PlayerUnloadRoster(&player);
}

static void TestPlayerRemoveFortifyReturnsHeroesForGems(void) {
    Player player = TestStarterPlayer();
    cJSON *root = CharacterCatalogAddCustomHeroes(JsonLoadFile(HOD_CACHE "characters.json"));
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    int parent = -1;
    Character *ch = ConsumeTestAdd(&player, catalog, "UNIT_ELVENMAGE", &parent);
    ch->fortify[0] = FortifyTestChild("UNIT_REDIRONMAGE", TIER_II, false);
    ch->fortify[3] = FortifyTestChild("UNIT_OGRE", TIER_III, true);
    assert(FortifyRemoveCost(ch, 0) == 5 && FortifyRemoveCost(ch, 3) == 5);
    assert(FortifyRemoveCost(ch, FORTIFY_REMOVE_ALL) == 10);

    cJSON *action = FortifyRemoveServerAction(&player, parent, FORTIFY_REMOVE_ALL);
    assert(!strcmp(JsonStr(action, "action"), "remove_fortify") && JsonInt(action, "index") == FORTIFY_REMOVE_ALL);
    cJSON_Delete(action);

    player.gems = 9;
    int roster_before = player.roster_count;
    assert(PlayerRemoveFortify(&player, parent, FORTIFY_REMOVE_ALL, NULL) == 0);
    assert(player.gems == 9 && player.roster_count == roster_before && FortifyFilledCount(ch) == 2);
    assert(PlayerRemoveFortify(&player, parent, 5, NULL) == 0);

    uint64_t next_instance = player.next_instance_id;
    int first = -1;
    assert(PlayerRemoveFortify(&player, parent, 3, &first) == 1);
    assert(player.gems == 4 && player.roster_count == roster_before + 1 && first == roster_before);
    const Character *returned = &player.roster[first];
    assert(!strcmp(returned->id, "UNIT_OGRE") && returned->tier == TIER_III && returned->ascended);
    assert(returned->rarity == RARITY_UNCOMMON && returned->level == 1 && returned->instance_id == next_instance);
    assert(ConsumeProgressionLevelOfTier(ConsumeProfileFor(returned), TIER_III) + 1 <= returned->consume_level);
    assert(!FortifySlotFilled(&player.roster[parent], 3) && FortifySlotFilled(&player.roster[parent], 0));

    assert(PlayerRemoveFortify(&player, parent, FORTIFY_REMOVE_ALL, &first) == 0);
    player.gems = 5;
    assert(PlayerRemoveFortify(&player, parent, FORTIFY_REMOVE_ALL, &first) == 1 && player.gems == 0);
    assert(!FortifyHasChildren(&player.roster[parent]));
    cJSON_Delete(root);
    PlayerUnloadRoster(&player);
}

static void TestFortifySlotsTravelThroughSavesAndBattles(void) {
    const char *path = "tests/fortify_save_test.dat";
    static Game game;
    Game *g = &game;
    ProgressionInitializePlayerDefaults(&g->player);
    PlayerLoadRoster(&g->player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    int hero = PlayerSquadUnitAt(&g->player, g->player.current_squad, 0);
    Character *ch = &g->player.roster[hero];
    ch->fortify[0] = FortifyTestChild("UNIT_REDIRONMAGE", TIER_II, false);
    ch->fortify[1] = FortifyTestChild("UNIT_OGRE", TIER_IV, true);
    ch->fortify[7] = FortifyTestChild("UNIT_ELVENMAGE", TIER_I, false);

    cJSON *slots = FortifyChildrenJson(ch);
    assert(cJSON_GetArraySize(slots) == 3);
    const cJSON *ogre = cJSON_GetArrayItem(slots, 1);
    assert(JsonInt(ogre, "slot") == 1 && !strcmp(JsonStr(ogre, "tier"), "IV") && JsonBool(ogre, "ascended"));
    assert(!cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(slots, 0), "ascended"));
    cJSON_Delete(slots);
    Character blank = *ch;
    assert(FortifyChildrenLoad(&blank, NULL) && !FortifyHasChildren(&blank));
    cJSON *bad = cJSON_Parse(
        "[{\"slot\":2,\"id\":\"UNIT_OGRE\",\"tier\":\"IV\"},{\"slot\":2,\"id\":\"UNIT_OGRE\",\"tier\":\"I\"}]"
    );
    assert(!FortifyChildrenLoad(&blank, bad) && !FortifyHasChildren(&blank));
    cJSON_Delete(bad);

    assert(ProgressionSaveToPath(&g->player, path));
    Player loaded = {0};
    ProgressionInitializePlayerDefaults(&loaded);
    PlayerLoadRoster(&loaded, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    assert(ProgressionLoadFromPath(&loaded, path));
    assert(memcmp(loaded.roster[hero].fortify, ch->fortify, sizeof(ch->fortify)) == 0);
    PlayerUnloadRoster(&loaded);
    remove(path);

    BattleRosterLoad(
        &g->battle.enemy_roster, "data/campaign_rosters.json", HOD_CACHE "characters.json", "PVE_MAP_01", 2
    );
    g->battle_map_index = 0;
    g->battle_node_index = 1;
    cJSON *fields = GameBattleStartFields(g);
    const cJSON *unit = cJSON_GetArrayItem(
        cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(fields, "squad"), "units"), 0
    );
    assert(cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(unit, "fortify")) == 3);
    cJSON_Delete(fields);
    for (unsigned seed = 1; seed <= 4; seed++) AssertBattleStartReplaysTheBattle(g, seed);

    SimUnit units[SIM_UNIT_COUNT];
    SimUnitsInit(units, 0, 2, ch, NULL);
    assert(units[2].start_power == CharacterLevelPower(ch) + FortifyBonusPower(ch));
    assert(units[2].max_health == CharacterLevelHealth(ch) + FortifyBonusHealth(ch));
    assert(FortifyBonusHealth(ch) > 0 && FortifyBonusPower(ch) > 0);
    PlayerUnloadRoster(&g->player);
}

static void TestBattleStartSendsTheBattleTheClientPlays(void) {
    static Game game;
    Game *g = &game;
    ProgressionInitializePlayerDefaults(&g->player);
    PlayerLoadRoster(&g->player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    long long now = RuneNow();
    uint64_t uuid = RuneGrant(&g->player.runes, RuneDefIndex("rune-power-1"), now);
    assert(uuid && RuneActivate(&g->player.runes, g->player.current_squad, 0, uuid, now) == RUNE_ASSIGN_OK);
    for (int r = 0; r < g->player.roster_count; r++) g->player.roster[r].level = 1 + r;

    BattleRosterLoad(
        &g->battle.enemy_roster, "data/campaign_rosters.json", HOD_CACHE "characters.json", "PVE_MAP_01", 2
    );
    g->battle_map_index = 0;
    g->battle_node_index = 1;
    cJSON *fields = GameBattleStartFields(g);
    assert(!strcmp(JsonStr(fields, "mode"), "campaign") && JsonInt(fields, "node") == 1);
    assert(cJSON_GetObjectItemCaseSensitive(fields, "squad_index")->valueint == g->player.current_squad);
    const cJSON *rune_ids = cJSON_GetObjectItemCaseSensitive(fields, "rune_ids");
    assert(cJSON_GetArraySize(rune_ids) == 1 && (uint64_t)cJSON_GetArrayItem(rune_ids, 0)->valuedouble == uuid);
    const cJSON *squad_runes =
        cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(fields, "squad"), "runes");
    assert(!strcmp(cJSON_GetArrayItem(squad_runes, 0)->valuestring, "rune-power-1"));
    cJSON_Delete(fields);
    for (unsigned seed = 1; seed <= 8; seed++) AssertBattleStartReplaysTheBattle(g, seed);

    g->battle_is_pvp = true;
    g->pvp_event = true;
    g->pvp_match = (GamePvpMatch){.id = 7, .at = ServerNow()};
    GamePvpMatchRequest event = {.event = true, .bot = GAME_PVP_MATCHMAKING};
    g->pvp_opponent = GameLocalOpponent(g, &event, g->pvp_match.at);
    PvpOpponentRoster(&g->battle.enemy_roster, &g->pvp_opponent);
    g->battle.enemy_roster.game_changer = &PvpEventForCycle(PvpEventCycle(g->pvp_match.at))->changer;
    fields = GameBattleStartFields(g);
    assert(JsonInt(fields, "match") == 7 && JsonBool(fields, "event"));
    assert(!cJSON_GetObjectItemCaseSensitive(fields, "opponent"));
    assert(cJSON_IsObject(cJSON_GetObjectItemCaseSensitive(fields, "changer")));
    cJSON_Delete(fields);
    for (unsigned seed = 1; seed <= 8; seed++) AssertBattleStartReplaysTheBattle(g, seed);

    g->pvp_event = false;
    g->pvp_revenge_at = 1234;
    fields = GameBattleStartFields(g);
    const cJSON *opponent = cJSON_GetObjectItemCaseSensitive(fields, "opponent");
    assert(!strcmp(JsonStr(opponent, "kind"), "revenge") && JsonInt(fields, "revenge_at") == 1234);
    assert((unsigned)cJSON_GetObjectItemCaseSensitive(opponent, "seed")->valuedouble == g->pvp_opponent.seed);
    assert(!cJSON_GetObjectItemCaseSensitive(fields, "match"));
    cJSON_Delete(fields);
    PlayerUnloadRoster(&g->player);
}

#define TEST_GROWN_RIVAL_CONSUME_XP 40000
#define TEST_GROWN_RIVAL_REPLY                                                                                         \
    "{\"id\":\"champion\",\"name\":\"Varric\",\"level\":40,\"trophies\":900,\"banners\":640,\"hero_builds\":true,"     \
    "\"units\":[{\"slot\":0,\"id\":\"UNIT_VIVIENNE\",\"tier\":\"II\",\"level\":9,\"consume_xp\":40000,"                \
    "\"ascended\":true,\"gear\":[\"templar_shield\",\"\",\"winterweight\",\"\",\"\"],"                                 \
    "\"fortify\":[{\"slot\":0,\"id\":\"UNIT_ELVENMAGE\",\"tier\":\"II\"},"                                             \
    "{\"slot\":4,\"id\":\"UNIT_VIVIENNE\",\"tier\":\"I\",\"ascended\":true}]},"                                        \
    "{\"slot\":1,\"id\":\"UNIT_ELVENMAGE\",\"tier\":\"I\",\"level\":2,\"consume_xp\":0,\"ascended\":false,"            \
    "\"gear\":[\"\",\"\",\"\",\"\",\"\"],\"fortify\":[]},"                                                             \
    "{\"slot\":2,\"id\":\"UNIT_ELVENMAGE\",\"tier\":\"I\",\"level\":2,\"consume_xp\":0,\"ascended\":false,"            \
    "\"gear\":[\"gear-that-does-not-exist\",\"\",\"\",\"\",\"\"],\"fortify\":[]}],"                                    \
    "\"runes\":[\"rune-power-1\"]}"

static void TestAdoptDuelReply(Game *g, const char *reply_text) {
    cJSON *reply = cJSON_Parse(reply_text);
    assert(reply);
    GuildHandleDuel(&g->guild, reply);
    cJSON_Delete(reply);
    g->pvp_opponent = GameDuelOpponent(g);
    PvpOpponentRoster(&g->battle.enemy_roster, &g->pvp_opponent);
}

static void TestADuelIsFoughtAgainstTheRivalsHeroBuilds(void) {
    static Game game;
    Game *g = &game;
    memset(g, 0, sizeof(*g));
    ProgressionInitializePlayerDefaults(&g->player);
    PlayerLoadRoster(&g->player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    GuildInitialize(&g->guild);
    g->battle_is_pvp = true;

    TestAdoptDuelReply(g, TEST_RIVAL_SQUAD_REPLY);
    static BattleRoster bare;
    bare = g->battle.enemy_roster;
    assert(!g->guild.duel.hero_builds && !bare.hero_builds && bare.present[0]);
    assert(!bare.chars[0].ascended && !GearHasEquipped(&bare.chars[0]) && !FortifyHasChildren(&bare.chars[0]));
    cJSON *fields = GameBattleStartFields(g);
    const cJSON *claimed = cJSON_GetObjectItemCaseSensitive(fields, "enemy");
    const cJSON *unit = cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(claimed, "units"), 0);
    assert(!cJSON_GetObjectItemCaseSensitive(claimed, "hero_builds"));
    assert(!cJSON_GetObjectItemCaseSensitive(unit, "gear") && !cJSON_GetObjectItemCaseSensitive(unit, "consume_xp"));
    cJSON_Delete(fields);
    for (unsigned seed = 1; seed <= 4; seed++) AssertBattleStartReplaysTheBattle(g, seed);

    TestAdoptDuelReply(g, TEST_GROWN_RIVAL_REPLY);
    const BattleRoster *enemy = &g->battle.enemy_roster;
    const Character *grown = &enemy->chars[0];
    assert(g->guild.duel.hero_builds && g->guild.duel.unit_count == 2);
    assert(g->pvp_opponent.banners == 640 && g->pvp_opponent.from_leaderboard);
    assert(enemy->hero_builds && enemy->present[0] && enemy->present[1] && !enemy->present[2]);
    assert(grown->ascended && grown->tier == TIER_II && grown->level == 9);
    assert(grown->consume_xp == TEST_GROWN_RIVAL_CONSUME_XP && grown->crit_chance > bare.chars[0].crit_chance);
    assert(GearInSlot(grown, 0) == GearDefAt(GearDefIndex("templar_shield")) && !GearInSlot(grown, 1));
    assert(GearInSlot(grown, 2) == GearDefAt(GearDefIndex("winterweight")));
    assert(FortifyFilledCount(grown) == 2 && grown->fortify[4].ascended && grown->fortify[0].tier == TIER_II);
    assert(
        CharacterStatPower(grown) + CharacterStatHealth(grown) >
        CharacterStatPower(&bare.chars[0]) + CharacterStatHealth(&bare.chars[0])
    );
    assert(enemy->rune_def_count == 1 && enemy->rune_defs[0] == RuneDefIndex("rune-power-1"));

    fields = GameBattleStartFields(g);
    assert(!strcmp(JsonStr(fields, "duel"), "champion"));
    claimed = cJSON_GetObjectItemCaseSensitive(fields, "enemy");
    assert(
        JsonBool(claimed, "hero_builds") && cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(claimed, "units")) == 2
    );
    unit = cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(claimed, "units"), 0);
    const cJSON *gear = cJSON_GetObjectItemCaseSensitive(unit, "gear");
    const cJSON *fortify = cJSON_GetObjectItemCaseSensitive(unit, "fortify");
    assert(JsonBool(unit, "ascended") && JsonInt(unit, "consume_xp") == TEST_GROWN_RIVAL_CONSUME_XP);
    assert(JsonInt(unit, "level") == 9 && !cJSON_GetObjectItemCaseSensitive(unit, "instance_id"));
    assert(cJSON_GetArraySize(gear) == GEAR_SLOT_CAPACITY);
    assert(!strcmp(cJSON_GetArrayItem(gear, 0)->valuestring, "templar_shield"));
    assert(!strcmp(cJSON_GetArrayItem(gear, 1)->valuestring, ""));
    assert(!strcmp(cJSON_GetArrayItem(gear, 2)->valuestring, "winterweight"));
    assert(cJSON_GetArraySize(fortify) == 2 && JsonInt(cJSON_GetArrayItem(fortify, 1), "slot") == 4);
    assert(JsonBool(cJSON_GetArrayItem(fortify, 1), "ascended"));
    unit = cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(claimed, "units"), 1);
    assert(cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(unit, "gear")) == GEAR_SLOT_CAPACITY);
    assert(!cJSON_GetObjectItemCaseSensitive(unit, "fortify") && !JsonBool(unit, "ascended"));
    cJSON_Delete(fields);
    for (unsigned seed = 1; seed <= 8; seed++) AssertBattleStartReplaysTheBattle(g, seed);

    static SimUnit grown_units[SIM_UNIT_COUNT], bare_units[SIM_UNIT_COUNT];
    BattleSimPreview(grown_units, &g->player, enemy);
    bare.rune_def_count = enemy->rune_def_count;
    memcpy(bare.rune_defs, enemy->rune_defs, sizeof(bare.rune_defs));
    BattleSimPreview(bare_units, &g->player, &bare);
    const SimUnit *fielded = &grown_units[SQUAD_SLOT_COUNT], *undressed = &bare_units[SQUAD_SLOT_COUNT];
    assert(fielded->present && undressed->present);
    assert(fielded->max_health + fielded->start_power > undressed->max_health + undressed->start_power);
    assert(fielded->crit_pct > undressed->crit_pct);
    PlayerUnloadRoster(&g->player);
}

static void TestPvpMatchAsksTheServerForTheOpponent(void) {
    GamePvpMatchRequest ladder = {.bot = GAME_PVP_MATCHMAKING};
    cJSON *fields = GamePvpMatchFields(&ladder);
    assert(!strcmp(JsonStr(fields, "action"), "pvp_match") && !JsonBool(fields, "event"));
    assert(!cJSON_GetObjectItemCaseSensitive(fields, "bot") && !cJSON_GetObjectItemCaseSensitive(fields, "next"));
    assert(JsonBool(fields, "players"));
    cJSON_Delete(fields);

    GamePvpMatchRequest next = {.event = true, .bot = GAME_PVP_MATCHMAKING, .next = true};
    fields = GamePvpMatchFields(&next);
    assert(JsonBool(fields, "event") && JsonBool(fields, "next") && !cJSON_GetObjectItemCaseSensitive(fields, "bot"));
    assert(!cJSON_GetObjectItemCaseSensitive(fields, "players"));
    cJSON_Delete(fields);

    GamePvpMatchRequest chosen = {.event = true, .bot = 0};
    fields = GamePvpMatchFields(&chosen);
    assert(cJSON_IsNumber(cJSON_GetObjectItemCaseSensitive(fields, "bot")) && JsonInt(fields, "bot") == 0);
    cJSON_Delete(fields);

    chosen.event = false;
    fields = GamePvpMatchFields(&chosen);
    assert(!cJSON_GetObjectItemCaseSensitive(fields, "players"));
    cJSON_Delete(fields);
}

#define TEST_MATCHED_PLAYER_REPLY                                                                                      \
    "{\"match\":{\"id\":9,\"bot\":0,\"squad\":0,\"level\":40,\"trophies\":900,\"seed\":77,\"player\":\"champion\"},"        \
    "\"rival\":" TEST_GROWN_RIVAL_REPLY "}"

static void TestAMatchedPlayerIsFoughtThroughTheMatch(void) {
    static Game game;
    Game *g = &game;
    memset(g, 0, sizeof(*g));
    ProgressionInitializePlayerDefaults(&g->player);
    PlayerLoadRoster(&g->player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    g->battle_is_pvp = true;
    g->player.pvp.trophies = 800;

    cJSON *granted = cJSON_Parse(TEST_MATCHED_PLAYER_REPLY);
    PvpOpponent offered;
    assert(GameMatchedOpponent(granted, g->player.pvp.trophies, &offered));
    GamePvpMatchRequest ladder = {.bot = GAME_PVP_MATCHMAKING, .return_screen = SCREEN_PVP_HUB};
    GameTakePvpMatch(g, offered, (GamePvpMatch){.id = 9, .at = ServerNow()}, &ladder);
    const PvpOpponent *rival = &g->pvp_opponent;
    assert(rival->duel && !rival->from_leaderboard && g->pvp_can_next && GameFacesMatchedPlayer(g));
    assert(!strcmp(PvpOpponentName(rival), "Varric") && rival->seed == 77 && rival->level == 40);
    assert(rival->gain == PvpTrophyGain(800, 900) && rival->loss == PvpTrophyLoss(800, 900));

    PvpOpponentRoster(&g->battle.enemy_roster, rival);
    assert(g->battle.enemy_roster.hero_builds && g->battle.enemy_roster.chars[0].ascended);
    cJSON *fields = GameBattleStartFields(g);
    assert(JsonInt(fields, "match") == 9 && !JsonBool(fields, "event"));
    assert(!cJSON_GetObjectItemCaseSensitive(fields, "duel"));
    assert(JsonBool(cJSON_GetObjectItemCaseSensitive(fields, "enemy"), "hero_builds"));
    cJSON_Delete(fields);
    for (unsigned seed = 1; seed <= 4; seed++) AssertBattleStartReplaysTheBattle(g, seed);

    PlayerPvpBattle fought = PvpRecordAttack(&g->player.pvp, rival, true, ServerNow());
    assert(!strcmp(fought.opponent_id, "champion") && !strcmp(fought.opponent, "Varric"));
    assert(PvpAttackCooldownLeft(&g->player.pvp, "champion", ServerNow()) > 0);

    cJSON_ReplaceItemInObject(cJSON_GetObjectItemCaseSensitive(granted, "rival"), "units", cJSON_CreateArray());
    assert(!GameMatchedOpponent(granted, 800, &offered));
    cJSON_DeleteItemFromObject(granted, "rival");
    assert(GameMatchedOpponent(granted, 800, &offered) && !offered.duel && offered.bot == 0);
    cJSON_Delete(granted);
    PlayerUnloadRoster(&g->player);
}

static void GameTestSettlePvpMatch(cJSON *reply) {
    ServerActionsPop(&server_actions);
    server_actions.reply_tag = SERVER_REPLY_PVP_MATCH;
    server_actions.reply = reply;
}

static const PvpEvent *PvpTestOpenEvent(void) {
    const PvpEventRules *rules = &PvpTableEnsure()->events;
    for (int i = 0; i < rules->catalog_count; i++)
        if (!rules->catalog[i].rules.active) return &rules->catalog[i];
    assert(false);
    return NULL;
}

static void TestPvpMatchWaitsForTheServersReply(void) {
    static Game game;
    Game *g = &game;
    memset(g, 0, sizeof(*g));
    ProgressionInitializePlayerDefaults(&g->player);
    bool backend_was_enabled = backend_state.enabled;
    backend_state.enabled = true;
    ServerNowShift(PvpTestEventStart(PvpTestOpenEvent()) + PVP_TEST_EVENT_START_OFFSET - (long long)time(NULL));

    g->screen = SCREEN_PVP_EVENT;
    GameMatchPvp(g, true, 3, false, SCREEN_PVP_EVENT);
    GameMatchPvp(g, false, GAME_PVP_MATCHMAKING, false, SCREEN_PVP_HUB);
    assert(g->pvp_match_waiting && g->screen == SCREEN_PVP_EVENT && server_actions.count == 1);
    const ServerActionEntry *entry = &server_actions.queue[0];
    assert(entry->tag == SERVER_REPLY_PVP_MATCH && !strcmp(JsonStr(entry->fields, "action"), "pvp_match"));
    assert(JsonBool(entry->fields, "event") && JsonInt(entry->fields, "bot") == 3);

    GameTestSettlePvpMatch(NULL);
    GamePollPvpMatch(g);
    assert(!g->pvp_match_waiting && g->screen == SCREEN_PVP_EVENT && !g->battle_is_pvp);

    g->screen = SCREEN_PVP_HUB;
    GameMatchPvp(g, false, GAME_PVP_MATCHMAKING, false, SCREEN_PVP_HUB);
    assert(g->pvp_match_waiting && server_actions.count == 1);
    g->screen = SCREEN_HOME;
    PvpOpponent offered = PvpOpponentGenerate(1, 0, 20000, 11);
    cJSON *reply = cJSON_CreateObject();
    cJSON *match = cJSON_AddObjectToObject(cJSON_AddObjectToObject(reply, "granted"), "match");
    cJSON_AddNumberToObject(match, "id", 4);
    cJSON_AddNumberToObject(match, "bot", offered.bot);
    cJSON_AddNumberToObject(match, "squad", offered.squad);
    cJSON_AddNumberToObject(match, "level", offered.level);
    cJSON_AddNumberToObject(match, "trophies", offered.trophies);
    cJSON_AddNumberToObject(match, "seed", offered.seed);
    GameTestSettlePvpMatch(reply);
    GamePollPvpMatch(g);
    assert(!g->pvp_match_waiting && g->screen == SCREEN_HOME && !g->battle_is_pvp && g->pvp_match.id == 0);
    assert(ServerActionsDrained());

    backend_state.enabled = backend_was_enabled;
    ServerNowShift(0);
}

static void TestPvpOpponentFromServerMatchRebuildsTheBot(void) {
    PvpOpponent expected = PvpOpponentFromBot(3, 20, 400, 20000, 0x9E3779B1u);
    cJSON *match = cJSON_CreateObject();
    cJSON_AddNumberToObject(match, "id", 5);
    cJSON_AddNumberToObject(match, "bot", expected.bot);
    cJSON_AddNumberToObject(match, "squad", expected.squad);
    cJSON_AddNumberToObject(match, "level", expected.level);
    cJSON_AddNumberToObject(match, "trophies", expected.trophies);
    cJSON_AddNumberToObject(match, "seed", expected.seed);
    PvpOpponent rebuilt;
    assert(PvpOpponentFromServerMatch(match, 400, &rebuilt));
    assert(memcmp(&rebuilt, &expected, sizeof(rebuilt)) == 0);

    cJSON_ReplaceItemInObject(match, "bot", cJSON_CreateNumber(PvpTableEnsure()->bot_count));
    assert(!PvpOpponentFromServerMatch(match, 400, &rebuilt));
    cJSON_ReplaceItemInObject(match, "bot", cJSON_CreateNumber(expected.bot));
    cJSON_ReplaceItemInObject(match, "squad", cJSON_CreateNumber(-1));
    assert(!PvpOpponentFromServerMatch(match, 400, &rebuilt));
    cJSON_ReplaceItemInObject(match, "squad", cJSON_CreateNumber(expected.squad));
    cJSON_DeleteItemFromObject(match, "seed");
    assert(!PvpOpponentFromServerMatch(match, 400, &rebuilt));
    assert(!PvpOpponentFromServerMatch(NULL, 400, &rebuilt));
    cJSON_Delete(match);
}

static int ExpeditionTestDef(const char *id) {
    int def = ExpeditionIndexById(id);
    assert(def >= 0);
    return def;
}

#define TIMED_QUEST_TEST_DAY 20402LL
#define TIMED_QUEST_TEST_NOON (TIMED_QUEST_TEST_DAY * TIMED_QUEST_SECONDS_PER_DAY + 43200LL)

static int TimedQuestTestSlot(const char *id) {
    for (int slot = 0; slot < TimedQuestSlotCount(); slot++)
        if (!strcmp(TimedQuestSlotAt(slot)->id, id)) return slot;
    assert(false);
    return TIMED_QUEST_NONE;
}

static void TestTimedQuestCatalogFollowsTheTable(void) {
    if (loc.count == 0) LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
    assert(TimedQuestCatalogLoad(TIMED_QUESTS_PATH) && TimedQuestsAvailable());
    assert(TimedQuestUnlockLevel() == 3 && TimedQuestDailySwaps() == 1);
    assert(TimedQuestSlotCount() == 5 && TimedQuestWeeklyCount() == 5);
    assert(TimedQuestChestCount(TIMED_QUEST_DAILY) == 3 && TimedQuestChestCount(TIMED_QUEST_WEEKLY) == 2);
    assert(TimedQuestMaxPoints(TIMED_QUEST_DAILY) == 100 && TimedQuestMaxPoints(TIMED_QUEST_WEEKLY) == 100);
    int daily_points = 0;
    for (int slot = 0; slot < TimedQuestSlotCount(); slot++) daily_points += TimedQuestSlotAt(slot)->quests[0].points;
    assert(daily_points == TimedQuestMaxPoints(TIMED_QUEST_DAILY));
    for (int period = 0; period < TIMED_QUEST_PERIOD_COUNT; period++)
        for (int i = 0; i < TimedQuestChestCount((TimedQuestPeriod)period); i++) {
            const TimedQuestChest *chest = TimedQuestChestAt((TimedQuestPeriod)period, i);
            assert(ResourceExists(chest->fallback));
        }
    for (int stat = 0; stat < TIMED_QUEST_STAT_COUNT; stat++) {
        const TimedQuestStatText *text = TimedQuestText((TimedQuestStat)stat);
        if (!text->title_key[0]) continue;
        assert(ResourceExists(text->icon));
        assert(LocGet(text->title_key)[0] && LocGet(text->description_key)[0]);
    }
    assert(!TimedQuestCatalogLoad("data/missing_timed_quests.json") && !TimedQuestsAvailable());
    assert(TimedQuestCatalogLoad(TIMED_QUESTS_PATH));
}

static void TestTimedQuestDaysTurnAtUtcMidnightAndWeeksOnMonday(void) {
    assert(TimedQuestDay(86399) == 0 && TimedQuestDay(86400) == 1 && TimedQuestDay(-1) == -1);
    assert(
        TimedQuestWeek(3 * TIMED_QUEST_SECONDS_PER_DAY) == 0 && TimedQuestWeek(4 * TIMED_QUEST_SECONDS_PER_DAY) == 1
    );
    assert(TimedQuestResetIn(TIMED_QUEST_DAILY, TIMED_QUEST_TEST_NOON) == 43200);
    assert(
        TimedQuestWeek(TIMED_QUEST_TEST_NOON) != TimedQuestWeek(TIMED_QUEST_TEST_NOON - TIMED_QUEST_SECONDS_PER_DAY)
    );
    assert(TimedQuestResetIn(TIMED_QUEST_WEEKLY, TIMED_QUEST_TEST_NOON) == 6 * TIMED_QUEST_SECONDS_PER_DAY + 43200);
    long long monday = TIMED_QUEST_TEST_DAY * TIMED_QUEST_SECONDS_PER_DAY;
    assert(TimedQuestResetIn(TIMED_QUEST_WEEKLY, monday) == 7 * TIMED_QUEST_SECONDS_PER_DAY);
}

static void TestTimedQuestDailyPicksMatchTheServer(void) {
    static const int expected[][5] = {{1, 1, 2, 1, 0}, {0, 1, 2, 2, 2}, {1, 0, 0, 1, 0}};
    PlayerTimedQuests q = {0};
    for (int day = 0; day < 3; day++) {
        TimedQuestsRoll(&q, (20400LL + day) * TIMED_QUEST_SECONDS_PER_DAY);
        for (int slot = 0; slot < 5; slot++) assert(TimedQuestDailyPool(&q, slot) == expected[day][slot]);
    }
    TimedQuestsRoll(&q, TIMED_QUEST_TEST_NOON);
    assert(!strcmp(TimedQuestDailyAt(&q, TimedQuestTestSlot("campaign"))->id, "d_campaign_5"));
    assert(!strcmp(TimedQuestDailyAt(&q, TimedQuestTestSlot("pvp"))->id, "d_pvp_fight_3"));
}

static void TestTimedQuestCountsResetDailyAndWeekly(void) {
    PlayerTimedQuests q = {0};
    long long monday = TIMED_QUEST_TEST_DAY * TIMED_QUEST_SECONDS_PER_DAY;
    TimedQuestsRecordBattle(&q, TIMED_QUEST_BATTLE_PVP, true, 4, true, monday);
    TimedQuestsRecordBattle(&q, TIMED_QUEST_BATTLE_CAMPAIGN, false, 1, false, monday + 60);
    assert(q.counts[TIMED_QUEST_DAILY][TIMED_QUEST_STAT_PVP_WINS] == 1);
    assert(q.counts[TIMED_QUEST_DAILY][TIMED_QUEST_STAT_PVP_BATTLES] == 1);
    assert(q.counts[TIMED_QUEST_DAILY][TIMED_QUEST_STAT_BATTLE_WINS] == 1);
    assert(q.counts[TIMED_QUEST_DAILY][TIMED_QUEST_STAT_CAMPAIGN_WINS] == 0);
    assert(q.counts[TIMED_QUEST_DAILY][TIMED_QUEST_STAT_CRITS] == 5);
    assert(q.counts[TIMED_QUEST_DAILY][TIMED_QUEST_STAT_FACTION_HITS] == 1);
    assert(q.counts[TIMED_QUEST_WEEKLY][TIMED_QUEST_STAT_ACTIVE_DAYS] == 1);

    long long tuesday = monday + TIMED_QUEST_SECONDS_PER_DAY;
    TimedQuestsRecordBattle(&q, TIMED_QUEST_BATTLE_NEXUS, true, 0, false, tuesday);
    assert(q.counts[TIMED_QUEST_DAILY][TIMED_QUEST_STAT_PVP_WINS] == 0);
    assert(q.counts[TIMED_QUEST_DAILY][TIMED_QUEST_STAT_NEXUS_WINS] == 1);
    assert(q.counts[TIMED_QUEST_WEEKLY][TIMED_QUEST_STAT_PVP_WINS] == 1);
    assert(q.counts[TIMED_QUEST_WEEKLY][TIMED_QUEST_STAT_BATTLE_WINS] == 2);
    assert(q.counts[TIMED_QUEST_WEEKLY][TIMED_QUEST_STAT_ACTIVE_DAYS] == 2);

    TimedQuestsRoll(&q, monday + 7 * TIMED_QUEST_SECONDS_PER_DAY);
    assert(q.counts[TIMED_QUEST_WEEKLY][TIMED_QUEST_STAT_BATTLE_WINS] == 0 && q.week == TimedQuestWeek(monday) + 1);
}

static Player TimedQuestTestPlayer(void) {
    Player p = TestStarterPlayer();
    p.level = TimedQuestUnlockLevel();
    p.timed_quests = (PlayerTimedQuests){0};
    GearCatalogEnsure();
    RuneCatalogEnsure();
    return p;
}

static void TestTimedQuestClaimsPayOnceAndFillTheChestTrack(void) {
    Player p = TimedQuestTestPlayer();
    PlayerTimedQuests *q = &p.timed_quests;
    int campaign = TimedQuestTestSlot("campaign"), pvp = TimedQuestTestSlot("pvp");
    p.level = TimedQuestUnlockLevel() - 1;
    for (int i = 0; i < 5; i++)
        TimedQuestsRecordBattle(q, TIMED_QUEST_BATTLE_CAMPAIGN, true, 0, false, TIMED_QUEST_TEST_NOON);
    assert(!TimedQuestClaimDaily(&p, campaign, TIMED_QUEST_TEST_NOON) && TimedQuestsClaimableCount(&p) == 0);
    p.level = TimedQuestUnlockLevel();
    assert(TimedQuestDailyClaimable(q, campaign) && TimedQuestsClaimableCount(&p) == 1);
    int gold = p.gold;
    assert(TimedQuestClaimDaily(&p, campaign, TIMED_QUEST_TEST_NOON));
    assert(p.gold == gold + 900 && TimedQuestDailyClaimed(q, campaign) && !TimedQuestDailyClaimable(q, campaign));
    assert(!TimedQuestClaimDaily(&p, campaign, TIMED_QUEST_TEST_NOON) && p.gold == gold + 900);
    assert(
        TimedQuestPoints(q, TIMED_QUEST_DAILY) == 20 &&
        q->counts[TIMED_QUEST_WEEKLY][TIMED_QUEST_STAT_DAILY_QUESTS] == 1
    );
    assert(!TimedQuestChestReached(q, TIMED_QUEST_DAILY, 0));
    assert(!TimedQuestClaimDaily(&p, pvp, TIMED_QUEST_TEST_NOON));

    int gems = p.gems;
    for (int i = 0; i < 3; i++)
        TimedQuestsRecordBattle(q, TIMED_QUEST_BATTLE_PVP, true, 0, false, TIMED_QUEST_TEST_NOON);
    assert(TimedQuestClaimDaily(&p, pvp, TIMED_QUEST_TEST_NOON) && p.gems == gems + 2);
    assert(TimedQuestChestOpenable(q, TIMED_QUEST_DAILY, 0) && TimedQuestsClaimableCount(&p) == 1);
    ExpeditionReward reward = TimedQuestOpenChest(&p, TIMED_QUEST_DAILY, 0, TIMED_QUEST_TEST_NOON);
    assert(reward.gold == 1000 && !ExpeditionRewardHasItems(&reward) && q->chests_opened[TIMED_QUEST_DAILY][0]);
    assert(TimedQuestCheckChest(&p, TIMED_QUEST_DAILY, 0) == TIMED_QUEST_CHEST_OPENED);
    assert(TimedQuestCheckChest(&p, TIMED_QUEST_DAILY, 1) == TIMED_QUEST_CHEST_LOCKED);

    TimedQuestsRoll(q, TIMED_QUEST_TEST_NOON + TIMED_QUEST_SECONDS_PER_DAY);
    assert(TimedQuestPoints(q, TIMED_QUEST_DAILY) == 0 && !q->chests_opened[TIMED_QUEST_DAILY][0]);
    assert(q->counts[TIMED_QUEST_WEEKLY][TIMED_QUEST_STAT_DAILY_QUESTS] == 2);
}

static void TestTimedQuestSwapsOneUnfinishedQuestADay(void) {
    Player p = TimedQuestTestPlayer();
    PlayerTimedQuests *q = &p.timed_quests;
    int campaign = TimedQuestTestSlot("campaign"), pvp = TimedQuestTestSlot("pvp");
    TimedQuestsRoll(q, TIMED_QUEST_TEST_NOON);
    const char *before = TimedQuestDailyAt(q, pvp)->id;
    assert(TimedQuestSwap(&p, pvp, TIMED_QUEST_TEST_NOON));
    assert(strcmp(TimedQuestDailyAt(q, pvp)->id, before) != 0 && q->swaps_used == 1);
    assert(!TimedQuestCanSwap(q, campaign) && !TimedQuestSwap(&p, campaign, TIMED_QUEST_TEST_NOON));
    cJSON *swap = TimedQuestSwapAction(pvp);
    assert(!strcmp(JsonStr(swap, "action"), "quest_swap") && !strcmp(JsonStr(swap, "slot"), "pvp"));
    cJSON_Delete(swap);

    TimedQuestsRoll(q, TIMED_QUEST_TEST_NOON + TIMED_QUEST_SECONDS_PER_DAY);
    for (int i = 0; i < 6; i++)
        TimedQuestsRecordBattle(
            q, TIMED_QUEST_BATTLE_CAMPAIGN, true, 0, false, TIMED_QUEST_TEST_NOON + TIMED_QUEST_SECONDS_PER_DAY
        );
    assert(TimedQuestDailyClaimable(q, campaign) && !TimedQuestCanSwap(q, campaign));
}

static void TestTimedQuestHeroChestsNeedRosterRoom(void) {
    Player p = TimedQuestTestPlayer();
    PlayerTimedQuests *q = &p.timed_quests;
    TimedQuestsRoll(q, TIMED_QUEST_TEST_NOON);
    for (int i = 0; i < TimedQuestWeeklyCount(); i++) q->weekly_claimed[i] = true;
    int capacity = p.roster_capacity;
    p.roster_capacity = p.roster_count;
    assert(TimedQuestCheckChest(&p, TIMED_QUEST_WEEKLY, 1) == TIMED_QUEST_CHEST_ROSTER_FULL);
    assert(TimedQuestOpenChest(&p, TIMED_QUEST_WEEKLY, 1, TIMED_QUEST_TEST_NOON).gems == 0);
    p.roster_capacity = capacity;
    int roster = p.roster_count, gems = p.gems;
    ExpeditionReward reward = TimedQuestOpenChest(&p, TIMED_QUEST_WEEKLY, 1, TIMED_QUEST_TEST_NOON);
    assert(reward.hero_count == 1 && reward.rune_count == 1 && p.roster_count == roster + 1 && p.gems == gems + 15);
    Rarity rarity = p.roster[reward.heroes[0]].rarity;
    assert(rarity == RARITY_EPIC || rarity == RARITY_LEGENDARY);
    cJSON *chest = TimedQuestChestAction(TIMED_QUEST_WEEKLY, 1);
    assert(!strcmp(JsonStr(chest, "action"), "quest_chest") && !strcmp(JsonStr(chest, "chest"), "weekly_chest_2"));
    cJSON_Delete(chest);
}

static void TestTimedQuestsSurviveSaveAndLoad(void) {
    Player p = TimedQuestTestPlayer();
    PlayerTimedQuests *q = &p.timed_quests;
    int heroes = TimedQuestTestSlot("heroes");
    TimedQuestsCount(q, TIMED_QUEST_STAT_CONSUMED, 5, TIMED_QUEST_TEST_NOON);
    TimedQuestsCount(q, TIMED_QUEST_STAT_SUMMONED, 2, TIMED_QUEST_TEST_NOON);
    assert(TimedQuestClaimDaily(&p, heroes, TIMED_QUEST_TEST_NOON));
    assert(TimedQuestSwap(&p, TimedQuestTestSlot("pvp"), TIMED_QUEST_TEST_NOON));
    q->weekly_claimed[2] = true;
    q->chests_opened[TIMED_QUEST_WEEKLY][0] = true;
    cJSON *json = TimedQuestsSave(q);
    PlayerTimedQuests loaded;
    TimedQuestsLoad(json, &loaded);
    assert(memcmp(&loaded, q, sizeof(loaded)) == 0);
    cJSON *claimed = cJSON_GetObjectItemCaseSensitive(json, "daily_claimed");
    cJSON_AddItemToArray(claimed, cJSON_CreateString("no_such_quest"));
    TimedQuestsLoad(json, &loaded);
    assert(memcmp(&loaded, q, sizeof(loaded)) == 0);
    cJSON_Delete(json);
}

static void TestExpeditionCatalogFollowsTheTable(void) {
    assert(ExpeditionCatalogLoad(EXPEDITIONS_PATH) && ExpeditionsAvailable());
    int kinds[EXPEDITION_KIND_MYTHIC + 1] = {0};
    for (int def = 0; def < ExpeditionCount(); def++) kinds[ExpeditionAt(def)->kind]++;
    assert(kinds[EXPEDITION_KIND_CLASSIC] == 10 && ExpeditionUnlockLevel() == 3);
    assert(
        kinds[EXPEDITION_KIND_STORY] >= 36 && kinds[EXPEDITION_KIND_STORY] <= 64 && kinds[EXPEDITION_KIND_MYTHIC] > 0
    );
    assert(ExpeditionPoolOf(EXPEDITION_KIND_DAILY)->picks == 1 && ExpeditionPoolOf(EXPEDITION_KIND_WEEKLY)->picks == 3);
    assert(ExpeditionPoolOf(EXPEDITION_KIND_DAILY)->count == kinds[EXPEDITION_KIND_DAILY]);
    assert(ExpeditionPoolOf(EXPEDITION_KIND_WEEKLY)->count == kinds[EXPEDITION_KIND_WEEKLY]);
    const ExpeditionDef *ostagar = ExpeditionAt(ExpeditionTestDef("fb_ostagar"));
    const ExpeditionDef *wilds = ExpeditionAt(ExpeditionTestDef("fb_korcari_wilds"));
    assert(ostagar->previous == EXPEDITION_NONE && wilds->previous == ExpeditionTestDef("fb_ostagar"));
    assert(wilds->chain == ostagar->chain && wilds->chapter == 1 && ExpeditionChainCount() > 0);
    assert(!ExpeditionUsesSlot(ExpeditionAt(ExpeditionTestDef("dl_elfroot"))) && ExpeditionUsesSlot(ostagar));
    assert(ExpeditionSlotsUnlocked(1) == 0 && ExpeditionSlotsUnlocked(3) == 1 && ExpeditionSlotsUnlocked(8) == 2);
    assert(ExpeditionSlotsUnlocked(40) == EXPEDITION_SLOT_CAPACITY && ExpeditionNextSlotLevel(40) == 0);
    assert(ExpeditionNextSlotLevel(8) == 15);
    const ExpeditionDef *patrol = ExpeditionAt(ExpeditionTestDef("lothering"));
    assert(patrol->minutes == 15 && patrol->party == 1 && ExpeditionDurationSeconds(patrol) == 900);
    assert(patrol->bonus.kind == EXPEDITION_TRAIT_GROUP && !strcmp(patrol->bonus.group, "Ferelden"));
    assert(ExpeditionGreatSuccessAmount(120, true) == 180 && ExpeditionGreatSuccessAmount(120, false) == 120);
    assert(ExpeditionHeroDropLimit(ExpeditionAt(ExpeditionTestDef("tevinter"))) == 1);
    assert(ExpeditionHeroDropLimit(patrol) == 0);
    assert(!ExpeditionCatalogLoad("data/missing_expeditions.json") && !ExpeditionsAvailable());
    assert(ExpeditionCatalogLoad(EXPEDITIONS_PATH));
}

static void TestExpeditionGroupsHaveTitlesInEveryLanguage(void) {
    static const char *const languages[] = {"ENG_US", "RUS_RU", "GER_DE", "JPN_JP", "CHS_CN", "POR_BR"};
    Loc saved = loc;
    for (int language = 0; language < (int)(sizeof(languages) / sizeof(languages[0])); language++) {
        loc = (Loc){0};
        LocLoad(TextFormat(ORIGINAL_LOCALIZATION_DIR "/Loc_%s.txt", languages[language]));
        for (int def = 0; def < ExpeditionCount(); def++) {
            const ExpeditionDef *expedition = ExpeditionAt(def);
            assert(LocGet(expedition->name_key)[0] && LocGet(expedition->description_key)[0]);
            for (int i = 0; i <= expedition->requirement_count; i++) {
                const ExpeditionTrait *trait =
                    i < expedition->requirement_count ? &expedition->requirements[i] : &expedition->bonus;
                if (trait->kind == EXPEDITION_TRAIT_GROUP) assert(CharacterGroupTitle(trait->group) != trait->group);
            }
        }
        for (int chain = 0; chain < ExpeditionChainCount(); chain++)
            assert(LocGet(ExpeditionChainAt(chain)->name_key)[0]);
        LocUnload();
    }
    loc = saved;
}

static void TestExpeditionTraitsMatchRealHeroes(void) {
    cJSON *root = CharacterCatalogAddCustomHeroes(JsonLoadFile(HOD_CACHE "characters.json"));
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    static Character hero;
    static Ability ability;
    for (int def = 0; def < ExpeditionCount(); def++) {
        const ExpeditionDef *expedition = ExpeditionAt(def);
        int requirement_matches[EXPEDITION_REQUIREMENT_CAPACITY] = {0};
        int bonus_matches = 0;
        const cJSON *entry = NULL;
        cJSON_ArrayForEach(entry, (cJSON *)catalog) {
            if (!StoreHeroDefinitionEligible(entry)) continue;
            CharacterParse(entry, &hero, &ability);
            bonus_matches += ExpeditionTraitMatches(&expedition->bonus, &hero);
            for (int i = 0; i < expedition->requirement_count; i++)
                requirement_matches[i] += ExpeditionTraitMatches(&expedition->requirements[i], &hero);
        }
        assert(bonus_matches >= expedition->bonus.count * 4);
        for (int i = 0; i < expedition->requirement_count; i++)
            assert(requirement_matches[i] >= expedition->requirements[i].count);
        assert(ResourceExists(TextFormat(EXTRA_ASSET_DIR "%s", expedition->art)));
    }
    cJSON_Delete(root);
}

typedef struct {
    Player player;
    int dwarf, apprentice, skeleton_mage, red_mage, rare, epic, giant, ferelden;
} ExpeditionBench;

static ExpeditionBench ExpeditionTestBench(void) {
    ExpeditionBench bench = {.player = TestStarterPlayer()};
    cJSON *root = CharacterCatalogAddCustomHeroes(JsonLoadFile(HOD_CACHE "characters.json"));
    const cJSON *catalog = cJSON_GetObjectItemCaseSensitive(root, "characters");
    Player *p = &bench.player;
    p->level = 30;
    ConsumeTestAdd(p, catalog, "UNIT_CARTATHUG", &bench.dwarf);
    ConsumeTestAdd(p, catalog, "UNIT_CIRCLEAPPRENTICE", &bench.apprentice);
    ConsumeTestAdd(p, catalog, "UNIT_SKELETONMAGE", &bench.skeleton_mage);
    ConsumeTestAdd(p, catalog, "UNIT_REDIRONMAGE", &bench.red_mage);
    ConsumeTestAdd(p, catalog, ConsumeTestFirstId(catalog, "Rare", false, true), &bench.rare);
    ConsumeTestAdd(p, catalog, ConsumeTestFirstId(catalog, "Epic", false, true), &bench.epic);
    ConsumeTestAdd(p, catalog, "UNIT_OGRE", &bench.giant);
    ConsumeTestAdd(p, catalog, "UNIT_BLACKSTONEIRREGULAR", &bench.ferelden);
    cJSON_Delete(root);
    GearCatalogEnsure();
    RuneCatalogEnsure();
    return bench;
}

static void TestExpeditionPartiesNeedBenchHeroesAndTheirRequirements(void) {
    ExpeditionBench bench = ExpeditionTestBench();
    Player *p = &bench.player;
    int rift = ExpeditionTestDef("fade_rift");
    int squad_member = PlayerSquadUnitAt(p, p->current_squad, 0);
    assert(squad_member >= 0 && !ExpeditionHeroAvailable(p, squad_member));

    int commons[] = {bench.dwarf, bench.apprentice, bench.skeleton_mage};
    assert(!ExpeditionPartyValid(p, rift, commons, 3));
    int with_rare[] = {bench.dwarf, bench.ferelden, bench.rare};
    assert(ExpeditionPartyValid(p, rift, with_rare, 3));
    assert(!ExpeditionPartyGreatSuccess(p, rift, with_rare, 3));
    int with_squad[] = {squad_member, bench.apprentice, bench.rare};
    assert(!ExpeditionPartyValid(p, rift, with_squad, 3));
    int twice[] = {bench.rare, bench.rare, bench.apprentice};
    assert(!ExpeditionPartyValid(p, rift, twice, 3));
    assert(!ExpeditionPartyValid(p, rift, with_rare, 2));

    int party[EXPEDITION_PARTY_CAPACITY];
    assert(ExpeditionAutoFill(p, rift, party) == 3);
    assert(ExpeditionPartyValid(p, rift, party, 3) && ExpeditionPartyGreatSuccess(p, rift, party, 3));

    assert(ExpeditionStart(p, rift, party, 3, 1000));
    assert(p->expeditions.count == 1 && p->expeditions.active[0].ends_at == 1000 + 240 * 60);
    for (int i = 0; i < 3; i++) {
        assert(PlayerHeroAway(p, party[i]) && !ExpeditionHeroAvailable(p, party[i]));
        assert(!PlayerSquadPlace(p, 2, 0, party[i]));
        assert(!PlayerConsumeSeedAllowed(p, bench.giant, party[i]));
        assert(!PlayerConsumeSeedAllowed(p, party[i], bench.giant));
        assert(!FortifyPlacementAllowed(p, bench.giant, 0, party[i]));
    }
    assert(!ExpeditionStart(p, rift, party, 3, 1000));
    assert(!ExpeditionCanStart(p, rift, 1000));

    p->level = 3;
    int patrol[] = {bench.ferelden};
    assert(
        ExpeditionSlotsUnlocked(p->level) == 1 && !ExpeditionStart(p, ExpeditionTestDef("lothering"), patrol, 1, 1000)
    );
    p->level = 2;
    assert(!ExpeditionCanStart(p, ExpeditionTestDef("storm_coast"), 1000));
}

static void TestExpeditionClaimPaysOnceWhenThePartyIsBack(void) {
    ExpeditionBench bench = ExpeditionTestBench();
    Player *p = &bench.player;
    int lothering = ExpeditionTestDef("lothering");
    int party[] = {bench.ferelden};
    assert(ExpeditionStart(p, lothering, party, 1, 1000));
    int gold = p->gold, gear = 0, xp = p->roster[bench.ferelden].xp;
    for (int i = 0; i < GearCatalogCount(); i++) gear += p->gear.counts[i];

    assert(ExpeditionCheckClaim(p, &lothering, 1, 1000 + 899) == EXPEDITION_CLAIM_NOTHING_READY);
    ExpeditionReward early = ExpeditionClaim(p, &lothering, 1, 1000 + 899);
    assert(early.expeditions == 0 && p->expeditions.count == 1 && p->gold == gold);
    assert(ExpeditionsReadyCount(&p->expeditions, 1000 + 900) == 1);

    ExpeditionReward reward = ExpeditionClaim(p, &lothering, 1, 1000 + 900);
    assert(reward.expeditions == 1 && reward.great_successes == 1);
    assert(reward.gold >= 180 && reward.gold <= 270 && p->gold == gold + reward.gold);
    assert(reward.hero_xp == 60 && p->roster[bench.ferelden].xp == xp + 60);
    assert(reward.gear_count == 1 && reward.gear[0] >= 0 && GearDefAt(reward.gear[0])->rarity == 1);
    int gear_after = 0;
    for (int i = 0; i < GearCatalogCount(); i++) gear_after += p->gear.counts[i];
    assert(gear_after == gear + 1);
    assert(p->expeditions.count == 0 && !PlayerHeroAway(p, bench.ferelden));
    assert(ExpeditionClaim(p, &lothering, 1, 1000 + 900).expeditions == 0 && p->gold == gold + reward.gold);

    int storm = ExpeditionTestDef("storm_coast");
    int crew[] = {bench.dwarf, bench.red_mage};
    assert(ExpeditionStart(p, storm, crew, 2, 2000));
    assert(ExpeditionRecall(p, storm, 2000) && !ExpeditionRecall(p, storm, 2000));
    assert(p->expeditions.count == 0 && !PlayerHeroAway(p, bench.dwarf) && p->gold == gold + reward.gold);
}

static void TestExpeditionHeroDropsNeedRosterRoom(void) {
    ExpeditionBench bench = ExpeditionTestBench();
    Player *p = &bench.player;
    int hunt = ExpeditionTestDef("western_approach");
    int party[EXPEDITION_PARTY_CAPACITY];
    assert(ExpeditionAutoFill(p, hunt, party) == 4 && ExpeditionStart(p, hunt, party, 4, 0));
    int capacity = p->roster_capacity;
    p->roster_capacity = p->roster_count;
    assert(ExpeditionCheckClaim(p, &hunt, 1, 1 << 30) == EXPEDITION_CLAIM_ROSTER_FULL);
    assert(ExpeditionClaim(p, &hunt, 1, 1 << 30).expeditions == 0 && p->expeditions.count == 1);
    p->roster_capacity = capacity;
    int roster = p->roster_count;
    ExpeditionReward reward = ExpeditionClaim(p, &hunt, 1, 1 << 30);
    assert(reward.expeditions == 1 && reward.hero_count == 1 && p->roster_count == roster + 1);
    Rarity rarity = p->roster[reward.heroes[0]].rarity;
    assert(rarity == RARITY_RARE || rarity == RARITY_EPIC);
}

static void TestExpeditionsSurviveSaveAndLoad(void) {
    PlayerExpeditions saved = {
        .count = 2,
        .active = {
            {.def = ExpeditionTestDef("deep_roads"),
             .heroes = {11, 12, 13},
             .hero_count = 3,
             .started_at = 50,
             .ends_at = 50 + 240 * 60},
            {.def = ExpeditionTestDef("lothering"), .heroes = {14}, .hero_count = 1, .started_at = 70, .ends_at = 970},
        },
    };
    cJSON *json = ExpeditionsSave(&saved);
    PlayerExpeditions loaded;
    ExpeditionsLoad(json, &loaded);
    assert(loaded.count == 2 && memcmp(&loaded.active, &saved.active, sizeof(saved.active)) == 0);
    assert(ExpeditionsHoldInstance(&loaded, 12) && !ExpeditionsHoldInstance(&loaded, 15));

    cJSON *active = cJSON_GetObjectItemCaseSensitive(json, "active");
    cJSON *copy = cJSON_Duplicate(cJSON_GetArrayItem(active, 1), true);
    cJSON_ReplaceItemInObject(copy, "id", cJSON_CreateString("storm_coast"));
    cJSON_AddItemToArray(active, copy);
    cJSON *unknown = cJSON_Duplicate(cJSON_GetArrayItem(active, 1), true);
    cJSON_ReplaceItemInObject(unknown, "id", cJSON_CreateString("no_such_place"));
    cJSON_AddItemToArray(active, unknown);
    ExpeditionsLoad(json, &loaded);
    assert(loaded.count == 2);
    cJSON_Delete(json);
}

static bool ExpeditionTestSend(Player *p, int def, long long now) {
    int party[EXPEDITION_PARTY_CAPACITY];
    int count = ExpeditionAutoFill(p, def, party);
    return ExpeditionStart(p, def, party, count, now);
}

static void TestExpeditionChroniclesOpenOneChapterAtATime(void) {
    ExpeditionBench bench = ExpeditionTestBench();
    Player *p = &bench.player;
    int ostagar = ExpeditionTestDef("fb_ostagar"), wilds = ExpeditionTestDef("fb_korcari_wilds");
    int chain = ExpeditionAt(ostagar)->chain;
    assert(!ExpeditionCanStart(p, wilds, 1000) && !ExpeditionTestSend(p, wilds, 1000));
    assert(ExpeditionChainCurrent(&p->expeditions, chain) == ostagar);
    assert(ExpeditionTestSend(p, ostagar, 1000));
    long long back = 1000 + ExpeditionDurationSeconds(ExpeditionAt(ostagar));
    assert(ExpeditionClaim(p, &ostagar, 1, back).expeditions == 1);
    assert(p->expeditions.completed[ostagar] && ExpeditionChainCompleted(&p->expeditions, chain) == 1);
    assert(!ExpeditionCanStart(p, ostagar, back) && ExpeditionCanStart(p, wilds, back));
    assert(ExpeditionChainCurrent(&p->expeditions, chain) == wilds);
    const ExpeditionChain *chronicle = ExpeditionChainAt(chain);
    for (int i = 0; i < chronicle->chapter_count; i++) p->expeditions.completed[chronicle->chapters[i]] = true;
    assert(ExpeditionChainCurrent(&p->expeditions, chain) == EXPEDITION_NONE);
}

static void TestExpeditionDailyAndWeeklyRotateAndNeedNoSlot(void) {
    ExpeditionBench bench = ExpeditionTestBench();
    Player *p = &bench.player;
    long long monday = TIMED_QUEST_TEST_NOON, day = TIMED_QUEST_SECONDS_PER_DAY;
    int daily[EXPEDITION_POOL_CAPACITY], weekly[EXPEDITION_POOL_CAPACITY], other[EXPEDITION_POOL_CAPACITY];
    assert(ExpeditionOffer(EXPEDITION_KIND_DAILY, monday, daily) == 1);
    assert(daily[0] == ExpeditionPoolOf(EXPEDITION_KIND_DAILY)->defs[0]);
    assert(ExpeditionOffer(EXPEDITION_KIND_DAILY, monday + day, other) == 1 && other[0] != daily[0]);
    assert(ExpeditionOffer(EXPEDITION_KIND_DAILY, monday + 7 * day, other) == 1 && other[0] == daily[0]);
    assert(ExpeditionOffer(EXPEDITION_KIND_WEEKLY, monday, weekly) == 3);
    assert(ExpeditionOffer(EXPEDITION_KIND_WEEKLY, monday + 7 * day, other) == 3);
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) assert(weekly[i] != other[j]);
    int tomorrow = ExpeditionPoolOf(EXPEDITION_KIND_DAILY)->defs[1];
    assert(!ExpeditionOffered(tomorrow, monday) && !ExpeditionTestSend(p, tomorrow, monday));

    p->level = 10;
    assert(ExpeditionTestSend(p, ExpeditionTestDef("lothering"), monday));
    assert(ExpeditionTestSend(p, ExpeditionTestDef("storm_coast"), monday));
    assert(!ExpeditionSlotFree(p, ExpeditionTestDef("hinterlands")));
    assert(ExpeditionTestSend(p, daily[0], monday));
    assert(p->expeditions.count == 3 && ExpeditionsInSlots(&p->expeditions) == 2);
    long long back = monday + ExpeditionDurationSeconds(ExpeditionAt(daily[0]));
    assert(ExpeditionClaim(p, &daily[0], 1, back).expeditions == 1);
    assert(ExpeditionDoneThisPeriod(&p->expeditions, daily[0], back) && !ExpeditionCanStart(p, daily[0], back));
    assert(ExpeditionCanStart(p, daily[0], monday + 7 * day));

    ExpeditionBench fresh = ExpeditionTestBench();
    Player *q = &fresh.player;
    assert(ExpeditionTestSend(q, weekly[0], monday) && !ExpeditionCanStart(q, weekly[0], monday + 60));
    assert(ExpeditionRecall(q, weekly[0], monday + 60) && ExpeditionCanStart(q, weekly[0], monday + 60));
}

static void TestExpeditionRecallTakesBackTheSendQuestCountOfItsOwnDayAndWeek(void) {
    long long monday = TIMED_QUEST_TEST_NOON, day = TIMED_QUEST_SECONDS_PER_DAY;
    int lothering = ExpeditionTestDef("lothering"), storm = ExpeditionTestDef("storm_coast");
    ExpeditionBench bench = ExpeditionTestBench();
    Player *p = &bench.player;
    p->level = 10;
    const long long *daily = p->timed_quests.counts[TIMED_QUEST_DAILY];
    const long long *weekly = p->timed_quests.counts[TIMED_QUEST_WEEKLY];

    assert(ExpeditionTestSend(p, lothering, monday));
    assert(daily[TIMED_QUEST_STAT_EXPEDITIONS_SENT] == 1 && weekly[TIMED_QUEST_STAT_EXPEDITIONS_SENT] == 1);
    assert(ExpeditionRecall(p, lothering, monday + 60));
    assert(daily[TIMED_QUEST_STAT_EXPEDITIONS_SENT] == 0 && weekly[TIMED_QUEST_STAT_EXPEDITIONS_SENT] == 0);

    assert(ExpeditionTestSend(p, lothering, monday) && ExpeditionTestSend(p, storm, monday + day));
    assert(daily[TIMED_QUEST_STAT_EXPEDITIONS_SENT] == 1 && weekly[TIMED_QUEST_STAT_EXPEDITIONS_SENT] == 2);
    assert(ExpeditionRecall(p, lothering, monday + day + 60));
    assert(daily[TIMED_QUEST_STAT_EXPEDITIONS_SENT] == 1 && weekly[TIMED_QUEST_STAT_EXPEDITIONS_SENT] == 1);

    p->timed_quests.counts[TIMED_QUEST_DAILY][TIMED_QUEST_STAT_EXPEDITIONS_SENT] = 0;
    p->timed_quests.counts[TIMED_QUEST_WEEKLY][TIMED_QUEST_STAT_EXPEDITIONS_SENT] = 0;
    assert(ExpeditionRecall(p, storm, monday + day + 60));
    assert(daily[TIMED_QUEST_STAT_EXPEDITIONS_SENT] == 0 && weekly[TIMED_QUEST_STAT_EXPEDITIONS_SENT] == 0);

    ExpeditionBench last_week = ExpeditionTestBench();
    Player *q = &last_week.player;
    q->level = 10;
    assert(ExpeditionTestSend(q, lothering, monday - day) && ExpeditionTestSend(q, storm, monday));
    assert(ExpeditionRecall(q, lothering, monday + 60));
    assert(q->timed_quests.counts[TIMED_QUEST_DAILY][TIMED_QUEST_STAT_EXPEDITIONS_SENT] == 1);
    assert(q->timed_quests.counts[TIMED_QUEST_WEEKLY][TIMED_QUEST_STAT_EXPEDITIONS_SENT] == 1);
}

static void TestExpeditionProgressSurvivesSaveAndLoad(void) {
    PlayerExpeditions saved = {0};
    int ostagar = ExpeditionTestDef("fb_ostagar"), elfroot = ExpeditionTestDef("dl_elfroot");
    saved.completed[ostagar] = true;
    saved.period_starts[elfroot] = TIMED_QUEST_TEST_NOON;
    cJSON *json = ExpeditionsSave(&saved);
    cJSON_AddItemToArray(cJSON_GetObjectItemCaseSensitive(json, "completed"), cJSON_CreateString("lothering"));
    cJSON_AddItemToArray(cJSON_GetObjectItemCaseSensitive(json, "completed"), cJSON_CreateString("no_such_place"));
    cJSON_AddNumberToObject(cJSON_GetObjectItemCaseSensitive(json, "period_starts"), "fb_ostagar", 5);
    PlayerExpeditions loaded;
    ExpeditionsLoad(json, &loaded);
    assert(memcmp(&loaded, &saved, sizeof(saved)) == 0);
    cJSON_Delete(json);
}

static void TestExpeditionServerActionsNameTheHeroes(void) {
    ExpeditionBench bench = ExpeditionTestBench();
    Player *p = &bench.player;
    int deep_roads = ExpeditionTestDef("deep_roads");
    int party[] = {bench.dwarf, bench.apprentice, bench.giant};
    cJSON *start = ExpeditionStartAction(p, deep_roads, party, 3);
    assert(
        !strcmp(JsonStr(start, "action"), "expedition_start") && !strcmp(JsonStr(start, "expedition"), "deep_roads")
    );
    const cJSON *heroes = cJSON_GetObjectItemCaseSensitive(start, "heroes");
    assert(cJSON_GetArraySize(heroes) == 3);
    assert((uint64_t)cJSON_GetArrayItem(heroes, 2)->valuedouble == p->roster[bench.giant].instance_id);
    cJSON_Delete(start);

    int defs[] = {deep_roads, ExpeditionTestDef("lothering")};
    cJSON *claim = ExpeditionClaimAction(defs, 2);
    const cJSON *ids = cJSON_GetObjectItemCaseSensitive(claim, "expeditions");
    assert(!strcmp(JsonStr(claim, "action"), "expedition_claim") && cJSON_GetArraySize(ids) == 2);
    assert(!strcmp(cJSON_GetArrayItem(ids, 1)->valuestring, "lothering"));
    cJSON_Delete(claim);
    cJSON *recall = ExpeditionRecallAction(deep_roads);
    assert(
        !strcmp(JsonStr(recall, "action"), "expedition_recall") && !strcmp(JsonStr(recall, "expedition"), "deep_roads")
    );
    cJSON_Delete(recall);

    char reply_text[512];
    snprintf(
        reply_text,
        sizeof(reply_text),
        "{\"granted\":{\"gold\":900,\"gems\":3,\"xp\":200,\"granted\":{\"heroes\":[{\"id\":\"%s\",\"instance_id\":%llu}"
        "],"
        "\"gear\":[\"%s\"],\"runes\":[\"%s\"]}}}",
        p->roster[bench.rare].id,
        (unsigned long long)p->roster[bench.rare].instance_id,
        GearDefAt(0)->id,
        RuneDefAt(0)->id
    );
    cJSON *reply = cJSON_Parse(reply_text);
    ExpeditionReward reward = ExpeditionRewardFromReply(p, reply, 2, 1);
    assert(reward.expeditions == 2 && reward.great_successes == 1);
    assert(reward.gold == 900 && reward.gems == 3 && reward.hero_xp == 200);
    assert(reward.hero_count == 1 && reward.heroes[0] == bench.rare && reward.hero_new[0]);
    assert(reward.gear_count == 1 && reward.gear[0] == 0 && reward.rune_count == 1 && reward.runes[0] == 0);
    assert(reward.rune_new[0] && ExpeditionRewardHasItems(&reward));
    RuneGrant(&p->runes, 0, 0);
    RuneGrant(&p->runes, 0, 0);
    assert(!ExpeditionRewardFromReply(p, reply, 2, 1).rune_new[0]);
    ExpeditionReward coins = {.gold = 100};
    assert(!ExpeditionRewardHasItems(&coins));
    cJSON_Delete(reply);
}

static void TestStoreRevealsExpeditionRewardsHeroesThenGearThenRunes(void) {
    static Store store;
    memset(&store, 0, sizeof(store));
    int heroes[] = {4, 7};
    int gear[] = {0, 1};
    bool gear_new[] = {true, true};
    int runes[] = {RuneDefIndex("rune-power-1")};
    bool runes_new[] = {false};
    assert(StoreRevealRewards(&store, heroes, 2, gear, gear_new, 2, runes, runes_new, 1));
    assert(store.view == STORE_VIEW_OPENING && store.selected_pack < 0);
    assert(store.result_count == 2 && store.result_roster_indices[1] == 7);
    assert(StoreFinishRewardStage(&store) == STORE_ACTION_NONE);
    assert(store.view == STORE_VIEW_ITEM_REVEAL && store.item_kind == STORE_KIND_GEAR && store.item_result_count == 2);
    assert(StoreFinishRewardStage(&store) == STORE_ACTION_NONE);
    assert(store.item_kind == STORE_KIND_RUNE && store.item_result_count == 1 && !store.item_results[0].newly_owned);
    assert(StoreFinishRewardStage(&store) == STORE_ACTION_REWARDS_SHOWN && !store.reward_reveal.active);

    assert(StoreRevealRewards(&store, heroes, 0, gear, gear_new, 0, runes, runes_new, 1));
    assert(store.view == STORE_VIEW_ITEM_REVEAL && store.item_kind == STORE_KIND_RUNE);
    assert(StoreFinishRewardStage(&store) == STORE_ACTION_REWARDS_SHOWN);
    assert(
        !StoreRevealRewards(&store, heroes, 0, gear, gear_new, 0, runes, runes_new, 0) && !store.reward_reveal.active
    );
}

#define TALENT_TEST_MISSING_PATH "data/missing_talents.json"

static void TalentTestUnloadCatalog(void) {
    assert(!TalentCatalogLoad(TALENT_TEST_MISSING_PATH) && !TalentsAvailable());
}

static void RenownTestSetRank(Player *player, int rank) {
    player->experience = ProgressionRenownRankXp(rank);
    int virtual_level = ProgressionVirtualLevel(player->experience);
    player->level = virtual_level < PLAYER_MAX_LEVEL ? virtual_level : PLAYER_MAX_LEVEL;
    ProgressionSyncXpBounds(player);
    player->energy = player->energy_max = ProgressionEnergyMax(player->level, &player->renown);
    player->stamina = player->stamina_max = ProgressionStaminaMax(&player->renown);
}

static Player RenownTestPlayer(int rank) {
    Player player = {0};
    ProgressionInitializePlayerDefaults(&player);
    RenownTestSetRank(&player, rank);
    return player;
}

static void RenownTestBuy(Player *player, RenownPerk perk, int ranks) {
    for (int bought = 0; bought < ranks; bought++) assert(ProgressionRenownUpgrade(player, perk));
}

static void TestRenownIsOffUntilItsTableLoads(void) {
    assert(!RenownCatalogLoad("data/missing_renown.json") && !RenownAvailable());
    assert(RenownRank(INT_MAX) == 0 && RenownTierForRank(INT_MAX) == RENOWN_TIER_NONE);
    static Player capped;
    capped = RenownTestPlayer(0);
    capped.level = PLAYER_MAX_LEVEL;
    capped.experience = ProgressionXpForCurrentLevel(LEVEL_PACE_ACCELERATED, PLAYER_MAX_LEVEL);
    assert(RenownPointsFree(&capped.renown, capped.experience) == 0);
    assert(!ProgressionRenownUpgrade(&capped, RENOWN_PERK_GOLD) && !HudShowsRenownRank(&capped));
    assert(
        ProgressionXpFloor(LEVEL_PACE_ACCELERATED, capped.level, INT_MAX) ==
        ProgressionXpForCurrentLevel(LEVEL_PACE_ACCELERATED, PLAYER_MAX_LEVEL)
    );
    assert(
        ProgressionXpCeiling(LEVEL_PACE_ACCELERATED, capped.level, INT_MAX) ==
        ProgressionXpForNextLevel(LEVEL_PACE_ACCELERATED, PLAYER_MAX_LEVEL)
    );

    int gems = capped.gems, experience = capped.experience;
    ProgressionAwardBattleXp(&capped, 100000);
    assert(capped.experience == experience + 100000 && capped.level == PLAYER_MAX_LEVEL && capped.gems == gems);

    assert(RenownCatalogLoad(RENOWN_PATH) && RenownAvailable());
    assert(RenownLevelsPerRank() > 0 && RenownRankGems() > 0 && RenownPerkMaxRank() > 0);
    for (int perk = 0; perk < RENOWN_PERK_COUNT; perk++) {
        int per_rank = RenownPerkValueAtRank((RenownPerk)perk, 1);
        assert(RenownPerkFromId(RenownPerkId((RenownPerk)perk)) == perk && per_rank > 0);
        assert(RenownPerkValueAtRank((RenownPerk)perk, 3) == 3 * per_rank);
    }
    assert(RenownPerkFromId("no_such_perk") == RENOWN_NONE && RenownPerkValueAtRank(RENOWN_PERK_POWER, 0) == 0);
    assert(HudShowsRenownRank(&capped) && RenownRank(capped.experience) > 0);
}

static void TestRenownRanksFollowTheXpCurvePastTheLevelCap(void) {
    enum { LEVEL_TEN_XP = 540, LEVEL_99_XP = 49490, LEVEL_CAP_XP = 50490, RANK_11_XP = 61040, RANK_12_XP = 72590 };
    assert(RenownLevelsPerRank() == 10);
    assert(ProgressionVirtualLevel(-5) == 1 && ProgressionVirtualLevel(0) == 1 && ProgressionVirtualLevel(19) == 1);
    assert(ProgressionVirtualLevel(20) == 2 && ProgressionVirtualLevel(RANK_11_XP) == 110);
    for (int level = 1; level < 400; level++) {
        assert(ProgressionVirtualLevel(ProgressionCumulativeXpThroughLevel(level - 1)) == level);
        assert(ProgressionVirtualLevel(ProgressionCumulativeXpThroughLevel(level) - 1) == level);
    }
    assert(RenownRank(LEVEL_TEN_XP - 1) == 0 && RenownRank(LEVEL_TEN_XP) == 1);
    assert(RenownRank(LEVEL_CAP_XP) == 10 && RenownRank(RANK_11_XP - 1) == 10 && RenownRank(RANK_11_XP) == 11);
    assert(RenownRank(INT_MAX) == 2072);
    assert(ProgressionRenownRankXp(0) == 0 && ProgressionRenownRankXp(1) == LEVEL_TEN_XP);
    assert(ProgressionRenownRankXp(10) == LEVEL_CAP_XP && ProgressionRenownRankXp(11) == RANK_11_XP);
    assert(ProgressionRenownRankXp(INT_MAX) == INT_MAX);

    assert(ProgressionXpFloor(LEVEL_PACE_ACCELERATED, 99, LEVEL_CAP_XP - 1) == LEVEL_99_XP);
    assert(ProgressionXpCeiling(LEVEL_PACE_ACCELERATED, 99, LEVEL_CAP_XP - 1) == LEVEL_CAP_XP);
    assert(ProgressionXpFloor(LEVEL_PACE_ACCELERATED, PLAYER_MAX_LEVEL, LEVEL_CAP_XP) == LEVEL_CAP_XP);
    assert(ProgressionXpCeiling(LEVEL_PACE_ACCELERATED, PLAYER_MAX_LEVEL, LEVEL_CAP_XP) == RANK_11_XP);
    assert(ProgressionXpFloor(LEVEL_PACE_ACCELERATED, PLAYER_MAX_LEVEL, RANK_11_XP) == RANK_11_XP);
    assert(ProgressionXpCeiling(LEVEL_PACE_ACCELERATED, PLAYER_MAX_LEVEL, RANK_11_XP) == RANK_12_XP);

    assert(RenownTierForRank(0) == RENOWN_TIER_NONE && RenownTierForRank(INT_MAX) == RENOWN_TIER_ROYAL);
    for (int tier = RENOWN_TIER_BRONZE; tier < RENOWN_TIER_COUNT; tier++) {
        int first_rank = RenownTierFirstRank((RenownTier)tier);
        assert(RenownTierForRank(first_rank) == tier && RenownTierForRank(first_rank - 1) == tier - 1);
    }

    static Player capped, climbing;
    capped = RenownTestPlayer(11);
    capped.experience += 700;
    assert(HudShowsRenownRank(&capped) && HudXpLabelOrigin(&capped) == RANK_11_XP);
    assert(HudDisplayedXp(&capped) - HudXpLabelOrigin(&capped) == 700);
    climbing = RenownTestPlayer(3);
    assert(climbing.level == 30 && !HudShowsRenownRank(&climbing) && HudXpLabelOrigin(&climbing) == 0);
}

static void TestRenownPointsBuyPerksUpToTheirMaxRank(void) {
    enum { SPARE_POINTS = 2 };
    static Player player, unranked;
    player = RenownTestPlayer(RenownPerkMaxRank() + SPARE_POINTS);
    assert(RenownPointsFree(&player.renown, player.experience) == RenownPerkMaxRank() + SPARE_POINTS);
    RenownTestBuy(&player, RENOWN_PERK_GOLD, RenownPerkMaxRank());
    assert(RenownPerkMaxed(&player.renown, RENOWN_PERK_GOLD) && !ProgressionRenownUpgrade(&player, RENOWN_PERK_GOLD));
    assert(RenownPointsFree(&player.renown, player.experience) == SPARE_POINTS);
    int gold_pct = RenownPerkMaxRank() * RenownPerkValueAtRank(RENOWN_PERK_GOLD, 1);
    assert(RenownPerkValue(&player.renown, RENOWN_PERK_GOLD) == gold_pct);

    int level_energy = ProgressionEnergyMaxForLevel(player.level);
    assert(player.energy_max == level_energy && player.stamina_max == PROGRESSION_START_STAMINA_MAX);
    RenownTestBuy(&player, RENOWN_PERK_ENERGY, 1);
    assert(player.energy_max == level_energy + RenownPerkValueAtRank(RENOWN_PERK_ENERGY, 1));
    RenownTestBuy(&player, RENOWN_PERK_STAMINA, 1);
    assert(player.stamina_max == PROGRESSION_START_STAMINA_MAX + RenownPerkValueAtRank(RENOWN_PERK_STAMINA, 1));

    assert(RenownPointsFree(&player.renown, player.experience) == 0);
    assert(!ProgressionRenownUpgrade(&player, RENOWN_PERK_KEY) && player.renown.perks[RENOWN_PERK_KEY] == 0);
    assert(!ProgressionRenownUpgrade(&player, RENOWN_PERK_COUNT));
    assert(!ProgressionRenownUpgrade(&player, (RenownPerk)RENOWN_NONE));

    unranked = RenownTestPlayer(0);
    assert(!ProgressionRenownUpgrade(&unranked, RENOWN_PERK_GOLD));

    cJSON *action = RenownUpgradeAction(RENOWN_PERK_KEY);
    assert(!strcmp(JsonStr(action, "action"), "renown_upgrade") && !strcmp(JsonStr(action, "perk"), "key_pct"));
    cJSON_Delete(action);
}

static void TestXpPastTheLevelCapEarnsRanksGemsAndARefill(void) {
    static Player player, climbing, fighter;
    player = RenownTestPlayer(10);
    assert(player.level == PLAYER_MAX_LEVEL);
    player.energy = player.stamina = 1;
    player.gems = 0;
    ProgressionAwardBattleXp(&player, ProgressionRenownRankXp(11) - player.experience - 1);
    assert(player.level == PLAYER_MAX_LEVEL && RenownRank(player.experience) == 10);
    assert(player.gems == 0 && player.energy == 1 && player.stamina == 1);
    assert(
        player.experience_min == ProgressionRenownRankXp(10) && player.experience_max == ProgressionRenownRankXp(11)
    );

    ProgressionAwardBattleXp(&player, 1);
    assert(player.level == PLAYER_MAX_LEVEL && RenownRank(player.experience) == 11);
    assert(player.gems == RenownRankGems() && RenownPointsFree(&player.renown, player.experience) == 11);
    assert(player.energy == player.energy_max && player.stamina == player.stamina_max);
    assert(
        player.experience_min == ProgressionRenownRankXp(11) && player.experience_max == ProgressionRenownRankXp(12)
    );

    RenownTestBuy(&player, RENOWN_PERK_ENERGY, 2);
    player.energy = 1;
    ProgressionAwardBattleXp(&player, ProgressionRenownRankXp(14) - player.experience);
    assert(RenownRank(player.experience) == 14 && player.gems == 4 * RenownRankGems());
    assert(
        player.energy ==
        ProgressionEnergyMaxForLevel(PLAYER_MAX_LEVEL) + RenownPerkValue(&player.renown, RENOWN_PERK_ENERGY)
    );

    climbing = RenownTestPlayer(0);
    climbing.level = 9;
    climbing.experience = ProgressionRenownRankXp(1) - 1;
    ProgressionSyncXpBounds(&climbing);
    climbing.gems = 0;
    ProgressionAwardBattleXp(&climbing, 1);
    assert(climbing.level == 10 && RenownRank(climbing.experience) == 1 && climbing.gems == RenownRankGems());

    enum { NODE_XP = 20 };
    fighter = TestStarterPlayer();
    RenownTestSetRank(&fighter, 10);
    fighter.experience = ProgressionRenownRankXp(11) - NODE_XP;
    ProgressionSyncXpBounds(&fighter);
    int gems = fighter.gems;
    Campaign *campaign = TestOneNodeCampaign(NODE_XP);
    BattleRewardResult win = CampaignResolveBattle(&fighter, campaign, 0, 0, true, 0);
    assert(win.resolved && win.player_level_pre == win.player_level_post && win.levels_gained == 0);
    assert(win.renown_rank_pre == 10 && win.renown_rank_post == 11 && win.renown_gems_reward == RenownRankGems());
    assert(fighter.gems >= gems + RenownRankGems());
    free(campaign);
}

static void TestRenownPerksRaiseGoldAndSquadXp(void) {
    enum { NODE_XP = 20, NODE_GOLD = 333 };
    static Player plain, perked, runed;
    plain = TestStarterPlayer();
    perked = TestStarterPlayer();
    RenownTestSetRank(&plain, 2 * RenownPerkMaxRank());
    RenownTestSetRank(&perked, 2 * RenownPerkMaxRank());
    RenownTestBuy(&perked, RENOWN_PERK_GOLD, RenownPerkMaxRank());
    RenownTestBuy(&perked, RENOWN_PERK_HERO_XP, RenownPerkMaxRank());
    int gold_pct = RenownPerkValue(&perked.renown, RENOWN_PERK_GOLD);
    int hero_xp_pct = RenownPerkValue(&perked.renown, RENOWN_PERK_HERO_XP);

    Campaign *campaign = TestOneNodeCampaign(NODE_XP);
    campaign->maps[0].nodes[0].gold = NODE_GOLD;
    BattleRewardResult base = CampaignResolveBattle(&plain, campaign, 0, 0, true, 0);
    BattleRewardResult rich = CampaignResolveBattle(&perked, campaign, 0, 0, true, 0);
    assert(base.gold_reward > 0 && base.bonus_gold_reward == 0);
    assert(rich.gold_reward == RuneApplyPct(base.gold_reward, gold_pct));
    assert(rich.bonus_gold_reward == rich.gold_reward - base.gold_reward);
    assert(perked.gold - plain.gold == rich.bonus_gold_reward);
    assert(rich.xp_reward == base.xp_reward && rich.bonus_xp_reward == 0 && perked.experience == plain.experience);
    assert(rich.squad_leveling.count == base.squad_leveling.count && base.squad_leveling.count > 0);
    for (int i = 0; i < base.squad_leveling.count; i++) {
        const BattleHeroLeveling *plain_hero = &base.squad_leveling.heroes[i];
        const BattleHeroLeveling *perked_hero = &rich.squad_leveling.heroes[i];
        int plain_gain = plain_hero->post.xp - plain_hero->pre.xp;
        assert(plain_gain == base.xp_reward);
        assert(perked_hero->post.xp - perked_hero->pre.xp == RuneApplyPct(plain_gain, hero_xp_pct));
    }
    free(campaign);

    runed = RenownTestPlayer(RenownPerkMaxRank());
    RenownTestBuy(&runed, RENOWN_PERK_GOLD, RenownPerkMaxRank());
    long long now = RuneNow();
    uint64_t greed = RuneGrantById(&runed.runes, "rune-greed-3", now);
    assert(RuneActivate(&runed.runes, runed.current_squad, 0, greed, now) == RUNE_ASSIGN_OK);
    int rune_pct = RuneSquadBonus(&runed.runes, runed.current_squad, now).gold_pct;
    assert(rune_pct > 0);
    BattleRewardResult reward = {.gold_reward = NODE_GOLD, .xp_reward = NODE_XP};
    ProgressionApplyRewardBonuses(&runed, &reward);
    assert(reward.gold_reward == RuneApplyPct(NODE_GOLD, rune_pct + gold_pct));
    assert(reward.gold_reward != RuneApplyPct(RuneApplyPct(NODE_GOLD, rune_pct), gold_pct));
    assert(reward.bonus_gold_reward == reward.gold_reward - NODE_GOLD && reward.xp_reward == NODE_XP);
}

static int RenownTestVouchers(const Player *player) {
    int total = 0;
    for (int kind = 0; kind < PLAYER_VOUCHER_CAPACITY; kind++) total += player->pack_vouchers[kind];
    return total;
}

static void RenownTestClearDrops(Player *player, uint32_t seed) {
    memset(player->pack_vouchers, 0, sizeof(player->pack_vouchers));
    memset(player->keys, 0, sizeof(player->keys));
    player->store_rng_state = seed;
}

static void TestRenownWinDropsRollTheVoucherThenTheKey(void) {
    enum { SEEDS = 4000, VOUCHER_KINDS = 3 };
    int stored_voucher_kinds = store_voucher_kinds;
    store_voucher_kinds = VOUCHER_KINDS;
    static Player plain, lucky, keyed;
    plain = RenownTestPlayer(RenownPerkMaxRank());
    lucky = keyed = plain;
    RenownTestBuy(&lucky, RENOWN_PERK_VOUCHER, RenownPerkMaxRank());
    RenownTestBuy(&keyed, RENOWN_PERK_KEY, RenownPerkMaxRank());
    int key_pct = RenownPerkValue(&keyed.renown, RENOWN_PERK_KEY);
    int plain_vouchers = 0, lucky_vouchers = 0, keys_by_kind[NEXUS_KEY_COUNT] = {0};
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        RenownTestClearDrops(&plain, seed);
        RenownTestClearDrops(&lucky, seed);
        RenownTestClearDrops(&keyed, seed);
        StoreAwardWinDrops(&plain);
        StoreAwardWinDrops(&lucky);
        StoreAwardWinDrops(&keyed);

        int plain_won = RenownTestVouchers(&plain), lucky_won = RenownTestVouchers(&lucky);
        assert(plain_won <= lucky_won && lucky_won <= 1);
        plain_vouchers += plain_won;
        lucky_vouchers += lucky_won;

        uint32_t rng = plain.store_rng_state;
        int expected_key = StoreRngRange(&rng, 100) < key_pct ? StoreRngRange(&rng, NEXUS_KEY_COUNT) : RENOWN_NONE;
        assert(keyed.store_rng_state == rng);
        assert(!memcmp(keyed.pack_vouchers, plain.pack_vouchers, sizeof(plain.pack_vouchers)));
        for (int kind = 0; kind < NEXUS_KEY_COUNT; kind++) {
            assert(plain.keys[kind] == 0 && lucky.keys[kind] == 0);
            assert(keyed.keys[kind] == (kind == expected_key ? 1 : 0));
        }
        if (expected_key != RENOWN_NONE) keys_by_kind[expected_key]++;
    }
    assert(plain_vouchers > 0 && lucky_vouchers > plain_vouchers);
    for (int kind = 0; kind < NEXUS_KEY_COUNT; kind++) assert(keys_by_kind[kind] > 0);

    store_voucher_kinds = 0;
    int keys_without_vouchers = 0;
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        RenownTestClearDrops(&keyed, seed);
        StoreAwardWinDrops(&keyed);
        uint32_t rng = seed;
        bool expected = StoreRngRange(&rng, 100) < key_pct;
        if (expected) StoreRngRange(&rng, NEXUS_KEY_COUNT);
        assert(keyed.store_rng_state == rng && RenownTestVouchers(&keyed) == 0);
        keys_without_vouchers += expected;
    }
    assert(keys_without_vouchers > 0);
    store_voucher_kinds = stored_voucher_kinds;

    keyed.keys[1] = NEXUS_KEY_MAX;
    PlayerAddKey(&keyed, 1);
    PlayerAddKey(&keyed, NEXUS_KEY_COUNT);
    assert(keyed.keys[1] == NEXUS_KEY_MAX);
}

static void RenownTestSetUp(BattleSim *sim, const BattleRoster *player, const BattleRoster *enemy) {
    BattleSimSide left = SimRosterSide(player), right = SimRosterSide(enemy);
    BattleSimRules rules = SimRosterRules(enemy);
    BattleSimSetupSides(sim, &left, &right, &rules);
}

static void TestRenownBattleBonusStrengthensOnlyItsOwnSide(void) {
    enum { POWER = 100, HEALTH = 500, ENEMY = SQUAD_SLOT_COUNT };
    static BattleRoster player, enemy;
    static BattleSim plain, boosted;
    memset(&player, 0, sizeof(player));
    memset(&enemy, 0, sizeof(enemy));
    TestCharacter(&player.chars[0], &player.abilities[0], "left", "ABILITY_DAMAGE_ONE", TARGET_ONE, POWER, HEALTH);
    TestCharacter(&enemy.chars[0], &enemy.abilities[0], "right", "ABILITY_DAMAGE_ONE", TARGET_ONE, POWER, HEALTH);
    player.present[0] = enemy.present[0] = true;
    RenownTestSetUp(&plain, &player, &enemy);
    assert(plain.units[0].power == POWER && plain.units[ENEMY].max_health == HEALTH);

    RenownBattleBonus bonus = {.power_pct = 10, .health_pct = 20, .crit_permille = 25};
    player.renown = bonus;
    RenownTestSetUp(&boosted, &player, &enemy);
    assert(boosted.units[0].power == 110 && boosted.units[0].start_power == 110);
    assert(boosted.units[0].max_health == 600 && boosted.units[0].health == 600);
    assert(boosted.units[0].crit_pct == plain.units[0].crit_pct + 2.5f);
    assert(boosted.units[ENEMY].power == POWER && boosted.units[ENEMY].max_health == HEALTH);
    assert(boosted.units[ENEMY].crit_pct == plain.units[ENEMY].crit_pct);

    player.renown = (RenownBattleBonus){0};
    enemy.renown = bonus;
    RenownTestSetUp(&boosted, &player, &enemy);
    assert(boosted.units[ENEMY].power == 110 && boosted.units[ENEMY].max_health == 600);
    assert(boosted.units[ENEMY].crit_pct == plain.units[ENEMY].crit_pct + 2.5f);
    assert(boosted.units[0].power == POWER && boosted.units[0].max_health == HEALTH);

    int power_rune = -1;
    for (int def = 0; def < RuneCatalogCount() && power_rune < 0; def++)
        if (RuneDefAt(def)->buff == RUNE_BUFF_POWER) power_rune = def;
    assert(power_rune >= 0);
    enemy.renown = (RenownBattleBonus){0};
    enemy.rune_defs[0] = power_rune;
    enemy.rune_def_count = 1;
    RenownTestSetUp(&plain, &player, &enemy);
    int runed_power = plain.units[ENEMY].power;
    assert(runed_power > POWER);
    enemy.renown = bonus;
    RenownTestSetUp(&boosted, &player, &enemy);
    assert(boosted.units[ENEMY].power == RuneApplyPct(runed_power, bonus.power_pct));

    static Player owner;
    static SimUnit bare[SIM_UNIT_COUNT], trained[SIM_UNIT_COUNT];
    TalentTestUnloadCatalog();
    owner = TestStarterPlayer();
    RenownTestSetRank(&owner, RenownPerkMaxRank());
    memset(&enemy, 0, sizeof(enemy));
    BattleSimPreview(bare, &owner, &enemy);
    RenownTestBuy(&owner, RENOWN_PERK_POWER, RenownPerkMaxRank());
    BattleSimPreview(trained, &owner, &enemy);
    int owner_units = 0;
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) {
        if (!bare[slot].present) continue;
        owner_units++;
        assert(
            trained[slot].power == RuneApplyPct(bare[slot].power, RenownPerkValue(&owner.renown, RENOWN_PERK_POWER))
        );
        assert(trained[slot].max_health == bare[slot].max_health);
    }
    assert(owner_units > 0 && TalentCatalogLoad(TALENT_PATH));
}

static void TestBattleSidesNameTheirRenownBonus(void) {
    static Player player;
    TalentTestUnloadCatalog();
    player = TestStarterPlayer();
    RenownTestSetRank(&player, RenownPerkMaxRank());
    cJSON *side = BattleReplayPlayerJson(&player);
    assert(side && !cJSON_GetObjectItemCaseSensitive(side, BATTLE_RENOWN_FIELD));
    cJSON_Delete(side);

    RenownTestBuy(&player, RENOWN_PERK_HEALTH, 2);
    RenownTestBuy(&player, RENOWN_PERK_CRIT, 1);
    side = BattleReplayPlayerJson(&player);
    const cJSON *named = cJSON_GetObjectItemCaseSensitive(side, BATTLE_RENOWN_FIELD);
    RenownBattleBonus loaded, expected = RenownBattleBonusOf(&player.renown);
    assert(cJSON_IsObject(named) && RenownBattleBonusLoad(named, &loaded));
    assert(loaded.power_pct == 0 && loaded.health_pct == expected.health_pct && expected.health_pct > 0);
    assert(loaded.crit_permille == expected.crit_permille && expected.crit_permille > 0);
    cJSON_Delete(side);

    assert(RenownBattleBonusLoad(NULL, &loaded) && !RenownBattleBonusActive(&loaded));
    cJSON *forged = cJSON_Parse("{\"power_pct\":-5}");
    assert(!RenownBattleBonusLoad(forged, &loaded));
    cJSON_Delete(forged);

    RenownTestBuy(&player, RENOWN_PERK_GOLD, 1);
    static Player spender;
    spender = RenownTestPlayer(1);
    RenownTestBuy(&spender, RENOWN_PERK_GOLD, 1);
    RenownBattleBonus peaceful = RenownBattleBonusOf(&spender.renown);
    assert(!RenownBattleBonusActive(&peaceful) && TalentCatalogLoad(TALENT_PATH));
}

static cJSON *RenownTestSavedJson(const Player *player) {
    char *text = ProgressionSerialize(player);
    cJSON *root = cJSON_Parse(text);
    cJSON_free(text);
    assert(root);
    return root;
}

static bool RenownTestLoadJson(Player *player, const cJSON *root) {
    char *text = cJSON_PrintUnformatted(root);
    *player = (Player){0};
    ProgressionInitializePlayerDefaults(player);
    bool loaded = ProgressionLoadFromText(player, text, "renown test");
    cJSON_free(text);
    return loaded;
}

static void TestRenownSurvivesSaveAndLoad(void) {
    enum { RANK = 11, PAST_RANK_XP = 700 };
    static Player saved, loaded;
    saved = RenownTestPlayer(RANK);
    saved.experience += PAST_RANK_XP;
    RenownTestBuy(&saved, RENOWN_PERK_GOLD, 3);
    RenownTestBuy(&saved, RENOWN_PERK_ENERGY, 2);
    RenownTestBuy(&saved, RENOWN_PERK_STAMINA, 1);
    saved.energy = saved.energy_max;
    saved.stamina = saved.stamina_max;

    cJSON *root = RenownTestSavedJson(&saved);
    assert(RenownTestLoadJson(&loaded, root));
    assert(!memcmp(&loaded.renown, &saved.renown, sizeof(saved.renown)));
    assert(loaded.level == PLAYER_MAX_LEVEL && loaded.experience == saved.experience);
    assert(loaded.experience_min == ProgressionRenownRankXp(RANK));
    assert(loaded.experience_max == ProgressionRenownRankXp(RANK + 1));
    assert(loaded.energy_max == saved.energy_max && loaded.stamina_max == saved.stamina_max);
    assert(RenownPointsFree(&loaded.renown, loaded.experience) == RANK - 6);

    cJSON *account = cJSON_GetObjectItemCaseSensitive(root, "account");
    int level_cap_xp = ProgressionXpForCurrentLevel(LEVEL_PACE_ACCELERATED, PLAYER_MAX_LEVEL);
    cJSON_ReplaceItemInObjectCaseSensitive(account, "experience_min", cJSON_CreateNumber(level_cap_xp));
    cJSON_ReplaceItemInObjectCaseSensitive(account, "experience_max", cJSON_CreateNumber(level_cap_xp));
    assert(RenownTestLoadJson(&loaded, root));
    assert(loaded.experience_min == ProgressionRenownRankXp(RANK));
    assert(loaded.experience_max == ProgressionRenownRankXp(RANK + 1));

    assert(!RenownCatalogLoad("data/missing_renown.json"));
    assert(RenownTestLoadJson(&loaded, root));
    assert(loaded.experience == saved.experience && loaded.energy_max == saved.energy_max);
    assert(!memcmp(&loaded.renown, &saved.renown, sizeof(saved.renown)));
    assert(RenownCatalogLoad(RENOWN_PATH));
    cJSON_Delete(root);

    saved = RenownTestPlayer(RANK);
    RenownTestBuy(&saved, RENOWN_PERK_GOLD, 3);
    root = RenownTestSavedJson(&saved);
    cJSON *perks = cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(root, "renown"), "perks");
    assert(cJSON_GetArraySize(perks) == 1 && JsonInt(perks, "gold_pct") == 3);
    cJSON_AddNumberToObject(perks, "no_such_perk", 4);
    cJSON_AddNumberToObject(perks, "voucher_pct", RenownPerkMaxRank() + 3);
    assert(RenownTestLoadJson(&loaded, root));
    assert(loaded.renown.perks[RENOWN_PERK_GOLD] == 3);
    assert(loaded.renown.perks[RENOWN_PERK_VOUCHER] == RenownPerkMaxRank());
    assert(RenownPointsSpent(&loaded.renown) == 3 + RenownPerkMaxRank());

    cJSON_AddNumberToObject(perks, "key_pct", RenownPerkMaxRank());
    assert(RenownTestLoadJson(&loaded, root));
    assert(RenownPointsSpent(&loaded.renown) == 0 && RenownPointsFree(&loaded.renown, loaded.experience) == RANK);

    cJSON_DeleteItemFromObjectCaseSensitive(root, "renown");
    assert(RenownTestLoadJson(&loaded, root));
    assert(RenownPointsSpent(&loaded.renown) == 0 && loaded.experience == saved.experience);
    cJSON_Delete(root);
}

static void TestTalentsAreOffUntilTheirFileLoads(void) {
    TalentTestUnloadCatalog();
    assert(TalentCount() == 0 && TalentPointsMax() == 0 && TalentPointsEarned(INT_MAX) == 0);
    assert(!RenownPerkRetired(RENOWN_PERK_POWER) && !RenownPerkRetired(RENOWN_PERK_GOLD));
    assert(TalentCatalogLoad(TALENT_PATH) && TalentsAvailable());
}

static int TalentTestFilterMatches(const cJSON *characters, const TalentFilter *filter) {
    static Character ch;
    static Ability ability;
    int matches = 0;
    const cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, characters) {
        CharacterParse(entry, &ch, &ability);
        matches += SimTalentFilterMatches(filter, &ch);
    }
    return matches;
}

static const TalentDef *TalentTestDef(const char *id) {
    const TalentDef *talent = TalentAt(TalentFromId(id));
    assert(talent);
    return talent;
}

static void TestEveryTalentKnowsWhomItHelps(void) {
    enum { TREES = 5, ROWS = 5, POINTS_PER_ROW_STEP = 5, TALENTS = 50 };
    assert(TalentTreeCount() == TREES && TalentCount() == TALENTS);
    for (int tree = 0; tree < TREES; tree++) {
        const TalentTree *t = TalentTreeAt(tree);
        assert(t->row_count == ROWS && t->roles);
        for (int row = 0; row < ROWS; row++) {
            assert(t->rows[row].points == row * POINTS_PER_ROW_STEP && t->rows[row].talent_count == 2);
            assert(t->rows[row].choose_one == (row == 2 || row == 4));
        }
    }

    cJSON *root = BattleReplayCatalogLoad();
    const cJSON *characters = cJSON_GetObjectItemCaseSensitive(root, "characters");
    for (int talent = 0; talent < TalentCount(); talent++) {
        const TalentDef *def = TalentAt(talent);
        const TalentFilter *heroes = &def->heroes;
        assert(heroes->roles || heroes->any_specialties || heroes->all_group_count || heroes->any_group_count);
        assert(TalentTestFilterMatches(characters, heroes) > 0);
        assert(def->effect_count > 0 && TalentIsPerk(talent) == TalentRowOf(talent)->choose_one);
        for (int i = 0; i < def->effect_count; i++) {
            if (def->effects[i].effect != TALENT_VERSUS_DAMAGE) continue;
            int foes = TalentTestFilterMatches(characters, &def->versus);
            assert(foes > 0 && foes < cJSON_GetArraySize(characters));
        }
    }
    cJSON_Delete(root);

    assert(TalentTestDef("riposte")->heroes.roles == 1u << TALENT_ROLE_GUARDIAN);
    assert(TalentTestDef("nine_lives")->heroes.roles == (1u << TALENT_ROLE_CREATURE | 1u << TALENT_ROLE_GIANT));
    assert(TalentTestDef("pack_bond")->heroes.roles == 1u << TALENT_ROLE_CREATURE);
    assert(TalentTestDef("focused_casting")->heroes.spares_someone);
    assert(!TalentTestDef("fade_touched")->heroes.roles && TalentTestDef("fade_touched")->heroes.any_group_count == 2);
    assert(TalentFromId("no_such_talent") == TALENT_NONE && TalentFromId(NULL) == TALENT_NONE);
}

static bool TalentTestFileLoads(const char *point_xp, const char *roles, const char *second_row_points) {
    const char *path = "tests/talents_test.json";
    const char *text = TextFormat(
        "{\"version\":1,\"point_xp\":[%s],\"trees\":[{\"id\":\"t\",\"roles\":[%s],\"rows\":["
        "{\"points\":0,\"talents\":[{\"id\":\"a\",\"max_rank\":5,\"effects\":{\"power_pct\":1}}]},"
        "{\"points\":%s}]}]}",
        point_xp,
        roles,
        second_row_points
    );
    assert(SaveFileText(path, (char *)text));
    bool loaded = TalentCatalogLoad(path);
    assert(loaded == TalentsAvailable() && (loaded || TalentCount() == 0));
    remove(path);
    return loaded;
}

static void TestABrokenTalentFileTurnsTalentsOff(void) {
    const char *perk = "5,\"choose_one\":true,\"talents\":[{\"id\":\"b\",\"max_rank\":1,\"effects\":{\"feast\":1}}]";
    const char *good_row = "5,\"talents\":[{\"id\":\"b\",\"max_rank\":3,\"effects\":{\"crit_pct\":2}}]";
    SetTraceLogLevel(LOG_ERROR);
    assert(TalentTestFileLoads("10,20", "\"giant\"", good_row));
    assert(!TalentTestFileLoads("10,10", "\"giant\"", good_row));
    assert(!TalentTestFileLoads("", "\"giant\"", good_row));
    assert(!TalentTestFileLoads("10,20", "\"dragon\"", good_row));
    assert(!TalentTestFileLoads("10,20", "", good_row));
    assert(!TalentTestFileLoads("10,20", "\"giant\"", perk));
    const char *broken_rows[] = {
        "0,\"talents\":[{\"id\":\"b\",\"max_rank\":3,\"effects\":{\"crit_pct\":2}}]",
        "5,\"talents\":[]",
        "5,\"talents\":[{\"id\":\"a\",\"max_rank\":3,\"effects\":{\"crit_pct\":2}}]",
        "5,\"talents\":[{\"id\":\"b\",\"max_rank\":0,\"effects\":{\"crit_pct\":2}}]",
        "5,\"talents\":[{\"id\":\"b\",\"max_rank\":3,\"effects\":{\"crit_pct\":0}}]",
        "5,\"talents\":[{\"id\":\"b\",\"max_rank\":3,\"effects\":{}}]",
        "5,\"talents\":[{\"id\":\"b\",\"max_rank\":3,\"heroes\":{\"roles\":[\"x\"]},\"effects\":{\"crit_pct\":2}}]",
        "5,\"choose_one\":true,\"talents\":[{\"id\":\"b\",\"max_rank\":2,\"effects\":{\"crit_pct\":2}}]",
    };
    for (int i = 0; i < (int)(sizeof(broken_rows) / sizeof(broken_rows[0])); i++)
        assert(!TalentTestFileLoads("10,20", "\"giant\"", broken_rows[i]));
    SetTraceLogLevel(LOG_WARNING);
    assert(TalentCatalogLoad(TALENT_PATH));
}

static void TestTalentPointsComeFromRawXp(void) {
    enum { FIRST_POINT_XP = 540, LEVEL_CAP_XP = 50490, LAST_POINT_XP = 221540, ALL_POINTS = 30 };
    assert(TalentPointsMax() == ALL_POINTS);
    assert(TalentPointsEarned(0) == 0 && TalentPointsEarned(FIRST_POINT_XP - 1) == 0);
    assert(TalentPointsEarned(FIRST_POINT_XP) == 1);
    assert(TalentPointsEarned(LEVEL_CAP_XP - 1) == 18 && TalentPointsEarned(LEVEL_CAP_XP) == 19);
    assert(TalentPointsEarned(LAST_POINT_XP - 1) == 29 && TalentPointsEarned(LAST_POINT_XP) == ALL_POINTS);
    assert(TalentPointsEarned(INT_MAX) == ALL_POINTS && TalentPointsEarned(-1) == 0);
    assert(TalentPointXp(0) == 0 && TalentPointXp(1) == FIRST_POINT_XP);
    assert(TalentPointXp(ALL_POINTS) == LAST_POINT_XP && TalentPointXp(ALL_POINTS + 1) == LAST_POINT_XP);
    for (int points = 1; points <= ALL_POINTS; points++) assert(TalentPointsEarned(TalentPointXp(points)) == points);
}

static TalentBuild TalentTestBuild(const char *ranks) {
    TalentBuild build = {0};
    char id[TALENT_ID_CAPACITY];
    int rank = 0, length = 0;
    while (sscanf(ranks, " %31[a-z_]:%d%n", id, &rank, &length) == 2) {
        assert(TalentFromId(id) != TALENT_NONE);
        build.ranks[TalentFromId(id)] = (unsigned char)rank;
        ranks += length;
    }
    assert(!ranks[0]);
    return build;
}

static bool TalentTestAdd(TalentBuild *build, int points, const char *id, int ranks) {
    for (int added = 0; added < ranks; added++)
        if (!TalentAdd(build, points, TalentFromId(id))) return false;
    return true;
}

static bool TalentTestRemove(TalentBuild *build, int points, const char *id) {
    int talent = TalentFromId(id);
    bool removable = TalentCanRemove(build, points, talent);
    assert(TalentRemove(build, points, talent) == removable);
    return removable;
}

static void TestTalentPointsOpenRowsAndPerksAreFree(void) {
    enum { POINTS = 10 };
    TalentBuild build = {0};
    int riposte = TalentFromId("riposte"), spiked_armor = TalentFromId("spiked_armor");
    assert(TalentBuildEmpty(&build) && TalentTestAdd(&build, POINTS, "thick_plate", 4));
    assert(!TalentRowIsOpen(&build, 0, 1) && !TalentTestAdd(&build, POINTS, "second_wind", 1));
    assert(TalentTestAdd(&build, POINTS, "thick_plate", 1) && !TalentTestAdd(&build, POINTS, "thick_plate", 1));
    assert(TalentRowIsOpen(&build, 0, 1) && !TalentRowIsOpen(&build, 0, 2) && !TalentRowIsOpen(&build, 1, 1));
    assert(TalentTestAdd(&build, POINTS, "second_wind", 4) && !TalentCanAdd(&build, POINTS, riposte));
    assert(TalentTestAdd(&build, POINTS, "shield_brothers", 1) && !TalentTestAdd(&build, POINTS, "shield_wall", 1));
    assert(TalentPointsInTree(&build, 0) == POINTS && TalentPointsSpent(&build) == POINTS);
    assert(TalentPointsFree(&build, TalentPointXp(POINTS)) == 0 && TalentPointsFree(&build, 0) == 0);
    assert(TalentPointsFree(&build, INT_MAX) == TalentPointsMax() - POINTS);

    assert(TalentTestAdd(&build, POINTS, "riposte", 1) && TalentPointsSpent(&build) == POINTS);
    assert(!TalentCanAdd(&build, POINTS, riposte) && TalentTestAdd(&build, POINTS, "spiked_armor", 1));
    assert(TalentRank(&build, spiked_armor) == 1 && TalentRank(&build, riposte) == 0);
    assert(TalentBuildLegal(&build, POINTS) && !TalentBuildLegal(&build, POINTS - 1));
    assert(!TalentAdd(&build, POINTS, TALENT_NONE) && !TalentRemove(&build, POINTS, TALENT_NONE));
}

static void TestTakingPointsBackDropsPerksButNeverStrandsALaterRow(void) {
    int points = TalentPointsMax();
    TalentBuild build = TalentTestBuild("thick_plate:5 shield_wall:5 second_wind:5 riposte:1 stand_firm:2");
    assert(TalentBuildLegal(&build, points));
    assert(!TalentTestRemove(&build, points, "thick_plate") && TalentPointsSpent(&build) == 17);
    assert(!TalentTestRemove(&build, points, "shield_brothers"));
    build = TalentTestBuild("thick_plate:5 second_wind:5 riposte:1 battle_fury:1");
    assert(!TalentTestRemove(&build, points, "thick_plate"));
    assert(TalentTestRemove(&build, points, "second_wind"));
    assert(TalentRank(&build, TalentFromId("riposte")) == 0 && TalentRank(&build, TalentFromId("second_wind")) == 4);
    assert(TalentRank(&build, TalentFromId("battle_fury")) == 1);
    build = TalentTestBuild("thick_plate:5 second_wind:5 riposte:1");
    assert(TalentTestRemove(&build, points, "riposte") && TalentPointsSpent(&build) == 10);
}

static void TestIllegalTalentBuildsAreRefused(void) {
    const char *illegal[] = {
        "thick_plate:6",
        "thick_plate:4 second_wind:1",
        "thick_plate:5 second_wind:4 riposte:1",
        "thick_plate:5 second_wind:5 riposte:1 spiked_armor:1",
        "battle_fury:5 second_wind:1",
        "thick_plate:5 shield_wall:5 battle_fury:5 battle_scars:5 sharp_arrows:5 light_armor:5 arcane_might:1",
    };
    for (int i = 0; i < (int)(sizeof(illegal) / sizeof(illegal[0])); i++) {
        TalentBuild build = TalentTestBuild(illegal[i]);
        assert(!TalentBuildLegal(&build, TalentPointsMax()));
    }
    const char *unreadable[] = {
        "{\"godhood\":1}", "{\"riposte\":2}", "{\"riposte\":0}", "{\"riposte\":\"1\"}", "[1]", "{\"riposte\":-1}"
    };
    for (int i = 0; i < (int)(sizeof(unreadable) / sizeof(unreadable[0])); i++) {
        cJSON *json = cJSON_Parse(unreadable[i]);
        TalentBuild build;
        assert(json && !TalentBuildParse(json, &build));
        cJSON_Delete(json);
    }
}

static void TestTalentBuildsSurviveSaveAndLoadPerSquad(void) {
    enum { POINTS = 11, LAST_SQUAD = PLAYER_MAX_SQUADS - 1 };
    const char *builds[PLAYER_MAX_SQUADS] = {
        "thick_plate:5 second_wind:5 riposte:1 battle_fury:1",
        "",
        "sharp_arrows:5 deadly_aim:2",
        "feral_might:1",
        [LAST_SQUAD] = "arcane_might:5 fade_shield:5 fist_of_the_maker:1",
    };
    static Player saved, loaded;
    saved = RenownTestPlayer(0);
    saved.experience = TalentPointXp(POINTS);
    saved.level = ProgressionVirtualLevel(saved.experience);
    ProgressionSyncXpBounds(&saved);
    saved.energy = saved.energy_max = ProgressionEnergyMax(saved.level, &saved.renown);
    for (int squad = 0; squad < PLAYER_MAX_SQUADS; squad++)
        saved.talents.squads[squad] = TalentTestBuild(builds[squad] ? builds[squad] : "");
    cJSON *root = RenownTestSavedJson(&saved);
    cJSON *squads =
        cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(root, "talents"), TALENT_SQUADS_FIELD);
    assert(cJSON_GetArraySize(squads) == PLAYER_MAX_SQUADS && cJSON_GetArraySize(cJSON_GetArrayItem(squads, 1)) == 0);
    assert(JsonInt(cJSON_GetArrayItem(squads, 0), "second_wind") == 5);
    assert(RenownTestLoadJson(&loaded, root));
    assert(!memcmp(&loaded.talents, &saved.talents, sizeof(saved.talents)));

    cJSON_AddNumberToObject(cJSON_GetArrayItem(squads, 0), "spiked_armor", 1);
    cJSON_AddNumberToObject(cJSON_GetArrayItem(squads, 1), "deadly_aim", 1);
    cJSON_AddNumberToObject(cJSON_GetArrayItem(squads, 2), "light_armor", 5);
    assert(RenownTestLoadJson(&loaded, root));
    for (int squad = 0; squad < 3; squad++) assert(TalentBuildEmpty(&loaded.talents.squads[squad]));
    assert(TalentRank(&loaded.talents.squads[3], TalentFromId("feral_might")) == 1);
    assert(TalentRank(&loaded.talents.squads[LAST_SQUAD], TalentFromId("fist_of_the_maker")) == 1);

    cJSON_DeleteItemFromObjectCaseSensitive(root, "talents");
    assert(RenownTestLoadJson(&loaded, root) && loaded.experience == saved.experience);
    for (int squad = 0; squad < PLAYER_MAX_SQUADS; squad++) assert(TalentBuildEmpty(&loaded.talents.squads[squad]));
    cJSON_Delete(root);
}

static void TestBothLevelPacesEarnTheSameTalentPoints(void) {
    enum { POINTS = 10, LAST_SQUAD = PLAYER_MAX_SQUADS - 1 };
    static Player saved, loaded;
    int levels[LEVEL_PACE_COUNT];
    for (LevelPace pace = 0; pace < LEVEL_PACE_COUNT; pace++) {
        saved = LevelPaceTestPlayer(pace, TalentPointXp(POINTS));
        saved.talents.squads[LAST_SQUAD] = TalentTestBuild("arcane_might:5 fade_shield:5 fist_of_the_maker:1");
        levels[pace] = saved.level;
        cJSON *root = RenownTestSavedJson(&saved);
        assert(RenownTestLoadJson(&loaded, root) && loaded.level_pace == pace);
        cJSON_Delete(root);
        assert(TalentPointsFree(&loaded.talents.squads[0], loaded.experience) == POINTS);
        assert(!memcmp(&loaded.talents, &saved.talents, sizeof(saved.talents)));
        saved.experience--;
        assert(TalentPointsEarned(saved.experience) == POINTS - 1);
    }
    assert(levels[LEVEL_PACE_CLASSIC] < levels[LEVEL_PACE_ACCELERATED]);
}

static void TestSavedBuildsOutliveAStartWithoutTheTalentFile(void) {
    static Player saved, loaded;
    saved = RenownTestPlayer(0);
    saved.talents.squads[1] = TalentTestBuild("thick_plate:1");
    saved.experience = TalentPointXp(1);
    saved.level = ProgressionVirtualLevel(saved.experience);
    ProgressionSyncXpBounds(&saved);
    saved.energy = saved.energy_max = ProgressionEnergyMax(saved.level, &saved.renown);
    cJSON *root = RenownTestSavedJson(&saved);
    TalentTestUnloadCatalog();
    assert(RenownTestLoadJson(&loaded, root) && TalentBuildEmpty(&loaded.talents.squads[1]));
    cJSON *saved_without_talents = RenownTestSavedJson(&loaded);
    assert(TalentCatalogLoad(TALENT_PATH) && RenownTestLoadJson(&loaded, saved_without_talents));
    assert(!memcmp(&loaded.talents, &saved.talents, sizeof(saved.talents)));
    cJSON_Delete(saved_without_talents);
    cJSON_Delete(root);
}

static void TestThePanelCountsTheHeroesATalentHelps(void) {
    enum { SQUAD = 1, HEROES = 5, POINTS = 4 };
    static const char *const groups[HEROES] = {"Warrior", "Rogue", "Rogue", NULL, NULL};
    static Character heroes[HEROES];
    Ability abilities[HEROES];
    for (int i = 0; i < HEROES; i++) {
        TestCharacter(&heroes[i], &abilities[i], "member", "test", TARGET_ONE, 10, 100);
        if (groups[i]) TestAddGroup(&heroes[i], groups[i]);
    }
    TestAddSpecialty(&heroes[0], SPEC_TAUNT);
    TestAddSpecialty(&heroes[1], SPEC_DEFENDER);
    Player player = {.roster = heroes, .roster_count = HEROES, .current_squad = SQUAD};
    for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) player.squads[SQUAD][slot] = slot;
    static const struct {
        const char *talent;
        int helped;
    } expected[] = {
        {"thick_plate", 2},
        {"battle_fury", 0},
        {"sharp_arrows", 1},
        {"feral_might", 2},
        {"shield_brothers", 3},
        {"pack_bond", 2},
        {"quick_hands", 0},
    };
    for (int i = 0; i < (int)(sizeof(expected) / sizeof(expected[0])); i++)
        assert(TalentsViewHeroesHelped(&player, SQUAD, TalentFromId(expected[i].talent)) == expected[i].helped);
    player.talents.squads[SQUAD] = TalentTestBuild("ambush:1");
    assert(TalentsViewHeroesHelped(&player, SQUAD, TalentFromId("quick_hands")) == 1);
    player.squads[SQUAD][3] = -1;
    assert(TalentsViewHeroesHelped(&player, SQUAD, TalentFromId("pack_bond")) == 0);

    player.experience = TalentPointXp(POINTS);
    player.talents.squads[SQUAD] = TalentTestBuild("thick_plate:3");
    assert(HudPointsToSpend(&player) == RenownPointsFree(&player.renown, player.experience) + POINTS - 3);
    player.current_squad = 0;
    assert(HudPointsToSpend(&player) == RenownPointsFree(&player.renown, player.experience) + POINTS);
}

static void TestTalentsRetireTheRenownBattlePerks(void) {
    enum { RANK = 11, GOLD_RANKS = 2 };
    static Player saved, loaded;
    TalentTestUnloadCatalog();
    saved = RenownTestPlayer(RANK);
    RenownTestBuy(&saved, RENOWN_PERK_POWER, 3);
    RenownTestBuy(&saved, RENOWN_PERK_HEALTH, 2);
    RenownTestBuy(&saved, RENOWN_PERK_CRIT, 1);
    RenownTestBuy(&saved, RENOWN_PERK_GOLD, GOLD_RANKS);
    cJSON *root = RenownTestSavedJson(&saved);
    assert(RenownTestLoadJson(&loaded, root));
    RenownBattleBonus bonus = RenownBattleBonusOf(&loaded.renown);
    assert(RenownBattleBonusActive(&bonus) && loaded.renown.perks[RENOWN_PERK_POWER] == 3);
    assert(RenownCanUpgrade(&loaded.renown, loaded.experience, RENOWN_PERK_POWER));

    assert(TalentCatalogLoad(TALENT_PATH) && RenownTestLoadJson(&loaded, root));
    cJSON_Delete(root);
    bonus = RenownBattleBonusOf(&loaded.renown);
    assert(!RenownBattleBonusActive(&bonus) && loaded.renown.perks[RENOWN_PERK_GOLD] == GOLD_RANKS);
    assert(RenownPointsSpent(&loaded.renown) == GOLD_RANKS);
    assert(RenownPointsFree(&loaded.renown, loaded.experience) == RANK - GOLD_RANKS);
    for (int perk = 0; perk < RENOWN_PERK_COUNT; perk++) {
        bool retired = perk == RENOWN_PERK_POWER || perk == RENOWN_PERK_HEALTH || perk == RENOWN_PERK_CRIT;
        assert(RenownPerkRetired((RenownPerk)perk) == retired);
        assert(ProgressionRenownUpgrade(&loaded, (RenownPerk)perk) != retired);
    }
    cJSON *side = BattleReplayPlayerJson(&loaded);
    assert(!cJSON_GetObjectItemCaseSensitive(side, BATTLE_RENOWN_FIELD));
    cJSON_Delete(side);
}

static void TestTheRenownStarCountsOnlyPointsThatCanStillBeSpent(void) {
    static Player player;
    player = RenownTestPlayer(RENOWN_PERK_COUNT * RenownPerkMaxRank());
    for (int perk = 0; perk < RENOWN_PERK_COUNT; perk++) {
        assert(RenownPointsFree(&player.renown, player.experience) > 0 || RenownPerkRetired((RenownPerk)perk));
        if (!RenownPerkRetired((RenownPerk)perk)) RenownTestBuy(&player, (RenownPerk)perk, RenownPerkMaxRank());
    }
    assert(RenownPointsSpent(&player.renown) < RenownRank(player.experience));
    assert(RenownPointsFree(&player.renown, player.experience) == 0);
    player.renown.perks[RENOWN_PERK_GOLD]--;
    assert(RenownPointsFree(&player.renown, player.experience) == 1);
}

static void TestABattleSideCarriesTheBuildOfTheSquadThatFights(void) {
    enum { FIGHTING_SQUAD = PLAYER_MAX_SQUADS - 1 };
    static Player player;
    player = RenownTestPlayer(RenownPerkMaxRank());
    player.talents.squads[0] = TalentTestBuild("battle_fury:3");
    player.current_squad = FIGHTING_SQUAD;
    cJSON *side = BattleReplayPlayerJson(&player);
    assert(!cJSON_GetObjectItemCaseSensitive(side, TALENT_BUILD_FIELD));
    cJSON_Delete(side);

    player.talents.squads[FIGHTING_SQUAD] = TalentTestBuild("thick_plate:5 second_wind:5 riposte:1");
    side = BattleReplayPlayerJson(&player);
    const cJSON *named = cJSON_GetObjectItemCaseSensitive(side, TALENT_BUILD_FIELD);
    assert(cJSON_GetArraySize(named) == 3 && JsonInt(named, "thick_plate") == 5 && JsonInt(named, "riposte") == 1);
    static BattleRoster roster;
    assert(BattleReplayRosterLoad(&roster, NULL, side, true));
    assert(!memcmp(&roster.talents, &player.talents.squads[FIGHTING_SQUAD], sizeof(roster.talents)));
    BattleSimSide fighting = SimPlayerSquadSide(&player, FIGHTING_SQUAD);
    assert(!memcmp(&fighting.talents, &roster.talents, sizeof(roster.talents)));

    cJSON_AddNumberToObject(cJSON_GetObjectItemCaseSensitive(side, TALENT_BUILD_FIELD), "godhood", 1);
    assert(!BattleReplayRosterLoad(&roster, NULL, side, true));
    cJSON_Delete(side);
}

static void TestADuelIsFoughtAgainstTheRivalsTalents(void) {
    static Game game;
    Game *g = &game;
    memset(g, 0, sizeof(*g));
    TestAdoptDuelReply(
        g,
        "{\"id\":\"champion\",\"name\":\"Varric\",\"level\":40,\"trophies\":900,\"units\":[{\"slot\":0,"
        "\"id\":\"UNIT_VIVIENNE\",\"tier\":\"II\",\"level\":9}],\"talents\":{\"arcane_might\":5,\"shatter\":2}}"
    );
    const BattleRoster *roster = &g->battle.enemy_roster;
    TalentBuild rival = TalentTestBuild("arcane_might:5 shatter:2");
    assert(roster->present[0] && !memcmp(&roster->talents, &rival, sizeof(rival)));
    cJSON *enemy = BattleReplayRosterJson(roster, false);
    assert(JsonInt(cJSON_GetObjectItemCaseSensitive(enemy, TALENT_BUILD_FIELD), "shatter") == 2);
    cJSON_Delete(enemy);

    TestAdoptDuelReply(g, "{\"id\":\"champion\",\"level\":40,\"units\":[],\"talents\":{\"godhood\":1}}");
    assert(TalentBuildEmpty(&g->pvp_opponent.talents));
}

#define TALENT_TEST_ENEMY(slot) (SQUAD_SLOT_COUNT + (slot))
#define TALENT_TEST_POWER 1000
#define TALENT_TEST_HEALTH 100000
#define TALENT_TEST_SEEDS 2000

typedef struct {
    BattleSim sim;
    Character chars[SIM_UNIT_COUNT];
    Ability abilities[SIM_UNIT_COUNT];
} TalentTestBattle;

static TalentTestBattle talent_battle;

static BattleSim *TalentTestBegin(void) {
    memset(&talent_battle, 0, sizeof(talent_battle));
    talent_battle.sim.rng = 1;
    return &talent_battle.sim;
}

static SimUnit *TalentTestHero(int unit, TalentRole role, int power, int health) {
    static const char *const role_groups[TALENT_ROLE_COUNT] = {
        [TALENT_ROLE_BERSERKER] = "Warrior", [TALENT_ROLE_RANGER] = "Rogue", [TALENT_ROLE_ARCANE] = "Mage"
    };
    Character *ch = &talent_battle.chars[unit];
    TestCharacter(ch, &talent_battle.abilities[unit], "talented", "ABILITY_DAMAGE_ONE", TARGET_ONE, power, health);
    ch->giant = role == TALENT_ROLE_GIANT;
    if (role == TALENT_ROLE_GUARDIAN) TestAddSpecialty(ch, SPEC_TAUNT);
    if (role_groups[role]) TestAddGroup(ch, role_groups[role]);
    SimUnitInit(&talent_battle.sim, unit / SQUAD_SLOT_COUNT, unit % SQUAD_SLOT_COUNT, ch);
    SimUnit *u = &talent_battle.sim.units[unit];
    u->max_health = u->health = health;
    u->crit_pct = 0.0f;
    return u;
}

static SimUnit *TalentTestSturdyHero(int unit, TalentRole role) {
    return TalentTestHero(unit, role, TALENT_TEST_POWER, TALENT_TEST_HEALTH);
}

static void TalentTestHitsAll(int unit) {
    talent_battle.abilities[unit].target = TARGET_ALL;
}

static void TalentTestHitsRow(int unit) {
    talent_battle.abilities[unit].target = TARGET_ROW;
}

static void TalentTestLearn(int side, const char *ranks) {
    TalentBuild build = TalentTestBuild(ranks);
    SimUnitsTalents(talent_battle.sim.units, side, &build);
}

static void TalentTestTurn(int unit) {
    SimTakeTurn(&talent_battle.sim, unit);
}

static int TalentTestLoss(int attacker, int victim) {
    const SimUnit *hit = &talent_battle.sim.units[victim];
    int before = hit->health;
    GearTestSwing(&talent_battle.sim, attacker);
    return before - hit->health;
}

static int TalentTestPerkActions(const char *id) {
    int count = 0;
    for (int i = 0; i < talent_battle.sim.action_count; i++)
        count += talent_battle.sim.actions[i].perk == TalentTestDef(id);
    return count;
}

static const BattleSimAction *TalentTestOnlyPerkAction(const char *id) {
    const BattleSimAction *found = NULL;
    for (int i = 0; i < talent_battle.sim.action_count; i++) {
        if (talent_battle.sim.actions[i].perk != TalentTestDef(id)) continue;
        assert(!found);
        found = &talent_battle.sim.actions[i];
    }
    assert(found);
    return found;
}

static unsigned TalentTestSeed(int battle) {
    return (unsigned)(battle + 1) * 2654435761u;
}

static bool TalentTestAbout(int count, int pct) {
    int expected = TALENT_TEST_SEEDS * pct / 100, slack = TALENT_TEST_SEEDS * 4 / 100;
    return count > expected - slack && count < expected + slack;
}

static void TestTalentStatsAddUpAndRoundOnce(void) {
    BattleSim *s = TalentTestBegin();
    SimUnit *darkspawn = TalentTestHero(0, TALENT_ROLE_CREATURE, 101, 303);
    TestAddGroup(&talent_battle.chars[0], "Blight");
    SimUnit *mage = TalentTestHero(1, TALENT_ROLE_ARCANE, 125, 1001);
    SimUnit *giant = TalentTestHero(SQUAD_SLOT_LARGE, TALENT_ROLE_GIANT, 999, 9999);
    SimUnit *foe = TalentTestHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE, 101, 303);
    TalentTestLearn(0, "feral_might:5 the_taint:3 titans_bulk:5 arcane_might:5 fade_shield:1 deadly_aim:5");
    assert(darkspawn->power == 133 && darkspawn->start_power == 133);
    assert(darkspawn->max_health == 400 && darkspawn->health == 400);
    assert(mage->power == 138 && mage->max_health == 1021 && mage->crit_pct == 0.0f);
    assert(giant->power == 1099 && giant->max_health == 10999);
    assert(foe->power == 101 && foe->max_health == 303);

    s = TalentTestBegin();
    SimUnit *ranger = TalentTestSturdyHero(0, TALENT_ROLE_RANGER);
    ranger->crit_pct = 1.5f;
    TalentTestLearn(0, "deadly_aim:5 brutal_blows:5");
    assert(ranger->crit_pct == 11.5f && ranger->power == TALENT_TEST_POWER && s->action_count == 0);
}

static void TestPackBondCountsOnlyTheOtherCreatures(void) {
    TalentTestBegin();
    SimUnit *alone = TalentTestSturdyHero(0, TALENT_ROLE_CREATURE);
    SimUnit *tank = TalentTestSturdyHero(1, TALENT_ROLE_GUARDIAN);
    SimUnit *giant = TalentTestSturdyHero(SQUAD_SLOT_LARGE, TALENT_ROLE_GIANT);
    TalentTestLearn(0, "pack_bond:5");
    assert(alone->power == TALENT_TEST_POWER && tank->power == TALENT_TEST_POWER && giant->power == TALENT_TEST_POWER);

    TalentTestBegin();
    SimUnit *pack[3];
    for (int slot = 0; slot < 3; slot++) pack[slot] = TalentTestSturdyHero(slot, TALENT_ROLE_CREATURE);
    giant = TalentTestSturdyHero(SQUAD_SLOT_LARGE, TALENT_ROLE_GIANT);
    TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE);
    TalentTestLearn(0, "pack_bond:5 feral_might:1");
    for (int slot = 0; slot < 3; slot++) assert(pack[slot]->power == 1140 && pack[slot]->start_power == 1140);
    assert(giant->power == TALENT_TEST_POWER);
}

static void TestTalentDamageAddsUpAndGrowsTheCrit(void) {
    enum { POWER = 103, FOE = TALENT_TEST_ENEMY(0) };
    TalentTestBegin();
    SimUnit *reaver = TalentTestHero(0, TALENT_ROLE_BERSERKER, POWER, TALENT_TEST_HEALTH);
    TestAddGroup(&talent_battle.chars[0], "Reavers");
    TalentTestSturdyHero(FOE, TALENT_ROLE_GIANT);
    TalentTestLearn(0, "reavers_hunger:3");
    assert(TalentTestLoss(0, FOE) == 118);
    reaver->crit_pct = 100.0f;
    assert(TalentTestLoss(0, FOE) == 237);

    TalentTestBegin();
    TalentTestHero(0, TALENT_ROLE_BERSERKER, POWER, TALENT_TEST_HEALTH);
    TestAddGroup(&talent_battle.chars[0], "Reavers");
    TalentTestSturdyHero(FOE, TALENT_ROLE_GIANT);
    TalentTestLearn(0, "reavers_hunger:3 giant_slayer:5 reckless_charge:1");
    assert(TalentTestLoss(0, FOE) == 165);
}

static int TalentTestDamageTo(TalentRole attacker, const char *attacker_group, const char *ranks, TalentRole victim) {
    TalentTestBegin();
    TalentTestSturdyHero(0, attacker);
    if (attacker_group) TestAddGroup(&talent_battle.chars[0], attacker_group);
    TalentTestSturdyHero(TALENT_TEST_ENEMY(0), victim);
    TalentTestLearn(0, ranks);
    return TalentTestLoss(0, TALENT_TEST_ENEMY(0));
}

static void TestVersusTalentsLookAtTheRoleOfTheTarget(void) {
    assert(TalentTestDamageTo(TALENT_ROLE_BERSERKER, NULL, "giant_slayer:5", TALENT_ROLE_GIANT) == 1200);
    assert(TalentTestDamageTo(TALENT_ROLE_BERSERKER, NULL, "giant_slayer:5", TALENT_ROLE_CREATURE) == 1200);
    assert(TalentTestDamageTo(TALENT_ROLE_BERSERKER, NULL, "giant_slayer:5", TALENT_ROLE_GUARDIAN) == 1000);
    assert(TalentTestDamageTo(TALENT_ROLE_BERSERKER, NULL, "giant_slayer:5", TALENT_ROLE_RANGER) == 1000);
    assert(TalentTestDamageTo(TALENT_ROLE_ARCANE, NULL, "giant_slayer:5", TALENT_ROLE_GIANT) == 1000);
    assert(TalentTestDamageTo(TALENT_ROLE_ARCANE, NULL, "melt_armor:3", TALENT_ROLE_GUARDIAN) == 1150);
    assert(TalentTestDamageTo(TALENT_ROLE_ARCANE, NULL, "melt_armor:3", TALENT_ROLE_BERSERKER) == 1000);
    assert(TalentTestDamageTo(TALENT_ROLE_GIANT, NULL, "keen_senses:5", TALENT_ROLE_RANGER) == 1200);
    assert(TalentTestDamageTo(TALENT_ROLE_CREATURE, NULL, "keen_senses:5", TALENT_ROLE_ARCANE) == 1000);
}

static void TestGroupTalentsReachHeroesOfAnyRole(void) {
    assert(TalentTestDamageTo(TALENT_ROLE_GUARDIAN, "Templar", "templar_order:3", TALENT_ROLE_ARCANE) == 1240);
    assert(TalentTestDamageTo(TALENT_ROLE_RANGER, "Seeker", "templar_order:3", TALENT_ROLE_ARCANE) == 1240);
    assert(TalentTestDamageTo(TALENT_ROLE_GUARDIAN, "Templar", "templar_order:3", TALENT_ROLE_RANGER) == 1000);
    assert(TalentTestDamageTo(TALENT_ROLE_BERSERKER, NULL, "templar_order:3", TALENT_ROLE_ARCANE) == 1000);
    assert(TalentTestDamageTo(TALENT_ROLE_ARCANE, "Tevinter", "tevinter_dominion:1", TALENT_ROLE_CREATURE) == 1200);
    assert(TalentTestDamageTo(TALENT_ROLE_BERSERKER, "Tevinter", "tevinter_dominion:1", TALENT_ROLE_CREATURE) == 1000);
    assert(TalentTestDamageTo(TALENT_ROLE_ARCANE, NULL, "tevinter_dominion:1", TALENT_ROLE_CREATURE) == 1000);
    assert(TalentTestDamageTo(TALENT_ROLE_GIANT, "Spirit", "fade_touched:3", TALENT_ROLE_CREATURE) == 1120);

    const Specialty sneaky[] = {SPEC_STEALTH, SPEC_FLANK};
    for (int i = 0; i < 2; i++) {
        TalentTestBegin();
        TalentTestSturdyHero(0, TALENT_ROLE_BERSERKER);
        TestAddSpecialty(&talent_battle.chars[0], sneaky[i]);
        TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE);
        TalentTestLearn(0, "from_the_shadows:3");
        assert(TalentTestLoss(0, TALENT_TEST_ENEMY(0)) == 1150);
    }
}

static void TestFocusedCastingLeavesOutMagesWhoHitEveryone(void) {
    TalentTestBegin();
    TalentTestSturdyHero(0, TALENT_ROLE_ARCANE);
    TalentTestSturdyHero(1, TALENT_ROLE_ARCANE);
    TalentTestHitsRow(0);
    TalentTestHitsAll(1);
    TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE);
    TalentTestLearn(0, "focused_casting:5");
    assert(TalentTestLoss(0, TALENT_TEST_ENEMY(0)) == 1150 && TalentTestLoss(1, TALENT_TEST_ENEMY(0)) == 1000);
}

static void TestOpportunistsPunishStunnedSlowedAndCursedEnemies(void) {
    enum { FOE = TALENT_TEST_ENEMY(0) };
    TalentTestBegin();
    TalentTestSturdyHero(0, TALENT_ROLE_RANGER);
    SimUnit *foe = TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    TalentTestLearn(0, "opportunist:5");
    foe->cur_initiative = 50;
    assert(TalentTestLoss(0, FOE) == 1000);
    foe->cur_initiative = -50;
    assert(TalentTestLoss(0, FOE) == 1200);
    foe->cur_initiative = 0;
    foe->stunned = true;
    assert(TalentTestLoss(0, FOE) == 1200);
    foe->curse_power = foe->curse_health = true;
    assert(TalentTestLoss(0, FOE) == 1200);
    foe->stunned = foe->curse_power = false;
    assert(TalentTestLoss(0, FOE) == 1200);
    foe->curse_health = false;
    assert(TalentTestLoss(0, FOE) == 1000);
}

static void TestASlowedEnemyStaysAilingUntilTheirOwnTurnEnds(void) {
    enum { FOE = TALENT_TEST_ENEMY(0) };
    const bool stunned_too[] = {false, true};
    for (int i = 0; i < (int)(sizeof(stunned_too) / sizeof(stunned_too[0])); i++) {
        TalentTestBegin();
        TalentTestSturdyHero(0, TALENT_ROLE_RANGER);
        SimUnit *foe = TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
        TalentTestLearn(0, "opportunist:5");
        foe->cur_initiative = -50;
        int order[SIM_UNIT_COUNT];
        assert(SimRollRoundOrder(&talent_battle.sim, order) == 2 && foe->cur_initiative == 0);
        assert(TalentTestLoss(0, FOE) == 1200);
        foe->stunned = stunned_too[i];
        TalentTestTurn(FOE);
        assert(TalentTestLoss(0, FOE) == 1000);
        assert(SimRollRoundOrder(&talent_battle.sim, order) == 2 && TalentTestLoss(0, FOE) == 1000);
    }
}

static void TestTalentResistStopsAtTheUsualLimit(void) {
    enum { FOE = TALENT_TEST_ENEMY(0) };
    TalentTestBegin();
    SimUnit *guardian = TalentTestSturdyHero(0, TALENT_ROLE_GUARDIAN);
    SimUnit *berserker = TalentTestSturdyHero(1, TALENT_ROLE_BERSERKER);
    TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    talent_battle.abilities[FOE].target = TARGET_ALL;
    TalentTestLearn(0, "shield_wall:5 reckless_charge:1");
    GearTestSwing(&talent_battle.sim, FOE);
    assert(TALENT_TEST_HEALTH - guardian->health == 950 && TALENT_TEST_HEALTH - berserker->health == 1050);

    guardian->gear.damage_resist_pct = 60;
    assert(TalentTestLoss(FOE, 0) == 350);
    guardian->gear.damage_resist_pct = 73;
    assert(TalentTestLoss(FOE, 0) == 250);
}

static void TestLastStandHardensAGuardianAtHalfHealth(void) {
    enum { FOE = TALENT_TEST_ENEMY(0), HALF = TALENT_TEST_HEALTH / 2 };
    TalentTestBegin();
    SimUnit *guardian = TalentTestSturdyHero(0, TALENT_ROLE_GUARDIAN);
    TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    TalentTestLearn(0, "last_stand:1");
    guardian->health = HALF + 1;
    assert(TalentTestLoss(FOE, 0) == 1000);
    guardian->health = HALF;
    assert(TalentTestLoss(FOE, 0) == 500);
    guardian->gear.damage_resist_pct = 40;
    assert(TalentTestLoss(FOE, 0) == 250);
}

static void TestShieldBrothersCoverTheOthersWhileAGuardianStands(void) {
    enum { FOE = TALENT_TEST_ENEMY(0) };
    TalentTestBegin();
    SimUnit *guardians[2] = {
        TalentTestSturdyHero(0, TALENT_ROLE_GUARDIAN), TalentTestSturdyHero(2, TALENT_ROLE_GUARDIAN)
    };
    SimUnit *mage = TalentTestSturdyHero(1, TALENT_ROLE_ARCANE);
    TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    TalentTestHitsAll(FOE);
    TalentTestLearn(0, "shield_brothers:5");
    assert(TalentTestLoss(FOE, 1) == 900 && TALENT_TEST_HEALTH - guardians[0]->health == 1000);
    guardians[0]->health = 1;
    TalentTestTurn(FOE);
    assert(!guardians[0]->alive && TalentTestLoss(FOE, 1) == 900);
    guardians[1]->health = 1;
    TalentTestTurn(FOE);
    assert(!guardians[1]->alive && mage->alive && TalentTestLoss(FOE, 1) == 1000);
}

static void TestStandFirmAddsToTheStunResist(void) {
    BattleSim *s = TalentTestBegin();
    SimUnit *guardian = TalentTestSturdyHero(0, TALENT_ROLE_GUARDIAN);
    SimUnit *ranger = TalentTestSturdyHero(1, TALENT_ROLE_RANGER);
    TalentTestLearn(0, "stand_firm:3");
    assert(SimStunResistPct(s, guardian) == 45 && SimStunResistPct(s, ranger) == 0);
    guardian->gear.stun_resist_pct = 20;
    assert(SimStunResistPct(s, guardian) == 65 && SimSlowResistPct(s, guardian) == 0);
}

static void TestSecondWindHealsOnlyWhenAnEnemyHits(void) {
    enum { FOE = TALENT_TEST_ENEMY(0), HEAL = 5000 };
    BattleSim *s = TalentTestBegin();
    SimUnit *guardian = TalentTestSturdyHero(0, TALENT_ROLE_GUARDIAN);
    TalentTestSturdyHero(1, TALENT_ROLE_CREATURE);
    TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    TalentTestHitsAll(FOE);
    TalentTestLearn(0, "second_wind:5");
    guardian->health = 50000;
    TalentTestTurn(FOE);
    assert(guardian->health == 50000 - TALENT_TEST_POWER + HEAL);
    TalentTestTurn(FOE);
    assert(guardian->health == 50000 + 2 * (HEAL - TALENT_TEST_POWER));

    guardian->health = 50000;
    SimAttack(s, 1, &SIM_RECIPE_DEFAULT, &(AttackRecipe){.target = RECIPE_TARGET_ONE_ALLY}, true, false);
    assert(guardian->health == 50000 - TALENT_TEST_POWER);
    guardian->curse_health = true;
    TalentTestTurn(FOE);
    assert(guardian->health == 50000 - 2 * TALENT_TEST_POWER);
    guardian->curse_health = false;
    guardian->health = TALENT_TEST_HEALTH;
    TalentTestTurn(FOE);
    assert(guardian->health == TALENT_TEST_HEALTH);
    guardian->health = TALENT_TEST_POWER;
    TalentTestTurn(FOE);
    assert(!guardian->alive && guardian->health == 0);
}

static void TestRiposteAnswersAnAttackersTurnOnce(void) {
    enum { FOE = TALENT_TEST_ENEMY(0), BLOW = 1500 };
    int answers = 0;
    for (int battle = 0; battle < TALENT_TEST_SEEDS; battle++) {
        TalentTestBegin()->rng = TalentTestSeed(battle);
        TalentTestSturdyHero(0, TALENT_ROLE_GUARDIAN);
        SimUnit *foe = TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
        StrCopy(talent_battle.abilities[FOE].key, sizeof(talent_battle.abilities[FOE].key), "damage_one_5x_150");
        TalentTestLearn(0, "riposte:1");
        TalentTestTurn(FOE);
        int struck_back = TalentTestPerkActions("riposte");
        assert(struck_back <= 1 && TALENT_TEST_HEALTH - foe->health == struck_back * BLOW);
        answers += struck_back;
    }
    assert(TalentTestAbout(answers, 20));

    BattleSim *s = TalentTestBegin();
    SimUnit *guardian = TalentTestSturdyHero(0, TALENT_ROLE_GUARDIAN);
    SimUnit *rival = TalentTestSturdyHero(FOE, TALENT_ROLE_GUARDIAN);
    TalentTestLearn(0, "riposte:1 heavy_hand:3");
    TalentTestLearn(1, "riposte:1 shield_wall:5");
    guardian->talents.effects[TALENT_COUNTER_CHANCE] = rival->talents.effects[TALENT_COUNTER_CHANCE] = 100;
    TalentTestTurn(FOE);
    const BattleSimAction *answer = TalentTestOnlyPerkAction("riposte");
    assert(answer->actor == 0 && answer->replay_attack && answer->target_count == 1);
    assert(answer->targets[0].unit == FOE && answer->targets[0].health_delta == -1596);
    assert(TALENT_TEST_HEALTH - guardian->health == TALENT_TEST_POWER);

    s->action_count = 0;
    guardian->stunned = true;
    TalentTestTurn(FOE);
    assert(TalentTestPerkActions("riposte") == 0);
    guardian->stunned = false;
    guardian->health = 1;
    TalentTestTurn(FOE);
    assert(!guardian->alive && TalentTestPerkActions("riposte") == 0);
}

static void TestSpikedArmorReturnsTheHealthReallyLost(void) {
    enum { FOE = TALENT_TEST_ENEMY(0) };
    TalentTestBegin();
    SimUnit *guardian = TalentTestSturdyHero(0, TALENT_ROLE_GUARDIAN);
    SimUnit *foe = TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    TalentTestLearn(0, "spiked_armor:1 shield_wall:5");
    TalentTestTurn(FOE);
    assert(TALENT_TEST_HEALTH - guardian->health == 950 && TALENT_TEST_HEALTH - foe->health == 142);
    SimUnit *next_guardian = TalentTestSturdyHero(1, TALENT_ROLE_GUARDIAN);
    next_guardian->talents = guardian->talents;
    guardian->health = 40;
    next_guardian->health = 60;
    foe->health = 100;
    TalentTestHitsAll(FOE);
    TalentTestTurn(FOE);
    assert(!guardian->alive && !next_guardian->alive && foe->health == 100 - 6 - 9);

    TalentTestBegin();
    guardian = TalentTestSturdyHero(0, TALENT_ROLE_GUARDIAN);
    foe = TalentTestHero(FOE, TALENT_ROLE_CREATURE, TALENT_TEST_POWER, 150);
    TalentTestLearn(0, "spiked_armor:1");
    TalentTestTurn(FOE);
    assert(!foe->alive && guardian->alive && SimTeamDead(&talent_battle.sim, 1));
}

static void TestOnlyTheFirstFallingGuardianIsUnyielding(void) {
    enum { FOE = TALENT_TEST_ENEMY(0), HEALTH = 5000, LEFT = 1000 };
    BattleSim *s = TalentTestBegin();
    SimUnit *first = TalentTestHero(0, TALENT_ROLE_GUARDIAN, TALENT_TEST_POWER, HEALTH);
    SimUnit *second = TalentTestHero(1, TALENT_ROLE_GUARDIAN, TALENT_TEST_POWER, HEALTH);
    SimUnit *mage = TalentTestHero(2, TALENT_ROLE_ARCANE, TALENT_TEST_POWER, HEALTH);
    TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    TalentTestHitsAll(FOE);
    TalentTestLearn(0, "unyielding:1");
    first->health = second->health = mage->health = 10;
    TalentTestTurn(FOE);
    assert(first->alive && first->health == LEFT && !second->alive && !mage->alive && s->fallen[0] == 2);
    const BattleSimAction *raised = TalentTestOnlyPerkAction("unyielding");
    assert(raised->targets[0].unit == 0 && raised->targets[0].health_delta == LEFT - SIM_HEALTH_LEFT_BY_SURVIVAL);
    TalentTestTurn(FOE);
    assert(!first->alive && s->fallen[0] == 3 && TalentTestPerkActions("unyielding") == 1);
}

static void TestNineLivesRaiseOneCreatureOnceAndCountAsNoFall(void) {
    enum { FOE = TALENT_TEST_ENEMY(0), HEALTH = 5000, LEFT = 2000 };
    BattleSim *s = TalentTestBegin();
    SimUnit *tank = TalentTestHero(0, TALENT_ROLE_GUARDIAN, TALENT_TEST_POWER, 10);
    SimUnit *creature = TalentTestHero(1, TALENT_ROLE_CREATURE, TALENT_TEST_POWER, HEALTH);
    SimUnit *giant = TalentTestHero(SQUAD_SLOT_LARGE, TALENT_ROLE_GIANT, TALENT_TEST_POWER, HEALTH);
    TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    TalentTestHitsAll(FOE);
    TalentTestLearn(0, "nine_lives:1 avenge_the_pack:1");
    creature->health = 10;
    TalentTestTurn(FOE);
    assert(!tank->alive && creature->alive && creature->health == LEFT && s->fallen[0] == 1);
    assert(giant->power == TALENT_TEST_POWER && TalentTestPerkActions("avenge_the_pack") == 0);
    giant->health = 10;
    TalentTestTurn(FOE);
    assert(!giant->alive && creature->power == 1500 && TalentTestPerkActions("nine_lives") == 1);

    TalentTestBegin();
    creature = TalentTestHero(0, TALENT_ROLE_CREATURE, TALENT_TEST_POWER, HEALTH);
    TalentTestSturdyHero(FOE, TALENT_ROLE_RANGER);
    TalentTestLearn(0, "nine_lives:1");
    SimAttack(&talent_battle.sim, FOE, &SIM_RECIPE_DEFAULT, &(AttackRecipe){.assassinate_pct = 100}, true, false);
    assert(creature->alive && creature->health == LEFT);
}

static void TestRelentlessGrowsWithEveryTurnSpentAttacking(void) {
    enum { FOE = TALENT_TEST_ENEMY(0) };
    BattleSim *s = TalentTestBegin();
    SimUnit *berserker = TalentTestSturdyHero(0, TALENT_ROLE_BERSERKER);
    SimUnit *foe = TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    TalentTestLearn(0, "relentless:1");
    const int damage[] = {1000, 1080, 1160, 1240, 1320, 1400, 1400};
    for (int turn = 0; turn < 7; turn++) {
        if (turn == 2) {
            berserker->stunned = true;
            TalentTestTurn(0);
        }
        int before = foe->health;
        TalentTestTurn(0);
        assert(before - foe->health == damage[turn]);
    }
    assert(berserker->power == TALENT_TEST_POWER && s->units[FOE].talents.ramp_damage_pct == 0);
}

static void TestRampageGrantsOneMoreAttackATurn(void) {
    TalentTestBegin();
    TalentTestSturdyHero(0, TALENT_ROLE_BERSERKER);
    SimUnit *foes[4];
    for (int slot = 0; slot < 4; slot++)
        foes[slot] = TalentTestHero(TALENT_TEST_ENEMY(slot), TALENT_ROLE_CREATURE, TALENT_TEST_POWER, 500);
    TalentTestLearn(0, "rampage:1");
    TalentTestTurn(0);
    assert(foes[0]->alive + foes[1]->alive + foes[2]->alive + foes[3]->alive == 2);
    assert(TalentTestOnlyPerkAction("rampage")->replay_attack);

    BattleSim *s = TalentTestBegin();
    TalentTestSturdyHero(0, TALENT_ROLE_BERSERKER);
    TalentTestHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE, TALENT_TEST_POWER, 1500);
    TalentTestLearn(0, "rampage:1");
    TalentTestTurn(0);
    assert(s->action_count == 1 && TalentTestPerkActions("rampage") == 0);
    TalentTestTurn(0);
    assert(SimTeamDead(s, 1) && TalentTestPerkActions("rampage") == 0);
}

static void TestBloodFrenzyDoublesDamageAtHalfHealth(void) {
    enum { FOE = TALENT_TEST_ENEMY(0), HALF = TALENT_TEST_HEALTH / 2 };
    TalentTestBegin();
    SimUnit *berserker = TalentTestSturdyHero(0, TALENT_ROLE_BERSERKER);
    TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    TalentTestLearn(0, "blood_frenzy:1");
    berserker->health = HALF + 1;
    assert(TalentTestLoss(0, FOE) == 1000);
    berserker->health = HALF;
    assert(TalentTestLoss(0, FOE) == 2000);
}

static void TestLifestealFollowsTheHealthReallyTaken(void) {
    enum { FOE = TALENT_TEST_ENEMY(0), WOUNDED = 10000 };
    const struct {
        TalentRole role;
        const char *group, *ranks;
        int damage, healed;
    } cases[] = {
        {TALENT_ROLE_BERSERKER, "Reavers", "reavers_hunger:3", 1150, 172},
        {TALENT_ROLE_ARCANE, "Blood_Mage", "blood_magic:3", 1090, 163},
    };
    for (int i = 0; i < 2; i++) {
        TalentTestBegin();
        SimUnit *drinker = TalentTestSturdyHero(0, cases[i].role);
        TestAddGroup(&talent_battle.chars[0], cases[i].group);
        SimUnit *foe = TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
        TalentTestLearn(0, cases[i].ranks);
        drinker->health = WOUNDED;
        assert(TalentTestLoss(0, FOE) == cases[i].damage && drinker->health == WOUNDED + cases[i].healed);
        drinker->curse_health = true;
        TalentTestLoss(0, FOE);
        assert(drinker->health == WOUNDED + cases[i].healed);
        drinker->curse_health = false;
        drinker->health = drinker->max_health - 5;
        TalentTestLoss(0, FOE);
        assert(drinker->health == drinker->max_health);
        drinker->health = WOUNDED;
        foe->health = 200;
        TalentTestLoss(0, FOE);
        assert(!foe->alive && drinker->health == WOUNDED + 30);
    }
}

static int TalentTestRepeats(TalentRole role, const char *ranks, const char *perk) {
    int repeats = 0;
    for (int battle = 0; battle < TALENT_TEST_SEEDS; battle++) {
        TalentTestBegin()->rng = TalentTestSeed(battle);
        TalentTestSturdyHero(role == TALENT_ROLE_GIANT ? SQUAD_SLOT_LARGE : 0, role);
        TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE);
        TalentTestLearn(0, ranks);
        TalentTestTurn(role == TALENT_ROLE_GIANT ? SQUAD_SLOT_LARGE : 0);
        int repeated = perk ? TalentTestPerkActions(perk) : 0;
        int lost = TALENT_TEST_HEALTH - talent_battle.sim.units[TALENT_TEST_ENEMY(0)].health;
        assert(repeated <= 1 && lost == (1 + repeated) * TALENT_TEST_POWER);
        repeats += repeated;
    }
    return repeats;
}

static void TestRepeatPerksRollTheirStatedChance(void) {
    assert(TalentTestAbout(TalentTestRepeats(TALENT_ROLE_RANGER, "pinning_shot:1", "pinning_shot"), 25));
    const char *quick_drainer = "draining_shot:1 quick_hands:3";
    assert(TalentTestAbout(TalentTestRepeats(TALENT_ROLE_RANGER, quick_drainer, "draining_shot"), 34));
    assert(TalentTestAbout(TalentTestRepeats(TALENT_ROLE_ARCANE, "arcane_echo:1", "arcane_echo"), 25));
    assert(TalentTestAbout(TalentTestRepeats(TALENT_ROLE_GIANT, "titans_fury:1", "titans_fury"), 40));
    assert(TalentTestRepeats(TALENT_ROLE_CREATURE, "titans_fury:1", "titans_fury") == 0);
    assert(TalentTestRepeats(TALENT_ROLE_RANGER, "quick_hands:3", NULL) == 0);
}

static SimUnit *TalentTestRepeater(TalentRole role, const char *ranks) {
    TalentTestBegin();
    SimUnit *hero = TalentTestSturdyHero(0, role);
    TalentTestLearn(0, ranks);
    hero->talents.effects[TALENT_AGAIN_CHANCE] = 100;
    return hero;
}

static void TestAGiantWispNeverAttacksWithTitansFury(void) {
    enum { FOE = TALENT_TEST_ENEMY(0) };
    TalentTestBegin();
    SimUnit *wisp = TalentTestSturdyHero(SQUAD_SLOT_LARGE, TALENT_ROLE_GIANT);
    Ability *ability = &talent_battle.abilities[SQUAD_SLOT_LARGE];
    StrCopy(ability->key, sizeof(ability->key), "WISP_ATTACK_ABILITY_KEY");
    SimUnit *foe = TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    TalentTestLearn(0, "titans_fury:1");
    wisp->talents.effects[TALENT_AGAIN_CHANCE] = 0;
    TalentTestTurn(SQUAD_SLOT_LARGE);
    assert(foe->health == TALENT_TEST_HEALTH);
    wisp->talents.effects[TALENT_AGAIN_CHANCE] = 100;
    TalentTestTurn(SQUAD_SLOT_LARGE);
    assert(foe->health == TALENT_TEST_HEALTH);
}

static void TestDrainingShotAlwaysDrainsForAHeroWithARarerDrainOfTheirOwn(void) {
    int drained = 0;
    for (int battle = 0; battle < TALENT_TEST_SEEDS; battle++) {
        SimUnit *ranger = TalentTestRepeater(TALENT_ROLE_RANGER, "draining_shot:1");
        SimUnit *foe = TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE);
        Ability *ability = &talent_battle.abilities[0];
        StrCopy(ability->key, sizeof(ability->key), "attack_all_chance20_stun_heavyslow_curseboth_powerdrain50");
        TalentTestHitsAll(0);
        talent_battle.sim.rng = TalentTestSeed(battle);
        TalentTestTurn(0);
        drained += foe->power <= TALENT_TEST_POWER - ranger->power * 40 / 100;
    }
    assert(drained == TALENT_TEST_SEEDS);
}

static void TestTheSecondStrikeOfPinningShotStunsEachEnemyOnce(void) {
    SimUnit *ranger = TalentTestRepeater(TALENT_ROLE_RANGER, "pinning_shot:1");
    SimUnit *foe = TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE);
    assert(ranger->talents.effects[TALENT_AGAIN_STUN] == 50);
    ranger->talents.effects[TALENT_AGAIN_STUN] = 100;
    TalentTestTurn(0);
    assert(foe->stunned && TALENT_TEST_HEALTH - foe->health == 2 * TALENT_TEST_POWER);
    TalentTestTurn(TALENT_TEST_ENEMY(0));
    assert(!foe->stunned && ranger->health == TALENT_TEST_HEALTH);
    TalentTestTurn(0);
    assert(!foe->stunned && TALENT_TEST_HEALTH - foe->health == 4 * TALENT_TEST_POWER);

    int stuns = 0;
    for (int battle = 0; battle < TALENT_TEST_SEEDS; battle++) {
        TalentTestRepeater(TALENT_ROLE_RANGER, "pinning_shot:1");
        foe = TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_GUARDIAN);
        TalentTestLearn(1, "stand_firm:2");
        talent_battle.sim.rng = TalentTestSeed(battle);
        TalentTestTurn(0);
        stuns += foe->stunned;
    }
    assert(TalentTestAbout(stuns, 35));
}

static void TestTheSecondStrikeOfDrainingShotDrainsPower(void) {
    SimUnit *ranger = TalentTestRepeater(TALENT_ROLE_RANGER, "draining_shot:1");
    SimUnit *foe = TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE);
    ranger->power = 500;
    TalentTestTurn(0);
    assert(foe->power == TALENT_TEST_POWER - 200);
    foe->power = 150;
    TalentTestTurn(0);
    assert(foe->power == 0);
    foe->power = TALENT_TEST_POWER;
    ranger->talents.effects[TALENT_AGAIN_CHANCE] = 0;
    TalentTestTurn(0);
    assert(foe->power == TALENT_TEST_POWER);
}

static void TestTheSecondStrikeOfThroatcutterKillsAnyoneButGiants(void) {
    SimUnit *ranger = TalentTestRepeater(TALENT_ROLE_RANGER, "throatcutter:1");
    SimUnit *foe = TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_GUARDIAN);
    assert(ranger->talents.effects[TALENT_AGAIN_KILL] == 20);
    ranger->talents.effects[TALENT_AGAIN_KILL] = 100;
    ranger->talents.effects[TALENT_AGAIN_CHANCE] = 0;
    TalentTestTurn(0);
    assert(foe->alive);
    ranger->talents.effects[TALENT_AGAIN_CHANCE] = 100;
    TalentTestTurn(0);
    assert(!foe->alive);

    ranger = TalentTestRepeater(TALENT_ROLE_RANGER, "throatcutter:1");
    ranger->talents.effects[TALENT_AGAIN_KILL] = 100;
    SimUnit *giant = TalentTestSturdyHero(TALENT_TEST_ENEMY(SQUAD_SLOT_LARGE), TALENT_ROLE_GIANT);
    TalentTestTurn(0);
    assert(giant->alive && TALENT_TEST_HEALTH - giant->health == 2 * TALENT_TEST_POWER);

    int kills = 0;
    for (int battle = 0; battle < TALENT_TEST_SEEDS; battle++) {
        TalentTestRepeater(TALENT_ROLE_RANGER, "throatcutter:1");
        foe = TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE);
        talent_battle.sim.rng = TalentTestSeed(battle);
        TalentTestTurn(0);
        kills += !foe->alive;
    }
    assert(TalentTestAbout(kills, 20));
}

static void TestAmbushAlwaysRepeatsTheFirstRangerAttackOnly(void) {
    int later_repeats = 0;
    for (int battle = 0; battle < TALENT_TEST_SEEDS; battle++) {
        BattleSim *s = TalentTestBegin();
        s->rng = TalentTestSeed(battle);
        TalentTestSturdyHero(0, TALENT_ROLE_RANGER);
        TalentTestSturdyHero(1, TALENT_ROLE_RANGER);
        TalentTestSturdyHero(2, TALENT_ROLE_BERSERKER);
        SimUnit *foe = TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE);
        TalentTestLearn(0, "ambush:1");
        TalentTestTurn(2);
        assert(TalentTestPerkActions("ambush") == 0 && !s->talent_once[0].attacked_again);
        TalentTestTurn(1);
        assert(TalentTestPerkActions("ambush") == 1);
        assert(TALENT_TEST_HEALTH - foe->health == 3 * TALENT_TEST_POWER);
        TalentTestTurn(0);
        later_repeats += TalentTestPerkActions("ambush") - 1;
    }
    assert(TalentTestAbout(later_repeats, 25));
}

static void TestArcaneEchoRepeatsTheAttackButNotItsBonuses(void) {
    GearTestReset();
    int charm = GearTestDef(GEAR_STAT_CRIT, 3, GEAR_ON_SELF_ATTACK, PASSIVE_SCOPE_SELF, GEAR_BASIS_BASE);
    SimUnit *mage = TalentTestRepeater(TALENT_ROLE_ARCANE, "arcane_echo:1");
    talent_battle.chars[0].gear.defs[0] = (short)(charm + 1);
    Ability *spell = &talent_battle.abilities[0];
    StrCopy(spell->key, sizeof(spell->key), "ABILITY_DAMAGE_ALL_GAINPOWER");
    TalentTestHitsAll(0);
    SimUnit *foes[2] = {
        TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE),
        TalentTestSturdyHero(TALENT_TEST_ENEMY(1), TALENT_ROLE_CREATURE)
    };
    TalentTestTurn(0);
    assert(TalentTestOnlyPerkAction("arcane_echo")->target_count == 2);
    for (int i = 0; i < 2; i++) assert(TALENT_TEST_HEALTH - foes[i]->health == 1000 + 1250);
    assert(mage->power == 1250 && mage->crit_pct == 3.0f);
    GearTestReset();
}

static void TestARepeatedAttackGivesNoPerHitHealOrCrit(void) {
    float crit_pct[2];
    int health[2];
    for (int repeats = 0; repeats < 2; repeats++) {
        SimUnit *ranger = TalentTestRepeater(TALENT_ROLE_RANGER, "ambush:1");
        SimUnit *foe = TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE);
        Ability *flurry = &talent_battle.abilities[0];
        StrCopy(flurry->key, sizeof(flurry->key), "damage_one_10x_heal5_crit2_small_chance_neg_ailment");
        if (!repeats) memset(&ranger->talents, 0, sizeof(ranger->talents));
        ranger->health = 10000;
        TalentTestTurn(0);
        assert(TalentTestPerkActions("ambush") == repeats && foe->health < TALENT_TEST_HEALTH);
        crit_pct[repeats] = ranger->crit_pct;
        health[repeats] = ranger->health;
    }
    assert(crit_pct[0] > 0.0f && crit_pct[0] == crit_pct[1] && health[0] > 10000 && health[0] == health[1]);
}

static void TestFistOfTheMakerStunsTheStrongestEnemyItCan(void) {
    BattleSim *s = TalentTestBegin();
    TalentTestSturdyHero(0, TALENT_ROLE_ARCANE);
    TalentTestHitsAll(0);
    SimUnit *weak = TalentTestHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE, 300, TALENT_TEST_HEALTH);
    SimUnit *strong = TalentTestHero(TALENT_TEST_ENEMY(1), TALENT_ROLE_GUARDIAN, 500, TALENT_TEST_HEALTH);
    SimUnit *immune = TalentTestHero(TALENT_TEST_ENEMY(2), TALENT_ROLE_CREATURE, 900, TALENT_TEST_HEALTH);
    TalentTestLearn(0, "fist_of_the_maker:1");
    TalentTestLearn(1, "stand_firm:3");
    weak->gear.stun_immune = strong->gear.stun_immune = immune->gear.stun_immune = true;
    TalentTestTurn(0);
    assert(!weak->stunned && !strong->stunned && !immune->stunned && TalentTestPerkActions("fist_of_the_maker") == 0);

    weak->gear.stun_immune = strong->gear.stun_immune = false;
    TalentTestTurn(0);
    assert(strong->stunned && !weak->stunned && !immune->stunned);
    const BattleSimAction *stun = TalentTestOnlyPerkAction("fist_of_the_maker");
    assert(stun->ailments == AIL_STUNNED && stun->target_count == 1 && stun->targets[0].unit == TALENT_TEST_ENEMY(1));
    strong->stunned = false;
    TalentTestTurn(0);
    assert(!strong->stunned && !weak->stunned && TalentTestPerkActions("fist_of_the_maker") == 1);
    assert(s->talent_once[0].stunned && !s->talent_once[1].stunned);
}

static void TestADeadMageStunsNoOne(void) {
    BattleSim *s = TalentTestBegin();
    SimUnit *mage = TalentTestHero(0, TALENT_ROLE_ARCANE, TALENT_TEST_POWER, 1);
    TalentTestHitsAll(0);
    SimUnit *foe = TalentTestSturdyHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE);
    TalentTestLearn(0, "fist_of_the_maker:1");
    mage->alive = false;
    const AttackRecipe hit = {0};
    SimTalentStun(s, 0, &hit, &(BattleSimTarget){.unit = TALENT_TEST_ENEMY(0)}, 1);
    assert(!foe->stunned && !s->talent_once[0].stunned);
    mage->alive = true;
    SimTalentStun(s, 0, &hit, &(BattleSimTarget){.unit = TALENT_TEST_ENEMY(0)}, 1);
    assert(foe->stunned && s->talent_once[0].stunned);
}

static void TestWalkingBombHurtsTheRestOnceAndNeverChains(void) {
    BattleSim *s = TalentTestBegin();
    TalentTestSturdyHero(0, TALENT_ROLE_ARCANE);
    TalentTestHitsRow(0);
    SimUnit *struck = TalentTestHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE, TALENT_TEST_POWER, 900);
    SimUnit *caught = TalentTestHero(TALENT_TEST_ENEMY(2), TALENT_ROLE_CREATURE, TALENT_TEST_POWER, 1500);
    SimUnit *giant = TalentTestSturdyHero(TALENT_TEST_ENEMY(SQUAD_SLOT_LARGE), TALENT_ROLE_GIANT);
    TalentTestLearn(0, "walking_bomb:1 arcane_might:5");
    TalentTestTurn(0);
    const BattleSimAction *blast = TalentTestOnlyPerkAction("walking_bomb");
    assert(!struck->alive && !caught->alive && blast->target_count == 2);
    assert(TALENT_TEST_HEALTH - giant->health == 1100 && s->fallen[1] == 2);
    TalentTestTurn(0);
    assert(TALENT_TEST_HEALTH - giant->health == 2200 && TalentTestPerkActions("walking_bomb") == 1);
    giant->gear.damage_resist_pct = 50;
    TalentTestHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE, TALENT_TEST_POWER, 900);
    int before = giant->health;
    TalentTestTurn(0);
    assert(before - giant->health == 550);
}

static void TestAvengersGainPowerWhenOneOfThePackFalls(void) {
    enum { FOE = TALENT_TEST_ENEMY(0) };
    TalentTestBegin();
    SimUnit *creatures[2] = {
        TalentTestSturdyHero(0, TALENT_ROLE_CREATURE), TalentTestSturdyHero(1, TALENT_ROLE_CREATURE)
    };
    SimUnit *mage = TalentTestSturdyHero(2, TALENT_ROLE_ARCANE);
    SimUnit *cursed = TalentTestSturdyHero(3, TALENT_ROLE_CREATURE);
    SimUnit *giant = TalentTestSturdyHero(SQUAD_SLOT_LARGE, TALENT_ROLE_GIANT);
    SimUnit *foe = TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    TalentTestHitsAll(FOE);
    TalentTestLearn(0, "avenge_the_pack:1");
    TalentTestLearn(1, "avenge_the_pack:1");
    creatures[0]->power = 1200;
    mage->health = 1;
    TalentTestTurn(FOE);
    assert(!mage->alive && creatures[0]->power == 1200 && TalentTestPerkActions("avenge_the_pack") == 0);
    creatures[1]->health = 1;
    cursed->curse_power = true;
    TalentTestTurn(FOE);
    assert(!creatures[1]->alive && creatures[0]->power == 1700 && giant->power == 1500);
    assert(cursed->power == TALENT_TEST_POWER && foe->power == TALENT_TEST_POWER);
    assert(TalentTestOnlyPerkAction("avenge_the_pack")->target_count == 2);
    creatures[0]->health = cursed->health = 1;
    TalentTestTurn(FOE);
    assert(giant->alive && giant->power == 2500);
}

static void TestFeastingBeastsHealAndGrowWhenAnEnemyFalls(void) {
    BattleSim *s = TalentTestBegin();
    SimUnit *mage = TalentTestSturdyHero(0, TALENT_ROLE_ARCANE);
    SimUnit *creature = TalentTestSturdyHero(1, TALENT_ROLE_CREATURE);
    SimUnit *cursed = TalentTestSturdyHero(3, TALENT_ROLE_CREATURE);
    SimUnit *giant = TalentTestSturdyHero(SQUAD_SLOT_LARGE, TALENT_ROLE_GIANT);
    TalentTestHero(TALENT_TEST_ENEMY(0), TALENT_ROLE_CREATURE, TALENT_TEST_POWER, 10);
    TalentTestHero(TALENT_TEST_ENEMY(1), TALENT_ROLE_CREATURE, TALENT_TEST_POWER, 10);
    TalentTestSturdyHero(TALENT_TEST_ENEMY(2), TALENT_ROLE_CREATURE);
    TalentTestHitsAll(0);
    TalentTestLearn(0, "feast:1");
    mage->health = creature->health = cursed->health = 10000;
    giant->health = TALENT_TEST_HEALTH - 5;
    cursed->curse_health = cursed->curse_power = true;
    TalentTestTurn(0);
    assert(s->fallen[1] == 2 && TalentTestOnlyPerkAction("feast")->target_count == 2);
    assert(creature->health == 60000 && creature->power == 1500);
    assert(giant->health == TALENT_TEST_HEALTH && giant->power == 1500);
    assert(cursed->health == 10000 && cursed->power == TALENT_TEST_POWER);
    assert(mage->health == 10000 && mage->power == TALENT_TEST_POWER);
}

static void TestHeroesWhoNeverAttackGetNoAttackFromTalents(void) {
    enum { FOE = TALENT_TEST_ENEMY(0) };
    TalentTestBegin();
    SimUnit *healer = TalentTestSturdyHero(0, TALENT_ROLE_ARCANE);
    SimUnit *banner = TalentTestSturdyHero(1, TALENT_ROLE_GUARDIAN);
    SimUnit *foe = TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    talent_battle.abilities[0].mechanics = talent_battle.abilities[1].mechanics = ABILITY_ATTACK_NONE;
    StrCopy(talent_battle.abilities[0].key, sizeof(talent_battle.abilities[0].key), "damage_all_drainpower_cursepower");
    TalentTestHitsAll(FOE);
    TalentTestLearn(0, "arcane_echo:1 fist_of_the_maker:1 riposte:1");
    healer->talents.effects[TALENT_AGAIN_CHANCE] = banner->talents.effects[TALENT_COUNTER_CHANCE] = 100;
    TalentTestTurn(0);
    assert(foe->curse_power && !foe->stunned && !talent_battle.sim.talent_once[0].stunned);
    TalentTestTurn(FOE);
    assert(foe->health == TALENT_TEST_HEALTH);
}

static void TestGuardiansCannotAnswerAHiddenAttacker(void) {
    enum { FOE = TALENT_TEST_ENEMY(0) };
    TalentTestBegin();
    SimUnit *guardian = TalentTestSturdyHero(0, TALENT_ROLE_GUARDIAN);
    SimUnit *foe = TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    TalentTestLearn(0, "riposte:1 spiked_armor:1 second_wind:5");
    guardian->talents.effects[TALENT_COUNTER_CHANCE] = 100;
    foe->gear.stealth = true;
    TalentTestTurn(FOE);
    assert(TALENT_TEST_HEALTH - guardian->health == TALENT_TEST_POWER && foe->health == TALENT_TEST_HEALTH);
    guardian->gear.perceptive = true;
    TalentTestTurn(FOE);
    assert(TALENT_TEST_HEALTH - foe->health == 150 + 1500);
}

static void TestOnlyStatTalentsWorkAgainstAGuildBoss(void) {
    static BattleRoster player, boss;
    static BattleSim sim;
    memset(&player, 0, sizeof(player));
    for (int slot = 0; slot < 2; slot++) {
        TestCharacter(
            &player.chars[slot], &player.abilities[slot], "pack", "ABILITY_DAMAGE_ONE", TARGET_ONE, 1000, 1000
        );
        player.present[slot] = true;
    }
    player.talents = TalentTestBuild("feral_might:5 pack_bond:5 keen_senses:5 nine_lives:1 avenge_the_pack:1");
    assert(GuildBossRoster(&boss, GuildBossAt(0)) && boss.stat_talents_only);
    RenownTestSetUp(&sim, &player, &boss);
    SimTalents kept = sim.units[0].talents;
    assert(kept.effects[TALENT_POWER] == 25 && kept.effects[TALENT_HEALTH] == 20 && kept.versus_count == 0);
    assert(kept.effects[TALENT_SURVIVE_HEALTH] == 0 && kept.effects[TALENT_ALLY_FALL_POWER] == 0);
    int boss_power = sim.units[TALENT_TEST_ENEMY(SQUAD_SLOT_LARGE)].power, powered = sim.units[0].power;

    boss.stat_talents_only = false;
    RenownTestSetUp(&sim, &player, &boss);
    assert(sim.units[0].talents.effects[TALENT_SURVIVE_HEALTH] == 40 && sim.units[0].talents.versus_count == 1);
    assert(sim.units[0].power == powered && sim.units[TALENT_TEST_ENEMY(SQUAD_SLOT_LARGE)].power == boss_power);

    TalentBuild stats = TalentStatsOnly(&player.talents);
    TalentBuild expected = TalentTestBuild("feral_might:5 pack_bond:5");
    assert(!memcmp(&stats, &expected, sizeof(stats)));
}

static BattlePlay *TalentTestStage(void) {
    static BattlePlay bp;
    memset(&bp, 0, sizeof(bp));
    bp.state = BP_ACT_DELAY;
    bp.speed_mult = bp.slowmo = 1.0f;
    for (int idx = 0; idx < SIM_UNIT_COUNT; idx++) {
        const SimUnit *u = &talent_battle.sim.units[idx];
        const BattleSpot *spot = BpSpot(idx / SQUAD_SLOT_COUNT, idx % SQUAD_SLOT_COUNT);
        Vector3 home = {spot->x, BATTLE_MARKER_Y, spot->z};
        *BpUnitAt(&bp, idx) = (BpUnit){
            .health = u->health,
            .max_health = u->max_health,
            .power = u->power,
            .start_power = u->power,
            .pos = home,
            .home = home,
        };
    }
    return &bp;
}

static Battle *TalentTestSilentBattle(void) {
    static Battle b;
    static BattleSfx silent[3];
    static const char *const names[] = {"gui_fx_heal", "gui_fx_power_up", "vfx_critical_hit"};
    memset(&b, 0, sizeof(b));
    for (int i = 0; i < 3; i++) {
        silent[i] = (BattleSfx){0};
        StrCopy(silent[i].name, sizeof(silent[i].name), names[i]);
    }
    b.sfx = silent;
    b.sfx_count = b.sfx_capacity = 3;
    for (int side = 0; side < 2; side++)
        for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) b.unit_audio[side][slot].bound = true;
    return &b;
}

static void TalentTestWatchToTheEnd(BattlePlay *bp, Battle *b) {
    enum { MOST_FRAMES = 20000 };
    bp->sim = talent_battle.sim;
    for (int frame = 0; bp->state != BP_ACT_DELAY || bp->action < bp->sim.action_count; frame++) {
        assert(frame < MOST_FRAMES);
        BattlePlayUpdate(bp, b, 0.02f);
    }
}

static void TestTalentHealsShowOnlyASmallNumber(void) {
    enum { FOE = TALENT_TEST_ENEMY(0), WOUNDED = 10000 };
    const struct {
        TalentRole role;
        const char *group, *ranks;
        int attacker, healed;
    } cases[] = {
        {TALENT_ROLE_GUARDIAN, NULL, "second_wind:5", FOE, 5000},
        {TALENT_ROLE_BERSERKER, "Reavers", "reavers_hunger:3", 0, 172},
        {TALENT_ROLE_ARCANE, "Blood_Mage", "blood_magic:3", 0, 163},
    };
    for (int i = 0; i < 3; i++) {
        BattleSim *s = TalentTestBegin();
        SimUnit *hero = TalentTestSturdyHero(0, cases[i].role);
        if (cases[i].group) TestAddGroup(&talent_battle.chars[0], cases[i].group);
        TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
        TalentTestLearn(0, cases[i].ranks);
        hero->health = WOUNDED;
        BattlePlay *bp = TalentTestStage();
        Battle *b = TalentTestSilentBattle();
        TalentTestTurn(cases[i].attacker);
        bp->sim = *s;
        assert(s->action_count == 2 && s->actions[0].replay_attack && BpIsQuietHeal(&s->actions[1]));

        BpApplyCurrentAction(bp, b);
        assert(bp->action == 1 && bp->units[0][0].health == hero->health);
        assert(bp->message_count == 1 && ShownMessage(bp, BP_MSG_DAMAGE) && !ShownMessage(bp, BP_MSG_HEAL));
        assert(bp->callout_count == 1 && bp->callouts[0].unit == 0 && !bp->callouts[0].perk);
        assert(bp->callouts[0].health_delta == cases[i].healed && !BpCalloutIsName(&bp->callouts[0]));
        char text[16];
        BattleUiCalloutText(&bp->callouts[0], text, sizeof(text));
        assert(!strcmp(text, TextFormat("+%d", cases[i].healed)));
    }
}

static BpUnit *TalentTestWatchASavingBlow(BattlePlay **played, Battle **stage, TalentRole role, const char *ranks) {
    enum { FOE = TALENT_TEST_ENEMY(0), HEALTH = 5000 };
    static ModelAnimation clips[2];
    static const char *const clip_names[2] = {"death", "hit"};
    for (int i = 0; i < 2; i++) {
        clips[i] = (ModelAnimation){.frameCount = 30};
        StrCopy(clips[i].name, sizeof(clips[i].name), clip_names[i]);
    }
    TalentTestBegin();
    SimUnit *hero = TalentTestHero(0, role, TALENT_TEST_POWER, HEALTH);
    TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
    TalentTestLearn(0, ranks);
    hero->health = 10;
    BattlePlay *bp = *played = TalentTestStage();
    Battle *b = *stage = TalentTestSilentBattle();
    b->squads.clips[0][0] = clips;
    b->squads.clip_counts[0][0] = 2;
    TalentTestTurn(FOE);
    bp->sim = talent_battle.sim;
    BpApplyCurrentAction(bp, b);
    BpUnit *shown = &bp->units[0][0];
    assert(hero->alive && shown->health == SIM_HEALTH_LEFT_BY_SURVIVAL && !shown->dying);
    return shown;
}

static void TestNineLivesFallAndStandUpWhileTheUnyieldingNeverFall(void) {
    BattlePlay *bp;
    Battle *b;
    BpUnit *creature = TalentTestWatchASavingBlow(&bp, &b, TALENT_ROLE_CREATURE, "nine_lives:1");
    assert(creature->down && creature->clip_hold && !strcmp(creature->clip->name, "death"));
    BpAdvanceClip(creature, 5.0f);
    assert(creature->clip && creature->clip_time == 29.0f);
    BpAfterMessages(bp, b);
    assert(!creature->down && !creature->clip_hold && creature->health == 2000 && !creature->dying);
    assert(!strcmp(creature->clip->name, "death") && creature->clip_speed < 0.0f);
    assert(bp->callout_count == 1 && bp->callouts[0].perk == TalentTestDef("nine_lives"));
    BpAdvanceClip(creature, 5.0f);
    assert(!creature->clip && !creature->dead);

    BpUnit *guardian = TalentTestWatchASavingBlow(&bp, &b, TALENT_ROLE_GUARDIAN, "unyielding:1");
    assert(!guardian->down && !strcmp(guardian->clip->name, "hit"));
    BpAfterMessages(bp, b);
    assert(!guardian->down && guardian->health == 1000 && !strcmp(guardian->clip->name, "hit"));
    assert(bp->callout_count == 1 && bp->callouts[0].perk == TalentTestDef("unyielding"));
}

static void TestAHeroWhoCountersStaysSlowedOrHasted(void) {
    enum { FOE = TALENT_TEST_ENEMY(0), HASTED = 40, SLOWED = -40 };
    const int states[] = {HASTED, SLOWED};
    for (int i = 0; i < 2; i++) {
        TalentTestBegin();
        SimUnit *guardian = TalentTestSturdyHero(0, TALENT_ROLE_GUARDIAN);
        TalentTestSturdyHero(FOE, TALENT_ROLE_CREATURE);
        TalentTestLearn(0, "riposte:1");
        guardian->talents.effects[TALENT_COUNTER_CHANCE] = 100;
        BattlePlay *bp = TalentTestStage();
        Battle *b = TalentTestSilentBattle();
        BpUnitAt(bp, 0)->current_initiative = BpUnitAt(bp, FOE)->current_initiative = states[i];
        TalentTestTurn(FOE);
        assert(TalentTestPerkActions("riposte") == 1);
        TalentTestWatchToTheEnd(bp, b);
        assert(BpUnitAt(bp, 0)->current_initiative == states[i] && BpUnitAt(bp, FOE)->current_initiative == 0);

        TalentTestTurn(0);
        TalentTestWatchToTheEnd(bp, b);
        assert(BpUnitAt(bp, 0)->current_initiative == 0);
    }
}

static void TestBattleLabelsNeverCoverEachOther(void) {
    enum { CROWDS = 400, LABELS = BP_MAX_CALLOUTS + 1 };
    const float touching = 0.01f;
    BattleSim *dice = TalentTestBegin();
    for (int crowd = 0; crowd < CROWDS; crowd++) {
        Rectangle taken[LABELS];
        float spread = (float)(crowd % 8) * 60.0f;
        for (int placed = 0; placed < LABELS; placed++) {
            float across = (float)SimRange(dice, 0, 1000) / 1000.0f;
            float down = (float)SimRange(dice, 0, 1000) / 1000.0f;
            Rectangle plate = {300.0f + across * spread, CALLOUT_TOP_LIMIT + down * spread, 180.3f, 48.64f};
            plate.y += BattleUiCalloutClearShift(plate, taken, placed);
            assert(plate.y >= CALLOUT_TOP_LIMIT - touching);
            Rectangle inside = {
                plate.x + touching, plate.y + touching, plate.width - 2.0f * touching, plate.height - 2.0f * touching
            };
            for (int i = 0; i < placed; i++) assert(!CheckCollisionRecs(inside, taken[i]));
            taken[placed] = plate;
        }
    }
    Rectangle alone = {300.0f, 400.0f, 180.0f, 50.0f};
    assert(BattleUiCalloutClearShift(alone, NULL, 0) == 0.0f);
}

static void TestARenownRankUpGetsItsOwnResultsStage(void) {
    static BattleResultsFlow flow;
    BattleResultsFlowInitialize(&flow);
    BattleResultsPresentation ranked = {
        .victory = true, .xp = 20, .renown_rank_pre = 10, .renown_rank_post = 11, .renown_gems = 10
    };
    BattleResultsFlowStart(&flow, ranked);
    assert(flow.stage == BATTLE_RESULTS_RENOWN_RANK);
    BattleResultsAdvance(&flow);
    assert(flow.stage == BATTLE_RESULTS_REWARDS);

    BattleResultsPresentation both = {
        .victory = true, .xp = 20, .player_level_pre = 9, .player_level_post = 10, .renown_rank_post = 1
    };
    BattleResultsFlowStart(&flow, both);
    assert(flow.stage == BATTLE_RESULTS_PLAYER_LEVEL);
    BattleResultsAdvance(&flow);
    assert(flow.stage == BATTLE_RESULTS_RENOWN_RANK);
    BattleResultsAdvance(&flow);
    assert(flow.stage == BATTLE_RESULTS_REWARDS);

    BattleResultsPresentation steady = {.victory = true, .xp = 20, .renown_rank_pre = 4, .renown_rank_post = 4};
    BattleResultsFlowStart(&flow, steady);
    assert(flow.stage == BATTLE_RESULTS_REWARDS);
}

#define TEST_RANKED_LADDER_ROWS                                                                                        \
    "\"players\":[{\"id\":\"veteran\",\"name\":\"Varric\",\"level\":40,\"trophies\":1000000,\"banners\":1000000,"      \
    "\"renown_rank\":24},"                                                                                             \
    "{\"id\":\"rising\",\"name\":\"Isabela\",\"level\":40,\"trophies\":900000,\"banners\":900000,"                     \
    "\"renown_rank\":1},"                                                                                              \
    "{\"id\":\"fresh\",\"name\":\"Merrill\",\"level\":3,\"trophies\":800000,\"banners\":800000},"                      \
    "{\"id\":\"negative\",\"name\":\"Bodahn\",\"level\":3,\"trophies\":700000,\"banners\":700000,"                     \
    "\"renown_rank\":-4},"                                                                                             \
    "{\"id\":\"worded\",\"name\":\"Sandal\",\"level\":3,\"trophies\":600000,\"banners\":600000,"                       \
    "\"renown_rank\":\"12\"}]"
#define TEST_RANKED_LADDER_REPLY "{" TEST_RANKED_LADDER_ROWS "}"
#define TEST_RANKED_EVENT_LADDER_REPLY "{\"cycle\":7000," TEST_RANKED_LADDER_ROWS "}"
#define TEST_RANKED_LADDER_ROW_COUNT 5
#define TEST_VIEWER_RENOWN_RANK 12

static void AssertLadderRowsCarryTheirRenownRanks(const PvpLadder *ladder) {
    static const int sent[TEST_RANKED_LADDER_ROW_COUNT] = {24, 1, 0, 0, 0};
    assert(ladder->player_count == TEST_RANKED_LADDER_ROW_COUNT);
    for (int row = 0; row < TEST_RANKED_LADDER_ROW_COUNT; row++) assert(ladder->players[row].renown_rank == sent[row]);
}

static void TestLadderRowsCarryEachRivalsRenownRank(void) {
    static PvpLadder ladder;
    memset(&ladder, 0, sizeof(ladder));
    TestLadderAdopt(&ladder, TEST_RANKED_LADDER_REPLY);
    AssertLadderRowsCarryTheirRenownRanks(&ladder);

    static PvpEventLadder event;
    memset(&event, 0, sizeof(event));
    TestEventLadderAdopt(&event, TEST_RANKED_EVENT_LADDER_REPLY);
    AssertLadderRowsCarryTheirRenownRanks(&event.rivals);

    Player viewer = RenownTestPlayer(TEST_VIEWER_RENOWN_RANK);
    static PvpRankEntry entries[PVP_LEADERBOARD_CAPACITY];
    int count = PvpLadderBuild(&ladder, entries, TEST_LADDER_TROPHIES_ABOVE_EVERY_BOT / 2, TEST_LADDER_DAY);
    int rivals = 0, viewers = 0, bots = 0;
    for (int i = 0; i < count; i++) {
        const PvpRankEntry *entry = &entries[i];
        int shown = PvpLadderEntryBadges(&ladder, entry, &viewer).renown_rank;
        if (entry->bot == PVP_RANK_RIVAL) {
            rivals++;
            assert(shown == ladder.players[entry->rival].renown_rank);
        } else if (entry->bot == PVP_RANK_PLAYER) {
            viewers++;
            assert(shown == TEST_VIEWER_RENOWN_RANK);
        } else {
            bots++;
            assert(shown == 0);
        }
    }
    assert(rivals == TEST_RANKED_LADDER_ROW_COUNT && viewers == 1 && bots > 0);
    assert(PvpLadderEntryBadges(&ladder, &entries[0], &viewer).renown_rank == 24);

    Player below_the_first_rank = RenownTestPlayer(0);
    PvpRankEntry own_row = {.bot = PVP_RANK_PLAYER};
    assert(PvpLadderEntryBadges(&ladder, &own_row, &below_the_first_rank).renown_rank == 0);
}

#define TEST_RANKED_GUILD_STATE                                                                                        \
    "{\"rank\":2,\"guild\":{\"id\":\"champions\",\"name\":\"Champions\",\"members\":["                                 \
    "{\"id\":\"leader\",\"name\":\"Hawke\",\"rank\":2,\"player_level\":40,\"renown_rank\":31},"                        \
    "{\"id\":\"officer\",\"name\":\"Varric\",\"rank\":1,\"player_level\":40,\"renown_rank\":9},"                       \
    "{\"id\":\"recruit\",\"name\":\"Merrill\",\"rank\":0,\"player_level\":12},"                                        \
    "{\"id\":\"negative\",\"name\":\"Bodahn\",\"rank\":0,\"player_level\":12,\"renown_rank\":-2}],"                    \
    "\"pending_requests\":["                                                                                           \
    "{\"id\":\"seasoned\",\"name\":\"Isabela\",\"player_level\":40,\"renown_rank\":20},"                               \
    "{\"id\":\"novice\",\"name\":\"Sandal\",\"player_level\":4}]}}"
#define TEST_RANKED_GUILD_CHAT                                                                                         \
    "{\"rank\":2,\"messages\":["                                                                                       \
    "{\"id\":1,\"player_id\":\"leader\",\"player_name\":\"Hawke\",\"player_rank\":2,\"player_level\":40,"              \
    "\"text\":\"To the arena\",\"renown_rank\":31},"                                                                   \
    "{\"id\":2,\"player_id\":\"recruit\",\"player_name\":\"Merrill\",\"player_rank\":0,\"player_level\":12,"           \
    "\"text\":\"Coming\"},"                                                                                            \
    "{\"id\":3,\"title\":\"GUILD_EVENT_TITLE\",\"text\":\"GUILD_EVENT_TEXT\",\"params\":[],\"renown_rank\":31}]}"
#define TEST_RANKED_WORLD_CHAT                                                                                         \
    "{\"last_message_id\":2,\"messages\":["                                                                            \
    "{\"id\":1,\"player_id\":\"stranger\",\"player_name\":\"Isabela\",\"player_level\":40,"                            \
    "\"guild_name\":\"Raiders\",\"text\":\"Anyone for a duel?\",\"renown_rank\":40},"                                  \
    "{\"id\":2,\"player_id\":\"novice\",\"player_name\":\"Sandal\",\"player_level\":4,\"text\":\"Enchantment\"}]}"
#define TEST_RANKED_ONSLAUGHT_FORMAT                                                                                   \
    "{\"cycle\":%lld,\"members\":["                                                                                    \
    "{\"id\":\"leader\",\"name\":\"Hawke\",\"banners\":900,\"renown_rank\":31},"                                       \
    "{\"id\":\"recruit\",\"name\":\"Merrill\",\"banners\":400},"                                                       \
    "{\"id\":\"departed\",\"name\":\"Anders\",\"banners\":100,\"renown_rank\":\"7\"}]}"

static void TestGuildAnswer(Guild *guild, GuildRequestKind kind, const char *reply_text) {
    cJSON *reply = cJSON_Parse(reply_text);
    assert(reply);
    GuildHandleAnswer(guild, kind, GUILD_HTTP_OK, reply);
    cJSON_Delete(reply);
}

static int TestGuildMemberRenownRank(const GuildInfo *info, const char *id) {
    for (int i = 0; i < info->member_total; i++)
        if (!strcmp(info->members[i].id, id)) return info->members[i].renown_rank;
    assert(!"the guild lists no such member");
    return 0;
}

static void TestGuildListsAndChatCarryEachPlayersRenownRank(void) {
    static Guild guild;
    GuildInitialize(&guild);
    TestGuildAnswer(&guild, GUILD_REQUEST_STATE, TEST_RANKED_GUILD_STATE);
    const GuildInfo *mine = &guild.mine;
    assert(GuildIsMember(&guild) && mine->member_total == 4 && mine->applicant_count == 2);
    assert(TestGuildMemberRenownRank(mine, "leader") == 31 && TestGuildMemberRenownRank(mine, "officer") == 9);
    assert(TestGuildMemberRenownRank(mine, "recruit") == 0 && TestGuildMemberRenownRank(mine, "negative") == 0);
    assert(mine->applicants[0].renown_rank == 20 && mine->applicants[1].renown_rank == 0);

    TestGuildAnswer(&guild, GUILD_REQUEST_MESSAGES, TEST_RANKED_GUILD_CHAT);
    const GuildChannel *chat = &guild.channels[GUILD_CHANNEL_GUILD];
    assert(chat->count == 3 && !chat->lines[0].event && chat->lines[2].event);
    assert(chat->lines[0].renown_rank == 31 && chat->lines[1].renown_rank == 0 && chat->lines[2].renown_rank == 0);

    TestGuildAnswer(&guild, GUILD_REQUEST_WORLD_MESSAGES, TEST_RANKED_WORLD_CHAT);
    const GuildChannel *world = &guild.channels[GUILD_CHANNEL_WORLD];
    assert(world->count == 2 && world->lines[0].renown_rank == 40 && world->lines[1].renown_rank == 0);

    long long finished_cycle = 0;
    TestGuildAnswer(&guild, GUILD_REQUEST_ONSLAUGHT, TextFormat(TEST_RANKED_ONSLAUGHT_FORMAT, finished_cycle));
    const GuildOnslaught *onslaught = GuildOnslaughtFor(&guild, finished_cycle);
    assert(onslaught->ready && onslaught->member_count == 3);
    assert(onslaught->members[0].renown_rank == 31 && onslaught->members[1].renown_rank == 0);
    assert(onslaught->members[2].renown_rank == 0);
}

#define TEST_GUILD_BOSS_BOARD                                                                                          \
    "{\"week\":2972,\"boss\":0,\"attacks_left\":1,\"attacks_per_day\":3,\"in_guild\":true,"                            \
    "\"me\":{\"damage\":5000,\"guild_damage\":5000,\"best\":3000,\"attacks\":2,\"milestones_paid\":0,"                 \
    "\"tiers_paid\":1},"                                                                                               \
    "\"guild\":{\"id\":\"champions\",\"name\":\"Champions\",\"icon\":3,\"tiers\":2,\"level\":3,\"damage\":2000,"       \
    "\"health\":12000,\"dealt\":11000,\"active\":3,\"rank\":1},"                                                       \
    "\"active\":3,\"health\":3000,\"level_growth_pct\":200,\"chest_min_attacks\":3,"                                   \
    "\"tiers\":[3000,9000,21000,45000,93000,189000,381000],"                                                           \
    "\"guilds\":[{\"id\":\"champions\",\"name\":\"Champions\",\"level\":3,\"damage\":2000,\"health\":12000},"          \
    "{\"id\":\"older\",\"name\":\"Older\"}],"                                                                          \
    "\"claimable\":[{\"week\":2971,\"boss\":0,\"milestones_from\":0,\"milestones\":0,\"tiers_from\":1,\"tiers\":2}]}"

static void TestGuildBossLevelsGrowAndCarryDamageLikeTheServer(void) {
    GuildBossFight fight = {.level = {.number = 1, .health = 3000}, .growth_pct = 200};
    GuildBossLevel level = GuildBossLevelAfter(&fight, 100000);
    assert(level.number == 6 && level.health == 96000 && level.dealt == 7000);
    assert(GuildBossLevelLeft(&level) == 89000);
    assert(GuildBossFightLevelsBeaten(&fight, 100000) == 5);
    assert(GuildBossFightLevelsBeaten(&fight, 2999) == 0 && GuildBossFightLevelsBeaten(&fight, 3000) == 1);
    assert(GuildBossFightLevelsBeaten(&fight, -5) == 0 && GuildBossLevelLeftPct(&fight.level) == 1.0f);

    GuildBossFight top = {.level = {.number = 1, .health = LLONG_MAX / 2}, .growth_pct = 200};
    GuildBossLevel saturated = GuildBossLevelAfter(&top, LLONG_MAX);
    assert(saturated.number == 2 && saturated.health == LLONG_MAX && GuildBossLevelLeft(&saturated) > 0);
    GuildBossFight beyond = {.level = saturated, .growth_pct = 200};
    assert(GuildBossFightLevelsBeaten(&beyond, LLONG_MAX) == 0);
}

static void TestGuildBossRulesPayOneChestPerLevelBeaten(void) {
    const GuildBossRules *rules = GuildBossRulesEnsure();
    assert(rules && rules->chest_count == 7 && rules->milestone_count > 0);
    PvpReward first_two = GuildBossClaimReward(0, 0, 0, 2);
    assert(first_two.gems == rules->chests[0].gems + rules->chests[1].gems);
    assert(first_two.gold == rules->chests[0].gold + rules->chests[1].gold);
    PvpReward past_the_end = GuildBossClaimReward(0, 0, rules->chest_count - 1, 5);
    assert(past_the_end.gems == rules->chests[rules->chest_count - 1].gems);
}

static void TestGuildBossBoardShowsTheGuildsLevelAndTheChestGate(void) {
    static Guild guild;
    GuildInitialize(&guild);
    TestGuildAnswer(&guild, GUILD_REQUEST_BOSS, TEST_GUILD_BOSS_BOARD);
    const GuildBoss *b = &guild.boss;
    assert(b->ready && b->has_guild && b->first_level_health == 3000 && b->level_growth_pct == 200);
    assert(b->guild.level == 3 && b->guild.level_dealt == 2000 && b->guild.level_health == 12000);
    assert(b->guild.dealt == 11000 && b->guild.chests == 2 && b->chests_paid == 1);
    assert(b->chest_threshold_count == 7 && b->chest_thresholds[6] == 381000);
    assert(b->guild_count == 2 && b->guilds[1].level == 1);
    assert(b->claimable_count == 1 && b->claimable[0].chests_from == 1 && b->claimable[0].chests == 2);
    assert(GuildBossChestAttacksMissing(b) == 1);

    GuildBossFight fight = GuildBossFightOf(b);
    assert(GuildBossFightLevelsBeaten(&fight, 9999) == 0 && GuildBossFightLevelsBeaten(&fight, 10000) == 1);
    GuildBossLevel after = GuildBossLevelAfter(&fight, 34000);
    assert(after.number == 5 && after.dealt == 0 && after.health == 48000);

    Loc saved = loc;
    loc = (Loc){0};
    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_ENG_US.txt");
    char text[GUILD_MESSAGE_CAP];
    GuildBossLevel shown = GuildBossCurrentLevel(b);
    GuildBossLevelText(text, sizeof(text), &shown);
    assert(!strcmp(text, "Level 3: 10,000 / 12K"));
    GuildBossLevelsBeatenText(text, sizeof(text), 4);
    assert(!strcmp(text, "4 levels beaten!"));
    assert(!strcmp(LocGet("HODA_GUILD_BOSS_YOUR_DAMAGE"), "Your damage: {0}"));
    LocUnload();
    loc = saved;
}

static void TestGuildBossHitCountsNoMoreThanTheBossHealth(void) {
    static BattleSim sim;
    memset(&sim, 0, sizeof(sim));
    sim.units[SQUAD_SLOT_COUNT + SQUAD_SLOT_LARGE].max_health = 700000000;
    assert(GuildBossHitDamage(&sim, 650000000) == 650000000);
    assert(GuildBossHitDamage(&sim, 900000000) == 700000000);
}

#define TEST_RANKED_RIVAL_SQUAD_REPLY                                                                                  \
    "{\"id\":\"champion\",\"name\":\"Varric\",\"level\":40,\"trophies\":1000000,\"renown_rank\":33,"                   \
    "\"units\":[{\"slot\":0,\"id\":\"UNIT_VIVIENNE\",\"tier\":\"II\",\"level\":9}],\"runes\":[]}"

static void TestADuelShowsTheRivalsRenownRank(void) {
    static Game game;
    Game *g = &game;
    memset(g, 0, sizeof(*g));
    ProgressionInitializePlayerDefaults(&g->player);
    PlayerLoadRoster(&g->player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    GuildInitialize(&g->guild);

    TestAdoptDuelReply(g, TEST_RANKED_RIVAL_SQUAD_REPLY);
    assert(g->guild.duel.renown_rank == 33 && PvpOpponentBadges(&g->pvp_opponent).renown_rank == 33);
    TestAdoptDuelReply(g, TEST_RIVAL_SQUAD_REPLY);
    assert(g->guild.duel.renown_rank == 0 && PvpOpponentBadges(&g->pvp_opponent).renown_rank == 0);

    PvpOpponent bot = PvpOpponentGenerate(18, 400, TEST_LADDER_DAY, 1);
    bot.duel_renown_rank = 33;
    assert(!bot.duel && PvpOpponentBadges(&bot).renown_rank == 0);
}

static void TestANameShrinksBesideItsRenownStar(void) {
    const float size = 24.0f, side = size * RENOWN_NAME_STAR_SIDE, gap = size * RENOWN_NAME_STAR_GAP;
    const Rectangle row = {100.0f, 40.0f, 200.0f, 30.0f};
    const float row_right = row.x + row.width, short_name = 80.0f, long_name = 400.0f;

    RenownNameLayout plain = RenownLayOutName(0, row, size, short_name, RENOWN_NAME_LEFT);
    assert(plain.star.width == 0.0f && plain.text.x == row.x && plain.text_size == size);

    RenownNameLayout starred = RenownLayOutName(1, row, size, short_name, RENOWN_NAME_LEFT);
    assert(starred.star.x == row.x && starred.star.width == side && starred.star.height == side);
    assert(fabsf(starred.star.y + side * 0.5f - (row.y + row.height * 0.5f)) < 0.001f);
    assert(fabsf(starred.text.x - (row.x + side + gap)) < 0.001f && starred.text_size == size);

    RenownNameLayout crowded = RenownLayOutName(1, row, size, long_name, RENOWN_NAME_LEFT);
    assert(crowded.star.width == side && crowded.text_size < size);
    assert(fabsf(crowded.text_size - size * (row.width - side - gap) / long_name) < 0.001f);
    assert(crowded.text.x + crowded.text.width <= row_right + 0.001f);

    RenownNameLayout centred = RenownLayOutName(1, row, size, short_name, RENOWN_NAME_CENTRE);
    float left_margin = centred.star.x - row.x, right_margin = row_right - (centred.text.x + centred.text.width);
    assert(left_margin > 0.0f && fabsf(left_margin - right_margin) < 0.001f);

    const Rectangle narrower_than_a_star = {0.0f, 0.0f, side * 0.5f, 30.0f};
    RenownNameLayout squeezed = RenownLayOutName(1, narrower_than_a_star, size, short_name, RENOWN_NAME_LEFT);
    assert(squeezed.star.width == side && squeezed.text.width == 0.0f && squeezed.text_size == 0.0f);
}

static void TestRankZeroAndAMissingRenownTableDrawNoStar(void) {
    const int gold_rank = 24;
    int gold_rank_xp = ProgressionRenownRankXp(gold_rank);
    assert(RenownAvailable() && RenownRank(gold_rank_xp) == gold_rank);
    assert(RenownTierForRank(gold_rank) == RENOWN_TIER_GOLD && RenownTierForRank(0) == RENOWN_TIER_NONE);
    assert(!RenownNameHasStar(0));

    assert(!RenownCatalogLoad("data/missing_renown.json"));
    assert(RenownRank(gold_rank_xp) == 0 && RenownTierForRank(gold_rank) == RENOWN_TIER_NONE);
    assert(!RenownNameHasStar(gold_rank));
    assert(RenownCatalogLoad(RENOWN_PATH));

    cJSON *listed = cJSON_Parse("{\"renown_rank\":24}");
    cJSON *unranked = cJSON_Parse("{\"name\":\"Merrill\"}");
    assert(RenownRankOfListedPlayer(listed) == gold_rank && RenownRankOfListedPlayer(unranked) == 0);
    assert(RenownRankOfListedPlayer(NULL) == 0);
    cJSON_Delete(listed);
    cJSON_Delete(unranked);
}

#define TEST_VAULT_NOW 1900000000LL
#define TEST_VAULT_DAY 86400LL
#define TEST_VAULT_WALLET 20000
#define TEST_VAULT_SILVER 6200
#define TEST_VAULT_SILVER_MILLIGEMS 16200
#define TEST_VAULT_GUILD_STATE                                                                                         \
    "{\"rank\":2,\"guild\":{\"id\":\"vaulted\",\"name\":\"Vaulted\",\"members\":["                                     \
    "{\"id\":\"leader\",\"name\":\"Hawke\",\"rank\":2,\"player_level\":40,\"vault_tier\":3},"                          \
    "{\"id\":\"recruit\",\"name\":\"Merrill\",\"rank\":0,\"player_level\":12,\"vault_tier\":9}],"                      \
    "\"pending_requests\":[{\"id\":\"saver\",\"name\":\"Isabela\",\"player_level\":40,\"vault_tier\":1}]}}"
#define TEST_VAULT_WORLD_CHAT                                                                                          \
    "{\"last_message_id\":1,\"messages\":[{\"id\":1,\"player_id\":\"stranger\",\"player_name\":\"Isabela\","           \
    "\"player_level\":40,\"text\":\"Rich\",\"vault_tier\":2}]}"
#define TEST_VAULT_LADDER_REPLY                                                                                        \
    "{\"players\":[{\"id\":\"saver\",\"name\":\"Varric\",\"level\":40,\"trophies\":1000000,\"vault_tier\":2},"         \
    "{\"id\":\"worded\",\"name\":\"Sandal\",\"level\":3,\"trophies\":900000,\"vault_tier\":\"2\"}]}"
#define TEST_VAULT_RIVAL_SQUAD_REPLY                                                                                   \
    "{\"id\":\"champion\",\"name\":\"Varric\",\"level\":40,\"trophies\":1000000,\"vault_tier\":2,"                     \
    "\"units\":[{\"slot\":0,\"id\":\"UNIT_VIVIENNE\",\"tier\":\"II\",\"level\":9}],\"runes\":[]}"

static PlayerVault TestVaultDeposited(int *wallet, long long gems) {
    PlayerVault vault = {0};
    *wallet = TEST_VAULT_WALLET;
    assert(VaultDeposit(&vault, wallet, gems, TEST_VAULT_NOW));
    return vault;
}

static void TestVaultRatesMatchTheServerTable(void) {
    assert(VaultCatalogLoad(VAULT_PATH) && VaultAvailable());
    static const long long locked[] = {0, 1000, 5000, TEST_VAULT_SILVER, 15000, 50000};
    static const long long milligems[] = {0, 5000, 15000, TEST_VAULT_SILVER_MILLIGEMS, 25000, 25000};
    for (size_t i = 0; i < sizeof(locked) / sizeof(locked[0]); i++)
        assert(VaultMilligemsPerDay(locked[i]) == milligems[i]);
    assert(VaultCapacity() == 15000 && VaultLockDays() == 14 && VaultUnclaimedDays() == 7);
    assert(VaultEarlyWithdrawFeePct() == 10 && VaultMinimumDeposit() == 100);
    assert(VaultTierFor(999) == VAULT_TIER_NONE && VaultTierFor(1000) == VAULT_TIER_BRONZE);
    assert(VaultTierFor(TEST_VAULT_SILVER) == VAULT_TIER_SILVER && VaultTierFor(15000) == VAULT_TIER_GOLD);
    static const long long withdrawn[] = {0, 1, 10, 11, 1000};
    static const long long fees[] = {0, 1, 1, 2, 100};
    for (size_t i = 0; i < sizeof(withdrawn) / sizeof(withdrawn[0]); i++)
        assert(VaultEarlyWithdrawFee(withdrawn[i]) == fees[i]);

    assert(!VaultCatalogLoad("data/missing_vault.json") && !VaultAvailable());
    PlayerVault closed = {0};
    int wallet = TEST_VAULT_WALLET;
    assert(VaultTierFor(15000) == VAULT_TIER_NONE && !VaultDeposit(&closed, &wallet, 1000, TEST_VAULT_NOW));
    assert(VaultCatalogLoad(VAULT_PATH));
}

static void TestVaultDepositsCollectsAndWithdrawalsMatchTheServer(void) {
    PlayerVault vault = {0};
    int wallet = TEST_VAULT_WALLET, poor = 50;
    assert(!VaultDeposit(&vault, &wallet, 99, TEST_VAULT_NOW) && !VaultDeposit(&vault, &wallet, 15001, TEST_VAULT_NOW));
    assert(!VaultDeposit(&vault, &poor, 100, TEST_VAULT_NOW) && poor == 50);

    vault = TestVaultDeposited(&wallet, TEST_VAULT_SILVER);
    assert(wallet == TEST_VAULT_WALLET - TEST_VAULT_SILVER && vault.unlocks_at == TEST_VAULT_NOW + 14 * TEST_VAULT_DAY);
    assert(VaultClaim(&vault, &wallet, TEST_VAULT_NOW + 60) == 0);
    assert(VaultPendingGems(&vault, TEST_VAULT_NOW + TEST_VAULT_DAY) == TEST_VAULT_SILVER_MILLIGEMS / 1000);
    assert(VaultClaim(&vault, &wallet, TEST_VAULT_NOW + TEST_VAULT_DAY) == TEST_VAULT_SILVER_MILLIGEMS / 1000);
    assert(
        vault.pending_milligems == TEST_VAULT_SILVER_MILLIGEMS % 1000 &&
        vault.claimed_at == TEST_VAULT_NOW + TEST_VAULT_DAY
    );

    PlayerVault away = TestVaultDeposited(&wallet, TEST_VAULT_SILVER);
    assert(!VaultInterestStopped(&away, TEST_VAULT_NOW + TEST_VAULT_DAY));
    assert(VaultInterestStopped(&away, TEST_VAULT_NOW + 7 * TEST_VAULT_DAY));
    assert(VaultClaim(&away, &wallet, TEST_VAULT_NOW + 30 * TEST_VAULT_DAY) == TEST_VAULT_SILVER_MILLIGEMS * 7 / 1000);

    PlayerVault early = TestVaultDeposited(&wallet, TEST_VAULT_SILVER);
    assert(VaultWithdraw(&early, &wallet, 1001, TEST_VAULT_NOW + 3 * TEST_VAULT_DAY) == 900);
    assert(early.locked == TEST_VAULT_SILVER - 1001 && early.pending_milligems == 0 && early.fees_paid == 101);

    long long unlocked = TEST_VAULT_NOW + 14 * TEST_VAULT_DAY;
    PlayerVault full = TestVaultDeposited(&wallet, TEST_VAULT_SILVER);
    assert(VaultWithdraw(&full, &wallet, 200, unlocked) == 200);
    long long interest = full.pending_milligems / 1000;
    assert(interest == TEST_VAULT_SILVER_MILLIGEMS * 7 / 1000);
    assert(VaultWithdraw(&full, &wallet, TEST_VAULT_SILVER - 200, unlocked) == TEST_VAULT_SILVER - 200 + interest);
    assert(full.locked == 0 && full.unlocks_at == 0 && full.pending_milligems == 0 && full.interest_paid == interest);
    assert(VaultWithdraw(&full, &wallet, 1, unlocked) == 0);

    PlayerVault nearly = TestVaultDeposited(&wallet, 14950);
    assert(!VaultDeposit(&nearly, &wallet, 49, TEST_VAULT_NOW) && VaultDeposit(&nearly, &wallet, 50, TEST_VAULT_NOW));
    assert(nearly.locked == VaultCapacity() && VaultTierFor(nearly.locked) == VAULT_TIER_GOLD);
}

static void TestVaultSurvivesSaveAndLoad(void) {
    static Player saved, loaded;
    saved = RenownTestPlayer(0);
    saved.vault = (PlayerVault){
        .locked = TEST_VAULT_SILVER,
        .unlocks_at = TEST_VAULT_NOW + 5,
        .accrued_at = TEST_VAULT_NOW,
        .claimed_at = TEST_VAULT_NOW - 3,
        .pending_milligems = 999,
        .interest_paid = 12,
        .fees_paid = 3,
    };
    cJSON *root = RenownTestSavedJson(&saved);
    assert(RenownTestLoadJson(&loaded, root));
    assert(!memcmp(&loaded.vault, &saved.vault, sizeof(saved.vault)));
    cJSON_ReplaceItemInObjectCaseSensitive(root, "vault", cJSON_Parse("{\"locked\":-5,\"unlocks_at\":10}"));
    assert(RenownTestLoadJson(&loaded, root) && loaded.vault.locked == 0 && loaded.vault.unlocks_at == 0);
    cJSON_DeleteItemFromObjectCaseSensitive(root, "vault");
    assert(RenownTestLoadJson(&loaded, root) && loaded.vault.locked == 0);
    cJSON_Delete(root);
}

static void TestVaultInterestWaitsForAFullDayOfGems(void) {
    int wallet = TEST_VAULT_WALLET;
    PlayerVault vault = TestVaultDeposited(&wallet, TEST_VAULT_SILVER);
    assert(VaultPendingGems(&vault, TEST_VAULT_NOW + TEST_VAULT_DAY - 1) > 0);
    assert(!VaultInterestWaiting(&vault, TEST_VAULT_NOW + TEST_VAULT_DAY - 1));
    assert(VaultInterestWaiting(&vault, TEST_VAULT_NOW + TEST_VAULT_DAY));
    assert(VaultInterestStopsAt(&vault) == TEST_VAULT_NOW + 7 * TEST_VAULT_DAY);
    assert(VaultInterestWaiting(&vault, TEST_VAULT_NOW + 30 * TEST_VAULT_DAY));
    assert(VaultClaim(&vault, &wallet, TEST_VAULT_NOW + TEST_VAULT_DAY) > 0);
    assert(!VaultInterestWaiting(&vault, TEST_VAULT_NOW + TEST_VAULT_DAY + 1));
    assert(VaultInterestStopsAt(&vault) == TEST_VAULT_NOW + 8 * TEST_VAULT_DAY);

    PlayerVault small = TestVaultDeposited(&wallet, 100);
    assert(!VaultInterestWaiting(&small, TEST_VAULT_NOW + TEST_VAULT_DAY));
    assert(VaultInterestWaiting(&small, TEST_VAULT_NOW + 2 * TEST_VAULT_DAY));

    PlayerVault empty = {0};
    assert(!VaultInterestWaiting(&empty, TEST_VAULT_NOW + 30 * TEST_VAULT_DAY));
}

static void TestVaultAmountStopsGrowWithTheGemsAtHand(void) {
    static const long long tops[] = {10, 11, 50, 51, 420, 15000, 100000};
    static const long long steps[] = {1, 5, 5, 10, 50, 1500, 2500};
    for (size_t i = 0; i < sizeof(tops) / sizeof(tops[0]); i++) assert(VaultViewStepFor(tops[i]) == steps[i]);

    static Player player;
    player = RenownTestPlayer(0);
    static const struct {
        int gems;
        long long locked;
        int count;
        long long stops[VAULT_VIEW_STOP_CAPACITY];
    } cases[] = {
        {0, 0, 0, {0}},
        {41, 0, 0, {0}},
        {420, 0, 8, {100, 150, 200, 250, 300, 350, 400, 420}},
        {8000, TEST_VAULT_SILVER, 9, {1000, 2000, 3000, 4000, 5000, 6000, TEST_VAULT_SILVER, 7000, 8000}},
        {0, 30, 6, {5, 10, 15, 20, 25, 30}},
        {20000, 15000, 10, {1500, 3000, 4500, 6000, 7500, 9000, 10500, 12000, 13500, 15000}},
    };
    for (size_t c = 0; c < sizeof(cases) / sizeof(cases[0]); c++) {
        player.gems = cases[c].gems;
        player.vault.locked = cases[c].locked;
        VaultViewStops stops = VaultViewStopsFor(&player);
        assert(stops.count == cases[c].count);
        for (int i = 0; i < stops.count; i++) assert(stops.values[i] == cases[c].stops[i]);
    }

    player.gems = 8000;
    player.vault.locked = TEST_VAULT_SILVER;
    assert(VaultViewDepositable(&player) == 8000);
    assert(VaultViewSnap(&player, 0, 0) == 1000 && VaultViewSnap(&player, 1000, -1) == 1000);
    assert(VaultViewSnap(&player, 6000, 1) == TEST_VAULT_SILVER && VaultViewSnap(&player, 6100, 0) == 6000);
    assert(VaultViewSnap(&player, 99999, 0) == 8000 && VaultViewSnap(&player, 8000, 1) == 8000);
    player.gems = 0;
    player.vault.locked = 0;
    assert(VaultViewSnap(&player, 500, 1) == 0);
}

static int TestGuildMemberVaultTier(const GuildInfo *info, const char *id) {
    for (int i = 0; i < info->member_total; i++)
        if (!strcmp(info->members[i].id, id)) return info->members[i].vault_tier;
    assert(!"the guild lists no such member");
    return 0;
}

static void TestListedPlayersCarryTheirVaultTier(void) {
    static const char *const sent[] = {
        "{\"vault_tier\":3}",
        "{\"vault_tier\":4}",
        "{\"vault_tier\":-1}",
        "{\"vault_tier\":\"2\"}",
        "{}",
    };
    static const int read[] = {VAULT_TIER_GOLD, 0, 0, 0, 0};
    for (size_t i = 0; i < sizeof(sent) / sizeof(sent[0]); i++) {
        cJSON *entry = cJSON_Parse(sent[i]);
        assert(VaultTierOfListedPlayer(entry) == read[i]);
        cJSON_Delete(entry);
    }
    assert(VaultTierOfListedPlayer(NULL) == 0);

    static Guild guild;
    GuildInitialize(&guild);
    TestGuildAnswer(&guild, GUILD_REQUEST_STATE, TEST_VAULT_GUILD_STATE);
    assert(TestGuildMemberVaultTier(&guild.mine, "leader") == VAULT_TIER_GOLD);
    assert(TestGuildMemberVaultTier(&guild.mine, "recruit") == 0);
    assert(guild.mine.applicants[0].vault_tier == VAULT_TIER_BRONZE);
    TestGuildAnswer(&guild, GUILD_REQUEST_WORLD_MESSAGES, TEST_VAULT_WORLD_CHAT);
    assert(guild.channels[GUILD_CHANNEL_WORLD].lines[0].vault_tier == VAULT_TIER_SILVER);

    static PvpLadder ladder;
    memset(&ladder, 0, sizeof(ladder));
    TestLadderAdopt(&ladder, TEST_VAULT_LADDER_REPLY);
    assert(ladder.players[0].vault_tier == VAULT_TIER_SILVER && ladder.players[1].vault_tier == 0);
    Player viewer = RenownTestPlayer(0);
    viewer.vault.locked = VaultCapacity();
    PvpRankEntry own_row = {.bot = PVP_RANK_PLAYER}, rival_row = {.bot = PVP_RANK_RIVAL, .rival = 0};
    assert(PvpLadderEntryBadges(&ladder, &own_row, &viewer).vault_tier == VAULT_TIER_GOLD);
    assert(PvpLadderEntryBadges(&ladder, &rival_row, &viewer).vault_tier == VAULT_TIER_SILVER);

    static Game game;
    memset(&game, 0, sizeof(game));
    ProgressionInitializePlayerDefaults(&game.player);
    PlayerLoadRoster(&game.player, HOD_CACHE "characters.json", HOD_CACHE "player_starter.json");
    GuildInitialize(&game.guild);
    TestAdoptDuelReply(&game, TEST_VAULT_RIVAL_SQUAD_REPLY);
    assert(game.guild.duel.vault_tier == VAULT_TIER_SILVER);
    assert(PvpOpponentBadges(&game.pvp_opponent).vault_tier == VAULT_TIER_SILVER);
}

static void TestTwoBadgesLeaveTheNameTheRestOfTheRow(void) {
    const float size = 24.0f, side = size * RENOWN_NAME_STAR_SIDE, gap = size * RENOWN_NAME_STAR_GAP;
    const Rectangle row = {100.0f, 40.0f, 300.0f, 30.0f};
    RenownNameLayout badged = RenownLayOutName(2, row, size, 80.0f, RENOWN_NAME_LEFT);
    assert(badged.star.x == row.x && badged.star.width == side);
    assert(fabsf(badged.text.x - (row.x + 2.0f * (side + gap))) < 0.001f && badged.text_size == size);
}

static const char *TestGauntletPrizeId(const PvpPrize *prize) {
    return prize ? prize->id : "";
}

static void TestGauntletCatalogMatchesTheOriginalMaps(void) {
    if (loc.count == 0) LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
    const GauntletCatalog *catalog = GauntletCatalogGet();
    assert(catalog->loaded && catalog->max_runs == 3 && catalog->unlock_duration == 45 * 60);
    assert(catalog->node_energy == 5 && catalog->map_count == 2);
    const GauntletMap *origins = GauntletMapFind("origins"), *civil_war = GauntletMapFind("civil_war");
    assert(origins && origins->node_count == 15 && civil_war && civil_war->node_count == 40);
    assert(!GauntletMapFind("metas") && !GauntletMapFind(NULL));
    assert(!GauntletNodeAt(origins, 0) && !GauntletNodeAt(origins, 16));
    for (int m = 0; m < catalog->map_count; m++) {
        const GauntletMap *map = &catalog->maps[m];
        const char *title = LocGet(map->title_key);
        assert(title[0] && strcmp(title, map->title_key) != 0);
        for (int step = 1; step <= map->node_count; step++) {
            const GauntletNode *node = GauntletNodeAt(map, step);
            assert(node->gold > 0 && node->xp > 0);
            assert(BattleArenaForEnvironment(node->battle_environment));
            for (int i = 0; i < node->hero_count; i++)
                assert(ResourceExists(GuiPortraitRef(node->heroes[i].prize.icon)));
            static BattleRoster roster;
            BattleRosterLoad(&roster, GAUNTLET_ROSTERS_PATH, HOD_CACHE "characters.json", map->id, step);
            int present = 0;
            for (int slot = 0; slot < SQUAD_SLOT_COUNT; slot++) present += roster.present[slot];
            assert(present > 0);
        }
    }
}

static void TestGauntletRollsMatchTheServer(void) {
    static const struct {
        const char *map;
        int step;
        uint32_t seed;
        const char *hero, *gear;
        bool tome;
        uint32_t after;
    } pinned[] = {
        {"origins", 3, 1, "UNIT_SANDAL", "", false, 307599695u},
        {"origins", 15, 32, "UNIT_PRIDEDEMON", "earnest_reprisal_staff", true, 1058741401u},
        {"civil_war", 1, 2, "UNIT_UNCOMMONWHITEWISP", "", false, 1670953222u},
        {"civil_war", 40, 359, "UNIT_EPICREDWISP", "studded_leather_pauldron", true, 3526284400u},
    };
    for (size_t i = 0; i < sizeof(pinned) / sizeof(pinned[0]); i++) {
        uint32_t rng = pinned[i].seed;
        GauntletDrops drops = GauntletRoll(GauntletMapFind(pinned[i].map), pinned[i].step, &rng);
        assert(!strcmp(TestGauntletPrizeId(drops.hero), pinned[i].hero));
        assert(!strcmp(TestGauntletPrizeId(drops.gear), pinned[i].gear));
        assert((drops.tome != NULL) == pinned[i].tome && rng == pinned[i].after);
    }
}

static void TestGauntletWinsPayAtOnceAndOpenTheNextNode(void) {
    const GauntletMap *origins = GauntletMapFind("origins");
    Player player = TestStarterPlayer();
    assert(GauntletUnlock(&player, 1000) && player.gauntlet.remaining_runs == 3);
    BattleRewardResult early = GauntletResolveBattle(&player, origins, 2, true, 0, GAUNTLET_LOOT_ROLLED_HERE);
    assert(!early.resolved && !player.gauntlet.run.committed);

    BattleRewardResult loss = GauntletResolveBattle(&player, origins, 1, false, 0, GAUNTLET_LOOT_ROLLED_HERE);
    assert(loss.resolved && !loss.advanced && loss.gold_reward == 0 && loss.event_payout.prize_count == 0);
    assert(player.gauntlet.run.committed && player.gauntlet.run.current_node_step == 1);
    assert(player.gauntlet.remaining_runs == 2);

    int gold = player.gold, roster = player.roster_count;
    BattleRewardResult win = GauntletResolveBattle(&player, origins, 1, true, 0, GAUNTLET_LOOT_ROLLED_HERE);
    assert(win.resolved && win.advanced && win.default_gold_reward == GauntletNodeAt(origins, 1)->gold);
    assert(player.gold == gold + win.gold_reward && player.roster_count == roster + 1);
    assert(win.event_payout.prizes[0]->kind == PVP_PRIZE_UNIT);
    assert(!strcmp(player.roster[roster].id, win.event_payout.prizes[0]->id));
    assert(player.gauntlet.run.current_node_step == 2 && player.gauntlet.remaining_runs == 2);

    const GauntletMap *civil_war = GauntletMapFind("civil_war");
    assert(!GauntletResolveBattle(&player, civil_war, 2, true, 0, GAUNTLET_LOOT_ROLLED_HERE).resolved);

    BattleRewardResult online = GauntletResolveBattle(&player, origins, 2, true, 0, GAUNTLET_LOOT_FROM_SERVER);
    assert(online.gauntlet_loot_pending && online.event_payout.prize_count == 0);
    assert(player.roster_count == roster + 1 && player.gauntlet.run.current_node_step == 3);
    PlayerUnloadRoster(&player);
}

static void TestGauntletFirstClearsPayOnceAndTheLastWinEndsTheRun(void) {
    const GauntletMap *origins = GauntletMapFind("origins");
    Player player = TestStarterPlayer();
    GauntletUnlock(&player, 1000);
    int vouchers_before = 0, vouchers_after = 0;
    for (int i = 0; i < (int)(sizeof(player.pack_vouchers) / sizeof(player.pack_vouchers[0])); i++)
        vouchers_before += player.pack_vouchers[i];
    for (int run = 0; run < 2; run++) {
        for (int step = 1; step <= origins->node_count; step++) {
            const GauntletNode *node = GauntletNodeAt(origins, step);
            bool milestone = node->first_clear.prize_count > 0;
            int xp = node->xp + (run == 0 && milestone ? 100 : 0);
            assert(GauntletNodeXp(&player.gauntlet, origins, step) == xp);
            BattleRewardResult win = GauntletResolveBattle(&player, origins, step, true, 0, GAUNTLET_LOOT_ROLLED_HERE);
            assert(win.resolved && win.advanced == (step < origins->node_count));
            assert(win.xp_reward == xp);
            bool paid = false;
            for (int i = 0; i < win.event_payout.prize_count; i++)
                paid = paid || win.event_payout.prizes[i] == &node->first_clear.prizes[0];
            assert(paid == (run == 0 && milestone));
        }
        assert(!player.gauntlet.run.committed && player.gauntlet.remaining_runs == 2 - run);
    }
    for (int i = 0; i < (int)(sizeof(player.pack_vouchers) / sizeof(player.pack_vouchers[0])); i++)
        vouchers_after += player.pack_vouchers[i];
    assert(vouchers_after >= vouchers_before + 3);
    const PlayerGauntletMap *record = PlayerGauntletMapFind(&player.gauntlet, "origins");
    assert(record->best_step == 15 && record->completions == 2);
    int rewarded = 0;
    for (int i = 0; i < player.roster_count; i++) rewarded += !strcmp(player.roster[i].id, "UNIT_WILDSYLVAN");
    assert(rewarded >= 1);
    PlayerUnloadRoster(&player);
}

static void TestGauntletFullRosterGetsNoMoreHeroesThanItHolds(void) {
    const GauntletMap *origins = GauntletMapFind("origins");
    Player player = TestStarterPlayer();
    GauntletUnlock(&player, 1000);
    int capacity = player.roster_capacity;
    for (int step = 1; step < 9; step++)
        GauntletResolveBattle(&player, origins, step, true, 0, GAUNTLET_LOOT_ROLLED_HERE);
    assert(GauntletHeroesAtStake(GauntletNodeAt(origins, 9), true) == 2);
    player.roster_capacity = player.roster_count + 1;
    BattleRewardResult win = GauntletResolveBattle(&player, origins, 9, true, 0, GAUNTLET_LOOT_ROLLED_HERE);
    for (int i = 0; i < win.event_payout.prize_count; i++)
        assert(strcmp(win.event_payout.prizes[i]->id, "UNIT_MYTHICGIANTWISP") != 0);
    assert(win.xp_reward == GauntletNodeAt(origins, 9)->xp);
    assert(player.roster_count == player.roster_capacity);
    player.roster_capacity = capacity;
    PlayerUnloadRoster(&player);
}

static void TestGauntletMapsEndInAHeroTheyCanShow(void) {
    const struct {
        const char *map, *hero;
    } tops[] = {{"origins", "UNIT_WILDSYLVAN"}, {"civil_war", "UNIT_QUNARIDEFENDER"}};
    for (int i = 0; i < (int)(sizeof(tops) / sizeof(tops[0])); i++) {
        const GauntletMap *map = GauntletMapFind(tops[i].map);
        const PvpPrize *top = GauntletTopReward(map);
        assert(top && !strcmp(top->id, tops[i].hero));
        const Character *hero = GauntletRewardHero(map, top->id);
        assert(hero && hero->has_tier[hero->tier] && hero->stats[hero->tier].max_power > 0);
    }
    assert(!GauntletRewardHero(GauntletMapFind("civil_war"), "UNIT_WILDSYLVAN"));
}

static void TestGauntletInfoListsEveryMilestone(void) {
    LocUnload();
    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_ENG_US.txt");
    char text[GAUNTLET_INFO_TEXT_CAPACITY];
    GauntletInfoText(text, sizeof(text), GauntletMapFind("civil_war"));
    const char *lines[] = {
        "Beat all 40 rounds and survive.\n\nFirst time milestone rewards:\nRound 10 - ",
        "Iron Pack x3</color>\nRound 15 - <color=#ff751a>Dreamweaver Staff</color>\nRound 20 - ",
        "650000 gold\nRound 25 - ",
        "Bloodstone Pack x2</color>\nRound 30 - <color=#ff00ff>Tome of Ascension x2</color>\nRound 35 - ",
        "<color=#ff00ff>The Golden Prince's Pauldron</color>\nRound 40 - ",
        ">Qunari Defender</color>",
    };
    const char *at = text;
    for (int i = 0; i < (int)(sizeof(lines) / sizeof(lines[0])); i++) {
        at = strstr(at, lines[i]);
        assert(at);
    }
    GauntletInfoText(text, sizeof(text), GauntletMapFind("origins"));
    assert(strstr(text, "Round 9 - <color=#ff00ff>Mythic Giant Wisp</color>"));
    assert(strstr(text, "Round 15 - ") && strstr(text, ">Wild Sylvan</color>"));
    LocUnload();
    LocLoad(ORIGINAL_LOCALIZATION_DIR "/Loc_RUS_RU.txt");
}

static bool TestGauntletPays(const PvpPayout *payout, PvpPrizeKind kind, const char *id) {
    for (int i = 0; i < payout->prize_count; i++)
        if (payout->prizes[i]->kind == kind && (!id || !strcmp(payout->prizes[i]->id, id))) return true;
    return false;
}

static void TestGauntletPayoutReadsTheServerReply(void) {
    const GauntletNode *third = GauntletNodeAt(GauntletMapFind("origins"), 3);
    const GauntletNode *twelfth = GauntletNodeAt(GauntletMapFind("origins"), 12);
    const GauntletNode *twentieth = GauntletNodeAt(GauntletMapFind("civil_war"), 20);
    cJSON *plain = cJSON_Parse(
        "{\"granted\":{\"won\":true,\"granted\":{\"heroes\":[{\"id\":\"UNIT_SANDAL\",\"instance_id\":9}],\"gear\":[],"
        "\"vouchers\":[1]}}}"
    );
    PvpPayout loot = GauntletPayoutFromReply(third, plain);
    assert(loot.prize_count == 1 && TestGauntletPays(&loot, PVP_PRIZE_UNIT, "UNIT_SANDAL"));

    cJSON *first = cJSON_Parse(TextFormat(
        "{\"granted\":{\"won\":true,\"first_win\":true,\"granted\":{\"heroes\":[{\"id\":\"%s\"}],\"tomes\":1}}}",
        twelfth->heroes[0].prize.id
    ));
    PvpPayout tome_node = GauntletPayoutFromReply(twelfth, first);
    assert(tome_node.prize_count == 2 && TestGauntletPays(&tome_node, PVP_PRIZE_TOME, NULL));
    cJSON_ReplaceItemInObject(
        cJSON_GetObjectItem(cJSON_GetObjectItem(first, "granted"), "granted"), "tomes", cJSON_CreateNumber(2)
    );
    assert(GauntletPayoutFromReply(twelfth, first).prize_count == 3);
    PvpPayout gold_node = GauntletPayoutFromReply(twentieth, first);
    assert(gold_node.gold == 650000);
    assert(GauntletPayoutFromReply(third, NULL).prize_count == 0);
    cJSON_Delete(plain);
    cJSON_Delete(first);
}

static void TestGauntletProgressSurvivesSaveAndLoad(void) {
    static Player saved, loaded;
    memset(&saved, 0, sizeof(saved));
    memset(&loaded, 0, sizeof(loaded));
    ProgressionInitializePlayerDefaults(&saved);
    ProgressionInitializePlayerDefaults(&loaded);
    const GauntletMap *civil_war = GauntletMapFind("civil_war");
    GauntletUnlock(&saved, 1234567);
    for (int step = 1; step <= 11; step++)
        GauntletResolveBattle(&saved, civil_war, step, true, 0, GAUNTLET_LOOT_FROM_SERVER);
    char *text = ProgressionSerialize(&saved);
    assert(text && ProgressionLoadFromText(&loaded, text, "gauntlet test"));
    const PlayerGauntlet *gauntlet = &loaded.gauntlet;
    assert(gauntlet->unlocked_at == 1234567 && gauntlet->remaining_runs == 2);
    assert(gauntlet->run.committed && !strcmp(gauntlet->run.map_id, "civil_war"));
    assert(gauntlet->run.event_index == NEXUS_GAUNTLET_EVENT && gauntlet->run.current_node_step == 12);
    assert(PlayerGauntletMapFind(gauntlet, "civil_war")->best_step == 11);

    cJSON *root = cJSON_Parse(text);
    cJSON *section = cJSON_GetObjectItem(root, "gauntlet");
    cJSON_ReplaceItemInObject(section, "step", cJSON_CreateNumber(41));
    PlayerGauntlet finished;
    GauntletLoad(section, &finished);
    assert(!finished.run.committed && finished.remaining_runs == 2);
    cJSON_ReplaceItemInObject(section, "map_id", cJSON_CreateString("metas"));
    GauntletLoad(section, &finished);
    assert(!finished.run.committed);
    cJSON_DeleteItemFromObject(root, "gauntlet");
    char *older = cJSON_Print(root);
    assert(ProgressionLoadFromText(&loaded, older, "older save") && loaded.gauntlet.unlocked_at == 0);
    cJSON_free(older);
    cJSON_Delete(root);
    cJSON_free(text);
}

static void TestGauntletEventFollowsItsTimerAndRuns(void) {
    static Nexus nexus;
    static Player player;
    memset(&nexus, 0, sizeof(nexus));
    memset(&player, 0, sizeof(player));
    assert(!NexusEventAt(&nexus, NEXUS_GAUNTLET_EVENT));
    NexusGauntletLoad(&nexus);
    const NexusEvent *event = NexusEventAt(&nexus, NEXUS_GAUNTLET_EVENT);
    assert(event && NexusEventCount(&nexus) == 0 && NexusFindEvent(&nexus, "Gauntlet") == NEXUS_GAUNTLET_EVENT);
    assert(event->difficulties[0].energy_cost == 75 && event->difficulties[1].energy_cost == 200);
    long long now = 5000000;
    assert(NexusEventScheduled(&nexus, &player, NEXUS_GAUNTLET_EVENT, now));
    assert(NexusEventLocked(&nexus, &player, NEXUS_GAUNTLET_EVENT, now));
    GauntletUnlock(&player, now);
    assert(!NexusEventLocked(&nexus, &player, NEXUS_GAUNTLET_EVENT, now + 2700));
    assert(NexusEventUnlockRemaining(&nexus, &player, NEXUS_GAUNTLET_EVENT, now + 60) == 2640);
    const GauntletMap *origins = GauntletMapFind("origins");
    player.gauntlet.remaining_runs = 1;
    GauntletResolveBattle(&player, origins, 1, true, 0, GAUNTLET_LOOT_FROM_SERVER);
    const PlayerNexusRun *run = NexusPlayerRun(&player, NEXUS_GAUNTLET_EVENT);
    assert(player.gauntlet.remaining_runs == 0 && !NexusEventLocked(&nexus, &player, NEXUS_GAUNTLET_EVENT, now));
    assert(!NexusRunExpired(&nexus, &player, run, now + 2700));
    assert(NexusRunExpired(&nexus, &player, run, now + 2701));
    assert(NexusRunBlocking(&nexus, &player, NEXUS_GAUNTLET_EVENT) && !NexusRunBlocking(&nexus, &player, 0));
    nexus.active_event = NEXUS_GAUNTLET_EVENT;
    assert(NexusSelectedEnergyCost(&nexus, &player) == 5);
    GauntletResetRun(&player);
    assert(NexusEventLocked(&nexus, &player, NEXUS_GAUNTLET_EVENT, now));

    NexusBeginGauntletCompletion(&nexus, 1);
    assert(NexusRunComplete(&nexus, &nexus.completed_run) && NexusCompletionActive(&nexus));
}

static void TestOnlyAFreshGauntletOpensItsQuestMap(void) {
    static Nexus nexus;
    static Player player;
    memset(&nexus, 0, sizeof(nexus));
    memset(&player, 0, sizeof(player));
    NexusGauntletLoad(&nexus);
    nexus.bg_loaded = true;
    StrCopy(nexus.bg_prefab, sizeof(nexus.bg_prefab), "gauntlet_origins");
    NexusBeginGauntletCompletion(&nexus, 0);
    nexus.dialog = NEXUS_DIALOG_GAUNTLET_COMPLETE;
    assert(!NexusHandleBack(&nexus));
    assert(NexusEnterMap(&nexus, &player, NEXUS_GAUNTLET_EVENT, 0));
    assert(nexus.dialog == NEXUS_DIALOG_MAP_INFO && !NexusCompletionActive(&nexus));
    assert(!NexusDialogLocksHud(&nexus));
    assert(NexusHandleBack(&nexus) && nexus.dialog == NEXUS_DIALOG_NONE);

    player.gauntlet.run.committed = true;
    player.gauntlet.run.current_node_step = 5;
    nexus.dialog = NEXUS_DIALOG_GAUNTLET_COMPLETE;
    assert(NexusEnterMap(&nexus, &player, NEXUS_GAUNTLET_EVENT, 0));
    assert(player.gauntlet.run.current_node_step == 5 && nexus.dialog == NEXUS_DIALOG_NONE);
}

static void TestGauntletStaysOffWithoutItsTable(void) {
    assert(!GauntletCatalogLoad("data/missing_gauntlets.json", GAUNTLET_CHARACTERS_PATH));
    static Nexus nexus;
    static Player player;
    memset(&nexus, 0, sizeof(nexus));
    memset(&player, 0, sizeof(player));
    NexusGauntletLoad(&nexus);
    assert(!NexusEventAt(&nexus, NEXUS_GAUNTLET_EVENT) && NexusFindEvent(&nexus, "Gauntlet") < 0);
    assert(!NexusEventScheduled(&nexus, &player, NEXUS_GAUNTLET_EVENT, 1000) && !GauntletUnlock(&player, 1000));
    assert(GauntletCatalogLoad(GAUNTLET_PATH, GAUNTLET_CHARACTERS_PATH));
}

int main(void) {
    settings = SettingsDefaults();
    TestSystemLocalesPickTheirOriginalLocalization();
    TestFontCoversEveryGlyphOfTheLoadedLanguage();
    TestLocalizationLayersProjectStringsOverTheOriginalTable();
    TestTalentsAreOffUntilTheirFileLoads();
    TestRenownIsOffUntilItsTableLoads();
    TestRenownRanksFollowTheXpCurvePastTheLevelCap();
    TestRenownPointsBuyPerksUpToTheirMaxRank();
    TestXpPastTheLevelCapEarnsRanksGemsAndARefill();
    TestRenownPerksRaiseGoldAndSquadXp();
    TestRenownWinDropsRollTheVoucherThenTheKey();
    TestRenownBattleBonusStrengthensOnlyItsOwnSide();
    TestBattleSidesNameTheirRenownBonus();
    TestRenownSurvivesSaveAndLoad();
    TestEveryTalentKnowsWhomItHelps();
    TestABrokenTalentFileTurnsTalentsOff();
    TestTalentPointsComeFromRawXp();
    TestTalentPointsOpenRowsAndPerksAreFree();
    TestTakingPointsBackDropsPerksButNeverStrandsALaterRow();
    TestIllegalTalentBuildsAreRefused();
    TestTalentBuildsSurviveSaveAndLoadPerSquad();
    TestBothLevelPacesEarnTheSameTalentPoints();
    TestSavedBuildsOutliveAStartWithoutTheTalentFile();
    TestThePanelCountsTheHeroesATalentHelps();
    TestTalentsRetireTheRenownBattlePerks();
    TestTheRenownStarCountsOnlyPointsThatCanStillBeSpent();
    TestABattleSideCarriesTheBuildOfTheSquadThatFights();
    TestADuelIsFoughtAgainstTheRivalsTalents();
    TestTalentStatsAddUpAndRoundOnce();
    TestPackBondCountsOnlyTheOtherCreatures();
    TestTalentDamageAddsUpAndGrowsTheCrit();
    TestVersusTalentsLookAtTheRoleOfTheTarget();
    TestGroupTalentsReachHeroesOfAnyRole();
    TestFocusedCastingLeavesOutMagesWhoHitEveryone();
    TestOpportunistsPunishStunnedSlowedAndCursedEnemies();
    TestASlowedEnemyStaysAilingUntilTheirOwnTurnEnds();
    TestTalentResistStopsAtTheUsualLimit();
    TestLastStandHardensAGuardianAtHalfHealth();
    TestShieldBrothersCoverTheOthersWhileAGuardianStands();
    TestStandFirmAddsToTheStunResist();
    TestSecondWindHealsOnlyWhenAnEnemyHits();
    TestRiposteAnswersAnAttackersTurnOnce();
    TestSpikedArmorReturnsTheHealthReallyLost();
    TestOnlyTheFirstFallingGuardianIsUnyielding();
    TestNineLivesRaiseOneCreatureOnceAndCountAsNoFall();
    TestRelentlessGrowsWithEveryTurnSpentAttacking();
    TestRampageGrantsOneMoreAttackATurn();
    TestBloodFrenzyDoublesDamageAtHalfHealth();
    TestLifestealFollowsTheHealthReallyTaken();
    TestRepeatPerksRollTheirStatedChance();
    TestAGiantWispNeverAttacksWithTitansFury();
    TestDrainingShotAlwaysDrainsForAHeroWithARarerDrainOfTheirOwn();
    TestTheSecondStrikeOfPinningShotStunsEachEnemyOnce();
    TestTheSecondStrikeOfDrainingShotDrainsPower();
    TestTheSecondStrikeOfThroatcutterKillsAnyoneButGiants();
    TestAmbushAlwaysRepeatsTheFirstRangerAttackOnly();
    TestArcaneEchoRepeatsTheAttackButNotItsBonuses();
    TestARepeatedAttackGivesNoPerHitHealOrCrit();
    TestFistOfTheMakerStunsTheStrongestEnemyItCan();
    TestADeadMageStunsNoOne();
    TestWalkingBombHurtsTheRestOnceAndNeverChains();
    TestAvengersGainPowerWhenOneOfThePackFalls();
    TestFeastingBeastsHealAndGrowWhenAnEnemyFalls();
    TestHeroesWhoNeverAttackGetNoAttackFromTalents();
    TestGuardiansCannotAnswerAHiddenAttacker();
    TestOnlyStatTalentsWorkAgainstAGuildBoss();
    TestTalentHealsShowOnlyASmallNumber();
    TestNineLivesFallAndStandUpWhileTheUnyieldingNeverFall();
    TestAHeroWhoCountersStaysSlowedOrHasted();
    TestBattleLabelsNeverCoverEachOther();
    TestARenownRankUpGetsItsOwnResultsStage();
    TestLadderRowsCarryEachRivalsRenownRank();
    TestGuildListsAndChatCarryEachPlayersRenownRank();
    TestGuildBossLevelsGrowAndCarryDamageLikeTheServer();
    TestGuildBossRulesPayOneChestPerLevelBeaten();
    TestGuildBossBoardShowsTheGuildsLevelAndTheChestGate();
    TestGuildBossHitCountsNoMoreThanTheBossHealth();
    TestADuelShowsTheRivalsRenownRank();
    TestANameShrinksBesideItsRenownStar();
    TestRankZeroAndAMissingRenownTableDrawNoStar();
    TestVaultRatesMatchTheServerTable();
    TestVaultDepositsCollectsAndWithdrawalsMatchTheServer();
    TestVaultSurvivesSaveAndLoad();
    TestVaultInterestWaitsForAFullDayOfGems();
    TestVaultAmountStopsGrowWithTheGemsAtHand();
    TestListedPlayersCarryTheirVaultTier();
    TestTwoBadgesLeaveTheNameTheRestOfTheRow();
    TestBattleFeetSitOnPadsWhoseBottomsShareOnePlane();
    TestPvpBannerCurvePeaksAtTheLadderMidpoint();
    TestPvpBannerMaximumFallsAsItDidInTheOriginal();
    TestPvpBannerStakeShrinksWithTheLeadOverTheOpponent();
    TestPvpLeaderboardAttacksWinFewerBannersUntilNone();
    TestPvpEventResultsKeepNineteenUnclaimedFirst();
    TestPvpEventMatchmakingFollowsBanners();
    TestPvpEventMatchmakingOffersEveryBotInTheBannerWindow();
    TestPvpEventLeadersMeetTheNearestBotsForTheSameStake();
    TestPvpEventLeadersRarelyMeetTheSameSquadAgain();
    TestPvpEventBotsDrawMoreSquadsOnlyFromLargePools();
    TestPvpSquadRulesCapAndListRarities();
    TestPvpSquadRulesJudgeTheRarityOnThePanel();
    TestPvpSquadRulesFactionsLetLargeCreaturesJoinButGroupsDoNot();
    TestPvpSquadRulesSidesPickTheFirstSideTheWholeSquadFits();
    TestPvpRuleEventBotsDefendWithSquadsTheRuleAllows();
    TestPvpRuleEventOpponentsComeFromTheEventPool();
    TestPvpRuleEventsComeUpEveryFewEvents();
    TestPvpRuleTextNamesEveryRule();
    TestAnIllegalSquadIsStoppedBeforeTheServer();
    TestPvpEventRotatesThroughTheCatalog();
    TestOnslaughtReplacesEveryFewPvpEvents();
    TestDuelOpponentFightsTheMembersSquad();
    TestADuelIsFoughtAgainstTheRivalsHeroBuilds();
    TestPvpEventBannersMilestonesAndClaim();
    TestPvpEventPrizesAreOwnableAndHaveArt();
    TestPvpEventMilestonesShowTheAmountTheyPay();
    TestPvpEventMilestonesPayWispGearAndTome();
    TestPvpEventClaimPaysWholeBundleOnce();
    TestPvpEventClaimPaysPackVouchers();
    TestPvpEventRankRisesWithBannersAndCoversEveryone();
    TestPvpEventSquadBuffCountsOncePerEvent();
    TestPvpResolveBattlePaysAndMarksRevenge();
    TestPvpSpendsStaminaNotEnergy();
    TestPvpLeaderboardRanksThePlayer();
    TestPvpLadderRanksRealPlayersAmongTheBots();
    TestPvpLadderWithoutRealPlayersIsTheBotLeaderboard();
    TestPvpLadderKeepsOnlyPlayersItCanChallengeUpToItsCapacity();
    TestChallengingALadderRivalWaitsForItsSquad();
    TestTheLadderIsFetchedOnlyWhenAScreenAsksOnline();
    TestWeeklyLadderGemsFollowTheOriginalBrackets();
    TestTheLadderWeekTurnsOnMondayMidnightUTC();
    TestTheLadderReplyBringsTheWeekAndItsUnclaimedReward();
    TestALadderWeekTheServerPaidStaysListedAsDone();
    TestAnOlderServersUnclaimedRewardStillLists();
    TestTheFinishedLadderWeekListsAmongTheEventResults();
    TestTheLadderWeekIsAskedForOnlineAndAgainWhenItTurns();
    TestClaimingALadderWeekPaysItsGemsOnce();
    TestPvpEventLadderRanksRealPlayersAmongTheBots();
    TestAnEventRankBelowTheRewardTablePaysItsLastTier();
    TestServerStandingsCorrectTheRankOfUnclaimedEventResults();
    TestTheEventLadderIsFetchedWhenAnEventScreenAsks();
    TestGemPurchaseCreditsGemsAndRefreshesStamina();
    TestPvpTrophiesHeldNeedsAWeekAboveTheLine();
    TestPvpAchievementsFollowTheLadder();
    TestPvpOpponentsAreDeterministic();
    TestPvpEventLeaderboardMatchesRank();
    TestPvpSquadsRankFromWeakestToStrongest();
    TestPvpLadderLeavesEventOnlySquadsToTheEvents();
    TestPvpOpponentsGrowStrongerUpTheLadder();
    TestPvpMatchingStaysInTheTrophyWindow();
    TestPvpTrophyStakesMatchOffersFilmedInTheOriginal();
    TestPvpTrophyStakesDependOnlyOnTheTrophyGap();
    TestPvpTrophyBounds();
    TestPvpAHeldBotDefenceAlwaysPaysATrophy();
    TestPvpNextsResetDaily();
    TestPvpMatchAsksTheServerForTheOpponent();
    TestPvpMatchWaitsForTheServersReply();
    TestAMatchedPlayerIsFoughtThroughTheMatch();
    TestPvpOpponentFromServerMatchRebuildsTheBot();
    TestPvpDefenseLogWaitsForFirstBattleAndCapsAttacks();
    TestPvpTheSecondSquadDefendsTheProvingGrounds();
    TestPvpTheFirstSquadStandsInForAnEmptySecondSquad();
    TestPvpRevengeRebuildsTheSameOpponent();
    TestPvpTheSamePlayerCanBeAttackedOncePerDay();
    TestPvpCooldownMessageNamesTheTimeLeft();
    TestPvpEveryPooledSquadFights();
    TestPvpBotRunesComeWithTheSquadNotTheViewersLevel();
    TestPvpTopBotFieldsMaxedHeroesInMythicGear();
    TestPvpBotGearTravelsInTheReplay();
    TestMergeStarsStayInsideTheArtClearOfTheOriginalStarsAndTheBadge();
    TestTheGalleryAndRosterSortAndFilterByTheRarityOnTheFrame();
    TestPanelNamesTheRarityOnTheFrame();
    TestAscendedHeroesShowAsMythic();
    TestNewsFeedLeadsWithAnnouncementsWhileTheyRun();
    TestAnnouncementsAndTheEventBuffCapReadInEveryLanguage();
    TestPvpOpponentsFightUnderTheStatBudgetOnlyWhenTheRuleIsOn();
    TestPvpOpponentRunesApplyToTheEnemySide();
    TestPvpSaveRoundTrip();
    TestBattleStartSendsTheBattleTheClientPlays();
    TestFortifyTablesCarryThe544Rules();
    TestFortifyBonusesFollowThe544Calculator();
    TestFortifyMaximaMatchThe5xCatalog();
    TestStatBudgetCountsFortifyOnTopOfAGrownHero();
    TestStatBudgetCapsGearApartFromAuras();
    TestStatBudgetTurnsFlatResistIntoPercent();
    TestStatBudgetSharesOutWhatOneItemGivesAtBattleStart();
    TestStatBudgetMetersWhatOneItemsTriggersGive();
    TestFortifyMergesTiersLikeThe544Slot();
    TestFortifySlotsUnlockWithConsumeLevel();
    TestPlayerFortifyConsumesTheChildren();
    TestExpeditionCatalogFollowsTheTable();
    TestExpeditionTraitsMatchRealHeroes();
    TestExpeditionGroupsHaveTitlesInEveryLanguage();
    TestExpeditionPartiesNeedBenchHeroesAndTheirRequirements();
    TestExpeditionClaimPaysOnceWhenThePartyIsBack();
    TestExpeditionHeroDropsNeedRosterRoom();
    TestExpeditionsSurviveSaveAndLoad();
    TestExpeditionChroniclesOpenOneChapterAtATime();
    TestExpeditionDailyAndWeeklyRotateAndNeedNoSlot();
    TestExpeditionRecallTakesBackTheSendQuestCountOfItsOwnDayAndWeek();
    TestExpeditionProgressSurvivesSaveAndLoad();
    TestExpeditionServerActionsNameTheHeroes();
    TestTimedQuestCatalogFollowsTheTable();
    TestTimedQuestDaysTurnAtUtcMidnightAndWeeksOnMonday();
    TestTimedQuestDailyPicksMatchTheServer();
    TestTimedQuestCountsResetDailyAndWeekly();
    TestTimedQuestClaimsPayOnceAndFillTheChestTrack();
    TestTimedQuestSwapsOneUnfinishedQuestADay();
    TestTimedQuestHeroChestsNeedRosterRoom();
    TestTimedQuestsSurviveSaveAndLoad();
    TestStoreRevealsExpeditionRewardsHeroesThenGearThenRunes();
    TestPlayerRemoveFortifyReturnsHeroesForGems();
    TestFortifySlotsTravelThroughSavesAndBattles();
    TestTutorialScriptCoversBothFunnels();
    TestTutorialScriptsTheTwoLostBattles();
    TestTutorialResumesAtTheSavedRestorePoint();
    TestTutorialPackRewardsResolve();
    TestPlayerNameFollowsTheOriginalRule();
    TestProgressionKeepsNameAndTutorialState();
    TestServerPurchaseProfileReplacesThePlayer();
    TestReturnAndTheTopBarWaitForTheBattleStartReply();
    TestAStartThatSettledAnUnplayedBattleTakesTheServersHeroesBeforeTheNextFight();
    TestNexusGameChangerBoostsMatchingUnitsOnBothSides();
    TestNexusGameChangerNarrowsByFactionAndUnit();
    TestNexusGameChangerTableAffectsRealRosters();
    TestGearCatalogIsComplete();
    TestGearSlotCountDecidesPrestigeSlot();
    TestGearEquipRules();
    TestGearLimitsNameEveryCategory();
    TestGearCategoriesUseOrAndAllSemantics();
    TestGearSellValueAndPrestigeUnlock();
    TestGearPacksRollInsideTheirRarityRange();
    TestGuaranteedGearPacksAlwaysGiveALegendary();
    TestGearStatAurasAddThenMultiply();
    TestGearAuraRespectsGroupAndWearerFilters();
    TestGearDamageMitigationAndVersus();
    TestUniversalDamageResistStopsAt75Pct();
    TestDamageResistVersusAGroupHasNoCap();
    TestGearResistsScaleAilments();
    TestEnemyAurasStopAtTheResistFloors();
    TestOwnResistDrawbackReachesBelowTheAuraFloors();
    TestResistFloorsCapHowOftenEffectsLand();
    TestResistCutsFromHitsStopAtTheFloor();
    TestGearOnHitReactionsAndStealth();
    TestAnAttackerKilledByReflectedDamageStaysDown();
    TestHeroAuraTriggersFireWhenHit();
    TestHeroAuraDefenderAbsorbsItsStatedShare();
    TestAshaBellanarAnswersWitherfangsHit();
    TestPvpTrimCutsTheHeroAuraByItsPassiveShare();
    TestStealthHidesHitsUntilAnySquadmateIsPerceptive();
    TestImmunitiesOutlastTrimsAndEnemyResistCuts();
    TestLessLikelyTargetsHalveTheirWeight();
    TestSquadTargetPreferencesReachEveryMatchingAlly();
    TestRowPreferencesFollowTheAura();
    TestPerAllyAurasCountTheirSquadmates();
    TestTriggerFiltersCheckWhoSetItOff();
    TestOpposingFactionBonusFollowsFactionAdvantage();
    TestAssassinationChancesMatchTheirAbilityKeys();
    TestAssassinateEachRollsForEveryTargetButTheGiant();
    TestAssassinsPreferTheirStatedPrey();
    TestGearReactionsRespectCurses();
    TestGearDeathTriggersFireForDeadWearer();
    TestGearReactionDamageCanEndAChain();
    TestGearDefenderAbsorbsAoeShare();
    TestGearTargetPreferences();
    TestGearlessFightsAreUntouched();
    TestEveryCatalogItemFightsCleanly();
    TestGearSaveRoundTrip();
    TestConsumeWarnsAboutEquippedGear();
    TestGearTextFitsItsBuffersInEveryLanguage();
    TestRichTextReadsHexColors();
    TestGearViewEquipFlow();
    TestBoardIgnoresClicksBehindGearAndDetails();
    TestAscensionRequiresFilledSlotsAndTome();
    TestEveryGearWearerAscendsAndKeepsItsRarity();
    TestAscensionRaisesLevelCapAndMovesPrestigeGear();
    TestAscensionSurvivesSave();
    TestGearLoadReturnsASecondCopyOnOneHeroToTheInventory();
    TestGearPackBundlesATome();
    TestSeasonalPackFollowsTheCalendar();
    TestFlashPacksRotateOnePerPeriod();
    TestVoucherOfferWinsOnlyWhenOwned();
    TestPackPityCountsPacksOnEachPacksOwnCounter();
    TestDuePackHoldsALegendaryInItsFirstRolledSlot();
    TestPackPityLoadsFromServerProfilesAndOlderSaves();
    TestStoreDialogTextFitsRussianPackNames();
    TestLegendaryStarWeightsChooseTheStarTier();
    TestLegendaryNoDupeHoldsWithinTheRolledStarTier();
    TestAcrossStarNoDupeFindsTheLastMissingLegendary();
    TestShippedPacksMakeThreeStarLegendariesTheRarest();
    TestStarGuaranteesRollOnlyTheirTiers();
    TestStarGuaranteesFireEveryNthPackAndDeferTheLesserOne();
    TestDueStarGuaranteeTakesThePitySlot();
    TestShippedStarGuaranteesWaitLongerThanThePity();
    TestStarGuaranteeCountersSurviveASave();
    TestAscendedHeroLoadsAboveTheOldLevelCap();
    TestHeroLevelTablesCoverGoldStars();
    TestLevelsPastTheCatalogCapKeepTheUsualXpGrowth();
    TestWispsEarnNoStars();
    TestHeroPanelRowsShareTheXpBarColumn();
    TestHeroStarRanksClimbBronzeSilverGold();
    TestStarMergeTakesOnlySpareCopies();
    TestSpareCopiesReachSeveralStarsAtOnce();
    TestStarsCostMoreGoldInEachTier();
    TestMergingEveryCopyMatchesMergingStarByStar();
    TestBattleHeroBuildCarriesStarRank();
    TestMissionSeriesPicksTheClaimableTier();
    TestMissionProgressNeverDrops();
    TestMissionClaimPaysOnce();
    TestMissionGoldTrackerIgnoresSpendingAndClaims();
    TestMissionBattleRecording();
    TestMissionSaveRoundTrip();
    TestHudCurrencyTallyHoldsThenTicksUp();
    TestHudCurrencyTallyReleaseWithoutGainSnaps();
    SetTraceLogLevel(LOG_WARNING);
    TestGalleryRecordsTrackDiscoveryAndBadge();
    TestGalleryCatalogMatchesReferenceRules();
    TestGalleryRecordsBattleCasualties();
    TestGalleryPersistence();
    TestRosterFiltersFindHeroesByFactionRarityAndGroup();
    TestRosterEventFilterFollowsTheLivePvpEvent();
    TestRosterDuplicatesFilterShowsEveryCopyOfARepeatedHero();
    TestRosterSortsOrderHeroesAndTapAgainReverses();
    TestGalleryShowsTiersACombineSkips();
    TestRuneCatalogCraftChains();
    TestRuneSlotRulesAndReplacement();
    TestRuneExpiry();
    TestRuneCrafting();
    TestServerActionsStayLocalWithoutABackend();
    TestNexusAwardReadsTheServerReply();
    TestNexusAwardGrantsHeroesAtTheRarityTheyShow();
    TestAnUnclaimedLegendaryRollStillGrantsTheBestHeroTheEventHas();
    TestMissionsCountHeroesAtTheRarityTheyPlayAt();
    TestExpeditionRarityNeedsReadThePanel();
    TestNexusRecapTapOpensOnlyARevealedHeroCard();
    TestMessagePopupBackArrowStraddlesTheTopLeftCorner();
    TestQuestsEnterMapNeedsRosterRoom();
    TestFactionDailiesOnlyAwardHeroesOfTheirFaction();
    TestTheWispDailyAwardsOnlyWispsLegendaryIncluded();
    TestLegendaryCowsDropOnlyFromTheHardestBossesAndRarely();
    TestTheCowLevelAwardsOnlyCowsLegendaryIncluded();
    TestKeyedEventsAwardOnlyTheHeroesTheyList();
    TestNexusLootRowsStayInsideTheLorePanelBody();
    TestGauntletCatalogMatchesTheOriginalMaps();
    TestGauntletRollsMatchTheServer();
    TestGauntletWinsPayAtOnceAndOpenTheNextNode();
    TestGauntletFirstClearsPayOnceAndTheLastWinEndsTheRun();
    TestGauntletFullRosterGetsNoMoreHeroesThanItHolds();
    TestGauntletMapsEndInAHeroTheyCanShow();
    TestGauntletInfoListsEveryMilestone();
    TestGauntletPayoutReadsTheServerReply();
    TestGauntletProgressSurvivesSaveAndLoad();
    TestGauntletEventFollowsItsTimerAndRuns();
    TestOnlyAFreshGauntletOpensItsQuestMap();
    TestGauntletStaysOffWithoutItsTable();
    TestNexusLootFliesOnlyWhatTheBattleWon();
    TestNexusQuitScreenListsWonLootInOrder();
    TestRuneBonusStacksAndScalesRewards();
    TestRuneMitigationAndRetaliation();
    TestRuneResistsBlockAilments();
    TestRuneStatsAndTargeting();
    TestRuneSaveRoundTrip();
    TestPrestigeSlotCostsGems();
    TestTheBattleRunePopupClosesBackToTheSameBattle();
    TestClosingTheBattleRunePopupShowsTheBoostedPower();
    TestTheBattleRunePopupAsksBeforeDroppingAnUnusedRune();
    TestTheBattleRunePopupKeepsTheSquadWhenTheOtherIsEmpty();
    TestRuneActivationFx();
    TestOriginalResourcesDecodeLikeUnityPy();
    TestEveryReferencedResourceResolves();
    TestSameNamedCacheTexturesResolveToTheFirstInTheirBundle();
    TestMapTrayFollowsTheOriginalPrefab();
    TestMapTrayKeepsItsPrefabSizeAtTheSmallestUiScale();
    TestSquadSlotReferenceLayout();
    TestBattleRowBonuses();
    TestHeroRowBonusReferencePresentation();
    TestFormationBonusMetadata();
    TestFormationBonusRequiresSharedFaction();
    TestIntroQueueShowsBothFactionBonusesAfterBothSidesRunes();
    TestFactionIntroAssetsAndText();
    TestFactionChargeLogoLiesOnItsBase();
    TestDoubledRigScaleCoversEveryTierOfTheFamily();
    TestPowerDrain();
    TestAHealOnAHugeHealthPoolStopsAtTheMaximum();
    TestAllyPowerGain();
    TestAllySlow();
    TestSlowCarriesIntoNextRound();
    TestAllyCritGain();
    TestTwoRoundCurse();
    TestBackRowCurse();
    TestFallbackSelfCosts();
    TestCombinedAilments();
    TestMarkLandsOnStruckTargets();
    TestSplitAilmentSwing();
    TestCurseLastsThroughTurn();
    TestNecromancerDorianCurse();
    TestCurseFx();
    TestSlowFx();
    TestStatusPrefabCabParameters();
    TestCriticalFxAndReward();
    TestBattleMessageDictionary();
    TestBattleRewardMessageTiming();
    TestBattleCameraTransitions();
    TestStatusDeltaFxRules();
    TestStatusAuraSlots();
    TestStatusOffsetsAndShake();
    TestHealsShowOnlyTheHealthRegained();
    TestBoostsMarksAndResistsAreShown();
    TestActionsWithoutMessagesDoNotPause();
    TestDisplayFlagsStayOutOfTheReplayDigest();
    TestAttacksReportNewMarksAndResistedEffects();
    TestInitiativeAndStatusCleanup();
    TestInitiativeBannerFollowsModifier();
    TestFollowupTarget();
    TestRedJennySeraFinalHit();
    TestColeProfanePerHitGrowth();
    TestVivienneIncreasingFollowups();
    TestRiverDanePersistentAllyDamage();
    TestBonusDamageRecipes();
    TestMechanicsFallback();
    TestNoAttackFallback();
    TestNoAttackCompoundTargets();
    TestStatusOnlyTargetPacket();
    TestRandomAllyAttack();
    TestGeneratedCorypheusRecipe();
    TestGeneratedLoghainRecipes();
    TestGeneratedChanceGroup();
    TestTimelineCapacity();
    TestOriginalRarityChangesTheCardButNotTheStatsOrTheRules();
    TestABaseStopsFittingItsHeroWhenOriginalRarityIsSwitched();
    TestBasesCarryTheOriginalStarsOnlyWithOriginalRarity();
    TestLegendaryStars();
    TestSquadPadStyles();
    TestBasesFollowThePortraitFrame();
    TestCatalogStatGrowth();
    TestLegendaryLevelCapsFollowTheirStars();
    TestTierStatsGrowEvenlyToTheCapAndOnThroughAscension();
    TestStatBudgetPricesEveryGrownHeroAtOneCostAndKeepsItsShape();
    TestStatBudgetKeepsTheShareOfGrowthAHeroHasEarned();
    TestStatBudgetGivesEachRarityItsShare();
    TestStatBudgetChargesPowerMoreTheMoreEnemiesItHits();
    TestStatBudgetChargesForAuras();
    TestStatBudgetHandicapScalesOneHero();
    TestPotencyCutWeakensStatusChancesAndAllyGrantsOnly();
    TestStatBudgetHandicapTableIsSortedAndBounded();
    TestStatBudgetCapsWhatAurasAdd();
    TestStatBudgetCountsStatRunesAndDropsOnlyTheFlatShield();
    TestStatBudgetCountsAShareOfStatRunes();
    TestStatBudgetGivesEveryRarityTheSameFormationBonus();
    TestStatBudgetCapsEventBuffs();
    TestStatBudgetOnTheEnemyRosterLevelsBothSides();
    TestOriginalStatsRulesTrimOnlyTheListedHeroes();
    TestOriginalStatsRulesLeaveRunesAurasAndEventBuffsAlone();
    TestStatBudgetTableLoads();
    TestSquadMetaSplitsEvenlyWhenEverySquadHasAnEqualCounter();
    TestSquadMetaLeansOnTheCounterOfTheMostLopsidedMatchup();
    TestSquadMetaSettlesOnASquadNothingBeats();
    TestSquadMetaWeighsEvenlyOverTheFirstSquadsOnly();
    TestCustomHeroesSoundLikeTheirLookDonorAndGrowLikeTheirStatDonor();
    TestBattlesGrantTheirXpToEverySquadHero();
    TestFxPresetLiveEmitterSizes();
    TestGeneratedFxCurvesAndDragonJet();
    TestPortraitCoverage();
    TestRichTextParserFallback();
    TestCharacterTextCoverage();
    TestCharacterTextResolvesInEveryLanguage();
    TestAbilityMechanicParsing();
    TestExactRecipesMatchDescriptions();
    TestGeneratedRecipeCoverage();
    TestRecipeCoverage();
    TestAttackPresentationBindings();
    TestConeDelayDefersImpact();
    TestConeGiantsAttackFromHomeAndLeapersShakeTheStage();
    TestBattleFovyKeepsTheDesignWidth();
    TestGiantChestFollowsTheFigure();
    TestBattlePreviewUsesFinalSetupStats();
    TestIntrinsicPassiveManifest();
    TestEnvyBattleStartAuras();
    TestAvvarWarNugCompositionHealth();
    TestPowerVsTargetDamage();
    TestStackingAuraMatchMode();
    TestPassivePredicatesAndSignedEnemyAura();
    TestAurasAddAcrossSources();
    TestPassivePrecedesFormationRounding();
    TestEnvyTargetWeights();
    TestEnvyDamageAndEnemyDeathHeal();
    TestBattleClipAliases();
    TestTierlessWispModelAlias();
    TestExactTierModelResolution();
    TestDisplayScaleManifestIsFullyLoaded();
    TestDamageShakeFallback();
    TestAttackClipReturnsToIdle();
    TestCampaignOpenerCanBeWon();
    TestZathriansCurseBossFitsAPostTutorialSquad();
    TestCriticalGoldCommitOnce();
    TestCampaignProgressionPanEnd();
    TestMapSceneCurvesAndGradients();
    TestMapSceneSheetFrames();
    TestMapSceneEmitterKeepsItsRate();
    TestMapSceneStartColourFollowsTheSystemLoop();
    TestMapSceneOverLifeColourPicksBetweenTwoGradients();
    TestCampaignMapRewardSchema();
    TestCampaignAndNexusTextResolves();
    TestCampaignProgressionRewards();
    TestChallengeDropTablesCoverTheGrindMaps();
    TestChallengeDropsStayOffWithoutTheTable();
    TestChallengeDropRollsOneStoreStreamStep();
    TestChallengeNodeWinsGrantTheRolledDrop();
    TestChallengeDropAwardReadsTheServerReply();
    TestChallengeDropPreviewsCycleLikeTheOriginal();
    TestChallengeNodeStaysHiddenUntilTheBossFalls();
    TestLevelPacePaintingsFillEveryWindowShape();
    TestClassicLevelsCostWhatTheOriginalGameRecorded();
    TestOnlyClassicLevelsPayGoldAndPacks();
    TestTheLevelPaceIsChosenOnce();
    TestClassicPlayersFightPvpAndRankUpLikeAccelerated();
    TestOnlyAClassicPlayerAtTheCapHoldsTheTitle();
    TestTheLevelPaceSurvivesSaveAndLoad();
    TestProgressionPersistence();
    TestRosterInstancesAndPersistence();
    TestEverySquadSurvivesASaveOlderClientsCanRead();
    TestAHeroSpentOnAnOlderClientOnlyLeavesItsExtraSquad();
    TestSquadTabsScrollToEverySquad();
    TestFullRosterSurvivesASave();
    TestConsumeTablesAndCurves();
    TestConsumeSeedWorthAndBonuses();
    TestConsumeCommitCompactsRoster();
    TestConsumeRespectsCaps();
    TestEveryHeroLevelsToItsAscendedCap();
    TestWispWorthFollowsReferenceMultipliers();
    TestSimUsesConsumedCritChance();
    TestAllCampaignMapsAdvance();
    TestEnergyAndStaminaPools();
    TestUnitPoolReusesReleasedUnits();
    TestWispIdleDriftsLikeTheOriginalFx();
    TestFxKeyoutPreservesSourceTransparency();
    TestCreatureClipFramesStayOnIdleGround();
    TestBootsSkinnedToTheShinStillStandOnTheGround();
    TestGalleryFxPlayOnTheGalleryCamera();
    TestStillRootHandsItsSkinToTheMovingHips();
    TestHangingIdleFeetArePlantedOnTheGround();
    TestJointsBehindPlainNodesFollowTheirAnimatedChain();
    puts("battle_sim_test: ok");
    return 0;
}
