#!/usr/bin/env bash
#
# pi-tunnel.sh - detached ssh port-forward from this machine to the Pi.
#
#   ./scripts/pi-tunnel.sh start   # forwards qmlDebugPort AND gdbserverPort
#   ./scripts/pi-tunnel.sh stop
#   ./scripts/pi-tunnel.sh status
#
# With the tunnel up, the QML debugger on the Pi is reachable at 127.0.0.1
# (launch config "Pi: attach QML (via ssh tunnel)"). This is also the safer
# option for the gdbserver port: it never needs to be exposed on the LAN.
# Pid/log live in .vscode/local/ (gitignored).

set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

CMD="${1:-status}"
LOCAL_DIR="$REPO_ROOT/.vscode/local"
PIDFILE="$LOCAL_DIR/pi-tunnel.pid"
LOGFILE="$LOCAL_DIR/pi-tunnel.log"
mkdir -p "$LOCAL_DIR"

SSH_OPTS+=(-o ExitOnForwardFailure=yes -o ServerAliveInterval=30 -o ServerAliveCountMax=3)

# pidfile alive AND really our ssh (guards against pid reuse)
tunnel_alive() {
    [ -f "$PIDFILE" ] || return 1
    local pid
    pid="$(cat "$PIDFILE" 2>/dev/null)" || return 1
    kill -0 "$pid" 2>/dev/null && grep -q ssh "/proc/$pid/cmdline" 2>/dev/null
}

case "$CMD" in
    start)
        if tunnel_alive; then
            echo "==> tunnel already running (pid $(cat "$PIDFILE"))"
            exit 0
        fi
        echo "==> starting ssh tunnel: localhost:$QML_DEBUG_PORT + localhost:$GDBSERVER_PORT -> $PI_HOST"
        nohup ssh "${SSH_OPTS[@]}" -N \
            -L "$QML_DEBUG_PORT:localhost:$QML_DEBUG_PORT" \
            -L "$GDBSERVER_PORT:localhost:$GDBSERVER_PORT" \
            "$TARGET" >"$LOGFILE" 2>&1 </dev/null &
        echo $! > "$PIDFILE"
        # ssh -N gives no ready signal, so poll for up to 5 s instead of one blind sleep.
        for _ in 1 2 3 4 5 6 7 8 9 10; do
            sleep 0.5
            tunnel_alive || break
            (exec 3<>"/dev/tcp/127.0.0.1/$GDBSERVER_PORT") 2>/dev/null && break
        done
        if tunnel_alive; then
            echo "==> tunnel up (pid $(cat "$PIDFILE"), log: $LOGFILE)"
        else
            echo "ERROR: tunnel died immediately - see $LOGFILE" >&2
            exit 1
        fi
        ;;
    stop)
        if tunnel_alive; then
            kill "$(cat "$PIDFILE")" 2>/dev/null || true
            rm -f "$PIDFILE"
            echo "==> tunnel stopped"
        else
            rm -f "$PIDFILE"
            echo "==> no tunnel running"
        fi
        ;;
    status)
        if tunnel_alive; then
            echo "==> tunnel running (pid $(cat "$PIDFILE"))"
        else
            echo "==> tunnel not running"
        fi
        ;;
    *)
        echo "usage: $0 start|stop|status" >&2
        exit 2
        ;;
esac
