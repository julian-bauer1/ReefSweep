# ReefSweep – WLAN-Ersteinrichtung: Status und AP-Übergabe

Dieses Delta setzt das vorherige Mehrgeräte-Update und den Flutter-Testfix voraus.
Es enthält **nur** die geänderten Dateien und neue Tests, nicht `build/`, `.pio/`
oder den gesamten bisherigen Repo-Quellstand. Bestehende Motor- und Webserver-
Endpunkte bleiben unverändert. Keine Änderung wurde nach GitHub gepusht.

## Installation mit Git Bash (Windows)

1. Änderungen vorher sichern, insbesondere nicht committete lokale Dateien:

   ```bash
   cd /c/GIT_JB/ReefSweep
   git status --short
   git switch -c task/wifi-onboarding-feedback
   ```

2. Datei `ReefSweep_WLAN_Ersteinrichtung_Update.patch` in den Ordner
   `Downloads` legen und prüfen:

   ```bash
   git apply --check ~/Downloads/ReefSweep_WLAN_Ersteinrichtung_Update.patch
   git apply ~/Downloads/ReefSweep_WLAN_Ersteinrichtung_Update.patch
   ```

   Falls `git apply --check` Unterschiede meldet: **nicht** blind überschreiben.
   Stattdessen den Fehler ausgeben und den Projektstand abgleichen.

3. Flutter testen und eine Debug-APK erzeugen:

   ```bash
   cd apps/reefsweep_flutter
   flutter pub get
   flutter analyze
   flutter test
   flutter build apk --debug
   flutter devices
   flutter install --debug -d AP2TVB5711000981
   ```

4. Firmware **zunächst nur bauen**, dann nach Prüfung flashen:

   ```bash
   cd /c/GIT_JB/ReefSweep
   bash scripts/build-flash.sh --build-only
   ```

## Verhalten bei Eingabe des WLAN-Passworts

- Nach dem Senden meldet die App ausdrücklich „Verbindungsversuch läuft“.
- Die Firmware meldet über `GET /api/v1/wifi/status` die Phase
  (`queued`, `connecting`, `connected`, `failed`) und einen maschinenlesbaren
  Fehler (`auth_failed`, `ssid_not_found`, `timeout`, `save_failed`).
- `auth_failed` weist auf Passwort oder Verschlüsselung hin; `timeout` ist
  **kein eindeutiger Beweis** für ein falsches Passwort.
- Erfolg wird erst angezeigt, wenn die Firmware eine erfolgreiche Verbindung
  und Speicherung im ausgewählten WLAN meldet.
- Das Heimnetz-Gerät wird erst nach **erneuter Prüfung der Geräte-ID**, der
  verbundenen SSID und der HTTP-Erreichbarkeit dauerhaft übernommen.
- Danach sendet die App `POST /api/v1/wifi/confirm` über die STA-Adresse;
  der Setup-AP wird nach der HTTP-Antwort geschlossen. Wenn die Bestätigung
  scheitert, bleibt die Einrichtung in der App gespeichert und der AP schließt
  später automatisch (solange das Heim-WLAN verbunden ist).
- Ist noch kein funktionierendes Heim-WLAN vorhanden, wird der AP nicht mehr
  starr nach zehn Minuten abgeschaltet. Dadurch ist ein Passwortkorrektur-
  versuch ohne ständigen Neustart möglich.

**Grenze:** Android wechselt weiterhin über seine WLAN-Systemeinstellungen
zum ESP-AP; die App kann diesen Wechsel nicht ohne Zustimmung des Systems
erzwingen. Die App wiederholt nun die Verbindungskontrolle nach der Rückkehr.

## Tests und Freigabe

Im Linux-Testcontainer geprüft: 13/13 Firmware-CMake/CTest-Hosttests grün,
C++-Syntaxprüfung für D1 Mini und C3-Referenz ohne Fehler,
Source-Level-API-Invarianten bestanden. Flutter SDK und PlatformIO sind
in diesem Container nicht installiert; daher kein `flutter analyze/test`,
kein ESP8266 Cross-Build und kein echter HIL-Test durchgeführt.

**Sicherheitsgrenze:** Der vorhandene offene Setup-AP, HTTP ohne TLS und die
fehlende Authentifizierung sind Entwicklungsstand. Bei nicht eingerichteten
Geräten bleibt der offene AP jetzt länger verfügbar. Vor Produktrelease
sind gesichertes Pairing und geschützte Passwortübertragung Pflicht.
