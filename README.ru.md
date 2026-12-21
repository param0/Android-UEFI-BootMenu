<div align="center">

<img src="assets/bootmenu.svg" width="96" height="96" alt="Android UEFI BootMenu Icon"/>

# Android UEFI BootMenu

**Универсальный ARM64 EDK2 UEFI мультибут-менеджер для любых Android-устройств с Project Silicium, Mu-Qcom или Renegade Project.**

Без привязки к конкретному процессору (SM8650 и т.д.) и без проприетарных блобов при сборке. Достаточно положить **`BOOTAA64.EFI`** на раздел ESP (`\EFI\BOOT\BOOTAA64.EFI`) — и вы получаете 3-зонный OLED-интерфейс с запуском Android / Linux / Windows / Recovery / Fastboot / EDL, тачскрином, USB Mass Storage, настройками и мини-играми.

![Arch](https://img.shields.io/badge/Архитектура-AARCH64%20UEFI-283852?style=flat-square)
![Platform](https://img.shields.io/badge/Совместимость-Project%20Silicium%20%7C%20EDK2-191D24?style=flat-square)
![UI](https://img.shields.io/badge/Интерфейс-3--Zone%20OLED%20%2B%204x4%20AA-283852?style=flat-square)
![Lang](https://img.shields.io/badge/Языки-RU%20%7C%20EN%20%7C%20ZH-191D24?style=flat-square)
![License](https://img.shields.io/badge/Лицензия-BSD--2--Clause--Patent-283852?style=flat-square)

[English](README.md) · [Русский](README.ru.md) · [Релизы](https://github.com/param0/Android-UEFI-BootMenu/releases)

</div>

---

## Возможности

| Функция | Подробности |
| :--- | :--- |
| **Универсальный ARM64 UEFI** | Собирается за ~5 секунд на чистом Tianocore **EDK2** — без блобов и привязки к конкретному SoC |
| **Автоопределение устройства** | Читает модель из SMBIOS, либо задаётся вручную в `\EFI\bootmenu\settings.conf` (`device = ...`, `soc = ...`) |
| **3-зонный OLED-дизайн** | Крупные Hero-плитки ОС (2 в ряд), ряд инструментов, нижний ряд сервисных режимов, сглаживание 4×4 AA, градиенты, 5 тёмных палитр |
| **Прямой запуск Android / Recovery** | Запускает GKI v3/v4 (и v0–v2) `boot.img` и `recovery.img` прямо с ESP; DTB берёт из `\EFI\bootmenu\device.dtb`, `\EFI\android\dtb` или системного FDT (`gFdtTableGuid`) |
| **Автообнаружение ОС** | Любой `.efi` (Linux GRUB/systemd-boot, Windows `bootmgfw.efi`) или `.img` в `\EFI\<имя_ос>\` появляется в меню сам |
| **Тачскрин + кнопки** | Стандартные `EFI_ABSOLUTE_POINTER_PROTOCOL` и `EFI_SIMPLE_POINTER_PROTOCOL` (работает с драйверами тача Project Silicium и USB-мышью) + `Vol+/-` / `Power` |
| **USB Mass Storage** | Проброс накопителя через `EFI_USB_MSD_PROTOCOL` с отключённым Watchdog (`SetWatchdogTimer(0)`) для больших объёмов |
| **Настройки и телеметрия** | Выбор ОС по умолчанию, порядок загрузки, таймер (`0..30с`), 5 палитр, RU/EN/ZH, ОЗУ/UFS/ESP/Uptime, UEFI Shell, мини-игры |

---

## Быстрая установка (универсальный архив + готовые пресеты)

1. Скачайте **`Android-UEFI-BootMenu-v1.0.0.zip`** (все варианты, пресеты и утилита патчинга) или отдельный **`BOOTAA64.EFI`** из [Релизов](https://github.com/param0/Android-UEFI-BootMenu/releases).
2. Выберите нужную папку внутри архива:
   - `universal/` — для **любого** ARM64-устройства с Project Silicium / Mu-Qcom / EDK2 (автоопределение модели из SMBIOS).
   - `garnet/` — **Redmi Note 13 Pro 5G (`garnet` / SM7435)**: готовый `EFI/` (`BOOTAA64.EFI`, `settings.conf`, `device.dtb`) + `Mu-garnet.img` (оригинал Project Silicium) + `Mu-garnet-2026-11.img` (с патчем `os_ver` под Android 17 / `2026-11` для TrustZone KeyMint).
   - `cerro/` — пресет для **Nubia Z60 Ultra (`cerro` / SM8650)** (полный образ с нативным тачем GT9916 и подписями AVB — в [Nubia-Z60-Ultra-UEFI](https://github.com/param0/Nubia-Z60-Ultra-UEFI)).
   - `tools/patch-uefi-osver.py` — универсальный скрипт для патча даты безопасности (`os_ver`) в любой `Mu-<device>.img` без Linux и пересборки EDK2.
3. Скопируйте папку `EFI/` в корень вашего FAT32-раздела ESP:
   ```text
   /EFI/
   ├── BOOT/BOOTAA64.EFI         # Универсальный BootMenu
   ├── bootmenu/
   │   ├── settings.conf         # Опционально: device = ..., soc = ...
   │   ├── device.dtb            # DTB устройства (для прямого запуска Android boot.img)
   │   └── bootconfig.txt        # Опционально: дамп /proc/bootconfig из Android (модель, серийник, Mi Cam)
   ├── android/boot.img          # Образ boot.img вашего Android ROM
   ├── recovery/recovery.img     # Образ кастомного Recovery
   └── linux/grubaa64.efi        # Загрузчик Linux (Arch ARM / postmarketOS / etc.)
   ```
4. Запустите или прошейте образ Project Silicium (`Mu-garnet-2026-11.img` или свой `Mu-*.img`) — UEFI автоматически откроет `\EFI\BOOT\BOOTAA64.EFI`.

> **Синхронизация даты патча Android (KeyMint) для любого устройства:**
> ```bash
> python3 tools/patch-uefi-osver.py --uefi Mu-garnet.img --boot android_boot.img -o Mu-garnet-patched.img
> ```

---

## Сборка из исходников (любой Linux ПК, ~5 секунд)

Нужны `clang`, `lld`, `make`, `python3`, `git`:

```bash
git clone https://github.com/param0/Android-UEFI-BootMenu.git
cd Android-UEFI-BootMenu
./build.sh
# Готовый файл: ./BootMenu.efi -> скопировать на ESP как \EFI\BOOT\BOOTAA64.EFI
```
