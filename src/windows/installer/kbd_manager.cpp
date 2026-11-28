#include "kbd_manager.h"
#include "resource.h"

#include <shellapi.h>
#include <winhttp.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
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
static constexpr const wchar_t* REG_LOCK_VAL     = L"AZERTY-Digits LockScreen";
static constexpr const wchar_t* PROVIDER_TAG     = L"AZERTY-Digits";

/* input.dll InstallLayoutOrTip & SetDefaultLayoutOrTip flags */
static constexpr DWORD ILOT_UNINSTALL               = 0x00000001;
static constexpr DWORD ILOT_DEFPROFILE              = 0x00000002;
static constexpr DWORD ILOT_DEFUSER4                = 0x00000004;
static constexpr DWORD ILOT_NOAPPLYTOCURRENTSESSION = 0x00000020;

static constexpr DWORD SDLOT_NOAPPLYTOCURRENTSESSION = 0x00000001;
static constexpr DWORD SDLOT_APPLYTOCURRENTTHREAD    = 0x00000002;

typedef BOOL(WINAPI* PFN_InstallLayoutOrTip)(LPCWSTR psz, DWORD dwFlags);
typedef BOOL(WINAPI* PFN_SetDefaultLayoutOrTip)(LPCWSTR psz, DWORD dwFlags);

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

static bool CallSetDefaultLayoutOrTip(const std::wstring& profileStr, DWORD flags) {
    HMODULE hInput = LoadLibraryW(L"input.dll");
    if (!hInput) return false;
    auto fn = reinterpret_cast<PFN_SetDefaultLayoutOrTip>(
        reinterpret_cast<void*>(GetProcAddress(hInput, "SetDefaultLayoutOrTip")));
    bool ok = false;
    if (fn) {
        ok = (fn(profileStr.c_str(), flags) != FALSE);
    }
    FreeLibrary(hInput);
    return ok;
}

static bool ReadKlidLayoutId(const std::wstring& klidHex, DWORD& outLayoutId) {
    outLayoutId = 0;
    std::wstring path = std::wstring(REG_KBD_LAYOUTS) + L"\\" + klidHex;
    HKEY hSub = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, path.c_str(), 0,
                      KEY_QUERY_VALUE | KEY_WOW64_64KEY, &hSub) != ERROR_SUCCESS) {
        return false;
    }
    std::wstring lidStr = ReadRegString(hSub, L"Layout Id");
    RegCloseKey(hSub);
    return ParseHexU32(lidStr, outLayoutId) && outLayoutId != 0;
}

static bool IsExpectedCustomHkl(HKL hkl, WORD expectedBaseLang, DWORD expectedLayoutId) {
    if (!hkl) return false;
    ULONG_PTR raw = reinterpret_cast<ULONG_PTR>(hkl);
    WORD lo = LOWORD(raw);
    WORD hi = HIWORD(raw);
    if (lo != expectedBaseLang) return false;
    if ((hi & 0xF000) != 0xF000) return false;
    if (expectedLayoutId != 0 &&
        hi != static_cast<WORD>(0xF000 | (expectedLayoutId & 0x0FFF))) {
        return false;
    }
    return true;
}

/*
 * Safely add and activate a custom KLID in the interactive desktop session.
 * Never activates or broadcasts an unverified HKL (e.g., Windows's 0x04090409 US QWERTY fallback)
 * and never calls legacy SPI_SETDEFAULTINPUTLANG which can clobber Windows 10/11 TSF state.
 */
static void SafeActivateKlidInCurrentSession(const std::wstring& klidHex) {
    if (klidHex.size() != 8) return;
    std::wstring langHex = klidHex.substr(4, 4);
    DWORD baseLangDw = 0;
    if (!ParseHexU32(langHex, baseLangDw)) return;
    WORD expectedLang = static_cast<WORD>(baseLangDw & 0xFFFF);

    DWORD expectedLayoutId = 0;
    ReadKlidLayoutId(klidHex, expectedLayoutId);

    /* If this exact custom layout is already active in our session, leave it undisturbed! */
    HKL currentHkl = GetKeyboardLayout(0);
    if (IsExpectedCustomHkl(currentHkl, expectedLang, expectedLayoutId)) {
        return;
    }

    std::wstring prof = langHex + L":" + klidHex;
    /* 1. Register in TSF enabled list and switch session default via official input.dll APIs */
    CallInstallLayoutOrTip(prof, 0);
    CallSetDefaultLayoutOrTip(prof, 0);

    /* 2. Load the exact KLID (WITHOUT KLF_SUBSTITUTE_OK) and strictly verify HKL before switching */
    HKL hkl = LoadKeyboardLayoutW(klidHex.c_str(), KLF_ACTIVATE);
    if (IsExpectedCustomHkl(hkl, expectedLang, expectedLayoutId)) {
        ActivateKeyboardLayout(hkl, KLF_SETFORPROCESS);
        PostMessageW(HWND_BROADCAST, WM_INPUTLANGCHANGEREQUEST, 0, reinterpret_cast<LPARAM>(hkl));
    }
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

static bool FileEqualsBuffer(const std::wstring& path, const void* data, DWORD size) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ,
                           FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER fileSize = {};
    bool match = false;
    if (GetFileSizeEx(h, &fileSize) && fileSize.QuadPart == static_cast<LONGLONG>(size)) {
        std::vector<BYTE> existing(size);
        DWORD read = 0;
        if (ReadFile(h, existing.data(), size, &read, nullptr) && read == size) {
            match = (memcmp(existing.data(), data, size) == 0);
        }
    }
    CloseHandle(h);
    return match;
}

static bool WriteBufferToDest(const void* data, DWORD size, const std::wstring& destPath,
                              bool& outNeedsReboot, std::wstring& outErr) {
    /* If the exact same DLL bytes are already installed, skip touching the locked file */
    if (FileEqualsBuffer(destPath, data, size)) {
        return true;
    }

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

            std::wstring lockStr = ReadRegString(hSub, REG_LOCK_VAL);
            st.lockScreenEnabled = (lockStr == L"1") ||
                                   IsKlidInPreload(HKEY_USERS, L".DEFAULT\\Keyboard Layout\\Preload", st.klid);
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
    /* IMPORTANT: Always add & activate the NEW layout BEFORE removing the OLD layout,
     * otherwise Windows falls back to the system default (often US QWERTY)! */
    bool activatedNew = false;
    if (activateNew && !newKlid.empty() && newKlid.size() == 8) {
        SafeActivateKlidInCurrentSession(newKlid);
        activatedNew = true;
    }

    if (!oldKlid.empty() && oldKlid != newKlid && oldKlid.size() == 8) {
        if (activatedNew) {
            Sleep(120);
        }
        std::wstring oldLang = oldKlid.substr(4, 4);
        std::wstring oldProf = oldLang + L":" + oldKlid;
        CallInstallLayoutOrTip(oldProf, ILOT_UNINSTALL);
        RemoveKlidFromPreload(HKEY_CURRENT_USER, L"Keyboard Layout\\Preload", oldKlid);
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
            /* Windows packs Layout Id into the low 12 bits of HKL HIWORD (0xFxxx), so keep < 0x0FFF */
            if (lidVal > maxLayoutId && lidVal < 0x0FFE) maxLayoutId = lidVal;
        }

        std::wstring provider = ReadRegString(hSub, REG_PROVIDER_VAL);
        std::wstring fileLower = ToLower(ReadRegString(hSub, L"Layout File"));
        bool isOurs = (provider == PROVIDER_TAG || IsKnownAzertyDll(fileLower));

        if ((klidVal & 0xFFFF) == baseLang) {
            usedKlidsForLang.insert(klidVal);
            /*
             * Windows win32k.sys caches KLID -> DLL in memory for the current session.
             * Only reuse an existing KLID if the exact same DLL filename is being re-installed.
             * Whenever the user changes options (degree, +/=, _/-), allocate a brand-new KLID
             * so Windows loads the new DLL immediately!
             */
            if (isOurs) {
                if (fileLower == targetDllLower && reuseKlid == 0) {
                    reuseKlid = klidVal;
                    reuseLayoutId = (lidVal >= 0x0001 && lidVal <= 0x0FFE) ? lidVal : 0;
                } else {
                    oldEntriesToReplace.push_back({ ToLower(subName), klidVal, fileLower });
                }
            }
        } else if (isOurs) {
            oldEntriesToReplace.push_back({ ToLower(subName), klidVal, fileLower });
        }

        RegCloseKey(hSub);
    }

    /* Allocate fresh KLID (skipping any existing or just-replaced KLIDs) */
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

    /* Allocate unique 12-bit Layout Id (0x00C0..0x0FFE) so HKL HIWORD = 0xFxxx is always valid */
    DWORD finalLayoutId = reuseLayoutId;
    if (finalLayoutId == 0) {
        DWORD start = (maxLayoutId >= 0x00BF && maxLayoutId < 0x0FFE) ? (maxLayoutId + 1) : 0x00C0;
        DWORD cand = start;
        for (DWORD tries = 0; tries < 0x0F40; ++tries) {
            if (cand >= 0x00C0 && cand <= 0x0FFE && usedLayoutIds.find(cand) == usedLayoutIds.end()) {
                finalLayoutId = cand;
                break;
            }
            cand = (cand >= 0x0FFE) ? 0x00C0 : (cand + 1);
        }
    }
    if (finalLayoutId == 0) {
        RegCloseKey(hLayouts);
        outMessage = L"Could not allocate an unused Layout Id in the registry.";
        return false;
    }

    std::wstring sys32Dir = GetSystem32Dir();
    std::wstring wowDir   = GetSysWow64Dir();

    /* Step 1: Copy NEW native DLL to System32 */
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

    /* Step 2: Copy NEW WOW64 32-bit DLL to SysWOW64 for 32-bit apps */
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

    /* Step 3: Register NEW KLID in HKLM BEFORE touching any old KLID */
    std::wstring klidHex = FormatHex(finalKlid, 8);
    std::wstring lidHex  = FormatHex(finalLayoutId, 4);

    HKEY hSub = nullptr;
    rc = RegCreateKeyExW(hLayouts, klidHex.c_str(), 0, nullptr, 0,
                         KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &hSub, nullptr);
    if (rc != ERROR_SUCCESS) {
        RegCloseKey(hLayouts);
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
    regOk &= WriteRegString(hSub, REG_LOCK_VAL, opts.lockScreen ? L"1" : L"0");
    RegCloseKey(hSub);

    if (!regOk) {
        RegCloseKey(hLayouts);
        outMessage = L"Failed to write keyboard layout registry values.";
        return false;
    }

    /* Step 4: Configure Lock Screen (.DEFAULT) without disturbing the live desktop session */
    std::wstring profileSpec = std::wstring(spec.baseLangHex) + L":" + klidHex;
    if (opts.lockScreen) {
        CallInstallLayoutOrTip(profileSpec, ILOT_DEFUSER4 | ILOT_NOAPPLYTOCURRENTSESSION);
        AddKlidToPreload(HKEY_USERS, L".DEFAULT\\Keyboard Layout\\Preload", klidHex);
    } else {
        CallInstallLayoutOrTip(profileSpec, ILOT_UNINSTALL | ILOT_DEFUSER4 | ILOT_NOAPPLYTOCURRENTSESSION);
        RemoveKlidFromPreload(HKEY_USERS, L".DEFAULT\\Keyboard Layout\\Preload", klidHex);
    }

    /*
     * Step 5: Activate NEW layout BEFORE removing superseded old KLIDs.
     * - When launched as hidden --elevated-install (--defer-session), never call LoadKeyboardLayoutW
     *   or broadcast WM_INPUTLANGCHANGEREQUEST without focus (Windows 10/11 ignores or falls back
     *   to US QWERTY). Only use TSF input.dll when rotating away from an old KLID, and let the
     *   focused interactive GUI perform full session activation immediately after we return.
     */
    if (!oldEntriesToReplace.empty()) {
        if (opts.activateNow) {
            CallInstallLayoutOrTip(profileSpec, 0);
            CallSetDefaultLayoutOrTip(profileSpec, 0);
            if (!opts.deferSessionSwitch) {
                SafeActivateKlidInCurrentSession(klidHex);
            }
            /* Give ctfmon.exe a brief moment to switch to the new profile before removing the old one */
            Sleep(150);
        }

        for (const auto& old : oldEntriesToReplace) {
            std::wstring oldLang = old.klidHex.size() == 8 ? old.klidHex.substr(4, 4) : L"040c";
            std::wstring prof = oldLang + L":" + old.klidHex;
            CallInstallLayoutOrTip(prof, ILOT_UNINSTALL);
            CallInstallLayoutOrTip(prof, ILOT_UNINSTALL | ILOT_DEFUSER4 | ILOT_NOAPPLYTOCURRENTSESSION);
            RemoveKlidFromPreload(HKEY_USERS, L".DEFAULT\\Keyboard Layout\\Preload", old.klidHex);
            RemoveKlidFromPreload(HKEY_CURRENT_USER, L"Keyboard Layout\\Preload", old.klidHex);
            RegDeleteKeyExW(hLayouts, old.klidHex.c_str(), KEY_WOW64_64KEY, 0);

            /* Try immediate cleanup of superseded DLL, but do NOT schedule reboot-delete on Update
             * (switching an option off and back on before reboot must never delete the active DLL!) */
            if (!old.dllLower.empty() && old.dllLower != targetDllLower) {
                DeleteFileW((sys32Dir + L"\\" + old.dllLower).c_str());
                if (!wowDir.empty()) DeleteFileW((wowDir + L"\\" + old.dllLower).c_str());
            }
        }
    } else if (!opts.deferSessionSwitch && opts.activateNow) {
        SafeActivateKlidInCurrentSession(klidHex);
    }

    RegCloseKey(hLayouts);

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
        CallInstallLayoutOrTip(prof, ILOT_UNINSTALL | ILOT_DEFUSER4 | ILOT_NOAPPLYTOCURRENTSESSION);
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

struct SemVer {
    int         maj = 0;
    int         min = 0;
    int         pat = 0;
    bool        isPre = false;
    std::string preName;
    int         preNum = 0;
};

static bool ParseSemVer(const std::string& raw, SemVer& out) {
    size_t i = (!raw.empty() && (raw[0] == 'v' || raw[0] == 'V')) ? 1 : 0;
    std::string s = raw.substr(i);
    size_t dash = s.find('-');
    std::string core = (dash == std::string::npos) ? s : s.substr(0, dash);
    out = SemVer();
    if (sscanf(core.c_str(), "%d.%d.%d", &out.maj, &out.min, &out.pat) < 2)
        return false;
    if (dash != std::string::npos && dash + 1 < s.size()) {
        out.isPre = true;
        std::string pre = s.substr(dash + 1);
        size_t dot = pre.rfind('.');
        if (dot != std::string::npos && dot + 1 < pre.size()) {
            out.preName = pre.substr(0, dot);
            out.preNum  = atoi(pre.substr(dot + 1).c_str());
        } else {
            out.preName = pre;
            out.preNum  = 0;
        }
    }
    return true;
}

/* Returns >0 if a > b, <0 if a < b, 0 if equal (SemVer 2.0: stable > prerelease) */
static int CompareSemVer(const SemVer& a, const SemVer& b) {
    if (a.maj != b.maj) return (a.maj > b.maj) ? 1 : -1;
    if (a.min != b.min) return (a.min > b.min) ? 1 : -1;
    if (a.pat != b.pat) return (a.pat > b.pat) ? 1 : -1;
    if (a.isPre != b.isPre) return a.isPre ? -1 : 1; /* stable > pre-release */
    if (!a.isPre) return 0;
    if (a.preName != b.preName) return (a.preName > b.preName) ? 1 : -1;
    if (a.preNum != b.preNum) return (a.preNum > b.preNum) ? 1 : -1;
    return 0;
}

static std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return L"";
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

/* Split a JSON array of objects into top-level "{ ... }" substrings */
static std::vector<std::string> SplitJsonTopLevelObjects(const std::string& json) {
    std::vector<std::string> objs;
    bool inStr = false;
    bool esc   = false;
    int  depth = 0;
    size_t start = std::string::npos;

    for (size_t i = 0; i < json.size(); ++i) {
        char c = json[i];
        if (inStr) {
            if (esc) { esc = false; }
            else if (c == '\\') { esc = true; }
            else if (c == '"') { inStr = false; }
            continue;
        }
        if (c == '"') { inStr = true; continue; }
        if (c == '{') {
            if (depth == 0) start = i;
            depth++;
        } else if (c == '}') {
            depth--;
            if (depth == 0 && start != std::string::npos) {
                objs.push_back(json.substr(start, i - start + 1));
                start = std::string::npos;
            }
        }
    }
    return objs;
}

static std::string ExtractJsonFieldString(const std::string& obj, const char* key) {
    std::string pat = std::string("\"") + key + "\"";
    bool inStr = false, esc = false;
    int depth = 0;
    for (size_t i = 0; i < obj.size(); ++i) {
        char c = obj[i];
        if (inStr) {
            if (esc) esc = false;
            else if (c == '\\') esc = true;
            else if (c == '"') inStr = false;
            continue;
        }
        if (c == '{' || c == '[') { depth++; continue; }
        if (c == '}' || c == ']') { depth--; continue; }
        if (c == '"') {
            if (depth == 1 && obj.compare(i, pat.size(), pat) == 0) {
                size_t p = obj.find(':', i + pat.size());
                if (p == std::string::npos) return "";
                p = obj.find('"', p + 1);
                if (p == std::string::npos) return "";
                size_t e = p + 1;
                while (e < obj.size() && obj[e] != '"') {
                    if (obj[e] == '\\' && e + 1 < obj.size()) e += 2;
                    else e++;
                }
                return obj.substr(p + 1, e - p - 1);
            }
            inStr = true;
        }
    }
    return "";
}

static bool ExtractJsonFieldBool(const std::string& obj, const char* key) {
    std::string pat = std::string("\"") + key + "\"";
    bool inStr = false, esc = false;
    int depth = 0;
    for (size_t i = 0; i < obj.size(); ++i) {
        char c = obj[i];
        if (inStr) {
            if (esc) esc = false;
            else if (c == '\\') esc = true;
            else if (c == '"') inStr = false;
            continue;
        }
        if (c == '{' || c == '[') { depth++; continue; }
        if (c == '}' || c == ']') { depth--; continue; }
        if (c == '"') {
            if (depth == 1 && obj.compare(i, pat.size(), pat) == 0) {
                size_t p = obj.find(':', i + pat.size());
                if (p == std::string::npos) return false;
                while (++p < obj.size() && (obj[p] == ' ' || obj[p] == '\t')) {}
                return obj.compare(p, 4, "true") == 0;
            }
            inStr = true;
        }
    }
    return false;
}

static std::string ExtractAssetDownloadUrl(const std::string& relObj, const char* assetName) {
    size_t assetsPos = relObj.find("\"assets\"");
    if (assetsPos == std::string::npos) return "";
    size_t arrStart = relObj.find('[', assetsPos);
    if (arrStart == std::string::npos) return "";
    auto assets = SplitJsonTopLevelObjects(relObj.substr(arrStart));
    for (const auto& a : assets) {
        std::string name = ExtractJsonFieldString(a, "name");
        if (name == assetName) {
            return ExtractJsonFieldString(a, "browser_download_url");
        }
    }
    return "";
}

static bool HttpGetToString(const std::wstring& fullUrl, std::string& outBody,
                            size_t maxBytes, std::wstring& outErr) {
    URL_COMPONENTSW uc = {};
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256] = {};
    wchar_t path[2048] = {};
    uc.lpszHostName     = host;
    uc.dwHostNameLength = 256;
    uc.lpszUrlPath      = path;
    uc.dwUrlPathLength  = 2048;

    if (!WinHttpCrackUrl(fullUrl.c_str(), 0, 0, &uc)) {
        outErr = L"Invalid URL";
        return false;
    }

    HINTERNET hSession = WinHttpOpen(L"AZERTY-Digits-Windows/" AZERTY_TAG_WSTR,
                                     WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                     WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) { outErr = L"WinHttpOpen failed"; return false; }

    HINTERNET hConnect = WinHttpConnect(hSession, host, uc.nPort, 0);
    if (!hConnect) { WinHttpCloseHandle(hSession); outErr = L"WinHttpConnect failed"; return false; }

    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET hReq = WinHttpOpenRequest(hConnect, L"GET", path, nullptr, WINHTTP_NO_REFERER,
                                        WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!hReq) {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        outErr = L"WinHttpOpenRequest failed";
        return false;
    }

    DWORD redir = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(hReq, WINHTTP_OPTION_REDIRECT_POLICY, &redir, sizeof(redir));

    BOOL ok = WinHttpSendRequest(hReq,
                                 L"Accept: application/vnd.github+json\r\n", static_cast<DWORD>(-1),
                                 WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    if (ok) ok = WinHttpReceiveResponse(hReq, nullptr);

    outBody.clear();
    if (ok) {
        DWORD status = 0;
        DWORD statusSz = sizeof(status);
        WinHttpQueryHeaders(hReq, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSz, WINHTTP_NO_HEADER_INDEX);
        if (status != 200) {
            ok = FALSE;
            outErr = L"HTTP " + std::to_wstring(status);
        } else {
            DWORD avail = 0;
            while (WinHttpQueryDataAvailable(hReq, &avail) && avail > 0) {
                std::string chunk(avail, '\0');
                DWORD read = 0;
                if (WinHttpReadData(hReq, &chunk[0], avail, &read) && read > 0) {
                    outBody.append(chunk.data(), read);
                    if (outBody.size() > maxBytes) {
                        ok = FALSE;
                        outErr = L"Response exceeded size limit";
                        break;
                    }
                } else {
                    break;
                }
            }
        }
    } else {
        outErr = FormatWinError(GetLastError());
    }

    WinHttpCloseHandle(hReq);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return ok && !outBody.empty();
}

bool CheckForUpdates(UpdateInfo& outInfo, std::wstring& outError) {
    outInfo = UpdateInfo();

    std::string body;
    if (!HttpGetToString(L"https://api.github.com/repos/kceryrk/AZERTY-Digits/releases?per_page=20",
                         body, 512 * 1024, outError)) {
        return false;
    }

    SemVer currentVer;
    ParseSemVer(AZERTY_TAG_STR, currentVer);
    const bool includePrereleases = currentVer.isPre;

#if defined(_M_ARM64) || defined(__aarch64__)
    const char* wantedAsset = "AZERTY-Digits-Installer-arm64.exe";
#else
    const char* wantedAsset = "AZERTY-Digits-Installer.exe";
#endif

    auto releases = SplitJsonTopLevelObjects(body);
    SemVer bestVer = currentVer;
    bool foundAny  = false;

    for (const auto& rel : releases) {
        if (ExtractJsonFieldBool(rel, "draft")) continue;
        bool isPre = ExtractJsonFieldBool(rel, "prerelease");
        if (isPre && !includePrereleases) continue;

        std::string tag = ExtractJsonFieldString(rel, "tag_name");
        SemVer rv;
        if (!ParseSemVer(tag, rv)) continue;

        /* Only consider releases that actually ship a Windows installer asset (or any stable release as fallback) */
        std::string assetUrl = ExtractAssetDownloadUrl(rel, wantedAsset);
        if (assetUrl.empty() && isPre) continue;

        if (!foundAny || CompareSemVer(rv, bestVer) > 0) {
            if (CompareSemVer(rv, currentVer) > 0) {
                bestVer = rv;
                foundAny = true;
                outInfo.latestTag        = Utf8ToWide(tag);
                outInfo.htmlUrl          = Utf8ToWide(ExtractJsonFieldString(rel, "html_url"));
                outInfo.assetDownloadUrl = Utf8ToWide(assetUrl);
                outInfo.isPrerelease     = isPre;
                outInfo.isNewer          = true;
            }
        }
    }

    if (outInfo.htmlUrl.empty()) {
        outInfo.htmlUrl = L"https://github.com/kceryrk/AZERTY-Digits/releases";
    }
    return true;
}

bool DownloadAndSelfUpdate(const std::wstring& downloadUrl, std::wstring& outError) {
    if (downloadUrl.empty()) {
        outError = L"No direct installer download URL available.";
        return false;
    }

    std::string exeBytes;
    if (!HttpGetToString(downloadUrl, exeBytes, 20 * 1024 * 1024, outError)) {
        return false;
    }
    if (exeBytes.size() < 32 * 1024 || exeBytes[0] != 'M' || exeBytes[1] != 'Z') {
        outError = L"Downloaded file is not a valid Windows executable.";
        return false;
    }

    wchar_t curExe[MAX_PATH] = {};
    if (GetModuleFileNameW(nullptr, curExe, MAX_PATH) == 0) {
        outError = L"Failed to get current executable path.";
        return false;
    }

    std::wstring tmpDir = GetTempDirPath();
    std::wstring newExe = tmpDir + L"\\AZERTY-Digits-Installer-new.exe";
    HANDLE hFile = CreateFileW(newExe.c_str(), GENERIC_WRITE, 0, nullptr,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
        outError = L"Failed to create temp installer file: " + FormatWinError(GetLastError());
        return false;
    }
    DWORD written = 0;
    BOOL ok = WriteFile(hFile, exeBytes.data(), static_cast<DWORD>(exeBytes.size()), &written, nullptr);
    CloseHandle(hFile);
    if (!ok || written != exeBytes.size()) {
        DeleteFileW(newExe.c_str());
        outError = L"Failed writing updated installer.";
        return false;
    }

    /* Write a tiny batch helper that waits for this process to exit, swaps the .exe, and relaunches */
    std::wstring batPath = tmpDir + L"\\azerty_self_update.cmd";
    DWORD pid = GetCurrentProcessId();
    std::wstring bat =
        L"@echo off\r\n"
        L":wait\r\n"
        L"tasklist /FI \"PID eq " + std::to_wstring(pid) + L"\" 2>NUL | find \"" + std::to_wstring(pid) + L"\" >NUL\r\n"
        L"if not errorlevel 1 (\r\n"
        L"  ping -n 2 127.0.0.1 >NUL\r\n"
        L"  goto wait\r\n"
        L")\r\n"
        L"move /Y \"" + newExe + L"\" \"" + std::wstring(curExe) + L"\" >NUL 2>&1\r\n"
        L"if errorlevel 1 (\r\n"
        L"  start \"\" \"" + newExe + L"\"\r\n"
        L") else (\r\n"
        L"  start \"\" \"" + std::wstring(curExe) + L"\"\r\n"
        L")\r\n"
        L"del \"%~f0\"\r\n";

    /* Write UTF-8/ANSI batch file */
    int mbLen = WideCharToMultiByte(CP_ACP, 0, bat.c_str(), static_cast<int>(bat.size()), nullptr, 0, nullptr, nullptr);
    std::string batAnsi(mbLen, '\0');
    WideCharToMultiByte(CP_ACP, 0, bat.c_str(), static_cast<int>(bat.size()), &batAnsi[0], mbLen, nullptr, nullptr);

    HANDLE hBat = CreateFileW(batPath.c_str(), GENERIC_WRITE, 0, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hBat == INVALID_HANDLE_VALUE) {
        /* Fallback: just launch the downloaded exe directly */
        ShellExecuteW(nullptr, L"open", newExe.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        return true;
    }
    WriteFile(hBat, batAnsi.data(), static_cast<DWORD>(batAnsi.size()), &written, nullptr);
    CloseHandle(hBat);

    std::wstring cmdArgs = L"/C \"" + batPath + L"\"";
    ShellExecuteW(nullptr, L"open", L"cmd.exe", cmdArgs.c_str(), nullptr, SW_HIDE);
    return true;
}

void OpenKeyboardSettings() {
    ShellExecuteW(nullptr, L"open", L"ms-settings:regionlanguage", nullptr, nullptr, SW_SHOWNORMAL);
}

void OpenUrl(const wchar_t* url) {
    ShellExecuteW(nullptr, L"open", url, nullptr, nullptr, SW_SHOWNORMAL);
}

} /* namespace AzertyWin */
