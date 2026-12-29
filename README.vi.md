<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="res/web/retronos-mark.svg">
    <img src="res/web/retronos-mark-light.svg" width="260" alt="Retronos">
  </picture>
</p>

# Retronos — Anbernic RG353V (RK3566) (Tiếng Việt)

> [Read in English (README.md)](README.md)

**Retronos** là bản hệ điều hành mã nguồn mở tùy biến dựa trên [ZyperOS](https://github.com/tarikbc/ZyperOS) (tác giả gốc Tarik Caramanico), được port và tối ưu cho **Anbernic RG353V (`rg353v`)** — sử dụng Buildroot (Plastron 2026.02.3), U-Boot mainline, nhân Linux RK3566 + đồ họa Mali-G52 EE Panfrost, dùng chung các cải tiến launcher với [retronos (TG5050)](https://github.com/tradaonline/retronos) và [retronos-rgsp (RG SP)](https://github.com/tradaonline/retronos-rgsp).

Toàn bộ hệ điều hành chạy độc lập trên thẻ **TF1**, **không đụng chạm eMMC Android gốc** (tháo thẻ TF1 là máy khởi động lại vào Android bình thường).

---

## Các dòng máy Retronos khác

Bạn đang tìm Retronos cho dòng máy cầm tay khác? Tất cả các bản port đều dùng chung launcher, RomM tích hợp (đồng bộ save và điểm chơi tiếp giữa các máy), và giao diện 9 ngôn ngữ:

- **TrimUI Smart Pro S (`TG5050`)** — [tradaonline/retronos](https://github.com/tradaonline/retronos): máy ngang màn 1280×720 (Allwinner A523/T527 + Mali-G57 Vulkan cho PSP), khởi động ~5–6 giây, điều khiển quạt PWM & menu nhanh `HOME`, cập nhật OTA qua Wi-Fi.
- **Anbernic RG SP (`H700`)** — [tradaonline/retronos-rgsp](https://github.com/tradaonline/retronos-rgsp): máy gập màn 720×480, hỗ trợ loa/tay cầm Bluetooth song song, xuất HDMI 720p60, USB Flash Drive và cập nhật OTA qua Wi-Fi.

## RomM có sẵn trong launcher

Client **[RomM](https://github.com/rommapp/romm)** nằm ngay trong **MENU › Games › Downloads**:

- **Ghép nối một lần, không gõ mật khẩu:** nhập địa chỉ server và duyệt mã 8 ký tự (hoặc quét QR) trên điện thoại.
- **Duyệt & tìm toàn thư viện (offline cache):** danh sách hệ máy, ảnh bìa, tìm kiếm tức thì; danh mục lưu sẵn trên thẻ.
- **Tải về đúng thư mục & tiếp tục khi có mạng:** game tự vào `Roms/<system>/` kèm BIOS; tải dở tự tiếp tục khi có Wi-Fi.
- **Đồng bộ save & điểm chơi tiếp:** tự đồng bộ save pin và auto save state trước/sau khi chơi (giữ 5 bản sao lưu ở `Saves/.romm-backup`).
- **Tiến độ RetroAchievements:** hiển thị số thành tựu lấy từ tài khoản RomM.

## Hỗ trợ phần cứng RG353V

| Hạng mục | Chi tiết hỗ trợ |
|---|---|
| **SoC & GPU** | Rockchip RK3566 (4× Cortex-A55 tới `1.8 GHz`) + Mali-G52 EE Panfrost (`800 MHz`, KMSDRM/GBM/EGL/GLES2) |
| **Màn hình & Cảm ứng** | 3.5" 640×480 IPS 60 Hz + cảm ứng điện dung Hynitron `hyn_ts` (SDL2 KMSDRM touch + touch-to-mouse qua `mouse->focus`) |
| **2 khe thẻ microSD** | **TF1** chứa OS + A/B rootfs (`bootstate.txt` với U-Boot `CONFIG_CMD_SETEXPR=y`); **TF2** tự mount chứa ROM/Saves (nếu không có TF2 sẽ dùng `p3` trên TF1) |
| **Wi-Fi & Bluetooth** | RTL8821CS Wi-Fi + âm thanh Bluetooth (`bluez-alsa` + ALSA `dmix` 48 kHz, lưu cấu hình qua `/tmp/bt-state`) |
| **HDMI Out & Âm thanh** | Mini-HDMI (720p60) kèm định tuyến ALSA đa card (`rk817int` loa/tai nghe 3.5 mm tự chuyển và `hdmiout`) |
| **Nguồn & Ổn định** | Bản vá reboot notifier cho `phy-rockchip-inno-usb2` đánh thức host PHY trước khi OHCI tắt, loại bỏ lỗi treo `Hard LOCKUP` khi tắt/khởi động lại |
| **Điều khiển & Rung** | D-Pad, 2 analog stick, `A/B/X/Y`, `L1/L2/R1/R2`, `SELECT`, `START`, `MENU`, `VOL+/-`, `POWER`, và rung phản hồi |
| **SSH & mDNS** | Tên miền `rg353.local`; bản release tắt sẵn SSH lúc khởi động, bật theo nhu cầu tại **MENU › Chế độ nhà phát triển** (chỉ dùng key) |

---

## Cài đặt lần đầu (TF1)

1. Tải `retronos-rg353v-v1.0.0.img.xz` và `SHA256SUMS` tại **[Releases](https://github.com/tradaonline/retronos-rg353v/releases/latest)** và kiểm tra checksum:
   ```sh
   sha256sum -c SHA256SUMS --ignore-missing
   ```
2. Ghi ra thẻ microSD **TF1** (>= 8 GB) bằng **BalenaEtcher**, **Rufus**, **Raspberry Pi Imager**, hoặc dòng lệnh Linux:
   ```sh
   xzcat retronos-rg353v-v1.0.0.img.xz | sudo dd of=/dev/sdX bs=4M status=progress conv=fsync
   ```
3. Cắm thẻ vào khe **TF1** (tùy chọn thêm thẻ game ở khe **TF2**) rồi bật máy. Lần đầu khởi động máy sẽ tự tạo các thư mục `Roms/`, `Bios/`, `Saves/`, `Music/`, `.userdata/rg353v/`.

### Bố cục phân vùng MBR trên thẻ TF1

| Vùng / Phân vùng | Dung lượng | Định dạng | Chức năng |
|---|---|---|---|
| Offset `32K` (sector 64) | ~10 MiB | Raw | Mainline U-Boot + RK3566 DDR/BL31 (`u-boot-rockchip.bin`) |
| `p1` (offset `16M`) | 64 MiB | FAT32 (`RG353VBOOT`) | `a/Image`, `a/rk3566-anbernic-rg353v-zyperos.dtb`, `boot.scr`, `bootstate.txt` |
| `p2` | 512 MiB | SquashFS (LZ4) | Rootfs Slot A (chỉ đọc) |
| `p4` | 512 MiB | SquashFS (LZ4) | Rootfs Slot B (A/B OTA) |
| `p3` | phần còn lại | exFAT | Tạo tự động lần đầu để lưu ROM/Saves khi không dùng TF2 |

---

## Build từ mã nguồn

Cần Docker trên Linux:

```sh
make -C plastron rg353v DEV=1     # bản dev -> plastron/out/rg353v-sdcard.img
make -C plastron rg353v-release   # bản release sạch (gỡ /root/.ssh và S50dropbear)
```

---

## Nintendo 3DS qua Pocket Native (Tùy chọn)

Retronos không đóng gói sẵn binary hay khóa giải mã 3DS, nhưng hỗ trợ tích hợp sẵn **[Pocket Native](https://github.com/whovian64/pocket-native)** trên màn hình chính.

1. Tải `pocket-native-handheld-*-aarch64.zip` mới nhất tại **[whovian64/pocket-native Releases](https://github.com/whovian64/pocket-native/releases)**.
2. Giải nén `Pocket Native.sh` và `Pocket Native/` vào `Roms/Ports/` trên thẻ game; chép file ROM `.3ds`/`.cia`/`.cci` (kèm `aes_keys.txt` nếu là ROM mã hóa) vào `Roms/3ds/`.
3. Khởi động lại hoặc chạy **Quét lại thư viện**, chọn icon **Nintendo 3DS** trên Home, trỏ **ROM folder** tới `/mnt/SDCARD/Roms/3ds`, vào **Add games** và build native trên máy.

---

## Giấy phép (License)
Retronos được phát hành theo [GNU General Public License v3.0](LICENSE) kèm [NOTICE](NOTICE) và [TRADEMARK.md](TRADEMARK.md), phát triển dựa trên mã nguồn mở ZyperOS của Tarik Caramanico.
