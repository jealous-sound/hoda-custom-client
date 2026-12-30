from __future__ import annotations

import json
from pathlib import Path
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import build_unit_animations as animations


NAMES = {1: "Movement", 2: "ProjectileAbility", 3: "ProjectileLaunch", 4: "ready_ani", 5: "cast_ani", 6: "Speed"}
IDS = {name: key for key, name in NAMES.items()}
CASTER_CLIPS = {"idle": "ready_ani", "attack": "nova_ani", "attack2": "cast_ani"}


def wrapped(value: dict) -> dict:
    return {"data": value}


def clip_node(name: str, duration: float) -> dict:
    return wrapped({"m_ChildIndices": [], "m_ClipID": IDS[name], "m_Duration": duration})


def state(name: str, speed: float, nodes: list[dict], transitions: list[dict]) -> dict:
    return wrapped(
        {
            "m_NameID": IDS[name],
            "m_Speed": speed,
            "m_BlendTreeConstantArray": [wrapped({"m_NodeArray": nodes})],
            "m_TransitionConstantArray": transitions,
        }
    )


def original_controller(name: str) -> dict:
    branch = wrapped({"m_ChildIndices": [1, 2], "m_ClipID": animations.BLEND_TREE_BRANCH_CLIP, "m_Duration": 1.0})
    enter_combat = wrapped(
        {
            "m_TransitionOffset": 0.09,
            "m_ConditionConstantArray": [
                wrapped({"m_ConditionMode": animations.CONDITION_IF_TRUE, "m_EventID": IDS["ProjectileAbility"]})
            ],
        }
    )
    states = [
        state("Movement", 0.75, [branch, clip_node("ready_ani", 2.0), clip_node("ready_ani", 1.0)], [enter_combat]),
        state("ProjectileAbility", 0.9, [clip_node("cast_ani", 1.0)], []),
    ]
    values = [{"m_ID": IDS["Speed"], "m_Index": 0}, {"m_ID": IDS["ProjectileLaunch"], "m_Index": 1}]
    return {
        "m_Name": name,
        "m_TOS": list(NAMES.items()),
        "m_Controller": {
            "m_StateMachineArray": [wrapped({"m_StateConstantArray": states})],
            "m_Values": wrapped({"m_ValueArray": values}),
            "m_DefaultValues": wrapped({"m_FloatValues": [0.0, 40.0]}),
        },
    }


def described(name: str) -> dict:
    return animations.describe_controller(original_controller(name))


class ControllerTest(unittest.TestCase):
    def test_combat_clip_hit_moment_and_idle_tempo_come_from_the_controller(self) -> None:
        caster = described("_c_shriek_con")
        self.assertEqual(caster["combat_clip"], "cast_ani")
        self.assertEqual((caster["combat_speed"], caster["combat_start"], caster["launch"]), (0.9, 0.09, 0.4))
        self.assertEqual((caster["idle_slow"], caster["idle_fast"]), (0.375, 0.75))


class TableTest(unittest.TestCase):
    def test_caster_plays_the_baked_role_that_holds_the_original_clip(self) -> None:
        report = [{"base": "c_horror_t1", "clips": CASTER_CLIPS}, {"base": "c_horror_t2", "clips": CASTER_CLIPS}]
        own = {row["base"]: described("_c_shriek_con") for row in report}
        self.assertEqual(
            animations.build_table(report, own),
            {"c_horror": {"attack": {"clip": "attack2", "speed": 0.9, "start": 0.09, "launch": 0.4}}},
        )

    def test_hero_without_a_controller_follows_its_donor_or_its_takes(self) -> None:
        report = [
            {"base": "c_horror_t1", "clips": CASTER_CLIPS},
            {"base": "c_donated_t1", "clips": CASTER_CLIPS, "avatar_donor": "cab-c_horror_t1_pre"},
            {"base": "c_sametakes_t1", "clips": CASTER_CLIPS},
            {"base": "c_stranger_t1", "clips": {"idle": "walk_ani", "attack": "bite_ani"}},
        ]
        table = animations.build_table(report, {"c_horror_t1": described("_c_shriek_con")})
        self.assertEqual(set(table), {"c_horror", "c_donated", "c_sametakes"})

    def test_right_or_missing_clips_and_other_controllers_need_no_entry(self) -> None:
        right = {"idle": "ready_ani", "attack": "cast_ani"}
        unbaked = {"idle": "ready_ani", "attack": "nova_ani"}
        report = [
            {"base": "c_right_t1", "clips": right},
            {"base": "c_unbaked_t1", "clips": unbaked},
            {"base": "c_archer_t1", "clips": CASTER_CLIPS},
        ]
        own = {
            "c_right_t1": described("_c_shriek_con"),
            "c_unbaked_t1": described("_c_shriek_con"),
            "c_archer_t1": described("_bow_con"),
        }
        self.assertEqual(animations.build_table(report, own), {})

    def test_desire_demon_gets_only_its_idle_tempo(self) -> None:
        report = [{"base": "c_desiredemon_t1", "clips": {"idle": "ready_ani", "attack": "cast_ani"}}]
        table = animations.build_table(report, {"c_desiredemon_t1": described("_c_desiredemon_con")})
        self.assertEqual(table, {"c_desiredemon": {"idle": {"slow": 0.375, "fast": 0.75}}})


class CommittedTableTest(unittest.TestCase):
    def test_reported_heroes_are_covered(self) -> None:
        table = json.loads(animations.OUTPUT.read_text())
        for family in ("c_arcanehorror", "c_revenant", "c_revenantgurd", "c_shade", "c_shahwyrd"):
            self.assertEqual(table[family]["attack"]["clip"], "attack2")
        for family in ("c_desiredemon", "c_xebenkeck", "c_caress"):
            self.assertEqual(table[family], {"idle": {"slow": 0.5, "fast": 0.85}})


if __name__ == "__main__":
    unittest.main()
