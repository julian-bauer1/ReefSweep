# M2 + M3 – Abnahmeplan

Softwarestand: `0.4.1-open-setup`  | Board: ESP8266 D1 mini D5 | Servo: positional 180°

## Softwareprüfung (bereits hier)

- [x] M1 C-Core Regression: 1.633 Assertions bestanden
- [x] M2 Manual/Feed C Tests: 710 Assertions bestanden
- [x] Native CMake/CTest: 2/2 Testprogramme bestanden
- [x] C++ Syntaxprüfung mit Arduino-/ESP8266-Test-Stubs: beide Profile
- [x] Web-UI JavaScript Syntaxprüfung (`node --check`)
- [ ] **Echter PlatformIO ESP8266 Cross-Build auf Tablet**
- [ ] ESP32-C3 Cross-Build (Referenz; auf Tablet optional)

## M2 – Mechanik und Servo-Funktionsmuster

- [ ] Versorgung und gemeinsame Masse bestätigt; Horn nicht montiert
- [ ] Servo bleibt nach Reset disarmed
- [ ] `arm` fährt definiert in Mittelstellung
- [ ] Manuelles Anfahren ±10° ohne abrupten Sollwertsprung
- [ ] Pendeln mit unterschiedlichen Geschwindigkeiten
- [ ] Soft-Bremsen und Endlagenpausen nachvollziehbar
- [ ] Stop hält, Off löst Haltemoment
- [ ] Mechanische Kollisionsfreiheit und Pumpenkabel geprüft
- [ ] Spannungsversorgung unter Last ohne ESP-Reset
- [ ] Dauerlauf trocken und im vorgesehenen Umfeld – mindestens 7 Tage

**Freigabe M2 erst nach mechanischer Abnahme und Dauerlauf.** Bis dahin:
Software-Funktionsmuster (noch keine Aquarium-Freigabe).

## M3 – WLAN/Webserver

- [ ] Erst-Setup-AP erscheint ohne gespeicherte WLAN-Daten
- [ ] Setup-AP ist ohne Passwort erreichbar
- [ ] Webserver, Steuer-API und Kalibrierung ohne Anmeldung erreichbar
- [ ] Setup-AP schaltet nach 10 Minuten seit Neustart ab (mit und ohne STA-Verbindung)
- [ ] OTA-Upload ist während aktivem offenen Setup-AP gesperrt
- [ ] Aktueller SOLLWINKEL aktualisiert sich etwa alle 600 ms
- [ ] Manuelle Positionierung in der Weboberfläche fährt Servo mit Rampe
- [ ] Start, Stop, Off, Feed 5 Minuten funktionieren
- [ ] Ungültige Werte, NaN, ungültige Endlagen werden abgewiesen
- [ ] WLAN-Einrichtung und Neustart funktionieren ohne Router-IP-Suche
- [ ] mDNS-Name in lokalem WLAN erreichbar; alternativ IP im Log
- [ ] WLAN-Fehler laesst den nach jedem Neustart gestarteten AP bis zum 10-Minuten-Ende aktiv; Neustart oeffnet wieder
- [ ] Profiländerungen sind vor Save flüchtig und nach Save persistent
- [ ] Nach Neustart keine automatische Bewegung
- [ ] WLAN-Ausfall unter Auto-Betrieb stoppt den Servo nicht unbeabsichtigt
- [ ] Keine unerwarteten Resets während Web-Polling

## Bekannte Einschränkungen

- Sollposition ist nicht gemessene Position; ohne Encoder kein Stellungs- oder
  Blockadenachweis.
- Kein TLS, keine Authentifizierung, offener Setup-AP. Nur im privaten
  Testnetz verwenden; keine Portfreigabe/Internet-Zugriffe.
- Weitergehende 270°-/360°-Servos und Stepper sind nur architektonisch geplant.
- Sektoren, echte Gezeiten, Nachtprogramm, OTA, MQTT und Apps sind NICHT Teil
  dieses Testpakets.

## v0.3.1 network / update testing

- While connected to AP, configure home WiFi. Verify `sta_connected` and `sta_ip` appear without a reboot.
- Rejoin home WiFi and open the shown IP. Verify mDNS alternatively.
- Disconnect home WLAN / enter wrong password and confirm AP remains reachable.
- Save settings and reset, confirm persisted values.
- Use `bash scripts/release-local.sh` and (with motor OFF) a named `.bin` for controlled OTA test. Verify successful version and reboot.
- Never test OTA under pump load or without USB recovery.
