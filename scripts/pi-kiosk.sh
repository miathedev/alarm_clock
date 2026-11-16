#!/usr/bin/env bash
#
# pi-kiosk.sh - control the kiosk.service (the production container) on the Pi.
#
#   ./scripts/pi-kiosk.sh stop|start|restart|status
#
# Stop the kiosk before running/debugging the app directly on the console
# (EGLFS needs DRM master, which the kiosk container holds while running).

set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

CMD="${1:-status}"
case "$CMD" in
    stop|start|restart|status) ;;
    *) echo "usage: $0 stop|start|restart|status" >&2; exit 2 ;;
esac


if [ "$CMD" = "status" ]; then
    ssh "${SSH_OPTS[@]}" "$TARGET" "systemctl is-active kiosk.service; systemctl status kiosk.service --no-pager -n 5 || true"
else
    ssh "${SSH_OPTS[@]}" "$TARGET" "sudo systemctl $CMD kiosk.service"
    echo "==> kiosk.service $CMD"
fi
