#!/usr/bin/env bash
#
# pi-deploy.sh - deploy the host cross-build to the Pi.
#
#   ./scripts/pi-deploy.sh                 # deploys build/rpi/app/alarm-clock
#   ./scripts/pi-deploy.sh path/to/binary  # or an explicit binary
#
# The binary keeps its debug symbols (Debug build) so VS Code can attach
# via gdbserver (.vscode/launch.json: "Pi: attach C++ ...").

set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

SRC="${1:-$REPO_ROOT/build/rpi/app/alarm-clock}"
if [ ! -f "$SRC" ]; then
    echo "ERROR: $SRC not found - cross-build first:" >&2
    echo "  cmake --preset rpi && cmake --build --preset rpi" >&2
    exit 1
fi


ssh "${SSH_OPTS[@]}" "$TARGET" "mkdir -p '$PI_APP_DIR/bin'"
rsync_pi \
    "$SRC" "$TARGET:$PI_APP_DIR/bin/alarm-clock"

echo "==> deployed $SRC -> $TARGET:$PI_APP_DIR/bin/alarm-clock ($(du -h "$SRC" | cut -f1), symbols kept)"
