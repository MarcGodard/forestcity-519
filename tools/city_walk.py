#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.1", "numpy", "scipy", "pillow"]
# ///
"""Walks every sidewalk, path, crossing, median and kerb of a pack and tells what a player would meet. After every bake that touched land or streets:

  uv run tools/city_walk.py look cities/london-on.city build/walk        what the pack and the map data tell, a few minutes; writes the ways for the game
  uv run tools/city_walk.py shots build/walk batch LIST OUT [n] [m]       a list for GRIDLOCK_SHOTS: the n worst places of each kind in that batch and m drawn by lot, each at eye height along the way and from above
  uv run tools/city_walk.py table build/walk [batch]                      all of it in one table, worst first; with the lines "stroll" of the game (build/walk/stroll*.log)

Between the two the game says what stands in the way, with its own bodies (word sidewalks of linux/stroll.inc, no window):

  play - 320 180 13 0 0 0 0 1 60 0:sidewalks=0,4        GRIDLOCK_WAYS=build/walk/ways.bin, part 0 of 4

Every finding: kind, x, z, how bad (metres or square metres), words. Numbers of the first walk in llm-wiki/streets.md."""
import sys, os, json, glob, math, struct, zlib; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from collections import Counter, defaultdict
from multiprocessing import Pool
import numpy as np
from scipy import ndimage as nd
import shapely
from shapely import STRtree
from shapely.geometry import LineString, Point, Polygon
import city_signs as S

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROAD, WALK, GRASS, LOT, WATER, WOOD, FARM, SAND, YARD, PITCH, DECK, PATH, PAVED, APRON, GRAVEL, BANK, SETT, SOFFIT = range(18); NONE = 255
T = 256; RES = .25; N = int(T / RES); B = 4  # tiles of a block; one more all round it is loaded
FOOT = np.zeros(256, bool); FOOT[[WALK, APRON, PATH, PAVED, DECK]] = True             # made to be walked on
FIRM = FOOT.copy(); FIRM[[ROAD, LOT, SETT, GRAVEL, SAND]] = True                       # nobody misses a path there
CAR = np.zeros(256, bool); CAR[[ROAD, SETT, DECK]] = True
# as people see them: the first that holds a place has it. x0, z0, x1, z1
PLACES = [("1 downtown, Richmond Row, Blackfriars, Forks", (-1150, -1350, 750, 750)), ("2 Woodfield, Old East", (300, -1700, 3000, 450)), ("3 Wortley, Old South", (-1700, 500, 1700, 3100)),
          ("4 Western, Oxford west", (-4200, -3900, 300, 750)), ("5 north", (-3500, -8000, 3000, -1300)), ("6 east", (1500, -5000, 9000, 3000)), ("7 south", (-2600, 2500, 7000, 8000)),
          ("8 west and Byron", (-9000, -1500, -1500, 5500)), ("9 northwest", (-9500, -8000, -3000, 0)), ("10 southwest and Lambeth", (-9000, 5000, -1000, 11000)), ("11 outside", (-1e6, -1e6, 1e6, 1e6))]
batch = lambda x, z: next(i for i, (_, b) in enumerate(PLACES) if b[0] <= x < b[2] and b[1] <= z < b[3])

pack = None


def layers(u):
    p = 1; o = []; sg = lambda a: np.where(a > 32767, a.astype(int) - 65536, a)
    for _ in range(u[0]):
        k, nv, ni = struct.unpack_from("<BII", u, p); p += 9; x = sg(S.steps(u, p, nv, 2)); p += 2 * nv; z = sg(S.steps(u, p, nv, 2)); p += 2 * nv
        if k & 128: p += 2 * nv
        if k == BANK: p += nv
        w = 2 if nv < 65536 else 4; o.append((k & 127, np.column_stack([x / 64, z / 64]), np.array(S.laced(u, p, ni, w)).reshape(-1, 3))); p += ni * w
    e = []
    for _ in range(5): n = struct.unpack_from("<I", u, p)[0]; e.append(np.frombuffer(u, "<i2", 4 * n, p + 4).reshape(-1, 4) / 64); p += 4 + 8 * n
    p += 4 + 4 * struct.unpack_from("<I", u, p)[0]; h = []; c = struct.unpack_from("<H", u, p)[0]; p += 2
    for _ in range(c):
        kind, fl, H, y0 = struct.unpack_from("<BBHH", u, p); n = u[p + 19]
        # 19 bytes, how many corners, the corners, then its convex parts: as fixed() of city_signs.py
        q = p + 20; P = np.frombuffer(u, "<i2", 2 * n, q).reshape(-1, 2) / 64; q += 4 * n; k = u[q]; q += 1
        for _ in range(k): q += 1 + u[q]
        h.append((kind & 63, H / 100, y0 / 100, P)); p = q
    return o, e, h


def raster(L):
    K = np.full((N, N), NONE, np.uint8)
    for k, V, ix in L:
        if k == SOFFIT: continue
        for t in ix:
            q = V[t]; lo = np.maximum(np.floor(q.min(0) / RES - .5).astype(int), 0); hi = np.minimum(np.ceil(q.max(0) / RES + .5).astype(int), N)
            if (hi <= lo).any(): continue
            X = (np.arange(lo[0], hi[0]) + .5) * RES; Y = (np.arange(lo[1], hi[1]) + .5) * RES; (ax, ay), (bx, by), (cx, cy) = q; A = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax)
            if A == 0: continue
            v = ((X[None] - ax) * (cy - ay) - (Y[:, None] - ay) * (cx - ax)) / A; w = ((bx - ax) * (Y[:, None] - ay) - (by - ay) * (X[None] - ax)) / A
            M = (v >= 0) & (w >= 0) & (v + w <= 1); s = K[lo[1]:hi[1], lo[0]:hi[0]]
            s[M & ((s == NONE) | (s == WATER))] = k  # a deck lies over its water, as in TownTile::hit()
    return K


class Block:
    def __init__(self, a, b):
        self.x0, self.z0 = pack.x0 + (a - 1) * T, pack.z0 + (b - 1) * T; M = (B + 2) * N; self.K = np.full((M, M), NONE, np.uint8); self.edge = []; self.house = []; self.a, self.b = a, b
        for j in range(B + 2):
            for i in range(B + 2):
                t = a - 1 + i, b - 1 + j
                if not (0 <= t[0] < pack.nx and 0 <= t[1] < pack.nz) or not (u := pack.tile(*t)): continue
                L, e, h = layers(u); self.K[j * N:j * N + N, i * N:i * N + N] = raster(L); o = np.array([pack.x0 + t[0] * T, pack.z0 + t[1] * T])
                if 0 < i <= B and 0 < j <= B: self.edge.append(e[0] + np.tile(o, 2)); self.house += [(k, H, y, P + o) for k, H, y, P in h]
        self.lo = np.array([pack.x0 + a * T, pack.z0 + b * T]); self.hi = self.lo + B * T
    def at(self, P):
        i = ((P[..., 0] - self.x0) / RES).astype(int); j = ((P[..., 1] - self.z0) / RES).astype(int); M = len(self.K); ok = (i >= 0) & (j >= 0) & (i < M) & (j < M)
        return np.where(ok, self.K[np.clip(j, 0, M - 1), np.clip(i, 0, M - 1)], NONE)
    def mine(self, P): return ((P >= self.lo) & (P < self.hi)).all(-1)


def points(p, step=1.0):
    """Points along a line, with the way it runs there."""
    p = np.asarray(p, float); d = np.diff(p, axis=0); l = np.hypot(*d.T); ok = l > 1e-3
    if not ok.any(): return np.zeros((0, 2)), np.zeros((0, 2))
    p = np.vstack([p[:-1][ok], p[-1]]); d = d[ok]; l = l[ok]; s = np.concatenate([[0], np.cumsum(l)]); n = max(1, int(s[-1] / step)); at = (np.arange(n) + .5) * s[-1] / n
    i = np.clip(np.searchsorted(s, at, "right") - 1, 0, len(l) - 1); u = d[i] / l[i, None]; return p[i] + u * (at - s[i])[:, None], u


ACROSS = np.arange(-1, 11.01, .25)


def beside(bl, r):
    """Of one road, each metre on each side: middle and width of its sidewalk (0: none), and what lies there instead."""
    o = []; P, U = points(r["p"])
    if not len(P): return o
    m = bl.mine(P)
    if not m.any(): return o
    for side in (1, -1):
        n = np.stack([-U[:, 1], U[:, 0]], 1) * side; off = r["hw"] + ACROSS; Q = P[m][:, None] + n[m][:, None] * off[None, :, None]; K = bl.at(Q); W = np.isin(K, (WALK, APRON))
        for i, s in enumerate(np.flatnonzero(m)):
            w = W[i]; c = width = 0
            if w.any():
                a = int(w.argmax()); b = a
                while b + 1 < len(w) and w[b + 1]: b += 1
                if b - a >= 3: c = off[(a + b) // 2] if (a + b) % 2 == 0 else (off[(a + b) // 2] + off[(a + b) // 2 + 1]) / 2; width = (b - a + 1) * .25
            k = K[i, 4:24]; o.append((int(s), side, float(c), float(width), int(np.bincount(k[k < 250], minlength=20).argmax()) if (k < 250).any() else 255, bool(CAR[k].mean() > .6)))
    return o


def work(ab):
    bl = Block(*ab); F = []; walks = {}; way = {}
    if (bl.K == NONE).all(): return F, walks, way
    lo, hi = bl.lo, bl.hi; box = shapely.box(*lo, *hi)
    for i in G["rt"].query(box): walks[int(i)] = beside(bl, pack.roads[G["ri"][i]])
    for i in G["wt"].query(box):  # paths of the map: what lies where they run
        q = G["ways"][i]; P, U = points(q["p"]); m = bl.mine(P) if len(P) else np.zeros(0, bool)
        if not m.any(): continue
        n = np.stack([-U[:, 1], U[:, 0]], 1)[m]; reach = 5 if q["kind"] == "sidewalk" else 1.25; off = np.arange(-reach, reach + .01, .25); K = bl.at(P[m][:, None] + n[:, None] * off[None, :, None]); c = K[:, len(off) // 2]
        good = FOOT[K].any(1) | FIRM[K[:, len(off) // 2 - 2:len(off) // 2 + 3]].any(1); way[int(i)] = [(int(s), bool(g), int(k)) for s, g, k in zip(np.flatnonzero(m), good, c)]
        if q["kind"] == "crossing":
            up = np.isin(K[:, len(off) // 2 - 1:len(off) // 2 + 2], (GRASS, PAVED)).all(1); l, k = nd.label(up)
            for s in nd.find_objects(l):
                a, b = s[0].start, s[0].stop
                if b - a >= 1 and a > 1 and b < len(up) - 1 and CAR[c[:a]].any() and CAR[c[b:]].any(): x, z = P[m][(a + b) // 2]; F.append(("median across a crossing", x, z, float(b - a), q["name"] or str(q["id"])))
    for kind, H, y0, P in bl.house:
        if y0 > 2.6 or kind == 9 or len(P) < 3: continue
        g = Polygon(P); g = g if g.is_valid else g.buffer(0); g = g.buffer(-.3)
        if g.is_empty: continue
        x0, z0, x1, z1 = g.bounds; X, Z = np.meshgrid(np.arange(x0, x1, .5) + .25, np.arange(z0, z1, .5) + .25); ok = shapely.contains_xy(g, X, Z)
        if not ok.any(): continue
        Q = np.stack([X[ok], Z[ok]], 1); K = bl.at(Q)
        for w, ks in (("building over road", (ROAD, SETT)), ("building over path", (PATH,))):
            m = np.isin(K, ks); a = m.sum() * .25
            if a >= 1: x, z = Q[m][len(Q[m]) // 2]; F.append((w, x, z, float(a), f"kind {kind}"))
    for i in G["ht"].query(box):  # islands of the city's own map
        g = G["holes"][i]; p = g.representative_point()
        if not (lo[0] <= p.x < hi[0] and lo[1] <= p.y < hi[1]): continue
        x0, z0, x1, z1 = g.bounds; X, Z = np.meshgrid(np.arange(x0, x1, .4) + .2, np.arange(z0, z1, .4) + .2); ok = shapely.contains_xy(g, X, Z)
        if ok.sum() < 6: continue
        K = bl.at(np.stack([X[ok], Z[ok]], 1)); s = CAR[K].mean()
        if s > .6: F.append(("median missing", p.x, p.y, float(g.area), f"{s:.0%} of it is road"))
        elif s > .3: F.append(("median cut short", p.x, p.y, float(g.area * s), f"{s:.0%} of it is road"))
    F += kerbs(bl) + bare(bl)
    return F, walks, way


def kerbs(bl):
    """Kinks, spurs and crumbs of the edge between asphalt and what stands higher."""
    o = []; E = np.concatenate(bl.edge) if bl.edge else np.zeros((0, 4))
    if not len(E): return o
    key = lambda p: (round(p[0] * 64), round(p[1] * 64)); nxt = defaultdict(list); prev = Counter()
    for a in E: nxt[key(a[:2])].append(key(a[2:])); prev[key(a[2:])] += 1
    used = set(); runs = []
    for s in sorted(nxt, key=lambda k: prev[k]):  # open ends first
        while nxt[s]:
            r = [s]; k = s
            while nxt[k]: k = nxt[k].pop(); r.append(k)
            runs.append(np.array(r, float) / 64)
    for r in runs:
        d = np.diff(r, axis=0); l = np.hypot(*d.T); L = l.sum(); shut = len(r) > 3 and np.allclose(r[0], r[-1])
        if shut and L < 4:
            if CAR[bl.at(r[None, 0])].any(): o.append(("kerb round a crumb", *r[0], float(L), f"{L:.1f} m round"))
            continue
        a = np.arctan2(d[:, 1], d[:, 0]); t = np.degrees((np.diff(a) + np.pi) % (2 * np.pi) - np.pi)
        for i in np.flatnonzero(np.abs(t) > 140):
            p = r[i + 1]
            if min(l[i], l[i + 1]) < .15: continue
            K = bl.at(p + np.array([(x, z) for x in np.arange(-1, 1.1, .5) for z in np.arange(-1, 1.1, .5)]))
            if (np.isin(K, (ROAD, SETT))).mean() > .15: o.append(("kerb with a spike", *p, float(abs(t[i])), f"turns {abs(t[i]):.0f} degrees"))
        for i in range(len(d) - 2):  # out and back again within a step: a tooth
            if l[i + 1] < .8 and t[i] * t[i + 1] < 0 and min(abs(t[i]), abs(t[i + 1])) > 55 and l[i] > .4 and l[i + 2] > .4 and l[i + 1] > .25:
                p = r[i + 1]; K = bl.at(p + np.array([(x, z) for x in np.arange(-1, 1.1, .5) for z in np.arange(-1, 1.1, .5)]))
                if (np.isin(K, (ROAD, SETT))).mean() > .25: o.append(("kerb with a jog", *p, float(l[i + 1]), f"{l[i + 1]:.1f} m aside"))
    return o


def bare(bl):
    """Where the ground stands a curb above the road and nothing closes the gap."""
    K = bl.K; n = N; I = slice(n, n + B * n); up = np.isin(K, (WALK, GRASS, YARD, PATH, PAVED)); low = np.isin(K, (ROAD, SETT)); M = np.zeros(K.shape, bool)
    for ax in (0, 1):
        a, b = (low[:-1], up[1:]) if ax == 0 else (low[:, :-1], up[:, 1:]); c, d = (up[:-1], low[1:]) if ax == 0 else (up[:, :-1], low[:, 1:]); h = (a & b) | (c & d)
        if ax == 0: M[:-1] |= h
        else: M[:, :-1] |= h
    M = M[I, I]; J, X = np.nonzero(M)
    if not len(J): return []
    P = np.stack([bl.lo[0] + (X + .5) * RES, bl.lo[1] + (J + .5) * RES], 1); E = np.concatenate(bl.edge) if bl.edge else np.zeros((0, 4)); far = np.ones(len(P), bool)
    if len(E): far[STRtree(shapely.linestrings(E.reshape(-1, 2, 2))).query(shapely.points(P), predicate="dwithin", distance=.45)[0]] = False
    Q = np.zeros(M.shape, bool); Q[J[far], X[far]] = True; l, k = nd.label(nd.binary_dilation(Q, np.ones((3, 3)), 2)); o = []
    for i, s_ in enumerate(nd.find_objects(l)):
        g = max(s_[0].stop - s_[0].start, s_[1].stop - s_[1].start) * RES - 1
        if g >= 1: y, x = np.argwhere(l[s_] == i + 1)[0]; o.append(("no curb face", bl.lo[0] + (s_[1].start + x) * RES, bl.lo[1] + (s_[0].start + y) * RES, float(g), f"{g:.0f} m open"))
    return o


def runs(flag):
    l, n = nd.label(flag); return [(s[0].start, s[0].stop) for s in nd.find_objects(l)]


def mapped(c):
    """Ways of the map for whoever walks or rides a bicycle, and the city's islands."""
    seen = set(); W = []
    for f in sorted(glob.glob(f"{ROOT}/citydata/{NAME}/*.json")):
        for q in json.load(open(f)):
            t = q.get("tags", {}); h = t.get("highway")
            if q["type"] != "way" or q["id"] in seen or h not in ("footway", "cycleway", "path", "track", "steps", "pedestrian", "bridleway") or t.get("area") == "yes" or len(q.get("geometry", [])) < 2: continue
            seen.add(q["id"]); k = {"sidewalk": "sidewalk", "crossing": "crossing", "traffic_island": "island"}.get(t.get("footway")) or {"footway": "footpath", "pedestrian": "footpath", "bridleway": "path"}.get(h, h)
            if t.get("tunnel") == "building_passage" or t.get("indoor") in ("yes", "corridor") or t.get("covered") == "yes" or str(t.get("level", "0")) not in ("0", "0;1"): continue  # inside a house
            if t.get("tunnel") not in (None, "no"): k = "tunnel"
            W.append(dict(id=q["id"], kind=k, name=t.get("name", ""), p=np.array([c.xy(g["lat"], g["lon"]) for g in q["geometry"]]), ends=(q["nodes"][0], q["nodes"][-1]), bridge=t.get("bridge") not in (None, "no")))
    import city_roads as R
    with open(f"{ROOT}/citydata/{NAME}/open/road.json") as f: whole, small = R.asphalt([[c.xy(*p) for p in l] for _, l in json.load(f)])
    return W, [g for g in small if 4 < g.area < 1500]


G = {}; NAME = "london-on"


def look(path, out):
    global pack
    os.makedirs(out, exist_ok=True); pack = c = S.Pack(NAME, path); W, holes = mapped(c); x1, z1 = c.x0 + c.nx * T, c.z0 + c.nz * T
    from scipy.spatial import cKDTree
    p = f"{ROOT}/citydata/{NAME}/open/sidewalk.json"; own = [np.array([c.xy(*q) for q in l]) for _, l in json.load(open(p)) if len(l) > 1] if os.path.exists(p) else []; G["real"] = cKDTree(np.concatenate([points(l)[0] for l in own])) if own else None
    if own: W = [w for w in W if w["kind"] != "sidewalk"] + [dict(id=0, kind="sidewalk", name="", p=l, ends=(-1, -1), bridge=False) for l in own]
    way_ = STRtree([LineString([(x, z) for x, z in r["p"]]) for r in c.roads]); holes = [g for g in holes if len(way_.query(g, predicate="dwithin", distance=14))]  # beside a road: a hole between two lots is none
    ri = [i for i, r in enumerate(c.roads) if r["town"] and r["rank"] >= 2 and not r["tunnel"] and not r["bridge"]]
    G.update(ri=ri, rt=STRtree([LineString(c.roads[i]["p"]) for i in ri]), ways=W, wt=STRtree([LineString(w["p"]) for w in W]), holes=holes, ht=STRtree(holes)); F = []; side = defaultdict(list); there = defaultdict(list)
    jobs = [(a, b) for b in range(0, c.nz, B) for a in range(0, c.nx, B)]
    with Pool(int(os.environ.get("N", 5))) as p:
        for f, w, y in p.imap_unordered(work, jobs):
            F += f
            for i, l in w.items(): side[i] += l
            for i, l in y.items(): there[i] += l
    print(f"{len(holes)} islands of the city's map, {len(ri)} town streets, {len(W)} ways on foot", flush=True)
    ways = []; ID = []; total = Counter()
    def put(i, P, U, half):  # for the game: way, where, along, half its width
        if len(P): ways.append(np.column_stack([np.full(len(P), i), P, U, half]).astype("<f4"))
    ends = [Point(c.nodes[n]) for r in (c.roads[i] for i in ri) for n in r["ends"]]; et = STRtree(ends)
    for k, i in enumerate(ri):
        r = c.roads[i]; P, U = points(r["p"]); nm = c.str[r["name"]] if r["name"] < len(c.str) else ""
        for sd in (1, -1):
            l = sorted(q for q in side[k] if q[1] == sd)
            if not l: continue
            s = np.array([q[0] for q in l]); mid = np.array([q[2] for q in l]); wd = np.array([q[3] for q in l]); car = np.array([q[5] for q in l]); what = np.array([q[4] for q in l]); n = np.stack([-U[s][:, 1], U[s][:, 0]], 1) * sd; Q = P[s] + n * mid[:, None]
            on = wd > .9; total["sidewalk"] += int(on.sum())
            if G["real"] and on.any():  # the city has measured its own
                far = np.zeros(len(on), bool); far[on] = G["real"].query(Q[on])[0] > 6; total["of it not on the city's map"] += int(far.sum())
                for a, b in runs(nd.binary_closing(far, np.ones(9)) & on):
                    if b - a > 30: x, z = Q[(a + b) // 2]; F.append(("sidewalk that London does not have", x, z, float(b - a), nm))
            ID.append(("sidewalk", nm)); put(len(ID) - 1, Q[on], U[s][on], -wd[on] / 2)  # below 0: goes up with its street
            for a, b in runs(~on & ~car):  # ends though the street goes on
                if b - a < 3: continue
                x, z = (P[s] + n * (r["hw"] + 3))[(a + b) // 2]; end = min(a, len(on) - b)
                if G["real"] and not (G["real"].query((P[s] + n * (r["hw"] + 3))[a:b])[0] < 5).mean() > .5: continue  # London has none there either
                if on.any() and not (a == 0 and b == len(on)):
                    if end > 14 or not len(et.query(Point(x, z), predicate="dwithin", distance=r["hw"] + 16)): F.append(("sidewalk with a gap", x, z, float(b - a), f"{nm}, {CLASS[what[(a + b) // 2]]} there"))
                elif b - a > 25: F.append(("street without its sidewalk", x, z, float(b - a), f"{nm}, {CLASS[what[(a + b) // 2]]} there"))
    joint = Counter(e for w in W for e in w["ends"]); roadnear = way_
    for i, w in enumerate(W):
        P, U = points(w["p"]); l = sorted(there.get(i, ()))
        if not l: continue
        s = np.array([q[0] for q in l]); ok = np.array([q[1] for q in l]); cl = np.array([q[2] for q in l]); total["mapped sidewalk" if w["kind"] == "sidewalk" else w["kind"]] += len(l)
        if w["kind"] == "tunnel": F.append(("tunnel of a path left out", *P[s[len(s) // 2]], float(len(l)), w["name"] or "without a name")); continue
        if w["kind"] in ("footpath", "cycleway", "path", "steps", "track", "island"): ID.append((w["kind"], w["name"])); put(len(ID) - 1, P[s], U[s], {"cycleway": 1.5, "path": 1.5, "track": 1.5}.get(w["kind"], .95) * np.ones(len(s)))
        for a, b in runs(~ok):
            if b - a < 2: continue
            x, z = P[s[(a + b) // 2]]; e = a == 0 or b == len(ok); t = CLASS[cl[(a + b) // 2]]
            if w["kind"] == "sidewalk": F.append(("mapped sidewalk missing", x, z, float(b - a), f"{t} there")) if b - a > 8 else None
            elif w["kind"] in ("crossing", "island"): continue
            elif e and b - a < 9 and len(roadnear.query(Point(x, z), predicate="dwithin", distance=16)): F.append(("path stops short of the street", x, z, float(b - a), f"{w['kind']} {w['name']}, {t} there"))
            else: F.append((f"{w['kind']} missing", x, z, float(b - a), f"{w['name'] or 'without a name'}, {t} there"))
    np.concatenate(ways).tofile(f"{out}/ways.bin"); F = [(k, round(float(x), 1), round(float(z), 1), round(float(v), 1), t) for k, x, z, v, t in F if c.x0 < x < x1 and c.z0 < z < z1]
    json.dump(dict(found=F, ids=ID, km={k: round(v / 1000, 1) for k, v in total.items()}), open(f"{out}/look.json", "w")); print("km:", {k: round(v / 1000, 1) for k, v in total.items()})


CLASS = dict(enumerate("road sidewalk grass lot water wood field sand yard pitch deck path paved apron gravel bank sett soffit".split())) | {255: "nothing"}
METRES = ("gap", "missing", "short", "without", "tunnel")


def table(out, only=None):
    d = json.load(open(f"{out}/look.json")); F = [tuple(q) for q in d["found"]]; ids = d["ids"]
    for f in sorted(glob.glob(f"{out}/stroll*.log")):
        for l in open(f, errors="replace"):
            q = l.rstrip("\n").split("|")  # stroll|kind|x|z|how bad|way|words
            if q[0] == "stroll" and len(q) == 7: w = int(q[5]); F.append((q[1], float(q[2]), float(q[3]), float(q[4]), f"{q[6]}; {' '.join(ids[w]) if w >= 0 else 'lane'}"))
    by = defaultdict(lambda: defaultdict(list))
    for q in F: by[q[0]][batch(q[1], q[2])].append(q)
    n = len(PLACES); print("km walked:", d["km"]); print(f"{'':44}{'all':>7}{'sum':>9}  " + "".join(f"{i + 1:>6}" for i in range(n)))
    for k in sorted(by, key=lambda k: -sum(map(len, by[k].values()))): v = [q for l in by[k].values() for q in l]; print(f"{k:44}{len(v):7}{sum(q[3] for q in v):9.0f}  " + "".join(f"{len(by[k].get(i, ())):6}" for i in range(n)))
    json.dump(F, open(f"{out}/all.json", "w"))
    show = int(os.environ.get("SHOW", 5))
    for k in by:
        if k.startswith("curb brushed") and only is None: continue
        l = [q for i, v in by[k].items() if only is None or i == only - 1 for q in v]; l.sort(key=lambda q: -q[3])
        if l and show: print(f"\n{k}: {len(l)}"); [print(f"  {x:9.1f} {z:9.1f} {v:7.1f}  {t}") for _, x, z, v, t in l[:show]]


def shot(name, x, z, ux, uz, back=7.0):
    """Nobody about, no car: he looks along the way, then down from 28 m."""
    yaw = math.degrees(math.atan2(uz, ux)); a, b = x - ux * back, z - uz * back
    return f"play {name} 960 540 13 {a:.1f} 0 {b:.1f} {yaw:.0f} 3 60 0:free 0:sky=1,1 0:date=2026,7,15,13 0:without=6 0-1.52:eye={a:.2f},1.6,{b:.2f},{yaw:.0f},-9 1.5:snap=1 1.53-3:eye={x - ux * 6:.2f},28,{z - uz * 6:.2f},{yaw:.0f},-78 2.9:snap=1"


def shots(out, only, path, to, n=3, m=30):
    F = json.load(open(f"{out}/all.json")); W = np.fromfile(f"{out}/ways.bin", "<f4").reshape(-1, 6); from_ = json.load(open(f"{out}/look.json"))["ids"]
    from scipy.spatial import cKDTree
    t = cKDTree(W[:, 1:3]); by = defaultdict(list); o = []; note = {}
    for q in F:
        if batch(q[1], q[2]) == only - 1: by[q[0]].append(q)
    def add(name, x, z, text, back=7.0):
        d, i = t.query((x, z)); u = W[i, 3:5]; o.append(shot(f"{to}/{name}", x, z, *u, back)); note[name] = dict(x=x, z=z, text=text)
    for k, l in sorted(by.items(), key=lambda q: -len(q[1])):
        l.sort(key=lambda q: -q[3]); had = []
        for q in l:
            if len(had) < n and all(math.dist(q[1:3], h) > 60 for h in had): had.append(q[1:3]); add(f"{k.replace(' ', '-').replace('/', '')}-{len(had)}", q[1], q[2], f"{k}: {q[3]}, {q[4]} ({len(l)} of them in this batch)")
    mine = np.flatnonzero([batch(x, z) == only - 1 for x, z in W[::7, 1:3]]) * 7; rng = np.random.default_rng(519 + only)
    for j, i in enumerate(rng.choice(mine, m, replace=False)): add(f"lot-{j + 1:02}", float(W[i, 1]), float(W[i, 2]), "drawn by lot: " + " ".join(from_[int(W[i, 0])]), 3.0)
    open(path, "w").write("\n".join(o) + "\n"); json.dump(note, open(path + ".json", "w"), indent=1); print(len(o), "places")


if __name__ == "__main__":
    if sys.argv[1] == "shots": shots(sys.argv[2], int(sys.argv[3]), *sys.argv[4:6], *map(int, sys.argv[6:]))
    elif sys.argv[1] == "look": look(sys.argv[2], sys.argv[3])
    else: table(sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else None)
