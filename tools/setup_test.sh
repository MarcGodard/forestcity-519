#!/bin/bash
# Makes what tools/setup_test.py and tools/update_test.py need on Windows or in wine, after scripts/package-windows.sh: the two test programs, their libraries,
# two small setups 0.1 and 0.2 and the package an update loads, all in build/setup-test. Same machine as windows/Makefile.
set -e
O=build/setup-test; rm -rf $O; mkdir -p $O/dll $O/o; PK="zlib cairo cairo-ft freetype2"
G="x86_64-w64-mingw32-g++ -std=c++17 -D_USE_MATH_DEFINES -w -O1 -march=x86-64-v2 -Iwindows/include $(mingw64-pkg-config --cflags $PK)"
for v in 1 2; do $G -DGAME_VERSION="\"0.$v\"" -c tools/update_test.cpp -o $O/o/t$v.o & p="$p $!"; done
for f in linux/paint windows/{screen,sound,posix,pad}; do $G -c $f.cpp -o $O/o/$(basename $f).o & p="$p $!"; done
for q in $p; do wait $q; done
x86_64-w64-mingw32-windres -Iwindows windows/app.rc $O/o/app.o
for v in 1 2; do x86_64-w64-mingw32-g++ $O/o/{t$v,paint,screen,sound,posix,pad,app}.o -o $O/fc$v.exe -s -Wl,--wrap=close,--wrap=read,--wrap=write,--wrap=rename,--wrap=usleep -mwindows -Wl,--stack,16777216 -static-libgcc -static-libstdc++ $(mingw64-pkg-config --libs $PK) -lopengl32 -lgdi32 -lws2_32 -lbcrypt -lwinmm -lole32 -lavrt -lshell32 -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic; done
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
rm -r $O/o; ls -la $O
