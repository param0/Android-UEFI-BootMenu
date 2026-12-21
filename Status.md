# Device Status

| Symbol | Meaning |
|:------:|:-------:|
| ✅ | Working |
| ⚠️ | Partial / Depends on UEFI base |
| ❌ | Not Working |
| ❔ | Untested / Unknown |

---

## Verified Devices

<details>
<summary><b><strong>Qualcomm Snapdragon Devices</strong></b></summary>

<br>

<details>
<summary><b><strong>Snapdragon 8 Gen 3 (SM8650)</strong></b></summary>

### Nubia Z60 Ultra

> [!NOTE]
> Full standalone UEFI image with native Goodix GT9916 touchscreen driver and AVB signing is maintained in [`param0/Nubia-Z60-Ultra-UEFI`](https://github.com/param0/Nubia-Z60-Ultra-UEFI).

**State:** Active <br>
**Codename:** `cerro` (`NX721J`) <br>
**UEFI Base:** `Nubia-Z60-Ultra-UEFI` (EDK2 / Renegade) <br>
**Maintainer:** [param0](https://github.com/param0)

#### BootMenu Status

| Feature | Description | State |
|:--------|:------------|:-----:|
| 3-Zone OLED UI | 1116×2480 @ 120 Hz, 4×4 AA | ✅ |
| Side Buttons | Vol+, Vol-, Power | ✅ |
| Touchscreen | Native Goodix GT9916 (`Nubia-Z60-Ultra-UEFI`) | ✅ |
| Direct Android Boot | GKI v4 `boot.img` + `vendor_boot` + `init_boot` | ✅ |
| Direct Recovery Boot | AERA / TWRP / Lineage Recovery | ✅ |
| Linux Boot | Arch Linux ARM via GRUB (`\EFI\linux\grubaa64.efi`) | ✅ |
| USB Mass Storage | Full UFS access, watchdog disabled, re-entry fixed | ✅ |
| ABL Identity (`bootconfig.txt`) | Model, serial, SKU, OEM props | ✅ |
| Windows ARM64 Boot | Planned / WIP | ❔ |

</details>

<br>

<details>
<summary><b><strong>Snapdragon 7s Gen 2 (SM7435)</strong></b></summary>

### Redmi Note 13 Pro 5G

> [!TIP]
> To restore device model (`Redmi Note 13 Pro 5G`), serial number, and **Xiaomi Mi Camera**, place your ABL `/proc/bootconfig` dump at `\EFI\bootmenu\bootconfig.txt` (see [Guide.md](Guide.md#preserving-device-identity-bootconfigtxt)).

**State:** Active <br>
**Codename:** `garnet` <br>
**UEFI Base:** Project Silicium (`Mu-garnet.img` / `Mu-garnet-2026-11.img`) <br>
**Maintainers:** [param0](https://github.com/param0), [ximiyad123](https://github.com/ximiyad123/)

#### BootMenu Status

| Feature | Description | State |
|:--------|:------------|:-----:|
| 3-Zone OLED UI | Automatic GOP resolution scaling | ✅ |
| Side Buttons | Vol+, Vol-, Power | ✅ |
| Touchscreen | Depends on `Mu-garnet` `AbsolutePointer` driver | ⚠️ |
| Direct Android Boot | Works from ESP `\EFI\android\boot.img` or directly from `boot_a` (upper-RAM `AllocateAnyPages` fallback) | ✅ |
| Direct Recovery Boot | `\EFI\recovery\recovery.img` (GKI v4) | ✅ |
| Linux Boot | Working via GRUB / U-Boot / ARM64 `.efi` (`\EFI\linux\`) | ✅ |
| USB Mass Storage | Via `EFI_USB_MSD_PROTOCOL` (when provided by `Mu-garnet`) | ⚠️ |
| ABL Identity (`bootconfig.txt`) | Fixes `Unknown` model, serialno & Mi Camera | ✅ |
| Windows ARM64 Boot | Via `\EFI\windows\bootmgfw.efi` | ❔ |

</details>

</details>

---

<details>
<summary><b><strong>Universal / Other ARM64 Devices</strong></b></summary>

### Any Project Silicium / Mu-Qcom / EDK2 Device

**State:** Universal <br>
**Preset:** `universal/EFI/BOOT/BOOTAA64.EFI`

| Feature | Description | State |
|:--------|:------------|:-----:|
| Auto Device Detection | Reads model from SMBIOS or `\EFI\bootmenu\settings.conf` | ✅ |
| Direct Android / Recovery Boot | GKI v3/v4 & v0–v2, ESP or opposite `boot_a`/`boot_b` slot | ✅ |
| Drop-in Multiboot | Auto-discovers `.efi` / `.img` in `\EFI\<os_name>\` | ✅ |
| Input | `EFI_ABSOLUTE_POINTER_PROTOCOL` / `EFI_SIMPLE_POINTER_PROTOCOL` + Keys | ✅ |
| ABL Identity (`bootconfig.txt`) | Optional `\EFI\bootmenu\bootconfig.txt` merge | ✅ |

</details>
