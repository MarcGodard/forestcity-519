#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.1", "numpy"]
# ///
"""Reconcile the wires in a baked pack with the city's street lighting survey.
Run after city_wires, including after a partial bake: a span lives in the tile of its
middle and its poles can be two tiles over from one another.

  python3 -I tools/city_open.py london-on lamp lamp_pole feed hydro
  uv run tools/city_feeds.py london-on [other.city]
"""
import json, math, os, struct, sys
from collections import defaultdict

from city_signs import ROOT, Pack, fixed
from city_wires import POLE, POLELAMP, walls

LAMP, BOX, TRANSFORMER = 0, 32, 33


def required(name):
    cfg = f"{ROOT}/tools/cities/{name}.json"
    if not os.path.exists(cfg): return False
    with open(cfg) as f:
        if "feed" not in json.load(f).get("open", {}): return False
    layers = "lamp lamp_pole feed hydro"
    if not all(os.path.exists(f"{ROOT}/citydata/{name}/open/{k}.json") for k in layers.split()):
        sys.exit(f"Missing lighting survey. Run python3 -I tools/city_open.py {name} {layers}")
    return True


def survey(name, c):
    folder = f"{ROOT}/citydata/{name}/open"
    def read(key):
        with open(f"{folder}/{key}.json") as f: return json.load(f)
    poles = defaultdict(list)
    for t, _ in read("lamp_pole"):
        if t.get("GIS_ID") is not None: poles[t["GIS_ID"]].append(t)
    lamps = {}
    for t, p in read("lamp"):
        rows = poles.get(t.get("GIS_ID"), ())
        r = rows[0] if len(rows) == 1 else {}
        lamps[c.xy(*p[0])] = (r.get("FeedSubtype"), r.get("PoleUse") or t.get("Use1"))
    if not any(feed for feed, use in lamps.values()):
        sys.exit(f"Missing streetlight IDs or feeds. Run python3 -I tools/city_open.py {name} lamp lamp_pole")
    routes = {1: [], 2: []}
    for t, path in read("feed"):
        k = t.get("FeedSubtype")
        if k in routes and len(path) > 1: routes[k].append([c.xy(*p) for p in path])
    if not all(routes.values()): sys.exit("Missing overhead or underground feed routes")
    hydro = [(c.xy(*p[0]), t["SubHydroFeature"], math.radians(-(t.get("Rotation") or 0))) for t, p in read("hydro")]
    return lamps, routes[1], routes[2], hydro


def nearest(points, limit):
    from shapely import Point, STRtree
    pts = sorted(points); tree = STRtree([Point(p) for p in pts])
    def near(p):
        if not pts: return None
        q = pts[tree.nearest(Point(p))]
        return q if math.dist(p, q) <= limit else None
    return near


def clear_walls(c, spans, edges):
    from shapely import LineString, STRtree
    # Only new spans need a wall check. A tile outside the endpoints may hold
    # a building that reaches across the tile boundary.
    if not edges: return
    edges = sorted(edges)
    lines = STRtree([LineString(s) for s in edges])
    tiles = {c.where(*p) for s in edges for p in s}
    for i, j in sorted({(i + a, j + b) for i, j in tiles for a in (-1, 0, 1) for b in (-1, 0, 1)}):
        if not (0 <= i < c.nx and 0 <= j < c.nz): continue
        u = c.tile(i, j)
        if not u: continue
        w = [LineString([s[:2], s[2:]]) for s in walls(u, c.x0 + i * 256, c.z0 + j * 256)]
        if w:
            for k in lines.query(w, predicate="intersects")[1]: spans.discard(edges[k])


def routes(c, spans, eligible, surveyed, stops, along_buried):
    """Join facing ends on the same side of a street. Drop short guesses only
    after joining, and never discard a surveyed overhead span."""
    from shapely import LineString, Point, STRtree
    adj = defaultdict(set)
    for a, b in spans: adj[a].add(b); adj[b].add(a)
    ends = sorted(p for p in eligible - stops if len(adj.get(p, ())) == 1)
    poles = list(adj)
    pole = STRtree([Point(p) for p in poles])
    street = [(a, b, r["hw"]) for r in c.roads if not r["tunnel"] and r["rank"] >= 2
              for a, b in zip(r["p"], r["p"][1:]) if math.dist(a, b) > .1]
    roads = STRtree([LineString([a, b]) for a, b, _ in street])
    def follows(a, b, d):
        u, v = next(iter(adj[a]))
        return (a[0] - u) * (b[0] - a[0]) + (a[1] - v) * (b[1] - a[1]) > .96 * math.dist(a, (u, v)) * d
    def beside(a, b, d, mid):
        for i in roads.query(mid, predicate="dwithin", distance=26):
            p, q, hw = street[i]
            length = math.dist(p, q)
            x, z = (q[0] - p[0]) / length, (q[1] - p[1]) / length
            if abs(x * (b[0] - a[0]) + z * (b[1] - a[1])) < .96 * d: continue
            left = lambda t: x * (t[1] - p[1]) - z * (t[0] - p[0])
            u, v = left(a), left(b)
            if u * v > 0 and max(abs(u), abs(v)) <= hw + 13: return True
        return False
    gaps = {}
    tree = STRtree([Point(p) for p in ends])
    for i, a in enumerate(ends):
        for j in tree.query(Point(a), predicate="dwithin", distance=65):
            b = ends[j]
            if j <= i or b in adj[a]: continue
            d = math.dist(a, b)
            if d < 8 or not follows(a, b, d) or not follows(b, a, d): continue
            line = LineString([a, b]); mid = line.interpolate(.5, normalized=True)
            if not beside(a, b, d, mid) or along_buried(a, b): continue
            gaps[a, b] = {poles[k] for k in pole.query(line, predicate="dwithin", distance=2)} - {a, b}
    clear = set(gaps)
    clear_walls(c, clear, clear)
    def join(gone):
        for a, b in sorted(clear, key=lambda s: (math.dist(*s), s)):
            if a in gone or b in gone or not gaps[a, b] <= gone: continue
            if len(adj[a]) == len(adj[b]) == 1:
                adj[a].add(b); adj[b].add(a); spans.add((a, b))
    join(set())
    seen = set(); short = set()
    for p in adj:
        if p in seen: continue
        row = [p]; seen.add(p)
        for a in row:
            for b in adj[a]:
                if b not in seen: row.append(b); seen.add(b)
        if len(row) <= 4 and surveyed.isdisjoint(row): short.update(row)
    join(short)  # A discarded stub may have stood between two longer runs.
    return {(a, b) for a, b in spans if a not in short}


def network(c, kinds, old, lamps, buried, overhead, hydro):
    from shapely import LineString, Point, STRtree
    # The baker nudges poles off the asphalt. Use the actual, rounded foot of each pole.
    snap = nearest(kinds, 2.2)
    lamp = nearest(lamps, 2.2)
    use = {p: lamps.get(lamp(p), (None, None)) for p in kinds}
    shared = {p for p, (feed, k) in use.items() if k in ("JU-H", "JUHT")}
    shared.update(snap(p) for p, k, _ in hydro if k == 4)
    above = {snap(p) for l in overhead for p in (l[0], l[-1])}
    # Two nearby posts can both be candidates. Removing one must not make
    # the other inherit a buried feed next time a neighbouring tile is baked.
    underground_end = nearest({p for l in buried for p in (l[0], l[-1])}, 2.2)
    # An underground lamp may share an overhead distribution pole. A single-use
    # lamp cannot seed a guessed row just because its post is wooden.
    protected = shared | above | {p for p, (feed, _) in use.items() if feed == "OHF"}
    blocked = {p for p, (feed, k) in use.items() if feed == "UGF" or k in ("SU", "JU-T") or underground_end(p)} - protected
    lights = {p for p, (feed, k) in use.items() if k in ("SU", "JU-T")} - shared
    segments = [(a, b) for l in buried for a, b in zip(l, l[1:]) if math.dist(a, b) > .1]
    underground = STRtree([LineString(s) for s in segments])
    aerial = STRtree([LineString(l) for l in overhead])
    def along_buried(a, b):
        # Require a parallel buried run. A crossing is not evidence.
        if a in protected and b in protected: return False
        m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        if len(aerial.query(Point(m), predicate="dwithin", distance=5)): return False
        for i in underground.query(Point(m), predicate="dwithin", distance=16):
            u, v = segments[i]
            dot = (v[0] - u[0]) * (b[0] - a[0]) + (v[1] - u[1]) * (b[1] - a[1])
            if abs(dot) > .85 * math.dist(a, b) * math.dist(u, v):
                return all(len(underground.query(Point(p), predicate="dwithin", distance=18)) for p in (a, b))
        return False

    # Some feeds pass intermediate poles. Split there instead of drawing two
    # overlapping runs, or taking a shortcut around a corner through a house.
    pts = sorted(kinds); tree = STRtree([Point(p) for p in pts])
    measured = set()
    for path in overhead:
        a, b = snap(path[0]), snap(path[-1])
        if not a or not b or not 8 <= math.dist(a, b) <= 160: continue
        line = LineString([a, b])
        if any(line.distance(Point(p)) > 3 for p in path[1:-1]): continue
        via = [pts[i] for i in tree.query(line, predicate="dwithin", distance=1.5)
               if pts[i] not in blocked and (kinds[pts[i]] == POLE or pts[i] in protected) and 6 < line.project(Point(pts[i])) < line.length - 6]
        row = [a] + sorted(via, key=lambda p: math.dist(a, p)) + [b]
        for u, v in zip(row, row[1:]):
            if 6 <= math.dist(u, v) <= 85: measured.add(tuple(sorted((u, v))))
    clear_walls(c, measured, measured - old)

    at = defaultdict(list)
    for a, b in measured: at[a].append(b); at[b].append(a)
    def overlaps(a, b):
        return any((u - a[0]) * (b[0] - a[0]) + (v - a[1]) * (b[1] - a[1]) > .85 * math.dist(a, b) * math.dist(a, (u, v)) for u, v in at.get(a, ()))
    eligible = kinds.keys() - blocked - lights
    kept = {(a, b) for a, b in old if a in eligible and b in eligible
            and not (a in at and b in at) and not overlaps(a, b) and not overlaps(b, a) and not along_buried(a, b)}
    # A riser or a transition to buried feed can end a run mid-block.
    stops = {snap(p) for p, k, _ in hydro if k == 1}
    stops.update(p for p in eligible if use[p][0] == "UGF" or underground_end(p))
    final = routes(c, measured | kept, eligible, set(at), stops, along_buried)
    wired = {p for s in final for p in s}
    change = {p: POLELAMP for p in wired - lights if kinds[p] == LAMP}
    change.update({p: LAMP for p in blocked | lights if kinds[p] == POLELAMP})
    for p in {p for s in old for p in s} - wired:
        if kinds.get(p) == POLE and p not in protected: change[p] = None
    extra = defaultdict(dict)
    snap = nearest((p for p in kinds if change.get(p, kinds[p]) is not None), 2.2)
    for p, k, yaw in hydro:
        if k != 2: continue
        foot = snap(p)
        if foot in wired and foot not in lights:
            extra[c.where(*foot)][foot] = TRANSFORMER, yaw
        elif foot is None and len(underground.query(Point(p), predicate="dwithin", distance=2)):
            extra[c.where(*p)][p] = BOX, yaw
    covered = {c.where(*p) for l in buried + overhead for p in l}
    print(len(measured), "mapped spans,", len(old - final), "removed,", len(final - old), "added,", len(final), "total,", sum(map(len, extra.values())), "transformers")
    return final, change, extra, covered


def put(name, path=None):
    path = path or f"{ROOT}/cities/{name}.city"
    c = Pack(name, path)
    kinds, old = {}, set()
    for i, j, u in c.tiles():
        x, z = c.x0 + i * 256, c.z0 + j * 256
        s, e = fixed(u)
        for k, a, b, _ in struct.iter_unpack("<BhhB", u[s + 2:e]):
            if k in (LAMP, POLE, POLELAMP): kinds[x + a / 64, z + b / 64] = k
        n = struct.unpack_from("<H", u, e)[0]
        for a, b, d, f in struct.iter_unpack("<hhhh", u[e + 2:e + 2 + 8 * n]):
            old.add(tuple(sorted(((x + a / 64, z + b / 64), (x + d / 64, z + f / 64)))))
    final, change, extra, covered = network(c, kinds, old, *survey(name, c))
    added = defaultdict(list)
    for a, b in sorted(final - old):
        ij = c.where((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        added[ij].append(struct.pack("<hhhh", *c.q16(*ij, *a), *c.q16(*ij, *b)))
    new = {}
    for i, j, u in c.tiles():
        ij = i, j
        x, z = c.x0 + i * 256, c.z0 + j * 256
        s, e = fixed(u); fx = []; wires = []
        for k, a, b, yaw in struct.iter_unpack("<BhhB", u[s + 2:e]):
            if k in (BOX, TRANSFORMER): continue
            if k in (LAMP, POLE, POLELAMP): k = change.get((x + a / 64, z + b / 64), k)
            if k is not None: fx.append(struct.pack("<BhhB", k, a, b, yaw))
        for p, (k, yaw) in extra.get(ij, {}).items():
            fx.append(struct.pack("<BhhB", k, *c.q16(i, j, *p), int(yaw / math.tau * 256) % 256))
        end = e + 2 + 8 * struct.unpack_from("<H", u, e)[0]
        for off in range(e + 2, end, 8):
            a, b, d, f = struct.unpack_from("<hhhh", u, off)
            if tuple(sorted(((x + a / 64, z + b / 64), (x + d / 64, z + f / 64)))) in final: wires.append(u[off:off + 8])
        wires.extend(added.get(ij, ()))
        chunk = struct.pack("<BH", (u[s - 1] & 1) | (2 if ij in covered else 0), len(fx)) + b"".join(fx) + struct.pack("<H", len(wires)) + b"".join(wires)
        if chunk != u[s - 1:end]: new[ij] = u[:s - 1] + chunk + u[end:]
    if new: c.save(new, path)
    print(path, len(new), "tiles changed")


if __name__ == "__main__": put(*sys.argv[1:])
