# ReefSweep 026D - Online/Offline status

The opened rotation-unit page now shows **Online** or **Offline** directly below the device name.

## Semantics

- **Online**: the app has successfully received a current response from the expected ReefSweep unit.
- **Offline**: the current status load failed, or three consecutive `/live` requests failed while the unit page was visible.
- A successful response changes the indicator back to **Online** immediately.
- No additional network timer was added. The indicator reuses the existing initial `/status`, explicit refresh, actions and `/live` polling that already drive the visible motor position.
- Background behavior is unchanged: live polling is only performed while the device overview is visible and the app is in the foreground.

The TMC2209 UART indicator is intentionally separate. It describes ESP-to-TMC communication, not App-to-ESP reachability.
