#!/usr/bin/env python3
"""Parse real production-handler output, not a manually assembled JSON fixture."""
import json
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
binary = Path(sys.argv[1]) if len(sys.argv) > 1 else root / 'build/native/reef_profiles_http_tests'
result = subprocess.run([str(binary)], check=True, capture_output=True, text=True, encoding='utf-8')
documents = {}
for line in result.stdout.splitlines():
    name, body = line.split('\t', 1)
    documents[name] = json.loads(body)
    assert documents[name]['ok'], name
assert len(documents['initial']['profiles']) == 4
assert sum(p['configured'] for p in documents['initial']['profiles']) == 1
assert documents['initial']['time_valid'] is False
for name in ('initial', 'daily', 'maximum'):
    doc = documents[name]
    assert doc['shared_zone_plan'] is True
    assert doc['plan_revision'] >= 1
    assert 0 <= doc['review_mask'] <= 15
    plan = doc['zone_plan']
    for profile in doc['profiles']:
        if not profile['configured']:
            continue
        assert profile['motion']['left_deg'] == plan['left_deg']
        assert profile['motion']['right_deg'] == plan['right_deg']
        assert profile['zones']['count'] == plan['count']
        assert profile['zones']['boundaries'] == plan['boundaries']
        assert profile['zone_icon_ids'] == plan['zone_icon_ids']
        assert profile['review_required'] == bool(doc['review_mask'] & (1 << (profile['id'] - 1)))
assert documents['daily']['profiles'][1]['icon_id'] == 0
assert documents['daily']['profiles'][1]['zone_icon_ids'] == [0, 0, 0, 0, 7, 0]
assert documents['daily']['profiles'][2]['name'] == 'Nacht "blau" \\ ä'
assert documents['maximum']['profiles'][3]['name'] == '"' * 32
assert len(documents['maximum']['schedule']['entries']) == 8
for profile in documents['maximum']['profiles']:
    assert len(profile['zone_icon_ids']) == 6
    assert 0 <= profile['icon_id'] < 8
    assert len(profile['zones']['speeds']) == profile['zones']['count'] == 6
    assert len(profile['zones']['boundaries']) == len(profile['zones']['pauses']) == 5
assert documents['schedule']['enabled'] is True
assert 'schedule' not in documents['schedule']
assert documents['schedule']['entries'][1]['end_minute'] == 480
assert set(documents['live']) == {'ok', 'position_deg', 'active_profile', 'profile_revision', 'm', 'f', 'd'}
assert documents['live']['active_profile'] == 2
assert documents['active_zones']['config'] == {
    'left_deg': 0.0, 'right_deg': 60.0, 'speed_deg_s': 10.0,
    'accel_deg_s2': 30.0, 'dwell_ms': 0}
assert documents['active_zones']['zones']['count'] == 3
assert documents['active_zones']['zones']['boundaries'][:2] == [20.0, 40.0]
assert documents['active_zones']['zones']['speeds'][:3] == [10.0, 11.0, 12.0]
assert len(json.dumps(documents['live'])) < 144
print(result.stderr.strip())
print('PASS: real firmware JSON parses for 4 profiles × 6 zones + 8 time windows, escaped UTF-8 names and compact live revision')
