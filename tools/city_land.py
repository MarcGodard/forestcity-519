#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "rasterio", "pyproj"]
# ///
"""The lie of the land where the city itself drew no contour lines, out of the federal lidar (HRDEM of Natural Resources Canada, Open Government Licence - Canada).

  uv run tools/city_land.py london-on 42.82 -81.452 43.08 -81.40      south west north east

Puts a point every 16 m into citydata/<name>/open/contour.json, where tools/city_hills.py takes them for contour lines. Points it put there before within the same frame are renewed.
"""
import json, os, sys

import numpy as np
import rasterio
from pyproj import Transformer
from rasterio.enums import Resampling
from rasterio.windows import Window

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
URL = "/vsicurl/https://canelevation-dem.s3.ca-central-1.amazonaws.com/hrdem-mosaic-1m/{}-mosaic-1m-dtm.tif"
STEP = 16


def main():
    name, (s, w, n, e) = sys.argv[1], map(float, sys.argv[2:6]); p = f"{ROOT}/citydata/{name}/open/contour.json"
    if os.path.islink(p) or not os.path.exists(p): sys.exit(f"{p} has to be a file of this folder's own, not a link: copy it first")
    os.environ.update(GDAL_DISABLE_READDIR_ON_OPEN="EMPTY_DIR", GDAL_HTTP_USERAGENT="reference-viewer", GDAL_HTTP_MAX_RETRY="5")
    with open(f"{ROOT}/tools/cities/{name}.json") as f: sheet = json.load(f).get("lidar", "8_1")
    with rasterio.open(URL.format(sheet)) as f:
        T = f.transform; to = Transformer.from_crs(4326, f.crs, always_xy=True); back = Transformer.from_crs(f.crs, 4326, always_xy=True)
        x, y = to.transform([w, w, e, e, (w + e) / 2, (w + e) / 2], [s, n, s, n, s, n])
        c0, c1, r0, r1 = int((min(x) - T.c) / T.a), int((max(x) - T.c) / T.a), int((max(y) - T.f) / T.e), int((min(y) - T.f) / T.e)
        W, H = (c1 - c0) // STEP, (r1 - r0) // STEP
        a = f.read(1, window=Window(c0, r0, W * STEP, H * STEP), out_shape=(H, W), resampling=Resampling.average, masked=True)
        X, Y = np.meshgrid(T.c + (c0 + (np.arange(W) + .5) * STEP) * T.a, T.f + (r0 + (np.arange(H) + .5) * STEP) * T.e)
    lo, la = back.transform(X.ravel(), Y.ravel()); h = np.ma.filled(a.astype(float), np.nan).ravel()
    ok = np.isfinite(h) & (h > 0) & (lo >= w) & (lo < e) & (la >= s) & (la < n)
    with open(p) as f: old = [q for q in json.load(f) if not ("lidar" in q[0] and s <= q[1][0][0] < n and w <= q[1][0][1] < e)]
    new = [[{"Elevation": round(float(v), 2), "lidar": 1}, [[round(float(b), 6), round(float(c), 6)]] * 2] for v, b, c in zip(h[ok], la[ok], lo[ok])]
    with open(p + "~", "w") as f: json.dump(old + new, f, separators=(",", ":"))
    os.replace(p + "~", p); print(len(old), "lines of the city,", len(new), f"points of the lidar, {h[ok].min():.1f} to {h[ok].max():.1f} m")


main()
