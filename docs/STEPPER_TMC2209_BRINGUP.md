# ReefSweep v0.7.0-dev – TMC2209 ohne AS5600: Verdrahtung und Erstinbetriebnahme

**Status: prototypische Stepper-Firmware, echte Hardwareprüfung steht noch aus.** Die dokumentierte ältere `STEPPER_HARDWARE.md` beschreibt einen AS5600-Ausbau und ist **nicht** die Verdrahtungsgrundlage dieser Variante.

## 1. Drei Firmwarevarianten (Wemos D1 mini / ESP8266)

| PlatformIO-Environment | Motor | Anschluss | Board-ID |
| --- | --- | --- | --- |
| `d1_mini` | Servo (Standard) | PWM D5 / GPIO14 | `esp8266-d1-mini` |
| `d1_mini_servo_d8` | Servo, optional | PWM D8 / GPIO15 | `esp8266-d1-mini-servo-d8` |
| `d1_mini_stepper` | TMC2209 STEP/DIR + UART | untenstehend | `esp8266-d1-mini-tmc2209` |

Servo-D8 ist **nur** für nachweislich bootfähige Baugruppen gedacht: GPIO15/D8 ist ein ESP8266-Strapping-Pin und muss beim Reset LOW bleiben. Manche Servos/Schaltungen beeinflussen das Signal. Für die bisherige Servo-Hardware ist D5 unverändert Standard.

## 2. Stepper-Anschluss: D1 mini → TMC2209 StepStick

| Wemos D1 mini | ESP-GPIO | TMC2209-Modul | Funktion |
| --- | --- | --- | --- |
| D5 | GPIO14 | STEP | Schrittimpulse |
| D6 | GPIO12 | DIR | Drehrichtung |
| D7 | GPIO13 | EN / ENN | Treiberfreigabe, LOW aktiv |
| D2 | GPIO4 | PDN_UART über ca. **1 kΩ Serienwiderstand** | SoftwareSerial TX, Ein-Draht-UART |
| D1 | GPIO5 | PDN_UART direkt | SoftwareSerial RX, Rücklesekanal |
| 3V3 | — | VIO / VCC_IO (sofern Treibermodul 3,3-V-kompatibel) | UART-/STEP-/DIR-Logik |
| GND | — | GND | Gemeinsame Masse mit Motorversorgung |
| externes Motornetzteil **+** | — | VM / VMOT | Separates Motornetzteil gemäß Motor/Modul |
| externes Motornetzteil **−** | — | GND | Motorversorgung Masse |
| Motor Spule A | — | A1/A2 (oder OA1/OA2) | Ein zusammengehöriges Spulenpaar |
| Motor Spule B | — | B1/B2 (oder OB1/OB2) | Anderes Spulenpaar |

- **MS1 und MS2 auf LOW/Adresse 0** gemäß Modulschaltplan konfigurieren (Jumper/Lötbrücken!). Firmware erwartet UART-Adresse 0.
- **ENN beim Reset HIGH/gesperrt:** externer Pull-up von etwa 10 kΩ nach VIO, sofern auf dem Modul nicht bereits vorhanden; die Firmware setzt ENN erst nach erfolgreicher Initialisierung auf LOW.
- **Mindestens 100–220 µF Low-ESR-Pufferkondensator** direkt zwischen VM und GND, mit ausreichend Spannungsfestigkeit für die tatsächlich verwendete Versorgung; Modulvorgaben beachten.
- **TMC2209-Sense-Widerstand `RSENSE=0,11 Ω` ist im Treiber vorläufig angenommen.** R110-Markierung / Modulbezeichnung vor Einschalten prüfen und gegebenenfalls Quellcode anpassen. Sonst ist der eingestellte Strom nicht verlässlich.
- **3,3 V ist die Logikspannung, nicht die Motorspannung.** Motor niemals aus dem ESP-USB/3V3-Pin speisen. Gemeinsame Masse zwingend. DIAG nicht erforderlich: StallGuard-Rohwerte werden über UART ausgelesen.
- UART-Verdrahtung ist von der konkreten TMC2209-Trägerplatine abhängig: Prüfen, dass **PDN_UART überhaupt zugänglich bzw. auf UART-Modus geschaltet** ist. Nicht ungeprüft das Pinout einer anderen StepStick-Revision übernehmen.
- Spulenpaar mit Ohmmeter bestimmen. Motorkabel **niemals unter Spannung** stecken oder abziehen. Board/Motorversorgung bei Verdrahtungsänderungen abschalten.

## 3. Erster Test – ohne Pumpe, ohne automatische Referenzfahrt

1. Wemos und TMC2209 spannungslos verdrahten. Motordaten/Spulenpaare/Sense-Widerstand und VM-Elko prüfen; Schrittbereich mechanisch frei halten.
2. Erst USB verbinden, danach Motorversorgung nach Modulvorschrift. Zunächst Motorstrom auf konservative **300 mA RMS** begrenzt (Firmwaredefault; **vorher mit Motor-Nennstrom und RSENSE abgleichen**).
3. Build und Flash über Git Bash:

   ```bash
   cd /c/GIT_JB/ReefSweep
   bash scripts/pio.sh run -e d1_mini_stepper
   bash scripts/pio.sh run -e d1_mini_stepper -t upload --upload-port COMx
   bash scripts/pio.sh device monitor --port COMx -b 115200
   ```

4. In der USB-Konsole `stepdiag` eingeben. **Nur bei bestätigtem UART** fortfahren. Wenn Diagnose fehlschlägt: Masse, PDN_UART, 1-kΩ-Link, VIO, MS1/MS2 und Netzteil kontrollieren.
5. Ohne montierte Pumpe `stepjog 20` und danach `stepjog -20` prüfen. Max. 40 Schritte pro Befehl und 160 pro Neustart, **keine normale App-Fahrt ohne Referenz**. Das sind elektrische Schrittpulse, keine Gradwerte.
6. Die App erkennt nach Verbindung `motor_kind=2` und zeigt *Schrittmotor*, *Referenzierung erforderlich* und TMC-Diagnose. Falls WLAN noch nicht eingerichtet ist, über den Geräte-Setup-AP koppeln.
7. In Geräteeinstellungen 10-mal **innerhalb von 30 Sekunden ab dem ersten Tippen** auf die Firmwareversion tippen. Die ersten 9 Tipps sind ohne Hinweis; beim 10. öffnet sich ein Popup. Unter Entwickleroptionen `sg_threshold` sowie `home_direction`, `home_pps` und Wegbegrenzung kontrollieren, mit **Übernehmen (RAM)** testen und nur bei Erfolg **Dauerhaft speichern**.
8. Erst danach, unter Beobachtung mit Freigang und sofortiger Abschaltmöglichkeit, einmalig *Smartkalibrierung jetzt starten*. Sie fährt mit der **separaten Homing-Geschwindigkeit**. Durch `homecancel` bzw. die App abbrechen, falls nicht plausibel. Ein realer Endanschlag darf nicht als sicherheitsgerichteter Stopp angenommen werden.
9. **Automatische Smartkalibrierung nach Boot** erst bei erfolgreich durchgeführter HIL-Abstimmung einschalten und **explizit speichern**. Bei jedem Boot ist die absolute Position ohne Encoder unbekannt; die normale Bewegung bleibt bis zur gültigen Referenz gesperrt.

## 4. Grenzen, Fehlerszenarien, Freigabe

- Sensorlose TMC2209-StallGuard4-Erkennung ist **drehzahl- und lastabhängig**. Bei kleinen Drehzahlen (und je nach StealthChop-Betrieb) kann der Anschlag unzuverlässig erkannt werden; sie ist kein Ersatz für einen Endlagenschalter oder unabhängige mechanische Sicherheitsfunktion.
- Referenzieren max. **30 Sekunden**, max. `home_max_steps` und zusätzlich 8000 Firmware-Sicherheitsschritte. Erkennung verlangt zunächst plausiblen unbelasteten Wert und erst danach mehrere niedrige SG-Werte. Das Verfahren ist **noch nicht auf deiner Motor-/TMC2209-Kombination validiert**.
- Der reale Firmware-Bewegungsbereich bleibt vorerst **−90° bis +90°**, größere Stepperbereiche sind noch kein freigegebener Fahrmodus. Ohne Encoder nur rechnerische Positionsfortschreibung; bei Schrittverlust ist sie falsch.
- Stepper bleibt beim Einschalten und nach Flashen **deaktiviert**, es sei denn automatische Referenzierung wurde vorher mit gültiger Schwelle dauerhaft aktiviert. Die Boot-Referenz darf den Motor aktivieren und zur mechanischen Grenze bewegen – **bei ersten Tests unbedingt deaktiviert lassen**.
- `stepjog` ist nur auf USB/Seriell für den Ersttest verfügbar. `home`/`homecancel` können ebenfalls per USB ausgelöst werden. `ota` benötigt weiterhin einen signierten Firmware-Update-Pfad; Board-ID der Variante muss passen.
- Firmware unter ESP8266 benötigt Timing-Messungen auf echter Hardware: STEP-Jitter, serieller UART-RX und WLAN können unter Last interferieren. Der Build oder ein C++-Syntaxcheck beweist keinen zuverlässigen Antrieb.

## 5. Fehlerdiagnose

| Symptom | Prüfpunkt |
| --- | --- |
| `UART_UNAVAILABLE` | GND, 3V3 VIO, PDN_UART, SoftwareSerial-Pins D1/D2, 1-kΩ-Link, UART-Adresse 0, RSENSE-Modul |
| Keine Schritte | ENN LOW nur bei aktivem Versuch, STEP D5, DIR D6, VM, Spulenpaare, strombegrenzender Treiber |
| Falsche Richtung | Richtung in Entwickleroptionen ändern; bei Stufe 1 ohne Motorlast beobachten |
| Homing läuft in Timeout | SG-Schwelle, Last/Drehzahl, mechanische Freigängigkeit, Test ohne Pumpe |
| Homing erkennt falschen Anschlag | Schwelle und Strom nicht plausibel; Referenzfahrt abbrechen; Hardware-Endschalter/Encoder vorsehen |
| App zeigt keine Stepper-Einstellungen | `/api/v1/device`: `motor_kind=2` plus `capabilities.smart_homing=true` prüfen, Gerät neu identifizieren |

**Wichtig:** Diese Anleitung ist das aktuelle TMC2209-Protoypenprofil ohne AS5600. Das ältere AS5600-Konzept bleibt nur als dokumentierte Zukunftsoption erhalten.
