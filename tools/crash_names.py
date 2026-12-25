#!/usr/bin/env python3
"""Names for the addresses in a crash report of a released version.

crash_names.py <folder with the unpacked symbols-* files of that release> [report.txt]      without a file: paste the report, end with Ctrl D

The symbols are on the page of the release's run on GitHub (Actions, release, v<number>, Artifacts: symbols-linux, symbols-windows, symbols-mac), for 90 days.
Lines and what was inlined come from addr2line or llvm-symbolizer where one of them reads that kind of program; else the name of the function from the list."""
import bisect, glob, gzip, os, re, shutil, subprocess, sys
if len(sys.argv) < 2: sys.exit(__doc__)
where, text = sys.argv[1], (open(sys.argv[2]) if len(sys.argv) > 2 else sys.stdin).read()
system = re.search(r"system[=: ]+(.*)", text)
system = system.group(1) if system else text
kind = "windows" if "Windows" in system else ("mac-arm64" if "arm64" in system else "mac-x86_64") if "macOS" in system else "linux"
BASE = {"windows": 0x140000000, "linux": 0}.get(kind, 0x100000000)
def find(n): return next(iter(glob.glob(f"{where}/**/{n}", recursive=True)), None)
names = find(kind + ".names.gz") or sys.exit(f"no {kind}.names.gz in {where}")
rows = [(int(a, 16), n) for a, _, n in (l.rstrip("\n").split(" ", 2) for l in gzip.open(names, "rt", errors="replace"))]
starts = [a for a, _ in rows]
said = open(find(kind + ".txt")).read().split() if find(kind + ".txt") else ["?", "?"]
build = re.search(r"build[=: ]+(\w+)", text)
if build and build.group(1) != said[-1]: print(f"!! the report is from build {build.group(1)}, these symbols are of {said[-1]}: the names below are wrong\n")
def lines(addr):
    f = find(kind + ".program") or next(iter(glob.glob(f"{where}/**/{kind}.dSYM/Contents/Resources/DWARF/*", recursive=True)), None)
    for t in (["llvm-symbolizer", "-C", "-e"], ["addr2line", "-Cfie"]):
        if f and shutil.which(t[0]):
            o = subprocess.run([*t, f, hex(addr)], capture_output=True, text=True).stdout.strip().split("\n")
            if len(o) > 1 and "??" not in o[0]: return [f"{o[i]}  {os.path.basename(o[i + 1])}" for i in range(0, len(o) - 1, 2)]
    return None
for l in text.split("\n"):
    m = re.search(r"\bapp\+([0-9a-f]+)", l)
    if not m: print(l); continue
    a = BASE + int(m.group(1), 16); i = bisect.bisect_right(starts, a) - 1
    got = lines(a) or [f"{rows[i][1]} +{a - rows[i][0]:x}" if i >= 0 else "?"]
    print(f"{l.strip():<18} {got[0]}"); [print(f"{'':<18}   in {q}") for q in got[1:]]
