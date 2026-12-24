#!/usr/bin/env python3
"""Static guard: published device endpoint follows the native app contract."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
source=(root/'src/platform/network.cpp').read_text(encoding="utf-8")
assert 'server.on("/api/v1/device", HTTP_GET' in source
handler=source.split('void device_handler() {',1)[1].split('void status_handler()',1)[0]
for field in ['api_version', 'device_id','device_name','hostname', 'firmware',
              'motor_kind','motor_min_deg','motor_max_deg','zones_max',
              'position_feedback','reference_required']:
    assert f'\\"{field}\\"' in handler, f'Missing {field}'
assert 'host.c_str(), host.c_str(), host.c_str()' in handler
assert 'snprintf(hostname, sizeof(hostname), "reefsweep-%06x", ESP.getChipId())' in source
print('PASS: /api/v1/device ID/capabilities and mDNS identity contract')
