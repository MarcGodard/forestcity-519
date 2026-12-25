#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "scipy", "shapely", "rasterio", "pyproj"]
# ///
"""Delaware Speedway as it lies there, into tools/cities/london-on.speedway.json for city_bake.py: its ground every two metres and the line of its wall out of the
federal lidar, everything else read off the province's aerial photographs. Run it again only when something below was changed.

  uv run tools/city_speedway.py

Sources: HRDEM 1 m of Natural Resources Canada (Open Government Licence - Canada); aerial photographs of Ontario's GEO imagery services, flights of 2015, 2020 and later
(only looked at, nothing of them is in the game). The two agree within half a metre. What is a guess is listed in llm-wiki/speedway.md.
Metres of the game: x east, z south of the centre of the pack.
"""
import base64, json, math, os

import numpy as np
import rasterio
from pyproj import Transformer
from rasterio.windows import Window
from scipy import ndimage as nd
from scipy.interpolate import CubicSpline
from scipy.spatial import cKDTree
from shapely import contains_xy
from shapely.geometry import LineString, Point, Polygon

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
URL = "/vsicurl/https://canelevation-dem.s3.ca-central-1.amazonaws.com/hrdem-mosaic-1m/8_1-mosaic-1m-dtm.tif"
BOX = (-13792, 5728, -13568, 6112)  # corners on the grid of the land, 16 m
STEP, ZERO = 2, 246.4               # ZERO: as levels_zero in the city's file
MID = (-13700., 5917.)
# points read off pictures of 6 and 4 pixels a metre
n = lambda *p: [(-13780 + x / 6, 5760 + y / 6) for x, y in p]    # north half
s = lambda *p: [(-13780 + x / 6, 5900 + y / 6) for x, y in p]    # south half
l = lambda *p: [(-13780 + x / 4, 5760 + y / 4) for x, y in p]    # north half, latest flight
t = lambda *p: [(-13680 + x / 6, 5800 + y / 6) for x, y in p]    # stands

# what lies inside the asphalt: three islands of grass
ISLAND = [
    n((196, 340), (225, 300), (262, 262), (300, 232), (340, 215), (393, 207), (440, 212), (478, 228), (503, 250), (515, 275), (508, 305), (480, 350), (440, 410), (372, 535), (378, 620), (385, 790), (330, 835), (283, 880), (268, 1050)) +
    s((225, 200), (200, 172), (188, 130), (183, 60)) + n((178, 760), (166, 600), (161, 500), (160, 430), (172, 380)),
    n((568, 312), (598, 350), (612, 430), (625, 520), (650, 700), (672, 830), (690, 960)) + s((700, 230), (690, 296), (600, 296), (540, 262), (535, 110)) + n((505, 800), (495, 585), (545, 400)),
    s((190, 318), (235, 335), (290, 360), (340, 372), (380, 380), (440, 360), (500, 312), (600, 300), (697, 318), (722, 385), (740, 560), (745, 640), (712, 672), (700, 690), (705, 755), (690, 800), (660, 830), (600, 868), (540, 884), (470, 882),
      (400, 862), (345, 822), (295, 765), (245, 680), (215, 580), (192, 440), (187, 380))]
GRAVEL = [  # where the cars and trailers stand
    l((222, 210), (250, 215), (280, 238), (308, 262), (250, 342), (248, 520), (175, 575), (166, 420), (166, 285), (195, 268), (207, 218)),
    l((336, 385), (372, 380), (384, 470), (398, 560), (412, 690), (352, 690), (344, 540)),
    s((380, 384), (440, 362), (500, 316), (600, 302), (692, 312), (700, 350), (662, 440), (650, 520), (660, 600), (705, 662), (690, 690), (640, 670), (560, 690), (500, 735), (450, 710), (410, 640), (390, 520)),
    t((576, 150), (640, 100), (690, 60), (692, 560), (665, 640), (690, 730), (690, 800), (640, 810), (590, 700), (606, 600), (592, 500), (565, 370), (605, 340))]
PLAZA = t((330, 78), (410, 62), (452, 68), (470, 180), (485, 300), (520, 425), (529, 665), (440, 675), (395, 640), (383, 520), (374, 490), (350, 290), (366, 282))
CONCRETE = (n((85, 418), (118, 345), (150, 290), (200, 228), (262, 172), (330, 137), (400, 122), (470, 124), (540, 145), (600, 185), (650, 240), (686, 292), (674, 306), (686, 352), (690, 420), (705, 500), (722, 600), (738, 720), (752, 800), (766, 900), (778, 1000)) +
            s((760, 0), (782, 130), (800, 230), (820, 400), (835, 555), (893, 573), (880, 660), (845, 740), (790, 810), (720, 870), (640, 915), (540, 945), (450, 945), (370, 915), (300, 860), (245, 800), (215, 750), (210, 700), (228, 697), (255, 762), (290, 810),
              (345, 860), (420, 895), (500, 910), (600, 903), (680, 868), (740, 815), (772, 772), (712, 832), (690, 800), (705, 755), (700, 690), (745, 640), (740, 560), (722, 385), (700, 230)) +
            n((690, 960), (672, 830), (650, 700), (625, 520), (612, 430), (598, 350), (568, 312), (515, 275), (478, 228), (440, 212), (393, 207), (340, 215), (300, 232), (262, 262), (225, 300), (196, 340), (165, 308), (150, 312), (100, 425)))
PITWALL = n((685, 352), (690, 420), (705, 500), (722, 600), (738, 720), (752, 800), (766, 900), (778, 1000)) + s((782, 130), (800, 230), (820, 400), (835, 555), (830, 622), (812, 680), (770, 770), (710, 832))
PITBACK = [n((598, 350), (612, 430), (625, 520), (650, 700), (672, 830), (690, 960)) + s((700, 205)), s((722, 330), (724, 385), (742, 560), (747, 640))]
# the lowest a car goes: the seam between concrete and asphalt in the north turn, the inner line in the south one
LOW = (n((165, 760), (150, 600), (142, 500), (130, 400), (150, 330), (200, 262), (262, 205), (330, 168), (400, 150), (470, 152), (540, 175), (600, 215), (650, 270), (690, 352), (696, 420), (711, 500), (728, 600), (744, 720), (758, 800), (772, 900), (784, 1000)) +
       s((788, 130), (806, 230), (826, 400), (841, 555), (836, 630), (800, 735), (740, 822), (680, 875), (600, 911), (500, 918), (420, 902), (345, 867), (290, 817), (245, 750), (212, 660), (190, 540), (178, 400), (173, 200), (170, 60)))
POLES = {"in": n((370, 282), (282, 392), (500, 315), (295, 655), (268, 862)) + s((345, 530), (372, 770), (512, 805), (652, 715)),
         "out": n((683, 82), (780, 262), (818, 512), (900, 1000)) + s((896, 180), (932, 405), (957, 605), (948, 684)) + t((330, 105), (492, 755)), "lot": t((487, 55), (635, 220), (620, 455), (608, 665))}


def ground():
    lat0, lon0 = 42.9836, -81.2497
    ky = 110574 + 1119.6 * math.sin(math.radians(lat0)) ** 2; kx = 111320 * math.cos(math.radians(lat0)) * (1 + .00335 * math.sin(math.radians(lat0)) ** 2)  # as load() in city_bake.py
    os.environ.update(GDAL_DISABLE_READDIR_ON_OPEN="EMPTY_DIR", GDAL_HTTP_USERAGENT="reference-viewer")
    X, Z = np.meshgrid(np.arange(BOX[0] - 20, BOX[2] + 21.), np.arange(BOX[1] - 20, BOX[3] + 21.))
    with rasterio.open(URL) as f:
        T = f.transform; x, y = Transformer.from_crs(4326, f.crs, always_xy=True).transform(lon0 + X / kx, lat0 - Z / ky); c, r = (x - T.c) / T.a - .5, (y - T.f) / T.e - .5
        c0, r0 = int(c.min()) - 3, int(r.min()) - 3; a = f.read(1, window=Window(c0, r0, int(c.max()) - c0 + 5, int(r.max()) - r0 + 5)).astype(float)
    if (a < 0).any(): raise SystemExit("holes in the lidar")
    return X, Z, nd.map_coordinates(a, [r - r0, c - c0], order=1) - ZERO


def main():
    X, Z, H = ground(); at = lambda A, x, z: nd.map_coordinates(A, [np.atleast_1d(z) - Z[0, 0], np.atleast_1d(x) - X[0, 0]], order=1)
    # the wall: where the land steps up, all the way round
    a = np.radians(np.arange(0, 360, 1.5)); r = np.arange(56, 190, .2); R = np.full(len(a), np.nan)
    for i, q in enumerate(a):
        h = at(H, MID[0] + math.sin(q) * r, MID[1] - math.cos(q) * r); g = np.gradient(h, .2); k = np.where((g > .3) & (h > 215.9 - ZERO))[0]
        if len(k): R[i] = r[k[0]]
    for _ in range(3):  # shrubs and the gate
        m = nd.generic_filter(np.concatenate([R[-9:], R, R[:9]]), np.nanmedian, 7)[9:-9]; R = np.where(np.isfinite(R) & (np.abs(R - m) < 1.5), R, m)
    P = np.stack([MID[0] + np.sin(a) * R, MID[1] - np.cos(a) * R], 1)
    def even(P, step, soft):  # closed line, a point every so many metres, smoothed over soft metres
        P = np.vstack([P, P[:1]]); d = np.r_[0, np.cumsum(np.hypot(*np.diff(P, axis=0).T))]; k = int(round(d[-1] / .5)); u = np.linspace(0, d[-1], k, endpoint=False)
        Q = np.stack([nd.gaussian_filter1d(np.interp(u, d, P[:, i]), soft / .5, mode="wrap") for i in (0, 1)], 1); m = int(round(d[-1] / step)); v = np.linspace(0, k, m, endpoint=False)
        return np.stack([np.interp(v, np.arange(k + 1), np.r_[Q[:, i], Q[0, i]]) for i in (0, 1)], 1)
    wall = even(P, 3, 2.5); W = Polygon(wall); fine = even(P, .5, 2.5)
    print(f"wall {W.length:.0f} m round")
    # heights: smoothed inside the wall, carried on straight to its foot; flat behind it, then the bank
    x, z = np.meshgrid(np.arange(BOX[0], BOX[2] + 1, STEP, float), np.arange(BOX[1], BOX[3] + 1, STEP, float))
    core = contains_xy(W.buffer(-2), X, Z); soft = lambda A, m, w: nd.gaussian_filter(np.where(m, A, 0), w) / np.maximum(nd.gaussian_filter(m.astype(float), w), 1e-9)
    inside = soft(H, core, 2.2); outside = soft(H, ~contains_xy(W.buffer(1.5), X, Z), 1.5)
    nrm = np.roll(fine, -1, 0) - np.roll(fine, 1, 0); nrm = np.stack([-nrm[:, 1], nrm[:, 0]], 1) / np.hypot(*nrm.T)[:, None]
    if not W.contains(Point(fine[0] + nrm[0])): nrm = -nrm
    near = cKDTree(fine); d, k = near.query(np.stack([x.ravel(), z.ravel()], 1)); in_ = contains_xy(W, x, z).ravel(); d = np.where(in_, d, -d)
    f = lambda e: at(inside, *(fine + nrm * e).T); h4, h9 = f(4.), f(9.); smooth = lambda v, w: nd.gaussian_filter1d(v, w / .5, mode="wrap"); h4, h9 = smooth(h4, 5), smooth(h9, 5)
    foot = h4[k] + (h4 - h9)[k] / 5 * (4 - np.maximum(d, 0)); own = at(inside, x.ravel(), z.ravel()); g = np.clip((d - 3) / 3, 0, 1)
    y = foot * (1 - g) + own * g; o = np.clip((-d - 2.5) / 5, 0, 1); y = np.where(in_, y, foot * (1 - o) + at(outside, x.ravel(), z.ravel()) * o); y = y.reshape(x.shape)
    bank = np.degrees(np.arctan((h4 - h9) / 5)); print("bank, degrees, every 20 m along the wall:", " ".join(f"{q:.1f}" for q in bank[::40]))
    # the line a good driver takes: the least bend between LOW and the wall
    low = LineString(even(np.array(LOW), 1, 4)); st = even(P, 4, 9); N = len(st); m = np.roll(st, -1, 0) - np.roll(st, 1, 0); m = np.stack([-m[:, 1], m[:, 0]], 1) / np.hypot(*m.T)[:, None]
    if not W.contains(Point(st[0] + m[0])): m = -m
    m = nd.gaussian_filter1d(m, 5, axis=0, mode="wrap"); m /= np.hypot(*m.T)[:, None]
    room = []
    for p, q in zip(st, m):
        c = LineString([p, p + q * 60]).intersection(low); c = [c] if c.geom_type == "Point" else list(c.geoms); room.append(min(Point(p).distance(e) for e in c))
    room = nd.gaussian_filter1d(np.array(room), 1.5, mode="wrap")
    hi = np.maximum(room - 1.3, 2.4); bk = np.radians(nd.gaussian_filter1d(np.interp(np.arange(N) / N, np.arange(len(bank)) / len(bank), bank), 2, mode="wrap")); K = 26
    def lap(c, mu=1.26, full=False):  # seconds round, for a car of the fastest weekly class: 1270 kg, some 285 kW at the wheels
        w = CubicSpline(np.arange(K + 1) * N / K, np.r_[c, c[0]], bc_type="periodic")(np.arange(N)); over = np.maximum(w - hi, 0).sum() + np.maximum(2.2 - w, 0).sum(); w = np.clip(w, 2.2, hi)
        L = nd.gaussian_filter1d(st + m * w[:, None], 2.5, axis=0, mode="wrap"); a, b = np.roll(L, 1, 0), np.roll(L, -1, 0); u, v = L - a, b - L; ds = np.hypot(*v.T); k = 2 * np.abs(u[:, 0] * v[:, 1] - u[:, 1] * v[:, 0]) / (np.hypot(*u.T) * ds * np.hypot(*(b - a).T)); k = nd.gaussian_filter1d(k, 1, mode="wrap")
        g = 9.81 * (mu + np.tan(bk)) / (1 - mu * np.tan(bk)); q = np.minimum(np.sqrt(g / np.maximum(k, 1e-5)), 80)
        for _ in range(2):
            for i in range(N): left = math.sqrt(max(0, 1 - (q[i] ** 2 * k[i] / g[i]) ** 2)); q[(i + 1) % N] = min(q[(i + 1) % N], math.sqrt(q[i] ** 2 + 2 * ds[i] * max(-2, min(.62 * g[i] * left, 285e3 / 1270 / q[i]) - .5 * 1.2 * .85 * q[i] ** 2 / 1270)))
            for i in range(N - 1, -1, -1): j = (i + 1) % N; left = math.sqrt(max(0, 1 - (q[j] ** 2 * k[j] / g[j]) ** 2)); q[i] = min(q[i], math.sqrt(q[j] ** 2 + 2 * ds[i] * .85 * g[j] * left))
        T = (ds / q).sum(); return (w, L, q, T, k) if full else T + .02 * over
    c = np.interp(np.arange(K) * N / K, np.arange(N), .6 * room); best = lap(c)
    for size in (4, 2, 1, .5, .25, .5, .2, .1):  # by hand and patience
        for _ in range(40):
            was = best
            for wide in (3, 2, 1, 0):
                for i in range(K):
                    for d_ in (size, -size):
                        e = c.copy(); e[[(i + j) % K for j in range(wide + 1)]] += d_
                        if (q := lap(e)) < best: best, c = q, e; break
            if was - best < .002: break
    w, line, q, T, kp = lap(c, full=True); L = np.hypot(*(np.roll(line, -1, 0) - line).T).sum()
    print(f"line of the drivers {L:.0f} m, narrowest bend {1 / kp.max():.0f} m, {T:.2f} s, {q.min() * 3.6:.0f} to {q.max() * 3.6:.0f} km/h; LOW {low.length:.0f} m; track {room.min():.0f} to {room.max():.0f} m wide")
    print("the same line with other grip:", ", ".join(f"{u:.2f} {lap(c, u, True)[3]:.2f} s" for u in (1.0, 1.1, 1.2, 1.3, 1.4, 1.5)))
    rnd = lambda q: [[round(float(a), 2), round(float(b), 2)] for a, b in q]
    o = {"note": "made by tools/city_speedway.py out of the federal lidar and the province's aerial photographs", "name": "Delaware Speedway", "box": BOX, "step": STEP, "wall": rnd(wall), "island": [rnd(q) for q in ISLAND], "gravel": [rnd(q) for q in GRAVEL], "plaza": rnd(PLAZA),
         "concrete": rnd(CONCRETE), "pitwall": rnd(PITWALL), "pitback": [rnd(q) for q in PITBACK], "line": rnd(line), "room": [[round(float(a), 2), round(float(b), 2)] for a, b in zip(w - 1.4, room - w)],
         "pole_in": rnd(POLES["in"]), "pole_out": rnd(POLES["out"]), "pole_lot": rnd(POLES["lot"]), "heights": base64.b64encode(np.diff(np.round(y * 1000).astype(np.int32).ravel(), prepend=0).clip(-32767, 32767).astype("<i2").tobytes()).decode()}
    p = f"{ROOT}/tools/cities/london-on.speedway.json"
    with open(p, "w") as f: f.write("{\n" + ",\n".join(f' "{k}": {json.dumps(v, separators=(",", ":"))}' for k, v in o.items()) + "\n}\n")
    print(p, os.path.getsize(p), "bytes; heights", y.min().round(1), "to", y.max().round(1))


main()
