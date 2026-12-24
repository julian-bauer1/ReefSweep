# ReefSweep 026B - SGTHRS default

Der TMC2209-StallGuard4-Schwellwert `sg_threshold` hat jetzt den Defaultwert `50` statt `0`.

- SmartCalibration ist damit nach dem ersten Start direkt konfigurierbar.
- Automatische Referenzierung bleibt standardmaessig deaktiviert.
- Alte gespeicherte Service-Konfigurationen mit `sg_threshold = 0` werden beim Laden im RAM auf `50` angehoben.
- Die Service-API akzeptiert nur noch Werte von `1` bis `255`.
- Flutter-Demo und Firmware verwenden denselben Default `50`.

Pruefung:
- native Hosttests: 18/18 bestanden
- Service-API-/Firmware-Contract: bestanden
- Flutter-Quellcontract: bestanden
- Versionscontract: bestanden
