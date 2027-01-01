#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
[[ $(uname -m) == arm64 ]] || { echo "Use an Apple Silicon build host"; exit 1; }
app=build/VELORA.app
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
if ! command -v blood >/dev/null; then
  [[ -n "${GITHUB_ACTIONS:-}" ]] || { echo "Install Blood 0.0.30"; exit 1; }
  curl -fsSL https://github.com/anomalyco/blood/releases/download/v0.0.30/blood-0.0.30-macos-arm64.tar.gz -o build/tool.tar.gz
  echo "302e8fa1c7cdf15822870f8c4577eb7fd1f4796f06beedba6f545f2ac55007ed  build/tool.tar.gz" | shasum -a 256 -c -
  mkdir -p build/tool
  tar -xzf build/tool.tar.gz -C build/tool
  export PATH="$PWD/build/tool:$PATH"
fi
(cd core && blood check && blood test --engine vm && blood build core --release --opt 3 --emit staticlib --emit-header ../src/engine/core.h -o ../build/libcore.a)
clang tests/test.c build/libcore.a -O2 -ffp-contract=off -o build/test
(cd build && ./test)
cp src/macos/Info.plist "$app/Contents/"
plutil -lint "$app/Contents/Info.plist"
python3 scripts/math-object.py build/math.o
clang tests/cpu.c -DVELORA_ADAPTIVE -O2 -ffp-contract=off -o build/cpu-test
build/cpu-test
clang -DVELORA_ADAPTIVE -fobjc-arc -fblocks -mmacosx-version-min=15.0 -O2 -ffp-contract=off src/macos/mac.m build/math.o build/libcore.a -framework Cocoa -framework AudioToolbox -framework CoreAudio -framework AVFoundation -o "$app/Contents/MacOS/VELORA"
cp -R LICENSE licenses THIRD_PARTY_NOTICES.md README*.md CHANGELOG.md CONTRIBUTING.md presets assets "$app/Contents/Resources/"
codesign --force --sign - "$app"
codesign --verify --strict "$app"
"$app/Contents/MacOS/VELORA" --probe
ditto -c -k --norsrc --keepParent "$app" "build/VELORA-Desktop-1.0.0-beta.3-macos-$(uname -m).zip"
