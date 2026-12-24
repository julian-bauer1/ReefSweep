## 0.9.4-dev / 0.2.9+19 - Stepper boot capability-order fix (031)

- Loads persisted TMC2209 service/travel parameters before controller initialization so 270/360 degree configurations report the correct motor capability envelope during boot.
- Preserves preloaded stepper service parameters inside the TMC adapter initialization instead of replacing them with 180 degree defaults.
- Adds a regression source contract for the initialization order that previously caused `FATAL: motor controller initialization failed` before Wi-Fi startup.

## 0.9.3-dev / 0.2.9+19 - Profile and zone interaction fixes (030)

- Fix Stepper profiles beyond ±90° being stored but rejected by the generic controller; profile/zone application now validates against motor capabilities.
- Allow configured profiles to be deleted back to an unconfigured slot with deterministic fallback selection; schedules referencing the removed profile are cleared.
- Add draggable zone-boundary handles to the shared Flutter zone arc, including a distinct ±180° full-circle seam.
- Treat temporarily empty numeric zone fields as an editing state instead of an immediate validation error.
- Increase the 24-hour schedule boundary hit targets and keep handles visually above ticks/current-time markers.
- Expose profile deletion in the device web UI as well as Flutter.

## 0.9.2-dev / 0.2.8+18 - Flutter verification fixes (029)

- Fixed all analyzer findings reported by the real Flutter toolchain after 028.
- Updated stale extended-travel widget tests to the 028 contract: 270 degrees total travel is -135..+135; maximum configured travel remains 360 degrees.
- Made app-preference persistence tests backend-independent while production keeps `SharedPreferencesAsync`.
- Added stable widget keys for profile-card navigation and pending save confirmation instead of relying on fragile text hit-testing.
- Updated the profile screenshot helper to the current per-zone speed model.
- Firmware and motor behavior unchanged from 028.

## 0.9.2-dev / 0.2.7+17 - Configurable stepper travel (028)

- Removed the inherited fixed +/-90-degree limit for the TMC2209 stepper.
- Added persisted developer setting `travel_deg`, valid from 90 to 360 degrees total travel; legacy service records migrate as 180 degrees.
- 270 degrees maps to -135..+135; 360 degrees maps to -180..+180. Servo remains fixed at +/-90 degrees.
- Homing endpoints, motor capabilities, planner safety limits, profiles and shared zone plan now use the configured stepper travel.
- Flutter and embedded web UI render the actual mechanical sector dynamically instead of substituting a linear extended-travel view or fixed semicircle.
- Added regression coverage for 270/360-degree envelopes, persistence and dynamic Flutter/web rendering.

## 0.9.1-dev / 0.2.6+16 - UI consistency and schedule handles (027)

- Shared `ReefUi` layout tokens for page spacing, cards, fields, buttons and typography.
- Removed redundant `Aktivität` tab from the root overview.
- Added explicit spacing between zone-symbol and boundary fields in the shared zone plan.
- Added draggable schedule transition handles directly on the 24-hour clock, snapped to 15 minutes.
- Boundary dragging moves both adjacent windows atomically and preserves complete, non-overlapping schedules.
- Unified high-traffic page paddings and section headings; removed explicit clock font override.
- Firmware unchanged from 026E.

## 0.9.1-dev / 0.2.5+15 - TMC2209 VACTUAL homing test (026E)

- SmartCalibration/Homing uses the TMC2209 internal `VACTUAL` pulse generator; normal ReefSweep motion remains STEP/DIR.
- Homing speed range expanded from 250–1500 to 250–6400 STEP/s.
- Default homing speed for fresh settings is 3200 STEP/s (1 rps at the default 3200 steps/rev).
- Homing ramps from 400 STEP/s in 400 STEP/s increments every 25 ms instead of jumping directly to the target speed.
- `SG_RESULT` is sampled every 30 ms while UART health is verified on every sample; three consecutive low samples remain required for stall acceptance.
- Homing log now includes commanded STEP/s and TSTEP.
- Travel safety is accounted from commanded VACTUAL motion and remains limited by `home_max_steps`, the 8000-step hard cap and the 30 s timeout.
- This is a hardware tuning build; DIAG-pin based stall detection remains an optional future refinement requiring an extra wire.

## 0.9.0-dev / 0.2.4+14 - Online/Offline in device view (026D)

- Opened device view now shows the current App-to-ESP reachability as `Online` / `Offline` directly below the device name.
- Existing `/status` and `/live` requests are reused; no additional polling or background work was added.
- Three consecutive live-request failures mark a visible device offline; the next successful response restores online immediately.
- Device overview and activity wording is consistently `Online` / `Offline`.
- TMC UART status remains a separate ESP-to-driver diagnostic and is not used for App-to-ESP connectivity.


## 0.9.0-dev / 0.2.3+13 - SGTHRS default fix (026B)

- TMC2209 SmartCalibration default `sg_threshold` changed from `0` to `50`.
- Existing persisted service settings with legacy `sg_threshold=0` are upgraded in RAM to `50`.
- Service validation now accepts only `sg_threshold` values `1..255`; automatic homing remains disabled by default.
- Flutter demo/developer defaults use the same value (`50`).
# 026 - Gemeinsamer Zonenplan (Pruefkandidat)

- Firmware 0.9.0-dev / Flutter 0.2.3+13 / API minor 4 / Profil-Schema 3.
- Ein kanonischer Zonenplan mit abgeleiteten, validierten Profilprojektionen.
- Aktivierung, Geschwindigkeit, Pausen, Beschleunigung und Profilsymbol bleiben individuell.
- Gemeinsamer Editor in Flutter und Web; keine profilspezifische Geometrie mehr.
- Revision, explizite Bestaetigung, atomare Validierung aller Profile und letzter-aktiver-Zone-Schutz.
- V1/V2-Migration mit exakter Sicherung des Originalprofildatensatzes und Pruefsperre
  fuer abweichende Altprofile; Kalibrierung bleibt geraeteweit.
- Native, API-, Persistenz-, JS- und Browserregressionen erweitert.
- Flutter-/APK- und ESP-Cross-Builds nicht ausgefuehrt: keine vollstaendige Freigabe.

# 0.8.1-dev / App 0.2.2+12 - Zonen und Symbole (2026-10-30)

- Gemeinsamen Profil-Geschwindigkeitsregler entfernt. Die Zonenwerte sind die einzige Geschwindigkeitsvorgabe.
- Direkte individuelle Geschwindigkeitsfelder im Profileditor; vorhandene Werte und aktive Masken bleiben erhalten.
- Acht frei wählbare Symbole für Profile und einzelne Zonen, ohne Tag-/Nacht-Bindung.
- Identische Symbol-IDs in Flutter, Firmware und Geräte-Weboberfläche; neutraler Standard Wellen.
- Profil-Speicherformat v2 mit CRC-geprüfter v1-Migration, einschließlich Zeitplan und individueller Geschwindigkeiten.
- Keine zusätzlichen permanenten Migrationspuffer: alter/neuer Lesepuffer teilen sich einen Union-Speicher.
- Ältere Firmware deaktiviert in der App die noch nicht unterstützte Symbolauswahl mit Updatehinweis.
- Symbol-/Namensänderungen setzen auch im Demo-Modus die laufende Bewegung nicht zurück.
- Native/HTTP/Speicher-/Webregressionen erweitert, elf neue Flutter-Tests zur lokalen Ausführung.
- Prüfgrenzen: kein Flutter-/Android-/ESP8266-Cross-Build und keine echte Hardwareabnahme in dieser Umgebung.

# App 0.2.1+11 – einheitliches Theme (2026-10-30)

- Globaler Hell-/Dunkel-Schalter in Einstellungen, persistent via SharedPreferencesAsync.
- Profilübersicht, 24-Stunden-Uhr, Editor und Zonen sowie bisherige Seiten übernehmen die aktive App-Palette.
- Semantische Oberflächen-, Text-, Fehler- und Zeichenfarben statt fest verdrahtetem Light-Theme.
- Neue Flutter-Tests für Umschalten, Persistenz und Vererbung; lokal auszuführen. Firmware unverändert.

# 0.8.0-dev / App 0.2.0+10 – Profile und Zeitplan (2026-10-30)

- Vier vollständige Drehprofile, aktive zusammenhängende Zonen und täglicher
  Zeitplan mit acht Fenstern einschließlich Mitternacht.
- Native Flutter- und Geräte-Weboberfläche mit Profilkarten, Editor,
  24-Stunden-Kreis und Zeitstrahl; API v1.3 mit eindeutig adressierten Profilen.
- Kontrollierte Profilübergänge ohne Winkelsprung oder impliziten Motorstart;
  Vorrang für OFF/Pause, manuell, Fütterungspause und Kalibrierung.
- NTP-Zeit Europe/Berlin, definierter Rückfall ohne Uhrzeit und Weiterbetrieb
  der synchronisierten Uhr bei WLAN-Verlust.
- Bestehender M6-EEPROM-Datensatz erhalten, zusätzliche CRC-Profilpersistenz,
  explizite Rückmeldung über noch nicht bestätigte oder fehlgeschlagene Saves.
- Kompakte Live-Revision und atomare Zonen-/Grenzenantwort gegen veraltete oder
  zwischen Profilen gemischte Clientansichten.
- Profil-, Zeitplan-, Speicher- und echte HTTP-Handlerintegrationstests;
  native App-/Browserprüfungen und ESP8266-Cross-Builds im Testbericht 023.

## v0.6.5-dev – Android host scaffold recovery (2026-10-27)

- Captured the user-confirmed Flutter 3.47.8 results: analyzer clean, seven
  Flutter tests passing, but APK blocked on missing `android/app/build.gradle`.
- Found that the uploaded ZIP omitted both the native Android host project and
  Flutter project metadata; local Gradle files cannot be conclusively inspected.
  Flutter 3.47.8 does support Kotlin DSL: its missing `build.gradle` fallback
  occurs when no app-level Gradle build file is found.
- Added safe `scripts/repair_android.py --repair` to regenerate Android host
  files with the locally installed Flutter SDK, back up existing `android/`,
  apply LAN manifest settings and preserve Dart code.
- Added Python host tests, recovery guide and ignore rules for Flutter/Gradle
  output and local signing information. Track `pubspec.lock` for consistency.
- No firmware changes. APK build still requires a local Windows Flutter run.

## v0.6.4-dev – Flutter Android initial-build fixes (2026-10-27)

- Fix type errors in Flutter semicircle labels (explicit double angles).
- Replace auto-generated `MyApp` counter widget test with real ReefSweep arc test.
- Remove unused import and Flutter 3.47 deprecation in the zone editor.
- Resolve model/API lint warnings and document Android bootstrap.
- Firmware/API unchanged from v0.6.3-dev; this is an app-only fix.
- Flutter/Android build not executable in the packaging environment; user must
  run `flutter analyze`, `flutter test`, and the real APK build on Windows.

## 0.6.3-dev – Flutter device contract (27.10.2026)

- Added `GET /api/v1/device`: stable device identity and motor capabilities for native Flutter clients; existing endpoints unchanged.
- mDNS `_reefsweep._tcp` continues advertising the device.
- No credential collection, cloud dependency or production OTA authorization added.

## 0.6.2-dev – M6 Zonen-API und Bewegungsdiagnose repariert (kein Release)

- Fixed invalid JSON returned by `GET /api/v1/zones`: missing closing root brace.
- Extracted the response serializer to native-tested C11 `reef_zones_status_json()`.
- Improved browser recovery when zone requests fail; full grey arc still shows
  the commanded motor position and automatically retries the request.
- Corrected `MANUAL` motion status: `MOVING_TO_TARGET` / `HOLDING_TARGET`
  rather than misleading sweep-planner `STOPPED`.
- Added real JSON decoding contract tests and an end-to-end core motor command
  test for Start, Pause, Manual, Auto resume and target movement.
- Kept EEPROM, saved Wi-Fi, motor hardware abstraction, user UI and AP/OTA
  policy unchanged. Hardware commissioning remains open.

## 0.6.1-dev – Setup ohne Passwort (Prototyp)

- Setup AP is now OPEN for its existing 10-minute boot window.
- Removed HTTP Basic password requirement for UI and API.
- OTA now requires physically issued USB serial command `ota`: one upload
  within five minutes, home Wi-Fi connected, AP off and motor disarmed.
- Kept existing M6 EEPROM record size/layout so stored Wi-Fi and zones survive.
- Updated browser OTA readiness and documentation/tests.

# ReefSweep – engineering log

## 0.6.0-dev — M6 cleanup (not a release)

- Frozen the visible 0.5.9 customer behavior: 180-degree arc, 1–6 zones,
  Play/Pause, feed pause, manual control, debug/calibration and Wi-Fi status.
- Removed legacy favorites/profiles and old HTTP routes. `/api/v1/zones` is
  now the sole zone API (GET/POST), with speed derived from first zone.
- Introduced `ReefMotor` capabilities, physical feedback and optional reference;
  unreferenced or faulting feedback-equipped steppers cannot run.
- Defined one prerelease EEPROM schema and CRC. Old prototype settings are
  deliberately not migrated; first flash provisions a per-device secret.
- Setup AP now uses WPA2; all web endpoints use HTTP Basic authentication.
- OTA checks authentication, network state, disarmed drive and ESP8266 image
  marker, but **is not cryptographically signed**.
- Separated the HTML source in `web/index.html`, with reproducible generation.
- Removed startup warning notice; successful notifications are transient;
  the valid-zone message hides 10 seconds after saving and stays hidden
  during background polling until the next user edit.
- Added encoder/stepper contract test and CRC-persistence tests.
- Consolidated development docs and added native CI.

### Still external to this development snapshot

- Hardware commissioning: real current, servo angle, load, supply, PWM jitter,
  WLAN under motion and OTA/USB recovery.
- Production firmware signature verification and ESP32-C3 A/B rollback.
- Hardware-specific AS5600 + TMC2209 driver and STEP/DIR real HIL.

## 026A - TMC2209 UART diagnostics
- `stepdiag` reports the raw TMCStepper connection result and ReefSweep UART/fault state.
- Successful probes print IFCNT, IOIN, GSTAT and DRV_STATUS before and after driver configuration.
- Startup text points explicitly to the serial `stepdiag` command.
- Runtime UART loss now emits a diagnostic connection result before the existing safe shutdown path.

## 026C - TMC2209 StallGuard homing correction
- StallGuard4 homing now uses the documented compare rule `SG_RESULT <= 2 * SGTHRS`.
- Removed the former fixed `+20` free-running gate that prevented low-SG motors from ever referencing.
- Requires three consecutive free samples before accepting three consecutive stall samples.
- Added serial homing diagnostics with steps, SG_RESULT, compare limit and min/max values.
- Fresh-install SGTHRS starting default changed from 50 to 5; existing saved service values remain untouched.
