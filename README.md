# Alarm Clock

Bedside alarm clock for a Raspberry Pi with a portrait touch display. Qt 6 / QML
app rendered straight to the GPU (EGLFS, no X11/Wayland), shipped as an arm64
Docker container and started by systemd. A pi-gen config builds the matching OS
image.

Features: clock, alarms (any weekdays, own sound or built-in beep), weather
([Open-Meteo](https://open-meteo.com)), internet radio
([radio-browser.info](https://www.radio-browser.info)), RSS headlines, rain
sounds with timer, volume and brightness settings (day/night schedule, optional
screen off at night), sleep mode. Widgets can be shown or hidden on the device.

<p align="center"><img src="img/clock.JPG" alt="The finished alarm clock" width="320"></p>

## Parts list

| Part | Notes |
|------|-------|
| Raspberry Pi 3 Model B | |
| [Waveshare 8.8" DSI touch display A](https://www.waveshare.com/wiki/8.8-DSI-TOUCH-A) | 480x1920, capacitive touch, software backlight |
| MAX98357A I2S amplifier board | BCLK -> GPIO18, LRCLK -> GPIO19, DIN -> GPIO21, SD -> GPIO4 |
| Small speaker, 4 ohm | connected to the amplifier |
| microSD card, 16 GB or more | |
| 5 V power supply, 2.5 A or more | |
| 3D-printed case | see [Case](#case) |

## Case

The enclosure is 3D printed and can be found in [case/](case/)
## Quick start

Desktop build (Debian trixie / Ubuntu 24.04+ with Qt 6.8 or newer):

```bash
cmake --preset default && cmake --build --preset default
ctest --preset default
QT_QPA_PLATFORM=xcb build/default/app/alarm-clock   # or wayland / offscreen
```

On the Pi:

```bash
./image/build-image.sh                      # OS image (pi-gen, needs Docker), flash it
docker buildx build --platform linux/arm64 -f deploy/Dockerfile -t alarm-clock:latest .
docker save alarm-clock:latest | ssh clock@<pi> sudo docker load
ssh clock@<pi> sudo systemctl restart kiosk
```

Set `FIRST_USER_PASS` (and ideally an SSH key) in `image/build-image.sh` before
building. Details: [image/README.md](image/README.md).

## Quality gate

A git hook runs secret scan (gitleaks), IP/typography/header checks and the
commit message style. Enable once per clone: `git config core.hooksPath .githooks`.

## Layout

```
app/        Qt app: src/ (services, C++), qml/ (UI), sounds/, fonts/
tests/      Qt Test suites (services + offscreen QML integration)
sounds/     rain recordings (CC0), see sounds/rain/SOURCES.md
deploy/     Dockerfile, kiosk.service, audio setup
image/      pi-gen stage for the OS image
scripts/    helpers for remote deploy and debugging
pre-commit.sh, .githooks/   quality gate
docs/       development and remote debugging
```

The services are wired in `app/src/main.cpp` and exposed to QML as context
properties. Design tokens live in `app/qml/Theme.qml`.

## Data and configuration

State lives in `/data` inside the container (mounted from
`/opt/alarm-clock/data` on the Pi): `alarms.json`, `layout.json` (widgets and
settings), optional `sounds/` and `rain/` folders with your own audio files.

| Variable | Purpose |
|----------|---------|
| `ALARMCLOCK_SOUND_FOLDER` | start folder of the sound picker |
| `ALARMCLOCK_RAIN_DIR` | extra rain sounds |
| `ALARMCLOCK_BACKLIGHT_DEVICE` | backlight device, default auto-detected |
| `ALARMCLOCK_IDLE_TIMEOUT_SEC` | screen blank after idle, default 300, 0 = off |
| `ALARMCLOCK_SHOT_DIR` | debug: creating `shot.trigger` there saves `shot.png` of the UI |

## License

MIT, see [LICENSE](LICENSE). Rain sounds are CC0 (sources in
`sounds/rain/SOURCES.md`). Font Awesome Free in `app/fonts/` keeps its own
license (`app/fonts/OFL.txt`).
