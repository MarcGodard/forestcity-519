#!/bin/bash
# Forest-City.dmg for people and Forest-City-Mac.zip for the updater: one app for Intel and Apple chips, signed only for itself (Apple chips start nothing without that). On a Mac.
set -e
D=build/pack/Forest-City-Mac; A="$D/Forest City.app/Contents"
rm -rf "$D"; mkdir -p "$A/MacOS" "$A/Resources"
bash scripts/symbols.sh mac-arm64 "$1"; bash scripts/symbols.sh mac-x86_64 "$2"
lipo -create "$1" "$2" -output "$A/MacOS/forest-city"; strip -x "$A/MacOS/forest-city"
cp -R cities ads "$A/Resources/"; cp LICENSE "$A/Resources/"; cp vendor/opus/COPYING "$A/Resources/LICENSE-OPUS"
[ -f scripts/icon.png ] && { I=build/pack/icon.iconset; mkdir -p $I; for s in 16 32 128 256 512; do sips -z $s $s scripts/icon.png --out $I/icon_${s}x$s.png >/dev/null; sips -z $((s*2)) $((s*2)) scripts/icon.png --out $I/icon_${s}x${s}@2x.png >/dev/null; done; iconutil -c icns $I -o "$A/Resources/icon.icns"; rm -r $I; }
cat > "$A/Info.plist" <<P
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>forest-city</string>
<key>CFBundleIdentifier</key><string>ca.forestcity519.game</string>
<key>CFBundleName</key><string>Forest City</string>
<key>CFBundleDisplayName</key><string>Forest City</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>${GAME:-0.1}</string>
<key>CFBundleVersion</key><string>1</string>
<key>CFBundleIconFile</key><string>icon</string>
<key>LSMinimumSystemVersion</key><string>11.0</string>
<key>LSApplicationCategoryType</key><string>public.app-category.games</string>
<key>NSHighResolutionCapable</key><true/>
<key>NSMicrophoneUsageDescription</key><string>For speaking with other players, only once you turn voice on and only while you hold the key. Nothing is recorded.</string>
</dict></plist>
P
codesign --force --deep -s - "$D/Forest City.app"
codesign --verify --deep --strict "$D/Forest City.app"
cp scripts/read-me-mac.txt "$D/READ ME FIRST.txt"
(cd build/pack && rm -f Forest-City-Mac.zip && ditto -c -k --keepParent Forest-City-Mac Forest-City-Mac.zip)
# The disk image, with its window laid out
python3 -m venv build/dmg-tools
build/dmg-tools/bin/pip install -q --disable-pip-version-check --require-hashes --no-deps -r scripts/dmg-tools.txt
rm -f build/pack/Forest-City.dmg
build/dmg-tools/bin/dmgbuild -s scripts/dmg.py -D settings=scripts/dmg.py -D pack="$D" "Forest City" build/pack/Forest-City.dmg
ls -la build/pack
