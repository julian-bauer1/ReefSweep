#!/usr/bin/env python3
"""Regression guard: HTTP JSON responses must not occupy ESP8266 loop stack."""
import re
from pathlib import Path

root = Path(__file__).resolve().parents[1]
source = (root / 'src/platform/network.cpp').read_text(encoding="utf-8")
assert 'char http_json_buffer[HTTP_JSON_CAP]' in source
assert 'char (&body)[HTTP_JSON_CAP] = http_json_buffer;' in source
assert source.count('char (&body)[HTTP_JSON_CAP] = http_json_buffer;') == 2
assert 'char http_escape_buffer[200]' in source
assert 'reef_zones_status_json(app, http_json_buffer, sizeof(http_json_buffer))' in source
assert 'MOVING_TO_TARGET' in source and 'HOLDING_TARGET' in source
# Reject future accidental >512-byte stack char buffers in this code.
for size in re.findall(r'(?<!static )char\s+\w+\s*\[\s*(\d+)\s*\]', source):
    assert int(size) <= 512, f'Large stack/local buffer: {size} bytes'
assert re.search(r'#define REEF_FIRMWARE_VERSION \"[0-9]+\.[0-9]+\.[0-9]+-dev\"', (root / 'include/reef/version.h').read_text(encoding="utf-8"))
print('PASS: HTTP responses use BSS and a separately tested zone JSON renderer; no oversized stack buffers')
