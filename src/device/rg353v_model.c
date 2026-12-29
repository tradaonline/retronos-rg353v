/* SPDX-License-Identifier: GPL-3.0-only */
/* Anbernic RG353V 3D drawing data (src/device/td_model.h), in millimetres.
 * Outline: 83 x 126 mm vertical dual-stick handheld (Anbernic RG353V spec),
 * 3.5 in 4:3 IPS screen (70.0 x 52.5 mm), F button centered above SELECT/START,
 * volume rocker on the left side, POWER on the right side, L1/L2/R1/R2 on
 * the back ledge. Reuses TD_ART_R36S vertical dual-stick mesh geometry. */
#include "td_model.h"

static const td_part rg353v_parts[] = {
	{ TD_DPAD,   TD_FACE_FRONT, -25.0f, -13.5f,  10.75f },
	{ TD_A,      TD_FACE_FRONT,  33.6f, -14.1f,  3.6f },
	{ TD_B,      TD_FACE_FRONT,  25.6f, -22.1f,  3.6f },
	{ TD_X,      TD_FACE_FRONT,  25.6f,  -6.1f,  3.6f },
	{ TD_Y,      TD_FACE_FRONT,  17.6f, -14.1f,  3.6f },
	{ TD_MENU,   TD_FACE_FRONT,   0.0f, -22.9f,  3.6f },
	{ TD_SELECT, TD_FACE_FRONT,  -7.4f, -30.4f,  3.6f },
	{ TD_START,  TD_FACE_FRONT,   7.4f, -30.4f,  3.6f },
	{ TD_L3,     TD_FACE_FRONT, -26.3f, -38.6f,  7.5f },
	{ TD_R3,     TD_FACE_FRONT,  26.3f, -38.6f,  7.5f },
	/* RG353V has volume rocker on the left and POWER on the right */
	{ TD_VOLUP,  TD_FACE_LEFT,   -5.75f, 43.0f,  3.3f },
	{ TD_VOLDN,  TD_FACE_LEFT,   -5.75f, 36.4f,  3.3f },
	{ TD_POWER,  TD_FACE_RIGHT,  -5.75f, 40.0f,  4.0f },
	{ TD_L1,     TD_FACE_LEDGE, -30.7f,  21.0f,  7.5f },
	{ TD_L2,     TD_FACE_LEDGE, -13.1f,  21.0f,  7.2f },
	{ TD_R2,     TD_FACE_LEDGE,  13.1f,  21.0f,  7.2f },
	{ TD_R1,     TD_FACE_LEDGE,  30.7f,  21.0f,  7.5f },
};

static const td_flat_key rg353v_flat_keys[] = {
	{ .key = TD_X, .label = "X", .hint = TD_HINT_ABOVE },
	{ .key = TD_Y, .label = "Y", .hint = TD_HINT_LEFT },
	{ .key = TD_A, .label = "A", .hint = TD_HINT_RIGHT },
	{ .key = TD_B, .label = "B", .hint = TD_HINT_BELOW },
	{ .key = TD_MENU, .hint = TD_HINT_RIGHT },
	{ .key = TD_SELECT, .under = "SELECT", .hint = TD_HINT_LEFT },
	{ .key = TD_START, .under = "START", .hint = TD_HINT_RIGHT },
	{ .key = TD_L1, .label = "L1", .hint = TD_HINT_ON },
	{ .key = TD_L2, .label = "L2", .hint = TD_HINT_ON },
	{ .key = TD_R2, .label = "R2", .hint = TD_HINT_ON },
	{ .key = TD_R1, .label = "R1", .hint = TD_HINT_ON },
	{ .key = TD_VOLUP, .label = "+", .hint = TD_HINT_RIGHT },
	{ .key = TD_VOLDN, .label = "-", .hint = TD_HINT_RIGHT },
	{ .key = TD_POWER, .hint = TD_HINT_LEFT },
};
static const td_flat_label rg353v_flat_labels[] = {
	{ "F", 0.0f, -17.3f, false },
	{ "VOL", -43.6f, 39.7f, true }, { "POWER", 43.6f, 40.0f, true },
};
static const td_flat_stick rg353v_flat_sticks[] = {
	{ -26.3f, -38.6f, 11.0f, 7.5f }, { 26.3f, -38.6f, 11.0f, 7.5f },
};
static const td_flat rg353v_flat = {
	.corner = 4.5f,
	.margin_x = 6.0f, .margin_top = 4.0f, .margin_bottom = 2.5f,
	.glass = { 0, 31.2f, 77.0f, 55.6f }, .glass_r = 2.0f,
	.screen = { 0, 31.2f, 70.0f, 52.5f },
	.dpad_arm = 3.75f,
	.side_out = 0.8f, .side_w = 3.0f, .shoulder_rise = 0.65f, .shoulder_h = 3.6f,
	.body_hi = 0x2F3136, .body = 0x24262A, .body_lo = 0x1A1C1F, .recess_c = 0x16181B,
	.cap = 0x141517, .cap_down = 0x0A0B0C, .marking = 0x8A8E96, .glass_c = 0x0A0B0D, .light_off = 0x16181B,
	.keys = rg353v_flat_keys, .n_keys = (int)(sizeof rg353v_flat_keys / sizeof rg353v_flat_keys[0]),
	.labels = rg353v_flat_labels, .n_labels = (int)(sizeof rg353v_flat_labels / sizeof rg353v_flat_labels[0]),
	.sticks = rg353v_flat_sticks, .n_sticks = (int)(sizeof rg353v_flat_sticks / sizeof rg353v_flat_sticks[0]),
};

const td_model td_model_rg353v = {
	.name = "RG353V",
	.art = TD_ART_R36S,
	.body_w = 80.0f,
	.body_h = 119.0f,
	.lean_centre = 11.0f,
	.parts = rg353v_parts,
	.n_parts = (int)(sizeof rg353v_parts / sizeof rg353v_parts[0]),
	.front = { 10.0f, 2.4f, 0.0f },
	.right = { 52.0f, 2.65f, 0.0f },
	.left = { -52.0f, 2.65f, 0.0f },
	.both = { 10.0f, 2.4f, 0.0f },
	.top = { 10.0f, 2.4f, 0.0f },
	.back = { 160.0f, 2.25f, 20.0f },
	.tab = { 10.0f, 2.1f, 0.0f },
	.keep_tour = { 10, 95, 256, 334 },
	.keep_tab = { 111, 148, 224, 294 },
	.flat = &rg353v_flat,
};
