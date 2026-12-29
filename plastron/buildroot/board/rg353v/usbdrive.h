/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Anbernic RG353V facts for plastron's usbdrive:
 * - /dev/retronos-data symlink is maintained by /etc/init.d/datapart to point
 *   at the active data partition (TF2 /dev/mmcblk1p1 if present, else TF1
 *   /dev/mmcblk0p3).
 * - DC USB-C port is dedicated peripheral (dwc3), with RK817 charger online
 *   for VBUS detection.
 * - Built-in 640x480 landscape panel (not turned).
 * - rg353v_Gamepad keys: A=BTN_EAST, B=BTN_SOUTH, F/MENU=BTN_MODE. */
#define DEV_PART       "/dev/retronos-data"
#define DEV_PART_STAT  "/run/retronos-data-stat"
#define DEV_GADGET     "/sys/kernel/config/usb_gadget/px2"
#define DEV_VBUS_IN    "/sys/class/power_supply/rk817-charger/online"
#define DEV_INQUIRY    "Retronos RG353V card"
#define DEV_TURNED     false
#define DEV_KEY_A      BTN_EAST
#define DEV_KEY_B      BTN_SOUTH
#define DEV_KEY_FN     BTN_MODE
