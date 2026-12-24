#!/usr/bin/env bash
# Local target-build gate. Deliberately contains no upload/install/erase command.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
LOGDIR="$ROOT/build/validation-026"
mkdir -p "$LOGDIR"
rm -f "$LOGDIR/TARGET_BUILDS_PASSED.txt"
LOG="$LOGDIR/target-builds.log"
printf 'ReefSweep 026 target-build validation started: %s\n' "$(date -u '+%Y-%m-%dT%H:%M:%SZ')" > "$LOG"
trap 'printf "FAILED: target-build gate incomplete. See %s\n" "$LOG" >&2' ERR
run() {
    printf '\n>>> %s\n' "$*" | tee -a "$LOG"
    "$@" 2>&1 | tee -a "$LOG"
}
if ! command -v flutter >/dev/null 2>&1; then
    echo 'ERROR: Flutter not on PATH; no build or flashing was performed.' >&2
    exit 127
fi
run bash scripts/pio.sh --version
run flutter --version
for env in d1_mini d1_mini_servo_d8 d1_mini_stepper; do
    run bash scripts/pio.sh run -e "$env"
done
cd "$ROOT/apps/reefsweep_flutter"
run flutter pub get
run flutter analyze
run flutter test --reporter expanded
run flutter build apk --debug
printf 'Target builds/analyze/Flutter tests passed at %s. Hardware acceptance still open.\n' \
    "$(date -u '+%Y-%m-%dT%H:%M:%SZ')" | tee "$LOGDIR/TARGET_BUILDS_PASSED.txt" | tee -a "$LOG"
printf '\nNo firmware flashed; no APK installed. Log: %s\n' "$LOG"
