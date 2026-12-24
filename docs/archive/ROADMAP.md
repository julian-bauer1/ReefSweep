## v0.5.6 – Zonen als einzige Benutzersteuerung

Kundenansicht mit 1–6 Zonen, gemeinsamem Halbkreisbogen (−90…+90), Live-Sollposition, Geschwindigkeit je Zone, Pausen an inneren Grenzen, atomaren Live-Änderungen und gespeichertem WLAN aus v5. Keine Strömungsprofile/Favoriten mehr in der UI. Details: `ZONEN_V056.md`.

## Implementiert in v0.5.4

- Live-Aenderung von Schwenkbereich, Bewegungsgeschwindigkeit und
  Endlagenpause einschliesslich persistenter Speicherung bei laufendem AUTO.
- Statusbasierte Kundenansicht und Debugseite bleiben getrennt.
- Hardware-Validierung des EEPROM-Schreibens und Servo-Rampen bleibt offen.

## Ergänzung v0.5.3

Kundenansicht / Service & Debug, aktive Buttons und WLAN-SSID-Gruppierung
sind implementiert. Vier native CTest-Gruppen, zwei C++-Stubprofile,
Node-JavaScript-Syntax sowie statische UI-/Web-Routenprüfungen laufen
in `scripts/test-all.sh`. Vollständiger ESP8266-PlatformIO-Build und
Hardwareabnahme stehen noch aus. Siehe `docs/UI_KUNDEN_DEBUG_V053.md`.

---

## M3.1 – Einfacher Testzugang (v0.4.1)

Für den aktuellen Prototyp: offener Setup-AP, keine Webanmeldung. Nach
Heimnetzverbindung mit anklickbarer IP; offener AP nach JEDEM Neustart fuer 10 Minuten, unabhaengig vom Heimnetz.
Nicht signiertes OTA nur über Heim-WLAN mit abgeschaltetem Servo. App-
Account (E-Mail, später Google) wird unabhängig davon später entwickelt.

# ReefSweep Roadmap (revised 2026-10-26)

Two parallel branches begin **after M2 physical acceptance**. WLAN/Web
functionality is pulled ahead as **M3**, bundled with M2 software for early
hardware validation.

| Milestone | HW / SW | Scope | Planned engineering time | Direct material budget |
|---|---|---|---:|---:|
| **P0 (jetzt)** | **H2-Vorbereitung** | **Bauteile/Prinzipien festlegen, 2 Motorvarianten und Breakouts beschaffen; 1–2 Wochen Lieferzeit parallel nutzen** | **2–4 h** | **90–190 € einmaliges Prototyp-Budget, Teil von H3 und nicht erneut addieren** |
| M0 | H0 / v0.0 | D1 mini, CLI build, C-core, board abstraction | 6–10 h | 0–15 € |
| M1 | H0 / v0.1 | Servo sweep and safe USB bench test | 12–20 h | 25–65 € |
| **M2** | **H1 / v0.2** | **Mount, parameter persistence, first physically tested servo function sample** | **16–28 h** | **25–75 €** |
| **M3 (pulled forward)** | **H1 / v0.3** | **SoftAP, AP+STA IP display, local Web UI, commanded angle, manual positioning, test-only web OTA** | **25–45 h** | **0–25 €** |
| M4-S | H1 / v0.4 | Servo calibration, favorites, sector-specific speed and dwells; random profiles later | 18–30 h | 0–15 € |
| M5-S | H1 / v0.5 | Tides, day/night, scheduled profiles, optional pump-control interface | 18–30 h | 0–15 € |
| M6-S | H1 / v0.6 | Signed private-release manifest + trusted updater flow, rollback on ESP32-C3, health metrics, auth/security hardening | 20–35 h | 0–30 € |
| M3-H–M6-H | H2.0–H2.3 | Direct stepper, load testing, compact PCB & enclosure | 92–168 h | 250–720 € |
| M7 | H2.3 / v0.7 | Merge both branches onto one motor-independent firmware | 25–45 h | 20–80 € |
| M8 | H3 / v0.8 | Pre-series hardware, environmental qualification, production fixture | 50–95 h | 300–1,200 € |
| M9 | H3.1 / v1.0 | Product validation, compliance and launch documentation | 45–85 h | 3,000–12,000 € |
| M10 | H3.1 / v1.1 | Android-first app, followed by iOS, plus multidevice management | 60–110 h | 0–200 € |

Hours are **engineering hours**; material costs exclude own labor, test-lab
quote variability and serial tooling. Physical validation cannot be completed
without servo/mount/pump hardware. Source firmware bundle targets M2-software
+ M3-software; no physical milestone is falsely marked complete.

## Key design choices

1. ESP8266 D1 mini first, ESP32-C3-MINI-1 PCB later. Hardware dependent
   functions reside in HAL adapters. Core motion/app remains C11.
2. One monorepo; Git branches (not submodules) for future profile and stepper
   development. Stable release tags for testable baselines.
3. Device API `/api/v1/*` must remain compatible with browser, Home Assistant,
   Android, and iOS.
4. Device is always fully functional offline once configured; no cloud is a
   core architectural dependency.
5. `arm` always requires explicit user action on every boot in the prototype;
   default safety limits require real mechanical validation before release.

## Revised OTA staging

- **M3.1 prototype:** Basic-Auth local `.bin` firmware upload on ESP8266,
  servo disarmed, using existing eboot update support. No rollback; do not
  treat it as production OTA.
- **M4.5:** GitHub private Releases via a trusted PC/app/gateway; version/target
  manifest plus SHA256; Android app or browser may fetch and upload for testing.
- **M6 security release:** Signatures verified ON DEVICE, hardware compatibility,
  release channel, anti-downgrade rules and verified TLS path. ESP32-C3 A/B
  partition rollout/confirm/rollback is a separate board feature.
- No compatibility with Tunze, ORCA, TheSilentWave protocols or applications is
  sought. ReefSweep uses its own private source repository and independent API.

## H3 stepper homing and hardware reference

The product target is a direct-drive stepper with a TMC2209 driver,
AS5600 absolute magnetic shaft encoder and independent mechanical
hard-stops. The Wemos prototype uses separate modules, production
uses a compact custom ESP32-C3 PCB. See [STEPPER_HARDWARE.md](STEPPER_HARDWARE.md).

## Beschaffungs-Gate

Stepper-Hardware-Bestellliste, technische Auswahlkriterien und Abnahmeschritte: [BESCHAFFUNG_P0_STEPPER.md](BESCHAFFUNG_P0_STEPPER.md). Die Bauteilkosten gehören zum bestehenden Hardwarestrangbudget und werden nicht doppelt addiert.
