#!/usr/bin/env python3
"""Source invariants for the ReefSweep 027 UI consistency pass."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
app = root / 'apps/reefsweep_flutter/lib/src'
read = lambda name: (app / name).read_text(encoding='utf-8')
theme = read('app_theme.dart')
home = read('home.dart')
zones = read('shared_zone_editor.dart')
profiles = read('profiles_page.dart')
assert 'abstract final class ReefUi' in theme
for token in ('pagePadding', 'cardInsets', 'fieldGap', 'cardRadius', 'fieldRadius'):
    assert token in theme
assert "label: 'Aktivität'" not in home
assert '_activityPage(' not in home
assert 'ReefUi.pagePadding' in home
assert "const SizedBox(height: ReefUi.fieldGap)" in zones
assert '_nearestScheduleBoundary' in profiles
assert "schedule-clock-editor" in profiles
assert 'math.max(52.0, size.shortestSide * .13)' in profiles
assert '_moveScheduleBoundary' in profiles
assert 'onPanStart:' in profiles and 'onPanUpdate:' in profiles
assert 'Raster: 15 Minuten' in profiles
assert 'Übergangspunkte im Kreis ziehen' in profiles
assert 'activeBoundary' in profiles
assert 'ReefArcEditor' in zones and 'shared-zone-arc-editor' in zones
assert '_incomplete' in zones and 'onPressed: !incomplete && issue == null' in zones
assert "fontFamily: 'Roboto'" not in profiles
print('PASS: shared UI tokens, zone-field spacing, redundant activity tab removal and draggable schedule boundaries')
