/* SPDX-License-Identifier: GPL-3.0-only */
/* Anbernic RG353V device profile (src/device/profile.h):
 * Rockchip RK3566 (4x Cortex-A55 1.8 GHz, Mali-G52 EE under Mesa Panfrost),
 * 2 GB LPDDR4, RK817 PMIC/charger/audio codec, 3.5" 640x480 IPS panel (V1
 * NV3051D or V2 ST7703 auto-detected by U-Boot), dual analog sticks + PWM5
 * rumble motor, built-in RTL8821CS Wi-Fi & Bluetooth, TF1+TF2 microSD slots. */
#include "profile.h"
#include "rg353v_input.h"
#include "rg353v_gpio.h"
#include "rg353v_levels.h"
#include "../sidelights.h"

extern const dev_default dev_coreopts_rg353v[];

static const dev_button rg353v_buttons[] = {
	{ IN_UP,     "UP",     DEV_CAP_DPAD,     DEV_ICON_NONE, 0 },
	{ IN_DOWN,   "DOWN",   DEV_CAP_DPAD,     DEV_ICON_NONE, 0 },
	{ IN_LEFT,   "LEFT",   DEV_CAP_DPAD,     DEV_ICON_NONE, 0 },
	{ IN_RIGHT,  "RIGHT",  DEV_CAP_DPAD,     DEV_ICON_NONE, 0 },
	{ IN_ACCEPT, "A",      DEV_CAP_ROUND,    DEV_ICON_NONE, 0 },
	{ IN_BACK,   "B",      DEV_CAP_ROUND,    DEV_ICON_NONE, 0 },
	{ IN_X,      "X",      DEV_CAP_ROUND,    DEV_ICON_NONE, 0 },
	{ IN_Y,      "Y",      DEV_CAP_ROUND,    DEV_ICON_NONE, 0 },
	{ IN_L1,     "L1",     DEV_CAP_SHOULDER, DEV_ICON_NONE, 0 },
	{ IN_R1,     "R1",     DEV_CAP_SHOULDER, DEV_ICON_NONE, 0 },
	{ IN_L2,     "L2",     DEV_CAP_SHOULDER, DEV_ICON_NONE, 0 },
	{ IN_R2,     "R2",     DEV_CAP_SHOULDER, DEV_ICON_NONE, 0 },
	{ IN_L3,     "L3",     DEV_CAP_STICK,    DEV_ICON_NONE, 0 },
	{ IN_R3,     "R3",     DEV_CAP_STICK,    DEV_ICON_NONE, 0 },
	{ IN_SELECT, "SELECT", DEV_CAP_ROUND,    DEV_ICON_NONE, 0 },
	{ IN_START,  "START",  DEV_CAP_ROUND,    DEV_ICON_NONE, 0 },
	{ IN_MENU,   "F",      DEV_CAP_ROUND,    DEV_ICON_NONE, 0 },
	{ IN_VOLUP,  "VOL+",   DEV_CAP_ROCKER,   DEV_ICON_NONE, 0 },
	{ IN_VOLDN,  "VOL-",   DEV_CAP_ROCKER,   DEV_ICON_NONE, 0 },
	{ IN_POWER,  "POWER",  DEV_CAP_PILL,     DEV_ICON_NONE, 0 },
};

/* RK3566 thermal zones in rk356x-base.dtsi */
static const char *const rg353v_zones[] = { "cpu-thermal", "gpu-thermal", NULL };

const device_profile device_profile_rg353v = {
	.id = "rg353v",
	.name = "Anbernic RG353V",
	.short_name = "RG353V",
	.kernel = { "Linux", "RG353V" },
	.userdata = "rg353v",
	.boot_label = "RG353VBOOT",
	.screen = {
		.panel_w = 640, .panel_h = 480, .turn = 0,
		.active_w_mm = 70.0f, .active_h_mm = 52.5f,
		.aspect_w = 4, .aspect_h = 3,
		.still = true,
	},
	.chords = {
		.bright = DEV_BRIGHT_MENU_VOL,
		.menu_on_release = true,
		.lr2_taps = false,
		.home_chord = true,
		.battery_chord = false,
		.stick_dpad = true,
	},
	.input = RG353V_INPUT,
	.sdl_pad = RG353V_SDL_PAD,
	.buttons = rg353v_buttons,
	.n_buttons = (int)(sizeof rg353v_buttons / sizeof rg353v_buttons[0]),
	.model = &td_model_rg353v,
	.bluetooth = true,
	.gpu_shaders = true,
	.gpu_frames = true,
	.coreopts = dev_coreopts_rg353v,
	.speaker_mono = true,
	.rumble = true,
	.stick_gains = true,
	.player2 = true,
	.link_wifi = true,
	.link_cable = false,
	.screen_colors = true,
	.side_lights = 0,
	.wifi = DEV_WIFI_BUILTIN,
	.thermal_zones = rg353v_zones,
	.batt_empty_mv = RG353V_BATT_EMPTY_MV,
	.gpio = DEV_GPIO(RG353V_GPIO),
};
