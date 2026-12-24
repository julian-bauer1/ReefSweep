# ReefSweep 023 – Prüfprotokoll Profile und Zeitplan

**Datum:** 30.10.2026. **Firmware:** 0.8.0-dev. **App:** 0.2.0+10.
**Ergebnis:** Die ausgeführten Softwareprüfungen und Builds sind erfolgreich.
Ein physischer ESP8266, Servo oder TMC2209 war in dieser Umgebung nicht angeschlossen.

## Tatsächlich ausgeführte Prüfungen

| Prüfung | Ergebnis | Was damit nachgewiesen ist |
|---|---|---|
| Vorhandene Ausgangsversion 022: `scripts/test-all.sh` | Bestanden | Unveränderte Basis vor der Erweiterung geprüft |
| Finale Gesamtprüfung: `bash scripts/test-all.sh` | Bestanden | Native Tests, Plattformadapter, Web-JavaScript, API-/Versions-/Speicherverträge, vorhandene OTA- und Python-Regressionen |
| Bereinigtes Paket: `bash scripts/test-all.sh` | **Bestanden** | Gesamte ausführbare Testkette auch aus dem paketierten Quellbaum erfolgreich |
| CMake / CTest | **17/17 Testsuiten bestanden** | Vorhandene Bewegungssteuerung plus Profil-/Zeitplan-, Speicher- und HTTP-Integration |
| Produktions-HTTP-Handler mit simulierter Transport-/Hardwareanbindung | Bestanden | Tatsächliche Requesthandler, reale Profileinstellungen, Controller und JSON-Serializer arbeiten zusammen |
| Neue Web-Regressionen | **10 Prüfgruppen bestanden** | Profilformulare, Zeitplan, Fehlereingaben, Bestätigung, Wiederholungen und atomare Geometrie |
| Echte Chromium-Interaktionen | **390 px und 1280 px bestanden** | Bedienung der tatsächlichen HTML-Seite mit kontrollierten HTTP-Testantworten; keine JavaScript-Fehler oder horizontalen Überläufe |
| Flutter `analyze` | **No issues found** | Statische Analyse der tatsächlichen App mit Flutter 3.47.5 / Dart 3.13.4 |
| Flutter `test` | **81/81 bestanden** | Alle 51 bisherigen und 30 zusätzlichen Modell-, API-, Demo-, Widget- und Fehlerpfadtests |
| Flutter-Rendering | Bestanden | Profilkarten, Editor, Zonennummern, Zeitkreis und schmale Smartphoneansicht tatsächlich gerendert und visuell geprüft |
| Android-APK-Build | **Erfolgreich** | Finale App als Debug-APK für `android-arm64` kompiliert; kein Smartphone-Test |
| PlatformIO `d1_mini` | **Erfolgreich** | Vollständig kompiliert und gelinkt: ESP8266 mit Servo D5 |
| PlatformIO `d1_mini_servo_d8` | **Erfolgreich** | Vollständig kompiliert und gelinkt: ESP8266 mit Servo D8 |
| PlatformIO `d1_mini_stepper` | **Erfolgreich** | Vollständig kompiliert und gelinkt: ESP8266 mit TMC2209 |
| C++-Adapterzweige | Bestanden | D1, D8, TMC2209, C3-Referenz und Windows-Zeitkonvertierung mit Host-Stubs |

Das Projekt verwendet weiterhin `espressif8266 @ 4.2.1`. Die ausgeführten
Cross-Builds verwendeten die tatsächlich heruntergeladene ESP8266-Toolchain;
es handelt sich dabei nicht lediglich um C++-Syntaxprüfungen mit Stubs.
Der Android-Build erfolgte in einer separaten Quellkopie mit unveränderten
Android-Projektdateien, damit keine lokalen SDK-Pfade in das Quellpaket gelangen.

## Inhaltliche Abdeckung der neuen Funktion

### Profil- und Zeitplanlogik

- Vier Slots, gültige Profilreferenzen, UTF-8-Namen einschließlich Bytebegrenzung.
- Alle Zonenmasken für 1–6 Zonen: nichtleer, ohne zusätzliche Bits und zusammenhängend.
- Wirksamer aktiver Bereich mit zugehörigen Geschwindigkeiten und inneren Pausen.
- Alle 1440 Tagesminuten des Tag-/Nacht-Beispiels; exakte Umschaltung um 08:00/20:00.
- Mitternachtsfenster, Ganztagsfenster, maximal acht Fenster, Lücken, Überschneidungen,
  ungültige Zeiten und Verweise auf nicht konfigurierte Profile.
- Abgewiesene Vorschläge verändern den vorherigen gültigen Stand nicht.
- Profilwahl und Zeitplanfreigabe starten oder aktivieren keinen ausgeschalteten Motor.
- Übergang in einen abweichenden Drehbereich ohne Sprung des Sollwinkels.
- Vorrang von manuellem Betrieb, Fütterungspause und Kalibrierung; aktuelles Profil
  bei Wiederaufnahme; Abbruch oder Ersetzung vorgemerkter Wechsel.
- Fehlende erste Uhrzeit und Beibehalten des letzten Profils bei späterem Uhrfehler.
- Änderungstoken bei relevanten Zustandswechseln; kein Tokenwechsel bei jeder Minute.

### Speicherung und Start

- Migration des bestehenden M6-Datensatzes mit WLAN, Kalibrierung, Serviceparametern,
  Autostart und letztem gespeicherten Sollwinkel.
- Erhalt der vier Profile und des Zeitplans nach simuliertem Neustart.
- Getrennte CRC-Prüfung und Rücksetzen eines defekten Profilblocks bei erhaltenem WLAN.
- Ausstehende Speicherung, simulierter Neustart vor Commit und abgewiesener EEPROM-Commit.
- Start mit gespeichertem Arbeitsbereich, der den logischen Nullpunkt nicht enthält.
- Normales Speichern erhält die ursprünglichen inaktiven Zonen des vollständigen Profils.
- Veraltete direkte Geometriebefehle sind bei aktivem Zeitplan, vorgemerktem Profilwechsel
  oder teilweiser Zonenmaske gesperrt.

### Firmware-/Client-Grenzen und Oberflächen

- Maximale reale HTTP-Antwort mit vier Profilen, je sechs Zonen, acht Zeitfenstern
  und Namen mit Anführungszeichen, Backslash und Umlaut wird als JSON geparst.
- Die `/zones`-Antwort enthält Grenzen, Dynamik und Zonen aus demselben Snapshot.
  Ein Profilwechsel zwischen `/status` und `/zones` kann deshalb keine gemischte
  Drehgeometrie erzeugen.
- Ein angenommener POST mit fehlgeschlagenem anschließendem GET wird nicht fälschlich
  als dauerhaft gespeichert angezeigt; der Bestätigungsstatus bleibt offen.
- Ein Flashfehler kann erneut gespeichert werden, auch ohne weitere Änderung des Entwurfs.
- Fehlgeschlagene Snapshot-Abfragen verbrauchen den neuen Revisionstoken nicht.
- Änderungen einzelner Zonengeschwindigkeiten und Pausen erhalten die aktive Maske.
- Profilkarten zeigen die Geschwindigkeit beziehungsweise Spanne der tatsächlich aktiven Zonen.
- Gespeicherte Entwürfe mit inzwischen ungültigen Profilverweisen bleiben bedienbar.
- Angezeigte Uhrzeit ist ausdrücklich als Gerätezeit beim Abruf gekennzeichnet.
- Manuelle Aktivierung, Zeitplanfreigabe und Profilbearbeitung lösen keine unerwünschten
  Start-/Stop-Befehle aus.

## Ressourcen der finalen ESP8266-Builds

| Variante | Statisch belegtes RAM | Flash laut Linker |
|---|---:|---:|
| Servo D5 | 49.048 / 81.920 Byte – 59,9 % | 483.371 / 1.044.464 Byte – 46,3 % |
| Servo D8 | 49.064 / 81.920 Byte – 59,9 % | 483.379 / 1.044.464 Byte – 46,3 % |
| TMC2209 | 50.916 / 81.920 Byte – 62,2 % | 496.319 / 1.044.464 Byte – 47,5 % |

Dies sind Build-/Linkerwerte. Freier Heap, Stackreserve, reale WLAN-Latenzen und
Motortaktung unter Last wurden damit nicht auf dem ESP gemessen. Die zusätzliche
Profilantwort liegt in einem gemeinsamen BSS-Puffer; der Livepfad verwendet einen
kleinen begrenzten Puffer und liest ausschließlich Laufzeitdaten aus RAM.

## Paketprüfung

Die Quellfassung wurde ohne Build-Caches, lokale SDK-Pfade oder temporäre
Screenshots zusammengestellt. `scripts/test-all.sh` wurde zusätzlich aus diesem
bereinigten Paketverzeichnis vollständig und erfolgreich ausgeführt. Das ZIP
wurde anschließend auf Integrität und identische enthaltene Quelldateien geprüft.

## Reproduzierbare Befehle und Testdateien

```bash
bash scripts/test-all.sh
bash scripts/pio.sh run -e d1_mini -e d1_mini_servo_d8 -e d1_mini_stepper
cd apps/reefsweep_flutter
flutter pub get
flutter analyze
flutter test
flutter build apk --debug --target-platform android-arm64
```

Die Browserprüfung ist zusätzlich ausführbar, wenn Playwright und Chromium
installiert sind:

```bash
python tests/browser_profiles.py
# Bei separat installiertem Chromium:
REEF_CHROMIUM_PATH=/absoluter/pfad/chrome python tests/browser_profiles.py
```

Die neuen nativen Tests sind `test_profiles.c`, `test_profile_storage.cpp` und
`test_profiles_http.cpp`. `tests/test_profiles_http.py` parst die Ausgabe der
Produktionshandler. Die neuen Flutter-Testdateien sind `profiles_test.dart`,
`profiles_widget_test.dart` und `profiles_failure_test.dart`.
Die optionalen nativen Ansichtsrenderings erzeugt
`apps/reefsweep_flutter/tool/capture_profiles_test.dart`.

Ausführungsprotokolle stehen unter [verification/](verification/README.md).

## Noch am realen Gerät zu prüfen

Die Softwareprüfungen ersetzen keine Mechanik-/Hardwareabnahme. Für die nächste
Inbetriebnahme sind diese konkreten Punkte offen:

1. Profilwechsel mit echter Last zwischen zwei voneinander getrennten Arbeitsbereichen;
   mechanische Grenzen und kontrollierte Überfahrt beobachten.
2. Zeitgrenze kurz nach der aktuellen Gerätezeit einstellen; Wechsel ohne geöffnete App prüfen.
3. Motor AUS, Pause, manuelle Positionierung und Fütterungspause während einer Zeitgrenze prüfen.
4. NTP-Synchronisation im eigenen WLAN, Weiterbetrieb nach WLAN-Trennung und erneute
   Synchronisation nach Stromausfall prüfen.
5. Bestätigt gespeicherte Profile nach echtem Neustart wieder lesen und vergleichen.
6. Kalibrierung und bei der Steppervariante Referenzierung mit der tatsächlichen Hardware prüfen.

Es wurde kein ESP geflasht, kein physischer Motor bewegt und keine Änderung in ein
Git-Repository gepusht. Die gebaute APK wurde nicht auf einem Smartphone ausgeführt.
