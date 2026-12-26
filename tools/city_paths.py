#!/usr/bin/env python3
"""Add paths to both maps in a baked city.

  python3 tools/city_paths.py london-on [other.city]

Each path= line gives kind, name and steps east and south in metres, starting at the city origin.
"""
import glob, json, math, os, sys, unicodedata
from collections import Counter, defaultdict
from city_signs import Pack, ROOT, T

PATHS = {"cycleway", "path", "bridleway", "track", "steps", "pedestrian", "footway"}
PAVED = {"asphalt", "paved", "concrete", "concrete:plates", "concrete:lanes", "paving_stones", "cement",
         "boardwalk", "wood", "sett", "metal", "bricks", "cobblestone"}
TVP = "THAMES VALLEY PARKWAY"


def title(s):
    s = unicodedata.normalize("NFKD", s.replace("’", "'").replace("|", " ")).encode("ascii", "ignore").decode()
    return " ".join(s.upper().split())


def kind(t, name):
    h, surface = t["highway"], t.get("surface")
    if h == "bridleway" or "mtb:scale" in t or "mtb:scale:imba" in t or t.get("sport") == "mtb": return 2
    if surface and surface not in PAVED: return 2  # dashed, whoever may use it
    if h == "cycleway" or t.get("bicycle") in ("yes", "designated") or TVP in name: return 0
    if h in ("track", "path") and not surface: return 2
    return 1


def length(p):
    return sum(map(math.dist, p, p[1:]))


def distance2(p, a, b):
    x, z = p[0] - a[0], p[1] - a[1]
    u, v = b[0] - a[0], b[1] - a[1]
    d = u * u + v * v
    if d:
        t = max(0, min(1, (x * u + z * v) / d))
        x -= t * u
        z -= t * v
    return x * x + z * z


class Near:
    """Keep each segment in the squares within reach of it."""
    def __init__(self, radius):
        self.r = radius
        self.grid = defaultdict(list)

    def add(self, p):
        r, w = self.r, self.r * 3
        for a, b in zip(p, p[1:]):
            s = a, b
            for i in range(math.floor((min(a[0], b[0]) - r) / w), math.floor((max(a[0], b[0]) + r) / w) + 1):
                for j in range(math.floor((min(a[1], b[1]) - r) / w), math.floor((max(a[1], b[1]) + r) / w) + 1):
                    self.grid[i, j].append(s)

    def has(self, p):
        w = self.r * 3
        here = math.floor(p[0] / w), math.floor(p[1] / w)
        return any(distance2(p, a, b) <= self.r ** 2 for a, b in self.grid.get(here, ()))


def parkway(paths, river):
    # Look ten metres along each arm so a short last step does not decide a fork.
    ends = defaultdict(list)
    for i, (t, name, p) in enumerate(paths):
        if t["highway"] != "cycleway" and TVP not in name: continue
        for q in (p, p[::-1]):
            x, z = q[0]
            a, b = next((v for v in q if math.dist(v, q[0]) >= 10), q[-1])
            ends[q[0]].append((i, math.atan2(b - z, a - x)))
    named = {i for i, (_, name, _) in enumerate(paths) if TVP in name}
    queue = sorted(named)
    extra = 0
    for i in queue:
        p = paths[i][2]
        for end in (p[0], p[-1]):
            angle = next(a for j, a in ends[end] if i == j)
            turns = sorted((math.pi - abs(math.remainder(a - angle, math.tau)), j) for j, a in ends[end] if i != j)
            if not turns or turns[0][0] > math.radians(25): continue
            if len(turns) > 1 and turns[1][0] - turns[0][0] < math.radians(10): continue
            j = turns[0][1]
            t, name, q = paths[j]
            if name or not all(river.has(v) for v in q): continue
            # Where the Parkway already goes on, only take a branch that rejoins it.
            other = q[-1] if end == q[0] else q[0]
            if any(k in named for _, k in turns) and not any(k in named for k, _ in ends[other]): continue
            paths[j] = t, TVP, q
            named.add(j)
            queue.append(j)
            extra += length(q)
    return extra


def read(files, c, mapped):
    seen, doors = set(), set()
    paths, parking, shops, river = [], Near(8), Near(4), Near(180)
    for f in files:
        with open(f) as src: data = json.load(src)
        for way in data:
            if way["type"] != "way" or way["id"] in seen or not way.get("geometry"): continue
            seen.add(way["id"])
            t = way.get("tags", {})
            h = t.get("highway")
            if t.get("building"): doors.update(way.get("nodes", ()))
            thames = t.get("waterway") == "river" and "Thames" in t.get("name", "")
            lot = t.get("amenity") == "parking"
            shop = t.get("shop") or t.get("building") in ("retail", "commercial")
            if not (h or thames or lot or shop): continue
            p = [c.xy(g["lat"], g["lon"]) for g in way["geometry"]]
            if len(p) < 2: continue
            if thames: river.add(p)
            if shop: shops.add(p)
            if lot or h == "service": parking.add(p)
            if h: mapped.add(p)
            if h not in PATHS or t.get("footway") in ("sidewalk", "crossing", "traffic_island", "access_aisle"): continue
            if t.get("indoor", "no") != "no" or t.get("tunnel") == "building_passage": continue
            if t.get("area") == "yes" or t.get("access") in ("private", "no"): continue
            paths.append((way, p))
    keep = []
    for way, p in paths:
        t = way["tags"]
        if t["highway"] == "footway" and length(p) < 40:
            # A door can be a node of the building or a few metres short of its wall.
            nodes = way.get("nodes") or [None]
            if any((nodes[i] in doors or shops.has(p[i])) and parking.has(p[j]) for i, j in ((0, -1), (-1, 0))): continue
        keep.append((t, title(t.get("name", "")), p))
    # A link to the middle of another path counts too.
    joins = Counter(v for _, _, p in keep for v in set(p))
    keep = [(t, name, p) for t, name, p in keep if t["highway"] != "footway" or length(p) >= 25 or any(joins[v] > 1 for v in p)]
    extra = parkway(keep, river)
    return [(kind(t, name), name, p) for t, name, p in keep], extra


def missing(p, mapped):
    # Test by distance along the line. Keep short overlaps at street ends so links still meet.
    runs = []
    for a, b in zip(p, p[1:]):
        n = math.ceil(math.dist(a, b) / 4)
        u = a
        for i in range(1, n + 1):
            v = b if i == n else (a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n)
            near = mapped.has(((u[0] + v[0]) / 2, (u[1] + v[1]) / 2))
            if not runs or near != runs[-1][0]: runs.append((near, [u]))
            runs[-1][1].append(v)
            u = v
    for i, (near, q) in enumerate(runs):
        if near: continue
        d = length(q)
        if d < 8 and len(runs) > 1: continue
        if i == 1 and length(runs[0][1]) < min(12, d / 2): q = runs[0][1][:-1] + q
        if i == len(runs) - 2 and length(runs[-1][1]) < min(12, d / 2): q = q + runs[-1][1][1:]
        yield q


def join(paths):
    # Stop at forks. A loop has no loose end, so start it anywhere.
    ends = defaultdict(list)
    for i, (k, name, p) in enumerate(paths):
        for v in (p[0], p[-1]): ends[k, name, v].append(i)
    used = set()
    for loop in (False, True):
        for i, (k, name, p) in enumerate(paths):
            if i in used: continue
            if len(ends[k, name, p[0]]) == 2:
                if not loop and len(ends[k, name, p[-1]]) == 2: continue
                p = p[::-1]
            line = list(p)
            used.add(i)
            while len(at := ends[k, name, line[-1]]) == 2:
                j = at[0] if at[0] != i else at[1]
                if j in used: break
                q = paths[j][2]
                line.extend(q[1:] if line[-1] == q[0] else q[-2::-1])
                used.add(j)
                i = j
            yield k, name, line


def inside(paths, c):
    # A way that crosses the edge comes with its whole length outside the city too.
    bounds = ((c.x0, c.x0 + T * c.nx), (c.z0, c.z0 + T * c.nz))
    for k, name, p in paths:
        if all(bounds[0][0] <= x <= bounds[0][1] and bounds[1][0] <= z <= bounds[1][1] for x, z in p):
            yield k, name, p
            continue
        line = []
        for a, b in zip(p, p[1:]):
            lo, hi = 0, 1
            for x, y, (left, right) in zip(a, b, bounds):
                if min(x, y) > right or max(x, y) < left:
                    hi = 0
                    break
                if x == y: continue
                u, v = (left - x) / (y - x), (right - x) / (y - x)
                lo, hi = max(lo, min(u, v)), min(hi, max(u, v))
            if hi > lo:
                if not line: line.append(tuple(x + (y - x) * lo for x, y in zip(a, b)))
                line.append(b if hi == 1 else tuple(x + (y - x) * hi for x, y in zip(a, b)))
            if hi < 1 and line:
                yield k, name, line
                line = []
        if line: yield k, name, line


def simplify(p):
    # Keep a bend only if it takes the path more than a metre from the chord.
    todo = [(0, len(p) - 1)]
    out = []
    while todo:
        a, b = todo.pop()
        far, cut = 1, None
        for i in range(a + 1, b):
            d = distance2(p[i], p[a], p[b])
            if d > far: far, cut = d, i
        if cut is None: out.append(p[a])
        else: todo.extend(((cut, b), (a, cut)))
    out.append(p[-1])
    return [(round(x), round(z)) for x, z in out]


def put(name, path=None):
    folder = f"{ROOT}/citydata/{name}"
    files = sorted(glob.glob(folder + "/*.json"))
    if not files: sys.exit(f"No map data in {folder}")
    path = path or f"{ROOT}/cities/{name}.city"
    c = Pack(name, path)
    mapped = Near(8)
    paths, extra = read(files, c, mapped)
    for k, layer in ((1, "walkway"), (2, "trail")):
        f = f"{folder}/open/{layer}.json"
        if not os.path.exists(f): continue
        with open(f) as src:
            links = [(k, "", [c.xy(*q) for q in points]) for _, points in json.load(src) if len(points) >= 2]
        for _, _, line in join(links):
            for p in missing(line, mapped): paths.append((k, "", p))
    lines, km, seen = [], [0., 0., 0.], set()
    for k, label, p in inside(join(paths), c):
        q = simplify(p)
        if len(q) < 2 or len(q) == 2 and q[0] == q[1]: continue
        # Two short links can round to the same line.
        key = k, label, min(tuple(q), tuple(reversed(q)))
        if key in seen: continue
        seen.add(key)
        km[k] += length(q) / 1000
        steps = " ".join(f"{x - a} {z - b}" for (x, z), (a, b) in zip(q, [(0, 0)] + q))
        lines.append(("path", f"{k}|{label}|{steps}"))
    c.retell("path", lines)
    c.save({}, path)
    print(f"Thames Valley Parkway: named {extra / 1000:.3f} km by continuity")
    print(f"0 bicycle {km[0]:.2f} km, 1 walking {km[1]:.2f} km, 2 trail {km[2]:.2f} km")
    print(f"{len(lines)} lines, {os.path.getsize(path) - len(c.al)} bytes added")


if __name__ == "__main__": put(*sys.argv[1:])
