# Architecture — M2 + M3.1 (AP+STA discovery and prototype firmware upload)

```
                Browser on phone                 Future HA / Android / iOS
                        |                                  |
                        +------- HTTP API v1 -------------+
                                         |
                           ESP8266WiFi/HTTP/mDNS/DNS
                           (C++ platform integration)
                                         |
             +---------------------------+---------------------+
             |                                                 |
   reef_app: application controller + CLI (C11)      EEPROM settings adapter
   [STOPPED, AUTO, MANUAL, FEED]                     [version, CRC, WiFi]
             |
   reef_core: motion planner (C11)
             |
    reef_hal: motor callbacks / clock (C ABI)
             |
    +------------------+------------------------+
    |                  |                        |
 D1 mini servo.cpp   Future ESP32-C3 driver    Future stepper.cpp
 D5/GPIO14 PWM       different BSP             STEP/DIR/Homing
```

**C-language separation:** all trajectory logic, state and safety bounds live
in `lib/reef_core` and `lib/reef_app`. Hardware/transport adapters can change
across MCU boards and frameworks. The current ESP32-C3 profile is a software
reference only (no usable servo driver or WiFi yet).

**WLAN join:** keep the setup SoftAP active during a STA DHCP attempt so the
browser on `192.168.4.1` can read the actual IP even if mDNS is unsupported.
One radio means AP channel may change to match the home WLAN and briefly
disconnect the phone. The open setup AP starts on EVERY boot and closes 10 minutes after AP startup independently of STA success. Restarting the device reopens AP for a fresh 10-minute window; a failed STA connection cannot extend this window.

**Prototype firmware upload:** unauthenticated LAN web multipart uploads a named
D1-mini binary to the ESP8266 Arduino Updater only if the motor is completely
disarmed, the station network is connected and the open setup AP is closed. It is **unsigned** and
suitable for local bench testing only. Future GitHub distribution and signed
images require additional release verification before use by customers.

**Web interface:** no external resources, no SPIFFS upload. The HTML/CSS/JS is
in PROGMEM; `GET /api/v1/status` is polled at ~600ms to conserve resources and
keep the implementation simple for ESP8266.

**Motor safety:** physical PWM pin initialized as an input, no signal until an
explicit arm. Servo attaches at 1500us center. Motor can be released with `off`.
Manual and automatic trajectories share conservative speed/acceleration
bounds; manual mode has no waypoint programming in this revision.

**Credential handling:** WiFi credentials are managed in the ESP8266 settings
adapter, not the portable C core. ReefSweep 0.4.1 intentionally has an open
setup AP and no HTTP authentication for local testing; this is NOT product-grade
security. The old EEPROM-v4 password field is retained but unused to preserve
flash-record compatibility. Future C3 device will use hardware-supported storage/provisioning,
TLS or secure session authentication, signed OTA and a production serial number.

**Persistence:** EEPROM-emulated flash stores a versioned config record with
CRC32. The record is loaded before controller initialization. Invalid records
restore conservative defaults. Any save or WiFi edit intentionally triggers a
flash write; avoid repeated saves in a tight automation loop.

**Network loss:** current motor control executes in the local MCU. Failure to associate with the configured STA does NOT reopen AP after its
10-minute boot window. A device restart allows 10 minutes of new access.
Autonomous motor operation is independent of STA connectivity; the prototype
auto-resume setting controls whether it starts moving after reboot.

**Do not assume measured positions:** the reported angle is computed from
commands. Servo slippage, stall, miscalibrated pulse response and shaft play
are invisible without independent position feedback.
