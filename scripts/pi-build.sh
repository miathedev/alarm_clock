#!/usr/bin/env bash
#
# pi-build.sh - alternative to cross-compiling: build the app NATIVELY on the
# Pi (Debug) and pull the binary back to build/pi-device/ for local symbols.
#
# Slower per build than the cross-build, but zero sysroot/toolchain hassle
# and the binary is guaranteed to match the device. Used by the launch
# config "Pi: attach C++ (on-device build)".

set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"


echo "==> syncing app/ -> $TARGET:$PI_APP_DIR/app"
rsync_pi --delete "$REPO_ROOT/app/" "$TARGET:$PI_APP_DIR/app/"

echo "==> configuring + building on the Pi (Debug) ..."
ssh "${SSH_OPTS[@]}" "$TARGET" \
    "cd '$PI_APP_DIR' && cmake -B build -S app -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j\"\$(nproc)\""

mkdir -p "$REPO_ROOT/build/pi-device"
rsync_pi "$TARGET:$PI_APP_DIR/build/alarm-clock" "$REPO_ROOT/build/pi-device/alarm-clock"

echo "==> binary with symbols stored locally at build/pi-device/alarm-clock"
