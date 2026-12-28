#!/bin/bash
# Makes what tools/setup_test.py and tools/update_test.py need on Windows or in wine, after scripts/package-windows.sh: the two test programs, their libraries,
# two small setups 0.1 and 0.2 and the package an update loads, all in build/setup-test. Reuses the game objects from build/windows (Makefile).
set -e
O=build/setup-test; rm -rf $O; mkdir -p $O/dll $O/o
G="x86_64-w64-mingw32-g++ -std=c++17 -D_USE_MATH_DEFINES -w -O1 -march=x86-64-v2 -Iwindows/include $(mingw64-pkg-config --cflags zlib cairo cairo-ft freetype2)"
x86_64-w64-mingw32-windres -Iwindows windows/app.rc $O/o/app.o
REUSE_OBJ_DIR=build/windows EXTRA_LINK_OBJ="$O/o/app.o" \
  bash tools/build_update_tests.sh windows "$O/ut" "$O/fc1.exe" "$O/fc2.exe" -march=x86-64-v2 -mtune=generic -s
cp build/pack/Forest-City-Windows/*.dll $O/dll/
x86_64-w64-mingw32-strip $O/dll/*.dll
for v in 1 2; do
  D=$O/$v/Forest-City-Windows; mkdir -p $D/{cities,ads,linux/fonts}
  cp $O/dll/*.dll $D/; cp $O/fc$v.exe $D/ForestCity.exe
  for f in cities/london-on.city ads/ads.json linux/fonts/a.ttf LICENSE.txt certs.pem; do echo "$f 0.$v" > $D/$f; done
  echo x > $D/cities/only-0.$v.city; [ $v = 1 ] || echo new > $D/new-in-0.2.txt
  makensis -V2 -DVERSION=0.$v -DFOUR=0.$v.0.0 -DFROM="$PWD/$D" -DOUT="$PWD/$O/setup$v.exe" -DSIZE=30000 windows/setup.nsi
done
makensis -V2 -DVERSION=0.3 -DFOUR=0.3.0.0 -DFROM="$PWD/$D" -DOUT="$PWD/$O/setup-big.exe" -DSIZE=2000000000 windows/setup.nsi  # more than any disk here has room for
(cd $O/2 && zip -qr ../Forest-City-Windows.zip Forest-City-Windows)
rm -rf $O/o $O/ut; ls -la $O
