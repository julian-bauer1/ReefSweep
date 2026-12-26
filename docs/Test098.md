# 0.9.8-dev · Vergleich mit abgeschaltetem WLAN

Am 25.12.2026 scheiterten alle fünf mit 0.9.7-dev protokollierten Fahrten.
Zweimal gab es zwei UART-Timeouts, dreimal mehr als 40 Schritte ohne
Aktualisierung der StallGuard-Messung. Im Log ab 15:07:35 endeten alle
drei Fahrten in HOME_LEFT (2642, 87 und 1127 Pulse). AP-Abschaltung im
Ausschnitt nicht bestätigt. Kein Schluss auf den realen Anschlag aus Pulsen.

## USB-Versuch

1. Trockener Prüfstand ohne Pumpe. Beide Anschläge montiert, Kabel frei,
   12 V unmittelbar abschaltbar. App und Weboberfläche schließen.
2. Nach dem Start im Stillstand bei deaktiviertem Motor über USB
   `bench offline` eingeben. Der Befehl startet keine Fahrt.
   Er schaltet AP und Station ab und setzt Netzwerkverarbeitung und
   Profil-Tick bis zum Reset aus. WLAN-Zugangsdaten bleiben gespeichert.
3. Mit `net` die Ausgabe `BENCH WIFI_OFF OK` bestätigen. Bei Fehler
   keine Fahrt starten. Reset stellt den normalen Start wieder her.
4. Einmal `home free` senden. Bei anhaltendem Drücken oder unerwartetem
   Verhalten sofort Motorversorgung abschalten. USB-Abbruch mit `off`.
   Log bis READY oder FAIL sichern. Nach READY hält der Motor. Mit
   `off` abschalten, dabei wird die Referenz ungültig.
5. Keine Automatik im Prüfmodus. Rückkehr durch Neustart bei Motor AUS.

## Messwerte

Die Schutzgrenzen und die einmalige UART-Wiederholung aus 0.9.7 bleiben
unverändert. Bei trip=4 ist gap_steps der Abstand zur letzten Aktualisierung
in Pulsen. in_read=1 bedeutet, dass der Interrupt während SG_RESULT auslöste.
read_steps gibt den Pulsanteil seit Beginn dieser Abfrage an. Ein Teil der
Lücke kann vorher entstanden sein. Bei in_read=0 war keine Abfrage aktiv.
max_read_us und max_idle_us sind Maxima über die Fahrt seit der Diagnose,
für Abfragedauer und Pause zwischen Abfragen innerhalb einer Phase.
Die Abfragedauer kann auch Zeit nach der Abschaltung enthalten.
Die Messung erfasst Zeitintervalle, keine Ursache für eine Unterbrechung.

Ein Erfolg im Prüfmodus allein beweist keine WLAN-Ursache. Der Modus
verändert sowohl den Funkbetrieb als auch die Verarbeitung im Hauptprogramm.
Hosttests simulieren eine Unterbrechung innerhalb und außerhalb der Abfrage.
