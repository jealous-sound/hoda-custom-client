from __future__ import annotations

import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "client-additional-data" / "anim_tools"))

import donor_bake


FAMILY = "dm_dw_hero"
DUAL_WIELD_TAKES = ["dw_ready_ani", "dw_attack01_ani", "dw_scattershot_ani"]
SHIELD_TAKES = ["sw_ready_ani", "sw_attack01_ani", "sw_shieldBash_ani"]
MAGE_TAKES = ["mw_ready06_ani", "FireMage_Fireball", "mw_cheer_ani"]
EMBEDDED_ROLES = ["idle", "attack"]


def tier_base(tier: int) -> str:
    return f"{FAMILY}_t{tier}"


class FamilyTakeBaseTest(unittest.TestCase):
    def setUp(self) -> None:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        char_pack = Path(temporary.name)
        self.family = char_pack / FAMILY
        self.family.mkdir()
        patcher = mock.patch.object(donor_bake, "CHAR_PACK", str(char_pack))
        patcher.start()
        self.addCleanup(patcher.stop)

    def write_takes(self, tier: int, manifest: dict) -> None:
        (self.family / f"{tier_base(tier)}_fbx_takes.json").write_text(json.dumps(manifest))

    def test_every_tier_plays_the_tier_one_takes(self) -> None:
        self.write_takes(1, {"animation_stacks": DUAL_WIELD_TAKES})
        self.write_takes(3, {"animation_stacks": SHIELD_TAKES})
        self.write_takes(4, {"animation_stacks": MAGE_TAKES})
        for tier in (1, 2, 3, 4):
            take_base = donor_bake.family_take_base(FAMILY, tier_base(tier))
            self.assertEqual(take_base, tier_base(1))
            self.assertEqual(list(donor_bake.sidecar_clips(FAMILY, take_base)), DUAL_WIELD_TAKES)

    def test_lowest_tier_with_takes_sets_the_family_clips(self) -> None:
        self.write_takes(2, {"animation_stacks": DUAL_WIELD_TAKES})
        self.write_takes(3, {"animation_stacks": SHIELD_TAKES})
        self.assertEqual(donor_bake.family_take_base(FAMILY, tier_base(1)), tier_base(2))

    def test_embedded_takes_never_set_the_family_clips(self) -> None:
        self.write_takes(1, {"embedded_clip_roles": EMBEDDED_ROLES})
        self.write_takes(2, {"animation_stacks": DUAL_WIELD_TAKES})
        self.assertEqual(donor_bake.family_take_base(FAMILY, tier_base(4)), tier_base(2))

    def test_family_without_takes_keeps_its_own_tier(self) -> None:
        self.assertEqual(donor_bake.family_take_base(FAMILY, tier_base(2)), tier_base(2))

    def test_other_families_in_the_folder_are_ignored(self) -> None:
        (self.family / "dm_dw_heroic_t1_fbx_takes.json").write_text(json.dumps({"animation_stacks": SHIELD_TAKES}))
        self.write_takes(2, {"animation_stacks": DUAL_WIELD_TAKES})
        self.assertEqual(donor_bake.family_take_base(FAMILY, tier_base(3)), tier_base(2))


if __name__ == "__main__":
    unittest.main()
