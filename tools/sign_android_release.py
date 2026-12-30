#!/usr/bin/env python3
from __future__ import annotations

import argparse
import base64
import binascii
import hashlib
import hmac
import subprocess
import sys
import tempfile
from pathlib import Path

CLI_DESCRIPTION = (
    "Sign the Android app with the key every release is signed with. Android does not take that Ed25519 key itself, so "
    "the app is signed with a P-256 key derived from it: the same release key always gives the same Android key. The "
    "certificate is public, and Android installs an update only over an app signed under the same one."
)

PEM_FIRST_LINE = "-----BEGIN PRIVATE KEY-----"
PEM_LAST_LINE = "-----END PRIVATE KEY-----"
ED25519_PRIVATE_KEY_DER_PREFIX = bytes.fromhex("302e020100300506032b657004220420")
ED25519_SEED_BYTES = 32
DERIVATION_LABEL = b"com.hodareborn.client Android signing key"
DERIVATION_SALT = bytes(hashlib.sha256().digest_size)
DERIVED_BYTES = 48
P256_ORDER = 0xFFFFFFFF00000000FFFFFFFFFFFFFFFFBCE6FAADA7179E84F3B9CAC2FC632551
P256_SCALAR_BYTES = 32
P256_PRIVATE_KEY_DER_PREFIX = bytes.fromhex("30310201010420")
P256_PRIVATE_KEY_DER_SUFFIX = bytes.fromhex("a00a06082a8648ce3d030107")
CERTIFICATE_SUBJECT = "/CN=HoDA Reborn"
CERTIFICATE_DAYS = "36500"


class AndroidSigningError(Exception):
    pass


def ed25519_seed(release_key_pem: str) -> bytes:
    lines = [line.strip() for line in release_key_pem.splitlines() if line.strip()]
    if len(lines) < 3 or lines[0] != PEM_FIRST_LINE or lines[-1] != PEM_LAST_LINE:
        raise AndroidSigningError("the release key is not a PEM private key")
    try:
        key = base64.b64decode("".join(lines[1:-1]), validate=True)
    except binascii.Error as error:
        raise AndroidSigningError("the release key is not a PEM private key") from error
    seed = key[len(ED25519_PRIVATE_KEY_DER_PREFIX) :]
    if not key.startswith(ED25519_PRIVATE_KEY_DER_PREFIX) or len(seed) != ED25519_SEED_BYTES:
        raise AndroidSigningError("the release key is not an Ed25519 key")
    return seed


def hkdf_sha256(key: bytes, salt: bytes, label: bytes, length: int) -> bytes:
    extracted = hmac.digest(salt, key, "sha256")
    output = block = b""
    while len(output) < length:
        block = hmac.digest(extracted, block + label + bytes([len(output) // len(extracted) + 1]), "sha256")
        output += block
    return output[:length]


def android_scalar(seed: bytes) -> int:
    derived = hkdf_sha256(seed, DERIVATION_SALT, DERIVATION_LABEL, DERIVED_BYTES)
    return int.from_bytes(derived, "big") % (P256_ORDER - 1) + 1


def run_openssl(arguments: list[str], failure: str, stdin: bytes = b"") -> bytes:
    try:
        result = subprocess.run(["openssl", *arguments], input=stdin, capture_output=True, check=False)
    except FileNotFoundError as error:
        raise AndroidSigningError("openssl is not installed") from error
    if result.returncode != 0:
        raise AndroidSigningError(f"{failure}: {result.stderr.decode(errors='replace').strip()}")
    return result.stdout


def android_private_key(release_key: Path) -> bytes:
    scalar = android_scalar(ed25519_seed(release_key.read_text(encoding="ascii")))
    traditional = (
        P256_PRIVATE_KEY_DER_PREFIX + scalar.to_bytes(P256_SCALAR_BYTES, "big") + P256_PRIVATE_KEY_DER_SUFFIX
    )
    arguments = ["pkcs8", "-topk8", "-nocrypt", "-inform", "DER", "-outform", "DER"]
    return run_openssl(arguments, "openssl did not take the derived key", traditional)


def private_key_owner(private_key: bytes) -> bytes:
    return run_openssl(["pkey", "-inform", "DER", "-pubout"], "openssl did not take the derived key", private_key)


def certificate_owner(certificate: Path) -> bytes:
    return run_openssl(["x509", "-in", str(certificate), "-noout", "-pubkey"], f"{certificate} is not a certificate")


def write_private_key(private_key: bytes, scratch: str) -> Path:
    path = Path(scratch) / "android.pk8"
    path.write_bytes(private_key)
    return path


def create_certificate(release_key: Path, certificate: Path) -> None:
    if certificate.exists():
        raise AndroidSigningError(f"{certificate} exists, and players' apps take updates only under it")
    with tempfile.TemporaryDirectory() as scratch:
        key = write_private_key(android_private_key(release_key), scratch)
        request = ["req", "-x509", "-new", "-sha256", "-key", str(key), "-keyform", "DER"]
        details = ["-subj", CERTIFICATE_SUBJECT, "-days", CERTIFICATE_DAYS, "-out", str(certificate)]
        run_openssl(request + details, "openssl could not create the certificate")


def sign(apksigner: str, release_key: Path, certificate: Path, app: Path, signed_app: Path) -> None:
    private_key = android_private_key(release_key)
    if private_key_owner(private_key) != certificate_owner(certificate):
        raise AndroidSigningError(f"the release key is not the one {certificate} was made from")
    with tempfile.TemporaryDirectory() as scratch:
        key = write_private_key(private_key, scratch)
        signer = [apksigner, "sign", "--key", str(key), "--cert", str(certificate), "--v4-signing-enabled", "false"]
        result = subprocess.run([*signer, "--out", str(signed_app), str(app)], check=False)
    if result.returncode != 0:
        raise AndroidSigningError(f"apksigner could not sign {app}")


def main() -> int:
    parser = argparse.ArgumentParser(description=CLI_DESCRIPTION)
    parser.add_argument("--release-key", required=True, type=Path, help="PEM file with the Ed25519 private release key")
    parser.add_argument("--certificate", required=True, type=Path, help="PEM certificate of the derived Android key")
    parser.add_argument("--create-certificate", action="store_true", help="write the certificate and sign nothing")
    parser.add_argument("--apksigner", help="apksigner of the Android build tools")
    parser.add_argument("--app", type=Path, help="aligned app to sign")
    parser.add_argument("--out", type=Path, help="signed app to write")
    arguments = parser.parse_args()
    if not arguments.create_certificate and not (arguments.apksigner and arguments.app and arguments.out):
        parser.error("signing needs --apksigner, --app and --out")
    try:
        if arguments.create_certificate:
            create_certificate(arguments.release_key, arguments.certificate)
        else:
            sign(arguments.apksigner, arguments.release_key, arguments.certificate, arguments.app, arguments.out)
    except (AndroidSigningError, OSError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
