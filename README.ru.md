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

## Быстрая установка (на примере Redmi Note 13 Pro 5G / `Mu-garnet.img`)

1. Скачайте **`garnet-bootmenu-esp.zip`** (или универсальный **`BOOTAA64.EFI`**) из [Релизов](https://github.com/param0/Android-UEFI-BootMenu/releases).
2. Распакуйте папку `EFI/` в корень вашего FAT32-раздела ESP:
   ```text
   /EFI/
   ├── BOOT/BOOTAA64.EFI         # Универсальный BootMenu
   ├── bootmenu/
   │   ├── settings.conf         # device = Redmi Note 13 Pro 5G, soc = SM7435
   │   └── device.dtb            # DTB устройства (для прямого запуска Android boot.img)
   ├── android/boot.img          # Образ boot.img вашего Android ROM
   ├── recovery/recovery.img     # Образ кастомного Recovery
   └── linux/grubaa64.efi        # Загрузчик Linux (Arch ARM / postmarketOS / etc.)
   ```
3. Запустите ваш образ Project Silicium (`Mu-garnet.img`) — UEFI автоматически откроет `\EFI\BOOT\BOOTAA64.EFI`.

---

## Сборка из исходников (любой Linux ПК, ~5 секунд)

Нужны `clang`, `lld`, `make`, `python3`, `git`:

```bash
git clone https://github.com/param0/Android-UEFI-BootMenu.git
cd Android-UEFI-BootMenu
./build.sh
# Готовый файл: ./BootMenu.efi -> скопировать на ESP как \EFI\BOOT\BOOTAA64.EFI
```
