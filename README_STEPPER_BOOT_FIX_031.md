# ReefSweep 031 – Stepper boot capability-order fix

## Fehlerbild

Nach Speicherung eines erweiterten Stepper-Verfahrwinkels (z. B. 270°) konnte Firmware 030 beim Neustart mit `FATAL: motor controller initialization failed` abbrechen. Netzwerk/WLAN wurden danach nicht mehr gestartet.

## Ursache

Der persistierte Motion Planner wurde bereits mit ±135° geladen. Die TMC2209-Motor-Capabilities meldeten während `reef_controller_initialize()` jedoch noch die internen 180°-Defaultparameter (±90°), weil die persistierte `ReefServiceConfig` erst nach der Controller-Initialisierung an den Stepper übergeben wurde. Die neue Capability-Prüfung lehnte den Start deshalb korrekt, aber zu früh, ab.

## Korrektur

Die persistierte Stepper-Servicekonfiguration wird vor `reef_controller_initialize()` geladen. `stepper_tmc2209::initialize()` behält diese bereits geladene Konfiguration bei und setzt sie nicht erneut auf Defaults zurück. Damit stimmen Planner-Grenzen und Motor-Capabilities bereits bei der Boot-Prüfung überein.

Die Schutzprüfung selbst bleibt aktiv; Servo- und Stepper-Grenzen werden weiterhin gegen die jeweiligen Motor-Capabilities validiert.
