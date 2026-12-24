#!/usr/bin/env bash
# Sign a release without ever committing/private-key exposing the signing key.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${REEF_OTA_PUBLIC_KEY:?Set REEF_OTA_PUBLIC_KEY to your PEM public key path}"
: "${REEF_OTA_PRIVATE_KEY:?Set REEF_OTA_PRIVATE_KEY to your PEM private key path}"
VERSION=$(sed -n 's/^#define REEF_FIRMWARE_VERSION "\([^"]*\)"$/\1/p' include/reef/version.h)
if ! [[ "$VERSION" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
  echo "ERROR: stable signed releases require firmware version X.Y.Z; got $VERSION" >&2
  exit 1
fi
python3 scripts/ota_release.py prepare --public-key "$REEF_OTA_PUBLIC_KEY"
# Always clean when compiling a new pinned release key: do not reuse binaries
# from a previous key or a previous unsigned development build.
bash scripts/pio.sh run -e d1_mini -t clean
bash scripts/pio.sh run -e d1_mini
python3 scripts/ota_release.py sign --public-key "$REEF_OTA_PUBLIC_KEY" \
  --private-key "$REEF_OTA_PRIVATE_KEY" \
  --bin .pio/build/d1_mini/firmware.bin --version "$VERSION"
echo 'No publishing/push performed. Review signed assets in dist/release/.'
