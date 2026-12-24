# 029 - Flutter verification fixes

Firmware remains `0.9.2-dev`; Flutter is `0.2.8+18`.

This revision fixes the analyzer/test issues found by the real Windows Flutter run after 028. It does not change the stepper firmware or the 90..360 degree travel implementation.

Key corrections:

- removed two unused UI imports and fixed the remaining flow-control lint;
- removed the obsolete profile-level `speed` argument from the screenshot helper;
- aligned extended-travel tests with the 028 model (`270 deg = -135..+135`, max total travel 360 deg);
- isolated preference storage behind a tiny interface so tests use an in-memory store while production continues to use `SharedPreferencesAsync`;
- added stable keys for profile-card taps and pending save confirmation.

Run locally:

```bash
cd /c/GIT_JB/ReefSweep/apps/reefsweep_flutter
flutter pub get
flutter analyze
flutter test
flutter build apk --debug
```

No ESP8266 reflash is required when upgrading from 028 to 029.
