"""Parking stalls for city_bake.py: rows along the aisles the map knows, and an ordinary layout in lots drawn without any.

A row is (x, z, ux, uz, side, n, blue): the corner of its first stall at the aisle, the way it runs, on which hand of that it lies (1 right in x east, z south),
how many stalls, and whether it starts with places for the disabled."""
import math
import numpy as np
import shapely
from shapely.geometry import LineString, Polygon, box
from shapely.ops import unary_union

W, D, HALF = 2.8, 5.5, 3.4  # a stall, and half an aisle: a 5.3 m sedan backs out in one go. W, D also in TownStalls (city_pack.h)
STEP = 2 * (D + HALF)  # two rows and their aisle


def quads(x, z, ux, uz, s, k, d0=0.0, d1=D, slim=.06):
    """The stalls numbered k of a row whose corner is x, z."""
    k = np.asarray(k, float); nx, nz = -uz * s, ux * s
    a, b = k * W + slim, (k + 1) * W - slim; d0 += slim; d1 -= slim
    P = np.stack([np.stack([x + ux * u + nx * d, z + uz * u + nz * d], -1) for u, d in ((a, d0), (b, d0), (b, d1), (a, d1))], 1)
    return shapely.polygons(P)


def runs(ok):
    i = 0
    while i < len(ok):
        if not ok[i]: i += 1; continue
        j = i
        while j < len(ok) and ok[j]: j += 1
        if j - i >= 2: yield i, j - i
        i = j


def rows(lot, aisles, ways, solid, doors):
    """lot: polygon. aisles: lines to park along. ways: ground kept free of stalls. solid: buildings, roads and pavements. doors: big buildings."""
    room = lot.buffer(.25).difference(solid)
    if room.area < 90: return []
    free = room.difference(ways); out, taken = [], []

    def add(x, z, ux, uz, s, i, n):
        x, z = x + ux * W * i, z + uz * W * i
        while n > 0:  # long rows in handy pieces
            m = min(n, 24); out.append([x, z, ux, uz, s, m, 0]); x += ux * W * m; z += uz * W * m; n -= m

    for l in aisles:
        C = list(l.simplify(.35).coords)
        for a, b in zip(C, C[1:]):
            L = math.dist(a, b)
            if L < 5.5: continue
            ux, uz = (b[0] - a[0]) / L, (b[1] - a[1]) / L; n = int(L / W); lead = (L - n * W) / 2
            for s in (1, -1):
                best = None
                for h in (HALF, HALF + .7, HALF - .2):  # the line is not always in the middle of its aisle
                    x, z = a[0] + ux * lead - uz * s * h, a[1] + uz * lead + ux * s * h
                    q = quads(x, z, ux, uz, s, range(n)); ok = shapely.contains_properly(free, q)
                    if taken: ok &= ~shapely.intersects(unary_union(taken), q)
                    if ok.sum() > (best[0] * 1.15 if best else 1): best = (ok.sum(), ok, x, z)
                if best:
                    for i, m in runs(best[1]):
                        add(best[2], best[3], ux, uz, s, i, m); taken.append(unary_union(quads(best[2], best[3], ux, uz, s, range(i, i + m), slim=0)))
    # what is left of the lot: double rows with an aisle between, the way that holds most
    rest = free.difference(unary_union(taken).buffer(.3)) if taken else free
    for part in getattr(rest, "geoms", [rest]):
        if part.geom_type != "Polygon" or part.area < 220 or part.buffer(-4.2).is_empty: continue
        E = np.array(part.minimum_rotated_rectangle.exterior.coords)[:4]; clear = room.difference(unary_union(taken)) if taken else room
        shapely.prepare(part); shapely.prepare(clear); best = (3, None)
        for e in (E[1] - E[0], E[2] - E[1]):
            L = math.hypot(*e)
            if L < 5: continue
            u = e / L; v = np.array([-u[1], u[0]]); cu, cv = E @ u, E @ v; n = int((cu.max() - cu.min()) / W)
            if n < 2 or n > 400: continue
            for ph in range(6):
                got = []; tot = 0; y = cv.min() - 11 + ph * STEP / 6
                while y < cv.max():
                    for s, y0 in ((-1, y + D), (1, y + D + 2 * HALF)):  # backs to the row before and the row behind
                        x, z = u * cu.min() + v * y0
                        q = quads(x, z, *u, s, range(n)); ok = shapely.contains_properly(part, q) & shapely.contains_properly(clear, quads(x, z, *u, -s, range(n), 0, 2 * HALF - .4))
                        for i, m in runs(ok): got.append((x, z, *u, s, i, m)); tot += m
                    y += STEP
                if tot > best[0]: best = (tot, got)
        for g in best[1] or []: add(*g)
    for r in out:  # nearest to the doors
        if r[5] > 5 and doors is not None and quads(r[0], r[1], r[2], r[3], r[4], [0])[0].distance(doors) < 11: r[6] = 1
    return out
