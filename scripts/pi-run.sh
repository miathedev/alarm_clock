#!/usr/bin/env bash
#
# pi-run.sh - run the app directly on the Pi over SSH (outside the container,
# for a quick visual check or as QML-debug target).
#
#   ./scripts/pi-run.sh [--detach] [--qml] [--block] [--platform P] [--stop-kiosk]
#   ./scripts/pi-run.sh --kill
#
# Foreground (default) prints the app output in this terminal, Ctrl-C stops
# the app on the Pi. --detach runs it via nohup and logs to app.log on the Pi.

set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

DETACH=0
QML=0
BLOCK=0
STOP_KIOSK=0
KILL=0
PLATFORM=eglfs
while [ $# -gt 0 ]; do
    case "$1" in
        --detach) DETACH=1 ;;
        --qml) QML=1 ;;
        --block) BLOCK=1 ;;
        --stop-kiosk) STOP_KIOSK=1 ;;
        --kill) KILL=1 ;;
        --platform) PLATFORM="${2:?--platform needs a value}"; shift ;;
        *) echo "unknown flag: $1" >&2; exit 2 ;;
    esac
    shift
done


if [ "$KILL" = 1 ]; then
    # bracket trick: "[a]larm-clock" does not match the remote sh -c's own cmdline
    ssh_run "pkill -f '$PI_APP_DIR/bin/[a]larm-clock' 2>/dev/null; true"
    echo "==> app stopped on $PI_HOST"
    exit 0
fi

if [ "$STOP_KIOSK" = 1 ]; then
    ssh_run "sudo systemctl stop kiosk.service" || true
fi

APP_ARGS=""
if [ "$QML" = 1 ]; then
    APP_ARGS="-qmljsdebugger=port:$QML_DEBUG_PORT,host:0.0.0.0"
    if [ "$BLOCK" = 1 ]; then
        APP_ARGS="$APP_ARGS,block,services:DebugMessages,QmlDebugger,QmlInspector"
    fi
fi

if [ "$DETACH" = 1 ]; then
    ssh_run "cd '$PI_APP_DIR' && rm -f app.log && \
nohup env QT_QPA_PLATFORM=$PLATFORM $PI_ENV \
./bin/alarm-clock $APP_ARGS >app.log 2>&1 </dev/null &"
    echo "==> app started detached on $PI_HOST (log: $PI_APP_DIR/app.log, qml port: $QML_DEBUG_PORT)"
    echo "    attach with F5: 'Pi: attach QML (via ssh tunnel)' or '...(app started by task)'"
else
    echo "==> running app on $PI_HOST (platform=$PLATFORM, Ctrl-C to stop)"
    exec ssh "${SSH_OPTS[@]}" "$TARGET" \
        "cd '$PI_APP_DIR' && exec env QT_QPA_PLATFORM=$PLATFORM $PI_ENV ./bin/alarm-clock $APP_ARGS"
fi
