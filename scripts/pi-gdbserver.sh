#!/usr/bin/env bash
#
# pi-gdbserver.sh - control a detached gdbserver running the app on the Pi.
#
#   ./scripts/pi-gdbserver.sh start [--qml] [--block] [--platform eglfs|offscreen] [--stop-kiosk]
#   ./scripts/pi-gdbserver.sh stop
#   ./scripts/pi-gdbserver.sh status
#   ./scripts/pi-gdbserver.sh log
#
#   --qml          also open the QML debug port on the app (-qmljsdebugger)
#   --block        make the app wait for a QML debugger connection before running
#   --platform     QT_QPA_PLATFORM for the debuggee (default: eglfs = the DSI
#                  display, use "offscreen" for headless debugging while the
#                  kiosk keeps running)
#   --stop-kiosk   stop kiosk.service first (EGLFS needs DRM master, which the
#                  kiosk container holds while running)
#
# VS Code attaches with launch config "Pi: attach C++ (gdbserver, ...)".

set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

CMD="${1:-start}"
[ $# -gt 0 ] && shift || true

PLATFORM=eglfs
QML=0
BLOCK=0
STOP_KIOSK=0
while [ $# -gt 0 ]; do
    case "$1" in
        --qml) QML=1 ;;
        --block) BLOCK=1 ;;
        --stop-kiosk) STOP_KIOSK=1 ;;
        --platform) PLATFORM="${2:?--platform needs a value}"; shift ;;
        *) echo "unknown flag: $1" >&2; exit 2 ;;
    esac
    shift
done


case "$CMD" in
    start)
        if [ "$STOP_KIOSK" = 1 ]; then
            ssh_run "sudo systemctl stop kiosk.service" || true
        fi
        # bracket trick: "[g]dbserver" does not match the remote sh -c's own cmdline
        ssh_run "pkill -f '[g]dbserver :$GDBSERVER_PORT' 2>/dev/null; mkdir -p '$PI_APP_DIR/bin'; true"

        APP_ARGS=""
        if [ "$QML" = 1 ]; then
            APP_ARGS="-qmljsdebugger=port:$QML_DEBUG_PORT,host:0.0.0.0"
            if [ "$BLOCK" = 1 ]; then
                APP_ARGS="$APP_ARGS,block"
            fi
        fi

        echo "==> starting gdbserver on $PI_HOST:$GDBSERVER_PORT (platform=$PLATFORM qml=$QML block=$BLOCK)"
        ssh_run "cd '$PI_APP_DIR' && rm -f gdbserver.log && \
nohup env QT_QPA_PLATFORM=$PLATFORM $PI_ENV \
gdbserver :$GDBSERVER_PORT --args ./bin/alarm-clock $APP_ARGS \
>gdbserver.log 2>&1 </dev/null &"

        for _ in $(seq 1 15); do
            if ssh_run "grep -q 'Listening on port' '$PI_APP_DIR/gdbserver.log' 2>/dev/null"; then
                echo "==> gdbserver is listening on $PI_HOST:$GDBSERVER_PORT - attach now (F5)"
                exit 0
            fi
            sleep 1
        done
        echo "WARN: no 'Listening on port' in gdbserver.log yet - inspect with: ./scripts/pi-gdbserver.sh log" >&2
        exit 1
        ;;
    stop)
        ssh_run "pkill -f '[g]dbserver :$GDBSERVER_PORT' 2>/dev/null; true"
        echo "==> gdbserver stopped"
        ;;
    status)
        ssh_run "pgrep -af '[g]dbserver' || echo 'gdbserver not running'"
        ;;
    log)
        ssh_run "tail -n 60 '$PI_APP_DIR/gdbserver.log' 2>/dev/null || echo '(no log yet)'"
        ;;
    *)
        echo "usage: $0 start|stop|status|log [--qml] [--block] [--platform P] [--stop-kiosk]" >&2
        exit 2
        ;;
esac
