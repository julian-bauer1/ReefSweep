# ESP8266 Reboot / Stack-Korruption: Diagnose und Reparatur v0.5.2

## Bestätigte Beobachtung (v0.5.1-ap10min)

Der serielle Monitor zeigte `Stack smashing detected`, `Exception (5)` und
anschließend `rst cause:4` / `wdt reset`. Der ESP8266 hat daher wirklich neu
gestartet. Das ist **kein** Problem der Android-WLAN-Automatik oder des
10-Minuten-Timers.

## Festgestelltes Risiko im Quellcode

In `src/platform/network.cpp` haben drei HTTP-Handler lokale Buffer von
1.900 (Status), 1.800 (WLAN-Scan) beziehungsweise 2.200 Bytes (Profile)
auf dem begrenzten Arduino-ESP8266-Stack angelegt. Statusabrufe durch die
Weboberfläche können dadurch eine Stack-Korruption auslösen, besonders
zusammen mit Webserver-Bibliotheksaufrufen und Formatierung von Floats.

Die Stack-Problematik ist durch Codeinspektion konkret belegt. Eine exakte
Zuordnung der Exception-Adresse zur Funktion setzt die alte v0.5.1
`.pio/build/d1_mini/firmware.elf` voraus.

## Änderungen in v0.5.2

- Alle drei großen JSON-Antworten verwenden jetzt gemeinsam einen
  statischen `http_json_buffer[2600]` statt großer automatischer Arrays.
- Escape-Puffer für SSIDs/Favoriten sind ebenfalls statisch und gemeinsam.
- Der serielle CLI-Antwortpuffer liegt nicht mehr auf dem Stack.
- Startdiagnose `Reset reason` und `Free heap at startup`; zusätzlich
  Heapmeldungen nach AP-Start und vor dem Heim-WLAN-Verbindungsversuch.
- Die blaue LED (GPIO2 / D4, active LOW) leuchtet dauerhaft bei STA-Verbindung,
  blinkt langsam solange nur der AP aktiv ist und bleibt aus, wenn kein Netz
  aktiv ist. Der Ablauf ist rein diagnostisch und beeinflusst Motorbefehle nicht.
- Die zehnminütige AP-Regel aus v0.5.1 bleibt unverändert.

## Test auf der echten Hardware

1. Wemos zunächst **ohne Servohorn** beziehungsweise getrennt vom Motor testen.
2. `bash scripts/pio.sh run -e d1_mini` und anschließend Upload ausführen.
3. Seriellen Monitor starten: `bash scripts/pio.sh device monitor -b 115200 --eol LF --echo`.
4. Mehrfach mit `ReefSweep-xxxxxx` verbinden, `http://192.168.4.1/`
   öffnen und die Statusanzeige mehrere Minuten aktualisieren lassen.
5. Über `net` und den Webserver den WLAN-Verbindungszustand prüfen.
6. Wenn erneut `Stack smashing detected`, `wdt reset` oder andere
   Exceptions auftreten: **vollen seriellen Log einschließlich der ersten
   Zeile nach Reset** erfassen. Für Adressauflösung die exakte zur Firmware
   gehörende `.elf` aufbewahren (nicht nur `.bin`).

Wenn der AP nur während des aktiven STA-Verbindungsaufbaus einmal kurz wegfällt,
ist der gemeinsame Funkkanal des ESP8266 weiterhin ein möglicher Grund. Anders
als ein Neustart ist das aber ohne neue `BOOT`-Ausgabe und ohne Exception.

## Offene Prüfungen

- PlatformIO/Xtensa-Build für v0.5.2: muss auf der Nutzerhardware ausgeführt werden.
- Reale WLAN- und Stabilitätsprüfung: noch offen.
- Passwortschutz des Setup-AP, signierte OTA-Updates und Watchdog-Diagnose:
  separate spätere Produktabsicherung; den aktuell offenen AP nicht im
  ungeschützten Einsatz betreiben.
