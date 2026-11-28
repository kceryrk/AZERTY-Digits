#include "keyboard_preview.h"

#include <objidl.h>
#include <gdiplus.h>
#include <vector>

namespace AzertyWin {

static constexpr const wchar_t* PREVIEW_CLASS = L"AzertyDigitsKeyboardPreview";

struct PreviewState {
    Variant variant    = Variant::FrenchPC;
    bool    degree     = false;
    bool    underscore = false;
    bool    darkMode   = false;
};

struct KeyDef {
    const wchar_t* topLeft;     /* Shift */
    const wchar_t* bottomLeft;  /* Base (primary) */
    const wchar_t* bottomRight; /* AltGr */
    float          widthUnits;
    bool           highlighted;
    bool           isModifier;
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

static void DrawPreview(HWND hwnd, HDC hdc, const PreviewState& st) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;
    if (width <= 4 || height <= 4) return;

    /* Double-buffer to eliminate flicker */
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

    /* Dynamic option keys */
    const wchar_t* baseOem4  = st.degree ? L"\u00B0" : L")";
    const wchar_t* shiftOem4 = st.degree ? L")" : L"\u00B0";
    const wchar_t* altOem4   = isBE ? L"" : L"]";

    const wchar_t* base0D  = isBE ? (st.underscore ? L"_" : L"-") : L"=";
    const wchar_t* shift0D = isBE ? (st.underscore ? L"-" : L"_") : L"+";
    const wchar_t* alt0D   = isBE ? L"" : L"}";

    std::vector<std::vector<KeyDef>> rows = {
        /* Row 1: Number row */
        {
            { isBE ? L"\u00B3" : L"", L"\u00B2", L"", 1.0f, false, false },
            { L"&",  L"1", isBE ? L"|" : L"",         1.0f, true,  false },
            { L"\u00E9", L"2", isBE ? L"@" : L"~",    1.0f, true,  false },
            { L"\"", L"3", L"#",                      1.0f, true,  false },
            { L"'",  L"4", L"{",                      1.0f, true,  false },
            { L"(",  L"5", L"[",                      1.0f, true,  false },
            { isBE ? L"\u00A7" : L"-", L"6", isBE ? L"^" : L"|", 1.0f, true, false },
            { L"\u00E8", L"7", isBE ? L"" : L"`",     1.0f, true,  false },
            { isBE ? L"!" : L"_", L"8", isBE ? L"" : L"\\", 1.0f, true, false },
            { L"\u00E7", L"9", isBE ? L"{" : L"^",    1.0f, true,  false },
            { L"\u00E0", L"0", isBE ? L"}" : L"@",    1.0f, true,  false },
            { shiftOem4, baseOem4, altOem4,           1.0f, st.degree, false },
            { shift0D,   base0D,   alt0D,             1.0f, isBE && st.underscore, false },
            { L"", L"\u232B", L"",                    1.75f, false, true }
        },
        /* Row 2: AZERTY */
        {
            { L"", L"Tab", L"",                       1.45f, false, true },
            { L"", L"A", L"",                         1.0f,  false, false },
            { L"", L"Z", L"",                         1.0f,  false, false },
            { L"", L"E", L"\u20AC",                   1.0f,  false, false },
            { L"", L"R", L"",                         1.0f,  false, false },
            { L"", L"T", L"",                         1.0f,  false, false },
            { L"", L"Y", L"",                         1.0f,  false, false },
            { L"", L"U", L"",                         1.0f,  false, false },
            { L"", L"I", L"",                         1.0f,  false, false },
            { L"", L"O", L"",                         1.0f,  false, false },
            { L"", L"P", L"",                         1.0f,  false, false },
            { L"\u00A8", L"^", isBE ? L"[" : L"",     1.0f,  false, false },
            { isBE ? L"*" : L"\u00A3", L"$", isBE ? L"]" : L"\u00A4", 1.0f, false, false },
            { L"", L"\u21B5", L"",                    1.3f,  false, true }
        },
        /* Row 3: QSDFGHJKLM */
        {
            { L"", L"Caps", L"",                      1.75f, false, true },
            { L"", L"Q", L"",                         1.0f,  false, false },
            { L"", L"S", L"",                         1.0f,  false, false },
            { L"", L"D", L"",                         1.0f,  false, false },
            { L"", L"F", L"",                         1.0f,  false, false },
            { L"", L"G", L"",                         1.0f,  false, false },
            { L"", L"H", L"",                         1.0f,  false, false },
            { L"", L"J", L"",                         1.0f,  false, false },
            { L"", L"K", L"",                         1.0f,  false, false },
            { L"", L"L", L"",                         1.0f,  false, false },
            { L"", L"M", L"",                         1.0f,  false, false },
            { L"%", L"\u00F9", isBE ? L"\u00B4" : L"", 1.0f, false, false },
            { isBE ? L"\u00A3" : L"\u00B5", isBE ? L"\u00B5" : L"*", isBE ? L"`" : L"", 1.0f, false, false },
            { L"", L"Enter", L"",                     1.0f,  false, true }
        },
        /* Row 4: ISO <> WXCVBN */
        {
            { L"", L"Shift", L"",                     1.3f,  false, true },
            { L">", L"<", isBE ? L"\\" : L"",         1.0f,  false, false },
            { L"", L"W", L"",                         1.0f,  false, false },
            { L"", L"X", L"",                         1.0f,  false, false },
            { L"", L"C", L"",                         1.0f,  false, false },
            { L"", L"V", L"",                         1.0f,  false, false },
            { L"", L"B", L"",                         1.0f,  false, false },
            { L"", L"N", L"",                         1.0f,  false, false },
            { L"?", L",", L"",                        1.0f,  false, false },
            { L".", L";", L"",                        1.0f,  false, false },
            { L"/", L":", L"",                        1.0f,  false, false },
            { isBE ? L"+" : L"\u00A7", isBE ? L"=" : L"!", isBE ? L"~" : L"", 1.0f, false, false },
            { L"", L"Shift", L"",                     2.45f, false, true }
        },
        /* Row 5: Bottom modifiers */
        {
            { L"", L"Ctrl",  L"",                     1.35f, false, true },
            { L"", L"Win",   L"",                     1.15f, false, true },
            { L"", L"Alt",   L"",                     1.15f, false, true },
            { L"", L"",      L"",                     6.1f,  false, false },
            { L"", L"AltGr", L"",                     1.25f, false, true },
            { L"", L"Win",   L"",                     1.15f, false, true },
            { L"", L"Menu",  L"",                     1.15f, false, true },
            { L"", L"Ctrl",  L"",                     1.45f, false, true }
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
    float baseFontSz = rowH * 0.34f;
    float smallFontSz = rowH * 0.25f;
    float modFontSz = rowH * 0.27f;

    Gdiplus::Font fontPrimary(&fontFam, baseFontSz, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font fontHighlight(&fontFam, baseFontSz * 1.12f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font fontSmall(&fontFam, smallFontSz, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font fontMod(&fontFam, modFontSz, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

    /* Colors */
    Gdiplus::Color keyFill      = dark ? Gdiplus::Color(255, 48, 52, 60)   : Gdiplus::Color(255, 255, 255, 255);
    Gdiplus::Color keyModFill   = dark ? Gdiplus::Color(255, 39, 43, 50)   : Gdiplus::Color(255, 241, 244, 248);
    Gdiplus::Color keyHiFill    = dark ? Gdiplus::Color(255, 28, 126, 62)  : Gdiplus::Color(255, 34, 154, 76);
    Gdiplus::Color keyBorder    = dark ? Gdiplus::Color(255, 68, 73, 84)   : Gdiplus::Color(255, 198, 204, 214);
    Gdiplus::Color keyHiBorder  = dark ? Gdiplus::Color(255, 58, 182, 98)  : Gdiplus::Color(255, 24, 125, 60);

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
            Gdiplus::GraphicsPath kp;
            AddRoundedRectPath(kp, x, y, kw, rowH, 5.0f);

            Gdiplus::SolidBrush kb(k.highlighted ? keyHiFill : (k.isModifier ? keyModFill : keyFill));
            Gdiplus::Pen bp(k.highlighted ? keyHiBorder : keyBorder, 1.0f);
            g.FillPath(&kb, &kp);
            g.DrawPath(&bp, &kp);

            bool hasTop = (k.topLeft && k.topLeft[0] != L'\0');
            bool hasAlt = (k.bottomRight && k.bottomRight[0] != L'\0');
            bool hasBot = (k.bottomLeft && k.bottomLeft[0] != L'\0');

            if (k.isModifier || (!hasTop && !hasAlt)) {
                if (hasBot) {
                    Gdiplus::RectF rect(x, y, kw, rowH);
                    const Gdiplus::Font* f = k.isModifier ? &fontMod : (k.highlighted ? &fontHighlight : &fontPrimary);
                    g.DrawString(k.bottomLeft, -1, f, rect, &fmtCenter,
                                 k.highlighted ? &brHiMain : &brPrimary);
                }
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

void KeyboardPreview::SetState(HWND hwnd, Variant variant, bool degree, bool underscore, bool darkMode) {
    auto* st = reinterpret_cast<PreviewState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!st) return;
    st->variant    = variant;
    st->degree     = degree;
    st->underscore = underscore;
    st->darkMode   = darkMode;
    InvalidateRect(hwnd, nullptr, FALSE);
}

} /* namespace AzertyWin */
