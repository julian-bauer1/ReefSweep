# ReefSweep v0.7.0-dev / Flutter 0.1.7+8 – Implementierungs- und Prüfstatus

## Enthalten

- Servo D5 (`d1_mini`) unverändert; Servo D8 als separate, ausdrücklich optionale `d1_mini_servo_d8`-Variante. GPIO15-Bootstrapping bei D8 beachten.
- Wemos D1 mini + TMC2209 (`d1_mini_stepper`) mit STEP/DIR/ENN, bidirektionalem SoftwareSerial-UART auf D1/D2, begrenztem USB-Jog, StallGuard4-Homing und eigenem EEPROM-Serviceprofil; **kein AS5600**.
- Smartkalibrierung mit festen, von normaler Fahrgeschwindigkeit unabhängigen `home_pps`; automatische Boot-Referenz nur bei vorher gespeicherter `auto_home`-Option und sinnvoller SG-Schwelle. Default **aus**.
- App erfasst `motor_kind`, Board-ID, API-Haupt-/Unterversion und Capabilities, zeigt motorabhängige Optionen und sperrt Sollbewegungen vor der Stepper-Referenz.
- Entwicklermodus: 10 Berührungen auf Firmware-Version innerhalb von 30 Sekunden ab dem 1. Tap, keine Hinweise/Zähler bei Tap 1–9, beim 10. Popup, Freischaltung im Gerät nur im RAM bis zum Reset; Einstellungen RAM-Übernehmen und explizite EEPROM-Speicherung.
- Legacy-Firmware mit API-v1 ohne `capabilities.service_parameters` nutzt weiterhin die bestehenden Standardfunktionen; neue Servicefunktion wird nicht optimistisch angenommen.
- Offline nutzbare Istarchitektur unter `docs/ARCHITECTURE_CURRENT.html` mit Abgrenzung zum noch nicht freigegebenen Stepper-Hardwaretest.

## Tatsächlich geprüft (auf dem Ausführungssystem)

- `scripts/test-all.sh`: **14/14 CTest-Gruppen** und alle Python-, Web-, OTA- und Syntaxchecks (inkl. TMC- und D8-Makropfade) erfolgreich. Ergebnisse sind **keine realen PlatformIO-Crossbuilds** und kein Hardwaretest.
- Die Ausgangsbasis hatte auf dem Windows-Rechner 47/47 Flutter-Tests, `flutter analyze` ohne Probleme und einen erfolgreichen ESP8266-Servo-Build (vor dieser neuen Erweiterung).

## Noch nicht hier ausgeführt / noch nicht validiert

- **PlatformIO-Crossbuild aller drei Varianten**: im hier bereitstehenden Container nicht ausführbar, in Windows/Git Bash durchführen.
- **Flutter-Analyse, Widget-Tests und Android-APK-Build des neuen Codes**: Flutter-SDK hier nicht installiert, unter Windows durchführen.
- **TMC2209-Hardware-/UART-Test, Strommessung, StallGuard-Homing und STEP-Timing**: Realhardware fehlt. Keine Hardwarefreigabe behaupten.
- Servo-PWM auf D8: auf Board-Boot- und elektrischem Verhalten mit realem Servo zu prüfen; D5 bleibt Default.
- Signiertes OTA auf echter Hardware, sichere Authentifizierung, Schutz gegen nicht autorisierten Netzwerkzugriff, unabhängige Endlage, Mehr-Umdrehungsbereich >180° sind keine fertigen Produktfunktionen.

## Reproduzierbarer Windows-Testlauf

```bash
cd /c/GIT_JB/ReefSweep
bash scripts/test-all.sh && \
  bash scripts/pio.sh run -e d1_mini && \
  bash scripts/pio.sh run -e d1_mini_servo_d8 && \
  bash scripts/pio.sh run -e d1_mini_stepper && \
  (cd apps/reefsweep_flutter && flutter pub get && flutter analyze && flutter test && flutter build apk --debug)
```

Bei einer fehlgeschlagenen Teilprüfung den Stacktrace sichern und keine neue Hardware damit betreiben. Keine Dateien in einem alten Git-Arbeitsverzeichnis überschreiben, bevor dessen nichtcommitteter Stand gesichert ist.
