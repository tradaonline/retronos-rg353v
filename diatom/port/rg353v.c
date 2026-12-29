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

#include "pixel2.c"
