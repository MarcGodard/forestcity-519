#!/bin/bash
# radio-licence.sh FOLDER of build/radio: what goes beside the radio program. Its source goes out with every release: build/pack/radio-source.tar.xz, named here.
set -e
S=build/radio/$1/src; mkdir -p build/pack; cp build/radio/ffmpeg-*.tar.xz build/pack/radio-source.tar.xz
[ "$1" = linux ] && L=$S/COPYING.LGPLv3 || L=$S/COPYING.LGPLv2.1
cat <<T
The program "radio" in this folder receives the real radio stations. It is a small build of ffmpeg,
Copyright (c) 2000-2026 the FFmpeg developers, https://ffmpeg.org, changed in one place in December
2026: it does not ask for the certificate of a station (libavformat/tls.h). It is a program of its own
under the GNU Lesser General Public License below, not under the licence of Forest City. You may
put another ffmpeg in its place.

Its source, $(basename build/radio/ffmpeg-*.tar.xz), lies beside every release of the game as radio-source.tar.xz:
https://github.com/MarcGodard/forestcity-519/releases
It was built by scripts/build-radio.sh in the source of the game, with

$(cat build/radio/$1/configured.txt)
T
[ "$1" = linux ] && printf '\nOpenSSL 3 is part of it: Copyright (c) 1998-2026 The OpenSSL Project Authors, Apache License 2.0,\nhttps://www.openssl.org. That licence is the last one below.\n'
echo; cat "$L"
if [ "$1" = linux ]; then echo; cat "$S/COPYING.GPLv3"; echo; cat build/radio/linux/Apache-2.0; fi  # version 3 of the LGPL is written as an addition to it
