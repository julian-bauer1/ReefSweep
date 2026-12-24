# ReefSweep – Mehrgeräte-Erkennung und WLAN-Einrichtung per App

## Fertiger Ablauf (Android; iOS mit manuellem WLAN-Wechsel)

### Weitere Dreheinheit ins vorhandene Heimnetz aufnehmen

1. Die erste Dreheinheit bleibt im Heimnetz und ist weiter in der App gespeichert.
2. Eine weitere Dreheinheit einschalten (der Setup-AP `ReefSweep-...` bleibt bis zur erfolgreichen WLAN-Einrichtung verfügbar).
3. ReefSweep-App öffnen → **Dreheinheit hinzufügen** → **Neue Einheit ins Heim-WLAN einlernen**.
4. Android: **WLAN-Einstellungen öffnen**, den Access Point **der neuen** Einheit wählen und beim Hinweis ohne Internet **verbunden bleiben**. iOS: WLAN in den Systemeinstellungen auswählen und zurückkehren.
5. **Mit neuer Dreheinheit verbinden**. Die App prüft `192.168.4.1` automatisch, liest die eindeutige `device_id` und erkennt bei aktueller Firmware, ob der Zugriff tatsächlich über den Setup-AP erfolgt (`via_ap`). Kein IP-Eintippen.
6. Im Einrichtungsdialog die WLAN-Liste **von der Dreheinheit** abrufen, **2,4-GHz-Heimnetz** auswählen und dessen WLAN-Passwort eingeben. Versteckte SSID kann manuell angegeben werden.
7. **Dreheinheit mit Heim-WLAN verbinden**. Der HTTP-202-Status heißt nur *Verbindungsversuch gestartet*, nicht *erfolgreich eingebunden*. Neue Credentials werden in der Firmware erst nach tatsächlichem STA-Beitritt in EEPROM gespeichert. Schlägt die Verbindung fehl, bleiben vorher funktionierende Credentials erhalten.
8. Smartphone wieder mit dem Heim-WLAN verbinden → **Dreheinheit im Heim-WLAN suchen**. mDNS (`_reefsweep._tcp`) und eine gezielte Host/IP-Nachprüfung verwenden die **gleiche** `device_id` wie im Setup-AP. Nur eine bestätigte Übereinstimmung wird permanent gespeichert.
9. Beide Dreheinheiten erscheinen jetzt getrennt unter **Meine Dreheinheiten**. Ein späterer DHCP-IP-Wechsel ändert die Identität nicht. Vor Steuerbefehlen und Konfigurationsänderungen wird die `device_id` am tatsächlichen HTTP-Endpunkt erneut geprüft; eine inzwischen anders vergebene IP darf keinen falschen Motor steuern.

### Bereits im Heimnetz befindliche Geräte

In **Dreheinheit hinzufügen** werden alle aktuell per DNS-SD entdeckten ReefSweep-Einheiten aufgelistet. Ein noch nicht gespeichertes Gerät kann direkt hinzugefügt werden; bereits gespeicherte erscheinen mit Häkchen. **IP/Hostname manuell** bleibt ein Fallback, wenn mDNS im Netz nicht verfügbar ist.

## Verhalten bei Fehlern

- **Falsches WLAN-Passwort**: Status `wifi_join_error=auth_failed` (oder `timeout`) und erneutes Einrichten möglich; bisherige gespeicherte WLAN-Daten des ESP bleiben erhalten.
- **AP-/Kanalwechsel**: Telefon kann die AP-Verbindung kurz verlieren; die App behauptet keinen Erfolg, bis die Geräte-ID im Heimnetz erneut bestätigt ist.
- **Alte App-Einträge mit `192.168.4.1`**: Werden beim Laden auf den eindeutigen `.local`-Host umgestellt, damit die App niemals aus Versehen eine andere Dreheinheit steuert. Für AP-only-Geräte ist jetzt der Einrichtungsassistent vorgesehen.
- **Mehrere Setup-APs**: Telefon wählt den AP der *neuen* Einheit. Vor dem Absenden der Zugangsdaten wird die Geräte-ID erneut geprüft, damit die Anfrage nicht auf einer anderen Einheit landet.
- **Neues WLAN nicht erreichbar**: Der Geräte-AP bleibt für eine erneute Einrichtung verfügbar; bei bereits verbundenem Heimnetz endet das Setup-AP-Zeitfenster nach 10 Minuten oder durch Bestätigung in der App.
- **Android ohne Internet am ESP-AP**: „Trotzdem verbinden“ bestätigen, falls erforderlich mobile Daten während der Einrichtung aus. Android kann einen Wechsel des WLANs nicht stillschweigend erzwingen.
- **Kunden-/Gast-WLAN mit Client-Isolation**: mDNS und direkte LAN-Verbindungen können blockiert sein; dann Firmware/Netzwerk überprüfen oder IP-Fallback verwenden.

## Neue/erweiterte API

| Methode | Pfad | Zweck |
|---|---|---|
| GET | `/api/v1/device` | Stabile `device_id`, identisch im AP und Heimnetz; Capability `wifi_onboarding=true` |
| GET | `/api/v1/wifi/scan?refresh=1` | Asynchronen 2,4-GHz-Scan auf ESP starten |
| GET | `/api/v1/wifi/scan` | Scanstatus und SSIDs abrufen (bestehende API) |
| GET | `/api/v1/wifi/status` | Kurzer Onboarding-Status mit `device_id`, `via_ap`, `ap_ssid`, AP-Restzeit, STA-IP, Join-Fehler |
| POST | `/api/v1/wifi` | `ssid` und `password` als Form-Body; Antwort 202, Join nach 1,8 s; EEPROM-Schreibzugriff **erst bei erfolgreichem Join** |
| GET | `/api/v1/status` | Unveränderter Controller-Status, zusätzliche `wifi_provisioning`/`wifi_join_error` Felder |

Die Flutter-App fällt für ältere Firmware ohne `/api/v1/wifi/status` auf `/api/v1/status` zurück. Für das sichere Identifizieren des tatsächlichen AP-Zugriffs (`via_ap`) ist die neue Firmware empfehlenswert.

## Unverändert

- Alter Webserver unter `http://192.168.4.1/` (AP) oder Heimnetzadresse.
- AP startet nach dem Neustart; ohne funktionierende Heimnetz-Verbindung bleibt er zur Wiederherstellung verfügbar. Nach bestätigter STA-Verbindung schließt er über die App oder nach spätestens zehn Minuten.
- Aktuelle Motorsteuerung, Sicherheitschecks, Status und OTA-Serial-Unlock.
- Keine Anmeldung/Cloud nötig. IP wird nur als veränderliche Adresse gespeichert, nie als Identitätsmerkmal.

## Sicherheitsgrenze des Entwicklungsstandes

**Nicht für ungeschützte Produktionsnetze freigeben:** Der bisherige ESP8266-Setup-AP ist offen und die HTTP-API besitzt keine Authentifizierung. Das WLAN-Passwort wird zwar nicht in der Flutter-Geräteliste gespeichert, aber **unverschlüsselt über den AP übertragen**. Vor einer App-Store-Veröffentlichung sind ein abgesicherter Pairing-/Provisioning-Modus, Zugriffsschutz für Steuerbefehle und eine sichere Behandlung der Credentials Pflicht.

## Hardware-Abnahmetests (offen, nicht simuliert)

1. Android-16-App: Add Device öffnen, manuelles Dialogfeld OK/Cancel, Rücktaste ohne rote Assertion.
2. Eine Einheit: AP auswählen → scan → WLAN-Daten senden → Heimnetz wiederfinden → Steuerung.
3. Zweite Einheit: Beide Geräte-IDs getrennt, beide steuerbar, vorhandener Alias bleibt erhalten.
4. Falsches Passwort an zweiter Einheit: Fehler anzeigen; gültige alte WLAN-Zugangsdaten (falls vorhanden) behalten.
5. Erste Einheit erhält durch DHCP neue IP: mDNS aktualisiert Host zum selben ID-Eintrag.
6. Heim-WLAN mit Mesh / Kanalwechsel; Setup-AP schließt nach bestätigter Heimnetz-Übernahme, ansonsten bei verbundenem WLAN nach dem Zeitfenster.
7. Bestehende Browser-UI und Motorsteuerung während der Suche/Provisionierung prüfen.
8. iOS-Build und TestFlight/iPhone: Bonjour-Berechtigung und WLAN-Wechsel testen.

## Build unter Windows

```bash
cd /c/GIT_JB/ReefSweep/apps/reefsweep_flutter
flutter pub get
flutter analyze
flutter test
flutter build apk --debug
flutter install --debug -d AP2TVB5711000981
```

Firmware separat in der Repo-Wurzel über das bestehende PlatformIO-Buildskript bauen, erst nach Prüfung auf dem ESP8266 flashen. Kein Auto-Flash/Push wurde ausgeführt.

## Update: Zuverlässigere Ersteinrichtung und WLAN-Rückmeldungen

- Die App prüft den Geräte-AP nach Rückkehr aus den Android-WLAN-Einstellungen
  mehrfach. Android kann den HTTP-Verkehr kurzzeitig noch über ein anderes Netz
  routen; bei fehlendem AP wird **kein** erfolgreiches Pairing angezeigt.
- Nach `POST /api/v1/wifi` wird `202 connecting` ausdrücklich nur als
  *angenommener Auftrag* angezeigt. Die App fragt `GET /api/v1/wifi/status`
  wiederholt ab und zeigt Verbindungsaufbau, erfolgreiche Speicherung oder
  Fehlerdetails an. Der AP-Kanal kann sich dabei ändern und die Anfrage
  vorübergehend unterbrechen; ein Transportfehler ist **kein Passwortfehler**.
- `wifi_join_phase` ist `queued`, `connecting`, `failed`, `connected`, `idle`
  oder `unconfigured`. `wifi_join_error` ist bei Fehlern `auth_failed`,
  `ssid_not_found`, `timeout` oder `save_failed`. Bei `auth_failed` ist das
  WLAN-Passwort **eine wahrscheinliche** Ursache, aber auch Router-Sicherheit
  kann verantwortlich sein. Bei `timeout` ist die Ursache bewusst nicht sicher.
- `sta_ssid` enthält die **tatsächlich verbundene** SSID, `wifi_ssid` die
  dauerhaft gespeicherte SSID. Erst wenn beide zur gewählten SSID passen,
  wird die Verbindung als bestätigt behandelt.
- Der Setup-AP bleibt eingeschaltet, solange kein gespeichertes Heim-WLAN
  verbunden ist oder ein WLAN-Beitritt läuft. Die alte starre 10-Minuten-
  Abschaltung ohne Verbindung entfällt. Bei erfolgreich verbundenem Heimnetz
  gilt weiterhin die Zehn-Minuten-Frist, beginnend mit dem AP-Start bzw. dem
  letzten WLAN-Einrichtungsversuch. Die App kann das Fenster nach der
  Geräte-ID-Prüfung über `POST /api/v1/wifi/confirm` vorzeitig beenden.
- Dieser Bestätigungsaufruf akzeptiert nur Anfragen über das Heim-WLAN-
  Interface, nur für die richtige `device_id` und nur bei dauerhaft gespeicherter
  WLAN-Verbindung. Der AP wird **verzögert** abgeschaltet, nachdem die HTTP-
  Antwort gesendet wurde. Das Gerät wird auch bei nicht erreichbarer
  Bestätigung in der App gespeichert, die AP-Abschaltung bleibt dann beim
  automatischen Timeout.
- Der HTTP-Webserver über die Heimnetz-IP und die Motorsteuerung bleiben
  erhalten. Bereits vorhandene ReefSweep-Dreheinheiten werden über ihre
  individuelle Geräte-ID getrennt geführt; keine AP-IP wird dauerhaft
  gespeichert.

### Sicherheitshinweis für den Prototyp

Der Entwicklungs-AP ist weiterhin offen und WLAN-Passwörter werden im lokalen
HTTP-Formular unverschlüsselt übertragen. Wenn das Heim-WLAN nicht erreichbar
ist, bleibt der AP jetzt für die Wiederherstellung länger offen. Das ist
**nicht produktionsreif**. Vor Kundenfreigabe müssen AP-Passwort bzw. sicheres
Pairing, lokale Autorisierung und geschützte Übermittlung umgesetzt werden.

### Abnahme mit Hardware

1. Gerät neu: per Android-WLAN-Einstellungen mit `ReefSweep-*` verbinden,
   „Ohne Internet verbunden bleiben“ bestätigen, in App erkennen.
2. Absichtlich falsches WLAN-Passwort: `auth_failed`/`timeout` verständlich
   anzeigen; kein falscher Erfolg, AP bleibt verfügbar, Passwort korrigieren.
3. Nicht existierende 2,4-GHz-SSID: `ssid_not_found` oder eindeutiger Timeout.
4. Richtiges Passwort: Anzeige „verbunden und gespeichert“, tatsächliche
   SSID und Heimnetz-IP. Nach Heimnetzwechsel dieselbe ID auffinden.
5. App bestätigt nach erfolgreicher Übernahme: Setup-AP schließt, HTTP-
   Webserver über Heimnetzadresse bleibt erreichbar. Keine Motorbewegung
   während der Einrichtung auslösen.
6. Zweites Gerät: gleiche Einrichtung; beide IDs und Steuerungen bleiben
   getrennt. Routerwechsel, Kanalwechsel und Gerät-Neustart prüfen.
