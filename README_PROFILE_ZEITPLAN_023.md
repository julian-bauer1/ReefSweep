# ReefSweep 023 – vier Profile und täglicher Zeitplan

Firmware **0.8.0-dev**, Flutter-App **0.2.0+10**, additive HTTP-API **v1.3**.
Dieses Paket enthält das vollständige Projekt einschließlich der bisherigen
Servo-/Stepper-Varianten, App, Geräte-Weboberfläche, Tests und Dokumentation.

## Was neu ist

- Vier benennbare Profilplätze pro Gerät; ungenutzte Plätze bleiben frei.
- Jedes Profil enthält seinen eigenen Drehbereich, 1–6 Zonen, aktive Zonen,
  Geschwindigkeiten, Beschleunigung sowie Endpunkt- und Zonengrenzenpausen.
- Ein täglicher Zeitplan mit bis zu acht Zeitfenstern ordnet die Profile zu.
  Ein Profil darf mehrfach am Tag verwendet werden. Fenster über Mitternacht
  sind ausdrücklich unterstützt.
- App und Weboberfläche zeigen Profilkarten, einen Profileditor, einen
  24-Stunden-Kreis und alternativ einen Zeitstrahl mit editierbaren Zeitfenstern.
- Der ESP führt den Zeitplan selbstständig aus. Die App muss nicht geöffnet sein.
- Ein Profilwechsel aktualisiert die angezeigten Zonen über die kleine
  Änderungskennung in `/live`; vollständige Konfiguration wird nur bei Bedarf geladen.

## Beispiel: tagsüber Profil 1, nachts Profil 2

1. Die neue Firmware für die tatsächlich verwendete Motorvariante bauen und
   flashen. Die App aktualisieren und das Gerät erneut öffnen/aktualisieren.
2. **Profile & Zeitplan** öffnen. Die vorhandenen Einstellungen wurden als
   **Profil 1** übernommen; der Zeitplan ist nach dem ersten Update ausgeschaltet.
3. Profil 1 bearbeiten: beispielsweise fünf Zonen anlegen, Zonen 1–3 aktivieren,
   gewünschte Geschwindigkeiten und Pausen einstellen und speichern.
4. Profil 2 anlegen, beispielsweise dieselbe Fünferaufteilung mit aktiven Zonen
   4–5 und geringerer Geschwindigkeit. Die Zonenaufteilung wird je Profil gespeichert.
5. Unter **Zeitplan** zwei Fenster eintragen:

   | Von | Bis | Profil |
   |---|---|---|
   | 08:00 | 20:00 | Profil 1 |
   | 20:00 | 08:00 | Profil 2 |

6. Zeitplan aktivieren und speichern. Auf die bestätigte Speicherung warten.
   Der Motor wird durch Speichern oder Aktivieren des Zeitplans **nicht gestartet**.
   Falls er ausgeschaltet ist, anschließend ausdrücklich **Start** betätigen.

Die Geschwindigkeitsangaben bleiben in **Grad pro Sekunde**. Dadurch entspricht
die Anzeige den tatsächlich vorhandenen Firmwareparametern. Die Beschleunigung
steuert die vorhandene Rampe; eine zufällige Variation wurde nicht als bloßer
Schalter aus dem Bild übernommen.

## Regeln, die für den Betrieb wichtig sind

### Zeit und Zeitfenster

Die Gerätezeit ist **Europe/Berlin**, einschließlich Sommer-/Winterzeit. NTP
wird wie bisher über `fritz.box` mit öffentlichen Rückfallservern synchronisiert.
Der Bewegungsregler verwendet weiterhin seine monotone Millisekundenuhr.

Ein Fenster schließt den Start ein und das Ende aus. Genau um 20:00 gilt im
Beispiel bereits Profil 2, genau um 08:00 Profil 1. Gleiche Start-/Endzeit bedeutet
24 Stunden und ist nur bei einem einzigen Zeitfenster zulässig. Ein aktivierter
Zeitplan muss den gesamten Tag ohne Lücke oder Überschneidung abdecken.
Ein ausgeschalteter Entwurf darf Lücken enthalten, aber keine Überschneidungen.

Vor der ersten gültigen Uhrzeit nach einem Neustart bleibt das ausgewählte
manuelle Profil die Grundlage. Es wird keine Tageszeit geschätzt. Nach erfolgter
Synchronisation läuft die Uhr bei WLAN-Unterbrechung weiter. Bei einem späteren
ungültigen Uhrzustand wird das zuletzt wirksame Profil beibehalten. Nach einem
Stromausfall ist erneut eine gültige Uhrzeit erforderlich.

Bei Sommerzeitbeginn wird die übersprungene Stunde nicht nachgespielt. Bei der
zurückgestellten Herbststunde wird das für die jeweilige lokale Uhrzeit gültige
Profil wieder angewendet. Es handelt sich um einen täglich wiederholten lokalen
Zeitplan, nicht um einen Wochen- oder Kalendertimer.

### Aktive Zonen und Profilwechsel

Mindestens eine Zone muss aktiv sein. Die aktiven Zonen müssen zusammenhängen,
beispielsweise 1–3 oder 4–5. Eine einzelne Drehachse kann eine deaktivierte
mittlere Zone auf dem Weg zwischen zwei äußeren Zonen physikalisch nicht überspringen.

Im automatischen Betrieb pendelt der Antrieb ausschließlich innerhalb des
aktiven Bereichs. Liegt die aktuelle Position beim Profilwechsel außerhalb des
neuen Bereichs, fährt er vom bisherigen Sollwinkel aus kontrolliert dorthin.
Diese Überfahrt ist unvermeidbar; es gibt keinen Sprung auf einen neuen Winkel.
Die global kalibrierten mechanischen Grenzen gelten auch während der Überfahrt.

**Motor AUS und Pause bleiben bestehen.** Im gestoppten Zustand kann die
Konfiguration wechseln, ohne einen Motorbefehl auszulösen. Manuelle Positionierung,
Fütterungspause und Kalibrierung werden nicht durch einen Zeitwechsel unterbrochen.
Ein währenddessen fälliger Wechsel bleibt vorgemerkt; bei der Rückkehr in AUTO gilt
das dann aktuelle Zeitfenster, nicht eine Warteschlange veralteter Fenster.

**Manuell aktivieren** wählt ein Profil und schaltet den Zeitplan aus. Es startet
den Motor nicht. Der Zeitplan lässt sich anschließend wieder ausdrücklich einschalten.

### Speichern, Migration und Kalibrierung

Die EEPROM-Erweiterung erhält den bisherigen Datensatz am bisherigen Ort.
WLAN, Nullpunkt, mechanische Grenzen, Serviceparameter, Autostart und letzter
gespeicherter Sollwinkel werden bei gültigem Ausgangsdatensatz übernommen.
Die vier Profile und der Zeitplan erhalten einen zusätzlichen CRC-geschützten
Datensatz. Ein defekter Profilblock setzt die Profile zurück, ohne einen gültigen
WLAN-/Kalibrierungsdatensatz zu verwerfen.

Speichern übernimmt eine vollständig validierte Änderung zuerst im RAM und
bestätigt den ausstehenden Flash-Schreibvorgang. Die Oberfläche zeigt dessen
Erfolg oder Fehler separat. Vor dem Ausschalten des Geräts auf die Bestätigung
warten. Ein bloßer zeitgesteuerter Profilwechsel fordert keinen Flash-Schreibvorgang an.

Eine neue mechanische Kalibrierung betrifft alle Profile: Sie schaltet den
Zeitplan aus, übernimmt die neue Geometrie in das aktive Profil und markiert
Profile außerhalb der neuen Grenzen als nicht konfiguriert. Ungültige
Zeitplanverweise werden entfernt. Danach Profile prüfen und Zeitplan wieder aktivieren.

Die bisherigen direkten Zonenbefehle sind während aktivem Zeitplan, bei einem
vorgemerkten Wechsel oder bei teilweise deaktivierten Zonen gesperrt. In diesen
Fällen das namentlich ausgewählte Profil bearbeiten. So kann eine veraltete
Zonenansicht weder das inzwischen aktive Profil noch dessen inaktive Zonen überschreiben.

## Bauen und prüfen – Git Bash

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

Flashen erfolgt weiterhin gezielt für die eigene Variante, beispielsweise:

```bash
cd /c/GIT_JB/ReefSweep
bash scripts/pio.sh run -e d1_mini -t upload --upload-port COM9
```

`COM9` ist ein Beispiel. Das Paket führt keinen automatischen Flashvorgang aus.
Für einen bestehenden Windows-Android-Build gilt weiterhin die Anleitung
`apps/reefsweep_flutter/ANDROID_BUILD_RECOVERY.md`.

## Nachweise und verbleibender Gerätetest

Der konkrete ausgeführte Teststand steht in
[docs/TEST_REPORT_PROFILES_023.md](docs/TEST_REPORT_PROFILES_023.md).
Die API einschließlich Feldnamen ist in
[docs/PROFILES_API_CONTRACT.md](docs/PROFILES_API_CONTRACT.md) dokumentiert.
Die aktualisierte Architektur ist als
[docs/ARCHITECTURE_CURRENT.html](docs/ARCHITECTURE_CURRENT.html) offline verfügbar.

Für die abschließende Prüfung am eigenen Gerät: zwei deutlich verschiedene
Profile konfigurieren; Start-/Endzeit kurz vor die aktuelle Gerätezeit setzen;
den Wechsel bei laufender Drehung beobachten; anschließend OFF, Pause, manuell
und Fütterungspause prüfen; App schließen und WLAN nach Synchronisation trennen;
schließlich nach bestätigter Speicherung neu starten. Mechanik, Netzteil,
realer Sollwinkelverlauf, WLAN-Verhalten und tatsächlicher Flash-Erhalt lassen
sich erst am angeschlossenen Gerät abschließend bestätigen.
