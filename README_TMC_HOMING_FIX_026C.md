# ReefSweep 026C - TMC2209 StallGuard/Homing correction

- Corrects StallGuard4 free/stall gating to the TMC2209 comparison rule: `SG_RESULT <= 2 * SGTHRS` means stall.
- Removes the former arbitrary `+20` free-running margin that prevented the measured NEMA11 setup from ever becoming referenceable.
- Requires three consecutive free samples before stall detection and three consecutive stall samples before accepting the mechanical stop.
- Adds serial homing diagnostics (`steps`, `SG_RESULT`, compare limit, min/max and free-state).
- Returns `SG_THRESHOLD_NO_FREE_MARGIN` when the configured threshold is too sensitive for the observed free-running values.
- Fresh-install starting default is now SGTHRS=5. Existing saved values are preserved; set them manually when testing.

For the currently measured motor (free SG_RESULT around 22-30), start with SGTHRS 5. If no stall is detected, use the serial log to tune it per the TMC2209 datasheet.
