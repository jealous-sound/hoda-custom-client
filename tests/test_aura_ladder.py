from __future__ import annotations

import json
from pathlib import Path
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import aura_ladder


RULES = [
    {"rarity": "Common", "max": 1},
    {"rarity": "Rare", "min": 1, "max": 2},
    {"rarity": "Epic", "min": 2, "max": 3},
    {"rarity": "Legendary", "stars": 1, "min": 3},
    {"rarity": "Legendary", "stars": 3, "min": 5},
]


def hero(uid, shown, text, stars=0, **extra):
    row = {
        "id": uid,
        "name": uid.title(),
        "rarity": shown,
        "original_rarity": shown,
        "stars": stars,
        "groups": ["Human"],
        "obtainable": True,
        "equipped_rune": "aura_old",
        "equipped_rune_text": text,
    }
    row.update(extra)
    return row


def aura(*green, red=(), orange=()):
    parts = [f"<color=green>{' '.join(green)}</color>"] if green else []
    parts += [f"<color=red>{' '.join(red)}</color>"] if red else []
    parts += [f"<color=orange>{' '.join(orange)}</color>"] if orange else []
    return " ".join(parts)


class AuraLines(unittest.TestCase):
    def test_green_and_red_sentences_are_aura_lines_and_orange_targeting_is_not(self):
        text = aura("+50% Health for Elves.", "Gains power when hit.", red=["-25% curse resist."],
                    orange=["More likely to attack the back row."])
        self.assertEqual(aura_ladder.aura_lines(text),
                         ["+50% Health for Elves", "Gains power when hit", "-25% curse resist"])

    def test_versus_does_not_end_a_line(self):
        self.assertEqual(len(aura_ladder.aura_lines(aura("+50% Damage Resist Vs. Grey Wardens.", "Immune to stun."))), 2)

    def test_an_untagged_aura_is_read_as_green(self):
        self.assertEqual(aura_ladder.aura_lines("+15% ally stun resistance."), ["+15% ally stun resistance"])


class AuraRules(unittest.TestCase):
    def test_a_rarity_bounds_its_line_count(self):
        self.assertIsNone(aura_ladder.rule_problem(hero("UNIT_A", "Rare", aura("One.", "Two.")), RULES))
        self.assertEqual(
            aura_ladder.rule_problem(hero("UNIT_A", "Rare", aura("One.", "Two.", red=["Three."])), RULES),
            "UNIT_A: 3 aura lines, Rare 0-star allows 1-2",
        )
        self.assertEqual(
            aura_ladder.rule_problem(hero("UNIT_B", "Epic", aura("One.")), RULES),
            "UNIT_B: 1 aura lines, Epic 0-star allows 2-3",
        )
        self.assertIsNone(aura_ladder.rule_problem(hero("UNIT_C", "Common", ""), RULES))

    def test_legendary_minimums_rise_with_stars_and_have_no_ceiling(self):
        five = aura("One.", "Two.", "Three.", "Four.", "Five.", "Six.")
        self.assertIsNone(aura_ladder.rule_problem(hero("UNIT_L", "Legendary", five, stars=3), RULES))
        self.assertEqual(
            aura_ladder.rule_problem(hero("UNIT_L", "Legendary", aura("One.", "Two.", "Three."), stars=3), RULES),
            "UNIT_L: 3 aura lines, Legendary 3-star allows at least 5",
        )
        self.assertIsNone(aura_ladder.rule_problem(hero("UNIT_L", "Legendary", aura("One.", "Two.", "Three."), stars=1),
                                                   RULES))

    def test_the_card_rarity_decides_not_the_played_one(self):
        row = hero("UNIT_D", "Legendary", aura("One.", "Two.", "Three."), stars=1, rarity="Rare")
        self.assertIsNone(aura_ladder.rule_problem(row, RULES))

    def test_an_unlisted_rarity_is_reported(self):
        self.assertEqual(aura_ladder.rule_problem(hero("UNIT_E", "Uncommon", ""), RULES),
                         "UNIT_E: no aura rule for Uncommon 0-star")

    def test_wisps_banners_mythics_and_unobtainable_heroes_are_not_ranked(self):
        self.assertTrue(aura_ladder.ranked(hero("UNIT_A", "Rare", "")))
        self.assertFalse(aura_ladder.ranked(hero("UNIT_W", "Legendary", "", groups=["Wisp"])))
        self.assertFalse(aura_ladder.ranked(hero("UNIT_B", "Rare", "", name="Templar Banner")))
        self.assertFalse(aura_ladder.ranked(hero("UNIT_M", "Mythic", "")))
        self.assertFalse(aura_ladder.ranked(hero("UNIT_U", "Rare", "", obtainable=False)))


class AuraTable(unittest.TestCase):
    ENGLISH = {"HODA_AURA_LADDER_A": aura("+50% Health for Humans.", "Gains power when hit.")}
    TABLE_HERO = {"id": "UNIT_A", "aura": "aura_ladder_a", "added": [{"line": "Gains power when hit.", "from": "UNIT_X"}],
                  "dropped": ["Immune to stun."]}

    def test_apply_gives_a_listed_hero_its_new_key_and_english_text(self):
        rows = [hero("UNIT_A", "Rare", aura("Old.")), hero("UNIT_Z", "Rare", aura("Kept."))]
        applied = aura_ladder.apply(rows, [self.TABLE_HERO], self.ENGLISH)
        self.assertEqual(applied[0]["equipped_rune"], "aura_ladder_a")
        self.assertEqual(applied[0]["equipped_rune_text"], self.ENGLISH["HODA_AURA_LADDER_A"])
        self.assertIs(applied[1], rows[1])

    def test_apply_refuses_a_key_without_english_text(self):
        with self.assertRaises(SystemExit):
            aura_ladder.apply([hero("UNIT_A", "Rare", "")], [self.TABLE_HERO], {})

    def test_added_lines_must_be_in_the_text_and_dropped_lines_out_of_it(self):
        self.assertEqual(aura_ladder.line_problems(self.TABLE_HERO, self.ENGLISH["HODA_AURA_LADDER_A"]), [])
        self.assertEqual(
            aura_ladder.line_problems(self.TABLE_HERO, aura("+50% Health for Humans.", "Immune to stun.")),
            [
                "UNIT_A: added line missing from its text: Gains power when hit.",
                "UNIT_A: dropped line still in its text: Immune to stun.",
            ],
        )

    def test_a_custom_hero_must_wear_the_aura_the_table_lists(self):
        text = self.ENGLISH["HODA_AURA_LADDER_A"]
        table = {"rules": RULES, "heroes": [self.TABLE_HERO]}
        self.assertEqual(aura_ladder.problems([hero("UNIT_A", "Rare", text)], table, self.ENGLISH),
                         ["UNIT_A: wears aura_old, not aura_ladder_a"])
        self.assertEqual(
            aura_ladder.problems([hero("UNIT_A", "Rare", text, equipped_rune="aura_ladder_a")], table, self.ENGLISH), [])

    def test_the_shipped_catalog_keeps_to_the_shipped_table(self):
        table = aura_ladder.load_table()
        english = aura_ladder.project_texts(aura_ladder.ENGLISH_HERO_TEXT)
        catalog = json.loads(aura_ladder.CATALOG.read_text(encoding="utf-8"))["characters"]
        custom = json.loads(aura_ladder.CUSTOM_HEROES.read_text(encoding="utf-8"))["characters"]
        self.assertEqual(aura_ladder.apply(catalog, table["heroes"], english), catalog)
        self.assertEqual(aura_ladder.problems(catalog + custom, table, english), [])


if __name__ == "__main__":
    unittest.main()
