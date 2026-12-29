#!/bin/sh
# Assemble out/rg353v-sdcard.img using mainline U-Boot u-boot-rockchip.bin
# and ZyperOS A/B slot layout (post-image-slots.sh).
set -eu
BOARD_DIR=$(dirname "$0")

[ -f "$BINARIES_DIR/u-boot-rockchip.bin" ] || {
	echo "rg353v post-image: missing u-boot-rockchip.bin in $BINARIES_DIR" >&2
	exit 1
}

sh "$BR2_EXTERNAL_PX2_PATH/board/zyperos/post-image-slots.sh" "$BOARD_DIR"
