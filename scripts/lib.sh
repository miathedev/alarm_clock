#!/usr/bin/env bash
# lib.sh: shared setup for the Pi helper scripts (source it, do not run it).
#
# Loads the Pi target from .vscode/settings.json (via pi-conf.sh) and defines
#   SSH_OPTS    ssh options as an array, SSH_CMD the same as one string for rsync -e
#   TARGET      user@host
#   ssh_run     run a command on the Pi
#   rsync_pi    rsync over the same ssh options
#   PI_ENV      environment the app needs on the Pi (besides QT_QPA_PLATFORM)

LIB_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
eval "$("$LIB_DIR/pi-conf.sh")"

SSH_BASE=(-p "$PI_SSH_PORT" -o StrictHostKeyChecking=accept-new -o ConnectTimeout=10)
SSH_OPTS=("${SSH_BASE[@]}")
SSH_CMD="ssh ${SSH_BASE[*]}"
TARGET="$PI_USER@$PI_HOST"

ssh_run() { ssh "${SSH_OPTS[@]}" "$TARGET" "$@"; }
rsync_pi() { rsync -az -e "$SSH_CMD" "$@"; }

PI_ENV="QT_QPA_EGLFS_HIDECURSOR=1 TZ=Europe/Berlin"
