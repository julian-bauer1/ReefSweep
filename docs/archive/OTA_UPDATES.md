# ReefSweep Firmware Updates — Prototype v0.4.1 and future release architecture

## What works in v0.4.1 (ESP8266 D1 mini)

- Initial installation: flash via USB serial (`bash scripts/pio.sh run -e d1_mini -t upload`).
- Later prototype updates: **unauthenticated upload of a selected `.bin` from trusted home WLAN in local browser**, endpoint `POST /api/v1/firmware` (`multipart/form-data`, field `firmware`).
- **Only when the servo is OFF/DISARMED**, home WLAN is connected, the open setup AP is CLOSED, and the selected filename is `reefsweep-d1-mini-*.bin`.
- Only the *application* is updated (`U_FLASH`), never the filesystem/EEPROM settings. No automatic restart of the motor after update.
- Build a clearly named file with `bash scripts/release-local.sh`. Produces `dist/reefsweep-d1-mini-v0.4.1.bin` and an informational SHA-256 checksum.
- Upload in the web UI from the home LAN (no login, do NOT port forward). After success, device restarts; confirm firmware version in `/api/v1/status`.

**Not supported yet:** automatic firmware retrieval from GitHub; signature verification, rollback, A/B slots on ESP8266, remote cloud access, production-grade authentication. A filename prefix check is *not* proof of board compatibility. Binary size must fit the ESP8266's OTA staging flash. A software power loss/update failure may require USB recovery.

## Why this is not a custom bootloader

The ESP8266 Arduino platform already provides an `eboot`-based OTA copy mechanism. During upload the new application is stored in spare flash and activated by reboot. We should not write a custom stage0/loader for this project.

ESP8266 does **not** provide a robust automatic dual-slot rollback comparable to the future ESP32-C3 OTA approach. Do not promise it for this target.

## Private GitHub repositories and firmware distribution

**The source repository and its Releases may remain private.** Access to a
private release asset through the GitHub REST API requires an authenticated
GitHub client with repository Contents: read permission. An ESP8266 without
GitHub credentials cannot directly fetch those private files as a public URL.
**Never embed a long-lived personal access token in firmware or in an APK.**

Our preferred phased approach:

1. **M3 today (implemented):** GitHub source repository stays private. Build a
   local `.bin` with `bash scripts/release-local.sh`; choose it in the device's
   unauthenticated LAN Web UI (available only after setup AP closes). The firmware is not public anywhere.
2. **M4.5 (design):** GitHub Actions builds an immutable versioned asset and a
   manifest, all inside the PRIVATE repo. A trusted PC app, a locally hosted
   update gateway or a suitably authenticated smartphone companion downloads
   the asset and streams it over the local LAN update API (secure authorization to be added for production). The device
   does not need GitHub login credentials.
3. **Optional simpler distribution if desired:** Publish **only binaries and
   signed manifests** from a private build to a *separate public distribution
   repository or object store*, while keeping source private. Binary releases
   would then be publicly downloadable and potentially reverse-engineerable;
   this is NOT the preferred choice where firmware binaries also must stay
   private.
4. **Production:** enforce image signature verification ON THE DEVICE, validate
   product, board ID, image size and anti-downgrade policy; use TLS for any
   update metadata/download. On ESP32-C3 add native dual-OTA-partition
   confirm/rollback. The prototype ESP8266 has no equivalent rollback.

An Android/iOS ReefSweep app can later orchestrate the update without ever
handing device firmware a GitHub token: app or trusted gateway downloads the
asset, sends it to the LAN device, and device verifies its signature. A public
update availability check is optional, not a requirement for a private code
base. Home Assistant can provide local update discovery/control in another
phase; HA should not have GitHub repository secrets exposed to ESP firmware.

## Future manifest, not yet implemented

Example `manifest.json` schema for v0.4.1 (illustrative; values must match
actual release artifacts):

```json
{
  "schema": 1,
  "product": "reefsweep",
  "channel": "stable",
  "version": "0.4.1",
  "artifacts": [
    {
      "target": "esp8266-d1-mini",
      "hw_revision": "H0",
      "asset": "reefsweep-d1-mini-v0.4.1.bin",
      "sha256": "<64_HEX_DIGITS>"
    },
    {
      "target": "esp32c3-mini",
      "hw_revision": "H2",
      "asset": "reefsweep-esp32c3-mini-v0.4.1.bin",
      "sha256": "<64_HEX_DIGITS>"
    }
  ]
}
```

This manifest should be signed offline/CI with a protected signing key;
ReefSweep firmware stores only the public verification key. A checksum in an
unauthenticated manifest does NOT establish authenticity. Building/downloading
and signing for both board targets are separate, and using filename prefixes
alone is not a sufficient board-compatibility check.

The future OTA updater may offer two paths: device pulls from an authenticated
release gateway, or trusted app/PC downloads an asset and pushes via the LAN
API. The **second** is preferred for the ESP8266 to avoid squeezing GitHub
authentication, redirects and heavy TLS into a RAM-constrained controller.

## Safety and security

- `v0.4.1` is for bench/local prototype use only. The upload endpoint does **not** yet validate digital signatures and does not require a login on the LAN. It is blocked while the open setup AP is active. Never use Internet port forwarding.
- Leave pump disconnected or mechanically safe during a firmware update; motor signal must be OFF, not merely STOP.
- Do not remove power during firmware transfer/activation. Keep a USB recovery option. A bad-but-bootable image on ESP8266 is not automatically rolled back.
- Never auto-start motor after a firmware update or power cycle.
