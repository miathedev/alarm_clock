#!/usr/bin/env bash
#
# Builds the "alarm-clock" appliance image with pi-gen, the official
# Raspberry Pi OS image builder:
#   https://github.com/RPi-Distro/pi-gen
#
# Requirements on the build host:
#   * Docker (build-docker.sh runs a privileged container: loop mounts,
#     qemu binfmt for arm64-on-amd64)
#   * git
#
# Output: pi-gen-work/pigen/deploy/image_*-alarm-clock.img.xz
#
set -euo pipefail

# --- Config ---------------------------------------------------------------
PI_GEN_REPO="https://github.com/RPi-Distro/pi-gen.git"
PI_GEN_REF="arm64"              # 64-bit images are built from the arm64 branch
PI_GEN_SHA="ac7da68984dee90bee0e581a3dd2af067ec824bd"   # pinned commit of that branch

# Change on first use!
FIRST_USER_PASS="change-me-on-first-boot"

# Put your SSH public key here (recommended over password SSH)
# FIRST_SSH_KEY="ssh-ed25519 AAAA... me@host"

STAGE_DIR="$(cd "$(dirname "$0")" && pwd)/stage-clock"
WORKDIR="${WORKDIR:-$(pwd)/pi-gen-work}"

# --- Bootstrap pi-gen ------------------------------------------------------
# Earlier results live in $WORKDIR/pigen/deploy: keep them, only the checkout is renewed.
if [ -d "$WORKDIR/pigen/deploy" ] && [ -n "$(ls -A "$WORKDIR/pigen/deploy")" ]; then
    mv "$WORKDIR/pigen/deploy" "$WORKDIR/deploy-$(date +%Y%m%d-%H%M%S)"
fi
rm -rf "$WORKDIR/pigen"
mkdir -p "$WORKDIR/pigen"
git -C "$WORKDIR/pigen" init -q
git -C "$WORKDIR/pigen" fetch -q --depth 1 "$PI_GEN_REPO" "$PI_GEN_SHA"
git -C "$WORKDIR/pigen" checkout -q FETCH_HEAD

# Register QEMU binfmt handlers (no-op on native arm64 hosts).
docker run --privileged --rm tonistiigi/binfmt --install arm64 >/dev/null 2>&1 \
    || echo "WARN: binfmt registration failed (fine on native arm64 hosts)"

# Drop the custom stage in after stage2 (= Raspberry Pi OS Lite).
cp -r "$STAGE_DIR" "$WORKDIR/pigen/stage-clock"
# The kiosk unit is shared with manual installs (single source of truth).
mkdir -p "$WORKDIR/pigen/stage-clock/01-config/files"
cp "$STAGE_DIR/../../deploy/kiosk.service" "$WORKDIR/pigen/stage-clock/01-config/files/kiosk.service"

# stage-clock is the last stage and exports the final image itself
# (stage-clock/EXPORT_IMAGE), disable stage2's own "-lite" export so only one
# image is produced.
touch "$WORKDIR/pigen/stage2/SKIP_IMAGES"

# trixie's udev pre-creates the system group "clock" (GID 995), so pi-gen's
# `adduser --disabled-login --gecos "" clock` aborts with "The group `clock'
# already exists." Reuse the existing group via --ingroup instead.
sed -i 's|adduser --disabled-login --gecos "" ${FIRST_USER_NAME}|adduser --disabled-login --gecos "" --ingroup ${FIRST_USER_NAME} ${FIRST_USER_NAME}|' \
    "$WORKDIR/pigen/stage1/01-sys-tweaks/00-run.sh"

# Newer util-linux prints "/dev/loop0 (lost)" for `losetup -f` inside the container,
# which breaks pi-gen's loop device preparation (mknod with a bad minor). Keep the path only.
sed -i 's|loopdev="$(losetup -f)"|loopdev="$(losetup -f \| cut -d" " -f1)"|' \
    "$WORKDIR/pigen/scripts/common"

# --- pi-gen config --------------------------------------------------------
cat > "$WORKDIR/pigen/config" <<EOF
IMG_NAME=alarm-clock
RELEASE=trixie
DEPLOY_COMPRESSION=xz
TARGET_HOSTNAME=alarm-clock
FIRST_USER_NAME=clock
FIRST_USER_PASS=$FIRST_USER_PASS
ENABLE_SSH=1
STAGE_LIST="stage0 stage1 stage2 stage-clock"
EOF

# pi-gen refuses to start while the container of an earlier run exists.
docker rm -v pigen_work >/dev/null 2>&1 || true

# --- Build -----------------------------------------------------------------
cd "$WORKDIR/pigen"
./build-docker.sh -c config

echo
echo "Done. Flash with e.g.:"
echo "  xz -dk deploy/alarm-clock-*.img.xz && dd bs=4M if=alarm-clock-*.img of=/dev/sdX conv=fsync"
echo "  (or use Raspberry Pi Imager with the .img under Custom)"
