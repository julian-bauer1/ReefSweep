#!/usr/bin/env python3
"""Build ReefSweep Debug and update one Android phone via ADB."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / 'apps' / 'reefsweep_flutter'
PACKAGE = 'io.reefsweep.reefsweep'


def adb_path():
    found = shutil.which('adb')
    if found:
        return found
    for key in ('ANDROID_HOME', 'ANDROID_SDK_ROOT', 'LOCALAPPDATA'):
        if not os.getenv(key):
            continue
        sdk = Path(os.environ[key])
        if key == 'LOCALAPPDATA':
            sdk = sdk / 'Android' / 'Sdk'
        for name in ('adb.exe', 'adb'):
            path = sdk / 'platform-tools' / name
            if path.is_file():
                return str(path)
    raise RuntimeError('adb fehlt. Android SDK Platform-Tools und ANDROID_HOME pruefen.')


def output(*args):
    return subprocess.check_output(args, text=True, errors='replace').strip()


def select(adb, serial):
    listing = output(adb, 'devices', '-l')
    print(listing, flush=True)
    devices = {}
    for line in listing.splitlines():
        fields = line.split()
        if len(fields) >= 2 and not line.startswith(('List of devices', '*')):
            devices[fields[0]] = fields[1]
    if not devices:
        raise RuntimeError('Kein Geraet. USB-Datenkabel und USB-Debugging pruefen.')
    if not serial:
        if len(devices) != 1:
            raise RuntimeError('Mehrere Geraete. Mit --serial SERIENNUMMER auswaehlen.')
        serial = next(iter(devices))
    if devices.get(serial) != 'device':
        raise RuntimeError(f'{serial}: {devices.get(serial, "fehlt")}. Handy entsperren und USB-Debugging erlauben.')
    return [adb, '-s', serial]


def prepare(temp):
    # Reuse a complete local Android project. Never regenerate over custom files.
    native = APP / 'android'
    if any((native / 'app' / name).is_file() for name in ('build.gradle', 'build.gradle.kts')):
        subprocess.run([sys.executable, 'scripts/repair_android.py'], cwd=APP, check=True)
        return APP
    print('Erzeuge Android-Grundprojekt in temporaerer Kopie.', flush=True)
    work = Path(temp) / 'reefsweep'
    for folder in ('assets', 'branding', 'lib', 'scripts'):
        shutil.copytree(APP / folder, work / folder)
    for name in ('pubspec.yaml', 'pubspec.lock', 'pubspec_overrides.yaml'):
        if (APP / name).is_file():
            shutil.copy2(APP / name, work / name)
    subprocess.run([sys.executable, 'scripts/repair_android.py', '--repair'], cwd=work, check=True)
    return work


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--serial', help='ADB-Seriennummer')
    parser.add_argument('--build-only', action='store_true', help='Nur APK erzeugen')
    args = parser.parse_args()
    flutter = shutil.which('flutter') or shutil.which('flutter.bat')
    if not flutter:
        raise RuntimeError('Flutter fehlt im PATH. Bitte flutter --version pruefen.')
    if not args.build_only:
        phone = select(adb_path(), args.serial)
        packages = output(*phone, 'shell', 'pm', 'list', 'packages', 'reefsweep').splitlines()
        if packages and 'package:' + PACKAGE not in packages:
            raise RuntimeError('Abweichende Paketkennung. Keine Installation: ' + ', '.join(packages))
    dest = ROOT / 'build' / 'android-usb' / 'reefsweep-debug.apk'
    dest.parent.mkdir(parents=True, exist_ok=True)
    version = re.search(r'^version:\s*(\S+)', (APP / 'pubspec.yaml').read_text(encoding='utf-8'), re.M)
    print('ReefSweep Android', version.group(1) if version else '', flush=True)
    with tempfile.TemporaryDirectory(prefix='reefusb_') as temp:
        work = prepare(temp)
        gradle = next((work / 'android/app').glob('build.gradle*'))
        if not re.search(r'^\s*applicationId\s*=?\s*["\x27]' + re.escape(PACKAGE) + r'["\x27]', gradle.read_text(encoding='utf-8'), re.M):
            raise RuntimeError('Android applicationId pruefen. Erwartet: ' + PACKAGE)
        subprocess.run([flutter, 'pub', 'get'], cwd=work, check=True)
        subprocess.run([flutter, 'build', 'apk', '--debug', '--no-pub'], cwd=work, check=True)
        apk = work / 'build/app/outputs/flutter-apk/app-debug.apk'
        if not apk.is_file() or not apk.stat().st_size:
            raise RuntimeError('Debug-APK fehlt.')
        shutil.copy2(apk, dest)
    print('APK:', dest, flush=True)
    if args.build_only:
        return
    result = subprocess.run([*phone, 'install', '-r', str(dest)], stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, errors='replace')
    print(result.stdout)
    if result.returncode or 'Success' not in result.stdout.splitlines():
        raise RuntimeError('Installation fehlgeschlagen. Bei Signaturkonflikt bisherigen Signaturschluessel verwenden. Keine automatische Deinstallation.')
    if not output(*phone, 'shell', 'pm', 'path', PACKAGE).startswith('package:'):
        raise RuntimeError('Installation gemeldet, Paket konnte nicht bestaetigt werden.')
    print('ReefSweep installiert. App auf dem Handy oeffnen.')


if __name__ == '__main__':
    try:
        main()
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        sys.exit(f'Fehler: {error}')
