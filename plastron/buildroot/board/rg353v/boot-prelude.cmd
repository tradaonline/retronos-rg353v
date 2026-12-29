# Anbernic RG353V boot.scr prelude; board/zyperos/bootstate.cmd and
# board/zyperos/boot-slots.cmd follow.
#
# Kernel loaded at 2 MiB-aligned 0x02200000 to avoid U-Boot self-relocation.
# TF1 is aliased to mmc0 (/dev/mmcblk0) in rk3566-anbernic-rg353v-zyperos.dtb,
# TF2 to mmc1 (/dev/mmcblk1), and internal eMMC to mmc2 (/dev/mmcblk2).
# U-Boot's rgxx3_panel_fixup() runs inside booti and automatically patches
# /dsi@fe060000/panel@0 for V1 (NV3051D) vs V2 (ST7703) panels.
setenv kernel_addr_r 0x02200000
setenv zy_root /dev/mmcblk0p
setenv zy_dtb rk3566-anbernic-rg353v-zyperos.dtb
setenv zy_args "rootfstype=squashfs ro rootwait=20 console=ttyS2,1500000 console=tty1 quiet loglevel=1 rcu_expedited=1 panic=10 watchdog.open_timeout=60 sysctl.kernel.hung_task_timeout_secs=60 sysctl.kernel.hung_task_panic=1"
