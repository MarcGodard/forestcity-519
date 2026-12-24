#!/bin/bash
# Forest-City-Windows.zip out of build/windows/ForestCity.exe, with every library it needs. Fedora with mingw64-*, see windows/Makefile.
set -e
S=/usr/x86_64-w64-mingw32/sys-root/mingw/bin
D=build/pack/Forest-City-Windows
rm -rf "$D"; mkdir -p "$D/linux"
cp build/windows/ForestCity.exe "$D/ForestCity.exe"; x86_64-w64-mingw32-strip "$D/ForestCity.exe"
cp $S/libssl-3-x64.dll $S/libcrypto-3-x64.dll "$D/"
again=1
while [ "$again" ]; do  # what the libraries need themselves
  again=
  for n in $(x86_64-w64-mingw32-objdump -p "$D"/*.dll "$D"/*.exe | sed -n 's/.*DLL Name: //p' | sort -u); do
    [ -e "$D/$n" ] || [ ! -e "$S/$n" ] || { cp "$S/$n" "$D/"; again=1; }
  done
done
cp /etc/pki/tls/certs/ca-bundle.crt "$D/certs.pem"; chmod 644 "$D/certs.pem"
cp -r cities ads "$D/"; cp -r linux/fonts "$D/linux/"; cp LICENSE "$D/LICENSE.txt"
sed 's/$/\r/' scripts/read-me-windows.txt > "$D/READ ME FIRST.txt"
(cd build/pack && rm -f Forest-City-Windows.zip && zip -qr -9 Forest-City-Windows.zip Forest-City-Windows)
ls -la build/pack
