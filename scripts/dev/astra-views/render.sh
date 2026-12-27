# on the VM: build, play next.list in five parts, make jpgs and contact sheets, keep no raw pictures
R=build/views/r$1; mkdir -p $R build/views/shots; exec > $R/run.log 2>&1
make --no-print-directory -j5 O=build/vm/views BIN=build/vm/views/gridlock CXXFLAGS="-O1 -march=x86-64-v3" build/vm/views/gridlock 2>&1 | grep -E "error|Error" | head -40
[ "${PIPESTATUS[0]}" = 0 ] || { echo "IT DID NOT COMPILE, nothing was played"; exit; }
grep '^play ' build/views/next.list > $R/all.list
for k in 0 1 2 3 4; do awk -v k=$k 'NR%5==k' $R/all.list > $R/p$k.list; [ -s $R/p$k.list ] || continue
( mkdir -p build/views/sv$k; GRIDLOCK_CITY=london-on GRIDLOCK_SAVES=$PWD/build/views/sv$k GRIDLOCK_SHOTS=$R/p$k.list timeout 1500 build/vm/views/gridlock > $R/p$k.log 2>&1; echo "part $k ended with $?" ) & done; wait
cat $R/p?.log; cd build/views/shots
ls *.ppm | xargs -P5 -I{} sh -c 'convert "$1" -quality 88 "../r'$1'/$(basename "$1" .ppm).jpg" && rm "$1"' _ {}
cd ../r$1; for n in $(ls *.jpg | sed -E 's/[0-9]{4}\.jpg$//' | sort -u); do montage -label '%f' $n[0-9][0-9][0-9][0-9].jpg -tile 5x -geometry 384x216+3+3 -quality 85 sheet_$n.jpg; done
