"""Banks for city_bake.py: from the shore of every water the ground climbs to the land around it, and its bed falls away from there.

Heights are told as how far a point lies below the land of city_hills.py; at the water that is all of the way down. What was laid flat for somebody to walk or drive on keeps its height, and so does what
a wall holds ("quays" of the city's file): there the shore stays upright, or as much of it as finds no room.
"""
import math
from collections import Counter

import numpy as np
import shapely
from shapely import STRtree
from scipy.spatial import cKDTree
from shapely.geometry import LineString, MultiPoint, Point, Polygon
from shapely.ops import unary_union

RINGS = (.9, 2.6, 5.5, 10, 17, 27)  # metres from the water where the slope may bend
BED = ((0, 0), (.4, .28), (4, 1.0), (7.5, 1.9), (16, 3.4))  # metres from the shore, depth: one wades through a creek and swims in the river
CURB = .14                                  # so far the ground lies above the land of city_hills.py, in the game
STEEP, WALL = 1.25, .12                     # against what stays level; what is left of an upright shore, not worth a wall
DITCH = (1.2, 3.4, 7, 14, 24); BASIN = ((0, 0), (.4, .3))  # the same where there is nothing but ditches: they run through every field
LONG = 9                                    # no side of a ring is longer: triangles that reach far lie flat where the ground does not


def areas(g):
    if g.is_empty: return
    for q in getattr(g, "geoms", [g]):
        if q.geom_type == "Polygon" and q.area > .02: yield q
        elif hasattr(q, "geoms"): yield from areas(q)


def safe(f, a, b):  # now and then two outlines all but touch
    try: return f(a, b)
    except shapely.errors.GEOSException: return f(shapely.make_valid(a).buffer(0), shapely.make_valid(b).buffer(0), grid_size=.001)


def waves(g, still, far, high):
    """A shore is no line drawn with a ruler: it swings in and out by up to so many metres, told by the place alone, so that two tiles agree. Not where it lies against something firm."""
    def ring(r):
        C = np.array(LineString(r.coords).segmentize(far).coords)[:-1]; d = np.roll(C, -1, 0) - np.roll(C, 1, 0); n = np.column_stack([d[:, 1], -d[:, 0]]) / np.maximum(np.hypot(*d.T), 1e-6)[:, None]; x, z = C.T
        a = .5 * np.sin(x * .83 + 1.9 * np.sin(z * .31)) + .3 * np.sin(z * 1.07 + 1.3 * np.sin(x * .47)) + .35 * np.sin(x * .21 - z * .27)
        f = np.ones(len(C)) if still.is_empty else np.clip((shapely.distance(shapely.points(C), still) - .6) / 3, 0, 1)
        return C + n * (a * f * high)[:, None]
    o = [Polygon(ring(p.exterior), [ring(h) for h in p.interiors if h.length > 12]) for p in areas(g)]
    return unary_union([q if q.is_valid else q.buffer(0) for q in o])


def wobble(g, far, tile=None, fine=None):
    """No side of an outline longer than that. The new corners stand two centimetres off the line, by turns: the triangulation throws away what lies on it. The same ones whichever way
    round it is told: two areas share a border. Along the edge of a tile a corner every two metres: the tile beside it may have other rings. Short
    sides near what is fine, the mouths of pipes, where the ground climbs at once."""
    def seam(a, b):
        for k in (0, 1):
            if a[k] == b[k] and min(abs(a[k] - tile[k]), abs(a[k] - tile[k] - tile[2])) < 1e-6:
                t = np.arange(math.floor(min(a[1 - k], b[1 - k]) / 2) * 2 + 2, max(a[1 - k], b[1 - k]) - .02, 2); t = t[t > min(a[1 - k], b[1 - k]) + .02]
                if b[1 - k] < a[1 - k]: t = t[::-1]
                return [a] + [np.array((a[0], v) if k == 0 else (v, a[1])) for v in t]
    def ring(r):
        C = np.array(r.coords); o = []
        for a, b in zip(C, C[1:]):
            if tile and (e := seam(a, b)): o += e; continue
            n = max(1, int(math.ceil(math.dist(a, b) / (2.5 if fine is not None and math.dist(a, b) > 2.5 and shapely.dwithin(LineString([a, b]), fine, 3) else far)))); d = (b - a) / max(math.dist(a, b), 1e-9); w = np.array([-d[1], d[0]]); back = tuple(b) < tuple(a); w = -w if back else w
            o += [a + (b - a) * i / n + w * (.022 * ((n - i if back else i) % 2 * 2 - 1) if i and not tile else 0) for i in range(n)]
        return o
    return unary_union([q if q.is_valid else q.buffer(0) for q in (Polygon(ring(p.exterior), [ring(h) for h in p.interiors]) for p in areas(g))])


class Quays:
    """Walls the city built along a river, on the line where they stand: before them low ground down to the water, behind them the land as it is."""
    def __init__(s, lines, water):
        s.lines = []; s.front = s.back = Polygon(); s.open = LineString()
        if water.is_empty or not lines: return
        s.lines = lines; all_ = unary_union(lines); shapely.prepare(all_); F = []; B = []
        for l in lines:  # strip by strip from the wall to the nearest water, never past another wall; and as far back as a bank could reach
            P = np.array(l.segmentize(2).coords); q = np.array([x.coords[1] for x in shapely.shortest_line(shapely.points(P), water)]); d = np.hypot(*(q - P).T)
            t = np.gradient(P, axis=0); n = np.column_stack([-t[:, 1], t[:, 0]]) / np.maximum(np.hypot(*t.T), 1e-6)[:, None]
            n *= np.where(shapely.distance(shapely.points(P + n), water) < shapely.distance(shapely.points(P - n), water), 1, -1)[:, None]  # to the water
            see = (d < .1) | ~shapely.intersects(shapely.linestrings(np.stack([P + (q - P) * np.minimum(.06 / np.maximum(d, .06), 1)[:, None], q], 1)), all_)
            see &= d < 30; u = np.where((see & (d > .3))[:, None], (q - P) / np.maximum(d, .3)[:, None], n); far = P - u * 28
            for k in range(len(P) - 1):
                if see[k] and see[k + 1] and max(d[k], d[k + 1]) > .1: F.append(MultiPoint([P[k], P[k + 1], q[k + 1], q[k]]).convex_hull if d[k] + d[k + 1] > .3 and math.dist(q[k], q[k + 1]) < 6 else Polygon([P[k], P[k + 1], q[k + 1], q[k]]).buffer(0))
                B.append(MultiPoint([P[k], P[k + 1], far[k + 1], far[k]]).convex_hull)  # inside a bend its sides cross
        f = unary_union([g.buffer(.002) for g in F if g.area > 0]) if F else Polygon()
        s.front = unary_union([g for g in areas(f.difference(water)) if g.area > .5] or [Polygon()]); s.back = unary_union([b for b in B if b.geom_type == "Polygon"] or [Polygon()]).difference(unary_union([s.front, water]))
        ends = [g for g in shapely.get_parts(shapely.line_merge(s.front.boundary.difference(unary_union([all_, water]).buffer(.15)))) if g.length > 1.5] if not s.front.is_empty else []
        s.open = unary_union(ends) if ends else LineString(); shapely.prepare(s.front)  # not where the wall all but touches the water: there lumps would rise before it

    def share(s, P):
        """How much of the low ground there is: all of it before the wall, and less and less towards where its strip ends in a lawn, or there would be a step."""
        return np.ones(len(P)) if s.open.is_empty else np.clip(shapely.distance(P, s.open) / 5, 0, 1)


class Shore:
    def __init__(s, land, water, hard, slope, small, cap, quays, fine=None):
        """hard: what stays level. slope(P), cap(P): how steep a bank is there, and how far it may reach. small: only ditches here."""
        s.quays = quays; s.fine = fine; s.land, s.water, s.hard, s.slope, s.cap = land, water, hard, slope, cap; s.rings, s.beds, s.long = (DITCH, BASIN, 20) if small else (RINGS, BED, LONG)
        shapely.prepare(water); shapely.prepare(hard)
        P = shapely.points(np.concatenate([shapely.get_coordinates(r.segmentize(4)) for g in areas(water) for r in (g.exterior, *g.interiors)]))
        s.at = P; s.wide = s.reach(P); s.near = cKDTree(shapely.get_coordinates(P)); s.zone = []
        last = water
        for a, b in zip((0, *s.rings), s.rings):
            near = P[s.wide > a + .05]
            if not len(near): break
            line = wobble(water.buffer(b, quad_segs=3).simplify(.4 if small else .3), s.long, None, fine); ring = safe(shapely.difference, line, last) if a else line; last = line
            if len(near) < len(P): ring = safe(shapely.intersection, ring, MultiPoint(near).buffer(b + 7, quad_segs=2))
            s.zone.append(ring)
        if not quays.front.is_empty:  # right up to the wall, also beyond the last ring
            rest = quays.front.difference(unary_union(s.zone)) if s.zone else quays.front
            s.zone += [wobble(p, s.long) for p in areas(rest)]
        s.all = unary_union(s.zone) if s.zone else Polygon()
        cut = [g for g in areas(safe(shapely.difference, s.all, hard.buffer(.02))) if g.distance(water) > .1]  # beyond a path along the water no bank goes on: that would be a pit behind it
        if cut:
            cut = unary_union(cut); s.hard = unary_union([hard, cut]); shapely.prepare(s.hard); s.zone = [safe(shapely.difference, z, cut) for z in s.zone]; s.all = safe(shapely.difference, s.all, cut)

    def deep(s, q): return np.maximum(s.land.at(q[:, 0], q[:, 1], s.land.depth), 0)

    def reach(s, P):
        """How far up a bank goes from places on the shore. Where the land climbs at once there is more to come down from."""
        q = shapely.get_coordinates(P); D = s.deep(q); a = np.arange(8) * math.tau / 8
        D = (D + np.max([s.deep(q + 6 * np.array([math.cos(b), math.sin(b)])) for b in a], axis=0)) / 2
        return np.minimum(np.maximum(D / s.slope(q), .8), np.clip(2.1 * D, s.cap(q), 26))  # a ravine takes its room, or nobody gets out of it

    def low(s, q):
        """As drop(), before a wall of the city."""
        P = shapely.points(q); f = s.quays.share(P); return s.drop(q) * (1 - f) + np.maximum(s.deep(q) + CURB - .1 - .12 * shapely.distance(P, s.water), 0) * f

    def drop(s, q):
        """Metres below the land, of points on dry land. The reach is that of the shore nearest to them, or a ring would be missing where it changes."""
        P = shapely.points(q); d, k = s.near.query(q, k=3); w = 1 / (d + .5) ** 2; w = (s.wide[np.minimum(k, len(s.wide) - 1)] * np.where(np.isfinite(d), w, 0)).sum(1) / np.where(np.isfinite(d), w, 0).sum(1)
        t = np.clip(1 - shapely.distance(P, s.water) / w, 0, 1); far = np.nan_to_num(shapely.distance(P, s.hard), nan=99.0)
        return np.where(far < .03, 0, np.minimum((s.deep(q) + CURB) * t ** 1.3, STEEP * far))

    def bed(s, q):
        """Metres of water, of points in it."""
        d = shapely.distance(shapely.points(q), s.water.boundary); return np.interp(d, *np.array(s.beds).T)

    def split(s, g):
        """The part of an area that slopes, ring by ring, and the rest."""
        f = s.quays.front; o = []
        for z in s.zone:
            p = safe(shapely.intersection, g, z)
            if f.is_empty or not p.intersects(f): o += [(q, False) for q in areas(p)]; continue
            o += [(q, True) for q in areas(safe(shapely.intersection, p, f))] + [(q, False) for q in areas(safe(shapely.difference, p, f))]
        return o, safe(shapely.difference, g, s.all)

    def pools(s, g):
        """Water, cut where its bed bends."""
        o, rest = [], g
        for d, _ in s.beds[1:]:
            q = wobble(s.water.buffer(-d, quad_segs=2).simplify(.1), s.long)
            if q.is_empty: break
            o += areas(safe(shapely.difference, rest, q)); rest = safe(shapely.intersection, rest, q)
        return o + list(areas(rest))

    def upright(s, segs):
        """Of a shore as pairs of points: what of it stays a wall, and how far below the land its top lies at both ends."""
        o = []
        for a, b in segs:
            n = max(1, int(math.dist(a, b) / 2.5)); e = np.linspace(0, 1, n + 1)[:, None]; q = np.array(a) + (np.array(b) - a) * e; m = (q[0] + q[-1]) / 2; ends = q[[0, -1]]; h = s.low(ends) if s.quays.front.distance(Point(m)) < .05 else s.drop(ends); h = h[0] + (h[1] - h[0]) * e[:, 0]  # as the ground lies between two corners
            D = s.deep(q); k = D + CURB - h > WALL; i = 0
            while i < n:
                if not (k[i] or k[i + 1]): i += 1; continue
                j = i + 1
                while j < n and k[j + 1] and abs(h[j + 1] - h[i] - (h[j] - h[i]) * (j + 1 - i) / (j - i)) < .08: j += 1
                o.append((q[i], q[j], h[i], h[j])); i = j
        return o


def faces(quays, box, water):
    """The walls themselves inside a tile, in pieces: from a to b with the land they hold to the left as x and z are counted."""
    o = []
    for l in quays.lines:
        for g in shapely.get_parts(l.segmentize(5).intersection(box)):
            if g.geom_type != "LineString": continue
            C = np.array(g.coords)
            for a, b in zip(C, C[1:]):
                d = b - a; L = math.hypot(*d)
                if L < .1: continue
                n = np.array([-d[1], d[0]]) / L; m = (a + b) / 2
                f = [quays.front.contains(Point(m + n * e)) for e in (.15, -.15)]
                if f[0] == f[1] and water.distance(Point(m)) < .6: w = [water.distance(Point(m + n * e)) for e in (.3, -.3)]; f = [w[0] < w[1], w[1] < w[0]]  # it stands in the water, or as good as
                if f[0] != f[1]: o.append((a, b) if f[1] else (b, a))
    return o


def reclaim(lines, water):
    """Land up to a wall of the city that stands out in the water as the map has it: the wall is surveyed, the shore is drawn by hand."""
    o = []; shore_ = water.boundary; shapely.prepare(water)
    for l in lines:
        P = np.array(l.segmentize(2).coords); p = shapely.points(P); q = np.array([x.coords[1] for x in shapely.shortest_line(p, shore_)]); d = np.hypot(*(q - P).T); wet = shapely.contains(water, p) & (d < 8)
        for k in range(len(P) - 1):
            if wet[k] and (wet[k + 1] or d[k + 1] < 8) or wet[k + 1] and d[k] < 8: o.append(MultiPoint([P[k], P[k + 1], q[k + 1], q[k]]).convex_hull.buffer(.05, join_style=2))
    if not o: return water
    left = list(areas(safe(shapely.difference, water, unary_union(o)))); big = max(g.area for g in left); return unary_union([g for g in left if g.area > 60 or g.area == big])


def beside(lines, roads):
    """Ditches a map has under the edge of the asphalt they run along, moved out beside it. What crosses the street stays. lines: (line, width); roads: (line, half its width)."""
    t = STRtree([r for r, _ in roads]); o = []; n = 0
    for l, w in lines:
        C = np.array(l.segmentize(4).coords); D = np.zeros_like(C); u = np.gradient(C, axis=0) if len(C) > 1 else C * 0; u /= np.maximum(np.hypot(*u.T), 1e-6)[:, None]
        for i, k in zip(*t.query(shapely.points(C), predicate="dwithin", distance=16)):
            r, hw = roads[k]; p = Point(C[i]); s = r.project(p); c = np.array(r.interpolate(s).coords[0]); a, b = (np.array(r.interpolate(max(0, min(r.length, s + e))).coords[0]) for e in (-2, 2)); v = C[i] - c; d = math.hypot(*v); need = hw + w / 2 + 5
            if d >= need or d < .3 or abs((b - a) @ u[i]) < .85 * math.dist(a, b) or s < .01 or s > r.length - .01: continue
            m = v / d * (need - d)
            if math.hypot(*m) > math.hypot(*D[i]): D[i] = m
        if not D.any(): o.append((l, w)); continue
        n += 1; k = np.ones(5) / 5; far = np.hypot(*D.T); S_ = np.column_stack([np.convolve(np.pad(D[:, j], 2, "edge"), k, "valid") for j in (0, 1)]); D = np.where((far > 0)[:, None] & (np.hypot(*S_.T) < far)[:, None] & (np.hypot(*S_.T) > .6 * far)[:, None], D, S_)
        D[0] = D[-1] = 0; o.append((LineString(C + D).simplify(.1), w))
    print(f"  {n} creeks and ditches moved out from under the edge of a street"); return o


def spans(E, xy):
    """Which piece of a path over water is there in truth: over a creek any, over a river what the map calls a bridge."""
    l = [LineString([xy(g["lat"], g["lon"]) for g in q["geometry"]]) for q in E if q["type"] == "way" and len(q.get("geometry", [])) > 1 and q.get("tags", {}).get("highway") in ("footway", "path", "cycleway", "pedestrian", "track") and q["tags"].get("bridge") not in (None, "no")]
    t = STRtree(l); return lambda g: g.area < 90 or len(t.query(g, predicate="intersects")) > 0


def culverts(E, xy, wide, near):
    """Where a creek goes into a pipe: the place, the way into it, how wide the creek is. E: elements of the map. near(p): a street or a lot about and no other water? Then a creek
    that just ends does so in a drain, and one that just begins comes out of one."""
    end = {}; W = [q for q in E if q["type"] == "way" and "waterway" in q.get("tags", {}) and len(q.get("geometry", [])) > 1]; meets = Counter(n for q in W for n in set(q["nodes"]))
    lines = [LineString([xy(g["lat"], g["lon"]) for g in q["geometry"]]) for q in W]; at = STRtree(lines)
    for q in E:
        t = q.get("tags", {})
        if q["type"] != "way" or t.get("waterway") not in ("stream", "river", "canal") or t.get("tunnel") in (None, "no"): continue
        p = [xy(g["lat"], g["lon"]) for g in q["geometry"]]
        for a, b, n in ((p[0], p[1], q["nodes"][0]), (p[-1], p[-2], q["nodes"][-1])): end[n] = (a, b)
    o = []
    for q in E:
        t = q.get("tags", {})
        if q["type"] != "way" or t.get("waterway") not in ("stream", "canal") or t.get("tunnel") not in (None, "no"): continue
        for n in (q["nodes"][0], q["nodes"][-1]):
            if n in end:
                (a, b) = end[n]; d = math.dist(a, b) or 1; o.append((a, ((b[0] - a[0]) / d, (b[1] - a[1]) / d), wide(q)))
            elif meets[n] == 1:
                p = [xy(g["lat"], g["lon"]) for g in q["geometry"]]; a, b = (p[0], p[1]) if n == q["nodes"][0] else (p[-1], p[-2]); d = math.dist(a, b) or 1
                if near(a) and all(W[k]["id"] == q["id"] for k in at.query(Point(a), predicate="dwithin", distance=6)): o.append((a, ((a[0] - b[0]) / d, (a[1] - b[1]) / d), wide(q)))
    return o


def behind(p, u, w, water):
    """The land a pipe goes into, wider the further back: a ravine ends at its mouth and does not reach round it, or the mouth would stand on a hill of its own. Not where there is water again."""
    n = (-u[1], u[0]); h = w / 2 + 1.3; at = lambda a, b: (p[0] + u[0] * a + n[0] * b, p[1] + u[1] * a + n[1] * b); ahead = Polygon([at(1, -45), at(1, 45), at(60, 45), at(60, -45)])
    g = Polygon([at(0, -h), at(0, h), at(28, h + 20), at(28, -h - 20)]).difference(safe(shapely.intersection, water, ahead).buffer(9)); return max(areas(g), key=lambda q: -q.distance(Point(at(2, 0))), default=Polygon())


def head(p, u, w):
    """The ground a head wall holds, and the wall as drawn: its opening to the left."""
    n = (-u[1], u[0]); h = w / 2 + 1.3; at = lambda a, b: (p[0] + u[0] * a + n[0] * b, p[1] + u[1] * a + n[1] * b)
    return Polygon([at(0, -h), at(0, h), at(4, h), at(4, -h)]), (at(0, h), at(0, -h))
