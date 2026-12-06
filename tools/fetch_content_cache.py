#!/usr/bin/env python3
from __future__ import annotations

import argparse
import hashlib
import io
import subprocess
import sys
import time
import urllib.error
import urllib.request
import zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path, PurePosixPath
from typing import Callable

import build_content_packs
import build_dist
import publish_content

CLI_DESCRIPTION = (
    "Rebuild the git-ignored asset cache from the content packs players download: fetch every pack the published "
    "manifest.json names, check its SHA-256 and unpack the files under client-additional-data/ that git does not "
    "track, so a checkout without the local cache, such as a CI runner, can run make web. Tracked files, data/ "
    "included, keep the checkout's bytes."
)

ASSETS_PREFIX = f"{build_dist.ASSETS}/"
USER_AGENT = "hoda-content-cache"
FETCH_ATTEMPTS = 4
RETRY_SECONDS = 2
FETCH_TIMEOUT_SECONDS = 120
DEFAULT_WORKERS = 8
GIGABYTE = 1e9

Fetcher = Callable[[str], bytes]


def fetch(url: str) -> bytes:
    request = urllib.request.Request(url, headers={"User-Agent": USER_AGENT})
    for attempt in range(FETCH_ATTEMPTS):
        try:
            with urllib.request.urlopen(request, timeout=FETCH_TIMEOUT_SECONDS) as response:
                return response.read()
        except urllib.error.URLError:
            if attempt == FETCH_ATTEMPTS - 1:
                raise
        time.sleep(RETRY_SECONDS * (attempt + 1))
    raise AssertionError("unreachable")


def tracked_files(root: Path) -> set[str]:
    listing = subprocess.run(
        ["git", "-C", str(root), "ls-files", "-z", "--", build_dist.ASSETS], check=True, capture_output=True
    ).stdout
    return {name for name in listing.decode().split("\0") if name}


def cache_member(name: str, tracked: set[str]) -> bool:
    path = PurePosixPath(name)
    if path.is_absolute() or ".." in path.parts:
        raise SystemExit(f"pack entry {name} points outside the checkout")
    return name.startswith(ASSETS_PREFIX) and not name.endswith("/") and name not in tracked


def unpack(root: Path, pack: dict, data: bytes, tracked: set[str]) -> tuple[int, int]:
    digest = hashlib.sha256(data).hexdigest()
    if digest != pack["sha256"]:
        raise SystemExit(f"{pack['file']} has SHA-256 {digest}, but manifest.json lists {pack['sha256']}")
    files = size = 0
    with zipfile.ZipFile(io.BytesIO(data)) as archive:
        for entry in archive.infolist():
            if not cache_member(entry.filename, tracked):
                continue
            target = root / entry.filename
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(archive.read(entry))
            files += 1
            size += entry.file_size
    return files, size


def restore(
    root: Path,
    manifest: dict,
    content_url: str,
    tracked: set[str],
    fetcher: Fetcher = fetch,
    workers: int = DEFAULT_WORKERS,
) -> tuple[int, int]:
    if manifest.get("format") != build_content_packs.MANIFEST_FORMAT:
        raise SystemExit(f"manifest.json format {manifest.get('format')} is not {build_content_packs.MANIFEST_FORMAT}")
    base = content_url.rstrip("/")

    def restore_pack(pack: dict) -> tuple[int, int]:
        return unpack(root, pack, fetcher(f"{base}/{pack['file']}"), tracked)

    with ThreadPoolExecutor(max_workers=workers) as pool:
        restored = list(pool.map(restore_pack, manifest["packs"]))
    return sum(files for files, _ in restored), sum(size for _, size in restored)


def main() -> int:
    parser = argparse.ArgumentParser(description=CLI_DESCRIPTION)
    parser.add_argument("--content-url", required=True, help="public base URL of the bucket")
    parser.add_argument("--workers", type=int, default=DEFAULT_WORKERS, help="parallel pack downloads")
    args = parser.parse_args()
    manifest = publish_content.fetch_published(args.content_url)
    if manifest is None:
        raise SystemExit(f"{publish_content.manifest_url(args.content_url)} is not published")
    root = build_dist.ROOT
    files, size = restore(root, manifest, args.content_url, tracked_files(root), workers=args.workers)
    print(
        f"{build_dist.ASSETS}: {files} files, {size / GIGABYTE:.2f} GB from {len(manifest['packs'])} packs of content "
        f"version {manifest.get('version')}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
