# Shared zone plan API - 026

Firmware 0.9.0-dev; API major 1, minor 4; profile persistence schema 3.
This contract supersedes independent geometry/symbol writes from 025.

## Ownership and invariant

`ReefProfileSet.zone_plan` is canonical: `left_deg`, `right_deg`, `count`,
`boundary_deg[5]`, `icon_ids[6]`. No per-profile/private-plan switch exists.
All four profile structs carry validated projections of the canonical geometry
and zone identity for the existing controller and wire representation. These
fields MUST match the plan; they are not independently writable.
Speeds, boundary pauses, active mask, acceleration, endpoint dwell, name and
profile icon remain per profile. Calibration is always device-wide.

## GET /api/v1/profiles and GET /api/v1/zone-plan

Both routes return the same atomic snapshot (exactly four profile slots):
`shared_zone_plan:true`, `plan_revision` (nonzero uint32), `review_mask` (bits 0..3),
`zone_plan`, `profiles`, `schedule`, selection/runtime/clock/persistence metadata.
`zone_plan` contains `left_deg,right_deg,count,boundaries,zone_icon_ids`.
`boundaries` contains count-1 numbers; `zone_icon_ids` always six IDs 0..7.
Each profile includes `review_required`. Configured profiles retain the old
full motion/zones projection, with six symbol IDs; empty slots can omit motion.

`revision` is the existing runtime/live change token, NOT `plan_revision`.
Changing a name or speed does not increment `plan_revision`. Changing the shared
plan increments it (wrap from UINT32_MAX to 1). JSON angles are formatted to
three decimals; a profile round-trip accepts only the 0.00051 degree rounding
envelope, then restores the exact canonical geometry before committing.

## POST /api/v1/zone-plan

URL-encoded form, mandatory:

```
plan_revision=1&confirmed=1&left=-60&right=60&count=4
&boundary1=-30&boundary2=0&boundary3=30
&zone_icon1=6&zone_icon2=0&zone_icon3=7&zone_icon4=4&zone_icon5=0&zone_icon6=0
```

No speed or active mask is accepted as a shared-plan setting. All active fields
are validated before any mutation. Existing numbered speeds/pauses/masks are
retained, newly appended zones start inactive with 12 deg/s and new pauses 0 ms.
Removing the last active zone of any configured profile rejects the entire write.
Mechanical limits are read from the device, never from the client.

202 = accepted in RAM, persistence pending; 400 = missing/malformed field or icon;
409 = calibration lock or stale revision; 422 = invalid geometry or invalidated
profile activation. A rejection changes neither RAM configuration nor EEPROM.
No write implicitly starts a disarmed motor. Existing manual/feed/calibration
mode guards and controlled profile transitions apply.

## POST /api/v1/profiles

Existing per-profile form is retained. New clients always include `plan_revision`.
Name, profile icon, per-zone speeds/pauses, acceleration, dwell and active_mask are
editable. Full projected `left,right,count,boundaryN,zone_iconN` values are still
sent for backward-readable snapshots, but differences from the canonical plan
are rejected (409). Missing revision is accepted only on non-review legacy
requests with matching geometry; new clients must not rely on that exception.
Legacy scalar `speed` is not authoritative; each `speedN` is used.

For a migration-blocked profile, a save requires BOTH the current `plan_revision`
and `review_confirmed=1`. Only that explicit profile save clears its review bit.
Manual selection rejects a review-blocked profile. Enabled schedules may not
reference blocked profiles; disabled schedule drafts keep all time windows.

## Legacy mutators and calibration

`POST /zones` cannot change geometry anymore. It can tune speeds/pauses only with
the same shape when the legacy full-mask/manual-schedule guards permit it.
The new clients use the profile endpoint. Serial `range` and scalar `speed`
commands are rejected with guidance. Calibration remains a separate device action.
If new safety limits contain the plan, preserve it; otherwise use the calibrated
active sweep as one new shared plan and require review on other configured profiles.

## Persistence/migration

M6 record remains at 0; profiles at 512, schema 3. Exact V1 (608 bytes) and V2
(640 bytes) layouts/CRC are checked during boot. The saved selected profile is
the reference plan, other differing layouts/icons become blocked review drafts.
Selected/reference profile is never blocked by migration. Schedule/autostart are
disabled on divergent migration; entries remain. The original legacy bank is
backed up at 1408 within the same 2048-byte EEPROM emulation region before commit.
This is NOT a separate physical bank or power-loss-safe rollback system.

Storage acceptance and durable success remain distinct: clients observe
`save_pending` / `save_failed`. A failed confirmation read must never be shown
as successful durable storage. No extra polling was added for the shared plan.

## Tests

Real production handlers are compiled into native tests and the offline Chromium
bridge. Only transport/motor/EEPROM are simulated. Actual ESP cross-build, real
network/motor behavior and Flutter target execution require the separate build
and hardware gates listed in `TEST_REPORT_GEMEINSAME_ZONEN_026.md`.
