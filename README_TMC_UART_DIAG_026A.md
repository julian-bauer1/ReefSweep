# ReefSweep 026A - TMC2209 UART-Diagnose

Diese Zwischenversion erweitert ausschliesslich die Diagnose des TMC2209-Stepper-Treibers.
Die Motor- und Profilfunktionen aus 026 bleiben unveraendert.

## Diagnose verwenden

Nach dem Flashen der `d1_mini_stepper`-Variante den seriellen Monitor mit 115200 Baud oeffnen und eingeben:

    stepdiag

Die Firmware gibt jetzt aus:

- verwendete UART-Pins: D1/GPIO5 RX und D2/GPIO4 TX
- Baudrate: 19200
- TMC-Adresse: 0
- Rohwert von `test_connection()` vor und nach der Konfiguration
- bei gueltiger Antwort: IFCNT, IOIN, GSTAT und DRV_STATUS
- zusammengefassten ReefSweep-Status `uart_ok`, `fault` und `state`

Beispiel bei funktionierender Kommunikation:

    TMC2209 UART: probing RX=D1/GPIO5 TX=D2/GPIO4 baud=19200 address=0
    TMC2209 UART [before-config]: test_connection=0 -> RESPONSE OK
    TMC2209 UART [before-config]: IFCNT=... IOIN=0x... GSTAT=0x... DRV_STATUS=0x...
    TMC2209 UART [after-config]: test_connection=0 -> RESPONSE OK
    TMC2209 UART [after-config]: IFCNT=... IOIN=0x... GSTAT=0x... DRV_STATUS=0x...
    TMC UART OK, state=NOT_REFERENCED uart_ok=yes fault=no

Bei fehlender oder ungueltiger Antwort erscheint stattdessen `NO VALID RESPONSE` und der Motor wird durch diesen Diagnosepfad nicht freigegeben.

## Sicherheitsverhalten

`stepdiag` deaktiviert den Motortreiber waehrend der Konfiguration und startet keine Bewegung. Eine Referenzfahrt wird weiterhin nur ueber `home` beziehungsweise SmartCalibration gestartet.
