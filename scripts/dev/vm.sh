#!/bin/bash
# Runs a command on the dev VM (32 cores, 85 GB, no graphics card) in the same folder as here. From the root of a worktree:
#   vm.sh <command ...>      files go up, the command runs, everything new under build/ and cities/ comes back
#   vm.sh -n <command ...>   nothing comes back
# Compiled files never travel up: build on the VM into O=build/vm/... Pictures work (software drawing), frame times mean nothing there.
back=1; [ "$1" = -n ] && back= && shift
W=$(git rev-parse --show-toplevel) || exit 1
M=$HOME/Documents/Github
case "$W" in $M/worktrees/gridlock-02-*|$M/gridlock-02) ;; *) echo "not a game folder: $W"; exit 1;; esac
S=(ssh -o ControlPath=none -o BatchMode=yes -o ServerAliveInterval=30 dev)
# One queue for all, see slot.sh. PRIO=1 waits for memory too.
N=(); [ "$back" ] || N=(-n)
[ "$VMSLOT" ] || exec "$(dirname "$(readlink -f "$0")")/slot.sh" "$0" "${N[@]}" "$@"
exec 9>"$W/build/.vm.lock"
flock 9
"${S[@]}" "mkdir -p '$W/build'"
rsync -a --exclude .git --exclude /citydata --exclude '*.o' --exclude /build/vm --exclude /build/fast --exclude /build/tank --exclude /build/windows --exclude /forest-city --exclude '*.mp4' --exclude '*.ppm' "$W/" "dev:$W/" || exit 1
"${S[@]}" "[ -e '$W/citydata' ] || ln -s $M/gridlock-02/citydata '$W/citydata'"
flock -u 9
printf -v C '%q ' "$@"
T=0; "${S[@]}" "docker run --rm --init --network=host --security-opt label=disable --cpus 5 --memory 26g --memory-swap 26g --shm-size 2g -u 1000:1000 -e HOME=/tmp/h -e UV_CACHE_DIR=$M/.uvcache -e GRIDLOCK_CITY -v $M:$M -w '$W' forest nice -n 10 bash -c $(printf %q "mkdir -p /tmp/h; $C")" || T=$?
[ $back ] && rsync -a --update --exclude '*.o' --exclude .vm.lock "dev:$W/build/" "$W/build/" && rsync -a --update "dev:$W/cities/" "$W/cities/"
exit $T
