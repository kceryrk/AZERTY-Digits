#ifndef AZERTY_INSTALLER_LOCALIZATION_H
#define AZERTY_INSTALLER_LOCALIZATION_H

#include <windows.h>
#include <string>

enum class AppLang {
    EN = 0,
    FR = 1
};

class L10n {
public:
    static AppLang& current() {
        static AppLang lang = detectInitial();
        return lang;
    }

    static bool isFR() { return current() == AppLang::FR; }

    static void setLang(AppLang lang) {
        current() = lang;
        HKEY hKey = nullptr;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\AZERTY-Digits", 0, nullptr,
                            0, KEY_SET_VALUE, nullptr, &hKey, nullptr) == ERROR_SUCCESS) {
            const wchar_t* val = (lang == AppLang::FR) ? L"fr" : L"en";
            RegSetValueExW(hKey, L"Language", 0, REG_SZ,
                           reinterpret_cast<const BYTE*>(val),
                           static_cast<DWORD>((wcslen(val) + 1) * sizeof(wchar_t)));
            RegCloseKey(hKey);
        }
    }

    static const wchar_t* windowTitle() {
        return isFR() ? L"Installateur AZERTY Digits \u2014 Windows" : L"AZERTY Digits Installer \u2014 Windows";
    }

    static const wchar_t* appHeading() {
        return L"AZERTY Digits";
    }

    static const wchar_t* subtitle() {
        return isFR()
            ? L"Chiffres accessibles directement sur la rang\u00E9e sup\u00E9rieure sans Majuscule ni Verr. Maj. AltGr, accents morts et le reste de Windows restent inchang\u00E9s."
            : L"Direct digits on the top row without Shift or Caps Lock. AltGr, dead keys, and the rest of the standard Windows AZERTY layout stay unchanged.";
    }

    static const wchar_t* langToggleTitle() {
        return isFR() ? L"English" : L"Fran\u00E7ais";
    }

    static const wchar_t* variantLabel() {
        return isFR() ? L"Disposition :" : L"Layout:";
    }

    static const wchar_t* variantFrenchPC() {
        return isFR()
            ? L"Fran\u00E7ais \u2013 PC (France, AZERTY standard)"
            : L"French \u2013 PC (France, standard AZERTY)";
    }

    static const wchar_t* variantBelgianPC() {
        return isFR()
            ? L"Belge \u2013 PC (Belgique, AZERTY point)"
            : L"Belgian \u2013 PC (Belgium, AZERTY period)";
    }

    static const wchar_t* previewLegend() {
        return isFR()
            ? L"Vert : chiffres directs / touches invers\u00E9es. Cliquez sur \u00B0/) ou +/= (_/-) dans l'aper\u00E7u pour les basculer."
            : L"Green: direct digits / swapped keys. Click \u00B0/) or +/= (_/-) directly on the preview to toggle them.";
    }

    static const wchar_t* optionsTitle() {
        return isFR() ? L"Options de la disposition" : L"Layout Options";
    }

    static const wchar_t* optDegree() {
        return isFR()
            ? L"Inverser ) et \u00B0 (taper \u00B0 sans Maj et ) avec Maj, comme la parenth\u00E8se ()"
            : L"Swap ) and \u00B0 (type \u00B0 without Shift and ) with Shift, matching ( on Shift)";
    }

    static const wchar_t* optRightKeyFR() {
        return isFR()
            ? L"Inverser = et + (taper + sans Maj et = avec Maj, AltGr donne toujours })"
            : L"Swap = and + (type + without Shift and = with Shift, AltGr still gives })";
    }

    static const wchar_t* optRightKeyBE() {
        return isFR()
            ? L"Inverser - et _ (taper _ sans Maj et - avec Maj)"
            : L"Swap - and _ (type _ without Shift and - with Shift)";
    }

    static const wchar_t* optLockScreen() {
        return isFR()
            ? L"Activer sur l'\u00E9cran de verrouillage et d'ouverture de session (PIN / mot de passe)"
            : L"Enable on Lock screen && Welcome screen (PIN / password without Shift)";
    }

    static const wchar_t* optActivateNow() {
        return isFR()
            ? L"Ajouter et activer automatiquement la disposition (Win + Espace)"
            : L"Automatically add and activate the layout (Win + Space)";
    }

    static const wchar_t* btnInstall() {
        return isFR() ? L"Installer" : L"Install";
    }

    static const wchar_t* btnUpdate() {
        return isFR() ? L"Mettre \u00E0 jour" : L"Update";
    }

    static const wchar_t* btnUninstall() {
        return isFR() ? L"D\u00E9sinstaller" : L"Uninstall";
    }

    static const wchar_t* btnSettings() {
        return isFR() ? L"R\u00E9glages Clavier" : L"Keyboard Settings";
    }

    static const wchar_t* btnCheckUpdates() {
        return isFR() ? L"Mises \u00E0 jour" : L"Check Updates";
    }

    static const wchar_t* btnKofi() {
        return isFR() ? L"Soutenir (Ko-fi)" : L"Support on Ko-fi";
    }

    static const wchar_t* footerHint() {
        return isFR()
            ? L"Astuce : Utilisez Win + Espace pour basculer instantan\u00E9ment vers AZERTY Digits. 100 % natif Windows (DLL clavier, 0 % CPU en arri\u00E8re-plan)."
            : L"Tip: Press Win + Space to switch to AZERTY Digits immediately. 100% native Windows keyboard DLL (zero background process, zero CPU usage).";
    }

    static std::wstring statusNotInstalled() {
        return isFR()
            ? L"\u00C9tat : Non install\u00E9. S\u00E9lectionnez votre variante et cliquez sur Installer."
            : L"Status: Not installed. Choose your variant and click Install.";
    }

    static std::wstring statusInstalled(const std::wstring& layoutText,
                                        const std::wstring& version,
                                        const std::wstring& klid,
                                        bool lockScreen) {
        if (isFR()) {
            std::wstring s = L"\u00C9tat : Install\u00E9 \u2014 " + layoutText + L" (v" + version + L", KLID " + klid + L")";
            if (lockScreen) s += L" \u2022 \u00C9cran de verrouillage actif";
            return s;
        }
        std::wstring s = L"Status: Installed \u2014 " + layoutText + L" (v" + version + L", KLID " + klid + L")";
        if (lockScreen) s += L" \u2022 Lock screen enabled";
        return s;
    }

    static const wchar_t* msgRebootRecommended() {
        return isFR()
            ? L"La disposition a \u00E9t\u00E9 install\u00E9e, mais le fichier pr\u00E9c\u00E9dent \u00E9tait en cours d'utilisation. Fermez votre session ou red\u00E9marrez Windows pour finaliser le remplacement."
            : L"The layout was installed, but the previous DLL was in use. Sign out or restart Windows to finish replacing it.";
    }

    static const wchar_t* msgInstallSuccess() {
        return isFR()
            ? L"AZERTY Digits a \u00E9t\u00E9 install\u00E9 avec succ\u00E8s ! Appuyez sur Win + Espace pour le s\u00E9lectionner."
            : L"AZERTY Digits was installed successfully! Press Win + Space to switch to it.";
    }

    static const wchar_t* msgUninstallSuccess() {
        return isFR()
            ? L"AZERTY Digits a \u00E9t\u00E9 d\u00E9sinstall\u00E9 proprement."
            : L"AZERTY Digits has been cleanly uninstalled.";
    }

    static const wchar_t* msgNothingToUninstall() {
        return isFR()
            ? L"Aucune disposition AZERTY Digits n'est actuellement install\u00E9e."
            : L"No AZERTY Digits keyboard layout is currently installed.";
    }

    static std::wstring msgUpToDate(const std::wstring& currentTag) {
        return isFR()
            ? (L"Vous avez la derni\u00E8re version (" + currentTag + L").")
            : (L"You have the latest version (" + currentTag + L").");
    }

    static std::wstring updatePopupTitle(const std::wstring& latest) {
        std::wstring ver = (!latest.empty() && latest[0] == L'v') ? latest.substr(1) : latest;
        return isFR()
            ? (L"AZERTY Digits " + ver + L" est disponible")
            : (L"AZERTY Digits " + ver + L" is available");
    }

    static std::wstring updatePopupBody(const std::wstring& currentTag, bool canSelfUpdate) {
        if (canSelfUpdate) {
            return isFR()
                ? (L"Vous avez la version " + currentTag + L". L'installateur se met \u00E0 jour puis se rouvre. Votre disposition clavier reste install\u00E9e.")
                : (L"You have version " + currentTag + L". The installer updates, then opens again. Your keyboard layout stays installed.");
        }
        return isFR()
            ? (L"Vous avez la version " + currentTag + L". Ouvrir la page GitHub pour t\u00E9l\u00E9charger la mise \u00E0 jour ?")
            : (L"You have version " + currentTag + L". Open the GitHub page to download the update?");
    }

    static const wchar_t* btnInstallUpdate() {
        return isFR() ? L"Installer la mise \u00E0 jour" : L"Install Update";
    }

    static const wchar_t* btnDownloadUpdate() {
        return isFR() ? L"T\u00E9l\u00E9charger" : L"Download";
    }

    static const wchar_t* btnWhatsNew() {
        return isFR() ? L"Nouveaut\u00E9s" : L"What's New";
    }

    static const wchar_t* btnCancel() {
        return isFR() ? L"Annuler" : L"Cancel";
    }

    static std::wstring msgUpdateAvailable(const std::wstring& latest, bool canSelfUpdate) {
        if (canSelfUpdate) {
            return isFR()
                ? (L"Une nouvelle version (" + latest + L") est disponible !\n\nVoulez-vous t\u00E9l\u00E9charger et relancer automatiquement l'installateur mis \u00E0 jour ?")
                : (L"A new version (" + latest + L") is available!\n\nDownload and automatically relaunch the updated installer now?");
        }
        return isFR()
            ? (L"Une nouvelle version (" + latest + L") est disponible sur GitHub !\nVoulez-vous ouvrir la page de t\u00E9l\u00E9chargement ?")
            : (L"A new version (" + latest + L") is available on GitHub!\nWould you like to open the download page?");
    }

    static const wchar_t* msgUpdateDownloadFailed() {
        return isFR()
            ? L"Le t\u00E9l\u00E9chargement automatique a \u00E9chou\u00E9. Ouverture de la page GitHub dans le navigateur..."
            : L"Automatic download failed. Opening the GitHub release page in your browser...";
    }

    static const wchar_t* msgUpdateCheckFailed() {
        return isFR()
            ? L"Impossible de v\u00E9rifier les mises \u00E0 jour sur GitHub. V\u00E9rifiez votre connexion Internet."
            : L"Could not check GitHub for updates. Please verify your internet connection.";
    }

    static const wchar_t* msgElevationDenied() {
        return isFR()
            ? L"Autorisation administrateur annul\u00E9e. L'installation d'une disposition clavier Windows n\u00E9cessite les droits administrateur."
            : L"Administrator elevation was cancelled. Installing a native Windows keyboard layout requires administrator privileges.";
    }

private:
    static AppLang detectInitial() {
        HKEY hKey = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\AZERTY-Digits", 0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS) {
            wchar_t buf[16] = {};
            DWORD cb = sizeof(buf);
            if (RegQueryValueExW(hKey, L"Language", nullptr, nullptr,
                                 reinterpret_cast<LPBYTE>(buf), &cb) == ERROR_SUCCESS) {
                RegCloseKey(hKey);
                if (wcscmp(buf, L"fr") == 0) return AppLang::FR;
                if (wcscmp(buf, L"en") == 0) return AppLang::EN;
            }
            RegCloseKey(hKey);
        }
        LANGID langId = GetUserDefaultUILanguage();
        return (PRIMARYLANGID(langId) == LANG_FRENCH) ? AppLang::FR : AppLang::EN;
    }
};

#endif /* AZERTY_INSTALLER_LOCALIZATION_H */
