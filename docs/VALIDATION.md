# Aktueller Stand: 0.8.0-dev / Profile und Zeitplan

Das aktuelle Prüfprotokoll mit tatsächlichen Ergebnissen und Grenzen steht in
[TEST_REPORT_PROFILES_023.md](TEST_REPORT_PROFILES_023.md). Es umfasst native
C-/C++-Tests, echte HTTP-Handler, die Flutter-App, Browserinteraktionen und
ESP8266-Cross-Builds. Die folgenden Abschnitte dokumentieren ältere Stände.

## 0.6.2-dev – Regression verification (2026-10-27)

- CTest: **13 / 13 passed**, including the true zone HTTP JSON serializer and
  start/pause/manual/auto motor command callbacks.
- Real serializer output for one zone and six zones parsed with Python `json.loads()`;
  previous missing-root-brace bug is now a regression test.
- Browser regression: malformed zone API replies prevent unsafe editing but
  continue to show the position, followed by a successful automatic retry.
- D1 mini and ESP32-C3 adapter syntax checks, PWM stub test, and the rest of
  the UI tests passed. All HTML/generated header copies are in sync.
- Real ESP8266 cross-build, USB flash and actual servo movement remain
  **not yet tested**; do not infer physical motion from the software position.
- See `docs/FIX_ZONE_REGRESSION_V062.md` for on-device acceptance.

## 0.6.1-dev – Open AP hotfix validation

- Native tests and both board-profile stub checks: see `scripts/test-all.sh`.
- Source regression: AP is open, UI is unauthenticated; OTA unlock requires
  USB serial authorization, and AP-connected firmware uploads are rejected.
- Not tested: actual ESP8266 PlatformIO link/upload, smartphone connection,
  security under hostile network conditions or real OTA transfer.

# M6 validation and open gates

## Native automated validation

Run `bash scripts/test-all.sh`. Expected: 11 C/C++ CTest programs, C++
board-adapter syntax checks for D1 mini and C3 reference, servo PWM stub
check, JS syntax, simulated HTTP/UI, auth/AP source checks and UI structure.
Includes a deterministic 30-minute virtual-motion soak (90,000 ticks, 30 live zone updates, timer rollover). CI runs the same suite on Ubuntu. These are **not** evidence that the
onboard ESP8266 build, Wi-Fi, servo PWM or flash uploads actually work.

## P0/P1/P2 closure table

| Area | Status | Evidence / remaining work |
|---|---|---|
| P0: AP + HTTP access gating | Host verified | v0.6.1 prototype: open AP and HTTP API; USB-gated OTA; no TLS |
| P0: motor fault guard | Host verified | reference-required stepper fail-safe test |
| P0: OTA update guards | Partially done | auth, image sanity; digital signature and real OTA pending |
| P0: hardware commissioning | OPEN | on-device servo, power, jitter, angle/limit checks |
| P1: calibration zoning consistency | Host verified | preserve valid zones; reduce to one only for invalid geometry |
| P1: one canonical zone/API model | Host verified | `GET/POST /api/v1/zones` only |
| P1: versions and persistence | Host verified | single dev version, fresh CRC-protected format |
| P1: web UI source separation | Host verified | `web/index.html` -> generated header + preview |
| P1: cleanup old favorites/profiles | Host verified | removed code and old HTTP handlers |
| P2: motor abstraction and future capabilities | Host verified | servo + simulated referenced stepper |
| P2: host/CI validation | Host verified | 11 CTest programs + browser behavior suite |
| P2: real long-run and stepper hardware | OPEN | HIL requires purchased hardware |

**Completion criterion for this code-only cleanup:** automated checks pass
from clean checkout and generated UI is in sync. Physical validation and
cryptographic update protection are separate, explicit blockers for any
product release.
