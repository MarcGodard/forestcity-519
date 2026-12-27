#!/bin/bash
# Astra looks and changes, the VM plays; 14 turns at most
cd /home/marc/Documents/Github/worktrees/gridlock-02-views
for i in $(seq ${1:-1} ${2:-14}); do
  { cat build/views/task.md; echo; echo "This is turn $i of at most ${2:-14}."; [ $i -gt 1 ] && echo "Pictures and log of what you asked for: build/views/r$((i-1))/. The first sheets are attached, open the others yourself. Your notes: build/views/notes.md"; } > build/views/prompt$i.md
  IMG=$(ls build/views/r$((i-1))/sheet_*.jpg 2>/dev/null | head -20 | tr '\n' ' ')
  rm -f build/views/next.list
  bash build/views/astra.sh build/views/prompt$i.md build/views/out$i.txt "$IMG"; e=$?
  echo "$(date +%H:%M) turn $i ended with $e"
  [ -e build/views/DONE.md ] && echo DONE && break
  [ -s build/views/next.list ] || { echo "no drives asked for"; tail -c 400 build/views/out$i.txt.err; break; }
  ../gridlock-02-hills/build/look/vm.sh bash build/views/render.sh $i; echo "$(date +%H:%M) played $(grep -c ^play build/views/next.list) drives, $(ls build/views/r$i/*.jpg 2>/dev/null | wc -l) pictures"
done
