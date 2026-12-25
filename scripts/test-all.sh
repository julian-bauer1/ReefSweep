#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if ! command -v python3 >/dev/null 2>&1; then
  echo "ERROR: python3 is required for ReefSweep source and contract tests." >&2
  exit 127
fi
bash scripts/host-tests.sh
bash scripts/qa-reference.sh
python3 tests/test_profiles_http.py
bash scripts/check-cpp.sh
g++ -std=gnu++11 -Wall -Wextra -Wpedantic -Werror -DREEFSWEEP_BOARD_D1_MINI=1 \
  -Itests/stubs -Isrc -Iinclude -Ilib/reef_app/src -Ilib/reef_core/src \
  -Ilib/reef_hal/src tests/native/test_servo_180.cpp -o build/native/reef_servo_pwm_tests
./build/native/reef_servo_pwm_tests
if command -v node >/dev/null 2>&1; then
  python3 - <<'PY'
from pathlib import Path
s=Path('src/platform/web_ui.h').read_text(encoding='utf-8')
js=s.split('<script>',1)[1].split('</script>',1)[0]
Path('build/native/web-ui-check.js').write_text(js, encoding='utf-8')
PY
  node --check build/native/web-ui-check.js
  node tests/smoke_ui_behavior.js
  node tests/smoke_profiles_ui.js
else
  echo "SKIP: Node.js not installed; browser JavaScript checks were not run." >&2
fi
python3 tests/smoke_source_encoding.py
python3 tests/smoke_version_contract.py
python3 tests/smoke_service_contract.py
python3 tests/smoke_stepper_travel.py
python3 tests/smoke_architecture.py
python3 tests/smoke_zones_json.py
python3 tests/smoke_open_access.py
python3 tests/smoke_http_stack.py
python3 tests/smoke_ui_pages.py
python3 tests/smoke_device_endpoint.py
python3 tests/smoke_flutter_contract.py
python3 tests/smoke_flutter_theme.py
python3 tests/smoke_flutter_ui_consistency.py
python3 tests/smoke_zone_symbols.py
python3 tests/smoke_shared_zone_plan.py
python3 tests/smoke_live_performance.py
python3 tests/smoke_onboarding.py
python3 tests/smoke_ota_contract.py
python3 -m unittest discover -s tests -p test_live_benchmark.py
python3 -m unittest discover -s tests -p test_ota_release.py
python3 -m unittest discover -s apps/reefsweep_flutter/tests
printf 'Native test suite complete. PlatformIO cross-build is a separate step.\n'
