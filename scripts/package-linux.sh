#!/bin/bash
# Forest-City-Linux.tar.gz. Build on an old system (Ubuntu 22.04), so that newer ones can run it.
set -e
D=build/pack/Forest-City-Linux
rm -rf "$D"; mkdir -p "$D/linux"
make -j4 CXX="${CXX:-g++}" O=build/pack-linux BIN=build/pack-linux/forest-city CXXFLAGS="-O2 -march=x86-64-v2 -mtune=generic -g1" LDFLAGS="-static-libstdc++ -static-libgcc" build/pack-linux/forest-city
bash scripts/symbols.sh linux build/pack-linux/forest-city
cp build/pack-linux/forest-city "$D/"; strip "$D/forest-city"
[ -e build/radio/linux/radio ] || bash scripts/build-radio.sh linux
cp build/radio/linux/radio "$D/"
bash scripts/radio-licence.sh linux > "$D/RADIO LICENCE.txt"
bash scripts/build-openxr.sh linux "$D"  # for a VR headset
cp -r cities ads "$D/"; cp -r linux/fonts "$D/linux/"; cp LICENSE "$D/LICENSE.txt"; rm -f "$D/cities/people.rigs"
cp scripts/read-me-linux.txt "$D/READ ME FIRST.txt"
tar -C build/pack -czf build/pack/Forest-City-Linux.tar.gz Forest-City-Linux
ls -la build/pack
