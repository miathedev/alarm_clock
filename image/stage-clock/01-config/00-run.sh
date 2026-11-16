#!/bin/bash -e
# 00-run.sh: Installs the kiosk unit into the image rootfs (runs before the chroot script).
install -D -m 644 files/kiosk.service "${ROOTFS_DIR}/etc/systemd/system/kiosk.service"
