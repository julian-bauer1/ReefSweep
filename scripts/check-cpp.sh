#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if ! command -v g++ >/dev/null 2>&1; then
    echo 'ERROR: g++ not found; native syntax check skipped' >&2
    exit 127
fi
INCLUDES=(-Itests/stubs -Isrc -Iinclude -Ilib/reef_app/src -Ilib/reef_core/src -Ilib/reef_hal/src)
FILES=(src/platform/service_profile.cpp src/main.cpp src/platform/servo_arduino.cpp src/platform/motor_factory.cpp src/platform/settings.cpp src/platform/network.cpp)
for board in REEFSWEEP_BOARD_D1_MINI REEFSWEEP_BOARD_C3_DEVKIT; do
    echo "Syntax-checking all C++ adapters: $board"
    g++ -std=gnu++11 -fsyntax-only -Wall -Wextra -Wpedantic -Werror \
        "-D${board}=1" "${INCLUDES[@]}" "${FILES[@]}"
done
# Additional firmware variants are checked with actual branch selection.
for variant in REEFSWEEP_SERVO_PIN_D8 REEFSWEEP_MOTOR_TMC2209; do
    echo "Syntax-checking ESP8266 variant: $variant"
    files=("${FILES[@]}")
    if [[ "$variant" == REEFSWEEP_MOTOR_TMC2209 ]]; then
        g++ -std=gnu++11 -fsyntax-only -Wall -Wextra -Wpedantic -Werror \
            -DREEFSWEEP_BOARD_D1_MINI=1 "-D${variant}=1" -Itests/sg115 -Ilib/TMCStepper/src \
            -Ilib/reef_motor/src "${INCLUDES[@]}" src/platform/stepper_tmc2209.cpp
    fi
    g++ -std=gnu++11 -fsyntax-only -Wall -Wextra -Wpedantic -Werror \
       -DREEFSWEEP_BOARD_D1_MINI=1 "-D${variant}=1" \
       "${INCLUDES[@]}" "${files[@]}"
done
# Exercise the native Windows-only time conversion branch even when the
# syntax check runs on Linux, so POSIX-only calls cannot regress unnoticed.
echo 'Syntax-checking Windows host compatibility: REEFSWEEP_BOARD_D1_MINI'
g++ -std=gnu++11 -fsyntax-only -Wall -Wextra -Wpedantic -Werror \
    -DREEFSWEEP_BOARD_D1_MINI=1 -D_WIN32=1 \
    "${INCLUDES[@]}" src/platform/network.cpp
printf 'PASS: C++ sources compile with stubs (including Win32 time branch). This is NOT a PlatformIO cross-build.\n'
