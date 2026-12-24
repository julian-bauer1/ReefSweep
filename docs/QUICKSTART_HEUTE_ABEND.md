# ReefSweep v0.5.8 – Schritt-für-Schritt-Hardwaretest

1. ZIP nach `C:/GIT_JB/reefsweep-v0.5.8-zonen` entpacken. Wemos D1 mini über USB, Servo D5/GPIO14, gemeinsamer GND, eigene geeignete Servo-Versorgung.
2. In Git Bash `cd /c/GIT_JB/reefsweep-v0.5.8-zonen`.
3. `bash scripts/pio.sh run -e d1_mini` und nach erfolgreichem Build `bash scripts/pio.sh run -e d1_mini -t upload`.
4. Seriellen Monitor öffnen: `bash scripts/pio.sh device monitor -b 115200 --eol LF --echo`; Firmware-Version `0.5.8-full-sweep` und Reset-Grund kontrollieren.
5. Über den 10-Minuten-AP `ReefSweep-xxxxxx` mit `http://192.168.4.1/` verbinden oder Heimnetz-IP öffnen. Blaue LED bei STA-Verbindung: etwa alle drei Sekunden 90 ms dunkel.
6. Kundenoberfläche: Der **graue Halbkreis muss −90° bis +90°** anzeigen. Die farbige einzelne Zone ist standardmäßig der Bereich von −10° bis +10°; weißer Punkt = Sollposition.
7. **Ohne Servohorn** Play → Pause → Play prüfen. Danach bei laufendem Betrieb die Geschwindigkeit der einzelnen Zone von 12 auf 5 °/s setzen und mit „Live übernehmen“ aktualisieren.
8. „Übernehmen & speichern“ klicken; in `/debug` die `save_pending`-Rückmeldung prüfen und nach einem Neustart das gespeicherte Tempo kontrollieren.
9. Anzahl Zonen 2, danach 6 wählen. Genau `Anzahl` Geschwindigkeitsfelder und `Anzahl−1` Grenzen/Pausen müssen erscheinen. Bogen zeigt farbige Zonen und aktuellen Sollwinkel; er bleibt immer auf derselben 180°-Skala.
10. Zwei Grenzen identisch setzen oder eine rückwärts verschieben: Fehlermeldung, Apply gesperrt, laufender Motor bleibt unverändert. Einen gültigen Bereich mit 6 Zonen anlegen, übernehmen und speichern.
11. Wieder zu **1 Zone** wechseln und verifizieren: eine Geschwindigkeit, keine inneren Grenzen; Pendeln läuft weiter. Weitere technische Parameter lassen sich im Debug-Feld ohne Stopp anpassen.
12. Fritzbox-Mesh-Suchliste im Debug: jede SSID nur einmal, Anzahl verschiedener Access Points und bester RSSI. AP wird nach genau 10 Minuten abgeschaltet, Heimnetz bleibt verbunden.
13. Beim Speichern auf Servozittern/PWM-Unterbrechungen und unerwartete Resets im seriellen Monitor achten.

**Noch nicht freigegeben:** vollständiger ESP8266-Cross-Build in der ChatGPT-Umgebung, reale Langzeit-/Drehmomenttests, Produkt-Sicherheit und signierte Updates. Kalibrierung übernimmt absichtlich in einen ruhenden Sicherheitsmodus; OTA nur mit Servo AUS.

**Bogenprüfung:** Grau links bis −90°, Scheitel 0°, rechts +90°. Farbige Zonen liegen darüber; Servo-Fahrgrenzen können jetzt nominal ±90° betragen; zuvor kalibrierte enge Grenzen bleiben bindend.

**Servo-Vollwinkel-Test:** Servohorn zuerst abnehmen, von ±20° aus in kleinen Schritten erhöhen und 1000/1500/2000 µs nur bei ausdrücklicher Servofreigabe durch Hersteller/Mechanik ausprobieren. Nicht mit montierter Pumpe direkt −90° bis +90° anfahren.
