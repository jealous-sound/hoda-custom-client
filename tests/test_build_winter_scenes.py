from __future__ import annotations

import json
import struct
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import build_winter_scenes as winter

ROOT_NAME = "env.main_screen_scene_pre"
SNOW_PATH = f"{ROOT_NAME}/_Particles/{winter.SNOW_EMITTER}"


def game_object(key: int, name: str, active: bool) -> str:
    return f"--- !u!1 &{key}\nGameObject:\n  m_Name: {name}\n  m_IsActive: {int(active)}\n"


def transform(key: int, owner: int, father: int, position: tuple[float, float, float]) -> str:
    x, y, z = position
    return (
        f"--- !u!4 &{key}\nTransform:\n  m_GameObject: {{fileID: {owner}}}\n"
        "  m_LocalRotation: {x: 0, y: 0, z: 0, w: 1}\n"
        f"  m_LocalPosition: {{x: {x}, y: {y}, z: {z}}}\n"
        "  m_LocalScale: {x: 1, y: 1, z: 1}\n"
        f"  m_Father: {{fileID: {father}}}\n"
    )


def particle_system(key: int, owner: int, rate: float) -> str:
    return (
        f"--- !u!198 &{key}\nParticleSystem:\n  m_GameObject: {{fileID: {owner}}}\n"
        "  EmissionModule:\n    enabled: 1\n    rateOverTime:\n      serializedVersion: 2\n"
        f"      minMaxState: 0\n      scalar: {rate}\n"
    )


def menu_scene() -> dict[str, tuple[int, str]]:
    text = "".join(
        [
            game_object(100, ROOT_NAME, True),
            transform(101, 100, 0, (10.0, 0.0, 5.0)),
            game_object(200, "_Particles", True),
            transform(201, 200, 101, (1.0, 0.0, 3.0)),
            game_object(300, winter.SNOW_EMITTER, True),
            transform(301, 300, 201, (0.0, 2.0, 0.0)),
            particle_system(302, 300, 50),
            game_object(400, "Hidden", False),
            transform(401, 400, 101, (0.0, 0.0, 0.0)),
            game_object(500, winter.SNOW_EMITTER, True),
            transform(501, 500, 401, (0.0, 0.0, 0.0)),
            particle_system(502, 500, 60),
        ]
    )
    return winter.documents(text)


class MenuSnowPlacementTest(unittest.TestCase):
    def test_the_scene_is_named_by_its_parentless_transform(self):
        self.assertEqual(winter.root_name(menu_scene()), ROOT_NAME)

    def test_snow_under_an_inactive_parent_stays_off(self):
        placed = winter.placed_emitters(menu_scene(), winter.SNOW_EMITTER)
        self.assertEqual([(emitter.path, emitter.rate) for emitter in placed], [(SNOW_PATH, 50.0)])

    def test_the_client_origin_mirrors_unity_z(self):
        (placed,) = winter.placed_emitters(menu_scene(), winter.SNOW_EMITTER)
        self.assertEqual(winter.placement(placed)["origin"], [11.0, 2.0, -8.0])


class WinterTextureTest(unittest.TestCase):
    def test_the_png_header_gives_the_size(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "atlas.png"
            path.write_bytes(winter.PNG_HEADER.pack(winter.PNG_SIGNATURE, 13, b"IHDR", 512, 256))
            self.assertEqual(winter.png_size(path), (512, 256))

    def test_a_file_that_is_not_a_png_is_refused(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "atlas.png"
            path.write_bytes(bytes(struct.calcsize(winter.PNG_HEADER.format)))
            with self.assertRaises(ValueError):
                winter.png_size(path)


class ShippedWinterScenesTest(unittest.TestCase):
    def setUp(self):
        self.scenes = json.loads(winter.EMITTERS_OUTPUT.read_text(encoding="utf-8"))

    def test_every_winter_menu_has_snow(self):
        self.assertEqual(set(self.scenes), set(winter.WINTER_SCENES))
        for scene in self.scenes.values():
            self.assertTrue(scene["emitters"])

    def test_menus_open_mid_snowfall_with_original_textures(self):
        for scene in self.scenes.values():
            for emitter in scene["emitters"]:
                self.assertTrue(emitter["prewarm"])
                self.assertTrue(emitter["texture"].startswith("cache:"))


if __name__ == "__main__":
    unittest.main()
