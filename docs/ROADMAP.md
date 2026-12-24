# ReefSweep roadmap after M6

- **Freeze:** v0.5.9 feature baseline and M6 internal cleanup; no public release.
- **M6 host checks:** native C/Cpp, UI, settings, motor capabilities, API tests.
- **M6 HIL acceptance (open):** ESP8266 toolchain and real servo/wifi/OTA.
- **H1 stepper breakout:** compare NEMA 8/11 motors, TMC2209, AS5600 output
  angle, bearing, hard stops and the cable-safe ±90° mechanical envelope.
- **H2 integrated board:** ESP32-C3-MINI, protected power input, driver,
  motor connector, encoder, physical service/recovery button.
- **App/HA:** common local API; Home Assistant discovery and Android/iOS
  can share device capabilities, modes and zone API.
- **Product release gate:** signed firmware/secure update, protected access,
  HIL validation, fault handling, electrical compliance and rollback.
