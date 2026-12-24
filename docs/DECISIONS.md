# Decisions — ReefSweep 2026-10-26

| Decision | State | Rationale |
|---|---|---|
| Start MCU ESP8266 on existing Wemos D1 mini | Adopted | Cost and availability |
| Later ESP32-C3-MINI-1 on dedicated PCB | Planned | Space and BLE provisioning |
| Native motion core in C11 | Adopted | Portable across MCU and frameworks; easy host testing |
| Minimal C++ adapters for Arduino/ESP8266 peripherals | Adopted | ESP8266 core libraries use C++ |
| PlatformIO from Git Bash; VS Code optional | Adopted | Low-powered Windows tablet |
| One Git repository, no submodules | Adopted | Low overhead; parallel features via branches |
| M2 physically accepted servo sample after bench/long-run | Not yet complete | Requires actual motor and mount |
| Pull WiFi and local Webserver forward as M3, bundled with M2 software | Implemented in source | Useful to test same evening |
| 180° positional servo initial; software safety envelope ±45° | Adopted | Mechanical range not established |
| Motor PWM disarmed after each reboot | Adopted | Avoid uncommanded motion |
| Position sent as commanded, not physically measured | Adopted | No feedback in initial hardware |
| 270°, 360° position servos and steppers via future drivers | Planned | Hardware-dependent calibration and feedback |
| EEPROM-emulated config save only on explicit user action | Adopted | Minimize flash wear |
| Open SoftAP on EVERY boot for 10 min, no web login, mDNS and clickable IP | M3 prototype | Local-first network without router IP lookup |
| No cloud requirement | Adopted | Autonomous local operation |
| `/api/v1` stable API for browser/HA/Android/iOS | Adopted | Unified integration boundary |
| MQTT Discovery, sectors, tides, night control | Planned | Do not jeopardize first hardware test |
| HTTPS/certified secure auth and signed OTA | Future release | Not in prototype firmware |

## M3.1 decisions (2026-10-26)

- Fix ESP8266 EEPROM API mismatch (`begin()` returns void, check `length()`).
- During provisioning, join STA without dropping setup SoftAP, exposing the
  actual DHCP IP through unauthenticated status/UI, avoiding Fritzbox lookup.
- Keep the open setup AP active for 180 seconds after home-WLAN join in v0.4.1.
  Full product still requires a physical setup trigger and authentication.
- The initial USB flash remains mandatory; follow-up prototype updates may
  upload a chosen `reefsweep-d1-mini-*.bin` through the local HTTP API.
- No custom ESP8266 bootloader or A/B rollback is claimed. Use built-in eboot.
- GitHub Releases are a *future distribution channel*, not an automatic
  firmware source in the current application.
- No interoperability protocol or code from competitor products required.
- Signature checking and hardware/firmware release attestation are REQUIRED
  before any customer-facing network firmware update feature.

## v0.4.1 prototype simplification

- No login on AP or web UI/API. Future app login by email/Google is a separate product step.
- AP is open for 10 minutes following every device restart, with or without home WiFi, then switches off. Restart to reopen AP. Use only in private environments.
- Unauthenticated OTA requires an isolated trusted home LAN, servo OFF and AP closed.

## Current prototype override (0.6.1-dev)
- Setup-AP is open for ten minutes, and web UI/API need no login.
- OTA requires physical USB serial authorization (`ota`) for five minutes.
- Security-sensitive production functions require signed firmware and stronger provisioning.
