# Hardware & HIL checklist

Current wiring: D1 mini D5/GPIO14 -> servo signal; separate regulated
servo power, shared GND with D1 mini USB ground. Blue onboard LED D4/GPIO2
is an active-low WLAN heartbeat (brief OFF pulse every 3 seconds when
connected). Do not power a motor from the 3V3 rail.

**Mechanical acceptance (not yet performed):**

1. Servo horn removed: verify center and commanded ±90° mapping against the
   actual datasheet/mechanical travel, with a suitable servo supply.
2. Mount horn and load only after checking cable clearance and stops;
   never use software limits as substitutes for physical cable protection.
3. Observe start/stop, manual, feed, calibration abort and motor-off behavior.
4. Live-edit 1..6 zones and verify ordered boundaries / no discontinuities.
5. Reboot and power-cycle (including manual reposition while power off);
   verify safe operation and no unintended large reattachment jump.
6. Run continuous motion with Wi-Fi/HTTP polling and EEPROM writes; measure
   PWM timing with logic analyzer/oscilloscope if available.
7. Check EEPROM interruption/power-loss, AP channel change, 10-minute timeout,
   NTP drift, OTA success/failure and USB recovery.
8. Record current, temperature, startup behavior and worst-case servo load.

**Future stepper breakout set:** TMC2209 STEP/DIR (+ UART diagnostics),
AS5600 I2C at **output shaft**, diametric magnet, mechanical bearing and
hard stops, suitable separate motor supply. For an ESP32-C3-MINI board,
reserve pins for STEP/DIR/EN, I2C SDA/SCL, UART, optional limit switches,
service button, and debug serial. Exact pins/components depend on motor
current/torque selection and enclosure.

`ReefMotor` abstraction is compiled and tested with a simulated encoder
stepper, but it does not replace the electrical and mechanical HIL tests.
