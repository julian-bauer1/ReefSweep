# ReefSweep Flutter: UI- und Einstellungs-Update 0.1.2+3

**Basis:** nach Mehrgeräte-/WLAN-Ersteinrichtungs- und V2-Logo-Update.
**Scope:** Nur Flutter-App, keine Firmwareänderung und keine Cloud.

## Änderungen

- ReefSweep-V2-Logo oben links beibehalten.
- Klassisches Flutter-Zahnrad (`Icons.settings_rounded`) oben rechts.
- WLAN-Symbol für „Noch keine Dreheinheit gefunden“ statt Firmenlogo.
- Demo-Modus nur solange **keine** Dreheinheit gespeichert ist. Ein offline gespeichertes Gerät blendet den Demo-Modus **nicht** wieder ein.
- Geräteliste zeigt getrennte Einheiten, Live-Status, Motorfehler und Offline-Status. Die Geräte-ID bleibt maßgeblich, nicht die IP-Adresse.
- Untere Navigation „Dreheinheiten“/„Aktivität“ (Einstellungen nur über das Zahnrad; keine doppelte Navigation).
- „Aktivität“ zeigt aktuelle API-Statuswerte, **keine** erfundene Ereignishistorie.
- App-Einstellungen: Suchautomatik bei Start/Rückkehr aus WLAN-Wechsel optional abschaltbar; Speicherung per `SharedPreferencesAsync`. Manuelle Suche bleibt verfügbar.
- Darstellung: weiterhin dunkel. Sprache: Deutsch. Keine irreführenden Umschalter für noch nicht implementierte Designs/Sprachen.
- Benachrichtigungen: Informationsseite, Push **noch nicht implementiert**.
- Impressum/Datenschutz/Kontakt: deutlich als auszufüllende Platzhalter markiert, nicht veröffentlichungsreif.
- `ReefArc` (bisherige hochwertige Halbkreis-/Zonendarstellung) **nicht verändert**.
- Version auf `0.1.2+3` erhöht.

## Installation (Git Bash unter Windows)

Für die kleine Patch-Datei muss das letzte V2-Branding-Update bereits im lokalen Repository sein:

```bash
cd /c/GIT_JB/ReefSweep
git status --short
git apply --check ~/Downloads/ReefSweep_UI_Einstellungen_Update.patch
git apply ~/Downloads/ReefSweep_UI_Einstellungen_Update.patch
cd apps/reefsweep_flutter
flutter pub get
flutter analyze
flutter test
flutter clean
flutter build apk --debug
flutter devices
flutter install --debug -d AP2TVB5711000981
```

**Falls `git apply --check` fehlschlägt:** nicht `--force` verwenden, sondern auf den Stand prüfen. Das ZIP enthält die geänderten Dateien plus die bisherigen V2-Branding-Ressourcen als alternative Dateiübernahme. Das ZIP ist kein Git-Repository und keine bereits gebaute APK. Vor dem Kopieren eigener uncommitteter Änderungen ein Backup/Commit erstellen.

## Akzeptanztest auf dem HONOR

1. Bei null eingerichteten Geräten: WLAN-Symbol, Hinzufügen, Demo vorhanden.
2. Gerät hinzufügen: in der Liste erscheint genau eine Einheit, Demo ist verschwunden.
3. WLAN/ESP ausschalten: Einheit bleibt als Offline-Eintrag; Demo bleibt verschwunden.
4. Zweite Einheit hinzufügen: beide bleiben einzeln auswählbar.
5. Im Gerät: ursprüngliche Halbkreis-/Zonenanzeige unverändert.
6. Zahnrad: Einstellungen, Suche, Benachrichtigungen, Impressum, Datenschutz, Kontakt.
7. Suchautomatik ausschalten: App neu starten, manuelle Suche über Lupe weiterhin möglich; Suchautomatik bei erneutem Einschalten wieder aktiv.
8. Aktivität: zeigt Status oder Offline, keine erfundenen Verlaufsereignisse.

## Prüfstatus

- 9 Python-Tests (Branding/Android-Regeneration): bestanden.
- Statische Integrationsprüfungen und Git-Patch-Whitespaceprüfung: bestanden.
- Flutter SDK in dieser Umgebung nicht installiert: `flutter analyze`, `flutter test` und APK-Build müssen auf deinem Windows-PC durchgeführt werden.
- Keine Firmware geändert, kein Git-Push, kein Flash.
