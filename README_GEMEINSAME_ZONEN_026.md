# ReefSweep 026 - Gemeinsamer Zonenplan

**Firmware 0.9.0-dev / Flutter 0.2.3+13 / API minor 4**

**Status: Pruefkandidat, keine vollstaendige Freigabe.** Die Implementierung wurde
selbst geprueft und mit den verfuegbaren Host- und Browserverfahren getestet.
Flutter-SDK, Android-SDK und ESP/PlatformIO-Toolchain stehen in der Arbeitsumgebung
nicht zur Verfuegung. Daher sind Flutter-Analyse, Flutter-Tests, APK-Build und echte
ESP-Zielbuilds noch offen. Kein Hardwaretest wurde durchgefuehrt.

## Bedienung

Unter **Profile -> Gemeinsamer Zonenplan** einmal pro Dreheinheit festlegen:
Zonenanzahl (1 bis 6), linke/rechte Grenze, innere Zonengrenzen und Zonensymbole.
Der Zonen-Einstieg der App fuehrt ebenfalls zu diesem Editor.
**Alle vier Profile verwenden genau diesen Plan.** Es gibt keine Option fuer
private Zonenaufteilungen und keinen gemeinsamen Geschwindigkeitsregler.

Im jeweiligen Profileditor werden Name, Profilsymbol, aktive Zonen, Geschwindigkeit
je Zone, Pausen an Uebergaengen, Endlagenpause und Beschleunigung eingestellt.
Ein Profil kann beispielsweise Zonen 1-4 mit 3/6/9/12 Grad/s verwenden, ein anderes
nur Zonen 3-4 mit 2/4 Grad/s. Aenderungen der Werte eines Profils ueberschreiben
keine Werte eines anderen Profils. Bei einer Zone gibt es genau deren Geschwindigkeit.

Aktive Zonen bleiben ein zusammenhaengender Bereich. Ein einzelner Drehantrieb
kann raeumlich getrennte Bereiche nicht ohne Durchfahren der Zwischenwinkel erreichen.

Die Profilsymbole bleiben frei waehlbar. Zonensymbole kennzeichnen jetzt den
raeumlichen Bereich und sind deshalb gemeinsam. Hell-/Dunkel-Modus der App bleibt
unveraendert verfuegbar. Die Geraete-Weboberflaeche besitzt denselben gemeinsamen
Zonenplan-Editor; es wird kein neues Web-Theme eingefuehrt.

## Was eine Aenderung des gemeinsamen Plans bewirkt

Vor dem Speichern ist eine Bestaetigung erforderlich. Bestehende Zonennummern
behalten ihre Geschwindigkeit, Aktivierung und noch vorhandenen Uebergangspausen
**je Profil**. Bei geaenderten Grenzen wirken diese Werte auf die neuen Winkelbereiche.
Beim Aendern der Anzahl werden gleichmaessige Grenzen nur vorgeschlagen; sie
koennen vor dem Speichern geaendert werden.

Neue, angehaengte Zonen sind in allen bestehenden Profilen inaktiv und erhalten
12 Grad/s sowie neue Uebergangspausen 0 ms. Entfernte Zonen entfallen. Eine
Verkleinerung wird atomar abgewiesen, wenn sie einem konfigurierten Profil die
letzte aktive Zone nehmen wuerde. Dieses Profil muss zuerst bewusst angepasst werden.
Kein Profil wird dadurch automatisch geloescht.

Ein ausgeschalteter Motor bleibt aus. Im Automatikbetrieb wird der neue Plan mit
dem vorhandenen kontrollierten Profilwechsel uebernommen; bei manueller Bedienung,
Futterpause oder Kalibrierung gelten die bestehenden Wechsel-/Sperrregeln.
Profil- und Planentwuerfe tragen eine Zonenplan-Revision. Ein veralteter Entwurf
wird nicht stillschweigend ueber den neueren Plan geschrieben.

## Upgrade von 023 / 024 / 025

**App UND Firmware aktualisieren; keinen Flash-Erase ausfuehren.** Vor dem Update
vorhandene Einstellungen sichern/notieren und den Antrieb kontrolliert ausschalten.
Nur die zur Verdrahtung passende Firmware spaeter flashen.

Der Plan des zuvor **gespeicherten manuell ausgewaehlten Profils** wird zum
Geraete-Zonenplan. Das ist nicht zwingend das zuletzt zeitgesteuert aktive Profil.

Bei identischen alten Aufteilungen bleiben Verhalten und Zeitplan erhalten.
Bei abweichenden Grenzen, Zonenanzahlen oder Zonensymbolen werden die betroffenen
Profile als **Zonen pruefen** markiert. Die alten Werte werden nach Zonennummer als
Pruefentwurf uebernommen, nicht automatisch raeumlich umgerechnet. Solche Profile
sind fuer manuelle und zeitgesteuerte Aktivierung gesperrt, bis sie im neuen Editor
bewusst geprueft und gespeichert wurden. Zeitfenster bleiben als Entwurf erhalten;
Zeitplan und Autostart werden in diesem Migrationsfall ausgeschaltet.
Nach der Pruefung muss der Zeitplan bewusst wieder eingeschaltet werden.

Der originale V1-/V2-Profildatensatz wird bytegenau in einem reservierten EEPROM-
Bereich abgelegt (Offset 1408, bis 640 Bytes). Dies ist eine interne Diagnose-
Sicherung, **keine separate stromausfallsichere Bank und keine automatische
Rollback-Funktion**. WLAN und Kalibrierung bleiben im bestehenden M6-Datensatz.

Eine spaetere engere Kalibrierung, die den Plan ungueltig machen wuerde, erzeugt
eine gemeinsame sichere Aufteilung und markiert andere konfigurierte Profile
zur Pruefung. Profile und Zeitfenster werden nicht still geloescht.

## Lokale Zielpruefung - ohne Flashen oder Installieren

ZIP-Inhalt nach `C:\GIT_JB\ReefSweep` uebernehmen. Vorhandene lokale Signaturschluessel,
Android-SDK-Pfade und Git-Metadaten behalten; sie sind nicht Teil dieses Pakets.
In Git Bash:

```bash
cd /c/GIT_JB/ReefSweep
bash scripts/validate-app-firmware-026.sh
```

Das Skript baut die drei ESP-Varianten, fuehrt `flutter pub get`, `flutter analyze`,
`flutter test --reporter expanded` und `flutter build apk --debug` aus. Es bricht
beim ersten Fehler ab. Log: `build/validation-026/target-builds.log`.
Die Datei `TARGET_BUILDS_PASSED.txt` entsteht nur nach erfolgreichem Abschluss
aller dieser Schritte. **Sie ersetzt keine Hardwareabnahme.**

Fuer einzelne Schritte bleiben die bekannten Befehle gueltig:

```bash
bash scripts/pio.sh run -e d1_mini
cd apps/reefsweep_flutter
flutter pub get && flutter analyze && flutter test && flutter build apk --debug
```

Erst nach bestandenen Zielpruefungen getrennt ueber USB aktualisieren; dieses Paket
enthaelt bewusst keinen automatischen Flash-/Installationsschritt.

## Nachweise und verbleibende Abnahme

[Pruefbericht](docs/TEST_REPORT_GEMEINSAME_ZONEN_026.md),
[API-Vertrag](docs/SHARED_ZONES_API_026.md),
[Architektur](docs/ARCHITECTURE_CURRENT.html).

Auf dem echten Geraet noch pruefen: Migration eigener Altprofile, gemeinsamer
Plan nach Neustart, getrennte Profilgeschwindigkeiten, zeitgesteuerter Wechsel,
mechanisch sicherer Uebergang, Speichern bei ausgeschaltetem Antrieb und beide
App-Themes. Strom waehrend eines Flash-Schreibvorgangs nicht absichtlich ohne
geeigneten Testaufbau unterbrechen.

Die zuvor diskutierte umfassende Akku-/Lifecycle-Optimierung ist **nicht** Teil
von 026. Es wurden fuer den gemeinsamen Plan keine neuen periodischen Aufgaben
oder Hintergrunddienste eingefuehrt.
