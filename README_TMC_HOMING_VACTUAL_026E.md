# ReefSweep 026E – TMC2209 SmartCalibration mit VACTUAL

## Warum

Die bisherigen Homing-STEP-Pulse wurden kooperativ im ESP8266-Mainloop erzeugt. WLAN, HTTP und UART verzögerten dadurch Pulse; aus eingestellten 1500 STEP/s wurden in den Hardwarelogs nur ungefähr 900–1000 STEP/s. StallGuard4 arbeitet laut TMC2209-Datenblatt bei mittleren Motordrehzahlen zuverlässiger und kann bei deutlich unter einer Umdrehung pro Sekunde instabil werden.

026E verwendet deshalb ausschließlich während SmartCalibration/Homing den internen TMC2209-Pulsgenerator `VACTUAL`. Normale ReefSweep-Fahrten bleiben unverändert über STEP/DIR.

## Entwicklerwerte

- Homing-Schrittfrequenz: 250–6400 STEP/s
- Default für frische Einstellungen: 3200 STEP/s
- Motorstrom: weiterhin 100–650 mA RMS
- SGTHRS: weiterhin 1–255, Ausgangswert 5
- Referenzweg: weiterhin maximal 8000 konfigurierte Schritte

Bei 3200 Schritten/Umdrehung entsprechen 3200 STEP/s genau 1 U/s bzw. 60 rpm; 6400 STEP/s entsprechen 2 U/s bzw. 120 rpm.

## Startempfehlung für den aktuellen NEMA-11-Test

1. 3200 STEP/s, 500 mA RMS, SGTHRS 5, max. Referenzweg 5000–8000 Schritte.
2. Einen Lauf ohne Anschlag/Festhalten protokollieren.
3. Einen Lauf mit kontrolliertem Anschlag protokollieren.
4. Falls die SG-Werte noch nicht klar getrennt sind, 4800 STEP/s testen; anschließend maximal 6400 STEP/s.
5. SGTHRS erst nach stabiler Geschwindigkeitswahl fein abstimmen.

Der Motor darf bei höheren Geschwindigkeiten nicht von Hand an rotierenden Teilen festgehalten werden, wenn Verletzungsgefahr besteht. Für einen echten mechanischen Endanschlag muss die Mechanik die Homing-Kräfte sicher aufnehmen.

## Log

Der Monitor zeigt u. a.:

```text
TMC2209 HOMING: VACTUAL generator start target_pps=3200 start_pps=400 ...
TMC2209 HOMING: steps=... command_pps=3200 SG_RESULT=... limit=10 free=yes ... TSTEP=...
```

`SG_max` wird nicht als Stallkriterium verwendet. Für StallGuard4 gilt weiterhin: geringerer `SG_RESULT` bedeutet höhere mechanische Last. Ein Stall wird erst nach etabliertem Freilauf und drei aufeinanderfolgenden `SG_RESULT <= 2*SGTHRS` akzeptiert.

## Geprüfte Alternativen

- SGTHRS allein erhöhen: verworfen, weil die bisherigen niedrigen Freilauf-Ausreißer Fehlreferenzen begünstigen.
- ESP8266-Hardwaretimer für STEP: technisch möglich, aber unnötig komplex neben WLAN.
- TMC DIAG-Pin: langfristig attraktiv und vom Hersteller für StallGuard vorgesehen, benötigt beim aktuellen Prototyp aber eine zusätzliche Leitung.
- VACTUAL: gewählt, weil der TMC2209 den Pulsgenerator selbst bereitstellt und damit Mainloop-Jitter aus der Referenzgeschwindigkeit entfernt.
