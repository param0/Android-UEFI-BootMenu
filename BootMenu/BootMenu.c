/** @file
  Меню загрузки (Veloclick × CheipOS):
    - строгий тёмный OLED-интерфейс (5 палитр);
    - автообнаружение пользовательских ОС из \EFI\<папка>\;
    - выбор ОС по умолчанию и изменение порядка загрузки в Настройках;
    - аппаратная поддержка тачскрина/указателя (AbsolutePointer + SimplePointer);
    - отключение UEFI Watchdog для стабильного USB Mass Storage без перезагрузок;
    - перезагрузка в Android / Recovery / Bootloader / EDL (SPMI SDAM + TCSR);
    - USB Mass Storage, Мини-игры, Настройки, UEFI Shell.
**/
#include "BootMenu.h"
#include "Lang.h"
#include <Protocol/SimpleTextIn.h>
#include <Protocol/SimpleTextInEx.h>
#include <Protocol/SimpleFileSystem.h>
#include <Protocol/BlockIo.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/DevicePath.h>
#include <Protocol/AbsolutePointer.h>
#include <Protocol/SimplePointer.h>
#include <PiDxe.h>
#include <Protocol/FirmwareVolume2.h>
#include <Guid/FileSystemVolumeLabelInfo.h>
#include <Library/DevicePathLib.h>

#define USB_BOOT_PATH  L"\\EFI\\BOOT\\BOOTAA64.EFI"
#define USB_MAX        4

STATIC EFI_GUID mUsb2HcGuid   = { 0x3e745226, 0x9818, 0x45b6, { 0xa2, 0xac, 0xd7, 0xcd, 0x0e, 0x8b, 0xa2, 0xbc } };
STATIC EFI_GUID mVolLabelGuid = EFI_FILE_SYSTEM_VOLUME_LABEL_ID;
STATIC EFI_HANDLE mUsbHandles[USB_MAX];
STATIC UINTN      mUsbCount = 0;

BOOLEAN IsUsbHandle (IN EFI_HANDLE Handle)
{
  EFI_DEVICE_PATH_PROTOCOL *Dp = DevicePathFromHandle (Handle);
  UINTN n = 0;
  if (Dp == NULL) { return FALSE; }
  for (; !IsDevicePathEnd (Dp) && n < 64; Dp = NextDevicePathNode (Dp), n++) {
    if (DevicePathNodeLength (Dp) < 4) { return FALSE; }
    if (DevicePathType (Dp) == MESSAGING_DEVICE_PATH &&
        (DevicePathSubType (Dp) == MSG_USB_DP ||
         DevicePathSubType (Dp) == MSG_USB_WWID_DP ||
         DevicePathSubType (Dp) == MSG_USB_CLASS_DP)) {
      return TRUE;
    }
  }
  return FALSE;
}

STATIC EFI_HANDLE UsbBootHandle (IN UINTN Index)
{
  return (Index < mUsbCount) ? mUsbHandles[Index] : NULL;
}

STATIC BOOLEAN UsbRefreshEntries (IN OUT MENU_CONFIG *Cfg)
{
  EFI_HANDLE *H = NULL, Found[USB_MAX];
  UINTN       N = 0, Cnt = 0, i, k;

  if (!EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &mUsb2HcGuid, NULL, &N, &H))) {
    for (i = 0; i < N; i++) { gBS->ConnectController (H[i], NULL, NULL, TRUE); }
    FreePool (H);
  }
  H = NULL; N = 0;
  if (!EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiSimpleFileSystemProtocolGuid, NULL, &N, &H))) {
    for (i = 0; i < N && Cnt < USB_MAX; i++) {
      EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *Fs = NULL;
      EFI_FILE_PROTOCOL *Root = NULL, *F = NULL;
      if (!IsUsbHandle (H[i]) ||
          EFI_ERROR (gBS->HandleProtocol (H[i], &gEfiSimpleFileSystemProtocolGuid, (VOID **)&Fs)) ||
          EFI_ERROR (Fs->OpenVolume (Fs, &Root))) {
        continue;
      }
      if (!EFI_ERROR (Root->Open (Root, &F, USB_BOOT_PATH, EFI_FILE_MODE_READ, 0))) {
        F->Close (F);
        Found[Cnt++] = H[i];
      }
      Root->Close (Root);
    }
    FreePool (H);
  }
  if (Cnt == mUsbCount && CompareMem (Found, mUsbHandles, Cnt * sizeof (EFI_HANDLE)) == 0) {
    return FALSE;
  }

  for (i = k = 0; i < Cfg->Count; i++) {
    if (Cfg->Entries[i].Action == ActionUsbBoot) { continue; }
    if (k != i) { CopyMem (&Cfg->Entries[k], &Cfg->Entries[i], sizeof (MENU_ENTRY)); }
    k++;
  }
  Cfg->Count = k;
  CopyMem (mUsbHandles, Found, Cnt * sizeof (EFI_HANDLE));
  mUsbCount = Cnt;

  for (i = 0; i < Cnt && Cfg->Count < MAX_ENTRIES; i++) {
    MENU_ENTRY *E = &Cfg->Entries[Cfg->Count++];
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *Fs = NULL;
    EFI_FILE_PROTOCOL *Root = NULL;
    UINT8   Buf[256];
    UINTN   Sz = sizeof (Buf) - 2;
    CHAR16 *Label = L"";
    ZeroMem (E, sizeof (*E));
    ZeroMem (Buf, sizeof (Buf));
    if (!EFI_ERROR (gBS->HandleProtocol (mUsbHandles[i], &gEfiSimpleFileSystemProtocolGuid, (VOID **)&Fs)) &&
        !EFI_ERROR (Fs->OpenVolume (Fs, &Root))) {
      if (!EFI_ERROR (Root->GetInfo (Root, &mVolLabelGuid, &Sz, Buf))) { Label = (CHAR16 *)Buf; }
      Root->Close (Root);
    }
    if (Label[0] == L'\0') {
      Label = (Cfg->Lang == LangRu) ? L"накопитель" : ((Cfg->Lang == LangZh) ? L"U 盘" : L"drive");
    }
    AsciiSPrint (E->Id, MAX_STR, "usb%u", (UINT32)i);
    UnicodeSPrint (E->Title, sizeof (E->Title), L"USB: %s", Label);
    StrCpyS (E->Subtitle, MAX_STR,
             (Cfg->Lang == LangRu) ? L"Загрузить с флешки" :
             ((Cfg->Lang == LangZh) ? L"从 U 盘启动" : L"Boot from USB drive"));
    StrCpyS (E->Arg, MAX_PATH_LEN, USB_BOOT_PATH);
    E->IconKind = IconUsb;
    E->Action   = ActionUsbBoot;
  }
  return TRUE;
}

STATIC EFI_STATUS UsbHostStart (VOID)
{
  EFI_GUID InitGuid = { 0x2DA15AC7, 0x4909, 0x4C4C, { 0xB8, 0xC3, 0xA7, 0x42, 0x19, 0x5E, 0xA4, 0x6E } };
  EFI_GUID PwrGuid  = { 0xE07DF17E, 0xE79E, 0x4150, { 0x93, 0x78, 0x50, 0x62, 0x3A, 0x14, 0x99, 0x4A } };
  struct {
    UINT64 Revision;
    VOID  *QueryCoreCount, *QueryCoreInfo;
    EFI_STATUS (EFIAPI *StartController)(VOID *, UINT32, UINT32);
  } *Init = NULL;
  struct {
    UINT64 Revision;
    VOID  *GetHwInfo;
    EFI_STATUS (EFIAPI *GetVbusDetect)(UINT8, BOOLEAN *);
    VOID  *Fn[7];
    EFI_STATUS (EFIAPI *SetVbusEn)(UINT8, BOOLEAN);
  } *Pwr = NULL;
  BOOLEAN     ExtVbus = FALSE;
  EFI_HANDLE *H = NULL;
  UINTN       N = 0, i;

  if (!EFI_ERROR (gBS->LocateProtocol (&PwrGuid, NULL, (VOID **)&Pwr)) &&
      Pwr != NULL && Pwr->GetVbusDetect != NULL) {
    Pwr->GetVbusDetect (0, &ExtVbus);
  }
  if (!EFI_ERROR (gBS->LocateProtocol (&InitGuid, NULL, (VOID **)&Init)) &&
      Init != NULL && Init->StartController != NULL) {
    Init->StartController (Init, 0, 0x01);
  }
  if (!ExtVbus && Pwr != NULL && Pwr->SetVbusEn != NULL) {
    Pwr->SetVbusEn (0, TRUE);
  }
  gBS->Stall (300000);

  if (EFI_ERROR (gBS->LocateHandleBuffer (AllHandles, NULL, NULL, &N, &H))) {
    return EFI_NOT_FOUND;
  }
  for (i = 0; i < N; i++) {
    VOID *P = NULL;
    if (!EFI_ERROR (gBS->HandleProtocol (H[i], &mUsb2HcGuid, &P)) || IsUsbHandle (H[i])) {
      gBS->ConnectController (H[i], NULL, NULL, TRUE);
    }
  }
  FreePool (H);
  H = NULL; N = 0;
  if (EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &mUsb2HcGuid, NULL, &N, &H)) || N == 0) {
    return EFI_NOT_READY;
  }
  FreePool (H);
  return EFI_SUCCESS;
}

#define CARD_H      112
#define CARD_GAP     12
#define PAD          40
#define LIST_TOP    172

STATIC CHAR16  mStatus[192];
STATIC BOOLEAN mStatusDanger;

STATIC VOID SetStatus (CONST CHAR16 *Text, BOOLEAN Danger)
{
  if (Text == NULL) { mStatus[0] = L'\0'; return; }
  StrCpyS (mStatus, ARRAY_SIZE (mStatus), Text);
  mStatusDanger = Danger;
}

STATIC ICON_KIND GuessIconKind (IN MENU_ENTRY *E)
{
  if (E->IconKind != IconDefault) { return E->IconKind; }
  if (E->Action == ActionMsd)      { return IconUsb; }
  if (E->Action == ActionGames)    { return IconGames; }
  if (E->Action == ActionSettings) { return IconSettings; }
  if (E->Action == ActionShell)    { return IconShell; }
  if (AsciiStrCmp (E->Id, "android") == 0)    { return IconAndroid; }
  if (AsciiStrCmp (E->Id, "arch") == 0)       { return IconLinux; }
  if (AsciiStrCmp (E->Id, "linux") == 0)      { return IconLinux; }
  if (AsciiStrCmp (E->Id, "windows") == 0)    { return IconWindows; }
  if (AsciiStrCmp (E->Id, "ios") == 0)        { return IconIos; }
  if (AsciiStrCmp (E->Id, "recovery") == 0)   { return IconRecovery; }
  if (AsciiStrCmp (E->Id, "bootloader") == 0) { return IconBootloader; }
  if (AsciiStrCmp (E->Id, "edl") == 0)        { return IconEdl; }
  return IconInfo;
}

STATIC VOID AddBuiltinItem (
  IN OUT MENU_CONFIG *Cfg,
  IN CONST CHAR8     *Id,
  IN CONST CHAR16    *Title,
  IN CONST CHAR16    *Subtitle,
  IN ICON_KIND        IconKind,
  IN MENU_ACTION      Action,
  IN CONST CHAR16    *Arg,
  IN BOOLEAN          Danger
  )
{
  MENU_ENTRY *E;
  if (Cfg->Count >= MAX_ENTRIES) { return; }
  E = &Cfg->Entries[Cfg->Count++];
  ZeroMem (E, sizeof (*E));
  AsciiStrCpyS (E->Id, MAX_STR, Id);
  StrCpyS (E->Title, MAX_STR, Title);
  StrCpyS (E->Subtitle, MAX_STR, Subtitle);
  E->IconKind = IconKind;
  E->Action   = Action;
  if (Arg != NULL) { StrCpyS (E->Arg, MAX_PATH_LEN, Arg); }
  E->Danger   = Danger;
}

STATIC CONST struct {
  CONST CHAR8  *Id;
  ICON_KIND     Icon;
  MENU_ACTION   Action;
  CONST CHAR16 *Ru, *RuSub;
  CONST CHAR16 *En, *EnSub;
  CONST CHAR16 *Zh, *ZhSub;
} mPowerItems[] = {
  { "usbboot",  IconUsb,     ActionUsbScan,
    L"С флешки",     L"Найти загрузочную флешку",
    L"USB boot",     L"Look for a bootable drive",
    L"U 盘启动",     L"扫描可启动 U 盘" },
  { "restart",  IconRestart, ActionRestart,
    L"Перезагрузка", L"Перезагрузить устройство",
    L"Reboot",       L"Restart the device",
    L"重启",         L"重新启动设备" },
  { "poweroff", IconPower,   ActionPowerOff,
    L"Выключить",    L"Выключить устройство",
    L"Power off",    L"Turn the device off",
    L"关机",         L"关闭设备电源" }
};

STATIC VOID AddPowerItems (MENU_CONFIG *Cfg)
{
  UINTN i;
  for (i = 0; i < ARRAY_SIZE (mPowerItems); i++) {
    CONST CHAR16 *T = (Cfg->Lang == LangRu) ? mPowerItems[i].Ru : ((Cfg->Lang == LangZh) ? mPowerItems[i].Zh : mPowerItems[i].En);
    CONST CHAR16 *S = (Cfg->Lang == LangRu) ? mPowerItems[i].RuSub : ((Cfg->Lang == LangZh) ? mPowerItems[i].ZhSub : mPowerItems[i].EnSub);
    AddBuiltinItem (Cfg, mPowerItems[i].Id, T, S, mPowerItems[i].Icon, mPowerItems[i].Action, L"", FALSE);
  }
}

VOID RefreshBuiltinEntries (IN OUT MENU_CONFIG *Cfg)
{
  UINTN i;
  for (i = 0; i < Cfg->Count; i++) {
    MENU_ENTRY *E = &Cfg->Entries[i];
    if (AsciiStrCmp (E->Id, "android") == 0) {
      StrCpyS (E->Title, MAX_STR, Tr (Cfg, STR_ITEM_ANDROID_TITLE));
      StrCpyS (E->Subtitle, MAX_STR, Tr (Cfg, STR_ITEM_ANDROID_SUB));
    } else if (AsciiStrCmp (E->Id, "arch") == 0 || AsciiStrCmp (E->Id, "linux") == 0) {
      StrCpyS (E->Title, MAX_STR, Tr (Cfg, STR_ITEM_ARCH_TITLE));
      StrCpyS (E->Subtitle, MAX_STR, Tr (Cfg, STR_ITEM_ARCH_SUB));
    } else if (AsciiStrCmp (E->Id, "windows") == 0) {
      StrCpyS (E->Title, MAX_STR, Tr (Cfg, STR_ITEM_WINDOWS_TITLE));
      StrCpyS (E->Subtitle, MAX_STR, Tr (Cfg, STR_ITEM_WINDOWS_SUB));
    } else if (AsciiStrCmp (E->Id, "ios") == 0) {
      StrCpyS (E->Title, MAX_STR, Tr (Cfg, STR_ITEM_IOS_TITLE));
      StrCpyS (E->Subtitle, MAX_STR, Tr (Cfg, STR_ITEM_IOS_SUB));
    } else if (AsciiStrCmp (E->Id, "msd") == 0) {
      StrCpyS (E->Title, MAX_STR, Tr (Cfg, STR_ITEM_MSD_TITLE));
      StrCpyS (E->Subtitle, MAX_STR, Tr (Cfg, STR_ITEM_MSD_SUB));
    } else if (AsciiStrCmp (E->Id, "games") == 0) {
      StrCpyS (E->Title, MAX_STR, Tr (Cfg, STR_ITEM_GAMES_TITLE));
      StrCpyS (E->Subtitle, MAX_STR, Tr (Cfg, STR_ITEM_GAMES_SUB));
    } else if (AsciiStrCmp (E->Id, "settings") == 0) {
      StrCpyS (E->Title, MAX_STR, Tr (Cfg, STR_ITEM_SETTINGS_TITLE));
      StrCpyS (E->Subtitle, MAX_STR, Tr (Cfg, STR_ITEM_SETTINGS_SUB));
    } else if (AsciiStrCmp (E->Id, "recovery") == 0) {
      StrCpyS (E->Title, MAX_STR, Tr (Cfg, STR_ITEM_RECOVERY_TITLE));
      StrCpyS (E->Subtitle, MAX_STR, Tr (Cfg, STR_ITEM_RECOVERY_SUB));
    } else if (AsciiStrCmp (E->Id, "bootloader") == 0) {
      StrCpyS (E->Title, MAX_STR, Tr (Cfg, STR_ITEM_BOOTLOADER_TITLE));
      StrCpyS (E->Subtitle, MAX_STR, Tr (Cfg, STR_ITEM_BOOTLOADER_SUB));
    } else if (AsciiStrCmp (E->Id, "edl") == 0) {
      StrCpyS (E->Title, MAX_STR, Tr (Cfg, STR_ITEM_EDL_TITLE));
      StrCpyS (E->Subtitle, MAX_STR, Tr (Cfg, STR_ITEM_EDL_SUB));
    } else {
      UINTN k;
      for (k = 0; k < ARRAY_SIZE (mPowerItems); k++) {
        if (AsciiStrCmp (E->Id, mPowerItems[k].Id) == 0) {
          CONST CHAR16 *T = (Cfg->Lang == LangRu) ? mPowerItems[k].Ru : ((Cfg->Lang == LangZh) ? mPowerItems[k].Zh : mPowerItems[k].En);
          CONST CHAR16 *S = (Cfg->Lang == LangRu) ? mPowerItems[k].RuSub : ((Cfg->Lang == LangZh) ? mPowerItems[k].ZhSub : mPowerItems[k].EnSub);
          StrCpyS (E->Title, MAX_STR, T);
          StrCpyS (E->Subtitle, MAX_STR, S);
        }
      }
    }
  }
}

STATIC CONST CHAR16 *FindFirstOnEsp (IN CONST CHAR16 *CONST *Paths, IN UINTN Count)
{
  UINTN i;
  for (i = 0; i < Count; i++) {
    if (EspFileExists (Paths[i])) { return Paths[i]; }
  }
  return NULL;
}

STATIC CONST CHAR16 *CONST mWinPaths[] = {
  L"\\EFI\\windows\\bootmgfw.efi",
  L"\\EFI\\windows\\bootaa64.efi",
  L"\\EFI\\Microsoft\\Boot\\bootmgfw.efi"
};

STATIC CONST CHAR16 *CONST mIosPaths[] = {
  L"\\EFI\\ios\\bootaa64.efi",
  L"\\EFI\\ios\\iboot.efi",
  L"\\EFI\\ios\\boot.efi",
  L"\\EFI\\ios\\opencore.efi"
};

STATIC VOID FillBuiltin (MENU_CONFIG *Cfg)
{
  CONST CHAR16 *WinFound = FindFirstOnEsp (mWinPaths, ARRAY_SIZE (mWinPaths));
  CONST CHAR16 *IosFound = FindFirstOnEsp (mIosPaths, ARRAY_SIZE (mIosPaths));

  Cfg->Count = 0;
  AddBuiltinItem (Cfg, "android",    Tr (Cfg, STR_ITEM_ANDROID_TITLE),    Tr (Cfg, STR_ITEM_ANDROID_SUB),    IconAndroid,    ActionReboot,    L"",                           FALSE);
  AddBuiltinItem (Cfg, "linux",      Tr (Cfg, STR_ITEM_ARCH_TITLE),       Tr (Cfg, STR_ITEM_ARCH_SUB),       IconLinux,      ActionChainload, L"\\EFI\\linux\\grubaa64.efi", FALSE);
  if (WinFound != NULL) {
    AddBuiltinItem (Cfg, "windows",  Tr (Cfg, STR_ITEM_WINDOWS_TITLE),    Tr (Cfg, STR_ITEM_WINDOWS_SUB),    IconWindows,    ActionChainload, WinFound,                      FALSE);
  }
  if (IosFound != NULL) {
    AddBuiltinItem (Cfg, "ios",      Tr (Cfg, STR_ITEM_IOS_TITLE),        Tr (Cfg, STR_ITEM_IOS_SUB),        IconIos,        ActionChainload, IosFound,                      FALSE);
  }
  AddBuiltinItem (Cfg, "msd",        Tr (Cfg, STR_ITEM_MSD_TITLE),        Tr (Cfg, STR_ITEM_MSD_SUB),        IconUsb,        ActionMsd,       L"",                           FALSE);
  AddBuiltinItem (Cfg, "games",      Tr (Cfg, STR_ITEM_GAMES_TITLE),      Tr (Cfg, STR_ITEM_GAMES_SUB),      IconGames,      ActionGames,     L"",                           FALSE);
  AddBuiltinItem (Cfg, "settings",   Tr (Cfg, STR_ITEM_SETTINGS_TITLE),   Tr (Cfg, STR_ITEM_SETTINGS_SUB),   IconSettings,   ActionSettings,  L"",                           FALSE);
  AddBuiltinItem (Cfg, "recovery",   Tr (Cfg, STR_ITEM_RECOVERY_TITLE),   Tr (Cfg, STR_ITEM_RECOVERY_SUB),   IconRecovery,   ActionReboot,    L"recovery",                   FALSE);
  AddBuiltinItem (Cfg, "bootloader", Tr (Cfg, STR_ITEM_BOOTLOADER_TITLE), Tr (Cfg, STR_ITEM_BOOTLOADER_SUB), IconBootloader, ActionReboot,    L"bootloader",                 FALSE);
  AddBuiltinItem (Cfg, "edl",        Tr (Cfg, STR_ITEM_EDL_TITLE),        Tr (Cfg, STR_ITEM_EDL_SUB),        IconEdl,        ActionReboot,    L"edl",                        TRUE);
  AddPowerItems (Cfg);
}

STATIC VOID LoadIcons (EFI_HANDLE ImageHandle, MENU_CONFIG *Cfg)
{
  UINTN i;
  for (i = 0; i < Cfg->Count; i++) {
    MENU_ENTRY *E = &Cfg->Entries[i];
    if (E->Icon[0] == L'\0') { continue; }
    ImageLoadFile (ImageHandle, E->Icon, &E->IconPixels, &E->IconW, &E->IconH);
  }
}

typedef struct {
  INTN X, Y, W, H;
} UI_RECT;

STATIC UI_RECT mItemRect[MAX_ENTRIES];

STATIC UINTN EntryZone (IN CONST MENU_ENTRY *E)
{
  if (E->Action == ActionMsd || E->Action == ActionSettings || E->Action == ActionGames ||
      E->Action == ActionShell || E->Action == ActionUsbScan) {
    return 1; // Инструменты
  }
  if (E->Action == ActionPowerOff || E->Action == ActionRestart ||
      AsciiStrCmp (E->Id, "recovery") == 0 ||
      AsciiStrCmp (E->Id, "bootloader") == 0 ||
      AsciiStrCmp (E->Id, "edl") == 0) {
    return 2; // Сервис
  }
  return 0; // Операционные системы
}

/* Порядок выбора кнопками = порядок на экране: системы, инструменты, сервис */
STATIC VOID SortByZone (IN OUT MENU_CONFIG *Cfg)
{
  MENU_ENTRY *Tmp = AllocatePool (sizeof (MENU_ENTRY) * MAX_ENTRIES);
  UINTN       z, i, n = 0;
  if (Tmp == NULL) { return; }
  for (z = 0; z < 3; z++) {
    for (i = 0; i < Cfg->Count; i++) {
      if (EntryZone (&Cfg->Entries[i]) == z) { CopyMem (&Tmp[n++], &Cfg->Entries[i], sizeof (MENU_ENTRY)); }
    }
  }
  CopyMem (Cfg->Entries, Tmp, n * sizeof (MENU_ENTRY));
  FreePool (Tmp);
}

STATIC VOID DrawSectionLabel (IN CANVAS *C, INTN X, INTN Y, IN CONST CHAR16 *Label, IN THEME *T)
{
  DrawText (C, X, Y, (CHAR16 *)Label, T->TextDim, FALSE);
}

STATIC VOID Render (CANVAS *C, MENU_CONFIG *Cfg, UINTN Sel, INTN Remain)
{
  THEME *T = &Cfg->Theme;
  UINTN  i;
  INTN   y, cardW;
  CHAR16 Buf[96];
  UINTN  OsIdx[MAX_ENTRIES], ToolIdx[MAX_ENTRIES], SvcIdx[MAX_ENTRIES];
  UINTN  OsCnt = 0, ToolCnt = 0, SvcCnt = 0;

  ZeroMem (mItemRect, sizeof (mItemRect));
  for (i = 0; i < Cfg->Count; i++) {
    UINTN z = EntryZone (&Cfg->Entries[i]);
    if (z == 0)      { OsIdx[OsCnt++]     = i; }
    else if (z == 1) { ToolIdx[ToolCnt++] = i; }
    else             { SvcIdx[SvcCnt++]   = i; }
  }

  DrawFill (C, 0, 0, (INTN)C->W, (INTN)C->H, T->Bg);
  cardW = (INTN)C->W - PAD * 2;

  // ---- Header ----
  DrawText (C, PAD, 56, (CHAR16 *)Tr (Cfg, STR_APP_TITLE), T->Text, TRUE);

  // Правый статусный чип: SoC/архитектура + индикатор тачскрина/указателя
  {
    CHAR16 *Badge = Cfg->SocName[0] ? Cfg->SocName : L"ARM64";
    INTN    Bw = (INTN)TextWidth (Badge, FALSE) + 56;
    INTN    Bx = (INTN)C->W - PAD - Bw;
    DrawRoundedOutline (C, Bx, 54, Bw, 44, 12, 1, T->Outline, T->Surface);
    DrawCircle (C, Bx + 20, 76, 5, HasTouchProtocol () ? 0x22C55E : T->TextDim);
    DrawText (C, Bx + 36, 63, Badge, T->Text, FALSE);
  }

  // Подзаголовок + тонкая 4px линия прогресса автозагрузки
  if (Remain >= 0 && Cfg->Timeout > 0) {
    INTN BarW = cardW * Remain / (INTN)Cfg->Timeout;
    UnicodeSPrint (Buf, sizeof (Buf), Tr (Cfg, STR_AUTOBOOT_FMT), Remain);
    DrawText (C, PAD, 114, Buf, T->Accent, FALSE);
    DrawRounded (C, PAD, 156, cardW, 5, 2, T->Outline);
    if (BarW > 5) {
      DrawRounded (C, PAD, 156, BarW, 5, 2, T->Accent);
    }
  } else {
    CHAR16 *Sub = Cfg->DeviceName[0] ? Cfg->DeviceName : (CHAR16 *)Tr (Cfg, STR_SUBTITLE_DEVICE);
    DrawText (C, PAD, 114, Sub, T->TextDim, FALSE);
    DrawFill (C, PAD, 158, cardW, 1, T->Outline);
  }

  y = 192;

  // ---- ZONE 0: Операционные системы (крупные Hero-плитки, 2 колонки) ----
  if (OsCnt > 0) {
    UINTN Rows = (OsCnt + 1) / 2;
    INTN  Gap  = 18;
    INTN  TileW = (OsCnt == 1) ? cardW : (cardW - Gap) / 2;
    INTN  TileH = (Rows == 1) ? 310 : ((Rows == 2) ? 240 : 184);
    UINTN k;

    DrawSectionLabel (C, PAD + 4, y, (Cfg->Lang == LangRu) ? L"СИСТЕМЫ" : L"SYSTEMS", T);
    y += 40;

    for (k = 0; k < OsCnt; k++) {
      UINTN       Idx    = OsIdx[k];
      MENU_ENTRY *E      = &Cfg->Entries[Idx];
      BOOLEAN     Cur    = (BOOLEAN)(Idx == Sel);
      BOOLEAN     IsDef  = (BOOLEAN)(Cfg->Default[0] != '\0' && AsciiStrCmp (E->Id, Cfg->Default) == 0);
      UINTN       Col    = k % 2;
      UINTN       Row    = k / 2;
      BOOLEAN     IsLastOdd = (BOOLEAN)(k == OsCnt - 1 && (OsCnt % 2) == 1);
      INTN        Tw     = IsLastOdd ? cardW : TileW;
      INTN        Tx     = PAD + (INTN)Col * (TileW + Gap);
      INTN        Ty     = y + (INTN)Row * (TileH + Gap);
      UINT32      TopBg  = Cur ? T->PrimaryContainer : T->SurfaceHigh;
      UINT32      BotBg  = T->Surface;
      UINT32      Border = Cur ? T->Accent : T->Outline;
      UINT32      IconBg = Cur ? T->Accent : T->Bg;
      UINT32      IconFg = Cur ? T->AccentText : T->Text;
      INTN        IconS  = (Rows == 1) ? 76 : 64;
      CHAR16      CutT[MAX_STR], CutS[MAX_STR];

      mItemRect[Idx].X = Tx; mItemRect[Idx].Y = Ty;
      mItemRect[Idx].W = Tw; mItemRect[Idx].H = TileH;

      DrawRoundedOutlineGradV (C, Tx, Ty, Tw, TileH, 24, Cur ? 2 : 1, Border, TopBg, BotBg);

      // Плитка иконки слева сверху
      DrawRounded (C, Tx + 26, Ty + 26, IconS, IconS, 18, IconBg);
      if (E->IconPixels != NULL) {
        DrawBlt (C, E->IconPixels, E->IconW, E->IconH, Tx + 34, Ty + 34, (UINTN)(IconS - 16), (UINTN)(IconS - 16));
      } else {
        DrawMaterialIcon (C, GuessIconKind (E), Tx + 34, Ty + 34, IconS - 16, IconFg);
      }

      // Бейдж DEFAULT справа сверху
      if (IsDef) {
        CHAR16 *DefLbl = L"DEFAULT";
        INTN    Dw = (INTN)TextWidth (DefLbl, FALSE) + 22;
        DrawRoundedOutline (C, Tx + Tw - Dw - 22, Ty + 28, Dw, 34, 9, 1, T->Accent, T->Bg);
        DrawText (C, Tx + Tw - Dw - 11, Ty + 33, DefLbl, T->Accent, FALSE);
      } else if (Cur) {
        DrawCircle (C, Tx + Tw - 34, Ty + 46, 6, T->Accent);
      }

      // Название и подпись снизу
      TextEllipsize (E->Title, CutT, MAX_STR, Tw - 52, TRUE);
      DrawText (C, Tx + 26, Ty + TileH - 104, CutT, Cur ? T->OnPrimaryContainer : T->Text, TRUE);
      TextEllipsize (E->Subtitle, CutS, MAX_STR, Tw - 52, FALSE);
      DrawText (C, Tx + 26, Ty + TileH - 52, CutS, T->TextDim, FALSE);
    }

    y += (INTN)Rows * (TileH + Gap) + 24;
  }

  // ---- ZONE 1: Инструменты (горизонтальный ряд из 3 плиток) ----
  if (ToolCnt > 0) {
    INTN  Gap   = 16;
    UINTN Cols  = (ToolCnt > 3) ? 3 : ToolCnt;
    INTN  TileW = (cardW - Gap * (INTN)(Cols - 1)) / (INTN)Cols;
    INTN  TileH = 176;
    UINTN k;

    DrawSectionLabel (C, PAD + 4, y, (Cfg->Lang == LangRu) ? L"ИНСТРУМЕНТЫ" : L"TOOLS", T);
    y += 40;

    for (k = 0; k < ToolCnt; k++) {
      UINTN       Idx    = ToolIdx[k];
      MENU_ENTRY *E      = &Cfg->Entries[Idx];
      BOOLEAN     Cur    = (BOOLEAN)(Idx == Sel);
      UINTN       Col    = k % Cols;
      UINTN       Row    = k / Cols;
      INTN        Tx     = PAD + (INTN)Col * (TileW + Gap);
      INTN        Ty     = y + (INTN)Row * (TileH + Gap);
      UINT32      TopBg  = Cur ? T->PrimaryContainer : T->SurfaceHigh;
      UINT32      Border = Cur ? T->Accent : T->Outline;
      UINT32      IconBg = Cur ? T->Accent : T->Bg;
      UINT32      IconFg = Cur ? T->AccentText : T->Text;
      CHAR16      CutT[MAX_STR];
      INTN        TwText;

      mItemRect[Idx].X = Tx; mItemRect[Idx].Y = Ty;
      mItemRect[Idx].W = TileW; mItemRect[Idx].H = TileH;

      DrawRoundedOutlineGradV (C, Tx, Ty, TileW, TileH, 20, Cur ? 2 : 1, Border, TopBg, T->Surface);

      DrawRounded (C, Tx + (TileW - 60) / 2, Ty + 26, 60, 60, 16, IconBg);
      DrawMaterialIcon (C, GuessIconKind (E), Tx + (TileW - 44) / 2, Ty + 34, 44, IconFg);

      TextEllipsize (E->Title, CutT, MAX_STR, TileW - 24, FALSE);
      TwText = (INTN)TextWidth (CutT, FALSE);
      DrawText (C, Tx + (TileW - TwText) / 2, Ty + 108, CutT, Cur ? T->OnPrimaryContainer : T->Text, FALSE);
    }

    y += (INTN)((ToolCnt + Cols - 1) / Cols) * (TileH + Gap) + 24;
  }

  // ---- ZONE 2: Сервисные режимы (компактные кнопки внизу) ----
  if (SvcCnt > 0) {
    INTN  Gap   = 16;
    UINTN Cols  = (SvcCnt > 3) ? 3 : SvcCnt;
    INTN  TileW = (cardW - Gap * (INTN)(Cols - 1)) / (INTN)Cols;
    INTN  TileH = 104;
    UINTN k;

    DrawSectionLabel (C, PAD + 4, y, (Cfg->Lang == LangRu) ? L"СЕРВИС" : L"SERVICE", T);
    y += 40;

    for (k = 0; k < SvcCnt; k++) {
      UINTN       Idx    = SvcIdx[k];
      MENU_ENTRY *E      = &Cfg->Entries[Idx];
      BOOLEAN     Cur    = (BOOLEAN)(Idx == Sel);
      UINTN       Col    = k % Cols;
      UINTN       Row    = k / Cols;
      INTN        Tx     = PAD + (INTN)Col * (TileW + Gap);
      INTN        Ty     = y + (INTN)Row * (TileH + Gap);
      UINT32      TopBg  = Cur ? (E->Danger ? T->DangerContainer : T->PrimaryContainer) : T->Surface;
      UINT32      Border = Cur ? (E->Danger ? T->Danger : T->Accent) : T->Outline;
      UINT32      Fg     = E->Danger ? T->Danger : (Cur ? T->OnPrimaryContainer : T->Text);
      CHAR16      CutT[MAX_STR];

      mItemRect[Idx].X = Tx; mItemRect[Idx].Y = Ty;
      mItemRect[Idx].W = TileW; mItemRect[Idx].H = TileH;

      DrawRoundedOutlineGradV (C, Tx, Ty, TileW, TileH, 18, Cur ? 2 : 1, Border, TopBg, T->Surface);

      DrawMaterialIcon (C, GuessIconKind (E), Tx + 20, Ty + (TileH - 40) / 2, 40,
                        Cur ? (E->Danger ? T->Danger : T->Accent) : Fg);

      TextEllipsize (E->Title, CutT, MAX_STR, TileW - 84, FALSE);
      DrawText (C, Tx + 70, Ty + (TileH - (INTN)TextHeight (FALSE)) / 2, CutT, Fg, FALSE);
    }
  }

  // Строка состояния (ошибка/подсказка)
  if (mStatus[0] != L'\0') {
    DrawText (C, PAD, (INTN)C->H - 148, mStatus, mStatusDanger ? T->Danger : T->Accent, FALSE);
  }

  // ---- Нижняя панель подсказок ----
  DrawRoundedOutline (C, PAD, (INTN)C->H - 96, cardW, 56, 14, 1, T->Outline, T->Surface);
  {
    CHAR16 *Hint = (CHAR16 *)Tr (Cfg, STR_HINT_MAIN);
    DrawText (C, (INTN)C->W / 2 - (INTN)TextWidth (Hint, FALSE) / 2, (INTN)C->H - 80, Hint, T->TextDim, FALSE);
  }

  CanvasPresent (C);
}

STATIC EFI_STATUS DoChainloadOn (EFI_HANDLE ImageHandle, CHAR16 *Path, EFI_HANDLE Only)
{
  EFI_STATUS                        Status;
  EFI_DEVICE_PATH_PROTOCOL         *Dp;
  EFI_HANDLE                        Child = NULL;
  EFI_HANDLE                       *Handles = NULL;
  UINTN                             Count = 0, i;

  if (Path == NULL || Path[0] == L'\0') { return EFI_INVALID_PARAMETER; }

  Status = gBS->LocateHandleBuffer (ByProtocol, &gEfiSimpleFileSystemProtocolGuid,
                                    NULL, &Count, &Handles);
  if (EFI_ERROR (Status) || Count == 0) { return EFI_NOT_FOUND; }

  Status = EFI_NOT_FOUND;
  for (i = 0; i < Count; i++) {
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *Fs;
    EFI_FILE_PROTOCOL *Root, *File;
    if (Only != NULL ? (Handles[i] != Only) : IsUsbHandle (Handles[i])) {
      continue;
    }
    if (EFI_ERROR (gBS->HandleProtocol (Handles[i], &gEfiSimpleFileSystemProtocolGuid, (VOID **)&Fs))) {
      continue;
    }
    if (EFI_ERROR (Fs->OpenVolume (Fs, &Root))) {
      continue;
    }
    if (!EFI_ERROR (Root->Open (Root, &File, Path, EFI_FILE_MODE_READ, 0))) {
      File->Close (File);
      Root->Close (Root);
      Dp = FileDevicePath (Handles[i], Path);
      FreePool (Handles);
      if (Dp == NULL) { return EFI_OUT_OF_RESOURCES; }
      Status = gBS->LoadImage (FALSE, ImageHandle, Dp, NULL, 0, &Child);
      FreePool (Dp);
      if (EFI_ERROR (Status)) { return Status; }
      return gBS->StartImage (Child, NULL, NULL);
    }
    Root->Close (Root);
  }
  FreePool (Handles);
  return Status;
}

STATIC EFI_STATUS DoChainload (EFI_HANDLE ImageHandle, CHAR16 *Path)
{
  return DoChainloadOn (ImageHandle, Path, NULL);
}

/* Опциональная подмена MBR в памяти из \EFI\bootmenu\ventoy.mbr при чтении LBA 0 флешки */
STATIC EFI_BLOCK_READ mMbrRead = NULL;
STATIC UINT8         *mMbrCode = NULL;
STATIC EFI_STATUS EFIAPI MbrRead (EFI_BLOCK_IO_PROTOCOL *This, UINT32 MediaId, EFI_LBA Lba, UINTN Size, VOID *Buf)
{
  EFI_STATUS St = mMbrRead (This, MediaId, Lba, Size, Buf);
  if (!EFI_ERROR (St) && Lba == 0 && Size >= 512 && Buf != NULL) {
    CopyMem (Buf, mMbrCode, 440);
  }
  return St;
}

STATIC EFI_STATUS UsbChainload (EFI_HANDLE ImageHandle, UINTN Idx)
{
  EFI_HANDLE               H = UsbBootHandle (Idx);
  EFI_BLOCK_IO_PROTOCOL   *Disk = NULL;
  EFI_DEVICE_PATH_PROTOCOL *Dp;
  EFI_HANDLE              *All = NULL;
  UINTN                    N = 0, i, Sz = 0;
  VOID                    *Buf = NULL;
  EFI_STATUS               St;

  if (H == NULL) { return EFI_NOT_FOUND; }
  if (!EFI_ERROR (EspReadFile (L"\\EFI\\bootmenu\\ventoy.mbr", 512, &Buf, &Sz)) && Sz >= 440 &&
      (Dp = DevicePathFromHandle (H)) != NULL &&
      !EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiBlockIoProtocolGuid, NULL, &N, &All))) {
    for (i = 0; i < N; i++) {
      EFI_DEVICE_PATH_PROTOCOL *D = DevicePathFromHandle (All[i]);
      EFI_BLOCK_IO_PROTOCOL    *B = NULL;
      UINTN                     L;
      if (D == NULL || EFI_ERROR (gBS->HandleProtocol (All[i], &gEfiBlockIoProtocolGuid, (VOID **)&B)) ||
          B->Media == NULL || B->Media->LogicalPartition) {
        continue;
      }
      L = GetDevicePathSize (D) - END_DEVICE_PATH_LENGTH;
      if (L > 0 && GetDevicePathSize (Dp) > L && CompareMem (D, Dp, L) == 0) {
        Disk = B;
        break;
      }
    }
    FreePool (All);
    if (Disk != NULL) {
      mMbrCode         = Buf;
      mMbrRead         = Disk->ReadBlocks;
      Disk->ReadBlocks = MbrRead;
    } else {
      FreePool (Buf);
    }
  }
  St = DoChainloadOn (ImageHandle, USB_BOOT_PATH, H);
  if (Disk != NULL) {
    Disk->ReadBlocks = mMbrRead;
    FreePool (mMbrCode);
    mMbrCode = NULL;
    mMbrRead = NULL;
  }
  return St;
}

EFI_STATUS LaunchFvApp (IN EFI_HANDLE ImageHandle, IN EFI_GUID *FileGuid)
{
  EFI_STATUS                     Status;
  EFI_HANDLE                    *Handles = NULL;
  UINTN                          Count = 0, i;
  EFI_FIRMWARE_VOLUME2_PROTOCOL *Fv;
  VOID                          *Buf = NULL;
  UINTN                          BufSize = 0;
  UINT32                         Auth = 0;
  EFI_HANDLE                     Child = NULL;

  Status = gBS->LocateHandleBuffer (ByProtocol, &gEfiFirmwareVolume2ProtocolGuid, NULL, &Count, &Handles);
  if (EFI_ERROR (Status)) { return Status; }

  Status = EFI_NOT_FOUND;
  for (i = 0; i < Count; i++) {
    if (EFI_ERROR (gBS->HandleProtocol (Handles[i], &gEfiFirmwareVolume2ProtocolGuid, (VOID **)&Fv))) {
      continue;
    }
    Buf = NULL; BufSize = 0;
    Status = Fv->ReadSection (Fv, FileGuid, EFI_SECTION_PE32, 0, &Buf, &BufSize, &Auth);
    if (!EFI_ERROR (Status) && Buf != NULL) {
      Status = gBS->LoadImage (FALSE, ImageHandle, NULL, Buf, BufSize, &Child);
      FreePool (Buf);
      if (!EFI_ERROR (Status)) {
        Status = gBS->StartImage (Child, NULL, NULL);
      }
      break;
    }
  }
  FreePool (Handles);
  return Status;
}

STATIC EFI_STATUS TryChainloadList (EFI_HANDLE ImageHandle, CONST CHAR16 *Primary, CONST CHAR16 *CONST *Fallbacks, UINTN Count)
{
  EFI_STATUS Status;
  UINTN      i;

  if (Primary != NULL && Primary[0] != L'\0') {
    Status = DoChainload (ImageHandle, (CHAR16 *)Primary);
    if (!EFI_ERROR (Status)) { return EFI_SUCCESS; }
  }
  for (i = 0; i < Count; i++) {
    Status = DoChainload (ImageHandle, (CHAR16 *)Fallbacks[i]);
    if (!EFI_ERROR (Status)) { return EFI_SUCCESS; }
  }
  return EFI_NOT_FOUND;
}

STATIC VOID RunEntry (EFI_HANDLE ImageHandle, CANVAS *C, MENU_CONFIG *Cfg, MENU_ENTRY *E)
{
  EFI_STATUS Status;

  switch (E->Action) {
    case ActionReboot:
      if (AsciiStrCmp (E->Id, "android") == 0) {
        if (EspFileExists (L"\\EFI\\android\\bootaa64.efi")) {
          DoChainload (ImageHandle, L"\\EFI\\android\\bootaa64.efi");
          break;
        } else if (EspFileExists (L"\\EFI\\android\\boot.img")) {
          BootAndroidImage (ImageHandle, C, Cfg, L"\\EFI\\android\\boot.img", FALSE);
          break;
        } else {
          // Прямой запуск Android с раздела boot_a / boot_b (без файла boot.img на ESP)
          // Если Android-раздела нет — BootAndroidImage покажет ошибку вместо тихого ребута.
          BootAndroidImage (ImageHandle, C, Cfg, NULL, FALSE);
          break;
        }
      } else if (AsciiStrCmp (E->Id, "recovery") == 0) {
        if (EspFileExists (L"\\EFI\\recovery\\bootaa64.efi")) {
          DoChainload (ImageHandle, L"\\EFI\\recovery\\bootaa64.efi");
        } else if (EspFileExists (L"\\EFI\\recovery\\recovery.img")) {
          BootAndroidImage (ImageHandle, C, Cfg, L"\\EFI\\recovery\\recovery.img", TRUE);
          break;
        }
      }
      DoQualcommReboot (E->Arg);
      SetStatus (Tr (Cfg, STR_ERR_REBOOT_FAILED), TRUE);
      break;

    case ActionImage:
      {
        BOOLEAN IsRec = (BOOLEAN)(AsciiStrCmp (E->Id, "recovery") == 0 ||
                                  StrStr (E->Arg, L"recovery") != NULL ||
                                  StrStr (E->Arg, L"Recovery") != NULL);
        BootAndroidImage (ImageHandle, C, Cfg, E->Arg, IsRec);
      }
      break;

    case ActionMsd:
      RunMassStorage (C, Cfg);
      break;

    case ActionGames:
      RunGamesMenu (C, Cfg);
      break;

    case ActionSettings:
      RunSettingsMenu (ImageHandle, C, Cfg);
      break;

    case ActionShell:
      {
        EFI_GUID ShellGuid = { 0x7C04A583, 0x9E3E, 0x4F1C, { 0xAD, 0x65, 0xE0, 0x52, 0x68, 0xD0, 0xB4, 0xD1 } };
        LaunchFvApp (ImageHandle, &ShellGuid);
      }
      break;

    case ActionUsbScan:
      SetStatus ((Cfg->Lang == LangRu) ? L"Ищу загрузочную флешку..." :
                 ((Cfg->Lang == LangZh) ? L"正在扫描 U 盘..." : L"Scanning for bootable USB drive..."), FALSE);
      Render (C, Cfg, 0, -1);
      Status = UsbHostStart ();
      UsbRefreshEntries (Cfg);
      SortByZone (Cfg);
      if (mUsbCount > 0) {
        SetStatus ((Cfg->Lang == LangRu) ? L"Флешка найдена — выберите её в списке систем" :
                   ((Cfg->Lang == LangZh) ? L"已找到 U 盘，请在系统列表中选择" : L"USB drive found — select it in Systems"), FALSE);
      } else if (EFI_ERROR (Status)) {
        SetStatus ((Cfg->Lang == LangRu) ? L"USB-контроллер не готов или флешка не найдена" :
                   ((Cfg->Lang == LangZh) ? L"未找到 USB 控制器或可启动 U 盘" : L"USB host not ready or no bootable drive found"), TRUE);
      } else {
        SetStatus ((Cfg->Lang == LangRu) ? L"Загрузочная флешка (\\EFI\\BOOT\\BOOTAA64.EFI) не найдена" :
                   ((Cfg->Lang == LangZh) ? L"未找到可启动 U 盘 (\\EFI\\BOOT\\BOOTAA64.EFI)" : L"No bootable USB drive (\\EFI\\BOOT\\BOOTAA64.EFI) found"), TRUE);
      }
      break;

    case ActionUsbBoot:
      Status = UsbChainload (ImageHandle, (UINTN)(E->Id[3] - '0'));
      if (EFI_ERROR (Status)) {
        CHAR16 Buf[192];
        UnicodeSPrint (Buf, sizeof (Buf), Tr (Cfg, STR_ERR_FILE_NOT_FOUND_FMT), E->Arg, Status);
        SetStatus (Buf, TRUE);
      }
      break;

    case ActionRestart:
      gRT->ResetSystem (EfiResetCold, EFI_SUCCESS, 0, NULL);
      SetStatus (Tr (Cfg, STR_ERR_REBOOT_FAILED), TRUE);
      break;

    case ActionPowerOff:
      gRT->ResetSystem (EfiResetShutdown, EFI_SUCCESS, 0, NULL);
      SetStatus (Tr (Cfg, STR_ERR_REBOOT_FAILED), TRUE);
      break;

    case ActionChainload:
      if (AsciiStrCmp (E->Id, "linux") == 0 || AsciiStrCmp (E->Id, "arch") == 0) {
        STATIC CONST CHAR16 *LinuxPaths[] = {
          L"\\EFI\\linux\\grubaa64.efi",
          L"\\EFI\\linux\\bootaa64.efi",
          L"\\EFI\\linux\\vmlinuz.efi",
          L"\\EFI\\arch\\grubaa64.efi",
          L"\\EFI\\BOOT\\BOOTAA64.EFI"
        };
        Status = TryChainloadList (ImageHandle, E->Arg, LinuxPaths, ARRAY_SIZE (LinuxPaths));
      } else if (AsciiStrCmp (E->Id, "windows") == 0) {
        Status = TryChainloadList (ImageHandle, E->Arg, mWinPaths, ARRAY_SIZE (mWinPaths));
      } else if (AsciiStrCmp (E->Id, "ios") == 0) {
        Status = TryChainloadList (ImageHandle, E->Arg, mIosPaths, ARRAY_SIZE (mIosPaths));
      } else {
        Status = DoChainload (ImageHandle, E->Arg);
      }
      if (EFI_ERROR (Status)) {
        CHAR16 Buf[192];
        UnicodeSPrint (Buf, sizeof (Buf), Tr (Cfg, STR_ERR_FILE_NOT_FOUND_FMT), E->Arg, Status);
        SetStatus (Buf, TRUE);
      }
      break;

    default:
      break;
  }
}

BOOLEAN PollAnyKey (OUT EFI_INPUT_KEY *Key)
{
  EFI_HANDLE   *Handles = NULL;
  UINTN         Count = 0, i;
  EFI_KEY_DATA  KeyData;

  if (gST->ConIn != NULL && !EFI_ERROR (gST->ConIn->ReadKeyStroke (gST->ConIn, Key))) {
    return TRUE;
  }

  if (!EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiSimpleTextInProtocolGuid, NULL, &Count, &Handles))) {
    for (i = 0; i < Count; i++) {
      EFI_SIMPLE_TEXT_INPUT_PROTOCOL *In = NULL;
      if (!EFI_ERROR (gBS->HandleProtocol (Handles[i], &gEfiSimpleTextInProtocolGuid, (VOID **)&In)) && In != NULL) {
        if (!EFI_ERROR (In->ReadKeyStroke (In, Key))) {
          FreePool (Handles);
          return TRUE;
        }
      }
    }
    FreePool (Handles);
  }

  Handles = NULL;
  Count   = 0;
  if (!EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiSimpleTextInputExProtocolGuid, NULL, &Count, &Handles))) {
    for (i = 0; i < Count; i++) {
      EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL *InEx = NULL;
      if (!EFI_ERROR (gBS->HandleProtocol (Handles[i], &gEfiSimpleTextInputExProtocolGuid, (VOID **)&InEx)) && InEx != NULL) {
        if (!EFI_ERROR (InEx->ReadKeyStrokeEx (InEx, &KeyData))) {
          *Key = KeyData.Key;
          FreePool (Handles);
          return TRUE;
        }
      }
    }
    FreePool (Handles);
  }

  return FALSE;
}

VOID DisableAllWatchdogs (VOID)
{
  // Отключаем 5-минутный UEFI BDS Watchdog Timer, чтобы BootMenu и USB Mass Storage
  // могли работать сколь угодно долго без самопроизвольной перезагрузки.
  gBS->SetWatchdogTimer (0, 0, 0, NULL);
}

STATIC BOOLEAN mAbsWasDown   = FALSE;
STATIC BOOLEAN mPtrWasDown   = FALSE;
STATIC INTN    mPtrX         = -1;
STATIC INTN    mPtrY         = -1;

BOOLEAN HasTouchProtocol (VOID)
{
  EFI_HANDLE *Handles = NULL;
  UINTN       Count   = 0;

  if (!EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiAbsolutePointerProtocolGuid, NULL, &Count, &Handles))) {
    if (Handles != NULL) { FreePool (Handles); }
    if (Count > 0) { return TRUE; }
  }
  Handles = NULL;
  Count   = 0;
  if (!EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiSimplePointerProtocolGuid, NULL, &Count, &Handles))) {
    if (Handles != NULL) { FreePool (Handles); }
    if (Count > 0) { return TRUE; }
  }
  return FALSE;
}

BOOLEAN PollTouch (IN CANVAS *C, OUT INTN *Tx, OUT INTN *Ty)
{
  EFI_HANDLE *Handles = NULL;
  UINTN       Count   = 0, i;

  if (C == NULL || C->W == 0 || C->H == 0) { return FALSE; }

  // 1. AbsolutePointer (тачскрин / USB-тач)
  if (!EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiAbsolutePointerProtocolGuid, NULL, &Count, &Handles))) {
    BOOLEAN AnyDown = FALSE;
    for (i = 0; i < Count; i++) {
      EFI_ABSOLUTE_POINTER_PROTOCOL *Abs = NULL;
      EFI_ABSOLUTE_POINTER_STATE     St;
      if (EFI_ERROR (gBS->HandleProtocol (Handles[i], &gEfiAbsolutePointerProtocolGuid, (VOID **)&Abs)) || Abs == NULL) {
        continue;
      }
      if (!EFI_ERROR (Abs->GetState (Abs, &St))) {
        BOOLEAN Down = (BOOLEAN)((St.ActiveButtons & EFI_ABSP_TouchActive) != 0 || St.ActiveButtons != 0);
        if (Down) {
          AnyDown = TRUE;
          if (!mAbsWasDown && Abs->Mode != NULL) {
            UINT64 SpanX = Abs->Mode->AbsoluteMaxX - Abs->Mode->AbsoluteMinX;
            UINT64 SpanY = Abs->Mode->AbsoluteMaxY - Abs->Mode->AbsoluteMinY;
            INTN   Px    = (SpanX > 0) ? (INTN)(((St.CurrentX - Abs->Mode->AbsoluteMinX) * (UINT64)C->W) / SpanX) : (INTN)St.CurrentX;
            INTN   Py    = (SpanY > 0) ? (INTN)(((St.CurrentY - Abs->Mode->AbsoluteMinY) * (UINT64)C->H) / SpanY) : (INTN)St.CurrentY;
            if (Px < 0) { Px = 0; }
            if (Px >= (INTN)C->W) { Px = (INTN)C->W - 1; }
            if (Py < 0) { Py = 0; }
            if (Py >= (INTN)C->H) { Py = (INTN)C->H - 1; }
            mAbsWasDown = TRUE;
            *Tx = Px;
            *Ty = Py;
            FreePool (Handles);
            return TRUE;
          }
        }
      }
    }
    if (!AnyDown) {
      mAbsWasDown = FALSE;
    }
    FreePool (Handles);
  }

  // 2. SimplePointer (USB-OTG мышь / трекпад)
  Handles = NULL;
  Count   = 0;
  if (!EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiSimplePointerProtocolGuid, NULL, &Count, &Handles))) {
    BOOLEAN AnyDown = FALSE;
    if (mPtrX < 0 || mPtrY < 0) {
      mPtrX = (INTN)(C->W / 2);
      mPtrY = (INTN)(C->H / 2);
    }
    for (i = 0; i < Count; i++) {
      EFI_SIMPLE_POINTER_PROTOCOL *Ptr = NULL;
      EFI_SIMPLE_POINTER_STATE     St;
      if (EFI_ERROR (gBS->HandleProtocol (Handles[i], &gEfiSimplePointerProtocolGuid, (VOID **)&Ptr)) || Ptr == NULL) {
        continue;
      }
      if (!EFI_ERROR (Ptr->GetState (Ptr, &St))) {
        INTN ResX = (Ptr->Mode != NULL && Ptr->Mode->ResolutionX > 0) ? (INTN)Ptr->Mode->ResolutionX : 1;
        INTN ResY = (Ptr->Mode != NULL && Ptr->Mode->ResolutionY > 0) ? (INTN)Ptr->Mode->ResolutionY : 1;
        mPtrX += (St.RelativeMovementX * 8) / ResX;
        mPtrY += (St.RelativeMovementY * 8) / ResY;
        if (mPtrX < 0) { mPtrX = 0; }
        if (mPtrX >= (INTN)C->W) { mPtrX = (INTN)C->W - 1; }
        if (mPtrY < 0) { mPtrY = 0; }
        if (mPtrY >= (INTN)C->H) { mPtrY = (INTN)C->H - 1; }

        if (St.LeftButton) {
          AnyDown = TRUE;
          if (!mPtrWasDown) {
            mPtrWasDown = TRUE;
            *Tx = mPtrX;
            *Ty = mPtrY;
            FreePool (Handles);
            return TRUE;
          }
        }
      }
    }
    if (!AnyDown) {
      mPtrWasDown = FALSE;
    }
    FreePool (Handles);
  }

  return FALSE;
}

EFI_STATUS EFIAPI BootMenuMain (IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE *SystemTable)
{
  EFI_STATUS     Status;
  CANVAS         C;
  MENU_CONFIG    Cfg;
  UINTN          Sel = 0, i;
  INTN           Remain;
  EFI_INPUT_KEY  Key;
  EFI_EVENT      Timer = NULL;
  UINTN          Idx;
  UINTN          Ticks = 0;
  BOOLEAN        Counting;
  INTN           Tx, Ty;

  // Сразу отключаем UEFI watchdog
  DisableAllWatchdogs ();

  Status = CanvasInit (&C);
  if (EFI_ERROR (Status)) {
    Print (L"No GOP graphics output: %r\n", Status);
    return Status;
  }

  Status = ConfigLoad (ImageHandle, &Cfg);
  if (EFI_ERROR (Status) || Cfg.Count == 0) {
    FillBuiltin (&Cfg);
  } else {
    // Если menu.conf загружен с ESP, всё равно добавим встроенные утилиты
    AddBuiltinItem (&Cfg, "msd",      Tr (&Cfg, STR_ITEM_MSD_TITLE),      Tr (&Cfg, STR_ITEM_MSD_SUB),      IconUsb,      ActionMsd,      L"", FALSE);
    AddBuiltinItem (&Cfg, "games",    Tr (&Cfg, STR_ITEM_GAMES_TITLE),    Tr (&Cfg, STR_ITEM_GAMES_SUB),    IconGames,    ActionGames,    L"", FALSE);
    AddBuiltinItem (&Cfg, "settings", Tr (&Cfg, STR_ITEM_SETTINGS_TITLE), Tr (&Cfg, STR_ITEM_SETTINGS_SUB), IconSettings, ActionSettings, L"", FALSE);
    AddPowerItems (&Cfg);
  }

  // Автообнаружение пользовательских папок в \EFI\<name>\ и применение пользовательского порядка
  ConfigScanEspCustomEntries (&Cfg);
  ConfigApplyOrder (&Cfg);
  SortByZone (&Cfg);
  LoadIcons (ImageHandle, &Cfg);

  for (i = 0; i < Cfg.Count; i++) {
    if (AsciiStrCmp (Cfg.Entries[i].Id, Cfg.Default) == 0) { Sel = i; break; }
  }

  Counting = (BOOLEAN)(Cfg.Timeout > 0);
  Remain   = Counting ? (INTN)Cfg.Timeout : -1;

  gBS->CreateEvent (EVT_TIMER, TPL_CALLBACK, NULL, NULL, &Timer);
  gBS->SetTimer (Timer, TimerPeriodic, 500000ULL);   // 50 мс опрос кнопок и тача

  Render (&C, &Cfg, Sel, Remain);

  while (TRUE) {
    gBS->WaitForEvent (1, &Timer, &Idx);

    if (PollTouch (&C, &Tx, &Ty)) {
      if (Counting) { Counting = FALSE; Remain = -1; }
      SetStatus (NULL, FALSE);

      // Попадание по любой плитке дашборда (ОС / Инструменты / Сервис)
      for (i = 0; i < Cfg.Count; i++) {
        UI_RECT *R = &mItemRect[i];
        if (R->W > 0 && R->H > 0 &&
            Tx >= R->X && Tx < R->X + R->W &&
            Ty >= R->Y && Ty < R->Y + R->H)
        {
          if (i == Sel) {
            RunEntry (ImageHandle, &C, &Cfg, &Cfg.Entries[Sel]);
            if (Sel >= Cfg.Count && Cfg.Count > 0) { Sel = Cfg.Count - 1; }
          } else {
            Sel = i;
          }
          break;
        }
      }
      Render (&C, &Cfg, Sel, Remain);
      continue;
    }

    if (PollAnyKey (&Key)) {
      if (Counting) { Counting = FALSE; Remain = -1; }

      switch (Key.ScanCode) {
        case SCAN_UP:
          Sel = (Sel == 0) ? Cfg.Count - 1 : Sel - 1;
          SetStatus (NULL, FALSE);
          break;
        case SCAN_DOWN:
          Sel = (Sel + 1) % Cfg.Count;
          SetStatus (NULL, FALSE);
          break;
        case SCAN_ESC:
          Remain = -1;
          break;
        default:
          if (Key.UnicodeChar == CHAR_CARRIAGE_RETURN || Key.UnicodeChar == L' ') {
            RunEntry (ImageHandle, &C, &Cfg, &Cfg.Entries[Sel]);
            if (Sel >= Cfg.Count && Cfg.Count > 0) { Sel = Cfg.Count - 1; }
          }
          break;
      }
      Render (&C, &Cfg, Sel, Remain);
      continue;
    }

    if (Counting) {
      Ticks++;
      if (Ticks >= 20) {
        Ticks = 0;
        Remain--;
        if (Remain <= 0) {
          RunEntry (ImageHandle, &C, &Cfg, &Cfg.Entries[Sel]);
          Counting = FALSE;
          Remain   = -1;
        }
        Render (&C, &Cfg, Sel, Remain);
      }
    }
  }

  CanvasFree (&C);
  return EFI_SUCCESS;
}
