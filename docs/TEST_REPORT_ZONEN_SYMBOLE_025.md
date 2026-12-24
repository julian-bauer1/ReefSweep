# Prüfbericht ReefSweep 025

Stand: 30.10.2026. Ausgangsbasis: Gesamtprojekt Theme 024.
Firmware: **0.8.1-dev**. Flutter-App: **0.2.2+12**.

## Umfang

Der gemeinsame Geschwindigkeitsregler im Profileditor wurde entfernt. Die
Geschwindigkeit jeder Zone ist die einzige fachliche Vorgabe für diese Zone.
Ein verbleibendes skalares API-Feld wird ausschließlich zur Abwärtskompatibilität
von Zone 1 abgeleitet; es überschreibt keine individuellen Werte.

Profil und bis zu sechs Zonen erhalten unabhängig auswählbare Symbole. Die IDs
0 bis 7 stehen für Wellen, Sonne, Mond, Blatt, Tropfen, Strömung, Fisch und Stern.
Symbole sind Metadaten, keine Betriebsarten. Hell-/Dunkel-Themes bleiben erhalten.

Die EEPROM-Profilbank wurde von Format v1 (608 Bytes) nach v2 (640 Bytes)
erweitert. Eine CRC-geprüfte Migration übernimmt bestehende Profile und Zeitfenster;
fehlende Symbole erhalten den neutralen Wert 0. WLAN und Kalibrierung liegen
weiterhin getrennt. Ein Downgrade auf alte Firmware versteht die neue Profilbank
nicht und ist daher kein sicherer Weg, die Profileinstellungen beizubehalten.

## Tatsächlich ausgeführte Prüfungen

| Prüfung | Ergebnis und Reichweite |
|---|---|
| Gesamte Host-Testkette `bash scripts/test-all.sh` | Bestanden; vorhandene Regressionen und neue Prüfungen ausgeführt. |
| Native C/C++-Tests | 17 von 17 Testsuiten bestanden. |
| AddressSanitizer und UndefinedBehaviorSanitizer | Dieselben 17 Suiten bestanden; keine gemeldeten Speicher-/UB-Fehler. |
| C++-Adapter mit Host-Stubs | D1 mini, C3, Servo D8, TMC2209 und Win32-Zeitpfad erfolgreich geprüft; kein Cross-Build. |
| Produktions-HTTP-Handler unter Host-Stubs | Profile/JSON, unabhängige Geschwindigkeiten, optionale Symbolfelder, atomare Ablehnung ungültiger Werte, kein impliziter Motorstart bestanden. |
| Maximale JSON-Konfiguration | Vier Profile mit sechs Zonen und acht Zeitfenstern passen in den geprüften Antwortpuffer; UTF-8/JSON-Escaping geprüft. |
| Speicherpersistenz und Migration | Symbole nach simuliertem Neustart, v1-Layout, CRC, fehlgeschlagener Commit mit erneutem Versuch und getrennte Geräteeinstellungen bestanden. |
| JavaScript | Syntaxprüfung und UI-Regressionen bestanden, einschließlich einer/vier unabhängiger Zonengeschwindigkeiten und Symbol-Roundtrip. |
| Chromium 390 px und 1280 px | Echte DOM-Bedienung der mitgelieferten Geräte-Weboberfläche bestanden; Profileditor, POST-Formulare, Symbole, Zeitplan, Überlappungsprüfung und manuelle Auswahl. Keine JavaScript-Fehler oder seitlicher Seitenüberlauf. |
| Generierte Web-Dateien | `web/index.html`, `src/platform/web_ui.h` und `docs/web_preview.html` synchron. |
| Flutter-Quellverträge | Endpunkte, gemeinsame Symbol-IDs, entfernte globale Profileingabe, Firmware-Kompatibilität und Theme-Nutzung statisch geprüft. Dies ist keine Dart-Kompilierung. |

Die Browserprüfung verwendet die tatsächliche HTML-Datei mit einer In-Memory-
API-Fixture. `fetch` wird offline an diese Fixture gebunden. Sie belegt die
Browserbedienung, nicht die Verbindung zu einem realen ESP oder die Flutter-UI.
Die Screenshots im Nachweisordner stammen entsprechend aus der Weboberfläche.

Wichtige neue Negativ- und Regressionstests: Eine Änderung von Zone 2 lässt die
anderen Geschwindigkeiten unverändert; ein fehlender/widersprüchlicher alter
Gesamtwert setzt keine Zonenwerte zurück; Symboländerungen ändern weder
Zeitfenster noch Motorzustand; ungültige Symbol-IDs werden vollständig abgewiesen;
alte Aufrufer ohne Symbolfelder erhalten bereits gespeicherte Metadaten.

## Nicht ausgeführt

**In dieser Umgebung fehlen Flutter/Dart, PlatformIO-Target-Toolchain und eine
angeschlossene Dreheinheit.** Daher wurden für Version 025 weder
`flutter analyze`, `flutter test`, APK-Build noch die tatsächlichen ESP-Firmware-
Cross-Builds ausgeführt. Eine Laufzeitabnahme auf Android oder am Motor erfolgte nicht.

Die Datei `apps/reefsweep_flutter/test/profiles_zone_symbols_test.dart` enthält
elf neue Flutter-Tests: sechs Modell-/Demo-Tests, vier Widgetkombinationen
(eine/vier Zonen, Hell/Dunkel, 360 px) und eine Altfirmware-Prüfung. Diese Tests
sind enthalten, aber hier **nicht ausgeführt**. Die bisherigen Flutter-Tests
bleiben ebenfalls enthalten. Der vorhandene Bericht und die Logs aus **023**
sind historische Nachweise und gelten nicht als Flutter-/Target-Abnahme von 025.

## Lokal noch erforderlich

```bash
cd /c/GIT_JB/ReefSweep
bash scripts/pio.sh run -e d1_mini
cd apps/reefsweep_flutter
flutter pub get && flutter analyze && flutter test && flutter build apk --debug
```

Die PlatformIO-Umgebung muss zur tatsächlichen Motor-/Pinvariante passen.
Erst nach erfolgreichen Builds Firmware und App aktualisieren. Beide Updates
sind für die neue Speicherung erforderlich. Kein Flash-Erase ausführen.

Am Gerät sind anschließend Migration, kontrollierter Motorbetrieb, getrennte
Zonengeschwindigkeiten, Symbolpersistenz nach Stromausfall, App-Neustart sowie
Hell-/Dunkel-Darstellung zu prüfen. Details stehen in `README_ZONEN_SYMBOLE_025.md`.

## Reproduktion und Nachweise

```bash
bash scripts/test-all.sh
python3 tests/browser_profiles.py
cmake -S . -B build/sanitized -DCMAKE_BUILD_TYPE=Debug \
  '-DCMAKE_C_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer' \
  '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer' \
  '-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined'
cmake --build build/sanitized
ctest --test-dir build/sanitized --output-on-failure
```

Browserprüfungen benötigen Playwright und Chromium. Ein vorhandener Browser kann
über `REEF_CHROMIUM_PATH` angegeben werden. Sanitizer-Befehle wurden unter Linux
mit einem unterstützenden Host-Compiler ausgeführt.

Rohprotokolle und Web-Screenshots: `docs/verification/025/`.

Nicht Teil dieses Updates: die zuvor diskutierte vollständige Timer-/mDNS-Pause
im App-Hintergrund. Dieses Update führt keine neuen Timer oder Dienste ein.

## Abschließende Paketprüfung

Die vollständige Host-Testkette wurde zusätzlich aus einem neu angelegten,
bereinigten Projektverzeichnis ohne alte Build-Artefakte ausgeführt und ist
bestanden. Protokoll: `docs/verification/025/clean-package.log`.
Das ausgelieferte ZIP enthält Quelltexte, Tests, Dokumentation und Nachweise,
keine erzeugte APK oder ESP-Binärdatei. `SHA256SUMS.txt` erfasst alle enthaltenen
Dateien außer der Prüfsummendatei selbst.
