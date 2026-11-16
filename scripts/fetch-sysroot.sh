#!/usr/bin/env bash
#
# fetch-sysroot.sh - fetch the arm64 sysroot from the Pi into ./sysroot/
# (gitignored), so the host can cross-compile against the EXACT target
# libraries, including Qt6 and its CMake package configs.
#
# Run once after scripts/pi-setup-dev.sh, and again after apt upgrades on
# the Pi (Qt6 version drift between host compiler defaults and target libs
# is the classic cross-build breakage).

set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

SYSROOT="$REPO_ROOT/sysroot"

mkdir -p "$SYSROOT/usr" "$SYSROOT/lib"

echo "==> fetching /usr/include ..."
rsync_pi --delete "$TARGET:/usr/include/" "$SYSROOT/usr/include/"

echo "==> fetching /usr/lib/aarch64-linux-gnu (libs, Qt6 cmake configs, crt) ..."
rsync_pi --delete "$TARGET:/usr/lib/aarch64-linux-gnu/" "$SYSROOT/usr/lib/aarch64-linux-gnu/"

echo "==> fetching /lib/aarch64-linux-gnu (dynamic loader) ..."
rsync_pi --delete "$TARGET:/lib/aarch64-linux-gnu/" "$SYSROOT/lib/aarch64-linux-gnu/"

# The compiler looks the loader up at <sysroot>/lib/ld-linux-aarch64.so.1
# (merged-usr: /usr/lib/ld-linux-aarch64.so.1) - fetch whichever exists.
echo "==> fetching dynamic loader symlink ..."
rsync_pi "$TARGET:/lib/ld-linux-aarch64.so.1" "$SYSROOT/lib/" 2>/dev/null \
    || rsync_pi "$TARGET:/usr/lib/ld-linux-aarch64.so.1" "$SYSROOT/lib/" 2>/dev/null \
    || echo "WARN: no ld-linux-aarch64.so.1 found on the Pi"

# Non-multiarch CMake package configs (rare, but keeps find_package complete).
echo "==> fetching /usr/lib/cmake (if present) ..."
rsync_pi --delete "$TARGET:/usr/lib/cmake/" "$SYSROOT/usr/lib/cmake/" 2>/dev/null || true

echo "==> sysroot ready at $SYSROOT ($(du -sh "$SYSROOT" | cut -f1))"
echo "    build with: cmake --preset rpi && cmake --build --preset rpi"
