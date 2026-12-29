/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ZYPEROS_RG353V_LEVELS_H
#define ZYPEROS_RG353V_LEVELS_H

/* Anbernic RG353V audio and backlight levels.
 *
 * Audio: RK817 internal class-D mono speaker on SPKO (same topology as Pixel 2:
 * no external amp on V/VS per upstream Linux DTS) and stereo headphones on
 * HPOL/HPOR with hp-det-gpio on gpio4 PC6.
 *
 * Backlight: PWM4 with linear 0..255 brightness-levels table (ROCKNIX 0015).
 * Equal perceptual ratio steps from 8 to 255.
 *
 * Battery: upstream RG353V DTS voltage-min-design-microvolt = 3400000 uV;
 * 3450 mV under load leaves time to save and power off cleanly. */
#define SPK_ATT_TOP    0
#define SPK_ATT_BOTTOM 97
#define HP_ATT_TOP     11
#define HP_ATT_BOTTOM  188

#include "rk817_levels.h"

static const unsigned char bright_ladder[] __attribute__((unused)) = {
	8, 12, 17, 23, 31, 42, 57, 77, 103, 140, 189, 255
};
#define BRIGHT_MAX ((int)(sizeof bright_ladder / sizeof bright_ladder[0]) - 1)

#define RG353V_BATT_EMPTY_MV 3450

#endif
