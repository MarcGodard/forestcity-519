#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "shapely", "rasterio", "pyproj"]
# ///
"""How low the water of every creek, river and pond lies, how high its banks are and how far they reach: the contour lines the land is made of know nothing of a channel three metres wide.

  uv run tools/city_banks.py london-on
    -> tools/cities/london-on.banks.json, read by tools/city_hills.py: {"at": [[x, z, water, height, reach], ...], "wide": {way: width}}, all in decimetres, water above the 0 of the game

Source: Natural Resources Canada, High Resolution Digital Elevation Model, 1 m mosaic from lidar (Open Government Licence - Canada). Laser light does not come back from water: there the model holds its level.
"""
import glob, json, math, os, sys
from concurrent.futures import ThreadPoolExecutor

import numpy as np, rasterio, shapely
from pyproj import Transformer
from rasterio.windows import Window
from shapely.geometry import LineString, Polygon

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.environ.update(GDAL_DISABLE_READDIR_ON_OPEN="EMPTY_DIR", CPL_VSIL_CURL_ALLOWED_EXTENSIONS=".tif", GDAL_HTTP_MAX_RETRY="5")
SRC = "/vsicurl/https://canelevation-dem.s3.ca-central-1.amazonaws.com/hrdem-mosaic-1m/{}-mosaic-1m-dtm.tif"
STEP, REACH, SIDE = 25, 30, 7  # metres from one profile to the next, how far each goes, how far the map may have a creek beside its channel
FLAT = .13                     # a bank ends where the land rises by less


def main():
    name = sys.argv[1]; cfg = json.load(open(f"{ROOT}/tools/cities/{name}.json")); lat0, lon0 = cfg["centre"]; zero = cfg["levels_zero"]
    ky = 110574 + 1119.6 * math.sin(math.radians(lat0)) ** 2; kx = 111320 * math.cos(math.radians(lat0)) * (1 + .00335 * math.sin(math.radians(lat0)) ** 2)  # as in city_bake.py
    xy = lambda p: [((g["lon"] - lon0) * kx, (lat0 - g["lat"]) * ky) for g in p]
    seen = set(); P, N, S, K = [], [], [], []  # place, across the water, which line, 1: from the shore of a surface outwards
    def along(l, shore, n):
        t = np.arange(STEP / 2, l.length, STEP) if l.length > STEP else np.array([l.length / 2])
        a, b = (shapely.get_coordinates(shapely.line_interpolate_point(l, np.clip(t + d, 0, l.length))) for d in (-3, 3)); d = b - a; d /= np.maximum(np.hypot(*d.T), 1e-6)[:, None]
        P.append(shapely.get_coordinates(shapely.line_interpolate_point(l, t))); N.append(np.column_stack([d[:, 1], -d[:, 0]])); S.append(np.full(len(t), n)); K.append(np.full(len(t), shore))
    n = 0; way = {}
    for f in sorted(glob.glob(f"{ROOT}/citydata/{name}/*.json")):
        for q in json.load(open(f)):
            t = q.get("tags", {}); k = (q["type"], q["id"])
            if k in seen or q["type"] == "node": continue
            wet = t.get("natural") == "water" or t.get("waterway") == "riverbank" or t.get("landuse") in ("reservoir", "basin")
            if not wet and (t.get("waterway") not in ("river", "stream", "canal") or t.get("tunnel") not in (None, "no")): continue
            seen.add(k)
            if not wet: n += 1; way[n] = q["id"]; along(LineString(xy(q["geometry"])), 0, n); continue
            for m in q["members"] if q["type"] == "relation" else [q]:
                p = xy([g for g in m.get("geometry") or [] if g])
                if len(p) < 4: continue
                l = LineString(p)
                if p[0] == p[-1]:  # outwards is to the right of a ring that runs against the clock, in x and z as numbers
                    g = Polygon(p); ccw = g.exterior.is_ccw
                    if (m.get("role") == "inner") == ccw: l = LineString(p[::-1])
                n += 1; along(l, 1, n)
    P, N, S, K = map(np.concatenate, (P, N, S, K)); print(len(P), "profiles", flush=True)
    o = np.arange(-REACH, REACH + 1); X = P[:, None] + N[:, None] * o[None, :, None]
    with rasterio.open(SRC.format(cfg.get("levels_tile", "8_1"))) as f:
        T, nod, B = f.transform, f.nodata, f.block_shapes[0][0]; to = Transformer.from_crs(4326, f.crs, always_xy=True)
        E, F = to.transform(lon0 + X[..., 0].ravel() / kx, lat0 - X[..., 1].ravel() / ky); c, r = np.floor((np.array(E) - T.c) / T.a).astype(int), np.floor((np.array(F) - T.f) / T.e).astype(int)
    b = (r // B).astype(np.int64) << 32 | c // B; order = np.argsort(b, kind="stable"); u, i0 = np.unique(b[order], return_index=True); H = np.full(len(b), np.nan, np.float32); print(len(u), "blocks", flush=True)
    def read(part):
        with rasterio.open(SRC.format(cfg.get("levels_tile", "8_1"))) as f:
            for j in part:
                k = order[i0[j]:i0[j + 1] if j + 1 < len(u) else None]; R, C = int(u[j] >> 32) * B, int(u[j] & 0xffffffff) * B; a = f.read(1, window=Window(C, R, B, B), boundless=True, fill_value=nod)
                v = a[r[k] - R, c[k] - C]; H[k] = np.where(v == nod, np.nan, v)
    with ThreadPoolExecutor(16) as ex: list(ex.map(read, [range(j, min(j + 24, len(u))) for j in range(0, len(u), 24)]))
    H = H.reshape(len(P), len(o)); out = np.full((len(P), 3), np.nan); wide = np.full(len(P), np.nan)
    for i, h in enumerate(H):
        if np.isnan(h).all(): continue
        h = np.interp(o, o[~np.isnan(h)], h[~np.isnan(h)]); m = REACH; sides = []
        near = h[m - (0 if K[i] == 0 else 6) - (SIDE if K[i] == 0 else 0):m + (SIDE if K[i] == 0 else 3) + 1]; w = float(near.min()); at = int(np.argmin(np.abs(h - w) + np.abs(o) * 1e-4 + 99 * (np.abs(o) > SIDE)))
        for s in ((1,) if K[i] else (1, -1)):
            q = h[at::s]; k = 1
            while k + 4 < len(q) and (q[k + 4] - q[k] > 4 * FLAT or q[k] - w < .25) and k < REACH: k += 1
            sides.append((q[k] - w, k))
        if not K[i]: low = np.flatnonzero(h - w > .2); wide[i] = min(low[low > at], default=99) - max(low[low < at], default=-99) - 1
        out[i] = w - zero, np.mean([a for a, _ in sides]), np.mean([k for _, k in sides])
    for n in np.unique(S):  # one profile lies: under a bridge, through a tree the laser took for ground
        k = np.flatnonzero(S == n)
        if len(k) > 2: out[k] = [np.nanmedian(out[k[max(0, j - 2):j + 3]], axis=0) for j in range(len(k))]
    ok = np.isfinite(out).all(1); q = np.column_stack([P, out])[ok]
    for w, k in (("creeks", K[ok] == 0), ("shores", K[ok] == 1)): print(w, k.sum(), "bank height and reach, 10 50 90 %:", np.percentile(q[k, 3], (10, 50, 90)).round(2), np.percentile(q[k, 4], (10, 50, 90)).round(1))
    wide = {way[n]: round(float(np.nanmedian(wide[S == n])) * 10) for n in way if np.isfinite(wide[S == n]).any()}; print("widths, 10 50 90 %:", np.percentile(list(wide.values()), (10, 50, 90)) / 10)
    p = f"{ROOT}/tools/cities/{name}.banks.json"
    with open(p, "w") as f: f.write('{"wide": ' + json.dumps(wide, separators=(",", ":")) + ',\n"at": [\n' + ",\n".join("[" + ",".join(str(int(round(v * 10))) for v in a) + "]" for a in q) + "\n]}\n")
    print(p, f"{os.path.getsize(p) / 1e6:.1f} MB")


main()
