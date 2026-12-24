# ReefSweep – P0 Beschaffung und Vorentwicklung Stepper (2026-10-26)

**Status:** technische Einkaufsempfehlung / keine bereits bestellten Komponenten. Ziel: Lieferzeiten von ca. 1–2 Wochen vorziehen, ohne vor der mechanischen Validierung ein eigenes PCB fertigen zu lassen. Die Preise sind grobe, unverbindliche **Einzelstück-Planungswerte** (EUR, inkl. MwSt. wo anwendbar; Versand separat). Aktueller Online-Preis und Verfügbarkeit vor Kauf prüfen. Vorhandene Komponenten vom Einkaufsbedarf abziehen.

## P0 Architekturentscheidungen

- Servo-Referenzaufbau bleibt bestehen. Für echte **parallele** Stepper-Tests ist ein zweiter ESP8266 D1 mini (oder anderer unterstützter Testcontroller) sinnvoll.
- 2-phasiger **bipolarer 4-Leiter-Stepper**, bevorzugt **direkt/koaxial** an die Pumpenschwenkachse gekoppelt; keine selbstgebaute Elektronik in P0.
- **TMC2209 StepStick** als Treiber: zuerst STEP/DIR/ENN, Motorstrom am Modul einstellen; UART erst als Zusatz für später. Noch keine sensorlose Endlagenreferenzierung.
- **AS5600** als absolutes Winkel-Feedback (I2C, 12 Bit); **diametral magnetisierter** Magnet auf rotierender Welle und sauber zentrierter Sensor auf festem Träger. Vom Sensor gemessener Winkel ist **nicht die Anzahl ganzer Umdrehungen**. Mechanische Schwenkgrenzen <360 Grad verhindern Mehrdeutigkeit und Kabelverdrehung.
- Softwarelimits liegen **innerhalb** unabhängiger mechanischer Anschläge. Anschläge sind Notbegrenzung, keine regelmäßigen Endpunkte. Optional später eigene unabhängige Endschalter.
- Motor-/Steuerungsgehäuse so weit wie möglich trocken / über Wasser; separate gelagerte Abtriebswelle gegen Quer-/Biegelast, keine dauerhafte Belastung der Motorlager durch den Pumpenarm.
- Spätere eigene Leiterplatte: ESP32-C3-MINI-1 + integrierter Treiber. **Erst nach** mechanischer und elektrischer Validierung.

## Einkaufsliste P0 – jetzt bestellen

| ID | Artikel und unverzichtbare Spezifikation | Anzahl | Budget je Stück | Warum / Auswahlhinweis |
|---|---|---:|---:|---|
| E01 | TMC2209 StepStick/Bigtreetech V1.3, STEP/DIR/ENN, 3,3-V-VIO | **2** | 5–9 € | Ein Testexemplar + Reserve. Kein nackter QFN-Chip. [Beispielanbieter](https://www.roboter-bausatz.de/p/bigtreetech-tmc2209-v1.3-schrittmotortreiber-uart) |
| E02 | AS5600 I2C-Breakout, **3,3-V-fähig** mit dokumentierter Pinbelegung und I2C-Pull-ups | **2** | 3–7 € | Messung + Reserve, 12 Bit / 0x36. [Beispielanbieter](https://soldered.com/de/products/positionssensor-as5600-breakout) |
| E03 | NdFeB-Magnete **diametral** magnetisiert, D6 x 2 bis 2,5 mm (oder passend laut Sensorboard), nicht axial | **5** | 0,5–2 € | 1 montiert, Reserve und Justageversuche. Magnetfeld, Abstand und Zentrierung prüfen |
| M01 | NEMA 8 **8HS15-0604D**, **4 Leiter**, 0,6 A/Phase, 4 Ncm, 20x20x38 mm, 4-mm-Doppelwelle | **1** | 15–26 € | Hauptkandidat Direktantrieb; rückwärtige Welle erleichtert Sensorversuch. [Maßdaten und Motor](https://www.omc-stepperonline.com/de/doppelwelle-nema-8-bipolar-4ncm-5-7oz-in-0-6a-6v-20x20x38mm-4-draehte-8hs15-0604d) |
| M02 | NEMA 11 **11HS12-0674D**, **4 Leiter**, 0,67 A/Phase, 7 Ncm, ca. 28x28x32 mm, 5-/4-mm-Doppelwelle | **1** | 11–25 € | Drehmoment- und Größenvergleich, falls NEMA 8 zu schwach. [Maßdaten und Motor](https://www.omc-stepperonline.com/de/doppelwelle-nema-11-bipolar-1-8deg-7ncm-9-91oz-in-0-67a-3-75v-28x28x31-5mm-4-draehte-11hs12-0674d) |
| C01 | Wemos D1 mini ESP8266, 4 MB Flash, 3,3-V-Logik | **1 zusätzlich** | 4–9 € | Vorhandenen D1 mini am Servo belassen, zweiten am Stepper nutzen; bei nur einem Testaufbau auf 0 reduzieren |
| P01 | 12-V-/2-A-DC-Netzteil, geprüfte sichere Steckernetzteil-Ausführung | **1** | 10–20 € | Prototyp-Treiberversorgung. Treiber regelt den Phasenstrom; 12 V ist **nicht** direkt an den Motor zu legen |
| P02 | Abwärtswandler 12 V → stabile 5 V, etwa 1 A oder mehr (einstellbar / vorkonfiguriert) | **1** | 2–6 € | Für späteren gemeinsamen Versorgungszweig. Beim ersten USB-Test den Wemos separat über USB versorgen; USB-Rückspeisung vermeiden |
| P03 | Elko **100–220 µF / mindestens 25 V**, möglichst Low-ESR | **3** | 0,5–2 € | Nahe am Motorversorgungsanschluss des Treibers; TMC2209-Empfehlung min. 100 µF |
| W01 | Lochrasterplatine/Adapter mit 2x8 StepStick-Buchsen, Schraubklemmen für VMOT und Motor | **1 Satz** | 4–10 € | Stabile Motorstromverdrahtung; kein stromtragender Motorpfad über wackliges Breadboard |
| W02 | Dupont-Kabel, JST-XH 4-polig samt Gegenstücken, Schrumpfschlauch, Litze | **1 Satz** | 6–15 € | Wiederholbar verkabelte Baugruppe, unterschiedliche Motorkabel berücksichtigen |
| W03 | 10-kOhm-Widerstände (mind. 2) und I2C-Pull-ups nur falls Sensorboard ohne Pull-ups | **1 Satz** | 1–4 € | 10k von Treiber-ENN nach VIO für **disabled on reset**; Sensor-Pull-ups nicht doppelt unnötig stark beschalten |
| K01 | Kugellager passend zur vorgesehenen Abtriebswelle, bevorzugt 4-mm-Welle für NEMA8-Test | **2 + 1 Reserve** | 1–4 € | Schwenkarm lagern, Pumpengewicht/Kippmomente nicht über Motorkugellager leiten; trocken verbauen |
| K02 | Starre spielfreie Wellenkupplung / Klemmnabe **4 auf 4 mm** (NEMA8) und ggf. **5 auf 4 mm** (NEMA11) | **je 1** | 2–6 € | Direkt/koaxial ohne Übersetzungsgetriebe; Schlupf unter Last prüfen |
| K03 | M3-Schrauben/Muttern, kleine Anschlag-Schrauben, Kabelhalter, 3D-Druck-Filament PETG/ASA | **1 Satz** | 5–15 € | Zwei mechanische Endbegrenzungen und Kabelschlaufe, Anpassungen 1–3 Iterationen |

**Budgetabschätzung:** bei neu zu kaufendem Zusatz-D1-mini, zwei Motorvarianten und je zwei Sensor-/Treibermodulen grob **90–190 € einschließlich Kleinteile und typischer Versandreserve**; ohne zweiten Motor und bei bereits vorhandener Stromversorgung entsprechend weniger. Beim Kauf über AliExpress auf **1–2 Wochen oder länger** planen, keine garantierte Lieferzeit. Händlerangebot und MwSt./Versand vor Bestellung prüfen.

### AliExpress-Suchbegriffe ohne riskante Artikelraten

- `TMC2209 V1.3 StepStick UART step dir 3.3V`
- `AS5600 magnetic angle encoder I2C 3.3V module`
- `6x2.5mm diametrically magnetized neodymium magnet AS5600`
- `8HS15-0604D NEMA 8 double shaft 4 wire 0.6A`
- `11HS12-0674D NEMA 11 double shaft 4 wire 0.67A`
- `MR84ZZ 4x8x3 bearing` **nur** wenn diese Maße zur gewählten Wellen-/Lagerkonstruktion passen; sonst richtige Maße nach CAD auswählen
- `TMC2209 stepstick adapter screw terminal`

Bei Motoren **nicht** rein nach NEMA-Größe kaufen: Strom/Phase, Phasenwiderstand, 4-Leiter-bipolar, Schaftdurchmesser, Längsmaß und Haltemoment überprüfen. Bei AS5600-Angeboten ausdrücklich **diametral** magnetisierte Referenzmagnete prüfen – viele beliebige Neodym-Scheibenmagnete sind axial magnetisiert und ungeeignet.

## Noch NICHT bestellen / abhängig von Messungen

| Artikel | Grund für die Zurückstellung |
|---|---|
| Eigene ESP32-C3-MINI-1/TMC2209-PCB | Motorformfaktor, Wärme, Versorgung und Lagerung noch nicht validiert |
| Weitere 5–10 identische Stepper | Tatsächliches Pumpen-/Kabeldrehmoment unbekannt |
| 9,5 mm flacher 28-mm-Pancake-Stepper | Sehr flach, aber Beispiel 11HS04-0504S nur 1 Ncm Haltemoment – kleiner heißt nicht kräftiger |
| Untersetzungsgetriebe/Schnecke/Slipring | Würde Direktantrieb, Kalibrierung und Bauvolumen verändern; erst nach Messung |
| IP67-Steckverbinder/Dichtungen/Spritzgusswerkzeug | Endgültige Gehäuse- und Umgebungsanforderungen fehlen |
| Zweiter unabhängiger Grenzsensor | Zunächst AS5600 + mechanische Anschläge, später bei Risikoanalyse nachrüsten |

## Aufbauten, die vor der eigenen Platine nachgewiesen werden müssen

### P1 – Motor- und Treibertest, trocken

1. Schrittpaare des 4-Leiter-Motors mit Ohmmeter identifizieren (Farben nicht voraussetzen), Motor ausgesteckt bei ausgeschalteter Versorgung.
2. Motor strombegrenzt über TMC2209/STEP-DIR antreiben; **ENN bei GPIO-Reset durch Pull-up deaktiviert**.
3. Wemos D1 mini: D5 GPIO14 STEP, D6 GPIO12 DIR, D7 GPIO13 ENN; TMC2209 VIO an 3V3, gemeinsame GND, VMOT an 12 V; 100–220 µF >=25 V nahe VMOT.
4. Motortreiberstrom **gemäß TMC2209-Modulschaltung/Referenzwiderstand und Motordatenblatt** einstellen; kein pauschaler VREF-Wert für alle Klone.
5. 1, 5, 15, 30 °/s fahren, Reversieren mit Beschleunigungsrampe; Strom, Temperatur und hörbares Geräusch messen. Nicht ununterbrochen in einen Anschlag drücken.
6. Haltestrom-Modus messen; Motor frei nur dann, wenn die Mechanik unbestromt nicht gefährlich verlagert wird.

### P2 – Encoder und Kalibrierung, trocken

1. AS5600: D1 GPIO5 SCL, D2 GPIO4 SDA, 3V3 und GND; I2C-Adresse 0x36 prüfen.
2. 6-mm-**diametraler** Magnet koaxial zur Sensormitte, typisch **0,5–3 mm** Luftspalt; Magnetdiagnose MD/ML/MH und AGC prüfen. Mit Motor in Betrieb messen, da dessen Magnetfeld den Sensor beeinflussen kann.
3. Encoderwert 0–4095 in Winkel konvertieren, Weg über 0/360-Übergang korrekt behandeln; Software-Nullpunkt und Endlagen in Flash speichern, **nicht** den Sensor-OTP wiederholt programmieren.
4. Ausgangswelle per Hand bewegen und Soll-/Istposition vergleichen. Signalausfall, verrutschter Magnet, widersprüchliche Winkel, unzulässiger Winkelbereich -> **Motor deaktiviert**.
5. Zwei **feste mechanische Anschläge** so positionieren, dass Pumpenkabel auch bei Firmwarefehler niemals verdreht/abgerissen wird. Software-Endlagen mit Sicherheitsreserve davor.

### P3 – Direktantrieb unter realer Pumpenlast

- Befestigungsgeometrie und Pumpenkabel erfassen: Pumpenmodell, Gewicht, Achsabstand, Schwerpunkt, maximale Schwenkweite.
- Erforderliches Moment am Schwenkarm mit Federwaage und Hebel in verschiedenen Positionen **mit eingeschalteter Pumpe im Wasser** bestimmen (nur an elektrisch sicher installierter Pumpe arbeiten).
- Beispiel: 1 N Kraft an 50 mm = **0,05 Nm = 5 Ncm**. Der NEMA8 mit **4 Ncm Haltemoment** wäre hierfür nicht ausreichend.
- **Projektziel:** Motor, Treiber, Kupplung und Lager müssen unter realer Last eine vorläufige Sicherheitsreserve (z. B. mindestens Faktor 2 gegenüber dem gemessenen Spitzen-Drehmoment) bei vorgesehener Geschwindigkeit haben; das ist ein technischer Prüfwert, keine Herstellerzusage.
- 24 h Test mit mehrfachen Positionswechseln, Motor-/Treibertemperatur, Strom und Schrittabweichung; 7 Tage anschließend im geplanten Trocken-/Spritzwasserumfeld.
- Kabel mit definierter flexibler Schlaufe führen; kein Slipring für den beschränkten Schwenkbereich.

### P4 – Gate vor eigener PCB

**PCB erst freigeben wenn:**

- [ ] ausgewählter Motor + Kupplung passen mechanisch und das erforderliche Drehmoment ist nachgewiesen;
- [ ] Encoder am vorgesehenen endgültigen Einbauort liefert unter Motorbestromung stabile Winkel;
- [ ] physische mechanische Endstopps und Kabelführung funktionieren;
- [ ] temperatur- und geräuscharmer Betrieb mit reduziertem Haltestrom bewertet;
- [ ] elektrischer Schutz inklusive Einschaltzustand und Resetverhalten gemessen;
- [ ] Gehäuse-Zielmaß, Motorstecker und Spannungsversorgung dokumentiert;
- [ ] Hardwarekosten und verfügbare Ersatzlieferanten geklärt.

## Vorläufige Steckbelegung für ESP8266-Test

| GPIO | Signal | Modul | Bemerkung |
|---|---|---|---|
| D5 / GPIO14 | STEP | TMC2209 | PWM-Servotreiber **nicht gleichzeitig** nutzen |
| D6 / GPIO12 | DIR | TMC2209 | Drehrichtung |
| D7 / GPIO13 | ENN | TMC2209 | aktiv LOW, 10 kΩ nach VIO für sicheren Reset |
| D1 / GPIO5 | I2C SCL | AS5600 | I2C-Bus nur 3,3 V |
| D2 / GPIO4 | I2C SDA | AS5600 | I2C-Bus nur 3,3 V |
| 3V3 / GND | Logik | beide Module | gemeinsame Masse |
| 12 V extern / GND | VMOT | TMC2209 | Netzteil nur zum MotorTREIBER, nicht an ESP8266-GPIO |

**UART am TMC2209 wird P1 bewusst nicht zwingend verkabelt** – passende Pins sind am D1 mini knapp und die Motorstromgrenze wird zunächst gemäß konkretem StepStick-Modul per Hardware eingestellt. Bei ESP32-C3 planen wir UART und Diagnoseschnittstelle fest ein.

## Ablauf mit Lieferzeit (ab Bestellung)

| Zeitpunkt | Arbeit | Benötigte Hardware | Ergebnis |
|---|---|---|---|
| Tag 0–1 | Stückliste überprüfen, bestellen, Pumpenmaße/Kabelweg bestimmen | Servo/Wemos vorhanden | P0 Einkauf ausgelöst |
| Tag 1–7 | Motor- und Abtriebs-CAD, Software-Treiber-Schnittstellen, Encoder-/Stepper-Hosttests | Keine neue Hardware | P1/P2 Software vorbereitet |
| Tag 7–14+ | Servo-/Webserver-Abnahme; 3D-Druck von Motorträger, Anschlägen und Lagerung | Vorhandene Komponenten | Mechanischer Prüfstand vorbereitet |
| Nach Lieferung | Stepper- und AS5600-Benchtest, Momentmessung | P0 Bauteile | Motorvariante wählen |
| Danach | mechanische Integration/Dauerlauf und Strom-/Thermik-Bewertung | P0 + 3D-Teile | PCB-Gate entscheidbar |

Liefertermine sind Schätzungen, nicht garantiert. Eventuell kritische Einzelkomponenten kann man für den frühen Test bei inländischen Anbietern bestellen; siehe oben verlinkte Beispiele.

## Quellen / Datenblätter (Stand 2026-10-26)

- [TMC2209 Hersteller / Datenblatt](https://www.analog.com/en/products/tmc2209.html)
- [TMC2209 Versorgung: >=100 µF am Treiber, Datenblatt](https://www.trinamic.com/fileadmin/assets/Products/ICs_Documents/TMC2209_datasheet_rev1.08.pdf)
- [AS5600 Sensorprinzip / Magnetfeld](https://github.com/adafruit/Adafruit_AS5600)
- [AS5600 Magnetanordnung](https://www.mouser.com/datasheet/2/588/AS5600_UG000254_2_00-1877354.pdf)
- [StepperOnline 8HS15-0604D](https://www.omc-stepperonline.com/de/doppelwelle-nema-8-bipolar-4ncm-5-7oz-in-0-6a-6v-20x20x38mm-4-draehte-8hs15-0604d)
- [StepperOnline 11HS12-0674D](https://www.omc-stepperonline.com/de/doppelwelle-nema-11-bipolar-1-8deg-7ncm-9-91oz-in-0-67a-3-75v-28x28x31-5mm-4-draehte-11hs12-0674d)
- [TMC2209 als Modul](https://www.roboter-bausatz.de/p/bigtreetech-tmc2209-v1.3-schrittmotortreiber-uart)
- [AS5600 als Modul](https://soldered.com/de/products/positionssensor-as5600-breakout)
