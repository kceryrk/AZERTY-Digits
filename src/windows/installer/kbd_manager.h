#ifndef AZERTY_KBD_MANAGER_H
#define AZERTY_KBD_MANAGER_H

#include <windows.h>
#include <string>

namespace AzertyWin {

enum class Variant {
    FrenchPC  = 0,
    BelgianPC = 1
};

struct InstallOptions {
    Variant variant     = Variant::FrenchPC;
    bool    degree      = false;
    bool    underscore  = false;
    bool    lockScreen  = true;
    bool    activateNow = true;
};

struct InstallStatus {
    bool         installed         = false;
    std::wstring version;
    std::wstring klid;
    std::wstring dllName;
    std::wstring layoutText;
    bool         lockScreenEnabled = false;
    Variant      variant           = Variant::FrenchPC;
    bool         degree            = false;
    bool         underscore        = false;
};

struct LayoutSpec {
    const wchar_t* dllName;
    const wchar_t* baseLangHex; /* "040c" or "080c" */
    const wchar_t* layoutText;
    UINT           nativeResId;
    UINT           wow64ResId;
};

LayoutSpec GetLayoutSpec(Variant variant, bool degree, bool underscore);

bool IsProcessElevated();

InstallStatus QueryInstallStatus();

bool InstallLayout(const InstallOptions& opts,
                   std::wstring& outMessage,
                   bool& outNeedsReboot);

bool UninstallLayouts(std::wstring& outMessage,
                      bool& outNeedsReboot);

bool CheckForUpdates(std::wstring& outLatestTag,
                     std::wstring& outHtmlUrl,
                     bool& outIsNewer,
                     std::wstring& outError);

void OpenKeyboardSettings();
void OpenUrl(const wchar_t* url);

} /* namespace AzertyWin */

#endif /* AZERTY_KBD_MANAGER_H */
