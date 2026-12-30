#!/usr/bin/env python3
from __future__ import annotations

import argparse
import re
import sys

CLI_DESCRIPTION = (
    "Print the Android version code for a client version as git describe names it. Android installs an update only over "
    "a lower code, so the code orders builds the way their tags do."
)

DESCRIBED_VERSION = re.compile(
    r"v?(?P<major>\d+)\.(?P<minor>\d+)\.(?P<patch>\d+)(?P<prerelease>-(?!\d+-g)[0-9A-Za-z.]+)?"
    r"(?:-(?P<ahead>\d+)-g[0-9a-f]+)?(?:-dirty)?"
)
UNTAGGED_CODE = 1
MINOR_LIMIT = 1000
PATCH_LIMIT = 100
BUILD_LIMIT = 1000
RELEASE_BUILD = 500
HIGHEST_CODE = 2_100_000_000


def version_code(version: str) -> int:
    match = DESCRIBED_VERSION.fullmatch(version)
    if not match:
        return UNTAGGED_CODE
    major, minor, patch = (int(match[part]) for part in ("major", "minor", "patch"))
    ahead = int(match["ahead"] or 0)
    if minor >= MINOR_LIMIT or patch >= PATCH_LIMIT:
        raise SystemExit(f"{version} does not fit an Android version code")
    build = min(ahead, RELEASE_BUILD - 1) + (0 if match["prerelease"] else RELEASE_BUILD)
    code = ((major * MINOR_LIMIT + minor) * PATCH_LIMIT + patch) * BUILD_LIMIT + build
    if code > HIGHEST_CODE:
        raise SystemExit(f"{version} does not fit an Android version code")
    return code


def main() -> int:
    parser = argparse.ArgumentParser(description=CLI_DESCRIPTION)
    parser.add_argument("version")
    print(version_code(parser.parse_args().version))
    return 0


if __name__ == "__main__":
    sys.exit(main())
