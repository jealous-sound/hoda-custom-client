from __future__ import annotations

import json
from pathlib import Path
import re
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import build_battle_scenes
import map_particles

ARENA_SOURCE = (ROOT / "source" / "battle_arena.c").read_text(encoding="utf-8")
ARENAS = json.loads(build_battle_scenes.ARENAS_OUTPUT.read_text(encoding="utf-8"))
SCENES = {
    path.stem: json.loads(path.read_text(encoding="utf-8")) for path in build_battle_scenes.SCENES_DIR.glob("*.json")
}
CACHE_PREFIX = "cache:"
MATRIX_SIZE = 16
ST_SIZE = 4
LAST_OPAQUE_QUEUE = 2500
PARTICLE_BLENDS = {
    "alpha",
    "additive",
    map_particles.SOFT_ADDITIVE,
    map_particles.SUBTRACTIVE,
    map_particles.PREMULTIPLIED,
}
DEFAULT_TEXTURES = {"white", "black", "gray", "bump"}


def runtime_define(name: str) -> int:
    return int(re.search(rf"#define {name} (\d+)", ARENA_SOURCE).group(1))


def runtime_names(table: str) -> set[str]:
    body = re.search(rf"{table}\[[^\]]*\] = \{{([^}}]*)\}}", ARENA_SOURCE).group(1)
    return set(re.findall(r'"(\w+)"', body))


RUNTIME_SLOTS = runtime_define("BATTLE_ARENA_SLOTS")
RUNTIME_REF_MAX = runtime_define("BATTLE_ARENA_REF_MAX")
RUNTIME_NAME_MAX = runtime_define("BATTLE_ARENA_NAME_MAX")
RUNTIME_POOL_MAX = runtime_define("BATTLE_ARENA_POOL_MAX")
RUNTIME_PROGRAMS = runtime_names("BATTLE_ARENA_PROGRAM_NAMES")
RUNTIME_BLENDS = runtime_names("BATTLE_ARENA_BLEND_NAMES")
RUNTIME_MAX_EMITTERS = 64
RUNTIME_MAX_EMITTER_TEXTURES = 16


class BattleArenaPoolTest(unittest.TestCase):
    def test_the_pool_keeps_the_original_weights_and_fills_the_gaps_with_the_usual_one(self) -> None:
        weights = {entry["arena"]: entry["weight"] for entry in ARENAS["pool"]}
        self.assertEqual(weights["bg_plains_01_pre"], 2)
        self.assertEqual(weights["bg_blightcity_01_pre"], 5)
        self.assertEqual(weights["bg_banishedplane_01_pre"], 4)
        for arena in build_battle_scenes.ARENAS_WITHOUT_SERVER_WEIGHT:
            self.assertEqual(weights[arena], 4)

    def test_every_pool_and_nexus_arena_has_a_scene(self) -> None:
        self.assertLessEqual(len(ARENAS["pool"]), RUNTIME_POOL_MAX)
        self.assertIn(ARENAS["default"], SCENES)
        for arena in {entry["arena"] for entry in ARENAS["pool"]} | build_battle_scenes.nexus_arenas():
            with self.subTest(arena=arena):
                self.assertIn(arena, SCENES)
                self.assertLess(len(arena), RUNTIME_NAME_MAX)

    def test_environment_names_lose_their_prefix(self) -> None:
        self.assertEqual(build_battle_scenes.arena_name("env.bg_city_01_pre"), "bg_city_01_pre")
        self.assertEqual(build_battle_scenes.arena_name("bg_city_01_pre"), "bg_city_01_pre")


class BattleSceneDataTest(unittest.TestCase):
    def test_scenes_name_their_arena_and_version(self) -> None:
        for arena, scene in SCENES.items():
            with self.subTest(arena=arena):
                self.assertEqual(scene["arena"], arena)
                self.assertEqual(scene["version"], build_battle_scenes.SCENE_VERSION)
                self.assertTrue(scene["draws"])

    def test_meshes_come_from_the_arena_bundle(self) -> None:
        for arena, scene in SCENES.items():
            for mesh in scene["meshes"]:
                with self.subTest(arena=arena, mesh=mesh["path_id"]):
                    self.assertEqual(mesh["bundle"], arena)

    def test_draws_use_runtime_programs_slots_and_cache_textures(self) -> None:
        for arena, scene in SCENES.items():
            for draw in scene["draws"]:
                with self.subTest(arena=arena, draw=draw["name"]):
                    self.assertIn(draw["program"], RUNTIME_PROGRAMS)
                    self.assertIn(draw["blend"], RUNTIME_BLENDS)
                    self.assertTrue(0 <= draw["mesh"] < len(scene["meshes"]))
                    self.assertEqual(len(draw["matrix"]), MATRIX_SIZE)
                    self.assertTrue(1 <= len(draw["textures"]) <= RUNTIME_SLOTS)
                    self.assertTrue(all(len(st) == ST_SIZE for st in draw["st"]))
                    for texture in draw["textures"] + [draw.get("lightmap", CACHE_PREFIX)]:
                        self.assertLess(len(texture), RUNTIME_REF_MAX)
                        default = texture.removeprefix(build_battle_scenes.DEFAULT_TEXTURE_PREFIX)
                        if default != texture:
                            self.assertIn(default, DEFAULT_TEXTURES)
                        else:
                            self.assertTrue(texture.startswith(CACHE_PREFIX))

    def test_blended_draws_sit_in_the_transparent_queue_and_write_depth_only_when_alpha_tested(self) -> None:
        for arena, scene in SCENES.items():
            for draw in scene["draws"]:
                if draw["blend"] not in ("alpha", "additive"):
                    continue
                with self.subTest(arena=arena, draw=draw["name"]):
                    self.assertGreater(draw["queue"], LAST_OPAQUE_QUEUE)
                    if draw["depth_write"]:
                        self.assertIn("cutoff", draw)

    def test_emitters_fit_the_particle_runtime(self) -> None:
        for arena, scene in SCENES.items():
            with self.subTest(arena=arena):
                self.assertLessEqual(len(scene["emitters"]), RUNTIME_MAX_EMITTERS)
                textures = {emitter["texture"] for emitter in scene["emitters"]}
                self.assertLessEqual(len(textures), RUNTIME_MAX_EMITTER_TEXTURES)
                for emitter in scene["emitters"]:
                    self.assertIn(emitter["blend"], PARTICLE_BLENDS)
                    self.assertIn(emitter["render"], set(map_particles.RENDER_MODES.values()))

    def test_ambience_is_a_cache_clip(self) -> None:
        for arena, scene in SCENES.items():
            if "ambience" in scene:
                with self.subTest(arena=arena):
                    self.assertTrue(scene["ambience"].startswith(CACHE_PREFIX))


class ShaderTextureDefaultTest(unittest.TestCase):
    SCRIPT = (
        'Shader "Custom/Splat" {\n'
        "Properties {\n"
        ' _MainTex ("Base", 2D) = "white" {}\n'
        ' _Detail_tex_Blue ("Blue detail", 2D) = "black" {}\n'
        ' _Mask ("Mask", 2D) = "" {}\n'
        "}\n"
        "}\n"
    )

    def test_a_missing_texture_takes_the_shader_default(self) -> None:
        self.assertEqual(build_battle_scenes.declared_texture_default(self.SCRIPT, "_Detail_tex_Blue"), "black")
        self.assertEqual(build_battle_scenes.declared_texture_default(self.SCRIPT, "_MainTex"), "white")

    def test_an_unnamed_default_is_gray(self) -> None:
        self.assertEqual(build_battle_scenes.declared_texture_default(self.SCRIPT, "_Mask"), "gray")

    def test_an_undeclared_slot_has_no_default(self) -> None:
        self.assertIsNone(build_battle_scenes.declared_texture_default(self.SCRIPT, "_Illum"))


if __name__ == "__main__":
    unittest.main()
