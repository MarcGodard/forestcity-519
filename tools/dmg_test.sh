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
open "$V"; sleep 8; screencapture -x window.png
rm -rf "$APP"; cp -R "$V/Forest City.app" /Applications/; ok $? "copy to Applications"
codesign --verify --deep --strict "$APP"; ok $? "signature of the copy holds"
say "Gatekeeper: $(spctl -a -vv "$APP" 2>&1 | tr '\n' ' ')"
hdiutil detach -quiet "$V" || hdiutil detach -force "$V"; ok $? "ejects"
GRIDLOCK_SOFT=1 "$APP/Contents/MacOS/forest-city" > dmg-log.txt 2>&1 & p=$!
sleep 60; kill -0 $p; ok $? "still runs after a minute"; kill -9 $p
say "$(tail -5 dmg-log.txt | tr '\n%' ' .')"
rm -rf "$APP"
echo "::notice title=dmg::$said"
sips -Z 1000 -s format jpeg -s formatOptions 35 window.png --out window.jpg >/dev/null
python3 -c "
import re
b=open('window.jpg','rb').read(); o=b[:2]; i=2
while b[i+1]!=0xda:  # without its colour profile and other notes
    n=int.from_bytes(b[i+2:i+4],'big')+2
    if not 0xe1<=b[i+1]<=0xef: o+=b[i:i+n]
    i+=n
import base64; t=base64.b64encode(o+b[i:]).decode()
for k in range(0,len(t),3900): print('::notice title=pic%02d::%s'%(k//3900,t[k:k+3900]))"
exit $bad
