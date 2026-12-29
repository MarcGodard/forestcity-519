#!/bin/bash
# build-openxr.sh windows|linux FOLDER: puts the OpenXR loader of Khronos into FOLDER, with its licence. src/headset.h opens it once somebody turns VR on; without it the game runs all the same.
# Apache License 2.0; the jsoncpp inside it is in the public domain or MIT. Compiled as it is, without a change and without cmake.
set -e
V=1.1.65 SUM=27aa797baf680c5f836b6138e78e59e2f72d6becfef6d4587ed9a57756d6d3b3
B=$PWD/build/openxr T=$PWD/build/openxr/sdk-$V.tar.gz; mkdir -p "$B" "$2"
sum() { sha256sum "$1" | cut -d' ' -f1; }
[ -e "$T" ] && [ "$(sum "$T")" = $SUM ] || curl -sSfL --retry 5 --retry-all-errors --retry-delay 5 --connect-timeout 20 -o "$T" "https://github.com/KhronosGroup/OpenXR-SDK/archive/refs/tags/release-$V.tar.gz"
[ "$(sum "$T")" = $SUM ] || { echo "not the OpenXR loader we know"; exit 1; }
S=$B/$1; rm -rf "$S"; mkdir -p "$S"; tar -C "$S" --strip-components 1 -xf "$T"
J=$S/src/external/jsoncpp
SRC=("$S"/src/loader/{api_layer_interface,loader_core,loader_init_data,loader_instance,loader_logger,loader_logger_recorders,loader_properties,manifest_file,runtime_interface,xr_generated_loader}.cpp
  "$S"/src/common/{filesystem_utils,object_info}.cpp "$J"/src/lib_json/json_{reader,value,writer}.cpp)
F=(-O2 -std=c++17 -w -shared -fvisibility=hidden -DXRAPI_DLL_EXPORT -DXR_USE_GRAPHICS_API_OPENGL -I"$S/include" -I"$S/src" -I"$S/src/common" -I"$S/src/loader" -I"$J/include" -static-libgcc -static-libstdc++)
case $1 in
  linux) O=$2/libopenxr_loader.so.1
    ${CC:-gcc} -O2 -fPIC -w -c -DXR_OS_LINUX -DXR_USE_TIMESPEC -DXR_USE_GRAPHICS_API_OPENGL -I"$S/include" "$S/src/xr_generated_dispatch_table_core.c" -o "$S/table.o"
    ${CXX:-g++} "${F[@]}" -fPIC -DXR_OS_LINUX -DXR_USE_TIMESPEC -DHAVE_SECURE_GETENV '-DFALLBACK_CONFIG_DIRS="/etc/xdg"' '-DFALLBACK_DATA_DIRS="/usr/local/share:/usr/share"' '-DSYSCONFDIR="/etc"' "${SRC[@]}" "$S/table.o" \
      -Wl,--version-script="$S/src/loader/openxr-loader.map" -Wl,-soname,libopenxr_loader.so.1 -Wl,-z,defs -ldl -pthread -s -o "$O" ;;
  windows) O=$2/openxr_loader.dll; X=${CROSS:-x86_64-w64-mingw32-}; D=(-DXR_OS_WINDOWS -DNOMINMAX -DXR_USE_PLATFORM_WIN32 -DWIN32_LEAN_AND_MEAN)
    ${X}gcc -O2 -w -c "${D[@]}" -DXR_USE_GRAPHICS_API_OPENGL -I"$S/include" -include windows.h -include unknwn.h "$S/src/xr_generated_dispatch_table_core.c" -o "$S/table.o"
    ${X}g++ "${F[@]}" "${D[@]}" "${SRC[@]}" "$S/table.o" -ladvapi32 -lole32 -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic -s -o "$O" ;;
  *) echo "windows or linux"; exit 1 ;;
esac
{ printf 'The OpenXR loader (%s), release %s, Copyright 2017-2026 The Khronos Group Inc.,\nhttps://github.com/KhronosGroup/OpenXR-SDK. It finds the program of a VR headset for the game.\nInside it: jsoncpp, Copyright 2007-2010 Baptiste Lepilleur and The JsonCpp Authors, public domain or MIT.\nThe licence of the loader:\n\n' "$(basename "$O")" $V; cat "$S/LICENSE"; } > "$2/OPENXR LICENCE.txt"
ls -la "$O"
