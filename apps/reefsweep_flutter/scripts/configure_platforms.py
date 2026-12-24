#!/usr/bin/env python3
"""Apply Android/iOS native LAN permissions after `flutter create .`."""
from pathlib import Path
import re
import shutil
root=Path(__file__).resolve().parents[1]
manifest=root/'android/app/src/main/AndroidManifest.xml'
if not manifest.exists():
    raise SystemExit('First run: flutter create --platforms=android --org io.reefsweep .')
s=manifest.read_text(encoding="utf-8")
permissions=['android.permission.INTERNET','android.permission.CHANGE_WIFI_MULTICAST_STATE',
             'android.permission.ACCESS_WIFI_STATE']
for perm in permissions:
    if perm not in s:
        s=s.replace('<application',f'<uses-permission android:name="{perm}" />\n    <application',1)
# Cleartext only for prototype: device is HTTP in local private LAN.
s=re.sub(r'android:label="[^"]*"', 'android:label="ReefSweep"', s, count=1)
if 'android:usesCleartextTraffic=' not in s:
    s=s.replace('<application','<application android:usesCleartextTraffic="true"',1)
manifest.write_text(s, encoding="utf-8")
# Persist branded transparent launcher icons across repair_android.py --repair:
# Flutter's generated android/ is ephemeral; branding/android/ is source-controlled.
for density in ('mdpi', 'hdpi', 'xhdpi', 'xxhdpi', 'xxxhdpi'):
    source = root / 'branding/android' / f'mipmap-{density}' / 'ic_launcher.png'
    if not source.is_file():
        raise SystemExit(f'ReefSweep-Launcher-Quelle fehlt: {source}')
    destination = root / 'android/app/src/main/res' / f'mipmap-{density}' / 'ic_launcher.png'
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, destination)

plist=root/'ios/Runner/Info.plist'
if plist.exists():
    s=plist.read_text(encoding="utf-8")
    if 'NSLocalNetworkUsageDescription' not in s:
        s=s.replace('</dict>','''  <key>NSLocalNetworkUsageDescription</key>
  <string>ReefSweep-Geraete im lokalen Netzwerk finden und steuern</string>
  <key>NSBonjourServices</key>
  <array><string>_reefsweep._tcp</string></array>
  <key>NSAppTransportSecurity</key>
  <dict><key>NSAllowsLocalNetworking</key><true/></dict>
</dict>''',1)
        plist.write_text(s, encoding="utf-8")
print('Android/iOS LAN configuration updated.')
