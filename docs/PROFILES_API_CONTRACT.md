> Seit 026 gilt [SHARED_ZONES_API_026.md](SHARED_ZONES_API_026.md).
> Dieser darunterliegende Vertrag dokumentiert die Version 025; individuelle
> Profilgrenzen und Zonensymbole sind in 026 nicht mehr schreibbar.

# Profiles / schedule API contract (firmware 0.8.1-dev, api_minor 3)

IDs are **1..4**. A zero `pending_profile` means no pending change; active_profile
and selected_profile are 1..4. `revision` is an unsigned runtime change token.

GET `/api/v1/profiles`:
```json
{"ok":true,"profiles":[{"id":1,"configured":true,"name":"Profil 1","motion":{"left_deg":-90,"right_deg":90,"speed_deg_s":12,"accel_deg_s2":40,"dwell_ms":500},"zones":{"count":1,"boundaries":[],"speeds":[12],"pauses":[]},"active_mask":1}],"active_profile":1,"selected_profile":1,"pending_profile":0,"revision":1,"time_valid":false,"local_minute":-1,"timezone":"Europe/Berlin","safety_min_deg":-90,"safety_max_deg":90,"save_pending":false,"save_failed":false,"schedule":{"enabled":false,"entries":[]}}
```
Always four slots; unconfigured slots contain at least `id,configured,name` (clients
must tolerate full default motion/zones there too). Configured slots contain all
fields. Arrays may have exactly their used lengths; do not assume padded arrays.

POST `/api/v1/profiles` form, atomic one-profile replacement:
`id,configured,name,left,right,accel,dwell,count,active_mask`, plus
`speed1..speedN`, `boundary1..boundary(N-1)`, `pause1..pause(N-1)`.
`configured` is `1` or `0`; configured=0 requires only id and configured, rejects
removal of selected/active/scheduled profiles. Profiles are not enabled by save.
Names: nonblank UTF-8, at most 32 bytes, no ASCII control bytes. Zone
speeds 0.2..90 deg/s; accel 1..1000 deg/s²; dwell and pauses integer 0..120000 ms.
Count 1..6; each zone >=1 degree; span within current calibrated global limits.
`active_mask` bit0=zone1; nonzero and exactly one contiguous block, no extra bits.
All profile motion is bounded by global calibration; profiles do not alter it.

POST `/api/v1/profiles/select`: `id` (1..4, configured). Disables schedule and
sets selected profile. Never arms/starts motor; changes pending until applicable.

GET `/api/v1/schedule`: same runtime fields as GET /profiles, excluding profiles,
plus top-level `enabled,entries` (the nested schedule is omitted).

POST `/api/v1/schedule`: `enabled=0|1,count=0..8`, plus zero-based
`start0,end0,profile0` etc. Start/end integer minute of day 0..1439. Each window
is start-inclusive/end-exclusive; end<start crosses midnight. Equal endpoints
mean 24 hours and are accepted only as the sole entry. Each referenced profile
must be configured. Overlap is always rejected. Enabled schedules require full
1440-minute coverage and >=1 entry. Disabled drafts may have gaps or be empty.
Clock does not need to be synchronized to save/enable: until valid, selected
fallback profile continues and no wall-clock guess is used.

Writes return 202 `{"ok":true,"pending":true}` after RAM validation/commit and
request deferred EEPROM save; poll `save_pending,save_failed` before power loss.
No request to `/save` is required for profile/schedule routes.

GET `/api/v1/live` retains `position_deg` and adds `active_profile` and
`profile_revision`. Revision changes on effective motion/profile changes;
clients refresh status+zones on token change, not every live tick.
Device capabilities: `profiles:true,schedule:true,profiles_max:4,schedule_max:8`.

Hardware has one angular axis, so active zones must be adjacent. Switching into
a disjoint span requires a bounded transit from the current position; automatic
oscillation then remains inside the selected active block. No commanded-angle
jump, implicit arm, or interruption of manual/feed/calibration modes. A change
while those modes are active is pending and takes effect when AUTO resumes.
Timezone is Europe/Berlin, including automatic CET/CEST; clock keeps running when
Wi-Fi disappears after synchronization. After power loss wait for valid NTP.

## Atomic active-zone geometry (additive API minor 3)

GET `/api/v1/zones` also includes `config` with `left_deg,right_deg,speed_deg_s,
accel_deg_s2,dwell_ms`. These are serialized together with the zone arrays from
one controller snapshot. Clients must prefer this range over an earlier
`/status.config`; otherwise a schedule change between the two requests could
mix the previous profile's range with the new profile's boundaries. Older
firmware without this field may still use the previous status-based fallback.

Runtime `profile_revision` also changes on pending-profile, clock-validity,
controller-mode and armed-state edges. Stable minute progression does not change
it. Failed refreshes must not consume the notification token: retry status and
zone retrieval with backoff until the new snapshot was received successfully.

## Release 025: individual zone speeds and appearance

Each zone speed is authoritative, including a single-zone profile. There is no
independent global profile speed. The old POST field `speed` is optional and
ignored by this endpoint. The legacy JSON `motion.speed_deg_s` field is derived
from zone 1; the effective planner scalar is derived from the first active zone.
Clients still send a derived `speed` for compatibility with earlier firmware.

Every slot returned by GET `/profiles` adds `icon_id` and `zone_icon_ids` (exactly
six integers, also preserving icons for currently unused zone slots). POST accepts
optional `icon_id` and `zone_icon1` through `zone_icon6`. Missing appearance fields
preserve the existing values, so older apps do not erase new metadata. Supplied
values must be integers 0..7; otherwise the entire request is rejected atomically.

Stable IDs: 0 Wellen, 1 Sonne, 2 Mond, 3 Blatt, 4 Tropfen, 5 Strömung, 6 Fisch,
7 Stern. These are display metadata only, not motor modes or time-of-day rules.
New/migrated profiles default to neutral waves. Profile color remains assigned
to its slot for schedule identification; a symbol is independently selectable.

The Flutter client recognizes symbol support from the returned fields. With
older firmware it keeps zone editing available but disables symbol controls
and shows an update hint. The demo supports symbols without device access.

Persistence: the separate profile bank advances from version 1 (608 bytes)
to version 2 (640 bytes). The unchanged M6 device record and profile-bank offset
512 remain intact. A valid v1 bank is migrated field-by-field; no old global
speed overwrites zone speeds. CRC validation and the existing deferred-save
contract remain in force. Downgrading to pre-025 firmware is not supported for
the v2 profile bank: older firmware can reset the profiles/time schedule.
