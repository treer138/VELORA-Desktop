#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
app=build/VELORA.app
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
clang tests/test.c -O2 -ffp-contract=off -o build/test
(cd build && ./test)
cp src/macos/Info.plist "$app/Contents/"
plutil -lint "$app/Contents/Info.plist"
clang -fobjc-arc -fblocks -mmacosx-version-min=13.0 -O2 -ffp-contract=off src/macos/mac.m -framework Cocoa -framework AudioToolbox -framework CoreAudio -framework AVFoundation -o "$app/Contents/MacOS/VELORA"
cp -R LICENSE licenses THIRD_PARTY_NOTICES.md README*.md CHANGELOG.md CONTRIBUTING.md presets assets "$app/Contents/Resources/"
codesign --force --sign - "$app"
ditto -c -k --keepParent "$app" "build/VELORA-Desktop-1.0.0-beta.1-macos-$(uname -m).zip"
