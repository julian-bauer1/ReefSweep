# ReefSweep v0.5.3 - Kundenansicht und Service & Debug

## Erreichbare Seiten

- **Kundenansicht:** `http://192.168.4.1/` (waehrend des 10-Minuten-Setup-APs), oder `http://<Heimnetz-IP>/`
- **Service & Debug:** `http://192.168.4.1/debug` bzw. `http://<Heimnetz-IP>/debug`
- Beide URLs liefern dasselbe HTML aus Program-Flash; der Browser blendet abhaengig vom Pfad nur die passende Seite ein. Kein externes JavaScript, keine Cloud.

## Kundenansicht

- Winkelanzeige: vom Servo angeforderte **Sollposition**, keine gemessene Istposition.
- **Pendeln starten / Pendeln pausieren**: derselbe Button. Bei AUTO aktiviert und hervorgehoben; bei Pause deaktivierte Markierung. Start aktiviert den Servo bei Bedarf automatisch. Pause haelt Servo-PWM und damit Haltemoment aufrecht.
- **Motor AUS**: zweiter, sicherheitsrelevanter Befehl; trennt PWM und damit Haltemoment. Bei noch nicht freigegebenem Servo als aktiv markiert. Ein weiterer Start aktiviert PWM bei der zuletzt gespeicherten Sollposition; das kann beim Servo eine reale Stellbewegung ausloesen.
- **Fuetterung**: aktivierter Button bei laufender Fuetterungspause mit Restzeit. Erneuter Klick beendet die Pause und startet AUTO. Laeuft die Schwenkbewegung nicht, ist die Fuetterungsschaltflaeche deaktiviert.
- Manuell einen Zielwinkel anfahren, mit Rampe. Motor automatisch aktivieren. Das Markieren der manuellen Bewegung folgt dem Geraete-Modus.
- Drei Schnellprofile (Sanft / Reef / Dynamisch). Gewaehltes, *tatsaechlich angewendetes* Profil wird markiert. Seit v0.5.4 wird das Profil im aktiven Automatikbetrieb ohne Stop/Start geaendert; der Flash-Speicher wird vorgemerkt. Bei ausserhalb des Zielbereichs stehender Welle oder inkompatiblen Sektoren wird die Anforderung **ohne Stoppen abgelehnt.
- Bis zu vier zuvor gespeicherte Favoriten direkt anfahren.

## Service & Debug

- Echtzeit-Diagnose: Sollwinkel, manuelles Ziel, Betrieb, Geschwindigkeit, PWM, freier Heap, Laufzeit, WiFi-Modus, Signalpegel, verbundene AP-Clients, Firmwareversion, Speicherstatus und Sektorindex.
- Optionen fuer Neustart-Automatik; der aktive Zustand wird dauerhaft markiert.
- Erweiterte Bewegungsparameter, Servo-Kalibrierassistent, Favoriten bearbeiten, Sektoren.
- WLAN-Konfiguration, aktuelle DHCP-IP und mDNS-Adresse als anklickbare Links, AP-Countdown, Firmwareupload.
- Kalibrierassistent aktiviert den Servo jetzt selbst, **aber nur nach einem expliziten Kalibrierstart aus STOPPED** und nach der Sicherheitsabfrage. Einen separaten Servo-An-Button gibt es nicht.

## WLAN-Scan / Mesh

`GET /api/v1/wifi/scan` liefert pro Kombination aus SSID und Sicherheitsklasse (`open` / geschuetzt) nur ein Ergebnis. Mehrere gleichnamige APs werden zusammengefasst; der gemeldete `rssi` ist der staerkste Wert und `aps` die Anzahl gefundener Zugangspunkte, z.B.:

```json
{"ok":true,"scanning":false,"networks":[{"ssid":"FRITZ!Box 7590 JA","rssi":-58,"open":false,"aps":4}]}
```

Wichtig: Es wird nur die SSID gespeichert, **keine BSSID**. Das Geraet darf sich bei Neustart/Verbindungsverlust weiterhin mit einem anderen AP derselben Mesh-SSID verbinden. Mehrere unterschiedliche Sicherheitsklassen unter einer SSID bleiben aus Sicherheitsgruenden getrennt.

## Sicherheit / Einschraenkungen

- Die Version ist ein **lokaler Prototyp ohne AP-Passwort / Web-Login**. Setup-AP 10 Minuten nach jedem Neustart, danach aus. Nicht per Portfreigabe ins Internet stellen.
- Start und manuelles Anfahren geben PWM automatisch frei; bei einem offenen Servo ohne Winkelrueckmeldung kann es dabei zu einer unmittelbaren Stellbewegung kommen. Mechanische Begrenzung und ersten Test ohne Servohorn beibehalten.
- Das ESP8266-Stackfix aus v0.5.2 ist in dieser Version enthalten. Ein Hardware-Cross-Build und Stabilitaetstest am Wemos sind weiterhin erforderlich.
- "Kunden" und "Service & Debug" sind hier **zwei Ansichten, keine Zugriffsrechte oder Authentisierung**. Spaeter Passwort/Benutzerrollen ergaenzen.

## Erweiterung v0.5.4

Die Kundenansicht hat jetzt drei editierbare Schwenkparameter und Live-/Save-
Buttons. Service & Debug uebernimmt nun auch erweiterte Werte waehrend AUTO.
Die wichtigsten Schutzregeln stehen in `docs/LIVE_TUNING_V054.md`.
