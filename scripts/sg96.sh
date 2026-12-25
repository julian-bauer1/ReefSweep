#!/usr/bin/env bash
# Git Bash. Starts no motor command. One process owns the serial port.
set -euo pipefail
cd "$(dirname "$0")/.."
port="${REEFSWEEP_PORT:-COM5}"
case "${1:-log}" in
  flash) bash scripts/pio.sh run -e d1_mini_stepper -t upload --upload-port "$port" ;;
  log) ;;
  *) echo "Use: bash scripts/sg96.sh [flash|log]" >&2; exit 2 ;;
esac
mkdir -p logs
echo "ReefSweep | $port | 115200 baud | logs/device-monitor-*.log | Ctrl+C"
exec bash scripts/pio.sh device monitor -p "$port" -b 115200 --filter time --filter log2file --filter send_on_enter
