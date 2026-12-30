#!/bin/bash
# Builds one signed badge helper per design into <output-dir>/<design>/AZERTY Digits Badge.app.
# The installer copies the chosen one as is: editing it afterwards would break its signature.
# Set CODESIGN_IDENTITY to a Developer ID to sign for distribution (default: ad hoc).
set -euo pipefail

OUT="$(mkdir -p "$1" && cd "$1" && pwd)"
VERSION="$2"
cd "$(dirname "$0")"
IDENTITY="${CODESIGN_IDENTITY:--}"
SIGN=(codesign --force --sign "$IDENTITY")
[ "$IDENTITY" = "-" ] || SIGN+=(--options runtime --timestamp)

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
swift render-badges.swift "$TMP/art"

BASE="$TMP/AZERTY Digits Badge.app"
mkdir -p "$BASE/Contents/MacOS" "$BASE/Contents/Resources"
bash ../swiftc-universal.sh "$BASE/Contents/MacOS/AZERTY-Digits-Badge" main.swift
sed "s/__VERSION__/$VERSION/g" Info.plist > "$BASE/Contents/Info.plist"
for lang in en fr; do
    mkdir "$BASE/Contents/Resources/$lang.lproj"
    echo '"com.kceryrk.inputmethod.AZERTYDigits.Badge" = "AZERTY Digits (badge)";' \
        > "$BASE/Contents/Resources/$lang.lproj/InfoPlist.strings"
done

for art in "$TMP/art/"*.pdf; do
    name="$(basename "$art" .pdf)"
    app="$OUT/$name/$(basename "$BASE")"
    mkdir -p "$OUT/$name"
    cp -R "$BASE" "$app"
    cp "$art" "$app/Contents/Resources/Badge.pdf"
    "${SIGN[@]}" "$app" 2>/dev/null
done
echo "Built $(ls "$OUT" | wc -l | tr -d ' ') badge helpers"
