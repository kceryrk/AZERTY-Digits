#ifndef AZERTY_INSTALLER_RESOURCE_H
#define AZERTY_INSTALLER_RESOURCE_H

#define AZERTY_VERSION_MAJOR 1
#define AZERTY_VERSION_MINOR 3
#define AZERTY_VERSION_PATCH 0
#define AZERTY_VERSION_STR   "1.3.0"
#define AZERTY_VERSION_WSTR  L"1.3.0"

#if defined(__has_include)
  #if __has_include("version_tag.h")
    #include "version_tag.h"
  #endif
#endif

#ifndef AZERTY_TAG_STR
#define AZERTY_TAG_STR       AZERTY_VERSION_STR
#endif

#define AZERTY_WIDEN2(x)     L##x
#define AZERTY_WIDEN(x)      AZERTY_WIDEN2(x)
#ifndef AZERTY_TAG_WSTR
#define AZERTY_TAG_WSTR      AZERTY_WIDEN(AZERTY_TAG_STR)
#endif

#define IDI_APP_ICON         101

/* Embedded native-architecture keyboard layout DLL resources */
#define IDR_DLL_FR           201
#define IDR_DLL_FR_DEG       202
#define IDR_DLL_BE           203
#define IDR_DLL_BE_DEG       204
#define IDR_DLL_BE_UND       205
#define IDR_DLL_BE_DEG_UND   206
#define IDR_DLL_FR_PLUS      207
#define IDR_DLL_FR_DEG_PLUS  208

/* Embedded WOW64 (32-bit for SysWOW64) keyboard layout DLL resources */
#define IDR_WOW64_FR          301
#define IDR_WOW64_FR_DEG      302
#define IDR_WOW64_BE          303
#define IDR_WOW64_BE_DEG      304
#define IDR_WOW64_BE_UND      305
#define IDR_WOW64_BE_DEG_UND  306
#define IDR_WOW64_FR_PLUS     307
#define IDR_WOW64_FR_DEG_PLUS 308

/* Control IDs */
#define IDC_LANG_TOGGLE      1001
#define IDC_VARIANT_COMBO    1002
#define IDC_CHK_DEGREE       1003
#define IDC_CHK_RIGHTKEY     1004
#define IDC_CHK_LOCKSCREEN   1005
#define IDC_CHK_ACTIVATE     1006
#define IDC_BTN_INSTALL      1007
#define IDC_BTN_UNINSTALL    1008
#define IDC_BTN_SETTINGS     1009
#define IDC_BTN_UPDATES      1010
#define IDC_BTN_KOFI         1011
#define IDC_KBD_PREVIEW      1012
#define IDC_STATUS_LABEL     1013

/* Custom window message sent by KeyboardPreview when user clicks a toggleable key */
#define WM_KBD_TOGGLE_KEY    (WM_APP + 1)
#define KBD_TOGGLE_DEGREE    1
#define KBD_TOGGLE_RIGHTKEY  2

#endif /* AZERTY_INSTALLER_RESOURCE_H */
