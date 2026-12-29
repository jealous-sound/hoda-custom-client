from __future__ import annotations

from pathlib import Path
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import build_ability_recipes


def primary_attack(text, mechanics):
    ability = {"key": "key_without_numbers", "text": text, "target": "All", "mechanics": ["ATTACK", *mechanics]}
    return build_ability_recipes._generic_recipe({"ability": ability})["steps"][0]["attack"]


class PercentageReachTest(unittest.TestCase):
    def test_each_effect_keeps_its_own_chance(self):
        attack = primary_attack("Attacks all enemies with a 50% chance to slow and 25% chance to stun.", ["STUN", "SLOW"])
        self.assertEqual((attack["slow_pct"], attack["stun_pct"]), (50, 25))

    def test_a_drain_does_not_take_the_chance_of_the_effect_before_it(self):
        attack = primary_attack("Attacks all enemies with a 50% chance to stun and 30% chance to drain Power.",
                                ["STUN", "POWER_DRAIN"])
        self.assertEqual((attack["stun_pct"], attack["drain_chance"]), (50, 30))

    def test_effects_sharing_one_chance_all_take_it(self):
        attack = primary_attack("Attacks all enemies with a 75% chance to stun and slow.", ["STUN", "SLOW"])
        self.assertEqual((attack["stun_pct"], attack["slow_pct"]), (75, 75))


if __name__ == "__main__":
    unittest.main()
