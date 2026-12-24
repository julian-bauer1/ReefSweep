# 028 – Konfigurierbarer Stepper-Verfahrwinkel

Firmware **0.9.2-dev**, Flutter **0.2.7+17**.

## Ziel

Der TMC2209-Stepper ist nicht mehr auf den aus der Servo-Architektur übernommenen Bereich `-90° ... +90°` begrenzt. Der mechanische Gesamt-Verfahrwinkel wird für den Stepper in den Entwickleroptionen eingestellt.

- Einstellbereich: **90° bis 360° Gesamtweg**
- 180° => `-90° ... +90°`
- 270° => `-135° ... +135°`
- 360° => `-180° ... +180°`
- Bestehende Service-Daten werden beim Upgrade als **180°** migriert. Es erfolgt keine automatische Erweiterung der Mechanik.
- Servo bleibt unverändert auf `-90° ... +90°` begrenzt.

Mehr als 360° ist absichtlich noch nicht Teil dieses Modells: Ab mehreren Umdrehungen sind absolute Winkel, Zonenanzeige, Kabel-/Schlauchführung und Referenzierung nicht mehr eindeutig als einzelner Kreisbogen darstellbar. Das ist keine Grenze des Schrittmotors und kann später als echtes Multi-Turn-Modell ergänzt werden.

## Entwickleroptionen

Neuer Parameter:

`Mechanischer Verfahrwinkel (90–360°)`

Eine Änderung ist nur bei ausgeschaltetem/stillstehendem Motor möglich. Sie wird zunächst im RAM übernommen und erst über **Dauerhaft speichern** persistiert. Der neue Bereich muss den aktuellen gemeinsamen Zonenplan enthalten.

Nach Änderung des Verfahrwinkels ist die Stepper-Referenz ungültig und SmartCalibration muss erneut ausgeführt werden. Beim Homing wird der erkannte Anschlag abhängig von der Referenzrichtung auf die neue mechanische Endlage gesetzt.

## Darstellung

Flutter und Geräte-Weboberfläche verwenden nicht mehr grundsätzlich einen Halbkreis:

- 180° => Halbkreis
- 270° => Dreiviertelkreis
- 360° => Vollkreis

Zonen, Grenzmarkierungen und Sollposition werden auf demselben absoluten Winkelmodell gezeichnet. Der Profil-Editor verwendet ebenfalls den tatsächlichen mechanischen Kreisausschnitt.

## Persistenz

Das Service-Format in den vorhandenen 17 reservierten Bytes wurde intern von Version 1 auf Version 2 erweitert. `travel_deg` wird in zwei bisher freien Bytes abgelegt. Version-1-Datensätze werden mit 180° eingelesen; das übrige EEPROM-Layout bleibt unverändert.

## Prüfung

- 18/18 native Tests grün
- 270°- und 360°-Motion-Envelope explizit getestet
- 90–360° Service-Validierung und Persistenz getestet
- TMC2209-, Servo-, D1-mini- und C3-C++-Syntaxchecks grün
- dynamische Flutter- und Web-Kreisbögen durch Source-/JS-Smokes geprüft
- vollständiges `scripts/test-all.sh` grün

Nicht in dieser Umgebung ausgeführt: echter Flutter/Android-Build und PlatformIO-ESP8266-Cross-Build. Diese beiden Schritte vor Hardwaretest lokal ausführen.
