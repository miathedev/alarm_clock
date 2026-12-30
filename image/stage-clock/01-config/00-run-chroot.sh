#!/bin/bash
# Custom pi-gen stage "stage-clock" - runs inside the image chroot.
set -euo pipefail

# --------------------------------------------------------------------------
# Boot config: DRM/KMS is required for Qt EGLFS (GPU rendering).
# --------------------------------------------------------------------------
CONFIG=/boot/firmware/config.txt
[ -f "$CONFIG" ] || CONFIG=/boot/config.txt

cat >> "$CONFIG" <<'EOF'

# --- alarm-clock appliance -------------------------------------------------
dtoverlay=vc4-kms-v3d
# Waveshare 8.8" DSI panel (480x1920) + Goodix touch. The overlay ships with
# the trixie raspi-firmware package and requires vc4-kms-v3d. Pi 3B has only
# DSI1, which is the overlay default (no ,dsi0 needed). The panel's native
# mode is 480x1920 = PORTRAIT, the cmdline below pins video=DSI-1:480x1920@60,
# so no rotate= is needed (rotation normal = portrait, not landscape).
dtoverlay=vc4-kms-dsi-waveshare-panel-v2,8_8_inch_a
disable_overscan=1
# The panel backlight shows up under /sys/class/backlight (vc4-kms exposes it).
# the app writes it via BacklightService (container mounts it rw, see
# deploy/kiosk.service). If your panel needs an explicit device name, set
# ALARMCLOCK_BACKLIGHT_DEVICE=/sys/class/backlight/<name> in kiosk.service.
# --- I2S DAC (MAX98357A on GPIO18-21) ---------------------------------------
# Onboard audio off, so the DAC is the only ALSA card (default for Qt Multimedia).
# sdmode-pin=4: amp SD_MODE on GPIO4. The driver gates the amp with the stream
# (low = shutdown while idle), so no start/stop "plop" and the amp stays off when
# idle. SD_MODE high selects left-channel mode, so a mono sink does the downmix
# (see deploy/pulse.pa).
dtparam=i2s=on
dtparam=audio=off
dtoverlay=max98357a,sdmode-pin=4
EOF

# Pin the DSI panel mode to the native portrait resolution of the Waveshare
# 8.8" (480x1920). Without this, KMS may come up in another mode and the
# EGLFS window would NOT match the hardware resolution - the app window is
# hard-bound to 480x1920 (Main.qml), so the panel mode must be pinned too.
CMDLINE=/boot/firmware/cmdline.txt
[ -f "$CMDLINE" ] || CMDLINE=/boot/cmdline.txt
if ! grep -q "video=DSI-1" "$CMDLINE"; then
    # cmdline.txt must stay a single line: strip trailing whitespace, then
    # append the video= parameter at the end of that line.
    sed -i -e 's/[[:space:]]*$//' -e 's/$/ video=DSI-1:480x1920@60/' "$CMDLINE"
fi

# --------------------------------------------------------------------------
# NTP (decision: NTP-only, no RTC) - pool by default.
# The app reads /run/systemd/timesync/synchronized as its trust flag.
# --------------------------------------------------------------------------
mkdir -p /etc/systemd/timesyncd.conf.d
cat > /etc/systemd/timesyncd.conf.d/alarm-clock.conf <<'EOF'
[Time]
# Set your own NTP server here if you have one (e.g. your router).
NTP=de.pool.ntp.org
FallbackNTP=de.pool.ntp.org
EOF

# --------------------------------------------------------------------------
# SD-wear: volatile journald only.
# --------------------------------------------------------------------------
mkdir -p /etc/systemd/journald.conf.d
cat > /etc/systemd/journald.conf.d/alarm-clock.conf <<'EOF'
[Journal]
Storage=volatile
RuntimeMaxUse=16M
EOF

# --------------------------------------------------------------------------
# Pin kernel/firmware: the DSI display driver must not drift.
# --------------------------------------------------------------------------
# trixie package names: linux-image-rpi-v8 = Pi 3B kernel, raspi-firmware =
# bootloader + device-tree overlays (waveshare panel, max98357a).
apt-mark hold linux-image-rpi-v8 2>/dev/null || true
apt-mark hold raspi-firmware 2>/dev/null || true

# --------------------------------------------------------------------------
# App directory + kiosk systemd unit.
# --------------------------------------------------------------------------
# data/sounds is the default alarm sound folder (AppConfig::soundFolder), so
# ship it in the image. Without it the picker falls back to an empty location.
mkdir -p /opt/alarm-clock/data/sounds

# The unit file itself is installed by 00-run.sh (copied from deploy/kiosk.service).

systemctl enable kiosk.service

# GPIO: trixie ships no pigpiod anymore - python3-rpi-lgpio (installed above)
# is used directly for piezo alarm tones later, no daemon to enable.
