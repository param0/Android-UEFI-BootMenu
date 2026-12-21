<div align="center">

<img src="assets/bootmenu.svg" width="96" height="96" alt="Android UEFI BootMenu Icon"/>

# Android UEFI BootMenu

**Universal, device-agnostic ARM64 EDK2 UEFI Multiboot Manager for Android devices running Project Silicium, Mu-Qcom, or Renegade Project.**

Zero SoC lock-in, zero proprietary Qualcomm blobs required to build. Drop **`BOOTAA64.EFI`** onto your ESP (`\EFI\BOOT\BOOTAA64.EFI`) to get a 3-zone OLED multiboot dashboard with direct Android & Recovery boot, Linux/Windows chainloading, touchscreen & button navigation, USB Mass Storage, settings, and mini-games.

![Arch](https://img.shields.io/badge/Arch-AARCH64%20UEFI-283852?style=flat-square)
![Platform](https://img.shields.io/badge/Works%20With-Project%20Silicium%20%7C%20EDK2-191D24?style=flat-square)
![UI](https://img.shields.io/badge/UI-3--Zone%20OLED%20%2B%204x4%20AA-283852?style=flat-square)
![Lang](https://img.shields.io/badge/Languages-EN%20%7C%20RU%20%7C%20ZH-191D24?style=flat-square)
![License](https://img.shields.io/badge/License-BSD--2--Clause--Patent-283852?style=flat-square)

[English](README.md) · [Русский](README.ru.md) · [Releases](https://github.com/param0/Android-UEFI-BootMenu/releases) · [Device Status](#device-status)

</div>

---

## Device Status

> **Legend:** ✅ Working · 🟡 Partial / Depends on UEFI base · 🔧 Via optional ESP file

| Device | Codename | SoC | UEFI Base | Android Boot | Recovery | Linux / EFI | Touch / Keys | USB MSD | OEM Props (`bootconfig.txt`) |
| :--- | :---: | :---: | :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Nubia Z60 Ultra** | `cerro` | SM8650 | [`Nubia-Z60-Ultra-UEFI`](https://github.com/param0/Nubia-Z60-Ultra-UEFI) | ✅ | ✅ | ✅ Arch ARM | ✅ Native GT9916 + Keys | ✅ | ✅ |
| **Redmi Note 13 Pro 5G** | `garnet` | SM7435 | Project Silicium (`Mu-garnet`) | ✅ | ✅ | ✅ U-Boot / EFI | 🟡 Silicium / Keys ✅ | ✅ | ✅ Fixes model & Mi Cam |
| **Other ARM64 Devices** | *universal* | Any | Project Silicium / Mu-Qcom / EDK2 | ✅ | ✅ | ✅ Any `.efi` | 🟡 AbsolutePointer / Keys ✅ | 🟡 | 🔧 Drop `bootconfig.txt` |

---

## Features

| Component | Details |
| :--- | :--- |
| **Universal ARM64 UEFI** | Compiles in ~2–5 seconds on upstream Tianocore **EDK2** — zero vendor blobs, zero hardcoded SoC/device values |
| **Auto Device Detection** | Reads model from SMBIOS automatically, or customize `device = ...` & `soc = ...` in `\EFI\bootmenu\settings.conf` |
| **3-Zone OLED Dashboard** | 2-column Hero OS tiles, Tools row, Service dock, 4×4 anti-aliased corners, vertical gradients, 5 dark palettes |
| **Direct Android & Recovery Boot** | Boots GKI v3/v4 & legacy v0–v2 `boot.img` / `recovery.img` from ESP **or directly from `boot_a` / `boot_b`** (when UEFI is in the opposite slot — no `boot.img` on ESP needed!) |
| **ABL Identity Preservation** | Merges user's `\EFI\bootmenu\bootconfig.txt` (`/proc/bootconfig` dump) without duplicate keys — restores model, serial number, SKU, and OEM cameras (e.g. Xiaomi Mi Camera) |
| **Smart Memory Allocation** | Allocates kernel/initrd below 4 GiB when contiguous space exists, with automatic fallback to upper RAM (`AllocateAnyPages`) for fragmented low-RAM maps (SM7435, etc.) |
| **Drop-in Multiboot** | Auto-discovers any `.efi` (GRUB, systemd-boot, Windows `bootmgfw.efi`) or `.img` in `\EFI\<os_name>\` |
| **Touchscreen + Buttons** | Standard `EFI_ABSOLUTE_POINTER_PROTOCOL` & `EFI_SIMPLE_POINTER_PROTOCOL` + `Vol+` / `Vol-` / `Power` |
| **USB Mass Storage** | Exposes UFS/eMMC via `EFI_USB_MSD_PROTOCOL` with Watchdog disabled (`SetWatchdogTimer(0)`) for multi-GB transfers |

---

## Quick Install

### 1. Download
Grab **`Android-UEFI-BootMenu-v1.0.0.zip`** (all presets + tools) or standalone **`BOOTAA64.EFI`** from [Releases](https://github.com/param0/Android-UEFI-BootMenu/releases).

Inside the release archive:
- `universal/` — works on **any** ARM64 Project Silicium / Mu-Qcom / EDK2 device.
- `garnet/` — **Redmi Note 13 Pro 5G (`garnet`)**: `EFI/` (`BOOTAA64.EFI`, `settings.conf`, `device.dtb`) + `Mu-garnet.img` + `Mu-garnet-2026-11.img`.
- `cerro/` — **Nubia Z60 Ultra (`cerro`)** preset (full built-in GT9916 touch + signed `boot-uefi-cerro.img` live in [`Nubia-Z60-Ultra-UEFI`](https://github.com/param0/Nubia-Z60-Ultra-UEFI)).
- `tools/patch-uefi-osver.py` — cross-platform Android security patch (`os_ver`) patcher for any `Mu-<device>.img`.

### 2. ESP Layout
Copy `EFI/` to your FAT32 ESP partition:
```text
/EFI/
├── BOOT/BOOTAA64.EFI         # Universal BootMenu binary (820 KiB)
├── bootmenu/
│   ├── settings.conf         # Optional: device = ..., soc = ..., lang = ru/en/zh
│   ├── device.dtb            # Optional: device DTB (fallback: \EFI\android\dtb -> firmware FDT)
│   └── bootconfig.txt        # Optional: ABL /proc/bootconfig dump (model, serialno, OEM camera)
├── android/boot.img          # Optional if Android is already in the opposite boot_a/boot_b slot
├── recovery/recovery.img     # Custom Recovery image
└── linux/grubaa64.efi        # Arch Linux ARM / postmarketOS / etc.
```

> **Dual-slot mode (no `boot.img` on ESP needed):** If you flash Android to `boot_a` and Project Silicium UEFI to `boot_b` (or vice versa), BootMenu automatically detects the Android kernel (`>= 12 MiB`) in the opposite slot, loads `boot_<slot>` + `vendor_boot_<slot>`, and sets `androidboot.slot_suffix` to match.

---

## Preserving Device Model, Serial & OEM Camera (`bootconfig.txt`)

When Android boots through UEFI instead of stock Qualcomm ABL, ABL-injected bootconfig keys (`androidboot.serialno`, `androidboot.hardware.sku`, `androidboot.hwc`, `androidboot.camera.config`, etc.) are absent — which can make the device show up as **`Unknown`** and break OEM apps like **Xiaomi Mi Camera**.

To fix this permanently on **any** device:
1. Boot Android once normally (via stock ABL / `boot_a`).
2. Dump your device's exact ABL bootconfig:
   ```bash
   adb shell su -c "cat /proc/bootconfig" > bootconfig.txt
   ```
   *(Without root on some ROMs, `adb shell cat /proc/bootconfig > bootconfig.txt` also works.)*
3. Copy `bootconfig.txt` to **`\EFI\bootmenu\bootconfig.txt`** (or `\EFI\android\bootconfig.txt`) on your ESP.

BootMenu automatically deduplicates keys against `vendor_boot` (preventing `xbc_init` collisions), sets `androidboot.slot_suffix` and `androidboot.mode` dynamically, and passes all your hardware/OEM keys cleanly to the kernel.

---

## Android Security Patch Sync (`os_ver`)

If TrustZone KeyMint rejects `/data` decryption after an Android security patch update, patch `os_ver` in your `Mu-<device>.img` (Windows / Linux / macOS, Python 3 stdlib only):

```bash
python3 tools/patch-uefi-osver.py --uefi Mu-garnet.img --boot android_boot.img -o Mu-garnet-patched.img
```

---

## Build from Source (~2–5 seconds on Linux)

Requires `clang`, `lld`, `make`, `python3`, `git`:

```bash
git clone https://github.com/param0/Android-UEFI-BootMenu.git
cd Android-UEFI-BootMenu
./build.sh
# Output: ./BootMenu.efi -> copy to ESP as \EFI\BOOT\BOOTAA64.EFI
```

Reuse an existing EDK2 checkout:
```bash
EDK2=/path/to/edk2 ./build.sh
```
