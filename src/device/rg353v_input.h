/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ZYPEROS_RG353V_INPUT_H
#define ZYPEROS_RG353V_INPUT_H

/* Anbernic RG353V controls (plastron/buildroot/board/rg353v/dts,
 * "rg353v_Gamepad" on rocknix-singleadc-joypad + adc-keys BTN_MODE redirect +
 * gpio-keys-vol + rk817 power key):
 * - A cap is BTN_EAST, B cap is BTN_SOUTH, X is BTN_NORTH, Y is BTN_WEST;
 * - F (MENU) is SARADC channel 0 (adc-keys) redirected to BTN_MODE on the
 *   unified joypad device;
 * - L1/R1/L2/R2, SELECT/START, D-pad, L3/R3 on GPIO3;
 * - Dual analog sticks on SARADC channel 3 via 2-GPIO mux (ABS_X/Y/RX/RY).
 *
 * The RG353V profile, Diatom's rg353v port, portkeys, and zyhome share this. */
#include "devinput.h"
#include "evcode.h"

static const dev_code RG353V_KEYS[] = {
	{ EVC_BTN_DPAD_UP,    IN_UP },     { EVC_BTN_DPAD_DOWN,  IN_DOWN },
	{ EVC_BTN_DPAD_LEFT,  IN_LEFT },   { EVC_BTN_DPAD_RIGHT, IN_RIGHT },
	{ EVC_BTN_EAST,       IN_ACCEPT }, { EVC_BTN_SOUTH,      IN_BACK },
	{ EVC_BTN_NORTH,      IN_X },      { EVC_BTN_WEST,       IN_Y },
	{ EVC_BTN_TL,         IN_L1 },     { EVC_BTN_TR,         IN_R1 },
	{ EVC_BTN_TL2,        IN_L2 },     { EVC_BTN_TR2,        IN_R2 },
	{ EVC_BTN_THUMBL,     IN_L3 },     { EVC_BTN_THUMBR,     IN_R3 },
	{ EVC_BTN_SELECT,     IN_SELECT }, { EVC_BTN_START,      IN_START },
	{ EVC_BTN_MODE,       IN_MENU },
	{ EVC_KEY_VOLUMEUP,   IN_VOLUP },  { EVC_KEY_VOLUMEDOWN, IN_VOLDN },
	{ EVC_KEY_POWER,      IN_POWER },
};

#define RG353V_STICK_DEAD 384
#define RG353V_INPUT { DEV_KEYS(RG353V_KEYS), { \
	{ true, EVC_ABS_X,  EVC_ABS_Y,  IN_LEFT,    RG353V_STICK_DEAD }, \
	{ true, EVC_ABS_RX, EVC_ABS_RY, IN_RS_LEFT, RG353V_STICK_DEAD } } }

/* rg353v_Gamepad as SDL2 knows it: BUS_HOST (0x0019), vendor 0x0001,
 * product 0x3530, version 0x0100, CRC-16("rg353v_Gamepad") = 0x230c.
 * Button ordering matches r36s_Gamepad: b0=B(SOUTH), b1=A(EAST), b2=X, b3=Y,
 * b4..b7=L1/R1/L2/R2, b8=SELECT, b9=START, b10=MODE, b11=L3, b12=R3,
 * b13..b16=DPAD. */
#define RG353V_SDL_PAD { "19000c23010000003035000000010000", "rg353v_Gamepad", "230c", 13, 1 }

#endif
