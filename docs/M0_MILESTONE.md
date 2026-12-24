# M0 Milestone / acceptance (historical M0 checklist)

This document records the original simulation-only M0 gate. The active
servo test implementation is M1; see `M1_TESTPLAN.md`. The user has confirmed
an ESP8266 M0 `d1_mini` build, but has not yet connected or flashed hardware.


**Target:** Initial firmware project `0.0.1-m0-c`, hardware `H0`

**Estimate:** 6-10 hours of owner work; 0 EUR incremental cost with an existing
ESP8266 D1 mini, working USB data cable, PC and required drivers.

## Work packages

| Package | Estimate | Deliverable |
|---|---:|---|
| Validate board and USB interface | 1 h | D1 mini recognized on serial port |
| Create build and module scaffold | 2 h | PlatformIO MCU targets and modular architecture |
| Portable initial planner and HAL | 1-2 h | Nonblocking movement simulator / NullMotor |
| Host-based automated tests | 1 h | CMake / CTest |
| Flash and serial smoke test | 1 h | Firmware startup log |
| Reserve | 0-3 h | USB driver / pin / toolchain investigation |

## Mandatory acceptance

- [ ] `cmake -S . -B build/native` succeeds.
- [ ] `cmake --build build/native` succeeds.
- [ ] `ctest --test-dir build/native --output-on-failure` passes.
- [ ] `bash scripts/pio.sh run -e d1_mini` succeeds (Git Bash).
- [ ] `bash scripts/pio.sh run -e esp32_c3_devkitm1` succeeds (compile only; no C3 board needed).
- [ ] D1 mini enumerates as a Windows COM port with a USB **data** cable.
- [ ] `bash scripts/pio.sh run -e d1_mini -t upload` flashes correctly.
- [ ] Serial monitor at 115200 prints `READY` and new target angles every 1 s.
- [ ] No motor output pins are driven by M0 firmware.
- [ ] No Wi-Fi setup or app is required for M0.

## Release gate

Record board model, USB serial driver/COM port, host test results, firmware
build results, flashed firmware version and observed serial output in a small
M0 acceptance note. Tag the final commit `m0-v0.0.1-c` **only after hardware
smoke test and both firmware builds have been performed**. Do not claim it is
fully accepted when only the native tests have passed.

## Out of scope

Servo pulse generation, endstop wiring, calibration, acceleration ramps,
web server, discovery, OTA, case design and stepper drive are intentionally
not included in M0.
