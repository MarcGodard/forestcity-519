#!/usr/bin/env -S uv run
# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "shapely", "rasterio", "pyproj"]
# ///
"""How high street and track lie in life where a railway bridge crosses a street: the contour lines the land is made of blur both together there.

    uv run tools/city_levels.py london-on
      -> tools/cities/london-on.levels.json, read by tools/city_hills.py: [{"name", "street": [[x, z, metres above the sea], ...], "track": [...]}, ...]
Which places: "levels" in tools/cities/<name>.json, [[name of the street, id of a street way there, id of the track way there, and more where it is no plain bridge of a railway:
1 the street alone counts, as it lies on top or crosses another street; 2 it runs on over a bridge of its own; 3 both. Then, if less counts than was measured, how many metres to
either side], ...]. Or [name, id of a house, 0, 4]: how high the ground lies there, where a bank must not reach its walls.
And "walls": where a bank between two streets is held by a wall, see city_under.Wall: [[x, z, height behind it, height at its foot], ...].
Source: Natural Resources Canada, High Resolution Digital Elevation Model, 1 m mosaic from lidar (Open Government Licence - Canada). Only windows around these places are fetched."""
import glob, json, math, os, sys
import numpy as np, rasterio, shapely
from pyproj import Transformer
from rasterio.windows import from_bounds
from shapely.geometry import LineString, Point, Polygon

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.environ.update(GDAL_DISABLE_READDIR_ON_OPEN="EMPTY_DIR", CPL_VSIL_CURL_ALLOWED_EXTENSIONS=".tif")
SRC = "/vsicurl/https://canelevation-dem.s3.ca-central-1.amazonaws.com/hrdem-mosaic-1m/{}-mosaic-1m-{}.tif"
REACH, STEP = 180, 6  # metres of each kept to both sides, and between points
LONG = 600  # and of the track: no train climbs what the contour lines are wrong by within a few steps


def direction(l, t): a, b = l.interpolate(max(0, t - 4)), l.interpolate(min(l.length, t + 4)); d = math.dist((a.x, a.y), (b.x, b.y)); return (b.x - a.x) / d, (b.y - a.y) / d


def main():
    name = sys.argv[1]; cfg = json.load(open(f"{ROOT}/tools/cities/{name}.json")); lat0, lon0 = cfg["centre"]
    ky = 110574 + 1119.6 * math.sin(math.radians(lat0)) ** 2; kx = 111320 * math.cos(math.radians(lat0)) * (1 + .00335 * math.sin(math.radians(lat0)) ** 2)  # as in city_bake.py
    W = {}; houses = {q[1] for q in cfg["levels"] if q[3:4] == [4]}
    for f in glob.glob(f"{ROOT}/citydata/{name}/[0-9]*_[0-9]*.json"):
        for q in json.load(open(f)):
            t = q.get("tags", {})
            if q["type"] == "way" and len(q.get("geometry", [])) > 1 and ("highway" in t or t.get("railway") == "rail" or q["id"] in houses): W[q["id"]] = (t, [((g["lon"] - lon0) * kx, (lat0 - g["lat"]) * ky) for g in q["geometry"]])
    to = Transformer.from_crs(4326, 3979, always_xy=True); tile = cfg.get("levels_tile", "8_1"); src = [rasterio.open(SRC.format(tile, k)) for k in ("dtm", "dsm")]
    on = lambda t, k: t.get(k) not in (None, "no")

    def run(i, mid, across=False):
        """The way and what goes straight on from it, as far as REACH or LONG; a street ends at a bridge of its own. Also the bridges it took."""
        rail = "railway" in W[i][0]; far = LONG if rail else REACH; P = list(W[i][1]); own = {i}
        for _ in range(2):
            P.reverse()
            while math.dist(P[-1], mid) < far + 40:
                u = np.subtract(P[-1], P[max(-4, -len(P))]); best = None
                for j, (t, p) in W.items():
                    if j in own or ("railway" in t) != rail or not rail and (on(t, "bridge") and not across or t.get("name") != W[i][0].get("name")): continue
                    for q in (p, p[::-1]):
                        if math.dist(q[0], P[-1]) > .3: continue
                        v = np.subtract(q[min(3, len(q) - 1)], q[0]); c = float(u @ v / (np.hypot(*u) * np.hypot(*v) + 1e-9))
                        if c > .8 and (best is None or c > best[0]): best = (c, j, q)
                if not best: break
                own.add(best[1]); P += best[2][1:]
        l = LineString(P); m = l.project(Point(mid)); return [l.interpolate(t) for t in np.arange(max(0, m - far), min(l.length, m + far) + .1, STEP)], [LineString(W[j][1]) for j in own if on(W[j][0], "bridge")]

    def window(mid, H=REACH + 70):
        """Reads the ground (0) and what stands on it (1) around a place."""
        c = [to.transform(lon0 + (mid[0] + a * H) / kx, lat0 - (mid[1] + b * H) / ky) for a in (-1, 1) for b in (-1, 1)]; g = []
        for s in src:
            w = from_bounds(min(p[0] for p in c), min(p[1] for p in c), max(p[0] for p in c), max(p[1] for p in c), s.transform).round_offsets().round_lengths()
            a = s.read(1, window=w).astype(float); a[a == s.nodata] = np.nan; g.append((a, s.window_transform(w)))

        def at(k, p, r=1):  # the middle of nine squares
            a, t = g[k]; v = []
            for dx in (-r, 0, r):
                for dz in (-r, 0, r):
                    X, Y = to.transform(lon0 + (p.x + dx) / kx, lat0 - (p.y + dz) / ky); i, j = int((Y - t.f) / t.e), int((X - t.c) / t.a)
                    if 0 <= i < a.shape[0] and 0 <= j < a.shape[1]: v.append(a[i, j])
            return float(np.nanmedian(v)) if v and not np.all(np.isnan(v)) else np.nan
        return at

    o = []
    for nm, street, track, *over in cfg["levels"]:  # over: the street lies on top
        kind = over[0] if over else 0; below = not kind & 1
        if kind == 4:
            g = Polygon(W[street][1]); x0, z0, x1, z1 = g.bounds; p = [Point(x, z) for x in np.arange(x0, x1, 6) for z in np.arange(z0, z1, 6)]; at = window((g.centroid.x, g.centroid.y)); y = float(np.nanmedian([at(0, q) for q in p if g.contains(q)]))
            o.append({"name": nm, "street": [], "track": [], "house": [[round(a, 1), round(b, 1)] for a, b in g.exterior.coords], "y": round(y, 2)}); print(f"{nm:28} ground {y:.1f}"); continue
        mid = shapely.shortest_line(LineString(W[street][1]), LineString(W[track][1])).interpolate(.5, normalized=True); mid = (mid.x, mid.y)
        at = window(mid, (LONG if below else REACH) + 70)
        (S, decks), (T, _) = run(street, mid, kind & 2), run(track, mid)
        y = np.array([at(any(l.distance(p) < 4 for l in decks), p) for p in S]); near = np.array([p.distance(LineString([(p.x, p.y) for p in T])) < 14 for p in S]); far = np.flatnonzero(~near & ~np.isnan(y))
        if len(far) and below: y[near & (y > np.interp(np.arange(len(S)), far, y[far]) + .8)] = np.nan  # a bridge the survey took for the ground
        # a track: the ground where nothing stands on it; across a bridge, or under a train, straight on from there
        a, b = np.array([at(0, p) for p in T]), np.array([at(1, p) for p in T]); n = np.arange(len(T)); m = np.array([p.distance(Point(mid)) for p in T])
        ok = (np.abs(b - a) < .5) & (m > 12)
        for _ in range(3):  # no track falls by a metre within a few steps: there the ground is that of the street or river below
            f = np.interp(n, n[ok], a[ok]); med = np.array([np.median(f[max(0, i - 8):i + 9]) for i in n]); ok &= np.abs(a - med) < 1.2
        z = np.interp(n, n[ok], a[ok]); z = np.convolve(np.pad(z, 3, mode="edge"), np.ones(7) / 7, "valid")
        k = ~np.isnan(y); y = np.interp(np.arange(len(y)), np.flatnonzero(k), y[k]); y = np.convolve(np.pad(y, 1, mode="edge"), np.ones(3) / 3, "valid")
        o.append({"name": nm, "street": [[round(p.x, 1), round(p.y, 1), round(float(v), 2)] for p, v in zip(S, y)], "track": [[round(p.x, 1), round(p.y, 1), round(float(v), 2)] for p, v in zip(T, z)] if below else [], "mid": [round(v, 1) for v in mid], **({"reach": over[1]} if len(over) > 1 else {})})
        i, j = min(range(len(S)), key=lambda i: S[i].distance(Point(mid))), min(range(len(T)), key=lambda i: T[i].distance(Point(mid)))
        print(f"{nm:28} street {y[i]:6.1f}, {y.min():.1f} to {y.max():.1f} within {REACH} m; track {z[j]:6.1f}, {z.min():.1f} to {z.max():.1f}; {z[j] - y[i]:.1f} between them; {len(S)} and {len(T)} points, {ok.mean():.0%} of the track seen")
    for q in cfg.get("walls", []):
        l = LineString(q["line"]); at = window(l.interpolate(.5, normalized=True).coords[0], l.length / 2 + 60); P = []; w = q["wide"]; s = math.copysign(1, w)
        for t in np.linspace(0, l.length, round(l.length / STEP) + 1):
            p, (dx, dz) = l.interpolate(t), direction(l, t); y = lambda o: at(0, Point(p.x - dz * o, p.y + dx * o))
            P.append((p, max(y(-3 * s), y(-6 * s)), y(w)))
        o.append({"name": q["name"], "street": [], "track": [], "wall": [[round(p.x, 1), round(p.y, 1), *(round(v, 2) for v in y)] for p, *y in P]}); print(f"{q['name']:28} wall {l.length:.0f} m long, {max(max(y) - min(y) for _, *y in P):.1f} m at most")
    open(f"{ROOT}/tools/cities/{name}.levels.json", "w").write("[\n" + ",\n".join(json.dumps(q, separators=(",", ":")) for q in o) + "\n]\n")


main()
