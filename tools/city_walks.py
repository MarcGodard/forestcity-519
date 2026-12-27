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

import city_cross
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


def paint(t):
    k = t.get("crossing:markings", "")
    if k == "no" or t.get("crossing") == "unmarked": return "no"
    if k in ("lines", "transverse_lines2"): return "lines"
    if k.startswith(("ladder", "zebra", "longitudinal_bars")): return "ladder"


def observed(c, lines, signals, styles):
    # What was seen at this arm goes before an older marking on the map.
    data = city_cross.read(f"{ROOT}/tools/cities/{c.name}.crossings.json")
    tree = STRtree(lines)
    for q in data.get("places", []) + [dict(x=x, z=z, arms=[dict(cross="lines")]) for x, z in data.get("two_lines", [])]:
        arms = [a for a in q["arms"] if a.get("cross")]
        if not arms: continue
        center = shapely.Point(q["x"], q["z"])
        for i in tree.query(center, predicate="dwithin", distance=32):
            if not signals[i]: continue
            m = lines[i].centroid
            if m.distance(center) > 35: continue
            # A divided crossing can have a midpoint well to one side.
            if len({a["cross"] for a in arms}) == 1:
                styles[i] = arms[0]["cross"]
            else:
                h = math.degrees(math.atan2(m.x - center.x, center.y - m.y))
                d, style = min((abs((h - a["to"] + 180) % 360 - 180), a["cross"]) for a in arms)
                if d < 35: styles[i] = style


def continuous(lines, markings):
    # Join two halves across a narrow median only if a straight crossing
    # between the outside ramps still passes through both inside ramps.
    tree = STRtree(lines)
    gone, refuges = set(), []
    for i, l in enumerate(lines):
        if i in gone or not markings[i] & 1 or l.length < 6: continue
        for j in sorted(tree.query(l, predicate="dwithin", distance=5)):
            if j <= i or j in gone or markings[i] != markings[j] or lines[j].length < 6: continue
            a, b = l.coords
            c, d = lines[j].coords
            if min(math.dist(a, c), math.dist(a, d)) < min(math.dist(b, c), math.dist(b, d)): a, b = b, a
            if math.dist(b, d) < math.dist(b, c): c, d = d, c
            gap = math.dist(b, c)
            if gap > 5 or math.dist(a, d) < l.length + lines[j].length + gap - .6: continue
            chord = LineString([a, d])
            if max(chord.distance(shapely.Point(p)) for p in (b, c)) > min(2, chord.length * .06): continue
            if gap > 1.5:
                refuges.append(LineString([chord.interpolate(chord.project(shapely.Point(p))) for p in (b, c)]).buffer(2, quad_segs=3))
            lines[i] = chord
            gone.add(j)
            break
    for j in sorted(gone, reverse=True):
        del lines[j], markings[j]
    return refuges


def landings(c, links, lines):
    # Walks across a traffic island join two ramps. At the pointed end of
    # a splitter the mapped walk can miss the kerb on both sides. Move
    # the pair together just far enough to leave room for the landing.
    tree, islands = c.tree["isle"]
    if tree is None: return []
    ends, out = {}, []
    for i, l in enumerate(lines):
        for p in l.coords: ends.setdefault(p, []).append(i)
    for link in links:
        a, b = link.coords[0], link.coords[-1]
        pair = ends.get(a, []) + ends.get(b, [])
        if a in ends and b in ends and len(pair) == 2 and pair[0] != pair[1] and 4 < link.length < 12:
            m = link.interpolate(.5, normalized=True)
            g = islands[tree.nearest(m)]
            if g.distance(m) < 2 and g.area < 300:
                room = g.buffer(-2)
                if not room.is_empty and .5 < room.distance(m) < 3.5:
                    p, q = np.asarray(shapely.shortest_line(m, room).coords)
                    shift = q - p
                    # Two walks sometimes share a point in the road instead
                    # of meeting on the corner. Follow the island inland
                    # until the outside ramp has room on the sidewalk too.
                    road = c.tree["asphalt"][0]
                    corners = [v for i in pair for v in lines[i].coords if v not in (a, b) and len(ends[v]) > 1]
                    if corners and road is not None:
                        for step in np.arange(.25, 2.51, .25):
                            offset = (q - p) * (1 + step / math.dist(p, q))
                            if not room.covers(shapely.Point(p + offset)) or math.hypot(*offset) > 5: break
                            if not any(len(road.query(shapely.Point(v + shift), predicate="dwithin", distance=1.2)) for v in corners): break
                            shift = offset
                    for i in pair: lines[i] = LineString(np.asarray(lines[i].coords) + shift)
                    link = LineString(np.asarray(link.coords) + shift)
                # A small splitter carrying the walk is a concrete refuge.
                if g.area < 120: out.append(g)
        out.append(link.buffer(2, quad_segs=3))
    return out


def crossings(c, base):
    # Saved states have no elements. Neighbouring files share ways.
    ramps, nodes, links = {}, {}, {}
    for p in sorted(glob.glob(f"{base}/*.json")):
        with open(p) as f:
            for q in json.load(f):
                t = q.get("tags", {})
                if q["type"] == "node" and t.get("highway") == "crossing":
                    nodes[q["id"]] = q
                if q["type"] == "way" and t.get("footway") == "traffic_island" and len(q.get("geometry", [])) >= 2:
                    links[q["id"]] = LineString([c.xy(g["lat"], g["lon"]) for g in q["geometry"]])
                # A shared path has its own crossing. A cycle track alongside
                # a foot crossing has no second set of pedestrian stripes.
                shared = t.get("foot") == "designated" and "crossing" in (t.get("cycleway"), t.get("path"))
                if q["type"] == "way" and (t.get("footway") == "crossing" or shared) and len(q.get("geometry", [])) >= 2:
                    ramps[q["id"]] = q
    lines, signals, styles, studs = [], [], [], []
    def record(l, t, at):
        lines.append(l)
        signals.append(t.get("crossing") == "traffic_signals" or at.get("crossing") == "traffic_signals")
        style = paint(t) or paint(at)
        # At a stop sign the older markings are usually just two lines.
        styles.append(style or ("lines" if t.get("crossing") == "uncontrolled" and not signals[-1] else "ladder"))
        studs.append(at.get("tactile_paving", t.get("tactile_paving", "yes" if style == "ladder" else "no")) == "yes")
    for q in ramps.values():
        points = [c.xy(g["lat"], g["lon"]) for g in q["geometry"]]
        on = [(shapely.Point(p), nodes[i]["tags"]) for i, p in zip(q.get("nodes", ()), points) if i in nodes]
        for l in legs(LineString(points)):
            at = [(p, t) for p, t in on if l.distance(p) < 1]
            record(l, q["tags"], min(at, key=lambda v: v[0].distance(l.centroid))[1] if at else {})
    observed(c, lines, signals, styles)
    c.markings = [int(k != "no") + 2 * b + 4 * (k == "lines") for k, b in zip(styles, studs)]
    refuges = landings(c, links.values(), lines)
    refuges.extend(continuous(lines, c.markings))
    c.tree["refuge"] = (STRtree(refuges) if refuges else None, refuges)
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
