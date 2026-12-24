# ReefSweep v0.5.0 - WLAN-Scan, Flash-Speichern, Neustart, NTP

## Zweck und Status

Softwareseitig fuer den ESP8266 vorbereitet. Die native C-Logik und die
Arduino-Anbindung sind auf dem Entwicklungsrechner getestet; der vollstaendige
PlatformIO-Xtensa-Cross-Build und die Hardwarevalidierung sind noch OFFEN.
ESP32-C3 ist weiterhin ein Referenzbuild ohne produktiven Web-/Motortreiber.

## WLAN

- Setup-AP vorlaeufig ohne Passwort und lokale HTTP-Oberflaeche ohne Login.
- Die Weboberflaeche ruft `GET /api/v1/wifi/scan` ab und zeigt 2,4-GHz-SSIDs,
  RSSI und Offen/Geschuetzt in einer Auswahlliste.
- `?refresh=1` fordert (mindestens 12 Sekunden nach dem letzten Scan) einen
  neuen asynchronen Scan an, ohne die Motor-Service-Schleife absichtlich zu
  blockieren. Die WLAN-Hardware selbst kann zeitweise Verzoegerungen verursachen.
- Verborgene SSIDs koennen weiterhin manuell eingegeben werden.
- Der Einrichtungs-AP startet auf jedem Boot fuer 10 Minuten unabhaengig von Heimnetzstatus;
  die DHCP-Adresse erscheint als anklickbarer Link.
- Ein unverschluesselter Setup-AP mit WLAN-Kennwortuebertragung via HTTP ist
  ausschliesslich fuer den lokalen, vertrauenswuerdigen Prototyp geeignet.

## Flash-Speichern ohne manuelles Stoppen

- POST `/api/v1/save` liefert HTTP 202 und merkt eine Schreibanforderung vor.
- Die Einstellung ist erst persistent, wenn `save_pending=false` und
  `save_failed=false` in `GET /api/v1/status` stehen.
- Bevorzugt waehrend Endlagenpause, Sektor-Pause, Futterpause oder bei Stillstand.
- Wenn 15 Sekunden keine geeignete Pause auftritt, erfolgt das Commit trotzdem.
  Auch dieses Flash-Commit kann den Software-Servo kurz beeinflussen.
- EEPROM-Schreiben ist kein Echtzeitbetrieb. Keine Zusage absolut ruckfreier
  PWM waehrend einer Flash-Erase/Program-Operation.

## Neustart und letzter Sollwinkel

- Der erste Flash oder eine Migration aus v3/v4 startet mit AUSGESCHALTETEM
  Servo; das verhindert unbeabsichtigte Bewegung vor der ersten Freigabe.
- Mit Web `Pendeln` oder seriellem `start` wird Autostart aktiviert und
  gespeichert; `Stopp`, `Servo AUS`, `manual` deaktivieren Autostart.
- Ein gesonderter Webschalter kann das Neustartverhalten ueberschreiben.
- Nach einem Neustart mit Autostart: 1,5 Sekunden Wartezeit, Servo-PWM wird
  auf den zuletzt im Flash gespeicherten befohlenen Winkel gesetzt, dann
  startet der Pendelmodus. `arm_at` prueft die Software-Sicherheitsgrenzen.
- Der letzte bekannte Winkel wird bei expliziten Moduswechseln/Speichern und
  bei fortlaufendem Pendeln hoechstens einmal pro Stunde checkpointartig
  gespeichert. Bei Stromausfall kann der letzte Winkel daher veraltet sein.
- Ohne Positionsrueckmeldung ist dies KEINE echte mechanisch gemessene Position.
  Bei nicht sicherer Mechanik Auto-Neustart ausschalten bzw. auf den Stepper
  mit Absolutwinkelsensor warten.

## Uhrzeit

- Nach STA-Verbindung initialisiert `configTime()` asynchron SNTP.
- Quellen: `fritz.box`, `pool.ntp.org`, `time.google.com`.
- Zeitzone fest Europa/Berlin (CET/CEST, Sommerzeitregel), in einem spaeteren
  Meilenstein konfigurierbar machen.
- Status-JSON enthaelt `time_valid`, `local_time`, `unix_time`.
- Die Servo-Regelung bleibt unabhaengig von NTP bei `millis()`.
- Ohne verfuegbare NTP-Zeit werden spaetere Zeitprogramme NICHT gestartet.

## API-Erweiterungen

- `GET /api/v1/wifi/scan` => `{ok,scanning,networks:[{ssid,rssi,open,aps}]}`
- `GET /api/v1/wifi/scan?refresh=1` => neuen Scan anfordern
- `POST /api/v1/boot` Form `auto=0|1` => Persistenz vorgemerkt
- `POST /api/v1/save` => HTTP 202 `pending=true`
- `GET /api/v1/status`: `autostart`, `last_saved_position_deg`,
  `save_pending`, `save_failed`, `time_valid`, `local_time`, `unix_time`

## Testablauf

1. Git Bash `bash scripts/pio.sh run -e d1_mini` (echter Cross-Build).
2. Servo-Horn entfernen, flashen und serielle Ausgabe pruefen.
3. ReefSweep-AP verbinden, Web aufrufen, SSID-Scan und Auswahl pruefen.
4. Heimnetz verbinden, DHCP-IP ablesen, .local-Link pruefen.
5. Uhrzeit im Web nach NTP-Synchronisierung pruefen, Zeitzone/Sommerzeit.
6. Pendeln starten und `save` waehrend Bewegung betaetigen: zunaechst pending,
   spaeter gespeichert; Motor darf nicht laenger haengen/stehen.
7. Nach bewusstem `Pendeln` automatische Neustart-Funktion pruefen (Horn ab).
8. `Stopp` bzw. `AUS`: Reboot pruefen, automatischer Start muss ausbleiben.
9. Wiederholte Stromunterbrechung mit montiertem Servo erst nach sicherer
   mechanischer Pruefung. Bis dahin keine Last und kein Kontakt mit Wasser.
