# Remote debugging on the Raspberry Pi

Two debuggers are wired up in `.vscode/launch.json`:

| Layer | Mechanism | Launch config |
|---|---|---|
| C++ (TimeService, main) | `gdbserver` on the Pi, `cppdbg` attach from VS Code | `Pi: attach C++ (gdbserver, auto deploy+start)` |
| QML/JS (Main.qml) | app started with `-qmljsdebugger=port:...,host:...`, Qt Qml extension attaches over TCP | `Pi: attach QML (via ssh tunnel)` / `(app started by task)` |
| Both at once | compound launch | `Pi: C++ + QML (gdbserver + qmljsdebugger)` |

```
+--------------- VS Code (host / dev container) ---------------+
|  gdb --TCP :2345--> gdbserver on Pi --> alarm-clock (arm64)  |  C++
|  qt-qml ext -TCP :3768--> qmljsdebugger inside the app        |  QML
|  (or ssh -L tunnel: 127.0.0.1:3768 -> Pi:3768)                 |
+---------------------------------------------------------------+
```

## 0. One-time setup

```bash
# 0a. SSH key auth to the Pi (recommended; password also works but is
#     annoying in scripts):
ssh-copy-id -p 22 clock@alarm-clock.local     # FIRST_USER_NAME=clock, see image/build-image.sh

# 0b. Edit the Pi target once in .vscode/settings.json:
#       "alarmclock.piHost": "alarm-clock.local"   (or the Pi's IP)
#     everything else (user "clock", ports 2345/3768, app dir) has sane defaults

# 0c. Install dev packages + gdbserver ON the Pi (once per image):
./scripts/pi-setup-dev.sh

# 0d. Cross-compile path only: fetch the arm64 sysroot from the Pi
#     (after every apt upgrade on the Pi, so Qt versions don't drift):
./scripts/fetch-sysroot.sh
sudo apt install gcc-aarch64-linux-gnu g++-aarch64-linux-gnu   # on the host
```

Two build strategies are supported:

| Strategy | Command | When |
|---|---|---|
| **Cross-compile on host** (fast iteration) | `cmake --preset rpi && cmake --build --preset rpi`, then `./scripts/pi-deploy.sh` | default, needs sysroot (0d) + host Qt6 for build tools (auto-detected as `QT_HOST_PATH`) |
| **Build on the Pi** (zero toolchain setup) | `./scripts/pi-build.sh` | slower per build, but always matches the device exactly, binary with symbols is pulled back to `build/pi-device/` |

## 1. C++ remote debugging (gdbserver) - the one-press flow

```bash
cmake --preset rpi && cmake --build --preset rpi   # host cross-build (Debug, symbols)
```

Then in VS Code: **F5 -> `Pi: attach C++ (gdbserver, auto deploy+start)`**

The `preLaunchTask` (`pi: deploy + gdbserver (qml on)`) does:

```
1. ./scripts/pi-deploy.sh                      # rsync build/rpi/app/alarm-clock -> Pi:~/alarm-clock/bin/
2. ./scripts/pi-gdbserver.sh start --qml --stop-kiosk
     -> ssh: sudo systemctl stop kiosk.service   # EGLFS needs DRM master
     -> ssh: gdbserver :2345 --args ./bin/alarm-clock -qmljsdebugger=port:3768,host:0.0.0.0
       (detached, log at ~/alarm-clock/gdbserver.log on the Pi)
3. wait until the log says "Listening on port 2345"
```

...and VS Code attaches: `gdb -> target remote alarm-clock.local:2345` with the
local `build/rpi/app/alarm-clock` as symbol file. Set breakpoints in
`app/src/*.cpp` before/after attaching - they map because the cross-build
embeds the host source paths (plus `sourceFileMap`/`directory` fallbacks in
the launch config). Prefer the tunnel variant
(`Pi: attach C++ (via ssh tunnel)`, `127.0.0.1:2345` - `pi-tunnel.sh` forwards
both debug ports) when the Pi should not expose the port on the LAN.

Manual equivalent:

```bash
./scripts/pi-gdbserver.sh start --stop-kiosk        # start target side
# then F5 with a config that has no preLaunchTask, or:
gdb -ex "target remote alarm-clock.local:2345" ./build/rpi/app/alarm-clock
```

Useful target-side commands:

```bash
./scripts/pi-gdbserver.sh status|log|stop
./scripts/pi-run.sh --stop-kiosk                    # run the app WITHOUT gdb (visual check)
./scripts/pi-run.sh --kill                          # stop a detached app
./scripts/pi-kiosk.sh start                         # restart the production kiosk afterwards
```

### On-device build variant

F5 -> `Pi: attach C++ (on-device build)` runs `pi: build on device + gdbserver`
(`./scripts/pi-build.sh` syncs `app/` to the Pi, builds there natively, pulls
the binary back to `build/pi-device/alarm-clock`, then starts gdbserver).
`sourceFileMap` maps `~/alarm-clock/app` on the Pi to the workspace.

## 2. QML / JavaScript remote debugging (qmljsdebugger)

Two prerequisites:

1. **The binary must be built with `QT_QML_DEBUG`** - a plain CMake Debug build
   does *not* define it (unlike qmake), and without it `-qmljsdebugger` is a
   silent no-op. `app/CMakeLists.txt` therefore adds
   `$<$<CONFIG:Debug>:QT_QML_DEBUG>` automatically for Debug builds (both the
   host cross-build and the on-device build via `pi-build.sh`). Verify on the
   Pi: the app prints `QML debugging is enabled.` on stderr and the port
   listens (`ss -tlnp | grep 3768`).
2. **The app must be started with the QML debug services enabled:**

```bash
# app listens on all interfaces, waits for a debugger (block) before running:
./scripts/pi-run.sh --detach --qml --block --stop-kiosk
# equivalent on the Pi:
QT_QPA_PLATFORM=eglfs ./bin/alarm-clock \
    -qmljsdebugger=port:3768,host:0.0.0.0,block,services:DebugMessages,QmlDebugger,QmlInspector
```

Attach from VS Code (Qt Qml extension, `theqtcompany.qt-qml`):

- **F5 -> `Pi: attach QML (app started by task)`** - preLaunchTask starts the
  app detached with `--qml --block`, then attaches to `alarm-clock.local:3768`.
- **F5 -> `Pi: attach QML (via ssh tunnel)`** - preLaunchTask starts
  `./scripts/pi-tunnel.sh start` (`ssh -N -L 3768:localhost:3768 ...`, detached,
  pid in `.vscode/local/pi-tunnel.pid`), then attaches to `127.0.0.1:3768`.
  Prefer this when the Pi is not directly routable or you don't want the
  debug port exposed on the LAN.

Breakpoints in `app/qml/Main.qml`, JS expression evaluation and the QML
inspector all work through the attach session.

## 3. C++ + QML simultaneously

F5 -> compound **`Pi: C++ + QML (gdbserver + qmljsdebugger)`**: gdbserver starts
the app *with* the `-qmljsdebugger` argument (task `pi: gdbserver start (qml
debug on)`), the C++ attach connects to :2345, the QML attach (via tunnel) to
:3768. Both debug sessions share one app process.

## 4. Headless debugging on the Pi (no display needed)

If the kiosk should keep running (or the display is busy), debug offscreen:

```bash
./scripts/pi-gdbserver.sh start --platform offscreen     # kiosk may keep running
# or: ./scripts/pi-run.sh --platform offscreen
```

## 5. Troubleshooting

| Symptom | Cause / fix |
|---|---|
| `Connection refused` on :2345 | gdbserver not started -> run `./scripts/pi-gdbserver.sh start` / check `./scripts/pi-gdbserver.sh log`, Pi reachable? `ping alarm-clock.local` |
| gdbserver starts, app exits instantly | EGLFS/DRM busy -> `--stop-kiosk`, or missing runtime libs -> `./scripts/pi-setup-dev.sh`, log: `~/alarm-clock/gdbserver.log` |
| Breakpoints "unbound" / no source mapping | binary on the Pi is stale -> re-deploy after every rebuild (`pi-deploy.sh`), cross-build embeds host paths, on-device build uses `sourceFileMap` in launch.json |
| gdb shows wrong arch / "not in executable format" | `program` in launch.json must point at the **arm64** binary (`build/rpi/...` or `build/pi-device/...`), not the host build, host gdb handles aarch64 targets fine over `target remote` |
| QML attach: `Connection refused` on :3768 | app was not started with `-qmljsdebugger` -> use the launch configs with preLaunchTask, or `pi-run.sh --qml`, port from settings: `alarmclock.qmlDebugPort` |
| QML breakpoints not hit | binary lacks `QT_QML_DEBUG` (only Debug builds get it via CMakeLists - check stderr for `QML debugging is enabled.`), `block` only waits at startup - attach quickly or drop `--block` |
| `alarm-clock.local` doesn't resolve (dev container) | Docker bridge has no mDNS - use the Pi's IP in `alarmclock.piHost`, or the container's `runArgs: ["--network","host"]` |
| mDNS `alarm-clock.local` doesn't resolve | use the Pi's IP in `alarmclock.piHost`, or install `libnss-mdns`/avahi on the host |
| cross-build: `Sysroot not found` | run `./scripts/fetch-sysroot.sh` (after `pi-setup-dev.sh`) |
| cross-build: cannot run moc/qmlcachegen | no host Qt6 found -> install `qt6-base-dev qt6-declarative-dev` on the host (auto-detected as `QT_HOST_PATH`) or set `-DQT_HOST_PATH=/usr`, or use qemu-user-static + binfmt |
| cross-build: Qt6 cmake packages not found | sysroot stale -> re-run `fetch-sysroot.sh`, Qt6 cmake configs live in `sysroot/usr/lib/aarch64-linux-gnu/cmake/Qt6` |
| cross-build: linker can't find `-lQt6Quick` | `CMAKE_SYSROOT` must point at the fetched sysroot - it does via `cmake/rpi-aarch64.toolchain.cmake`, check `RPI_SYSROOT` override |

## 6. Security note

`gdbserver` and the QML debug port have **no authentication** - anyone who can
reach the port can control the process. Keep the Pi on a trusted LAN, or use
the ssh tunnel (`pi-tunnel.sh`) so the ports are only reachable via SSH, and
never forward these ports beyond your network.
