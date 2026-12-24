# GitHub - privates ReefSweep-Repository

Ziel: `julian-bauer1/ReefSweep`. Quellcode bleibt privat. Der aktuelle ChatGPT
GitHub-App-Zugang hat nur Leserechte auf dieses noch oeffentliche Repository,
keinen Push- oder Admin-Zugriff. Deshalb wurde NICHT gepusht.

## Reihenfolge

1. Repository **vor dem ersten Push** auf Private stellen:
   GitHub > ReefSweep > Settings > General > Danger Zone > Change visibility.
2. ChatGPT Einstellungen > Plugins > GitHub > Connected accounts >
   Connect another account (wenn vorhanden) > `julian-bauer1`.
   Alternativ bestehende Verbindung trennen und mit dem persoenlichen Konto
   verbinden; das entfernt ggf. den Zugriff auf Firmenrepos.
3. In der GitHub-App nur `julian-bauer1/ReefSweep` autorisieren.
4. ChatGPT-GitHub-Zugriff auf `push=true` pruefen.
5. Erst dann die vorhandenen M0..v0.5.0-Snapshots als Git-Historie pushen.

In der ZIP-Auslieferung liegt nur ein Source-Snapshot. Ein separates
`ReefSweep-history.bundle` enthaelt die rekonstruierte Git-Historie aus
zuvor ausgegebenen Projektständen, **nicht** die originalen (nie zuvor
existierenden) Git-Commits. In diesen Snapshots wurden Build-Ausgaben und
private Laufzeit-Zugangsdaten nicht aufgenommen.

## Private Firmware-Releases

Private GitHub-Releases sind moeglich, aber ein ESP8266 ohne eigene
GitHub-Authentifizierung kann sie nicht anonym herunterladen. Niemals
GitHub-PAT/Account-Token fest im ESP-Flash ablegen. Fuer spaetere App-Updates:
App/Update-Server authentifiziert sich gegen GitHub, laedt passende signierte
BIN herunter, uebertraegt sie an den ReefSweep-Webserver. Signatur wird auf
Hardware geprueft, bevor Firmware vertrauenswuerdig installiert wird.
