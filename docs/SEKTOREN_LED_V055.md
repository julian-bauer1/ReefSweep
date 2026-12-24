# ReefSweep v0.5.5 – Live-Sektoren und WLAN-LED

## Sektoren im laufenden Pendelbetrieb

Auf der Service-&-Debug-Seite unter `http://<Geraete-IP>/debug`:

1. Sektorzahl 0 (aus), 2, 3 oder 4 waehlen.
2. Nur die zur Auswahl gehoerenden Geschwindigkeitseingaben und
   `Sektorzahl - 1` Zwischenpositionen mit Verweilzeiten werden eingeblendet.
3. Im farbigen Winkelbogen werden die Sektoren und die aktuelle
   **kommandierte** Position dargestellt. Es gibt keine echte Servo-Rueckmeldung.
4. Linken/rechten Winkel sowie die Sektoren zusammen aendern und
   **Live uebernehmen** bzw. **Uebernehmen & speichern** ausloesen.
5. Die Browserpruefung und die C-Firmwarepruefung verlangen strikt
   aufsteigende, nicht ueberlappende Grenzen. Jeder Sektor ist mindestens
   1 Grad breit, alle Grenzen muessen im Schwenkbereich liegen, Geschwindigkeiten
   muessen 0,2..90 Grad/s sein, und die Grenzpausen maximal 120 s.
6. Ungueltige Konfigurationen werden *als Ganzes* verworfen; die alte
   Bewegung laeuft unveraendert. Kein Stop/Start beim Uebernehmen.
7. Die aktuelle Sollposition muss im neu festgelegten Schwenkbereich bleiben.
   Speichern ist waehrend der Fahrt moeglich (Flashschreiben mit Rueckstellung).

Wichtige Ausnahme: Die **mechanische Kalibrierung** ist ein eigener
Sicherheitsmodus. Sie kann aus laufendem Pendeln gestartet werden, uebernimmt
aber kontrolliert die Motorfuehrung; der automatische Pendelmodus laeuft dabei
nicht parallel weiter. Diese Ausnahme verhindert widerspruechliche
Bewegungsbefehle und versehentliche Anschlagfahrten.

## Blaue Board-LED / Wemos D1 mini

Die eingebaute blaue LED des Wemos D1 mini haengt an `D4 / GPIO2` und
ist **active LOW**. Kein zusaetzlicher LED-Anschluss, kein Eingriff in D5
(Servosignal) notwendig.

- WLAN-Station mit Fritzbox/Heimnetz **verbunden**: LED nahezu dauernd **blau an**.
  Nach jedem Verbindungsaufbau beginnt ein LED-Timer; alle **3000 ms** wird
  die LED fuer **90 ms aus** geschaltet (Heartbeat).
- Station **nicht verbunden**, Einrichtungs-AP aktiv: bisherige
  Blinkanzeige (Wechsel alle 500 ms).
- Station **nicht verbunden**, Einrichtungs-AP beendet: LED aus.
- Bei WLAN-Neuverbindung wird die Heartbeat-Phase neu gestartet.
- Die LED-Steuerung nutzt nur `millis()` und `digitalWrite()`, **kein `delay()`**
  und keine blockierenden Timer. Der 20-ms-Motorservice laeuft unveraendert.

Die LED signalisiert den WLAN-Verbindungsstatus, nicht den Zustand des
Motorantriebs oder die Erreichbarkeit des Internets. Ein ESP8266 im WLAN
kann auch ohne Internetverbindung die LED einschalten.

## Validierung

- `bash scripts/test-all.sh` fuehrt sieben native CTest-Programme,
  C++-Stub-Syntaxpruefung fuer ESP8266 und ESP32-C3 sowie JavaScript-
  und HTTP/UI-Smoke-Tests durch.
- Der neue `reef_led_pattern_tests` prueft die 3000/90-ms-Grenzen und
  `millis()`-Ueberlauf. `reef_sector_atomic_tests` prueft nicht
  ueberlappende Sektoren und die atomare Konfigurationsuebernahme waehrend AUTO.
- Echter ESP8266-PlatformIO-Cross-Build und die Hardware-Verifikation
  am Wemos stehen noch aus.
