import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'tools'))
import build_store_catalog as store

HERO_RARITIES = {'UNIT_EPIC': 'Epic'}


def gear_pack(bullets, rarity=(2, 3), weights=None):
    return store.gear('pack', 'JOURNEYMAN_GEAR', 1, store.GOLD, store.GOLD, [], 2, rarity, bullets,
                      rarity_weights=weights)


class PackPromisesTest(unittest.TestCase):
    def test_every_pack_can_drop_what_its_bullets_promise(self):
        rarities = {row['id']: row['rarity'] for row in
                    store.json.loads(store.CHARACTERS.read_text(encoding='utf-8'))['characters']}
        for pack in store.build()['packs']:
            self.assertEqual(store.promise_errors(pack, rarities), [], pack['id'])

    def test_a_chance_above_the_range_is_an_error(self):
        self.assertTrue(store.promise_errors(gear_pack([store.bullet(store.CHANCE_AT, 4)]), HERO_RARITIES))
        self.assertFalse(store.promise_errors(gear_pack([store.bullet(store.CHANCE_AT, 3)]), HERO_RARITIES))

    def test_a_fixed_hero_counts_as_a_drop(self):
        pack = {'id': 'fixed', 'kind': 'hero', 'weights': {'Common': 10000, 'Epic': 0}, 'fixed_heroes': ['UNIT_EPIC'],
                'bullets': [store.bullet(store.CHANCE_AT, 4)]}
        self.assertFalse(store.promise_errors(pack, HERO_RARITIES))
        self.assertTrue(store.promise_errors({**pack, 'fixed_heroes': []}, HERO_RARITIES))

    def test_gear_weights_span_the_named_range_and_total_every_drop(self):
        self.assertFalse(store.gear_weight_errors(gear_pack([], (3, 4), {'3': 9000, '4': 1000})))
        self.assertTrue(store.gear_weight_errors(gear_pack([], (3, 4), {'3': 9000, '4': 900})))
        self.assertTrue(store.gear_weight_errors(gear_pack([], (3, 5), {'3': 9000, '4': 1000})))


if __name__ == '__main__':
    unittest.main()
