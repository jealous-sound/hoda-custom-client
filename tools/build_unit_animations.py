#!/usr/bin/env python3

from __future__ import annotations

import argparse
import collections
import json
import re
import sys
from pathlib import Path
from typing import Any, Callable, Iterable


CLI_DESCRIPTION = (
    "Build data/unit_animations.json, the combat clip, hit moment and idle tempo that the original animator "
    "controllers give to heroes whose baked clips do not already play like the original."
)
ROOT = Path(__file__).resolve().parents[1]
ANIM_TOOLS = ROOT / "client-additional-data" / "anim_tools"
CAB_INDEX = ANIM_TOOLS / "cache" / "cab_paths.json"
BAKE_REPORT = ANIM_TOOLS / "bake_report.json"
OUTPUT = ROOT / "data" / "unit_animations.json"

COMBAT_STATE = "ProjectileAbility"
IDLE_STATE = "Movement"
LAUNCH_PARAMETER = "ProjectileLaunch"
BLEND_TREE_BRANCH_CLIP = 0xFFFFFFFF
CONDITION_IF_TRUE = 1
DEFAULT_COMBAT_ROLE = "attack"
DECIMALS = 3

COMBAT_CLIP_CONTROLLERS = frozenset(
    {
        "_c_demon_con",
        "_c_demonrage_con",
        "_c_nightmareaspect_con",
        "_c_revenant_con",
        "_c_shriek_con",
    }
)
IDLE_TEMPO_CONTROLLERS = frozenset({"_c_desiredemon_con"})

TIER_SUFFIX = re.compile(r"_t\d$")
UNIT_BUNDLE = re.compile(r"^cab-(?P<base>.+)_pre$")


def family_of(base: str) -> str:
    return TIER_SUFFIX.sub("", base)


def bundle_base(bundle: str) -> str:
    match = UNIT_BUNDLE.match(bundle)
    return match["base"] if match else bundle


def controller_names(controller: dict[str, Any]) -> dict[int, str]:
    table = controller["m_TOS"]
    return {int(key): value for key, value in (table if isinstance(table, list) else table.items())}


def state_clips(state: dict[str, Any], names: dict[int, str]) -> list[dict[str, Any]]:
    clips = []
    for tree in state["m_BlendTreeConstantArray"]:
        for wrapped in tree["data"]["m_NodeArray"]:
            node = wrapped["data"]
            if node["m_ChildIndices"] or node["m_ClipID"] == BLEND_TREE_BRANCH_CLIP:
                continue
            clips.append({"name": names[node["m_ClipID"]], "duration": node["m_Duration"]})
    return clips


def combat_start(idle_state: dict[str, Any], names: dict[int, str]) -> float:
    for wrapped in idle_state["m_TransitionConstantArray"]:
        transition = wrapped["data"]
        for condition in transition["m_ConditionConstantArray"]:
            condition = condition["data"]
            if condition["m_ConditionMode"] == CONDITION_IF_TRUE and names.get(condition["m_EventID"]) == COMBAT_STATE:
                return transition["m_TransitionOffset"]
    return 0.0


def float_default(controller: dict[str, Any], names: dict[int, str], parameter: str) -> float:
    machine = controller["m_Controller"]
    for value in machine["m_Values"]["data"]["m_ValueArray"]:
        if names.get(value["m_ID"]) == parameter:
            return machine["m_DefaultValues"]["data"]["m_FloatValues"][value["m_Index"]]
    raise ValueError(f"{controller['m_Name']}: no {parameter} parameter")


def describe_controller(controller: dict[str, Any]) -> dict[str, Any]:
    names = controller_names(controller)
    layer = controller["m_Controller"]["m_StateMachineArray"][0]["data"]
    states = {names.get(state["data"]["m_NameID"]): state["data"] for state in layer["m_StateConstantArray"]}
    combat, idle = states[COMBAT_STATE], states[IDLE_STATE]
    slow, fast = (idle["m_Speed"] / clip["duration"] for clip in state_clips(idle, names))
    return {
        "controller": controller["m_Name"],
        "combat_clip": state_clips(combat, names)[0]["name"],
        "combat_speed": combat["m_Speed"],
        "combat_start": combat_start(idle, names),
        "launch": float_default(controller, names, LAUNCH_PARAMETER) / 100.0,
        "idle_slow": slow,
        "idle_fast": fast,
    }


def baked_role(clips: dict[str, str], clip: str) -> str | None:
    return next((role for role, name in clips.items() if name == clip), None)


def controller_for(
    row: dict[str, Any], own: dict[str, dict[str, Any]], bakes: dict[str, dict[str, Any]]
) -> dict[str, Any] | None:
    if row["base"] in own:
        return own[row["base"]]
    clips = row.get("clips") or {}
    donor = own.get(bundle_base(row.get("avatar_donor") or ""))
    if donor and baked_role(clips, donor["combat_clip"]):
        return donor
    takes = (clips.get("idle"), clips.get(DEFAULT_COMBAT_ROLE))
    votes = collections.Counter(
        base
        for base, controller in own.items()
        if baked_role(clips, controller["combat_clip"])
        and takes == tuple(bakes.get(base, {}).get(role) for role in ("idle", DEFAULT_COMBAT_ROLE))
    )
    names = collections.Counter(own[base]["controller"] for base in votes)
    if not names:
        return None
    winner = min(names, key=lambda name: (-names[name], name))
    return next(own[base] for base in sorted(votes) if own[base]["controller"] == winner)


def animation_entry(controller: dict[str, Any], clips: dict[str, str]) -> dict[str, Any]:
    entry: dict[str, Any] = {}
    role = baked_role(clips, controller["combat_clip"])
    if controller["controller"] in COMBAT_CLIP_CONTROLLERS and role not in (None, DEFAULT_COMBAT_ROLE):
        entry["attack"] = {
            "clip": role,
            "speed": round(controller["combat_speed"], DECIMALS),
            "start": round(controller["combat_start"], DECIMALS),
            "launch": round(controller["launch"], DECIMALS + 1),
        }
    if controller["controller"] in IDLE_TEMPO_CONTROLLERS:
        entry["idle"] = {
            "slow": round(controller["idle_slow"], DECIMALS),
            "fast": round(controller["idle_fast"], DECIMALS),
        }
    return entry


def build_table(report: Iterable[dict[str, Any]], own: dict[str, dict[str, Any]]) -> dict[str, Any]:
    rows = [row for row in report if row.get("clips")]
    bakes = {row["base"]: row["clips"] for row in rows}
    table: dict[str, Any] = {}
    for row in sorted(rows, key=lambda row: row["base"]):
        controller = controller_for(row, own, bakes)
        entry = animation_entry(controller, row["clips"]) if controller else {}
        if not entry:
            continue
        family = family_of(row["base"])
        if table.setdefault(family, entry) != entry:
            raise ValueError(f"{family}: tiers disagree on their animations")
    return dict(sorted(table.items()))


def original_controllers(cab_index: dict[str, str], read_bundle: Callable[[str], Any]) -> dict[str, dict[str, Any]]:
    own = {}
    for bundle in sorted(cab_index):
        match = UNIT_BUNDLE.match(bundle)
        controller = read_bundle(bundle) if match else None
        if controller:
            own[match["base"]] = describe_controller(controller)
    return own


def unity_controller_reader(cab_index: dict[str, str]) -> Callable[[str], Any]:
    sys.path.insert(0, str(ANIM_TOOLS))
    import bake_all

    def read(bundle: str) -> dict[str, Any] | None:
        env = bake_all.load_env(cab_index[bundle])
        for item in env.objects:
            if item.type.name != "Animator":
                continue
            target = bake_all.resolve_pptr(env, item.read_typetree()["m_Controller"], cab_index)
            controller = bake_all.find_by_pid(*target) if target else None
            if controller is None or controller.type.name != "AnimatorController":
                continue
            tree = controller.read_typetree()
            if {COMBAT_STATE, IDLE_STATE} <= set(controller_names(tree).values()):
                return tree
        return None

    return read


def render(table: dict[str, Any]) -> str:
    return json.dumps(table, indent=2) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser(description=CLI_DESCRIPTION)
    parser.add_argument("--check", action="store_true", help="fail when the committed table is out of date")
    args = parser.parse_args()
    cab_index = json.loads(CAB_INDEX.read_text())
    own = original_controllers(cab_index, unity_controller_reader(cab_index))
    text = render(build_table(json.loads(BAKE_REPORT.read_text()), own))
    if args.check:
        if not OUTPUT.exists() or OUTPUT.read_text() != text:
            print(f"{OUTPUT.relative_to(ROOT)} is out of date; run tools/build_unit_animations.py")
            return 1
        print(f"{OUTPUT.relative_to(ROOT)} is up to date")
        return 0
    OUTPUT.write_text(text)
    print(f"wrote {OUTPUT.relative_to(ROOT)}: {len(json.loads(text))} families")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
