# ReefSweep security / OTA (development prototype)

The ReefSweep firmware is still **development-only**: its setup AP and HTTP
control API do not require authentication. DO NOT forward device ports to the
Internet or deploy on untrusted WLANs. The AP may stay open while Wi-Fi
provisioning is incomplete and closes after app confirmation or while the
configured home network is connected according to the AP window rules.

OTA now additionally requires **RSA-2048/SHA-256 signed images** verified on the
ESP8266 (`Update.installSignature` / `Update.end`). No embedded public key means
OTA fails closed. The one-time operator gate is USB serial `ota` (5 minutes),
only with a stopped/disarmed motor, saved autostart disabled, no active AP, and
STA Wi-Fi connected. Firmware metadata is available via
`GET /api/v1/firmware/info`.

**This is not a finished commercial security solution.** Missing: authenticated
local network control, individual device onboarding credentials, secure boot,
anti-rollback/automatic rollback, update recovery guarantees, product privacy
and security review. The ESP8266 is not suitable for assuming any of these
properties without additional mechanisms. Use USB for recovery.

See [OTA_UPDATES.md](OTA_UPDATES.md) for key management, release signing and
GitHub/app update workflow.
