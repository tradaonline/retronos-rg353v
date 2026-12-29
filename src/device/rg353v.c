/* SPDX-License-Identifier: GPL-3.0-only */
/* Anbernic RG353V platform layer: shares the Rockchip KMSDRM + GBM + EGL +
 * RK817 + Panfrost implementation in pixel2.c with RG353V hardware settings:
 * - userdata folder .userdata/rg353v
 * - RG353V audio/backlight/battery levels (rg353v_levels.h)
 * - RK817 headphone jack detection (gpio4 PC6, SW_HEADPHONE_INSERT)
 * - Built-in RTL8821CS SDIO Wi-Fi (RK_WIFI_BUILTIN 1)
 * - Dedicated peripheral USB-C port (DC) + host USB-C port (OTG) */
#define RK_ID           "rg353v"
#define RK_LEVELS_H     "rg353v_levels.h"
#define RK_JACK         1
#define RK_WIFI_BUILTIN 1
#define RK_CABLE_LINK   1
#define RK_HDMI         1
#define RK_EXTPAD       1

#include "pixel2.c"
