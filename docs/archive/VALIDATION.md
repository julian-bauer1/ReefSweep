# v0.5.9 – Validierungsstand (2026-10-26)

## Erfolgreich in der lokalen Entwicklungsumgebung

- `bash scripts/test-all.sh` → 9/9 native Testprogramme bestanden.
- D1-mini und C3-Referenzboard: C++-Syntaxprüfungen gegen Test-Stubs bestanden.
- Nominale 180°-Servo-PWM-Tests bestanden.
- Browser-/JavaScript-Simulation: 1–6 Zonen, Live-Wechsel, Plausibilitätsprüfung, Start/Pause, 180°-Bogen bestanden.
- Neue UI-Regression: Zonensteuerung vor Bewegung; -91° fehlerhaft, -90° wieder gültig; rote CSS-Umrandung wird entfernt.
- Netzwerk-Stack- und HTTP-Puffer-Smoketests bestanden.
- HTML-Vorschau ist identisch mit dem aus `web_ui.h` eingebetteten Dokument.

## Offen

- Echter PlatformIO-ESP8266-Cross-Build auf Windows / PlatformIO.
- Hardwaretest mit realem Servo, insbesondere ±90° ohne montiertes Servohorn.
- Web-OTA-End-to-End-Test einschließlich Startbedingungen, Boot und Fehlerfall.
- Mechanische Kalibrierung und anschließende Flash-Persistenz am realen Servo.
- WLAN-/PWM-Stresstest bei Web-API, OTA-Vorgängen und EEPROM-Schreiben.
