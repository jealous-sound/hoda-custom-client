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
RUNTIME_FIRST_UV_CHANNEL = runtime_define("BATTLE_ARENA_FIRST_UV_CHANNEL")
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

    def test_only_lightmapped_draws_name_a_lightmap_channel_and_it_is_the_first(self) -> None:
        self.assertEqual(RUNTIME_FIRST_UV_CHANNEL, build_battle_scenes.FIRST_UV_CHANNEL)
        for arena, scene in SCENES.items():
            for draw in scene["draws"]:
                if "lightmap_uv" in draw:
                    with self.subTest(arena=arena, draw=draw["name"]):
                        self.assertIn("lightmap", draw)
                        self.assertEqual(draw["lightmap_uv"], build_battle_scenes.FIRST_UV_CHANNEL)

    def test_grounds_baked_before_their_second_uv_channel_read_the_first(self) -> None:
        for arena, ground in (
            ("bg_grasslands_01_pre", "grasslands_ground_combine_01"),
            ("bg_blackmarsh_ruins_pre", "forest02_ground"),
        ):
            draws = [draw for draw in SCENES[arena]["draws"] if draw["name"].endswith(f"/{ground}")]
            with self.subTest(arena=arena):
                self.assertTrue(draws)
                self.assertTrue(all(draw.get("lightmap_uv") == build_battle_scenes.FIRST_UV_CHANNEL for draw in draws))


QUAD = [(0, 1, 2), (0, 2, 3)]
WHOLE_LIGHTMAP_ST = (0.5, 0.5, 0.0, 0.0)
FREE_CORNER_ST = (0.5, 0.5, 0.5, 0.5)


def square(left: float, bottom: float, right: float, top: float) -> list[tuple[float, float]]:
    return [(left, bottom), (right, bottom), (right, top), (left, top)]


def layout(st, *uv_channels, triangles=QUAD):
    return build_battle_scenes.lightmap_layout([{}], "lightmap", st, list(uv_channels), triangles)


class LightmapChannelTest(unittest.TestCase):
    def test_a_renderer_sampling_another_renderers_chart_reads_its_bake_through_the_first_uv_channel(self) -> None:
        neighbour = layout(WHOLE_LIGHTMAP_ST, square(0.0, 0.0, 1.0, 1.0))
        ground = layout(FREE_CORNER_ST, square(0.0, 0.0, 1.0, 1.0), square(-1.0, -1.0, 0.0, 0.0))
        build_battle_scenes.settle_lightmap_channels([neighbour, ground])
        self.assertEqual(ground.channel, build_battle_scenes.FIRST_UV_CHANNEL)

    def test_a_first_channel_that_stacks_its_triangles_like_an_atlas_is_never_chosen(self) -> None:
        neighbour = layout(WHOLE_LIGHTMAP_ST, square(0.0, 0.0, 1.0, 1.0))
        stacked = square(0.0, 0.0, 1.0, 1.0) * 2
        sampled = square(-1.0, -1.0, 0.0, 0.0) + square(-1.0, -1.0, 0.0, 0.0)
        cards = layout(FREE_CORNER_ST, stacked, sampled, triangles=QUAD + [(4, 5, 6), (4, 6, 7)])
        build_battle_scenes.settle_lightmap_channels([neighbour, cards])
        self.assertNotEqual(cards.channel, build_battle_scenes.FIRST_UV_CHANNEL)

    def test_renderers_left_out_of_the_bake_neither_collide_nor_move(self) -> None:
        unpacked = layout(build_battle_scenes.IDENTITY_ST, square(0.0, 0.0, 1.0, 1.0), square(0.0, 0.0, 1.0, 1.0))
        ground = layout(FREE_CORNER_ST, square(-1.0, -1.0, 0.0, 0.0), square(0.0, 0.0, 1.0, 1.0))
        build_battle_scenes.settle_lightmap_channels([unpacked, ground])
        self.assertNotEqual(unpacked.channel, build_battle_scenes.FIRST_UV_CHANNEL)
        self.assertNotEqual(ground.channel, build_battle_scenes.FIRST_UV_CHANNEL)

    def test_a_sliver_of_shared_texels_keeps_the_sampled_channel(self) -> None:
        texel = 1.0 / build_battle_scenes.LIGHTMAP_FOOTPRINT_RESOLUTION
        neighbour = layout((0.5, 1.0, 0.0, 0.0), square(0.0, 0.0, 1.0, 1.0))
        ground = layout(FREE_CORNER_ST, square(0.0, 0.0, 1.0, 1.0), square(-2.0 * texel, 0.0, 1.0, 1.0))
        build_battle_scenes.settle_lightmap_channels([neighbour, ground])
        self.assertNotEqual(ground.channel, build_battle_scenes.FIRST_UV_CHANNEL)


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
