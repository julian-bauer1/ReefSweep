# ReefSweep 025 - Individuelle Zonen und frei wählbare Symbole

Basis: Gesamtprojekt Theme 024. Firmware **0.8.1-dev**, Flutter **0.2.2+12**.

## Bedienung

Der gemeinsame Geschwindigkeitsregler ist entfernt. Unter **Profil bearbeiten**
steht für jede Zone ein eigener Wert: eine Zone bedeutet genau einen Wert,
vier Zonen bedeuten vier unabhängige Werte. Erlaubt sind weiterhin 0,2 bis 90 °/s.
Komma und Punkt werden in den Flutter-Eingaben akzeptiert. Die Profilübersicht
zeigt lediglich den Wertebereich der aktiven Zonen, keinen weiteren Parameter.

Im selben Editor sind **Profilsymbol** und **Symbol für Zone 1, 2, ...** wählbar:
Wellen, Sonne, Mond, Blatt, Tropfen, Strömung, Fisch und Stern. Ein Mond bedeutet
nicht automatisch Nachtbetrieb. Name, Zonen, Geschwindigkeit und Zeitfenster
bleiben davon unabhängig. Die Standarddarstellung ist neutral (Wellen).

Die Symbole werden mit dem Profil im Gerät gespeichert und von der App sowie
der Geräte-Weboberfläche gelesen. In der App erscheinen sie in den Profilkarten,
Zeitfensterzeilen und Zonen-Auswahlchips. Hell-/Dunkel-Umschaltung aus 024 bleibt
unverändert. Der Demo-Modus verwendet dasselbe Datenmodell.

## Aktualisieren

Diesmal **Firmware UND App** aktualisieren: Die neue Firmware speichert die
Symbole und migriert vorhandene Profile. Eine nur aktualisierte App zeigt bei
älterer Firmware einen Hinweis und deaktiviert die Symbolauswahl.

Den Inhalt des ZIP-Unterordners `ReefSweep` in `C:\GIT_JB\ReefSweep` übernehmen.
Lokale `.git`, Android-SDK-Pfade und Signaturschlüssel nicht löschen/ersetzen.
Keine Deinstallation der Android-App erforderlich, sofern weiterhin lokal mit
dem bisherigen Schlüssel gebaut wird. Neue Profileinstellungen zuerst dokumentieren,
wenn ein Firmware-Downgrade geplant ist: die alte Firmware versteht Format v2 nicht.

### Zuerst nur bauen (Git Bash)

```bash
cd /c/GIT_JB/ReefSweep
bash scripts/pio.sh run -e d1_mini

cd apps/reefsweep_flutter
flutter pub get && flutter analyze && flutter test && flutter build apk --debug
```

Die Firmware-Zeile gilt für Servo D5. Für die tatsächlich angeschlossene Variante
stattdessen `d1_mini_servo_d8` bzw. `d1_mini_stepper` verwenden. Nicht versehentlich
eine andere Pin-/Motorvariante flashen. Nur nach erfolgreichen Builds fortfahren.

### Danach getrennt per USB übertragen

```bash
cd /c/GIT_JB/ReefSweep
bash scripts/pio.sh device list
# COM9 nur verwenden, wenn die Geräteliste diesen Anschluss bestätigt.
bash scripts/pio.sh run -e d1_mini -t upload --upload-port COM9

cd apps/reefsweep_flutter
flutter install --debug -d AP2TVB5711000981
```

Kein `erase` ausführen: beim normalen Update werden gültige vorhandene v1-Profile
mit ihren Namen, Zonen, Pausen, aktiven Bereichen und Zeitfenstern migriert.
WLAN, Kalibrierung und andere Geräteeinstellungen bleiben separat gespeichert.
Das ist durch Host-Tests abgedeckt, aber noch nicht an einem echten ESP geprüft.

## Prüfen

1. Ein Profil mit einer Zone: nur Zone 1 bearbeiten, speichern und erneut öffnen.
2. Vier Zonen mit z. B. 3/6/9/12 °/s: nur Zone 3 ändern, die anderen bleiben unverändert.
3. Profil- und Zonensymbole auswählen; in Hell/Dunkel, App und Weboberfläche vergleichen.
4. Nach bestätigter Speicherung den ESP neu starten; Symbole und Werte erneut lesen.
5. Vorhandenen Zeitplan und Motor-OFF-Verhalten kontrollieren; nur unter sicherer
   mechanischer Aufstellung die tatsächlichen Zonengeschwindigkeiten prüfen.

Prüfbericht: `docs/TEST_REPORT_ZONEN_SYMBOLE_025.md`.

Nicht Teil dieser Änderung: das zuvor diskutierte Pausieren aller Timer/mDNS im
App-Hintergrund. Hier werden keine neuen Timer oder Hintergrunddienste eingeführt.
