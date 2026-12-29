#!/bin/sh
# Anbernic RG353V device script: sourced by launch.sh (sd/zyperos/launch.sh).
# Supports TF2-priority /mnt/SDCARD with TF1 p3 fallback, built-in RTL8821CS
# Wi-Fi & Bluetooth, RK817 audio + headphone jack, dual sticks, PWM5 rumble,
# and PortMaster + PICO-8.

export USERDATA_PATH=$SDCARD/.userdata/rg353v
# Allow dynamic Bluetooth A2DP & HDMI PCM overrides without restarting Diatom/MP4.
# Create empty files if absent so ALSA does not log "Cannot access file" on every open.
[ -f "$USERDATA_PATH/.asoundrc" ] || { mkdir -p "$USERDATA_PATH" && : > "$USERDATA_PATH/.asoundrc"; } 2>/dev/null || true
[ -f /run/zyperos-hdmi.asoundrc ] || : > /run/zyperos-hdmi.asoundrc 2>/dev/null || true
export ALSA_CONFIG_PATH=/usr/share/alsa/alsa.conf:/run/zyperos-hdmi.asoundrc:$USERDATA_PATH/.asoundrc

HAS_PORTS=1
HAS_PORTMASTER=1
HAS_PORTKEYS=1
HAS_PORT_STILL=1
HAS_PORT_TURN=0
HAS_ZYHOME=1
HAS_USBDRIVE=1
HAS_OFF_PENDING=1

export ZYPEROS_SDL_PAD="19000c23010000003035000000010000,rg353v_Gamepad," ZYPEROS_SDL_PAD_CRC=230c \
	ZYPEROS_SDL_PAD_DPAD=13 ZYPEROS_SDL_PAD_A=1
EQ_SLAVE=mixed
EQ_SLAVE_USB=usb

# Boot partition is always partition 1 of TF1 (/dev/mmcblk0p1 via DTS mmc0 alias).
device_boot_mount() {
	mkdir -p /tmp/zyperos-boot &&
		mount -t vfat -o ro,noatime,nosuid,nodev /dev/mmcblk0p1 /tmp/zyperos-boot 2> /dev/null &&
		BOOT_DIR=/tmp/zyperos-boot
}
device_boot_unmount() { umount /tmp/zyperos-boot 2> /dev/null; }

WIFI_DOWN="the radio did not come up"

bt_on() {
	/etc/init.d/bluetooth start > /dev/null 2>&1 || {
		echo "bt: Bluetooth did not come up" >> "$LOG"
		return 1
	}
	command -v bt_write_asoundrc > /dev/null && bt_write_asoundrc
	sleep 2
	command -v bt_reconnect > /dev/null && bt_reconnect
}

[ -f "$ZYPEROS_DIR/bt-alsa.sh" ] && . "$ZYPEROS_DIR/bt-alsa.sh"

radios_after_splash() {
	i=0
	while [ $i -lt 200 ] && pidof splash > /dev/null; do
		sleep 0.1
		i=$((i + 1))
	done
	[ "$WIFI" = 1 ] && wifi_on &
	[ "$BLUETOOTH" = 1 ] && bt_on &
}

device_hdmi_sync() {
	local hdmi=0 s
	for s in /sys/class/drm/card0-HDMI-*/status; do
		[ -r "$s" ] && [ "$(cat "$s" 2>/dev/null)" = "connected" ] && hdmi=1 && break
	done
	if [ "$hdmi" = 1 ]; then
		printf 'pcm.!default {\n\ttype plug\n\tslave.pcm "hdmimixed"\n}\n' > /run/zyperos-hdmi.asoundrc 2>/dev/null || true
		EQ_SLAVE=hdmimixed
		[ -w /sys/class/backlight/backlight/bl_power ] && echo 4 > /sys/class/backlight/backlight/bl_power 2>/dev/null || true
	else
		: > /run/zyperos-hdmi.asoundrc 2>/dev/null || true
		EQ_SLAVE=mixed
		[ -w /sys/class/backlight/backlight/bl_power ] && echo 0 > /sys/class/backlight/backlight/bl_power 2>/dev/null || true
	fi
}

device_resident() {
	command -v bt_write_asoundrc > /dev/null && bt_write_asoundrc
}

device_radios() {
	{ [ "$WIFI" = 1 ] || [ "$BLUETOOTH" = 1 ]; } && radios_after_splash
}

device_log() {
	{
		echo "rg353v: model $(tr -d '\0' < /proc/device-tree/model 2> /dev/null)"
		echo "rg353v: cmdline $(cat /proc/cmdline 2> /dev/null)"
		echo "rg353v: datapart $(cat /run/datapart-dev 2> /dev/null || echo unknown)"
		ls /dev/mmcblk* 2> /dev/null | sed 's/^/rg353v: card /'
		dmesg 2> /dev/null | grep -iE 'panel|dsi|nv3051d|st7703|mmc[0-9]|fe000000|battery|joypad|rk817|rtw88|bluetooth|hci|btrtl|uart|ttyS|serial|io-domain|vcc_wifi|vcc1v8_dvp|panfrost|datapart' |
			sed 's/^/kernel: /'
		for r in /sys/class/regulator/regulator.*; do
			n=$(cat "$r/name" 2> /dev/null)
			case "$n" in
			vcc1v8_dvp|vcc_1v8|vcca1v8_pmu|vcc_wifi|vccio_sd)
				echo "rg353v: reg $n $(cat "$r/microvolts" 2> /dev/null)uV $(cat "$r/state" 2> /dev/null)" ;;
			esac
		done
		for f in /sys/class/extcon/*/state; do
			[ -r "$f" ] && echo "rg353v: extcon $(basename "$(dirname "$f")") $(tr '\n' ' ' < "$f")"
		done 2> /dev/null
		for f in /sys/class/udc/*/state; do
			[ -r "$f" ] && echo "rg353v: udc $(basename "$(dirname "$f")") $(cat "$f")"
		done 2> /dev/null
		ls /sys/class/net 2> /dev/null | tr '\n' ' ' | sed 's/^/rg353v: net /; s/$/\n/'
		grep -E '^(N|H):' /proc/bus/input/devices 2> /dev/null | sed 's/^/rg353v: input /'
		for f in /sys/class/power_supply/*/uevent; do
			sed "s|^|rg353v: $(basename "$(dirname "$f")") |" "$f"
		done 2> /dev/null
	} >> "$LOG" 2>&1 &
}
