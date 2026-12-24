# ReefSweep: vollständiger Quellstand v0.7.0-dev

Dieses ZIP enthält die **vollständigen Projektquellen** (Firmware, PlatformIO, C-Module, Weboberfläche, Flutter-App inkl. Android-Plattform, Tests und Dokumentation), **keine** kompilierte Binärdatei und bewusst **keinen** `.git`-Ordner oder lokale Build-Caches.

## Einstieg

- Firmware-Builds: `platformio.ini` mit `d1_mini` (Servo D5), `d1_mini_servo_d8` (Servo D8) und `d1_mini_stepper` (TMC2209 ohne AS5600).
- Hardwareanschluss und Ersttest: [docs/STEPPER_TMC2209_BRINGUP.md](docs/STEPPER_TMC2209_BRINGUP.md).
- Istarchitektur (offline interaktiv): [docs/ARCHITECTURE_CURRENT.html](docs/ARCHITECTURE_CURRENT.html).
- Prüfumfang und Grenzen: [docs/RELEASE_021_STATUS.md](docs/RELEASE_021_STATUS.md).
- USB-Testkommandos Stepper: `stepdiag`, `stepjog 20`, `stepjog -20`, `home`, `homecancel`; Servotests bleiben unverändert.

## Achtung zum Status

Die Quelltext-/Hosttests sind grün, **aber der reale TMC2209 ist noch nicht in Betrieb genommen**. Der projektweite Hardware- und Android-Build der v0.7.0-dev-Änderungen muss auf dem Windows-Rechner erfolgen. Sensorlose Referenzfahrt an einem harten Anschlag ist experimentell; als sichere Endlagenüberwachung einen unabhängigen Schutz einplanen. Servo D8 nur testen, wenn GPIO15 beim ESP8266-Boot LOW bleibt.

## Import

ZIP in ein neues Verzeichnis entpacken oder nach Sicherung selektiv in dein Arbeitsverzeichnis integrieren. Im bestehenden, noch uncommitteten Projekt nicht blind überschreiben. `bash scripts/test-all.sh` und die Builds nach `docs/RELEASE_021_STATUS.md` ausführen.
