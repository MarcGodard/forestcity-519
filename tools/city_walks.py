#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.1", "numpy"]
# ///
"""Sidewalks, crossings and walks between streets, also for old states of city_patch.py.

  uv run tools/city_walks.py london-on [other.city]

walk=road side [step distance ...] from the start of the road, right 0, left 1.
Steps of 5 m, distances in decimetres. A bare side or -1 means no sidewalk.
"""
import glob, json, math, os, sys, time

import numpy as np
import shapely
from shapely import LineString, STRtree, union_all

import city_roads as survey
from city_signs import Pack, ROOT


def layer(c, name, key):
    p = f"{ROOT}/citydata/{name}/open/{key}.json"
    if not os.path.exists(p): return
    with open(p) as f:
        for t, l in json.load(f):
            if len(l) > 1: yield t, [c.xy(*q) for q in l]


def measured(asphalt, line):
    # The ends may just touch a surveyed street.
    if asphalt is None: return False
    points = [line.interpolate(s, normalized=True) for s in (.25, .5, .75)]
    hit, _ = asphalt.query(points, predicate="intersects")
    return len(set(hit)) >= 2


def legs(line):
    # One way can go round all four sides of a junction.
    p = np.asarray(line.simplify(.18).coords)
    start = 0
    for i in range(1, len(p)):
        if i + 1 < len(p):
            u, v = p[i] - p[i - 1], p[i + 1] - p[i]
            if u @ v > .8 * math.hypot(*u) * math.hypot(*v): continue
        if math.dist(p[start], p[i]) >= 2: yield LineString([p[start], p[i]])
        start = i


def ramp_text(c):
    for l, flags in zip(c.tree["ramp"][1], c.markings):
        yield "ramp", str(flags) + "".join(f" {x:.2f} {z:.2f}" for x, z in l.coords)


def crossings(c, base):
    # Saved states have no elements. Neighbouring files share ways.
    ramps, tactile = {}, {}
    for p in sorted(glob.glob(f"{base}/*.json")):
        with open(p) as f:
            for q in json.load(f):
                t = q.get("tags", {})
                if q["type"] == "node" and t.get("highway") == "crossing" and "tactile_paving" in t:
                    tactile[q["id"]] = t["tactile_paving"]
                if q["type"] == "way" and t.get("footway") == "crossing" and len(q.get("geometry", [])) >= 2:
                    ramps[q["id"]] = q
    lines, c.markings = [], []
    for q in ramps.values():
        t = q["tags"]
        paint = t.get("crossing:markings")
        marked = paint != "no" and t.get("crossing") != "unmarked"
        points = [c.xy(g["lat"], g["lon"]) for g in q["geometry"]]
        nodes = [(p, tactile[i]) for i, p in zip(q.get("nodes", ()), points) if i in tactile]
        for l in legs(LineString(points)):
            # The crossing node often knows more than the way about the studs.
            studs = t.get("tactile_paving", "yes" if paint in ("ladder", "zebra") else "no")
            if nodes:
                p, at = min(nodes, key=lambda a: math.dist(a[0], l.centroid.coords[0]))
                if l.distance(shapely.Point(p)) < 1: studs = at
            lines.append(l)
            c.markings.append(int(marked) + 2 * (studs == "yes") + 4 * (paint == "lines"))
    c.tree["ramp"] = (STRtree(lines) if lines else None, lines)


def surveyed(c):
    base = f"{ROOT}/citydata/{c.name}"
    pave = [(LineString(p), .65 if t.get("Width") == "< 1.5m" else .85) for t, p in layer(c, c.name, "sidewalk")]
    paths, ways = c.tree["path"]; short = []
    for _, p in layer(c, c.name, "walkway"):
        l = LineString(p)
        # A path across it or one at either end need not follow it.
        if paths is not None:
            near = [ways[i][0].buffer(3, quad_segs=3) for i in paths.query(l, predicate="dwithin", distance=3)]
            if near and l.intersection(union_all(near)).length > l.length / 2: continue
        short.append((l, 1.0))

    for k, a in (("pave", pave), ("short", short)):
        c.tree[k] = (STRtree([l for l, w in a]) if a else None, a)
    crossings(c, base)

    asphalt = c.tree["asphalt"][0]
    if not hasattr(c, "bulbs"):
        # Old saved states have only the pieces left after cutting wheel tracks.
        _, small = survey.asphalt([p for _, p in layer(c, c.name, "road")])
        c.bulbs = survey.bulbs(c.tree["road"][1] + c.tree["deck"][1], asphalt, small)
        old = STRtree([b.island for b in c.bulbs.values() if b.island is not None])
        isles = [g for g in c.tree["isle"][1] if not len(old.query(g.representative_point(), predicate="within"))]
        isles += [b.keep for b in c.bulbs.values() if b.keep is not None]
        c.tree["isle"] = STRtree(isles), isles
    bulbs = [b for b in c.bulbs.values() if b.ground is not None]
    c.tree["bulb"] = STRtree([b.ground for b in bulbs]), bulbs
    for r in c.tree["road"][1]:
        r["real"] = measured(asphalt, LineString(r["p"]))


def sidewalks(c, name, pave):
    # Trim the map lines before widening them, as in tile().
    tree = STRtree(pave)
    yield from pave
    seen = set()
    for file in sorted(glob.glob(f"{ROOT}/citydata/{name}/*.json")):
        with open(file) as f:
            for q in json.load(f):
                t = q.get("tags", {})
                if q["type"] != "way" or t.get("footway") != "sidewalk" or q["id"] in seen: continue
                seen.add(q["id"])
                if t.get("highway") not in ("footway", "cycleway", "path", "pedestrian", "steps") or t.get("tunnel", "no") != "no": continue
                if "building" in t or t.get("area") == "yes" or t.get("service") == "parking_aisle" or len(q.get("geometry", [])) < 2: continue
                l = LineString([c.xy(g["lat"], g["lon"]) for g in q["geometry"]])
                near = [pave[i].buffer(4, quad_segs=4) for i in tree.query(l, predicate="dwithin", distance=4)]
                yield l.difference(union_all(near)) if near else l


def offsets(lines, roads):
    # Cut each segment with the normal at the middle of each five metre step.
    p, who = shapely.get_coordinates(shapely.get_parts(lines), return_index=True)
    i = np.flatnonzero(who[1:] == who[:-1])
    a, b = p[i], p[i + 1]
    tree = STRtree(shapely.linestrings(np.stack([a, b], 1)))
    x, d, width = [], [], []
    for _, r, l in roads:
        s = np.arange(0, l.length, 5)
        s = (s + np.minimum(s + 5, l.length)) / 2
        x.append(shapely.get_coordinates(l.interpolate(s)))
        d.append(shapely.get_coordinates(l.interpolate(np.minimum(s + .1, l.length))) -
                 shapely.get_coordinates(l.interpolate(np.maximum(s - .1, 0))))
        width.extend([r["hw"]] * len(s))
    x, d, width = np.concatenate(x), np.concatenate(d), np.array(width)
    d /= np.maximum(np.hypot(*d.T), 1e-9)[:, None]
    n = np.stack([-d[:, 1], d[:, 0]], 1) * (width + 9)[:, None]
    k, j = tree.query(shapely.linestrings(np.stack([x - n, x + n], 1)), predicate="intersects")
    e = b[j] - a[j]
    along = (e * d[k]).sum(axis=1)
    ok = (abs(along) >= math.cos(math.radians(20)) * np.hypot(*e.T)) & (abs(along) > 1e-9)
    u = a[j] - x[k]
    off = (u[:, 1] * e[:, 0] - u[:, 0] * e[:, 1]) / np.where(ok, along, 1)
    ok &= (abs(off) >= width[k]) & (abs(off) <= width[k] + 9)
    result = np.full((2, len(x)), np.inf)
    np.minimum.at(result, ((off[ok] < 0).astype(int), k[ok]), abs(off[ok]))
    result[~np.isfinite(result)] = -.1
    return np.rint(result * 10).astype(int)


def steps(row, length):
    # A single missing step is a short break, often a driveway.
    for i in range(1, len(row) - 1):
        if row[i] < 0 and row[i - 1] > 0 and row[i + 1] > 0: row[i] = (row[i - 1] + row[i + 1]) // 2
    found = 0
    start = 0
    for i in range(len(row) + 1):
        if i < len(row) and row[i] > 0: continue
        if i > start:
            size = min(length, i * 5) - start * 5
            if size < 10: row[start:i] = -1
            else: found += size
        start = i + 1
    text, last = "", -1
    for i, off in enumerate(row):
        if abs(off - last) > 2:
            text += f" {i} {off}"
            last = off
    return text, found


def put(name, path=None):
    start = time.monotonic()
    path = os.fspath(path) if path else f"{ROOT}/cities/{name}.city"
    c = Pack(name, path)
    pave = [LineString(p) for _, p in layer(c, name, "sidewalk")]
    if not pave: return
    asphalt = STRtree(survey.surface(*survey.asphalt([p for _, p in layer(c, name, "road")])))
    roads = []
    for i, r in enumerate(c.roads):
        if not r["town"] or r["core"]: continue
        l = LineString(r["p"])
        if l.length and measured(asphalt, l): roads.append((i, r, l))
    if not roads: return
    rows = offsets(list(sidewalks(c, name, pave)), roads)
    lines, at, found, missing = [], 0, 0, 0
    for i, r, l in roads:
        end = at + math.ceil(l.length / 5)
        for side in (0, 1):
            text, size = steps(rows[side, at:end], l.length)
            lines.append(("walk", f"{i} {side}{text}"))
            found += size
            missing += l.length - size
        at = end
    c.retell("walk", lines)
    c.save({}, path)
    print(f"Sidewalks: {found / 1000:.2f} km found, {missing / 1000:.2f} km without, "
          f"{os.path.getsize(path) - len(c.al)} bytes added, {time.monotonic() - start:.1f} seconds")


if __name__ == "__main__": put(*sys.argv[1:])
