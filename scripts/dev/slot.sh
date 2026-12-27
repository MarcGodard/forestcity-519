#!/bin/bash
# One queue for all heavy work on the dev VM. slot.sh <command>: waits for one of SIX places and for memory there, then runs the command.
# vm.sh goes through it by itself; only what uses ssh or docker directly (windows compile) needs it in front. PRIO=1: may use all places, still waits for memory.
# While build/vm.hold exists there are only three places, the rest is for PRIO=1. No agent needs a load limit of its own.
B=$HOME/Documents/Github/worktrees/gridlock-02-hills/build; [ -d "$B/look" ] || { B=${FC_QUEUE:-$HOME/.cache/forest-city}; mkdir -p "$B"; }  # one queue with the older copies of these scripts, as long as that worktree stands
if [ -z "$VMSLOT" ]; then
  said=
  while :; do
    P="1 2 3 4 5 6"; [ -e "$B/vm.hold" ] && [ -z "$PRIO" ] && P="1 2 3"
    exec 7<>"$B/vm.gate"
    if flock -n 7; then  # one start in 25 s, so that a job shows its memory before the next one looks: others test on this VM too, and it ran out of memory on 25 Dec
      for k in $P; do
        exec 5<>"$B/vm.s$k"
        if flock -n 5; then
          M=$(ssh -o ControlPath=none -o BatchMode=yes dev "awk '/MemAvailable/{print int(\$2/1048576)}' /proc/meminfo" 2>/dev/null)
          [ "${M:-0}" -ge 34 ] && { sleep 25 5>&- & break 2; }
          flock -u 5
        fi
      done
      flock -u 7
    fi
    exec 7>&-
    [ "$said" ] || echo "VM: all places taken, waiting in line. A compile runs at once here: heavy.sh make -j8 ..." >&2
    said=1; sleep $((6 + RANDOM % 6))
  done
fi
exec 7>&-
export VMSLOT=1
"$@"
