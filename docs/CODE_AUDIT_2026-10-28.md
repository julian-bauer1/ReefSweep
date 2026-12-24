# ReefSweep – Quellcode- und Build-Audit (28.10.2026)

**Bezugsstand:** rekonstruierter Entwicklungsstand `task/signed-firmware-ota` nach den zuletzt eingespielten Patches 017/018. Die lokal installierte Windows-Arbeitskopie wurde nicht direkt gelesen; geringfügige Abweichungen sind daher möglich.

**Komponenten:** ESP8266-Firmware 0.6.5-dev, portable C11-Module, Windows/Git-Bash-Buildskripte, Python-/JavaScript-Tests, Flutter-App 0.1.6+7, Browser-UI sowie Release-/OTA-Skripte.

**Interaktive Istarchitektur:** [ARCHITECTURE_CURRENT.html](ARCHITECTURE_CURRENT.html).

## Vorgehensweise

- Quellbaum der aktuellen Projektkopie nach Komponenten und Schnittstellen geprüft: `src/`, `lib/`, `include/`, `scripts/`, `tests/`, `web/` und `apps/reefsweep_flutter/`.
- Nativen CMake-/Ninja-/CTest-Build, C++-Syntaxprüfungen für D1 mini/C3 und Windows-Zeitpfad, Browser-JavaScript, Python-Smoke- und Release-Signiertests ausgeführt.
- Sämtliche Python-Textzugriffe in den produktiven Skripten und Tests auf implizite Systemkodierung untersucht. Die Testkette zusätzlich mit `LC_ALL=C`, `PYTHONUTF8=0` ausgeführt (strenger als Windows-CP1252, da ASCII-Default).
- Versionsvertrag zwischen `include/reef/version.h`, Flutter-Demo, Web-Quellseite und generierter `web_ui.h` geprüft.
- Datenfluss/Identität von App über HTTP-API zum C-Controller, Motion Planner und PWM-HAL anhand der Implementierung sowie der vorhandenen Testfälle geprüft.
- Quellenbasierte Checks sind **kein** Ersatz für Flutter-Kompilierung oder Hardware-in-the-Loop.

## Behobene Befunde

| Kennung | Schwere | Befund | Korrektur | Regressionsnachweis |
|---|---|---|---|---|
| ENC-01 | **Build-Blocker (Windows)** | `Path.read_text()` ohne `encoding` nutzt die Windows-Codepage (oft CP1252). UTF-8-Zeichen in `src/platform/web_ui.h` erzeugten `UnicodeDecodeError` im Smoke-Test. | Alle Python-`read_text`/`write_text`-Aufrufe in Skripten und Tests verwenden explizit `encoding='utf-8'`. Der Test-Runner extrahiert Browser-JS ebenfalls explizit als UTF-8. | `tests/smoke_source_encoding.py` plus volle Suite unter ASCII-Default |
| ENC-02 | Robustheit | Einige Smoke-Tests verwendeten Pfade relativ zum aktuellen Arbeitsverzeichnis. | Repository-Wurzel aus `__file__` bestimmen. | Standalone-Aufrufe der Smoke-Tests außerhalb des Projektordners |
| VER-01 | Sichtbarer Funktionsfehler | Browser zeigte fest `Firmware 0.6.4-dev`, obwohl Geräte-Firmware `0.6.5-dev` ist. | Version wird aus `GET /api/v1/status` angezeigt, nicht aus einem hartkodierten HTML-String. Eingebetteten Header und Preview neu generiert. | `tests/smoke_version_contract.py` |
| VER-02 | UI-Konsistenz | Globale Flutter-Einstellungen zeigten noch `0.1.3 (Build 4)` trotz App `0.1.6+7`. | Veraltete statische Versionsbehauptung durch neutrale Entwicklungskennzeichnung ersetzt. | Versionsvertrag und Quelltextkontrolle |
| DEMO-01 | API-Parität | Bei manueller Fahrt meldete die Demo `motion_state=STOPPED`, die Firmware meldet `MOVING_TO_TARGET` bzw. `HOLDING_TARGET`. | Demo-Zustand an Firmware-Schwelle von 0,02° angepasst und Unit-Test aktualisiert. | `reef_demo_test.dart` (Flutter-Test auf Windows erforderlich) |
| WIFI-01 | Fehlleitende Meldung | Browser bezeichnete vorläufig angenommene WLAN-Zugangsdaten bereits als „gespeichert“ und zeigte für einen absichtlich offenbleibenden Setup-AP einen abgelaufenen Countdown. | Texte und AP-Statusanzeige berücksichtigen den verzögerten Verbindungs-/Speichervorgang. | Web-JavaScript-/HTML-Smoke-Tests |
| DOC-01 | Architektur / Dokumentation | README und Architektur behaupteten teilweise veraltete Entwicklungsstände bzw. eine Authentifizierung, die es noch nicht gibt. | Status, signiertes OTA, fehlender HTTP-Zugriffsschutz und Stepper-Abgrenzung präzisiert; interaktive Istarchitektur ergänzt. | `tests/smoke_architecture.py` |
| QA-01 | Dauerhafte Prävention | Neue Python-Dateien konnten denselben Kodierungsfehler wieder einführen; Firmware- und Demo-Version konnten auseinanderlaufen. | Explizite UTF-8- und Versionsprüfungen in `scripts/test-all.sh` aufgenommen. | Testkette hält bei erneuter Abweichung an |

**Nicht in diesem Audit erneut geändert:** CLI-Zahlenparser und Windows-`localtime`-Pfad; deren Korrekturen waren bereits Bestandteile der angewendeten Patches 017/018.

## Bewusst nicht als „fertig“ bewertet

1. **Flutter:** Die Dart-App kann in dieser Prüfungsumgebung nicht mit dem Flutter-SDK analysiert, getestet oder gebaut werden. Das vorhandene Windows-Setup ist dafür maßgeblich. Der geänderte Demo-Test muss dort laufen.
2. **ESP8266-Hardware:** Hosttests und syntaxgeprüfte Adapter sind nicht gleichbedeutend mit realen WLAN-, EEPROM-, Servo- oder OTA-Tests. Auf echter Hardware sind insbesondere Fehlkennwort, erneuter WLAN-Beitritt, Motor-AUS-Freigabe, Spannungsunterbrechung und signiertes OTA zu validieren.
3. **HTTP-Sicherheit:** Setup-AP offen, HTTP-Steuerung ohne Anmeldung oder TLS. Das ist **nicht verkaufsfertig**. Keine Portfreigaben oder Cloud-Exposition.
4. **Stepper/C3:** Der C3-Adapter ist eine Referenz-/Stub-Implementierung ohne funktionierenden Stepper-Treiber. Die ±270°-Demo ist eine UI-Vorbereitung, keine real fahrbare Firmwarefunktion.
5. **OTA-Recovery:** Signaturprüfung nur mit eingebautem öffentlichen Schlüssel, physische USB-Freigabe und kein abgesichertes Dual-Bank-Rollback. Kundenfähiger Wiederherstellungsweg fehlt.
6. **Veraltete Drittanbieter-Hinweise:** `flutter pub get` kann neuere Flutter-Pakete melden; Gradle/Android kann Kotlin-Plugin- und Java-Warnungen ausgeben. Diese externen Migrationshinweise wurden **nicht** durch blinde Versionssprünge oder Warnungsunterdrückung kaschiert.

## Build- und Verifikationsreihenfolge (Windows, Git Bash)

```bash
cd /c/GIT_JB/ReefSweep
bash scripts/test-all.sh &&
bash scripts/build-flash.sh --build-only &&
(
  cd apps/reefsweep_flutter
  flutter pub get &&
  flutter analyze &&
  flutter test &&
  flutter build apk --debug
)
```

Wenn die letzte Zeile erfolgreich ist, kann die aktuelle App auf Android neu installiert werden. Kein `git push`, kein Flashen und keine Veröffentlichung sind Teil dieses Patches.

## Dateien und Wartung

- `web/index.html` ist die **einzige** Quelle für die Firmware-Webseite. Änderungen anschließend mit `python scripts/generate_web_header.py` in `src/platform/web_ui.h` und `docs/web_preview.html` übertragen.
- `include/reef/version.h` ist die Firmware-Version. Das Demo-Firmwareprofil wird von `tests/smoke_version_contract.py` gegen diesen Wert kontrolliert.
- `apps/reefsweep_flutter/pubspec.yaml` enthält die App-Buildversion.
- `docs/ARCHITECTURE_CURRENT.html` ist eine **offline nutzbare**, in HTML/CSS/JS eingebettete Istarchitektur, kein Build-Artefakt und keine ausgelieferte Geräteseite.
