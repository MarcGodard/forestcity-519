# Scripts of the owner's machines

They expect this computer (Linux, one graphics card) and a second one reachable as `ssh dev`. Nobody needs them to build or play.

- `heavy.sh <command>`: one queue for heavy work here. Waits until memory and the graphics card are free, stays small while the owner plays. `HEAVY=alone` for frame times.
- `vm.sh <command>`: sends the worktree to the VM, runs the command there in a container, brings `build/` and `cities/` back. Goes through `slot.sh` (six places, waits for 34 GB). Pass scripts as `bash file.sh`. A separate `O=` folder for each job, or two builds mix.
- Pictures without a window: `GRIDLOCK_SHOTS=list GRIDLOCK_SAVES=empty-folder ./forest-city`; the words are explained at the top of `linux/play.inc`. Never start the game in a window from a script while the owner is at the computer.

A build that is right on the VM: `make O=build/vm/x BIN=build/vm/x/gridlock CXXFLAGS="-O1 -march=x86-64-v3" build/vm/x/gridlock`. Quick check here, ten seconds: the compile line of `make -n` with `-fsyntax-only`.
