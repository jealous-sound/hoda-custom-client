from __future__ import annotations

import json
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import build_gauntlet_scenes
import map_prefab

GAUNTLETS = json.loads((ROOT / "data/gauntlets.json").read_text(encoding="utf-8"))
ROSTERS = json.loads((ROOT / "data/gauntlet_rosters.json").read_text(encoding="utf-8"))["campaigns"]
STORE = json.loads((ROOT / "data/store_packs.json").read_text(encoding="utf-8"))
SCENES = {
    scene["prefab"]: scene
    for scene in json.loads(build_gauntlet_scenes.OUTPUT.read_text(encoding="utf-8"))["scenes"]
}
MAPS = GAUNTLETS["later_maps"] + GAUNTLETS["maps"]
NEWEST_FIRST = ["lonely_path", "metas_ii", "metas", "origins", "civil_war"]
ORIGINAL_NODE_COUNTS = {"origins": 15, "civil_war": 40, "lonely_path": 20, "metas_ii": 20, "metas": 30}
ORIGINAL_FULL_RUN_ENERGY = {"origins": 75, "civil_war": 200, "lonely_path": 200, "metas_ii": 400, "metas": 180}
UNSEEN_LEVELS = {("origins", 14), ("origins", 15), ("civil_war", 29), *(("lonely_path", step) for step in range(17, 21))}
SQUADS_REBUILT_FROM_LOOT = {("metas", step) for step in range(2, 31)}
RELEASED_CLIENT_NODE_GEAR = 8
NODE_ITEM_CAPACITY = 12
BLENDS = {map_prefab.OPAQUE, map_prefab.CUTOUT, map_prefab.ALPHA, map_prefab.ADDITIVE}
PRIZE_KINDS = {"unit", "gear", "tome", "voucher"}
RARITY_COUNT = 6
FIRST_CLEAR_XP = 100
RUNTIME_ID_CAPACITY = 32


def nodes():
    for gauntlet in MAPS:
        for node in gauntlet["nodes"]:
            yield gauntlet["id"], node


def world_x(scene, node):
    return scene["nodes"]["matrix"][0] * node["x"] + scene["nodes"]["matrix"][12]


class GauntletTest(unittest.TestCase):
    def test_every_map_keeps_the_original_length_and_energy(self) -> None:
        self.assertEqual([gauntlet["id"] for gauntlet in MAPS], NEWEST_FIRST)
        counts = {gauntlet["id"]: len(gauntlet["nodes"]) for gauntlet in MAPS}
        self.assertEqual(counts, ORIGINAL_NODE_COUNTS)
        default = GAUNTLETS["event"]["node_energy"]
        energy = {gauntlet["id"]: gauntlet.get("node_energy", default) for gauntlet in MAPS}
        self.assertEqual({name: count * energy[name] for name, count in counts.items()}, ORIGINAL_FULL_RUN_ENERGY)

    def test_released_clients_can_read_every_map_listed_for_them(self) -> None:
        for gauntlet in GAUNTLETS["maps"]:
            self.assertNotIn("node_energy", gauntlet)
            for node in gauntlet["nodes"]:
                with self.subTest(map=gauntlet["id"], step=node["step"]):
                    self.assertNotIn("runes", node)
                    self.assertTrue(0 < len(node["gear"]) <= RELEASED_CLIENT_NODE_GEAR)

    def test_steps_run_from_one_without_gaps(self) -> None:
        for gauntlet in MAPS:
            self.assertLess(len(gauntlet["id"]), RUNTIME_ID_CAPACITY)
            steps = [node["step"] for node in gauntlet["nodes"]]
            self.assertEqual(steps, list(range(1, len(steps) + 1)))

    def test_every_node_guarantees_a_hero_and_can_drop_an_item(self) -> None:
        for name, node in nodes():
            with self.subTest(map=name, step=node["step"]):
                self.assertTrue(node["heroes"])
                self.assertEqual(len(node["heroes"]), len(set(node["heroes"])))
                items = node["gear"] + node.get("runes", [])
                self.assertEqual(len(items), len(set(items)))
                self.assertTrue(0 < len(items) <= NODE_ITEM_CAPACITY)
                self.assertGreater(node["gold"], 0)
                self.assertGreater(node["xp"], 0)

    def test_rarity_weights_cover_every_step(self) -> None:
        self.assertEqual(len(GAUNTLETS["gear_rarity_weights"]), RARITY_COUNT)
        for gauntlet in MAPS:
            bands = gauntlet["hero_rarity_weights"]
            starts = [band["from_step"] for band in bands]
            self.assertEqual(starts[0], 1)
            self.assertEqual(starts, sorted(set(starts)))
            for band in bands:
                self.assertEqual(len(band["weights"]), RARITY_COUNT)
                self.assertGreater(sum(band["weights"]), 0)

    def test_first_clears_hold_known_prizes(self) -> None:
        rewarded = {name: [] for name in ORIGINAL_NODE_COUNTS}
        for name, node in nodes():
            clear = node.get("first_clear")
            self.assertEqual(node.get("first_clear_xp", 0), FIRST_CLEAR_XP if clear else 0)
            if not clear:
                continue
            rewarded[name].append(node["step"])
            self.assertTrue(clear["prizes"] or clear["gold"] or clear["gems"])
            for prize in clear["prizes"]:
                self.assertIn(prize["kind"], PRIZE_KINDS)
                self.assertGreater(prize["count"], 0)
        self.assertEqual(rewarded["origins"], [3, 6, 9, 12, 15])
        self.assertEqual(rewarded["civil_war"], [10, 15, 20, 25, 30, 35, 40])
        self.assertEqual(rewarded["lonely_path"], [4, 8, 12, 16, 20])
        self.assertEqual(rewarded["metas_ii"], [5, 10, 15, 18, 20])
        self.assertEqual(rewarded["metas"], [5, 10, 15, 20, 25, 30])

    def test_voucher_prizes_share_their_id_with_the_pack_they_open(self) -> None:
        packs = {pack["id"]: pack["name_key"] for pack in STORE["packs"]}
        for name, node in nodes():
            for prize in node.get("first_clear", {}).get("prizes", []):
                if prize["kind"] == "voucher":
                    with self.subTest(map=name, step=node["step"]):
                        self.assertEqual(packs[prize["id"]], f"{prize['id'].upper()}_PACK_NAME")

    def test_every_map_ends_in_a_hero(self) -> None:
        for gauntlet in MAPS:
            prizes = gauntlet["nodes"][-1]["first_clear"]["prizes"]
            self.assertEqual([prize["kind"] for prize in prizes], ["unit"])

    def test_every_node_has_a_squad_and_says_what_is_guessed(self) -> None:
        squads = {(campaign["campaign"], node["step"]): node for campaign in ROSTERS for node in campaign["nodes"]}
        self.assertEqual(set(squads), {(name, node["step"]) for name, node in nodes()})
        guessed = {key: node["authenticity"] for key, node in squads.items() if node["authenticity"] != "sourced"}
        self.assertEqual(
            guessed,
            dict.fromkeys(UNSEEN_LEVELS, "level_inferred") | dict.fromkeys(SQUADS_REBUILT_FROM_LOOT, "squad_inferred"),
        )
        for node in squads.values():
            self.assertTrue(any(node["roster"]))

    def test_rebuilt_squads_field_only_heroes_their_battle_drops(self) -> None:
        drops = {(name, node["step"]): set(node["heroes"]) for name, node in nodes()}
        for campaign in ROSTERS:
            for node in campaign["nodes"]:
                if node["authenticity"] == "squad_inferred":
                    with self.subTest(map=campaign["campaign"], step=node["step"]):
                        fielded = {unit["id"] for unit in node["roster"]}
                        self.assertEqual(len(node["roster"]), 5)
                        self.assertLessEqual(fielded, drops[campaign["campaign"], node["step"]])

    def test_every_map_has_a_scene_whose_doors_enclose_its_nodes(self) -> None:
        self.assertEqual({gauntlet["scene"] for gauntlet in MAPS}, set(SCENES))
        for gauntlet in MAPS:
            scene = SCENES[gauntlet["scene"]]
            doors = [layer for layer in scene["layers"] if layer["name"] == "door/plate"]
            self.assertEqual(len(doors), 2)
            edges = sorted(sum(layer["positions"][::3]) / 4 for layer in doors)
            for node in gauntlet["nodes"]:
                with self.subTest(map=gauntlet["id"], step=node["step"]):
                    x = world_x(scene, node)
                    self.assertTrue(edges[0] < x < edges[1])

    def test_scene_layers_are_well_formed(self) -> None:
        for scene in SCENES.values():
            for layer in scene["layers"]:
                with self.subTest(prefab=scene["prefab"], layer=layer["name"]):
                    vertices = len(layer["positions"]) // 3
                    self.assertEqual(len(layer["uvs"]), vertices * 2)
                    self.assertTrue(all(0 <= index < vertices for index in layer["indices"]))
                    self.assertIn(layer["blend"], BLENDS)


if __name__ == "__main__":
    unittest.main()
