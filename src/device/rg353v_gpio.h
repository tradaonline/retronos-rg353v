/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ZYPEROS_RG353V_GPIO_H
#define ZYPEROS_RG353V_GPIO_H

/* Anbernic RG353V GPIO lines, from upstream Linux rk3566-anbernic-rg353v.dts,
 * rk3566-anbernic-rg353x.dtsi and rk3566-anbernic-rgxx3.dtsi.
 * RK3566 GPIO numbering: bank * 32 + port * 8 + pin (A=0, B=8, C=16, D=24). */
#include "devgpio.h"

static const dev_gpio RG353V_GPIO[] = {
	/* Gamepad controls on GPIO3 (rocknix-singleadc-joypad) */
	{  99, "gpio3 PA3", "DPAD-UP",     DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_UP },
	{ 100, "gpio3 PA4", "DPAD-DOWN",   DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_DOWN },
	{ 102, "gpio3 PA6", "DPAD-LEFT",   DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_LEFT },
	{ 101, "gpio3 PA5", "DPAD-RIGHT",  DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_RIGHT },
	{ 114, "gpio3 PC2", "BTN-A",       DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_ACCEPT },
	{ 115, "gpio3 PC3", "BTN-B",       DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_BACK },
	{ 112, "gpio3 PC0", "BTN-X",       DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_X },
	{ 113, "gpio3 PC1", "BTN-Y",       DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_Y },
	{ 105, "gpio3 PB1", "TOP-LEFT",    DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_L1 },
	{ 107, "gpio3 PB3", "TOP-RIGHT",   DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_R1 },
	{ 106, "gpio3 PB2", "TOP-LEFT2",   DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_L2 },
	{ 108, "gpio3 PB4", "TOP-RIGHT2",  DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_R2 },
	{ 110, "gpio3 PB6", "SELECT",      DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_SELECT },
	{ 109, "gpio3 PB5", "START",       DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_START },
	{  97, "gpio3 PA1", "THUMBL",      DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_L3 },
	{  98, "gpio3 PA2", "THUMBR",      DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "rocknix-singleadc-joypad", IN_R3 },
	/* Volume rocker (gpio-keys-vol) */
	{ 103, "gpio3 PA7", "VOLUMEUP",    DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "gpio-keys", IN_VOLUP },
	{ 104, "gpio3 PB0", "VOLUMEDOWN",  DEV_GPIO_KEYS, false, true,  DEV_PULL_UP,   "gpio-keys", IN_VOLDN },
	/* Analog stick mux on GPIO0 */
	{  13, "gpio0 PB5", "AMUX-EN",     DEV_GPIO_OTHER, true,  true,  DEV_PULL_NONE, "rocknix-singleadc-joypad", IN_NONE },
	{  14, "gpio0 PB6", "AMUX-A",      DEV_GPIO_OTHER, true,  true,  DEV_PULL_NONE, "rocknix-singleadc-joypad", IN_NONE },
	{  15, "gpio0 PB7", "AMUX-B",      DEV_GPIO_OTHER, true,  true,  DEV_PULL_NONE, "rocknix-singleadc-joypad", IN_NONE },
	/* Display, audio, storage, radio */
	{ 128, "gpio4 PA0", "LCD-RST",     DEV_GPIO_OTHER, true,  true,  DEV_PULL_NONE, "dsi-panel", IN_NONE },
	{  18, "gpio0 PC2", "LCD-VCC",     DEV_GPIO_POWER, true,  false, DEV_PULL_NONE, "regulator-fixed", IN_NONE },
	{ 150, "gpio4 PC6", "HP-DET",      DEV_GPIO_OTHER, false, false, DEV_PULL_NONE, "simple-audio-card", IN_NONE },
	{   4, "gpio0 PA4", "TF1-CD",      DEV_GPIO_OTHER, false, true,  DEV_PULL_UP,   "dw_mmc-rockchip", IN_NONE },
	{  74, "gpio2 PB2", "TF2-CD",      DEV_GPIO_OTHER, false, true,  DEV_PULL_UP,   "dw_mmc-rockchip", IN_NONE },
	{   0, "gpio0 PA0", "WIFI-VCC",    DEV_GPIO_POWER, true,  false, DEV_PULL_NONE, "regulator-fixed", IN_NONE },
	{ 130, "gpio4 PA2", "WIFI-RST",    DEV_GPIO_OTHER, true,  true,  DEV_PULL_NONE, "mmc-pwrseq-simple", IN_NONE },
	{ 129, "gpio4 PA1", "WIFI-WAKE",   DEV_GPIO_OTHER, false, false, DEV_PULL_DOWN, "rtw88_8821cs", IN_NONE },
	{ 131, "gpio4 PA3", "BT-EN",       DEV_GPIO_OTHER, true,  false, DEV_PULL_NONE, "hci_uart", IN_NONE },
	{ 132, "gpio4 PA4", "BT-DEV-WAKE", DEV_GPIO_OTHER, true,  false, DEV_PULL_NONE, "hci_uart", IN_NONE },
	{ 133, "gpio4 PA5", "BT-HOST-WAKE",DEV_GPIO_OTHER, false, false, DEV_PULL_NONE, "hci_uart", IN_NONE },
	{ 134, "gpio4 PA6", "TOUCH-RST",   DEV_GPIO_OTHER, true,  true,  DEV_PULL_UP,   "hynitron,cst340", IN_NONE },
	{ 137, "gpio4 PB1", "TOUCH-IRQ",   DEV_GPIO_OTHER, false, true,  DEV_PULL_UP,   "hynitron,cst340", IN_NONE },
};

#endif
