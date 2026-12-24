> M6 0.6.0 report – historical. For 0.6.1-dev open-AP behavior see docs/VALIDATION.md and docs/SECURITY_OTA.md.

# M6 code validation — 2026-10-26

Run from source root: `bash scripts/test-all.sh`.

- Native `ctest`: **11 / 11 passed**.
- Motor adapter syntax: D1 mini and ESP32-C3 *reference* check passed
  against provided Arduino stubs (not a full firmware build).
- Servo nominal 180-degree PWM assertions passed.
- Browser UI behavior, dynamic zone count 1..6, arc, save/live handling,
  password-protected AP/API/OTA source regression checks passed.
- Deterministic 30-minute motion simulation: 90,000 ticks, 30 live zone
  changes, millisecond counter rollover passed.
- EEPROM new-schema CRC/reset, persistence of Wi-Fi and zones, persistent
  per-device key passed in host simulation.
- `src/platform/web_ui.h` and `docs/web_preview.html` generated from the
  unique `web/index.html` source and checked by regression tests.

**Limitations:** the full PlatformIO ESP8266 cross-build could not be
performed in this container (PlatformIO package/toolchain not installed).
Real flash, Wi-Fi authentication/provisioning, servo PWM jitter, motor
current and temperature, OTA and USB recovery remain hardware acceptance
tasks. Do not call these verified.

The prototype OTA image sanity and authenticated upload is **not a firmware
signature**. This is a no-release development build.
