#!/usr/bin/env bash
# Cross-compiles all AZERTY-Digits Windows keyboard layout DLLs (x64 + WOW64)
# and the standalone native Windows GUI Installer (.exe) on Linux/macOS via MinGW-w64.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/../.." && pwd)"
LAYOUTS_DIR="$SCRIPT_DIR/layouts"
INST_DIR="$SCRIPT_DIR/installer"
BUILD_DIR="$SCRIPT_DIR/build"
DIST_DIR="$SCRIPT_DIR/dist"

CC64="${CC64:-x86_64-w64-mingw32-gcc}"
CXX64="${CXX64:-x86_64-w64-mingw32-g++}"
WINDRES64="${WINDRES64:-x86_64-w64-mingw32-windres}"

CC32="${CC32:-i686-w64-mingw32-gcc}"
WINDRES32="${WINDRES32:-i686-w64-mingw32-windres}"

for tool in "$CC64" "$CXX64" "$WINDRES64" "$CC32" "$WINDRES32" python3; do
    command -v "$tool" >/dev/null 2>&1 || { echo "Error: missing required tool '$tool'" >&2; exit 1; }
done

rm -rf "$BUILD_DIR" "$DIST_DIR"
mkdir -p "$BUILD_DIR/x64" "$BUILD_DIR/wow64" "$BUILD_DIR/obj" "$DIST_DIR"

build_kbd() {
    local name="$1"
    local src="$2"
    local layout_id="$3"
    shift 3
    local extra_defs=("$@")

    local cflags=(-O2 -Wall -Wextra -fno-ident -fno-asynchronous-unwind-tables -shared -nostdlib
                  -Wl,--entry=0 -Wl,--nxcompat -Wl,--dynamicbase -Wl,--subsystem,windows -s)

    # 64-bit (System32)
    "$WINDRES64" -DLAYOUT_ID="$layout_id" "$LAYOUTS_DIR/kbd_res.rc" -O coff -o "$BUILD_DIR/obj/${name}_64.res.o"
    "$CC64" "${cflags[@]}" "${extra_defs[@]}" \
        "$LAYOUTS_DIR/$src" "$BUILD_DIR/obj/${name}_64.res.o" "$LAYOUTS_DIR/kbd.def" \
        -o "$BUILD_DIR/x64/${name}.dll"

    # 32-bit WOW64 (SysWOW64 — 64-bit pointer slots via BUILD_WOW6432)
    "$WINDRES32" -DLAYOUT_ID="$layout_id" "$LAYOUTS_DIR/kbd_res.rc" -O coff -o "$BUILD_DIR/obj/${name}_32.res.o"
    "$CC32" "${cflags[@]}" -DBUILD_WOW6432 "${extra_defs[@]}" \
        "$LAYOUTS_DIR/$src" "$BUILD_DIR/obj/${name}_32.res.o" "$LAYOUTS_DIR/kbd.def" \
        -o "$BUILD_DIR/wow64/${name}.dll"
}

echo "Building Windows keyboard layout DLLs (x64 + WOW64)..."
build_kbd kbdazfr   kbd_fr.c 1
build_kbd kbdazfrd  kbd_fr.c 2 -DOPT_DEGREE
build_kbd kbdazfrp  kbd_fr.c 7 -DOPT_PLUS
build_kbd kbdazfrdp kbd_fr.c 8 -DOPT_DEGREE -DOPT_PLUS
build_kbd kbdazbe   kbd_be.c 3
build_kbd kbdazbed  kbd_be.c 4 -DOPT_DEGREE
build_kbd kbdazbeu  kbd_be.c 5 -DOPT_UNDERSCORE
build_kbd kbdazbedu kbd_be.c 6 -DOPT_DEGREE -DOPT_UNDERSCORE

echo "Generating app.ico..."
python3 "$INST_DIR/make_icon.py" "$ROOT_DIR/src/icons/green-terminal-7.png" "$BUILD_DIR/obj/app.ico"
cp "$BUILD_DIR/obj/app.ico" "$INST_DIR/app.ico"

echo "Compiling Windows GUI Installer (x64, standalone with embedded DLLs)..."
"$WINDRES64" \
    -I"$INST_DIR" \
    -DEMBED_DLLS \
    -DEMBED_WOW64_DLLS \
    "$INST_DIR/installer.rc" -O coff -o "$BUILD_DIR/obj/installer.res.o"

RAW_TAG="${GITHUB_REF_NAME:-$(git -C "$ROOT_DIR" describe --tags --exact-match 2>/dev/null || true)}"
CLEAN_TAG="1.3.0"
if [[ "$RAW_TAG" == v* ]]; then
    CLEAN_TAG="${RAW_TAG#v}"
fi
printf '#define AZERTY_TAG_STR "%s"\n' "$CLEAN_TAG" > "$BUILD_DIR/obj/version_tag.h"

"$CXX64" -O2 -std=c++17 -Wall -Wextra -municode -DUNICODE -D_UNICODE -DWINVER=0x0A00 -D_WIN32_WINNT=0x0A00 \
    -I"$BUILD_DIR/obj" \
    -mwindows -static -static-libgcc -static-libstdc++ -s \
    "$INST_DIR/main.cpp" \
    "$INST_DIR/kbd_manager.cpp" \
    "$INST_DIR/keyboard_preview.cpp" \
    "$BUILD_DIR/obj/installer.res.o" \
    -lcomctl32 -lgdiplus -lgdi32 -luser32 -lshell32 -ladvapi32 -ldwmapi -lwinhttp -lole32 -luxtheme \
    -o "$DIST_DIR/AZERTY-Digits-Installer.exe"

rm -f "$INST_DIR/app.ico"

# Assemble portable distribution directory
PKG_DIR="$DIST_DIR/AZERTY-Digits-Windows-x64"
mkdir -p "$PKG_DIR/layouts/x64" "$PKG_DIR/layouts/wow64" "$PKG_DIR/klc"
cp "$DIST_DIR/AZERTY-Digits-Installer.exe" "$PKG_DIR/"
cp "$SCRIPT_DIR/install.ps1" "$PKG_DIR/"
cp "$BUILD_DIR/x64/"*.dll "$PKG_DIR/layouts/x64/"
cp "$BUILD_DIR/wow64/"*.dll "$PKG_DIR/layouts/wow64/"
cp "$LAYOUTS_DIR/"*.klc "$PKG_DIR/klc/"

echo "Done! Outputs in $DIST_DIR:"
ls -lh "$DIST_DIR/AZERTY-Digits-Installer.exe" "$PKG_DIR/layouts/x64/"
