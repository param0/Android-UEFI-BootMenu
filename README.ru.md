<div align="center">

<img src="assets/bootmenu.svg" width="96" height="96" alt="Android UEFI BootMenu Icon"/>

# Android UEFI BootMenu

**Универсальный ARM64 EDK2 UEFI мультибут-менеджер для любых Android-устройств на базе Project Silicium, Mu-Qcom или Renegade Project.**

Без привязки к конкретному SoC и без проприетарных Qualcomm-блобов при сборке. Достаточно положить **`BOOTAA64.EFI`** на раздел ESP (`\EFI\BOOT\BOOTAA64.EFI`) — и вы получаете 3-зонный OLED-интерфейс с прямым запуском Android / Recovery, загрузкой Linux и Windows, поддержкой тачскрина и кнопок, USB Mass Storage, настройками и мини-играми.

![Arch](https://img.shields.io/badge/Архитектура-AARCH64%20UEFI-283852?style=flat-square)
![Platform](https://img.shields.io/badge/Совместимость-Project%20Silicium%20%7C%20EDK2-191D24?style=flat-square)
![UI](https://img.shields.io/badge/Интерфейс-3--Zone%20OLED%20%2B%204x4%20AA-283852?style=flat-square)
![Lang](https://img.shields.io/badge/Языки-RU%20%7C%20EN%20%7C%20ZH-191D24?style=flat-square)
![License](https://img.shields.io/badge/Лицензия-BSD--2--Clause--Patent-283852?style=flat-square)

[English](README.md) · [Русский](README.ru.md) · [Релизы](https://github.com/param0/Android-UEFI-BootMenu/releases) · [Статус устройств](#статус-устройств)

</div>

---

## Статус устройств

> **Обозначения:** ✅ Работает · 🟡 Частично / зависит от UEFI-базы · 🔧 Через опциональный файл на ESP

| Устройство | Кодовое имя | SoC | База UEFI | Запуск Android | Recovery | Linux / EFI | Тач / Кнопки | USB MSD | Модель и OEM-камера (`bootconfig.txt`) |
| :--- | :---: | :---: | :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Nubia Z60 Ultra** | `cerro` | SM8650 | [`Nubia-Z60-Ultra-UEFI`](https://github.com/param0/Nubia-Z60-Ultra-UEFI) | ✅ | ✅ | ✅ Arch ARM | ✅ Нативный GT9916 + Кнопки | ✅ | ✅ |
| **Redmi Note 13 Pro 5G** | `garnet` | SM7435 | Project Silicium (`Mu-garnet`) | ✅ | ✅ | ✅ U-Boot / EFI | 🟡 Silicium / Кнопки ✅ | ✅ | ✅ Чинит модель и Mi Cam |
| **Другие ARM64 устройства** | *universal* | Любой | Project Silicium / Mu-Qcom / EDK2 | ✅ | ✅ | ✅ Любой `.efi` | 🟡 AbsolutePointer / Кнопки ✅ | 🟡 | 🔧 Положить `bootconfig.txt` |

---

## Возможности

| Компонент | Подробности |
| :--- | :--- |
| **Универсальный ARM64 UEFI** | Собирается за ~2–5 секунд на чистом Tianocore **EDK2** — без проприетарных блобов и привязки к SoC |
| **Автоопределение устройства** | Читает модель из SMBIOS автоматически, либо задаётся вручную в `\EFI\bootmenu\settings.conf` (`device = ...`, `soc = ...`) |
| **3-зонный OLED-дизайн** | Hero-плитки ОС (2 в ряд), ряд инструментов, нижний сервисный ряд, сглаживание 4×4 AA, градиенты, 5 тёмных палитр |
| **Прямой запуск Android / Recovery** | Запускает GKI v3/v4 и v0–v2 `boot.img` / `recovery.img` с ESP **или напрямую с раздела `boot_a` / `boot_b`** (если UEFI прошит в соседний слот — класть `boot.img` на ESP не обязательно!) |
| **Сохранение ABL-идентичности** | Подхватывает `\EFI\bootmenu\bootconfig.txt` (дамп `/proc/bootconfig`) без дублей ключей — возвращает модель, серийник, SKU и проприетарные камеры (например Xiaomi Mi Camera) |
| **Умное выделение ОЗУ** | Выделяет ядро/initrd ниже 4 ГБ, а при фрагментированной нижней памяти (как на SM7435) автоматически переключается в верхнее ОЗУ (`AllocateAnyPages`) |
| **Автообнаружение ОС** | Любой `.efi` (GRUB, systemd-boot, Windows `bootmgfw.efi`) или `.img` в `\EFI\<имя_ос>\` появляется в меню сам |
| **Тачскрин + кнопки** | Стандартные `EFI_ABSOLUTE_POINTER_PROTOCOL` / `EFI_SIMPLE_POINTER_PROTOCOL` + `Vol+` / `Vol-` / `Power` |
| **USB Mass Storage** | Проброс UFS/eMMC через `EFI_USB_MSD_PROTOCOL` с отключённым Watchdog (`SetWatchdogTimer(0)`) для больших объёмов |

---

## Быстрая установка

### 1. Скачивание
Скачайте **`Android-UEFI-BootMenu-v1.0.0.zip`** (все пресеты + утилиты) или отдельный **`BOOTAA64.EFI`** из [Релизов](https://github.com/param0/Android-UEFI-BootMenu/releases).

Внутри архива:
- `universal/` — подходит для **любого** ARM64-устройства с Project Silicium / Mu-Qcom / EDK2.
- `garnet/` — **Redmi Note 13 Pro 5G (`garnet`)**: `EFI/` (`BOOTAA64.EFI`, `settings.conf`, `device.dtb`) + `Mu-garnet.img` + `Mu-garnet-2026-11.img`.
- `cerro/` — пресет для **Nubia Z60 Ultra (`cerro`)** (полный образ с нативным тачем GT9916 и подписями AVB — в [`Nubia-Z60-Ultra-UEFI`](https://github.com/param0/Nubia-Z60-Ultra-UEFI)).
- `tools/patch-uefi-osver.py` — кроссплатформенный патчер даты безопасности Android (`os_ver`) для любого `Mu-<device>.img`.

### 2. Структура раздела ESP
Скопируйте папку `EFI/` в корень FAT32-раздела ESP:
```text
/EFI/
├── BOOT/BOOTAA64.EFI         # Универсальный BootMenu (820 КБ)
├── bootmenu/
│   ├── settings.conf         # Опционально: device = ..., soc = ..., lang = ru/en/zh
│   ├── device.dtb            # Опционально: DTB устройства (fallback: \EFI\android\dtb -> системный FDT)
│   └── bootconfig.txt        # Опционально: дамп /proc/bootconfig от ABL (модель, серийник, Mi Camera)
├── android/boot.img          # Опционально, если Android уже прошит в соседнем слоте boot_a/boot_b
├── recovery/recovery.img     # Образ кастомного Recovery
└── linux/grubaa64.efi        # Arch Linux ARM / postmarketOS / и т.д.
```

> **Режим двух слотов (без `boot.img` на ESP):** если Android прошит в `boot_a`, а Project Silicium UEFI — в `boot_b` (или наоборот), BootMenu сам найдёт ядро Android (`>= 12 МБ`) в соседнем слоте, прочитает `boot_<слот>` + `vendor_boot_<слот>` и выставит правильный `androidboot.slot_suffix`.

---

## Возврат модели, серийника и OEM-камеры (`bootconfig.txt`)

При запуске Android через UEFI (в обход штатного Qualcomm ABL) в `bootconfig` отсутствуют ключи, которые обычно подставляет загрузчик производителя (`androidboot.serialno`, `androidboot.hardware.sku`, `androidboot.hwc`, `androidboot.camera.config` и др.). Из-за этого в системе модель может отображаться как **`Unknown`**, а проприетарные приложения вроде **Xiaomi Mi Camera** — не открываться.

Универсальное решение для **любого** устройства:
1. Один раз загрузитесь в Android штатно (через ABL / `boot_a`).
2. Снимите свой `bootconfig`:
   ```bash
   adb shell su -c "cat /proc/bootconfig" > bootconfig.txt
   ```
   *(На части прошивок работает и без рута: `adb shell cat /proc/bootconfig > bootconfig.txt`.)*
3. Положите файл на ESP по пути **`\EFI\bootmenu\bootconfig.txt`** (или `\EFI\android\bootconfig.txt`).

BootMenu сам отфильтрует дубли ключей с `vendor_boot` (чтобы не ломать `xbc_init`), динамически подставит `androidboot.slot_suffix` и `androidboot.mode`, а все ваши аппаратные и OEM-ключи передаст ядру 1-в-1.

---

## Синхронизация даты патча Android (`os_ver`)

Если после обновления ROM TrustZone KeyMint не расшифровывает `/data`, пропатчите `os_ver` в вашем `Mu-<device>.img` (Windows / Linux / macOS, только стандартный Python 3):

```bash
python3 tools/patch-uefi-osver.py --uefi Mu-garnet.img --boot android_boot.img -o Mu-garnet-patched.img
```

---

## Сборка из исходников (~2–5 секунд на Linux)

Нужны `clang`, `lld`, `make`, `python3`, `git`:

```bash
git clone https://github.com/param0/Android-UEFI-BootMenu.git
cd Android-UEFI-BootMenu
./build.sh
# Готовый файл: ./BootMenu.efi -> скопировать на ESP как \EFI\BOOT\BOOTAA64.EFI
```

С использованием уже скачанного EDK2:
```bash
EDK2=/path/to/edk2 ./build.sh
```
