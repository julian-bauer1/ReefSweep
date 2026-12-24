# Pruefbericht 026 - Gemeinsamer Zonenplan

Stand: 30.10.2026. Basis: `ReefSweep_Gesamtprojekt_Zonen_Symbole_025.zip`.
Firmware 0.9.0-dev; Flutter 0.2.3+13; API minor 4; Profil-Schema 3.

## Freigabeentscheidung

**Keine vollstaendige Freigabe. Pruefkandidat zur lokalen Zielpruefung.**
Implementierung und die unten ausgefuehrten Host-/Browserpruefungen sind abgeschlossen.
Flutter-Analyse, Flutter-Tests, APK-Build und ESP-Cross-Builds sind NICHT ausgefuehrt:
entsprechende SDKs fehlen und konnten in der eingeschraenkten Umgebung nicht
nachgeladen werden. Echte Hardware, Android-Laufzeit, Flash-Platzbedarf,
WLAN/NTP und mechanischer Betrieb sind damit ebenfalls nicht abgenommen.

Die mitgelieferten Testdateien sind kein Nachweis ihrer erfolgreichen Ausfuehrung
auf Flutter oder der Zielhardware. Insbesondere werden die alten Angaben zu 023
oder die lokal beim Anwender gebauten APKs nicht auf diesen Stand uebertragen.

## Ausgefuehrte Pruefungen

| Pruefung | Ergebnis und Grenze |
|---|---|
| Unveraenderter 025-Hosttest-Baseline-Lauf | Bestanden vor Beginn der Aenderungen |
| Gesamte Host-Testkette `bash scripts/test-all.sh` | Bestanden nach den Anpassungen; letzter bereinigter Paketlauf siehe beiliegendes Log |
| CMake / CTest | 18/18 native Testsuiten bestanden |
| AddressSanitizer + UndefinedBehaviorSanitizer | 18/18 bestanden, keine gemeldeten Speicher-/UB-Fehler; native Plattform |
| Neue Shared-Plan-Suite | 5973 Invariantenpruefungen, inklusive Masken-/Zonenanzahlkombinationen |
| Reale Firmware-HTTP-Handler | Form-Parsing, Validierung, Statuscodes, JSON, atomare Ablehnung und Profilwechsel bestanden |
| Persistenz und Migration | Exakte V1-/V2-Layouts, Original-Backup, Review-Sperre, Fehler beim Commit, Neustart und CRC-Fehler bestanden; EEPROM simuliert |
| Kalibrierungsregression | Gemeinsame Geometrie nach engeren Grenzen, Pruefsperre anderer Profile, Erhalt bei weiterhin gueltigen Grenzen und Neustart bestanden |
| C++-Adapterpruefung | Vorhandene Varianten-/Stub-Compilepruefungen bestanden; KEIN Xtensa-Zielbuild |
| JavaScript-Regressionssuite | 11 Profil-/Zeitplan-Pruefgruppen sowie vorhandene allgemeine UI-Tests bestanden |
| Chromium 390 und 1280 Pixel | Gemeinsamer Editor, Profilwerte, Symbole, Aktivierung, Ablehnung und Neustart bestanden; keine JS-Ausnahmen oder Seitenueberbreite |
| Visuelle Kontrolle | Gemeinsamer Editor und Profileditor als PNG gerendert und auf Ueberlauf/Bedienbarkeit kontrolliert |
| Flutter-Quellvertraege | Bestehende und neue Strukturpruefungen bestanden; KEINE Dart-Typpruefung |
| Flutter-Regressionen | Bestehende betroffene Tests angepasst und 17 weitere Modell/API/Demo/Theme-Widget-Faelle vorbereitet; NICHT ausgefuehrt |
| Zielpruefskript | Bash-Syntax geprueft; realer Aufruf bricht wegen fehlendem Flutter mit Exit 127 ab, ohne Erfolgsmarker; keine Zielausfuehrung |
| ZIP / SHA-256 | Integritaet und Manifest werden beim Erstellen geprueft; Zielbuilds dadurch nicht ersetzt |

Browsernachweis: `tests/browser_shared_zones.py` rendert den echten Web-Quelltext
in Chromium. Ein testseitiger Fetch-Adapter leitet Aufrufe an die nativen,
unveraenderten Produktions-HTTP-Handler weiter. Transport, ESP-Laufzeit, Motor
und EEPROM sind simuliert. Wegen Browser-Netzwerkbeschraenkungen wurde kein
realer HTTP-Socket-Test im Browser verwendet. Die Tests sind damit ein Offline-
Integrationsnachweis, kein WLAN-/Hardwaretest und kein Flutter-Renderingtest.

## Inhaltlich gepruefte Regeln

Ein kanonischer Plan gilt fuer alle vier Slots. Eigenstaendige Profilgrenzen und
Zonensymbole werden sowohl in der neuen UI als auch im Server-Schreibpfad verhindert.
Verschiedene Geschwindigkeiten und Aktivierungen bleiben getrennt; ein gemeinsamer
Geschwindigkeitsregler wird nicht eingefuehrt. Neue Zonen starten inaktiv.
Das Entfernen der letzten aktiven Zone irgendeines konfigurierten Profils wird
vor einer Zustandsaenderung abgewiesen.

Gespeicherte Altprofile mit abweichender Aufteilung werden nicht still raeumlich
umgerechnet oder geloescht: ausdrueckliche Review-Sperre, erhaltener Zeitplanentwurf,
Originaldaten-Backup. Der gewaehlte Referenzplan bleibt nutzbar. Review-Sperren
ueberstehen einen Neustart und verhindern manuelle und zeitgesteuerte Auswahl.

Schreibannahme ist nicht gleich dauerhafte Speicherung. Fehler beim Ruecklesen
oder Speichern duerfen kein falsches Erfolgssignal liefern. Ein Profil-/Planwrite
startet keinen zuvor ausgeschalteten Motor. Bestehende Feed-/Manual-/Kalibrierungs-
Sperren und die begrenzten Profiluebergaenge bleiben wirksam.

## Im Selbstreview gefunden und nachgebessert

- Alte Live-/Serial-/Profileditoren haetten Geometrie am gemeinsamen Plan vorbei
  aendern koennen. UI entfernt bzw. Server/CLI gegen solche Writes abgesichert.
- Icons duerfen nicht laenger pro Profil abweichen; gemeinsame Metadaten werden
  ueber alle Profilprojektionen synchronisiert und validiert.
- Das Entfernen aktiver Zonen darf nicht stillschweigend eine beliebige andere
  Zone aktivieren. Normale Planwrites lehnen dies atomar ab; Migration/Kalibrierung
  verwendet nur explizit gesperrte Pruefentwuerfe fuer solche Faelle.
- JSON-Winkel mit drei Nachkommastellen konnten an der strikten Gleichheitspruefung
  scheitern. Eng begrenzte Rundungstoleranz am HTTP-Eingang und anschliessende
  Wiederherstellung der exakten kanonischen Werte sind durch Regression abgesichert.
- Symbol-only-Aenderungen duerfen keine inaktiven Geschwindigkeitsfelder
  unnoetig zuruecksetzen oder die laufende Bewegungsrampe neu starten.
- Neue gemeinsame Snapshotdaten werden vor der Verwendung in Web/Flutter geprueft;
  widerspruechliche Geometrie wird nicht still als gueltiger Stand uebernommen.
- Bei weiterhin gueltigem Plan musste auch die Demo nach der Kalibrierung
  wieder die individuellen Profilgeschwindigkeiten und den gemeinsamen Bereich
  verwenden, nicht den Kalibrierungssweep. Korrigiert und Flutter-Regression vorbereitet.
- Native Kalibrierungsregression ergaenzt, da neue Sicherheitsgrenzen jetzt alle
  Profile betreffen und nicht mehr einzelne Altprofile geloescht werden sollen.

## Reproduktion

```bash
bash scripts/test-all.sh
python tests/browser_shared_zones.py --chromium /usr/bin/chromium
```

Chromiumtest benoetigt Python-Playwright und einen vorhandenen Chromium-Browser.
Er kontaktiert keine Dreheinheit. Die Bridge wird von CMake mitgebaut.

```bash
cmake -S . -B build/asan -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_C_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie' \
  -DCMAKE_CXX_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie' \
  -DCMAKE_EXE_LINKER_FLAGS='-fsanitize=address,undefined -no-pie'
cmake --build build/asan -j 4
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir build/asan --output-on-failure
```

Das Beispiel gilt fuer die hier verwendete Linux/GCC-Hostumgebung.
Fuer die noch offenen lokalen Zielpruefungen unter Windows/Git Bash:

```bash
cd /c/GIT_JB/ReefSweep
bash scripts/validate-app-firmware-026.sh
```

## Noch erforderliche Freigabeschritte

1. Flutter-Analyse und saemtliche Flutter-Tests ohne Fehler; Android-APK erfolgreich
   bauen. Hell/Dunkel, gemeinsamer Editor und gespeicherte Theme-Auswahl auf Android pruefen.
2. ESP-Builds fuer Servo D5, D8 und TMC2209 pruefen, insbesondere RAM-/Flash-Grenzen.
   Nur die zur echten Verdrahtung passende Variante anschliessend separat flashen.
3. Migration der eigenen Profile und gemeinsamer Plan nach echtem Neustart pruefen;
   gegebenenfalls markierte Profile kontrollieren und Zeitplan wieder aktivieren.
4. Zeitwechsel, Bewegung im jeweiligen aktiven Bereich und mechanischen Uebergang
   am echten Antrieb beobachten. Ausgeschalteter Motor muss ausgeschaltet bleiben.

Bis diese Punkte bestaetigt sind, bleibt 026 ein Pruefkandidat. Es werden keine
APK oder vorgebauten Firmwaredateien als angeblich geprueft mitgeliefert.

## Beiliegende Nachweise

- `qa026/host-tests.log`: erfolgreicher Gesamtlauf aus dem bereinigten Paketverzeichnis.
- `qa026/sanitizers.log`: 18/18 native Sanitizer-Tests.
- `qa026/browser-tests.log`: Offline-Chromium-Integration 390/1280 Pixel.
- `qa026/target-gate-not-executed.log`: fehlendes Flutter, keine vorgetaeuschte Zielpruefung.
- `qa026/shared-plan-390.png`, `qa026/profile-editor-390.png` und die entsprechenden
  1280-Pixel-Bilder: tatsaechlich gerenderte Weboberflaeche, nicht Flutter-Screenshots.
