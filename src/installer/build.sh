#!/bin/bash
# Builds "AZERTY Digits Installer.app" next to this script.
set -euo pipefail

cd "$(dirname "$0")"
ROOT="$(cd .. && pwd)"
APP="AZERTY Digits Installer.app"
APP_ICON="$ROOT/icons/green-terminal-7.png"

rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"

bash swiftc-universal.sh "$APP/Contents/MacOS/AZERTY-Digits-Installer" \
    Localization.swift BadgeHelper.swift InstallerViews.swift Toast.swift main.swift
cp Info.plist "$APP/Contents/Info.plist"
cp "$ROOT/AZERTY-Digits.keylayout" "$APP/Contents/Resources/"
cp Belgian.keylayout "$APP/Contents/Resources/"
cp French.keylayout "$APP/Contents/Resources/"
cp French-PC.keylayout "$APP/Contents/Resources/"
cp kluchrtoxml "$APP/Contents/Resources/"
chmod +x "$APP/Contents/Resources/kluchrtoxml"
swift render-menubar-icons.swift menubar
cp menubar/*.icns "$APP/Contents/Resources/"
bash badge/build-badges.sh "$APP/Contents/Resources/badges" \
    "$(/usr/libexec/PlistBuddy -c "Print CFBundleShortVersionString" Info.plist)"
swift make-app-icon.swift "$APP_ICON" "$APP/Contents/Resources/AppIcon.icns"

# Seal the whole bundle. With only the compiler's signature, macOS calls a downloaded copy damaged.
IDENTITY="${CODESIGN_IDENTITY:--}"
SIGN=(codesign --force --sign "$IDENTITY")
[ "$IDENTITY" = "-" ] || SIGN+=(--options runtime --timestamp)
"${SIGN[@]}" "$APP"

echo "Built $APP"
