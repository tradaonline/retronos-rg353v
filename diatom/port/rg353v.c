/* Anbernic RG353V Diatom port: shares the Rockchip KMSDRM + Panfrost + RK817
 * port (port/pixel2.c) with RG353V controls, dual analog sticks, PWM5 rumble,
 * headphone jack detection, and RK817 audio levels. */
#define RK_PORT       "rg353v"
#include "../../src/device/rg353v_input.h"
#define RK_KEYS       RG353V_KEYS
#define RK_STICKS     1
#define RK_STICK_DEAD RG353V_STICK_DEAD
#define RK_DMC        0
#define RK_JACK       1

#define RK_LEVELS          1
#define SPK_ATT_TOP        0
#define SPK_ATT_BOTTOM     97
#define HP_ATT_TOP         11
#define HP_ATT_BOTTOM      188

/* RK3566 clocks, thermal sensor, and HDMI output */
#define RK_HUD_ZONE_A      "cpu-thermal"
#define RK_CPU_MED_KHZ     "1416000"
#define RK_CPU_LIGHT_KHZ   "1104000"
#define RK_GPU_DEVFREQ     "/sys/class/devfreq/fde60000.gpu"
#define RK_GPU_MED_HZ      "400000000"
#define RK_GPU_LIGHT_HZ    "200000000"
#define RK_GPU_FLOOR_TOP   "800000000"
#define RK_HDMI            1
#define RK_TOUCH           1
#define RK_EXTPAD          1

#include "pixel2.c"
