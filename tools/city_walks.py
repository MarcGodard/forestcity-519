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

import city_bus, city_cross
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
        length = math.dist(p[start], p[i])
        # A rounded corner may turn a right angle in several small steps.
        # Split at the elbow if cutting it off would skip metres of walk.
        if i > start + 1 and length > 10:
            def via(j): return math.dist(p[start], p[j]) + math.dist(p[j], p[i])
            j = max(range(start + 1, i), key=via)
            if via(j) > length * 1.15:
                yield LineString([p[start], p[j]])
                start = j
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


def corners(c, center, arms):
    # At some highway lights short sections of sidewalk serve only the
    # crossings. Look between successive arms for all four corners.
    tree, walks = c.tree["pave"]
    if tree is None: return []
    near = tree.query(center, predicate="dwithin", distance=40)
    corners = []
    for a, b in zip(arms, arms[1:] + arms[:1]):
        angle = (b["to"] - a["to"]) % 360
        if not 50 < angle < 130: return []
        mid = a["to"] + angle / 2
        candidates = []
        for i in near:
            l = walks[i][0]
            if l.length > 20: continue
            m = l.interpolate(.5, normalized=True)
            d = math.degrees(math.atan2(m.x - center.x, center.y - m.y))
            if abs((d - mid + 180) % 360 - 180) < angle * .36:
                candidates.append(m)
        if not candidates: return []
        corners.append(min(candidates, key=center.distance))
    bands = [LineString([corners[i - 1], p]) for i, p in enumerate(corners)]
    if all(l.distance(center) > 8 and measured(c.tree["asphalt"][0], l) for l in bands):
        return bands
    return []


def observed(c, data, lines, signals, styles, studs):
    # What was seen at this arm goes before an older marking on the map.
    tree = STRtree(lines)
    for q in data.get("places", []) + [dict(x=x, z=z, arms=[dict(cross="lines")]) for x, z in data.get("two_lines", [])]:
        arms = [q] if q.get("cross") else [a for a in q["arms"] if a.get("cross")]
        if not arms: continue
        center = shapely.Point(q["x"], q["z"])
        ring = q.get("kind") == "roundabout"
        signal = not ring and q.get("kind") != "stop"
        # A roundabout is measured from the centre of its island. The
        # unsignalled walks are back past the flares of the exits.
        reach = 52 if ring else 35 if signal else 18
        nearby = tree.query(center, predicate="dwithin", distance=reach)
        if not len(nearby) and q.get("kind") == "signals" and len(arms) == len(q["arms"]) == 4:
            arms.sort(key=lambda a: a["to"])
            for l, arm in zip(corners(c, center, arms), arms):
                lines.append(l)
                signals.append(True)
                styles.append(arm["cross"])
                studs.append(False)
        for i in nearby:
            m = lines[i].centroid
            if m.distance(center) > reach: continue
            # At pedestrian lights the walk across the side street may
            # have no signal. Use an explicit sighting there too, keeping
            # the more distant walks across slip roads separate.
            if signals[i] != signal and not (signal and "cross" in q and m.distance(center) < 16): continue
            # A divided crossing can have a midpoint well to one side.
            if "to" not in q and len({a["cross"] for a in arms}) == 1:
                styles[i] = arms[0]["cross"]
            else:
                h = math.degrees(math.atan2(m.x - center.x, center.y - m.y))
                d, style = min((abs((h - a["to"] + 180) % 360 - 180), a["cross"]) for a in arms)
                if d >= 35: continue
                styles[i] = style
                # A pedestrian crossover can stand farther down the block
                # than the walk round the corner. Keep the mapped skew.
                if "back" in q:
                    t = math.radians(q["to"])
                    u = np.array([math.sin(t), -math.cos(t)])
                    shift = q["back"] - np.dot(u, [m.x - center.x, m.y - center.y])
                    lines[i] = LineString(np.asarray(lines[i].coords) + shift * u)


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


def splitters(c, links, lines, signals, markings):
    # Three crossings meet on a small island: two at the lights and a
    # shorter one across a slip lane. The road survey can be newer than
    # the footways. Look for the original hole before wheel paths were
    # cut out of it, even where there is no room left for a raised kerb.
    road, surfaces = c.tree["asphalt"]
    pave, walks = c.tree["pave"]
    flat, gone, inferred = set(), set(), set()
    islands = c.tree["isle"][0]
    if road is not None and pave is not None and islands is not None:
        ends = {p: i for i, l in enumerate(lines) for p in l.coords}
        by_point = {}
        for link in links:
            if link.length < 5:
                for p in link.coords: by_point.setdefault(p, set()).update(ends[v] for v in link.coords if v in ends)
        for link in links:
            if link.length > 8: continue
            near = {ends[p] for p in link.coords if p in ends}
            for p in link.coords: near.update(by_point.get(p, ()))
            if len(near) != 3 or sum(signals[i] for i in near) != 2: continue
            slip = next(i for i in near if not signals[i])
            if slip in gone or lines[slip].length > 14: continue
            m = link.centroid
            holes = [i for i in road.query(m, predicate="dwithin", distance=3) if 3 < surfaces[i].area < 100]
            if holes:
                flat.add(min(holes, key=lambda i: surfaces[i].distance(m)))
                continue
            # Some road outlines run straight through the island, but a
            # short strip of surveyed sidewalk still lies across its top.
            refuge = [i for i in pave.query(m, predicate="dwithin", distance=1.5) if walks[i][0].length < 7]
            if refuge:
                inferred.add(min(refuge, key=lambda i: walks[i][0].distance(m)))
                continue
            # Both the survey and the sidewalks must agree that the only
            # landing is now on the outside. Bring both walks to that corner.
            a, b = sorted(lines[slip].coords, key=lambda p: m.distance(shapely.Point(p)))
            if not len(road.query(m, predicate="within")) or len(pave.query(m, predicate="dwithin", distance=3)): continue
            if len(islands.query(m, predicate="dwithin", distance=4)): continue
            if not len(pave.query(shapely.Point(b), predicate="dwithin", distance=3)): continue
            for i in near - {slip}:
                u, v = sorted(lines[i].coords, key=lambda p: m.distance(shapely.Point(p)))
                target = shapely.Point(np.asarray(u) + np.asarray(b) - a)
                walk = walks[pave.nearest(target)][0]
                lines[i] = LineString([walk.interpolate(walk.project(target)), v])
            gone.add(slip)
    for i in sorted(gone, reverse=True):
        del lines[i], markings[i]
    flats = [surfaces[i] for i in sorted(flat)]
    flats.extend(walks[i][0].buffer(1.25, quad_segs=3) for i in sorted(inferred))
    c.tree["splitter"] = (STRtree(flats) if flats else None, flats)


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
                    corners = [v for i in pair for v in lines[i].coords if v not in (a, b) and len(ends.get(v, ())) > 1]
                    if corners and road is not None:
                        for step in np.arange(.25, 4.51, .25):
                            if not any(len(road.query(shapely.Point(v + shift), predicate="dwithin", distance=1.8)) for v in corners): break
                            target = shapely.Point(q + (q - p) * (step / math.dist(p, q)))
                            offset = np.asarray(shapely.shortest_line(target, room).coords[-1]) - p
                            if math.hypot(*offset) > 6: break
                            shift = offset
                        # The adjacent crossing at a shared corner must end
                        # on the same landing, clear of the shifted stripes.
                        for v in corners:
                            for i in ends[v]:
                                if i not in pair:
                                    lines[i] = LineString([p + shift if p == v else p for p in lines[i].coords])
                    for i in pair: lines[i] = LineString(np.asarray(lines[i].coords) + shift)
                    link = LineString(np.asarray(link.coords) + shift)
                # A small splitter carrying the walk is a concrete refuge.
                if g.area < 120: out.append(g)
        out.append(link.buffer(2, quad_segs=3))
    return out


def crossings(c, base):
    # Saved states have no elements. Neighbouring files share ways.
    ramps, nodes, links, buses = {}, {}, {}, {}
    for p in sorted(glob.glob(f"{base}/*.json")):
        with open(p) as f:
            for q in json.load(f):
                t = q.get("tags", {})
                if q["type"] == "way" and t.get("name") and any(k.startswith("bus:lanes") for k in t) and len(q.get("geometry", [])) >= 2:
                    buses[q["id"]] = q
                if q["type"] == "node" and t.get("highway") == "crossing":
                    nodes[q["id"]] = q
                if q["type"] == "way" and t.get("footway") == "traffic_island" and len(q.get("geometry", [])) >= 2:
                    links[q["id"]] = LineString([c.xy(g["lat"], g["lon"]) for g in q["geometry"]])
                # A shared path has its own crossing. A cycle track alongside
                # a foot crossing has no second set of pedestrian stripes.
                shared = t.get("foot") == "designated" and "crossing" in (t.get("cycleway"), t.get("path"))
                if q["type"] == "way" and (t.get("footway") == "crossing" or shared) and len(q.get("geometry", [])) >= 2:
                    ramps[q["id"]] = q
    c.bus_arrows = city_bus.lanes(c, buses.values())
    lines, signals, styles, studs = [], [], [], []
    marked = set()
    def record(l, t, at):
        lines.append(l)
        signals.append(t.get("crossing") == "traffic_signals" or at.get("crossing") == "traffic_signals")
        style = paint(t) or paint(at)
        if any(q.get("crossing:markings") or q.get("crossing") == "marked" for q in (t, at)):
            marked.add(len(lines) - 1)
        # At a stop sign the older markings are usually just two lines.
        styles.append(style or ("lines" if t.get("crossing") == "uncontrolled" and not signals[-1] else "ladder"))
        studs.append(at.get("tactile_paving", t.get("tactile_paving", "yes" if style == "ladder" else "no")) == "yes")
    for q in ramps.values():
        points = [c.xy(g["lat"], g["lon"]) for g in q["geometry"]]
        on = [(shapely.Point(p), nodes[i]["tags"]) for i, p in zip(q.get("nodes", ()), points) if i in nodes]
        parts = list(legs(LineString(points)))
        for l in parts:
            at = [(p, t) for p, t in on if l.distance(p) < 1]
            # A bend on the sidewalk between two arms is not a crossing.
            asphalt = c.tree["asphalt"][0]
            if len(parts) > 1 and not at and l.length < 8 and asphalt is not None and not measured(asphalt, l): continue
            record(l, q["tags"], min(at, key=lambda v: v[0].distance(l.centroid))[1] if at else {})
    data = city_cross.read(f"{ROOT}/tools/cities/{c.name}.crossings.json")
    observed(c, data, lines, signals, styles, studs)
    c.markings = [int(k != "no") + 2 * b + 4 * (k == "lines") for k, b in zip(styles, studs)]
    # A plaza entrance can have signals and a marked walk even when its
    # road is only a service way. Keep the asphalt level through the walk.
    service, drives = c.tree["service"]
    mouths = []
    for a, b, width in data.get("mouths", []):
        axis = LineString([a, b])
        mouth = axis.buffer(width / 2, cap_style=2)
        # The map often narrows to one car just inside the lot. Taper to that lane.
        if service is not None:
            u = (np.asarray(b) - a) / axis.length
            tip = shapely.Point(b + u * 6)
            lanes = [drives[i] for i in service.query(tip, predicate="dwithin", distance=width / 2)
                     if drives[i][0].intersects(axis.buffer(2)) and drives[i][1] >= 1.6]
            if len(lanes) == 1:
                drive, w = lanes[0]
                end = drive.interpolate(drive.project(tip))
                if width > 2 * w + 1 and end.distance(tip) < 4:
                    v = np.array([-u[1], u[0]]) * w
                    tail = LineString([end.coords[0] - v, end.coords[0] + v])
                    mouth = mouth.union(tail).convex_hull
        mouths.append(mouth)
    aisles = []
    if service is not None:
        for j, l in enumerate(lines):
            if not c.markings[j] & 1 or not signals[j] and j not in marked: continue
            for i in service.query(l, predicate="crosses"):
                drive, w = drives[i]
                p = drive.intersection(l)
                if p.geom_type != "Point" or p.distance(l.centroid) > 3: continue
                if signals[j] and w >= 3:
                    mouths.append(drive.intersection(p.buffer(12)).buffer(w, cap_style=2, quad_segs=3))
                elif w >= 1.6 and not measured(c.tree["asphalt"][0], l):
                    # Keep the asphalt of an aisle visible through a marked walk.
                    aisles.append(drive.intersection(p.buffer(4)).buffer(w, cap_style=2, quad_segs=3))
    c.tree["painted_lane"] = (STRtree(aisles) if aisles else None, aisles)
    c.tree["mouth"] = (STRtree(mouths) if mouths else None, mouths)
    splitters(c, links.values(), lines, signals, c.markings)
    refuges = landings(c, links.values(), lines)
    refuges.extend(continuous(lines, c.markings))
    c.tree["refuge"] = (STRtree(refuges) if refuges else None, refuges)
    c.tree["ramp"] = (STRtree(lines) if lines else None, lines)


def kerb_walks(name):
    """Where the road moved during construction, keep the walks with it."""
    areas = city_cross.read(f"{ROOT}/tools/cities/{name}.roads.json").get("kerb_walks", [])
    def both(street, p):
        return any(street == road and all(x <= a <= X and z <= b <= Z for a, b in p) for road, x, z, X, Z in areas)
    return both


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


def along_kerb(kerbs, paving):
    """Keep a walk beside a widened road where the new asphalt covers its centre."""
    if not paving or kerbs.is_empty: return []
    edge = kerbs.boundary
    if edge is None: return []
    out = []
    shapely.prepare(kerbs)
    for l, w in paving:
        if not kerbs.intersects(l): continue
        for lost in shapely.get_parts(l.intersection(kerbs)):
            if lost.length < 2: continue
            for lip in shapely.get_parts(edge.intersection(lost.buffer(4, cap_style=2))):
                # A walk across a side street must not follow it round the corner.
                if lip.length < 2: continue
                a, b = lip.coords[0], lip.coords[-1]
                if abs(lost.project(shapely.Point(a)) - lost.project(shapely.Point(b))) < .75 * lip.length: continue
                out.append(lip.buffer(2 * w, quad_segs=3))
    return out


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
    both = kerb_walks(name)
    roads = []
    for i, r in enumerate(c.roads):
        if not r["town"] or r["core"]: continue
        l = LineString(r["p"])
        if l.length and (measured(asphalt, l) or both(c.str[r["name"]], r["p"])): roads.append((i, r, l))
    if not roads: return
    rows = offsets(list(sidewalks(c, name, pave)), roads)
    lines, at, found, missing = [], 0, 0, 0
    for i, r, l in roads:
        end = at + math.ceil(l.length / 5)
        for side in (0, 1):
            # Give raised sections the same walk as the approach.
            if (not side or r["b"]) and both(c.str[r["name"]], r["p"]):
                rows[side, at:end] = round(10 * (r["hw"] + .9))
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
