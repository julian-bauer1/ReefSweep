## ReefSweep v0.5.6 – kundenseitige Zonensteuerung

Ein aktiver automatischer Schwenk besteht **immer aus 1–6 Zonen**. Eine Zone
entspricht dem gesamten gewählten Winkelbereich und genau einer
Geschwindigkeit; zusätzliche Zonen teilen den Bereich ohne Lücken/Überlappung.

- `GET /api/v1/status`: `zone_count` und `zone_index` (zusätzlich ältere Namen
  `sector_count`, `sector_index` vorübergehend vorhanden).
- `GET /api/v1/profiles`: `zones: { count, boundaries[], speeds[], pauses[] }`.
- `POST /api/v1/zones`: komplette Winkel-/Zonenänderung **atomar** auch im
  `AUTO`-Betrieb, mit Formularfeldern `count`, `left`, `right`, `speed`,
  `accel`, `dwell`, `speed1..speedN`, `boundary1..boundary(N−1)`,
  `pause1..pause(N−1)`.
- `POST /api/v1/save`: speichert die bereits wirksame Konfiguration verzögert;
  die Bewegung wird dafür nicht eigens angehalten.

`/geometry` und `/sectors` sind nur Alt-Aliase und nicht Teil des neuen
Kundenvertrags. Der im Bogen gezeigte ±90°-Darstellungsbereich vergrößert
**nicht** die aktuellen kalibrierten Servo-Grenzen (derzeit höchstens ±45°).
Details unter `ZONEN_V056.md`.

---

# ReefSweep Local REST API v1

Base URL (home LAN): `http://reefsweep-xxxxxx.local/api/v1/`.
Setup AP during the first 10 minutes after EVERY reboot: `http://192.168.4.1/api/v1/`.

All web and REST API routes are accessible **without a login** in this
prototype build. Initial setup AP `ReefSweep-xxxxxx` is open (no Wi-Fi key).
The transport is unencrypted HTTP: do not expose to the internet, and use only
in a private trusted environment. The `/firmware` route is disabled while the
open setup AP is active; on home Wi-Fi it remains intentionally unauthenticated
until a later signed/physically gated update design is implemented.

## Endpoints

| Method | Path | Parameters | Function |
|---|---|---|---|
| GET | `/status` | none | JSON status, config, commanded position, network |
| POST | `/action` | `cmd=arm` | Attach servo PWM at center (can cause immediate physical motion) |
| POST | `/action` | `cmd=start` | Start sweep from last commanded position |
| POST | `/action` | `cmd=stop` | Stop at current position, PWM remains attached |
| POST | `/action` | `cmd=off` | Detach PWM; no position holding |
| POST | `/action` | `cmd=manual&angle=-10` | Move to absolute target with velocity/acceleration limits |
| POST | `/action` | `cmd=feed&seconds=300` | Pause sweep, then auto-resume (pump NOT controlled) |
| POST | `/config` | `left=-10&right=10&speed=12&accel=40&dwell=500` | Validate and atomically apply during AUTO/FEED/MANUAL/STOPPED (not CALIBRATION); position must stay inside new range |
| POST | `/save` | empty | Explicitly persist motion config in emulated EEPROM |
| POST | `/wifi` | `ssid=...&password=...` | Save WLAN settings and join STA while retaining the setup AP; only while stopped |
| POST | `/wifi/reset` | empty | Delete WLAN settings and reboot to AP setup |
| POST | `/firmware` | multipart field `firmware` (`reefsweep-d1-mini-*.bin`) | Prototype firmware-only OTA; home WLAN, setup AP OFF and **servo OFF** required; reboots on success |

All standard POST calls use `application/x-www-form-urlencoded`; the firmware
upload endpoint requires `multipart/form-data` instead.
Returns `{ "ok": true }` on success or `{ "ok": false, "error": "..." }`
with HTTP 400/409/422/500 on error. No CORS support; web clients must originate
from same host or use a native HTTP client.

## Example via Git Bash curl

```bash
curl 'http://reefsweep-xxxxxx.local/api/v1/status'

curl -X POST -d 'cmd=manual&angle=10' \
  'http://reefsweep-xxxxxx.local/api/v1/action'
```

No access credentials are required. This means anyone with network access can
also issue motion commands. Do not expose this prototype to the internet.

## Status example

```json
{
  "ok": true,
  "api_version": 1,
  "firmware": "0.5.6-zones",
  "armed": true,
  "mode": "AUTO",
  "motion_state": "MOVING_RIGHT",
  "position_deg": 7.5,
  "position_measured": false,
  "manual_target_deg": 0.0,
  "velocity_deg_s": 12.0,
  "pulse_us": 1542,
  "feed_remaining_ms": 0,
  "uptime_ms": 132410,
  "free_heap": 42000,
  "network_mode": "AP+STA",
  "ip": "192.168.178.80",
  "sta_connected": true,
  "sta_ip": "192.168.178.80",
  "ap_active": true,
  "ap_ip": "192.168.4.1",
  "ap_remaining_ms": 466000,
  "ap_window_ms": 600000,
  "connection_state": "connected",
  "hostname": "reefsweep-abcdef",
  "wifi_ssid": "Aquarium",
  "config": {
    "left_deg": -10,
    "right_deg": 10,
    "speed_deg_s": 12,
    "accel_deg_s2": 40,
    "dwell_ms": 500
  }
}
```

All values in this example are illustrative. `position_deg` is the last
**commanded** position, NOT a measured mechanical position.

## Provisioning and OTA integration notes

`GET /status` exposes `sta_connected`, `sta_ip`, `ap_active`, `ap_ip` and
`connection_state` (`not_configured`, `queued`, `connecting`, `connected`,
`ssid_not_found`, `auth_failed`, `timeout`) and `ap_remaining_ms`. API clients should
NOT infer the home LAN IP from `ip` while the setup AP is active. The web UI
shows a link and warns that the client must first join the home LAN.

`POST /firmware` accepts firmware bytes for the **ESP8266 D1 mini only** in this
prototype. It intentionally rejects a mere STOP state while the servo is still
powered (user must `off`). The response is JSON and then device restarts.
DO NOT expose the HTTP endpoint to WAN; update signature validation and secure
credential handling remain future milestones. A filename match alone cannot
prove that a file is a legitimate ReefSweep image.

## v0.5.3: Webseiten und WLAN-Scan

- `GET /`: Kundenansicht (HTML aus Flash)
- `GET /debug`: Service & Debug (gleiches HTML aus Flash; Browser selektiert Bereich)
- `GET /api/v1/wifi/scan`: `networks[]` enthält eindeutige Kombinationen
  `ssid` / `open` mit `rssi` als bestem Empfangswert und `aps` als Anzahl
  zusammengefasster Mesh-APs.
- Motorfreigabe ist weiterhin durch `POST /api/v1/action cmd=start|manual`
  eingebaut. `POST /api/v1/favorite cmd=goto` und `POST /api/v1/calibration
  cmd=begin` geben den Servo bei Bedarf auch automatisch frei.
- `cmd=stop` hält PWM, `cmd=off` trennt PWM.

## v0.5.4: Live-Tuning

`POST /config` ist im Pendelbetrieb (`mode=AUTO`) ohne vorheriges Stoppen
moeglich. Der Request ist vollstaendig atomar: Alle Werte werden gemeinsam
validiert, danach in einem Schritt aktiviert. Bei HTTP 422 bleibt der alte
Bereich samt Bewegung aktiv. Kalibrierte `safety_min_deg`/`safety_max_deg`
koennen nicht ueber `/config` geaendert werden. Bei Verkleinerung muss der
aktuelle kommandierte Winkel zwischen `left` und `right` liegen.

Beispiel zum sofortigen Verlangsamen und Anpassen des Schwenkbereichs:

```bash
curl -X POST -d 'left=-20&right=20&speed=5&accel=40&dwell=500' \
  'http://reefsweep-xxxxxx.local/api/v1/config'
curl -X POST 'http://reefsweep-xxxxxx.local/api/v1/save'
```

`POST /sectors` unterstuetzt jetzt ebenso Live-Updates von Sektorgrenzen und
Geschwindigkeiten; nur waehrend einer Kalibrierung gesperrt.
Bei aktivem Sektorprofil gelten **dessen** Geschwindigkeiten; `speed`
allein steuert dann nicht das aktive Sektortempo.

`POST /save` stoppt oder pausiert den Motor nicht. Die Firmware vormerkt
EEPROM-Commit bevorzugt fuer eine Verweilphase, spaetestens nach 15 Sekunden.
Die API meldet `save_pending` und `save_failed` in `GET /status`.
Bei dem ESP8266 kann ein Flash-Commit kurzfristig Timing/PWM beeintraechtigen,
was vor Einsatz am Aquarium auf Hardware geprueft werden muss.
