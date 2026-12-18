from __future__ import annotations

from pathlib import Path
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import validate_hero_rarity


CATALOG = {
    "UNIT_GRUNT": {"id": "UNIT_GRUNT", "name": "Hurlock Grunt", "rarity": "Common"},
    "UNIT_YOUNG": {"id": "UNIT_YOUNG", "name": "Young Flemeth", "rarity": "Legendary"},
    "UNIT_GODDESS": {"id": "UNIT_GODDESS", "name": "Asha'Bellanar", "rarity": "Legendary"},
    "UNIT_WISP": {"id": "UNIT_WISP", "name": "Legendary Red Wisp", "rarity": "Legendary"},
    "UNIT_BANNER": {"id": "UNIT_BANNER", "name": "Templar Banner", "rarity": "Mythic"},
}


def row(uid, rarity, character=None):
    entry = {"id": uid, "rarity": rarity, "reason": "Because."}
    if character:
        entry["character"] = character
    return entry


def table(*replacements, cap=1):
    rows = {
        "UNIT_GRUNT": row("UNIT_GRUNT", "Common"),
        "UNIT_YOUNG": row("UNIT_YOUNG", "Epic", "Flemeth"),
        "UNIT_GODDESS": row("UNIT_GODDESS", "Legendary", "Flemeth"),
        "UNIT_WISP": row("UNIT_WISP", "Legendary"),
        "UNIT_BANNER": row("UNIT_BANNER", "Mythic"),
    }
    for replacement in replacements:
        rows[replacement["id"]] = replacement
    return {"version": 1, "legendary_cap": cap, "heroes": list(rows.values())}


def problems(proposed):
    return validate_hero_rarity.problems(proposed, CATALOG)


class HeroRarityTable(unittest.TestCase):
    def test_a_sound_table_has_no_problems(self):
        self.assertEqual(problems(table()), [])

    def test_the_shipped_table_is_sound(self):
        shipped = validate_hero_rarity.json.loads(validate_hero_rarity.TABLE.read_text(encoding="utf-8"))
        self.assertEqual(validate_hero_rarity.problems(shipped, validate_hero_rarity.catalog_heroes()), [])

    def test_the_shipped_catalog_carries_the_table(self):
        shipped = validate_hero_rarity.json.loads(validate_hero_rarity.TABLE.read_text(encoding="utf-8"))
        self.assertEqual(validate_hero_rarity.unapplied(shipped, validate_hero_rarity.catalog_heroes()), [])
        stale = validate_hero_rarity.unapplied(table(), CATALOG)
        self.assertEqual(stale, ["UNIT_YOUNG: the catalog ships Legendary, the table says Epic"])

    def test_the_shipped_catalog_remembers_the_rarity_a_hero_was_drawn_at(self):
        heroes = validate_hero_rarity.catalog_heroes()
        self.assertEqual(heroes["UNIT_SISTERNIGHTINGALE"]["rarity"], "Rare")
        self.assertEqual(heroes["UNIT_SISTERNIGHTINGALE"]["original_rarity"], "Legendary")
        self.assertEqual(heroes["UNIT_VEILWARDEN"]["original_rarity"], heroes["UNIT_VEILWARDEN"]["rarity"])
        self.assertEqual([uid for uid, hero in heroes.items() if "original_rarity" not in hero], [])

    def test_no_reward_from_play_hands_out_a_legendary(self):
        self.assertEqual(validate_hero_rarity.shipped_play_reward_problems(validate_hero_rarity.catalog_heroes()), [])
        nexus = [{"difficulties": [{"id": "Hard_Map", "nodes": [{"step": 2, "reward_rarity": [1, 4]}]}]}]
        pvp = {
            "events": {
                "catalog": [
                    {
                        "rank_rewards": [
                            {
                                "prizes": [
                                    {"kind": "unit", "id": "UNIT_GODDESS"},
                                    {"kind": "unit", "id": "UNIT_GRUNT"},
                                    {"kind": "voucher", "id": "bloodstone"},
                                    {"kind": "voucher", "id": "iron"},
                                ]
                            }
                        ]
                    }
                ]
            }
        }
        self.assertEqual(
            validate_hero_rarity.play_reward_problems(nexus, pvp, CATALOG),
            [
                "Hard_Map step 2: the Nexus rolls rarity 4, and no hero below Legendary is shown at it",
                "UNIT_GODDESS: a PvP prize hands out a Legendary hero",
                "a PvP prize hands out a bloodstone voucher",
            ],
        )

    def test_a_faction_event_rolls_only_rarities_its_faction_has_a_hero_at(self):
        catalog = {
            "UNIT_RED": {"id": "UNIT_RED", "name": "Red Grunt", "rarity": "Common", "faction": "Red"},
            "UNIT_DUAL": {"id": "UNIT_DUAL", "name": "Dual Archer", "rarity": "Uncommon", "faction": "White/Red"},
            "UNIT_BLUE": {"id": "UNIT_BLUE", "name": "Blue Mage", "rarity": "Rare", "faction": "Blue"},
        }
        nodes = [{"step": 1, "reward_rarity": [1, 2, 3]}]
        nexus = [
            {"id": "RedDaily", "reward_faction": "Red", "difficulties": [{"id": "Easy_Red", "nodes": nodes}]},
            {"id": "AnyDaily", "difficulties": [{"id": "Easy_Any", "nodes": nodes}]},
            {"id": "OddDaily", "reward_faction": "Purple", "difficulties": [{"id": "Easy_Odd", "nodes": nodes}]},
        ]
        self.assertEqual(
            validate_hero_rarity.play_reward_problems(nexus, {"events": {}}, catalog),
            [
                "Easy_Red step 1: the Nexus rolls rarity 3, and no Red hero below Legendary is shown at it",
                "OddDaily: the Nexus rewards heroes of an unknown faction Purple",
            ],
        )

    def test_a_wisp_event_rolls_wisps_up_to_legendary(self):
        catalog = {
            "UNIT_WISP_A": {"id": "UNIT_WISP_A", "name": "Wisp", "rarity": "Legendary", "groups": ["Wisp"]},
            "UNIT_GRUNT": {"id": "UNIT_GRUNT", "name": "Grunt", "rarity": "Common", "faction": "Red"},
        }
        nodes = [{"step": 1, "reward_rarity": [1, 5]}]
        nexus = [
            {"id": "WispDaily", "reward_pool": "wisps", "difficulties": [{"id": "Hard_Wisp", "nodes": nodes}]},
            {"id": "OddPool", "reward_pool": "nugs", "difficulties": [{"id": "Hard_Nug", "nodes": nodes}]},
            {
                "id": "Mixed",
                "reward_pool": "wisps",
                "reward_faction": "Red",
                "difficulties": [{"id": "Hard_Mixed", "nodes": nodes}],
            },
        ]
        self.assertEqual(
            validate_hero_rarity.play_reward_problems(nexus, {"events": {}}, catalog),
            [
                "Hard_Wisp step 1: the Nexus rolls rarity 1, and no Wisp hero is shown at it",
                "OddPool: the Nexus rewards from an unknown pool nugs",
                "Mixed: the Nexus rewards both the Red faction and the wisps pool",
            ],
        )

    def test_a_hero_pool_event_rolls_its_own_obtainable_heroes_and_the_default_pool_skips_them(self):
        catalog = {
            "UNIT_COW": {"id": "UNIT_COW", "name": "Cow", "rarity": "Legendary", "reward_pool": "cows", "obtainable": True},
            "UNIT_CALF": {"id": "UNIT_CALF", "name": "Calf", "rarity": "Common", "reward_pool": "cows", "obtainable": True},
            "UNIT_BULL": {"id": "UNIT_BULL", "name": "Bull", "rarity": "Epic", "reward_pool": "cows", "obtainable": False},
            "UNIT_GRUNT": {"id": "UNIT_GRUNT", "name": "Grunt", "rarity": "Rare"},
        }
        nodes = [{"step": 1, "reward_rarity": [1, 4, 5]}]
        nexus = [
            {"id": "CowLevel", "reward_pool": "cows", "difficulties": [{"id": "Hard_Cow", "nodes": nodes}]},
            {"id": "AnyDaily", "difficulties": [{"id": "Easy_Any", "nodes": nodes}]},
        ]
        self.assertEqual(
            validate_hero_rarity.play_reward_problems(nexus, {"events": {}}, catalog),
            [
                "Hard_Cow step 1: the Nexus rolls rarity 4, and no obtainable cows hero is shown at it",
                "Easy_Any step 1: the Nexus rolls rarity 1, and no hero below Legendary is shown at it",
                "Easy_Any step 1: the Nexus rolls rarity 4, and no hero below Legendary is shown at it",
                "Easy_Any step 1: the Nexus rolls rarity 5, and no hero below Legendary is shown at it",
            ],
        )

    def test_an_event_with_its_own_list_rolls_only_rarities_a_listed_hero_is_shown_at(self):
        catalog = {
            "UNIT_GOAT": {"id": "UNIT_GOAT", "name": "Goat", "rarity": "Common", "obtainable": True},
            "UNIT_GOAT_L": {"id": "UNIT_GOAT_L", "name": "Legendary Goat", "rarity": "Legendary", "obtainable": True},
            "UNIT_LOST": {"id": "UNIT_LOST", "name": "Lost", "rarity": "Rare", "obtainable": False},
            "UNIT_MYTH": {"id": "UNIT_MYTH", "name": "Myth", "rarity": "Mythic", "obtainable": True},
        }
        nodes = [{"step": 1, "reward_rarity": [1, 3, 5]}]
        nexus = [
            {
                "id": "Plane",
                "reward_heroes": ["UNIT_GOAT", "UNIT_GOAT_L", "UNIT_LOST", "UNIT_MYTH", "UNIT_GHOST", "UNIT_GOAT"],
                "difficulties": [{"id": "Hard_Plane", "nodes": nodes}],
            },
            {
                "id": "Mixed",
                "reward_heroes": ["UNIT_GOAT"],
                "reward_faction": "Red",
                "difficulties": [{"id": "Hard_Mixed", "nodes": nodes}],
            },
        ]
        self.assertEqual(
            validate_hero_rarity.play_reward_problems(nexus, {"events": {}}, catalog),
            [
                "Plane: the Nexus lists UNIT_GOAT 2 times",
                "Plane: the Nexus lists UNIT_LOST, which is no hero the game hands out",
                "Plane: the Nexus lists UNIT_MYTH, which is no hero the game hands out",
                "Plane: the Nexus lists UNIT_GHOST, which is no hero the game hands out",
                "Hard_Plane step 1: the Nexus rolls rarity 3, and no hero on its own list is shown at it",
                "Mixed: the Nexus rewards both its own hero list and a faction or pool",
            ],
        )

    def test_the_nexus_rolls_the_rarity_a_hero_is_shown_at_but_never_hands_out_a_legendary(self):
        nexus = [{"difficulties": [{"id": "Easy_Map", "nodes": [{"step": 1, "reward_rarity": [1, 5]}]}]}]
        no_events = {"events": {}}
        self.assertEqual(
            validate_hero_rarity.play_reward_problems(nexus, no_events, CATALOG),
            ["Easy_Map step 1: the Nexus rolls rarity 5, and no hero below Legendary is shown at it"],
        )
        drawn_legendary = {
            "id": "UNIT_SPY",
            "name": "Sister Nightingale",
            "rarity": "Rare",
            "original_rarity": "Legendary",
        }
        self.assertEqual(
            validate_hero_rarity.play_reward_problems(nexus, no_events, dict(CATALOG, UNIT_SPY=drawn_legendary)), []
        )

    def test_every_hero_needs_exactly_one_row(self):
        missing = table()
        missing["heroes"] = [entry for entry in missing["heroes"] if entry["id"] != "UNIT_GRUNT"]
        self.assertIn("UNIT_GRUNT: no row", problems(missing))
        doubled = table()
        doubled["heroes"].append(row("UNIT_GRUNT", "Common"))
        self.assertIn("UNIT_GRUNT: 2 rows", problems(doubled))
        stray = table()
        stray["heroes"].append(row("UNIT_NOBODY", "Common"))
        self.assertIn("UNIT_NOBODY: not a hero in the catalog", problems(stray))

    def test_legendary_is_capped_and_rarity_named_units_do_not_count(self):
        self.assertEqual(problems(table(cap=1)), [])
        over = problems(table(row("UNIT_GRUNT", "Legendary"), cap=1))
        self.assertIn("2 Legendary heroes, cap is 1", over)

    def test_a_character_holds_one_legendary_form(self):
        both = problems(table(row("UNIT_YOUNG", "Legendary", "Flemeth"), cap=5))
        self.assertIn("Flemeth: 2 Legendary forms, want at most one", both)

    def test_a_character_key_must_join_at_least_two_forms(self):
        lone = problems(table(row("UNIT_YOUNG", "Epic")))
        self.assertIn("Flemeth: a character key needs at least 2 forms", lone)

    def test_a_unit_named_for_a_tier_keeps_it(self):
        renamed = problems(table(row("UNIT_WISP", "Rare")))
        self.assertIn("UNIT_WISP: named Legendary but proposed Rare", renamed)

    def test_mythic_is_only_for_heroes_born_mythic(self):
        self.assertIn("UNIT_GRUNT: Mythic is only for heroes born Mythic", problems(table(row("UNIT_GRUNT", "Mythic"))))
        self.assertIn("UNIT_BANNER: Mythic is only for heroes born Mythic", problems(table(row("UNIT_BANNER", "Epic"))))

    def test_a_row_needs_a_known_rarity_and_a_reason(self):
        self.assertIn("UNIT_GRUNT: unknown rarity 'Godlike'", problems(table(row("UNIT_GRUNT", "Godlike"))))
        silent = row("UNIT_GRUNT", "Common")
        silent["reason"] = " "
        self.assertIn("UNIT_GRUNT: no reason", problems(table(silent)))


if __name__ == "__main__":
    unittest.main()
