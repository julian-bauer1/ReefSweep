#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

# CMake on Windows defaults to NMake in some environments, but Git Bash does
# not usually provide nmake.exe. Select an available, explicit generator.
if ! command -v cmake >/dev/null 2>&1 || ! command -v ctest >/dev/null 2>&1; then
  echo 'ERROR: CMake and CTest are required for host tests.' >&2
  exit 127
fi
if ! command -v g++ >/dev/null 2>&1; then
  echo 'ERROR: g++ is required for ReefSweep native C++ host tests.' >&2
  exit 127
fi

if [[ -n "${CMAKE_GENERATOR:-}" ]]; then
  generator="$CMAKE_GENERATOR"
elif command -v ninja >/dev/null 2>&1; then
  generator='Ninja'
elif command -v mingw32-make >/dev/null 2>&1; then
  generator='MinGW Makefiles'
elif command -v make >/dev/null 2>&1; then
  generator='Unix Makefiles'
else
  echo 'ERROR: no supported build tool found. Install Ninja (recommended) or GNU Make.' >&2
  exit 127
fi

build_dir='build/native'
cache="$build_dir/CMakeCache.txt"
if [[ -f "$cache" ]]; then
  previous_generator="$(sed -n 's/^CMAKE_GENERATOR:INTERNAL=//p' "$cache" | head -n 1)"
  if [[ -n "$previous_generator" && "$previous_generator" != "$generator" ]]; then
    echo "Host test generator changed ($previous_generator -> $generator); refreshing CMake cache."
    rm -f "$cache"
    rm -rf "$build_dir/CMakeFiles"
  fi
fi

echo "Building native host tests with: $generator"
cmake -S . -B "$build_dir" -G "$generator"
cmake --build "$build_dir"
ctest --test-dir "$build_dir" --output-on-failure
