#!/usr/bin/env python3
"""Additional source invariants; does NOT replace Flutter/ESP target builds."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(p):
    return (r/p).read_text(encoding='utf-8')
app='apps/reefsweep_flutter/'
model=read(app+'lib/src/profiles_models.dart')
shared=read(app+'lib/src/shared_zone_editor.dart')
editor=read(app+'lib/src/profile_editor.dart')
api=read(app+'lib/src/api.dart')
web=read('web/index.html')
net=read('src/platform/network.cpp')
settings=read('src/platform/settings.cpp')
assert 'class ReefZonePlan' in model
assert 'shared-zone-count' in shared and 'shared-plan-confirm' in shared
assert 'profile-zone-speed-${i + 1}' in editor
assert 'profile-zone-symbol-${i + 1}' not in editor
assert '_editGeometry' not in editor
assert 'ReefZonesPage' not in editor
assert 'plan_revision' in api or 'plan.toForm()' in api
assert '/api/v1/zone-plan' in net
assert 'reef_profiles_change_plan' in net
assert 'shared_zone_plan' in web and 'profileEditPlanRevision' in web
assert 'function profileCountChanged' not in web
assert 'LEGACY_PROFILE_BACKUP_OFFSET' in settings
assert 'migrate_profiles_v2' in settings and 'PROFILE_VERSION=3U' in settings
assert (r/app/'test/shared_zone_plan_test.dart').is_file()
assert (r/'tests/native/test_shared_zone_plan.c').is_file()
print('PASS: one shared spatial plan, per-profile speed/mask, explicit confirmation, revision guard and legacy backup source contracts (not Dart compiled)')
