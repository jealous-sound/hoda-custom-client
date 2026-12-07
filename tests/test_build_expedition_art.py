from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))

import build_expedition_art as art

LAYERS = (art.Layer('some_bundle', 'some_texture'),)
THREE_BY_TWO = (0, 0, 1536, 1024)
TWO_BY_ONE = (0, 0, 2048, 1024)


class ExpeditionArtTableTest(unittest.TestCase):
    def test_every_expedition_has_a_painting_and_every_painting_an_expedition(self):
        names = art.expedition_art_names(art.DEFAULT_EXPEDITIONS)
        self.assertEqual(art.table_problems(art.PAINTINGS, names), [])
        self.assertEqual(sorted(names + [art.BOARD]), sorted(art.PAINTINGS))

    def test_expedition_without_a_painting_is_reported(self):
        found = art.table_problems({}, ['lothering'])
        self.assertEqual(found, ['lothering: no painting is listed for this expedition'])

    def test_painting_without_an_expedition_is_reported(self):
        found = art.table_problems({'nowhere': art.Painting(LAYERS, THREE_BY_TWO)}, [])
        self.assertEqual(found, ['nowhere: no expedition draws this painting'])

    def test_board_backdrop_needs_no_expedition(self):
        self.assertEqual(art.table_problems({art.BOARD: art.Painting(LAYERS, THREE_BY_TWO)}, []), [])

    def test_cut_of_another_aspect_is_reported(self):
        found = art.table_problems({'lothering': art.Painting(LAYERS, TWO_BY_ONE)}, ['lothering'])
        self.assertEqual(len(found), 1)
        self.assertIn('would be stretched', found[0])


class MapPanelTest(unittest.TestCase):
    def test_each_cut_stays_inside_one_panel_of_the_map_painting(self):
        self.assertEqual(art.first_panel(256), (256, 0, 1792, 1024))
        self.assertEqual(art.second_panel(512), (512, 1024, 2048, 2048))
        self.assertEqual(art.first_panel(256, art.SMALL_MAP_PANEL), (256, 0, 1024, 512))

    def test_no_listed_cut_leaves_its_map_painting(self):
        for name, painting in art.PAINTINGS.items():
            left, top, right, bottom = painting.box
            panel = bottom - top
            self.assertIn(panel, (art.MAP_PANEL, art.SMALL_MAP_PANEL), name)
            self.assertEqual(top % panel, 0, name)
            self.assertGreaterEqual(left, 0, name)
            self.assertLessEqual(right, panel * 2, name)

    def test_first_campaign_map_painting_lives_in_the_shared_bundle(self):
        self.assertEqual(art.campaign_map(1), (art.Layer(art.FIRST_MAP_BUNDLE, 'pve_midground_01'),))
        self.assertEqual(art.campaign_map(5), (art.Layer('map_placeholder5_pre', 'pve_midground_05'),))


if __name__ == '__main__':
    unittest.main()
