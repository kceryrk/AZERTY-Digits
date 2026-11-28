/*
 * AZERTY-Digits for Windows — Portable Keyboard Layout ABI Header
 *
 * On MSVC with the Windows SDK installed, uses the official <kbd.h>.
 * On MinGW-w64 (cross-compilation), defines the exact binary-compatible
 * Windows 10/11 KBDTABLES structures (including WOW64 64-bit pointer slots
 * when BUILD_WOW6432 is defined) with compile-time size/offset assertions.
 */

#ifndef AZERTY_KBD_COMPAT_H
#define AZERTY_KBD_COMPAT_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#if defined(_MSC_VER)
  /* Windows SDK kbd.h */
  #ifndef KBD_TYPE
  #define KBD_TYPE 4
  #endif
  #include <kbd.h>

  #define KBD_DATA_SEG __pragma(data_seg(".data"))
  #define KBD_DATA static
  #define KBD_EXPORT __declspec(dllexport)
#else
  /* MinGW-w64 / GCC portable Windows 10/11 KBDTABLES ABI */
  #include <stddef.h>
  #include <stdint.h>

  #if defined(BUILD_WOW6432) && !defined(_WIN64)
    #define KBD_LONG_POINTER
    #define KBD_PTR(T) union { T p; uint64_t u64; } __attribute__((aligned(8)))
    #pragma GCC diagnostic ignored "-Wmissing-braces"
  #else
    #define KBD_LONG_POINTER
    #define KBD_PTR(T) T
  #endif

  #define KBD_DATA_SEG
  #define KBD_DATA static __attribute__((section(".data")))
  #define KBD_EXPORT __declspec(dllexport)

  /* Virtual key flags */
  #define KBDEXT      0x0100
  #define KBDMULTIVK  0x0200
  #define KBDSPECIAL  0x0400
  #define KBDNUMPAD   0x0800
  #define VK__none_   0x00FF

  /* Modifier bits */
  #define KBDSHIFT     0x0001
  #define KBDCTRL      0x0002
  #define KBDALT       0x0004
  #define SHFT_INVALID 0x000F

  /* Character table special values */
  #define WCH_NONE 0xF000
  #define WCH_DEAD 0xF001
  #define WCH_LGTR 0xF002

  /* Attributes */
  #define CAPLOK      0x01
  #define SGCAPS      0x02
  #define CAPLOKALTGR 0x04
  #define KANALOK     0x08
  #define GRPSELTAP   0x80

  /* Locale flags & version */
  #define KBD_VERSION 1
  #define KLLF_ALTGR  0x0001

  #define DEADTRANS(ch, accent, comp, flags) { MAKELONG((ch), (accent)), (comp), (flags) }

  typedef struct _VK_TO_BIT {
      BYTE Vk;
      BYTE ModBits;
  } VK_TO_BIT, *PVK_TO_BIT;

  typedef struct _MODIFIERS {
      KBD_PTR(PVK_TO_BIT) pVkToBit;
      WORD wMaxModBits;
      BYTE ModNumber[];
  } MODIFIERS, *PMODIFIERS;

  #define TYPEDEF_VK_TO_WCHARS(n) \
      typedef struct _VK_TO_WCHARS##n { \
          BYTE  VirtualKey; \
          BYTE  Attributes; \
          WCHAR wch[n]; \
      } VK_TO_WCHARS##n, *PVK_TO_WCHARS##n;

  TYPEDEF_VK_TO_WCHARS(1)
  TYPEDEF_VK_TO_WCHARS(2)
  TYPEDEF_VK_TO_WCHARS(3)
  TYPEDEF_VK_TO_WCHARS(4)
  TYPEDEF_VK_TO_WCHARS(5)
  TYPEDEF_VK_TO_WCHARS(6)
  TYPEDEF_VK_TO_WCHARS(7)
  TYPEDEF_VK_TO_WCHARS(8)

  typedef struct _VK_TO_WCHAR_TABLE {
      KBD_PTR(PVK_TO_WCHARS1) pVkToWchars;
      BYTE nModifications;
      BYTE cbSize;
  } VK_TO_WCHAR_TABLE, *PVK_TO_WCHAR_TABLE;

  typedef struct _DEADKEY {
      DWORD  dwBoth;
      WCHAR  wchComposed;
      USHORT uFlags;
  } DEADKEY, *PDEADKEY;

  typedef KBD_PTR(LPWSTR) DEADKEY_LPWSTR;

  typedef struct _VSC_LPWSTR {
      BYTE vsc;
      KBD_PTR(LPWSTR) pwsz;
  } VSC_LPWSTR, *PVSC_LPWSTR;

  typedef struct _VSC_VK {
      BYTE   Vsc;
      USHORT Vk;
  } VSC_VK, *PVSC_VK;

  typedef struct _LIGATURE1 {
      BYTE  VirtualKey;
      WORD  ModificationNumber;
      WCHAR wch[1];
  } LIGATURE1, *PLIGATURE1;

  typedef struct _KBDTABLES {
      KBD_PTR(PMODIFIERS)        pCharModifiers;
      KBD_PTR(PVK_TO_WCHAR_TABLE) pVkToWcharTable;
      KBD_PTR(PDEADKEY)          pDeadKey;
      KBD_PTR(VSC_LPWSTR *)      pKeyNames;
      KBD_PTR(VSC_LPWSTR *)      pKeyNamesExt;
      KBD_PTR(DEADKEY_LPWSTR *)  pKeyNamesDead;
      KBD_PTR(USHORT *)          pusVSCtoVK;
      BYTE                       bMaxVSCtoVK;
      KBD_PTR(PVSC_VK)           pVSCtoVK_E0;
      KBD_PTR(PVSC_VK)           pVSCtoVK_E1;
      DWORD                      fLocaleFlags;
      BYTE                       nLgMax;
      BYTE                       cbLgEntry;
      KBD_PTR(PLIGATURE1)        pLigature;
      DWORD                      dwType;
      DWORD                      dwSubType;
  } KBDTABLES, *PKBDTABLES;

  /* ABI layout verification against Windows 10/11 win32k.sys */
  #if defined(_WIN64) || defined(BUILD_WOW6432)
    _Static_assert(sizeof(VK_TO_WCHAR_TABLE) == 16, "VK_TO_WCHAR_TABLE must be 16 bytes on x64/WOW64");
    _Static_assert(sizeof(VSC_LPWSTR) == 16,        "VSC_LPWSTR must be 16 bytes on x64/WOW64");
    _Static_assert(sizeof(DEADKEY_LPWSTR) == 8,     "DEADKEY_LPWSTR must be 8 bytes on x64/WOW64");
    _Static_assert(sizeof(DEADKEY) == 8,            "DEADKEY must be 8 bytes");
    _Static_assert(sizeof(KBDTABLES) == 104,        "KBDTABLES must be 104 bytes on x64/WOW64");
    _Static_assert(offsetof(KBDTABLES, bMaxVSCtoVK) == 56, "bMaxVSCtoVK offset must be 56");
    _Static_assert(offsetof(KBDTABLES, pVSCtoVK_E0) == 64, "pVSCtoVK_E0 offset must be 64");
    _Static_assert(offsetof(KBDTABLES, fLocaleFlags) == 80, "fLocaleFlags offset must be 80");
    _Static_assert(offsetof(KBDTABLES, pLigature) == 88,   "pLigature offset must be 88");
  #else
    _Static_assert(sizeof(VK_TO_WCHAR_TABLE) == 8,  "VK_TO_WCHAR_TABLE must be 8 bytes on x86");
    _Static_assert(sizeof(VSC_LPWSTR) == 8,         "VSC_LPWSTR must be 8 bytes on x86");
    _Static_assert(sizeof(KBDTABLES) == 60,         "KBDTABLES must be 60 bytes on x86");
  #endif
#endif

#ifndef ARRAYSIZE
#define ARRAYSIZE(a) (sizeof(a) / sizeof((a)[0]))
#endif

#endif /* AZERTY_KBD_COMPAT_H */
