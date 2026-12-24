# ReefSweep HTTP API – canonical v1, internal prerelease

All routes under `/api/v1`, no password in this development-only build,
served from local device. Transport is **HTTP, not TLS**. No backward
compatibility with older prototype API routes is provided.

| Route | Method | Semantics |
|---|---|---|
| `/device` | GET | Stable device ID, name, `api_version:1`, `api_minor:3`, firmware, board and motor capabilities (including `live_position`, `profiles`, `schedule`) |
| `/live` | GET | Commanded angle `position_deg` plus `active_profile` and `profile_revision`; compact RAM-only response, at most 4 Hz on the visible overview. No measured position feedback |
| `/profiles` | GET / POST | Four complete rotation profiles, global calibrated limits, active/selected/pending profile and schedule snapshot; atomic edit of one explicit profile |
| `/profiles/select` | POST | Select profile `id` 1..4, disable schedule; never arm/start the motor |
| `/schedule` | GET / POST | Daily local-time schedule, max. eight windows, overnight support, complete nonoverlapping 24-hour coverage when enabled |
| `/status` | GET | Modes, commanded angle, optional measured feedback, motor capabilities, Wi-Fi, save state, time |
| `/zones` | GET | Current calibrated envelope, zone count, boundaries, speeds, pauses |
| `/zones` | POST | Atomic live update of left/right and all zone speeds/boundaries/pauses |
| `/action` | POST | `cmd=start/stop/off/manual/feed`; manual needs `angle`, feed `seconds` |
| `/config` | POST | Live technical parameters: `accel`, `dwell` |
| `/save` | POST | Schedule persistence, may be deferred for up to 15 s |
| `/calibration` | POST | `cmd=begin/jog/center/left/right/finish/abort` |
| `/boot` | POST | `auto=0/1` controls auto resume |
| `/wifi/scan` | GET | Unique SSIDs + AP count; async scans and throttle (`?refresh=1`) |
| `/wifi/status` | GET | Commissioning: ID, `via_ap`, AP-Status, `wifi_join_phase`, `wifi_join_error`, gespeicherte `wifi_ssid` und tatsächliche `sta_ssid` |
| `/wifi/confirm` | POST | Parameter `device_id`; nur über STA nach dauerhaft erfolgreichem WLAN-Beitritt; bestätigt Einrichtung und schließt Setup-AP verzögert |
| `/wifi` | POST | `ssid`, `password`; delayed STA join; credentials persist **only after a successful join**, old credentials retained on failure |
| `/wifi/reset` | POST | Stop required; resets WLAN and restarts |
| `/firmware/info` | GET | Board, firmware, OTA signing-key status, readiness, block reason, free OTA bytes and unlock window |
| `/firmware` | POST | Multipart `reefsweep-d1-mini-v*-signed.bin`; serial `ota` unlock, AP closed, STA joined, motor off, RSA/SHA256 signature verified on device |

POST `/zones`: `left`, `right`, `count` (1..6), `speed1`..`speedN`,
`boundary1`..`boundary(N-1)`, `pause1`..`pause(N-1)`.
No second/global speed parameter for this legacy route. The first zone speed is the planner's
baseline. Current position must remain within the new live limits.
Legacy geometry edits are rejected while scheduling or a pending profile change
is active, or when the active profile has inactive zones. Edit that explicit
profile instead; its complete geometry is retained.

**Profile/schedule field-level contract:** [PROFILES_API_CONTRACT.md](PROFILES_API_CONTRACT.md).
These POST routes request persistence themselves; they do not require `/save`.
Their 202 response means accepted in RAM. Observe `save_pending` and `save_failed`
to distinguish confirmed Flash storage from a pending or failed write.

The firmware rejects nonfinite numbers, unordered or overlapping zones,
spans under 1 degree, speeds outside 0.2..90 deg/s, and delays outside
0..120000 ms. The browser pre-validates, but the controller is authoritative.

**Polling contract (v0.8.0-dev):** Flutter and web customer pages use `GET /live` at up to 4 Hz only when visible; at most one live request per page. A changed `profile_revision` triggers a bounded snapshot refresh so automatic profile changes cannot leave old zone geometry on screen. `/status`, `/device`, `/zones` and `/service` are not periodically refreshed. Profiles and schedules load on opening or user action; bounded save-status checks run only after a write. The original performance design is recorded in [PERFORMANCE_AND_POLLING_022.md](PERFORMANCE_AND_POLLING_022.md); its former position-only payload size is historical.

The status `position_deg` is a **commanded** angle. `position_measured`
and `motor_feedback_available` indicate whether real physical feedback
exists; the current servo does **not** support it. `motor_kind` identifies
the motor type, `motor_referenced` and `motor_fault` are future stepper fields.

Errors are JSON `{"ok":false,"error":"..."}` with 4xx/5xx status.
No HTTP auth challenge is used in this prototype. OTA requires physical USB serial authorization (`off`, `ota`) for five minutes and one upload.

See [APP_ONBOARDING.md](APP_ONBOARDING.md) for multi-unit identity verification, fallback, and security limits.

See [OTA_UPDATES.md](OTA_UPDATES.md) for signed release format and bootstrap.
