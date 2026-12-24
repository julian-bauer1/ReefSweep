# ReefSweep Android/iOS App – implementation plan (development snapshot)

## Decision

Native Flutter widgets, shared Dart client and API model; no WebView, no HTML
wrapper. Android first; iOS later shares UI/core. Local LAN only, no cloud
account or tracking. The firmware remains fully autonomous if the app is closed.

## Implemented now in apps/reefsweep_flutter

- Native material home list with automatically discovered ReefSweep units
- DNS-SD/Bonjour `_reefsweep._tcp`, stable device IDs via `/api/v1/device`
- Multi-device discovery by stable device ID, manual IP as fallback only
- Guided AP onboarding: select new unit's AP in system Wi-Fi settings, choose
  home SSID/password within the app, verify the same ID after mDNS re-discovery
- Automatic recovery of DHCP IP changes; preexisting AP-IP entries migrated
- New credentials staged in firmware and saved only after successful join
- Online/offline, requested position, running mode and active zone
- Native 180-degree arc, 1–6 zone editor, server-side validation
- Play/pause, motor off, feeding pause, manual position
- Explicit, separately labeled demo mode for testers without a motor
- API unit tests and model/zone-validation tests (need Flutter SDK to run)

## App milestones (estimated engineering hours, exclusive of calendar waiting)

| Stage | Work | Estimate |
|---|---|---:|
| A0 | Firmware endpoint + stable device identity + host tests | 4–8 |
| A1 | Native Flutter app, discovery, list, device pages | 20–35 |
| A2 | Zones, manual control, UX/error handling, multi-device HIL | 15–25 |
| A3 | Service calibration, API capability-driven UI, app-accessible secure OTA | 15–30 |
| A4 | Security/pairing, Android permissions, accessibility, privacy compliance | 12–25 |
| A5 | Android signed builds, Play metadata, screenshots, closed testing, submission | 12–25 |

These are estimates, not an assertion that every feature has passed hardware QA.
Release to Play Store needs a developer account and Google production eligibility.
New personal accounts typically need 12 continuous opted-in closed testers for
14 consecutive days and a subsequent production access review.

## The implementation still needs

- Run `flutter create .`, `flutter pub get`, `flutter analyze`, `flutter test`
- Verify Android permissions/NSD on multiple physical Android versions
- Verify app's 2-second status polling with real Wemos and Wi-Fi transitions
- Hardware-verify AP WLAN setup and second-unit provisioning; implement technical movement calibration UI and safe OTA flow
- Design local authorization/pairing; current prototype HTTP is not suitable for
  the production app; avoid cloud credentials and private GitHub tokens on device
- Implement automatic reconnect after Android Wi-Fi/network changes; test mesh
- Prepare store-compliant support contact, privacy policy and screenshots
- Invite >=12 real volunteer testers for the Play closed testing program
- iOS requires macOS+Xcode, local network permission, paid Apple membership
  (currently $99/year) for standard distribution; Flutter UI remains reusable

## What the user needs to prepare

1. Install Flutter stable, Android Studio/Android SDK + command line tools;
   Android phone with developer mode and USB debugging.
2. Run `flutter doctor -v` and send output (sanitized for user paths if desired).
3. Confirm device build `flutter run` and capture NSD behavior with real ReefSweep.
4. For public store publication later: create personal Play Console account,
   choose publisher identity, prepare support email/site and privacy policy,
   recruit volunteer testers (no fee to testers).
5. No Play Console account is required for local APK development/testing.

## Privacy/legal risk before public distribution

The app's intended behavior stores IP/alias locally and discovers peers on LAN,
without analytics or third-party cloud. Nevertheless Play Console requires data
safety disclosures and a public privacy policy. Assess which information is
actually processed, whether support/contact data are collected, IP/device IDs,
error logging and retention. App developer identity/contact details may be made
publicly visible by store rules. Legal counsel is not automatically mandatory,
but a qualified privacy/legal review is sensible before commercial distribution
or collecting telemetry, analytics, user accounts or sensitive data.

## Git / release

No push performed. Firmware app endpoint and Flutter source in a single monorepo.
The current files are development sources; Android/iOS native scaffold must be
created with `flutter create` on a machine with the Flutter SDK.
