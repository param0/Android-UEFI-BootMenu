# Building

> [!TIP]
> Building `BootMenu.efi` takes **~2–5 seconds** on Linux and requires **no Qualcomm / vendor blobs**.

## Requirements

- `git`
- `clang` & `lld` (`llvm`)
- `make`
- `python3`

<details>
<summary><b>Arch Linux / CachyOS</b></summary>

```bash
sudo pacman -S git clang lld llvm make python
```

</details>

<details>
<summary><b>Ubuntu / Debian</b></summary>

```bash
sudo apt install git clang lld llvm make python3 uuid-dev build-essential
```

</details>

<details>
<summary><b>Fedora</b></summary>

```bash
sudo dnf install git clang lld llvm make python3 libuuid-devel
```

</details>

---

## Build Steps

1. Clone the repository:
   ```bash
   git clone https://github.com/param0/Android-UEFI-BootMenu.git
   cd Android-UEFI-BootMenu
   ```

2. Run the build script (automatically clones upstream Tianocore EDK2 on first run, or pass an existing checkout via `EDK2=`):
   ```bash
   ./build.sh
   # Or reuse an existing local EDK2 tree:
   EDK2=/path/to/edk2 ./build.sh
   ```

3. Output binary:
   - `./BootMenu.efi` (~820 KiB PE32+ AARCH64 UEFI application)
   - Copy to your ESP partition as `\EFI\BOOT\BOOTAA64.EFI`.
