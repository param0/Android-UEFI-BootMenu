<div align="center">

<img src="assets/bootmenu.svg" width="96" height="96" alt="Android UEFI BootMenu Icon"/>

# Android UEFI BootMenu

**Универсальный ARM64 EDK2 UEFI мультибут-менеджер для любых Android-устройств с Project Silicium, Mu-Qcom или Renegade Project.**

![Arch](https://img.shields.io/badge/Архитектура-AARCH64%20UEFI-283852?style=flat-square)
![Platform](https://img.shields.io/badge/Совместимость-Project%20Silicium%20%7C%20EDK2-191D24?style=flat-square)
![UI](https://img.shields.io/badge/Интерфейс-3--Zone%20OLED%20%2B%204x4%20AA-283852?style=flat-square)
![Lang](https://img.shields.io/badge/Языки-RU%20%7C%20EN%20%7C%20ZH-191D24?style=flat-square)
![License](https://img.shields.io/badge/Лицензия-BSD--2--Clause--Patent-283852?style=flat-square)

[English](README.md) · [Русский](README.ru.md) · [Релизы](https://github.com/param0/Android-UEFI-BootMenu/releases)

</div>

---

## Описание

**Android UEFI BootMenu** — самостоятельный универсальный `BOOTAA64.EFI` на базе чистого Tianocore **EDK2** без привязки к конкретному SoC и без проприетарных блобов при сборке. Положите файл на ESP (`\EFI\BOOT\BOOTAA64.EFI`) и запускайте **Android** (GKI v3/v4 и v0–v2, с ESP или напрямую с `boot_a`/`boot_b`), **Recovery**, **Linux** и **Windows** через 3-зонный OLED-интерфейс с тачем/кнопками, USB Mass Storage, настройками и мини-играми.

## Разделы

- **[Статус устройств (Status.md)](Status.md)** — Поддерживаемые и проверенные устройства (`Nubia Z60 Ultra`, `Redmi Note 13 Pro 5G`, универсальный режим)
- **[Руководство (Guide.md)](Guide.md)** — Установка, структура ESP, режим двух слотов, `bootconfig.txt` (модель, серийник, Mi Camera) и патчер `os_ver`
- **[Сборка (Building.md)](Building.md)** — Сборка `BOOTAA64.EFI` из исходников за ~2–5 секунд на Linux
- **[Релизы](https://github.com/param0/Android-UEFI-BootMenu/releases)** — Готовый `Android-UEFI-BootMenu-v1.0.0.zip`, пресеты устройств и отдельный `BOOTAA64.EFI`

## Частые вопросы

### **Поддерживается ли моё устройство?**
- Универсальный `BOOTAA64.EFI` работает на любом ARM64-устройстве с **Project Silicium / Mu-Qcom / Renegade / EDK2**. Проверенные модели и таблица функций — в **[Status.md](Status.md)**.

### **Почему в Android модель стала `Unknown` и не открывается Mi Camera?**
- Штатный загрузчик Qualcomm ABL подставляет в `bootconfig` ключи устройства (`androidboot.serialno`, `androidboot.hardware.sku`, `androidboot.hwc`, `androidboot.camera.config` и т.д.). Снимите их один раз из обычного Android командой `adb shell su -c "cat /proc/bootconfig" > bootconfig.txt` и положите файл в `\EFI\bootmenu\bootconfig.txt` — подробнее в **[Guide.md](Guide.md#preserving-device-identity-bootconfigtxt)**.

### **Нужно ли обязательно класть `boot.img` на ESP?**
- Только если UEFI прошит поверх активного слота Android. Если Android в `boot_a`, а UEFI в `boot_b` (или наоборот), BootMenu сам запустит Android напрямую с `boot_a` + `vendor_boot_a` без копирования `boot.img` на ESP.

## Благодарности

- **[Tianocore EDK2](https://github.com/tianocore/edk2)** — Базовая платформа UEFI.
- **[Renegade Project](https://github.com/edk2-porting/edk2-msm)** — Экосистема UEFI для Qualcomm ARM64.
- **[Project Silicium](https://github.com/Project-Silicium/Mu-Silicium)** — Универсальные UEFI-образы (`Mu-garnet` и др.).
- **[ximiyad123](https://github.com/ximiyad123/)** — Мейнтейнер и тестирование на **Redmi Note 13 Pro 5G (`garnet`)**.

## Лицензия

Распространяется под лицензией **BSD-2-Clause-Patent**.
