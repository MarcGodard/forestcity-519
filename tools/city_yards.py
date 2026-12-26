"""What is paved on the land of plants, as the city drew it: edges of its parking lots and drives, and a mark in every lot. Used by city_bake.py.

The edges stop at every gate, so the asphalt is flooded from its mark: the flood goes through no passage narrower than a gate, and the narrowest gate is taken at which most of its shore is a drawn edge, a wall or
a street. The rest of an industrial lot is grass, not asphalt. Outside the city, where nobody drew this, a yard is what lies close round the buildings: apron()."""
import math

import numpy as np
import shapely
from rasterio.features import rasterize, shapes
from rasterio.transform import Affine
from scipy import ndimage as nd
from shapely import STRtree
from shapely.geometry import Polygon, box, shape

STEP, SIDE, EDGE = .75, 700, 260  # metres: a cell, a square worked on at a time, and what is seen beyond it
GATES = (1.5, 3, 4.5, 6.5, 9, 12)  # half as wide as the gate that is closed
LARGEST = 130000.0  # m2
VERGE = 4.5  # grass along the street


def one(q):
    """The yards whose marks lie in one square, and the drives in it."""
    x0, z0 = q; b = box(x0 - EDGE, z0 - EDGE, x0 + SIDE + EDGE, z0 + SIDE + EDGE); n = int((SIDE + 2 * EDGE) / STEP); T = Affine(STEP, 0, x0 - EDGE, 0, STEP, z0 - EDGE); W = WHAT
    def put(k, d=0): l = [W[k][1][i] for i in W[k][0].query(b, predicate="intersects")]; return rasterize([(g.buffer(d) if d else g, 1) for g in l], out_shape=(n, n), transform=T, dtype=np.uint8, all_touched=not d) > 0 if l else np.zeros((n, n), bool)
    drive, edge, house, street = put("drive"), put("edge"), put("house"), put("street"); rail = put("rail", 3); wall = house | street | rail; line = edge | drive | wall; good = np.where(edge | house, 1., np.where(drive, .5, 0.)); d = nd.distance_transform_edt(~line) * STEP; out = []; full = np.zeros((n, n), bool)
    M = [W["mark"][1][i] for i in W["mark"][0].query(box(x0, z0, x0 + SIDE, z0 + SIDE), predicate="intersects")]
    for m in M:
        r, c = int((m.y - z0 + EDGE) / STEP), int((m.x - x0 + EDGE) / STEP); best = None
        if full[r, c] or wall[r, c]: continue
        for g in GATES:
            s = d > g; a, e = r, c
            if not s[a, e]:  # the mark stands near an edge: to the widest place about it
                u = slice(max(0, r - 16), r + 17), slice(max(0, c - 16), c + 17); v = nd.label(d[u] > .8)[0]; k = v[r - u[0].start, c - u[1].start]; w = np.where(v == k, d[u], 0) if k else d[u] * 0
                if w.max() <= g: break
                a, e = np.unravel_index(w.argmax(), w.shape); a += u[0].start; e += u[1].start
            l, _ = nd.label(s); F = l == l[a, e]
            if F[0].any() or F[-1].any() or F[:, 0].any() or F[:, -1].any(): continue
            y, x = np.nonzero(F); p = int(g / STEP) + 2; u = slice(max(0, y.min() - p), y.max() + p + 1), slice(max(0, x.min() - p), x.max() + p + 1)
            F = nd.binary_dilation(nd.distance_transform_edt(~F[u]) * STEP <= g + .1, iterations=2, mask=~line[u]); area = F.sum() * STEP ** 2
            if area > LARGEST: continue
            shore = nd.binary_dilation(F) & ~F; f = good[u][shore].sum() / max(1, shore.sum())  # a lot has an edge of its own towards the street; where there is none it is a field
            if best is None or f > best[0] + .06: best = (f, u, F)
            if f > .88: break
        if best and best[0] > .56: full[best[1]] |= best[2]
    if len(M): out += vec(nd.binary_closing(full, iterations=1) & ~(nd.distance_transform_edt(~street) * STEP < VERGE) & ~rail, T)  # the drives lead over the verge
    D = nd.distance_transform_edt(nd.distance_transform_edt(~drive) * STEP < 4.6) * STEP > 4.4; D = D & ~wall & ~full; core = np.zeros((n, n), bool); k = int(EDGE / STEP); core[k:-k, k:-k] = True
    return out, vec(nd.binary_opening(D & core, iterations=1), T)


def vec(m, T): return [g.simplify(.7).buffer(.35, join_style=2) for s, v in shapes(m.astype(np.uint8), mask=m, transform=T) for g in [shape(s)] if g.area > 14]


WHAT = None


def lay(lands, what, pool):
    """lands: polygons of industry; what: lists of shapes, "edge", "drive", "mark", "house", "street", "rail"."""
    global WHAT
    WHAT = {k: (STRtree(l), l) for k, l in what.items()}; t = STRtree(lands)
    sq = [q for q in {(i * SIDE, j * SIDE) for g in lands for x0, z0, x1, z1 in [g.bounds] for i in range(math.floor(x0 / SIDE), math.floor(x1 / SIDE) + 1) for j in range(math.floor(z0 / SIDE), math.floor(z1 / SIDE) + 1)} if len(t.query(box(*q, q[0] + SIDE, q[1] + SIDE), predicate="intersects"))]
    with pool() as p: r = p.map(one, sorted(sq), 2)
    near = lambda l: [g for g in l if g.is_valid and len(t.query(g, predicate="intersects"))]; own = []
    for g in near([g for a, _ in r for g in a]):  # a yard ends with its land
        c = g.intersection(shapely.unary_union([lands[i].buffer(3) for i in t.query(g.buffer(4), predicate="intersects")])); own += [q for q in getattr(c, "geoms", [c]) if q.geom_type == "Polygon" and q.area > 14]
    return own, near([g for _, a in r for g in a])


def apron(halls, wide):
    """Nobody drew the yard: close round what is larger than a shed, wide[i] metres."""
    g = [h.buffer(w, join_style=2) for h, w in zip(halls, wide) if h.area > 250]
    return shapely.unary_union(g).buffer(7, join_style=2).buffer(-7, join_style=2) if g else Polygon()
