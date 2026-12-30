#ifndef AZERTY_KEYBOARD_PREVIEW_H
#define AZERTY_KEYBOARD_PREVIEW_H

#include <windows.h>
#include "kbd_manager.h"

namespace AzertyWin {

class KeyboardPreview {
public:
    static bool RegisterClass(HINSTANCE hInst);

    static HWND Create(HINSTANCE hInst, HWND parent, int x, int y, int w, int h, int ctrlId);

    static void SetState(HWND hwnd, Variant variant, bool degree, bool swapRightKey, bool darkMode);
};

} /* namespace AzertyWin */

#endif /* AZERTY_KEYBOARD_PREVIEW_H */
