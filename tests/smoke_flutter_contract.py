#!/usr/bin/env python3
"""Textual contract check only; Dart analyzer on Flutter SDK is still required."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'apps/reefsweep_flutter'
api=(root/'lib/src/api.dart').read_text(encoding="utf-8")
models=(root/'lib/src/models.dart').read_text(encoding="utf-8")
ui=(root/'lib/src/device.dart').read_text(encoding="utf-8")
arc=(root/'lib/src/arc.dart').read_text(encoding="utf-8")
nsd=(root/'lib/src/discovery.dart').read_text(encoding="utf-8")
source='\n'.join(p.read_text(encoding="utf-8") for p in (root/'lib').rglob('*.dart'))
assert 'WebView' not in source and 'webview_flutter' not in (root/'pubspec.yaml').read_text(encoding="utf-8")
assert "startDiscovery('_reefsweep._tcp'" in nsd
assert "get(host, 'device')" in api
for endpoint in ["get(host, 'zones')", "get(host, 'status')", "post(host, 'zones'", "post(host, 'action'", "post(host, 'save'"]:
    assert endpoint in api, endpoint
for field in ['speed${i + 1}', 'boundary${i + 1}', 'pause${i + 1}']:
    assert field in models, field
assert '(270 + degrees)' in arc and 'span * math.pi / 180' in arc
assert 'mechanical travel' in arc and '360.0' in arc
assert 'ReefArc(zones: currentZones, position: degrees)' in ui
assert 'ValueListenableBuilder<double>' in ui and 'TweenAnimationBuilder<double>' in ui
assert 'ReefApi.liveInterval' in ui and 'liveSnapshot(host)' in ui
assert 'profileRevision' in ui and 'observedRevision' in ui
assert "_online ? 'Online' : 'Offline'" in ui
assert 'reportDeviceReachability' in ui
state=(root/'lib/src/app_state.dart').read_text(encoding='utf-8')
home=(root/'lib/src/home.dart').read_text(encoding='utf-8')
assert 'void reportDeviceReachability' in state
assert "'● Online'" in home and "'● Offline'" in home
assert (root/'test/device_connectivity_test.dart').exists()
assert "get(host, 'profiles')" in api and "post(host, 'schedule'" in api
assert (root/'test/reef_models_test.dart').exists()
assert (root/'test/reef_api_test.dart').exists()
print('PASS: native Flutter source references firmware endpoints and dynamic 90..360-degree travel arc (not Dart compiled)')
