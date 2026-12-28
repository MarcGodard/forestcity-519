#!/usr/bin/env bash
# Build the two updater test programs (0.1 and 0.2) from tools/update_test.cpp without main/window.
# Usage: tools/build_update_tests.sh <linux|mac|windows> <build-dir> <out-0.1> <out-0.2> [extra compiler flags...]
set -eo pipefail
cd "$(dirname "$0")/.."
SYSTEM=$1; B=$2; OUT1=$3; OUT2=$4
shift 4
EXTRA=("$@")

case "$SYSTEM" in
  linux) CP="-std=c++17 -O1 -w -I. $(pkg-config --cflags zlib cairo cairo-ft freetype2 fontconfig alsa x11 xi xfixes xrandr egl gl)" ;;
  mac) CP="-std=c++17 -O1 -w -I." ;;
  windows)
    CROSS=${CROSS:-x86_64-w64-mingw32-}
    PC=${PKGCONF:-$( [ -n "$CROSS" ] && echo mingw64-pkg-config || echo pkg-config )}
    CP="-std=c++17 -D_USE_MATH_DEFINES -O1 -w -Iwindows/include -I. $($PC --cflags zlib cairo cairo-ft freetype2)"
    ;;
  *) echo "linux, mac or windows" >&2; exit 2 ;;
esac

OBJ_O=${REUSE_OBJ_DIR:-$B/obj}
MAKE_CXX_ARGS=()
if [ -n "${MAKE_CXXFLAGS:-}" ]; then MAKE_CXX_ARGS+=("CXXFLAGS=$MAKE_CXXFLAGS"); fi
if [ -z "${REUSE_OBJ_DIR:-}" ]; then
  make -j"${JOBS:-8}" PLATFORM="$SYSTEM" O="$OBJ_O" "${MAKE_CXX_ARGS[@]}" test-objects
fi
CXX=$(make -s PLATFORM="$SYSTEM" O="$OBJ_O" print-cxx)
LIBS=$(make -s PLATFORM="$SYSTEM" O="$OBJ_O" print-libs)
# Non-window objects excluding stock update.o: update_test.cpp compiles update.cpp with UPDATE_TEST.
ALL_TEST_OBJ=$(make -s PLATFORM="$SYSTEM" O="$OBJ_O" print-test-objs)
LINK_OBJ=()
for o in $ALL_TEST_OBJ; do
  case "$o" in */src/update.o) ;; *) LINK_OBJ+=("$o") ;; esac
done

pids=()
for v in 1 2; do
  # shellcheck disable=SC2086
  $CXX $CP "${EXTRA[@]}" -DTEST_VERSION_STR="\"0.$v\"" -c tools/update_test.cpp -o "$B/t$v.o" &
  pids+=("$!")
done
for p in "${pids[@]}"; do wait "$p"; done
if [ -n "${EXTRA_LINK_OBJ:-}" ]; then LINK_OBJ+=($EXTRA_LINK_OBJ); fi
$CXX "${EXTRA[@]}" "$B/t1.o" "${LINK_OBJ[@]}" -o "$OUT1" $LIBS
$CXX "${EXTRA[@]}" "$B/t2.o" "${LINK_OBJ[@]}" -o "$OUT2" $LIBS
