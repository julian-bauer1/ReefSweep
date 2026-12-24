# ReefSweep – Architektur und Komponenten (Firmware 0.8.0-dev)

Die [interaktive Ist-Architektur](ARCHITECTURE_CURRENT.html) enthält eine eigene
Ansicht für Profile und Zeitplan. Der genaue API-Vertrag steht in
[PROFILES_API_CONTRACT.md](PROFILES_API_CONTRACT.md); Bedienung und Update in
[README_PROFILE_ZEITPLAN_023.md](../README_PROFILE_ZEITPLAN_023.md).

## Komponenten und Zuständigkeiten

| Schicht | Quellpfad | Aufgabe |
|---|---|---|
| Flutter-App | `apps/reefsweep_flutter/lib/src` | Geräteverwaltung, native Profile-/Zeitplanansicht, Eingabeprüfung, API, Demo |
| Geräte-Weboberfläche | `web/index.html` | Gleiche Profil- und Zeitplanfunktionen im Browser, zusätzliche Debugansicht |
| HTTP/WLAN-Adapter | `src/platform/network.cpp` | Lokale API, NTP-Lokalzeit, Wi-Fi, mDNS, OTA, Aufruf des Profilservices |
| Persistenz | `src/platform/settings.cpp` | M6-Datensatz plus separate CRC-Profil-/Zeitplanerweiterung |
| Profilmodell | `lib/reef_app/src/reef_app/profiles.c` | Vier Profile, acht Zeitfenster, Validierung, gewünschtes Profil, aktive Zonen |
| Produktsteuerung | `lib/reef_app/src/reef_app/controller.c` | Betriebsarten, manuelle Bedienung/Feed/Kalibrierung, motorneutraler Profilwechsel |
| Bewegungsplanung | `lib/reef_core/src/reef_core/motion_planner.c` | Sollwinkel, Beschleunigung, Zonengeschwindigkeit, Endpunkt- und Grenzpausen |
| Hardwarevertrag | `lib/reef_hal/src/reef_hal/interfaces.h` | Motorfähigkeiten, optionale Rückmeldung, Arm/Position/Hold/Release |
| Hardwareadapter | `src/platform/servo_arduino.cpp`, `stepper_tmc2209.cpp` | Servo D5/D8 beziehungsweise TMC2209 STEP/DIR/UART |

Der portable C-Kern kennt keine GPIOs, Netzwerkbibliotheken oder Flashadressen.
Die Profilentscheidung liegt in C und ist vollständig auf dem Host testbar.
Die C++-Adapter liefern Zeit, HTTP-Eingaben, Persistenz und Motorbefehle.

```mermaid
flowchart TD
    App["Flutter-App"] --> API["Lokale HTTP-API"]
    Web["Geräte-Weboberfläche"] --> API
    API --> Model["Profile und Zeitplan"]
    NTP["NTP / Europe/Berlin"] --> Model
    Store["EEPROM / CRC"] <--> Model
    Model --> Gate{"Betriebsart"}
    Gate -->|"AUTO / STOPPED"| Controller["Controller und Motion Planner"]
    Gate -->|"MANUAL / FEED / CALIBRATION"| Pending["Wechsel vormerken"]
    Pending -->|"Rückkehr zu AUTO"| Model
    Controller --> HAL["Motor-HAL"]
    HAL --> Servo["Servo D5 / D8"]
    HAL --> Stepper["TMC2209"]
```

STOPPED übernimmt nur Konfiguration, ohne den Motor zu starten. Auch ein
Zeitwechsel ist keine Startfreigabe. AUTO behält den aktuellen Sollwinkel
bei und fährt bei Bedarf begrenzt in den neuen aktiven Bereich. FEED wird
bis zu seinem Ende respektiert; vor dem ersten wieder aufgenommenen
Bewegungsschritt kann das dann aktuelle Profil angewendet werden.

## Datenmodell

Ein `ReefRotationProfile` enthält Name, Konfigurationsstatus, vollständige
`ReefMotionConfig`, `ReefZoneConfig` und eine aktive Zonenmaske. Die kalibrierten
mechanischen Grenzen bleiben globale Geräteeigenschaften. Die Profilmaske
aktiviert einen zusammenhängenden, nichtleeren Teil der 1–6 Zonen.

Für den vorhandenen Motion Planner wird daraus eine wirksame Konfiguration
gebildet: linker/rechter Rand des aktiven Blocks, nur dessen Zonen und innere
Pausen. Das vollständige Profil bleibt gespeichert, einschließlich seiner
inaktiven Zonen. Ein normaler Speichervorgang überschreibt dieses Modell
nicht mit dem verkürzten wirksamen Zonenblock.

Die Betriebsart ist vom ausgewählten Profil und von der Zeitplanfreigabe getrennt.
Der Laufzeitzustand meldet `active_profile`, `pending_profile`, Zeitgültigkeit und
`revision`. Dieser Zustand wird nicht bei jedem Zeitwechsel in Flash geschrieben.

## Uhren und Verhalten bei Unterbrechung

Der Motor verwendet monotone Millisekunden. Der Zeitplan verwendet lokale
Tagesminuten aus der NTP-Systemuhr mit CET/CEST-Regel für Europe/Berlin.
Die Auswahl ist startinklusive und endexklusive; dadurch ist jede Grenze eindeutig.

Ohne gültige Uhr nach Neustart gilt das manuell ausgewählte Ersatzprofil. Eine
synchronisierte Systemuhr läuft bei WLAN-Ausfall weiter. Bei späterem Uhrfehler
bleibt das zuletzt angewendete Profil wirksam. Stromausfall erfordert erneute
Zeitsynchronisation. Es gibt kein Nachholen übersprungener Zeitfenster;
entscheidend ist immer die aktuelle lokale Tageszeit.

## Speicherung und Migration

Der M6-Datensatz bleibt ab Adresse 0 strukturgleich. Der zusätzliche Profilblock
beginnt bei Byte 512; die EEPROM-Allokation beträgt 2048 Byte. Beide Blöcke besitzen
eigene CRC-Prüfungen. Ein gültiger alter Datensatz wird als Profil 1 übernommen;
die übrigen Profile bleiben frei und der Zeitplan aus. Ein beschädigter Profilblock
löscht keinen weiterhin gültigen WLAN-/Kalibrierungsdatensatz.

Profil- und Zeitplan-POSTs prüfen den vollständigen Kandidaten vor der Übernahme.
HTTP 202 bedeutet RAM-Übernahme und angeforderten Flash-Save. Die Clients prüfen
die anschließende Bestätigung und melden Fehler oder fehlende Bestätigung.
Der vorhandene verzögerte Speicherpfad bleibt erhalten.

Nach mechanischer Neukalibrierung wird der Zeitplan deaktiviert. Das aktive Profil
erhält die neue Geometrie; andere Profile außerhalb der neuen Grenzen werden
ungültig, zugehörige Zeitplanverweise entfernt. Die Konfiguration wird danach
nochmals geprüft.

## Anfragebudget und Darstellung

Die sichtbare Motorübersicht verwendet maximal vier sequenzielle `/live`-Anfragen
pro Sekunde. Die kompakte Antwort enthält Sollwinkel, aktive Profil-ID und
Änderungskennung. Dabei werden keine WLAN-Diagnosen, NTP-Abfragen oder
Flash-Zugriffe ausgeführt; die Profilmetadaten stammen unmittelbar aus RAM.

Eine geänderte Kennung löst einen neuen Status-/Zonensnapshot aus. Fehlgeschlagene
Snapshot-Anfragen dürfen die Kennung nicht als vollständig übernommen markieren;
ein gedrosselter Versuch wiederholt die Aktualisierung. `/zones` enthält seine
eigenen Drehgrenzen, sodass ein Wechsel zwischen zwei HTTP-Anfragen keine
Geometrie aus verschiedenen Profilen mischt.

Vollständige Profile werden nicht im Live-Takt übertragen. Profil-/Zeitplanseiten
laden beim Öffnen, auf Benutzeraktion und begrenzt nach Speichervorgängen. Die
angezeigte Gerätezeit ist als Abrufzeitpunkt gekennzeichnet. Der Motor läuft
auch bei geschlossener App weiter.

## Hardwaregrenzen und Nachweise

Der gemeinsame Motorvertrag überträgt logische Ausgangswinkel. Der aktuelle
Servo meldet Sollpositionen, keine gemessene Position. Der TMC2209-Adapter nutzt
STEP/DIR und Software-UART; seine sensorlose Referenzierung bleibt am realen
Aufbau zu verifizieren. Der ESP32-C3-Pfad ist weiterhin nur ein Referenzadapter.

Die Entwicklungs-AP/API- und OTA-Eigenschaften bleiben wie in
[SECURITY_OTA.md](SECURITY_OTA.md) beschrieben. Das Profilfeature verändert diese
Zugriffs- und Updatearchitektur nicht.

Der tatsächlich ausgeführte Stand aus C-/C++-Tests, HTTP-Handlerintegration,
Browser, Flutter und ESP8266-Cross-Builds ist in
[TEST_REPORT_PROFILES_023.md](TEST_REPORT_PROFILES_023.md) dokumentiert.
