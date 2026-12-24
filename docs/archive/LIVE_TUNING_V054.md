# ReefSweep v0.5.4 - Live-Tuning (technische Festlegung)

## Ziel

Schwenkbereich (links/rechts), Winkelgeschwindigkeit, Beschleunigung,
Endlagenpause und optionale Sektorprofile koennen waehrend AUTO aktualisiert
werden, ohne `stop`/`start`, Neuinitialisierung, PWM-Detach oder Moduswechsel.

## Verbindliche Regeln

1. Der aktuelle **kommandierte** Winkel muss im neuen Schwenkbereich liegen.
   Beispiel: bei +12 Grad laesst sich right=+5 nicht aktivieren. Der Request
   wird abgelehnt und AUTO/alter Bereich bleiben bestehen. Dies verhindert
   einen sofortigen Sprung auf den neuen Endpunkt. Ein spaeteres automatisches
   Uebernehmen waehrend des Ueberfahrens ist bewusst NICHT implementiert.
2. Die Grenzen der Kalibrierung sind unveraenderbar; Bearbeitung von
   `safety_min_deg`/`safety_max_deg` ist Sache des Kalibrierassistenten.
3. Die aktiven Sektorgrenzen muessen in den neuen Schwenkbereich passen,
   sonst wird die neue Gesamtkonfiguration abgelehnt. Zuerst Sektoren
   aktualisieren/deaktivieren oder einen kompatiblen Bereich waehlen.
4. Geaenderte Geschwindigkeiten werden durch die bestehende Beschleunigung
   begrenzt. Die Sollposition aendert sich im Moment des API-Aufrufs nicht.
5. Wenn eine Verweilpause am Endpunkt laeuft und dieser nach aussen
   verschoben wird, faehrt die Achse mit einer Rampe weiter zur neuen Grenze.
   Sektorhalte nach Sektorumbau werden beendet, ohne einen Winkel-Sprung.
6. `POST /config` und `POST /sectors` sind gesperrt, waehrend
   `mode=CALIBRATION` aktiv ist. Manuelles Fahren, Futterpause und STOPPED
   koennen konfiguriert werden, wenn die momentane Sollposition auch
   innerhalb des neuen Schwenkbereichs liegt.
7. `POST /save` speichert die im Controller tatsaechlich aktive Konfiguration,
   nie unsauber ausgefuellte Browserfelder. Der Browser-Button `Uebernehmen
   & speichern` fuehrt erst einen erfolgreichen Apply, dann Save aus.
8. EEPROM-Schema bleibt v5, WLAN-Zugangsdaten bleiben bestehen.

## API und Frontend

- Kundenansicht `/`: LiveLeft, LiveRight, LiveSpeed sowie getrennte
  Schaltflaechen `Live uebernehmen` und `Uebernehmen & speichern`.
- Service-Seite `/debug`: Linker/Rechter Winkel, Geschwindigkeit,
  Beschleunigung, Endlagenpause; Apply / Apply+Save auch im AUTO-Modus.
- Schnellprofile nutzen nur `/config` + `/save`, ohne jegliches `stop`/`start`.
- Sektorprofil kann ebenfalls direkt waehrend der Bewegung uebernommen werden.

## Grenzen der ersten Hardwareversion

Servoposition bleibt eine **Sollposition**, keine gemessene Istposition.
EEPROM.commit kann den ESP8266 kurz blockieren; besonders bei Dauerbewegung
mit 0 ms Pausen muss dies auf der Hardware geprueft werden. Kein Webzugang
ueber das Internet, da der Prototyp-Webserver nicht authentifiziert ist.
