# Development from Git Bash (no VS Code required)

## Board builds

```bash
cd /c/GIT_JB/reefsweep-m2-m3-web
bash scripts/pio.sh --version
bash scripts/pio.sh run -e d1_mini
```

Optional C3 reference build (platform installation may take substantial time):

```bash
bash scripts/pio.sh run -e esp32_c3_devkitm1
```

The C3 profile only tests the portable build architecture; it does NOT output
motor PWM and it currently does NOT host the same web UI.

## Native tests

If GCC and CMake are installed:

```bash
bash scripts/host-tests.sh
bash scripts/check-cpp.sh
```

Alternatively `bash scripts/test-all.sh` runs both and optionally validates
browser JS if Node.js and Python 3 are also installed.

## Upload to ESP8266

```bash
bash scripts/pio.sh device list
bash scripts/pio.sh run -e d1_mini -t upload
bash scripts/pio.sh device monitor -b 115200 --eol LF --echo
```

For explicit COM-port upload add `--upload-port COM7` to `pio run -t upload`
(substitute the detected port).

## Git workflow after hardware validation

1. Run tests and target cross-build.
2. Commission the physical servo with the test plan.
3. Commit M2/M3 source only; do not commit `.pio`, build outputs or secrets.
4. Tag accepted software baselines, e.g. `m3-web-0.3.0` only **after** a
   successful physical test; this ZIP alone is not a hardware release.
5. Feature branches `feature/flow-profiles`, `feature/stepper-hardware`,
   `feature/ha-integration`; retain servo test branch for reproductions.

Do not push to GitHub unless explicitly requested. No project source is
changed remotely by this package.
