# Hardware wiring — M2/M3

**Electrical pin assignment remains unchanged:** D5 / GPIO14 is the servo
signal on the Wemos D1 mini. The D1 mini is powered by USB, the servo by a
separate rated regulator, and grounds are connected. The additional WLAN
functionality uses the onboard antenna; no extra pins required. See
[tonight's checklist](QUICKSTART_HEUTE_ABEND.md).

The original detailed M1 wiring and early safety notes follow below.

---

# M1 hardware: ESP8266 D1 mini + standard positional servo

**Do not test the mechanism on the aquarium for the first bring-up.** The
firmware commands an open-loop RC servo and has no measured position, torque
feedback or external endstops. Its angle limits are only limits of PWM demand.

## Wiring and external supply

| D1 mini marking | ESP8266 GPIO | Destination |
|---|---|---|
| D5 | 14 | Servo PWM signal (usually orange/yellow/white) |
| GND | - | Servo ground and external supply ground (usually brown/black) |
| USB | - | Board power and serial monitor |
| 3V3 | - | DO NOT connect to servo V+ |
| 5V | - | DO NOT use board as servo power supply |

External regulated supply (voltage/current per your servo datasheet):

```text
                    D1 mini (USB powered)
                   +---------------------+
 PC / USB -------->| USB                 |
                   | D5 / GPIO14  --------+-------- Servo SIGNAL
                   | GND          --------+---+---- Servo GND
                   +---------------------+   |
                                             |
 External regulated supply GND --------------+
 External regulated supply +5V* -------------------- Servo V+

 *Example for a 5V servo only. Confirm the required voltage for YOUR servo.
```

A supply capable of handling servo startup and stall current is essential
(often >=1A even for a small servo; select against datasheet). For many small
5V servos a 5V / 2A regulated supply is a reasonable bench starting point,
not a universal specification. A suitably rated electrolytic capacitor close
to the servo supply may help with voltage dips, but observe polarity. Avoid
feeding external +5V back into the board's USB/VBUS wiring.

## Control mode / servo compatibility

- Standard positional PWM RC servo (typically 50Hz). **NOT** a continuous-
  rotation 360-degree servo, whose PWM controls speed rather than angle.
- `arm` starts PWM at 1500us (mechanical neutral may differ); motor may jump
  immediately to that position. Start with horn removed.
- Nominal mapping: `pulse_us = 1500 + angle_deg * (1000 / 180)`.
  This assumes an approximately 1000..2000us positional span. Actual shaft
  travel and geometry depend on the servo: calibrate on the bench.
- Initial sweep: -10..+10 relative command degrees, 12deg/s, 40deg/s2,
  500ms dwell. Configuration hard envelope for M1: -45..+45 degrees.
- `stop` holds the last PWM; `off` removes PWM, **does not mechanically lock**.

## Mechanical check before installing the horn/pump

- Physically verify an unobstructed range, and ensure the pump cable has slack
  and cannot wrap around the axis or catch the linkage.
- Never intentionally command hard mechanical end stops. Servo can stall and
  overheat despite software angles being inside the configured envelope.
- Orient the unpowered horn/linkage so 1500us center provides clearance in BOTH
  directions. With a pump or mount attached, first use a very small range.
- Inspect servo and supply for abnormal warmth, buzzing, brownouts and resets.
- Bench must remain dry and away from salt spray. This is not a waterproof
  enclosure or product-ready installation.

## Later board and stepper reservations

| Function | D1 mini pin | GPIO | M1 output? |
|---|---|---|---|
| Servo signal | D5 | GPIO14 | YES, only after `arm` |
| Future stepper STEP | D6 | GPIO12 | No |
| Future stepper DIR | D7 | GPIO13 | No |
| Future home sensor | D1 | GPIO5 | No |

Avoid ESP8266 bootstrapping pins D3/GPIO0, D4/GPIO2 and D8/GPIO15 for
unverified external connections. ESP32-C3 reference board is **not pin
compatible**; a new board profile and motor driver are required. The C3 servo
output is not active in M1.
