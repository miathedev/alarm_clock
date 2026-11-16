#!/bin/bash -e

# Custom stage: start from the previous stage's rootfs (stage2 = Lite).
if [ ! -d "${ROOTFS_DIR}" ]; then
	copy_previous
fi
