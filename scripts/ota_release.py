#!/usr/bin/env python3
"""ReefSweep D1 mini: prepare embedded PUBLIC OTA key and sign a release.

Private signing keys are never written to the firmware/repository. ESP8266
Updater expects [unsigned firmware][RSA/SHA256 signature][LE32 sig length].
"""
import argparse
import hashlib
import json
import re
import struct
import subprocess
from pathlib import Path

BOARD = "esp8266-d1-mini"
MANIFEST = "release-manifest.json"


def openssl(*args, data=None):
    result = subprocess.run(["openssl", *map(str, args)], input=data,
                            capture_output=True, check=False)
    if result.returncode:
        raise ValueError("OpenSSL failed: " + result.stderr.decode(errors="replace")[:300])
    return result.stdout


def validate_public_key(key_path):
    key_path = Path(key_path)
    content = key_path.read_bytes()
    if not content.startswith(b"-----BEGIN PUBLIC KEY-----"):
        raise ValueError("Expected an unencrypted PEM PUBLIC KEY")
    details = openssl("pkey", "-pubin", "-in", key_path, "-text", "-noout").decode()
    if "Public-Key: (2048 bit)" not in details or "Modulus:" not in details:
        raise ValueError("Only RSA-2048 public keys are supported")
    return content


def prepare(public_path, destination):
    public = validate_public_key(public_path)
    if b")REEF_OTA_PEM" in public:
        raise ValueError("Unexpected PEM delimiter")
    dest = Path(destination)
    dest.parent.mkdir(parents=True, exist_ok=True)
    body = ('#pragma once\n// Generated from the PUBLIC release key; NEVER edit or commit.\n'
            '#include <pgmspace.h>\n'
            'static const char REEF_OTA_PUBLIC_KEY_PEM[] PROGMEM = '
            'R"REEF_OTA_PEM(' + public.decode("ascii").rstrip("\r\n") +
            '\n)REEF_OTA_PEM";\n')
    if not dest.exists() or dest.read_text(encoding="utf-8") != body:
        dest.write_text(body, encoding="utf-8")
    print('OTA verification key prepared:', dest)
    print('Public key SHA-256:', hashlib.sha256(public).hexdigest())


def validate_version(version):
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version):
        raise ValueError("A public stable release requires version X.Y.Z (no -dev suffix)")
    return version


def sign(private, public, firmware, version, output_dir):
    version = validate_version(version)
    pub = validate_public_key(public)
    private = Path(private)
    binary = Path(firmware).read_bytes()
    if not binary or binary[0] != 0xE9:
        raise ValueError("Not an uncompressed ESP8266 firmware image (header 0xE9 missing)")
    if len(binary) >= 1044464:
        raise ValueError("Image exceeds D1 mini build partition")
    signature = openssl("dgst", "-sha256", "-sign", private, data=binary)
    if len(signature) != 256:
        raise ValueError("Signing private key must be RSA-2048")
    # Verify locally that the two supplied keys really belong together.
    import tempfile
    with tempfile.TemporaryDirectory() as t:
        sig_file = Path(t) / "signature"
        fw_file = Path(t) / "image"
        sig_file.write_bytes(signature)
        fw_file.write_bytes(binary)
        openssl("dgst", "-sha256", "-verify", public, "-signature", sig_file, fw_file)
    payload = binary + signature + struct.pack('<I', len(signature))
    out = Path(output_dir)
    out.mkdir(parents=True, exist_ok=True)
    name = f"reefsweep-d1-mini-v{version}-signed.bin"
    (out / name).write_bytes(payload)
    manifest = {
        "schema": 1, "board": BOARD, "version": version,
        "api_version": 1, "asset": name, "size": len(payload),
        "sha256": hashlib.sha256(payload).hexdigest(),
        "signature": "rsa2048-sha256-esp8266-updater",
        "public_key_sha256": hashlib.sha256(pub).hexdigest(),
    }
    (out / MANIFEST).write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    # Verify disk contents too, after write.
    assert hashlib.sha256((out / name).read_bytes()).hexdigest() == manifest['sha256']
    print('SIGNED OTA IMAGE:', out / name)
    print('GITHUB RELEASE MANIFEST:', out / MANIFEST)
    print('Upload BOTH assets to a public GitHub Release with tag v' + version)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="command", required=True)
    a = sub.add_parser('prepare', help='Generate ignored PUBLIC verification-key header')
    a.add_argument('--public-key', required=True)
    a.add_argument('--out', default='include/reef/ota_public_key_generated.h')
    b = sub.add_parser('sign', help='Sign image and produce GitHub release assets')
    b.add_argument('--private-key', required=True)
    b.add_argument('--public-key', required=True)
    b.add_argument('--bin', required=True)
    b.add_argument('--version', required=True)
    b.add_argument('--out-dir', default='dist/release')
    args = p.parse_args()
    if args.command == 'prepare':
        prepare(args.public_key, args.out)
    else:
        sign(args.private_key, args.public_key, args.bin, args.version, args.out_dir)


if __name__ == '__main__':
    main()
