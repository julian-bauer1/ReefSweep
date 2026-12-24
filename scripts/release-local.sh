#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
VERSION=$(sed -n 's/^#define REEF_FIRMWARE_VERSION "\([^"]*\)"$/\1/p' include/reef/version.h)
BOARD="d1_mini"
bash scripts/pio.sh run -e "$BOARD"
FIRMWARE=".pio/build/$BOARD/firmware.bin"
if [[ ! -s "$FIRMWARE" ]]; then
  echo "ERROR: missing $FIRMWARE" >&2
  exit 1
fi
[[ -n "$VERSION" ]] || { echo "ERROR: missing REEF_FIRMWARE_VERSION" >&2; exit 1; }
mkdir -p dist
OUT="dist/reefsweep-d1-mini-v${VERSION}.bin"
cp "$FIRMWARE" "$OUT"
(
  cd dist
  sha256sum "$(basename "$OUT")" > "$(basename "$OUT").sha256"
)
echo "Ready for local browser upload: $OUT"
echo "Checksum: $OUT.sha256"
echo 'NOTE: UNSIGNED development image for USB flashing only.'
echo 'For signed OTA releases use scripts/release-signed.sh with an RSA key pair.'
