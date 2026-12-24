# ReefSweep Flutter: OTA motor-off dialog and firmware-aligned demo

This update builds on `ReefSweep_OTA_GitHub_Update` and changes Flutter only.
It sets the Android app version to `0.1.4+5` (firmware stays `0.6.4-dev`).
The ESP8266 firmware and its OTA signature gate remain unchanged.

## Firmware update dialog

- Read `/api/v1/status` directly before uploading firmware.
- `STOPPED` with `armed=true` is **not** motor off.
- If motor is not fully off (`mode=STOPPED`, `armed=false`, `autostart=false`):
  show a non-dismissable confirmation dialog with **OK** / **Abbrechen**.
- **Abbrechen:** no motor command, no firmware download or transfer.
- **OK:** call the existing `POST /api/v1/action` with `cmd=off`, then poll
  `/api/v1/status` and wait for `save_pending=false`, `save_failed=false`.
- Confirm the device ID before and after the stop and immediately before OTA.
- If the motor restarts, save fails, the device changes or the OTA gate remains
  locked, do not upload. Explain any outstanding USB serial `ota` unlock.
- When already fully off, show the regular update confirmation instead.

## Demo simulation (firmware `0.6.4-dev`)

Derived from `lib/reef_core/src/reef_core/motion_planner.c`,
`lib/reef_app/src/reef_app/controller.c` and `src/platform/network.cpp`.

| Parameter | Demo | Firmware |
| --- | --- | --- |
| Initial mode | STOPPED / disarmed | STOPPED / disarmed |
| Initial swing | -90 to +90 degrees | -90 to +90 degrees |
| Initial zones | 1 | 1 |
| Initial zone speed | 12 degrees/sec | 12 degrees/sec |
| Acceleration | 40 degrees/sec2 | 40 degrees/sec2 |
| Endpoint dwell | 500 ms | 500 ms |
| Calibrated limits | -90 to +90 degrees | -90 to +90 degrees |
| Configurable zones | 1 to 6 | 1 to 6 |
| Configurable zone speed | 0.2 to 90 degrees/sec | 0.2 to 90 degrees/sec |
| Zone boundary pause | 0 to 120000 ms | 0 to 120000 ms |
| FEED_PAUSE | Holds, then resumes AUTO | Holds, then resumes AUTO |
| STOP | Retains servo armed / position | Retains PWM / position |
| OFF | Disarms, holds last commanded angle in UI | Releases PWM |
| MANUAL | Ramped movement within safety limits | Ramped movement within safety limits |
| Zone edits | Reject unsafe geometry, do not change on error | Same |

The demo is a **software approximation** of the controller's commanded
position, not a physical servo model. It does not emulate encoder measurements,
real motor faults, flash persistence, Wi-Fi, calibration or OTA signing.
It sends no network requests and cannot control a real motor.

The old `ReefArc` drawing remains untouched. Demo remains visible in the
home screen only if there are **no saved units**.

## Windows / Git Bash verification

From `C:/GIT_JB/ReefSweep` after applying the earlier OTA update:

```sh
cd /c/GIT_JB/ReefSweep
git apply --check ~/Downloads/ReefSweep_OTA_Motoroff_Demo_Update.patch
git apply ~/Downloads/ReefSweep_OTA_Motoroff_Demo_Update.patch
cd apps/reefsweep_flutter
flutter pub get
flutter analyze
flutter test
flutter build apk --debug
flutter devices
flutter install --debug -d AP2TVB5711000981
```

Do not apply the patch if `git apply --check` fails. Preserve local changes.
If OTA remains blocked by USB unlock / signing configuration, that is
intentional safety behavior; the motor-off confirmation alone does not grant
an OTA authorization.

No firmware flash or GitHub publication is required for this Flutter-only delta.

The factory default is a 180-degree sweep. Stored device configurations are preserved when updating firmware; a saved narrower range remains in force. Verify mechanical clearance before enabling AUTO at the newly expanded default endpoints.
