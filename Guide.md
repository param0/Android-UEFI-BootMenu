# Installation & Configuration Guide

## 1. Download Release Pack

Download **`Android-UEFI-BootMenu-v1.0.0.zip`** from [Releases](https://github.com/param0/Android-UEFI-BootMenu/releases).

Inside the archive:
- `universal/` — `EFI/BOOT/BOOTAA64.EFI` + generic `settings.conf` for any ARM64 Project Silicium / Mu-Qcom / EDK2 device.
- `garnet/` — **Redmi Note 13 Pro 5G (`garnet` / SM7435)**: `EFI/` (`BOOTAA64.EFI`, `settings.conf`, `device.dtb`) + `Mu-garnet.img` + `Mu-garnet-2026-11.img`.
- `cerro/` — **Nubia Z60 Ultra (`cerro` / SM8650)** preset.
- `tools/patch-uefi-osver.py` — cross-platform Android security patch (`os_ver`) patcher.

---

## 2. ESP Partition Layout

Copy the `EFI/` folder to the root of your FAT32 ESP partition:

```text
/EFI/
├── BOOT/BOOTAA64.EFI         # Universal BootMenu binary (820 KiB)
├── bootmenu/
│   ├── settings.conf         # Optional: device = ..., soc = ..., lang = ru/en/zh
│   ├── device.dtb            # Optional: device DTB (fallback: \EFI\android\dtb -> firmware FDT)
│   └── bootconfig.txt        # Optional: ABL /proc/bootconfig dump (model, serialno, OEM camera)
├── android/boot.img          # Optional if Android is in the opposite boot_a/boot_b slot
├── recovery/recovery.img     # Custom Recovery image
└── linux/grubaa64.efi        # Arch Linux ARM / postmarketOS / etc.
```

> [!NOTE]
> **Dual-Slot Mode (no `boot.img` on ESP required):**
> If you keep Android in `boot_a` and flash Project Silicium UEFI to `boot_b` (or vice versa), BootMenu automatically finds the Android kernel (`>= 12 MiB`) in the opposite slot, loads `boot_<slot>` + `vendor_boot_<slot>`, and passes the matching `androidboot.slot_suffix`.

---

## 3. Preserving Device Identity (`bootconfig.txt`)

When Android boots via UEFI instead of stock Qualcomm ABL, ABL-injected bootconfig keys (`androidboot.serialno`, `androidboot.hardware.sku`, `androidboot.hwc`, `androidboot.camera.config`, etc.) are missing. As a result, Android may show **`Unknown`** as the model/serial and OEM apps such as **Xiaomi Mi Camera** may fail to open.

To fix this on **any** device:

1. Boot Android once normally (through stock ABL / `boot_a`).
2. Dump your device's exact ABL bootconfig:
   ```bash
   adb shell su -c "cat /proc/bootconfig" > bootconfig.txt
   ```
   *(On some ROMs without root, `adb shell cat /proc/bootconfig > bootconfig.txt` also works.)*
3. Copy `bootconfig.txt` to **`\EFI\bootmenu\bootconfig.txt`** (or `\EFI\android\bootconfig.txt`) on your ESP.

BootMenu automatically deduplicates keys against `vendor_boot` (preventing `xbc_init` errors), dynamically manages `androidboot.slot_suffix` and `androidboot.mode`, and passes all hardware/OEM keys cleanly to the kernel.

---

## 4. Device Tree (`device.dtb`)

BootMenu resolves the Device Tree for Android/Recovery boot in this order:
1. `\EFI\bootmenu\device.dtb`
2. `\EFI\android\dtb`
3. Firmware FDT (`gFdtTableGuid`) provided by Project Silicium / EDK2

If your ROM requires its exact live DTB, dump it once from a normal Android boot:
```bash
adb shell su -c "cat /sys/firmware/fdt" > device.dtb
```
and place it at `\EFI\bootmenu\device.dtb`.

---

## 5. Android Security Patch Sync (`os_ver`)

If TrustZone KeyMint rejects `/data` decryption after a ROM security patch update, patch `os_ver` in your `Mu-<device>.img` (Windows / Linux / macOS, Python 3 stdlib only):

```bash
# Copy os_ver directly from your Android ROM's boot.img:
python3 tools/patch-uefi-osver.py --uefi Mu-garnet.img --boot android_boot.img -o Mu-garnet-patched.img

# Or specify Android version + patch month manually:
python3 tools/patch-uefi-osver.py --uefi Mu-garnet.img --date 2026-11 --android 17 -o Mu-garnet-2026-11.img
```
