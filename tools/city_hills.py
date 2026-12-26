"""The lie of the land for city_bake.py: a grid of heights out of a city's own contour lines (tools/city_open.py, layer "contour") and, where it drew none, elevation tiles.

What counts is not the ground as surveyed but a ground to build a game on: level across a road, a straight line under a bridge, flat under a police station
one can walk into. Heights in metres above the middle of the city; at() reads the grid on its triangles exactly as Town::lift() in src/city_pack.h does.
"""
import glob, json, math, os, sys
from collections import defaultdict

import numpy as np
import shapely
from PIL import Image
from scipy import ndimage as nd
from scipy.spatial import cKDTree
from shapely import STRtree
from scipy import sparse
from scipy.sparse import linalg as splinalg
from shapely.geometry import LineString, Point, Polygon

STEP = 16.0
STEEP = .12   # no road climbs more than this
FREE = 6.2    # from a road to the deck of the one above it
RAIL = 7.6    # from a track to the road above it
TILT = .15    # nor leans to a side by more, near what was measured
USUAL = 2.2   # from the banks down to the water, where nothing else is known; WATER_Y in src/map.h


def fill(val, w):
    """Surface through the cells with weight, drawn tight between them: from coarse to fine."""
    if min(val.shape) < 6 or w.all():
        m = (val * w).sum() / max(w.sum(), 1e-9)
        return np.where(w > 0, val, m)
    a, b = (val.shape[0] + 1) // 2, (val.shape[1] + 1) // 2
    pad = lambda q: np.pad(q, ((0, a * 2 - q.shape[0]), (0, b * 2 - q.shape[1])))
    box = lambda q: pad(q).reshape(a, 2, b, 2).sum(axis=(1, 3))
    n = box((w > 0).astype(np.float32)); v = box(val * (w > 0))
    low = fill(np.where(n > 0, v / np.maximum(n, 1), 0).astype(np.float32), (n > 0).astype(np.float32))
    up = nd.zoom(np.pad(low, 1, mode="edge"), 2, order=1, grid_mode=True, mode="nearest")[2:-2, 2:-2][:val.shape[0], :val.shape[1]]
    o = np.where(w > 0, val, up).astype(np.float32); free = w == 0
    for _ in range(24):
        p = np.pad(o, 1, mode="edge")
        o[free] = ((p[:-2, 1:-1] + p[2:, 1:-1] + p[1:-1, :-2] + p[1:-1, 2:]) * .25)[free]
    return o


class Levels:
    """Streets and tracks as surveyed near railway bridges. l: what tools/city_levels.py wrote; zero: metres above the sea where the game has 0."""
    def __init__(s, l, zero):
        s.street, s.track = ([(q["name"].split(" (")[0].upper(), LineString([p[:2] for p in q[k]]), np.array([p[2] - zero for p in q[k]]), s.trust(q, k)) for q in l if q[k]] for k in ("street", "track"))
        s.wall = [np.array(q["wall"], float) - (0, 0, zero, zero) for q in l if "wall" in q]
        s.house = [(Polygon(q["house"]), q["y"] - zero) for q in l if "house" in q]

    @staticmethod
    def trust(q, k):
        """By point: less towards an end that lies far from the place itself, so that it runs into what the contour lines say."""
        l = LineString([p[:2] for p in q[k]]); m = Point(q["mid"]); t = np.linspace(0, l.length, len(q[k])); w = np.ones(len(t))
        for e, d in ((l.coords[0], t), (l.coords[-1], l.length - t)) if k == "street" else ():  # a track: see Rails.profile()
            if m.distance(Point(e)) > 100: w = np.minimum(w, d / 40)
        if "reach" in q: w = np.minimum(w, np.clip(1 - (np.abs(t - l.project(m)) - q["reach"]) / 60, 0, 1))
        return w

    def at(s, kind, p, near, name=None):
        """Height there and how far to trust it: 0 where none was measured."""
        o = (0.0, 0.0)
        for n, l, y, trust in s.street if kind == "street" else s.track:
            if name is not None and n != name or l.distance(p) > near: continue
            t = l.project(p); n = np.linspace(0, l.length, len(y)); w = float(np.interp(t, n, trust))
            if w > o[1]: o = (float(np.interp(t, n, y)), w)
        return o


class Land:
    def __init__(s, c, name, root):
        s.x0, s.z0, s.w, s.h = c.x0, c.z0, int(c.nx * 256 / STEP) + 1, int(c.nz * 256 / STEP) + 1
        s.H = np.zeros((s.h, s.w), np.float32); s.depth = np.full((s.h, s.w), USUAL, np.float32); s.on = False; s.walls, s.levels, s.track = [], Levels([], 0), np.zeros(s.H.shape, bool)
        d = f"{root}/citydata/{name}"
        tiles = sorted(glob.glob(d + "/height/*.png"))
        lines = f"{d}/open/contour.json"
        if not tiles: return
        s.on = True; R = STEP / 2; W_, H_ = s.w * 2 - 1, s.h * 2 - 1
        X, Z = np.meshgrid(s.x0 + np.arange(W_) * R, s.z0 + np.arange(H_) * R)
        z = int(os.path.basename(tiles[0]).split("_")[0]); at = [tuple(map(int, os.path.basename(t)[:-4].split("_")[1:])) for t in tiles]
        tx, ty = min(q[0] for q in at), min(q[1] for q in at)
        M = np.zeros(((max(q[1] for q in at) - ty + 1) * 256, (max(q[0] for q in at) - tx + 1) * 256), np.float32)
        for t, (a, b) in zip(tiles, at):
            q = np.asarray(Image.open(t).convert("RGB")).astype(np.float32); a, b = (a - tx) * 256, (b - ty) * 256
            M[b:b + 256, a:a + 256] = q[..., 0] * 256 + q[..., 1] + q[..., 2] / 256 - 32768
        M = nd.gaussian_filter(M, 1.2)
        ex, ey = c.xy(c.ll[0], c.ll[1] + 1)[0], c.xy(c.ll[0] - 1, c.ll[1])[1]  # metres a degree
        lon, lat = c.ll[1] + X / ex, np.radians(c.ll[0] - Z / ey); n = 2 ** z * 256
        px = (lon + 180) / 360 * n - tx * 256 - .5; py = (1 - np.arcsinh(np.tan(lat)) / math.pi) / 2 * n - ty * 256 - .5
        far = nd.map_coordinates(M, [py, px], order=1, mode="nearest").astype(np.float32); s.R = far
        out = (py < 0) | (px < 0) | (py > M.shape[0] - 1) | (px > M.shape[1] - 1)  # beyond the last tile
        if out.any(): far = s.R = fill(np.where(out, 0, far), (~out).astype(np.float32))
        must = c.cfg.get("measured", [])
        if must and not os.path.exists(lines): sys.exit(f"{lines} is missing: no measured heights at all")
        if os.path.exists(lines):
            q = [(a["Elevation"], p) for a, p in json.load(open(lines)) if len(p) > 1 and a.get("Elevation") is not None]
            P = np.concatenate([np.array(p, np.float64) for _, p in q]); E = np.repeat([float(e) for e, _ in q], [len(p) for _, p in q])
            x, y = c.xy(P[:, 0], P[:, 1]); a, b = np.rint((x - s.x0) / R).astype(int), np.rint((y - s.z0) / R).astype(int)
            k = (a >= 0) & (b >= 0) & (a < W_) & (b < H_); a = b[k] * W_ + a[k]
            n = np.bincount(a, minlength=W_ * H_).reshape(H_, W_).astype(np.float32); v = np.bincount(a, E[k], W_ * H_).reshape(H_, W_).astype(np.float32) / np.maximum(n, 1)
            has = (n > 0).astype(np.float32)
            for q in must:  # south, west, north, east: a place without heights of its own looks right from above, and its houses stand in the ground
                (u, w_), (o, r_) = c.xy(q[0], q[1]), c.xy(q[2], q[3]); k = int(256 / R)
                F = has[max(0, int((r_ - s.z0) / R)):int((w_ - s.z0) / R), max(0, int((u - s.x0) / R)):int((o - s.x0) / R)]; F = F[:F.shape[0] // k * k, :F.shape[1] // k * k]
                got = F.reshape(F.shape[0] // k, k, F.shape[1] // k, k).any(axis=(1, 3)).mean() if F.size else 0
                print(f"  heights measured in {got:.1%} of the tiles within {q}")
                if got < .95: sys.exit(f"only {got:.1%} of the tiles within {q} have heights in {lines}: see tools/city_open.py and tools/city_land.py")
            near = fill(v, has); off = nd.gaussian_filter(fill((v - far) * has, has), 8)  # the two surveys differ by a metre or two: carried on outwards
            t = np.clip((nd.distance_transform_edt(has == 0) * R - 250) / 350, 0, 1); t = t * t * (3 - 2 * t)
            s.R = near * (1 - t) + (far + off) * t
        s.R = nd.gaussian_filter(s.R, 11 / R)
        s.R -= s.raw(0, 0)
        s.H = s.R[::2, ::2].copy()

    def raw(s, x, z):
        return nd.map_coordinates(s.R, [np.atleast_1d((np.asarray(z) - s.z0) / STEP * 2), np.atleast_1d((np.asarray(x) - s.x0) / STEP * 2)], order=1, mode="nearest")[0 if np.ndim(x) == 0 else slice(None)]

    def at(s, x, z, G=None):
        G = s.H if G is None else G
        u, v = np.clip((np.asarray(x, float) - s.x0) / STEP, 0, s.w - 1.001), np.clip((np.asarray(z, float) - s.z0) / STEP, 0, s.h - 1.001)
        a, b = np.floor(u).astype(int), np.floor(v).astype(int); u, v = u - a, v - b
        p, q, r, t = G[b, a], G[b, a + 1], G[b + 1, a], G[b + 1, a + 1]
        return np.where(u >= v, p + u * (q - p) + v * (t - q), p + v * (r - p) + u * (t - r))

    def low(s, x, z):
        """The ground, also below a wall."""
        y = s.at(x, z)
        for w in s.walls: y = w.floor(x, z, y)
        return y

    def lay(s, nodes, roads, over, rail=None, cuts=(), bores=(), levels=Levels([], 0), walls=()):
        """Fits the ground to the roads. over: bridges that cross another road, whose decks have nothing to do with the ground under them."""
        if not s.on: return
        L = [LineString(r["p"]) for r in roads]; N = len(nodes)
        Y = np.array([s.raw(n[0], n[2]) for n in nodes], float); meets = defaultdict(list)
        for i, r in enumerate(roads):
            for e, n in ((0, r["n0"]), (1, r["n1"])): meets[n].append((i, e))
        told = {}
        for n in {n for r in roads if not r["bridge"] and any(r["name"] == q[0] for q in levels.street) for n in (r["n0"], r["n1"])}:
            v = [levels.at("street", Point(nodes[n][0], nodes[n][2]), 14, roads[i]["name"]) for i, _ in meets[n]]; y, w = max(v, key=lambda q: q[1])
            if w: told[n] = Y[n] * (1 - w) + y * w, w
        # a bridge begins on top of the bank, which the smoothing has worn down; between two spans the deck runs on
        span = [i for i, r in enumerate(roads) if r["bridge"]]; free = set()
        for n in {n for i in span for n in (roads[i]["n0"], roads[i]["n1"])}:
            on = [(i, e) for i, e in meets[n] if not roads[i]["bridge"]]
            if not on and len(meets[n]) > 1: free.add(n); continue
            for i, e in on:
                p = L[i].interpolate(min(15, L[i].length / 2) if not e else max(L[i].length - 15, L[i].length / 2)); Y[n] = max(Y[n], s.raw(p.x, p.y))
        for n, (y, _) in told.items(): Y[n] = y
        s.sure = {n for n, (_, w) in told.items() if w > .9}  # decks() leaves a bridge between two of these where it is
        for _ in range(200):
            for n in free:
                w = [(1 / max(1, L[i].length), Y[roads[i]["n0"] if e else roads[i]["n1"]]) for i, e in meets[n]]
                Y[n] = sum(a * b for a, b in w) / sum(a for a, _ in w)
        # the profile of every road: as surveyed, but under a bridge the bank of the road above is no hill
        below = defaultdict(list); T, V, Q = [], [], []
        for i, l in over.items():
            for k in l: below[k].append(L[k].project(L[i].intersection(L[k]).representative_point()))
        for g in cuts:
            for k, *_ in g.over: below[k].append(L[k].project(L[k].intersection(g.axis).representative_point()))  # the survey sags where a street dips
        flat = defaultdict(list)
        for x, z, i in rail.level if rail else ():
            if (q := levels.at("track", Point(x, z), 9))[1] > .9: flat[i].append((L[i].project(Point(x, z)), q[0]))
        for i, l in flat.items():
            for c, y in l:
                for n, d in ((roads[i]["n0"], c), (roads[i]["n1"], L[i].length - c)):
                    if d < 14: Y[n] = y  # a junction right beside it lies level with it
        for i, r in enumerate(roads):
            l = L[i]; k = max(1, int(l.length / 6)); t = np.linspace(0, l.length, k + 1); q = shapely.get_coordinates(shapely.line_interpolate_point(l, t))
            a, b = Y[r["n0"]], Y[r["n1"]]
            if r["bridge"]: v = a + (b - a) * t / max(l.length, .01)
            else:
                v = nd.gaussian_filter1d(s.raw(q[:, 0], q[:, 1]), 1.5, mode="nearest")
                for c in below[i]:
                    k = np.abs(t - c) < 50
                    if (~k).any(): v[k] = np.interp(t[k], t[~k], v[~k])
                v = v + (a - v[0]) * np.clip(1 - t / 45, 0, 1) + (b - v[-1]) * np.clip(1 - (l.length - t) / 45, 0, 1)
                if any(r["name"] == g[0] and l.distance(g[1]) < 14 for g in levels.street): m = np.array([levels.at("street", Point(p), 14, r["name"]) for p in q]); v = v * (1 - m[:, 1]) + m[:, 0] * m[:, 1]
                for c, y in flat[i]:  # over a track that was measured, as high as that
                    v = v + (y - np.interp(c, t, v)) * np.clip(1.15 - np.abs(t - c) / 60, 0, 1) * np.clip(np.minimum(t, l.length - t) / 12, 0, 1)
            T.append(t); V.append(v); Q.append(q)
        # nothing steeper than a road can be: half way between the lowest and the highest line of that grade through the whole net
        ends = []
        for sg in (1, -1):
            N_ = sg * Y; W = [sg * v for v in V]
            for _ in range(12):
                for r, t, v in zip(roads, T, W):
                    v[0], v[-1] = N_[r["n0"]], N_[r["n1"]]; u = STEEP * t
                    v[:] = np.minimum(np.minimum.accumulate(v - u) + u, (np.minimum.accumulate((v + u)[::-1])[::-1]) - u)
                    N_[r["n0"]], N_[r["n1"]] = v[0], v[-1]
            ends.append((sg * N_, [sg * v for v in W]))
        s.Y = (ends[0][0] + ends[1][0]) / 2; s.V = [(a + b) / 2 for a, b in zip(ends[0][1], ends[1][1])]; s.T = T
        away = STRtree([Point(nodes[n][0], nodes[n][2]) for i in over for n in (roads[i]["n0"], roads[i]["n1"])]); tops = {n for i in over for n in (roads[i]["n0"], roads[i]["n1"])}
        if rail: rail.profile(s.raw, lambda i, x, z: float(np.interp(L[i].project(Point(x, z)), s.T[i], s.V[i])), bores, levels, {i for g in cuts if g.open for i in g.roads})
        for g in cuts: g.ty = [float(rail.Y[rail.find(*g.axis.interpolate(t).coords[0])]) for t in g.tr]
        for g in cuts:  # the land goes on over a street that dips, at the height of what crosses it
            on = lambda t: Point(g.axis.interpolate(t)); own = lambda t: min((L[i].distance(on(t)), i) for i in g.roads)[1]; lie = lambda i, p: float(np.interp(L[i].project(p), s.T[i], s.V[i]))
            K = [(t, lie(own(t), on(t))) for t in (0, g.axis.length)] + [(t, float(rail.Y[rail.find(*on(t).coords[0])])) for t in g.tr] + [(t, float(rail.Y[rail.find(*on(u).coords[0])])) for t, u in ((g.lid[0], min(g.tr)), (g.lid[1], max(g.tr))) if not any(a - 3 < t < b + 3 for _, a, b in g.over)] + [((a + b) / 2, lie(k, on((a + b) / 2))) for k, a, b in g.over]; K = np.array(sorted(K))
            for i in g.roads:
                t = np.array([g.axis.project(Point(q)) for q in Q[i]]); k = (t > .5) & (t < g.axis.length - .5); s.V[i] = np.where(k, np.interp(t, *K.T), s.V[i])
        P, V, D = [], [], []
        for i, r in enumerate(roads):
            if i in over: continue
            q, v = Q[i], s.V[i]
            if r["n0"] in tops or r["n1"] in tops:  # the way up to a bridge leaves the ground to the road below it
                k = np.ones(len(q), bool); k[np.unique(away.query(shapely.points(q), predicate="dwithin", distance=40)[0])] = False; q, v = q[k], v[k]
            if len(q): P.append(q); V.append(v); D.append(np.full(len(q), r["hw"]))
        P, V, D = np.concatenate(P), np.concatenate(V), np.concatenate(D)
        if rail:
            q, v = rail.xy[rail.free], rail.Y[rail.free]; d, j = cKDTree(P).query(q, k=12, distance_upper_bound=34)  # a street beside the track keeps its ground, the game banks up the track
            ok = ~(np.abs(np.append(V, 1e9)[j] - v[:, None]) > np.where(np.isfinite(d), .4 + .05 * d, 1e12)).any(1)
            P, V, D = np.concatenate([P, q[ok]]), np.concatenate([V, v[ok]]), np.concatenate([D, np.full(ok.sum(), 3.0)])
        # beside a bridge the grid cannot hold both a road and the bank a few steps from it: the lower one keeps the ground, the other is carried by decks()
        if len(tops):
            k = np.unique(away.query(shapely.points(P), predicate="dwithin", distance=130)[0]); d, j = cKDTree(P).query(P[k], k=24, distance_upper_bound=30)
            lie = np.append(V, 1e9)[j]; keep = np.ones(len(P), bool); keep[k] = ~((V[k, None] - lie > 2.2) & (V[k, None] - lie > .17 * d)).any(1)
            P, V, D = P[keep], V[keep], D[keep]
        gx, gz = np.meshgrid(s.x0 + np.arange(s.w) * STEP, s.z0 + np.arange(s.h) * STEP); g = np.column_stack([gx.ravel(), gz.ravel()])
        d, k = cKDTree(P).query(g, k=6, distance_upper_bound=70, workers=-1)
        some = np.isfinite(d[:, 0]); d, k = d[some], np.minimum(k[some], len(P) - 1)
        w = 1 / (d * d + 12) ** 2; w[~np.isfinite(d)] = 0
        v = (V[k] * w).sum(1) / w.sum(1); t = np.clip((d[:, 0] - D[k[:, 0]] - 13) / 28, 0, 1); t = t * t * (3 - 2 * t)
        h = s.H.ravel(); h[some] = h[some] * t + v * (1 - t); s.H = h.reshape(s.h, s.w)
        for g in bores: g.raise_(s, nodes, roads)
        if levels.street: s.settle(roads, L, Q, over, tops, away, levels, rail, walls)
        for w in walls: w.settle(s.at)
        s.walls, s.levels = list(walls), levels
        if rail: s.track = (cKDTree(rail.xy).query(np.column_stack([gx.ravel(), gz.ravel()]), distance_upper_bound=23)[0] < 23).reshape(s.h, s.w)

    def settle(s, roads, L, Q, over, tops, away, levels, rail, walls):
        """Around the places that were measured the corners of the grid are chosen so that it runs through every street there; elsewhere each corner is a mean of the streets near it,
        which between a street and one far below it is right for neither."""
        T = rail.xy if rail else np.zeros((0, 2)); deep = np.zeros(len(T), bool); hid = shapely.points(T[rail.free & (s.at(T[:, 0], T[:, 1]) > rail.Y + .3)]) if rail else []  # tracks in a cutting the land does not show
        near = STRtree([l for _, l, _, _ in levels.street] + [h.exterior for h, _ in levels.house] + list(hid)); gx, gz = np.meshgrid(s.x0 + np.arange(s.w) * STEP, s.z0 + np.arange(s.h) * STEP); P = shapely.points(gx.ravel(), gz.ravel())
        mine = np.unique(near.query(P, predicate="dwithin", distance=80)[0]); idx = np.full(s.H.size, -1); idx[mine] = np.arange(len(mine)); h0 = s.H.ravel().astype(float); X, Y, W = [], [], []
        for i, r in enumerate(roads):
            if i in over or r["bridge"] or not len(near.query(L[i], predicate="dwithin", distance=70)): continue
            q, v = Q[i], s.V[i]
            if r["n0"] in tops or r["n1"] in tops:  # decks() carries it there, but for what lies on top of a wall
                p = shapely.points(q); k = np.ones(len(q), bool); k[np.unique(away.query(p, predicate="dwithin", distance=40)[0])] = False
                for w in walls: d = shapely.distance(w.line, p); k |= (d < 40) & (d < shapely.distance(w.axis, p))
                q, v = q[k], v[k]
            for w in walls:  # its floor follows its foot, not the land
                if len(q) and L[i].intersects(w.box): k = ~shapely.contains(w.core, shapely.points(q)); q, v = q[k], v[k]
            if len(q) < 2: continue
            n = np.gradient(q, axis=0); n = np.column_stack([-n[:, 1], n[:, 0]]) / np.maximum(np.hypot(*n.T), .01)[:, None]
            for o, w in ((0, 1.0), (.8, .4), (-.8, .4)): X.append(q + n * o * r["hw"]); Y.append(v); W.append(np.full(len(q), w))
        for g, y in levels.house:
            b = g.buffer(3); a0, b0, a1, b1 = b.bounds; q = np.array([(x, z) for x in np.arange(a0, a1 + 6, 6) for z in np.arange(b0, b1 + 6, 6) if b.contains(Point(x, z))]); X.append(q); Y.append(np.full(len(q), y)); W.append(np.full(len(q), 1.5))
        for g, w in zip(levels.wall, walls):
            for p, y, k in w.told(g): X.append(p); Y.append(y); W.append(k)
        X, Y, W = np.concatenate(X), np.concatenate(Y), np.concatenate(W)

        def rows(X):  # which three corners carry a point, and how much of it each
            u, v = (X[:, 0] - s.x0) / STEP, (X[:, 1] - s.z0) / STEP; a, b = np.floor(u).astype(int), np.floor(v).astype(int); u, v = u - a, v - b; k = b * s.w + a; e = u >= v
            return np.column_stack([k, np.where(e, k + 1, k + s.w), k + s.w + 1]), np.column_stack([1 - np.maximum(u, v), np.abs(u - v), np.minimum(u, v)])
        for _ in range(3):
            x, y, w = np.concatenate([X, T[deep]]), np.concatenate([Y, rail.Y[deep] if rail else []]), np.concatenate([W, np.ones(deep.sum())]); c, f = rows(x); on = (idx[c] >= 0).any(1); c, f, y, w = c[on], f[on], y[on], w[on]
            y = y - np.where(idx[c] < 0, f * h0[c], 0).sum(1); m = np.arange(len(c)); A = sparse.coo_matrix((np.where(idx[c] >= 0, f, 0).ravel() * np.repeat(w, 3), (np.repeat(m, 3), np.maximum(idx[c], 0).ravel())), (len(c), len(mine))).tocsr()
            e = [(idx[k], idx[k + d]) for d in (1, s.w) for k in mine if idx[min(k + d, len(idx) - 1)] >= 0]; e = np.array(e); m = np.arange(len(e)); D = sparse.coo_matrix((np.concatenate([np.ones(len(e)), -np.ones(len(e))]) * .10, (np.concatenate([m, m]), e.T.ravel())), (len(e), len(mine))).tocsr()  # what changes, changes gently
            I = sparse.identity(len(mine), format="csr") * .06; M = sparse.vstack([A, D, I]).tocsr(); b = np.concatenate([y * w, D @ h0[mine], .06 * h0[mine]]); h = s.H.ravel(); h[mine] = splinalg.spsolve((M.T @ M).tocsc(), M.T @ b); s.H = h.reshape(s.h, s.w)
            if not rail: break
            g = s.at(T[:, 0], T[:, 1]); deep |= rail.free & (g > rail.Y + .1)  # and no track is buried

    def level(s, shapes, high=None):
        """Flat under these outlines: they are floors one walks on. high: how high, else as the land lies. What was made flat before stays as it is, also beside a later one."""
        if not hasattr(s, "flat"): s.flat = np.zeros(s.H.shape, bool)
        for k, g in enumerate(shapes):
            x0, z0, x1, z1 = g.bounds; a0, b0 = int((x0 - s.x0) // STEP), int((z0 - s.z0) // STEP); a1, b1 = int((x1 - s.x0) // STEP) + 2, int((z1 - s.z0) // STEP) + 2
            if a0 < 0 or b0 < 0 or a1 >= s.w or b1 >= s.h: continue
            on = np.zeros((b1 - b0 + 1, a1 - a0 + 1), bool); shapely.prepare(g)
            for b in range(b0, b1):
                for a in range(a0, a1):
                    n = lambda i, j: (s.x0 + (a + i) * STEP, s.z0 + (b + j) * STEP)
                    for t in (((0, 0), (1, 0), (1, 1)), ((0, 0), (0, 1), (1, 1))):
                        if g.intersects(shapely.Polygon([n(*q) for q in t])):
                            for i, j in t: on[b - b0 + j, a - a0 + i] = True
            q = s.H[b0:b1 + 1, a0:a1 + 1]; f = s.flat[b0:b1 + 1, a0:a1 + 1]; r = s.track[b0:b1 + 1, a0:a1 + 1]; q[on] = high[k] if high is not None else np.median(q[on & f] if (on & f).any() else q[on & r] if (on & r).any() else q[on]); f |= on  # beside a railway as high as that
            on = np.pad(on, 5); q = s.H[b0 - 5:b1 + 6, a0 - 5:a1 + 6]  # and gently from there to the land around
            if q.shape != on.shape: continue
            ring = nd.binary_dilation(on, iterations=4) & ~on & ~s.flat[b0 - 5:b1 + 6, a0 - 5:a1 + 6] & ~s.track[b0 - 5:b1 + 6, a0 - 5:a1 + 6]  # but no hump under a railway
            for _ in range(60): q[ring] = nd.uniform_filter(q, 3)[ring]

    def lean(s, roads, over):
        """Streets near a place that was measured under which the grid still slopes sideways by more than TILT: raised to their upper edge. By road: how much, at metres along, points and heights of the ground."""
        t = STRtree([l for _, l, _, _ in s.levels.street]); o = {}
        for i, r in enumerate(roads):
            l = LineString(r["p"])
            if i in over or r["bridge"] or l.length < 30 or not len(t.query(l, predicate="dwithin", distance=70)): continue

            def up(u, q, g, l=l, hw=r["hw"]):
                n = np.gradient(np.array(q), axis=0); n = np.column_stack([-n[:, 1], n[:, 0]]) / np.maximum(np.hypot(*n.T), .01)[:, None] * hw; a, b = (s.low(*(np.array(q) + n * e).T) for e in (-1, 1))
                h = np.where(np.abs(a - b) > 2 * hw * TILT, np.maximum(a, b) - g, 0); h = np.array([(h - .04 * np.abs(u - v)).max() for v in u]); return np.minimum(nd.gaussian_filter1d(np.maximum(h, 0), 1.5, mode="nearest"), .06 * np.minimum(u, l.length - u))
            u = np.arange(0, l.length, 4); q = shapely.get_coordinates(shapely.line_interpolate_point(l, u))
            if up(u, q, s.low(*q.T)).max() > .1: o[i] = up; print(f"  leans, so it is raised: {r['name'] or 'a way without a name'} at {q[len(q) // 2].round()}, rank {r['rank']}")
        return o

    def decks(s, nodes, roads, over, rail=None):
        """Heights above the ground of what crosses other roads, and of the ways up to it. over: bridge -> the roads below it."""
        import heapq
        L = {}; line = lambda i: L.setdefault(i, LineString(roads[i]["p"])); G = .05
        up, near, top, h, own = defaultdict(float), defaultdict(list), {}, [], lambda n: float(s.low(nodes[n][0], nodes[n][2]))
        Y = s.Y if s.on else [0.0] * len(nodes)
        for i, r in enumerate(roads):
            l = line(i).length; near[r["n0"]].append((r["n1"], l)); near[r["n1"]].append((r["n0"], l))
        for i in sorted(over, key=lambda i: roads[i]["level"]):
            r = roads[i]; need = -1e9
            if s.on and {r["n0"], r["n1"]} <= s.sure: top[i] = [max(Y[n], own(n)) for n in (r["n0"], r["n1"])]; continue
            for k in over[i]:
                p = line(i).intersection(line(k)).representative_point(); y = float(s.low(p.x, p.y))
                if k in top: t = line(k).project(p) / line(k).length; y = top[k][0] * (1 - t) + top[k][1] * t
                need = max(need, y + FREE)
            if rail and i in rail.over: need = max(need, rail.over_y(i) + RAIL)
            for n in (r["n0"], r["n1"]):
                if (q := need - max(Y[n], own(n))) > up[n] + .01: up[n] = q; h.append((-q, n))
            top[i] = [max(Y[n], own(n)) + up[n] for n in (r["n0"], r["n1"])]
        def spread(h, D, better, step):
            heapq.heapify(h)
            while h:
                v, n = heapq.heappop(h)
                if v != D[n] * better: continue
                for m, d in near[n]:
                    q = step(D[n], d)
                    if q is not None and q * better < D.get(m, 0 if better < 0 else 1e9) * better - .01: D[m] = q; heapq.heappush(h, (q * better, m))
        h = [(-up[n], n) for n in list(up)]; spread(h, up, -1, lambda v, d: v - d * G if v > d * G else None)
        far = {n: 0.0 for i in over for n in (roads[i]["n0"], roads[i]["n1"])}; spread([(0.0, n) for n in far], far, 1, lambda v, d: v + d if v + d < 155 else None)
        fade = lambda d: np.clip(1 - (d - 100) / 50, 0, 1); lean = s.lean(roads, over) if s.on else {}
        n = 0
        for i, r in enumerate(roads):
            a, b = up.get(r["n0"], 0), up.get(r["n1"], 0); da, db = far.get(r["n0"], 1e9), far.get(r["n1"], 1e9)
            if a <= .02 and b <= .02 and min(da, db) > 150 and i not in lean: continue
            l = line(i); D = l.length
            q = [l.interpolate(min(D, k * 4)) for k in range(int(D / 4) + 1)]; q = [(p.x, p.y) for p in q]
            if math.dist(q[-1], r["p"][-1]) > .5: q.append(r["p"][-1])
            else: q[-1] = r["p"][-1]
            t = np.concatenate([[0], np.cumsum([math.dist(e, f) for e, f in zip(q, q[1:])])]); D = max(t[-1], .01); g = (s.at if r["bridge"] and any([w.cross(l, r["hw"]) for w in s.walls]) else s.low)([p[0] for p in q], [p[1] for p in q])  # one that goes over a wall: above the land, as the game has it
            if i in over: e = [max(Y[n], own(n)) + up[n] for n in (r["n0"], r["n1"])]; y = e[0] * (1 - t / D) + e[1] * t / D - g
            else:
                y = np.maximum(np.maximum(a - t * G, b - (D - t) * G), 0)
                if s.on: y = y + np.maximum(0, np.interp(t, s.T[i], s.V[i]) - g) * fade(np.minimum(da + t, db + D - t))
                if i in lean: y = np.maximum(y, lean[i](t, q, g))
            y = np.maximum(0, y)
            for m, v in ((r["n0"], y[0]), (r["n1"], y[-1])): nodes[m][1] = max(nodes[m][1], float(v))
            if y.max() < .03: continue
            n += 1; r["p"] = q; r["h"] = [float(v) for v in y]
        print(f"  {len(over)} overpasses, {n} raised stretches, highest {max(max(r['h']) for r in roads):.1f} m")

    def water(s, wet, streams, banks):
        """How far below the ground its water lies: ponds level, creeks and rivers as the laser found them (tools/city_banks.py), never above their banks."""
        q = np.array(banks, float) / 10; s.bank = cKDTree(q[:, :2]), np.clip(q[:, 3] / np.maximum(q[:, 4], .5), .22, .8); lev = q[:, 2].copy()
        if not s.on: return
        gx, gz = np.meshgrid(s.x0 + np.arange(s.w) * STEP, s.z0 + np.arange(s.h) * STEP); C = np.column_stack([gx.ravel(), gz.ravel()]); P = shapely.points(C)
        run = [l.buffer(w / 2) for l, w in streams]; rt = STRtree(run) if run else None
        still = [g for g in wet if g.area < 4e5 and not (rt and len(rt.query(g, predicate="intersects")))]; ids = {id(g) for g in still}
        i, k = STRtree(shapely.points(q[:, :2])).query([g.boundary for g in still], predicate="dwithin", distance=1)
        for n in np.unique(i): lev[k[i == n]] = np.median(lev[k[i == n]])
        t = STRtree(P); near = np.unique(t.query(shapely.simplify(wet + run, 1), predicate="dwithin", distance=40)[1]); high = np.zeros(len(P), np.float32) + .45
        deep = [g for g in wet if id(g) not in ids and g.area > 2e4]
        if deep: high[np.unique(t.query(shapely.simplify(deep, 1), predicate="dwithin", distance=26)[1])] = 1.0
        d, k = s.bank[0].query(C[near], k=4, workers=-1); w = 1 / (d + 3) ** 4; W = np.full(len(P), np.nan); W[near] = (lev[k] * w).sum(1) / w.sum(1)
        # a laser and the lines of a map do not agree on every hill, least of all outside the city: no water lies deeper below the lowest land near it than its banks are high
        W[near] = np.maximum(W[near], nd.minimum_filter(s.H, 3).ravel()[near] - (np.minimum(q[k, 3], 2.5) * w).sum(1) / w.sum(1) - .6)
        W = W.reshape(s.H.shape); top = s.H - high.reshape(s.H.shape); on = ~np.isnan(W)
        for _ in range(3):  # where the land of the game lies lower than the real one the water gives way, over some way
            W = np.where(on, np.minimum(W, top), 0); m = nd.gaussian_filter(on.astype(float), 1.2); W = np.where(on, np.minimum(W, nd.gaussian_filter(W, 1.2) / np.maximum(m, 1e-6)), np.nan)
        s.depth = np.where(on, s.H - np.where(on, W, 0), USUAL).astype(np.float32)

    def bank_slope(s, q):
        d, k = s.bank[0].query(q, k=2); w = 1 / (d + 2) ** 2; return (s.bank[1][k] * w).sum(1) / w.sum(1)

    def floors(s, B):
        """Height of each building's ground floor, by its middle, which its towers and wings share: a step up at the door, no window under the lawn."""
        M = [b for b in B if not b[10]]; P, first, door, face = [], [], [], []
        for b in M:
            q = shapely.get_coordinates(b[0].exterior.segmentize(8)); first.append(sum(map(len, P[-1:])) + (first[-1] if first else 0)); P.append(q)
            r = shapely.get_coordinates(b[0].exterior); a, e = r[min(b[6], len(r) - 2)], r[min(b[6], len(r) - 2) + 1]; door.append((a + e) / 2); face.append((a, e))
        if not M: return {}
        P, door, face = np.concatenate(P), np.array(door), np.array(face); h = s.low(P[:, 0], P[:, 1]); top = np.maximum.reduceat(h, first)
        d = s.low(door[:, 0], door[:, 1]); f = np.maximum(s.low(face[:, 0, 0], face[:, 0, 1]), s.low(face[:, 1, 0], face[:, 1, 1]))
        y = np.minimum(np.maximum(np.maximum(d, f - .35), top - .8), np.maximum(d, f - .35) + .5)
        o = {}
        for b, v in zip(M, y): o.setdefault((b[8], b[9]), float(v))  # the building itself comes before its wings
        for b in B: o.setdefault((b[8], b[9]), float(s.low(b[8], b[9])))
        return o

    def pack(s):
        """Both grids in centimetres; each row as steps from the one before, which packs to half."""
        o = b""
        for g in (s.H, s.depth):
            q = np.rint(g * 100).astype(np.int16); q[1:] = np.diff(q, axis=0); q[:, 1:] = np.diff(q, axis=1); o += q.astype("<i2").tobytes()
        return o
