#!/bin/bash
# symbols.sh <linux|windows|mac-arm64|mac-x86_64> <program before it is stripped>: what tools/crash_names.py needs of a release, into build/symbols. Players get none of it.
set -e
O=build/symbols; mkdir -p $O
case $1 in
  windows) x86_64-w64-mingw32-nm -nC "$2" ;;
  mac-*) nm -n "$2" | c++filt ;;  # the compiler has put its line numbers into a folder beside it
  *) nm -nC "$2" ;;
esac | grep -E '^[0-9a-f]+ [tTwW] ' | gzip -9 > $O/$1.names.gz
[ -d "$2.dSYM" ] && cp -R "$2.dSYM" $O/$1.dSYM || cp "$2" $O/$1.program
sed -n 's/^#define GAME_\(VERSION\|BUILD\) //p' build/version.h | tr -d '"' | tr '\n' ' ' > $O/$1.txt
