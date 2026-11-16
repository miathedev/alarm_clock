#!/usr/bin/env bash
#
# pi-setup-dev.sh - one-time setup ON the Pi (run once per device/image).
#
# Installs everything needed for development/debugging directly on the
# device (NOT needed when the app only runs inside the kiosk container):
#   * Qt6 dev headers/libs + QML runtime modules + EGL/GBM (for EGLFS)
#   * build tools (cmake, ninja, gcc)        -> for "build on device"
#   * gdbserver / gdb                        -> for remote C++ debugging
#   * rsync                                  -> for sysroot fetch + deploy
#
# After this, run ./scripts/fetch-sysroot.sh on the HOST (cross-compile path).

set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"


echo "==> installing dev packages on $TARGET (sudo password may be required)"
# The shared package list (deploy/build-deps.txt) plus the Pi-only extras.
PACKAGES="$(grep -v '^#' "$REPO_ROOT/deploy/build-deps.txt" | tr '\n' ' ') libdrm2 fonts-dejavu-core tzdata gdbserver gdb rsync"
ssh "${SSH_OPTS[@]}" "$TARGET" bash -s -- "$PACKAGES" <<'REMOTE'
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
sudo apt-get update
# ssh joins its arguments into one command line, so the packages arrive as separate words
sudo apt-get install -y --no-install-recommends "$@"
REMOTE

echo "==> Qt version on the Pi:"
ssh "${SSH_OPTS[@]}" "$TARGET" 'qmake6 -query QT_VERSION 2>/dev/null || echo unknown'
echo "==> done. Next (on the host): ./scripts/fetch-sysroot.sh"
