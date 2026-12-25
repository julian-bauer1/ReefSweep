#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/reference
mkdir -p "$out"
flags=(-Wall -Wextra -Werror -pedantic -Ilib/reef_core/src -Ilib/reef_hal/src -Ilib/reef_app/src -Ilib/reef_motor/src -Isrc)
"${CC:-gcc}" -std=c11 "${flags[@]}" -c lib/reef_core/src/reef_core/motion_planner.c -o "$out/planner.o"
"${CC:-gcc}" -std=c11 "${flags[@]}" -c lib/reef_app/src/reef_app/controller.c -o "$out/controller.o"
"${CC:-gcc}" -std=c11 "${flags[@]}" tests/native/test_motor_interface.c "$out/planner.o" "$out/controller.o" -lm -o "$out/motor"
"$out/motor"
"${CXX:-g++}" -std=c++11 "${flags[@]}" tests/native/test_reference_integration.cpp "$out/planner.o" "$out/controller.o" -lm -o "$out/reference"
"$out/reference"
"${CXX:-g++}" -std=c++11 "${flags[@]}" tests/native/test_segment.cpp -o "$out/segment"
"$out/segment"
"${CXX:-g++}" -std=c++11 "${flags[@]}" -Itests/sg115 -Ilib/TMCStepper/src \
  -DREEFSWEEP_BOARD_D1_MINI=1 -DREEFSWEEP_MOTOR_TMC2209=1 tests/native/test_sg115_driver.cpp \
  src/platform/service_profile.cpp "$out/planner.o" "$out/controller.o" -lm -o "$out/sg115"
"$out/sg115"
"${CC:-gcc}" -std=c11 "${flags[@]}" -c lib/reef_app/src/reef_app/profiles.c -o "$out/profiles.o"
"${CXX:-g++}" -std=c++11 "${flags[@]}" -Itests/stubs -Iinclude \
  -DREEFSWEEP_BOARD_D1_MINI=1 -DREEFSWEEP_MOTOR_TMC2209=1 tests/native/test_settings096.cpp \
  src/platform/service_profile.cpp src/platform/settings.cpp "$out/planner.o" "$out/controller.o" \
  "$out/profiles.o" -lm -o "$out/settings096"
"$out/settings096"
