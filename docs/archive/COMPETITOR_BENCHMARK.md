# Inspiration only — ReefSweep is NOT compatible with Tunze, ORCA or TheSilentWave

Sources checked 2026-10-26:

- TUNZE: https://tunze.com/de/Support/Tunze-App/
- Tunze Multicontroller: https://www.tunze.com/fileadmin/gebrauchsanleitungen/x7097.8888.pdf
- ORCA controller: https://www.reefhub.de/shop-product/orca-controller.html
- ORCA documentation: https://www.reefhub.de/s/orca-controller
- TheSilentWave: https://thesilentwave.de/
- PySilentWave client: https://github.com/thesilentwave/pysilentwave

## Product ideas

| Existing feature | Our design choice | Schedule |
|---|---|---|
| Tunze pump pulse and alternating channels | Separate actuator orientation from pump output power. Only turn the pump for now. | Future |
| Tunze random and tidal modes | Profile-engine over movement angles, independent of motor. Avoid pretending that one rotating head reverses tank-wide tide currents. | M4-S/M5-S |
| Tunze food timer | Temporarily pause rotation, later optionally reduce compatible pump output. | M3 (rotation only) |
| ORCA 2 end stops / independent speed | Configure safety-bounded left/right endpoints and speed. | M1/M3 |
| ORCA up to 6 pauses and 6 sectors | Add sector-based speed and separate dwell waypoints only after early manual test is stable. | M4-S |
| ORCA SmartCalibration | Stepper requires Hall/optical reference; servo does NOT have reliable measured position. | H3-H/M7 |
| TheSilentWave sector speeds and dwell | Same as ORCA; ideally visual drag-and-drop profile editor for sectors. | M4-S |
| TheSilentWave quiet compact stepper | Optimize for low acoustic noise and direct drive, depending on measured torque. | H-series |
| TheSilentWave app and PySilentWave library | Device-local versioned REST API can feed Web/HA/Android/iOS. | API M3, integrations later |

For ReefSweep a **local-first web UI** with no mandatory cloud is a design
priority. The current three presets are deterministic motions, **not** new
biologically validated reef waveforms. Wave simulations requiring pump power
control or multiple pumps are out of scope for the current motor-only hardware.

## Deliberate non-compatibility

ReefSweep DOES NOT implement vendor-specific motor protocols, pairing schemes,
mobile APIs or Home Assistant components of any of the above vendors. The
references are used exclusively as feature inspiration. ReefSweep defines its
own local API `/api/v1`, future HA discovery, and independent Android/iOS apps.
