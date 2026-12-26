"""Roads as the city has surveyed them: widths, lanes and medians out of the outline of the asphalt. Used by city_bake.py.

OpenStreetMap knows where a road runs and often how many lanes it has; the city's own map ("road" in tools/city_open.py) has every kerb, with islands as holes.
survey() measures across each road, moves it into the middle of its asphalt and gives it hw (half width), f, b (lanes) and mid (metres kept free between the two
directions, below 0 when a kerb stands there). islands() then keeps those islands no lane runs over.
"""
import math
from collections import Counter, defaultdict, namedtuple

import numpy as np
import city_bikes as bikes
import shapely
from shapely import STRtree
from shapely.geometry import LineString, Point, Polygon
from shapely.ops import unary_union

LANE = 3.4
SMALL = 6000  # m2: a hole larger than that is a block of houses


def asphalt(rings):
    """Rings of an ArcGIS layer, outer ones counter-clockwise on this map: whole areas, and the islands in them."""
    P = [Polygon(r) for r in rings if len(r) > 3]
    outer = [p if p.is_valid else p.buffer(0) for p in P if p.exterior.is_ccw]; holes = [p if p.is_valid else p.buffer(0) for p in P if not p.exterior.is_ccw]
    if not outer: return [], []
    t = STRtree(outer); of = defaultdict(list)
    for h in holes:
        k = [i for i in t.query(h.representative_point(), predicate="within") if outer[i].area > .9 * h.area]  # not a street inside the block
        if k: of[min(k, key=lambda i: outer[i].area)].append(h)
    whole = [shapely.make_valid(o.difference(unary_union(of[i])) if i in of else o) for i, o in enumerate(outer)]
    return whole, [h for h in holes if h.area < SMALL]


def pieces(l, size=768):
    """Cut into squares: one area can be all the streets of a quarter, and every tile would search the whole of it."""
    o = []
    for g in l:
        if g.is_empty: continue
        x0, z0, x1, z1 = g.bounds
        if max(x1 - x0, z1 - z0) < size: o.append(g); continue
        for i in range(math.floor(x0 / size), math.floor(x1 / size) + 1):
            col = shapely.clip_by_rect(g, i * size, z0 - 1, (i + 1) * size, z1 + 1)
            if col.is_empty: continue
            for j in range(math.floor(z0 / size), math.floor(z1 / size) + 1):
                q = shapely.clip_by_rect(col, i * size - 1, j * size, (i + 1) * size + 1, (j + 1) * size)
                if not q.is_empty: o.append(q)
    return o


def surface(whole, small):
    # Fill the narrow holes where no island stays.
    return pieces([g.simplify(.08) for g in whole]) + [h for h in small if width(h) < 9]


def width(p): return 2 * p.area / p.length


def across(roads, whole, far=24, step=6):
    """For every road a list of (s, left, right, gaps) of the asphalt it lies on, right of its heading positive."""
    E = []
    for g in whole:
        for q in getattr(g, "geoms", [g]):
            if q.geom_type != "Polygon": continue
            for r in (q.exterior, *q.interiors): a = np.array(r.coords)[:, :2]; E.append(np.concatenate([a[:-1], a[1:]], 1))
    E = np.concatenate(E); t = STRtree(shapely.linestrings(E.reshape(-1, 2, 2)))
    who, S, X, N = [], [], [], []
    for i, r in enumerate(roads):
        if r["rank"] < 2 or r["tunnel"] or r["bridge"]: continue
        l = LineString(r["p"]); L = l.length; m = min(16, L * .3)
        s = np.arange(m, L - m + .01, step)
        if len(s) < 3: s = np.linspace(L * .3, L * .7, 3)
        a, b, c = (shapely.get_coordinates(shapely.line_interpolate_point(l, q)) for q in (s - 1, s + 1, s))
        d = b - a; d /= np.maximum(np.hypot(*d.T), 1e-6)[:, None]
        who += [i] * len(s); S.append(s); X.append(c); N.append(np.stack([-d[:, 1], d[:, 0]], 1))
    who = np.array(who); S = np.concatenate(S); X = np.concatenate(X); N = np.concatenate(N)
    k, e = t.query(shapely.linestrings(np.stack([X - N * far, X + N * far], 1)), predicate="intersects")
    a = E[e, :2] - X[k]; d = E[e, 2:] - E[e, :2]; n = N[k]; w = n[:, 0] * d[:, 1] - n[:, 1] * d[:, 0]; ok = np.abs(w) > 1e-9
    k = k[ok]; at = ((a[:, 0] * d[:, 1] - a[:, 1] * d[:, 0])[ok]) / w[ok]
    o = np.lexsort((at, k)); k, at = k[o], at[o]; lo = np.searchsorted(k, np.arange(len(X))); hi = np.searchsorted(k, np.arange(len(X)), "right")
    area = unary_union(whole); shapely.prepare(area); on = shapely.contains_xy(area, X)
    # the other half of a divided road: often one asphalt with it, each to the middle between them
    C, own = [], []
    for i, r in enumerate(roads):
        if r["rank"] < 2: continue
        p = np.array(r["p"])[:, :2]; C.append(np.concatenate([p[:-1], p[1:]], 1)); own += [i] * (len(p) - 1)
    C = np.concatenate(C); own = np.array(own); room = np.stack([np.full(len(X), -float(far)), np.full(len(X), float(far))], 1)
    k2, e = STRtree(shapely.linestrings(C.reshape(-1, 2, 2))).query(shapely.linestrings(np.stack([X - N * far, X + N * far], 1)), predicate="intersects")
    m = own[e] != who[k2]; k2, e = k2[m], e[m]; d = C[e, 2:] - C[e, :2]; d /= np.maximum(np.hypot(*d.T), 1e-6)[:, None]; n = N[k2]; w = n[:, 0] * d[:, 1] - n[:, 1] * d[:, 0]
    a = C[e, :2] - X[k2]; ok = np.abs(w) > .94; t2 = ((a[:, 0] * d[:, 1] - a[:, 1] * d[:, 0]) / np.where(ok, w, 1))
    half = np.array([not r["b"] and not r["ring"] for r in roads]); one = np.zeros(len(X), bool)
    for j, v, q in zip(k2[ok], t2[ok], own[e[ok]]):
        if v > 3: room[j, 1] = min(room[j, 1], v / 2)
        elif v < -3: room[j, 0] = max(room[j, 0], v / 2)
        elif half[q] and half[who[j]]: one[j] = True  # they run together here: that asphalt is no width of either
    out = defaultdict(list)
    for j in np.flatnonzero(~one):
        c = at[lo[j]:hi[j]]; z = int(np.searchsorted(c, 0)); first = on[j] ^ (z % 2 == 1)  # paved left of the first crossing?
        cuts = [-far, *c, far]; runs = [[cuts[m], cuts[m + 1]] for m in range(len(cuts) - 1) if first ^ (m % 2 == 1)]
        runs = [[max(q[0], room[j, 0]), min(q[1], room[j, 1])] for q in runs]; runs = [q for q in runs if q[1] - q[0] > .3]
        near = min(range(len(runs)), key=lambda m: max(runs[m][0], -runs[m][1], 0), default=None)
        if near is None or max(runs[near][0], -runs[near][1]) > 4: continue
        out[int(who[j])].append((float(S[j]), runs, near))
    return out


def join(roads):
    """The two halves of a divided road that begin and end at the same junctions, since those lie too close to be two each: one road with lanes both ways, else the directions would run through each other at its ends."""
    by = defaultdict(list); n = 0; gone = set()
    for i, r in enumerate(roads):
        if not r["b"] and not r["ring"] and not r.get("dip"): by[r["n0"], r["n1"]].append(i)  # in a cut they are moved apart for the piers, see city_under.py
    for (a, b), l in list(by.items()):
        for i in l:
            for j in by.get((b, a), []):
                r, q = roads[i], roads[j]
                if i >= j or i in gone or j in gone or (r["name"], r["bridge"], r["tunnel"]) != (q["name"], q["bridge"], q["tunnel"]): continue
                A, B = LineString(r["p"]), LineString(q["p"][::-1]); wide = shapely.hausdorff_distance(A, B, densify=.1) if A.length > 0 and B.length > 0 else 99
                if wide > 14 or abs(A.length - B.length) > .15 * A.length + 4: continue
                k = max(2, int(A.length / 12) + 1); p = [((u.x + v.x) / 2, (u.y + v.y) / 2) for u, v in ((A.interpolate(t / k, normalized=True), B.interpolate(t / k, normalized=True)) for t in range(k + 1))]
                p[0], p[-1] = r["p"][0], r["p"][-1]; p = list(LineString(p).simplify(.25).coords); free = wide - r["hw"] - q["hw"]
                r.update(p=p, h=[0.0] * len(p), b=q["f"], turn=(*r["turn"][:3], *q["turn"][:3]), told=r["told"] and q["told"], n=r["n"] + q["n"] if r["n"] and q["n"] else 0, mid=-free if free > 1 else 0.0, hw=r["hw"] + q["hw"] + (free / 2 if free > 1 else 0), posted=r["posted"] or q["posted"])
                gone.add(j); n += 1
    print("  halves joined:", n)
    return [r for j, r in enumerate(roads) if j not in gone]


def counted(r, W, gap):
    """The same where each direction has a count of its own, from the map or from city_cross.py: one lane more on one side is the middle one, to turn left from."""
    q = r.get("ask"); t = r["turn"]
    if not q and not (r.get("told") and t[0] and t[3] and r["b"]): return None
    a, b = (q.get(0), q.get(3)) if q else (list(t[:3]), list(t[3:]))
    if not r["b"]:  # one way: the photograph knows best
        n = a[0]
        if W < n * (2.2 if r.get("read") else 2.5): return None
        r["turn"] = (n, a[1], a[2], 0, 0, 0); return min(n, 5), 0, 0.0
    room = W - (gap or 0); total = a[0] + b[0]
    if q and not r.get("read") and r["rank"] < 4 and total == 3 and room > 14.5: a[0] += 1; b[0] += 1; total = 5  # widened since the map was drawn
    if room < total * (2.05 if r.get("read") else 3.0 if q else 2.4): return None
    r["turn"] = (*a, *b); f, k = a[0], b[0]; mid = 0.0
    if not a[1] and not b[1] and abs(f - k) == 1 and max(f, k) > 1 and not a[2] and not b[2]: (a if f > k else b)[1] = 1; r["turn"] = (*a, *b)  # nobody says which: the left one
    own = a if a[1] == 1 and not b[1] and f > 1 else b if b[1] == 1 and not a[1] and k > 1 else None
    if own:  # a narrow median beside it stays inside of that lane
        w = min(3.5, room / total); mid = max(2.6, w + min(gap or 0, 1.2))
        if own is a: f -= 1
        else: k -= 1
    elif gap: mid = -(gap + .7)
    elif not q and f == k and not any((*a[1:], *b[1:])) and (r["n"] == total + 1 or r["rank"] == 2 and f == 2 and W > 16): mid = max(2.6, min(3.6, room - total * 3.0))  # one in the middle for both, counted with neither
    return min(f, 5), min(k, 5), round(mid, 2)


def unmeasured(r):
    """Lanes of a road whose asphalt could not be measured, or only one side of its median: as counted, and it stays where the map has it. False: nobody counted."""
    n = sum(q[0] for q in r["ask"].values()) if r.get("ask") else r["turn"][0] + r["turn"][3] if r.get("told") and r["b"] else 0
    v = n and (r.get("read") or r.get("told")) and counted(r, n * 3.1, None)
    if v: r["f"], r["b"], r["mid"] = v; r["hw"] = (v[0] + v[1]) * 1.6 + abs(v[2]) / 2 + .3
    return bool(v)


def lay(r, rows):
    """Its lanes for a road that asks for them: from what was measured there, else as counted on the photograph."""
    if len(rows) > 1:
        W = float(np.percentile([q[1] for q in rows], 35)); g = [q[2] for q in rows if q[2]]; v = counted(r, W, float(np.percentile(g, 70)) if len(g) >= .4 * len(rows) else None)
        if v: r["f"], r["b"], r["mid"] = v; r["hw"] = max((v[0] + v[1]) * 2.8 + abs(v[2]), min(W, (v[0] + v[1]) * 3.7 + abs(v[2]) + 5)) / 2; return True
    return unmeasured(r)


def lanes(r, W, gap, many):
    """f, b, mid from the width W between the kerbs, the usual gap in it (None or m) and the vehicles a day."""
    n = r["n"]; two = r["b"] > 0
    if not two:
        if n >= 4 and n % 2 == 0 and W < n * 2.7 and r["rank"] < 4: n //= 2  # that was the count of both halves
        n = min(n, max(1, int((W + .5) / 2.7))) if n else max(1, min(4, round((W - .4) / 3.7)))
        return n, 0, 0.0
    if gap:  # each side by itself
        e = max(1, min(4, round((W - gap) / 2 / 3.7)))
        if n: e = max(1, min(e, max(1, n // 2) + 1))
        return e, e, -(gap + .7)
    main = r["rank"] <= 3
    if main and (not n or n <= 2 and many > 11000 and W > 12.4 and not r["sure"]):
        n = 5 if W > 16.6 else 4 if W > 12.4 else 3 if W > 10.6 and r["rank"] == 2 else 2
    if r["rank"] == 2 and n and n <= 3 and W > 17: n = 5  # nobody leaves a main road that wide to two lanes: widened since the map was drawn, as every photograph of one shows
    if r["rank"] == 2 and n == 4 and W > 16: n = 5  # so have nearly all of that width on the photographs
    if r["rank"] == 2 and n in (6, 8) and W < n * 3.65: n -= 1  # the one in the middle was counted with a side
    n = int(n or 2); e = max(1, min(4, n // 2)); mid = 0.0
    if n % 2 and n > 1 and W - 2 * e * 2.9 > 2.4: mid = min(3.6, W - 2 * e * 3.0)
    return e, e, round(mid, 2)


def rounds(roads, found):
    """A roundabout is one road all the way round: {node: lanes} and {(piece, "ring"): (lanes, width, metres its middle is off)}."""
    top = {}; o = {}; rows = defaultdict(list); tag = defaultdict(int); wide = defaultdict(int); M = [i for i, r in enumerate(roads) if r["ring"]]
    def find(n):
        while top.setdefault(n, n) != n: n = top[n]
        return n
    for i in M: top[find(roads[i]["n0"])] = find(roads[i]["n1"])
    for i in M:
        k = find(roads[i]["n0"]); tag[k] = max(tag[k], roads[i]["n"]); rows[k] += [runs[j] for _, runs, j in found.get(i, [])]
    for r in roads:
        for n in (r["n0"], r["n1"]):
            if n in top and not r["ring"] and not r["b"]: wide[find(n)] = max(wide[find(n)], r["n"])
    for k, v in rows.items():
        v = [q for q in v if q[1] - q[0] < 14]; seen = bool(v); v = v or [[-2.5, 2.5]]; W = float(np.percentile([b - a for a, b in v], 35))
        n = 2 if (wide[k] > 1 and W > 10.5 if seen else tag[k] == 2) else 1; W = W if seen else n * 3.7 + 4  # OpenStreetMap likes to count two where the city has painted one
        v = [(a + b) / 2 for a, b in v if not seen or abs(b - a - W) < 1.5]
        for i in M:
            if find(roads[i]["n0"]) == k: o[i, "ring"] = n, W, float(np.clip(np.median(v or [0]), -3.5, 3.5)); o[roads[i]["n0"]] = o[roads[i]["n1"]] = n
    return o


def survey(nodes, roads, whole, volumes):
    found = across(roads, whole); near = rounds(roads, found)
    for i, r in enumerate(roads):
        if r["ring"]: found.setdefault(i, [(LineString(r["p"]).length / 2, [[-2.5, 2.5]], 0)])
        elif i not in found and 1 < r["rank"] < 6 and not r["bridge"] and not r["tunnel"]: unmeasured(r)
    vt = STRtree([l for l, _ in volumes]) if volumes else None; tell = Counter(); shift = defaultdict(list); side = {}
    for i, v in found.items():
        r = roads[i]; l = LineString(r["p"]); two = r["b"] > 0; rows = []
        for s, runs, k in v:
            a, b = runs[k]; g = []
            if two:  # over a median onto the other half
                for d in (1, -1):
                    j = k + d
                    while 0 <= j < len(runs):
                        lo, hi = (b, runs[j][0]) if d > 0 else (runs[j][1], a)
                        if hi - lo > 7 or not 2.6 < runs[j][1] - runs[j][0] < 14: break
                        if hi - lo > .4: g.append((lo, hi))
                        a, b = min(a, runs[j][0]), max(b, runs[j][1]); j += d
            if b - a < 30 and a > -23.9 and b < 23.9: rows.append((s, a, b, g))
        if r["ring"]: rows = rows or [(l.length / 2, -2.5, 2.5, [])]
        elif len(rows) < 3 or len(rows) < .5 * len(v): tell["not measured"] += 1; unmeasured(r); continue
        W = float(np.percentile([q[2] - q[1] for q in rows], 35))
        if r.get("read") and not r["ring"] and W < 2.05 * (sum(q[0] for q in r["ask"].values()) if r.get("ask") else r["turn"][0] + r["turn"][3]) and unmeasured(r): tell["one side measured"] += 1; continue
        mid = np.array([(q[1] + q[2]) / 2 for q in rows])
        # a gap in the middle third
        G = [max((h - o for o, h in q[3] if abs((o + h) / 2 - (q[1] + q[2]) / 2) < .2 * (q[2] - q[1])), default=0) for q in rows]; on = [x for x in G if x]
        gap = float(np.percentile(on, 70)) if len(on) >= .4 * len(rows) else None
        many = 0
        if vt is not None:
            m = l.interpolate(.5, normalized=True)
            many = max((volumes[k][1] for k in vt.query(m.buffer(9), predicate="intersects")), default=0)
        was = r["f"], r["b"]; r["f"], r["b"], r["mid"] = counted(r, W, gap) or lanes(r, W, gap, many); leg = not two and min(near.get(r["n0"], 9), near.get(r["n1"], 9)) if not r["ring"] and l.length < 60 else 9
        if r["ring"]: r["f"], W, m = near[i, "ring"]; mid[:] = m
        elif not two and leg < 9:  # beside its splitter island one looks across both halves and the circle as well
            r["f"] = min(r["f"], leg); W = min(W, r["f"] * 3.7 + 3.5)
        need = (r["f"] + r["b"]) * 2.8 + abs(r["mid"])
        r["hw"] = max(need, min(W, (r["f"] + r["b"]) * 3.7 + abs(r["mid"]) + 5)) / 2
        r["rows"] = [(q[0], q[2] - q[1], g) for q, g in zip(rows, G)]; r["long"] = l.length
        L = l.length / 1000; tell["km measured"] += L
        if (r["f"], r["b"]) != was: tell["km with other lanes"] += L
        if r["mid"] > 0: tell["km with a turning lane"] += L
        if r["mid"] < 0: tell["km with a median"] += L
        # into the middle of it
        s = np.array([q[0] for q in rows]); w = np.array([np.clip(np.median(mid[max(0, j - 9):j + 10]), -3.5, 3.5) for j in range(len(mid))])
        w = [float(w[max(0, j - 7):j + 8].mean()) for j in range(len(w))]  # lanes run on where the kerb swings out for a turning lane
        if leg == 9 or two: side[i] = (s, w)
        for n, e in ((r["n0"], 0), (r["n1"], -1)):
            if n in near and not r["ring"]: continue  # the circle stays round
            p, q = (l.interpolate(0), l.interpolate(8)) if e == 0 else (l.interpolate(l.length - 8), l.interpolate(l.length)); d = math.dist((p.x, p.y), (q.x, q.y))
            if d > 1: shift[n].append((-(q.y - p.y) / d, (q.x - p.x) / d, w[e], l.length))
    for n, v in shift.items():  # a junction goes where the middles meet
        A = np.array([q[:2] for q in v]); o = np.array([q[2] for q in v]); d = np.linalg.solve(A.T @ A + .3 * np.eye(2), A.T @ o); k = math.hypot(*d); d *= min(1, 3.5 / max(k, 1e-6))
        nodes[n][0] += float(d[0]); nodes[n][2] += float(d[1])
    for i, r in enumerate(roads):
        p = [tuple(q) for q in r["p"]]
        if i in side:
            s, w = side[i]; l = LineString(p); at = sorted({*s, *(float(l.project(Point(q))) for q in p[1:-1])}); p = [p[0]]
            for u in at:
                if u < 5 or u > l.length - 5: continue
                a, b = l.interpolate(max(0, u - 1)), l.interpolate(min(l.length, u + 1)); q = l.interpolate(u); d = math.dist((a.x, a.y), (b.x, b.y)); o = float(np.interp(u, s, w))
                p.append((q.x - (b.y - a.y) / d * o, q.y + (b.x - a.x) / d * o))
            p.append(tuple(r["p"][-1]))
        p[0] = (nodes[r["n0"]][0], nodes[r["n0"]][2]); p[-1] = (nodes[r["n1"]][0], nodes[r["n1"]][2])
        q = [p[0]]
        for v in p[1:-1]:
            if math.dist(v, q[-1]) > 1.5: q.append(v)
        while len(q) > 1 and math.dist(q[-1], p[-1]) < 1.5: q.pop()
        r["p"] = list(LineString([*q, p[-1]]).simplify(.2).coords)
    print("  roads:", {k: round(v, 1) for k, v in tell.items()})


OPEN = 34  # metres in which a lane begins, as in TownLines (src/town_lines.h)


def grows(nodes, roads):
    """Where a road runs on into a wider piece of itself: r["grow"] = {end: (half its width there, metres until it has its own)}. The new lane opens over the same metres. As grows() in src/town_lines.h.
    r["soft"] = {end: (paved shoulder there, metres)}: the shoulders run out where the next piece has none."""
    ends = defaultdict(list)
    for i, r in enumerate(roads): r["grow"] = {}; r["soft"] = {}; ends[r["n0"]].append((i, 0)); ends[r["n1"]].append((i, 1))
    for n, v in ends.items():
        if len(v) != 2 or nodes[n][3] or v[0][0] == v[1][0]: continue
        (i, e), (j, f) = sorted(v, key=lambda q: roads[q[0]]["hw"]); a, b = roads[i], roads[j]; short = LineString(b["p"]).length < 30 < LineString(a["p"]).length
        if a.get("edge") or b.get("edge"):
            same = b["hw"] - a["hw"] < .3; to = min(a["hw"] + a.get("edge", 0), b["hw"] + b.get("edge", 0))
            for r, k in ((a, e), (b, f)): r["soft"][k] = max(0, to - (r["hw"] if same else b["hw"] if short else a["hw"])), OPEN
        if b["hw"] - a["hw"] < .3 or bool(a["b"]) != bool(b["b"]) or any(r["bridge"] or r["tunnel"] or r["ring"] or r.get("dip") for r in (a, b)): continue
        m = OPEN * (1.8 if b["rank"] < 2 else 1)
        if short: a["grow"][e] = (b["hw"], m)  # no room in so short a piece: before it then
        else: b["grow"][f] = (a["hw"], m)
    for r in roads:
        L = LineString(r["p"]).length
        for k in ("grow", "soft"): r[k] = {e: (w, min(m, L * (.48 if len(r[k]) > 1 else .9))) for e, (w, m) in r[k].items()}


def half(r, x, L):
    """Half the asphalt of a road x metres from its start, shoulder and all."""
    h, s = r["hw"], r.get("edge", 0); o = 0
    for own, ends in ((h, r.get("grow")), (s, r.get("soft"))):
        for e, (w, m) in (ends or {}).items():
            t = (L - x if e else x) / m
            if t < 1: own = w + (own - w) * t * t * (3 - 2 * t)
        o += own
    return o


def strip(r, d, **how):
    """The ground a road takes with its shoulders, and d metres more to each side."""
    l = LineString(r["p"]); d += r.get("edge", 0); g = {}
    for k in ("grow", "soft"):
        for e, (_, m) in (r.get(k) or {}).items(): g[e] = max(m, g.get(e, 0))
    if not g: return l.buffer(r["hw"] + d, **how)
    L = l.length; a, b = g.get(0, 0), L - g.get(1, 0); o = []; d -= r.get("edge", 0)
    if b - a > .1: o.append(shapely.ops.substring(l, a, b).buffer(r["hw"] + r.get("edge", 0) + d, **{**how, "cap_style": 2}))
    if len(g) < 2 and how.get("cap_style") != 2: o.append(Point(l.coords[0 if 1 in g else -1]).buffer(r["hw"] + r.get("edge", 0) + d, quad_segs=how.get("quad_segs", 6)))
    for e, m in g.items():
        left, right = [], []; n = max(4, int(m / 2.5))
        for k in range(n + 1):
            x = m * k / n; at = L - x if e else x; h = half(r, at, L) + d
            p, u, v = l.interpolate(at), l.interpolate(max(0, at - 2)), l.interpolate(min(L, at + 2)); q = math.dist((u.x, u.y), (v.x, v.y)) or 1; nx, nz = -(v.y - u.y) / q * h, (v.x - u.x) / q * h
            left.append((p.x + nx, p.y + nz)); right.append((p.x - nx, p.y - nz))
        o.append(shapely.Polygon(left + right[::-1]).buffer(.02))
    return unary_union(o)


def offsets(r, back):  # as in TownRoad::lane()
    n = r["b"] if back else r["f"]; h, aside = bikes.cars(r); r = {**r, "hw": h}
    if r["b"] and r["f"] != r["b"]:  # the middle line lies off the middle of the asphalt then
        w = min(3.5, (2 * r["hw"] - abs(r["mid"]) - .5) / (r["f"] + r["b"])); o = (r["b"] - r["f"]) / 2 * w * (-1 if back else 1); return [o + abs(r["mid"]) / 2 + w * (i + .5) for i in range(n)]
    if not r["b"]: w = min(3.5, 2 * r["hw"] / max(1, n)); return [aside + w * (i - (n - 1) / 2) for i in range(n)]
    m = abs(r["mid"]) / 2; w = min(3.5, (r["hw"] - m - .25) / max(1, n)); return [m + w * (i + .5) + (.1 if r["rank"] < 5 else 0) for i in range(n)]


def led(nodes, roads):
    """The lanes where a road runs on into the next, as TownLines (src/town_lines.h) leads them: near enough to tell which islands are in their way."""
    L = [LineString(r["p"]) for r in roads]; ends = defaultdict(list); o = []
    for i, r in enumerate(roads): ends[r["n0"]].append((i, 0)); ends[r["n1"]].append((i, 1))
    def at(i, back, s):  # where he is after s metres, and his heading
        l = L[i]; w = lambda v: l.interpolate(min(max(l.length - v if back else v, 0), l.length)); a, b, p = w(s - 6), w(s + 6), w(s); d = math.dist((a.x, a.y), (b.x, b.y)) or 1
        return np.array([p.x, p.y]), np.array([b.x - a.x, b.y - a.y]) / d
    for n, v in ends.items():
        c = []
        for i, e in v:
            for j, f in v:
                a, b = roads[i], roads[j]
                if i == j or min(a["rank"], b["rank"]) < 2 or a["ring"] or b["ring"] or not (a["f"] if e else a["b"]) or not (b["b"] if f else b["f"]): continue
                u, w = at(i, not e, L[i].length - 9)[1], at(j, f, 9)[1]; turn = math.acos(max(-1, min(1, float(u @ w))))
                if turn < .6: c.append((turn + .25 * (a["name"] != b["name"]) + .1 * abs(a["rank"] - b["rank"]), i, not e, j, bool(f)))
        A, B = set(), set()
        for _, i, x, j, y in sorted(c):
            if (i, x) in A or (j, y) in B: continue
            A.add((i, x)); B.add((j, y)); a, b = roads[i], roads[j]; P, Q = offsets(a, x), offsets(b, y); part = (a["b"] > 0) != (b["b"] > 0)
            D, E = (min(d, l.length / 2) for d, l in ((10 if part and a["b"] else 45 if part else 25, L[i]), (10 if part and b["b"] else 45 if part else 25, L[j])))
            (p, u), (q, w) = at(i, x, L[i].length - D), at(j, y, E); m = min(len(P), len(Q)); ks = [0] if part else range(abs(len(P) - len(Q)) + 1)
            for k in ks:  # which one goes on is found out later: room for either
                for g in range(m):
                    s, z = P[g + (k if len(P) > len(Q) else 0)], Q[g + (k if len(Q) > len(P) else 0)]; s, z = p + np.array([-u[1], u[0]]) * s, q + np.array([-w[1], w[0]]) * z
                    t = np.linspace(0, 1, 13)[:, None]; h = math.dist(s, z)
                    if h > 1: o.append(LineString(s * (2 * t ** 3 - 3 * t * t + 1) + u * h * (t ** 3 - 2 * t * t + t) + z * (3 * t * t - 2 * t ** 3) + w * h * (t ** 3 - t * t)))
    return o


Bulb = namedtuple("Bulb", "ground island keep cut arc")


def turnaround(r, end, rim, island, room):
    l = LineString(r["p"][::-1] if end else r["p"])
    p = Point(l.coords[0])
    if island is not None:
        circle = island.buffer(min(4, room * .56))
    else:
        # With no bulb, stay inside the round cap of the road.
        centre, radius = p, max(1.6, r["hw"] - 1.25)
        if rim is not None and l.length > 6:
            spoke = shapely.maximum_inscribed_circle(rim, tolerance=.1)
            q = Point(spoke.coords[0])
            if spoke.length >= 6 and q.distance(p) < spoke.length:
                centre, radius = q, min(spoke.length - 2, spoke.length * .7)
        circle = centre.buffer(radius)
    # Leave room to swing out before reaching the island.
    reach = circle.buffer(5 if island is not None else 3)
    inside = shapely.get_coordinates(l.intersection(reach))
    mouth = max((l.project(Point(q)) for q in inside), default=0)
    cut = min(max(3, mouth), max(l.length - 1.5, l.length * .45))
    # z runs south. Clockwise in x,z is counter-clockwise from above.
    ring = shapely.orient_polygons(circle, exterior_cw=True).exterior
    s = ring.project(l.interpolate(cut))
    start = .25 if cut < 4 else .14
    arc = np.linspace(start, 1 - start, max(13, int(ring.length / 2.5)))
    return cut, shapely.get_coordinates(ring.interpolate((s + ring.length * arc) % ring.length))


def bulbs(roads, asphalt, small):
    # Decks and their ends on the ground are copies of the same road.
    own = {(r["n0"], r["n1"], r["ids"][0], len(r["ids"])): r for r in roads}
    deg = Counter(n for a, b, _, _ in own for n in (a, b))
    holes = STRtree(small); out = {}
    for r in own.values():
        if r["rank"] < 2 or r["tunnel"] or r["bridge"]: continue
        for end, n in enumerate((r["n0"], r["n1"])):
            if deg[n] != 1: continue
            p = Point(r["p"][-end])
            # Only the connected street survey, never the drives and lots that meet it.
            near = p.buffer(36)
            g = [shapely.make_valid(shapely.clip_by_rect(asphalt.geometries[i], *near.bounds)) for i in asphalt.query(near)] if asphalt is not None else []
            h = next((small[i] for i in holes.query(p, predicate="dwithin", distance=6)
                      if small[i].centroid.distance(p) < 14 and 4 * math.pi * small[i].area > .6 * small[i].length**2), None)
            # Fill the hole to measure to the far kerb. The survey was simplified by 8 cm.
            if h is not None and g: g.append(h.buffer(.1))
            patch = min((q for q in shapely.get_parts(unary_union(g)) if q.geom_type == "Polygon"), key=p.distance, default=None)
            if patch is not None and patch.distance(p) > 2: patch = None
            rim = Polygon(patch.exterior) if patch is not None else None
            if h is not None and (rim is None or not rim.contains(h)): h = None
            room = h.distance(rim.exterior) if h is not None else 0
            keep = h if room >= 4.5 else None
            limit = p.buffer(25)
            if h is not None: limit = limit.union(h.buffer(10))  # a few large islands reach almost to the limit
            ground = patch.intersection(limit) if patch is not None else None
            cut, arc = turnaround(r, end, rim, keep, room) if r["f"] and r["b"] else (0, None)
            out[n] = Bulb(ground, h, keep, cut, arc)
    return out


def bulb_text(bulbs):
    for n, b in sorted(bulbs.items()):
        if b.arc is not None:
            yield "bulb", f"{n} {b.cut:.2f}" + "".join(f" {x:.2f} {z:.2f}" for x, z in b.arc)


def uturn(p, d, q, e, arc):
    # The same two bends as RoadMap::link().
    t = np.arange(6)[:, None] / 6; u = 1 - t
    def bend(x, v, a, b):
        h = math.dist(x, a) * .4
        w = (b - a) / math.dist(b, a)
        return x * u**3 + (x + v * h) * 3 * u*u*t + (a - w * h) * 3 * u*t*t + a * t**3
    return LineString(np.vstack([bend(p, d, arc[0], arc[1]), arc, bend(q, -e, arc[-1], arc[-2])[::-1]]))


def paths(nodes, roads, bulbs):
    """Where wheels roll: the lanes, and the curves by which RoadMap::link() joins them."""
    rx = defaultdict(float); deg = Counter(); o = []; ins, outs = defaultdict(list), defaultdict(list)
    for r in roads:
        for n in (r["n0"], r["n1"]): rx[n] = max(rx[n], r["hw"]); deg[n] += 1
    for i, r in enumerate(roads):
        if r["rank"] < 2: continue
        for back in (0, 1):
            p = r["p"][::-1] if back else r["p"]; a, b = (r["n1"], r["n0"]) if back else (r["n0"], r["n1"]); l = LineString(p); L = l.length
            c0, c1 = (min(L * .45, (.4 if deg[n] < 3 else rx[n] + 4.2)) for n in (a, b))
            if a in bulbs and bulbs[a].cut:
                c0 = bulbs[a].cut
                c1 = min(c1, (L - c0) * .45)
            if b in bulbs and bulbs[b].cut:
                c1 = bulbs[b].cut
                c0 = min(c0, (L - c1) * .45)
            for w in offsets(r, back):
                s = np.unique(np.concatenate([[c0, L - c1], np.arange(c0, L - c1, 6)])); u, v, m = (shapely.get_coordinates(shapely.line_interpolate_point(l, np.clip(s + d, 0, L))) for d in (-.6, .6, 0))
                d = v - u; d /= np.maximum(np.hypot(*d.T), 1e-6)[:, None]; q = m + np.stack([-d[:, 1], d[:, 0]], 1) * w
                if len(q) > 1: o.append(LineString(q)); ins[b].append((i, q[-1], d[-1])); outs[a].append((i, q[0], d[0]))
    turn = []; t = np.linspace(0, 1, 9)[:, None]; u = 1 - t
    for n, v in ins.items():
        for i, p, d in v:
            if n in bulbs and outs[n]:
                _, q, e = outs[n][0]
                turn.append(uturn(p, d, q, e, bulbs[n].arc))
                continue
            for j, q, e in outs[n]:
                if i == j: continue
                L = math.dist(p, q); k = L * .45
                if (q - p) @ d < 1.5: continue
                turn.append(LineString(p * u ** 3 + (p + d * k) * 3 * u * u * t + (q - e * k) * 3 * u * t * t + q * t ** 3))
    return o, turn


def islands(nodes, roads, small, bulbs):
    """What may stay of the islands: list of polygons that keep clear of every wheel."""
    o, turn = paths(nodes, roads, bulbs); wheel = [l.buffer(1.2, quad_segs=2) for l in o + led(nodes, roads)] + [l.buffer(1.1, quad_segs=2) for l in turn]; t = STRtree(wheel); keep = []; full = 0
    centre = {b.island: b.keep for b in bulbs.values() if b.island is not None}
    for g in small:
        if g in centre:
            if centre[g] is not None: keep.append(g); full += 1
            continue
        k = t.query(g, predicate="intersects"); q = g.difference(unary_union([wheel[i] for i in k])) if len(k) else g
        q = q.buffer(-.28).buffer(.26, quad_segs=3)
        l = [p for p in getattr(q, "geoms", [q]) if p.geom_type == "Polygon" and p.area > 2.5]
        if sum(p.area for p in l) < .3 * g.area: continue
        full += 1; keep += [p.simplify(.05) for p in l]
    print("  islands:", len(small), "of which kept", full)
    return keep
