# ReefSweep v0.5.9 – technischer Audit und Bereinigungsplan

## Umgesetzte Sofortkorrekturen

- Kundenansicht: Zonensteuerung vor Bewegung.
- Kurze Hilfetexte; sichere Grundbotschaft zur Sollposition und zu kalibrierten Endlagen bleibt sichtbar.
- Rot umrandete, zwischenzeitlich ungültige Endwinkel werden bei neuem Validierungslauf wieder zurückgesetzt (`#zoneLeft`, `#zoneRight`).
- Anzeigeversion/Release-Skript/Firmwareversion abgestimmt.

## Was wirklich implementiert ist

### Technische Bewegungsparameter
- `accel_deg_s2`: maximale Beschleunigungsrampe in Grad pro Sekunde im Bewegungs-Core.
- `dwell_ms`: Verweildauer an den äußeren Wendepunkten; die einzelnen `boundary_pause_ms` sind Pausen an inneren Zonengrenzen und davon unabhängig.
- API `/api/v1/config` setzt beide Parameter im laufenden Betrieb; `/api/v1/save` merkt Persistenz vor.

### Servo-Kalibrierung (manuell, kein Encoder)
- `/api/v1/calibration`: `begin`, `jog` (Schritte bis 2 Grad, UI ±0.2/±1), optional `center`, `left`, `right`, `finish`, `abort`.
- `begin`: ein laufendes Auto-/Manuellprogramm wird gestoppt und die erreichte Sollposition gehalten; Kalibrierung ist absichtlich keine Live-Konfigurationsänderung.
- `center`: nur einmal und vor den Grenzen; korrigiert die Soll-Nullstellung um maximal ±8 Grad ohne sofortigen Pulswechsel.
- `left`/`right`: speichert momentan angesteuerte Sollwinkel, keine physischen Anschläge.
- `finish`: aktiviert die beiden ermittelten Sicherheitsgrenzen und verlässt den Kalibriermodus. Die Weboberfläche ruft anschließend `save` auf und meldet einen möglichen Schreibfehler. Die Kalibrierlogik setzt Zonen auf **eine Zone** zurück; dies wird in der Weboberfläche vor dem Abschluss ausdrücklich angekündigt.
- `abort`: PWM ausschalten und alte Einstellungen wiederherstellen.
- Nicht mit eingesetztem Servohorn oder Pumpenlast unkontrolliert bis an mechanische Anschläge fahren.

### OTA-Firmwareupdate (ESP8266-Prototyp)
- HTTP Multipart an `/api/v1/firmware`, `Update.begin/write/end` (Arduino-ESP8266 eboot).
- Voraussetzungen: Setup-AP geschlossen (~10 min nach Boot), Heim-WLAN verbunden, Motor AUS/disarmed, Dateiname `reefsweep-d1-mini-*.bin`, freie Flashkapazität.
- Nach erfolgreichem Empfang Neustart. USB-Recovery weiterhin notwendig.
- Noch keine Signatur, strenge Board-/Versions-/Downgrade-Prüfung, Login, automatischer GitHub-Download oder robustes Rollback.
- Browser-/LAN-OTA ist im offenen Prototyp ein Sicherheitsrisiko; nie über Routerport erreichbar machen.

## Priorisierte technische Bereinigung

### P0 – vor Dauerbetrieb / externem Einsatz
1. Web-API authentifizieren und Setup-AP mit individuellem Passwort sichern. Aktuell sind nicht nur OTA, sondern auch Bewegungs- und Konfigurationsbefehle im lokalen Netz ohne Login möglich.
2. OTA mit verifizierter Gerätesignatur, Produkt-/Boardkennung und klarer Fehler- und Recoverystrategie absichern; während offener AP deaktiviert lassen.
3. Hardware-Sicherheitsprüfung: realen Servo-Puls-/Winkelbereich, Versorgung, Kollisionen, Verhalten bei Reset und Stellungsabweichung prüfen. Testweise nur ohne Pumpenlast.
4. Kalibrier-HIL-Test dokumentieren und Schutz gegen unbeabsichtigte Kalibrierung bei zugänglicher Kundenoberfläche prüfen.

### P1 – unmittelbar nächster Code-Cleanup
5. Kalibrierabschluss erhaltene Zonen bei unveränderten sicheren Grenzen wiederverwenden; nur bei geänderter Geometrie nachvollziehbar auf eine Zone zurücksetzen (aktuell immer eine Zone nach Abschluss).
6. Ein einziges konsistentes Zonenmodell bis 6 Zonen pflegen: alte API-Aliasse `/sectors`, `/geometry`, altes `sector_*` in UI/API, alte Profile und Favoriten entflechten oder kontrolliert entfernen. Vor dem Entfernen Speicher-/API-Migrationspfad festlegen.
6. Versionen aus einer einzigen Quelle erzeugen: Firmwaremakro, HTML-Titel, README, ZIP und Release-Skript müssen synchron sein.
7. API-/UI-Verantwortlichkeiten trennen: `network.cpp` HTTP-Transport/Validierung, Motor-Core von Arduino getrennt; HTML/JS als eigenständig testbare Assets statt große C++-String-Datei.
8. Validierung zentralisieren: eine gemeinsame Regelbasis für Sicherheitsgrenzen, Zonen, dynamische UI und Hosttests. Der Server bleibt allein verbindliche Instanz.
9. Dokumente konsolidieren: manche Dateien nennen noch v0.4.x, v0.5.2 oder „Sektoren“; Architektur, aktueller Stand und historische Entscheidungen klar trennen.

### P2 – nächster Funktionsmeilenstein
10. Simulierter und realer Langzeittest: Laufzeit, kontinuierliche PWM-Erzeugung bei Netzwerkverkehr/EEPROM-Schreiben, AP-Umschalten und OTA.
11. Versions- und Konfigurationsmigration über einen festen Satz alter EEPROM-Layouts und Grenzfälle testen; einzelne Validierungschecks in CI.
12. AS5600/TMC2209 auf eigenem HIL-Testaufbau vorbereiten, getrennte Stepper-/Servo-Schnittstellen (Kalibrierung bei Servo nur PWM, Stepper später echte Sensorposition).
13. Private GitHub-Releases nur über autorisierten Client/Gateway abrufen; Zugangstoken nicht in Gerät oder App einbetten.

## Verifikationsstatus

Hosttests werden mit `bash scripts/test-all.sh` ausgeführt. Plattformübergreifender ESP8266-Cross-Build und Hardware-Abnahme bleiben gesondert zu bestätigen.
