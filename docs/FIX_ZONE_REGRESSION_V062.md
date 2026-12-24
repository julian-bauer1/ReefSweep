# M6 hotfix 0.6.2-dev – zone JSON and movement diagnostics

## Cause

The `GET /api/v1/zones` response from 0.6.1-dev closed only the nested
`zones` object: the root JSON brace was missing (`]}` instead of `]}}`).
It therefore produced invalid JSON even when the configured single zone was
valid. The browser could not load the configuration, so the colored arc did not
render. The old JS tests mocked valid responses instead of parsing the real
firmware serializer. The error is independent from the stored zone values.

Manual movement uses a separate motion ramp. The sweep planner is deliberately
stopped while in `MANUAL`, so reporting the planner's `STOPPED` state as the
active movement state was misleading. The status response now reports
`MOVING_TO_TARGET` / `HOLDING_TARGET` during manual/calibration operation.

## Fixes

- One C11 `reef_zones_status_json()` serializer used by ESP8266 HTTP GET and
  directly exercised by native tests (1 and 6 zones). JSON parser confirms
  both nested objects are closed and the returned arrays are valid.
- Invalid/missing zones disable the zone Apply/Save buttons. The user still
  sees the current commanded position on the full grey arc; no imaginary
  zones are displayed. HTTP read retries after 4 seconds.
- Motor control default -> start -> pause -> manual -> auto -> manual is tested
  with a fake motor callback and a real 20 ms controller service loop.
- `motion_state` is now coherent with `mode=MANUAL`.
- Storage layout, EEPROM schema, WPA/open setup policy, network credentials,
  API route names, and reconstructed historical commits are unchanged.

## On-device acceptance (not performed by host tests)

1. Build and flash using `bash scripts/pio.sh run -e d1_mini` and
   `bash scripts/pio.sh run -e d1_mini -t upload`.
2. With the servo horn removed, open `http://<device-ip>/api/v1/zones`.
   It must return a parseable JSON object with `ok:true` and `zones.count:1`
   on fresh configuration. The customer page must show a colored default zone.
3. Observe the diagnostics on the Debug page: `Motor AUS`, `STOPPED` on boot
   (unless auto-resume was enabled). Press Play; `mode` must become `AUTO`,
   with changing `position_deg` and changing PWM microseconds.
4. Press Pause; commanded angle must stop changing, with PWM still attached.
5. Use manual control to send +20 degrees **from a different position**.
   Mode must become `MANUAL`; `motion_state` must show `MOVING_TO_TARGET`,
   then `HOLDING_TARGET` once arrived. `position_deg` should follow the arc
   marker. If the position reaches the target but the servo doesn't rotate,
   check the independent servo power, shared GND, and GPIO14/D5 signal.
6. Press Play from MANUAL; AUTO must resume with a valid trajectory.
7. Reboot once and verify Wi-Fi credentials and zone settings are retained.

Current servo has no feedback sensor: its reported position is a software
command, not evidence of physical motion. Do not use ±90 degrees with a mounted
load until the true servo range and mechanical clearance are verified.
