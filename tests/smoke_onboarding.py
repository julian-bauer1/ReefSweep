"""Source-level safety checks. Not a substitute for Dart or ESP8266 HIL."""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
net = (root / 'src/platform/network.cpp').read_text(encoding="utf-8")
state = (root / 'apps/reefsweep_flutter/lib/src/app_state.dart').read_text(encoding="utf-8")
ui = (root / 'apps/reefsweep_flutter/lib/src/add_device.dart').read_text(encoding="utf-8")
api = (root / 'apps/reefsweep_flutter/lib/src/api.dart').read_text(encoding="utf-8")

assert 'server.on("/api/v1/wifi/status", HTTP_GET' in net
assert 'server.client().localIP().toString()' in net
assert '"wifi_onboarding"' in net or '\\"wifi_onboarding\\"' in net
assert 'wifi_provision_in_progress = true' in net
assert 'reef_settings_set_wifi(staged_wifi_ssid.c_str()' in net
assert 'wifi_provision_in_progress = false' in net
assert 'WiFi.disconnect();' in net
assert 'if (reef_settings_has_wifi()) start_station(); // rollback' in net
assert 'wifi_join_error' in net and 'wifi/status' in net
assert '"/api/v1/device"' in net
assert 'device.id' in state and 'discovered[found.id]' in state
assert 'await api.identify(d.host)' in state and 'identified.id != id' in state
assert 'Future<void> assertIdentity' in api
assert "device.host == '192.168.4.1'" in state
assert 'setupDevice!.id' in ui and 'currentlyConnected.id != setupDevice!.id' in ui
assert 'found.id == wanted.id' in ui
assert 'wifiPassword.clear()' in ui
assert "wifi/scan${refresh ? '?refresh=1' : ''}" in api
print('PASS: multi-unit app identity, AP onboarding and staged Wi-Fi save invariants')
