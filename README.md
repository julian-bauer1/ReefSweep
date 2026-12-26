# ReefSweep – Firmware 0.9.8-dev und Android 0.2.11+21
**D1 mini und TMC2209** · [Testplan 0.9.6, USB-Log und App-Einrichtung](docs/Test096.md). Start nur nach Freigabe am Gerät. Bei Automatik fährt die Referenzierung über den Profilbereich hinaus.
**0.9.8-dev** – [USB-Test mit abgeschaltetem WLAN](docs/Test098.md)
**0.9.7-dev** – [UART-Wiederholung und Timerdiagnose am Prüfstand](docs/Test097.md)


**Neu in 030:** Stepper-Profile mit erweitertem Verfahrbereich werden jetzt auch in der generischen Controller-Schicht gegen die tatsächlichen Motorgrenzen statt hart gegen ±90° geprüft. Profile können wieder auf „nicht konfiguriert“ zurückgesetzt werden; gemeinsame Zonengrenzen sind direkt im Kreis verschiebbar, leere Grenzfelder werden als Eingabe-Zwischenzustand akzeptiert und die Zeitplan-Handles haben größere Touchflächen. Siehe [README_PROFILE_ZONE_FIXES_030.md](README_PROFILE_ZONE_FIXES_030.md).

**Neu in 028:** Der TMC2209-Stepper hat einen in den Entwickleroptionen konfigurierbaren mechanischen Gesamt-Verfahrwinkel von **90–360°**. 270° werden als -135° bis +135° abgebildet; Homing, Zonen/Profile sowie Flutter- und Web-Kreisbogen folgen diesem Bereich dynamisch. Bestehende Geräte bleiben nach dem Update zunächst bei 180°. Siehe [README_STEPPER_TRAVEL_028.md](README_STEPPER_TRAVEL_028.md).

**Neu in 027:** vollständiger UI-Konsistenz-Pass mit gemeinsamen Abstands-, Karten-, Feld- und Typografie-Tokens; redundanter Startseiten-Tab „Aktivität“ entfernt; gemeinsamer Zonenplan mit sauberem Feldabstand; Übergänge im 24-Stunden-Kreis lassen sich direkt über Handles im 15-Minuten-Raster verschieben. Firmwarebasis war 0.9.1-dev. Siehe [README_UI_KONSISTENZ_027.md](README_UI_KONSISTENZ_027.md).

**Neu in 026E:** SmartCalibration/Homing des TMC2209 nutzt den internen `VACTUAL`-Pulsgenerator statt loop-getakteter STEP-Pulse. Damit ist die Referenzgeschwindigkeit unabhängig von WLAN-/Mainloop-Latenzen. Der Entwicklerbereich erlaubt zum Tuning 250–6400 STEP/s; normale ReefSweep-Bewegungen bleiben STEP/DIR. Siehe [README_TMC_HOMING_VACTUAL_026E.md](README_TMC_HOMING_VACTUAL_026E.md).

**Neu in 026D:** Die geöffnete Dreheinheit zeigt direkt unter dem Gerätenamen den App↔ESP-Status **Online/Offline**. Dafür werden ausschließlich vorhandene Status-/Live-Abfragen verwendet; es gibt kein zusätzliches Polling. Siehe [README_ONLINE_STATUS_026D.md](README_ONLINE_STATUS_026D.md).

**Neu in 026: ein gemeinsamer Zonenplan pro Dreheinheit.** Zonenanzahl, Grenzen
und Zonensymbole gelten fuer alle Profile; aktive Zonen, Geschwindigkeit je Zone,
Pausen und Beschleunigung bleiben profilbezogen. Keine privaten Zonenplaene.

**Pruefkandidat, noch keine vollstaendige Freigabe:** Host-/Browserpruefungen sind
ausgefuehrt; Flutter-/APK- und ESP-Zielbuilds sowie echte Hardwarepruefung fehlen.
Siehe [README_GEMEINSAME_ZONEN_026.md](README_GEMEINSAME_ZONEN_026.md) und
[Pruefbericht](docs/TEST_REPORT_GEMEINSAME_ZONEN_026.md).

**In 025 eingefuehrt:** ausschließlich individuelle Zonengeschwindigkeiten, frei wählbare
Profil- und Zonensymbole, Speicherung im Gerät und Migration vorhandener Profile.
**Firmware und App aktualisieren.** Anleitung und Prüfgrenzen:
[README_ZONEN_SYMBOLE_025.md](README_ZONEN_SYMBOLE_025.md).

**In der App 024 eingeführt:** Einheitlicher Hell-/Dunkel-Modus über **Einstellungen → Dunkles Design**, gespeichert auf dem Smartphone; siehe [README_THEME_024.md](README_THEME_024.md). Der Hell-/Dunkel-Schalter bleibt auch in 026 erhalten.

**In 023 neu: vier Drehprofile und täglicher 24-Stunden-Zeitplan in Firmware, Flutter-App
und Geräte-Weboberfläche.** Einstieg, Bedienung, Update und Prüfgrenzen:
[README_PROFILE_ZEITPLAN_023.md](README_PROFILE_ZEITPLAN_023.md).

**Status:** Internal development snapshot; no public release. Functional baseline
frozen from v0.5.9. The current M6 EEPROM record is preserved; older pre-M6 prototype records are not imported.

## Hardware and workflow

- Current targets: Wemos D1 mini / ESP8266: Servo D5/GPIO14 (default), optional Servo D8/GPIO15 (boot strap LOW required), or TMC2209 stepper on D5/D6/D7 with UART on D1/D2; stepper HIL not yet completed.
- Servo power: external regulated supply matched to the servo; **shared ground**.
- Device boots disarmed unless the explicitly configured auto-resume is enabled.
- The profile extension preserves the existing M6 EEPROM record, including saved Wi-Fi,
  calibration and zones; it adds a separate CRC-protected profile/schedule record.
- On boot: **open** setup AP; it closes after verified home-Wi-Fi setup or the normal window if already connected, but remains available when no valid home Wi-Fi is present.
- Open `http://192.168.4.1/` with **no password or login**.
- The previous reserved device-secret bytes remain in the EEPROM record to avoid
  erasing configured Wi-Fi; the software no longer generates or uses a password.
- Configure your 2.4 GHz Wi-Fi, then use the clickable LAN IP displayed in the UI.
- The consumer UI is `/`; technical diagnostics and calibration are on `/debug`.

**M6 regression hotfix:** details and bench acceptance checklist: `docs/FIX_ZONE_REGRESSION_V062.md`.

## Build (Git Bash on Windows)

```bash
bash scripts/test-all.sh
bash scripts/pio.sh run -e d1_mini
bash scripts/pio.sh run -e d1_mini_servo_d8
bash scripts/pio.sh run -e d1_mini_stepper
# Flash only the connected and correctly wired device:
bash scripts/pio.sh run -e d1_mini -t upload
bash scripts/pio.sh device monitor -b 115200 --eol LF --echo
```

**Do not install the full-angle servo horn/pump load before mechanically
verifying its actual PWM travel.** `position_deg` is a commanded angle, not a
measured position on the current servo.

## Design

- `lib/reef_core`: C11 motion planner and 1–6 contiguous, nonoverlapping zones.
- `lib/reef_app`: state machine (auto, hold, feed pause, manual, calibration),
  motor-neutral control, live atomic zone updates, four rotation profiles and daily scheduler.
- `lib/reef_hal`: `ReefMotor` with capabilities and feedback contracts.
- `src/platform`: motor factory for three D1 variants, Servo PWM and TMC2209 HAL, Wi-Fi/web adapter, EEPROM persistence and small `/api/v1/live` response.
- `web/index.html`: single source of web UI. `scripts/generate_web_header.py`
  generates `src/platform/web_ui.h` and `docs/web_preview.html`.
- `tests`: native motion, settings, generic motor, UI and HTTP source regressions.

## Scope and known limits

- Valid M6 configuration migrates into profile 1; invalid or pre-M6 records reset to defaults.
- ESP8266 OTA remains a **prototype** function, physically unlocked by USB serial
  command `ota` for a single 5-minute window, while the setup AP must be closed,
  home Wi-Fi connected and the motor switched OFF. **RSA-2048/SHA-256 signatures are verified on-device** only when a release public key was compiled in; without that key, OTA is disabled. **TLS transport, secure pairing, secure boot, and rollback are not delivered.** Keep the device off the public internet.
- **Open AP/API means nearby users can control the motor during the 10-minute
  setup window**; use only on a controlled development bench.
- ESP32-C3 build is reference-only: no real motor or network HAL. TMC2209 stepper driver uses STEP/DIR/ENN and UART without AS5600; reference motion against the mechanical stop is not yet HIL validated.
- Build and test evidence for this snapshot is recorded in
  `docs/TEST_REPORT_PROFILES_023.md`; physical validation still requires the actual device.

Interactive as-built architecture: [`docs/ARCHITECTURE_CURRENT.html`](docs/ARCHITECTURE_CURRENT.html).
Detailed review: [`docs/CODE_AUDIT_2026-10-28.md`](docs/CODE_AUDIT_2026-10-28.md).
Live request budget and performance verification: [`docs/PERFORMANCE_AND_POLLING_022.md`](docs/PERFORMANCE_AND_POLLING_022.md).
Current docs: `docs/API.md`, `docs/ARCHITECTURE.md`,
`docs/SECURITY_OTA.md`, `docs/HARDWARE_AND_TESTS.md`,
`docs/VALIDATION.md`, `docs/ROADMAP.md`.
Historical pre-freeze materials are in `docs/archive/` and are non-normative.

## Native app (development)

`apps/reefsweep_flutter/` contains the native Flutter app source (no WebView).
The current version uses `GET /api/v1/device` for discovery identity and a compact `GET /api/v1/live` only when the motor overview is visible; settings and diagnoses load on demand. Bootstrap
the Android/iOS project with Flutter SDK as documented in the app README.
For the Windows Flutter 3.47 first-APK Gradle error, follow
[`apps/reefsweep_flutter/ANDROID_BUILD_RECOVERY.md`](apps/reefsweep_flutter/ANDROID_BUILD_RECOVERY.md);
`python scripts/repair_android.py --repair` safely regenerates Android files.
The native APK build must be run locally with Flutter and the Android SDK.

## Signed firmware updates (next firmware)

OTA distribution can use public GitHub Releases. See [docs/OTA_UPDATES.md](docs/OTA_UPDATES.md) for key provisioning, signing, app upload and security restrictions. The private signing key must remain outside this repository.
