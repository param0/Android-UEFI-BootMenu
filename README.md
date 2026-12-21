<div align="center">

<img src="assets/bootmenu.svg" width="96" height="96" alt="Android UEFI BootMenu Icon"/>

# Android UEFI BootMenu

**Universal ARM64 EDK2 UEFI Multiboot Manager for Android devices running Project Silicium, Mu-Qcom, or Renegade Project.**

![Arch](https://img.shields.io/badge/Arch-AARCH64%20UEFI-283852?style=flat-square)
![Platform](https://img.shields.io/badge/Works%20With-Project%20Silicium%20%7C%20EDK2-191D24?style=flat-square)
![UI](https://img.shields.io/badge/UI-3--Zone%20OLED%20%2B%204x4%20AA-283852?style=flat-square)
![Lang](https://img.shields.io/badge/Languages-EN%20%7C%20RU%20%7C%20ZH-191D24?style=flat-square)
![License](https://img.shields.io/badge/License-BSD--2--Clause--Patent-283852?style=flat-square)

[English](README.md) · [Русский](README.ru.md) · [Releases](https://github.com/param0/Android-UEFI-BootMenu/releases)

</div>

---

## Description

**Android UEFI BootMenu** is a standalone, device-agnostic `BOOTAA64.EFI` multiboot dashboard built on upstream Tianocore **EDK2** with zero SoC lock-in and zero proprietary vendor blobs. Drop it onto your ESP (`\EFI\BOOT\BOOTAA64.EFI`) to boot **Android** (GKI v3/v4 & legacy v0–v2, from ESP or directly from `boot_a`/`boot_b`), **Recovery**, **Linux**, and **Windows** from a 3-zone OLED interface with touch/button support, USB Mass Storage, settings, and mini-games.

## Resources

- **[Status](Status.md)** — Supported & tested devices (`Nubia Z60 Ultra`, `Redmi Note 13 Pro 5G`, universal ARM64)
- **[Guide](Guide.md)** — Installation, ESP layout, dual-slot mode, `bootconfig.txt` (model/serial/OEM camera), and `os_ver` patcher
- **[Building](Building.md)** — Build `BOOTAA64.EFI` from source in ~2–5 seconds on Linux
- **[Releases](https://github.com/param0/Android-UEFI-BootMenu/releases)** — Prebuilt `Android-UEFI-BootMenu-v1.0.0.zip`, device presets, and standalone `BOOTAA64.EFI`

## Frequently Asked Questions

### **Is my device supported?**
- Any ARM64 device with working **Project Silicium / Mu-Qcom / Renegade / EDK2** firmware can run the universal `BOOTAA64.EFI`. Check **[Status](Status.md)** for verified devices and per-feature details.

### **Why does Android show `Unknown` model / serial or why does OEM camera (e.g. Mi Camera) fail?**
- Stock Qualcomm ABL injects device-specific keys (`androidboot.serialno`, `androidboot.hardware.sku`, `androidboot.hwc`, `androidboot.camera.config`, etc.) into `bootconfig`. Dump them once from normal Android with `adb shell su -c "cat /proc/bootconfig" > bootconfig.txt` and place the file at `\EFI\bootmenu\bootconfig.txt` — see **[Guide](Guide.md#preserving-device-identity-bootconfigtxt)**.

### **Do I need to copy `boot.img` onto my ESP partition?**
- Only if UEFI is flashed over your active Android `boot` slot. If Android is in `boot_a` and UEFI is in `boot_b` (or vice versa), BootMenu automatically boots Android directly from `boot_a` + `vendor_boot_a` with no `boot.img` on ESP required.

## Credits

- **[Tianocore EDK2](https://github.com/tianocore/edk2)** — Upstream UEFI build framework and libraries.
- **[Renegade Project](https://github.com/edk2-porting/edk2-msm)** — Reference ARM64 Qualcomm UEFI ecosystem.
- **[Project Silicium](https://github.com/Project-Silicium/Mu-Silicium)** — Universal ARM64 UEFI platform images (`Mu-garnet`, etc.).
- **[ximiyad123](https://github.com/ximiyad123/)** — Maintainer & testing on **Redmi Note 13 Pro 5G (`garnet`)**.

## License

Licensed under the **BSD-2-Clause-Patent** license.
