#include "kbd_manager.h"
#include "resource.h"

#include <shellapi.h>
#include <winhttp.h>

#include <algorithm>
#include <cstdio>
#include <cwctype>
#include <set>
#include <vector>

namespace AzertyWin {

static constexpr const wchar_t* REG_KBD_LAYOUTS =
    L"SYSTEM\\CurrentControlSet\\Control\\Keyboard Layouts";
static constexpr const wchar_t* REG_PROVIDER_VAL = L"AZERTY-Digits Provider";
static constexpr const wchar_t* REG_VERSION_VAL  = L"AZERTY-Digits Version";
static constexpr const wchar_t* REG_VARIANT_VAL  = L"AZERTY-Digits Variant";
static constexpr const wchar_t* REG_DEGREE_VAL   = L"AZERTY-Digits Degree";
static constexpr const wchar_t* REG_RIGHTKEY_VAL = L"AZERTY-Digits RightKey";
static constexpr const wchar_t* REG_UNDER_VAL    = L"AZERTY-Digits Underscore";
static constexpr const wchar_t* PROVIDER_TAG     = L"AZERTY-Digits";

/* input.dll InstallLayoutOrTip flags */
static constexpr DWORD ILOT_UNINSTALL = 0x00000001;
static constexpr DWORD ILOT_DEFUSER4  = 0x00000004;

typedef BOOL(WINAPI* PFN_InstallLayoutOrTip)(LPCWSTR psz, DWORD dwFlags);

static std::wstring ToLower(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });
    return s;
}

static bool ParseHexU32(const std::wstring& s, DWORD& out) {
    if (s.empty()) return false;
    wchar_t* end = nullptr;
    unsigned long v = wcstoul(s.c_str(), &end, 16);
    if (end == s.c_str() || *end != L'\0') return false;
    out = static_cast<DWORD>(v);
    return true;
}

static std::wstring FormatHex(DWORD val, int width) {
    wchar_t buf[32] = {};
    swprintf(buf, 32, L"%0*x", width, static_cast<unsigned int>(val));
    return buf;
}

static std::wstring ReadRegString(HKEY hKey, const wchar_t* name) {
    DWORD type = 0;
    DWORD cb = 0;
    if (RegQueryValueExW(hKey, name, nullptr, &type, nullptr, &cb) != ERROR_SUCCESS)
        return L"";
    if ((type != REG_SZ && type != REG_EXPAND_SZ) || cb < sizeof(wchar_t))
        return L"";
    std::wstring buf(cb / sizeof(wchar_t), L'\0');
    if (RegQueryValueExW(hKey, name, nullptr, &type,
                         reinterpret_cast<LPBYTE>(&buf[0]), &cb) != ERROR_SUCCESS)
        return L"";
    while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
    return buf;
}

static bool WriteRegString(HKEY hKey, const wchar_t* name, const std::wstring& val, DWORD type = REG_SZ) {
    return RegSetValueExW(hKey, name, 0, type,
                          reinterpret_cast<const BYTE*>(val.c_str()),
                          static_cast<DWORD>((val.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
}

static bool IsKnownAzertyDll(const std::wstring& dllLower) {
    return dllLower == L"kbdazfr.dll" ||
           dllLower == L"kbdazfrd.dll" ||
           dllLower == L"kbdazfrp.dll" ||
           dllLower == L"kbdazfrdp.dll" ||
           dllLower == L"kbdazbe.dll" ||
           dllLower == L"kbdazbed.dll" ||
           dllLower == L"kbdazbeu.dll" ||
           dllLower == L"kbdazbedu.dll";
}

static std::wstring GetSystem32Dir() {
    wchar_t buf[MAX_PATH] = {};
    UINT len = GetSystemDirectoryW(buf, MAX_PATH);
    return (len > 0 && len < MAX_PATH) ? std::wstring(buf, len) : L"C:\\Windows\\System32";
}

static std::wstring GetSysWow64Dir() {
    wchar_t buf[MAX_PATH] = {};
    UINT len = GetSystemWow64DirectoryW(buf, MAX_PATH);
    return (len > 0 && len < MAX_PATH) ? std::wstring(buf, len) : L"";
}

static std::wstring GetTempDirPath() {
    wchar_t buf[MAX_PATH] = {};
    DWORD len = GetTempPathW(MAX_PATH, buf);
    if (len == 0 || len >= MAX_PATH) return L"C:\\Windows\\Temp";
    std::wstring s(buf, len);
    while (!s.empty() && (s.back() == L'\\' || s.back() == L'/')) s.pop_back();
    return s;
}

static std::wstring GetExeDir() {
    wchar_t buf[MAX_PATH] = {};
    DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (len == 0) return L".";
    std::wstring path(buf, len);
    size_t pos = path.find_last_of(L"\\/");
    return (pos != std::wstring::npos) ? path.substr(0, pos) : L".";
}

static std::wstring FormatWinError(DWORD err) {
    wchar_t* msg = nullptr;
    DWORD len = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, err, 0, reinterpret_cast<LPWSTR>(&msg), 0, nullptr);
    std::wstring res;
    if (len > 0 && msg) {
        res.assign(msg, len);
        while (!res.empty() && (res.back() == L'\r' || res.back() == L'\n' || res.back() == L' '))
            res.pop_back();
    } else {
        wchar_t buf[64] = {};
        swprintf(buf, 64, L"Error 0x%08X", static_cast<unsigned int>(err));
        res = buf;
    }
    if (msg) LocalFree(msg);
    return res;
}

static bool CallInstallLayoutOrTip(const std::wstring& profileStr, DWORD flags) {
    HMODULE hInput = LoadLibraryW(L"input.dll");
    if (!hInput) return false;
    auto fn = reinterpret_cast<PFN_InstallLayoutOrTip>(
        reinterpret_cast<void*>(GetProcAddress(hInput, "InstallLayoutOrTip")));
    bool ok = false;
    if (fn) {
        ok = (fn(profileStr.c_str(), flags) != FALSE);
    }
    FreeLibrary(hInput);
    return ok;
}

static bool IsKlidInPreload(HKEY root, const wchar_t* subkey, const std::wstring& klidLower) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(root, subkey, 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &hKey) != ERROR_SUCCESS)
        return false;
    bool found = false;
    DWORD idx = 0;
    wchar_t valName[64];
    DWORD valNameLen;
    wchar_t data[64];
    DWORD dataBytes, type;
    while (true) {
        valNameLen = 64;
        dataBytes = sizeof(data);
        LONG rc = RegEnumValueW(hKey, idx++, valName, &valNameLen, nullptr, &type,
                                reinterpret_cast<LPBYTE>(data), &dataBytes);
        if (rc != ERROR_SUCCESS) break;
        if (type == REG_SZ) {
            std::wstring v = ToLower(data);
            if (v == klidLower) {
                found = true;
                break;
            }
        }
    }
    RegCloseKey(hKey);
    return found;
}

static void AddKlidToPreload(HKEY root, const wchar_t* subkey, const std::wstring& klidLower) {
    HKEY hKey = nullptr;
    if (RegCreateKeyExW(root, subkey, 0, nullptr, 0,
                        KEY_QUERY_VALUE | KEY_SET_VALUE | KEY_WOW64_64KEY,
                        nullptr, &hKey, nullptr) != ERROR_SUCCESS)
        return;

    int maxNum = 0;
    bool alreadyPresent = false;
    DWORD idx = 0;
    wchar_t valName[64];
    DWORD valNameLen;
    wchar_t data[64];
    DWORD dataBytes, type;
    while (true) {
        valNameLen = 64;
        dataBytes = sizeof(data);
        LONG rc = RegEnumValueW(hKey, idx++, valName, &valNameLen, nullptr, &type,
                                reinterpret_cast<LPBYTE>(data), &dataBytes);
        if (rc != ERROR_SUCCESS) break;
        int n = _wtoi(valName);
        if (n > maxNum) maxNum = n;
        if (type == REG_SZ && ToLower(data) == klidLower) {
            alreadyPresent = true;
        }
    }

    if (!alreadyPresent) {
        wchar_t nextName[32] = {};
        swprintf(nextName, 32, L"%d", maxNum + 1);
        WriteRegString(hKey, nextName, klidLower);
    }
    RegCloseKey(hKey);
}

static void RemoveKlidFromPreload(HKEY root, const wchar_t* subkey, const std::wstring& klidLower) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(root, subkey, 0, KEY_QUERY_VALUE | KEY_SET_VALUE | KEY_WOW64_64KEY, &hKey) != ERROR_SUCCESS)
        return;

    std::vector<std::pair<int, std::wstring>> entries;
    std::vector<std::wstring> namesToDelete;
    bool changed = false;

    DWORD idx = 0;
    wchar_t valName[64];
    DWORD valNameLen;
    wchar_t data[64];
    DWORD dataBytes, type;
    while (true) {
        valNameLen = 64;
        dataBytes = sizeof(data);
        LONG rc = RegEnumValueW(hKey, idx++, valName, &valNameLen, nullptr, &type,
                                reinterpret_cast<LPBYTE>(data), &dataBytes);
        if (rc != ERROR_SUCCESS) break;
        if (type == REG_SZ) {
            std::wstring v = ToLower(data);
            namesToDelete.push_back(valName);
            if (v == klidLower) {
                changed = true;
            } else {
                entries.push_back({ _wtoi(valName), data });
            }
        }
    }

    if (changed) {
        for (const auto& nm : namesToDelete) {
            RegDeleteValueW(hKey, nm.c_str());
        }
        std::sort(entries.begin(), entries.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });
        int num = 1;
        for (const auto& e : entries) {
            wchar_t keyName[32] = {};
            swprintf(keyName, 32, L"%d", num++);
            WriteRegString(hKey, keyName, e.second);
        }
    }
    RegCloseKey(hKey);
}

static bool WriteBufferToDest(const void* data, DWORD size, const std::wstring& destPath,
                              bool& outNeedsReboot, std::wstring& outErr) {
    std::wstring tmpPath = GetTempDirPath() + L"\\azerty_tmp_" +
                           std::to_wstring(GetCurrentProcessId()) + L".dll";
    HANDLE hFile = CreateFileW(tmpPath.c_str(), GENERIC_WRITE, 0, nullptr,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
        outErr = L"Failed to create temp DLL: " + FormatWinError(GetLastError());
        return false;
    }
    DWORD written = 0;
    BOOL ok = WriteFile(hFile, data, size, &written, nullptr);
    DWORD writeErr = GetLastError();
    CloseHandle(hFile);
    if (!ok || written != size) {
        DeleteFileW(tmpPath.c_str());
        outErr = L"Failed writing temp DLL: " + FormatWinError(writeErr);
        return false;
    }

    if (CopyFileW(tmpPath.c_str(), destPath.c_str(), FALSE)) {
        DeleteFileW(tmpPath.c_str());
        return true;
    }

    DWORD copyErr = GetLastError();
    if (copyErr == ERROR_SHARING_VIOLATION || copyErr == ERROR_ACCESS_DENIED) {
        if (MoveFileExW(tmpPath.c_str(), destPath.c_str(),
                        MOVEFILE_DELAY_UNTIL_REBOOT | MOVEFILE_REPLACE_EXISTING)) {
            outNeedsReboot = true;
            return true;
        }
    }

    DeleteFileW(tmpPath.c_str());
    outErr = L"Failed installing " + destPath + L": " + FormatWinError(copyErr);
    return false;
}

static bool ExtractOrCopyDll(UINT resId, const wchar_t* subDir, const wchar_t* dllName,
                             const std::wstring& destPath, bool& outNeedsReboot, std::wstring& outErr) {
    HRSRC hRes = FindResourceW(nullptr, MAKEINTRESOURCEW(resId), RT_RCDATA);
    if (hRes) {
        HGLOBAL hMem = LoadResource(nullptr, hRes);
        DWORD sz = SizeofResource(nullptr, hRes);
        if (hMem && sz > 0) {
            const void* ptr = LockResource(hMem);
            if (ptr) {
                return WriteBufferToDest(ptr, sz, destPath, outNeedsReboot, outErr);
            }
        }
    }

    std::wstring diskPath = GetExeDir() + L"\\layouts\\" + subDir + L"\\" + dllName;
    if (GetFileAttributesW(diskPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
        if (CopyFileW(diskPath.c_str(), destPath.c_str(), FALSE)) {
            return true;
        }
        DWORD copyErr = GetLastError();
        if (copyErr == ERROR_SHARING_VIOLATION) {
            std::wstring tmpPath = GetTempDirPath() + L"\\" + dllName;
            if (CopyFileW(diskPath.c_str(), tmpPath.c_str(), FALSE) &&
                MoveFileExW(tmpPath.c_str(), destPath.c_str(),
                            MOVEFILE_DELAY_UNTIL_REBOOT | MOVEFILE_REPLACE_EXISTING)) {
                outNeedsReboot = true;
                return true;
            }
        }
        outErr = L"Failed copying " + diskPath + L" to " + destPath + L": " + FormatWinError(copyErr);
        return false;
    }

    outErr = std::wstring(L"Layout DLL resource not found for ") + dllName;
    return false;
}

static void DeleteDllSafe(const std::wstring& path, bool& outNeedsReboot) {
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    if (!DeleteFileW(path.c_str())) {
        DWORD err = GetLastError();
        if (err == ERROR_SHARING_VIOLATION || err == ERROR_ACCESS_DENIED) {
            MoveFileExW(path.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
            outNeedsReboot = true;
        }
    }
}

LayoutSpec GetLayoutSpec(Variant variant, bool degree, bool swapRightKey) {
    if (variant == Variant::FrenchPC) {
        if (degree && swapRightKey) {
            return { L"kbdazfrdp.dll", L"040c", L"AZERTY Digits (France)", IDR_DLL_FR_DEG_PLUS, IDR_WOW64_FR_DEG_PLUS };
        }
        if (degree) {
            return { L"kbdazfrd.dll", L"040c", L"AZERTY Digits (France)", IDR_DLL_FR_DEG, IDR_WOW64_FR_DEG };
        }
        if (swapRightKey) {
            return { L"kbdazfrp.dll", L"040c", L"AZERTY Digits (France)", IDR_DLL_FR_PLUS, IDR_WOW64_FR_PLUS };
        }
        return { L"kbdazfr.dll", L"040c", L"AZERTY Digits (France)", IDR_DLL_FR, IDR_WOW64_FR };
    }
    /* Belgian PC */
    if (degree && swapRightKey) {
        return { L"kbdazbedu.dll", L"080c", L"AZERTY Digits (Belgium)", IDR_DLL_BE_DEG_UND, IDR_WOW64_BE_DEG_UND };
    }
    if (degree) {
        return { L"kbdazbed.dll", L"080c", L"AZERTY Digits (Belgium)", IDR_DLL_BE_DEG, IDR_WOW64_BE_DEG };
    }
    if (swapRightKey) {
        return { L"kbdazbeu.dll", L"080c", L"AZERTY Digits (Belgium)", IDR_DLL_BE_UND, IDR_WOW64_BE_UND };
    }
    return { L"kbdazbe.dll", L"080c", L"AZERTY Digits (Belgium)", IDR_DLL_BE, IDR_WOW64_BE };
}

bool IsProcessElevated() {
    HANDLE hToken = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken))
        return false;
    TOKEN_ELEVATION elev = {};
    DWORD cb = sizeof(elev);
    bool elevated = false;
    if (GetTokenInformation(hToken, TokenElevation, &elev, sizeof(elev), &cb)) {
        elevated = (elev.TokenIsElevated != 0);
    }
    CloseHandle(hToken);
    return elevated;
}

InstallStatus QueryInstallStatus() {
    InstallStatus st;
    HKEY hLayouts = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, REG_KBD_LAYOUTS, 0,
                      KEY_ENUMERATE_SUB_KEYS | KEY_QUERY_VALUE | KEY_WOW64_64KEY,
                      &hLayouts) != ERROR_SUCCESS) {
        return st;
    }

    DWORD idx = 0;
    wchar_t subName[64];
    DWORD subLen;
    while (true) {
        subLen = 64;
        if (RegEnumKeyExW(hLayouts, idx++, subName, &subLen, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
            break;

        HKEY hSub = nullptr;
        if (RegOpenKeyExW(hLayouts, subName, 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &hSub) != ERROR_SUCCESS)
            continue;

        std::wstring provider = ReadRegString(hSub, REG_PROVIDER_VAL);
        std::wstring fileLower = ToLower(ReadRegString(hSub, L"Layout File"));

        if (provider == PROVIDER_TAG || IsKnownAzertyDll(fileLower)) {
            st.installed  = true;
            st.klid       = ToLower(subName);
            st.dllName    = fileLower;
            st.layoutText = ReadRegString(hSub, L"Layout Text");
            st.version    = ReadRegString(hSub, REG_VERSION_VAL);
            if (st.version.empty()) st.version = AZERTY_VERSION_WSTR;

            std::wstring varStr = ReadRegString(hSub, REG_VARIANT_VAL);
            if (varStr == L"BE" || fileLower.find(L"kbdazbe") == 0) {
                st.variant = Variant::BelgianPC;
            } else {
                st.variant = Variant::FrenchPC;
            }

            std::wstring degStr = ReadRegString(hSub, REG_DEGREE_VAL);
            std::wstring rkStr  = ReadRegString(hSub, REG_RIGHTKEY_VAL);
            if (rkStr.empty()) rkStr = ReadRegString(hSub, REG_UNDER_VAL);

            st.degree = (degStr == L"1") ||
                        (fileLower == L"kbdazfrd.dll" || fileLower == L"kbdazfrdp.dll" ||
                         fileLower == L"kbdazbed.dll" || fileLower == L"kbdazbedu.dll");
            st.swapRightKey = (rkStr == L"1") ||
                              (fileLower == L"kbdazfrp.dll" || fileLower == L"kbdazfrdp.dll" ||
                               fileLower == L"kbdazbeu.dll" || fileLower == L"kbdazbedu.dll");

            st.lockScreenEnabled = IsKlidInPreload(HKEY_USERS, L".DEFAULT\\Keyboard Layout\\Preload", st.klid);
            RegCloseKey(hSub);
            break;
        }
        RegCloseKey(hSub);
    }

    RegCloseKey(hLayouts);
    return st;
}

void ActivateLayoutInSession(const std::wstring& oldKlid,
                             const std::wstring& newKlid,
                             bool activateNew) {
    if (!oldKlid.empty() && oldKlid != newKlid && oldKlid.size() == 8) {
        std::wstring oldLang = oldKlid.substr(4, 4);
        std::wstring oldProf = oldLang + L":" + oldKlid;
        CallInstallLayoutOrTip(oldProf, ILOT_UNINSTALL);
        RemoveKlidFromPreload(HKEY_CURRENT_USER, L"Keyboard Layout\\Preload", oldKlid);
    }

    if (activateNew && !newKlid.empty() && newKlid.size() == 8) {
        std::wstring newLang = newKlid.substr(4, 4);
        std::wstring newProf = newLang + L":" + newKlid;
        CallInstallLayoutOrTip(newProf, 0);
        HKL hkl = LoadKeyboardLayoutW(newKlid.c_str(), KLF_SUBSTITUTE_OK | KLF_ACTIVATE);
        if (hkl) {
            ActivateKeyboardLayout(hkl, KLF_SETFORPROCESS);
        }
    }
}

bool InstallLayout(const InstallOptions& opts, std::wstring& outMessage, bool& outNeedsReboot) {
    outNeedsReboot = false;
    if (!IsProcessElevated()) {
        outMessage = L"Administrator privileges are required to install Windows keyboard layouts.";
        return false;
    }

    LayoutSpec spec = GetLayoutSpec(opts.variant, opts.degree, opts.swapRightKey);
    std::wstring targetDllLower = ToLower(spec.dllName);
    DWORD baseLang = 0;
    ParseHexU32(spec.baseLangHex, baseLang);

    HKEY hLayouts = nullptr;
    LONG rc = RegOpenKeyExW(HKEY_LOCAL_MACHINE, REG_KBD_LAYOUTS, 0,
                            KEY_ENUMERATE_SUB_KEYS | KEY_QUERY_VALUE | KEY_CREATE_SUB_KEY | DELETE | KEY_WOW64_64KEY,
                            &hLayouts);
    if (rc != ERROR_SUCCESS) {
        outMessage = L"Failed to open Keyboard Layouts registry key: " + FormatWinError(rc);
        return false;
    }

    std::set<DWORD> usedKlidsForLang;
    std::set<DWORD> usedLayoutIds;
    DWORD maxLayoutId = 0x00BF;

    DWORD reuseKlid = 0;
    DWORD reuseLayoutId = 0;

    struct OldEntry {
        std::wstring klidHex;
        DWORD        klidVal;
        std::wstring dllLower;
    };
    std::vector<OldEntry> oldEntriesToReplace;

    DWORD idx = 0;
    wchar_t subName[64];
    DWORD subLen;
    while (true) {
        subLen = 64;
        if (RegEnumKeyExW(hLayouts, idx++, subName, &subLen, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
            break;

        DWORD klidVal = 0;
        ParseHexU32(subName, klidVal);

        HKEY hSub = nullptr;
        if (RegOpenKeyExW(hLayouts, subName, 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &hSub) != ERROR_SUCCESS)
            continue;

        std::wstring lidStr = ReadRegString(hSub, L"Layout Id");
        DWORD lidVal = 0;
        if (ParseHexU32(lidStr, lidVal) && lidVal != 0) {
            usedLayoutIds.insert(lidVal);
            if (lidVal > maxLayoutId && lidVal < 0xFFFE) maxLayoutId = lidVal;
        }

        std::wstring provider = ReadRegString(hSub, REG_PROVIDER_VAL);
        std::wstring fileLower = ToLower(ReadRegString(hSub, L"Layout File"));
        bool isOurs = (provider == PROVIDER_TAG || IsKnownAzertyDll(fileLower));

        if ((klidVal & 0xFFFF) == baseLang) {
            usedKlidsForLang.insert(klidVal);
            /*
             * CRITICAL: Windows win32k.sys caches KLID -> DLL in memory for the current session.
             * Only reuse an existing KLID if the exact same DLL filename is being re-installed.
             * Whenever the user changes options (e.g. toggling degree or +/= or _/-), unregister
             * the old KLID and allocate a brand-new KLID so Windows loads the new DLL immediately!
             */
            if (isOurs) {
                if (fileLower == targetDllLower && reuseKlid == 0) {
                    reuseKlid = klidVal;
                    reuseLayoutId = lidVal;
                } else {
                    oldEntriesToReplace.push_back({ ToLower(subName), klidVal, fileLower });
                }
            }
        } else if (isOurs) {
            oldEntriesToReplace.push_back({ ToLower(subName), klidVal, fileLower });
        }

        RegCloseKey(hSub);
    }

    /* Unregister & clean up any old AZERTY-Digits entries whose DLL or variant changed */
    std::wstring sys32Dir = GetSystem32Dir();
    std::wstring wowDir   = GetSysWow64Dir();
    for (const auto& old : oldEntriesToReplace) {
        std::wstring oldLang = old.klidHex.size() == 8 ? old.klidHex.substr(4, 4) : L"040c";
        std::wstring prof = oldLang + L":" + old.klidHex;
        CallInstallLayoutOrTip(prof, ILOT_UNINSTALL);
        CallInstallLayoutOrTip(prof, ILOT_UNINSTALL | ILOT_DEFUSER4);
        RemoveKlidFromPreload(HKEY_USERS, L".DEFAULT\\Keyboard Layout\\Preload", old.klidHex);
        RemoveKlidFromPreload(HKEY_CURRENT_USER, L"Keyboard Layout\\Preload", old.klidHex);
        RegDeleteKeyExW(hLayouts, old.klidHex.c_str(), KEY_WOW64_64KEY, 0);

        /* Keep old.klidVal in usedKlidsForLang so we do NOT immediately reuse a cached KLID */
        if ((old.klidVal & 0xFFFF) == baseLang) {
            usedKlidsForLang.insert(old.klidVal);
        }
        if (!old.dllLower.empty() && old.dllLower != targetDllLower) {
            bool ignoredReboot = false;
            DeleteDllSafe(sys32Dir + L"\\" + old.dllLower, ignoredReboot);
            if (!wowDir.empty()) DeleteDllSafe(wowDir + L"\\" + old.dllLower, ignoredReboot);
        }
    }

    /* Allocate KLID (a000<lang> .. afff<lang>), skipping any in-use or just-replaced KLID */
    DWORD finalKlid = reuseKlid;
    if (finalKlid == 0) {
        for (DWORD prefix = 0xA0000000; prefix < 0xB0000000; prefix += 0x00010000) {
            DWORD candidate = prefix | baseLang;
            if (usedKlidsForLang.find(candidate) == usedKlidsForLang.end()) {
                finalKlid = candidate;
                break;
            }
        }
    }
    if (finalKlid == 0) {
        RegCloseKey(hLayouts);
        outMessage = L"Could not allocate an unused KLID in the registry.";
        return false;
    }

    /* Allocate unique 4-digit Layout Id */
    DWORD finalLayoutId = reuseLayoutId;
    if (finalLayoutId == 0) {
        DWORD cand = maxLayoutId + 1;
        while (cand == 0 || usedLayoutIds.find(cand) != usedLayoutIds.end()) {
            cand = (cand + 1) & 0xFFFF;
        }
        finalLayoutId = cand;
    }

    /* Copy native DLL to System32 */
    std::wstring sys32Dest = sys32Dir + L"\\" + targetDllLower;
#if defined(_M_ARM64) || defined(__aarch64__)
    const wchar_t* nativeArchSubdir = L"arm64";
#elif defined(_WIN64)
    const wchar_t* nativeArchSubdir = L"x64";
#else
    const wchar_t* nativeArchSubdir = L"x86";
#endif

    if (!ExtractOrCopyDll(spec.nativeResId, nativeArchSubdir, targetDllLower.c_str(),
                          sys32Dest, outNeedsReboot, outMessage)) {
        RegCloseKey(hLayouts);
        return false;
    }

    /* On 64-bit x64 Windows, also install WOW64 32-bit DLL to SysWOW64 for 32-bit apps */
    if (!wowDir.empty()) {
        std::wstring wowDest = wowDir + L"\\" + targetDllLower;
        std::wstring wowErr;
        bool wowOk = ExtractOrCopyDll(spec.wow64ResId, L"wow64", targetDllLower.c_str(),
                                      wowDest, outNeedsReboot, wowErr);
#if defined(_M_AMD64) || defined(__x86_64__)
        if (!wowOk) {
            RegCloseKey(hLayouts);
            outMessage = wowErr;
            return false;
        }
#else
        (void)wowOk;
#endif
    }

    /* Register KLID in HKLM\SYSTEM\CurrentControlSet\Control\Keyboard Layouts\<KLID> */
    std::wstring klidHex = FormatHex(finalKlid, 8);
    std::wstring lidHex  = FormatHex(finalLayoutId, 4);

    HKEY hSub = nullptr;
    rc = RegCreateKeyExW(hLayouts, klidHex.c_str(), 0, nullptr, 0,
                         KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &hSub, nullptr);
    RegCloseKey(hLayouts);
    if (rc != ERROR_SUCCESS) {
        outMessage = L"Failed to create KLID registry key: " + FormatWinError(rc);
        return false;
    }

    std::wstring displayName = L"@%SystemRoot%\\system32\\" + targetDllLower + L",-1000";
    bool regOk = true;
    regOk &= WriteRegString(hSub, L"Layout File", targetDllLower);
    regOk &= WriteRegString(hSub, L"Layout Text", spec.layoutText);
    regOk &= WriteRegString(hSub, L"Layout Display Name", displayName, REG_EXPAND_SZ);
    regOk &= WriteRegString(hSub, L"Layout Id", lidHex);
    regOk &= WriteRegString(hSub, REG_PROVIDER_VAL, PROVIDER_TAG);
    regOk &= WriteRegString(hSub, REG_VERSION_VAL, AZERTY_VERSION_WSTR);
    regOk &= WriteRegString(hSub, REG_VARIANT_VAL, opts.variant == Variant::BelgianPC ? L"BE" : L"FR");
    regOk &= WriteRegString(hSub, REG_DEGREE_VAL, opts.degree ? L"1" : L"0");
    regOk &= WriteRegString(hSub, REG_RIGHTKEY_VAL, opts.swapRightKey ? L"1" : L"0");
    regOk &= WriteRegString(hSub, REG_UNDER_VAL, opts.swapRightKey ? L"1" : L"0");
    RegCloseKey(hSub);

    if (!regOk) {
        outMessage = L"Failed to write keyboard layout registry values.";
        return false;
    }

    /* Activate for current user */
    std::wstring profileSpec = std::wstring(spec.baseLangHex) + L":" + klidHex;
    if (opts.activateNow) {
        CallInstallLayoutOrTip(profileSpec, 0);
        HKL hkl = LoadKeyboardLayoutW(klidHex.c_str(), KLF_SUBSTITUTE_OK | KLF_ACTIVATE);
        if (hkl) ActivateKeyboardLayout(hkl, KLF_SETFORPROCESS);
    }

    /* Configure Welcome screen & Lock screen (.DEFAULT profile) */
    if (opts.lockScreen) {
        CallInstallLayoutOrTip(profileSpec, ILOT_DEFUSER4);
        AddKlidToPreload(HKEY_USERS, L".DEFAULT\\Keyboard Layout\\Preload", klidHex);
    } else {
        CallInstallLayoutOrTip(profileSpec, ILOT_UNINSTALL | ILOT_DEFUSER4);
        RemoveKlidFromPreload(HKEY_USERS, L".DEFAULT\\Keyboard Layout\\Preload", klidHex);
    }

    outMessage = L"Installed " + std::wstring(spec.layoutText) + L" (KLID " + klidHex + L")";
    return true;
}

bool UninstallLayouts(std::wstring& outMessage, bool& outNeedsReboot) {
    outNeedsReboot = false;
    if (!IsProcessElevated()) {
        outMessage = L"Administrator privileges are required to uninstall Windows keyboard layouts.";
        return false;
    }

    HKEY hLayouts = nullptr;
    LONG rc = RegOpenKeyExW(HKEY_LOCAL_MACHINE, REG_KBD_LAYOUTS, 0,
                            KEY_ENUMERATE_SUB_KEYS | KEY_QUERY_VALUE | DELETE | KEY_WOW64_64KEY,
                            &hLayouts);
    if (rc != ERROR_SUCCESS) {
        outMessage = L"Failed to open Keyboard Layouts registry key: " + FormatWinError(rc);
        return false;
    }

    std::vector<std::pair<std::wstring, std::wstring>> found;
    DWORD idx = 0;
    wchar_t subName[64];
    DWORD subLen;
    while (true) {
        subLen = 64;
        if (RegEnumKeyExW(hLayouts, idx++, subName, &subLen, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
            break;

        HKEY hSub = nullptr;
        if (RegOpenKeyExW(hLayouts, subName, 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &hSub) != ERROR_SUCCESS)
            continue;

        std::wstring provider = ReadRegString(hSub, REG_PROVIDER_VAL);
        std::wstring fileLower = ToLower(ReadRegString(hSub, L"Layout File"));
        RegCloseKey(hSub);

        if (provider == PROVIDER_TAG || IsKnownAzertyDll(fileLower)) {
            found.push_back({ ToLower(subName), fileLower });
        }
    }

    std::wstring sys32Dir = GetSystem32Dir();
    std::wstring wowDir   = GetSysWow64Dir();

    for (const auto& item : found) {
        std::wstring lang = item.first.size() == 8 ? item.first.substr(4, 4) : L"040c";
        std::wstring prof = lang + L":" + item.first;
        CallInstallLayoutOrTip(prof, ILOT_UNINSTALL);
        CallInstallLayoutOrTip(prof, ILOT_UNINSTALL | ILOT_DEFUSER4);
        RemoveKlidFromPreload(HKEY_USERS, L".DEFAULT\\Keyboard Layout\\Preload", item.first);
        RemoveKlidFromPreload(HKEY_CURRENT_USER, L"Keyboard Layout\\Preload", item.first);
        RegDeleteKeyExW(hLayouts, item.first.c_str(), KEY_WOW64_64KEY, 0);

        if (!item.second.empty()) {
            DeleteDllSafe(sys32Dir + L"\\" + item.second, outNeedsReboot);
            if (!wowDir.empty()) DeleteDllSafe(wowDir + L"\\" + item.second, outNeedsReboot);
        }
    }

    RegCloseKey(hLayouts);

    const wchar_t* allDlls[] = {
        L"kbdazfr.dll", L"kbdazfrd.dll", L"kbdazfrp.dll", L"kbdazfrdp.dll",
        L"kbdazbe.dll", L"kbdazbed.dll", L"kbdazbeu.dll", L"kbdazbedu.dll"
    };
    for (const wchar_t* d : allDlls) {
        DeleteDllSafe(sys32Dir + L"\\" + d, outNeedsReboot);
        if (!wowDir.empty()) DeleteDllSafe(wowDir + L"\\" + d, outNeedsReboot);
    }

    outMessage = found.empty() ? L"No installed layout found." : L"Uninstalled AZERTY Digits.";
    return true;
}

static bool ParseSemVer(const std::string& s, int& maj, int& min, int& pat) {
    size_t start = (!s.empty() && (s[0] == 'v' || s[0] == 'V')) ? 1 : 0;
    maj = min = pat = 0;
    return sscanf(s.c_str() + start, "%d.%d.%d", &maj, &min, &pat) >= 2;
}

static std::string ExtractJsonString(const std::string& json, const char* key) {
    std::string pattern = std::string("\"") + key + "\"";
    size_t pos = json.find(pattern);
    if (pos == std::string::npos) return "";
    pos = json.find(':', pos + pattern.size());
    if (pos == std::string::npos) return "";
    pos = json.find('"', pos + 1);
    if (pos == std::string::npos) return "";
    size_t end = json.find('"', pos + 1);
    if (end == std::string::npos) return "";
    return json.substr(pos + 1, end - pos - 1);
}

static std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return L"";
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

bool CheckForUpdates(std::wstring& outLatestTag, std::wstring& outHtmlUrl,
                     bool& outIsNewer, std::wstring& outError) {
    outIsNewer = false;
    HINTERNET hSession = WinHttpOpen(L"AZERTY-Digits-Windows/1.3.0",
                                     WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                     WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) {
        outError = L"WinHttpOpen failed";
        return false;
    }

    HINTERNET hConnect = WinHttpConnect(hSession, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) {
        WinHttpCloseHandle(hSession);
        outError = L"WinHttpConnect failed";
        return false;
    }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET",
                                            L"/repos/kceryrk/AZERTY-Digits/releases/latest",
                                            nullptr, WINHTTP_NO_REFERER,
                                            WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        outError = L"WinHttpOpenRequest failed";
        return false;
    }

    BOOL ok = WinHttpSendRequest(hRequest,
                                 L"Accept: application/vnd.github+json\r\n", static_cast<DWORD>(-1),
                                 WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    if (ok) ok = WinHttpReceiveResponse(hRequest, nullptr);

    std::string body;
    if (ok) {
        DWORD status = 0;
        DWORD statusSz = sizeof(status);
        WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSz, WINHTTP_NO_HEADER_INDEX);
        if (status != 200) {
            ok = FALSE;
            outError = L"GitHub API returned HTTP " + std::to_wstring(status);
        } else {
            DWORD avail = 0;
            while (WinHttpQueryDataAvailable(hRequest, &avail) && avail > 0) {
                std::string chunk(avail, '\0');
                DWORD read = 0;
                if (WinHttpReadData(hRequest, &chunk[0], avail, &read) && read > 0) {
                    body.append(chunk.data(), read);
                    if (body.size() > 256 * 1024) break;
                } else {
                    break;
                }
            }
        }
    } else {
        outError = FormatWinError(GetLastError());
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    if (!ok || body.empty()) return false;

    std::string tag = ExtractJsonString(body, "tag_name");
    std::string url = ExtractJsonString(body, "html_url");
    if (tag.empty()) {
        outError = L"Invalid release response from GitHub.";
        return false;
    }
    if (url.empty()) url = "https://github.com/kceryrk/AZERTY-Digits/releases/latest";

    outLatestTag = Utf8ToWide(tag);
    outHtmlUrl   = Utf8ToWide(url);

    int rMaj = 0, rMin = 0, rPat = 0;
    if (ParseSemVer(tag, rMaj, rMin, rPat)) {
        if (rMaj > AZERTY_VERSION_MAJOR ||
            (rMaj == AZERTY_VERSION_MAJOR && rMin > AZERTY_VERSION_MINOR) ||
            (rMaj == AZERTY_VERSION_MAJOR && rMin == AZERTY_VERSION_MINOR && rPat > AZERTY_VERSION_PATCH)) {
            outIsNewer = true;
        }
    }
    return true;
}

void OpenKeyboardSettings() {
    ShellExecuteW(nullptr, L"open", L"ms-settings:regionlanguage", nullptr, nullptr, SW_SHOWNORMAL);
}

void OpenUrl(const wchar_t* url) {
    ShellExecuteW(nullptr, L"open", url, nullptr, nullptr, SW_SHOWNORMAL);
}

} /* namespace AzertyWin */
