"""Playgrounds and skate parks for city_bake.py. A playground gets its pit, kerb, paved way round it and things to play on out of its outline alone; where the city has
its swings on a map they stand there. Skate parks are measured by hand, see tools/cities/<name>.play.json. src/kit_play.inc builds what is listed here."""
import json, math, os
import numpy as np, shapely
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import nearest_points, unary_union
from shapely.strtree import STRtree

FRAME, SWING, RIDER, SPINNER, DOME, NET, BEAM, SLIDE, BENCH, BIN, MONKEY, SEESAW, HOUSE, SPLASH = range(1, 15)
SKATE = {k: 20 + i for i, k in enumerate(("bank", "quarter", "ledge", "bar", "stairs", "deck", "roof", "disc", "arc", "hubba", "ramp"))}
# room a thing takes: x0, x1, z0, z1 round its place, x where it faces
ROOM = {(FRAME, 1): (-2.1, 3.2, -1.9, 2.1), (FRAME, 2): (-6.0, 3.8, -2.2, 3.3), (FRAME, 3): (-6.2, 3.8, -5.0, 3.3), (SWING, 1): (-2.6, 2.6, -2.1, 2.1), (SWING, 2): (-2.6, 2.6, -3.7, 3.7),
        RIDER: (-1, 1, -.9, .9), SPINNER: (-1.9, 1.9, -1.9, 1.9), DOME: (-2.3, 2.3, -2.3, 2.3), NET: (-3.3, 3.3, -3.3, 3.3), BEAM: (-2.4, 2.4, -1.2, 1.2), SLIDE: (-1.6, 3.4, -.9, .9),
        MONKEY: (-2.3, 2.3, -1, 1), SEESAW: (-2.1, 2.1, -.8, .8), HOUSE: (-1.2, 1.2, -1.1, 1.1)}


def num(v): return f"{v:.2f}".rstrip("0").rstrip(".") if v else "0"


def rnd(*k):
    h = 2166136261
    for v in k:
        for b in int(round(v)).to_bytes(8, "little", signed=True): h = (h ^ b) * 16777619 & 0xffffffff
    h ^= h >> 15; h = h * 2246822519 & 0xffffffff; h ^= h >> 13
    return (h * 3266489917 & 0xffffffff) / 2 ** 32


def whole(g): return max((q for q in getattr(g, "geoms", [g]) if q.geom_type == "Polygon"), key=lambda q: q.area, default=Polygon())


def rect(x, z, a, r, d=0):
    c, s = math.cos(a), math.sin(a); x0, x1, z0, z1 = r[0] - d, r[1] + d, r[2] - d, r[3] + d
    return Polygon([(x + u * c - v * s, z + u * s + v * c) for u, v in ((x0, z0), (x1, z0), (x1, z1), (x0, z1))])


def item(k, x, z, a, *v): return ",".join(map(num, (k, x, z, math.degrees(a) % 360, *v, *[0] * (5 - len(v)))))


def ring(g): return ",".join(f"{x:.2f},{z:.2f}" for x, z in list(g.exterior.coords)[:-1])


class Play:
    """pit: soft ground. hard: smooth concrete. things: (text, x, z) or (text, x, z, yaw). flat: outlines to be level. trees: (x, z, kind, size) as in a tile."""
    def __init__(s): s.pit, s.hard, s.things, s.flat, s.bays, s.trees, s.stand, s.told = [], [], [], [], [], [], [], {}


def lay(c, B, roads, A, geom, opened):
    s = Play(); p = f"{os.path.dirname(os.path.dirname(os.path.abspath(__file__)))}/tools/cities/{c.name}.play.json"
    d = json.load(open(p)) if os.path.exists(p) else {}
    no = [b[0].buffer(1.1, join_style=2) for b in B] + [LineString(r["p"]).buffer(r["hw"] + 3.6) for r in roads if not r["tunnel"]] + [g.buffer(3.7) for g in c.asphalt]
    no += [g.buffer(1.5) for g in A["water"]] + [l.buffer(w / 2 + 1.5) for l, w in A["stream"]] + [l.buffer(w + .4) for l, w in A["service"]] + [g.buffer(.5) for g in A["lot"]] + [Polygon(q["pad"]).buffer(.6) for q in c.courts]
    stop = STRtree(no); solid = lambda g: unary_union([no[i] for i in stop.query(g, predicate="intersects")] or [Polygon()])
    trunk = STRtree([Point(c.xy(*l[0])) for _, l in opened(c.name, "tree")] or [Point(0, 0)])
    ways = [l for l, w, _ in A["path"]]; wt = STRtree(ways) if ways else None
    parks = []
    for q in d.get("skate", []): parks.append((Point(q["at"]), q))
    done = []
    for q in c.el:  # skate parks: what is mapped as one, with what has been measured there
        t = q.get("tags", {})
        if q["type"] == "node" or "skateboard" not in t.get("sport", "") or (g := geom(c, q)) is None: continue
        m = min(parks, key=lambda a: a[0].distance(g), default=None)
        if m is None or m[0].distance(g) > 30: s.told[q["id"]] = "no obstacles known"; s.hard.append(g); continue
        skate(s, m[1], whole(g)); done.append(m[1]["name"])
    for _, q in parks:
        if q["name"] not in done and "outline" in q: skate(s, q, Polygon([(x + q["at"][0], z + q["at"][1]) for x, z in q["outline"]]))
    grounds(s, d.get("grounds", []), A)
    taken = unary_union(s.hard + s.pit) if s.hard or s.pit else Polygon()
    # playgrounds: outlines first, then lone points of the map and of the city that belong to none
    todo = []; soft = lambda q: q.get("tags", {}).get("surface", "")
    for q in c.el:
        t = q.get("tags", {})
        if t.get("leisure") != "playground": continue
        g = Point(c.xy(q["lat"], q["lon"])).buffer(6.5) if q["type"] == "node" else geom(c, q)
        if g is not None: todo.append((q["id"], whole(g), t.get("playground") == "splash_pad", soft(q)))
    have = STRtree([g for _, g, _, _ in todo] or [Point(0, 0)])
    for k, wet, r in (("structures", False, 7.0), ("splash", True, 5.5)):
        for x, z in d.get(k, []):
            if c.x0 < x < c.x0 + c.nx * 256 and c.z0 < z < c.z0 + c.nz * 256 and not len(have.query(Point(x, z), predicate="dwithin", distance=4 if wet else 14)): todo.append((int(abs(x) * 10 + abs(z)), Point(x, z).buffer(r), wet, ""))
    sw = [Point(q) for q in d.get("swings", [])]; st = STRtree(sw or [Point(0, 0)]); city = STRtree([Point(q) for q in d.get("structures", [])] or [Point(0, 0)])
    pits = []; laid = []
    for id_, g, wet, surf in todo:
        g = whole(g.buffer(0))
        if not (c.x0 + 40 < g.centroid.x < c.x0 + c.nx * 256 - 40 and c.z0 + 40 < g.centroid.y < c.z0 + c.nz * 256 - 40): s.told[id_] = "past the last tile"; continue
        if g.area < 25 or g.area > 2000 and wet: s.told[id_] = "outline too small"; continue
        c0 = g.centroid
        if g.area > 750:  # a whole park or schoolyard drawn as playground: the pit is a part of it, round the city's structure or its widest place
            at = [q for q in d.get("structures", []) if g.contains(Point(q))]; m = Point(at[0]) if at else shapely.maximum_inscribed_circle(g).coords[0]
            g = whole(g.buffer(-3).intersection(Point(m).buffer(11.5)))
        near = g.buffer(9); off = unary_union([solid(near), taken]); g = whole(g.difference(off.buffer(.3)))
        cross = [ways[i].buffer(1.3) for i in (wt.query(g, predicate="intersects") if wt else ())]
        if cross and (h := whole(g.difference(unary_union(cross)))).area > .55 * g.area: g = h
        for o in pits:
            if o.distance(g) < .6: g = whole(g.difference(o.buffer(.6)))
        g = whole(g.buffer(-1.2).buffer(1.2, quad_segs=5)).simplify(.06)
        if g.interiors: g = Polygon(g.exterior)
        if len(g.exterior.coords) > 9 and g.area > .96 * g.convex_hull.area:  # mapped as a circle of a dozen corners: rounder
            P = np.array(g.exterior.coords); g = Polygon(np.stack([P[:-1] * .71 + P[1:] * .29, P[:-1] * .29 + P[1:] * .71], 1).reshape(-1, 2)).simplify(.03)
        if g.area < 34: s.told[id_] = "no room between what stands there"; continue
        pits.append(g); laid.append((id_, g, wet, surf, off)); s.told[id_] = ""
    pt = STRtree(pits or [Point(0, 0)])
    for i, (id_, g, wet, surf, off) in enumerate(laid):  # each knows the pits round it, and the benches of those before it
        near = g.buffer(9); off = unary_union([off, *[pits[j].buffer(.6) for j in pt.query(near, predicate="intersects") if j != i], *[q for q in s.bays if q.intersects(near)]])
        place(s, id_, g, wet, surf, off, ways, wt, trunk, [sw[j] for j in st.query(g.buffer(3), predicate="intersects")] if sw else [], len(city.query(g.buffer(4), predicate="intersects")) > 0)
    s.flat = together(s.flat, [Polygon(q["pad"]) for q in c.courts])
    return s


def grounds(s, l, A):
    """Grounds measured by hand on the city's photographs. wood: outline under trees, "floor" what lies there; open: clearings, the first on top, each {"soft": earth dirt gravel grit sand mulch oldcourt, "p": outline};
    hard: outlines of slabs; trees: [x, z, "leafy" or "green", size .. 255]; cars: [x, z, bearing] standing there; set: things, see townYard() in src/kit_play.inc, "at" or a "line". Lots nobody has paved, by the map, are clearings of gravel as well."""
    say = lambda g, soft, wood=0: s.things.append((f"type=ground\nsoft={soft}\nwood={wood}\np={ring(g)}\n", *whole(g).representative_point().coords[0]))
    for q in l:
        if "wood" in q: g = Polygon(q["wood"]).buffer(0); A["wood"].append(g); say(whole(g), q.get("floor", "litter"), 1)
        over = Polygon()
        for o in q.get("open", []):
            g = Polygon(o["p"]); d = min(1.5, math.sqrt(g.area) / 12); g = g.buffer(-d, quad_segs=3).buffer(d, quad_segs=3).difference(over.buffer(.3))
            for g in getattr(g, "geoms", [g]):  # a hand of wood between two: they do not run into each other's colour
                if g.area > 4: s.pit.append(g); say(g, o["soft"]); over = over.union(g)
        s.hard += [Polygon(p).buffer(0) for p in q.get("hard", [])]
        s.trees += [(x, z, {"leafy": int(rnd(x * 10, z * 10) * 5), "green": 5, "young": 6, "cedar": 7}[k], v) for x, z, k, v in q.get("trees", [])]
        s.things += [("type=vehicle\nkind=car\n", x, z, math.radians(a - 90)) for x, z, a in q.get("cars", [])]
        for t in q.get("set", []):
            n = t.get("line"); x, z = t.get("at") or np.mean(n[:-1] if n[0] == n[-1] else n, axis=0)
            s.things.append(("type=yard\n" + "".join(f"{k}={','.join(f'{a:.2f},{b:.2f}' for a, b in v) if k == 'line' else v}\n" for k, v in t.items() if k not in ("at", "face", "note")), float(x), float(z), math.radians(t.get("face", 90) - 90)))
    here = [(x, z) for q in l for x, z, _ in q.get("cars", [])]
    for g in A["rough"]:
        g = whole(g); s.pit.append(g); say(g, "gravel")
        if any(g.distance(Point(p)) < 15 for p in here): continue
        way = unary_union([w.buffer(b + .5) for w, b in A["service"] if w.distance(g) < 1]); r = g.buffer(-3.2)  # no lines tell where to stand: with the nose to the edge, here and there
        for e in ([whole(r).exterior] if r.area > 1 else []):
            for t in np.arange(2, e.length - 2, 3.3):
                p, a, b = e.interpolate(t), e.interpolate(t - 1), e.interpolate(t + 1); y = math.atan2(b.y - a.y, b.x - a.x) + math.pi / 2
                f = LineString([(p.x + math.cos(y) * v, p.y + math.sin(y) * v) for v in (-2.4, 2.4)]).buffer(1, cap_style=2)
                if rnd(p.x * 10, p.y * 10) < .4 and g.contains(f) and not f.intersects(way) and not any(f.distance(o) < .5 for o in s.stand): s.stand.append(f); s.things.append(("type=vehicle\nkind=car\n", p.x, p.y, y))


def together(flat, courts, d=33):
    """Outlines so near each other that the grid of the land cannot give each a height of its own get one between them."""
    n = len(flat); G = flat + courts; t = STRtree(G); mate = list(range(len(G)))
    def root(i):
        while mate[i] != i: i = mate[i]
        return i
    for i, j in zip(*t.query(G, predicate="dwithin", distance=d)): mate[root(i)] = root(j)
    own = {}
    for i in range(len(G)): own.setdefault(root(i), []).append(i)
    return [shapely.MultiPolygon([q for i in l for q in getattr(G[i].buffer(0), "geoms", [G[i].buffer(0)])]) if len(l) > 1 else G[l[0]] for l in own.values() if min(l) < n]


def skate(s, q, g):
    x0, z0 = q["at"]; o = []; g = g.buffer(0)
    for k, x, z, a, *v in q["set"]: o.append(item(SKATE[k], x0 + x, z0 + z, math.radians(a), *v))
    t = f"type=skatepark\nmap={q['name']}\nset={';'.join(o)}\n"; m = g.representative_point()
    for n, b in enumerate(q.get("bowls", [])):
        P = [(x0 + x, z0 + z) for x, z in b["p"]]; hull = Polygon(P)
        t += f"bowl{n}=" + ",".join(map(num, (b["h"], b["run"], b["deck"], b["berm"], sum(1 << i for i in b["open"])))) + "," + ",".join(f"{x:.2f},{z:.2f}" for x, z in (P if hull.exterior.is_ccw else P)) + "\n"
        g = unary_union([g, hull.buffer(b["deck"] + b["berm"])])
    s.hard.append(g); s.flat.append(whole(g)); s.things.append((t, m.x, m.y))


def place(s, id_, g, wet, surf, off, ways, wt, trunk, swings, town):
    u = lambda k: rnd(id_ % 10 ** 9, k)
    m = g.representative_point(); E = g.exterior; L = E.length
    trees = [trunk.geometries[i].buffer(.75) for i in trunk.query(g.buffer(5), predicate="intersects")]; off = unary_union([off, *[t for t in trees if not g.buffer(.3).intersects(t)]])
    if wet:  # a spray pad: coloured concrete, level with the lawn
        s.hard.append(g.buffer(1)); s.flat.append(g.buffer(1)); s.things.append((f"type=playground\nhue={int(u(1) * 6)}\npit={ring(g)}\nwet=1\nset={item(SPLASH, m.x, m.y, u(2) * 6, math.sqrt(g.area / math.pi))}\n", m.x, m.y)); return
    near = [ways[i] for i in (wt.query(g, predicate="dwithin", distance=40) if wt else ())]; way = min(near, key=lambda l: l.distance(g), default=None)
    to = nearest_points(way, g)[0] if way is not None else None
    # the way in: where the kerb leaves a gap, a concrete tongue runs in and the main slide comes down on it
    best = None; gates = []
    for i in range(int(L / 1.2)):
        t = i * 1.2; p, a, b = E.interpolate(t), E.interpolate((t - .7) % L), E.interpolate((t + .7) % L); w = math.dist(a.coords[0], b.coords[0])
        if w < 1.1: continue
        n = ((b.y - a.y) / w, (a.x - b.x) / w)
        if g.contains(Point(p.x + n[0] * .3, p.y + n[1] * .3)): n = (-n[0], -n[1])
        out = LineString([(p.x, p.y), (p.x + n[0] * 3.4, p.y + n[1] * 3.4)]).buffer(1.2, cap_style=2)
        gates.append((p, n, t, (to.distance(p) if to else 0) * .12 + 3.5 * off.intersection(out).area / out.area + u(i) * .8))
    paths = unary_union([l.buffer(1.1) for l in near]) if near else Polygon()
    area = g.area; size = 3 if area > 300 else 2 if area > 150 or area > 120 and u(3) < .5 else 1
    if not town and size > 1 and u(4) < .3: size -= 1
    inner = g.buffer(-.55); shapely.prepare(inner)
    def frame(k, busy):
        best = None; r = ROOM[FRAME, k]
        for p, n, t, cost in gates:
            a = math.atan2(n[1], n[0])
            for back in (1.0, 1.8, 2.8, 4.0):
                x, z = p.x - n[0] * (back + r[1]), p.y - n[1] * (back + r[1])
                for f in (1, -1):
                    v = cost + back * .35 + (.2 if f > 0 else 0) * (u(5) < .5) + .06 * math.dist((x, z), g.centroid.coords[0])
                    if best is not None and v >= best[0]: continue
                    q = rect(x, z, a, (r[0], r[1], *((r[2], r[3]) if f > 0 else (-r[3], -r[2]))))
                    if inner.contains(q) and not (busy is not None and (busy.intersects(q) or LineString([(p.x, p.y), (x, z)]).buffer(1.3).intersects(busy))): best = (v, x, z, a, f, k, back, p, n, t, q)
        return best
    got, put = [], []
    axis = g.minimum_rotated_rectangle.exterior.coords; ax = math.atan2(axis[1][1] - axis[0][1], axis[1][0] - axis[0][0])
    x0, z0, x1, z1 = g.bounds; X, Z = (v.ravel() for v in np.meshgrid(np.arange(x0 + .5, x1, .7), np.arange(z0 + .5, z1, .7)))
    def fit(kind, room, want=None, d=.35):
        full = unary_union(got + keep) if got or keep else Polygon(); shapely.prepare(full); C = []
        for i in range(4):
            a = ax + i * math.pi / 2 + .35 * (u(kind) - .5); c, s_ = math.cos(a), math.sin(a); ok = np.ones(len(X), bool)
            for v in ((v, w) for v in (room[0] - d, room[1] + d) for w in (room[2] - d, room[3] + d)): ok &= shapely.contains_xy(inner, X + v[0] * c - v[1] * s_, Z + v[0] * s_ + v[1] * c)
            if not ok.any(): continue
            x, z = X[ok], Z[ok]; P = shapely.points(x, z)
            v = np.hypot(x - want.x, z - want.y) if want is not None else -.5 * np.minimum(4, shapely.distance(full, P) if not full.is_empty else 4) - .25 * np.minimum(3, shapely.distance(E, P)) + .4 * np.modf(np.abs(np.sin(x * 12.9898 + z * 78.233 + i)) * 43758.5)[0]
            C += zip(v.tolist(), x.tolist(), z.tolist(), [a] * len(x))
        for v, x, z, a in sorted(C):
            q = rect(x, z, a, room, d)
            if inner.contains(q) and not full.intersects(q): return v, x, z, a, q
        return None
    def add(kind, room, *v, want=None):
        b = fit(kind, room, want)
        if b is None: return False
        got.append(b[4]); put.append(item(kind, *b[1:4], *v)); return True
    keep = []; mask = int(u(8) * 4); hang = swings or not town and u(7) < .7 and area > 95; w = swings[0] if swings else None
    def swing(): return area > 190 and add(SWING, ROOM[SWING, 2], 2, mask, want=w) or add(SWING, ROOM[SWING, 1], 1, mask & 1, want=w)
    if swings: swing()  # where the city has them, and the tower takes what is left
    for k in range(size, 0, -1):
        if best := frame(k, got[0] if got else None): break
    if not best and got:
        got, put = [], []
        if best := frame(1, None): pass
        else: swing()
    if best:
        _, x, z, a, f, k, back, gp, gn, gt, q = best; got.append(q); put.append(item(FRAME, x, z, a, k, f, int(u(6) * 1000)))
    else: gp, gn, gt, _ = min(gates, key=lambda q: q[3]); back = 1.2
    tongue = LineString([(gp.x + gn[0] * .6, gp.y + gn[1] * .6), (gp.x - gn[0] * (back + .25), gp.y - gn[1] * (back + .25))]).buffer(1.15, cap_style=2) if best else Polygon()
    keep = [tongue.buffer(.2)] if best else []
    if hang and not any(p.startswith(f"{SWING},") for p in put): swing()
    list_ = [RIDER, SPINNER, DOME, NET, BEAM, SLIDE, MONKEY, SEESAW, HOUSE]; list_.sort(key=lambda k: u(20 + k) + (.35 if k == NET and area < 270 or k == SLIDE and area < 220 else 0))
    room = 1 + int(area / 85); n = 0
    for k in list_:
        if n >= room: break
        if sum(q.area for q in got) > .55 * area: break
        if add(k, ROOM[k], int(u(30 + k) * 6), int(u(40 + k) * 6)): n += 1
        if k == RIDER and n < room and add(k, ROOM[k], int(u(50) * 6), int(u(51) * 6) + 1): n += 1
    if not put: add(RIDER, ROOM[RIDER], 1, 1)
    # smooth concrete round it, wide enough to roll along; only near the way in where the pit is small
    band = g.buffer(2.1, quad_segs=5)
    if area < 130 and u(10) < .6: band = band.intersection(Point(gp).buffer(9)).buffer(-.2).buffer(.2)
    # and beside it a bay with a bench or two, and at the larger ones something to grind
    bays = []; extra = []; bench = 0; other = unary_union([h for h in s.hard if h.distance(g) < 9])
    spots = [(gt + 3.4) % L, (gt - 3.4) % L] + [(gt + L * f) % L for f in (.33, .62, .8, .47)]
    for i, t in enumerate(spots):
        p, a, b = E.interpolate(t), E.interpolate((t - .9) % L), E.interpolate((t + .9) % L); w = math.dist(a.coords[0], b.coords[0]) or 1
        tx, tz = (b.x - a.x) / w, (b.y - a.y) / w; nx, nz = tz, -tx
        if g.contains(Point(p.x + nx * .3, p.y + nz * .3)): nx, nz = -nx, -nz
        if not band.intersects(Point(p.x + nx, p.y + nz)): continue
        ang = math.atan2(-nz, -nx); play_ = i > 1 and area > 140 and not extra and u(60 + i) < .8
        h, dep = (3.0, 3.1) if play_ else (1.35, 1.7)
        q = rect(p.x + nx * (1.8 + dep / 2), p.y + nz * (1.8 + dep / 2), ang, (-dep / 2, dep / 2, -h, h))
        if off.intersects(q.buffer(.3)) or other.intersects(q.buffer(.3)) or paths.intersects(q) or any(q.distance(o) < 1 for o in bays) or g.intersects(q): continue
        if play_:
            k = int(u(61) * 3); x, z = p.x + nx * 3.7, p.y + nz * 3.7; al = math.atan2(tz, tx); extra.append(q)
            put.append(item(SKATE["bar"], x, z, al, 3.6, .34) if k == 0 else item(SKATE["ledge"], x, z, al, 3.2, 1.3, .2) if k == 1 else item(SKATE["ledge"], x, z, al, 3.2, .45, .42))
        elif bench < (3 if area > 200 else 2):
            put.append(item(BENCH, p.x + nx * 2.95, p.y + nz * 2.95, ang)); bench += 1
            if bench == 1: put.append(item(BIN, p.x + nx * 2.85 + tx * 1.7 * (1 if u(62) < .5 else -1), p.y + nz * 2.85 + tz * 1.7 * (1 if u(62) < .5 else -1), ang)); q = q.union(rect(p.x + nx * 2.85, p.y + nz * 2.85, ang, (-.6, .6, -2.2, 2.2)))
        else: continue
        bays.append(q); s.bays.append(q)
    link = Polygon()
    if way is not None and (d := way.distance(band)) < 34 and d > .1:
        a, b = nearest_points(way, band); l = LineString([a, b]); l = LineString([a, l.interpolate(l.length + 0)]).buffer(1.1, cap_style=3)
        if off.intersection(l.buffer(-.2)).area < .3: link = l
    hard = unary_union([band, *bays, link]).difference(off).buffer(-.55).buffer(.55, quad_segs=3); hard = unary_union([q for q in getattr(hard, "geoms", [hard]) if q.area > 5 and q.distance(gp) < 14] or [Polygon()])
    hard = unary_union([hard.difference(g), tongue.intersection(g.buffer(.7)).difference(off)])
    # the kerb stands on the edge of the pit, open where one comes in
    gap = Point(gp).buffer(1.35); rim = g.buffer(-.15, join_style=2)
    k = LineString([*rim.exterior.coords]) if not best else rim.exterior.difference(gap)
    if k.geom_type == "MultiLineString": k = shapely.line_merge(k)
    lines = [q for q in getattr(k, "geoms", [k]) if q.length > .8]
    if not best: lines = [LineString(rim.exterior)]
    wood = area < 200 and u(11) < .22; sort = "sand" if "sand" in surf else "gravel" if "gravel" in surf else "chips" if "wood" in surf or u(12) < .86 else "sand" if u(12) < .95 else "rubber"
    t = f"type=playground\nhue={int(u(13) * 6)}\nsoft={sort}\npit={ring(g)}\nwood={int(wood)}\nset={';'.join(put)}\n" + "".join(f"kerb{i}=" + ",".join(f"{x:.2f},{z:.2f}" for x, z in q.simplify(.04).coords) + "\n" for i, q in enumerate(lines[:4]))
    s.pit.append(g.difference(tongue)); s.flat.append(whole(unary_union([g, hard.buffer(.3)]).buffer(.4))); s.things.append((t, m.x, m.y))
    if not hard.is_empty: s.hard.append(hard)
