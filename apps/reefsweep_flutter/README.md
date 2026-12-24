## Einheitliches App-Theme (0.2.1+11)

Der Schalter **Einstellungen → Dunkles Design** ändert die Darstellung
sofort auf allen Seiten. Die Auswahl ist lokal persistent.
Profile, 24-Stunden-Uhr und Profileditor nutzen jetzt das globale Theme.
Firmware unverändert. Siehe `../../README_THEME_024.md`.

# ReefSweep Flutter (Android first, iOS later)

**A real Flutter app, not a browser wrapper or WebView.** Independent home screen,
local DNS-SD discovery `_reefsweep._tcp`, persistent device list by stable device ID,
4-Hz commanded-position telemetry only on visible motor overview, play/pause, motor off, manual positioning and 1–6 zone editor.
Dedicated demo mode is clearly marked; it never sends motor commands.

## Requirements

- Flutter stable + Android Studio / Android SDK, Flutter SDK on PATH
- Android device with USB debugging enabled
- ESP8266 ReefSweep `0.8.0-dev` for profiles and schedules. Older `0.7.1-dev`
  remains usable for its original live-position functions; the new pages require
  `capabilities.profiles=true` and `capabilities.schedule=true`.
- Smartphone and ReefSweep on the same main Wi-Fi/LAN; do not use guest isolation.

## Bootstrap once, on Windows Git Bash or PowerShell

```bash
cd apps/reefsweep_flutter
flutter create --platforms=android --org io.reefsweep .
python scripts/configure_platforms.py
flutter pub get
flutter analyze
flutter test
flutter run
```

`flutter create .` creates native Android scaffolding. In older ZIPs that folder
was not included. For a missing or inconsistent Gradle setup, use
`python scripts/repair_android.py --repair` to regenerate it from the local
Flutter SDK without replacing Dart files. See `ANDROID_BUILD_RECOVERY.md`.
After a successful Windows APK build, commit the generated Android sources.

For iOS later, on a Mac with Xcode: `flutter create --platforms=ios --org io.reefsweep .`
then `python scripts/configure_platforms.py`.

For APK: `flutter build apk --debug`; output `build/app/outputs/flutter-apk/app-debug.apk`.
For Android Play Store later: configure upload signing / app id, use
`flutter build appbundle --release` and complete Play Console testing.

## Current contract and limitations

- Identity `/api/v1/device` must be present; old 0.6.2-dev firmware builds without
  this route need reflashing.
- HTTP in local LAN is unencrypted/unauthenticated for prototype only; never
  port-forward or expose to the internet. Production pairing/auth not finished.
- mDNS auto discovery works on same LAN; manual IP is available as fallback.
- App stores alias/last address locally. Discovery updates the address by ID.
- Zones are applied live and `/save` requested. Firmware may delay Flash writing.
- The single motor/servo position is a *commanded* value unless feedback is reported.
- Servo calibration, firmware update and TMC2209 service controls are implemented in the app; hardware verification of the new Stepper variant is still outstanding.
- No real Android/Flutter build was executed in the assistant environment:
  Flutter and Android SDK are not installed. Run the commands above to validate.
- No data leaves your LAN by design, except external dependency downloads by
  the developer toolchain and optional store distribution.

Read `../../docs/APP_PLAN.md` for the release roadmap.

## Flutter 3.47+ bootstrap note

The tracked `test/widget_test.dart` is a ReefSweep arc widget test, **not**
Flutter's default MyApp counter test. If you generated Android files from an
older project copy, replace that generated test with the tracked test or
apply the `v0.6.4` patch. `flutter create` must not leave a `MyApp` test.

`flutter analyze` and `flutter test` are required before `flutter build apk --debug`.
The assistant's build environment does not include Flutter/Android SDK; the
patch was checked against the errors reported by Flutter 3.47.8 on Windows.

## First APK build recovery

With Flutter 3.47.8 on Windows, `flutter analyze` and `flutter test` both
passed, but the initial APK build failed when Flutter looked for a missing
`android/app/build.gradle` rather than `build.gradle.kts`. The user-provided
ZIP did not include the native `android/` host project. Refer to
[`ANDROID_BUILD_RECOVERY.md`](ANDROID_BUILD_RECOVERY.md) and run:

```bash
python scripts/repair_android.py --repair
flutter clean
flutter pub get
flutter build apk --debug
```

This repair workflow is covered by Python host tests. Actual application build
and test evidence for this snapshot is in `../../docs/TEST_REPORT_PROFILES_023.md`.

## Current live telemetry (v0.2.0+10)

Only the visible motor device overview polls `/api/v1/live` at a maximum
of 4 Hz. HTTP requests to the same device are serialized; status, settings
and zones refresh on open, after user actions, on a changed profile revision,
and by explicit request. A failed revision refresh is retried without losing
the pending change token.
The UI animates the **commanded** angle only; no physical servo position
feedback is implied. See `../../docs/PERFORMANCE_AND_POLLING_022.md`.

Run `flutter analyze && flutter test && flutter build apk --debug` on Windows.
The package includes the complete sources. Flutter 3.47.5 / Dart 3.13.4 were
used for the supplied automated software checks.


## Profile & 24-Stunden-Zeitplan (0.2.0+10)

Die Geräteübersicht öffnet über **Profile & Zeitplan** vier Profilplätze. Jeder
Platz speichert Name, vollständige Zonengeometrie, Geschwindigkeiten, Pausen,
Beschleunigung und einen zusammenhängenden aktiven Zonenbereich. Die
Geschwindigkeit auf Profilkarten entspricht den tatsächlich aktiven Zonen.
Globale Kalibrierung und Motorserviceparameter bleiben Geräteeinstellungen.

Der Zeitplan bietet einen 24-Stunden-Kreis, einen Zeitstrahl und bis zu acht
Zeitfenster. **Tag 08–20 Uhr / Nacht 20–08 Uhr** steht als Vorlage bereit, sobald
zwei Profile eingerichtet sind. Erst **Zeitplan speichern** überträgt den Entwurf.
Ein aktiver Plan muss alle 1440 Minuten ohne Lücke oder Überlappung abdecken.
Manuelle Profilwahl schaltet den Zeitplan aus, startet jedoch keinen Motor.

Die Firmware führt den Tagesplan selbständig in Europe/Berlin einschließlich
Sommer-/Winterzeit aus. Nach einem Kaltstart wartet sie auf eine gültige
Netzwerkzeit; die App zeigt die Gerätezeit ausdrücklich **beim letzten Abruf**.
Profile/Plan werden beim Öffnen, auf Benutzeraktion und begrenzt zur Bestätigung
eines Speichervorgangs abgefragt. Die Motorübersicht aktualisiert größere
Snapshots nur, wenn der kleine `/live`-Revisionstoken sich ändert. Fehlgeschlagene
Snapshot-Updates werden gedrosselt erneut versucht. Die atomare `/zones`-Antwort
verhindert gemischte Geometrie beim gleichzeitigen Profilwechsel.

Ein akzeptierter HTTP-POST ist zunächst nur im RAM wirksam. Die App bestätigt
**dauerhaft gespeichert** erst nach einer frischen Geräteantwort ohne
`save_pending` oder `save_failed`. Fehler bei der Bestätigung bleiben sichtbar;
Flashfehler lassen sich ausdrücklich erneut speichern. Der Demo-Modus benötigt
keine HTTP-Verbindung und simuliert Profilwechsel, Fütterungspause, Uhrgrenzen und
Kalibrierungsfolgen.

Zusätzliche Prüfungen: `test/profiles_test.dart`, `test/profiles_widget_test.dart`
und `test/profiles_failure_test.dart`. Optionale tatsächliche Flutter-Screen-Renderings:

```bash
# Den Wert auf den eigenen Flutter-SDK-Pfad setzen:
REEFSWEEP_FLUTTER_SDK=/pfad/zu/flutter flutter test tool/capture_profiles_test.dart
```

Die PNGs entstehen unter `build/profile-previews/`. Die Schriftdateien stammen
für diese optionalen Test-Renderings direkt aus dem verwendeten Flutter SDK.
