#!/usr/bin/env python3
"""
Universal Android security patch level (os_ver) patcher for Project Silicium /
Mu-Qcom / EDK2 UEFI boot images (Mu-*.img, boot-uefi-*.img).

Supports both legacy Android boot headers (v0/v1/v2, os_ver at offset 44..48,
used by Project Silicium Mu-*.img) and GKI headers (v3/v4, os_ver at offset
16..20). Uses Python 3 standard library only (Windows / Linux / macOS).

Usage:
  python3 patch-uefi-osver.py --uefi Mu-garnet.img --boot android_boot.img -o Mu-garnet-patched.img
  python3 patch-uefi-osver.py --uefi Mu-garnet.img --date 2026-11 --android 16 -o Mu-garnet-2026-11.img
  python3 patch-uefi-osver.py --inspect Mu-garnet.img
"""

import argparse
import shutil
import struct
import sys
from pathlib import Path


def read_header_info(img_path: Path) -> tuple[int, int, int]:
    """Return (header_version, os_ver_offset, os_ver_value)."""
    with open(img_path, "rb") as f:
        hdr = f.read(64)
    if len(hdr) < 48 or hdr[:8] != b"ANDROID!":
        raise ValueError(f"Not a valid ANDROID! boot image: {img_path}")
    hdr_ver = struct.unpack("<I", hdr[40:44])[0]
    offset = 16 if hdr_ver >= 3 else 44
    osv = struct.unpack("<I", hdr[offset : offset + 4])[0]
    return hdr_ver, offset, osv


def encode_os_version(android_ver: str, patch_date: str) -> int:
    parts = [int(x) for x in android_ver.strip().split(".")]
    while len(parts) < 3:
        parts.append(0)
    maj, min_, pat = parts[0], parts[1], parts[2]
    yr_s, mo_s = patch_date.strip().split("-")
    yr = int(yr_s) - 2000
    mo = int(mo_s)
    if not (0 <= yr <= 127 and 1 <= mo <= 12):
        raise ValueError(f"Invalid patch date: {patch_date} (expected YYYY-MM)")
    return (
        ((maj & 0x7F) << 25)
        | ((min_ & 0x7F) << 18)
        | ((pat & 0x7F) << 11)
        | ((yr & 0x7F) << 4)
        | (mo & 0xF)
    )


def fmt_os_version(osv: int) -> str:
    if osv == 0:
        return "unset (0x00000000)"
    maj = (osv >> 25) & 0x7F
    min_ = (osv >> 18) & 0x7F
    pat = (osv >> 11) & 0x7F
    yr = 2000 + ((osv >> 4) & 0x7F)
    mo = osv & 0xF
    return f"Android {maj}.{min_}.{pat}, patch {yr}-{mo:02d} (0x{osv:08x})"


def main() -> None:
    p = argparse.ArgumentParser(
        description="Patch os_version / security patch level in any Project Silicium / UEFI boot image."
    )
    p.add_argument("--inspect", type=Path, help="Print header version and os_ver of an image and exit")
    p.add_argument("--uefi", type=Path, help="Input UEFI image (e.g. Mu-garnet.img)")
    p.add_argument("--boot", type=Path, help="Reference Android boot.img to copy os_ver from")
    p.add_argument("--date", type=str, help="Target security patch date YYYY-MM (e.g. 2026-11)")
    p.add_argument("--android", type=str, default="16.0.0", help="Target Android version (default: 16.0.0)")
    p.add_argument("-o", "--out", type=Path, help="Output patched UEFI image path")
    args = p.parse_args()

    if args.inspect:
        hv, off, osv = read_header_info(args.inspect)
        print(f"{args.inspect}: header v{hv}, os_ver@0x{off:02x} = {fmt_os_version(osv)}")
        return

    if not args.uefi or not args.uefi.is_file():
        sys.exit("Error: --uefi <path/to/Mu-device.img> is required.")

    uefi_hv, uefi_off, old_osv = read_header_info(args.uefi)
    if args.boot:
        _, _, target_osv = read_header_info(args.boot)
    elif args.date:
        target_osv = encode_os_version(args.android, args.date)
    else:
        sys.exit("Error: specify either --boot <android_boot.img> or --date YYYY-MM.")

    out_path = args.out or args.uefi.with_name(f"{args.uefi.stem}-patched{args.uefi.suffix}")
    shutil.copy2(args.uefi, out_path)
    with open(out_path, "r+b") as f:
        f.seek(uefi_off)
        f.write(struct.pack("<I", target_osv))

    print(f"Input : {args.uefi} (header v{uefi_hv}, was {fmt_os_version(old_osv)})")
    print(f"Output: {out_path} (now {fmt_os_version(target_osv)})")
    print("Note  : If your device enforces AVB on boot_a, re-sign with avbtool.py.")


if __name__ == "__main__":
    main()
