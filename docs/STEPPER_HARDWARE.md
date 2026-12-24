> **Hinweis (Stand 28.10.2026):** Dieses Dokument beschreibt das ursprüngliche AS5600-Konzept. Die jetzt entwickelte D1-mini-/TMC2209-Firmware **ohne AS5600** verwendet D1/D2 für UART statt I²C. Für Aufbau und Flashen ausschließlich [STEPPER_TMC2209_BRINGUP.md](STEPPER_TMC2209_BRINGUP.md) verwenden.

# ReefSweep - H3 Stepper-Hardware-Konzept (Entwurf)

Status: Architekturentscheidung / noch nicht auf realer Hardware verifiziert.

## Grundsatz

Der Stepper hat normalerweise keinen mechanischen Endanschlag. ReefSweep
braucht aber einen begrenzten Schwenkbereich, weil das Pumpenkabel nicht
dauerhaft verdrillt werden darf. Wir kombinieren daher:

1. Positionsmessung: magnetischer Absolutwinkelsensor AS5600 an der **Abtriebswelle**.
2. Benutzerseitige Kalibrierung: sichere Endwinkel in Software speichern.
3. Mechanisch feste Anschlaege ausserhalb des Softwarebereichs.
4. Nach dem Einschalten: reale Ist-Position lesen und gegen den erlaubten
   Bereich pruefen; bei Sensorfehler oder ungueltigem Winkel nicht starten.

Der AS5600 misst Winkel modulo 360 Grad, jedoch **keine Anzahl der vollen
Umdrehungen**. Den realen Bewegungsbereich deshalb mechanisch auf deutlich
unter eine Umdrehung beschraenken. Ist der Magnet nicht erkannt oder steht der
Encoder nicht in einer validen Lage, bleibt der Motor gesperrt.

## Prototyp auf Wemos D1 mini

Kleine StepStick-Platine mit TMC2209 und AS5600-Breakout. **Kein Wemos
Motor Shield erforderlich.** Das offizielle Wemos Motor Shield ist ein
I2C-Doppel-H-Bruecken-Treiber; fuer unseren leisen Stromregelungs-/
Mikroschrittbetrieb ist ein TMC2209 passender.

| Wemos Pin | GPIO | Signal | Empfaenger |
| --- | --- | --- | --- |
| D5 | 14 | STEP | TMC2209 STEP |
| D6 | 12 | DIR | TMC2209 DIR |
| D7 | 13 | EN (LOW aktiviert) | TMC2209 EN / ENN |
| D1 | 5 | I2C SCL | AS5600 SCL |
| D2 | 4 | I2C SDA | AS5600 SDA |
| 3V3 | - | Logik | AS5600 VCC und TMC2209 VIO (nur geeignete Module) |
| GND | - | gemeinsame Masse | AS5600 GND, TMC2209 Logik/Motor GND |
| Extern | - | VM | TMC2209 VM nach Motortreiber-/Motor-Datenblatt |
| TMC2209 | - | A1/A2/B1/B2 | Bipolarer 4-Draht-Stepper |

Vor dem Anschluss **Spulenpaare** des Motors ermitteln. Motorausgaenge
nicht bei eingeschalteter Versorgung umstecken. Motorversorgung nicht aus
dem USB-5V-Pin des Wemos beziehen. Geeigneten Pufferkondensator dicht am
Treiber platzieren und Stromgrenze gemaess Motordatenblatt festlegen.

Bei Verwendung eines TMC2209 mit 12-V-Netzteil begrenzt der Treiber den
**Spulenstrom**. Die nominelle Motorspannung allein ist kein hinreichendes
Auslegungskriterium. Versorgung und thermische Belastbarkeit vorab pruefen.
Die Chipdatenblatt-Angaben unterscheiden sich je nach Treiberplatine.

Servo D5 und Stepper STEP D5 koennen denselben Pin verwenden, da beides
**verschiedene Boardvarianten** sind. Die Firmware muss genau einen
Motortreiber je Board laden.

### Alternative mit zwei Endlagensensoren

Wenn zunaechst kein AS5600 verfuegbar ist: zwei 3,3-V-kompatible digitale
Hall-Sensoren mit zwei kleinen Magneten, an D1 und D2. Diese Belegung kann
**nicht gleichzeitig** mit AS5600 am gleichen Pinpaar verwendet werden.

- Beim langsamen Homing linke Referenz erkennen, Schrittzaehler nullen.
- Beim Einmessen rechte Referenz erkennen und Maximalweg in Schritten ermitteln.
- Beim normalen Betrieb nur innerhalb der Softwaregrenzen fahren.
- Nach Schrittausfall kann die berechnete Istposition falsch sein. Neuer
  Referenzlauf wird dann notwendig. Das ist keine absolute Positionsmessung.

### Sensorless Homing

TMC2209 StallGuard ist nicht unsere primaere Endlagen-Strategie: bei sehr
langsamen Bewegungen und geringer mechanischer Last kann das Verfahren nicht
als verlaesslicher Schutznachweis verwendet werden.

## Bedienablauf mit AS5600 (spaeterer H3 Stand)

1. Mechanik montieren und Magnet-Sensor-Abstand kalibrieren; Magnetdiagnose pruefen.
2. Boot: reale Winkelposition messen, Sensorfehler -> SAFE/DISABLED.
3. Service-/Kalibriermodus betreten: begrenzte Geschwindigkeit und Strom.
4. Linken sicheren Winkel **vor** dem harten Anschlag anfahren und speichern.
5. Rechten sicheren Winkel **vor** dem harten Anschlag anfahren und speichern.
6. Sicherheitsabstand, Spannweite und Referenz-/Nullwinkel validieren.
7. Werte mit Version und CRC in NVS/Flash speichern.
8. Danach alle Zielpositionen vor Ausgabe mit der gemessenen Position vergleichen;
   anhaltende Regelabweichung/Schrittausfall -> Motor sicher anhalten.

Die AS5600-Winkelrichtung und der Nullpunkt werden beim Einbau bestimmt.
Keine OTP-Burn-Kommandos des AS5600 fuer wiederholte Kalibrierungen benutzen;
Software-Offsets in unserem eigenen Flash speichern.

## H3.2 / H3.3 Produkt-Hardware

- ESP32-C3-MINI-1 oder kleineres kompatibles Modul.
- TMC2209-Chip mit Strommesswiderstaenden, Motorschutz, ausreichend Kupfer
  fuer Waermeableitung und sauberer STEP/DIR/EN-Beschaltung.
- AS5600 auf direkt an der Drehachse positionierter Mini-Sensorplatine,
  alternativ direkt auf der Hauptplatine bei passender Einbaulage.
- Direktantrieb; separater Lagerpunkt nimmt Radial-/Biegemomente der Pumpe auf.
- Mechanische Anschlaege bei aussen liegenden Winkeln, feste Kabelfuehrung.
- Steckverbindung und Feuchte-/Salzschutz; Elektronik trocken betreiben.
- Optional zweiter unabhaengiger Hall-Sensor zur Grenzueberwachung.

Die aktuelle Firmware v0.4.0 implementiert **nur die Servo-Kalibrierung anhand
der PWM-Sollposition**. Weder TMC2209 noch AS5600 sind in dieser Version
angeschlossen oder als Istpositions-HAL implementiert. Die gemeinsame
Bewegungsplanung in C soll aber weiterverwendet werden.

## Beschaffung und Benchabnahme

Konkrete Einkaufsliste mit **Stückzahlen, Motorreferenzen, 3,3-V-Kriterien, Mengen und Prüfgates**: [BESCHAFFUNG_P0_STEPPER.md](BESCHAFFUNG_P0_STEPPER.md).
