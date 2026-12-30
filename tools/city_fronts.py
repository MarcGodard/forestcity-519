"""Known shop fronts ("fronts" in cities/<name>.json, keys in src/kit_fronts.inc) get a house of their own: it is cut out of the mapped block as wide and as high as the front says, the rest stays as it was."""
import math
from collections import Counter

import numpy as np
from scipy.optimize import linear_sum_assignment
from shapely import STRtree
from shapely.geometry import LineString, Point, Polygon
from shapely.geometry.polygon import orient
from shapely.ops import unary_union

HOUSE, SHED, ROW = 0, 1, 2  # as in city_bake.py, set by it


def rows(f): r = f.get("rows", "x,x"); return 0 if r == "0" else len(r.split(","))
def height(f): return float(f.get("h", f.get("G", 4.1) + .5 + rows(f) * f.get("row", 3.4)))
def parts(g): return [p for p in getattr(g, "geoms", [g]) if p.geom_type == "Polygon" and p.area > .01]


SLOT = 3.2  # the narrowest shop


def open_side(B, tree, i, a, c):
    """Can people get to that wall? Nothing stands against it."""
    m = (a + c) / 2; d = (c - a) / math.dist(a, c); p = Point(m[0] + d[1] * 2.5, m[1] - d[0] * 2.5)
    return not any(j != i and B[j][10] <= 0 and B[j][0].distance(p) < 1 for j in tree.query(p.buffer(1.5)) if j < len(B))


def spans(L, want):
    """Where fronts stand on a wall L long. want: (middle, width) in order. Gaps too narrow for a shop go to the front beside them."""
    k = min(1, L / sum(w for _, w in want)); W = [w * k for _, w in want]; before = np.cumsum([0, *W[:-1]]); run = []
    for (m, _), w, o in zip(want, W, before):  # as near to their places as they fit side by side: a crowd spreads to both sides
        run.append([m - w / 2 - o, 1])
        while len(run) > 1 and run[-2][0] >= run[-1][0]: (y, n), (z, l) = run[-1], run[-2]; run[-2:] = [[(y * n + z * l) / (n + l), n + l]]
    A = [min(max(y, 0), L - sum(W)) + o for y, o in zip([y for y, n in run for _ in range(n)], before)]
    S = [[a, a + w] for a, w in zip(A, W)]
    for i, s in enumerate(S):
        if i == 0 and s[0] < SLOT: s[0] = 0.0
        if i and s[0] - S[i - 1][1] < SLOT: m = (s[0] + S[i - 1][1]) / 2; s[0] = S[i - 1][1] = m
    if L - S[-1][1] < SLOT: S[-1][1] = L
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


def entry_wall(P, door):
    return min((j for j in range(min(32, len(P) - 1)) if math.dist(P[j], P[j + 1]) > 2.6),
               key=lambda j: LineString(P[j:j + 2]).distance(door), default=None)


def chamfer(coords, wall, distance):
    """Cut back the right corner seen from the street. Keep the first
    vertex on the approach wall, then the new door, then the return."""
    a, b, c = coords[wall - 1], coords[wall], coords[(wall + 1) % len(coords)]
    def end(p):
        k = distance / math.dist(b, p)
        return tuple(x + (y - x) * k for x, y in zip(b, p))
    if min(math.dist(a, b), math.dist(b, c)) < distance + 2.7: return coords
    p, q = end(a), end(c)
    if math.dist(p, q) < 2.7: return coords
    return coords[:wall] + [p, q] + coords[wall + 1:]


def cut(B, seats, fronts, cuttable):
    """B: buildings as city_bake.py has them, more are added. seats: as shops.seat() gives them. Returns the new seats."""
    out, lost, made = {}, Counter(), 0; tree = STRtree([b[0] for b in B])
    for i, v in seats.items():
        b = B[i]; known = [q for q in v if q[3] in fronts]
        if not known or b[1] & 63 not in cuttable or "facade" in b[11] or "type=" in b[11]: out[i] = v; continue
        s = b[0]; P = list(s.exterior.coords); n = len(P) - 1; pieces = []; rest = [s]
        # A shop mapped inside a block can wind up on the wrong street.
        # Project the described entrance onto the wall before dividing it up.
        for shop in known:
            f = fronts[shop[3]]
            if "entry" not in f: continue
            door = Point(f["entry"])
            e = entry_wall(P, door)
            if e is None: continue
            if len(v) == 1:  # sole tenant, even on a chamfer too short for a shop bay
                B[i] = (s, ROW | b[1] & ~63, height(f), rows(f) + 1, b[4], b[5] | 1 << e, e, *b[7:11], "own=1\n" + b[11])
                out[i] = [(e, .5, *shop[2:])]; made += 1; break
            u = LineString(P[e:e + 2]).project(door, normalized=True)
            v = [(e, u, *q[2:]) if q == shop else q for q in v]
        if i in out: continue
        known = [q for q in v if q[3] in fronts]
        whole = b[1] & 63 in (HOUSE, SHED) and s.area < 260 and len(v) == 1
        for e in sorted({q[0] for q in known}):
            a, c = np.array(P[e]), np.array(P[e + 1]); L = math.dist(a, c); d = (c - a) / L; inn = np.array([-d[1], d[0]])
            Q = sorted((q for q in known if q[0] == e), key=lambda q: q[1]); deep = max(float((np.array(p) - a) @ inn) for p in P)
            back = any(q[0] != e for q in v)
            depth = deep + 1 if deep < 26 or (deep < 45 and not back) else 18
            want = [(q[1] * L, float(fronts[q[3]].get("w", 8))) for q in Q]
            for q, (t0, t1) in zip(Q, spans(L, want)):
                D = fronts[q[3]].get("depth", depth)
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
        other = [q for q in v if q not in [z[0] for z in pieces]]; left = [clean(p) for p in rest]; assert not any(p.interiors for p in rest), known
        seat = [[] for _ in range(len(new) + len(left))]; slots = []; used = {q[0] for q in v}
        for r, p in enumerate([t[0] for t, _ in new] + left):  # every bay left: beside the fronts, on other sides of the house, at worst under a front
            C = np.array(p.exterior.coords)
            for j, w in enumerate(of(p)):
                L = math.dist(C[j], C[j + 1]); mine = r < len(new) and j == new[r][1][0][0]
                if w < 0 or L < SLOT or not (w in used or b[5] >> min(w, 31) & 1) and not open_side(B, tree, i, C[j], C[j + 1]): continue
                N = int((L - max(4.2, .55 * L)) / 3.4) if mine else int(L / SLOT)
                d = (C[j + 1] - C[j]) / L
                for k in range(N): slots.append((r, j, w, C[j], d, L, C[j] + d * L * (k + .5) / N, ((40 if L > 9.5 else 75) if r < len(new) and mine else 25 if r < len(new) else 0) + (0 if w in used or b[5] >> min(w, 31) & 1 else 30)))
        if other:
            X = []
            for q in other:
                a, c = np.array(P[q[0]]), np.array(P[q[0] + 1]); L = math.dist(a, c); d = (c - a) / L; t = float((np.array(q[5:7]) - a) @ d) if len(q) > 6 else q[1] * L; X.append((a + d * min(L + 3, max(-3, t)), d))
            cost = np.array([[math.dist(x, s[6]) + s[7] + (0 if float(d @ s[4]) > .8 else 18) for s in slots] for x, d in X]).reshape(len(other), len(slots)); cost = np.where(cost > 110, 1e6, cost)
            hit = dict(zip(*map(list, linear_sum_assignment(cost)))) if len(slots) else {}
            for m, q in enumerate(other):
                if m not in hit or cost[m, hit[m]] > 1e5: lost["no room"] += 1; print("    no room:", q[3], "in the house of", ", ".join(z[3] for z in known), f"({len(other)} others, {len(slots)} free bays)"); continue
                s_ = slots[hit[m]]; L = s_[5]; t = min(L - .1, max(.1, float((X[m][0] - s_[3]) @ s_[4]))) if s_[2] == q[0] else float((s_[6] - s_[3]) @ s_[4])
                seat[s_[0]].append((s_[1], t / L, *q[2:]))
            for r in range(len(new)):  # guests beside a front stand to the right or left of it as they do on the map
                if seat[r]: w, u, *z = new[r][1][0]; new[r] = (new[r][0], [(w, .5, *z), *seat[r]])
        sit = seat[len(new):]
        k0 = b[1] & 63
        for r, p in enumerate(left):
            k = ROW if k0 in (HOUSE, SHED) else k0
            new.append((tuple_(p, k, b[2] if k == k0 else max(b[2], 4.6), max(1, b[3]), -1, b[11], 0 if r == 0 else 20 + r), sit[r]))
        # After the other tenants have their places, a sole corner shop
        # can put its entrance on a chamfer, e.g. Richmond and Albert.
        for r, (unit, tenants) in enumerate(new):
            if len(tenants) != 1: continue
            e, _, _, name, *_ = tenants[0]
            dist = fronts.get(name, {}).get("chamfer")
            if not dist: continue
            old = list(unit[0].exterior.coords)[:-1]
            pts = chamfer(old, e, dist)
            if len(pts) == len(old) or len(pts) > 32: continue
            p = Polygon(pts)
            if not p.is_valid or not p.within(unit[0].buffer(.001)): continue
            # Preserve the two street faces and mark only party walls blind.
            faces = {(e - 1) % len(pts), e, e + 1}
            mask = sum(1 << j for j in faces)
            blind = ",".join(str(j) for j in range(len(pts)) if j not in faces)
            new[r] = ((p, *unit[1:5], mask, e, *unit[7:11], f"own=1\nblind={blind}\n"), [(e, .5, *tenants[0][2:])])
        B[i] = new[0][0]; out[i] = new[0][1]
        for t, z in new[1:]:
            if z: out[len(B)] = z
            B.append(t)
    # A corner unit can be measured along the street but entered from the lot.
    for i, v in out.items():
        if len(v) != 1: continue
        entry = fronts.get(v[0][3], {}).get("sideentry")
        if entry is None: continue
        b = B[i]
        P = list(b[0].exterior.coords)
        door = Point(entry)
        e = entry_wall(P, door)
        if e is None or LineString(P[e:e + 2]).distance(door) > 2: continue
        B[i] = (*b[:5], b[5] | 1 << e, e, *b[7:])
        out[i] = [(e, .5, *v[0][2:])]
    return out, made, lost
