#!/bin/bash
# On a Mac, after scripts/package-mac.sh: opens the disk image, copies the game as a drag does, checks its signature, starts it. A copy in Applications is replaced.
set +e
D=build/pack/Forest-City.dmg; V="/Volumes/Forest City"; APP="/Applications/Forest City.app"; bad=0; said=
say() { said="$said$*%0A"; echo "$*"; }
ok() { if [ "$1" = 0 ]; then say "ok $2"; else say "WRONG $2"; bad=1; fi; }
say "$(ls -l build/pack | awk '/Forest-City[-.]/ {print $5, $9}' | tr '\n' ' ')"
hdiutil verify -quiet "$D"; ok $? "image is whole"
hdiutil attach -quiet "$D"; ok $? "opens"
[ -d "$V/Forest City.app" ] && [ "$(readlink "$V/Applications")" = /Applications ] && [ -f "$V/READ ME FIRST.txt" ] && [ -f "$V/.DS_Store" ]; ok $? "holds app, link, words and layout"
say "in it: $(ls -A "$V" | tr '\n' ' ')"
sleep 5; screencapture -x window.png; sips -Z 900 -s format jpeg -s formatOptions 45 window.png --out window.jpg >/dev/null
rm -rf "$APP"; cp -R "$V/Forest City.app" /Applications/; ok $? "copy to Applications"
codesign --verify --deep --strict "$APP"; ok $? "signature of the copy holds"
say "Gatekeeper: $(spctl -a -vv "$APP" 2>&1 | tr '\n' ' ')"
hdiutil detach -quiet "$V" || hdiutil detach -force "$V"; ok $? "ejects"
GRIDLOCK_SOFT=1 "$APP/Contents/MacOS/forest-city" > dmg-log.txt 2>&1 & p=$!
sleep 60; kill -0 $p; ok $? "still runs after a minute"; kill -9 $p
say "$(tail -5 dmg-log.txt | tr '\n%' ' .')"
rm -rf "$APP"
echo "::notice title=dmg::$said"
[ -f window.jpg ] && [ "$GITHUB_REF_NAME" != ship ] && echo "::notice title=window::$(base64 -i window.jpg | tr -d '\n')"
exit $bad
