# ReefSweep: Motorprofile, Grenzen und Kalibrierung (v0.1.6)

## Verbindlicher Gerätevertrag

`GET /api/v1/device` meldet die **vom aktiven Motortreiber** gelieferten Fähigkeiten:

- `motor_kind`: 1 = Positionsservo, 2 = Stepper, 3 = Simulator. Fehlend/andere Werte = `unknown` in der App.
- `motor_min_deg` / `motor_max_deg`: Fahrbereich des Treibers in **absoluten, ungerollten Grad**.
- `capabilities.position_feedback`: Istwert vorhanden (nicht mit Sollwinkel verwechseln).
- `capabilities.reference_required`: Referenzfahrt vor Bewegung nötig.
- `capabilities.calibration`: nur bei Servo-Treiber mit unterstütztem Nullpunktabgleich.
- `capabilities.can_hold`: Haltemoment im aktivierten Zustand.
- `board`: reale Firmware-Buildkennung aus `board_profile.h`; nicht aus Motortyp herleiten.

`GET /api/v1/status` enthält `motor_referenced`, `motor_fault` und weitere Bewegungszustände. Die App hält das zuletzt **verifizierte** Motorprofil auch offline vor; alte Einträge ohne diese Angaben sind `unknown`, nicht Servo. Die Geräte-ID bleibt für die Identitätsprüfung obligatorisch.

Die App verwendet Fähigkeitsprüfungen für sicherheitsrelevante Funktionen (Referenzierung, Kalibrierung, Rückmeldung) und den Motortyp für die Darstellung. Für Motorfunktionen gilt: Keine Referenz => keine Start-/Manuell-Bedienung bei `reference_required=true`.

## Servo-Nullpunkt und Anschläge

Nur diese drei Capture-Punkte werden angeboten:

1. **Nullpunkt** optional (Firmware erlaubt maximal ±8° und nur vor Anschlägen).
2. **Anschlag links**: Sollwinkel kleiner als −1°.
3. **Anschlag rechts**: Sollwinkel größer als +1°.

Für das sichere Einrichten kann der Servo in Schritten von ±1° und ±2° bewegt werden (bestehender `/api/v1/calibration`-Endpunkt). Es wird **kein Anschlag selbstständig gesucht oder mechanisch erkannt**. Der Benutzer bewegt vorsichtig und erfasst die zulässige Grenze selbst. `finish` erfordert beide Anschläge und eine Position innerhalb des Bereichs. Danach erfolgt ein `POST /api/v1/save`. `abort` löst den Motor und stellt die vorherige Laufkonfiguration wieder her.

Bei fehlendem Gerät, falscher Geräte-ID oder nicht unterstütztem Treiber wird keine Kalibrierung ermöglicht. In der Demo werden nur die UI und Winkel modelliert; kein Motor wird angesteuert.

## Drehbereich über 180°

**Nicht** den Winkel modulo 360 rechnen: −270°, +90° und +450° können verschiedene absolute Stellungen derselben Achse sein. Der bestehende Halbkreis bleibt für Positionsservos mit ±90° erhalten; ein erweiterter Bereich wird in der App als lineare absolute Winkelskala dargestellt. Das UI-Modell und Zonenmodell können z. B. −270° bis +270° darstellen.

**Wichtig: Das ist noch keine Stepper-Motorfreigabe.** Die Firmware in `reef_core/motion_planner.c` und die Servo-Kalibrierung in `reef_app/controller.c` haben noch ausdrücklich ±90° als Sicherheitsgrenze. Die reale Firmware erhält mit diesem Patch **keine** größere Fahrstrecke. Die Stepper-Demo ist ein **zukünftiges Hardwareprofil**, nicht ein Abbild der momentan flashbaren Stepper-Firmware.

Vor einer realen Stepper-Freigabe noch festlegen:

- Mechanisches Bezugssystem (absoluter Winkel relativ zum Nullpunkt vs. endloser Drehmodus).
- Homing-Sensor/Referenzverhalten, Grenzen ohne Encoder, Schritte, Mikroschritte, Getriebe, Drehrichtung.
- Kabelmanagement: Ohne Schleifring kann ein Drehbereich über ±180° Leitungen verdrehen.
- Dynamische Sicherheitsgrenzen in `reef_core`, `controller`, Settings-Schema und OTA-/Hardwarevarianten; Tests für ±270°, mehrere volle Umdrehungen, Endschalter und Spannungsverlust.
- Den gemeldeten Motortyp ausschließlich aus **tatsächlich aktivem Treiber/Board-Konfiguration** ableiten, nicht manuell in der Kunden-App auswählen.

## Hardware- und Sicherheitsgrenzen

Die bisherige C3-Referenzimplementierung hat noch **keinen** fertigen Stepper-Treiber. `REEF_BOARD_HAS_SERVO=0` ist keine Zusicherung, dass ein Stepper implementiert ist. Die Demo erlaubt manuell das zukünftige Profil umzuschalten; bei realen Geräten ist der Typ nicht wählbar. Die bestehende PWM-/Motion-/OTA-Logik wird nicht durch die Darstellung übersteuert.
