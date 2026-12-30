#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.1"]
# ///
"""uv run tools/city_golf.py london-on > src/golf_places.inc

Cart paths of golf courses and rows of parked carts by the clubhouses, for
src/golf.h. From OpenStreetMap ways with golf=cartpath or golf=path, as
tools/city_fetch.py saved them. Metres east and south of the pack origin.
"""
import json, math, sys
from collections import defaultdict
from pathlib import Path

from shapely import LineString, Point, Polygon, STRtree, unary_union

from city_signs import Pack, ROOT

city = sys.argv[1]
c = Pack(city)
# Way of the building a row stands by, the largest one of a course by default. Read off names in the map and the City's aerial photographs of 2026.
CLUB = {124951239: 781151377}
GAP, HALF_L, HALF_W = 1.55, 1.19, .60  # between carts in a row, their half length and width
OUT = 1.75  # middle of a parked cart from the middle of the path: these are drawn six metres wide, and beyond that comes a kerb

E = {}
for f in sorted((Path(ROOT) / "citydata" / city).glob("*_*.json")):
    for e in json.load(open(f)): E[e["type"], e["id"]] = e
xy = lambda e: [c.xy(g["lat"], g["lon"]) for g in e["geometry"]]
ways, courses, houses, roads = [], [], [], []
for (k, i), e in E.items():
    t = e.get("tags", {})
    if t.get("leisure") == "golf_course":
        parts = [xy(m) for m in e["members"] if m.get("role") == "outer" and m.get("geometry")] if k == "relation" else [xy(e)]
        for p in parts:
            if len(p) > 3 and Polygon(p).is_valid: courses.append((i, t.get("name", ""), Polygon(p)))
    if k != "way" or not e.get("geometry"): continue
    if t.get("golf") in ("cartpath", "path") and t.get("tunnel", "no") == "no" and t.get("bridge", "no") == "no" and len(e["geometry"]) > 1: ways.append(xy(e))
    if "building" in t and len(e["geometry"]) > 3: houses.append((i, Polygon(xy(e)).buffer(0)))
    if t.get("highway") in ("primary", "secondary", "tertiary", "residential", "unclassified", "trunk", "motorway"): roads.append(LineString(xy(e)))

# cut at every point two ways share, then join what only runs on
key = lambda p: (round(p[0], 1), round(p[1], 1))
times = defaultdict(int)
for w in ways:
    for j, p in enumerate(w): times[key(p)] += 1 if 0 < j < len(w) - 1 else 2
runs = []
for w in ways:
    a = 0
    for j in range(1, len(w)):
        if j == len(w) - 1 or times[key(w[j])] > 1: runs.append([key(p) for p in w[a:j + 1]]); a = j
again = True
while again:
    again, ends = False, defaultdict(list)
    for j, r in enumerate(runs): ends[r[0]].append(j); ends[r[-1]].append(j)
    for p, js in ends.items():
        if len(js) != 2 or js[0] == js[1]: continue
        a, b = runs[js[0]], runs[js[1]]
        if a[-1] != p: a = a[::-1]
        if b[0] != p: b = b[::-1]
        runs = [r for j, r in enumerate(runs) if j not in js] + [a + b[1:]]
        again = True
        break
# only nets long enough to drive about on
top = {}
def root(p):
    while top.get(p, p) != p: p = top[p]
    return p
for r in runs: top[root(r[0])] = root(r[-1])
far = defaultdict(float)
for r in runs: far[root(r[0])] += LineString(r).length
x1, z1 = c.x0 + c.nx * 256, c.z0 + c.nz * 256
runs = [r for r in runs if far[root(r[0])] > 150 and LineString(r).length > 1 and all(c.x0 < p[0] < x1 and c.z0 < p[1] < z1 for p in r)]
lines = [LineString(r) for r in runs]
walls = STRtree([h for _, h in houses]); ht = [h for _, h in houses]; streets = unary_union(roads)

print("// Written by tools/city_golf.py from OpenStreetMap (ODbL): cart paths of the golf courses, and rows of carts by the clubhouses. Included twice by golf.h.")
print("#ifdef GOLF_ROWS  // first cart, metres to the next, how many, way they face")
for i, name, area in courses:
    inside = [(h.area, j, h) for j, h in houses if area.buffer(15).contains(h.centroid)]
    if not inside: continue
    club = next((h for a, j, h in inside if j == CLUB.get(i)), max(inside)[2] if max(inside)[0] > 180 else None)
    if club is None: continue
    best = None
    for l in lines:
        if l.distance(club) > 90: continue
        n = max(1, int(l.length / 2))
        for q in range(n):
            s = l.length * q / n
            p = l.interpolate(s); d = p.distance(club)
            for side in (1, -1):
                for want in (8, 6, 4):
                    L = (want - 1) * GAP
                    if s + L > l.length: continue
                    e = l.interpolate(s + L); u = (e.x - p.x, e.y - p.y); m = math.hypot(*u)
                    if m < L * .985: continue  # in a bend
                    u = (u[0] / m, u[1] / m); v = (-u[1] * side, u[0] * side)
                    a = (p.x + v[0] * OUT, p.y + v[1] * OUT)
                    box = LineString([a, (a[0] + u[0] * L, a[1] + u[1] * L)]).buffer(HALF_L + .5, cap_style=3)
                    if any(ht[k].distance(box) < .8 for k in walls.query(box.buffer(2))): continue
                    if streets.distance(box) < 12: continue
                    if any(o is not l and o.distance(box) < 1.2 for o in lines): continue
                    cost = d - 5 * want
                    if best is None or cost < best[0]: best = (cost, a, u, v, want, d)
    if not best: print(f"no row: {name}", file=sys.stderr); continue
    _, a, u, v, want, d = best
    print(f"{name or i}: {want} carts at {a[0]:.0f}, {a[1]:.0f}, {d:.0f} m from the house", file=sys.stderr)
    print(f"    {{{{{a[0]:.1f}f, {a[1]:.1f}f}}, {{{u[0] * GAP:.3f}f, {u[1] * GAP:.3f}f}}, {want}, {math.degrees(math.atan2(-v[1], -v[0])):.0f}}},")
print("#else  // decimetres, x and z by turns; NIL ends a path. Paths that begin or end at one point meet there")
total = 0
for r in runs:
    s = LineString(r).simplify(.25); total += s.length
    q = [round(v * 10) for p in s.coords for v in p]
    print("    " + ", ".join(map(str, q)) + ", NIL,")
print("#endif")
print(f"{len(runs)} paths, {total / 1000:.1f} km", file=sys.stderr)
