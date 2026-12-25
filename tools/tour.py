#!/usr/bin/env python3
"""The same tour of the city every time: how long pictures take, where the time goes, what they look like. Linux, never opens a window.

  tools/tour.py times [name ...]      frame times and what they are made of, into build/tour/<label>.jsonl
  tools/tour.py pictures [name ...]   one picture of each place, into build/tour/<label>/
  tools/tour.py parts [name ...]      each place again and again, every time with one part left out
  tools/tour.py half [name ...]       as times, with a quarter of the points
  tools/tour.py table FILE [FILE]     prints what times wrote; two files side by side: before and after
  tools/tour.py hitches FILE          every picture over 25 ms and what it was busy with

--bin PROGRAM (build/vm/gridlock)  --label NAME (now)  --run "WORDS" put before the game, for instance a queue for the machine
Frame times mean something only while nothing else runs. Stops while somebody plays (forest-city).
"""
import argparse, collections, json, os, shlex, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build/tour"
SUMMER, SNOWY = "day 2026 7 15", "day 2027 1 20"
RAIN, SNOW = "0:air=.8,0,.1,1,0,16", "0:air=.6,1,.15,1,1,-5"
DRIVE = "0:lane 0.1:ride=1 0.2-99:clear=16,1 0.2-99:cruise=%g"  # nobody in his way, or he would plough through them with the police behind him
FLY = "0:ride=%d 0.05-99:glide=%g,%g,%g,%g"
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
    "old-east-drive": (SUMMER, 13, 1500, 0, -420, 0, DRIVE % 12, 30),
    "old-east-walk": (SUMMER, 17, 1500, 0, -420, 0, "0.5-99:w", 20),
    "masonville-drive": (SUMMER, 13, -2100, 0, -4600, 0, DRIVE % 14, 30),
    "suburb-stand": (SUMMER, 13, -4300, 0, 4500, 30, "", 17),
    "suburb-drive": (SUMMER, 13, -4300, 0, 4500, 30, DRIVE % 13, 30),
    "suburb-snow-drive": (SNOWY, 16, -4300, 0, 4500, 30, SNOW + " " + DRIVE % 13, 30),
    "university-walk": (SUMMER, 13, -1918, 0, -2690, -90, "0.5-99:w", 20),
    "highway-drive": (SUMMER, 13, 2400, 0, 7550, -50, DRIVE % 30, 35),
    "field-stand": (SUMMER, 13, -2000, 0, 12500, 0, "", 15),
    "air-takeoff": (SUMMER, 13, 7700, 0, -6085, 49, "0:ride=13 0.05-10:glide=7960,-5786,.1,40 10-99:glide=10500,-2860,400,62", 40),
    "air-low": (SUMMER, 13, -1400, 70, 250, 0, FLY % (HELI, 2600, -500, 70, 45), 45),
    "air-low-night": (SUMMER, 22.5, -1400, 70, 250, 0, FLY % (HELI, 2600, -500, 70, 45), 45),
    "air-high": (SUMMER, 13, -5000, 600, 3000, 0, FLY % (PLANE, 5000, -3500, 600, 60), 45),
    "air-high-night": (SUMMER, 22.5, -5000, 600, 3000, 0, FLY % (PLANE, 5000, -3500, 600, 60), 45),
    "air-fast": (SUMMER, 13, -4500, 150, 4500, 0, FLY % (PLANE, 5500, -4500, 150, 110), 45),
}
OFF = {"shadows": 1, "people": 2, "cars": 4, "leaves": 8, "depth first": 16, "screen reflections": 32, "contact shade, bloom": 64, "props": 128, "far tiles": 256,
       "HUD": 512, "glass": 1024, "far shadows": 2048}


def takes(names, w=1920, h=1080, off=0):
    for n in names:
        day, hour, x, up, z, yaw, script, secs = STOPS[n]
        yield secs, "%s\nplay %s %d %d %g %g %g %g %g %g 60 0:free 0:heat=0 0:karma=0 0:without=%d %s 5-%g:bench" % (day, n, w, h, hour, x, up, z, yaw, secs, off, script, secs)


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
        f, saves = OUT / ("%s.%d.list" % (a.label, i)), OUT / "saves"
        saves.mkdir(parents=True, exist_ok=True)
        f.write_text("\n".join(part) + "\n")
        env = dict(os.environ, GRIDLOCK_SHOTS=str(f), GRIDLOCK_SAVES=str(saves), HEAVY="alone")
        guard = "pgrep -x forest-city >/dev/null && { echo 'somebody plays' >&2; exit 3; }; exec " + shlex.quote(bin_)
        r = subprocess.run(shlex.split(a.run) + ["bash", "-c", guard], env=env, cwd=ROOT, stderr=subprocess.PIPE, text=True)
        (OUT / ("%s.%d.log" % (a.label, i))).write_text(r.stderr)
        got = [q[6:] for q in r.stderr.splitlines() if q.startswith("bench ")]
        if sink:
            with sink.open("a") as o:
                o.writelines(q + "\n" for q in got)
        print("part %d of %d: %d results, exit %d" % (i + 1, len(all_), len(got), r.returncode), flush=True)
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
                    m["name"] if m is q else "  after", a[0], a[1], a[2], a[3], len(m["hitches"]), m["over"] * 100, c[0], c[1], g[0], g[1], m["bycard"] * 100, m["calls"], m["ktris"], m["sent"], m["meshMB"]))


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
    p.add_argument("what", choices=["times", "pictures", "parts", "half", "table", "passes", "work", "hitches"])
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
        lists = [t for n in names for k in [0, *OFF.values()] for t in takes([n], off=k)]
    else:
        lists = takes(names, *((960, 540) if a.what == "half" else ()))
    play(a, lists, sink)
    table([sink])


main()
