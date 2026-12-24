# ReefSweep v0.7.1-dev – Live-Kommunikation und Performance-Audit

Stand: 28. Oktober 2026. Dieses Dokument beschreibt den im Quellstand implementierten Code und die durchgeführten **Host-Tests**, nicht die erreichte WLAN-Performance auf einem realen ESP8266.

## Anlass / Befund

Die Servo-Bewegung ist mechanisch flüssig, die Android-Winkelgrafik springt. Im bisherigen Code wurden in der offenen Geräteübersicht ca. alle 2 s die komplette Geräteidentität, umfangreiche Status-JSON-Daten und teilweise Zoneneinstellungen abgerufen. Zusätzlich liefen in Gerätestate/Diagnose mehrere unabhängige Timer. Der eingebettete Browser rief den umfangreichen `/status`-Endpunkt alle 600 ms auf. Ein ESP8266WebServer arbeitet kooperativ, sodass unnötige Anfragen besonders während WLAN-Einrichtung und OTA stören können.

## Änderung – Anfragebudget

| Oberfläche / Vorgang | Endpunkt | Auslöser | Automatische Wiederholung |
|---|---|---|---|
| Flutter: **offene Motorübersicht** | `GET /api/v1/live` | Position anzeigen | **maximal 4/s** (`250 ms`), 1 Anfrage gleichzeitig |
| Flutter: Geräteansicht öffnen | `GET /device`, `/status`, `/zones` | Einmalige Identität + Zustand + Zonen | Keine; `/status/config` wird bei `/zones` wiederverwendet |
| Flutter: Motorbefehl | `GET /device`, `POST /action`, `GET /status` | Nach ausdrücklichem Benutzerbefehl | Keine |
| Flutter: Einstellungen / Diagnose | `GET /device`, `/status`, optional `/service` | Öffnen, Aktualisieren und nach Änderung | **Keine** |
| Flutter: Geräteliste | `GET /device` + `/status` | App-Start, manuelles Aktualisieren, Gerät hinzufügen, mDNS-Adresswechsel | Keine globale Intervall-Schleife |
| Flutter: mDNS | DNS-SD | Ereignisbasiert | Keine periodischen Duplikat-`/device`-Anfragen |
| Browser: Hauptseite `/` | `GET /live` | Offener, sichtbarer Browser-Tab | **maximal 4/s**; nur eine Anfrage in Arbeit |
| Browser: Service `/debug` | `GET /status` | Öffnen, manueller Aktualisieren-Knopf, relevante Aktionen | **Keine** |
| Flutter im Hintergrund / andere Seite | — | Keine Live-Daten nötig | **0/s** |

**Wichtig:** 4 Hz gelten **pro aktiver Ansicht bzw. Client**. Öffnen Android-App und Browser gleichzeitig dieselbe Einheit, können insgesamt ca. 8 GET/s entstehen. HTTP/TCP-Header, WLAN-Frames und Wiederholungen kommen zur JSON-Nutzlast hinzu. Der tatsächliche Serverdurchsatz ist deshalb auf Hardware zu messen.

## Neue Firmware-API

`GET http://<geraet>/api/v1/live`

Beispielantwort (`HTTP 200`, `application/json`):

```json
{"ok":true,"position_deg":-25.875}
```

Dieser Beispiel-JSON-Body hat **34 Byte** (ohne HTTP/TCP-Overhead). Bei 4 Hz entspricht das **136 Byte/s reine Nutzlast**, solange die Antwortfrequenz erreicht wird. Die Position ist der **vom Bewegungsplaner befohlene Winkel**, keine sensorisch gemessene Istposition. Negative und positive Winkel bleiben unverändert (keine Modulo-360-Darstellung). Bei ungültiger Sollposition wird kein erfundener Winkel übertragen.

Der Handler verwendet einen `char[72]`-Puffer und ruft weder Wi-Fi-, NTP-, EEPROM- noch TMC-Diagnosefunktionen auf. `/status` bleibt für seltene Gesamt-Snapshots bestehen. `/device` liefert `api_version: 1`, `api_minor: 2` und `capabilities.live_position: true`, worüber Flutter den neuen Pfad aktiviert.

## Schutz gegen Überlast und Verbindungsabbrüche

- **Flutter:** Ein gemeinsames `ReefApi`-Objekt serialisiert HTTP-Anfragen je Host. Das verhindert gleichzeitige *angeforderte* Aktionen im App-Code. Die Motoransicht überspringt 250-ms-Ticks bei laufendem GET, Speichern, Snapshot oder Motoraktion.
- **Flutter:** Ein fehlerhafter Zonenabruf verhindert keine bereits bestätigte Winkelanzeige. Der Live-GET hat 1,8 s Antworttimeout. Auf Fehler folgt mindestens 1,2 s Pause; nach mehreren Fehlern wird die Position als **veraltet** angezeigt. Ein Timelimit auf einem Dart-`Future` garantiert nicht in jeder Transportimplementierung, dass die zugrunde liegende TCP-Operation sofort abgebrochen wird; dafür ist ein On-Device-HIL-Test erforderlich.
- **Flutter:** `ValueListenableBuilder` und `TweenAnimationBuilder` animieren allein die Positionsgrafik über 250 ms. Andere Controls und Zonen werden nicht für jede Position neu konstruiert.
- **Browser:** Promises der HTTP-Aufrufe werden sequenziert. Live-Aktualisierungen sind bei Debug-Seite, Hintergrund-Tab, motorischen Aktionen oder laufendem Fetch gesperrt. Der SVG-Winkelmarker wird verändert, ohne den Zonenbogen vollständig neu zu rendern.
- **Keine Extrapolation:** Bei Funkproblemen wird nicht behauptet, eine unbekannte echte Motorposition vorauszusagen.

## Verifikation / Messgrenzen

Hostchecks über `bash scripts/test-all.sh` prüfen C11-Logik, C++-Syntax (Servo D5, D8, Stepper, C3-Referenz), HTTP-/Webvertrag, JavaScript-UI, API-Routing, OTA-Vertrag und neue Performance-Quellcodeinvarianten. Die Zahl 4 Hz stammt aus der implementierten Timerkonfiguration, **nicht** aus einer gemessenen WLAN-Latenz.

Zusätzlich sind vier Flutter-API-Regressionstests in `apps/reefsweep_flutter/test/reef_live_api_test.dart` hinzugekommen (Live-Wert, ungültiger Wert, per-host-Single-Flight, nur ein GET beim initialen Zonenladen). Flutter-SDK und PlatformIO-Crosscompiler stehen in der hier verwendeten Prüfungsumgebung nicht zur Verfügung; `flutter analyze`, `flutter test`, `flutter build apk --debug` und die drei PlatformIO-Firmwarebuilds müssen auf Windows laufen.

### HIL-Messung auf dem Wemos D1 mini

1. Firmware **0.7.1-dev** flashen und WLAN stabil verbinden. `curl http://<ip>/api/v1/device` muss `api_minor:2` und `live_position:true` zeigen.
2. **Mitgelieferten Host-Benchmark** aus Git Bash starten:

   ```bash
   python scripts/benchmark_live.py 192.168.178.101 --samples 100 --interval 0.25 --csv live-latency.csv
   ```

   Das Skript stellt nur serielle GETs an `/live`, führt keine Motorbefehle aus und misst Antwortzeiten (p50/p95), Fehler und effektiv erreichte Abfragerate. RSSI und freier RAM müssen ergänzend aus einem einmaligen Status-Snapshot entnommen werden.
3. Android-Geräteübersicht öffnen: 4-Hz-Last bei laufender Servo-Bewegung; Flusswinkel und sichtbare Frameaussetzer beobachten.
4. Zu Einstellungen / Diagnose wechseln: prüfen, dass **keine** GET-/live mehr abgesetzt werden.
5. Browser `/` und `/debug` separat prüfen; bei gleichzeitiger Benutzung der Clients auf Fehler und Taktverminderung achten.
6. WLAN-Verlust simulieren: Fehlermeldung/Veraltet-Anzeige, kein aktorischer Nebeneffekt, erfolgreicher Wiederanlauf.

## Firmware-/App-Kompatibilität

Dies ist **weiterhin JSON HTTP API v1**, noch **kein Protobuf**. Neue App-Funktionen hängen von gemeldeten Capabilities ab. Nach der geplanten bewussten Protobuf-Migration wird der erste Protobuf-Vertrag die Abwärtskompatibilitäts-Baseline für ältere **Protobuf**-Firmware. Vorher gibt es keine Garantie für die alte JSON-Prototyp-Firmware. Der neue `/live`-Pfad kann nur mit der neuen Firmware verwendet werden; die App blendet diese Live-Funktion bei fehlender Capability aus.

## Offene Punkte

- Reale ESP8266-HTTP-Latenz, Verbindungsabbrüche, Jitter und Visualisierungsframezeiten messen.
- Die zugrunde liegende HTTP-Operation bei einem Dart-Timeout ggf. aktiv abbrechen, falls der HIL-Test ein TCP-Warteproblem zeigt.
- Motorzustand und Fehlerstatus ändern sich auch zwischen Snapshots; bewusst wird **nur der Winkel** häufig aktualisiert. Statusfehler/-modi sind ohne Befehlsfolge nicht live garantiert.
- Für kommerziellen Betrieb fehlen Authentifizierung und verschlüsselte lokale Steuerung. Stepper-Homing benötigt weiter HIL und ist kein sicherheitsgerichteter Endschalter.

Weitere Darstellung: [ARCHITECTURE_CURRENT.html](ARCHITECTURE_CURRENT.html).
