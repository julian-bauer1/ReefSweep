#!/usr/bin/env bash
set -euo pipefail

# ReefSweep M6 development: build, flash, then open serial monitor.
# Works from any working directory in Windows Git Bash, macOS or Linux.
# Usage:
#   bash scripts/build-flash.sh
#   bash scripts/build-flash.sh --port COM6
#   bash scripts/build-flash.sh --port COM6 --no-monitor
#   bash scripts/build-flash.sh --build-only

usage() {
    cat <<'HELP'
ReefSweep Build & Flash (D1 mini / ESP8266)

Usage: bash scripts/build-flash.sh [options]

Options:
  --port COM6      COM/serial port for flashing and monitoring
  --no-monitor     Build and flash, but do not open serial monitor
  --build-only     Only check PlatformIO and compile, do not flash
  -h, --help       Show this help

No port provided: PlatformIO detects the serial port automatically.
Ctrl+C exits the serial monitor (it does not erase the firmware).
HELP
}

port=""
monitor=true
build_only=false
while (( $# > 0 )); do
    case "$1" in
        --port|-p)
            if (( $# < 2 )) || [[ -z "$2" || "$2" == -* ]]; then
                printf '%s\n' 'ERROR: --port needs a port name, e.g. COM6.' >&2
                exit 2
            fi
            port="$2"
            shift 2
            ;;
        --no-monitor)
            monitor=false
            shift
            ;;
        --build-only)
            build_only=true
            monitor=false
            shift
            ;;
        --help|-h)
            usage
            exit 0
            ;;
        *)
            printf 'ERROR: Unknown option: %s\n' "$1" >&2
            usage >&2
            exit 2
            ;;
    esac
done

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
project_dir="$(cd "$script_dir/.." && pwd)"
cd "$project_dir"

pio=(bash "$script_dir/pio.sh")

echo '=================================================='
echo ' ReefSweep - Wemos D1 mini / ESP8266'
echo '=================================================='
echo '[1/5] Checking PlatformIO'
"${pio[@]}" --version

echo '[2/5] Building firmware (d1_mini)'
"${pio[@]}" run -e d1_mini

if [[ "$build_only" == true ]]; then
    echo 'SUCCESS: Build finished; upload skipped (--build-only).'
    exit 0
fi

echo '[3/5] Listing available serial ports'
"${pio[@]}" device list

upload_args=(run -e d1_mini -t upload)
monitor_args=(device monitor -b 115200 --eol LF --echo)
if [[ -n "$port" ]]; then
    printf 'Selected serial port: %s\n' "$port"
    upload_args+=(--upload-port "$port")
    monitor_args+=(--port "$port")
fi

echo '[4/5] Flashing firmware (do not unplug the device)'
"${pio[@]}" "${upload_args[@]}"
echo 'SUCCESS: Firmware uploaded.'

if [[ "$monitor" == true ]]; then
    echo '[5/5] Opening serial monitor at 115200 baud'
    echo 'Press Ctrl+C to exit.'
    "${pio[@]}" "${monitor_args[@]}"
else
    echo '[5/5] Serial monitor skipped (--no-monitor).'
fi
