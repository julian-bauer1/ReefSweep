# ReefSweep – Flutter-/ESP8266-Update für mehrere Dreheinheiten

## Inhalt

Der zugehörige ZIP-Patch enthält nur neue/geänderte Quelldateien an ihrer korrekten Position relativ zur ReefSweep-Repository-Wurzel. Er enthält **keine** Git-Historie, Build-Verzeichnisse, APK, `.pio` oder `android/local.properties`.

**Für Windows/Git Bash:**

1. Dein Projekt sichern bzw. `git status` ansehen. Im Zweifel einen eigenen Entwicklungsbranch erstellen:
   ```bash
   cd /c/GIT_JB/ReefSweep
   git switch -c task/multidevice-onboarding
   ```
2. `ReefSweep_Multidevice_WLAN_Update.zip` **in die Repository-Wurzel** entpacken, vorhandene Dateien ersetzen. Alternativ die beigelegte `.patch` per `git apply --check` / `git apply` anwenden, nicht beides.
3. Flutter-App testen und bauen:
   ```bash
   cd /c/GIT_JB/ReefSweep/apps/reefsweep_flutter
   flutter pub get
   flutter analyze
   flutter test
   flutter build apk --debug
   flutter install --debug -d AP2TVB5711000981
   ```
4. Die Firmware nur bauen, zunächst **nicht flashen**:
   ```bash
   cd /c/GIT_JB/ReefSweep
   bash scripts/build-flash.sh --build-only
   ```
5. Erst nach erfolgreichem Build und hardwareseitiger Prüfung die neue Firmware auf einer Dreheinheit flashen; die App und Firmware sollten gemeinsam getestet werden. Vorhandene Weboberfläche und die AP-Zeitgrenze bleiben erhalten. Für die neue `via_ap`-Prüfung ist die neue Firmware empfehlenswert.
6. App öffnen → `Dreheinheit hinzufügen` → für vorhandene Geräte mDNS-Auswahl, für neue Geräte `Neue Einheit ins Heim-WLAN einlernen`.

## Wichtiger Ablauf bei zweiter Einheit

- Beide Geräte behalten unterschiedliche `device_id` und ihre App-Aliase. Vor Motorsteuerbefehlen und dem Speichern von Zoneneinstellungen wird zusätzlich die Identität geprüft, damit eine neue DHCP-IP-Zuordnung nicht versehentlich die falsche Dreheinheit ansteuert.
- Der zweite ESP stellt beim Boot einen eigenen Access Point (`ReefSweep-...`) bereit. Das **Smartphone muss diesen Access Point über die Android-WLAN-Einstellungen (bzw. iPhone-Einstellungen) auswählen**; Android/iOS erlauben keine beliebigen unbemerkten WLAN-Wechsel. Die App bietet dafür einen Direktlink zu Android-WLAN-Einstellungen.
- Danach identifiziert die App die neue Dreheinheit, fragt das 2,4-GHz-Heim-WLAN und Passwort ab, überträgt diese an die Firmware und sucht genau dieselbe ID im Heimnetz erneut.
- Die feste AP-IP `192.168.4.1` wird niemals als Heimatadresse einer neuen Dreheinheit dauerhaft gespeichert.

## Grenzen der Prüfung

- C++-Syntax für ESP8266 und C3 mit Host-Stubs erfolgreich.
- Native Firmware-Hosttests: 13/13 bestanden.
- Quellcode-/Onboarding-Smoke-Checks bestanden.
- **Flutter SDK und PlatformIO-Cross-Compiler sind in dieser Bearbeitungsumgebung nicht installiert:** Flutter-Analyse, Flutter-Widgettests, APK-Build, ESP8266-Cross-Build und ein Test mit zwei echten Geräten müssen lokal ausgeführt werden. Das neue Paket `app_settings` wird über `flutter pub get` bezogen; dadurch ändert sich `pubspec.lock` lokal.
- **Sicherheitsstatus:** Entwicklungsprototyp. ESP-AP ist offen, WLAN-Credentials werden über HTTP übertragen. Für Veröffentlichung ist eine gesicherte Inbetriebnahme/Pairing nötig.

Weitere Informationen: `docs/APP_ONBOARDING.md` im ZIP.

**Es wurde weder etwas auf GitHub gepusht noch ein Controller geflasht.**
