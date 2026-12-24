# ReefSweep Android: first build / Flutter 3.47

## Current status (2026-10-27)

- Windows user tested Flutter 3.47.8 and Dart 3.13.7.
- `flutter analyze`: **No issues found**.
- `flutter test`: **7 tests passed**.
- `flutter build apk --debug`: blocked before Gradle starts:
  `Flutter failed to read file at .../android/app/build.gradle`.
- User-provided `ReefSweep.zip` contains no `android/` scaffold and no
  `.metadata`, although the user previously ran `flutter create` on Windows.
  The ZIP alone cannot establish which files are currently present in the
  user's local Android project. Flutter 3.47.8 explicitly supports both
  `build.gradle` and `build.gradle.kts`; its fallback to `build.gradle`
  indicates that neither file was found at that point in the build.
  The cause of the local disappearance remains unverified.

## Recommended recovery (Git Bash, Windows)

From the project root:

```bash
cd /c/GIT_JB/ReefSweep/apps/reefsweep_flutter
python scripts/repair_android.py
```

If it reports issues **or the build still attempts to read a missing
`build.gradle`**, regenerate the native Android scaffold safely:

```bash
python scripts/repair_android.py --repair
flutter clean
flutter pub get
flutter analyze
flutter test
flutter build apk --debug
```

The repair script uses **the Flutter SDK installed on that computer** to
create a fresh Android template in an isolated temporary directory, checks
`build.gradle` **or** `build.gradle.kts`, backs up an existing `android/`
under `.android_backups/`, replaces only the Android host-project files,
restores the required LAN permissions by running `configure_platforms.py`,
and updates the Flutter `.metadata`. It does not alter the Dart app or
ReefSweep firmware. Backups are excluded from Git.

Do **not** create an empty `build.gradle` next to `build.gradle.kts`:
Gradle may prefer the former and ignore the latter.

If the build still fails after a clean regeneration, collect:

```bash
ls -la android/app/
ls -la android/
flutter --version
flutter build apk --debug -v > flutter-build-log.txt 2>&1
```

Share `flutter-build-log.txt` after removing any local paths/usernames or
secrets you do not want to disclose. Do not repeat regeneration without
inspecting the new failure.

## Version control

After the generated Android host project builds, add the **source** Android
folder and Flutter `.metadata` to the repository. The machine-specific
`android/local.properties` and build caches stay ignored.

```bash
cd /c/GIT_JB/ReefSweep
git add apps/reefsweep_flutter/android apps/reefsweep_flutter/.metadata
git status --short
git commit -m "build(android): check in validated Flutter 3.47 Android scaffold"
```

This deliberately avoids tracking a guessed Gradle template before the real
Windows build verifies it. A future iOS host project must be generated on
macOS with Xcode.
