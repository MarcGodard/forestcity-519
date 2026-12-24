"""Known shop fronts ("fronts" in cities/<name>.json, keys in src/kit_fronts.inc) get a house of their own: it is cut out of the mapped block as wide and as high as the front says, the rest stays as it was."""
import math
from collections import Counter

import numpy as np
from shapely.geometry import LineString, Point, Polygon
from shapely.geometry.polygon import orient
from shapely.ops import unary_union

HOUSE, SHED, ROW = 0, 1, 2  # as in city_bake.py, set by it


def rows(f): r = f.get("rows", "x,x"); return 0 if r == "0" else len(r.split(","))
def height(f): return float(f.get("h", f.get("G", 4.1) + .5 + rows(f) * f.get("row", 3.4)))
def parts(g): return [p for p in getattr(g, "geoms", [g]) if p.geom_type == "Polygon" and p.area > .01]


def spans(L, want):
    """Where fronts stand on a wall L long. want: (middle, width) in order. Gaps too narrow for a shop go to the front beside them."""
    k = min(1, L / sum(w for _, w in want)); W = [w * k for _, w in want]; A = []; at = 0.0
    for (m, _), w in zip(want, W): A.append(max(at, m - w / 2)); at = A[-1] + w
    end = L
    for i in range(len(W) - 1, -1, -1): A[i] = min(A[i], end - W[i]); end = A[i]
    S = [[a, a + w] for a, w in zip(A, W)]
    for i, s in enumerate(S):
        if i == 0 and s[0] < 3.6: s[0] = 0.0
        if i and s[0] - S[i - 1][1] < 3.6: m = (s[0] + S[i - 1][1]) / 2; s[0] = S[i - 1][1] = m
    if L - S[-1][1] < 3.6: S[-1][1] = L
    return S


def solid(g):
    """Without the hair a cut leaves along a wall: that would be a second front over the first."""
    return [p for q in parts(g) for p in parts(q.buffer(-.5, join_style=2, mitre_limit=9).buffer(.5, join_style=2, mitre_limit=9)) if p.area > 1]


def clean(p):
    p = orient(p, 1); C = list(p.exterior.coords)[:-1]; o = []
    for q in C:
        if not o or math.dist(o[-1], q) > .06: o.append(q)
    if len(o) > 1 and math.dist(o[0], o[-1]) <= .06: o.pop()
    return Polygon(o) if len(o) > 2 else p


def cut(B, seats, fronts, cuttable):
    """B: buildings as city_bake.py has them, more are added. seats: as shops.seat() gives them. Returns the new seats."""
    out, lost, made = {}, Counter(), 0
    for i, v in seats.items():
        b = B[i]; known = [q for q in v if q[3] in fronts]
        if not known or b[1] & 63 not in cuttable or "facade" in b[11] or "type=" in b[11]: out[i] = v; continue
        s = b[0]; P = list(s.exterior.coords); n = len(P) - 1; pieces = []; rest = [s]
        whole = b[1] & 63 in (HOUSE, SHED) and s.area < 260 and len(v) == 1
        for e in sorted({q[0] for q in known}):
            a, c = np.array(P[e]), np.array(P[e + 1]); L = math.dist(a, c); d = (c - a) / L; inn = np.array([-d[1], d[0]])
            Q = sorted((q for q in known if q[0] == e), key=lambda q: q[1]); deep = max(float((np.array(p) - a) @ inn) for p in P)
            back = any(q[0] != e for q in v)
            D = deep + 1 if deep < 26 or (deep < 45 and not back) else 18
            want = [(q[1] * L, float(fronts[q[3]].get("w", 8))) for q in Q]; others = [q[1] for q in v if q[0] == e and q not in Q]
            if len(Q) == 1 and others and L - want[0][1] < (need := 4.5 * min(2, len(others))) and L - need >= .75 * want[0][1]:  # a little narrower, so that the neighbours keep theirs
                w = L - need; want = [(w / 2 if sum(others) / len(others) > Q[0][1] else L - w / 2, w)]
            for q, (t0, t1) in zip(Q, spans(L, want)):
                if whole: t0, t1 = -99, 999
                x0, x1 = (t0 if t0 > .01 else -99), (t1 if t1 < L - .01 else L + 99)
                if t0 <= .01: x0 = min(0, *(float((np.array(p) - a) @ d) for p in P)) - 1 if D > deep else -.01  # to the end of the row: what bulges out behind it comes along
                if t1 >= L - .01: x1 = max(L, *(float((np.array(p) - a) @ d) for p in P)) + 1 if D > deep else L + .01
                if x1 - x0 > (t1 - t0) + 12 and not whole: x0, x1 = max(x0, t0 - 6), min(x1, t1 + 6)
                box = Polygon([a + d * x0 - inn, a + d * x1 - inn, a + d * x1 + inn * D, a + d * x0 + inn * D])
                m = Point(*(a + d * (max(t0, 0) + min(t1, L)) / 2 + inn * .3))
                g = [p for r in rest for p in parts(r.intersection(box)) if p.distance(m) < .5]
                if not g: lost["front without a wall"] += 1; continue
                g = max(g, key=lambda p: p.area); left = []
                for r in rest:
                    for p in parts(r.difference(g).difference(unary_union(solid(r.difference(g))).buffer(.01))):  # strips too thin to be a house go to the front
                        u = unary_union([g, p.buffer(.02)]) if p.area > .2 else g
                        if u.geom_type == "Polygon": g = Polygon(u.exterior)
                    for p in solid(r.difference(g)):
                        if p.area < 14 or p.buffer(-.8).is_empty:
                            u = unary_union([g, p.buffer(.002)])
                            if u.geom_type == "Polygon": g = Polygon(u.exterior); continue
                        left.append(p)
                rest = left; g = max(parts(g.buffer(-.15, join_style=2, mitre_limit=9).buffer(.15, join_style=2, mitre_limit=9)), key=lambda p: p.area); pieces.append((q, clean(g), a + d * (max(t0, 0) + min(t1, L)) / 2))
        if not pieces: out[i] = v; continue
        edge = [LineString((P[j], P[j + 1])) for j in range(n)]
        def of(p):  # of each side: the old wall it lies on, or -1 for a cut
            C = list(p.exterior.coords); o = []
            for x, y in zip(C, C[1:]):
                m = Point((x[0] + y[0]) / 2, (x[1] + y[1]) / 2); j = min(range(n), key=lambda j: edge[j].distance(m)); o.append(j if edge[j].distance(m) < .12 else -1)
            return o
        def tuple_(p, k, H, fl, main, lk, no):
            o = of(p); f = sum(1 << j for j, w in enumerate(o[:32]) if 0 <= w < 32 and b[5] >> w & 1); bl = [str(j) for j, w in enumerate(o) if w < 0]
            if main < 0: main = next((j for j, w in enumerate(o) if w == b[6]), next((j for j in range(len(o)) if j < 32 and f >> j & 1), 0))
            if main < 32: f |= 1 << main if main >= 0 and o[main] >= 0 else 0
            return (p, k | b[1] & ~63, H, fl, (b[4] + no * 7919) & 65535, f, main, b[7] if no == 0 else "", b[8], b[9], b[10], lk + (f"blind={','.join(bl)}\n" if bl else ""))
        new = []
        for q, p, m in pieces:
            f = fronts[q[3]]; C = list(p.exterior.coords); w = min(range(len(C) - 1), key=lambda j: (LineString((C[j], C[j + 1])).distance(Point(m)), -math.dist(C[j], C[j + 1])))
            L = math.dist(C[w], C[w + 1]); u = float((m - np.array(C[w])) @ (np.array(C[w + 1]) - np.array(C[w]))) / (L * L)
            new.append((tuple_(p, ROW, height(f), rows(f) + 1, w, "own=1\n", len(new) + 1), [(w, u, *q[2:])])); made += 1
        other = [q for q in v if q not in [z[0] for z in pieces]]; left = [clean(p) for p in rest]; assert not any(p.interiors for p in rest), known; sit = [[] for _ in left]
        for q in other:
            a, c = np.array(P[q[0]]), np.array(P[q[0] + 1]); x = a + (c - a) * q[1]; best = None
            for r, p in enumerate(left):
                C = np.array(p.exterior.coords)
                for j, w in enumerate(of(p)):
                    L = math.dist(C[j], C[j + 1])
                    if w < 0 or L < 3.4 or sum(z[0] == j for z in sit[r]) >= max(1, int(L / 3.5)): continue
                    dd = (C[j + 1] - C[j]) / L; t = min(L, max(0, float((x - C[j]) @ dd))); far = math.dist(C[j] + dd * t, x) + (0 if w == q[0] else 12)
                    if far < 24 and (best is None or far < best[0]): best = (far, r, j, t / L)
            if best is None: lost["no wall left beside a known front"] += 1; print("   ", q[3], "makes room for", known[0][3]); continue
            sit[best[1]].append((best[2], best[3], *q[2:]))
        k0 = b[1] & 63
        for r, p in enumerate(left):
            k = ROW if k0 in (HOUSE, SHED) else k0
            new.append((tuple_(p, k, b[2] if k == k0 else max(b[2], 4.6), max(1, b[3]), -1, b[11], 0 if r == 0 else 20 + r), sit[r]))
        B[i] = new[0][0]; out[i] = new[0][1]
        for t, z in new[1:]:
            if z: out[len(B)] = z
            B.append(t)
    return out, made, lost
