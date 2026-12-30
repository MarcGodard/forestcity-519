#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.1", "numpy"]
# ///
"""Reconcile the wires in a baked pack with the city's street lighting survey.
Called by city_wires even after a partial bake. The two supports can be
in different tiles from each other and from the middle of the span.

  python3 -I tools/city_open.py london-on lamp lamp_pole feed hydro pole
  uv run tools/city_feeds.py london-on [other.city]
"""
import json, math, os, struct, sys
from collections import defaultdict

from city_signs import ROOT, Pack, fixed
from city_wires import POLE, POLELAMP

LAMP, BOX, TRANSFORMER = 0, 32, 33


def required(name):
    cfg = f"{ROOT}/tools/cities/{name}.json"
    if not os.path.exists(cfg): return False
    with open(cfg) as f:
        if "feed" not in json.load(f).get("open", {}): return False
    layers = "lamp lamp_pole feed hydro pole"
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


def network(name, c, lamps, buried, overhead, hydro):
    from city_lines import Lines
    from city_services import DROP, EAVE, cans, services
    from city_hardware import RISER, fittings
    from city_poles import close
    from shapely import Point
    lines = Lines(c, buried, overhead)
    lines.surveyed(name, lamps, hydro, overhead)
    lines.mapped(name)
    lines.rows()
    lines.prune()
    lines.countryside()
    lines.connect()
    lines.corners()
    lines.junctions()
    lines.ties()
    spans = lines.finish()
    extra = defaultdict(list)
    for p, k in sorted(lines.kinds.items()):
        extra[c.where(*p)].append((k, p, round(lines.yaw[p] * 256 / math.tau) % 256))
    snap = nearest(lines.kinds.keys() | lines.keep, 2.2)
    mapped = set()
    for p, k, yaw in hydro:
        if k != 2: continue
        foot = snap(p)
        yaw = round(yaw * 256 / math.tau) % 256
        if foot in lines.kinds and lines.kinds[foot] != LAMP:
            if foot not in mapped: extra[c.where(*foot)].append((TRANSFORMER, foot, yaw))
            mapped.add(foot)
        elif foot is None and close(lines.underground, Point(p), 2):
            extra[c.where(*p)].append((BOX, p, yaw))
    served = []
    for ij, p, q, y in services(lines):
        # Signed height in cm, low byte first, across the two fixture tags.
        extra[ij].extend(((DROP, p, y & 255), (EAVE, q, (y >> 8) & 255)))
        served.append(p)
    risers = set()
    for k, p, tag in fittings(lines, set(served)):
        if k == RISER: risers.add(p)
        extra[c.where(*p)].append((k, p, tag))
    inferred = list(cans(lines, served, mapped, risers))
    for p, yaw in inferred:
        extra[c.where(*p)].append((TRANSFORMER, p, yaw))
    print(len(served), "services from", len(set(served)), "poles,", len(inferred), "inferred transformers")
    covered = {c.where(*p) for l in buried + overhead for p in l}
    print(len(spans), "spans,", len(lines.rural), "country poles,", len(lines.keep), "other lamps")
    from city_grid import transmission
    transmission(name, lines.street, extra)
    return spans, lines.keep, extra, covered


def put(name, path=None):
    path = path or f"{ROOT}/cities/{name}.city"
    from city_grid import STATION
    from city_services import EAVE
    c = Pack(name, path)
    spans, keep, extra, covered = network(name, c, *survey(name, c))
    wires = defaultdict(list)
    for a, b in sorted(spans):
        ij = c.where((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        wires[ij].append(struct.pack("<hhhh", *c.q16(*ij, *a), *c.q16(*ij, *b)))
    new = {}
    for i, j, u in c.tiles():
        ij = i, j
        x, z = c.x0 + i * 256, c.z0 + j * 256
        s, e = fixed(u); fx = []
        for k, a, b, yaw in struct.iter_unpack("<BhhB", u[s + 2:e]):
            if k == POLE or BOX <= k <= STATION: continue
            if k in (LAMP, POLELAMP):
                if (x + a / 64, z + b / 64) not in keep: continue
                k = LAMP
            fx.append(struct.pack("<BhhB", k, a, b, yaw))
        tagged = 4 if ij in wires else 0
        for k, p, yaw in extra.get(ij, ()):
            if k in (POLE, POLELAMP, EAVE): tagged = 4
            fx.append(struct.pack("<BhhB", k, *c.q16(i, j, *p), yaw))
        end = e + 2 + 8 * struct.unpack_from("<H", u, e)[0]
        chunk = struct.pack("<BH", (u[s - 1] & ~6) | tagged | (2 if ij in covered else 0), len(fx)) + b"".join(fx) + struct.pack("<H", len(wires[ij])) + b"".join(wires[ij])
        if chunk != u[s - 1:end]: new[ij] = u[:s - 1] + chunk + u[end:]
    if new: c.save(new, path)
    print(path, len(new), "tiles changed")


if __name__ == "__main__": put(*sys.argv[1:])
