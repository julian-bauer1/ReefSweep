#!/usr/bin/env bash
# USB only. No command to start motion is sent.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $# -ne 0 ]]; then echo "Usage: bash scripts/flash095.sh" >&2; exit 2; fi
echo '0.9.5-dev | D1 mini STEP/DIR | COM5 | Upload ohne Motorstart'
bash scripts/pio.sh run -e d1_mini_stepper -t upload --upload-port COM5
echo 'Nach dem Booten /debug öffnen. Kalibrierung erst aus bestätigter Mitte.'
