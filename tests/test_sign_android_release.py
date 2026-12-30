from __future__ import annotations

import base64
from pathlib import Path
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import sign_android_release


TEST_SEED = bytes(range(32))
OTHER_SEED = bytes(range(1, 33))
TEST_SEED_SCALAR = 0xaaad16838ace1b2e0eb2d6f7b5538e27cedffbd9720ebbe4b7ea62088edb97d5
RFC5869_KEY = bytes([0x0B] * 22)
RFC5869_SALT = bytes(range(13))
RFC5869_LABEL = bytes(range(0xF0, 0xFA))
RFC5869_OUTPUT = "3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf34007208d5b887185865"
STAND_IN_APKSIGNER = '#!/bin/sh\nfor last; do :; done\nwhile [ "$1" != --out ]; do shift; done\ncp "$last" "$2"\n'


def release_key_pem(seed: bytes) -> str:
    body = base64.b64encode(sign_android_release.ED25519_PRIVATE_KEY_DER_PREFIX + seed).decode()
    return "\n".join((sign_android_release.PEM_FIRST_LINE, body, sign_android_release.PEM_LAST_LINE, ""))


class SignAndroidReleaseTest(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.directory = Path(self.temporary.name)
        self.certificate = self.directory / "certificate.pem"
        self.app = self.directory / "app.apk"
        self.app.write_bytes(b"app")
        self.signed_app = self.directory / "signed.apk"
        self.apksigner = self.directory / "apksigner"
        self.apksigner.write_text(STAND_IN_APKSIGNER)
        self.apksigner.chmod(0o755)

    def release_key(self, seed: bytes) -> Path:
        path = self.directory / f"{seed.hex()}.pem"
        path.write_text(release_key_pem(seed))
        return path

    def sign(self, seed: bytes) -> None:
        sign_android_release.sign(
            str(self.apksigner), self.release_key(seed), self.certificate, self.app, self.signed_app
        )

    def test_key_derivation_follows_rfc5869(self) -> None:
        output = sign_android_release.hkdf_sha256(RFC5869_KEY, RFC5869_SALT, RFC5869_LABEL, 42)
        self.assertEqual(output.hex(), RFC5869_OUTPUT)

    def test_the_same_release_key_always_gives_the_same_android_key(self) -> None:
        self.assertEqual(sign_android_release.android_scalar(TEST_SEED), TEST_SEED_SCALAR)
        self.assertNotEqual(sign_android_release.android_scalar(OTHER_SEED), TEST_SEED_SCALAR)

    def test_reads_the_seed_of_a_release_key(self) -> None:
        self.assertEqual(sign_android_release.ed25519_seed(release_key_pem(TEST_SEED)), TEST_SEED)

    def test_refuses_other_keys(self) -> None:
        for wrong in ("", "secret", release_key_pem(TEST_SEED[:-1]), release_key_pem(TEST_SEED + b"x")):
            with self.assertRaises(sign_android_release.AndroidSigningError) as refusal:
                sign_android_release.ed25519_seed(wrong)
            self.assertNotIn("secret", str(refusal.exception))

    def test_signs_with_the_key_the_certificate_was_made_from(self) -> None:
        sign_android_release.create_certificate(self.release_key(TEST_SEED), self.certificate)
        self.sign(TEST_SEED)
        self.assertEqual(self.signed_app.read_bytes(), self.app.read_bytes())

    def test_refuses_to_sign_under_another_certificate(self) -> None:
        sign_android_release.create_certificate(self.release_key(OTHER_SEED), self.certificate)
        with self.assertRaises(sign_android_release.AndroidSigningError):
            self.sign(TEST_SEED)
        self.assertFalse(self.signed_app.exists())

    def test_never_replaces_a_certificate(self) -> None:
        key = self.release_key(TEST_SEED)
        sign_android_release.create_certificate(key, self.certificate)
        before = self.certificate.read_bytes()
        with self.assertRaises(sign_android_release.AndroidSigningError):
            sign_android_release.create_certificate(key, self.certificate)
        self.assertEqual(self.certificate.read_bytes(), before)


if __name__ == "__main__":
    unittest.main()
