# ReefSweep 024 – einheitliches Hell-/Dunkel-Theme

## Änderung

- Eine zentrale `MaterialApp`-Palette steuert **alle Flutter-Routen**.
- **Einstellungen → Dunkles Design** wechselt die Darstellung unmittelbar.
- Die Wahl wird per `SharedPreferencesAsync` lokal auf dem Android-Gerät gespeichert und beim nächsten Start geladen.
- **Standard bleibt Dunkel**, damit bestehende Installationen ihre bisherige Darstellung behalten.
- Profile, Profileditor, Zonen, 24-Stunden-Uhr, Zeitleiste, Demo-Modus und Gerätebedienung verwenden dieselben semantischen Theme-Farben.
- Die unterschiedlichen Profilfarben und Zonenfarben behalten ihre fachliche Bedeutung.
- **Firmware unverändert**: Die Einstellung ist reine App-Präsentation und beeinflusst keine Dreheinstellung.

## Lokal unter Windows prüfen (Git Bash)

```bash
cd /c/GIT_JB/ReefSweep/apps/reefsweep_flutter
flutter pub get
flutter analyze
flutter test
flutter build apk --debug
```

Installation nach erfolgreichem Build (ggf. vorhandene andere Signatur beachten):

```bash
"/c/Users/jb/AppData/Local/Android/Sdk/platform-tools/adb.exe" devices
"/c/Users/jb/AppData/Local/Android/Sdk/platform-tools/adb.exe" install -r build/app/outputs/flutter-apk/app-debug.apk
```

## Regressionen

Die neuen Tests prüfen Preference-Persistenz, sofortiges Umschalten in den Einstellungen und die Theme-Vererbung in Profilen, Editor und Zeitplan für beide Modi.

**Prüfumgebung**: Das Flutter-/Dart-SDK ist in der Artefaktumgebung nicht vorhanden. Hier konnten strukturelle und statische Quellenprüfungen erfolgen, aber kein echter `flutter analyze`, `flutter test` oder Android-Build. Diese Prüfungen müssen lokal vor der Installation erfolgreich sein.
