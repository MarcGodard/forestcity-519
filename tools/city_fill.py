#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.0", "numpy", "scipy", "scikit-image", "rasterio", "pyproj", "geopandas", "pyarrow"]
# ///
"""Buildings for places where OpenStreetMap has streets but hardly a house: outlines out of the federal lidar.

  uv run tools/city_fill.py london-on            writes tools/cities/<name>.fill.json and .fill.npz, both small and in git, for the baker
  uv run tools/city_fill.py london-on --split    only counts what the map lacks anywhere in the pack, by kind and place

"fill" in tools/cities/<name>.json: "frames" [name, south, west, north, east], "rest" 1: larger buildings anywhere else in the pack as well; "drop" [x, z] of what is no building, "estates" [name, year, [[x, z], ...]]:
quarters built at one time, in metres from the centre; those since 2017 are where the heights alone make a house, elsewhere they have to be very sure.
Sources, both Natural Resources Canada, Open Government Licence - Canada: "Automatically Extracted Buildings", optimized layer (flights of 2017, a little 2022), and HRDEM, surface less ground, which is newer
in places: what stands there and is on neither map is cut out of the heights. Outlines are made square: lidar knows a wall to about a metre. Downloads stay in build/fill.
.fill.json: "b": [kind, height, x, z, dx, dz, ...] dm from the city's centre; kind: 0 house, 1 shed, 2 barn, 3 large, 4 more: from the heights alone, so mostly built since 2017.
.fill.npz: "at", "size", "h" as in tools/city_heights.py, but "at" is x, z and the cells lie along them; "tree": x, z, height in dm.
"""
import glob, json, math, os, sys
from collections import Counter

import geopandas as gpd
import numpy as np
import rasterio
import shapely, shapely.ops
from pyproj import Transformer
from rasterio.features import rasterize
from rasterio.windows import Window, from_bounds
from scipy import ndimage as nd
from shapely import STRtree
from shapely.geometry import LineString, Point, Polygon, box
from skimage.feature import peak_local_max
from skimage.segmentation import watershed

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
URL = "/vsicurl/https://canelevation-dem.s3.ca-central-1.amazonaws.com/hrdem-mosaic-1m/{}-mosaic-1m-{}.tif"
OUTLINES = "ftp-maps-canada-ca/pub/nrcan_rncan/extraction/auto_building/auto_building_opti_2/auto_building_opti_2.parquet"
N = 2048
HOUSE, SHED, BARN, LARGE = range(4)  # as the baker reads them
WAYS = {"primary", "secondary", "tertiary", "unclassified", "residential", "living_street", "road", "trunk"}


def outlines(name, bbox):
    p = f"{ROOT}/build/fill/{name}.parquet"
    if not os.path.exists(p):
        from pyarrow.fs import S3FileSystem
        s, w, n, e = bbox; os.makedirs(os.path.dirname(p), exist_ok=True)
        gpd.read_parquet(OUTLINES, columns=["geometry", "heightmax"], bbox=(w, s, e, n), filesystem=S3FileSystem(anonymous=True, region="ca-central-1")).to_parquet(p)
    return gpd.read_parquet(p)


def rings(q):
    """Outer rings as lon, lat. Those of a relation may be cut into pieces: joined as in geom() of city_bake.py."""
    if q["type"] == "way":
        g = [(a["lon"], a["lat"]) for a in q.get("geometry", []) if a]
        if len(g) > 3 and g[0] == g[-1]: yield g
        return
    L = [LineString(g) for m in q.get("members", []) if m.get("role") != "inner" for g in [[(a["lon"], a["lat"]) for a in m.get("geometry") or [] if a]] if len(g) > 1]
    for g in shapely.ops.polygonize(shapely.ops.unary_union(L)) if L else (): yield list(g.exterior.coords)


def heights(sheet, w):
    """Decimetres above the ground of a window of the lidar, kept on disk."""
    p = f"{ROOT}/build/fill/h_{w.col_off}_{w.row_off}_{w.width}_{w.height}.npz"
    if not os.path.exists(p):
        im = []
        for k in ("dsm", "dtm"):
            with rasterio.open(URL.format(sheet, k)) as f: a = f.read(1, window=w, boundless=True, fill_value=-9999).astype(np.float32); a[a < -1000] = np.nan; im.append(a)
        np.savez_compressed(p + "~.npz", h=np.nan_to_num((im[0] - im[1]) * 10, nan=0).round().clip(0, 254).astype(np.uint8)); os.replace(p + "~.npz", p)
    return np.load(p)["h"].astype(np.float32) / 10


def turn(P):
    """Which way the walls run, 0 to 90 degrees: at that angle the points of a square thing begin and end all at once."""
    P = np.concatenate([P + d for d in np.random.default_rng(1).uniform(-.5, .5, (12, 2))]); best = (-1, 0)  # blurred, or the grid of the lidar wins
    for a in np.arange(0, 90, 1.5):
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a)); v = 0
        for q in (P[:, 0] * c + P[:, 1] * s, P[:, 1] * c - P[:, 0] * s): h = np.histogram(q, np.arange(q.min() - 2, q.max() + 3, .5))[0].astype(float); v += (np.diff(h) ** 2).sum()
        best = max(best, (v, a))
    return best[1]


def square(ask, P, a):
    """Right-angled outline of what ask(points) says is house, P: its cells, a: the way of its walls. Returns it and how well it fits, 0 to 1."""
    c, s = math.cos(math.radians(a)), math.sin(math.radians(a)); R = np.array([[c, s], [-s, c]]); m = P.mean(0); q = (P - m) @ R.T; lo, hi = q.min(0) - 2, q.max(0) + 2; D = .5
    nx, ny = (np.ceil((hi - lo) / D)).astype(int); X, Y = np.meshgrid(lo[0] + (np.arange(nx) + .5) * D, lo[1] + (np.arange(ny) + .5) * D); M = ask(np.column_stack([X.ravel(), Y.ravel()]) @ R + m).reshape(ny, nx)
    left = np.where(M, 1., -1.); S = lambda b, v: v[b[2]:b[3], b[0]:b[1]].sum()
    def grow(b, v, sign):
        b = list(b); now = S(b, v) * sign
        while True:
            top = None
            for k in range(4):
                for d in (-4, -2, -1, 1, 2, 4):
                    t = list(b); t[k] += d
                    if not (0 <= t[0] < t[1] <= nx and 0 <= t[2] < t[3] <= ny): continue
                    g = S(t, v) * sign
                    if g > now + 1e-6 and (top is None or g > top[0]): top = (g, t)
            if not top: return b, now
            now, b = top
    ys, xs = np.nonzero(M); b, _ = grow([int(np.percentile(xs, 8)), int(np.percentile(xs, 92)) + 1, int(np.percentile(ys, 8)), int(np.percentile(ys, 92)) + 1], left, 1)
    out = np.zeros_like(M); out[b[2]:b[3], b[0]:b[1]] = True; g = lambda t: box(lo[0] + t[0] * D, lo[1] + t[2] * D, lo[0] + t[1] * D, lo[1] + t[3] * D); G = g(b); first = G
    for _ in range(6 if M.sum() * D * D > 420 else 3):  # wings, and corners that are missing
        best = None
        for sign, where in ((1, M & ~out), (-1, out & ~M)):
            l, k = nd.label(nd.binary_opening(where, np.ones((3, 3))))
            if not k: continue
            z = 1 + int(np.argmax(nd.sum(where, l, range(1, k + 1)))); ys, xs = np.nonzero(l == z); v = np.where(out, -9. if sign > 0 else 1., 0.); v = np.where(out, 0. if sign > 0 else np.where(M, 1., -1.), np.where(M, 1., -1.) if sign > 0 else 0.)
            t, gain = grow([xs.min(), xs.max() + 1, ys.min(), ys.max() + 1], v, sign)
            if gain * D * D > max(7, .035 * M.sum() * D * D) and min(t[1] - t[0], t[3] - t[2]) * D > 1.8 and (best is None or gain > best[0]): best = (gain, sign, t)
        if not best: break
        _, sign, t = best; T_ = g(t); n = G.union(T_) if sign > 0 else G.difference(T_)
        if n.geom_type != "Polygon" or n.interiors: break
        G = n; out[t[2]:t[3], t[0]:t[1]] = sign > 0
    if G.buffer(-1.1).geom_type != "Polygon": G = first  # pieces that hang together by a corner
    fit = (out & M).sum() / max(1, (out | M).sum()); u = np.array(G.simplify(.3).exterior.coords) @ R + m
    return Polygon(u), float(fit)


def main():
    name = sys.argv[1]; split = "--split" in sys.argv; cfg = json.load(open(f"{ROOT}/tools/cities/{name}.json")); F = cfg["fill"]; d = f"{ROOT}/citydata/{name}"; pack = json.load(open(d + "/area.txt"))["bbox"]
    lat0, lon0 = cfg["centre"]; r = math.radians(lat0); ky = 110574 + 1119.6 * math.sin(r) ** 2; kx = 111320 * math.cos(r) * (1 + .00335 * math.sin(r) ** 2)  # as in load() of city_bake.py
    sheet = cfg.get("lidar", "8_1")
    os.environ.update(GDAL_DISABLE_READDIR_ON_OPEN="EMPTY_DIR", GDAL_HTTP_USERAGENT="reference-viewer", GDAL_HTTP_MULTIRANGE="YES", GDAL_HTTP_MAX_RETRY="5", GDAL_HTTP_RETRY_DELAY="3", GDAL_CACHEMAX="256")
    with rasterio.open(URL.format(sheet, "dtm")) as f: crs, T = f.crs, f.transform
    to, back = Transformer.from_crs(4326, crs, always_xy=True), Transformer.from_crs(crs, 4326, always_xy=True)
    def there(x, z): X, Y = to.transform(lon0 + np.asarray(x) / kx, lat0 - np.asarray(z) / ky); return (X - T.c) / T.a, (Y - T.f) / T.e  # game metres to cells
    def game(c, r): lo, la = back.transform(T.c + np.asarray(c) * T.a, T.f + np.asarray(r) * T.e); return (lo - lon0) * kx, (lat0 - la) * ky
    xy = lambda la, lo: ((lo - lon0) * kx, (lat0 - la) * ky)
    seen, mapped, ways, wood, wet, tracks, lanes, open_, spans = set(), [], [], [], [], [], [], [], []
    for p in sorted(glob.glob(d + "/*_*.json")):
        for q in json.load(open(p)):
            if q["type"] == "node" or (q["type"], q["id"]) in seen: continue
            seen.add((q["type"], q["id"])); t = q.get("tags", {}); road = t.get("highway", "").removesuffix("_link") in WAYS | {"motorway"} and q["type"] == "way" and len(q.get("geometry", [])) > 1
            if road and t.get("tunnel") in (None, "no"): spans.append(LineString([xy(a["lat"], a["lon"]) for a in q["geometry"]]))  # any street, also one on a bridge
            P = lambda g: [xy(b, a) for a, b in g]
            if t.get("building", "no") != "no": mapped += [Polygon(P(g)).buffer(0) for g in rings(q)]
            elif t.get("natural") in ("wood", "scrub") or t.get("landuse") == "forest": wood += [Polygon(P(g)).buffer(0) for g in rings(q)]
            elif t.get("natural") == "water": wet += [Polygon(P(g)).buffer(0) for g in rings(q)]
            elif t.get("amenity") == "parking" and t.get("parking", "surface") == "surface" or t.get("leisure") in ("pitch", "playground") or t.get("landuse") in ("brownfield", "construction"): open_ += [Polygon(P(g)).buffer(0) for g in rings(q)]
            elif q["type"] == "way" and len(q.get("geometry", [])) > 1 and t.get("highway") in ("service", "footway", "path", "cycleway", "construction") and t.get("tunnel") in (None, "no"): lanes.append(LineString([xy(a["lat"], a["lon"]) for a in q["geometry"]]))
            elif q["type"] == "way" and len(q.get("geometry", [])) > 1 and (t.get("highway") in WAYS or t.get("railway") == "rail" or t.get("waterway")):
                l = LineString([xy(a["lat"], a["lon"]) for a in q["geometry"]]); (ways if "highway" in t else tracks).append(l)
    mapped += [Polygon(q["outline"]) for q in cfg.get("buildings", []) if q.get("new")]
    raw = outlines(name, pack); g = raw.geometry.values; c = shapely.get_coordinates(g); raw = [q for o in shapely.set_coordinates(g.copy(), np.column_stack([(c[:, 0] - lon0) * kx, (lat0 - c[:, 1]) * ky])) for q in getattr(shapely.make_valid(o), "geoms", [shapely.make_valid(o)]) if q.geom_type == "Polygon" and q.area > 12]
    mt, wt, nt, st, kt, lt, ot, bt = (STRtree(l) for l in (mapped, ways, wood, wet, tracks, lanes, open_, spans))
    share = lambda t, l, q: sum(l[i].intersection(q).area for i in t.query(q, predicate="intersects")) / q.area
    p = d + "/open/roof.json"; roofs = [g for _, l in (json.load(open(p)) if os.path.exists(p) else []) if len(l) > 3 for g in [Polygon([xy(*a) for a in l]).buffer(0)] if g.geom_type == "Polygon" and g.area > 60]  # the city's own map
    if roofs: rt_ = STRtree(roofs); raw = [q for q in raw if share(rt_, roofs, q) < .12] + roofs; OWN.update(id(q) for q in roofs)
    raw = [q for q in raw if share(mt, mapped, q) < .12]; print(len(mapped), "on the map,", len(raw), "outlines of the lidar beside them", flush=True)
    street = lambda q: min((ways[i].distance(q) for i in wt.query(q, predicate="dwithin", distance=250)), default=999)
    frames = [] if split else F["frames"][:]; inner = shapely.unary_union([box(*xy(n, w), *xy(s, e)) for _, s, w, n, e in frames]) if frames else Polygon()
    if split or F.get("rest"):  # the rest of the pack: only what has an outline
        from concurrent.futures import ThreadPoolExecutor
        frames.append((REST, *pack)); C0, R0 = [int(min(float(there(*xy(a, b))[i]) for a in pack[::2] for b in pack[1::2])) for i in (0, 1)]; todo = sorted({(C0 + int((c - C0) // N) * N, R0 + int((r_ - R0) // N) * N) for q in raw for c, r_ in [there(q.centroid.x, q.centroid.y)]})
        with ThreadPoolExecutor(5) as pool: print(sum(1 for _ in pool.map(lambda k: heights(sheet, Window(k[0] - 60, k[1] - 60, N + 120, N + 120)).shape, todo)), "squares of heights", flush=True)
    drop = [Point(p) for p in F.get("drop", [])]; young = [Polygon(p) for _, y, p in F.get("estates", []) if y > 2016]; out, tree, why = [], [], Counter()
    for name_, s, w, n, e in frames:
        x0, z1 = xy(s, w); x1, z0 = xy(n, e); area = box(x0, z0, x1, z1); done = [q[1] for q in out]
        cx, cy = there([x0, x1, x0, x1], [z0, z0, z1, z1]); C0, R0, C1, R1 = int(min(cx)), int(min(cy)), int(max(cx)) + 1, int(max(cy)) + 1; here = [q for q in raw if area.contains(q.representative_point())]; ht = STRtree(here)
        for r0 in range(R0, R1, N):
            for c0 in range(C0, C1, N):
                M = 60; gx, gz = game([c0, c0 + N, c0, c0 + N], [r0, r0, r0 + N, r0 + N])
                if not box(min(gx), min(gz), max(gx), max(gz)).intersects(area): continue
                H = heights(sheet, Window(c0 - M, r0 - M, N + 2 * M, N + 2 * M)); oc, or_ = c0 - M, r0 - M; own = lambda q: (lambda p: (lambda c, r: c0 <= c < c0 + N and r0 <= r < r0 + N)(*there(p.x, p.y)))(q.representative_point())
                lap = np.maximum(abs(np.roll(H, 1, 0) + np.roll(H, -1, 0) - 2 * H), abs(np.roll(H, 1, 1) + np.roll(H, -1, 1) - 2 * H)); rough = nd.uniform_filter(np.minimum(lap, 3), 5)
                def at(P): c, r = there(P[:, 0], P[:, 1]); return np.clip((r - or_).astype(int), 0, H.shape[0] - 1), np.clip((c - oc).astype(int), 0, H.shape[1] - 1)
                def put(l): return rasterize([(shapely.transform(q, lambda a: np.column_stack(there(a[:, 0], a[:, 1])) - (oc, or_)), 1) for q in l] or [(box(-9, -9, -8, -8), 1)], out_shape=H.shape, dtype=np.uint8) > 0
                view = box(min(gx) - 60, min(gz) - 60, max(gx) + 60, max(gz) + 60); near = lambda t, l, b=0: put([l[i].buffer(b) for i in t.query(view)])
                known = near(mt, mapped, 2)
                old = [here[i] for i in ht.query(view)]
                def add(q, fit, how):
                    a = q.area; R = np.array(q.minimum_rotated_rectangle.exterior.coords); side = sorted((math.dist(R[0], R[1]), math.dist(R[1], R[2]))); m = q.representative_point(); k = put([q.buffer(-.7)]) & (H > 0); h = H[k]
                    if len(h) < 8: return why.update(["too small"])
                    say = lambda w: (why.update([w]), LEFT.append((w, round(a), round(ro, 2), round(fit, 2), round(top, 2), how, [round(v, 1) for v in m.coords[0]])))
                    hi, ro = float(np.percentile(h, 85)), float(np.median(rough[k])); top = float((h > 2).mean())
                    if not area.contains(m) or name_ == REST and inner.contains(m): return
                    if name_ == REST and not split and a < 150 and (a < 90 or street(q) > 45): return say("small")
                    if any(q.distance(p) < 3 for p in drop): return say("dropped by hand")
                    if side[0] < 3.2 or side[1] / side[0] > (4.2 if a < 300 else 9): return say("a hedge")
                    if top < .6: return say("gone since")
                    if how != "heights" and a > 55: tree_ = ro > 1.7 or float(np.median(h)) > 13 and a < 500  # crowns hang over many an old house; the outline was cut from sorted points, and that is trusted
                    else: tree_ = ro > .6 or hi > 13 and a < 500
                    if tree_: return say("a tree")
                    if share(nt, wood, q) > .5 and (ro > 1 or how == "heights"): return say("a tree")
                    if how != "heights" and (sum(lanes[i].intersection(q).length for i in lt.query(q, predicate="intersects")) > 6 or share(ot, open_, q) > .5): return say("pulled down since: a lane or a lot is there")
                    if any(spans[i].intersection(q).length > 1 for i in bt.query(q, predicate="intersects")): return say("a street runs through it: a bridge")
                    if share(st, wet, q) > .1: return say("in the water")
                    if any(tracks[i].distance(q) < 3 for i in kt.query(q.buffer(4))): return say("on a track or a creek")
                    if fit < (.62 if how != "heights" else .74): return say("no clear shape")
                    if how == "heights" and (a < 62 or side[0] < 6.5 or ro > .62 or street(q) > 55 or not any(p.contains(m) for p in young) and (a < 90 or side[0] < 7.5 or ro > .34 or fit < .84)): return say("not surely a house")
                    out.append((hi, q, ro, how, fit, name_))
                for q in old:
                    if not own(q): continue
                    a = q.area; X = np.array(q.exterior.coords); E = np.diff(X, axis=0); L = np.hypot(*E.T); w_ = L ** 2; an = np.arctan2(E[:, 1], E[:, 0]); g_ = math.degrees(math.atan2((w_ * np.sin(4 * an)).sum(), (w_ * np.cos(4 * an)).sum()) / 4) % 90
                    b = q.bounds; X, Y = np.meshgrid(np.arange(b[0] - 1, b[2] + 1, .5), np.arange(b[1] - 1, b[3] + 1, .5)); P = np.column_stack([X.ravel(), Y.ravel()]); P = P[shapely.contains_xy(q, *P.T)]
                    if len(P) < 30: continue
                    if id(q) in OWN: add(q.simplify(.4), 1., "city"); continue
                    add(*square(lambda p: shapely.contains_xy(q, *p.T), P, g_), "outline")
                if name_ == REST: print(name_, r0 - R0, c0 - C0, len(out), flush=True); continue
                f = (H > 2.4) & (H < 13) & (rough < .75) & ~known & ~put([q.buffer(1.5) for q in old]); f = nd.binary_opening(f, np.ones((4, 4))); f = nd.binary_dilation(f, mask=(H > 2.2) & ~known & ~put([q.buffer(1) for q in old])); lab, k = nd.label(f)
                f &= np.isin(lab, 1 + np.flatnonzero(nd.sum(f, lab, range(1, k + 1)) >= 55)); v = nd.gaussian_filter(nd.distance_transform_edt(f) + .25 * nd.gaussian_filter(nd.median_filter(H, 3), 1), 1.2)
                pk = peak_local_max(v, min_distance=5, labels=f.astype(int)); mk = np.zeros(H.shape, int); mk[tuple(pk.T)] = 1 + np.arange(len(pk)); W = watershed(-v, mk, mask=f)  # side by side they stand closer than the lidar can tell
                w0 = put([p for p in young if p.intersects(view)]); W = np.where(w0, W, np.where(f, nd.label(f)[0] + W.max() + 1, 0)); _, W = np.unique(W, return_inverse=True); W = W.reshape(H.shape)  # elsewhere what hangs together is one
                for i, sl in enumerate(nd.find_objects(W), 1):
                    if sl is None: continue
                    r, c = np.nonzero(W[sl] == i); r, c = r + sl[0].start, c + sl[1].start
                    if not 55 < len(r) < 20000: continue
                    P = np.column_stack(game(c + oc + .5, r + or_ + .5)); m = Point(P.mean(0)); l = min((ways[j] for j in wt.query(m, predicate="dwithin", distance=90)), key=lambda l: l.distance(m), default=None)
                    if l is None: continue
                    e = l.project(m); u, v_ = l.interpolate(max(0, e - 6)), l.interpolate(e + 6); two = [square(lambda p: W[at(p)] == i, P, t) for t in (math.degrees(math.atan2(v_.y - u.y, v_.x - u.x)) % 90, turn(P))]
                    q, fit = max(two, key=lambda t: t[1] + .06 * (t is two[0]) - .004 * len(t[0].exterior.coords))  # a new house stands along its street
                    if own(q): add(q, fit, "heights")
                # trees outside the woods: tops of what is high and rough
                full = put([o[1].buffer(1.2) for o in out if o[1].intersects(view)]) | known | near(nt, wood); g_ = nd.gaussian_filter(H, 1.0); pk = peak_local_max(np.where((H > 3) & ~full & (rough > .5), g_, 0), min_distance=3, threshold_abs=2.2)
                X, Z = game(pk[:, 1] + oc + .5, pk[:, 0] + or_ + .5); I = (pk[:, 0] >= M) & (pk[:, 0] < N + M) & (pk[:, 1] >= M) & (pk[:, 1] < N + M) & (X > x0) & (X < x1) & (Z > z0) & (Z < z1); tree += [(x, z, float(H[a, b])) for x, z, (a, b), i in zip(X, Z, pk, I) if i]
                print(name_, r0 - R0, c0 - C0, len(out), "buildings", len(tree), "trees", flush=True)
    # two that overlap: the better fit stays whole
    out.sort(key=lambda q: (q[3] == "heights", -q[1].area)); t = STRtree([q[1] for q in out]); keep = []
    for i, q in enumerate(out):
        g = q[1]
        for j in t.query(g, predicate="intersects"):
            if j < i: g = g.difference(out[j][1].buffer(.4, join_style=2))
        if g.geom_type != "Polygon": g = max(getattr(g, "geoms", [Polygon()]), key=lambda p: p.area, default=Polygon())
        if g.area < max(14, .5 * q[1].area): why["lies in another"] += 1; continue
        keep.append((q[0], g, *q[2:]))
    out = keep; t = STRtree([q[1] for q in out]); B = []
    def behind(i, q, far):  # another one of its size or larger stands between it and its street
        near = min((ways[j] for j in wt.query(q, predicate="dwithin", distance=250)), key=lambda l: l.distance(q), default=None)
        if near is None: return False
        m = q.centroid; way = LineString([m, near.interpolate(near.project(m))]).buffer(3)
        return any(j != i and out[j][1].area > .8 * q.area and way.intersects(out[j][1]) for j in t.query(way)) or any(mapped[j].area > .8 * q.area and way.intersects(mapped[j]) for j in mt.query(way))
    for i, (hi, q, ro, how, fit, fr) in enumerate(out):
        a, far = q.area, street(q); back_ = behind(i, q, far) or a < 75 and any(j != i and out[j][1].area > 1.3 * a for j in t.query(q, predicate="dwithin", distance=16))
        k = SHED if a < 48 or back_ and a < 90 else BARN if back_ and far > 45 or far > 130 and a > 330 else LARGE if a >= 560 else HOUSE
        B.append((k, hi, q, how, fit, fr))
    with open(f"{ROOT}/build/fill/left.json", "w") as f: json.dump(LEFT, f)
    print(dict(why)); print(Counter((b[5], "house shed barn large".split()[b[0]], b[3]) for b in B))
    if split:
        os.makedirs(f"{ROOT}/build/fill", exist_ok=True)
        with open(f"{ROOT}/build/fill/split.json", "w") as f: json.dump([[b[0], round(b[1], 1), round(b[4], 2), round(street(b[2])), round(b[2].area), b[3], [[round(v, 1) for v in p] for p in b[2].exterior.coords[:-1]]] for b in B], f)
        return
    dm = lambda v: int(round(v * 10)); rows = []; at_, size, cell = [], [], []
    for k, hi, q, how, *_ in sorted(B, key=lambda b: (b[2].centroid.x // 256, b[2].centroid.y // 256, b[2].centroid.y)):
        P = shapely.geometry.polygon.orient(q, 1).exterior.coords[:-1]; o = [k + 4 * (how == "heights"), dm(hi), dm(P[0][0]), dm(P[0][1])]
        for a, b in zip(P, P[1:]): o += [dm(b[0]) - dm(a[0]), dm(b[1]) - dm(a[1])]
        rows.append(o)
        if not 38 < q.area < 900: continue
        a, c, b, e = q.bounds; a, c = math.floor(a) - 1, math.floor(c) - 1; w, n = math.ceil(b) + 1 - a, math.ceil(e) + 1 - c; X, Z = np.meshgrid(a + np.arange(w) + .5, c + np.arange(n) + .5); col, row = there(X.ravel(), Z.ravel()); C, R = int(col.min()) - 1, int(row.min()) - 1
        # out of the squares on disk again
        for r0, c0, H in squares(): 
            if c0 <= C and r0 <= R and col.max() < c0 + H.shape[1] and row.max() < r0 + H.shape[0]: break
        else: continue
        at_.append((a, c)); size.append((w, n)); cell.append((H[(row - r0).astype(int), (col - c0).astype(int)]).astype(np.uint8))
    p = f"{ROOT}/tools/cities/{name}.fill"
    with open(p + ".json", "w") as f: f.write('{"b":[\n' + ",\n".join(json.dumps(o, separators=(",", ":")) for o in rows) + "\n]}\n")
    size = np.array(size, np.int32).reshape(-1, 2); np.savez_compressed(p + ".npz", at=np.array(at_, np.int32).reshape(-1, 2), size=size, h=np.concatenate(cell), tree=np.array([(dm(x), dm(z), dm(h)) for x, z, h in sorted(tree, key=lambda t: (t[0] // 64, t[1]))], np.int32).reshape(-1, 3))
    print(len(rows), "buildings,", len(tree), "trees,", len(size), "with heights,", (os.path.getsize(p + ".json") + os.path.getsize(p + ".npz")) // 1000, "kB")


OWN, KEEP, LEFT = set(), [], []; REST = "the rest"  # squares of the lidar; what was left out and why, for looking at


def squares():
    if not KEEP:
        for p in glob.glob(f"{ROOT}/build/fill/h_*.npz"): c, r, *_ = map(int, os.path.basename(p)[2:-4].split("_")); KEEP.append((r, c, np.load(p)["h"]))
    return KEEP


if __name__ == "__main__": main()
