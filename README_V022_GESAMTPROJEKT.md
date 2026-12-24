# ReefSweep v0.7.1-dev – Komplettprojekt / Optimierung der Live-Position

**Enthält die vollständigen Quellen**, nicht nur einen Änderungspatch: alle bereits vorhandenen Wemos-D1-Servo-/Stepper-Varianten, Android-Flutter-App, Browser, OTA, Tests und interaktive Architektur.

## Neu

- 4-Hz-Sollwinkel-Übertragung ausschließlich auf sichtbarer Motorübersicht von App und Browser, über `GET /api/v1/live`. Keine ständigen großen `/status`, `/device`, `/zones`, `/service`-Abfragen mehr.
- Flutter animiert den Winkelmarker sanft zwischen bestätigten Sollpositionen; bei Aussetzern Status *veraltet* und Rückfallintervall.
- Anfrage-Serialisierung je Host in Flutter, kein Überlappen in Browser, bewusste Fehlerdrosselung.
- Geräteliste, mDNS, Einstellungen und Diagnose werden einmalig beziehungsweise auf Nutzeraktion geladen.
- Neue API-Capability `live_position=true`; `api_minor=2` für reine additive JSON-Erweiterung.
- Neuer Flutter-Live-API-Test, Native-Performance-Regressionen, interaktive vollständige HTML-Istarchitektur.
- Flutter-Version `0.1.8+9`, Firmware `0.7.1-dev`. **Protobuf ist noch nicht implementiert.**

## Vollständige Tests auf Windows (Git Bash)

```bash
cd /c/GIT_JB/ReefSweep
bash scripts/test-all.sh
bash scripts/pio.sh run -e d1_mini
bash scripts/pio.sh run -e d1_mini_servo_d8
bash scripts/pio.sh run -e d1_mini_stepper
cd apps/reefsweep_flutter
flutter pub get
flutter analyze
flutter test
flutter build apk --debug
```

## Firmware flashen – passend zur Hardware

```bash
cd /c/GIT_JB/ReefSweep
bash scripts/pio.sh device list
# Standard-Servo an D5:
bash scripts/pio.sh run -e d1_mini -t upload --upload-port COM9
# Alternativ: Servo D8:
bash scripts/pio.sh run -e d1_mini_servo_d8 -t upload --upload-port COM9
# Alternativ: TMC2209 Stepper (HIL offen):
bash scripts/pio.sh run -e d1_mini_stepper -t upload --upload-port COM9
```

`COM9` ist ein Beispiel und muss durch den tatsächlichen Port ersetzt werden. Servo D8/GPIO15 ist ein Boot-Strapping-Pin und darf beim Einschalten nicht nach HIGH gezogen werden. Den Stepper nie ungeprüft mechanisch belasten; sensorloses StallGuard-Homing hat keine sicherheitsgerichtete Endlagenerkennung und ist ab Werk deaktiviert.

**Wichtig:** Die neue App verwendet `/live` nur, wenn die Firmware es in `/device` meldet. Nach dem Flashen Geräteübersicht/Applikation neu öffnen oder App erneut starten, damit die Fähigkeitsliste erneuert wird.

## Verifikation und Links

- Interaktive Architektur: [docs/ARCHITECTURE_CURRENT.html](docs/ARCHITECTURE_CURRENT.html) (offline per Doppelklick).
- Performance, Abfragebudgets und Grenzen: [docs/PERFORMANCE_AND_POLLING_022.md](docs/PERFORMANCE_AND_POLLING_022.md).
- Firmware-API: [docs/API.md](docs/API.md).
- Stepper-Verdrahtung: [docs/STEPPER_TMC2209_BRINGUP.md](docs/STEPPER_TMC2209_BRINGUP.md).

Automatisierte Hosttests werden hier ausgeführt; echte ESP8266-/Flutter-Builds und ein reproduzierbarer WLAN-HIL-Test müssen anschließend auf der realen Windows-/Hardwareumgebung erfolgen. Keine Git-Aktionen und kein Flashvorgang wurden automatisch ausgeführt.

## Performance auf dem realen ESP messen

```bash
cd /c/GIT_JB/ReefSweep
python scripts/benchmark_live.py 192.168.178.101 --samples 100 --csv live-latency.csv
```

Der Benchmark ruft keine Motorbefehle auf. Er prüft nur die GET-/live-Latenz mit maximal vier sequenziellen Anforderungen pro Sekunde; die IP ist bei Bedarf anzupassen.
