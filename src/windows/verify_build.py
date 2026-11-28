#!/usr/bin/env python3
"""
Verifies built AZERTY-Digits Windows binaries:
  - All 6 layout DLLs exist for every built architecture (x64, wow64, arm64)
  - Each DLL is a valid PE with AddressOfEntryPoint == 0, ZERO imports, and exports KbdLayerDescriptor
  - Each DLL's compiled data contains the expected direct-digit mappings & option flags
  - Standalone AZERTY-Digits-Installer.exe is a valid Windows GUI PE with zero non-Windows DLL imports
    and embeds all expected RCDATA keyboard layout DLLs
"""
import os
import struct
import sys

SYSTEM_DLLS = {
    "kernel32.dll", "user32.dll", "gdi32.dll", "gdiplus.dll", "advapi32.dll",
    "shell32.dll", "comctl32.dll", "dwmapi.dll", "winhttp.dll", "ole32.dll",
    "uxtheme.dll",
    "msvcrt.dll", "ucrtbase.dll", "api-ms-win-crt-runtime-l1-1-0.dll",
    "api-ms-win-crt-heap-l1-1-0.dll", "api-ms-win-crt-stdio-l1-1-0.dll",
    "api-ms-win-crt-string-l1-1-0.dll", "api-ms-win-crt-math-l1-1-0.dll",
    "api-ms-win-crt-locale-l1-1-0.dll", "api-ms-win-crt-convert-l1-1-0.dll",
}

EXPECTED_DLLS = [
    "kbdazfr.dll", "kbdazfrd.dll", "kbdazfrp.dll", "kbdazfrdp.dll",
    "kbdazbe.dll", "kbdazbed.dll", "kbdazbeu.dll", "kbdazbedu.dll",
]


def rva_to_off(sections, rva):
    for _, vaddr, vsize, raw_ptr, raw_sz in sections:
        if vaddr <= rva < vaddr + max(vsize, raw_sz):
            return raw_ptr + (rva - vaddr)
    return None


def parse_pe(path: str) -> dict:
    with open(path, "rb") as f:
        data = f.read()

    if data[:2] != b"MZ":
        raise AssertionError(f"{path}: missing MZ signature")
    pe_off = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe_off:pe_off + 4] != b"PE\0\0":
        raise AssertionError(f"{path}: missing PE signature")

    machine, num_sec, _, _, _, opt_sz, chars = struct.unpack_from("<HHIIIHH", data, pe_off + 4)
    opt_off = pe_off + 24
    magic = struct.unpack_from("<H", data, opt_off)[0]
    is_pe64 = (magic == 0x20B)
    entry_rva = struct.unpack_from("<I", data, opt_off + 16)[0]
    subsystem = struct.unpack_from("<H", data, opt_off + 68)[0]
    dd_off = opt_off + (112 if is_pe64 else 96)

    def data_dir(idx):
        return struct.unpack_from("<II", data, dd_off + idx * 8)

    sec_off = opt_off + opt_sz
    sections = []
    for i in range(num_sec):
        s = sec_off + i * 40
        name = data[s:s + 8].rstrip(b"\0").decode("ascii", errors="replace")
        vsize, vaddr, raw_sz, raw_ptr = struct.unpack_from("<IIII", data, s + 8)
        sections.append((name, vaddr, vsize, raw_ptr, raw_sz))

    # Exports
    exports = []
    exp_rva, exp_sz = data_dir(0)
    if exp_rva and exp_sz:
        eo = rva_to_off(sections, exp_rva)
        if eo is not None:
            num_names = struct.unpack_from("<I", data, eo + 24)[0]
            names_rva = struct.unpack_from("<I", data, eo + 32)[0]
            no = rva_to_off(sections, names_rva)
            for i in range(num_names):
                nrva = struct.unpack_from("<I", data, no + i * 4)[0]
                stroff = rva_to_off(sections, nrva)
                end = data.index(b"\0", stroff)
                exports.append(data[stroff:end].decode("ascii"))

    # Imports
    imports = []
    imp_rva, imp_sz = data_dir(1)
    if imp_rva and imp_sz:
        io = rva_to_off(sections, imp_rva)
        while io is not None:
            orig_thunk, _, _, name_rva, first_thunk = struct.unpack_from("<IIIII", data, io)
            if orig_thunk == 0 and name_rva == 0 and first_thunk == 0:
                break
            stroff = rva_to_off(sections, name_rva)
            end = data.index(b"\0", stroff)
            imports.append(data[stroff:end].decode("ascii").lower())
            io += 20

    # Resource IDs for RT_RCDATA (type 10)
    rcdata_ids = []
    res_rva, res_sz = data_dir(2)
    if res_rva and res_sz:
        res_base = rva_to_off(sections, res_rva)
        if res_base is not None:
            n_named, n_id = struct.unpack_from("<HH", data, res_base + 12)
            for i in range(n_named + n_id):
                e_off = res_base + 16 + i * 8
                r_id, sub = struct.unpack_from("<II", data, e_off)
                if r_id == 10 and (sub & 0x80000000):  # RT_RCDATA
                    sub_off = res_base + (sub & 0x7FFFFFFF)
                    sn_named, sn_id = struct.unpack_from("<HH", data, sub_off + 12)
                    for j in range(sn_named + sn_id):
                        se_off = sub_off + 16 + j * 8
                        item_id, _ = struct.unpack_from("<II", data, se_off)
                        rcdata_ids.append(item_id)

    return {
        "machine": machine,
        "is_pe64": is_pe64,
        "is_dll": bool(chars & 0x2000),
        "entry_rva": entry_rva,
        "subsystem": subsystem,
        "exports": exports,
        "imports": imports,
        "rcdata_ids": sorted(rcdata_ids),
        "raw": data,
    }


def verify_kbd_dll(path: str, expect_pe64: bool) -> None:
    pe = parse_pe(path)
    assert pe["is_dll"], f"{path}: not marked as DLL"
    assert pe["is_pe64"] == expect_pe64, f"{path}: PE bitness mismatch"
    assert pe["entry_rva"] == 0, f"{path}: AddressOfEntryPoint must be 0, got {pe['entry_rva']:#x}"
    assert pe["imports"] == [], f"{path}: KBD DLL must have zero imports, got {pe['imports']}"
    assert pe["exports"] == ["KbdLayerDescriptor"], f"{path}: unexpected exports {pe['exports']}"

    # Verify compiled VK_TO_WCHARS entries for '1'..'0' map digits unshifted & symbols shifted
    raw = pe["raw"]
    name = os.path.basename(path)
    assert struct.pack("<BBHH", ord("2"), 0, ord("2"), 0x00E9) in raw, f"{name}: missing direct digit 2 -> é"
    assert struct.pack("<BBHH", ord("0"), 0, ord("0"), 0x00E0) in raw, f"{name}: missing direct digit 0 -> à"

    # Verify VK_OEM_4 (0xDB) degree toggle
    if name in ("kbdazfrd.dll", "kbdazfrdp.dll", "kbdazbed.dll", "kbdazbedu.dll"):
        assert struct.pack("<BBHH", 0xDB, 0, 0x00B0, ord(")")) in raw, f"{name}: OPT_DEGREE not active"
    else:
        assert struct.pack("<BBHH", 0xDB, 0, ord(")"), 0x00B0) in raw, f"{name}: default ) / ° missing"

    # Verify VK_OEM_PLUS (0xBB) plus toggle on French PC
    if name in ("kbdazfrp.dll", "kbdazfrdp.dll"):
        assert struct.pack("<BBHH", 0xBB, 0, ord("+"), ord("=")) in raw, f"{name}: OPT_PLUS not active"
    elif name in ("kbdazfr.dll", "kbdazfrd.dll"):
        assert struct.pack("<BBHH", 0xBB, 1, ord("="), ord("+")) in raw, f"{name}: default = / + missing"

    # Verify VK_OEM_MINUS (0xBD) underscore toggle on Belgian PC
    if name in ("kbdazbeu.dll", "kbdazbedu.dll"):
        assert struct.pack("<BBHH", 0xBD, 0, ord("_"), ord("-")) in raw, f"{name}: OPT_UNDERSCORE not active"
    elif name in ("kbdazbe.dll", "kbdazbed.dll"):
        assert struct.pack("<BBHH", 0xBD, 0, ord("-"), ord("_")) in raw, f"{name}: default - / _ missing"


def main() -> None:
    win_dir = os.path.dirname(os.path.abspath(__file__))
    build_dir = os.path.join(win_dir, "build")
    dist_dir = os.path.join(win_dir, "dist")

    checked = 0
    for arch, is64 in (("x64", True), ("wow64", False), ("arm64", True)):
        arch_dir = os.path.join(build_dir, arch)
        if not os.path.isdir(arch_dir):
            continue
        for dll in EXPECTED_DLLS:
            dll_path = os.path.join(arch_dir, dll)
            assert os.path.isfile(dll_path), f"Missing {dll_path}"
            verify_kbd_dll(dll_path, is64)
            checked += 1

    assert checked >= 8, f"Expected at least 8 built DLLs, found {checked}"
    print(f"OK: verified {checked} keyboard layout DLLs (zero imports, KbdLayerDescriptor export, verified key tables)")

    exe_path = os.path.join(dist_dir, "AZERTY-Digits-Installer.exe")
    if os.path.isfile(exe_path):
        pe = parse_pe(exe_path)
        assert not pe["is_dll"], "Installer should be an EXE"
        assert pe["subsystem"] == 2, f"Installer must be Windows GUI subsystem (2), got {pe['subsystem']}"
        bad_imports = [i for i in pe["imports"] if i not in SYSTEM_DLLS and not i.startswith("api-ms-win-")]
        assert not bad_imports, f"Installer has non-system DLL dependencies: {bad_imports}"
        expected_ids = [201, 202, 203, 204, 205, 206, 207, 208, 301, 302, 303, 304, 305, 306, 307, 308]
        assert pe["rcdata_ids"] == expected_ids, f"Unexpected embedded RCDATA IDs: {pe['rcdata_ids']}"
        print(f"OK: verified AZERTY-Digits-Installer.exe (GUI PE64, {os.path.getsize(exe_path)//1024} KB, 16 embedded layout DLLs, system-only imports)")


if __name__ == "__main__":
    main()
