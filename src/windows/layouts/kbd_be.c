/*
 * AZERTY-Digits for Windows — Belgian PC Layout (KBDBE + Direct Digits)
 *
 * Based on standard Windows Belgian (Period) / Belgian French (KBDBE, LangID 080c):
 *   - Top row types digits 1 2 3 4 5 6 7 8 9 0 directly (without Shift or Caps Lock)
 *   - Shift on top row types & é " ' ( § è ! ç à
 *   - AltGr (| @ # { [ ^ { } [ ] ´ ` ~ \ €), dead keys (^ ¨ ´ ` ~), and all other keys
 *     remain identical to Windows KBDBE.DLL
 *   - Optional OPT_DEGREE: swaps ) and ° on VK_OEM_4 so ( and ) share the Shift level
 *   - Optional OPT_UNDERSCORE: swaps - and _ on VK_OEM_MINUS so _ is direct without Shift
 */

#include "kbd_compat.h"

KBD_DATA_SEG

#ifdef OPT_DEGREE
  #define KEY_OEM4_BASE  0x00B0 /* ° */
  #define KEY_OEM4_SHIFT L')'
#else
  #define KEY_OEM4_BASE  L')'
  #define KEY_OEM4_SHIFT 0x00B0 /* ° */
#endif

#ifdef OPT_UNDERSCORE
  #define KEY_MINUS_BASE  L'_'
  #define KEY_MINUS_SHIFT L'-'
#else
  #define KEY_MINUS_BASE  L'-'
  #define KEY_MINUS_SHIFT L'_'
#endif

/* --------------------------------------------------------------------------
 * Scan Code -> Virtual Key table (Standard Windows Belgian / KBDBE.DLL)
 * -------------------------------------------------------------------------- */
KBD_DATA USHORT ausVK[] = {
    /* 0x00 */ VK__none_,     VK_ESCAPE,     '1',           '2',
    /* 0x04 */ '3',           '4',           '5',           '6',
    /* 0x08 */ '7',           '8',           '9',           '0',
    /* 0x0C */ VK_OEM_4,      VK_OEM_MINUS,  VK_BACK,       VK_TAB,
    /* 0x10 */ 'A',           'Z',           'E',           'R',
    /* 0x14 */ 'T',           'Y',           'U',           'I',
    /* 0x18 */ 'O',           'P',           VK_OEM_6,      VK_OEM_1,
    /* 0x1C */ VK_RETURN,     VK_LCONTROL,   'Q',           'S',
    /* 0x20 */ 'D',           'F',           'G',           'H',
    /* 0x24 */ 'J',           'K',           'L',           'M',
    /* 0x28 */ VK_OEM_3,      VK_OEM_7,      VK_LSHIFT,     VK_OEM_5,
    /* 0x2C */ 'W',           'X',           'C',           'V',
    /* 0x30 */ 'B',           'N',           VK_OEM_COMMA,  VK_OEM_PERIOD,
    /* 0x34 */ VK_OEM_2,      VK_OEM_PLUS,   VK_RSHIFT | KBDEXT,
    /* 0x37 */ VK_MULTIPLY | KBDMULTIVK,
    /* 0x38 */ VK_LMENU,      VK_SPACE,      VK_CAPITAL,    VK_F1,
    /* 0x3C */ VK_F2,         VK_F3,         VK_F4,         VK_F5,
    /* 0x40 */ VK_F6,         VK_F7,         VK_F8,         VK_F9,
    /* 0x44 */ VK_F10,
    /* 0x45 */ VK_NUMLOCK | KBDEXT | KBDMULTIVK,
    /* 0x46 */ VK_SCROLL | KBDMULTIVK,
    /* 0x47 */ VK_HOME   | KBDNUMPAD | KBDSPECIAL,
    /* 0x48 */ VK_UP     | KBDNUMPAD | KBDSPECIAL,
    /* 0x49 */ VK_PRIOR  | KBDNUMPAD | KBDSPECIAL,
    /* 0x4A */ VK_SUBTRACT,
    /* 0x4B */ VK_LEFT   | KBDNUMPAD | KBDSPECIAL,
    /* 0x4C */ VK_CLEAR  | KBDNUMPAD | KBDSPECIAL,
    /* 0x4D */ VK_RIGHT  | KBDNUMPAD | KBDSPECIAL,
    /* 0x4E */ VK_ADD,
    /* 0x4F */ VK_END    | KBDNUMPAD | KBDSPECIAL,
    /* 0x50 */ VK_DOWN   | KBDNUMPAD | KBDSPECIAL,
    /* 0x51 */ VK_NEXT   | KBDNUMPAD | KBDSPECIAL,
    /* 0x52 */ VK_INSERT | KBDNUMPAD | KBDSPECIAL,
    /* 0x53 */ VK_DELETE | KBDNUMPAD | KBDSPECIAL,
    /* 0x54 */ VK_SNAPSHOT,   VK__none_,     VK_OEM_102,    VK_F11,
    /* 0x58 */ VK_F12,        VK_CLEAR,      VK_OEM_WSCTRL, VK_OEM_FINISH,
    /* 0x5C */ VK_OEM_JUMP,   VK_EREOF,      VK_OEM_BACKTAB,VK_OEM_AUTO,
    /* 0x60 */ VK__none_,     VK__none_,     VK_ZOOM,       VK_HELP,
    /* 0x64 */ VK_F13,        VK_F14,        VK_F15,        VK_F16,
    /* 0x68 */ VK_F17,        VK_F18,        VK_F19,        VK_F20,
    /* 0x6C */ VK_F21,        VK_F22,        VK_F23,        VK_OEM_PA3,
    /* 0x70 */ VK__none_,     VK_OEM_RESET,  VK__none_,     0x00C1,
    /* 0x74 */ VK__none_,     VK__none_,     VK_F24,        VK__none_,
    /* 0x78 */ VK__none_,     VK__none_,     VK__none_,     VK_OEM_PA1,
    /* 0x7C */ VK_TAB,        VK__none_,     0x00C2
};

KBD_DATA VSC_VK aE0VscToVk[] = {
    { 0x10, VK_MEDIA_PREV_TRACK    | KBDEXT },
    { 0x19, VK_MEDIA_NEXT_TRACK    | KBDEXT },
    { 0x1D, VK_RCONTROL            | KBDEXT },
    { 0x20, VK_VOLUME_MUTE         | KBDEXT },
    { 0x21, VK_LAUNCH_APP2         | KBDEXT },
    { 0x22, VK_MEDIA_PLAY_PAUSE    | KBDEXT },
    { 0x24, VK_MEDIA_STOP          | KBDEXT },
    { 0x2E, VK_VOLUME_DOWN         | KBDEXT },
    { 0x30, VK_VOLUME_UP           | KBDEXT },
    { 0x32, VK_BROWSER_HOME        | KBDEXT },
    { 0x35, VK_DIVIDE              | KBDEXT },
    { 0x37, VK_SNAPSHOT            | KBDEXT },
    { 0x38, VK_RMENU               | KBDEXT },
    { 0x47, VK_HOME                | KBDEXT },
    { 0x48, VK_UP                  | KBDEXT },
    { 0x49, VK_PRIOR               | KBDEXT },
    { 0x4B, VK_LEFT                | KBDEXT },
    { 0x4D, VK_RIGHT               | KBDEXT },
    { 0x4F, VK_END                 | KBDEXT },
    { 0x50, VK_DOWN                | KBDEXT },
    { 0x51, VK_NEXT                | KBDEXT },
    { 0x52, VK_INSERT              | KBDEXT },
    { 0x53, VK_DELETE              | KBDEXT },
    { 0x5B, VK_LWIN                | KBDEXT },
    { 0x5C, VK_RWIN                | KBDEXT },
    { 0x5D, VK_APPS                | KBDEXT },
    { 0x5F, VK_SLEEP               | KBDEXT },
    { 0x65, VK_BROWSER_SEARCH      | KBDEXT },
    { 0x66, VK_BROWSER_FAVORITES   | KBDEXT },
    { 0x67, VK_BROWSER_REFRESH     | KBDEXT },
    { 0x68, VK_BROWSER_STOP        | KBDEXT },
    { 0x69, VK_BROWSER_FORWARD     | KBDEXT },
    { 0x6A, VK_BROWSER_BACK        | KBDEXT },
    { 0x6B, VK_LAUNCH_APP1         | KBDEXT },
    { 0x6C, VK_LAUNCH_MAIL         | KBDEXT },
    { 0x6D, VK_LAUNCH_MEDIA_SELECT | KBDEXT },
    { 0x1C, VK_RETURN              | KBDEXT },
    { 0x46, VK_CANCEL              | KBDEXT },
    { 0,    0 }
};

KBD_DATA VSC_VK aE1VscToVk[] = {
    { 0x1D, VK_PAUSE },
    { 0,    0 }
};

/* --------------------------------------------------------------------------
 * Modifier mapping:
 *   0 = Base, 1 = Shift, 2 = Ctrl, 3 = AltGr (Ctrl+Alt),
 *   4 = Shift+AltGr, 5 = Shift+Ctrl
 * -------------------------------------------------------------------------- */
KBD_DATA VK_TO_BIT aVkToBits[] = {
    { VK_SHIFT,   KBDSHIFT },
    { VK_CONTROL, KBDCTRL  },
    { VK_MENU,    KBDALT   },
    { 0,          0        }
};

KBD_DATA MODIFIERS CharModifiers = {
    &aVkToBits[0],
    7,
    {
        0,            /* 000: Base              */
        1,            /* 001: Shift             */
        2,            /* 010: Ctrl              */
        5,            /* 011: Shift+Ctrl        */
        SHFT_INVALID, /* 100: Alt               */
        SHFT_INVALID, /* 101: Shift+Alt         */
        3,            /* 110: Ctrl+Alt (AltGr)  */
        4             /* 111: Shift+Ctrl+Alt    */
    }
};

/* --------------------------------------------------------------------------
 * Virtual Key -> WCHAR tables
 * -------------------------------------------------------------------------- */
KBD_DATA VK_TO_WCHARS2 aVkToWch2[] = {
    /*                     Attr     Base           Shift          */
    { VK_OEM_7,      0,      { 0x00B2,        0x00B3         } }, /* ² ³ */
    { '7',           0,      { L'7',          0x00E8         } }, /* 7 è */
    { '8',           0,      { L'8',          L'!'           } },
    { VK_OEM_4,      0,      { KEY_OEM4_BASE, KEY_OEM4_SHIFT } }, /* ) ° */
    { 'A',           CAPLOK, { L'a',          L'A'           } },
    { 'Z',           CAPLOK, { L'z',          L'Z'           } },
    { 'R',           CAPLOK, { L'r',          L'R'           } },
    { 'T',           CAPLOK, { L't',          L'T'           } },
    { 'Y',           CAPLOK, { L'y',          L'Y'           } },
    { 'U',           CAPLOK, { L'u',          L'U'           } },
    { 'I',           CAPLOK, { L'i',          L'I'           } },
    { 'O',           CAPLOK, { L'o',          L'O'           } },
    { 'P',           CAPLOK, { L'p',          L'P'           } },
    { 'Q',           CAPLOK, { L'q',          L'Q'           } },
    { 'S',           CAPLOK, { L's',          L'S'           } },
    { 'D',           CAPLOK, { L'd',          L'D'           } },
    { 'F',           CAPLOK, { L'f',          L'F'           } },
    { 'G',           CAPLOK, { L'g',          L'G'           } },
    { 'H',           CAPLOK, { L'h',          L'H'           } },
    { 'J',           CAPLOK, { L'j',          L'J'           } },
    { 'K',           CAPLOK, { L'k',          L'K'           } },
    { 'L',           CAPLOK, { L'l',          L'L'           } },
    { 'M',           CAPLOK, { L'm',          L'M'           } },
    { 'W',           CAPLOK, { L'w',          L'W'           } },
    { 'X',           CAPLOK, { L'x',          L'X'           } },
    { 'C',           CAPLOK, { L'c',          L'C'           } },
    { 'V',           CAPLOK, { L'v',          L'V'           } },
    { 'B',           CAPLOK, { L'b',          L'B'           } },
    { 'N',           CAPLOK, { L'n',          L'N'           } },
    { VK_OEM_COMMA,  CAPLOK, { L',',          L'?'           } },
    { VK_OEM_PERIOD, CAPLOK, { L';',          L'.'           } },
    { VK_OEM_2,      CAPLOK, { L':',          L'/'           } },
    { VK_DECIMAL,    0,      { L'.',          L'.'           } },
    { VK_TAB,        0,      { L'\t',         L'\t'          } },
    { VK_ADD,        0,      { L'+',          L'+'           } },
    { VK_DIVIDE,     0,      { L'/',          L'/'           } },
    { VK_MULTIPLY,   0,      { L'*',          L'*'           } },
    { VK_SUBTRACT,   0,      { L'-',          L'-'           } },
    { 0,             0,      { 0,             0              } }
};

KBD_DATA VK_TO_WCHARS3 aVkToWch3[] = {
    /*                     Attr  Base    Shift   Ctrl   */
    { VK_BACK,       0, { L'\b',  L'\b',  0x007F } },
    { VK_ESCAPE,     0, { 0x001B, 0x001B, 0x001B } },
    { VK_RETURN,     0, { L'\r',  L'\r',  L'\n'  } },
    { VK_SPACE,      0, { L' ',   L' ',   L' '   } },
    { VK_CANCEL,     0, { 0x0003, 0x0003, 0x0003 } },
    { 0,             0, { 0,      0,      0      } }
};

KBD_DATA VK_TO_WCHARS4 aVkToWch4[] = {
    /*                     Attr     Base      Shift     Ctrl      AltGr    */
    { '1',           0,      { L'1',     L'&',     WCH_NONE, L'|'     } },
    { '2',           0,      { L'2',     0x00E9,   WCH_NONE, L'@'     } }, /* 2 é @ */
    { '3',           0,      { L'3',     L'\"',    WCH_NONE, L'#'     } },
    { '4',           0,      { L'4',     L'\'',    WCH_NONE, L'{'     } },
    { '5',           0,      { L'5',     L'(',     WCH_NONE, L'['     } },
    { '9',           0,      { L'9',     0x00E7,   WCH_NONE, L'{'     } }, /* 9 ç { */
    { '0',           0,      { L'0',     0x00E0,   WCH_NONE, L'}'     } }, /* 0 à } */
    { 'E',           CAPLOK, { L'e',     L'E',     WCH_NONE, 0x20AC   } }, /* e E € */
    { VK_OEM_6,      CAPLOK, { WCH_DEAD, WCH_DEAD, 0x001B,   L'['     } },
    { VK__none_,     0,      { L'^',     0x00A8,   WCH_NONE, WCH_NONE } }, /* ^ ¨ [ */
    { VK_OEM_1,      CAPLOK, { L'$',     L'*',     0x001D,   L']'     } },
    { VK_OEM_102,    0,      { L'<',     L'>',     0x001C,   L'\\'    } },
    { 0,             0,      { 0,        0,        0,        0        } }
};

KBD_DATA VK_TO_WCHARS5 aVkToWch5[] = {
    /*                     Attr     Base      Shift     Ctrl      AltGr     Shift+AltGr */
    { VK_OEM_3,      CAPLOK, { 0x00F9,   L'%',     WCH_NONE, WCH_DEAD, WCH_DEAD    } }, /* ù % ´ */
    { VK__none_,     0,      { WCH_NONE, WCH_NONE, WCH_NONE, 0x00B4,   0x00B4      } },
    { VK_OEM_5,      CAPLOK, { 0x00B5,   0x00A3,   0x001C,   WCH_DEAD, WCH_DEAD    } }, /* µ £ ` */
    { VK__none_,     0,      { WCH_NONE, WCH_NONE, WCH_NONE, L'`',     L'`'        } },
    { VK_OEM_PLUS,   CAPLOK, { L'=',     L'+',     WCH_NONE, WCH_DEAD, WCH_DEAD    } }, /* = + ~ */
    { VK__none_,     0,      { WCH_NONE, WCH_NONE, WCH_NONE, L'~',     L'~'        } },
    { 0,             0,      { 0,        0,        0,        0,        0           } }
};

KBD_DATA VK_TO_WCHARS6 aVkToWch6[] = {
    /*                     Attr  Base            Shift            Ctrl      AltGr     S+AltGr   Shift+Ctrl */
    { '6',           0, { L'6',           0x00A7,          WCH_NONE, L'^',     WCH_NONE, 0x001E } }, /* 6 § ^ */
    { VK_OEM_MINUS,  0, { KEY_MINUS_BASE, KEY_MINUS_SHIFT, WCH_NONE, WCH_NONE, WCH_NONE, 0x001F } }, /* - _ */
    { 0,             0, { 0,              0,               0,        0,        0,        0      } }
};

KBD_DATA VK_TO_WCHARS1 aVkToWch1[] = {
    { VK_NUMPAD0, 0, { L'0' } },
    { VK_NUMPAD1, 0, { L'1' } },
    { VK_NUMPAD2, 0, { L'2' } },
    { VK_NUMPAD3, 0, { L'3' } },
    { VK_NUMPAD4, 0, { L'4' } },
    { VK_NUMPAD5, 0, { L'5' } },
    { VK_NUMPAD6, 0, { L'6' } },
    { VK_NUMPAD7, 0, { L'7' } },
    { VK_NUMPAD8, 0, { L'8' } },
    { VK_NUMPAD9, 0, { L'9' } },
    { 0,          0, { 0    } }
};

KBD_DATA VK_TO_WCHAR_TABLE aVkToWcharTable[] = {
    { (PVK_TO_WCHARS1)aVkToWch3, 3, sizeof(aVkToWch3[0]) },
    { (PVK_TO_WCHARS1)aVkToWch4, 4, sizeof(aVkToWch4[0]) },
    { (PVK_TO_WCHARS1)aVkToWch5, 5, sizeof(aVkToWch5[0]) },
    { (PVK_TO_WCHARS1)aVkToWch6, 6, sizeof(aVkToWch6[0]) },
    { (PVK_TO_WCHARS1)aVkToWch2, 2, sizeof(aVkToWch2[0]) },
    { (PVK_TO_WCHARS1)aVkToWch1, 1, sizeof(aVkToWch1[0]) },
    { NULL,                      0, 0                    }
};

/* --------------------------------------------------------------------------
 * Key Names (French / Belgian)
 * -------------------------------------------------------------------------- */
KBD_DATA VSC_LPWSTR aKeyNames[] = {
    { 0x01, L"ECHAP"           },
    { 0x0E, L"RET.ARR"         },
    { 0x0F, L"TAB"             },
    { 0x1C, L"ENTREE"          },
    { 0x1D, L"CTRL"            },
    { 0x2A, L"MAJ"             },
    { 0x36, L"MAJ DROITE"      },
    { 0x37, L"* (PAVE NUM.)"   },
    { 0x38, L"ALT"             },
    { 0x39, L"ESPACE"          },
    { 0x3A, L"VERR.MAJ"        },
    { 0x3B, L"F1"              },
    { 0x3C, L"F2"              },
    { 0x3D, L"F3"              },
    { 0x3E, L"F4"              },
    { 0x3F, L"F5"              },
    { 0x40, L"F6"              },
    { 0x41, L"F7"              },
    { 0x42, L"F8"              },
    { 0x43, L"F9"              },
    { 0x44, L"F10"             },
    { 0x45, L"Pause"           },
    { 0x46, L"DEFIL"           },
    { 0x47, L"7 (PAVE NUM.)"   },
    { 0x48, L"8 (PAVE NUM.)"   },
    { 0x49, L"9 (PAVE NUM.)"   },
    { 0x4A, L"- (PAVE NUM.)"   },
    { 0x4B, L"4 (PAVE NUM.)"   },
    { 0x4C, L"5 (PAVE NUM.)"   },
    { 0x4D, L"6 (PAVE NUM.)"   },
    { 0x4E, L"+ (PAVE NUM.)"   },
    { 0x4F, L"1 (PAVE NUM.)"   },
    { 0x50, L"2 (PAVE NUM.)"   },
    { 0x51, L"3 (PAVE NUM.)"   },
    { 0x52, L"0 (PAVE NUM.)"   },
    { 0x53, L". (PAVE NUM.)"   },
    { 0x57, L"F11"             },
    { 0x58, L"F12"             },
    { 0,    NULL               }
};

KBD_DATA VSC_LPWSTR aKeyNamesExt[] = {
    { 0x1C, L"ENTREE (PAVE NUM.)" },
    { 0x1D, L"CTRL DROITE"        },
    { 0x35, L"/ (PAVE NUM.)"      },
    { 0x37, L"Impr.Ecran"         },
    { 0x38, L"ALT DROITE"         },
    { 0x45, L"Ver.Num"            },
    { 0x46, L"ATTN"               },
    { 0x47, L"ORIGINE"            },
    { 0x48, L"HAUT"               },
    { 0x49, L"PG.PREC"            },
    { 0x4B, L"GAUCHE"             },
    { 0x4D, L"DROITE"             },
    { 0x4F, L"FIN"                },
    { 0x50, L"BAS"                },
    { 0x51, L"PG.SUIV"            },
    { 0x52, L"INS"                },
    { 0x53, L"SUPPR"              },
    { 0x54, L"<00>"               },
    { 0x56, L"AIDE"               },
    { 0x5B, L"WINDOWS GAUCHE"     },
    { 0x5C, L"WINDOWS DROITE"     },
    { 0x5D, L"APPLICATION"        },
    { 0,    NULL                  }
};

KBD_DATA DEADKEY_LPWSTR aKeyNamesDead[] = {
    L"^" L"ACCENT CIRCONFLEXE",
    L"\x00A8" L"TREMA",
    L"\x00B4" L"ACCENT AIGU",
    L"`" L"ACCENT GRAVE",
    L"~" L"TILDE",
    NULL
};

/* --------------------------------------------------------------------------
 * Dead key compositions (^, ¨, ´, `, ~) — exact match to Windows KBDBE.DLL
 * -------------------------------------------------------------------------- */
KBD_DATA DEADKEY aDeadKey[] = {
    /* ^ Circumflex */
    DEADTRANS(L'a', L'^',   0x00E2, 0x0000),
    DEADTRANS(L'e', L'^',   0x00EA, 0x0000),
    DEADTRANS(L'i', L'^',   0x00EE, 0x0000),
    DEADTRANS(L'o', L'^',   0x00F4, 0x0000),
    DEADTRANS(L'u', L'^',   0x00FB, 0x0000),
    DEADTRANS(L'A', L'^',   0x00C2, 0x0000),
    DEADTRANS(L'E', L'^',   0x00CA, 0x0000),
    DEADTRANS(L'I', L'^',   0x00CE, 0x0000),
    DEADTRANS(L'O', L'^',   0x00D4, 0x0000),
    DEADTRANS(L'U', L'^',   0x00DB, 0x0000),
    DEADTRANS(L' ', L'^',   L'^',   0x0000),

    /* ¨ Diaeresis */
    DEADTRANS(L'a', 0x00A8, 0x00E4, 0x0000),
    DEADTRANS(L'e', 0x00A8, 0x00EB, 0x0000),
    DEADTRANS(L'i', 0x00A8, 0x00EF, 0x0000),
    DEADTRANS(L'o', 0x00A8, 0x00F6, 0x0000),
    DEADTRANS(L'u', 0x00A8, 0x00FC, 0x0000),
    DEADTRANS(L'y', 0x00A8, 0x00FF, 0x0000),
    DEADTRANS(L'A', 0x00A8, 0x00C4, 0x0000),
    DEADTRANS(L'E', 0x00A8, 0x00CB, 0x0000),
    DEADTRANS(L'I', 0x00A8, 0x00CF, 0x0000),
    DEADTRANS(L'O', 0x00A8, 0x00D6, 0x0000),
    DEADTRANS(L'U', 0x00A8, 0x00DC, 0x0000),
    DEADTRANS(L' ', 0x00A8, 0x00A8, 0x0000),

    /* ´ Acute */
    DEADTRANS(L'a', 0x00B4, 0x00E1, 0x0000),
    DEADTRANS(L'e', 0x00B4, 0x00E9, 0x0000),
    DEADTRANS(L'i', 0x00B4, 0x00ED, 0x0000),
    DEADTRANS(L'o', 0x00B4, 0x00F3, 0x0000),
    DEADTRANS(L'u', 0x00B4, 0x00FA, 0x0000),
    DEADTRANS(L'y', 0x00B4, 0x00FD, 0x0000),
    DEADTRANS(L'A', 0x00B4, 0x00C1, 0x0000),
    DEADTRANS(L'E', 0x00B4, 0x00C9, 0x0000),
    DEADTRANS(L'I', 0x00B4, 0x00CD, 0x0000),
    DEADTRANS(L'O', 0x00B4, 0x00D3, 0x0000),
    DEADTRANS(L'U', 0x00B4, 0x00DA, 0x0000),
    DEADTRANS(L'Y', 0x00B4, 0x00DD, 0x0000),
    DEADTRANS(L' ', 0x00B4, 0x00B4, 0x0000),

    /* ` Grave */
    DEADTRANS(L'a', L'`',   0x00E0, 0x0000),
    DEADTRANS(L'e', L'`',   0x00E8, 0x0000),
    DEADTRANS(L'i', L'`',   0x00EC, 0x0000),
    DEADTRANS(L'o', L'`',   0x00F2, 0x0000),
    DEADTRANS(L'u', L'`',   0x00F9, 0x0000),
    DEADTRANS(L'A', L'`',   0x00C0, 0x0000),
    DEADTRANS(L'E', L'`',   0x00C8, 0x0000),
    DEADTRANS(L'I', L'`',   0x00CC, 0x0000),
    DEADTRANS(L'O', L'`',   0x00D2, 0x0000),
    DEADTRANS(L'U', L'`',   0x00D9, 0x0000),
    DEADTRANS(L' ', L'`',   L'`',   0x0000),

    /* ~ Tilde */
    DEADTRANS(L'a', L'~',   0x00E3, 0x0000),
    DEADTRANS(L'A', L'~',   0x00C3, 0x0000),
    DEADTRANS(L'n', L'~',   0x00F1, 0x0000),
    DEADTRANS(L'N', L'~',   0x00D1, 0x0000),
    DEADTRANS(L'o', L'~',   0x00F5, 0x0000),
    DEADTRANS(L'O', L'~',   0x00D5, 0x0000),
    DEADTRANS(L' ', L'~',   L'~',   0x0000),

    { 0, 0, 0 }
};

KBD_DATA KBDTABLES KbdTables = {
    &CharModifiers,
    aVkToWcharTable,
    aDeadKey,
    aKeyNames,
    aKeyNamesExt,
    aKeyNamesDead,
    ausVK,
    ARRAYSIZE(ausVK),
    aE0VscToVk,
    aE1VscToVk,
    MAKELONG(KLLF_ALTGR, KBD_VERSION),
    0,
    0,
    NULL,
    0,
    0
};

KBD_EXPORT PKBDTABLES KbdLayerDescriptor(VOID)
{
    return &KbdTables;
}
