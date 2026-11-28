#include "keyboard_preview.h"
#include "resource.h"

#include <objidl.h>
#include <gdiplus.h>
#include <windowsx.h>
#include <vector>

namespace AzertyWin {

static constexpr const wchar_t* PREVIEW_CLASS = L"AzertyDigitsKeyboardPreview";

struct PreviewState {
    Variant        variant      = Variant::FrenchPC;
    bool           degree       = true;
    bool           swapRightKey = false;
    bool           darkMode     = false;
    int            hoverTarget  = 0; /* 0 = none, KBD_TOGGLE_DEGREE, KBD_TOGGLE_RIGHTKEY */
    bool           trackingLeave = false;
    Gdiplus::RectF rectDegree   = {};
    Gdiplus::RectF rectRightKey = {};
};

struct KeyDef {
    const wchar_t* topLeft;      /* Shift */
    const wchar_t* bottomLeft;   /* Base (primary) */
    const wchar_t* bottomRight;  /* AltGr */
    float          widthUnits;
    bool           highlighted;
    bool           isModifier;
    int            toggleId;     /* 0 = static, KBD_TOGGLE_DEGREE, KBD_TOGGLE_RIGHTKEY */
};

static void AddRoundedRectPath(Gdiplus::GraphicsPath& path, float x, float y, float w, float h, float r) {
    float d = r * 2.0f;
    if (d > w) d = w;
    if (d > h) d = h;
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

static int HitTestKey(const PreviewState& st, float px, float py) {
    if (st.rectDegree.Contains(px, py))   return KBD_TOGGLE_DEGREE;
    if (st.rectRightKey.Contains(px, py)) return KBD_TOGGLE_RIGHTKEY;
    return 0;
}

static void DrawPreview(HWND hwnd, HDC hdc, PreviewState& st) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;
    if (width <= 4 || height <= 4) return;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, width, height);
    HGDIOBJ oldBmp = SelectObject(memDC, memBmp);

    Gdiplus::Graphics g(memDC);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    const bool dark = st.darkMode;
    const bool isBE = (st.variant == Variant::BelgianPC);

    /* Clear parent background */
    Gdiplus::SolidBrush parentBg(dark ? Gdiplus::Color(255, 32, 32, 32)
                                      : Gdiplus::Color(255, 243, 243, 243));
    g.FillRectangle(&parentBg, 0, 0, width, height);

    /* Recessed keyboard well */
    Gdiplus::GraphicsPath wellPath;
    AddRoundedRectPath(wellPath, 1.0f, 1.0f, static_cast<float>(width - 2), static_cast<float>(height - 2), 10.0f);
    Gdiplus::SolidBrush wellBrush(dark ? Gdiplus::Color(255, 22, 24, 28)
                                       : Gdiplus::Color(255, 228, 231, 237));
    Gdiplus::Pen wellBorder(dark ? Gdiplus::Color(255, 58, 62, 70)
                                 : Gdiplus::Color(255, 198, 203, 212), 1.0f);
    g.FillPath(&wellBrush, &wellPath);
    g.DrawPath(&wellBorder, &wellPath);

    /* Dynamic clickable option keys */
    const wchar_t* baseOem4  = st.degree ? L"\u00B0" : L")";
    const wchar_t* shiftOem4 = st.degree ? L")" : L"\u00B0";
    const wchar_t* altOem4   = isBE ? L"" : L"]";

    const wchar_t* base0D  = isBE ? (st.swapRightKey ? L"_" : L"-") : (st.swapRightKey ? L"+" : L"=");
    const wchar_t* shift0D = isBE ? (st.swapRightKey ? L"-" : L"_") : (st.swapRightKey ? L"=" : L"+");
    const wchar_t* alt0D   = isBE ? L"" : L"}";

    std::vector<std::vector<KeyDef>> rows = {
        /* Row 1: Number row */
        {
            { isBE ? L"\u00B3" : L"", L"\u00B2", L"", 1.0f, false, false, 0 },
            { L"&",  L"1", isBE ? L"|" : L"",         1.0f, true,  false, 0 },
            { L"\u00E9", L"2", isBE ? L"@" : L"~",    1.0f, true,  false, 0 },
            { L"\"", L"3", L"#",                      1.0f, true,  false, 0 },
            { L"'",  L"4", L"{",                      1.0f, true,  false, 0 },
            { L"(",  L"5", L"[",                      1.0f, true,  false, 0 },
            { isBE ? L"\u00A7" : L"-", L"6", isBE ? L"^" : L"|", 1.0f, true, false, 0 },
            { L"\u00E8", L"7", isBE ? L"" : L"`",     1.0f, true,  false, 0 },
            { isBE ? L"!" : L"_", L"8", isBE ? L"" : L"\\", 1.0f, true, false, 0 },
            { L"\u00E7", L"9", isBE ? L"{" : L"^",    1.0f, true,  false, 0 },
            { L"\u00E0", L"0", isBE ? L"}" : L"@",    1.0f, true,  false, 0 },
            { shiftOem4, baseOem4, altOem4,           1.0f, st.degree,       false, KBD_TOGGLE_DEGREE },
            { shift0D,   base0D,   alt0D,             1.0f, st.swapRightKey, false, KBD_TOGGLE_RIGHTKEY },
            { L"", L"\u232B", L"",                    1.75f, false, true, 0 }
        },
        /* Row 2: AZERTY */
        {
            { L"", L"Tab", L"",                       1.45f, false, true,  0 },
            { L"", L"A", L"",                         1.0f,  false, false, 0 },
            { L"", L"Z", L"",                         1.0f,  false, false, 0 },
            { L"", L"E", L"\u20AC",                   1.0f,  false, false, 0 },
            { L"", L"R", L"",                         1.0f,  false, false, 0 },
            { L"", L"T", L"",                         1.0f,  false, false, 0 },
            { L"", L"Y", L"",                         1.0f,  false, false, 0 },
            { L"", L"U", L"",                         1.0f,  false, false, 0 },
            { L"", L"I", L"",                         1.0f,  false, false, 0 },
            { L"", L"O", L"",                         1.0f,  false, false, 0 },
            { L"", L"P", L"",                         1.0f,  false, false, 0 },
            { L"\u00A8", L"^", isBE ? L"[" : L"",     1.0f,  false, false, 0 },
            { isBE ? L"*" : L"\u00A3", L"$", isBE ? L"]" : L"\u00A4", 1.0f, false, false, 0 },
            { L"", L"\u21B5", L"",                    1.3f,  false, true,  0 }
        },
        /* Row 3: QSDFGHJKLM */
        {
            { L"", L"Caps", L"",                      1.75f, false, true,  0 },
            { L"", L"Q", L"",                         1.0f,  false, false, 0 },
            { L"", L"S", L"",                         1.0f,  false, false, 0 },
            { L"", L"D", L"",                         1.0f,  false, false, 0 },
            { L"", L"F", L"",                         1.0f,  false, false, 0 },
            { L"", L"G", L"",                         1.0f,  false, false, 0 },
            { L"", L"H", L"",                         1.0f,  false, false, 0 },
            { L"", L"J", L"",                         1.0f,  false, false, 0 },
            { L"", L"K", L"",                         1.0f,  false, false, 0 },
            { L"", L"L", L"",                         1.0f,  false, false, 0 },
            { L"", L"M", L"",                         1.0f,  false, false, 0 },
            { L"%", L"\u00F9", isBE ? L"\u00B4" : L"", 1.0f, false, false, 0 },
            { isBE ? L"\u00A3" : L"\u00B5", isBE ? L"\u00B5" : L"*", isBE ? L"`" : L"", 1.0f, false, false, 0 },
            { L"", L"Enter", L"",                     1.0f,  false, true,  0 }
        },
        /* Row 4: ISO <> WXCVBN */
        {
            { L"", L"Shift", L"",                     1.3f,  false, true,  0 },
            { L">", L"<", isBE ? L"\\" : L"",         1.0f,  false, false, 0 },
            { L"", L"W", L"",                         1.0f,  false, false, 0 },
            { L"", L"X", L"",                         1.0f,  false, false, 0 },
            { L"", L"C", L"",                         1.0f,  false, false, 0 },
            { L"", L"V", L"",                         1.0f,  false, false, 0 },
            { L"", L"B", L"",                         1.0f,  false, false, 0 },
            { L"", L"N", L"",                         1.0f,  false, false, 0 },
            { L"?", L",", L"",                        1.0f,  false, false, 0 },
            { L".", L";", L"",                        1.0f,  false, false, 0 },
            { L"/", L":", L"",                        1.0f,  false, false, 0 },
            { isBE ? L"+" : L"\u00A7", isBE ? L"=" : L"!", isBE ? L"~" : L"", 1.0f, false, false, 0 },
            { L"", L"Shift", L"",                     2.45f, false, true,  0 }
        },
        /* Row 5: Bottom modifiers */
        {
            { L"", L"Ctrl",  L"",                     1.35f, false, true,  0 },
            { L"", L"Win",   L"",                     1.15f, false, true,  0 },
            { L"", L"Alt",   L"",                     1.15f, false, true,  0 },
            { L"", L"",      L"",                     6.1f,  false, false, 0 },
            { L"", L"AltGr", L"",                     1.25f, false, true,  0 },
            { L"", L"Win",   L"",                     1.15f, false, true,  0 },
            { L"", L"Menu",  L"",                     1.15f, false, true,  0 },
            { L"", L"Ctrl",  L"",                     1.45f, false, true,  0 }
        }
    };

    const float padX = 8.0f;
    const float padY = 8.0f;
    const float gap  = 3.5f;
    const int numRows = static_cast<int>(rows.size());
    const float availW = static_cast<float>(width) - padX * 2.0f;
    const float availH = static_cast<float>(height) - padY * 2.0f;
    const float rowH = (availH - gap * (numRows - 1)) / static_cast<float>(numRows);

    Gdiplus::FontFamily fontFam(L"Segoe UI");
    float baseFontSz  = rowH * 0.34f;
    float smallFontSz = rowH * 0.25f;
    float modFontSz   = rowH * 0.27f;

    Gdiplus::Font fontPrimary(&fontFam, baseFontSz, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font fontHighlight(&fontFam, baseFontSz * 1.12f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font fontSmall(&fontFam, smallFontSz, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font fontMod(&fontFam, modFontSz, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

    /* Colors */
    Gdiplus::Color keyFill         = dark ? Gdiplus::Color(255, 48, 52, 60)   : Gdiplus::Color(255, 255, 255, 255);
    Gdiplus::Color keyModFill      = dark ? Gdiplus::Color(255, 39, 43, 50)   : Gdiplus::Color(255, 241, 244, 248);
    Gdiplus::Color keyHiFill       = dark ? Gdiplus::Color(255, 28, 126, 62)  : Gdiplus::Color(255, 34, 154, 76);
    Gdiplus::Color keyHiHoverFill  = dark ? Gdiplus::Color(255, 36, 152, 76)  : Gdiplus::Color(255, 42, 178, 90);
    Gdiplus::Color keyOptHoverFill = dark ? Gdiplus::Color(255, 58, 72, 66)   : Gdiplus::Color(255, 224, 245, 232);

    Gdiplus::Color keyBorder       = dark ? Gdiplus::Color(255, 68, 73, 84)   : Gdiplus::Color(255, 198, 204, 214);
    Gdiplus::Color keyHiBorder     = dark ? Gdiplus::Color(255, 58, 182, 98)  : Gdiplus::Color(255, 24, 125, 60);
    Gdiplus::Color keyOptBorder    = dark ? Gdiplus::Color(255, 66, 172, 102) : Gdiplus::Color(255, 44, 156, 84);

    Gdiplus::Color textPrimary  = dark ? Gdiplus::Color(255, 236, 239, 244) : Gdiplus::Color(255, 28, 32, 38);
    Gdiplus::Color textSec      = dark ? Gdiplus::Color(255, 155, 162, 176) : Gdiplus::Color(255, 108, 116, 128);
    Gdiplus::Color textAltGr    = dark ? Gdiplus::Color(255, 118, 185, 245) : Gdiplus::Color(255, 0, 102, 192);
    Gdiplus::Color textHiMain   = Gdiplus::Color(255, 255, 255, 255);
    Gdiplus::Color textHiSec    = Gdiplus::Color(225, 224, 250, 232);

    Gdiplus::SolidBrush brPrimary(textPrimary);
    Gdiplus::SolidBrush brSec(textSec);
    Gdiplus::SolidBrush brAltGr(textAltGr);
    Gdiplus::SolidBrush brHiMain(textHiMain);
    Gdiplus::SolidBrush brHiSec(textHiSec);

    Gdiplus::StringFormat fmtCenter;
    fmtCenter.SetAlignment(Gdiplus::StringAlignmentCenter);
    fmtCenter.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::StringFormat fmtTopLeft;
    fmtTopLeft.SetAlignment(Gdiplus::StringAlignmentNear);
    fmtTopLeft.SetLineAlignment(Gdiplus::StringAlignmentNear);

    Gdiplus::StringFormat fmtBottomLeft;
    fmtBottomLeft.SetAlignment(Gdiplus::StringAlignmentNear);
    fmtBottomLeft.SetLineAlignment(Gdiplus::StringAlignmentFar);

    Gdiplus::StringFormat fmtBottomRight;
    fmtBottomRight.SetAlignment(Gdiplus::StringAlignmentFar);
    fmtBottomRight.SetLineAlignment(Gdiplus::StringAlignmentFar);

    st.rectDegree   = Gdiplus::RectF();
    st.rectRightKey = Gdiplus::RectF();

    for (int r = 0; r < numRows; ++r) {
        const auto& row = rows[r];
        float totalUnits = 0.0f;
        for (const auto& k : row) totalUnits += k.widthUnits;
        float rowGapTotal = gap * static_cast<float>(row.size() - 1);
        float unitW = (availW - rowGapTotal) / totalUnits;

        float x = padX;
        float y = padY + static_cast<float>(r) * (rowH + gap);

        for (const auto& k : row) {
            float kw = k.widthUnits * unitW;
            Gdiplus::RectF keyRect(x, y, kw, rowH);
            if (k.toggleId == KBD_TOGGLE_DEGREE)   st.rectDegree   = keyRect;
            if (k.toggleId == KBD_TOGGLE_RIGHTKEY) st.rectRightKey = keyRect;

            const bool isHovered = (k.toggleId != 0 && k.toggleId == st.hoverTarget);

            Gdiplus::GraphicsPath kp;
            AddRoundedRectPath(kp, x, y, kw, rowH, 5.0f);

            Gdiplus::Color fillCol = keyFill;
            if (k.highlighted) {
                fillCol = isHovered ? keyHiHoverFill : keyHiFill;
            } else if (isHovered) {
                fillCol = keyOptHoverFill;
            } else if (k.isModifier) {
                fillCol = keyModFill;
            }

            Gdiplus::SolidBrush kb(fillCol);
            g.FillPath(&kb, &kp);

            if (k.toggleId != 0 && !k.highlighted) {
                /* Interactive toggleable key (currently OFF): draw green dashed outline */
                Gdiplus::Pen optPen(keyOptBorder, isHovered ? 1.8f : 1.3f);
                optPen.SetDashStyle(isHovered ? Gdiplus::DashStyleSolid : Gdiplus::DashStyleDash);
                g.DrawPath(&optPen, &kp);
            } else {
                Gdiplus::Pen bp(k.highlighted ? keyHiBorder : keyBorder, isHovered ? 2.0f : 1.0f);
                g.DrawPath(&bp, &kp);
            }

            bool hasTop = (k.topLeft && k.topLeft[0] != L'\0');
            bool hasAlt = (k.bottomRight && k.bottomRight[0] != L'\0');
            bool hasBot = (k.bottomLeft && k.bottomLeft[0] != L'\0');

            if (k.isModifier || (!hasTop && !hasAlt)) {
                if (hasBot) {
                    const Gdiplus::Font* f = k.isModifier ? &fontMod : (k.highlighted ? &fontHighlight : &fontPrimary);
                    g.DrawString(k.bottomLeft, -1, f, keyRect, &fmtCenter,
                                 k.highlighted ? &brHiMain : &brPrimary);
                }
            } else if (!hasTop && hasAlt && hasBot) {
                /* Letter key with AltGr (e.g. E + €): center the letter cleanly and put AltGr bottom-right */
                g.DrawString(k.bottomLeft, -1, &fontPrimary, keyRect, &fmtCenter, &brPrimary);
                Gdiplus::RectF inner(x + 4.0f, y + 2.0f, kw - 8.0f, rowH - 4.0f);
                g.DrawString(k.bottomRight, -1, &fontSmall, inner, &fmtBottomRight, &brAltGr);
            } else {
                float insetX = 4.0f;
                float insetY = 2.0f;
                Gdiplus::RectF inner(x + insetX, y + insetY, kw - insetX * 2.0f, rowH - insetY * 2.0f);

                if (hasTop) {
                    g.DrawString(k.topLeft, -1, &fontSmall, inner, &fmtTopLeft,
                                 k.highlighted ? &brHiSec : &brSec);
                }
                if (hasBot) {
                    g.DrawString(k.bottomLeft, -1, k.highlighted ? &fontHighlight : &fontPrimary,
                                 inner, &fmtBottomLeft, k.highlighted ? &brHiMain : &brPrimary);
                }
                if (hasAlt) {
                    g.DrawString(k.bottomRight, -1, &fontSmall, inner, &fmtBottomRight,
                                 k.highlighted ? &brHiSec : &brAltGr);
                }
            }

            x += kw + gap;
        }
    }

    BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

static LRESULT CALLBACK PreviewWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<PreviewState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE:
        st = new PreviewState();
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
        return 0;
    case WM_DESTROY:
        delete st;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_MOUSEMOVE:
        if (st) {
            if (!st->trackingLeave) {
                TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
                TrackMouseEvent(&tme);
                st->trackingLeave = true;
            }
            float mx = static_cast<float>(GET_X_LPARAM(lParam));
            float my = static_cast<float>(GET_Y_LPARAM(lParam));
            int hit = HitTestKey(*st, mx, my);
            if (hit != st->hoverTarget) {
                st->hoverTarget = hit;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
        }
        return 0;
    case WM_MOUSELEAVE:
        if (st) {
            st->trackingLeave = false;
            if (st->hoverTarget != 0) {
                st->hoverTarget = 0;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
        }
        return 0;
    case WM_SETCURSOR:
        if (st && LOWORD(lParam) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            int hit = HitTestKey(*st, static_cast<float>(pt.x), static_cast<float>(pt.y));
            SetCursor(LoadCursorW(nullptr, hit != 0 ? IDC_HAND : IDC_ARROW));
            return TRUE;
        }
        break;
    case WM_LBUTTONDOWN:
        if (st) {
            float mx = static_cast<float>(GET_X_LPARAM(lParam));
            float my = static_cast<float>(GET_Y_LPARAM(lParam));
            int hit = HitTestKey(*st, mx, my);
            if (hit != 0) {
                SendMessageW(GetParent(hwnd), WM_KBD_TOGGLE_KEY, static_cast<WPARAM>(hit), 0);
            }
        }
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (st) DrawPreview(hwnd, hdc, *st);
        EndPaint(hwnd, &ps);
        return 0;
    }
    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool KeyboardPreview::RegisterClass(HINSTANCE hInst) {
    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = PreviewWndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = PREVIEW_CLASS;
    return RegisterClassExW(&wc) != 0;
}

HWND KeyboardPreview::Create(HINSTANCE hInst, HWND parent, int x, int y, int w, int h, int ctrlId) {
    return CreateWindowExW(
        0, PREVIEW_CLASS, L"",
        WS_CHILD | WS_VISIBLE,
        x, y, w, h,
        parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ctrlId)),
        hInst, nullptr);
}

void KeyboardPreview::SetState(HWND hwnd, Variant variant, bool degree, bool swapRightKey, bool darkMode) {
    auto* st = reinterpret_cast<PreviewState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!st) return;
    st->variant      = variant;
    st->degree       = degree;
    st->swapRightKey = swapRightKey;
    st->darkMode     = darkMode;
    InvalidateRect(hwnd, nullptr, FALSE);
}

} /* namespace AzertyWin */
