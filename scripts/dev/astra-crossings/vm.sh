# on the VM: vm.sh N : compile, state, bakes, pictures. Pack of this job: build/vm/packs/cross
cd /home/marc/Documents/Github/worktrees/gridlock-02-streets; R=build/crossjob/r$1; A=build/crossjob/ask.txt; D=build/vm/packs/cross; mkdir -p $D/cities; exec > $R/run.log 2>&1
[ -e $D/cities/london-on.city ] || cp cities/london-on.* $D/cities/
build/vmmake.sh cross || { echo "IT DID NOT COMPILE"; exit; }; cp build/vm/cross/forest-city $D/
[ -e build/vm/cross.o ] || cp build/vm/state2.o build/vm/cross.o
if grep -q '^STATE' $A; then KEEP=build/vm/cross_new.o N=6 timeout 3000 uv run -q --with cloudpickle tools/city_bake.py london-on 2>&1 | tail -15; [ -s build/vm/cross_new.o ] && mv build/vm/cross_new.o build/vm/cross.o || echo "NO NEW STATE"; fi
grep '^BAKE' $A | while read -r _ a b c d; do echo "bake $a $b $c $d"; QUICK=1 N=6 uv run -q tools/city_patch.py build/vm/cross.o $D/cities/london-on.city $a $b $c $d 2>&1 < /dev/null | tail -8; done
{ grep '^play ' $A; cat build/cross/shots.txt 2>/dev/null; } > $R/all.list; mkdir -p build/crossjob/shots build/cross/game; find build/cross/game -name '*.ppm' -delete
for k in 0 1 2; do awk -v k=$k 'NR%3==k' $R/all.list > $R/p$k.list; [ -s $R/p$k.list ] || continue; (mkdir -p build/crossjob/sv$k; cd $D; W=/home/marc/Documents/Github/worktrees/gridlock-02-streets; sed -i "s#^play build/#play $W/build/#; s#^build/#$W/build/#" $W/$R/p$k.list; GRIDLOCK_CITY=london-on GRIDLOCK_SAVES=$W/build/crossjob/sv$k GRIDLOCK_SHOTS=$W/$R/p$k.list timeout 1500 ./forest-city > $W/$R/p$k.log 2>&1; echo "part $k ended with $?") & done; wait; tail -qn3 $R/p?.log
cd build/crossjob/shots && ls *.ppm 2>/dev/null | xargs -r -P5 -I{} sh -c 'convert "$1" -quality 88 "../r'$1'/$(basename "$1" .ppm).jpg" && rm "$1"' _ {}
