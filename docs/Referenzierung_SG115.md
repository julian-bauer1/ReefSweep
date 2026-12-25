> Ab 0.9.5-dev gilt für das Gerät die [Anleitung zum Gehäusetest](SG115_Gehaeusetest.md). Der folgende Text dokumentiert den vorherigen Planungsstand.

# ReefSweep dev · Motormodul, erster Integrationsschritt

Basis ist ReefSweep dev 1147d20 (0.9.4-dev). Auf unverändertem dev anwenden. Enthält die überarbeitete Vorbereitung vollständig. Der ältere Prep-Patch wird nicht benötigt.

## Ablauf

- lib/reef_motor enthält Referenzplanung und nicht blockierende Treiberübergabe. Der Treiber nimmt jeweils einen begrenzten Auftrag an. Rückmeldungen enthalten Auftragsnummer, gezählte STEP-Flanken, Ursache, SG-Freigabe, UART-Status und Aktivierungszustand. Bei Fehler schaltet der Executor über disable ab und verwirft die Referenz.
- Erstkalibrierung nur aus bestätigter Mitte. Links suchen, freifahren, rechts suchen, freifahren, links suchen und die berechnete Mitte anfahren. Jedes Freifahren wird mitgezählt. Je Richtung sind 2760 bis 3096 Pulse und höchstens 96 Pulse Differenz zugelassen. Ein Paar pro Kalibrierung. Erst nach vollständiger Mittelanfahrt darf die Software synchronisieren.
- Die Controller-Brücke in src/platform/reference_bridge.h erkennt den äußeren Umkehrpunkt im Automatikbetrieb. Zyklische Suche standardmäßig aus. Falls aktiviert, begrenzt die langsamere von Randzone und Anfahrvorgabe die Anfahrt. Vorgabe 5°/s, 160 Pulse Vorlauf für den kurzen schnellen Abschnitt, langsame Rückkehr zum Umkehrpunkt. Die Restabweichung bleibt Diagnosewert. Keine pauschale Korrektur um 64 Pulse.
- Während einer aktiven Sequenz normale Planerticks unterdrücken. Bei Stop, Profilwechsel, OTA oder Fehler müssen Executor und Controller-Brücke gemeinsam abbrechen. Nach Abschaltung ist die Position ungültig.

## Prüfung ohne COM-Port

    bash scripts/qa-reference.sh

Erforderlich sind Bash, GCC und G++. Die Tests verwenden den vorhandenen Controller und Bewegungsplaner. Die 50 Zeilen in tests/native/sg115_pairs.inc stammen aus measurements/v1.0.15/test115_20261225_102351_996234/summary.csv von ReefSweep_SG. Pro Zyklus stehen Freifahrt, Suchweg rechts, Suchweg links und Mittelanfahrt in der Datei. Jedes Paar wird einzeln mit dem ersten Startwert 1532 abgespielt. Die neun Fehlerfälle und die 100 zyklischen Nachreferenzierungen sind Simulationen.

## Vor dem Gerätetest

Der neue Ablauf ist noch nicht mit dem physischen Treiber oder main.cpp verdrahtet. Die bestehende Firmware kann beim Booten weiterhin das bisherige VACTUAL-Homing auslösen. Diesen Zwischenstand nicht als Gehäuse-Testfirmware flashen.

Als Nächstes den STEP/DIR-Treiber mit unabhängigen Puls- und Zeitgrenzen, Halte-Watchdog und SG-Ausblendung anbinden. Langsame Fahrten benötigen eigene Timergrenzen. Während der kurzen Referenzsuche SG nur nach Rampe und gültiger UART-Antwort auswerten. Abschaltung nach erfolgreicher Referenzierung im alten Ablauf gemeinsam mit dem Autostart ersetzen. WLAN, OTA, Profilwechsel, Stop und Abschaltung bei blockierter Hauptschleife am Ziel prüfen. Speicherung und Benutzeroberfläche folgen nach der Messung am eingebauten Antrieb.
