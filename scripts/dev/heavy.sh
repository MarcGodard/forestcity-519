#!/bin/bash
# One or two heavy jobs at once, each only when memory for it is free.
# HEAVY=alone heavy.sh <command>: nothing else runs beside it, for frame times.
B=$HOME/Documents/Github/worktrees/gridlock-02-hills/build; [ -d "$B/look" ] || { B=${FC_QUEUE:-$HOME/.cache/forest-city}; mkdir -p "$B"; }  # one queue with the older copies of these scripts, as long as that worktree stands
SLOTS=($B/heavy.lock); CORES=12-15
plays() { local p; for p in $(pgrep -x forest-city); do grep -qz '^GRIDLOCK_SHOTS=' /proc/$p/environ 2>/dev/null || return 0; done; return 1; }   # agents' film runs of the same name do not count
{ plays || readlink /proc/[0-9]*/cwd 2>/dev/null | grep -x $HOME/Documents/Github/worktrees/forest-city-preview; } >/dev/null || { SLOTS+=($B/heavy.2); MAKE=($B/heavy.c1 $B/heavy.c2); CORES=0-15; }   # Marc plays: one job on four cores. Compiles and bakes go to the dev VM, see vm.sh
# 25 Dec 2026: owner away and gives the whole computer: compiles have a slot of their own beside the games.
# PRIO does nothing here: on 25 Dec jobs that skipped the memory check took the whole desktop down.
LIM=()
if [ "$HEAVY" = alone ]; then
  LIM=(timeout -k 5 360)   # nobody has the whole computer longer than six minutes: split long tours, others compile in between
  SLOTS+=("${MAKE[@]}"); exec 6<>$B/heavy.cgate; flock 6
  exec 7<>$B/heavy.gate; flock 7          # newcomers wait behind, so slots drain
  for s in "${SLOTS[@]}"; do exec {f}<>$s; flock $f; done
else
  G=heavy.gate; case "$1" in make|uv) [ "$MAKE" ] && SLOTS=("${MAKE[@]}") G=heavy.cgate;; esac   # own gate: a game that waits for its turn does not hold up compiles
  exec 7<>$B/$G; flock 7
  got=; until [ "$got" ]; do
    for s in "${SLOTS[@]}"; do exec 4<>$s; flock -n 4 && got=1 && break; done
    [ "$got" ] || sleep 3
  done
  RAM=10000 GPU=4200; case "$1" in make|uv) RAM=15000 GPU=0;; esac   # these never touch the graphics card
  until [ $(awk '/MemAvailable/{print int($2/1024)}' /proc/meminfo) -gt $RAM ] &&
        [ $(nvidia-smi --query-gpu=memory.free --format=csv,noheader,nounits) -ge $GPU ]; do sleep 5; done
  sleep 20 4>&- &                          # keeps gate shut until this job has taken its memory
  exec 7>&-
fi
exec "${LIM[@]}" nice -n 19 ionice -c 3 taskset -c $CORES "$@"
