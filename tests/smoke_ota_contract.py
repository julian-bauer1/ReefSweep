"""Static regression: no unsigned/network-unlocked ESP8266 flash path."""
from pathlib import Path
root=Path(__file__).resolve().parent.parent
fw=(root/'src/platform/network.cpp').read_text(encoding="utf-8")
app=(root/'apps/reefsweep_flutter/lib/src/firmware_update_service.dart').read_text(encoding="utf-8")
for fragment in (
 'Update.installSignature(&ota_signature_hash, &ota_signature_verifier)',
 'if (!ota_signature_active) return "signature_verifier_not_provisioned";',
 'if (!ota_window_open()) return "serial_unlock_required";',
 'if (ap_active) return "setup_ap_active";',
 'reef_settings_autostart()) return "motor_must_be_off";',
 'ota_public_key.getRSA()->nlen == 256U',
 'server.on("/api/v1/firmware/info", HTTP_GET',
 'update_failure = Update.getError() == UPDATE_ERROR_SIGN ?',
 '"-signed.bin"',
 'update_success = true;',
 'ota_serial_unlocked = false; // one-shot authorization',
):
    assert fragment in fw, f'Missing OTA security feature: {fragment}'
for fragment in (
 "RegExp(r'^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$')",
 "Uri.https('api.github.com', '/repos/$repo/releases/latest')",
 "sha256.convert(bytes).toString() != release.checksum",
 "await api.assertIdentity(host, expectedId);",
 "return a.group(4) != null && b.group(4) == null;",
):
    assert fragment in app, f'Missing release validation: {fragment}'
print('PASS: signed-only OTA contract, physical unlock, board/identity and SHA256 checks')
