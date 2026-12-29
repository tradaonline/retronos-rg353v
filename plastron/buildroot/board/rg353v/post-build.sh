#!/bin/sh
# RG353V post-build hook: run shared px2 post-build, then point BlueZ and
# bluez-alsa persistent state dirs into /tmp/bt-state (read-only squashfs root)
# so /etc/init.d/bluetooth can restore/save pairings onto /mnt/SDCARD.
set -eu
BOARD_DIR=$(dirname "$0")

sh "$BOARD_DIR/../px2/post-build.sh" "$@"

rm -rf "$TARGET_DIR/var/lib/bluetooth" "$TARGET_DIR/var/lib/bluealsa"
mkdir -p "$TARGET_DIR/var/lib"
ln -s /tmp/bt-state/bluetooth "$TARGET_DIR/var/lib/bluetooth"
ln -s /tmp/bt-state/bluealsa "$TARGET_DIR/var/lib/bluealsa"

# Upstream linux-firmware/WHENCE links rtl8821cs_config.bin -> rtl8761b_config.bin;
# Buildroot's linux-firmware package installs both files separately without this symlink.
if [ -f "$TARGET_DIR/lib/firmware/rtl_bt/rtl8761b_config.bin" ]; then
	ln -sf rtl8761b_config.bin "$TARGET_DIR/lib/firmware/rtl_bt/rtl8821cs_config.bin"
fi

# /etc/init.d/bluetooth manages bluetoothd on demand after restoring /tmp/bt-state;
# remove Buildroot's unconditional boot script so it does not race at startup.
rm -f "$TARGET_DIR/etc/init.d/S40bluetoothd"
