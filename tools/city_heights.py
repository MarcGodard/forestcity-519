#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.0", "numpy", "rasterio", "pyproj"]
# ///
"""How high the houses of a city are, measured in the federal lidar: surface less ground, a metre a cell (HRDEM of Natural Resources Canada, Open Government Licence - Canada).

  uv run tools/city_heights.py london-on

Only windows of the two pictures are read, over the net. citydata/<name>/height/houses.npz keeps, for every building between 45 and 900 m2 on the map: "at" lat and lon of the upper left corner of its
patch, "size" columns and rows, "from" where its cells begin in "h", decimetres above the ground, row by row from the north (255: not known). tools/city_houses.py reads it. Done squares stay in height/houses.part.
"""
import glob, json, os, sys
from concurrent.futures import ThreadPoolExecutor

import numpy as np
import rasterio
from pyproj import Transformer
from rasterio.windows import Window
from shapely.geometry import Polygon

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
URL = "/vsicurl/https://canelevation-dem.s3.ca-central-1.amazonaws.com/hrdem-mosaic-1m/{}-mosaic-1m-{}.tif"
N = 1024  # cells to a square


def main():
    name = sys.argv[1]; d = f"{ROOT}/citydata/{name}"; part = d + "/height/houses.part"; os.makedirs(part, exist_ok=True)
    os.environ.update(GDAL_DISABLE_READDIR_ON_OPEN="EMPTY_DIR", GDAL_HTTP_MULTIRANGE="YES", GDAL_HTTP_MAX_RETRY="5", GDAL_HTTP_RETRY_DELAY="3", GDAL_HTTP_USERAGENT="reference-viewer", GDAL_CACHEMAX="256")
    sheet = json.load(open(f"{ROOT}/tools/cities/{name}.json")).get("lidar", "8_1")
    with rasterio.open(URL.format(sheet, "dtm")) as f: crs, T = f.crs, f.transform
    to = Transformer.from_crs(4326, crs, always_xy=True); B = {}
    for p in glob.glob(d + "/*_*.json"):
        for q in json.load(open(p)):
            if q["type"] != "way" or "building" not in q.get("tags", {}) or q["id"] in B or len(q.get("geometry", [])) < 4: continue
            x, y = to.transform([g["lon"] for g in q["geometry"]], [g["lat"] for g in q["geometry"]]); g = Polygon(zip(x, y))
            if g.is_valid and 45 < g.area < 900: B[q["id"]] = g
    sq = {}
    for i, g in B.items(): c = g.centroid; sq.setdefault((int((c.x - T.c) // N), int((T.f - c.y) // N)), []).append(i)
    print(len(B), "buildings in", len(sq), "squares", flush=True); back = Transformer.from_crs(crs, 4326, always_xy=True)
    def do(k):
        p = f"{part}/{k[0]}_{k[1]}.npz"
        if os.path.exists(p): return
        w = Window(k[0] * N - 60, k[1] * N - 60, N + 120, N + 120); im = []
        for n in ("dsm", "dtm"):
            with rasterio.open(URL.format(sheet, n)) as f: a = f.read(1, window=w).astype(np.float32); a[a < -1000] = np.nan; im.append(a)
        h = np.nan_to_num((im[0] - im[1]) * 10, nan=255).round().clip(0, 255).astype(np.uint8); x0, y1 = T.c + w.col_off, T.f - w.row_off; at, size, cell = [], [], []
        for i in sq[k]:
            X0, Y0, X1, Y1 = B[i].bounds; a, b, c, d = int(X0 - x0) - 1, int(X1 - x0) + 3, int(y1 - Y1) - 1, int(y1 - Y0) + 3
            if a < 0 or c < 0 or b > h.shape[1] or d > h.shape[0]: continue
            lon, lat = back.transform(x0 + a, y1 - c); at.append((lat, lon)); size.append((b - a, d - c)); cell.append(h[c:d, a:b].ravel())
        np.savez_compressed(p + "~.npz", at=np.array(at).reshape(-1, 2), size=np.array(size, np.int32).reshape(-1, 2), h=np.concatenate(cell or [np.zeros(0, np.uint8)])); os.replace(p + "~.npz", p); print(k, len(at), flush=True)
    with ThreadPoolExecutor(6) as pool: list(pool.map(do, sorted(sq)))
    q = [np.load(p) for p in sorted(glob.glob(part + "/*[0-9].npz"))]; size = np.concatenate([o["size"] for o in q])
    np.savez_compressed(d + "/height/houses.npz", at=np.concatenate([o["at"] for o in q]), size=size, h=np.concatenate([o["h"] for o in q]), **{"from": np.r_[0, np.cumsum(size.prod(axis=1))[:-1]]})
    print(len(size), "measured")


if __name__ == "__main__": main()
