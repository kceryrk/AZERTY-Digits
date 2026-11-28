#ifndef AZERTY_INSTALLER_RESOURCE_H
#define AZERTY_INSTALLER_RESOURCE_H

#define AZERTY_VERSION_MAJOR 1
#define AZERTY_VERSION_MINOR 2
#define AZERTY_VERSION_PATCH 0
#define AZERTY_VERSION_STR   "1.2.0"
#define AZERTY_VERSION_WSTR  L"1.2.0"

#define IDI_APP_ICON         101

/* Embedded native-architecture keyboard layout DLL resources */
#define IDR_DLL_FR           201
#define IDR_DLL_FR_DEG       202
#define IDR_DLL_BE           203
#define IDR_DLL_BE_DEG       204
#define IDR_DLL_BE_UND       205
#define IDR_DLL_BE_DEG_UND   206

/* Embedded WOW64 (32-bit for SysWOW64) keyboard layout DLL resources */
#define IDR_WOW64_FR         301
#define IDR_WOW64_FR_DEG     302
#define IDR_WOW64_BE         303
#define IDR_WOW64_BE_DEG     304
#define IDR_WOW64_BE_UND     305
#define IDR_WOW64_BE_DEG_UND 306

/* Control IDs */
#define IDC_LANG_TOGGLE      1001
#define IDC_VARIANT_COMBO    1002
#define IDC_CHK_DEGREE       1003
#define IDC_CHK_UNDERSCORE   1004
#define IDC_CHK_LOCKSCREEN   1005
#define IDC_CHK_ACTIVATE     1006
#define IDC_BTN_INSTALL      1007
#define IDC_BTN_UNINSTALL    1008
#define IDC_BTN_SETTINGS     1009
#define IDC_BTN_UPDATES      1010
#define IDC_BTN_KOFI         1011
#define IDC_KBD_PREVIEW      1012
#define IDC_STATUS_LABEL     1013

#endif /* AZERTY_INSTALLER_RESOURCE_H */
