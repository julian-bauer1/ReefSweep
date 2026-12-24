#!/usr/bin/env python3
"""Source contract only. Does NOT replace flutter analyze/test or target builds."""
from pathlib import Path
import re
root = Path(__file__).resolve().parents[1]
def read(name):
    return (root / name).read_text(encoding='utf-8')
app = 'apps/reefsweep_flutter/'
model = read(app + 'lib/src/profiles_models.dart')
editor = read(app + 'lib/src/profile_editor.dart')
page = read(app + 'lib/src/profiles_page.dart')
symbols = read(app + 'lib/src/profile_symbols.dart')
demo = read(app + 'lib/src/reef_demo.dart')
web = read('web/index.html')
settings = read('src/platform/settings.cpp')
network = read('src/platform/network.cpp')
assert 'final double speed;' not in model
assert "'speed': '${zones.speeds.first}'" in model
assert "Key('profile-speed')" not in editor
assert 'List<double>.filled(z.count, speed)' not in editor
assert 'profile-zone-speed-${i + 1}' in editor
assert 'profile-zone-symbol-${i + 1}' not in editor
assert 'shared-zone-symbol-${i + 1}' in read(app + 'lib/src/shared_zone_editor.dart')
assert 'reefProfileIcons[profile.iconId]' in page
assert 'reefProfileIcons[p.iconId]' in page
assert 'supportsSymbols: (j[' in model
assert 'allowSymbols: snapshot.supportsSymbols' in page
assert 'enabled: widget.allowSymbols' in editor
assert not re.search(r'\bspeed\s*:', demo), 'stale removed profile constructor parameter'
assert 'hasSameMotionAs(previous)' in demo
assert 'profileSpeedChanged' not in web and 'id="profileSpeed"' not in web
assert 'profileIcon(p.icon_id)' in web
labels = re.search(r'const reefProfileSymbolNames = <String>\[(.*?)\];', symbols, re.S).group(1)
web_labels = re.search(r'const PROFILE_ICON_NAMES=\[(.*?)\];', web).group(1)
assert re.findall(r"'([^']*)'", labels) == re.findall(r"'([^']*)'", web_labels)
assert len(re.findall(r"'([^']*)'", labels)) == 8
assert 'PROFILE_VERSION=3U' in settings
assert 'migrate_profiles_v2' in settings
assert 'sizeof(LegacyProfilePersistedV2)==640U' in settings
assert 'migrate_profiles_v1' in settings
assert 'sizeof(LegacyProfilePersistedV1)==608U' in settings
assert 'p.motion.speed_deg_s=p.zones.speed_deg_s[0]' in network
assert '!number("speed",p.motion.speed_deg_s)' not in network
assert 'invalid profile icon' in network and 'invalid zone icon' in network
assert (root / app / 'test/profiles_zone_symbols_test.dart').is_file()
print('PASS: per-zone speed, consistent symbol IDs, old-firmware guard, demo and v1/v2/v3 storage source contracts (not Dart compiled)')
