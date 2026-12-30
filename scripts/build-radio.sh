#!/bin/bash
# build-radio.sh windows|linux|mac: build/radio/<system>/radio[.exe], ffmpeg cut down to what src/live_radio.h asks of it, so that nobody has to install one. MP3, AAC and HLS in, plain samples out.
# No part under the GPL goes in: LGPL 2.1 or later, on Linux 3 because of OpenSSL. Whoever hands it out has to offer its source at the same place: source() puts it beside our packages.
set -e
V=9.0.3 SUM=ca9648b3add91f598ae8fecdddc18d8e58adc210efff22fd14a3ed39664aa7da  # its signature was checked by hand, key FCF986EA15E6E293A5644F10B4322F04D67658D8
B=$PWD/build/radio T=$PWD/build/radio/ffmpeg-$V.tar.xz; mkdir -p "$B"
sum() { if command -v sha256sum > /dev/null; then sha256sum "$1"; else shasum -a 256 "$1"; fi | cut -d' ' -f1; }
# A line that broke off halfway stopped a release: curl calls that no reason to try again unless told so. The second place is what we hand out ourselves, the same file.
for u in https://ffmpeg.org/releases/ffmpeg-$V.tar.xz https://github.com/MarcGodard/forestcity-519/releases/latest/download/radio-source.tar.xz; do
  [ -e "$T" ] && [ "$(sum "$T")" = $SUM ] || curl -sSfL --retry 5 --retry-all-errors --retry-delay 5 --connect-timeout 20 -o "$T" $u || true
done
[ "$(sum "$T")" = $SUM ] || { echo "not the ffmpeg we know"; exit 1; }
make_one() {  # folder, licence, options
  local d=$B/$1 lic=$2; shift 2; rm -rf "$d/src"; mkdir -p "$d/src"; tar -C "$d/src" --strip-components 1 -xf "$T"; cd "$d/src"
  # Our one change. No certificate is asked for: these are public broadcasts, Radio Western sends half of its own, and every Linux keeps the known ones elsewhere. As an option it does not reach the parts of an HLS station.
  perl -0pi -e 's/("(?:tls_)?verify",\s+"Verify the peer certificate",.*?\.i64 = )1/${1}0/g' libavformat/tls.h; [ "$(grep -c 'Verify the peer certificate.*i64 = 0' libavformat/tls.h)" = 2 ]
  local c=(--disable-everything --disable-autodetect --disable-doc --disable-debug --disable-ffplay --disable-ffprobe --disable-avdevice --disable-swscale --disable-x86asm --enable-small --enable-network
    --enable-protocol=http,https,tcp,tls,pipe,crypto --enable-demuxer=mp3,aac,hls,mpegts,mov --enable-parser=aac,aac_latm,mpegaudio --enable-decoder=mp3float,aac,aac_latm
    --enable-encoder=pcm_f32le --enable-muxer=pcm_f32le --enable-filter=aresample,aformat,anull "$@")
  ./configure "${c[@]}" > ../configure.log 2>&1 || { tail -5 ../configure.log ffbuild/config.log; exit 1; }
  grep -q "^License: LGPL version $lic or later" ../configure.log || { grep ^License ../configure.log; exit 1; }
  printf '%q ' ./configure "${c[@]}" > ../configured.txt
  make -j"$(getconf _NPROCESSORS_ONLN)" > ../make.log 2>&1 || { grep -m9 -i error ../make.log; exit 1; }
  cd "$OLDPWD"
}
case $1 in
  windows) make_one windows 2.1 --enable-cross-compile --cross-prefix=x86_64-w64-mingw32- --arch=x86_64 --target-os=mingw32 --enable-w32threads --enable-schannel --extra-ldflags="-static -static-libgcc"
    x86_64-w64-mingw32-strip -o "$B/windows/radio.exe" "$B/windows/src/ffmpeg.exe" ;;
  linux) mkdir -p "$B/lib"; for l in ssl crypto; do cp "$(gcc -print-file-name=lib$l.a)" "$B/lib/"; done  # OpenSSL goes in: found here before the shared one
    make_one linux 3 --enable-version3 --enable-openssl --pkg-config-flags=--static --extra-ldflags="-L$B/lib" --extra-libs="-ldl -lpthread"
    cp /usr/share/common-licenses/Apache-2.0 "$B/linux/"
    strip -o "$B/linux/radio" "$B/linux/src/ffmpeg" ;;
  mac) for a in arm64 x86_64; do ( make_one mac-$a 2.1 --enable-cross-compile --arch=$a --target-os=darwin --cc="clang -arch $a" --enable-securetransport --extra-cflags=-mmacosx-version-min=11.0 --extra-ldflags=-mmacosx-version-min=11.0 ); done
    mkdir -p "$B/mac"; lipo -create "$B/mac-arm64/src/ffmpeg" "$B/mac-x86_64/src/ffmpeg" -output "$B/mac/radio"; strip -x "$B/mac/radio" ;;
  *) echo "windows, linux or mac"; exit 1 ;;
esac
ls -la "$B/$1"
