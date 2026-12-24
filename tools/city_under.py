"""Streets that dip below railway tracks: which ones, how deep and how far. The land stays as it is; the game (src/underpass.h) lowers the street out of it between two walls and lays a lid over it.
And railways below a street without a bridge on the map, as at Hale and Trafalgar Street: there the track is the one mapped as a tunnel (Bore).
Used by tools/city_bake.py."""
import math
from collections import defaultdict

import numpy as np
import shapely
from shapely import STRtree
from shapely.geometry import LineString, Point, Polygon

STEP = 2.0             # metres between stations of the cut
FREE, LID = 4.4, .8    # height below the lid where no sign tells, and how thick it is
WALK, WALL = 2.2, .3   # width of the pavement in it, and of its walls; as in src/underpass.h
GRADE = .055           # mean steepness of the ways down where there is room
DOWN = 56              # and the least they get: the lid begins later than the map says, though before the first track
APART = .4             # metres the two halves of a divided street are moved aside in it
yes = lambda t, k: t.get(k) not in (None, "no", "building_passage")


def dips(el, xy, drive, known):
    """Ids of streets mapped as tunnels under a track, and the places where one keeps its height and runs through the bank of the track, which the city's file says with an "arch": {id of the rail way: [where]}"""
    line = lambda q: LineString([xy(g["lat"], g["lon"]) for g in q["geometry"]])
    W = [(q, line(q)) for q in el if q["type"] == "way" and len(q.get("geometry", [])) > 1 and "tags" in q]
    rail = [(q, l) for q, l in W if q["tags"].get("railway") in ("rail", "light_rail") and not yes(q["tags"], "tunnel")]
    t = STRtree([l for _, l in rail]); cut, bank = set(), defaultdict(list)
    for q, l in W:
        if q["tags"].get("highway") in drive and known.get(q["id"], {}).get("open"): cut.add(q["id"])
        if q["tags"].get("highway") not in drive or not yes(q["tags"], "tunnel"): continue
        for k in t.query(l, predicate="crosses"):
            r, m = rail[k]; p = l.intersection(m).representative_point()
            if known.get(q["id"], {}).get("kind") == "arch": bank[r["id"]].append((p.x, p.y))
            else: cut.add(q["id"])
    return cut, bank


class Cut:
    def __init__(s, axis, half, lid, roads, over, known):
        """axis: line along the middle of the street. half: of its carriageway. lid: from and to, metres along. over: roads on the lid (index, from, to)."""
        s.axis, s.R, s.lid, s.roads, s.over, s.known = axis, half, lid, roads, over, known; s.open = bool(known.get("open"));  # open: no lid, the tracks cross on a bridge
        s.W = half + WALK
        n = max(2, round(axis.length / STEP)); s.t = np.linspace(0, axis.length, n + 1); s.p = np.array([axis.interpolate(v).coords[0] for v in s.t])
        d = np.gradient(s.p, axis=0); d /= np.hypot(*d.T)[:, None]; s.n = np.column_stack([-d[:, 1], d[:, 0]]); s.d = np.zeros(n + 1)

    def side(s, o): return s.p + s.n * o
    def area(s, w): return Polygon([*s.side(w), *s.side(-w)[::-1]]).buffer(0)

    def sink(s, at, roads):
        """How the street runs, once the land is final. at(x, z): the land. Where it comes from a bridge and still lies above the land it is raised, not dug."""
        def up(p): r = roads[min(s.roads, key=lambda i: LineString(roads[i]["p"]).distance(p))]; l = LineString(r["p"]); return 0.0 if max(r["h"]) < .03 else float(np.interp(l.project(p), [l.project(Point(q)) for q in r["p"]], r["h"]))
        g = np.array([at(*s.side(o).T) for o in (-s.W, 0, s.W)]); free = s.known.get("free", FREE); a, b = s.lid; on = (s.t >= a - STEP) & (s.t <= b + STEP); top = g.min(0) - LID - free
        k = np.polyfit(s.t[on], top[on], 1) if on.sum() > 2 else (0, top[on].min()); k = (float(np.clip(k[0], -.02, .02)), 0); base = k[0] * s.t; base += (top - base)[on].min()
        if s.open: base = np.full(len(s.t), min(s.ty) - 1.0 - free)  # 1: DECK in city_rail.py
        def ease(t, f=.25):  # down at an even slope, begun and ended gently
            t = np.clip(t, 0, 1); q = 1 / (1 - f)
            return np.where(t < f, q * t * t / (2 * f), np.where(t > 1 - f, 1 - q * (1 - t) ** 2 / (2 * f), q * (t - f / 2)))
        f = .15 if s.open else .25; w = np.minimum(ease(s.t / max(1, a - 1), f), ease((s.t[-1] - s.t) / max(1, s.t[-1] - b - 1), f)); end = np.where(s.t < (a + b) / 2, g[1][0] + up(s.axis.interpolate(0)), g[1][-1] + up(s.axis.interpolate(s.axis.length)))
        y = end + (base - end) * w; s.d = np.clip(g[1] - y, 0, None); s.d[[0, -1]] = 0; over = np.clip(y - g[1], 0, None); s.y = np.where(over > .05, y, g[1] - s.d)
        for r in (roads[i] for i in s.roads):
            if max(r["h"]) < .03: continue
            t = [s.axis.project(Point(q)) for q in r["p"]]; r["h"] = [float(np.interp(v, s.t, np.where(over > .05, over, 0))) if .5 < v < s.axis.length - .5 else h for v, h in zip(t, r["h"])]
        s.steep = float(np.abs(np.diff(s.y) / np.diff(s.t)).max())

    def under(s, i, p): return not s.open and i in s.roads and s.lid[0] <= s.axis.project(Point(p)) <= s.lid[1]

    def look(s):
        f = lambda *v: ",".join(f"{q:.2f}" for q in v)
        o = {"type": "cut", "axis": ";".join(f(*p, d) for p, d in zip(s.p, s.d)), "half": f"{s.R:.2f}", "lid": f(*s.lid) if not s.open else "0,0", "free": s.known.get("free", FREE)}
        if s.over: o["over"] = ";".join(f(a, b) for _, a, b in s.over)
        return {**{k: v for k, v in s.known.items() if k not in ("ways", "note", "kind", "open", "deep")}, **o}


HEAD, RISE, ROOM = 5.6, .05, 5.0  # free height over a track, how fast a street comes down from the lid, and from the outer track to the wall
APPROACH, FADE, OUT = 72, 14, 23  # metres of cutting before the lid; of these, how many it begins with gently; a square of the grid, corner to corner


class Bore:
    """A railway in a cutting that runs below the land. The land over the lid is the street's, raised where the track needs it; "axis" carries the height of the floor, not a depth."""
    def __init__(s, ways, R, known):
        P = np.concatenate([R.xy[w["n"]] for w in ways]); m = P.mean(0); u = np.linalg.svd(P - m)[2][0]; u = u * np.sign(u[0] + 1e-9); v = np.array([-u[1], u[0]])
        a, b = np.percentile((P - m) @ u, (0, 100)); a, b = a - APPROACH, b + APPROACH
        near = R.xy[(((q := R.xy - m) @ u) > a) & (q @ u < b) & (np.abs(q @ v) < 14)]; o = (near - m) @ v; m = m + v * (o.min() + o.max()) / 2
        n = round((b - a) / STEP); s.t = np.arange(n + 1) * STEP; s.p = m + u * a + np.outer(s.t, u); s.n = np.tile(v, (n + 1, 1)); s.known, s.u, s.v = known, u, v
        s.R = s.W = known.get("half", float(np.ptp(o)) / 2 + ROOM); s.lid = (float(APPROACH), float(round((b - a - APPROACH) / STEP) * STEP)); s.axis = LineString(s.p); s.free = known.get("free", HEAD)

    def where(s, q): d = np.atleast_2d(q) - s.p[0]; return d @ s.u, d @ s.v
    def box(s, a, b, w): return Polygon([s.p[0] + s.u * t + s.v * o for t, o in ((a, -w), (b, -w), (b, w), (a, w))])
    def area(s, w): return s.box(0, s.lid[0], w).union(s.box(s.lid[1], s.t[-1], w))
    def top(s): return s.box(*s.lid, s.W + WALL)

    def grade(s, R, raw):
        """The track runs straight from before the cutting to behind it: the bank of the street above is no hill on it."""
        e = np.array([float(np.median([raw(*(s.p[0] + s.u * t + s.v * o)) for o in (-4, 0, 4)])) for t in (-10, s.t[-1] + 10)]); s.y = np.interp(s.t, (-10, s.t[-1] + 10), e)
        t, o = s.where(R.xy); k = (t > -10) & (t < s.t[-1] + 10) & (np.abs(o) < s.R); s.on = np.flatnonzero(k); s.to = np.interp(t[k], (-10, s.t[-1] + 10), e)

    def raise_(s, land, nodes, roads):
        """The streets on the lid, and the ways up to them."""
        import heapq
        need = s.y[(s.t >= s.lid[0]) & (s.t <= s.lid[1])].max() + s.free + LID; top = s.top(); L = {}; at = defaultdict(list)
        for i, r in enumerate(roads):
            at[r["n0"]].append((r["n1"], i)); at[r["n1"]].append((r["n0"], i))
        far = {n: 0.0 for i, r in enumerate(roads) if LineString(r["p"]).intersects(top) for n in (r["n0"], r["n1"]) if top.distance(Point(nodes[n][0], nodes[n][2])) < 45}; h = [(0.0, n) for n in far]; s.roads = set()
        for n in far: far[n] = max(0.0, top.distance(Point(nodes[n][0], nodes[n][2])) - OUT)
        h = [(d, n) for n, d in far.items()]; heapq.heapify(h); P, D = [], []
        while h:
            d, n = heapq.heappop(h)
            if d > far[n] or d > 120: continue
            for m, i in at[n]:
                l = LineString(roads[i]["p"]); s.roads.add(i)
                if d + l.length < far.get(m, 1e9): far[m] = d + l.length; heapq.heappush(h, (far[m], m))
        for i in s.roads:
            l = LineString(roads[i]["p"])
            for t in np.arange(0, l.length + 3, 4):
                p = l.interpolate(t); P.append((p.x, p.y)); D.append(0.0 if top.distance(p) < OUT else min(far.get(roads[i]["n0"], 1e9) + t, far.get(roads[i]["n1"], 1e9) + l.length - t))
        P, D = np.array(P), np.array(D); H = land.H; G = 16.0; x0, z0, x1, z1 = top.buffer(150).bounds; s.up = 0.0
        for b in range(int((z0 - land.z0) // G), int((z1 - land.z0) // G) + 1):
            for a in range(int((x0 - land.x0) // G), int((x1 - land.x0) // G) + 1):
                q = np.array((land.x0 + a * G, land.z0 + b * G)); d = np.hypot(*(P - q).T); k = d < 20; e = max(0.0, top.distance(Point(q)) - OUT)
                y = max(need - .4 * e, float((need - RISE * D[k] - .4 * np.maximum(0, d[k] - 14)).max()) if k.any() else -1e9)
                if y > H[b, a]: s.up = max(s.up, y - H[b, a]); H[b, a] = y

    def track(s, xy, h, g):
        """Heights of points of the track against the land: at the floor from the first station of the cutting, as they were outside it. The land there may have been raised for a street."""
        t, o = s.where(xy); return np.where((t >= 0) & (t <= s.t[-1]) & (np.abs(o) < s.R), np.interp(t, s.t, s.y) - g, h)

    def bed(s, lines):
        """Gravel lies between the tracks, some way past the ends of the cutting as well."""
        b = s.box(-60, s.t[-1] + 60, s.R + 3); g = shapely.unary_union([l.intersection(b).buffer(4.4, cap_style=2) for l in lines if l.intersects(b)]).buffer(-2.4).difference(s.top()); return s.area(s.R).union(g)

    def look(s):
        f = lambda *v: ",".join(f"{q:.2f}" for q in v)
        return {**{k: v for k, v in s.known.items() if k not in ("ways", "note", "half", "kind", "free")}, "type": "cut", "bore": 1, "axis": ";".join(f(*p, y) for p, y in zip(s.p, s.y)), "half": f"{s.R:.2f}", "lid": f(*s.lid), "fade": FADE}


class Wall:
    """A bank between two streets that a wall holds, too steep for the grid of the land. The land slopes from its top to a line behind the lower street; from there to the wall the ground is level across,
    as high as it is on that line. In the game it is a cutting without a lid (Bore), whose other side has no wall as it lies as high as the land.
    line: the wall. wide: metres from it to that line, to the right of its direction (east of south), below 0 to the left."""
    def __init__(s, q):
        l = LineString(q["line"]); s.known = q; s.R = s.W = abs(q["wide"]) / 2; n = max(2, round(l.length / STEP)); g = math.copysign(1, q["wide"])
        p = np.array([l.interpolate(t).coords[0] for t in np.linspace(0, l.length, n + 1)])
        for _ in range(8): p[1:-1] = (p[:-2] + 2 * p[1:-1] + p[2:]) / 4  # its bends
        def side(p, o): d = np.gradient(p, axis=0); d /= np.hypot(*d.T)[:, None]; return p + np.column_stack([-d[:, 1], d[:, 0]]) * o
        s.line, s.p, s.foot = LineString(p), side(p, g * s.R), side(p, g * 2 * s.R); s.axis = LineString(s.p); s.t = np.array([s.axis.project(Point(v)) for v in s.p]); s.box = Polygon([*p, *s.foot[::-1]]).buffer(0); s.core = Polygon([*p[7:-7], *s.foot[-8:6:-1]]).buffer(0); s.y = np.zeros(n + 1); s.over = []

    def told(s, g):
        """What was measured, by points: where and how high the land has to lie, and how much that counts. g: a row of "wall" out of city_levels.py each."""
        a, u = LineString(g[:, :2]), np.linspace(0, 1, len(s.p)); t = np.array([a.project(Point(p), normalized=True) for p in g[:, :2]]); up = lambda k: np.interp(u, t, g[:, k]); top = np.array([s.line.interpolate(v, normalized=True).coords[0] for v in u]); d = (top - s.foot) / (2 * s.R)
        w = np.clip(np.minimum(s.t, s.t[-1] - s.t) / 20, .1, 1); return [(p, up(k), w) for p, k in ((top, 2), (top + d * 4, 2), (s.foot, 3), (s.foot + d * 2, 3))]

    def settle(s, at): s.y = np.asarray(at(*s.foot.T), float)

    def floor(s, x, z, y):
        """The ground at points, where the land is y."""
        p = shapely.points(np.column_stack([np.ravel(x), np.ravel(z)])); k = shapely.contains(s.box, p); o = np.array(np.ravel(y), float)
        if k.any(): t = shapely.line_locate_point(s.axis, p[k]); f = np.clip(np.minimum(t, s.axis.length - t) / FADE, 0, 1); o[k] += (np.interp(t, s.t, s.y) - o[k]) * f
        return o.reshape(np.shape(y))

    def cross(s, l, hw):
        """Whether the line of a road leaves it: there it has no railing."""
        if not l.intersects(s.line): return False
        a = s.axis.project(l.intersection(s.line).representative_point()); s.over.append((a - hw - .4, a + hw + .4)); return True

    def look(s):
        f = lambda *v: ",".join(f"{q:.2f}" for q in v)
        return {**{k: v for k, v in s.known.items() if k not in ("name", "line", "wide", "note")}, "type": "cut", "bore": 1, "axis": ";".join(f(*p, y) for p, y in zip(s.p, s.y)), "half": f"{s.R:.2f}", "lid": "0,0", "fade": FADE, **({"over": ";".join(f(*q) for q in s.over)} if s.over else {})}


def bores(R, roads, known):
    """One for every place where tracks mapped as tunnels pass under a street that is no bridge."""
    L = STRtree([LineString(r["p"]) for r in roads if not r["bridge"] and not r["tunnel"]]); left = [w for w in R.way if w["tunnel"] and len(L.query(w["line"], predicate="intersects"))]; o = []
    while left:
        g = [left.pop()]
        for w in list(left):
            if g[0]["line"].distance(w["line"]) < 20: g.append(w); left.remove(w)
        for w in g: w["bore"] = True
        o.append(Bore(g, R, next((w["known"] for w in g if w["known"]), {}))); o[-1].gravel = o[-1].bed([w["line"] for w in R.way])
    return o


def plan(nodes, roads, R, known):
    """The cuts. A road that dips carries "dip": the way it comes from and where that begins and ends, which are the portals as mapped. R: the tracks. known(way): what is known of its look."""
    at = defaultdict(list); L = [LineString(r["p"]) for r in roads]
    for i, r in enumerate(roads): at[r["n0"]].append(i); at[r["n1"]].append(i)
    def chain(i):  # the street as one line, on both sides as far as the next junction
        p, own = list(roads[i]["p"]), [i]; stop = []
        for _ in range(2):
            p.reverse(); own.reverse(); e = roads[own[-1]]; n = min((e["n0"], e["n1"]), key=lambda n: math.dist((nodes[n][0], nodes[n][2]), p[-1]))
            while len(at[n]) == 2:
                j = next(k for k in at[n] if k != own[-1])
                if j in own or roads[j]["bridge"]: break
                q = roads[j]["p"]; f = roads[j]["n0"] == n; p += (q if f else q[::-1])[1:]; own.append(j); n = roads[j]["n1"] if f else roads[j]["n0"]
            stop.append((max((roads[k]["hw"] for k in at[n] if k != own[-1]), default=0) + 6) if len(at[n]) > 2 else 4)
        return LineString(p), own, stop  # after two turns it runs as it began; stop: [before its start, before its end]
    tree = STRtree([LineString(R.xy[w["n"]]) for w in R.way]); done, o = set(), []
    for i, r in enumerate(roads):
        if i in done or not r.get("dip"): continue
        A, own, stop = chain(i); twins = []; open_ = bool(known(r["dip"][0]).get("open"))
        for j, q in enumerate(roads):  # the other half of the street in the same cut
            if j == i or not q.get("dip") or j in own or q["name"] != r["name"] or L[j].distance(L[i]) > 16: continue
            twins.append(chain(j))
        if open_:  # of its pieces the one the tracks cross; and the cut ends before the junctions of either half
            twins.sort(key=lambda q: -sum(q[0].intersects(l) for l in tree.geometries)); ends_ = []
            for B, _, st in twins[:1]: ends_ = sorted((A.project(Point(p)), v) for p, v in ((B.coords[0], st[0]), (B.coords[-1], st[1])))
            if ends_: stop = [max(stop[0], ends_[0][0] + ends_[0][1]), max(stop[1], A.length - ends_[1][0] + ends_[1][1])]
        if not twins and r["b"] and not open_:  # room for the piers
            for k in own: roads[k]["mid"] = max(roads[k]["mid"], .5)
        halves = [(A, own, stop), *twins[:1]]; done |= {k for _, w, _ in halves for k in w}
        ends = sorted(A.project(Point(q)) for q in r["dip"][1:]); tr = [A.project(A.intersection(tree.geometries[k]).representative_point()) for k in tree.query(A, predicate="intersects")]
        tr = [t for t in tr if ends[0] - 25 < t < ends[1] + 25]
        if not tr: continue
        if open_: ends = [min(tr), max(tr)]
        lid = [min(min(tr) - 4, min(ends)), max(max(tr) + 4, max(ends))]
        over = []
        for k, q in enumerate(roads):
            if any(k in w for _, w, _ in halves) or q["bridge"] or not L[k].crosses(A): continue
            c = A.project(A.intersection(L[k]).representative_point())
            if min(tr) - 60 < c < max(tr) + 60: over.append((k, c - q["hw"] - .2, c + q["hw"] + .2)); lid = [min(lid[0], c - q["hw"] - 2.6), max(lid[1], c + q["hw"] + 2.6)]
        a, b = stop[0], A.length - stop[1]
        if not open_: lid[0] = min(max(lid[0], a + DOWN), min(tr) - 4); lid[1] = max(min(lid[1], b - DOWN), max(tr) + 4)
        a, b = max(a, lid[0] - 5 / GRADE), min(b, lid[1] + 5 / GRADE)
        P = []
        for t in np.arange(a, b + STEP, STEP):  # half way between the halves
            p = np.array(A.interpolate(min(t, b)).coords[0]); q = [p] + [np.array(B.interpolate(B.project(Point(p))).coords[0]) for B, _, _ in halves[1:]]; P.append(np.mean(q, 0))
        P = LineString(P).simplify(.12); half = 0
        for B, w, _ in halves if twins and not open_ else ():  # and room for the piers between two halves
            def out(p):
                t = P.project(Point(p)); m = P.interpolate(t); v = APART * float(np.clip(min(t, P.length - t) / 20, 0, 1)) / max(.1, m.distance(Point(p)))
                return p[0] + (p[0] - m.x) * v, p[1] + (p[1] - m.y) * v
            for k in w: L[k] = LineString([out(p) for p in L[k].segmentize(20).coords]); roads[k].update(p=list(L[k].coords), h=[0.0] * len(L[k].coords))
            for n in {roads[k][e] for k in w for e in ("n0", "n1")}: nodes[n][0], nodes[n][2] = out((nodes[n][0], nodes[n][2]))
        for B, w, _ in halves:
            for k in w:
                for t in np.arange(0, L[k].length, 4):
                    e = L[k].interpolate(t); s_ = P.project(e)
                    if 2 < s_ < P.length - 2 and (open_ or lid[0] - 30 < s_ + a < lid[1] + 30): half = max(half, P.distance(e) + roads[k]["hw"] + roads[k].get("edge", 0))
        o.append(Cut(P, half + .15, (lid[0] - a, lid[1] - a), [k for _, w, _ in halves for k in w], [(k, u - a, v - a) for k, u, v in over], known(r["dip"][0])))
        o[-1].tr = [t - a for t in tr]
    return o
