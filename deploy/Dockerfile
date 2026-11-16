# syntax=docker/dockerfile:1
#
# Alarm-clock container image (target: linux/arm64, Raspberry Pi 3B).
# Build context = repo root:  docker build -f deploy/Dockerfile -t alarm-clock:latest .
#
# Runs the Qt 6 Quick app on EGLFS (DRM/KMS, no X11/Wayland). The container
# needs /dev/dri (DRM master), /dev/input, /dev/snd (audio - SoundService) and
# /sys/class/backlight mounted rw (panel backlight PWM - see kiosk.service).

FROM debian:trixie-slim AS build

ENV DEBIAN_FRONTEND=noninteractive
COPY deploy/build-deps.txt /tmp/build-deps.txt
RUN apt-get update \
    && grep -v '^#' /tmp/build-deps.txt | xargs apt-get install -y --no-install-recommends \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY app/ .
RUN cmake -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build -j"$(nproc)"


FROM debian:trixie-slim

ENV DEBIAN_FRONTEND=noninteractive \
    QT_QPA_PLATFORM=eglfs \
    QT_QPA_EGLFS_HIDECURSOR=1 \
    TZ=Europe/Berlin

# Runtime libraries: Qt 6 Quick + QML modules + GL/EGL for the VC4 GPU +
# Qt Multimedia (SoundService: alarm sounds / internet radio).
# NOTE (trixie / Qt 6.8): the EGLFS platform plugin ships in
# qt6-qpa-plugins (on bookworm / Qt 6.4 it was inside libqt6gui6, but the
# app needs QTimeZone::UTC = Qt 6.5+). If a QML module is reported missing, add
# the matching qml6-module-* package here.
# Qt 6.8 plays media through its FFmpeg backend (libffmpegmediaplugin.so is the
# only plugin in qt6/plugins/multimedia of this image), libqt6multimedia6 pulls
# in the FFmpeg libraries, PulseAudio (below) is the audio output.
RUN apt-get update && apt-get install -y --no-install-recommends \
        libqt6core6 \
        libqt6gui6 \
        qt6-qpa-plugins \
        libqt6multimedia6 \
        qml6-module-qtqml \
        qml6-module-qtquick \
        qml6-module-qtquick-window \
        qml6-module-qt-labs-folderlistmodel \
        libegl1 \
        libgl1 \
        libgles2 \
        libgbm1 \
        fonts-dejavu-core \
        tzdata \
        ca-certificates \
        pulseaudio \
        pulseaudio-utils \
    && rm -rf /var/lib/apt/lists/*

COPY --from=build /src/build/alarm-clock /usr/local/bin/alarm-clock
COPY deploy/entrypoint.sh /usr/local/bin/entrypoint.sh
COPY deploy/pulse.pa /etc/pulse/alarm-clock.pa
# Desktop file: main.cpp sets desktopFileName("alarm-clock.desktop") so the
# Wayland portal / WM_CLASS resolve a real app info (without this file Qt
# logs "Failed to register with host portal ... App info not found").
COPY deploy/alarm-clock.desktop /usr/share/applications/alarm-clock.desktop
# Default alarm sound also as a REAL file (fallback if qrc playback ever
# misbehaves on the Pi - pick it in the FileBrowser under
# /usr/share/alarm-clock/sounds, the embedded qrc:/sounds/alarm.wav is the
# primary default).
COPY --from=build /src/sounds/alarm.wav /usr/share/alarm-clock/sounds/alarm.wav
# Rain sounds (CC0, see sounds/rain/SOURCES.md) for the rain widget. Own files
# go to /data/rain on the device.
COPY sounds/rain /usr/share/alarm-clock/rain
RUN chmod +x /usr/local/bin/entrypoint.sh /usr/local/bin/alarm-clock

WORKDIR /app
ENTRYPOINT ["/usr/local/bin/entrypoint.sh"]
