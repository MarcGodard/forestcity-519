#!/bin/bash
# vr_test.sh GAME LIST OUT: plays LIST (see linux/play.inc) with the program GAME through a real OpenXR runtime, Monado, whose headset is make-believe. Pictures of the whole
# screen go into OUT every EVERY seconds: above the window of the game, below what the glass of the headset would show. Run it from the root of the project, inside the image of tools/vr_test.Dockerfile:
#   docker build -t vr-test - < tools/vr_test.Dockerfile
#   docker run --rm --init -u $(id -u):$(id -g) -e HOME=/tmp/h -v $PWD:$PWD -w $PWD --shm-size 2g vr-test bash tools/vr_test.sh build/dev/forest-city list.txt build/vr
# SIMULATED_ROTATE=1 turns the head all the time. RUNTIME=file: another manifest, or one that is broken. STOP=n: Monado ends after picture n. LOADER=file: that libopenxr_loader.so.1. Software takes seconds for a picture: give takes few of them.
set -e
GAME=$(realpath "$1") LIST=$(realpath "$2") ROOT=$PWD; mkdir -p "$3" "$HOME/run" "$HOME/game" "$HOME/saves"; OUT=$(realpath "$3"); chmod 700 "$HOME/run"
export XDG_RUNTIME_DIR=$HOME/run DISPLAY=:7 XR_RUNTIME_JSON=${RUNTIME:-/usr/share/openxr/1/openxr_monado.json}
Xvfb :7 -screen 0 1920x1700x24 > /dev/null 2>&1 &
sleep 2
export XRT_NO_STDIN=1 SIMULATED_ENABLE=1 XRT_COMPOSITOR_FORCE_XCB=1 XRT_COMPOSITOR_DEFAULT_FRAMERATE=10 IPC_EXIT_ON_DISCONNECT=0
monado-service > "$OUT/monado.txt" 2>&1 & M=$!; sleep 4
cp "$GAME" "$HOME/game/forest-city"; for i in cities ads linux; do ln -sfn "$ROOT/$i" "$HOME/game/$i"; done
[ -z "$LOADER" ] || cp "$LOADER" "$HOME/game/libopenxr_loader.so.1"
cd "$HOME/game"
GRIDLOCK_VR=1 GRIDLOCK_CITY=${CITY:-london-on} GRIDLOCK_SAVES=$HOME/saves GRIDLOCK_SHOTS=$LIST ./forest-city > "$OUT/game.txt" 2>&1 & G=$!
n=0
while kill -0 $G 2> /dev/null; do
  sleep "${EVERY:-15}"
  for w in $(xdotool search --onlyvisible --name . 2> /dev/null); do
    case $(xdotool getwindowname "$w" 2> /dev/null) in *onado*) xdotool windowmove "$w" 0 830 ;; *orest*) xdotool windowmove "$w" 0 0 ;; esac
  done
  import -window root "$OUT/$(printf %02d $n).png" 2> /dev/null || true
  n=$((n + 1)); [ "$n" != "${STOP:-0}" ] || kill $M
done
wait $G && echo "game ended well" || echo "game ended with $?"
grep -E "^VR|rror" "$OUT/game.txt" | grep -v ALSA || true
