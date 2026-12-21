<div align="center">

<img src="assets/bootmenu.svg" width="96" height="96" alt="Android UEFI BootMenu Icon"/>

# Android UEFI BootMenu

**Universal, device-agnostic ARM64 EDK2 UEFI Multiboot Manager for Android devices running Project Silicium, Mu-Qcom, or Renegade Project.**

Zero SoC lock-in, zero proprietary Qualcomm blobs required to build. Drop **`BOOTAA64.EFI`** onto your ESP (`\EFI\BOOT\BOOTAA64.EFI`) to get a 3-zone OLED multiboot dashboard with Android GKI direct boot, Linux/Windows chainloading, touchscreen support, USB Mass Storage, settings, and mini-games.

![Arch](https://img.shields.io/badge/Arch-AARCH64%20UEFI-283852?style=flat-square)
![Platform](https://img.shields.io/badge/Works%20With-Project%20Silicium%20%7C%20EDK2-191D24?style=flat-square)
![UI](https://img.shields.io/badge/UI-3--Zone%20OLED%20%2B%204x4%20AA-283852?style=flat-square)
![Lang](https://img.shields.io/badge/Languages-EN%20%7C%20RU%20%7C%20ZH-191D24?style=flat-square)
![License](https://img.shields.io/badge/License-BSD--2--Clause--Patent-283852?style=flat-square)

[English](README.md) · [Русский](README.ru.md) · [Releases](https://github.com/param0/Android-UEFI-BootMenu/releases)

</div>

---

## Features

| Feature | Details |
| :--- | :--- |
| **Universal ARM64 UEFI** | Builds in ~5 seconds against upstream Tianocore **EDK2** — no vendor blobs, no SoC hardcoding |
| **Auto Device Detection** | Reads device name from SMBIOS automatically, or customize `device = ...` & `soc = ...` in `\EFI\bootmenu\settings.conf` |
| **3-Zone OLED Dashboard** | 2-column Hero OS tiles, Tools row, Service dock, 4×4 anti-aliased corners, vertical gradients, 5 dark palettes |
| **Direct Android & Recovery Boot** | Boots GKI v3/v4 (and legacy v0–v2) `boot.img` & `recovery.img` straight from ESP; loads DTB from `\EFI\bootmenu\device.dtb`, `\EFI\android\dtb`, or firmware FDT (`gFdtTableGuid`) |
| **Drop-in Multiboot** | Drop any `.efi` (Linux GRUB/systemd-boot, Windows `bootmgfw.efi`) or `.img` into `\EFI\<os_name>\` — auto-discovered |
| **Touchscreen + Buttons** | Native `EFI_ABSOLUTE_POINTER_PROTOCOL` & `EFI_SIMPLE_POINTER_PROTOCOL` (works with Project Silicium touch drivers & USB-OTG mice) + Vol+/Vol-/Power |
| **USB Mass Storage** | Exposes UFS/eMMC via `EFI_USB_MSD_PROTOCOL` with UEFI Watchdog disabled (`SetWatchdogTimer(0)`) for multi-GB transfers |
| **Settings & Telemetry** | Default OS selector, Boot Order editor, timeout (`0..30s`), 5 palettes, RU/EN/ZH, RAM/Storage/ESP/Uptime diagnostics, UEFI Shell, Mini-Games |

---

## Quick Install (Project Silicium / Mu-Qcom)

1. Download **`Android-UEFI-BootMenu-v1.0.0.zip`** (all variants + ready presets + patch tool) or standalone **`BOOTAA64.EFI`** from [Releases](https://github.com/param0/Android-UEFI-BootMenu/releases).
2. Inside the ZIP, pick your folder:
   - `universal/` — works on **any** ARM64 Project Silicium / Mu-Qcom / EDK2 device (auto-detects device from SMBIOS).
   - `garnet/` — **Redmi Note 13 Pro 5G (`garnet` / SM7435)**: `EFI/` (`BOOTAA64.EFI`, `settings.conf`, `device.dtb`) + `Mu-garnet.img` (stock Project Silicium) + `Mu-garnet-2026-11.img` (patched `os_ver` for Android 17 / `2026-11` KeyMint).
   - `cerro/` — **Nubia Z60 Ultra (`cerro` / SM8650)** preset (for native GT9916 touch + signed `boot-uefi-cerro.img`, see [Nubia-Z60-Ultra-UEFI](https://github.com/param0/Nubia-Z60-Ultra-UEFI)).
   - `tools/patch-uefi-osver.py` — patch `os_ver` (Android version + security patch month) into any `Mu-<device>.img` for KeyMint compatibility without Linux or EDK2.
3. Copy `EFI/` to your FAT32 ESP partition:
   ```text
   /EFI/
   ├── BOOT/BOOTAA64.EFI         # Universal BootMenu binary
   ├── bootmenu/
   │   ├── settings.conf         # Optional: device = ..., soc = ..., lang = ru/en/zh
   │   ├── device.dtb            # Optional: device DTB for direct Android boot.img launch
   │   └── bootconfig.txt        # Optional: ABL bootconfig (serialno, hwname, sku — fixes "Unknown" model / Mi Cam)
   ├── android/boot.img          # Your Android ROM boot.img
   ├── recovery/recovery.img     # Your custom Recovery image
   └── linux/grubaa64.efi        # Arch Linux / postmarketOS / etc.
   ```
4. Boot or flash your device's Project Silicium image (e.g. `Mu-garnet-2026-11.img`) — UEFI automatically launches `\EFI\BOOT\BOOTAA64.EFI`.

> **Android KeyMint / security patch sync (any device):**
> ```bash
> python3 tools/patch-uefi-osver.py --uefi Mu-garnet.img --boot android_boot.img -o Mu-garnet-patched.img
> ```

---

## Build from Source (Any Linux PC, ~5 seconds)

Requires `clang`, `lld`, `make`, `python3`, `git`:

```bash
git clone https://github.com/param0/Android-UEFI-BootMenu.git
cd Android-UEFI-BootMenu
./build.sh
# Output: ./BootMenu.efi -> copy to ESP as \EFI\BOOT\BOOTAA64.EFI
```

To reuse an existing local EDK2 checkout:
```bash
EDK2=/path/to/edk2 ./build.sh
```
