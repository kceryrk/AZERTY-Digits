#!/bin/bash
# Compiles Swift sources into one program for Apple silicon and Intel: swiftc-universal.sh <output> <sources...>
# Without an explicit target, swiftc only supports the macOS version of the Mac that builds.
set -euo pipefail

MIN_MACOS=14.0   # keep in step with LSMinimumSystemVersion in both Info.plist files
OUT="$1"
shift
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
swiftc -O -target "arm64-apple-macosx$MIN_MACOS" "$@" -o "$TMP/arm64" &
ARM=$!
swiftc -O -target "x86_64-apple-macosx$MIN_MACOS" "$@" -o "$TMP/x86_64"
wait "$ARM"
lipo -create "$TMP/arm64" "$TMP/x86_64" -output "$OUT"
