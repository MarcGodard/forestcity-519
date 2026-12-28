#!/usr/bin/env python3
"""Compares src/heaven.h with JPL Horizons (sun, moon, planets) and the US Naval Observatory (stars, rise and set).

  python3 tools/sky_check.py <folder for the answers>     asks each only once
"""
import datetime as dt, json, math, os, re, subprocess, sys, urllib.parse, urllib.request

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
keep = sys.argv[1]
os.makedirs(keep, exist_ok=True)
exe = keep + "/sky_check"
subprocess.run(["g++", "-std=c++17", "-O2", "-w", "-I" + root, root + "/tools/sky_check.cpp", root + "/src/heaven.cpp", "-lz", "-o", exe], check=True)
LAT, LON = 42.98, -81.25


def ask(name, url):
    f = f"{keep}/{name}.txt"
    if not os.path.exists(f):
        r = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (compatible; python-urllib)"})
        open(f, "wb").write(urllib.request.urlopen(r, timeout=60).read())
    return open(f).read()


def run(lines):
    return [l.split() for l in subprocess.run([exe], input="\n".join(lines) + "\n", capture_output=True, text=True, check=True).stdout.splitlines()]


def off(a1, h1, a2, h2):
    a1, h1, a2, h2 = (math.radians(x) for x in (a1, h1, a2, h2))
    v = lambda a, h: (math.cos(h) * math.sin(a), math.cos(h) * math.cos(a), math.sin(h))
    return math.degrees(2 * math.asin(min(1, math.dist(v(a1, h1), v(a2, h2)) / 2)))


day = lambda d: (d.date() - dt.date(1970, 1, 1)).days
WHEN = [dt.datetime(2026, 12, 26, 2), dt.datetime(2026, 3, 3, 11), dt.datetime(2026, 6, 21, 3, 30), dt.datetime(2027, 8, 13, 5), dt.datetime(2030, 10, 5, 9)]
BODY = [("sun", 10), ("moon", 301), ("mercury", 199), ("venus", 299), ("mars", 499), ("jupiter", 599), ("saturn", 699)]
print("JPL Horizons, seen from the city, without air. off: how far beside it the game has it")
worst = 0
for t in WHEN:
    got = run([f"at {day(t)} {t.hour + t.minute / 60} {LAT} {LON}"])
    for (name, code), g in zip(BODY, got):
        q = {"format": "text", "COMMAND": f"'{code}'", "CENTER": "'coord@399'", "COORD_TYPE": "GEODETIC", "SITE_COORD": f"'{LON},{LAT},0.25'", "TLIST": f"'{t:%Y-%m-%d %H:%M}'", "QUANTITIES": "'4,9,10,13,14,15'", "CSV_FORMAT": "YES"}
        s = ask(f"{name}-{t:%Y%m%d%H%M}", "https://ssd.jpl.nasa.gov/api/horizons.api?" + urllib.parse.urlencode(q))
        r = [x.strip() for x in re.search(r"\$\$SOE\n(.*)\n", s).group(1).split(",")]
        az, up, mag, lit, size = float(r[3]), float(r[4]), float(r[5]), r[7], float(r[8])
        d = off(az, up, float(g[1]), float(g[2]))
        worst = max(worst, d)
        print(f"{t:%Y-%m-%d %H:%M} UT {name:8} JPL az {az:9.4f} up {up:8.4f} mag {mag:6.2f} lit {float(lit):5.1f}% {size:7.1f}\"   game {float(g[1]):9.4f} {float(g[2]):8.4f} {float(g[3]):6.2f} {float(g[4]) * 100:5.1f}% {float(g[5]):7.1f}\"   off {d:.4f}")
        if name == "moon":
            print(f"{'':21}its middle as seen from here / from the sun: JPL {r[9]} {r[10]} / {r[11]} {r[12]}   game {' '.join(got[-1][1:])}")
print(f"farthest off: {worst:.4f} degrees\n")

STARS = {"Dubhe": (165.93196, 61.75103), "Alkaid": (206.88516, 49.31327), "Betelgeuse": (88.79294, 7.40706), "Rigel": (78.63447, -8.20164), "Sirius": (101.28716, -16.71612), "Polaris": (37.95456, 89.26411),
         "Vega": (279.23473, 38.78369), "Capella": (79.17233, 45.99799), "Aldebaran": (68.98016, 16.50930), "Arcturus": (213.91530, 19.18241), "Deneb": (310.35798, 45.28034), "Regulus": (152.09296, 11.96721)}
print("US Naval Observatory: stars, without air")
worst = 0
for t in WHEN:
    s = json.loads(ask(f"stars-{t:%Y%m%d%H%M}", f"https://aa.usno.navy.mil/api/celnav?date={t:%Y-%m-%d}&time={t:%H:%M:%S}&coords={LAT},{LON}"))
    for q in s["properties"]["data"]:
        if q["object"].title() not in STARS:
            continue
        ra, de = STARS[q["object"].title()]
        g = run([f"star {day(t)} {t.hour + t.minute / 60} {LAT} {LON} {ra} {de}"])[0]
        a = q["almanac_data"]
        d = off(a["zn"], a["hc"], float(g[2]), float(g[3]))
        worst = max(worst, d)
        print(f"{t:%Y-%m-%d %H:%M} UT {q['object']:10} USNO az {a['zn']:9.4f} up {a['hc']:8.4f}   game {float(g[2]):9.4f} {float(g[3]):8.4f} mag {g[4]} B-V {g[5]}   off {d:.4f}")
print(f"farthest off: {worst:.4f} degrees\n")

print("US Naval Observatory: rise and set, clocks of London")
clock = lambda m: "  -  " if float(m) < 0 else f"{int(float(m) + .5) // 60:02}:{int(float(m) + .5) % 60:02}"
for d, z in ((dt.datetime(2026, 12, 25), -5), (dt.datetime(2026, 3, 20), -4), (dt.datetime(2026, 6, 21), -4), (dt.datetime(2026, 9, 26), -4), (dt.datetime(2027, 8, 12), -4)):
    s = json.loads(ask(f"rise-{d:%Y%m%d}", f"https://aa.usno.navy.mil/api/rstt/oneday?date={d:%Y-%m-%d}&coords={LAT},{LON}&tz={z}"))["properties"]["data"]
    g = run([f"rise {day(d)} {z} {LAT} {LON}"])
    p = lambda k, w: next((x["time"] for x in s[k] if x["phen"] == w), "  -  ")
    print(f"{d:%Y-%m-%d}  sun USNO {p('sundata', 'Rise')} {p('sundata', 'Set')} game {clock(g[0][0])} {clock(g[0][1])}   moon USNO {p('moondata', 'Rise')} {p('moondata', 'Set')} game {clock(g[1][0])} {clock(g[1][1])}")


def eclipse(name, d, h0, h1):
    r = [[float(x) for x in l] for l in run([f"ecl {day(d)} {h0} {h1} {LAT} {LON}"]) if l[0] != "end"]
    return r


print("\nEclipses, UT")
r = eclipse("moon", dt.datetime(2025, 3, 14), 3, 11)
hm = lambda h: f"{int(h):02}:{(h % 1) * 60:04.1f}"
inn = [x[0] for x in r if x[3] < x[4] - 1]
part = [x[0] for x in r if x[3] < x[4] + 1]
print(f"moon 2025-03-14: partial {hm(part[0])} to {hm(part[-1])}, total {hm(inn[0])} to {hm(inn[-1])}  (NASA: 05:09.7 to 08:47.9, 06:26.1 to 07:31.4)")
r = eclipse("sun", dt.datetime(2024, 4, 8), 17, 21)
c = [x for x in r if x[1] > 0]
m = max(c, key=lambda x: x[1])
print(f"sun 2024-04-08: {hm(c[0][0])} to {hm(c[-1][0])}, most at {hm(m[0])}: {m[1] * 100:.1f}% covered, {m[5]:.1f} degrees up")
