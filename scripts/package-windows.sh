#!/bin/bash
# Out of build/windows/ForestCity.exe, with every library it needs: Forest-City-Setup.exe for people, Forest-City-Windows.zip for the updater and for who wants no setup.
# Fedora with mingw64-*, see windows/Makefile, and mingw32-nsis (NSIS, zlib licence: free for any use).
set -e
S=/usr/x86_64-w64-mingw32/sys-root/mingw/bin
D=build/pack/Forest-City-Windows
rm -rf "$D"; mkdir -p "$D/linux"
bash scripts/symbols.sh windows build/windows/ForestCity.exe
cp build/windows/ForestCity.exe "$D/ForestCity.exe"; x86_64-w64-mingw32-strip "$D/ForestCity.exe"
cp $S/libssl-3-x64.dll $S/libcrypto-3-x64.dll "$D/"
[ -e build/radio/windows/radio.exe ] || bash scripts/build-radio.sh windows
cp build/radio/windows/radio.exe "$D/"
bash scripts/radio-licence.sh windows > "$D/RADIO LICENCE.txt"
bash scripts/build-openxr.sh windows "$D"  # for a VR headset
again=1
while [ "$again" ]; do  # what the libraries need themselves
  again=
  for n in $(x86_64-w64-mingw32-objdump -p "$D"/*.dll "$D"/*.exe | sed -n 's/.*DLL Name: //p' | sort -u); do
    [ -e "$D/$n" ] || [ ! -e "$S/$n" ] || { cp "$S/$n" "$D/"; again=1; }
  done
done
cp /etc/pki/tls/certs/ca-bundle.crt "$D/certs.pem"; chmod 644 "$D/certs.pem"
cp -r cities ads "$D/"; cp -r linux/fonts "$D/linux/"; cp LICENSE "$D/LICENSE.txt"; rm -f "$D/cities/people.rigs"
sed 's/$/\r/' scripts/read-me-windows.txt > "$D/READ ME FIRST.txt"
(cd build/pack && rm -f Forest-City-Windows.zip && zip -qr -9 Forest-City-Windows.zip Forest-City-Windows)
V=0.0; [[ "$GAME" =~ ^[0-9]{1,5}(\.[0-9]{1,5}){1,3}$ ]] && V=$GAME
F=$V; while [[ ! "$F" =~ ^([0-9]+\.){3}[0-9]+$ ]]; do F=$F.0; done
makensis -V2 -DVERSION="$V" -DFOUR="$F" -DFROM="$PWD/$D" -DOUT="$PWD/build/pack/Forest-City-Setup.exe" -DSIZE="$(du -sk "$D" | cut -f1)" windows/setup.nsi
ls -la build/pack
