#!/usr/bin/env python3
"""Check or safely regenerate the Android host project with the local Flutter SDK.

The Dart application is never overwritten. With --repair, any existing android/
folder is first backed up to .android_backups/ before replacement.
"""

from __future__ import annotations

import argparse
from datetime import datetime, timezone
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

PROJECT = Path(__file__).resolve().parents[1]


def inspect_android(root: Path = PROJECT) -> list[str]:
    """Return actionable problems without requiring the Flutter executable."""
    android = root / 'android'
    issues: list[str] = []
    if not android.is_dir():
        return ['Android-Plattformordner android/ fehlt.']
    for folder, stem in ((android, 'settings.gradle'),
                         (android, 'build.gradle'),
                         (android / 'app', 'build.gradle')):
        files = [folder / stem, folder / (stem + '.kts')]
        found = [p for p in files if p.is_file()]
        if not found:
            issues.append(f'{folder.relative_to(root)}/{stem}[.kts] fehlt.')
        elif len(found) > 1:
            issues.append(f'{folder.relative_to(root)}: .gradle und .gradle.kts gleichzeitig vorhanden.')
    if not (android / 'app/src/main/AndroidManifest.xml').is_file():
        issues.append('AndroidManifest.xml fehlt.')
    if not (android / 'gradle/wrapper/gradle-wrapper.properties').is_file():
        issues.append('Gradle-Wrapper-Konfiguration fehlt.')
    if not (root / '.metadata').is_file():
        issues.append('Flutter-Projektmetadatei .metadata fehlt.')
    return issues


def run_flutter_create(target: Path) -> None:
    flutter = shutil.which('flutter') or shutil.which('flutter.bat')
    if not flutter:
        raise RuntimeError('Flutter fehlt im PATH. Bitte zuerst `flutter --version` pruefen.')
    args = [flutter, 'create', '--platforms=android', '--org', 'io.reefsweep',
            '--project-name', 'reefsweep', str(target)]
    print('Erzeuge neues Android-Grundprojekt mit dem lokal installierten Flutter SDK ...', flush=True)
    subprocess.run(args, check=True)


def repair(root: Path = PROJECT) -> Path | None:
    # Create from the user's precise local Flutter SDK version, not from a
    # hardcoded Gradle template. No changes occur unless generation succeeds.
    with tempfile.TemporaryDirectory(prefix='reefsweep_android_') as temp:
        fresh = Path(temp) / 'reefsweep'
        run_flutter_create(fresh)
        missing = inspect_android(fresh)
        if missing:
            raise RuntimeError('Das frische Flutter-Projekt ist unvollstaendig: ' + '; '.join(missing))

        dest = root / 'android'
        staging = root / '.android_staging'
        if staging.exists():
            raise RuntimeError(f'Vorheriges Staging existiert: {staging}. Bitte manuell pruefen.')
        shutil.copytree(fresh / 'android', staging)

        backup = None
        if dest.exists():
            folder = root / '.android_backups'
            folder.mkdir(exist_ok=True)
            timestamp = datetime.now(timezone.utc).strftime('%Y%m%d-%H%M%S')
            backup = folder / f'android-{timestamp}'
            if backup.exists():
                raise RuntimeError(f'Backup existiert bereits: {backup}')
            dest.rename(backup)
            print(f'Vorherige Android-Plattform gesichert: {backup}', flush=True)
        try:
            staging.rename(dest)
            subprocess.run([sys.executable, str(root / 'scripts/configure_platforms.py')], check=True)
            shutil.copy2(fresh / '.metadata', root / '.metadata')
        except Exception:
            # Restore the original files when native configuration fails.
            if dest.exists():
                shutil.rmtree(dest)
            if backup and backup.exists():
                backup.rename(dest)
            raise
        return backup


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--repair', action='store_true', help='Neu generieren; vorher vorhandene Android-Dateien sichern')
    args = p.parse_args()

    if args.repair:
        try:
            backup = repair()
        except (RuntimeError, OSError, subprocess.CalledProcessError) as e:
            print(f'FEHLER: {e}', file=sys.stderr)
            return 1
        print('Android-Plattform erfolgreich regeneriert und ReefSweep-LAN-Rechte konfiguriert.')
        if backup:
            print(f'Backup: {backup}')
    issues = inspect_android()
    if issues:
        print('Android-Pruefung: FEHLER')
        for issue in issues:
            print(' - ' + issue)
        print('Reparieren: python scripts/repair_android.py --repair')
        return 1
    print('Android-Pruefung: OK (Dateistruktur).')
    print('Naechste Befehle: flutter clean && flutter pub get && flutter build apk --debug')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
