#!/bin/sh
# Builds the headed Blood Engine shell and packages it as a macOS .app bundle
# using the BloodEngine.icns application icon.
set -eu
cd "$(dirname "$0")/.."

out="${1:-dist/Blood Engine.app}"
mkdir -p "$out/Contents/MacOS" "$out/Contents/Resources"
blood build ae.shell.main --release -o "$out/Contents/MacOS/ae-shell"
blood build ae.renderer.main --release -o "$out/Contents/MacOS/ae-renderer"
cp packaging/macos/Info.plist "$out/Contents/Info.plist"
cp packaging/macos/BloodEngine.icns "$out/Contents/Resources/BloodEngine.icns"
echo "built $out"
