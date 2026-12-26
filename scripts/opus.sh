#!/bin/bash
# opus.sh <libopus.a> [flags]: the voice codec (vendor/opus, BSD licence) as a library for one system. CC and AR choose the tools, flags go to the compiler, as -arch arm64.
set -e
cd "$(dirname "$0")/.."
A=$PWD/$1; shift; O=$A.o; CC=${CC:-cc}; AR=${AR:-ar}
rm -rf "$O" "$A"; mkdir -p "$O"
cd vendor/opus
# ENABLE_HARDENING: the bytes come from other people's programs
export CC F="-std=gnu99 -O2 -w $* -DOPUS_BUILD -DVAR_ARRAYS -DHAVE_LRINTF -DHAVE_LRINT -DENABLE_HARDENING -Iinclude -Icelt -Isilk -Isilk/float" O
find celt silk src -name '*.c' | xargs -P 4 -I{} sh -c '$CC $F -c {} -o "$O/$(echo {} | tr / _).o"'
$AR rcs "$A" "$O"/*.o
rm -rf "$O"
