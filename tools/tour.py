#!/usr/bin/env python3
"""The same tour of the city every time: how long pictures take, where the time goes, what they look like. Linux, never opens a window.

  tools/tour.py times [name ...]      frame times and what they are made of, into build/tour/<label>.jsonl
  tools/tour.py pictures [name ...]   one picture of each place, into build/tour/<label>/
  tools/tour.py parts [name ...]      each place again and again, every time with one part left out
  tools/tour.py half [name ...]       as times, with a quarter of the points
  tools/tour.py wide [name ...]       as times, 5120 x 1440 on one wide screen; the game draws 4.2 million points of it at most
  tools/tour.py screen [name ...]     the same as the window does it at 120 Hz: sharpness and beat follow the card
  tools/tour.py fast [name ...]       as screen, with the option Picture on FAST, SOFTER
  tools/tour.py vr [name ...]         both eyes of a make-believe headset, 1000, 1300, 1600 and 2000 points across an eye, and beside them the plain picture
  tools/tour.py three [name ...]      three screens of 1920 x 1080
  tools/tour.py table FILE [FILE]     prints what times wrote; two files side by side: before and after
  tools/tour.py hitches FILE          every picture over 25 ms and what it was busy with

--bin PROGRAM (build/vm/gridlock)  --label NAME (now)  --run "WORDS" put before the game, for instance a queue for the machine
Frame times mean something only while nothing else runs, and only beside others taken with the card as hot: the line "card" tells. The same program differs by 2%
from one run to the next, in the woods by 12%. Stops while somebody plays (forest-city).
"""
import argparse, collections, json, os, re, shlex, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build/tour"
SUMMER, SNOWY = "day 2026 7 15", "day 2027 1 20"
RAIN, SNOW = "0:air=.8,0,.1,1,0,16", "0:air=.6,1,.15,1,1,-5"
DRIVE = "0:lane 0.1:ride=1 0.2-99:clear=16,1 0.2-99:cruise=%g"  # nobody in his way, or he would plough through them with the police behind him
FLY = "0:ride=%d 0.1-4:glide=%g,%g,%g,200 4-99:glide=%g,%g,%g,%g"  # from the ground: put into the air he would fall to his death
HELI, PLANE = 12, 13
# name: day, hour, x, up, z, yaw, script, seconds (measured from the fifth on)
STOPS = {
    "downtown-stand": (SUMMER, 13, 0, 0, 0, 160, "", 17),
    "downtown-walk": (SUMMER, 13, 113, 0, 297, -110, "0.5-99:w", 25),
    "downtown-drive": (SUMMER, 13, 0, 0, 0, 0, DRIVE % 12, 35),
    "downtown-night-stand": (SUMMER, 22.5, 0, 0, 0, 160, "", 17),
    "downtown-night-drive": (SUMMER, 22.5, 0, 0, 0, 0, DRIVE % 12, 35),
    "downtown-rain-drive": (SUMMER, 13, 0, 0, 0, 0, RAIN + " " + DRIVE % 12, 35),
    "downtown-rain-night": (SUMMER, 22.5, 113, 0, 297, -110, RAIN, 17),
    "downtown-snow-drive": (SNOWY, 13, 0, 0, 0, 0, SNOW + " " + DRIVE % 12, 35),
    "richmond-drive": (SUMMER, 13, -78, 0, -350, 0, DRIVE % 12, 35),
    "richmond-walk": (SUMMER, 13, -118, 0, -800, -90, "0.5-99:w", 20),
    "richmond-night-drive": (SUMMER, 22.5, -78, 0, -350, 0, DRIVE % 12, 35),
    "old-east-drive": (SUMMER, 13, 1500, 0, -420, 0, DRIVE % 12, 30),
    "old-east-walk": (SUMMER, 17, 1500, 0, -420, 0, "0.5-99:w", 20),
    "wortley-walk": (SUMMER, 13, -330, 0, 2060, 90, "0.5-99:w", 20),
    "wortley-lights": ("day 2026 12 18", 19, -330, 0, 2060, 90, "0.5-99:w", 17),
    "masonville-drive": (SUMMER, 13, -2100, 0, -4600, 0, DRIVE % 14, 30),
    "suburb-stand": (SUMMER, 13, -4300, 0, 4500, 30, "", 17),
    "suburb-drive": (SUMMER, 13, -4300, 0, 4500, 30, DRIVE % 13, 30),
    "suburb-snow-drive": (SNOWY, 16, -4300, 0, 4500, 30, SNOW + " " + DRIVE % 13, 30),
    "university-walk": (SUMMER, 13, -1918, 0, -2690, -90, "0.5-99:w", 20),
    "highway-drive": (SUMMER, 13, 2400, 0, 7550, -50, DRIVE % 30, 35),
    "woods-walk": (SUMMER, 13, 2300, 0, 7000, 0, "0.5-99:w 1-99:look=30,0", 17),
    "woods-dusk": (SUMMER, 21.4, 2300, 0, 7000, 0, "0.5-99:w 1-99:look=30,0", 17),  # the sun shines through the whole wood: its shadows once took 22 ms
    "field-stand": (SUMMER, 13, -2000, 0, 12500, 0, "", 15),
    # a Friday: sixteen cars race, the benches are full, all lamps burn. From the benches and from beside the pit wall
    "speedway-night-stands": ("day 2026 7 17", 21.6, -13622, 6, 5900, 180, "", 30),
    "speedway-night-track": ("day 2026 7 17", 21.6, -13662, 0, 5925, 0, "", 30),
    "queens-drive": (SUMMER, 13, 480, 0, -358, 160, DRIVE % 12, 30),  # cars at both kerbs
    # what makes a game stumble, one after the other: the map, the menu, an explosion, a house that falls, a clip, somewhere else at once
    "events": (SUMMER, 13, 0, 0, 0, 160, "6:m 8:esc 10:esc 12:esc 14:put=1,12,3,0,0 15:wreck=1 18:raze=25 22:y 26:at=-4300,4500,30 30:hour=22.5 33:at=113,297,-110", 38),
    "air-takeoff": (SUMMER, 13, 7700, 0, -6085, 49, "0:ride=13 0.05-10:glide=7960,-5786,.1,40 10-99:glide=10500,-2860,400,62", 40),
    "air-low": (SUMMER, 13, -1500, 0, 500, 0, FLY % (HELI, -1300, 350, 70, 2600, -500, 70, 45), 45),
    "air-low-night": (SUMMER, 22.5, -1500, 0, 500, 0, FLY % (HELI, -1300, 350, 70, 2600, -500, 70, 45), 45),
    "air-high": (SUMMER, 13, -6430, 0, 4602, 0, FLY % (PLANE, -6000, 4300, 600, 5000, -3500, 600, 60), 45),
    "air-high-night": (SUMMER, 22.5, -6430, 0, 4602, 0, FLY % (PLANE, -6000, 4300, 600, 5000, -3500, 600, 60), 45),
    "air-fast": (SUMMER, 13, -6430, 0, 4602, 0, FLY % (PLANE, -6100, 4300, 150, 5500, -4500, 150, 110), 45),
}
OFF = {"shadows": 1, "people": 2, "cars": 4, "leaves": 8, "depth first": 16, "screen reflections": 32, "contact shade, bloom": 64, "props": 128, "far tiles": 256,
       "HUD": 512, "glass": 1024, "far shadows": 2048, "stars": 4096}


def takes(names, w=1920, h=1080, off=0, how="0,1", more="", tail=""):
    for n in names:
        day, hour, x, up, z, yaw, script, secs = STOPS[n]
        yield secs, "%s\nplay %s %d %d %g %g %g %g %g %g 60 0:free 0:heat=0 0:karma=0 0:without=%d %s%s 5-%g:bench=%s" % (day, n + tail, w, h, hour, x, up, z, yaw, secs, off, more, script, secs, how)


# Whoever plays comes first: not begun while he does, and stopped as soon as he starts.
# While the screens sleep the driver of NVIDIA holds the card at 708 MHz, and everything takes three times as long. Somebody who computes a little,
# here 64 KB of nothing ten times a second, lifts that (to P2: the memory a tenth slower than in play) and changes no setting.
AWAKE = """
import ctypes, time
c, d, x, p, n = ctypes.CDLL("libcuda.so.1"), ctypes.c_int(), ctypes.c_void_p(), ctypes.c_uint64(), ctypes.c_size_t(1 << 16)
c.cuInit(0), c.cuDeviceGet(ctypes.byref(d), 0), c.cuCtxCreate_v2(ctypes.byref(x), 0, d), c.cuMemAlloc_v2(ctypes.byref(p), n)
while True: c.cuMemsetD8_v2(p, 0, n), c.cuCtxSynchronize(), time.sleep(.1)
"""
GUARD = """
plays() { local p; for p in $(pgrep -x forest-city); do grep -qz '^GRIDLOCK_SHOTS=' /proc/$p/environ 2>/dev/null || return 0; done; return 1; }  # a film run of that name is not him
plays && { echo 'somebody plays' >&2; exit 3; }
nvidia-smi --query-gpu=clocks.sm,temperature.gpu,utilization.gpu,clocks.mem --format=csv,noheader,nounits -lms 1000 > "$CLOCKS" 2>/dev/null & N=$!
python3 -c "$AWAKE" 2>/dev/null & A=$!; sleep 3
%s & G=$!
while kill -0 $G 2>/dev/null; do plays && { kill $G; echo 'somebody plays' >&2; kill $N $A; exit 3; }; sleep 2; done
wait $G; R=$?; kill $N $A 2>/dev/null; exit $R
"""


def card(log):
    """Speed and heat of the card while it ran, and what others had of it: a hot card and a film in the browser cost a fifth."""
    q = [l.split(",") for l in log.read_text(errors="replace").splitlines() if re.fullmatch(r"[\d., ]+", l) and l.count(",") == 3]
    q = [[float(v) for v in l] for l in q]
    busy = sorted((l for l in q if l[2] > 60), key=lambda l: l[0])
    return "card %.0f MHz (%.0f to %.0f), memory %.0f, up to %.0f degrees" % (busy[len(busy) // 2][0], busy[0][0], busy[-1][0], busy[len(busy) // 2][3], max(l[1] for l in busy)) if busy else "card: unknown"


def play(a, lists, sink):
    """Runs them a few minutes at a time, so that others get their turn at the machine."""
    part, all_, secs = [], [], 0
    for s, l in lists:
        if part and secs + s > a.minutes * 60:
            all_.append(part)
            part, secs = [], 0
        part.append(l)
        secs += s + 3
    all_ += [part] if part else []
    bin_ = str(Path(a.bin).resolve())
    for i, part in enumerate(all_):
        f, saves = OUT / ("%s.%d.list" % (a.label, i)), OUT / "saves" / a.label
        saves.mkdir(parents=True, exist_ok=True)
        for old in saves.glob("*.txt"):  # the game keeps the camera he had last, and the next tour would be seen from another seat
            old.unlink()
        f.write_text("\n".join(part) + "\n")
        env = dict(os.environ, GRIDLOCK_SHOTS=str(f), GRIDLOCK_SAVES=str(saves), HEAVY="alone", CLOCKS=str(OUT / (a.label + ".clocks")), AWAKE=AWAKE)
        (OUT / (a.label + ".clocks")).write_text("")
        guard = GUARD % shlex.quote(bin_)
        r = subprocess.run(shlex.split(a.run) + ["bash", "-c", guard], env=env, cwd=ROOT, stderr=subprocess.PIPE, text=True)
        (OUT / ("%s.%d.log" % (a.label, i))).write_text(r.stderr)
        got = [q[6:] for q in r.stderr.splitlines() if q.startswith("bench ")]
        if sink:
            with sink.open("a") as o:
                o.writelines(q + "\n" for q in got)
        print("part %d of %d: %d results, exit %d, %s" % (i + 1, len(all_), len(got), r.returncode, card(OUT / (a.label + ".clocks"))), flush=True)
        if r.returncode:
            sys.exit(r.stderr[-1500:])


def read(f):
    return [json.loads(l) for l in Path(f).read_text().splitlines() if l.strip()]


def table(files):
    sets = [read(f) for f in files]
    print("%-22s %7s %6s %6s %6s %4s %5s | %-13s %-13s %5s | %5s %6s %6s %6s" % ("place", "median", "95%", "99%", "worst", ">25", ">11.1", "cpu med/95", "card med/95", "card%", "calls", "ktris", "KB/pic", "meshMB"))
    for i, q in enumerate(sets[0]):
        for s in sets:
            m = q if s is sets[0] else next((r for r in s if (r["name"], r["off"], r["w"]) == (q["name"], q["off"], q["w"])), None)
            if m:
                a, c, g = m["all"], m["cpu"], m["card"]
                print("%-22s %7.1f %6.1f %6.1f %6.1f %4d %4.0f%% | %5.1f %6.1f  %5.1f %6.1f  %4.0f%% | %5.0f %6.0f %6.0f %6.0f" % (
                    m["name"] if m is q else "  after", a[0], a[1], a[2], a[3], len(m["hitches"]), m["over"] * 100, c[0], c[1], g[0], g[1], m["bycard"] * 100, m["calls"], m["ktris"], m["sent"], m["meshMB"]) + ("  sharpness %.2f, every beat %.0f%%, resized %d times, lite %.0f%%" % (m["sharp"], m["everybeat"] * 100, m["resized"], m.get("lite", 0) * 100) if "everybeat" in m else ""))


def split(files, key, top):
    """Average ms of every pass or part, places across."""
    for f in files:
        rs = read(f)
        ms = collections.defaultdict(dict)
        for i, r in enumerate(rs):
            for k, v in r[key].items():
                ms[k][i] = v[0] if isinstance(v, list) else v
        print("%-42s" % key + " ".join("%8s" % "".join(w[:3] for w in r["name"].split("-"))[:8] for r in rs))
        for k in sorted(ms, key=lambda k: -sum(ms[k].values()))[:top]:
            print("%-42s" % k[:42] + " ".join("%8.2f" % ms[k].get(i, 0) for i in range(len(rs))))


def hitches(files):
    by = collections.defaultdict(lambda: [0, 0.0])
    for f in files:
        for r in read(f):
            for h in r["hitches"]:
                print("%-22s t %5.1f  %5.1f ms  cpu %5.1f  card %5.1f  %s" % (r["name"], h["t"], h["ms"], h["cpu"], h["card"], ", ".join("%s %.1f" % (n, m) for m, n in h["part"][:4])))
                k = h["part"][0][1] if h["part"] and h["cpu"] > h["ms"] * .6 else "the card"
                by[k][0] += 1
                by[k][1] += h["ms"]
    for k, v in sorted(by.items(), key=lambda q: -q[1][0]):
        print("%4d  %s, %.0f ms on average" % (v[0], k, v[1] / v[0]))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("what", choices=["times", "pictures", "parts", "half", "wide", "screen", "fast", "vr", "three", "table", "passes", "work", "hitches"])
    p.add_argument("names", nargs="*")
    p.add_argument("--bin", default=str(ROOT / "build/vm/gridlock"))
    p.add_argument("--label", default="now")
    p.add_argument("--run", default="")
    p.add_argument("--minutes", type=float, default=4)
    a = p.parse_args()
    if a.what == "table":
        return table(a.names)
    if a.what == "hitches":
        return hitches(a.names)
    if a.what in ("passes", "work"):
        return split(a.names, "passes" if a.what == "passes" else "parts", 45)
    names = a.names or list(STOPS)
    OUT.mkdir(parents=True, exist_ok=True)
    if a.what == "pictures":
        to = OUT / a.label
        to.mkdir(exist_ok=True)
        lists = []
        for n in names:
            day, hour, x, up, z, yaw, script, secs = STOPS[n]
            at = secs * .6
            lists.append((at + 2, "%s\nplay %s 1920 1080 %g %g %g %g %g %g 60 0:real 0:free 0:heat=0 0:karma=0 %s %.2f:snap" % (day, to / (n + ".ppm"), hour, x, up, z, yaw, at + .1, script, at)))
        return play(a, lists, None)
    sink = OUT / (a.label + ".jsonl")
    sink.unlink(missing_ok=True)
    if a.what == "parts":
        for n in names:
            STOPS[n] = (*STOPS[n][:7], min(STOPS[n][7], 17))
        lists = [t for n in names for k in [0, *OFF.values()] for t in takes([n], off=k)]
    elif a.what == "vr":  # the headset stays on until the program ends, so the plain ones come first
        a.minutes = 60
        names = a.names or ["downtown-stand", "downtown-drive", "richmond-drive", "downtown-night-drive", "downtown-rain-drive", "downtown-walk"]
        lists = [t for wide in (0, 1000, 1300, 1600, 2000) for t in takes(names, more="0:vr=0,0,0,0,0,0,%d " % wide if wide else "", tail="-%d" % wide if wide else "")]
    elif a.what == "three":
        a.minutes = 60
        lists = takes(names, w=5760, h=1080, more="0:screens=10,1 ")
    else:
        lists = takes(names, **{"half": dict(w=960, h=540), "wide": dict(w=5120, h=1440), "screen": dict(w=5120, h=1440, how="120,0,1"), "fast": dict(w=5120, h=1440, how="120,0,3")}.get(a.what, {}))
    play(a, lists, sink)
    table([sink])


main()
