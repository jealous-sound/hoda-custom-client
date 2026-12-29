import json
import sys
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO / "tools"))

import export_particles

NESTED_YAML = """MonoBehaviour:
  m_GameObject: {fileID: 42}
  m_Mesh: {fileID: 10754, guid: 0000000000000000e000000000000000, type: 0}
  m_Bursts:
  - time: 0.5
    countCurve:
      scalar: 12
  m_Children: []
"""

HALF_TURN_AROUND_Y = {"x": 0, "y": 1, "z": 0, "w": 0}
NO_TURN = {"x": 0, "y": 0, "z": 0, "w": 1}


def transform(position, rotation, scale):
    return {
        "m_LocalPosition": dict(zip("xyz", position)),
        "m_LocalRotation": rotation,
        "m_LocalScale": {"x": scale, "y": scale, "z": scale},
    }


class ParseTest(unittest.TestCase):
    def test_reads_nested_maps_and_lists(self):
        body = export_particles.parse(NESTED_YAML)["MonoBehaviour"]
        self.assertEqual(body["m_GameObject"]["fileID"], 42)
        self.assertEqual(body["m_Bursts"], [{"time": 0.5, "countCurve": {"scalar": 12}}])
        self.assertEqual(body["m_Children"], [])

    def test_keeps_a_guid_that_looks_like_a_number(self):
        body = export_particles.parse(NESTED_YAML)["MonoBehaviour"]
        self.assertEqual(body["m_Mesh"]["guid"], "0000000000000000e000000000000000")


class ScalarRangeTest(unittest.TestCase):
    def test_two_constants_become_a_ratio_of_the_larger_one(self):
        node = {"scalar": 2.0, "minScalar": 0.5, "minMaxState": export_particles.TWO_CONSTANTS}
        legacy = export_particles.single_scalar_range(node)
        self.assertEqual(legacy["scalar"], 2.0)
        self.assertEqual(legacy["minCurve"], export_particles.flat_curve(0.25))

    def test_two_constants_with_an_empty_upper_end_keep_the_lower_one(self):
        node = {"scalar": 0, "minScalar": -3.0, "minMaxState": export_particles.TWO_CONSTANTS}
        self.assertEqual(export_particles.single_scalar_range(node)["scalar"], -3.0)


class PlacementTest(unittest.TestCase):
    def test_child_offset_follows_the_parent_turn_and_scale_but_not_the_root_position(self):
        chain = [transform((9, 9, 9), HALF_TURN_AROUND_Y, 2.0), transform((1, 2, 3), NO_TURN, 0.5)]
        position, _, scale = export_particles.placement(chain)
        self.assertEqual([round(value, 6) for value in position], [-2.0, 4.0, -6.0])
        self.assertEqual(scale, 1.0)


class HeroEffectTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.wires = json.loads((REPO / "data/unit_vfx.json").read_text())
        cls.effects = json.loads((REPO / "data/fx_presets.json").read_text())

    def test_dragons_with_an_exported_jaw_muzzle_breathe_from_the_jaw(self):
        for unit in ("UNIT_KALTENZAHN", "UNIT_STONEJAW", "UNIT_GREATDRAGON", "UNIT_HIVERNAL"):
            with self.subTest(unit=unit):
                self.assertEqual(self.wires[unit]["vfx_type"], 2)
                for tier in self.wires[unit]["tiers"].values():
                    self.assertEqual(tier["muzzle_anchor"]["bone"], "HighDragon_Jaw")

    def test_heroes_play_the_effect_that_carries_their_name(self):
        self.assertEqual(self.wires["UNIT_ICEGIANT"]["ability"], "fx_icegiant_pre")
        self.assertEqual(self.wires["UNIT_VAEA"]["ability"], "fx_vaea_pre")

    def test_no_effect_is_a_stand_in_for_another(self):
        self.assertEqual(self.effects["aliases"], {})


if __name__ == "__main__":
    unittest.main()
