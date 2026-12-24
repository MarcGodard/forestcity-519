#!/bin/bash
# Version (GAME=0.2, from the tag) and public update key go into build/version.h; prints the compiler flag for it. Nothing set: a "dev" build, which never updates itself.
cd "$(dirname "$0")/.." || exit 1
V=dev; [[ "$GAME" =~ ^[0-9]{1,6}(\.[0-9]{1,6}){1,3}$ ]] && V=$GAME
K=$(cat "${UPDATE_PUB:-scripts/update-key.pub}" 2>/dev/null | tr -d '\r\n ')
[[ "$K" =~ ^[A-Za-z0-9+/=]+$ ]] || K=
mkdir -p build
T=$(printf '#define GAME_VERSION "%s"\n#define UPDATE_KEY "%s"' "$V" "$K")
[ "$T" = "$(cat build/version.h 2>/dev/null)" ] || echo "$T" > build/version.h
echo "-include build/version.h"
