# WLAN und IP finden – ReefSweep v0.5.1

**Regel:** Bei jedem Neustart ist das WLAN `ReefSweep-xxxxxx` für 10 Minuten
aktiv. Die Zeit läuft ab dem Start des AP, unabhängig von einer bereits
bestehenden oder später eingerichteten Heim-WLAN-Verbindung.

1. Smartphone mit `ReefSweep-xxxxxx` verbinden, auch wenn Android
   „Keine Internetverbindung“ anzeigt. Gegebenenfalls mobile Daten
   vorübergehend ausschalten und „Trotzdem verbunden bleiben“ bestätigen.
2. `http://192.168.4.1/` im Browser öffnen.
3. Im Netzwerkteil: **Restzeit bis zur Abschaltung** des Einrichtungs-AP.
4. Optional Heim-WLAN auswählen, Passwort eingeben und auf „WLAN verbinden“
   klicken. Der HTTP-Antwort folgt nach 1,8 Sekunden der Verbindungsversuch.
5. ESP8266-AP und Fritzbox benutzen bei AP+STA denselben Funkkanal. Android
   muss eventuell erneut mit `ReefSweep-xxxxxx` verbunden werden. Einen
   Verbindungsfehler nicht sofort als falsches Passwort interpretieren.
6. Nach erfolgreicher Verbindung zeigt der Webserver die Fritzbox-DHCP-IP
   als **anklickbaren Link** und `http://reefsweep-xxxxxx.local/` an.
   Vor dem Klicken auf den Heimnetz-Link das Smartphone ins Heimnetz wechseln.
7. Nach **10 Minuten seit dem letzten Neustart** schaltet der AP auch ohne
   Fritzbox-Verbindung ab. Die Motorsteuerung läuft unabhängig davon.
8. Für erneut 10 Minuten lokales Einrichtungs-WLAN: ReefSweep neu starten.
   Kein Verlust der gespeicherten Konfiguration.

**Ohne Heim-WLAN:** Die ersten zehn Minuten kannst du das Gerät direkt
unter `192.168.4.1` konfigurieren und bedienen. Danach ist die Webseite
bis zum nächsten Neustart nicht erreichbar. Das ist die bewusst gewählte
Zeitbegrenzung und kein Defekt.

**OTA:** Web-Upload ist wegen des offenen AP nur *nach* dessen Ablauf und
nur über eine vorhandene Heimnetzverbindung zulässig. Kein signiertes OTA.

**API:** `GET /api/v1/status` meldet `ap_active`, `ap_remaining_ms`,
`ap_window_ms`, `sta_connected`, `sta_ip`, `connection_state` und
`wifi_status_code`. Der Konsolenbefehl `net` gibt Status, Fritzbox-IP
und Sekunden bis zur AP-Abschaltung aus.

**Sicherheit:** Der aktuelle AP ist passwortlos; der Prototyp-Webserver
hat keine Anmeldung. WLAN-Zugangsdaten werden über HTTP übertragen. Nur
in einer kontrollierten Testumgebung nutzen und niemals ins Internet öffnen.
