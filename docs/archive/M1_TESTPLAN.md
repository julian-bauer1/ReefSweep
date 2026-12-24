# ReefSweep M1 test plan - fill in during the hardware session

Firmware: `0.1.0-m1-servo` | Target: `d1_mini` | Board: ESP8266 D1 mini

Expected effort: 2-4h first bench bring-up incl. wiring, software test, and
basic mechanism tuning. Parts cost: 0 EUR if servo/power/wiring available;
otherwise approximately 15-40 EUR depending on the servo/supply selected.

## Before the device arrives (M1 software prechecks)

- [x] Native C motion/CLI tests passed in preparation environment.
- [x] C++ syntax checked against local Arduino/Servo API stubs for D1/C3.
- [ ] `bash scripts/pio.sh run -e d1_mini` **real** cross-build on Windows.
- [ ] Actual COM-port detection, flash and hardware tests.
- [ ] ESP32-C3 reference cross-build; NOT a blocker for M1 ESP8266 test.

## Dry-bench acceptance

- [ ] Inspect servo model, rated voltage, supply current and shaft type.
- [ ] Attach servo signal to D5 / GPIO14, independent servo supply and GND.
- [ ] WITHOUT mounting horn: boot with `armed=no` and no motor PWM output.
- [ ] `arm`: servo centers to ~1500us without excessive noise.
- [ ] `start`: slowly travels both ways; observe endpoints and dwell.
- [ ] `stop`: position command stops, holding torque remains.
- [ ] `off`: PWM stops, servo no longer holds.
- [ ] Invalid command `range -60 60` returns `ERR` and is not applied.
- [ ] `status` reports requested limits and current commanded angle.
- [ ] `range -20 20`, `speed 15`, `accel 60`, `dwell 750` works while stopped.
- [ ] Config changes while running are rejected until `stop`.
- [ ] Reset/power-cycle starts DISARMED; no automatic movement.
- [ ] Mounted unloaded linkage clears all hard stops and cable obstacles.
- [ ] 15-30 minute dry-bench run: no abnormal temperature, binding or resets.

## Commands for tonight (paste ONE line, press Enter)

```text
help
status
arm
start
stop
range -20 20
speed 15
accel 60
dwell 750
status
start
stop
off
```

## Meaning of controls

| Command | What it does |
|---|---|
| `help` | List full command set |
| `status` | Show armed state, requested angle and active settings |
| `arm` | Enable pulses and command 0deg (1500us); can MOVE immediately |
| `start` | Begin continuous sweep from currently commanded angle |
| `stop` | Stop trajectory, continue position-hold PWM |
| `off` | Detach PWM, no holding torque; next `arm` centers again |
| `range L R` | Left/right angle relative to center; only while stopped in M1; live updates added in v0.5.4 |
| `speed S` | Moving speed in degrees/second, 0.2..90 |
| `accel A` | Max acceleration in degrees/second squared, 1..1000 |
| `dwell MS` | Endpoint hold in ms, 0..120000 |

**Important:** A servo's commanded angle is NOT a measured shaft angle.
The firmware cannot detect a blocked/stalled servo; mechanical safeguards and
an appropriately sized external current-limited supply are essential.

## Record real results

```text
Board marking / flash size:
COM port:
Servo exact model:
Servo voltage / supply:
Test angle range:
Speed / acceleration / dwell:
Firmware build SUCCESS/FAILED:
Flash SUCCESS/FAILED:
Servo center behavior:
Left/right physically measured:
Stop/off response:
Reset behavior:
Motor current / warmth:
Mechanical/cable observations:
Log/issue notes:
```

M1 acceptance requires a **real** ESP8266 cross-build, hardware flash, servo
responses and a safe loaded or unloaded mechanical motion test. Native tests
alone cannot complete the hardware gate.
