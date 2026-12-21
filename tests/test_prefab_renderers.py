from __future__ import annotations

from pathlib import Path
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "client-additional-data" / "anim_tools"))

import prefab_renderers
import prefab_scaffold
from prefab_renderers import PrefabRenderer, RendererSkin
from prefab_scaffold import PrefabNode


KNIGHT = "mnt_sw_greywardenknight_t1"
RIDER, RIDER_VERTICES = "hm_tw_greywardenwarrior_t1_mesh", 1674
HORSE, HORSE_VERTICES = "c_anderfelcourser_t1_mesh", 1030
LELIANA_T1, LELIANA_T3 = "hf_bw_advisorleliana_t1", "hf_bw_advisorleliana_t3"
NOBLE_NUG = "c_nugnoble_t1"


class Cab:
    def __init__(self) -> None:
        self.nodes: dict[int, PrefabNode] = {}
        self.renderers: list[PrefabRenderer] = []

    def add(self, name: str, parent: int = prefab_scaffold.NO_PARENT) -> int:
        pid = len(self.nodes) + 1
        self.nodes[pid] = PrefabNode(name=name, scale=1.0, y=0.0, parent=parent, children=[])
        if parent != prefab_scaffold.NO_PARENT:
            self.nodes[parent].children.append(pid)
        return pid

    def unit_prefab(self, base: str) -> int:
        return self.add(f"{base}_fbx", self.add(f"unit.{base}_pre"))

    def renderer(self, parent: int, mesh: str, vertices: int, textured: bool = True) -> None:
        self.renderers.append(PrefabRenderer(self.add(mesh, parent), mesh, textured, vertices))

    def drawn(self, base: str) -> list[str]:
        return [renderer.mesh for renderer in prefab_renderers.drawn_renderers(self.nodes, self.renderers, base)]


def mounted_knight() -> Cab:
    cab = Cab()
    raw_fbx = cab.add(f"{KNIGHT}_fbx")
    cab.renderer(raw_fbx, HORSE, HORSE_VERTICES)
    cab.renderer(raw_fbx, RIDER, RIDER_VERTICES)
    prefab = cab.unit_prefab(KNIGHT)
    cab.renderer(prefab, HORSE, HORSE_VERTICES)
    cab.renderer(prefab, RIDER, RIDER_VERTICES)
    return cab


def translation(x: float, y: float, z: float) -> dict[str, float]:
    bind = {f"e{row}{column}": float(row == column) for row in range(4) for column in range(4)}
    bind.update(e03=x, e13=y, e23=z)
    return bind


class DrawnRenderersTest(unittest.TestCase):
    def test_a_mounted_unit_bakes_its_rider_and_its_horse_once_each(self) -> None:
        cab = mounted_knight()
        prefab_nodes = set(prefab_scaffold.subtree(cab.nodes, prefab_scaffold.unit_prefab_root(cab.nodes, KNIGHT)))

        drawn = prefab_renderers.drawn_renderers(cab.nodes, cab.renderers, KNIGHT)

        self.assertEqual([renderer.mesh for renderer in drawn], [RIDER, HORSE])
        self.assertTrue(all(renderer.node in prefab_nodes for renderer in drawn))

    def test_a_cab_holding_another_tiers_prefab_bakes_only_its_own_mesh(self) -> None:
        cab = Cab()
        cab.renderer(cab.unit_prefab(LELIANA_T3), f"{LELIANA_T3}_mesh", 2338)
        cab.renderer(cab.unit_prefab(LELIANA_T1), f"{LELIANA_T1}_mesh", 1501)

        self.assertEqual(cab.drawn(LELIANA_T1), [f"{LELIANA_T1}_mesh"])

    def test_an_untextured_leftover_renderer_in_the_prefab_is_skipped(self) -> None:
        cab = Cab()
        prefab = cab.unit_prefab(NOBLE_NUG)
        cab.renderer(prefab, "c_spikenug_t1", 2000, textured=False)
        cab.renderer(prefab, "c_noblenug_t1", 900)

        self.assertEqual(cab.drawn(NOBLE_NUG), ["c_noblenug_t1"])

    def test_without_its_own_prefab_root_the_largest_textured_mesh_stands_in(self) -> None:
        cab = Cab()
        raw_fbx = cab.add(f"{KNIGHT}_fbx")
        cab.renderer(raw_fbx, HORSE, HORSE_VERTICES)
        cab.renderer(raw_fbx, RIDER, RIDER_VERTICES)
        cab.renderer(raw_fbx, "untextured_hull", 5000, textured=False)

        self.assertEqual(cab.drawn(KNIGHT), [RIDER])

    def test_a_cab_without_readable_renderers_draws_nothing(self) -> None:
        self.assertEqual(Cab().drawn(KNIGHT), [])


class MergedSkinTest(unittest.TestCase):
    def test_rider_and_horse_bones_join_one_skin_and_each_mesh_maps_onto_it(self) -> None:
        rider = RendererSkin(RIDER, [11, 12], [translation(0, 1, 0), translation(0, 2, 0)])
        horse = RendererSkin(HORSE, [21, 22, 23], [translation(1, 0, 0), translation(2, 0, 0), translation(3, 0, 0)])

        joints, inverse_binds, joint_maps = prefab_renderers.merged_skin([rider, horse])

        self.assertEqual(joints, [11, 12, 21, 22, 23])
        self.assertEqual(joint_maps, [[0, 1], [2, 3, 4]])
        self.assertEqual(len(inverse_binds), len(joints))

    def test_a_bone_two_renderers_bind_alike_becomes_one_joint(self) -> None:
        cloak = RendererSkin("cloak", [11, 12], [translation(0, 1, 0), translation(0, 2, 0)])
        body = RendererSkin("body", [12, 13], [translation(0, 2, 0), translation(0, 3, 0)])

        joints, _, joint_maps = prefab_renderers.merged_skin([cloak, body])

        self.assertEqual(joints, [11, 12, 13])
        self.assertEqual(joint_maps, [[0, 1], [1, 2]])

    def test_a_bone_two_renderers_bind_differently_is_refused(self) -> None:
        cloak = RendererSkin("cloak", [11], [translation(0, 1, 0)])
        body = RendererSkin("body", [11], [translation(0, 1.5, 0)])

        with self.assertRaises(ValueError):
            prefab_renderers.merged_skin([cloak, body])

    def test_a_renderer_with_more_bones_than_binds_is_refused(self) -> None:
        with self.assertRaises(ValueError):
            prefab_renderers.merged_skin([RendererSkin(RIDER, [11, 12], [translation(0, 1, 0)])])

    def test_unity_binds_turn_into_mirrored_column_major_gltf_matrices(self) -> None:
        columns = prefab_renderers.inverse_bind_columns(translation(1, 2, 3))

        self.assertEqual(columns[12:15], (-1.0, 2.0, 3.0))
        self.assertEqual(columns[0:4], (1.0, 0.0, 0.0, 0.0))


if __name__ == "__main__":
    unittest.main()
