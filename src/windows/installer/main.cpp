#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objidl.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <uxtheme.h>

#include <cstdio>
#include <cwctype>
#include <string>
#include <vector>

#include "kbd_manager.h"
#include "keyboard_preview.h"
#include "localization.h"
#include "resource.h"

#ifndef BCM_SETSHIELD
#define BCM_SETSHIELD 0x160C
#endif

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

using namespace AzertyWin;

namespace {

static constexpr const wchar_t* MAIN_WND_CLASS = L"AzertyDigitsInstallerWindow";
static constexpr const wchar_t* KOFI_URL       = L"https://ko-fi.com/kaecr";

struct AppState {
    HINSTANCE hInst       = nullptr;
    HWND      hwnd        = nullptr;
    UINT      dpi         = 96;
    bool      darkMode    = false;

    HFONT     fontTitle   = nullptr;
    HFONT     fontSub     = nullptr;
    HFONT     fontBody    = nullptr;
    HFONT     fontBold    = nullptr;
    HFONT     fontSmall   = nullptr;
    HBRUSH    brBg        = nullptr;
    HBRUSH    brCard      = nullptr;

    HWND      lblHeading  = nullptr;
    HWND      lblVersion  = nullptr;
    HWND      btnLang     = nullptr;
    HWND      lblSubtitle = nullptr;
    HWND      lblVariant  = nullptr;
    HWND      cmbVariant  = nullptr;
    HWND      kbdPreview  = nullptr;
    HWND      lblLegend   = nullptr;
    HWND      grpOptions  = nullptr;
    HWND      chkDegree   = nullptr;
    HWND      chkRightKey = nullptr;
    HWND      chkLock     = nullptr;
    HWND      chkActivate = nullptr;
    HWND      lblStatus   = nullptr;
    HWND      btnInstall  = nullptr;
    HWND      btnUninst   = nullptr;
    HWND      btnSettings = nullptr;
    HWND      btnUpdates  = nullptr;
    HWND      btnKofi     = nullptr;
    HWND      lblFooter   = nullptr;

    InstallStatus status;
};

int S(const AppState& app, int px) {
    return MulDiv(px, static_cast<int>(app.dpi), 96);
}

bool DetectWindowsDarkMode() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
                      L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                      0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS) {
        DWORD val = 1;
        DWORD cb = sizeof(val);
        LONG rc = RegQueryValueExW(hKey, L"AppsUseLightTheme", nullptr, nullptr,
                                   reinterpret_cast<LPBYTE>(&val), &cb);
        RegCloseKey(hKey);
        if (rc == ERROR_SUCCESS) return (val == 0);
    }
    return false;
}

void ApplyTitleBarTheme(HWND hwnd, bool dark) {
    BOOL val = dark ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &val, sizeof(val));
}

HFONT CreateUiFont(int ptHeight, UINT dpi, int weight = FW_NORMAL) {
    int h = -MulDiv(ptHeight, static_cast<int>(dpi), 72);
    return CreateFontW(h, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
}

Variant SelectedVariant(const AppState& app) {
    LRESULT idx = SendMessageW(app.cmbVariant, CB_GETCURSEL, 0, 0);
    return (idx == 1) ? Variant::BelgianPC : Variant::FrenchPC;
}

bool IsChecked(HWND hChk) {
    return SendMessageW(hChk, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

void UpdatePreviewAndControls(AppState& app) {
    Variant v = SelectedVariant(app);
    bool isBE = (v == Variant::BelgianPC);
    SetWindowTextW(app.chkRightKey, isBE ? L10n::optRightKeyBE() : L10n::optRightKeyFR());
    EnableWindow(app.chkRightKey, TRUE);

    bool deg = IsChecked(app.chkDegree);
    bool rk  = IsChecked(app.chkRightKey);
    KeyboardPreview::SetState(app.kbdPreview, v, deg, rk, app.darkMode);
}

void RefreshStatus(AppState& app, bool syncSelections) {
    app.status = QueryInstallStatus();
    if (app.status.installed) {
        std::wstring s = L10n::statusInstalled(
            app.status.layoutText, app.status.version, app.status.klid, app.status.lockScreenEnabled);
        SetWindowTextW(app.lblStatus, s.c_str());
        SetWindowTextW(app.btnInstall, L10n::btnUpdate());
        EnableWindow(app.btnUninst, TRUE);

        if (syncSelections) {
            SendMessageW(app.cmbVariant, CB_SETCURSEL,
                         app.status.variant == Variant::BelgianPC ? 1 : 0, 0);
            SendMessageW(app.chkDegree, BM_SETCHECK,
                         app.status.degree ? BST_CHECKED : BST_UNCHECKED, 0);
            SendMessageW(app.chkRightKey, BM_SETCHECK,
                         app.status.swapRightKey ? BST_CHECKED : BST_UNCHECKED, 0);
            SendMessageW(app.chkLock, BM_SETCHECK,
                         app.status.lockScreenEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
        }
    } else {
        SetWindowTextW(app.lblStatus, L10n::statusNotInstalled().c_str());
        SetWindowTextW(app.btnInstall, L10n::btnInstall());
        EnableWindow(app.btnUninst, FALSE);
    }
    UpdatePreviewAndControls(app);
}

void ApplyLocalizedStrings(AppState& app) {
    SetWindowTextW(app.hwnd, L10n::windowTitle());
    SetWindowTextW(app.lblHeading, L10n::appHeading());
    SetWindowTextW(app.btnLang, L10n::langToggleTitle());
    SetWindowTextW(app.lblSubtitle, L10n::subtitle());
    SetWindowTextW(app.lblVariant, L10n::variantLabel());

    LRESULT prevSel = SendMessageW(app.cmbVariant, CB_GETCURSEL, 0, 0);
    if (prevSel < 0) prevSel = 0;
    SendMessageW(app.cmbVariant, CB_RESETCONTENT, 0, 0);
    SendMessageW(app.cmbVariant, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L10n::variantFrenchPC()));
    SendMessageW(app.cmbVariant, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L10n::variantBelgianPC()));
    SendMessageW(app.cmbVariant, CB_SETCURSEL, prevSel, 0);

    SetWindowTextW(app.lblLegend, L10n::previewLegend());
    SetWindowTextW(app.grpOptions, L10n::optionsTitle());
    SetWindowTextW(app.chkDegree, L10n::optDegree());
    SetWindowTextW(app.chkLock, L10n::optLockScreen());
    SetWindowTextW(app.chkActivate, L10n::optActivateNow());
    SetWindowTextW(app.btnUninst, L10n::btnUninstall());
    SetWindowTextW(app.btnSettings, L10n::btnSettings());
    SetWindowTextW(app.btnUpdates, L10n::btnCheckUpdates());
    SetWindowTextW(app.btnKofi, L10n::btnKofi());
    SetWindowTextW(app.lblFooter, L10n::footerHint());

    RefreshStatus(app, false);
}

int RunElevatedSelf(HWND parent, const std::wstring& args) {
    wchar_t exePath[MAX_PATH] = {};
    if (GetModuleFileNameW(nullptr, exePath, MAX_PATH) == 0) return -1;

    SHELLEXECUTEINFOW sei = {};
    sei.cbSize       = sizeof(sei);
    sei.fMask        = SEE_MASK_NOCLOSEPROCESS;
    sei.hwnd         = parent;
    sei.lpVerb       = L"runas";
    sei.lpFile       = exePath;
    sei.lpParameters = args.c_str();
    sei.nShow        = SW_HIDE;

    if (!ShellExecuteExW(&sei)) {
        DWORD err = GetLastError();
        if (err == ERROR_CANCELLED) return -2;
        return -1;
    }

    DWORD exitCode = 1;
    if (sei.hProcess) {
        WaitForSingleObject(sei.hProcess, INFINITE);
        GetExitCodeProcess(sei.hProcess, &exitCode);
        CloseHandle(sei.hProcess);
    }
    return static_cast<int>(exitCode);
}

void DoInstallAction(AppState& app) {
    std::wstring prevKlid = app.status.installed ? app.status.klid : L"";

    InstallOptions opts;
    opts.variant      = SelectedVariant(app);
    opts.degree       = IsChecked(app.chkDegree);
    opts.swapRightKey = IsChecked(app.chkRightKey);
    opts.lockScreen   = IsChecked(app.chkLock);
    opts.activateNow  = IsChecked(app.chkActivate);

    if (!IsProcessElevated()) {
        std::wstring args = L"--elevated-install --defer-session --variant=";
        args += (opts.variant == Variant::BelgianPC) ? L"BE" : L"FR";
        if (opts.degree)       args += L" --degree";
        if (opts.swapRightKey) args += L" --rightkey";
        if (opts.lockScreen)   args += L" --lockscreen";
        if (opts.activateNow)  args += L" --activate";

        int code = RunElevatedSelf(app.hwnd, args);
        RefreshStatus(app, false);
        if (code == 0 || code == 2) {
            /* Reclaim foreground focus after UAC dismisses so Windows 10/11 accepts activation */
            SetForegroundWindow(app.hwnd);
            ActivateLayoutInSession(prevKlid, app.status.klid, opts.activateNow);
        }

        if (code == -2) {
            MessageBoxW(app.hwnd, L10n::msgElevationDenied(), L10n::windowTitle(), MB_OK | MB_ICONWARNING);
        } else if (code == 0) {
            MessageBoxW(app.hwnd, L10n::msgInstallSuccess(), L10n::windowTitle(), MB_OK | MB_ICONINFORMATION);
        } else if (code == 2) {
            MessageBoxW(app.hwnd, L10n::msgRebootRecommended(), L10n::windowTitle(), MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBoxW(app.hwnd, L"Installation failed. Try running the installer as Administrator.",
                        L10n::windowTitle(), MB_OK | MB_ICONERROR);
        }
        return;
    }

    std::wstring msg;
    bool needsReboot = false;
    bool ok = InstallLayout(opts, msg, needsReboot);
    RefreshStatus(app, false);
    if (ok) {
        ActivateLayoutInSession(prevKlid, app.status.klid, opts.activateNow);
    }

    if (!ok) {
        MessageBoxW(app.hwnd, msg.c_str(), L10n::windowTitle(), MB_OK | MB_ICONERROR);
    } else if (needsReboot) {
        MessageBoxW(app.hwnd, L10n::msgRebootRecommended(), L10n::windowTitle(), MB_OK | MB_ICONINFORMATION);
    } else {
        MessageBoxW(app.hwnd, L10n::msgInstallSuccess(), L10n::windowTitle(), MB_OK | MB_ICONINFORMATION);
    }
}

void DoUninstallAction(AppState& app) {
    if (!app.status.installed) {
        MessageBoxW(app.hwnd, L10n::msgNothingToUninstall(), L10n::windowTitle(), MB_OK | MB_ICONINFORMATION);
        return;
    }

    std::wstring prevKlid = app.status.klid;

    if (!IsProcessElevated()) {
        int code = RunElevatedSelf(app.hwnd, L"--elevated-uninstall");
        if (code == 0 || code == 2) {
            ActivateLayoutInSession(prevKlid, L"", false);
        }
        RefreshStatus(app, false);
        if (code == -2) {
            MessageBoxW(app.hwnd, L10n::msgElevationDenied(), L10n::windowTitle(), MB_OK | MB_ICONWARNING);
        } else if (code == 0 || code == 2) {
            MessageBoxW(app.hwnd,
                        code == 2 ? L10n::msgRebootRecommended() : L10n::msgUninstallSuccess(),
                        L10n::windowTitle(), MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBoxW(app.hwnd, L"Uninstallation failed.", L10n::windowTitle(), MB_OK | MB_ICONERROR);
        }
        return;
    }

    std::wstring msg;
    bool needsReboot = false;
    bool ok = UninstallLayouts(msg, needsReboot);
    if (ok) {
        ActivateLayoutInSession(prevKlid, L"", false);
    }
    RefreshStatus(app, false);

    if (!ok) {
        MessageBoxW(app.hwnd, msg.c_str(), L10n::windowTitle(), MB_OK | MB_ICONERROR);
    } else if (needsReboot) {
        MessageBoxW(app.hwnd, L10n::msgRebootRecommended(), L10n::windowTitle(), MB_OK | MB_ICONINFORMATION);
    } else {
        MessageBoxW(app.hwnd, L10n::msgUninstallSuccess(), L10n::windowTitle(), MB_OK | MB_ICONINFORMATION);
    }
}

static int ShowUpdatePopup(AppState& app, const std::wstring& latestTag,
                           const std::wstring& currentTag, bool canSelf) {
    /* Returns: 100 = Install/Download, 101 = What's New, IDCANCEL = Cancel */
    std::wstring title   = L10n::windowTitle();
    std::wstring heading = L10n::updatePopupTitle(latestTag);
    std::wstring body    = L10n::updatePopupBody(currentTag, canSelf);

    TASKDIALOG_BUTTON buttons[3] = {
        { 100, canSelf ? L10n::btnInstallUpdate() : L10n::btnDownloadUpdate() },
        { 101, L10n::btnWhatsNew() },
        { IDCANCEL, L10n::btnCancel() }
    };

    TASKDIALOGCONFIG cfg = {};
    cfg.cbSize             = sizeof(cfg);
    cfg.hwndParent         = app.hwnd;
    cfg.hInstance          = app.hInst;
    cfg.dwFlags            = TDF_ALLOW_DIALOG_CANCELLATION | TDF_POSITION_RELATIVE_TO_WINDOW;
    cfg.pszWindowTitle     = title.c_str();
    cfg.pszMainIcon        = TD_INFORMATION_ICON;
    cfg.pszMainInstruction = heading.c_str();
    cfg.pszContent         = body.c_str();
    cfg.pButtons           = buttons;
    cfg.cButtons           = 3;
    cfg.nDefaultButton     = 100;

    int pressed = IDCANCEL;
    HRESULT hr = TaskDialogIndirect(&cfg, &pressed, nullptr, nullptr);
    if (SUCCEEDED(hr)) {
        return pressed;
    }

    std::wstring prompt = L10n::msgUpdateAvailable(latestTag, canSelf);
    return (MessageBoxW(app.hwnd, prompt.c_str(), L10n::windowTitle(),
                        MB_YESNO | MB_ICONINFORMATION) == IDYES) ? 100 : IDCANCEL;
}

void DoCheckUpdatesAction(AppState& app) {
    UpdateInfo info;
    std::wstring err;
    if (!CheckForUpdates(info, err)) {
        MessageBoxW(app.hwnd, L10n::msgUpdateCheckFailed(), L10n::windowTitle(), MB_OK | MB_ICONWARNING);
        return;
    }
    std::wstring currentDisplay = std::wstring(L"v") + AZERTY_TAG_WSTR;
    if (!info.isNewer) {
        std::wstring msg = L10n::msgUpToDate(currentDisplay);
        MessageBoxW(app.hwnd, msg.c_str(), L10n::windowTitle(), MB_OK | MB_ICONINFORMATION);
        return;
    }
    bool canSelf = !info.assetDownloadUrl.empty();
    int choice = ShowUpdatePopup(app, info.latestTag, currentDisplay, canSelf);
    if (choice == 101) {
        OpenUrl(info.htmlUrl.c_str());
        return;
    }
    if (choice == 100) {
        if (canSelf) {
            std::wstring dlErr;
            if (DownloadAndSelfUpdate(info.assetDownloadUrl, dlErr)) {
                DestroyWindow(app.hwnd);
                return;
            }
            MessageBoxW(app.hwnd, L10n::msgUpdateDownloadFailed(), L10n::windowTitle(), MB_OK | MB_ICONWARNING);
        }
        OpenUrl(info.htmlUrl.c_str());
    }
}

void CreateChildControls(AppState& app) {
    const int margin = S(app, 20);
    const int winW   = S(app, 680);
    const int innerW = winW - margin * 2;

    app.fontTitle = CreateUiFont(16, app.dpi, FW_SEMIBOLD);
    app.fontSub   = CreateUiFont(9,  app.dpi, FW_NORMAL);
    app.fontBody  = CreateUiFont(9,  app.dpi, FW_NORMAL);
    app.fontBold  = CreateUiFont(9,  app.dpi, FW_SEMIBOLD);
    app.fontSmall = CreateUiFont(8,  app.dpi, FW_NORMAL);

    app.brBg   = CreateSolidBrush(app.darkMode ? RGB(32, 32, 32) : RGB(243, 243, 243));
    app.brCard = CreateSolidBrush(app.darkMode ? RGB(42, 44, 50) : RGB(255, 255, 255));

    int y = S(app, 16);

    /* Header row */
    app.lblHeading = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                     margin, y, S(app, 166), S(app, 30),
                                     app.hwnd, nullptr, app.hInst, nullptr);
    SendMessageW(app.lblHeading, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontTitle), TRUE);

    app.lblVersion = CreateWindowExW(0, L"STATIC", L"v" AZERTY_TAG_WSTR, WS_CHILD | WS_VISIBLE,
                                     margin + S(app, 174), y + S(app, 9), S(app, 180), S(app, 20),
                                     app.hwnd, nullptr, app.hInst, nullptr);
    SendMessageW(app.lblVersion, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontSmall), TRUE);

    app.btnLang = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                  winW - margin - S(app, 100), y + S(app, 2), S(app, 100), S(app, 28),
                                  app.hwnd, reinterpret_cast<HMENU>(IDC_LANG_TOGGLE), app.hInst, nullptr);
    SendMessageW(app.btnLang, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBody), TRUE);

    y += S(app, 34);

    /* Subtitle */
    app.lblSubtitle = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                      margin, y, innerW, S(app, 34),
                                      app.hwnd, nullptr, app.hInst, nullptr);
    SendMessageW(app.lblSubtitle, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontSub), TRUE);

    y += S(app, 42);

    /* Variant selector row */
    app.lblVariant = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                     margin, y + S(app, 4), S(app, 95), S(app, 22),
                                     app.hwnd, nullptr, app.hInst, nullptr);
    SendMessageW(app.lblVariant, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBold), TRUE);

    app.cmbVariant = CreateWindowExW(0, L"COMBOBOX", L"",
                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                                     margin + S(app, 100), y, innerW - S(app, 100), S(app, 140),
                                     app.hwnd, reinterpret_cast<HMENU>(IDC_VARIANT_COMBO), app.hInst, nullptr);
    SendMessageW(app.cmbVariant, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBody), TRUE);

    y += S(app, 36);

    /* Live Interactive ISO-105 Keyboard Preview */
    int prevH = S(app, 198);
    app.kbdPreview = KeyboardPreview::Create(app.hInst, app.hwnd, margin, y, innerW, prevH, IDC_KBD_PREVIEW);

    y += prevH + S(app, 6);

    /* Legend */
    app.lblLegend = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                    margin, y, innerW, S(app, 18),
                                    app.hwnd, nullptr, app.hInst, nullptr);
    SendMessageW(app.lblLegend, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontSmall), TRUE);

    y += S(app, 26);

    /* Layout Options GroupBox */
    int grpH = S(app, 128);
    app.grpOptions = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                                     margin, y, innerW, grpH,
                                     app.hwnd, nullptr, app.hInst, nullptr);
    SendMessageW(app.grpOptions, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBold), TRUE);

    int optX = margin + S(app, 14);
    int optW = innerW - S(app, 28);
    int optY = y + S(app, 22);
    int optStep = S(app, 25);

    /* Degree option is ON by default (matching macOS AZERTY-Digits) */
    app.chkDegree = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                                    optX, optY, optW, S(app, 22),
                                    app.hwnd, reinterpret_cast<HMENU>(IDC_CHK_DEGREE), app.hInst, nullptr);
    SendMessageW(app.chkDegree, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBody), TRUE);
    SendMessageW(app.chkDegree, BM_SETCHECK, BST_CHECKED, 0);

    app.chkRightKey = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                                      optX, optY + optStep, optW, S(app, 22),
                                      app.hwnd, reinterpret_cast<HMENU>(IDC_CHK_RIGHTKEY), app.hInst, nullptr);
    SendMessageW(app.chkRightKey, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBody), TRUE);

    app.chkLock = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                                  optX, optY + optStep * 2, optW, S(app, 22),
                                  app.hwnd, reinterpret_cast<HMENU>(IDC_CHK_LOCKSCREEN), app.hInst, nullptr);
    SendMessageW(app.chkLock, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBody), TRUE);
    SendMessageW(app.chkLock, BM_SETCHECK, BST_CHECKED, 0);

    app.chkActivate = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                                      optX, optY + optStep * 3, optW, S(app, 22),
                                      app.hwnd, reinterpret_cast<HMENU>(IDC_CHK_ACTIVATE), app.hInst, nullptr);
    SendMessageW(app.chkActivate, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBody), TRUE);
    SendMessageW(app.chkActivate, BM_SETCHECK, BST_CHECKED, 0);

    y += grpH + S(app, 12);

    /* Status label */
    app.lblStatus = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                    margin, y, innerW, S(app, 22),
                                    app.hwnd, reinterpret_cast<HMENU>(IDC_STATUS_LABEL), app.hInst, nullptr);
    SendMessageW(app.lblStatus, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBold), TRUE);

    y += S(app, 28);

    /* Action buttons row */
    int btnH = S(app, 32);
    int gap  = S(app, 8);
    int x    = margin;

    int wInstall  = S(app, 122);
    int wUninst   = S(app, 114);
    int wSettings = S(app, 134);
    int wUpdates  = S(app, 116);
    int wKofi     = innerW - (wInstall + wUninst + wSettings + wUpdates + gap * 4);

    app.btnInstall = CreateWindowExW(0, L"BUTTON", L"",
                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                     x, y, wInstall, btnH,
                                     app.hwnd, reinterpret_cast<HMENU>(IDC_BTN_INSTALL), app.hInst, nullptr);
    SendMessageW(app.btnInstall, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBold), TRUE);
    x += wInstall + gap;

    app.btnUninst = CreateWindowExW(0, L"BUTTON", L"",
                                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                    x, y, wUninst, btnH,
                                    app.hwnd, reinterpret_cast<HMENU>(IDC_BTN_UNINSTALL), app.hInst, nullptr);
    SendMessageW(app.btnUninst, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBody), TRUE);
    x += wUninst + gap;

    app.btnSettings = CreateWindowExW(0, L"BUTTON", L"",
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                      x, y, wSettings, btnH,
                                      app.hwnd, reinterpret_cast<HMENU>(IDC_BTN_SETTINGS), app.hInst, nullptr);
    SendMessageW(app.btnSettings, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBody), TRUE);
    x += wSettings + gap;

    app.btnUpdates = CreateWindowExW(0, L"BUTTON", L"",
                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                     x, y, wUpdates, btnH,
                                     app.hwnd, reinterpret_cast<HMENU>(IDC_BTN_UPDATES), app.hInst, nullptr);
    SendMessageW(app.btnUpdates, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBody), TRUE);
    x += wUpdates + gap;

    app.btnKofi = CreateWindowExW(0, L"BUTTON", L"",
                                  WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                  x, y, wKofi, btnH,
                                  app.hwnd, reinterpret_cast<HMENU>(IDC_BTN_KOFI), app.hInst, nullptr);
    SendMessageW(app.btnKofi, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontBody), TRUE);

    if (!IsProcessElevated()) {
        SendMessageW(app.btnInstall, BCM_SETSHIELD, 0, TRUE);
        SendMessageW(app.btnUninst,  BCM_SETSHIELD, 0, TRUE);
    }

    y += btnH + S(app, 12);

    /* Footer tip */
    app.lblFooter = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                    margin, y, innerW, S(app, 28),
                                    app.hwnd, nullptr, app.hInst, nullptr);
    SendMessageW(app.lblFooter, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontSmall), TRUE);

    /* Dark Mode control theming:
     * Disable light-only Visual Styles text override on groupbox/checkboxes so WM_CTLCOLOR* renders crisp white text,
     * and apply Windows 10/11 DarkMode_Explorer / DarkMode_CFD styling to buttons & dropdown! */
    if (app.darkMode) {
        SetWindowTheme(app.grpOptions,  L"", L"");
        SetWindowTheme(app.chkDegree,   L"", L"");
        SetWindowTheme(app.chkRightKey, L"", L"");
        SetWindowTheme(app.chkLock,     L"", L"");
        SetWindowTheme(app.chkActivate, L"", L"");

        SetWindowTheme(app.cmbVariant,  L"DarkMode_CFD",      nullptr);
        SetWindowTheme(app.btnLang,     L"DarkMode_Explorer", nullptr);
        SetWindowTheme(app.btnInstall,  L"DarkMode_Explorer", nullptr);
        SetWindowTheme(app.btnUninst,   L"DarkMode_Explorer", nullptr);
        SetWindowTheme(app.btnSettings, L"DarkMode_Explorer", nullptr);
        SetWindowTheme(app.btnUpdates,  L"DarkMode_Explorer", nullptr);
        SetWindowTheme(app.btnKofi,     L"DarkMode_Explorer", nullptr);
    }
}

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* app = reinterpret_cast<AppState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        app = reinterpret_cast<AppState*>(cs->lpCreateParams);
        app->hwnd = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));

        ApplyTitleBarTheme(hwnd, app->darkMode);
        CreateChildControls(*app);
        ApplyLocalizedStrings(*app);
        RefreshStatus(*app, true);
        return 0;
    }
    case WM_ERASEBKGND:
        if (app && app->brBg) {
            RECT rc;
            GetClientRect(hwnd, &rc);
            FillRect(reinterpret_cast<HDC>(wParam), &rc, app->brBg);
            return 1;
        }
        break;
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLOREDIT:
        if (app && app->darkMode && app->brCard) {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetTextColor(hdc, RGB(240, 242, 246));
            SetBkColor(hdc, RGB(42, 44, 50));
            return reinterpret_cast<LRESULT>(app->brCard);
        }
        break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
        if (app && app->brBg) {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetBkMode(hdc, TRANSPARENT);
            if (app->darkMode) {
                HWND ctrl = reinterpret_cast<HWND>(lParam);
                bool muted = (ctrl == app->lblSubtitle || ctrl == app->lblLegend ||
                              ctrl == app->lblFooter || ctrl == app->lblVersion);
                SetTextColor(hdc, muted ? RGB(170, 176, 188) : RGB(240, 242, 246));
            } else {
                HWND ctrl = reinterpret_cast<HWND>(lParam);
                bool muted = (ctrl == app->lblSubtitle || ctrl == app->lblLegend ||
                              ctrl == app->lblFooter || ctrl == app->lblVersion);
                SetTextColor(hdc, muted ? RGB(92, 100, 112) : RGB(24, 28, 34));
            }
            return reinterpret_cast<LRESULT>(app->brBg);
        }
        break;
    case WM_KBD_TOGGLE_KEY:
        if (app) {
            if (wParam == KBD_TOGGLE_DEGREE) {
                bool next = !IsChecked(app->chkDegree);
                SendMessageW(app->chkDegree, BM_SETCHECK, next ? BST_CHECKED : BST_UNCHECKED, 0);
                UpdatePreviewAndControls(*app);
            } else if (wParam == KBD_TOGGLE_RIGHTKEY) {
                bool next = !IsChecked(app->chkRightKey);
                SendMessageW(app->chkRightKey, BM_SETCHECK, next ? BST_CHECKED : BST_UNCHECKED, 0);
                UpdatePreviewAndControls(*app);
            }
        }
        return 0;
    case WM_COMMAND:
        if (app) {
            int id = LOWORD(wParam);
            int notif = HIWORD(wParam);
            if (id == IDC_LANG_TOGGLE && notif == BN_CLICKED) {
                L10n::setLang(L10n::isFR() ? AppLang::EN : AppLang::FR);
                ApplyLocalizedStrings(*app);
            } else if (id == IDC_VARIANT_COMBO && notif == CBN_SELCHANGE) {
                UpdatePreviewAndControls(*app);
            } else if ((id == IDC_CHK_DEGREE || id == IDC_CHK_RIGHTKEY) && notif == BN_CLICKED) {
                UpdatePreviewAndControls(*app);
            } else if (id == IDC_BTN_INSTALL && notif == BN_CLICKED) {
                DoInstallAction(*app);
            } else if (id == IDC_BTN_UNINSTALL && notif == BN_CLICKED) {
                DoUninstallAction(*app);
            } else if (id == IDC_BTN_SETTINGS && notif == BN_CLICKED) {
                OpenKeyboardSettings();
            } else if (id == IDC_BTN_UPDATES && notif == BN_CLICKED) {
                DoCheckUpdatesAction(*app);
            } else if (id == IDC_BTN_KOFI && notif == BN_CLICKED) {
                OpenUrl(KOFI_URL);
            }
        }
        return 0;
    case WM_DESTROY:
        if (app) {
            if (app->fontTitle) DeleteObject(app->fontTitle);
            if (app->fontSub)   DeleteObject(app->fontSub);
            if (app->fontBody)  DeleteObject(app->fontBody);
            if (app->fontBold)  DeleteObject(app->fontBold);
            if (app->fontSmall) DeleteObject(app->fontSmall);
            if (app->brBg)      DeleteObject(app->brBg);
            if (app->brCard)    DeleteObject(app->brCard);
        }
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int HandleCliIfRequested() {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv || argc <= 1) {
        if (argv) LocalFree(argv);
        return -1;
    }

    bool doInstall   = false;
    bool doUninstall = false;
    bool doStatus    = false;
    InstallOptions opts;
    opts.degree       = false; /* Explicit flags control CLI mode */
    opts.swapRightKey = false;
    opts.lockScreen   = false;
    opts.activateNow  = false;

    for (int i = 1; i < argc; ++i) {
        std::wstring arg = argv[i];
        if (arg == L"--elevated-install" || arg == L"--install") {
            doInstall = true;
        } else if (arg == L"--elevated-uninstall" || arg == L"--uninstall") {
            doUninstall = true;
        } else if (arg == L"--status") {
            doStatus = true;
        } else if (arg == L"--variant=BE" || arg == L"--variant=be") {
            opts.variant = Variant::BelgianPC;
        } else if (arg == L"--variant=FR" || arg == L"--variant=fr") {
            opts.variant = Variant::FrenchPC;
        } else if (arg == L"--degree") {
            opts.degree = true;
        } else if (arg == L"--rightkey" || arg == L"--underscore" || arg == L"--plus") {
            opts.swapRightKey = true;
        } else if (arg == L"--lockscreen") {
            opts.lockScreen = true;
        } else if (arg == L"--activate") {
            opts.activateNow = true;
        } else if (arg == L"--defer-session") {
            opts.deferSessionSwitch = true;
        }
    }
    LocalFree(argv);

    if (doInstall) {
        std::wstring msg;
        bool needsReboot = false;
        bool ok = InstallLayout(opts, msg, needsReboot);
        if (!ok) return 1;
        return needsReboot ? 2 : 0;
    }
    if (doUninstall) {
        std::wstring msg;
        bool needsReboot = false;
        bool ok = UninstallLayouts(msg, needsReboot);
        if (!ok) return 1;
        return needsReboot ? 2 : 0;
    }
    if (doStatus) {
        InstallStatus st = QueryInstallStatus();
        return st.installed ? 0 : 1;
    }
    return -1;
}

} /* anonymous namespace */

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    int cliResult = HandleCliIfRequested();
    if (cliResult >= 0) {
        return cliResult;
    }

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES };
    InitCommonControlsEx(&icc);

    Gdiplus::GdiplusStartupInput gdiInput;
    ULONG_PTR gdiToken = 0;
    Gdiplus::GdiplusStartup(&gdiToken, &gdiInput, nullptr);

    KeyboardPreview::RegisterClass(hInst);

    AppState app;
    app.hInst    = hInst;
    app.darkMode = DetectWindowsDarkMode();

    HDC screenDC = GetDC(nullptr);
    app.dpi = screenDC ? static_cast<UINT>(GetDeviceCaps(screenDC, LOGPIXELSX)) : 96;
    if (screenDC) ReleaseDC(nullptr, screenDC);
    if (app.dpi < 96) app.dpi = 96;

    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = MainWndProc;
    wc.hInstance     = hInst;
    wc.hIcon         = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON));
    wc.hIconSm       = wc.hIcon;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = MAIN_WND_CLASS;
    RegisterClassExW(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc = { 0, 0, S(app, 680), S(app, 566) };
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    int winW = rc.right - rc.left;
    int winH = rc.bottom - rc.top;

    int scrW = GetSystemMetrics(SM_CXSCREEN);
    int scrH = GetSystemMetrics(SM_CYSCREEN);
    int posX = (scrW - winW) / 2;
    int posY = (scrH - winH) / 2;

    HWND hwnd = CreateWindowExW(
        0, MAIN_WND_CLASS, L10n::windowTitle(),
        style, posX, posY, winW, winH,
        nullptr, nullptr, hInst, &app);

    if (!hwnd) {
        Gdiplus::GdiplusShutdown(gdiToken);
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    Gdiplus::GdiplusShutdown(gdiToken);
    return static_cast<int>(msg.wParam);
}
