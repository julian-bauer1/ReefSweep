# ReefSweep 0.9.6-dev und Android 0.2.11+21

## 1 · Vorbereiten

Für den D1 mini mit TMC2209, 3200 Pulsen pro Umdrehung und der 325°-Mechanik. Auf dem trockenen Teststand ohne Pumpe testen. Motor, Brücke und Nabe befestigen, Kabel aus dem gesamten Weg nehmen, Anschläge prüfen. Spannungsversorgung des Motors direkt abschaltbar halten. Beim Booten bereits auf Bewegung vorbereitet sein. Bei unerwarteter Bewegung, anhaltendem Drücken oder auffälliger Erwärmung abbrechen. Die App kann verzögert reagieren. Ohne Encoder ist die angezeigte Position eine Schätzung.

In Git Bash den **Quellstand** prüfen. Ein früherer Patch kann bereits im Index liegen. Vorhandene Änderungen vorher prüfen. Nur den passenden Patch in Downloads ablegen. Bei anderem Stand anhalten.

```bash
cd /c/ReefSweep/ReefSweep
git status --short --branch
grep '^version:' apps/reefsweep_flutter/pubspec.yaml
cat include/reef/version.h
```

Voraussetzung ist die Firmware 0.9.5-dev auf feature/sg115-integration. Ein vorhandenes Update-Skript bleibt erhalten.

```bash
(
  set -e
  test "$(git branch --show-current)" = feature/sg115-integration
  grep -q '0\.9\.5-dev' include/reef/version.h
  case "$(sed -n 's/^version: //p' apps/reefsweep_flutter/pubspec.yaml | tr -d '\r')" in
    0.2.9+19) p=~/Downloads/ReefSweep-096-von-App-029.patch ;;
    0.2.10+20) p=~/Downloads/ReefSweep-096-von-App-0210.patch ;;
    *) echo "App-Quellstand prüfen"; exit 1 ;;
  esac
  opts=()
  if test -f scripts/update-android.py; then opts+=(--exclude=scripts/update-android.py); fi
  git apply --check --index "${opts[@]}" "$p"
  git apply --index "${opts[@]}" "$p"
  git diff --cached --stat
)
```

## 2 · Installieren und USB-Log starten

Nur nach erfolgreichem Patch. Alten Monitor mit Ctrl+C schließen. Handy mit USB-Debugging anschließen, ADB zulassen. Flutter, Android SDK, Python und PlatformIO wie bisher verwenden.

```bash
bash scripts/sg96-app.sh && bash scripts/sg96.sh flash
```

Der zweite Befehl flasht auf COM5 und öffnet anschließend den Monitor mit 115200 Baud. Offen lassen. Die ersten Bootzeilen können fehlen. Nur zum erneuten Loggen ohne Flashen in Git Bash ausführen.

```bash
bash scripts/sg96.sh log
```

Nur ein Prozess darf COM5 öffnen. Öffnen kann einen Reset auslösen. Im Monitor jeweils mit Enter `net` und `status` senden. Zeitstempel und Ausgaben stehen in `logs/device-monitor-*.log`. Vor dem Weitergeben WLAN-Daten prüfen. Ein Handy-Screenshot mit Uhrzeit hilft beim Abgleich.

## 3 · Verbindung vor der Bewegung testen

1. Eingerichtete Einheit im Heimnetz suchen. Am Beispielgerät die Kennung d6dea8 mit `net` abgleichen. Eine alte IP wie 192.168.178.101 kann inzwischen falsch sein. App 0.2.11+21 und Firmware 0.9.6-dev prüfen. Bei falscher Version keine Fahrten starten.
2. Neue Einheit über **+ → Neue Einheit ins Heim-WLAN einlernen** hinzufügen. Android ab Version 10 kann die Auswahl von ReefSweep-… anzeigen. Berechtigung erteilen, richtiges Gerät bestätigen. Falls erforderlich das WLAN manuell auswählen und trotz fehlendem Internet verbunden bleiben. 2,4-GHz-Heimnetz auswählen und Passwort eingeben. Die App prüft die Verbindung und sucht die Einheit anhand ihrer Kennung erneut. Falls das Telefon im Setup-WLAN bleibt, ins Heimnetz wechseln und Suche wiederholen.
3. Ohne Motorbewegung Handy-WLAN kurz ausschalten und wieder einschalten. Online-Status und erneuten Statusabruf prüfen. Keine doppelte Einheit anlegen. Bei Problemen `net`, angezeigte IP und Android-Meldung dokumentieren.
4. Zum Schluss optional im Gerätemenü ⋮ **Aus App entfernen** und wieder suchen. Das entfernt nur den lokalen Eintrag und stoppt keinen Motor. WLAN löschen und neu einlernen separat bei Motor AUS testen. Dadurch startet das Gerät neu. Setup-AP und HTTP sind im Entwicklungsstand ungeschützt. Nur in vertrauenswürdiger Umgebung einrichten. Für den Ablauf genügt die App, der ESP stellt weiterhin die lokale HTTP-API bereit.

## 4 · Grenzen und Kalibrierung getrennt prüfen

1. Zahnrad → **Debug · SG115**. Aktive Werte ablesen. Erwartet werden 325° mechanisch, ±157,5° nutzbar, 60 min, links, höchstens 5 °/s. Der alte implizite Standard wird migriert. Gespeicherte kleinere Grenzen und bestehende Profile können enger bleiben. Nur bei tatsächlich passender Mechanik den Verfahrwinkel bei Motor AUS über die Entwickleroptionen ändern (Firmwareversion zehnmal in 30 Sekunden antippen), übernehmen, dauerhaft speichern und nach Neustart kontrollieren.
2. Für den ersten Versuch **0 Minuten → Bis Neustart übernehmen** und zurücklesen. Damit lässt sich die linke Grenze ohne zyklische Referenzfahrt prüfen. Nach einem Neustart erneut auf 0 stellen.
3. Ungefähr mittig starten, Motor AUS. **Beide Anschläge kalibrieren** drücken und beobachten. Erste Suche links, Freifahren, rechter und linker Anschlag, Rückkehr zur Mitte. Im Log `SG115 READY span=...` suchen. Bisheriger Vergleichswert 2933 Pulse. Für 325° akzeptiert der Code 2889 bis 3020 Pulse. Das ist ein Plausibilitätsfenster, kein Winkelmessgerät. Mitte sichtbar markieren. STOPPED bei gültiger Referenz und bestromtem Motor kann das normale Warten auf Start sein.
4. Manuell +30° anfahren, Motor AUS, erneut kalibrieren. Danach bei −30° wiederholen. Keine genaue Mitte erforderlich. Die Mitte sollte reproduzierbar bleiben. Alternativ seriell `home free` bei ausgeschaltetem Motor verwenden. Nach Motor AUS ist die Referenz ungültig.
5. Ohne Zeitplan ein einfaches Profil einstellen. Je fünf Zyklen ±30° und ±90° beobachten. Linken Wert mit Vorzeichen und Dezimalkomma testen, Ansicht neu öffnen und Werte kontrollieren. ±90° entsprechen ±800 Pulsen ab Mitte. **Bei Überschreiten sofort abbrechen** und keine größere Einstellung versuchen. Anschlagkontakt ist bei diesen Fahrten ein Fehler.
6. Nur bei ausreichendem Freiraum schrittweise ±120°, ±145°, ±150° und zuletzt ±157,5° prüfen. Höchstwert entspricht ±1400 Pulsen. Die Reserve von nominal 5° je Seite ist rechnerisch. Bei Abweichung die Betriebsgrenze verkleinern. Keine pauschale Korrektur um 64 Pulse.

## 5 · Nachreferenzierung und Dauerlauf

- Profil wieder ±90°. Im Stillstand 1 Minute, links, 5 °/s übernehmen und Automatik starten. Die Zeit läuft ab der letzten Referenz, auch in Pausen. Nach Fälligkeit den nächsten geeigneten äußeren Umkehrpunkt auf der gewählten Seite abwarten. Bei einem rein rechts liegenden Profil eine passende Seite wählen.
- Jetzt darf die Einheit **bewusst über das Profil hinausfahren**. Erwartet werden `SG96 REFERENCE outside profile`, `SLOW_APPROACH`, ein kurzer schneller Abschnitt `SG_TOUCH` am Anschlag und `SLOW_RETURN`. Bei geringem Abstand kann der Motor zunächst zurücksetzen. Profil muss danach weiterlaufen. Rechts wiederholen. Ohne Ankündigung oder bei dauerhaftem Stillstand Log sichern.
- Anschließend wieder 60 Minuten, links und maximal 5 °/s einstellen. Die drei Werte gelten bis zum Neustart, danach greifen dieselben Standardwerte. Mindestens 65 Minuten und bis zur nächsten Referenz samt Rückkehr beaufsichtigt testen. Temperatur und Markierung kontrollieren. App schließen und erneut öffnen. Während der Fahrt keine WLAN-Rücksetzung.
- Bei unerwartetem STOPPED zuerst die Mechanik sichern. Wenn möglich vor Neustart und erneuter Kalibrierung `status`, `net`, letzte Zeilen vor `SG96 STOP cause=`, Debug-Anzeige mit letztem Fehler, UART, DRV, GSTAT, SG und Schritten sichern. Modus, Uhrzeit, Richtung, Profil, Intervall und beobachtete Position notieren. Bei Offline-Anzeige kann der Motor weiterfahren.

## 6 · Git Bash nach erfolgreichem Test

Monitor mit Ctrl+C beenden. Im Index dürfen nur die gewünschten Projektänderungen stehen. Frühere 0.9.5- oder App-Patches können darin enthalten sein. Keine rohen USB-Logs oder Zugangsdaten veröffentlichen. Bei vorhandenen Tags zuerst den Stand prüfen.

```bash
git status --short --branch
git diff --cached --stat
git diff --cached --check
```

Nach Prüfung im selben Branch ausführen.

```bash
test "$(git branch --show-current)" = feature/sg115-integration &&
git commit -m "ReefSweep 0.9.6-dev and Android 0.2.11 - SG115, commissioning and diagnostics" &&
git tag -a v0.9.6-dev -m "ReefSweep 0.9.6-dev" &&
git tag -a app-v0.2.11 -m "Android 0.2.11+21" &&
git push --atomic origin feature/sg115-integration refs/tags/v0.9.6-dev refs/tags/app-v0.2.11
```
