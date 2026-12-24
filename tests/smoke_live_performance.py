#!/usr/bin/env python3
"""Source-level request-budget and code-path regression; not hardware HIL timing."""
import json
import re
from pathlib import Path
root = Path(__file__).resolve().parents[1]
firmware = (root / 'src/platform/network.cpp').read_text(encoding='utf-8')
app_root = root / 'apps/reefsweep_flutter/lib/src'
api = (app_root / 'api.dart').read_text(encoding='utf-8')
page = (app_root / 'device.dart').read_text(encoding='utf-8')
settings = (app_root / 'device_settings.dart').read_text(encoding='utf-8')
state = (app_root / 'app_state.dart').read_text(encoding='utf-8')
discovery = (app_root / 'discovery.dart').read_text(encoding='utf-8')
web = (root / 'web/index.html').read_text(encoding='utf-8')
compact_page = re.sub(r'\s+', '', page)

assert 'server.on("/api/v1/live", HTTP_GET' in firmware
handler = firmware.split('void live_position_handler() {', 1)[1].split('void status_handler() {', 1)[0]
assert 'planner.commanded_deg' in handler and 'position_deg' in handler
for expensive in ('WiFi.', 'ESP.getFreeHeap', 'localtime',
                  'reef_controller_motor_feedback', 'reef_zones_status_json'):
    assert expensive not in handler, f'live route unexpectedly includes {expensive}'
assert 'reef_settings_' not in handler.replace('reef_settings_profile_runtime()', ''), 'live may read only RAM profile metadata, never persistent settings'
assert 'char body[144]' in handler, 'small bounded buffer including profile change token required'
assert "get(host, 'live'" in api
assert 'Duration(milliseconds: 250)' in api
assert 'Duration(milliseconds: 1800)' in api
assert 'final Map<String, Future<void>> _hostTails' in api
assert '_liveInFlight||_loadingSnapshot||busy' in compact_page
assert 'ModalRoute.of(context)?.isCurrent' in page
assert 'ValueListenableBuilder<double>' in page and 'TweenAnimationBuilder<double>' in page
assert 'didChangeAppLifecycleState' in page
assert compact_page.index('_liveInitialized=true;', compact_page.index('_reload({')) < compact_page.index('awaitwidget.state.api.zones(endpoint'), 'failed settings fetch must not prevent live initialization'
assert 'Timer.periodic(const Duration(seconds: 2)' not in page
assert 'Timer.periodic' not in settings
assert 'Timer.periodic' not in state
assert 'Timer.periodic' not in discovery
assert "if(!debugPage)setInterval(liveRefresh,250)" in web
assert 'setInterval(refresh,600)' not in web
assert 'const marker=$(\'livePositionMarker\')' in web
assert 'if(debugPage||document.hidden||busy||liveBusy' in web
assert 'httpTail=Promise.resolve()' in web

sample = json.dumps({'ok': True, 'position_deg': -25.875,
                     'active_profile': 2, 'profile_revision': 123},
                    ensure_ascii=False, separators=(',', ':')).encode('utf-8')
assert len(sample) < 144, 'live position and profile revision must fit into a tiny payload'
print(f'PASS: 4 Hz ONLY in visible overview; compact position JSON sample '
      f'{len(sample)} bytes, approx {4 * len(sample)} body bytes/s '
      '(excluding HTTP/TCP overhead); no background config/status polling')
print('PASS: firmware live code path excludes WLAN, NTP, config and large JSON formatting')
