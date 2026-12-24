#!/usr/bin/env python3
"""Regression assertions for the AP lifecycle and OTA guard.
These are source-level tests, NOT hardware WiFi validations.
"""
from pathlib import Path
root=Path(__file__).resolve().parent.parent
net=(root/'src/platform/network.cpp').read_text(encoding="utf-8")
ui=(root/'src/platform/web_ui.h').read_text(encoding="utf-8")
assert 'WiFi.softAP(access_point.c_str())' in net
assert 'server.authenticate' not in net
assert 'server.requestAuthentication' not in net
assert 'server.on("/api/v1/status", HTTP_GET, []() { status_handler(); });' in net
assert 'if (!ota_window_open()) return "serial_unlock_required";' in net
assert 'if (!ota_signature_active) return "signature_verifier_not_provisioned";' in net
assert 'void reef_network_authorize_ota(void)' in net
assert 'ota_serial_unlocked = false; // one-shot authorization' in net
assert 'if (ap_active) {' in net.split('void firmware_upload_handler()', 1)[1]
assert 'reef_setup_ap_should_close(' in net
assert 'ap_started_ms = millis()' in net
assert net.count('start_ap();') == 1, 'AP must start on boot, not on WiFi failures'
assert ('start_ap();' + chr(10) + '    if (reef_settings_has_wifi()) start_station();') in net
assert 'wifi_join_pending = true;' in net
assert 'wifi_join_due_ms = millis() + WIFI_JOIN_DELAY_MS;' in net
assert 'wifi_finish_handler' not in net
assert 'ap_remaining_ms' in net
assert 'ap_window_ms' in net
assert 'ReefSweep-Einrichtungs-WLAN aktiv' in ui
assert "$('firmwareUploadBtn').disabled=!otaReady;" in ui
assert 'USB-Seriell' in ui
assert '10 Minuten' in ui
assert '3 Minuten' not in ui
print('PASS: AP, open UI, RSA-verified physical-gated OTA, delayed join and countdown')
