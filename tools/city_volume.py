#!/usr/bin/env python3
"""How many cars a day each street has, out of the City's counts (Traffic Volumes, tools/city_open.py fetches them). city_bake.py does it near its end; by itself this writes them into the pack that is there:

  python3 tools/city_volume.py london-on [other.city]

One line in the text part: cars=road tens;... for the roads somebody counted, or that run on under the same name from one that was; tens of cars a day that go over this road, so each
half of a divided one has its share. Older games do not read it. The others get their number in the game, see TownRoad::day in src/city_pack.h.
"""
import json, math, os, sys
from collections import Counter, defaultdict
from city_signs import ROOT, Pack

CELL, LIKE = 20, .35  # metres; sine of the angle between the count and the road
MOST = 13000  # cars a day on a lane: one count of the City has a zero too many, and a ramp beside a big road is not that road


def along(p, step):
    """Points every so many metres with the way the line goes there."""
    o = []; left = step / 2
    for a, b in zip(p, p[1:]):
        d = math.dist(a, b)
        while left <= d and d > 0:
            u = left / d; o.append((a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u, (b[0] - a[0]) / d, (b[1] - a[1]) / d)); left += step
        left -= d
    return o


def near(grid, x, z, r):
    i, j, k = int(x // CELL), int(z // CELL), int(r // CELL) + 1
    return [q for a in range(i - k, i + k + 1) for b in range(j - k, j + k + 1) for q in grid.get((a, b), ()) if math.hypot(q[0] - x, q[1] - z) < r]


def volumes(roads, lines):
    """lines: (points, cars a day). Returns {road: cars a day over it}, and which of them were counted."""
    grid = defaultdict(list); half = defaultdict(list); got = {}
    for p, v in lines:
        for q in along(p, 8): grid[int(q[0] // CELL), int(q[1] // CELL)].append((*q, v))
    for i, r in enumerate(roads):
        size = sum(math.dist(a, b) for a, b in zip(r["p"], r["p"][1:])); r["mids"] = along(r["p"], max(6, size / 4)); l = []
        for x, z, u, w in r["mids"]:
            k = [q for q in near(grid, x, z, max(9, r["hw"] + 5)) if abs(q[2] * w - q[3] * u) < LIKE]
            if k: l.append(min(k, key=lambda q: math.hypot(q[0] - x, q[1] - z))[4])
        if l and 2 * len(l) >= len(r["mids"]) and sorted(l)[len(l) // 2] <= MOST * max(1, r["f"] + r["b"]) * (1 if r["f"] and r["b"] else 2): got[i] = sorted(l)[len(l) // 2]
        if r["name"] and not (r["f"] and r["b"]):
            s = 1 if r["f"] else -1
            for x, z, u, w in r["mids"]: half[int(x // CELL), int(z // CELL)].append((x, z, u * s, w * s, r["name"]))
    counted = set(got); at = defaultdict(list)
    for i, r in enumerate(roads):
        for n in r["ends"]: at[n, r["name"], r["rank"]].append(i)
    todo = list(got)
    for i in todo:  # the first to arrive is the nearest in pieces
        for n in roads[i]["ends"]:
            for j in at[n, roads[i]["name"], roads[i]["rank"]] if roads[i]["name"] else ():
                if j not in got: got[j] = got[i]; todo.append(j)
    for i in got:
        r = roads[i]; s = 1 if r["f"] else -1
        if not (r["f"] and r["b"]) and r["name"] and any(q[4] == r["name"] and q[2] * u * s + q[3] * w * s < -.8 for x, z, u, w in r["mids"] for q in near(half, x, z, 45)): got[i] /= 2
    return got, counted


def put(name, path=None):
    p = f"{ROOT}/citydata/{name}/open/volume.json"
    if not os.path.exists(p): return print("no volumes of cars: tools/city_open.py gets them")
    c = Pack(name); path = path or f"{ROOT}/cities/{name}.city"
    with open(p) as f: lines = [([c.xy(*q) for q in l], t["VolumeCount"]) for t, l in json.load(f) if t.get("VolumeCount") and len(l) > 1]
    got, counted = volumes(c.roads, lines)
    c.retell("cars", [("cars", "".join(f"{i} {max(1, round(v / 10))};" for i, v in sorted(got.items())))]); c.save({}, path)
    print(path, len(counted), "roads counted,", len(got) - len(counted), "that run on from one, of", len(c.roads), dict(Counter(c.roads[i]["rank"] for i in got)))


if __name__ == "__main__": put(*sys.argv[1:])
