#!/usr/bin/env python3
"""Cross-component version and generated browser UI consistency checks."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
fw = (root / 'include/reef/version.h').read_text(encoding='utf-8')
demo = (root / 'apps/reefsweep_flutter/lib/src/reef_demo.dart').read_text(encoding='utf-8')
settings = (root / 'apps/reefsweep_flutter/lib/src/settings.dart').read_text(encoding='utf-8')
pubspec = (root / 'apps/reefsweep_flutter/pubspec.yaml').read_text(encoding='utf-8')
html = (root / 'web/index.html').read_text(encoding='utf-8')
header = (root / 'src/platform/web_ui.h').read_text(encoding='utf-8')
preview = (root / 'docs/web_preview.html').read_text(encoding='utf-8')

m = re.search(r'^#define REEF_FIRMWARE_VERSION "([^"]+)"', fw, re.M)
assert m, 'missing REEF_FIRMWARE_VERSION'
version = m.group(1)
assert f"firmwareBaseline = '{version}'" in demo, 'Demo firmware baseline is stale'
assert re.search(r'^version: [0-9]+\.[0-9]+\.[0-9]+\+[0-9]+$', pubspec, re.M)
assert '0.1.3 (Build 4)' not in settings, 'outdated app version string'
assert 'id="fwVersion"' in html
assert "$('fwVersion').textContent=s.firmware||'unbekannt'" in html
assert re.search(r'Firmware [0-9]+\.[0-9]+\.[0-9]+-dev', html) is None
assert preview == html, 'docs preview out of sync with web source'
assert html in header, 'firmware header out of sync; run generate_web_header.py'
print(f'PASS: API/browser/demo version contract ({version}), generated web UI synchronized')
