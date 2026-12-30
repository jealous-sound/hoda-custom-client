import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import android_version


class AndroidVersionTest(unittest.TestCase):
    def test_codes_follow_release_order(self):
        in_order = [
            "v0.54.0-beta.1",
            "v0.54.0-beta.1-3-gabcdef0",
            "v0.54.0",
            "v0.54.0-2-gabcdef0",
            "v0.54.0-12-gabcdef0-dirty",
            "v0.54.1",
            "v0.55.0",
            "v1.0.0",
            "v20.0.0",
        ]
        codes = [android_version.version_code(version) for version in in_order]
        self.assertEqual(codes, sorted(set(codes)))

    def test_long_unreleased_run_stays_below_the_next_patch(self):
        self.assertLess(
            android_version.version_code("v0.54.0-5000-gabcdef0"), android_version.version_code("v0.54.1-rc.1")
        )

    def test_build_without_a_tag_gets_the_lowest_code(self):
        self.assertEqual(android_version.version_code("e0a8c25-dirty"), android_version.UNTAGGED_CODE)
        self.assertEqual(android_version.version_code("dev"), android_version.UNTAGGED_CODE)

    def test_versions_past_the_code_range_are_refused(self):
        for version in ("v0.1000.0", "v0.1.100", "v22.0.0"):
            with self.assertRaises(SystemExit):
                android_version.version_code(version)


if __name__ == "__main__":
    unittest.main()
