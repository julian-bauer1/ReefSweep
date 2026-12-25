# ReefSweep 0.9.5-dev · erster Trockenlauf im Gehäuse

Basis: feature/sg115-integration, b645962. Die Firmware ist für den D1 mini und den 1:1-Prüfstand bestimmt. Hardwarelauf, Temperatur und Verhalten unter Pumpenlast sind offen. Keine Freigabe am Aquarium.

## Minimaler Aufbau der V5.5

1. Motor mit Brücke 04 und Nabe B 06 vom Tischhalter abnehmen. Vier Stützen 05 (je 32 mm) und Wanne 02 verwenden. Den Motor auf der Brücke belassen.
2. Vier M3 × 40 durch die äußeren Brückenlöcher und die Stützen führen. Motorwelle und Anschlag zeigen nach unten, der feste Anschlag sitzt auf der von PG7 abgewandten Seite. Sacklöcher im Wannenboden für M3 vorbereiten. Nominal 4 mm Eingriff. Von Hand gleichmäßig anlegen.
3. Zum ersten Versuch bleiben Deckel, Abtrieb, Lager und Pumpe weg. Gehäuse standsicher fixieren. Stromlos Spiel, Freigang und festen Sitz prüfen. Kabel außerhalb des gesamten Nockenwegs halten. Die Mittelmarkierung einstellen. Nach dem Umdrehen die Blickrichtung beachten.
4. Hardware wie SGbench 1.0.15: STEP D5, DIR D6, ENN D7, RX D1, TX D2 mit 1 kΩ in Reihe. Nur stromlos umstecken, USB vorher trennen. Die Software setzt ENN früh im Setup inaktiv. Während Reset oder Bootloader hängt der Zustand von der Beschaltung ab.

## Git Bash

Nur im sauberen ReefSweep-Repository auf b645962 anwenden. Keine Änderung an ReefSweep_SG. Serielle Monitore schließen. Zuerst mit getrennter Motorversorgung über USB flashen.

    git apply --check --index --whitespace=nowarn ~/Downloads/ReefSweep-0.9.5-dev-SG115.patch &&
    git apply --index --whitespace=nowarn ~/Downloads/ReefSweep-0.9.5-dev-SG115.patch
    bash scripts/flash095.sh

Der Befehl baut d1_mini_stepper und überschreibt die bisherige Firmware auf COM5. Kein automatischer Motorstart. Ein vorhandenes Auto-Home wird ignoriert. Einstellungen älterer Firmware nicht als bestätigte Kalibrierung behandeln. Bei 0.9.5-dev sind der Teststrom (250 mA), 16 Mikroschritte, 3200 Pulse/U, erste Richtung links und schnelle Referenzfahrt (1200 Pulse/s) fest. Die normale Bewegung ist zusätzlich auf ±135° begrenzt. Für den ersten Versuch ein Profil innerhalb ±90° wählen.

## Erster Lauf

- Optional mit `bash scripts/pio.sh device monitor -p COM5 -b 115200` mitlesen. Motorversorgung einschalten und unmittelbar abschaltbar halten. Alle Fahrten beaufsichtigen. Keine Finger im Bewegungsraum. Bei falscher Richtung, anhaltendem Druck, ungewöhnlichen Geräuschen oder Erwärmung die Motorversorgung trennen. Browser und USB sind keine Not-Aus-Einrichtung.
- Im lokalen Netz die bekannte Geräteadresse mit /debug öffnen. Am Geräte-AP gilt http://192.168.4.1/debug. Im Bedienfeld „Schrittmotor · SG115“ die Mitte bestätigen. Alternativ über USB `home centered` eingeben. Nur einen Startweg verwenden. Die Weboberfläche hat keine Anmeldung, daher nur in kontrollierter Netzwerkumgebung betreiben.
- Erwartet werden erste Suche, Freifahrt, Gegenanschlag, Freifahrt, Rücksuche und Mittelanfahrt. Der Treiber bleibt anschließend aktiviert. Motor AUS verwirft die Referenz. Bei Fehler nicht erneut starten, bis die Ursache geprüft und die Mitte stromlos neu eingestellt ist.
- Bei READY_HOLD die Stellung optisch und den gespeicherten Weg prüfen. Der Prüfstand ohne Gehäuse ergab 2930–2946 Pulse. Dieser Bereich ist ein Vergleichswert, keine neue Abschaltschwelle. Erst jetzt über die Steuerung kurze manuelle Fahrten und danach Automatik prüfen.
- Die zyklische Nachreferenzierung zunächst ausgeschaltet lassen. Für einen separaten Versuch unter /debug auf eine Minute setzen. Die Einstellung gilt nur bis zum Neustart. Die Frist läuft ab der letzten erfolgreichen Referenz. Am nächsten passenden linken äußeren Umkehrpunkt fährt die Achse mit höchstens 5°/s bzw. Zonentempo bis 160 Sollpulse vor den Anschlag. Dann folgt die schnelle Suche und langsame Rückkehr zum Umkehrpunkt. Der Weg kann über die Profilgrenze hinausgehen. Bei ungeeigneter Geometrie, fehlender Freigabe oder fehlendem linken Umkehrpunkt findet keine Wartungsfahrt statt.
- Mit Motor AUS beenden. Bitte Seriellog, Status, gespeicherten Weg, sichtbare Mitte und Temperaturverlauf mitliefern. Beim nächsten Boot ist nur der letzte Weg als Diagnose verfügbar. Es erfolgt keine Fahrt allein aufgrund dieses Werts.

## Technische Grenzen

Der Referenztreiber verwendet Timer1 für STEP/DIR, Rampen und Halteabschaltung. VACTUAL wird ausschließlich auf 0 gesetzt. Die lokale TMCStepper-Kopie aus SGbench 1.0.15 enthält die UART-Prüfungen und die originale MIT-Lizenz. Freigabe für SG=0 ab 80 Pulsen bei schneller Fahrt. Zusätzlich zum Weg- und Zeitlimit führt eine ausbleibende SG-Abfrage bei schneller Fahrt zum Abbruch. Die langsamen Abschnitte haben keinen verlässlichen SG-Blockadeschutz. Bei Betriebsfahrten steuert der normale Planer die kooperative STEP-Ausgabe. Es gibt keinen Encoder. Die 64-Pulse-Hypothese verändert die Positionsrechnung nicht.

Während schneller Abschnitte läuft der WLAN-Stack weiter. HTTP-Anfragen einschließlich Abbruch werden erst zwischen den Abschnitten bearbeitet. Seriell kann mit off und Zeilenende abgebrochen werden. Während der Referenzierung bleiben Planer, Profilwechsel und reguläres Speichern ausgesetzt. OTA bleibt bei aktiver Referenz oder bestromter Achse gesperrt. Unreferenziertes Joggen ist für diesen Stand deaktiviert. Alte App-Befehle zum Homing ohne ausdrückliche Mittelbestätigung werden abgelehnt. Die Bedienung erfolgt über Web oder USB.

Die automatische Testabfolge aus ReefSweep_SG gehört weiterhin zur separaten Prüfstandsfirmware. Für den lokalen Softwaretest im Hauptprojekt dienen `bash scripts/test-all.sh` und `bash scripts/pio.sh run -e d1_mini_stepper`. Simulation und Zielbuild ersetzen keine Messung von WLAN-Latenzen, UART-Ausfällen, Haltestrom und mechanischer Belastung.
