#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.0", "numpy", "scipy"]
# ///
"""What kind of house each house is: when it was built, how high its eaves are, how its roof runs, where garage, door and driveway are, and which of the city's styles it has.

  uv run tools/city_houses.py london-on      writes it into the pack that is there; the baker does the same on its way (driveways need a bake)
  uv run tools/city_houses.py london-on --count      only tells

Per house: outline from the map; year from the city's heritage register, else from the oldest sanitary sewer in the street; heights from tools/city_heights.py; edges of driveways from the city's base map.
Per area only: walls, colours, porches, windows. Those are shares in "houses" of tools/cities/<name>.json, see src/kit_styles.inc for the keys. Without the data a house stays as src/kit_town.inc makes it.
"""
import json, math, os, re, struct, sys
from collections import Counter
from multiprocessing import Pool

import numpy as np
import shapely
from scipy.spatial import cKDTree
from shapely import STRtree
from shapely.geometry import LineString, Point, Polygon

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOUSE, FLATS, CIVIC = 0, 4, 7   # as in city_bake.py
SUBURB, OLD, NEW, POSTWAR = range(4)
ALONG, ACROSS, HIP, FLAT = range(4)  # ridge along the front wall, gable to the street, hipped, flat. As in src/kit_styles.inc
MAGIC = b"HOU1"
TRY = np.array([(x, z) for x in np.arange(-2, 2.1, .5) for z in np.arange(-2, 2.1, .5)])  # metres
ME = None  # set before the workers fork


def frame(P, e):
    """The front wall as seen from the street: its left end, along it to the right, out of it, its length."""
    a, b = np.array(P[(e + 1) % len(P)], float), np.array(P[e], float); w = math.dist(a, b); u = (b - a) / max(w, 1e-6); return a, u, np.array([-u[1], u[0]]), w


def boxes(Q):
    """Q: outline in its front's frame. Up to three rectangles that cover it, the largest first, each as far as it goes, so that a wing runs in under the main roof. None: too crooked for that."""
    n = len(Q); g = Polygon(Q); x0, z0, x1, z1 = g.bounds
    if g.area > .93 * (x1 - x0) * (z1 - z0): return [(x0, x1, z0, z1)]
    d = np.roll(Q, -1, axis=0) - Q; L = np.hypot(*d.T)
    if (L * (np.minimum(abs(d[:, 0]), abs(d[:, 1])) > .22 * L)).sum() > .2 * L.sum(): return None
    def cuts(v):
        o = []
        for t in sorted(v):
            if not o or t - o[-1] > .55: o.append(t)
        return o
    X, Z = cuts(Q[:, 0]), cuts(Q[:, 1]); X[-1], Z[-1] = x1, z1
    if len(X) < 2 or len(Z) < 2: return [(x0, x1, z0, z1)]
    m = np.array([[g.intersection(Polygon([(a, c), (b, c), (b, d), (a, d)])).area > .55 * (b - a) * (d - c) for c, d in zip(Z, Z[1:])] for a, b in zip(X, X[1:])]); left = m.copy(); o = []
    W, D = np.diff(X), np.diff(Z)
    while left.any() and len(o) < 4:
        best = None
        for i in range(len(W)):
            for j in range(len(D)):
                if not m[i, j]: continue
                k1 = len(D)
                for h in range(i, len(W)):
                    k = j
                    while k < k1 and m[h, k]: k += 1
                    k1 = k
                    if k1 == j: break
                    for k in range(j + 1, k1 + 1):
                        new = float((left[i:h + 1, j:k] * np.outer(W[i:h + 1], D[j:k])).sum()); a = W[i:h + 1].sum(); b = D[j:k].sum()
                        s = new + (.12 * a * b if o else 0)  # a wing goes on as far as it can
                        if new > 2 and min(a, b) > 1.5 and (best is None or s > best[0]): best = (s, i, h + 1, j, k)
        if best is None: break
        _, i, h, j, k = best; o.append((X[i], X[h], Z[j], Z[k])); left[i:h, j:k] = False
    return o[:3] or [(x0, x1, z0, z1)]


def roof(p, h, b, rest, steep, miss=False):
    """Height of the eaves, rise and form of the roof over a box, out of the lidar cells p (frame of the front) with heights h. None: too few, or a tree. steep: the least such a roof rises a metre. miss: tells how far off it is as well."""
    x0, x1, z0, z1 = b; w = (p[:, 0] > x0 + .5) & (p[:, 0] < x1 - .5) & (p[:, 1] > z0 + .5) & (p[:, 1] < z1 - .5)
    for r in rest: w &= ~((p[:, 0] > r[0] - .3) & (p[:, 0] < r[1] + .3) & (p[:, 1] > r[2] - .3) & (p[:, 1] < r[3] + .3))
    q, v = p[w], h[w]
    if len(v) < 6: return None
    dx, dz = np.minimum(q[:, 0] - x0, x1 - q[:, 0]), np.minimum(q[:, 1] - z0, z1 - q[:, 1]); best = None
    for form, t in ((ALONG, dz), (ACROSS, dx), (HIP, np.minimum(dx, dz))):
        k = np.ones(len(v), bool); e = s = 0.
        for _ in range(4):
            if k.sum() < 5: break
            A = np.column_stack([np.ones(k.sum()), t[k]]); e, s = np.linalg.lstsq(A, v[k], rcond=None)[0]; r = abs(v - e - s * t); k = r <= max(.35, np.percentile(r, 80))
        r = float(np.mean(np.minimum(abs(v - e - s * t), 2)))
        if best is None or r < best[0]: best = (r, form, float(e), float(s))
    r, form, e, s = best
    if s < .16:
        if np.percentile(v, 90) - np.percentile(v, 15) < .45: form, e, s = FLAT, float(np.median(v)), 0.
        else:  # a roof in pieces: how high it is on the whole counts
            t = {ALONG: dz, ACROSS: dx, HIP: np.minimum(dx, dz)}[form]; s = .32; e = float(np.median(v) - s * np.median(t)); r = min(r, .7)
    if r > .75 or not 1.9 < e < 8.3 or s > 1.6: return None
    if form != FLAT:
        e -= .4 * s + .05  # the highest point of a cell is what counts there
        t = {ALONG: dz, ACROSS: dx, HIP: np.minimum(dx, dz)}[form]
        if s < steep:  # gables and dormers of every direction look like a gentle roof: its top tells more
            e, s = min(e, float(np.percentile(v, 90)) - steep * .88 * float(t.max())), steep
    return (form, e, s, r) if miss else (form, e, s)


def split(p, h, b):
    """Two boxes for one where a strip of it, at the front or at one side, is a storey lower: a garage, mostly."""
    x0, x1, z0, z1 = b; w = (p[:, 0] > x0 + .4) & (p[:, 0] < x1 - .4) & (p[:, 1] > z0 + .4) & (p[:, 1] < z1 - .4); q, v = p[w], h[w]; best = None
    if len(v) < 30: return [b]
    for d in np.arange(2.5, 7.6, .5):
        for cut, one, two in ((q[:, 1] - (z1 - d), (x0, x1, z0, z1 - d), (x0, x1, z1 - d, z1)), (q[:, 0] - (x1 - d), (x0, x1 - d, z0, z1), (x1 - d, x1, z0, z1)), (x0 + d - q[:, 0], (x0 + d, x1, z0, z1), (x0, x0 + d, z0, z1))):
            i, o = v[cut > .5], v[cut < -.5]
            if len(i) < 8 or len(o) < 18 or min(one[1] - one[0], one[3] - one[2]) < 5: continue
            a, c = np.median(o), np.median(i); g = a - c
            if g < 1.7 or not 2 < c < 5 or np.percentile(i, 80) > c + 1 or np.percentile(o, 20) < c + .7: continue
            if best is None or g + .12 * d > best[0]: best = (g + .12 * d, one, two)
    return list(best[1:]) if best else [b]


class Known:
    def __init__(k, name, xy, cfg):
        d = f"{ROOT}/citydata/{name}/"; k.cfg = cfg.get("houses", {}); k.names = [n for n in k.cfg.get("styles", {})]; k.off = k.cfg.get("lidar_off", [0, 0]); k.axes = np.array(k.cfg.get("lidar_axes", [[1, 0], [0, 1]]), float); k.no = {n: i + 1 for i, n in enumerate(k.names)}
        gone = [p for p in (*(f"open/{l}.json" for l in ("sewer", "heritage", "quarter", "drive")), "height/houses.npz") if not os.path.exists(d + p)]
        if k.names and gone: sys.exit(f"houses: {', '.join(gone)} missing in citydata/{name}. Without them every house would be a guess, nothing is written. First: uv run tools/city_open.py {name}, uv run tools/city_heights.py {name}")
        def opened(l): return json.load(open(d + f"open/{l}.json")) if k.names else []
        k.quarter = [(t.get("GIS_FeatureKey"), Polygon([xy(*p) for p in l]).buffer(0)) for t, l in opened("quarter") if len(l) > 3]; k.qt = STRtree([g for _, g in k.quarter])
        pipe = [(*np.mean([xy(*p) for p in l], axis=0), 1970 + t["ConstructionDate"] / 3.15576e10) for t, l in opened("sewer") if t.get("FlowType") == "SAN" and t.get("ConstructionDate") is not None]
        pipe = np.array([q for q in pipe if 1855 < q[2] < 2027]).reshape(-1, 3); k.pipe, k.pt = pipe[:, 2], cKDTree(pipe[:, :2]) if len(pipe) else None
        k.her = []
        for t, l in opened("heritage"):
            y = re.search(r"1[89]\d\d", t.get("YearBuilt") or ""); s = (t.get("ArchitecturalStyle") or "").strip()
            if len(l) > 3 and (y or s): k.her.append((Polygon([xy(*p) for p in l]).buffer(0), int(y[0]) if y else 0, s))
        k.ht = STRtree([g for g, _, _ in k.her]); dated = [(g.centroid.x, g.centroid.y, y) for g, y, _ in k.her if y]
        k.hy = np.array([q[2] for q in dated]); k.hyt = cKDTree([q[:2] for q in dated]) if dated else None
        seg = [(*xy(*a), *xy(*b)) for _, l in opened("drive") for a, b in zip(l, l[1:])]; k.seg = np.array(seg).reshape(-1, 4)
        k.st = cKDTree(np.vstack([k.seg[:, :2], k.seg[:, 2:]])) if len(seg) else None
        p = d + "height/houses.npz"; k.patch = None
        if os.path.exists(p):
            q = np.load(p); k.size, k.start, k.h = q["size"], q["from"], q["h"]; at = np.array([xy(*a) for a in q["at"]]); k.at = at; mid = at + k.size / 2 @ k.axes; k.patch = cKDTree(mid); k.old = len(at)
        k.estate = [(y, Polygon(p)) for _, y, p in cfg.get("fill", {}).get("estates", [])]; p = f"{ROOT}/tools/cities/{name}.fill.npz"
        if k.names and os.path.exists(p):  # of the houses city_fill.py found: these lie straight already
            q = np.load(p); mid = np.vstack([mid, q["at"] + q["size"] / 2]); k.at = np.vstack([k.at + k.off, q["at"]]); k.off = [0, 0]; k.start = np.r_[k.start, len(k.h) + np.r_[0, np.cumsum(q["size"].prod(axis=1))[:-1]]]; k.size = np.vstack([k.size, q["size"]]); k.h = np.concatenate([k.h, q["h"]]); k.patch = cKDTree(mid)
    ready = property(lambda k: bool(k.names))

    def year(k, x, z, era):
        """When it was built, and how that is known: 2 the register, 1 its street, 0 a guess."""
        p = Point(x, z)
        for y, g in k.estate:
            if g.contains(p): return y + int(abs(x * 7 + z * 13)) % 9 - 4, 1, ""  # they took some years
        for i in k.ht.query(p, predicate="within"):
            if k.her[i][1] or k.her[i][2]: return k.her[i][1] or {OLD: 1890}.get(era, 1880), 2, k.her[i][2]
        near = [i for r in (45, 80, 120) if k.pt for i in k.pt.query_ball_point((x, z), r)][:12]; y = float(np.percentile(k.pipe[near], 25)) if near else 0
        if era == OLD:
            if y and y < 1946: return y - 3, 1, ""  # laid soon after the first houses, or before
            if 1946 <= y < 1972 and len(near) > 3 and np.mean((k.pipe[near] > 1945) & (k.pipe[near] < 1972)) > .6 and not (k.hyt and len(k.hyt.query_ball_point((x, z), 120)) > 2): return y, 1, ""
            if k.hyt is not None:
                d, i = k.hyt.query((x, z), 5)
                if d[2] < 400: return float(np.median(k.hy[i])) + min(15, d[2] / 25), 0, ""
            return 1915, 0, ""
        lo, hi, usual = {SUBURB: (1966, 1999, 1978), NEW: (2000, 2026, 2006), POSTWAR: (1938, 1974, 1957)}[era]
        if not y: return usual, 0, ""
        if y > hi + 3:  # laid anew: what is a little further off says more
            far = k.pt.query_ball_point((x, z), 260); v = k.pipe[far]; v = v[v <= hi + 3]; y = float(np.median(v)) if len(v) > 4 else usual
        return min(max(y, lo), hi), 1, ""

    def cells(k, g, a, u, o, bx):
        """Heights in the frame of the front. The map lies some three metres beside the lidar, not everywhere the same: moved until most of what is high is inside."""
        c = g.centroid
        if k.patch is None: return None
        d, i = k.patch.query((c.x, c.y), distance_upper_bound=6)
        if not math.isfinite(d): return None
        w, n = k.size[i]; h = k.h[k.start[i]:k.start[i] + w * n].astype(float); C = np.column_stack([np.tile(np.arange(w) + .5, n), np.repeat(np.arange(n) + .5, w)])
        if i < k.old: C = C @ k.axes  # the lidar's columns and rows do not run east and south, and its metre is not quite one
        x, z = (C + k.at[i] - a).T; ok = h < 255
        p, h = np.column_stack([x * u[0] + z * u[1], x * o[0] + z * o[1]])[ok], h[ok] / 10; q = p[None] + TRY[:, None]; hi = h > 2.2; inn = np.zeros(q.shape[:2], bool)
        for b in bx: inn |= (q[..., 0] > b[0]) & (q[..., 0] < b[1]) & (q[..., 1] > b[2]) & (q[..., 1] < b[3])
        s = (inn & hi).sum(1) / np.maximum(1, inn.sum(1)) - (~inn & hi).sum(1) / np.maximum(1, (~inn).sum(1)) - .02 * np.hypot(*TRY.T)
        return p + TRY[s.argmax()], h

    def low_shop(k, g, main):
        """A low roof observed across the shop rules out guessed upper floors."""
        if k.patch is None: return None
        P = np.asarray(g.exterior.coords)[:-1]
        a, u, o, width = frame(P, main)
        if width < 1: return None
        outline = Polygon(np.column_stack(((P - a) @ u, (P - a) @ o)))
        x0, z0, x1, z1 = outline.bounds
        cells = k.cells(g, a, u, o, [(x0, x1, z0, z1)])
        if cells is None: return None
        p, h = cells
        inside = shapely.contains_xy(outline.buffer(-.8), *p.T)
        roof = h[inside]
        if len(roof) < max(20, .44 * g.area) or (roof > 2.2).mean() < .8: return None
        # A taller front can have a deep single storey addition behind it.
        front = h[inside & (p[:, 1] > -6) & (p[:, 0] > 0) & (p[:, 0] < width)]
        if len(front) >= 8 and np.median(front) >= 6: return None
        top = float(np.percentile(roof, 85))
        return max(4.1, top) if top < 5.9 else None

    def drive(k, a, u, o, x0, x1):
        """Edges of asphalt that run up to the house: pairs of them 2.2 to 7.4 m apart. (middle along the front, width) of the best, one in front of the house before one beside it."""
        if k.st is None: return None
        m = a + u * (x0 + x1) / 2 + o * 5; near = k.st.query_ball_point(m, (x1 - x0) / 2 + 11)
        if not near: return None
        s = k.seg[np.unique(np.array(near) % len(k.seg))]; p, q = s[:, :2] - a, s[:, 2:] - a; e = np.stack([np.column_stack([p @ u, p @ o]), np.column_stack([q @ u, q @ o])], 1); d = e[:, 1] - e[:, 0]
        L = np.hypot(*d.T); w = (L > 1.2) & (abs(d[:, 1]) > .82 * L); e = e[w]
        if not len(e): return None
        i = (e[:, 1, 1] < e[:, 0, 1]).astype(int); r = np.arange(len(e)); foot, far = e[r, i], e[r, 1 - i]; w = (foot[:, 1] < 6.5) & (far[:, 1] > 1); v = np.sort(foot[w, 0]); t = []
        for f in v:
            if not t or f - t[-1] > .6: t.append(float(f))
        o_ = []
        for f, g in zip(t, t[1:]):
            c, n = (f + g) / 2, g - f
            if not 1.9 < n < 9: continue
            on = x0 + .7 < c < x1 - .7
            if on and n > 7.6: continue
            if not on and n > 4.6: c = (f + 1.5) if c > (x0 + x1) / 2 else (g - 1.5); n = 2.8  # beside it, wide enough for two: the neighbour's as well, and this his half
            if x0 - 4 < c < x1 + 4: o_.append((not on, abs(n - 3.5) if on else -n, c, n))
        if not o_:  # one edge alone: the other is the wall of the house, or a fence nobody drew
            for f in t:
                for s_, e_ in ((1, x1), (-1, x0)):
                    n = (f - e_) * s_
                    if 1.6 < n < 4.6: o_.append((True, 0, (f + e_) / 2, min(n, 3)))
                    elif -.8 < n <= 1.6: o_.append((True, 1, f + s_ * 1.45, 2.7))
        return min(o_)[2:] if o_ else None

    def house(k, P, main, kind, era, seed, base=0):
        """The record of one house, and what the bake wants to know of it. None: it stays as it is."""
        g = Polygon(P)
        if not g.is_valid or g.area < 38 or main >= len(P): return None
        a, u, o, w = frame(P, main)
        if w < 2.4: return None
        if g.contains(Point(*(a + u * w / 2 + o * .3))): return None
        Q = np.column_stack([(np.array(P) - a) @ u, (np.array(P) - a) @ o]); x0, z0, x1, z1 = *Q.min(0), *Q.max(0); c = g.representative_point(); bx = boxes(Q)
        if bx is None: return None
        cell = k.cells(g, a, u, o, bx); year, sure, told = k.year(c.x, c.y, era); fit = []
        if cell and len(bx) < 3:
            parts = split(*cell, bx[0]); bx = parts + bx[1:]
            if len(parts) > 1 and len(bx) == 3 and (bx[2][1] - bx[2][0]) * (bx[2][3] - bx[2][2]) < 12: bx = bx[:2]
        steep = .72 if year < 1946 else .33 if year < 1990 else .5
        for i, b in enumerate(bx):
            rest = [r for j, r in enumerate(bx) if j != i and (j < i or min(r[1] - r[0], r[3] - r[2]) < min(b[1] - b[0], b[3] - b[2]))]
            two = [q for q in (roof(*cell, b, l, steep, True) for l in ([rest, []] if not i and rest else [rest])) if q] if cell else []  # a wing that runs in under the main roof must not take its cells away
            fit.append((two[0] if len(two) > 1 and two[0][3] < two[1][3] - .1 else two[-1])[:3] if two else None)
        row = x1 - x0 > 20 and z1 - z0 < 19 and x1 - x0 > 1.6 * (z1 - z0) and (kind != HOUSE or (fit[0][1] if fit[0] else 5) > 3.9 or x1 - x0 > 28)
        if kind != HOUSE:  # rows of town houses are mapped like blocks of flats
            if not (row and fit[0] and fit[0][0] != FLAT and 3.8 < fit[0][1] < 7.6 and g.area < 1500): return None
        elif g.area > 330 and not row and (not fit[0] or fit[0][0] == FLAT): return None
        rnd = ((seed * 7919 + 13) & 0xffff) / 65536; q = next((k.quarter[i][0] for i in k.qt.query(c, predicate="within")), "")
        measured = fit[0] is not None
        x, z, v = (*cell[0].T, cell[1]) if cell else (np.zeros(0),) * 3; b = bx[0]; v = v[(x > b[0] + .7) & (x < b[1] - .7) & (z > b[2] + .7) & (z < b[3] - .7)]; mid = float(np.median(v)) if len(v) > 9 else 0
        if not measured and 2.6 < mid < 9.5:  # of a roof in many pieces the middle height still tells the storeys
            two = mid > (5.4 if year < 1946 or year > 1995 else 5.1); fit[0] = (HIP if year > 1995 or rnd < .3 else ALONG if x1 - x0 > z1 - z0 else ACROSS, max(5.0, min(6.2, mid - 1.4)) if two else max(2.8, min(3.6, mid - 1.2)), .45 if 1945 < year < 1990 else .7); measured = True
        elif not measured:  # a tree over it, or new: as others of its age
            two = rnd < (.35 if g.area > 90 else .1 if year < 1965 else .8) if year < 1970 else rnd < (.55 if year < 1995 else .8)
            fit[0] = (ALONG if x1 - x0 > z1 - z0 else ACROSS if rnd < .5 else HIP, 5.3 if two else 2.9, .45 if year > 1945 and year < 1990 else .7)
        e0 = fit[0][1]; B = []
        for i, (b, f) in enumerate(zip(bx, fit)):
            bw, bd = b[1] - b[0], b[3] - b[2]
            if f is None or (i and f[0] == FLAT and bw * bd > 12): f = (ACROSS if b[3] > bx[0][3] + .4 or b[2] < bx[0][2] - .4 else ALONG, e0 if f is None else f[1] - .6, fit[0][2])
            form, e, s = f
            if not i and kind == HOUSE and g.area < 220 and e > 6.7: e = 6.4  # a third storey is a tree
            if not i: e0 = max(e if e0 > 6.7 else e0, 2.8)
            e = max(e, 2.5 if i else 2.8)
            if i and abs(e - e0) < .7: e = e0  # one line of eaves
            if i and form == HIP and min(bw, bd) < 5: form = ACROSS if b[3] > bx[0][3] + .4 or b[2] < bx[0][2] - .4 else ALONG
            half = {ALONG: bd / 2, ACROSS: bw / 2, HIP: min(bw, bd) / 2, FLAT: 0}[form]; B.append([*b, e, min(s * half, 6.5), form])
        eave = max(b[4] for b in B); area = g.area
        s = k.style(q, year, sure, told, eave, B[0][5], area, x1 - x0, z1 - z0, B[0][6], row, rnd, kind, k.far(c))
        if s not in k.no: return None
        st = k.cfg["styles"][s]; own = lambda n, v: next((t[n] for t in k.chain(s) if n in t), v)
        # walls that look at the street, nothing of the house before them
        W = []; own_ = Polygon(Q)
        for i in range(len(P)):
            r, l = Q[i], Q[(i + 1) % len(P)]
            if r[0] - l[0] < 1.2 or abs(r[1] - l[1]) > .35 * (r[0] - l[0]): continue
            if own_.intersects(LineString([((r[0] + l[0]) / 2, max(r[1], l[1]) + .3), ((r[0] + l[0]) / 2, z1 + 1)])): continue
            W.append((i, l[0], r[0], (l[1] + r[1]) / 2, math.dist(l, r)))
        if not W: return None
        dr = k.drive(a, u, o, x0, x1); gar = None; want = own("garage", 0); near = max(q[3] for q in W)
        if dr is None and want and not row and rnd * 7 % 1 < want:  # not on the map yet: before the wall that stands out
            f = max(W, key=lambda q: (q[3] > near - .5, q[3])) if len(W) > 1 else W[0]; n = 5.2 if (f[4] > 7 and own("cars", 1) > 1) else 3
            if f[4] > n + (.3 if len(W) > 1 else 1.9): dr = ((f[1] + f[2]) / 2 if len(W) > 1 and f[4] < 8 else f[1] + .5 + n / 2 if seed & 1 else f[2] - .5 - n / 2, n)
        if dr and not row and want and x0 + .7 < dr[0] < x1 - .7:
            f = [q for q in W if q[1] + .5 < dr[0] < q[2] - .5]
            if f:
                f = max(f, key=lambda q: q[3]); n = 4.9 if dr[1] > 4.3 else 2.6
                if n + .5 > f[4]: n = 2.6
                if n + .3 < f[4]: x = min(max(dr[0] - f[1] - n / 2, .25), f[4] - n - .25, 25); gar = (f[0], x, n)
                if gar and f[4] - n < 1.9 and len(W) < 2: gar = None  # no room left for a door
        dx, dz, half = 0, 0, 0
        if dr:
            front = max([q[3] for q in W if q[1] - .9 < dr[0] < q[2] + .9], default=None); half = min(dr[1] / 2, 3); dx = dr[0]; dz = front if front is not None else min(-3, z1 - 6)
            if gar:
                # Another wall can stand several metres ahead of a recessed garage.
                left, along, _, _ = frame(Q, gar[0])
                dx, dz = left + along * (round(gar[1] * 10) * .1 + gar[2] / 2)
                half = min(max(half, gar[2] / 2 + .05), gar[2] / 2 + .4)
        def room(f, clear):  # where along a wall a door may be: beside the garage, and with clear beside the drive
            o = [(.8, f[4] - .8)]; no = [(gar[1] - .95, gar[1] + gar[2] + .95)] if gar and gar[0] == f[0] else []
            if clear and dr and dx + half > f[1] and dx - half < f[2]: no.append((dx - f[1] - half - clear, dx - f[1] + half + clear))
            for a_, b_ in no: o = [q for lo, hi in o for q in ((lo, min(hi, a_)), (max(lo, b_), hi)) if q[1] >= q[0]]
            return max(o, key=lambda q: q[1] - q[0], default=None)
        door = None
        def shut(x, z):  # the wall of a neighbour right before it
            l = LineString([a + u * x + o * (z + .3), a + u * x + o * (z + 1.2)]); return any(not k.walls[i].contains(c) for i in k.wt.query(l, predicate="intersects"))
        blind = None  # a door with a neighbour before it, if there is no other
        for clear in (.6, .15, 0):
            for f in sorted(W, key=lambda q: -((lambda r: r[1] - r[0] if r else -9)(room(q, clear)) + .15 * (q[3] - near))):
                r = room(f, clear)
                if not r: continue
                t = own("door", .5); t = [.12, .88][seed >> 3 & 1] if t == "side" else .5
                if gar and gar[0] == f[0]: t = .15 if gar[1] < r[0] else .85
                for t in (t, .1, .9, .5):
                    door = (f[0], r[0] + (r[1] - r[0]) * t, f[1])
                    if not shut(door[1] + f[1], f[3]): break
                    blind, door = blind or door, None
                if door: break
            if door: break
        door = door or blind
        if not door: return None
        if dr and not gar and abs(door[2] + door[1] - dx) < half + .15:  # the wall is too short for both: a narrow strip past the door
            s_ = 1 if dx >= door[2] + door[1] else -1; half = min(half, 1.3); dx = door[2] + door[1] + s_ * (half + .75)
        rec = [k.no[s], int(min(max(year, 1801), 2055)) - 1800, 255 if not gar else gar[0], 0 if not gar else round(gar[1] * 10), 0 if not gar else round(gar[2] * 10), door[0], min(255, round(door[1] * 10))]
        d = lambda v, m=32000: int(max(-m, min(m, round(v * 10))))
        out = struct.pack("<BBBBBBBhhBB", *rec, d(dx), d(dz), d(half, 255), len(B)) + b"".join(struct.pack("<hhhhBBB", d(b[0]), d(b[1]), d(b[2]), d(b[3]), d(b[4], 255), d(b[5], 255), b[6]) for b in B)
        # In a stepped row every front wall gets doors, two by two as in townStyled.
        unit, sill, doors = own("unit", 0), own("base", .45), []
        for e in range(len(P)) if unit else [door[0]]:
            start, along, out_, length = frame(P, e)
            if e != door[0] and (length <= 4.4 or out_ @ o <= .75 or (start + along * length / 2 - a) @ o <= (B[0][2] + B[0][3]) / 2 - 1): continue
            n = max(1, int(length / unit + .5)) if unit and length > 4.4 else 0
            at = [(i + (.8 if i & 1 else .2)) * length / n for i in range(n)] if n else [rec[6] / 10]
            doors.extend((*map(float, start + along * x), sill) for x in at)
        return out, dict(style=s, year=year, sure=sure, quarter=q, eave=eave, doors=doors, drive=(dx, dz, half) if dr else None, garage=gar, lidar=measured, form=B[0][6], parts=len(B), drawn=k.st is not None and k.st.query((c.x, c.y))[0] < 150)

    def chain(k, s):
        while s: t = k.cfg["styles"][s]; yield t; s = t.get("like")

    def far(k, c): return not any(g.contains(c) for _, g in k.estate) and k.pt is not None and k.pt.query((c.x, c.y))[0] > 350  # no sewer: country

    def style(k, q, year, sure, told, e, rise, area, w, d, form, row, r, kind, country):
        """The kind of house. Rules in words stand beside the styles in the city's file."""
        poor = q in k.cfg.get("small", []); t = told.lower(); y = year
        if row and (y > 1955 or kind != HOUSE): s = "row" if y < 1990 else "row_new"
        elif country and y < 1946 or "farmhouse" in t: s = "farm"
        elif country: s = "bungalow" if e < 4.2 else "seventies"
        elif y < 1946:
            if "ontario cottage" in t or "queen anne cottage" in t or "regency" in t: s = "cottage"
            elif "tudor" in t or "english" in t or "colonial" in t or "georgian revival" in t: s = "revival"
            elif "four square" in t or "edwardian" in t or "craft" in t or "prairie" in t: s = "edwardian"
            elif "italianate" in t or "queen anne" in t or "victorian" in t or "gothic" in t or "second empire" in t: s = "victorian" if e > 4 else "cottage"
            elif e < 4: s = "cottage" if form == HIP and y < 1925 else "worker" if y < 1930 else "storey_half"
            elif y < 1906: s = "victorian" if not (poor and area < 105) else "worker"
            elif y < 1929: s = "edwardian"
            else: s = "revival" if not poor else "edwardian"
        elif y < 1955 and e < 4.6 and area < 125: s = "wartime"
        elif y < 1958 and e >= 4.6: s = "storey_half" if poor or area < 120 else "revival"
        elif y < 1970: s = ("ranch" if w > 14.5 or area > 165 else "bungalow") if e < 3.7 else "split" if e < 4.9 else "seventies"
        elif y < 1981: s = ("ranch" if w > 15 else "split" if r < .45 or e > 3.4 else "bungalow") if e < 4.7 else "seventies" if w > 10.8 or area > 125 else "semi"
        elif y < 1996: s = "eighties" if e > 3.9 or w < 14 else "ranch"
        elif y < 2012: s = "starter" if w < 10.6 and area < 160 else "manor"
        else: s = "modern" if w < 13.5 or r < .5 else "manor_new"
        return k.cfg.get("areas", {}).get(q, {}).get(s, s)


def told(cfg):
    """The styles as text for the pack, in the order of their numbers; "like" is resolved here."""
    S = cfg.get("houses", {}).get("styles", {}); o = []
    for n in S:
        t, s = {}, n
        while s: t = {**S[s], **t}; s = S[s].get("like")
        o.append(("house", f"{n}|" + ";".join(f"{a}={b}" for a, b in t.items() if a not in ("like", "note", "garage", "cars"))))
    return o


def work(l): return [ME.house(*q) for q in l]


def plan(known, houses, walls, cores=8):  # houses: (outline, front wall, kind, era, seed); walls: outlines of all that stands on the ground
    global ME
    ME = known; n = 1500; known.walls = walls; known.wt = STRtree(walls)
    with Pool(cores) as pool: return [r for l in pool.imap(work, [houses[i:i + n] for i in range(0, len(houses), n)]) for r in l]


def moved(rec, x, z, half):
    """The record with its drive somewhere else, where the baker could lay one."""
    d = lambda v: int(round(v * 10)); return rec[:7] + struct.pack("<hhB", d(x), d(z), d(half)) + rec[12:]


def bare(rec):
    """The record without garage and drive: no way leads to that door, so there is a window."""
    return rec[:2] + bytes([255, 0, 0]) + rec[5:7] + struct.pack("<hhB", 0, 0, 0) + rec[12:]


def drives(u, e, n):
    """The drives the baker has laid, out of a block that is there already: by house, those without a garage."""
    o = {}
    if u[e:e + 4] != MAGIC: return o
    e += 4
    for i in range(n):
        if not u[e]: e += 1; continue
        if u[e + 2] == 255: o[i] = u[e + 7:e + 12]
        e += 13 + 11 * u[e + 12]
    return o


def block(recs): return MAGIC + b"".join(r if r else b"\0" for r in recs)


def tally(info):
    print("  houses with a style:", len(info), "year from the register", sum(i["sure"] == 2 for i in info), "from the street", sum(i["sure"] == 1 for i in info), "guessed", sum(i["sure"] == 0 for i in info), "; height measured", sum(i["lidar"] for i in info), "; garage", sum(bool(i["garage"]) for i in info), "drive", sum(bool(i["drive"]) for i in info))
    print("  ", dict(Counter(i["style"] for i in info).most_common()))


def within(u):
    """The houses of an unpacked tile as (outline in 1/64 m of the tile, front wall, kind, era, seed, foot, look; None with a name or a shop), and where a block of ours begins."""
    import city_signs as signs
    q = signs.shapes(u)
    c = struct.unpack_from("<H", u, q)[0]; q += 2; o = []
    for _ in range(c):
        k, fl, H, y0, base, lk, seed, front, main, nm, n = struct.unpack_from("<BBHHhHHIBHB", u, q); q += 20; P = struct.unpack_from(f"<{2 * n}h", u, q); q += 4 * n; m = u[q]; q += 1
        for _ in range(m): q += 1 + u[q]
        o.append((list(zip(P[::2], P[1::2])), main, k & 63, k >> 6, seed, y0, lk if not nm else None))
    for m in range(struct.unpack_from("<H", u, q)[0]): n = struct.unpack_from("<H", u, q + 2 + 8 * m)[0]; o[n] = (*o[n][:6], None)  # has a shop: that one shows
    _, e = signs.fixed(u); e += 2 + 8 * struct.unpack_from("<H", u, e)[0]; n = struct.unpack_from("<H", u, e)[0]; e += 2
    for _ in range(n): e += 2 + 4 * u[e + 1]
    return o, e


def plain(look): return not re.search(r"^(home|facade|type|own|open|cyl)=", look, re.M)


def put(name, only_count=False):
    sys.path.insert(0, ROOT + "/tools"); import city_hours as hours, city_signs as signs
    cfg = json.load(open(f"{ROOT}/tools/cities/{name}.json")); c = signs.Pack(name); k = Known(name, c.xy, cfg)
    if not k.ready: return print("  no house styles for", name)
    T = signs.T; todo, at, tiles, walls = [], [], {}, []
    for i, j, u in c.tiles():
        H, e = within(u); tiles[i, j] = (len(H), e, drives(u, e, len(H))); X, Z = c.x0 + i * T, c.z0 + j * T
        for n, (P, main, kind, era, seed, y0, lk) in enumerate(H):
            if y0 <= 0: walls.append(Polygon([(X + x / 64, Z + z / 64) for x, z in P]).buffer(0))
            if y0 > 0 or kind not in (HOUSE, FLATS) or lk is None or not plain(c.looks[lk]): continue
            todo.append(([(X + x / 64, Z + z / 64) for x, z in P], main, kind, era, seed)); at.append((i, j, n))
    out = plan(k, todo, walls); by = {}; info = []
    for q, r in zip(at, out):
        if r: by[q] = r[0]; info.append(r[1])
    print(" ", len(todo), "houses"); tally(info)
    if only_count: return info, todo, out
    new = {}
    for (i, j), (n, e, laid) in tiles.items():
        for m, d in laid.items():
            r = by.get((i, j, m))
            if r: by[i, j, m] = r[:7] + d + r[12:] if r[2] == 255 else r if d[4] else bare(r)  # no garage where the bake could lay no drive
        if n: u = c.tile(i, j); new[i, j] = u[:e] + block([by.get((i, j, m)) for m in range(n)]) + hours.tail(u, e)
    p = f"{ROOT}/cities/{name}.city"; c.retell("house", told(cfg)); c.save(new, p)  # tiles name a style by its number: list and tiles go together
    print(p, os.path.getsize(p) // 1000, "kB")


if __name__ == "__main__": put(sys.argv[1], "--count" in sys.argv)
