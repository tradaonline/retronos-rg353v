<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="res/web/retronos-mark.svg">
    <img src="res/web/retronos-mark-light.svg" width="260" alt="Retronos">
  </picture>
</p>

<h3 align="center">A fast, lightweight retro gaming firmware based on ZyperOS, ported to the Anbernic RG353V (Rockchip RK3566).</h3>

<p align="center">
  <b>Runs entirely from TF1 microSD. Leaves internal Android eMMC untouched.</b><br>
  Dual microSD support, A/B rootfs slots, capacitive touchscreen, Wi-Fi &amp; Bluetooth audio, Mini-HDMI out, built-in RomM client, PortMaster, and optional Nintendo 3DS via Pocket Native. Free and open source under GPL-3.0.
</p>

<p align="center">
  <a href="https://github.com/tradaonline/retronos-rg353v/releases/latest"><b>Releases</b></a> &nbsp;·&nbsp;
  <a href="#romm-built-in">RomM</a> &nbsp;·&nbsp;
  <a href="#features">Features</a> &nbsp;·&nbsp;
  <a href="#rg353v-hardware-support">Hardware</a> &nbsp;·&nbsp;
  <a href="#install--build-rg353v">Install &amp; Build</a> &nbsp;·&nbsp;
  <a href="README.vi.md">Tiếng Việt</a>
</p>

---

**Retronos** is an open-source fork of **[ZyperOS](https://github.com/tarikbc/ZyperOS)** (originally created by **Tarik Caramanico**). This repository is the port to the **Anbernic RG353V (`rg353v`)**, built on Plastron (Buildroot 2026.02.3), mainline U-Boot, Linux with Rockchip RK3566 + Mali-G52 EE Panfrost graphics, and shared Retronos launcher improvements from [retronos (TG5050)](https://github.com/tradaonline/retronos) and [retronos-rgsp (RG SP)](https://github.com/tradaonline/retronos-rgsp).

It runs 100% from the **TF1** microSD card and never modifies the handheld's internal eMMC: remove the TF1 card and the device boots its stock Android firmware normally.

## Other Retronos Handhelds

Looking for Retronos on another device? All Retronos ports share the same launcher, built-in RomM client (with cross-device save & resume-point sync), and 9-language UI:

- **TrimUI Smart Pro S (`TG5050`)** — [tradaonline/retronos](https://github.com/tradaonline/retronos): 1280×720 widescreen handheld (Allwinner A523/T527 + Mali-G57 Vulkan for PSP), ~5–6s boot, active PWM fan & `HOME` quick controls, and Wi-Fi OTA updates.
- **Anbernic RG SP (`H700`)** — [tradaonline/retronos-rgsp](https://github.com/tradaonline/retronos-rgsp): 720×480 clamshell port with Bluetooth audio & gamepads, 720p60 HDMI out, USB Flash Drive mode, and Wi-Fi OTA updates.

## RomM, built in

Retronos includes a **[RomM](https://github.com/rommapp/romm) client inside the launcher** under **MENU › Games › Downloads**:

- **Pair once, no password typing:** enter your server address and approve the 8-character code (or scan the QR code) on RomM's device page from your phone.
- **Full library & offline catalog:** browse systems, view box art, and search across every system as you type; the catalog stays cached on the card.
- **One-press download & resume:** queued downloads land directly in `Roms/<system>/` with BIOS files; partial downloads resume when Wi-Fi returns.
- **Save Sync & resume points:** battery saves and auto save states sync around each game (up to 5 backups in `Saves/.romm-backup`, conflict prompts only when both sides changed).
- **RetroAchievements progress:** displays achievement counts from your RomM account and refreshes after unlocks.

## Features

- **Forty-five systems,** from Atari 2600 and SG-1000 to PlayStation, PSP, Dreamcast, Saturn, N64, Arcade, MAME, Doom, ScummVM, PICO-8, and OpenBOR.
- **Ports:** [PortMaster](https://portmaster.games) integration with in-game menu overlay.
- **Nintendo DS:** [DSperate](https://github.com/beebono/DSperate) with multiple screen layouts and per-game language selection.
- **Pixel-art home:** Spotlight, Gallery, and Grid styles, Favorites, Recents, Collections, Search, and Random Game.
- **9 languages:** English, Vietnamese, Chinese Simplified, Spanish, Portuguese Brazil, French, German, Japanese, and Italian with Lexend font support.
- **Display & shaders:** Light/Dark themes, 10 accent colors, Night Mode, CRT/Scanlines/LCD Grid/Sharp-Shimmerless shaders, and handheld borders.
- **Wi-Fi File Transfer & USB-C Gadget:** manage ROMs, BIOS, music, and saves from a browser (PIN-protected) or over USB-C.
- **Media player & RetroAchievements:** MP3/MP4 (`mp4d`) playback with background audio, 5-band equalizer, and offline-queued RetroAchievements.

## RG353V Hardware Support

| Subsystem | Support Details |
|---|---|
| **SoC & GPU** | Rockchip RK3566 (4× Cortex-A55 up to `1.8 GHz`) + Mali-G52 EE Panfrost (`800 MHz`, KMSDRM/GBM/EGL/GLES2) |
| **Display & Touch** | 3.5" 640×480 IPS 60 Hz + Hynitron `hyn_ts` capacitive touchscreen (SDL2 KMSDRM touch + touch-to-mouse via `mouse->focus`) |
| **Dual microSD** | **TF1** holds OS + A/B rootfs slots (`bootstate.txt` with U-Boot `CONFIG_CMD_SETEXPR=y`); **TF2** auto-mounts for Games/Saves (falls back to TF1 `p3` when absent) |
| **Wi-Fi & Bluetooth** | RTL8821CS Wi-Fi + Bluetooth audio (`bluez-alsa` + 48 kHz ALSA `dmix`, persistent state under `/tmp/bt-state`) |
| **HDMI Out & Audio** | Mini-HDMI out (720p60) with multi-card ALSA routing (`rk817int` speaker/3.5 mm jack auto-switch and `hdmiout`) |
| **Power & Stability** | RK3566 USB2 PHY reboot notifier (`phy-rockchip-inno-usb2`) resumes host PHY before OHCI shutdown to prevent hard lockups |
| **Controls & Rumble** | D-Pad, dual calibrated analog sticks, `A/B/X/Y`, `L1/L2/R1/R2`, `SELECT`, `START`, `MENU`, `VOL+/-`, `POWER`, and rumble motor |
| **SSH & mDNS** | Hostname `rg353.local`; SSH is disabled in release images and toggled on demand via **MENU › Developer Mode** (keys only) |

---

## Install & Build (RG353V)

### 1. First-time microSD install

1. Download `retronos-rg353v-v1.0.0.img.xz` and `SHA256SUMS` from **[Releases](https://github.com/tradaonline/retronos-rg353v/releases/latest)** and verify the checksum:
   ```sh
   sha256sum -c SHA256SUMS --ignore-missing
   ```
2. Flash the image to the **TF1** microSD card (>= 8 GB) using **BalenaEtcher**, **Rufus**, **Raspberry Pi Imager**, or Linux CLI:
   ```sh
   xzcat retronos-rg353v-v1.0.0.img.xz | sudo dd of=/dev/sdX bs=4M status=progress conv=fsync
   ```
3. Insert the card into **TF1** (and optionally a games card into **TF2**) and power on the RG353V. First boot initializes folders (`Roms/`, `Bios/`, `Saves/`, `Music/`, `.userdata/rg353v/`).

#### MBR partition layout (TF1)

| Region / Partition | Size | Format | Role |
|---|---|---|---|
| Raw offset `32K` (sector 64) | ~10 MiB | Raw | Mainline U-Boot + RK3566 DDR/BL31 (`u-boot-rockchip.bin`) |
| `p1` (offset `16M`) | 64 MiB | FAT32 (`RG353VBOOT`) | `a/Image`, `a/rk3566-anbernic-rg353v-zyperos.dtb`, `boot.scr`, `bootstate.txt` |
| `p2` | 512 MiB | SquashFS (LZ4) | Rootfs Slot A (read-only) |
| `p4` | 512 MiB | SquashFS (LZ4) | Rootfs Slot B (A/B OTA slot) |
| `p3` | rest of card | exFAT | Created on first boot for ROMs/Saves when TF2 is absent |

### 2. Building from source

Requires Docker on Linux:

```sh
make -C plastron rg353v DEV=1     # development build -> plastron/out/rg353v-sdcard.img
make -C plastron rg353v-release   # clean release build (no root SSH keys or boot dropbear)
```

---

## Nintendo 3DS via Pocket Native (Optional)

Retronos does not ship Nintendo 3DS binaries or encryption keys, but integrates with **[Pocket Native](https://github.com/whovian64/pocket-native)** (an open-source static recompiler for native ARM64 3DS gameplay).

1. Download the latest `pocket-native-handheld-*-aarch64.zip` from **[whovian64/pocket-native Releases](https://github.com/whovian64/pocket-native/releases)**.
2. Extract `Pocket Native.sh` and `Pocket Native/` into `Roms/Ports/` on your games card, and place your `.3ds`, `.cia`, or `.cci` ROMs (plus optional `aes_keys.txt` for encrypted dumps) under `Roms/3ds/`.
3. Reboot or run **Rescan**: the **Nintendo 3DS** console icon appears on the Home screen and opens Pocket Native directly. Set **ROM folder** to `/mnt/SDCARD/Roms/3ds`, choose **Add games**, and build them natively on-device.

---

## Credits

Retronos is built on the work of the upstream ZyperOS author and community:

- **Tarik Caramanico**, creator of **[ZyperOS](https://github.com/tarikbc/ZyperOS)**, providing the launcher, UI design system, scraping/downloads, Diatom integration, and Plastron build infrastructure.
- **Eric Reinsmidt**, for [TortOS](https://github.com/ericreinsmidt/TortOS), [TortOS Installer](https://github.com/ericreinsmidt/TortOS-Installer), [plastron](https://github.com/ericreinsmidt/plastron), and [Diatom](https://github.com/ericreinsmidt/diatom) ([LICENSES/](LICENSES/)).
- **[ROCKNIX](https://github.com/ROCKNIX/distribution)**, **[PortMaster](https://portmaster.games)**, **[plorpOS](https://github.com/thwonp/plorpOS)**, **OpenBOR**, the **libretro** core authors, **OpenGameArt** CC0 composers, **Lexend**, **zadpos**, and **Timothy Lottes** (see [THIRD-PARTY-LICENSES.md](THIRD-PARTY-LICENSES.md)).

## License & Trademarks

- Source code is licensed under the **[GNU General Public License v3.0](LICENSE)** (`GPL-3.0-only`), with [NOTICE](NOTICE) preserving upstream copyright and section 7 terms.
- [`diatom/`](diatom/) is under the Mozilla Public License 2.0 ([diatom/LICENSE](diatom/LICENSE)); [`plastron/`](plastron/) is under GNU GPL v3 ([plastron/LICENSE](plastron/LICENSE)); third-party assets and cores keep their own licenses ([THIRD-PARTY-LICENSES.md](THIRD-PARTY-LICENSES.md)).
- Per [TRADEMARK.md](TRADEMARK.md) and [NOTICE](NOTICE) section 7(e), the **ZyperOS** name, **Zyper** mascot/dog artwork, logos, and `zyperos.com` marks belong exclusively to Tarik Caramanico. **Retronos** is an independent community fork/port and is not an official ZyperOS release.
