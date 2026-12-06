from __future__ import annotations

import hashlib
import io
from pathlib import Path
import sys
import tempfile
import unittest
import zipfile


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import build_content_packs
import build_dist
import fetch_content_cache


CONTENT_URL = "https://cdn.example.test/"
BUNDLE = f"{build_dist.ORIGINAL_BUNDLES}/0123abcd/CAB-hero"
EXTRA_ART = f"{build_dist.EXTRA_DIR}/gui/button.png"
TRACKED_CHARACTERS = f"{build_dist.ASSETS}/characters.json"
RULES = "data/gear.json"
PACK_FILES = {
    BUNDLE: b"UnityFS" + bytes(range(256)),
    EXTRA_ART: b"\x89PNG" + bytes(64),
    TRACKED_CHARACTERS: b'{"published": true}',
    RULES: b'{"published": true}',
}
CHECKOUT_FILES = {
    TRACKED_CHARACTERS: b'{"checkout": true}',
    RULES: b'{"checkout": true}',
}


def pack_zip(files: dict[str, bytes]) -> bytes:
    buffer = io.BytesIO()
    with zipfile.ZipFile(buffer, "w") as archive:
        for name, data in files.items():
            archive.writestr(name, data)
    return buffer.getvalue()


def published(packs: dict[str, dict[str, bytes]]) -> tuple[dict, dict[str, bytes]]:
    entries, served = [], {}
    for name, files in packs.items():
        data = pack_zip(files)
        sha256 = hashlib.sha256(data).hexdigest()
        file = f"{build_content_packs.PACKS_DIR}/{name}-{sha256}{build_content_packs.PACK_SUFFIX}"
        entries.append({"name": name, "file": file, "sha256": sha256})
        served[f"{CONTENT_URL.rstrip('/')}/{file}"] = data
    return {"format": build_content_packs.MANIFEST_FORMAT, "packs": entries}, served


class FetchContentCacheTest(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        for relative, data in CHECKOUT_FILES.items():
            (self.root / relative).parent.mkdir(parents=True, exist_ok=True)
            (self.root / relative).write_bytes(data)

    def tearDown(self) -> None:
        self.temporary.cleanup()

    def restore(self, manifest: dict, served: dict[str, bytes]) -> tuple[int, int]:
        return fetch_content_cache.restore(
            self.root, manifest, CONTENT_URL, set(CHECKOUT_FILES), fetcher=served.__getitem__, workers=2
        )

    def test_unpacks_ignored_cache_files_and_keeps_checkout_bytes(self) -> None:
        manifest, served = published(
            {
                "unity-cache-00": {BUNDLE: PACK_FILES[BUNDLE]},
                "extra-00": {EXTRA_ART: PACK_FILES[EXTRA_ART]},
                "core": {TRACKED_CHARACTERS: PACK_FILES[TRACKED_CHARACTERS]},
                "rules": {RULES: PACK_FILES[RULES]},
            }
        )
        files, size = self.restore(manifest, served)
        self.assertEqual((files, size), (2, len(PACK_FILES[BUNDLE]) + len(PACK_FILES[EXTRA_ART])))
        self.assertEqual((self.root / BUNDLE).read_bytes(), PACK_FILES[BUNDLE])
        self.assertEqual((self.root / EXTRA_ART).read_bytes(), PACK_FILES[EXTRA_ART])
        for relative, data in CHECKOUT_FILES.items():
            self.assertEqual((self.root / relative).read_bytes(), data)

    def test_rejects_a_pack_whose_bytes_miss_the_manifest_digest(self) -> None:
        manifest, served = published({"extra-00": {EXTRA_ART: PACK_FILES[EXTRA_ART]}})
        served = {url: data + b"tampered" for url, data in served.items()}
        with self.assertRaisesRegex(SystemExit, "SHA-256"):
            self.restore(manifest, served)
        self.assertFalse((self.root / EXTRA_ART).exists())

    def test_rejects_an_entry_that_leaves_the_checkout(self) -> None:
        manifest, served = published({"core": {f"{build_dist.ASSETS}/../../escape.txt": b"x"}})
        with self.assertRaisesRegex(SystemExit, "outside the checkout"):
            self.restore(manifest, served)

    def test_rejects_an_unknown_manifest_format(self) -> None:
        manifest, served = published({})
        manifest["format"] = build_content_packs.MANIFEST_FORMAT + 1
        with self.assertRaisesRegex(SystemExit, "format"):
            self.restore(manifest, served)


if __name__ == "__main__":
    unittest.main()
