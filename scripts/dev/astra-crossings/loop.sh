#!/bin/bash
cd /home/marc/Documents/Github/worktrees/gridlock-02-streets; J=build/crossjob; A=$J/ask.txt
gather() {  # what turn $1 has asked for
  R=$J/r$1; mkdir -p $R; : > build/cross/shots.txt; X=()
  while read -r _ a b; do python3 -I tools/city_aerial.py london-on photos $a $b; python3 -I tools/city_aerial.py london-on shots $a $b; cat build/cross/shots.txt >> $R/shots.all; X+=("$a $b"); done < <(grep '^PLACES' $A)
  [ -e $R/shots.all ] && cp $R/shots.all build/cross/shots.txt
  grep '^AIR' $A | while read -r _ n x z m; do python3 - "$n" "$x" "$z" "$m" "$R" <<'P'
import sys; sys.path.insert(0,'tools'); import city_aerial as A
from PIL import Image
n,x,z,m,R=sys.argv[1:]; Image.open(A.photo(A.Pack('cities/london-on.city'),float(x),float(z),int(float(m)),1000)).convert('RGB').save(f'{R}/air_{n}.jpg',quality=88)
P
  done
  ../gridlock-02-hills/build/look/vm.sh bash $J/vm.sh $1
  for p in "${X[@]}"; do python3 -I tools/city_aerial.py london-on sheets $p; done
  mkdir -p $R/sheets; mv build/cross/sheets/*.jpg $R/sheets/ 2>/dev/null; find build/cross/game -name '*.ppm' -delete
}
[ "$1" ] || { printf 'PLACES 33 33\nPLACES 54 54\nPLACES 36 36\nPLACES 124 124\nPLACES 1 8\n' > $A; gather 0 > $J/r0.log 2>&1; echo "$(date +%H:%M) first pictures: $(ls $J/r0/sheets | wc -l)"; }
for i in $(seq ${1:-1} 16); do
  { cat $J/task.md; echo; echo "This is turn $i of at most 16. Results of what was asked for: $J/r$((i-1))/ (run.log, sheets/, single pictures). The first sheets are attached. Your notes: $J/notes.md"; } > $J/prompt$i.md
  mv $A $J/r$((i-1))/asked.txt
  bash $J/astra.sh $J/prompt$i.md $J/out$i.txt "$(ls $J/r$((i-1))/sheets/*.jpg 2>/dev/null | head -8 | tr '\n' ' ')"; echo "$(date +%H:%M) turn $i ended with $?"
  [ -e $J/DONE.md ] && echo DONE && break
  [ -s $A ] || { echo "asked for nothing"; tail -c 400 $J/out$i.txt.err; break; }
  gather $i > $J/gather$i.log 2>&1; echo "$(date +%H:%M) carried out: $(grep -cE '^(PLACES|BAKE|STATE|AIR|play)' $A) lines, $(ls $J/r$i $J/r$i/sheets 2>/dev/null | grep -c jpg) pictures"
done
