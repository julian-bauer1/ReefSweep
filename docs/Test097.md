# 0.9.7-dev · UART und Timer am trockenen Prüfstand

Basis b7a147e. Am 25.12.2026 brachen vier Kalibrierungen mit 0.9.6-dev ab.
SEEK_RIGHT endete nach 2740 Pulsen mit Timerabschaltung. Drei weitere
Abbrüche zeigten je einen Timeout (HOME_LEFT 105 und 387, SEEK_RIGHT 1689).
Die letzten beiden Versuche wurden seriell bei geschlossenem Setup-AP
gestartet. Heim-WLAN blieb aktiv. Die Ursache des Antwortverlusts ist offen.

## Versuchsänderung

Der TMC-Treiber versucht einen Lesezugriff insgesamt höchstens zweimal.
Nur bei einer expliziten Kalibrierung darf einmal ein fehlender SG_RESULT-Frame
durch eine gültige Antwort desselben Lesezugriffs ausgeglichen werden.
Die Antwort muss die Adress-, CRC- und SG-Prüfung bestehen. Der Timeout
bleibt gezählt. Jeder weitere Timeout, ein fehlerhaftes Telegramm oder
eine fehlgeschlagene Wiederholung führt zum Abbruch. Keine zusätzlichen
Wiederholungen, keine geänderten Schrittgrenzen oder Watchdog-Fristen.
Die zyklische Referenzfahrt erhält keine neue Freigabe für Wiederholungen.

## Ein einzelner Test

1. Motor AUS, beide Anschläge befestigt, Fahrweg und Kabel frei, ohne Pumpe.
   Motorversorgung direkt abschaltbar halten. App und Weboberfläche schließen.
2. Version und Heim-WLAN prüfen, Schließen des Setup-AP abwarten.
3. Im Monitor einmal `home free` senden. Sofortige Bewegung.
   Bei unerwartetem Verhalten oder anhaltendem Drücken Motorstrom abschalten.
4. Gesamtes Log bis READY oder FAIL sichern. Kontakt und Mitte separat beobachten.
   Nach READY hält der Motor. Mit `off` abschalten, dadurch erlischt die Referenz.
   Vor der Auswertung weder neu starten noch stepdiag aufrufen.

| Logfeld | Bedeutung |
|---|---|
| sg_retry=1 | Eine gültige SG-Antwort nach einem Timeout wurde akzeptiert. |
| retry_phase | Phase dieser Wiederholung |
| trip=0 | Keine Abschaltung durch den Timer-Interrupt erfasst |
| trip=1 | Haltefrist abgelaufen |
| trip=2 | Lebenszeichen der Hauptschleife ausgeblieben |
| trip=3 | Abstand zwischen STEP-Flanken zu groß |
| trip=4 | Über 40 Pulse seit der letzten SG-Abfrage |
| trip=5 | Suchweg ausgeschöpft |
| trip=6 | Pulsgrenze vor weiterer steigender Flanke erreicht |

Hosttests mit `bash scripts/test-all.sh`. Die simulierten UART-Fehler prüfen
die Reaktion der Firmware. Aktives WLAN, tatsächliche Antwortzeiten und
mechanische Anschläge müssen auf dem Gerät geprüft werden.
