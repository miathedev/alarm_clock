#!/bin/sh
# entrypoint.sh: Container entrypoint: starts the private PulseAudio server, then the app.
set -e

echo "[alarm-clock] starting with QT_QPA_PLATFORM=${QT_QPA_PLATFORM:-eglfs}"

# EGLFS requires DRM master: the container must get /dev/dri passed through
# (see kiosk.service). /dev/input provides the touch
# device via evdev/libinput.

# Audio: Qt's only audio backend here is PulseAudio, so run a private server
# (system mode - it refuses to run as root otherwise) that plays to the ALSA
# DAC. Needs /dev/snd (see kiosk.service). Skipped without sound hardware.
if [ -d /dev/snd ] && [ -z "${ALARMCLOCK_NO_PULSE:-}" ]; then
    mkdir -p /run/pulse && chown pulse:pulse /run/pulse
    pulseaudio --system --daemonize=yes --disallow-exit --exit-idle-time=-1 \
        --realtime=no --disable-shm=yes -n -F /etc/pulse/alarm-clock.pa \
        || echo "[alarm-clock] WARNING: pulseaudio failed to start - no sound"
    for _ in 1 2 3 4 5 6 7 8 9 10; do [ -S /run/pulse/native ] && break; sleep 0.5; done
    export PULSE_SERVER=unix:/run/pulse/native
fi

exec /usr/local/bin/alarm-clock "$@"
