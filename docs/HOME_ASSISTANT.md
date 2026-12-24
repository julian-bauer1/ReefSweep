# Future Home Assistant + Apps

## Current API (M3)

The local API `/api/v1/status`, `/api/v1/action`, `/api/v1/config`, etc. is
already present and accessible via local HTTP (unprotected development prototype). It provides a stable
surface for a later integration. No Home Assistant integration or mobile app
is bundled in M3 yet.

Proposed Home Assistant entities:

- `sensor.reefsweep_commanded_position` (angle in degrees; **commanded**, no
  feedback)
- `sensor.reefsweep_mode` (STOPPED/AUTO/MANUAL/FEED_PAUSE)
- `binary_sensor.reefsweep_servo_armed`
- `button.reefsweep_start`, `.stop`, `.off`, `.feed_pause`
- `number.reefsweep_target_position` (manual angle with motion limits)
- `number.reefsweep_sweep_speed`, `number.reefsweep_left/right`
- `select.reefsweep_flow_profile` (once profiles are implemented)

Most convenient solution: native LAN API behind an open-source Python client
(similar in concept to TheSilentWave's `pysilentwave`), plus optional **MQTT
Discovery** for quick HA setup. Publish retained discovery definitions and
non-retained position/status telemetry. Do not publish actual WiFi passwords or
admin credentials into MQTT topics.

Home Assistant should never bypass firmware safety guards. The same C-core
validations must apply to web, MQTT, serial and app requests.

## Android-first, iOS next

Use an API-oriented architecture. Android can initially use the phone-optimized browser UI; an installable PWA
usually requires HTTPS or another browser-supported secure context. A later native mobile app
might use Flutter with discovery of `_reefsweep._tcp` using mDNS and a secure
pairing flow. No cloud account should be required. The app controls one or
multiple devices and can manage saved profiles, updates, diagnostics, and
future synchronous/antiphase motion.

The ESP8266 does not support BLE provisioning; ESP32-C3 does. BLE can be used
for future near-device initial setup only; it is **not** implemented now.
