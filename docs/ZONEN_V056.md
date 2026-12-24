# ReefSweep v0.5.6 – einheitliches Zonenmodell

## Bedienkonzept

ReefSweep verwendet in der Kundenansicht **immer 1 bis 6 Zonen**. Ein separates
„Strömungsprofil“, gesonderte Geschwindigkeits-Eingabe und Positionsfavoriten
sind nicht mehr Teil der Bedienoberfläche.

- **1 Zone (Standard):** Ein einziger Abschnitt von linkem bis rechtem
  Schwenkwinkel. Er besitzt genau eine Geschwindigkeit, ohne innere Grenzpunkte.
- **2–6 Zonen:** Der Gesamtbereich wird durch `Anzahl−1` aufsteigend sortierte
  Grenzpunkte lückenlos und ohne Überlappungen geteilt. Jede Zone besitzt ihre
  eigene Geschwindigkeit; an inneren Grenzen kann optional pausiert werden.
- **Grafik:** Der graue Halbkreis bildet immer −90° bis +90° ab, unabhängig vom
  eingestellten aktiven Bereich. Farbige Abschnitte zeigen den konfigurierten
  Bereich und seine Zonen. Der weiße Punkt ist die vom Controller ausgegebene
  **Sollposition** – kein gemessener Istwinkel.
- **Kundenansicht:** Bogen, Play/Pause, Fütterung, Motor AUS, Zonen, manueller
  Zielwinkel. **Service & Debug:** Diagnose, Beschleunigung, Endlagenpause,
  Kalibrierung, WLAN und Firmware-Update.

## Grenzen und Validierung

| Einstellung | Gültiger Bereich |
|---|---|
| Zonenanzahl | 1–6 |
| Linke und rechte Schwenkgrenze | innerhalb der kalibrierten Sicherheitsgrenzen, zurzeit maximal −45°…+45° |
| Aktive Zone | mindestens 1° Breite |
| Geschwindigkeit pro Zone | 0,2–90 °/s |
| Pause zwischen zwei Zonen | 0–120.000 ms |
| Beschleunigung | 1–1.000 °/s² |
| Endlagenpause | 0–120.000 ms |

Der Winkelbogen umfasst **nur optisch** 180°. Er hebt keine der bestehenden
mechanischen oder firmwareseitigen Sicherheitsgrenzen auf. Eine größere
Darstellungsweite ist **keine** Freigabe für ±90° mit dem heutigen Servo.

Jeder Request durchläuft die Prüfung sowohl im Browser als auch im C-Core. Für
Liveänderungen gilt zusätzlich: Die aktuelle **Sollposition** muss im neuen
aktiven Schwenkbereich liegen. Wenn sie außerhalb liegt, wird **die gesamte
Konfiguration verworfen**, während der bisherige Pendelbetrieb unverändert
weiterläuft. Das UI erklärt, dass der Benutzer das passende Bewegungsfenster
abwarten oder erst einen sicheren Bereich wählen soll.

Die Zonen können bei laufendem Pendelbetrieb ohne Stop/Start gewechselt,
verschoben oder in der Geschwindigkeit geändert werden. Es wird kein direkter
Motorbefehl beim Übernehmen ausgegeben; die Geschwindigkeitsrampe wird in der
periodischen Motion-Tick-Funktion fortgesetzt. **Ausnahme:** Ein echter
Kalibriervorgang fährt bewusst erst in den gesicherten Service-Zustand. Beim
Firmwareupdate muss die Motoransteuerung aus Sicherheitsgründen deaktiviert
werden.

## API

- `GET /api/v1/status`: zusätzlich `zone_count` / `zone_index`.
- `GET /api/v1/profiles`: Zonendaten im Feld `zones` mit `count`, `boundaries`,
  `speeds`, `pauses` (nur historische Endpoint-Bezeichnung).
- `POST /api/v1/zones`: atomarer Upload mit `count`, `left`, `right`,
  `speed` (historisches Core-Fallback = `speed1`), `accel`, `dwell`, sowie
  `speed1` ... `speedN`, `boundary1` ... `boundary(N−1)`,
  `pause1` ... `pause(N−1)`.
- `POST /api/v1/save`: vorgemerkte Flash-Persistenz, ohne Stop/Start.

Die früheren Endpunkte `/geometry` und `/sectors` bleiben vorübergehend als
interne Alt-Aliase erreichbar, werden aber nicht mehr von der Kundenoberfläche
verwendet. Die Bedienlogik ist **nicht** auf Produkte anderer Hersteller
abgestimmt oder damit kompatibel.

## Migration v0.5.5 → v0.5.6

Die EEPROM-Struktur wächst von vier auf sechs mögliche Zonenslots (Persistenz-
Version 5 → 6). Beim ersten Start prüft die Firmware die CRC und migriert die
alte Konfiguration einschließlich WLAN-SSID, WLAN-Passwort, Nullpunkttrim,
Wiederanlaufpräferenz und gespeicherter Sollposition. Bereits konfigurierte
zwei bis vier Zonen bleiben unverändert. Eine ältere Konfiguration mit
`count=0` wird in **eine Zone** umgewandelt, deren Geschwindigkeit aus der
bisherigen einheitlichen Grundgeschwindigkeit übernommen wird. Alte Favoriten
bleiben nur für die sichere Migration im Flash-Layout erhalten, werden aber
nicht mehr auf der Kunden-/Debug-Oberfläche angeboten.

Die Migration wird durch `reef_migration_tests` mit simuliertem EEPROM und
vollständigem Schreib-/Neustartdurchlauf überprüft. Ein realer OTA-/USB-
Flashvorgang und der Hardware-Langzeittest stehen noch aus.
