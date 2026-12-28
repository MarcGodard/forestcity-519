#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.1", "numpy"]
# ///
"""Walk the overhead network of a pack. Optional CSV lists the sites in traffic order.

  uv run tools/city_wire_check.py london-on [other.city [sites.csv]]

Gaps are candidates, including stops with evidence of a buried feed. Test them
even if the baker has given the pole a riser. Distances in metres.
"""
import csv, json, math, os, struct, sys
from collections import Counter, defaultdict

import shapely as sh
from shapely import LineString, Point, Polygon, STRtree

from city_signs import ROOT, Pack, fixed
from city_wires import POLE, POLELAMP, crossings, footprints, ground
from city_feeds import LAMP, survey
from city_hardware import ARMS, GUY, RISER
from city_services import DROP, EAVE
from city_grid import FROM, TO, TOWER, STATION, TERMINAL, END_SINGLE


def middle(a, b):
    return (a[0] + b[0]) / 2, (a[1] + b[1]) / 2


def gaps(poles, adj):
    """Look along each open direction. Include the next pole of a row even
    if it's bare or has only a cross street attached."""
    pts = sorted(poles)
    tree = STRtree(sh.points(pts))
    def angle(p, q, r):
        return sum((a - b) * (c - b) for a, b, c in zip(q, p, r)) / (math.dist(p, q) * math.dist(p, r))
    found = {}
    for p in pts:
        if len(adj[p]) != 1: continue
        prev = next(iter(adj[p]))
        if p == prev: continue
        choices = []
        for i in tree.query(Point(p), predicate="dwithin", distance=130):
            q = pts[i]
            d = math.dist(p, q)
            if d < 6 or q in adj[p]: continue
            forward = -angle(p, q, prev)
            if forward < .94: continue
            turn = [angle(q, p, r) for r in adj[q] if r != q]
            if max(turn, default=0) > .66: continue
            facing = min(turn, default=0) < -.94
            if not facing and (forward < .98 or d > 78): continue
            choices.append((d * (1 + 4 * (1 - forward)), q, "facing" if facing else "branch" if turn else "empty"))
        if choices:
            _, q, kind = min(choices)
            found[tuple(sorted((p, q)))] = kind
    return found


def priority(c, name):
    file = f"{ROOT}/citydata/{name}/open/volume.json"
    counts = []
    if os.path.exists(file):
        with open(file) as f:
            counts = [(int(t["VolumeCount"]), LineString([c.xy(*q) for q in l])) for t, l in json.load(f)
                      if t.get("VolumeCount") and len(l) > 1]
    flow = STRtree([l for n, l in counts])
    roads = [r for r in c.roads if not r["tunnel"]]
    streets = STRtree([LineString(r["p"]) for r in roads])
    def near(p):
        pt = Point(p)
        i = streets.nearest(pt)
        r = roads[i]
        close = streets.geometries[i].distance(pt) < r["hw"] + 17
        n = max((counts[j][0] for j in flow.query(pt, predicate="dwithin", distance=24)), default=0)
        tier = 0 if math.hypot(*p) < 750 else 1 if n >= 10000 or close and r["rank"] <= 3 else 2
        return tier, -n, c.str[r["name"]] if close else ""
    return near


def check(name, path=None, csv_path=None):
    c = Pack(name, path)
    kinds, edges, extras = {}, Counter(), defaultdict(set)
    houses, faults, services = [], [], []
    towers, grid = {}, []
    for i, j, u in c.tiles():
        x, z = c.x0 + 256 * i, c.z0 + 256 * j
        houses.extend(Polygon(poly) for poly in footprints(u, x, z))
        s, e = fixed(u)
        start = drop = None
        for k, a, b, yaw in struct.iter_unpack("<BhhB", u[s + 2:e]):
            p = x + a / 64, z + b / 64
            if k in (POLE, POLELAMP, LAMP):
                if p in kinds: faults.append(("duplicate pole", p))
                kinds[p] = k
            elif k == TOWER:
                if p in towers: faults.append(("duplicate tower", p))
                towers[p] = yaw
            elif k == FROM: start = (p, yaw)
            elif k == TO:
                if not start: faults.append(("unpaired grid span", p))
                else:
                    grid.append((start, (p, yaw)))
                    if c.where(*middle(start[0], p)) != (i, j): faults.append(("wrong grid tile", start[0], p))
                    start = None
            elif k == DROP: drop = p
            elif k == EAVE:
                if drop is None: faults.append(("unpaired eave", p))
                else:
                    services.append((drop, p))
                    if c.where(*middle(drop, p)) != (i, j): faults.append(("wrong service tile", drop, p))
                    drop = None
            elif k >= 32: extras[k].add(p)
        if start: faults.append(("unpaired tower", start[0]))
        if drop: faults.append(("unpaired drop", drop))
        for a, b, d, f in struct.iter_unpack("<hhhh", u[e + 2:e + 2 + 8 * struct.unpack_from("<H", u, e)[0]]):
            p, q = sorted(((x + a / 64, z + b / 64), (x + d / 64, z + f / 64)))
            edges[p, q] += 1
            if c.where(*middle(p, q)) != (i, j): faults.append(("wrong tile", p, q))
            if p == q or edges[p, q] > 1: faults.append(("bad span", p, q))
    walls = STRtree(houses)
    ramps = STRtree([LineString(l) for l in crossings(c)])
    near = priority(c, name)
    rows = []
    def log(what, p, q=None, why=""):
        rows.append((*near(middle(p, q) if q else p), what, why, *p, *(q or ("", ""))))
    for f in faults: log(*f)
    ends = Counter()
    for span in grid:
        for p, tag in span:
            if towers.get(p) != tag: log("no matching tower", p)
            ends[p] += 1
    for p, tag in towers.items():
        if not ends[p]: log("empty tower", p)
        if ends[p] == 1:
            x, z = p
            where = "station" if tag >> 5 in (TERMINAL, END_SINGLE) else "map edge" if min(x - c.x0, z - c.z0, c.x0 + c.nx * 256 - x, c.z0 + c.nz * 256 - z) < 500 else "unexplained"
            log("transmission end", p, why=where)
        if len(ramps.query(Point(p), predicate="dwithin", distance=2)): log("tower on crossing", p)
        if len(walls.query(Point(p), predicate="dwithin", distance=1)): log("tower at wall", p)
    print(len(grid), "transmission spans,", len(towers), "towers,", len(extras[STATION]), "station banks")
    poles = {p for p, k in kinds.items() if k != LAMP}
    adj, power = defaultdict(set), defaultdict(set)
    for p, q in edges:
        adj[p].add(q); adj[q].add(p)
        if p in poles and q in poles: power[p].add(q); power[q].add(p)
    served, homes = set(), set()
    for p, q in services:
        if not power[p]: log("service without power", p, q)
        served.add(p)
        pt = Point(q)
        i = walls.nearest(pt)
        if i is None or walls.geometries[i].boundary.distance(pt) > .025: log("service misses wall", p, q)
        if i in homes: log("duplicate service", p, q)
        homes.add(i)
        wire = LineString([p, q])
        if len(walls.query(LineString([p, wire.interpolate(-.05).coords[0]]), predicate="intersects")): log("service through building", p, q)
    print(len(services), "services to", len(homes), "houses from", len(served), "poles")
    sites = sorted(poles | adj.keys())
    print(len(poles), "hydro poles,", len(edges), "spans,", sum(map(len, power.values())) // 2, "distribution")
    print("Degrees by kind", Counter((kinds.get(p), len(adj[p])) for p in sites))
    seen = set(); sizes = Counter()
    for p in sorted(adj):
        if p in seen or not adj[p]: continue
        comp = [p]; seen.add(p)
        for q in comp:
            for b in sorted(adj[q] - seen): seen.add(b); comp.append(b)
        sizes[len(comp)] += 1
        if len(comp) == 2: log("isolated pair", *comp, "power" if power[p] else "light")
    print(sum(sizes.values()), "components, largest", max(sizes, default=0), "short", [sizes[k] for k in range(2, 6)])
    lamps, buried, overhead, hydro = survey(name, c)
    risers = STRtree([Point(p) for p, k, _ in hydro if k == 1])
    underground = STRtree([Point(p) for l in buried for p in (l[0], l[-1])])
    names = defaultdict(set)
    for r in c.roads:
        for n in r["ends"]: names[n].add(r["name"])
    degree = Counter(n for r in c.roads for n in r["ends"])
    last = STRtree([Point(c.nodes[n]) for n, d in degree.items() if d == 1])
    joins = STRtree([Point(c.nodes[n]) for n, d in degree.items() if d >= 3 and len(names[n]) > 1])
    def by(tree, p, d):
        return len(tree.query(Point(p), predicate="dwithin", distance=d)) > 0
    def reason(p):
        if p not in kinds: return "no support"
        if by(risers, p, 3): return "mapped riser"
        if p in extras[RISER]:
            return "riser at buried feed" if by(underground, p, 12) else "inferred riser"
        if by(underground, p, 3): return "buried feed"
        if min(p[0] - c.x0, p[1] - c.z0, c.x0 + c.nx * 256 - p[0], c.z0 + c.nz * 256 - p[1]) < 65: return "map edge"
        if by(last, p, 28): return "street end"
        if p in served: return "last service"
        if by(joins, p, 22): return "junction"
        if p not in poles: return "light"
        if p in extras[GUY]: return "anchored end"
        return "unexplained"
    for k in (ARMS, GUY, RISER, 33):
        for p in extras[k] - poles: log("orphan fitting", p, why=str(k))
    for p in sites:
        if p not in kinds: log("no support", p)
        if not adj[p]: log("empty", p, why="lit" if kinds[p] == POLELAMP else "bare")
        if len(adj[p]) == 1: log("end", p, why=reason(p))
        if len(power[p]) == 1 and len(adj[p]) > 1: log("power stops at light feed", p, why=reason(p))
        if by(ramps, p, 1.45): log("crossing", p)
        if by(walls, p, .65): log("wall at pole", p)
    for (a, b), why in gaps(poles, power).items():
        line = LineString([a, b])
        if len(walls.query(line, predicate="intersects")): why += " blocked"
        log("gap", a, b, why)
    posts = STRtree(sh.points(sites))
    for a, b in edges:
        l = LineString([a, b])
        if len(walls.query(l, predicate="intersects")): log("through building", a, b)
        for i in posts.query(l, predicate="dwithin", distance=1.8):
            q = sites[i]
            if q in poles and min(math.dist(q, t) for t in (a, b)) > 4:
                log("skipped pole", a, b, "wired" if adj[q] else "empty")
    steel = sorted(towers.keys() | extras[STATION])
    sub = STRtree([Point(p) for p in steel])
    for i, j, u in c.tiles():
        x, z = c.x0 + i * 256, c.z0 + j * 256
        near_grid = sub.query(sh.box(x - 6, z - 6, x + 262, z + 262))
        if len(near_grid):
            # A mapped industrial yard may be paved, but not an apron or a road.
            tri = ground(u, x, z, {0, 4, 10, 11, 13, 14, 16})
            if tri:
                test = STRtree(sh.polygons(tri))
                for k in near_grid:
                    p = steel[k]
                    radius = 5.7 if p in extras[STATION] else (4.9, 1.3, 4.9, 2.6, 2.6)[towers[p] >> 5]
                    if by(test, p, radius): log("obstructed grid site", p)
        ids = posts.query(sh.box(x - .25, z - .25, x + 256.25, z + 256.25))
        if not len(ids): continue
        for what, classes in (("road", {0, 10, 16}), ("drive or lot", {3, 13, 14}), ("water", {4})):
            triangles = ground(u, x, z, classes)
            if not triangles: continue
            tree = STRtree(sh.polygons(triangles))
            for k in set(tree.query(posts.geometries[ids], predicate="dwithin", distance=.24)[0]):
                log(what, sites[ids[k]])
    rows = sorted(set(rows))
    if csv_path:
        with open(csv_path, "w", newline="") as f:
            w = csv.writer(f)
            w.writerow("tier volume road issue reason x z x2 z2".split())
            for tier, n, *rest in rows: w.writerow([tier, -n, *rest])
    print("Site counts in order: downtown, main roads, other")
    for what in sorted({r[3] for r in rows}):
        counts = Counter((r[4], r[0]) for r in rows if r[3] == what)
        for why in sorted({w for w, _ in counts}):
            n = [counts[why, i] for i in range(3)]
            print(what, why, sum(n), n)
    for what in ("gap", "empty", "end"):
        print(what, Counter(r[2] for r in rows if r[3] == what and r[2]).most_common(10))


if __name__ == "__main__": check(*sys.argv[1:])
