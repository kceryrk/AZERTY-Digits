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
    Variant variant            = Variant::FrenchPC;
    bool    degree             = true;   /* ON by default so ( and ) share Shift level */
    bool    swapRightKey       = false;  /* FR: +/= swap, BE: _/- swap */
    bool    lockScreen         = true;
    bool    activateNow        = true;
    bool    deferSessionSwitch = false;  /* true in hidden --elevated-install child */
};

struct InstallStatus {
    bool         installed         = false;
    std::wstring version;
    std::wstring klid;
    std::wstring dllName;
    std::wstring layoutText;
    bool         lockScreenEnabled = false;
    Variant      variant           = Variant::FrenchPC;
    bool         degree            = true;
    bool         swapRightKey      = false;
};

struct LayoutSpec {
    const wchar_t* dllName;
    const wchar_t* baseLangHex; /* "040c" or "080c" */
    const wchar_t* layoutText;
    UINT           nativeResId;
    UINT           wow64ResId;
};

LayoutSpec GetLayoutSpec(Variant variant, bool degree, bool swapRightKey);

bool IsProcessElevated();

InstallStatus QueryInstallStatus();

bool InstallLayout(const InstallOptions& opts,
                   std::wstring& outMessage,
                   bool& outNeedsReboot);

bool UninstallLayouts(std::wstring& outMessage,
                      bool& outNeedsReboot);

/* Synchronize the current non-elevated desktop session after an elevated install/uninstall */
void ActivateLayoutInSession(const std::wstring& oldKlid,
                             const std::wstring& newKlid,
                             bool activateNew);

struct UpdateInfo {
    std::wstring latestTag;
    std::wstring htmlUrl;
    std::wstring assetDownloadUrl;
    bool         isPrerelease = false;
    bool         isNewer      = false;
};

bool CheckForUpdates(UpdateInfo& outInfo,
                     std::wstring& outError);

bool DownloadAndSelfUpdate(const std::wstring& downloadUrl,
                           std::wstring& outError);

void OpenKeyboardSettings();
void OpenUrl(const wchar_t* url);

} /* namespace AzertyWin */

#endif /* AZERTY_KBD_MANAGER_H */
