/* SPDX-License-Identifier: GPL-3.0-only */
/* Anbernic RG353V build and card layout (src/device/build.h):
 * Rockchip RK3566 (4x Cortex-A55 @ 1.8 GHz, Mali-G52 EE), Diatom rg353v port,
 * MBR TF1 card (RG353VBOOT p1, root A p2, fallback data p3, root B p4),
 * with TF2 priority for /mnt/SDCARD handled at boot by datapart. */
#include "build.h"

const dev_build device_build_rg353v = {
	.id = "rg353v",
	.arch = "aarch64",
	.mcpu = "cortex-a55",
	.cpu = "cortex-a55",
	.backend = "rg353v",
	.diatom_port = "rg353v",
	.table = "mbr",
	.part_boot = 1,
	.part_root_a = 2,
	.part_root_b = 4,
	.part_games = 3,
	.helpers = DEV_HELPER_PORTKEYS | DEV_HELPER_ZYHOME | DEV_HELPER_UPDATE | DEV_HELPER_P2D |
	           DEV_HELPER_BTPLAYER | DEV_HELPER_BTALSA | DEV_HELPER_PORTS | DEV_HELPER_P8FX,
	.shaderdemo = "640x480",
	.sticks = "rocknix",
	.mdns_host = "rg353",
};
