"""Source-level provisioning invariants. Complements hardware and Dart tests."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
net = (root/'src/platform/network.cpp').read_text(encoding="utf-8")
app = (root/'apps/reefsweep_flutter/lib/src/add_device.dart').read_text(encoding="utf-8")
api = (root/'apps/reefsweep_flutter/lib/src/api.dart').read_text(encoding="utf-8")
model = (root/'apps/reefsweep_flutter/lib/src/wifi_models.dart').read_text(encoding="utf-8")
assert 'wifi_join_phase()' in net
assert 'wifi_join_error' in net
assert 'wifi_confirm_handler' in net
assert 'server.on("/api/v1/wifi/confirm", HTTP_POST' in net
assert 'server.client().localIP().toString()' in net
assert 'reef_setup_ap_should_close' in net
assert 'reef_settings_set_wifi(staged_wifi_ssid.c_str()' in net
assert 'reef_settings_has_wifi()' in net
assert 'wifi_join_pending || wifi_provision_in_progress' in net
assert 'await app.api.confirmWifi(device.host, device.id)' in app
assert 'await app.api.assertIdentity(device.host, device.id)' in app
assert 'wifi.connectedTo(requestedSsid)' in app
assert 'Future<void> confirmWifi' in api
for code in ('auth_failed', 'ssid_not_found', 'timeout', 'save_failed'):
    assert code in model
print('PASS: Wi-Fi commissioning status and identity verification contracts')
