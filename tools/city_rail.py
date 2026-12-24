"""Railways: how high each track lies, so that streets pass below its bridges and cross it level elsewhere. Used by tools/city_bake.py."""
import math
from collections import defaultdict
import numpy as np, shapely
from shapely.geometry import LineString, Point
from shapely import STRtree

GRADE, STEP = .015, 4.0      # steepest way up to a bridge, unless a level crossing leaves no room; metres between points
ROOM, DECK = 4.4, 1.0        # free height below a bridge where no sign tells, and how thick it is
BEAM = 2.5                   # and no girder is deeper than this below its track
FADE = 250                   # how far along the track the land is corrected beyond what was measured
SIDE = 3.5                   # of a street beside its asphalt: its pavement
HALF = 6                     # half a bridge the map does not have
FAR = 45                     # from a street that dips below the track the ground is the track's; nearer the game builds the bank


def split(i, p, t, at):
    """The way, or its pieces with a short bridge at each of these places."""
    from shapely.ops import substring
    if not at: yield i, p, t; return
    l = LineString(p); a = 0; q = lambda g: [tuple(v) for v in g.coords]
    for d in sorted(l.project(Point(v)) for v in at):
        yield i, q(substring(l, a, d - HALF)), t; yield i, q(substring(l, d - HALF, d + HALF)), {**t, "bridge": "made"}; a = d + HALF
    yield i, q(substring(l, a, l.length)), t


class Rails:
    def __init__(s, ways, known, banks={}):
        """ways: (id, points, tags). known: what is known of a bridge, by the id of its way. banks: places by way where a street runs through its bank and the map has no bridge: one is cut out there."""
        s.at, s.xy, s.way, s.near = {}, [], [], defaultdict(dict)
        for i, p, t in (q for w in ways for q in split(*w, banks.get(w[0]))):
            l = LineString(p); D = [0.0]
            for a, b in zip(p, p[1:]):
                d = math.dist(a, b); k = max(1, math.ceil(d / STEP)); D += [D[-1] + d * (i + 1) / k for i in range(k)]
            ids = [s.node(q) for q in shapely.get_coordinates(shapely.line_interpolate_point(l, D))]
            ids = [n for i, n in enumerate(ids) if not i or n != ids[i - 1]]
            if len(ids) < 2: continue
            yes = lambda k: t.get(k) not in (None, "no")
            s.way.append(dict(n=ids, line=l, bridge=yes("bridge"), tunnel=yes("tunnel"), made=t.get("bridge") == "made", tags=t, clear=0.0, known=known.get(i, {})))
            for a, b in zip(ids, ids[1:]): d = math.dist(s.xy[a], s.xy[b]); s.near[a][b] = s.near[b][a] = d
        s.xy = np.array(s.xy); s.tree = STRtree(shapely.points(s.xy)); s.over, s.level = defaultdict(list), []

    def node(s, q):
        k = (round(q[0], 1), round(q[1], 1))
        if k not in s.at: s.at[k] = len(s.xy); s.xy.append((float(q[0]), float(q[1])))
        return s.at[k]

    def find(s, x, z): return int(s.tree.nearest(Point(x, z)))

    def meet(s, roads, L, cuts=()):
        """What passes above, below and level. L: lines of the roads."""
        t = STRtree(L); s.under = defaultdict(list); s.dip = []
        for w in s.way:
            if w["tunnel"]: continue
            for i in t.query(w["line"], predicate="intersects"):
                r, p = roads[i], w["line"].intersection(L[i]).representative_point()
                if any(q.under(i, (p.x, p.y)) for q in cuts): s.dip.append((p.x, p.y)); w["bridge"] = False; continue  # it lies on the lid
                if r["tunnel"] and not w.get("made"): continue
                if w["bridge"]: s.under[id(w)].append((i, p.x, p.y))
                elif r["bridge"]: s.over[i].append((p.x, p.y))
                else: s.level.append((p.x, p.y, i))

    def walk(s, start, limit):
        """Metres along the tracks from the nearest of these nodes: {node: (metres, which)}"""
        import heapq
        o = {n: (d, i) for i, (n, d) in enumerate(start)}; h = [(d, n, i) for i, (n, d) in enumerate(start)]; heapq.heapify(h)
        while h:
            d, n, i = heapq.heappop(h)
            if o[n] != (d, i): continue
            for m, e in s.near[n].items():
                if d + e < min(limit, o.get(m, (1e9,))[0] - 1e-6): o[m] = (d + e, i); heapq.heappush(h, (d + e, m, i))
        return o

    def spread(s, known, d):
        """What the land is wrong by at the tracks that were measured, d, carried on along the others: less and less, over some FADE metres."""
        import scipy.sparse as sp
        from scipy.sparse.linalg import spsolve
        a, b, e = np.array([(a, b, e) for a, m in s.near.items() for b, e in m.items()]).T; a, b = a.astype(int), b.astype(int); k = 1 / np.maximum(e, .5); N = len(s.xy)
        own = np.bincount(a, e, N) / 2 / FADE ** 2; A = sp.diags(np.bincount(a, k, N) + own + 1e-9) - sp.coo_matrix((k, (a, b)), (N, N)); A = A.tocsr(); f = ~known; o = np.where(known, d, 0.0)
        o[f] = spsolve(A[f][:, f].tocsc(), -A[f][:, known] @ d[known]); return o

    def profile(s, raw, road, bores=(), levels=None, dug=()):
        """raw(x, z): the land as surveyed. road(i, x, z): height of road i there. levels: tracks measured near bridges (city_hills.Levels). dug: streets that dip under a bridge."""
        N = len(s.xy); Y = np.asarray(raw(s.xy[:, 0], s.xy[:, 1]), float); find = s.find
        def straight(w): a, b = Y[w["n"][0]], Y[w["n"][-1]]; Y[w["n"]] = np.linspace(a, b, len(w["n"]))
        cut = s.walk([(find(*p), 0.0) for l in [*s.over.values(), s.dip] for p in l], 60)  # the bank of the road above is no hill on the track, and the street that dips no hollow
        for w in s.way:
            v = np.array([n not in cut for n in w["n"]])
            if v.any() and not v.all(): k = np.arange(len(v)); q = np.array(w["n"]); Y[q[~v]] = np.interp(k[~v], k[v], Y[q[v]])
        for g in bores: g.grade(s, raw); Y[g.on] = g.to
        m = np.array([levels.at("track", Point(p), 9) for p in s.xy]) if levels and levels.track else np.zeros((N, 2)); known = m[:, 1] > .9
        spans = [w for w in s.way if w["bridge"]]
        pin = {find(x, z): road(i, x, z) for x, z, i in s.level}; pn, pv = np.array(list(pin), int), np.array(list(pin.values()))
        if known.any(): Y += s.spread(known, m[:, 0] - Y)
        for w in spans: straight(w)
        a, b = np.array([(a, b) for a, m in s.near.items() for b in m]).T; deg = np.bincount(a, minlength=N)
        for _ in range(160):  # about 40 m each way
            if len(pn): Y[pn] = pv
            Y[known] = m[known, 0]
            Y = Y * .5 + .5 * np.bincount(a, Y[b], N) / np.maximum(deg, 1)
        if len(pn): Y[pn] = pv
        for g in bores: Y[g.on] = g.to
        Y[known] = m[known, 0]
        up = []
        for w in spans:
            straight(w); need = -1e9; w["clear"] = 0.0
            if s.under[id(w)] and m[w["n"], 1].min() > .9:  # nothing to guess: low bridges and arches keep the height their signs tell, others as far as a beam can be deep
                free = w["known"].get("free", ROOM); gap = min(float(Y[find(x, z)]) - road(i, x, z) for i, x, z in s.under[id(w)]) if s.under[id(w)][0][0] not in dug else free + DECK
                deck = max(DECK, gap - free) if free < 3.2 or w["known"].get("kind") == "arch" else min(max(DECK, gap - free), BEAM); w["clear"] = gap - deck; w["known"] = {**w["known"], "deck": round(deck, 2)}; continue
            for i, x, z in s.under[id(w)]:
                w["clear"] = w["known"].get("free", ROOM)
                need = max(need, road(i, x, z) + w["clear"] + DECK)
            up += [(n, need) for n in w["n"] if need > Y[n] or need > -1e8]
        stay = s.walk([(int(n), 0.0) for n in pn], 600)
        for lift in sorted({round(v, 2) for _, v in up}):  # bridges of one height together, each spreads its bank along the track
            src = [(n, 0.0) for n, v in up if round(v, 2) == lift]; hold = {n for n, _ in src}
            for n, (d, _) in s.walk(src, 500).items():
                v = lift - d * GRADE
                if n not in hold and n in stay: v = min(v, Y[n] + .06 * stay[n][0])
                if m[n, 1] < .5: Y[n] = max(Y[n], v)
        s.Y = Y; dip = [(x, z) for l in s.under.values() for _, x, z in l]
        d = STRtree([Point(p) for p in dip]).query_nearest(shapely.points(s.xy), return_distance=True, all_matches=False)[1] if dip else np.full(N, 1e9)
        s.free = d > FAR
        for w in s.way:
            if w["bridge"] or w["tunnel"]: s.free[w["n"]] = False
        for g in bores: s.free[g.on] = False

    def over_y(s, i): return max(float(s.Y[s.find(*p)]) for p in s.over[i])

    def lay(s, at, roads, bores=()):
        """Heights above the finished ground, below it in a bore. at(x, z): the ground."""
        g = np.asarray(at(s.xy[:, 0], s.xy[:, 1]), float); h = s.Y - g; print(f"  {len(s.way)} tracks, {len(s.level)} level crossings, {sum(bool(v) for v in s.under.values())} bridges over streets, {len(s.over)} below; highest bank {h.max():.1f} m, buried {np.mean(h < -.5):.1%}")
        s.h = np.where(h < .03, 0, h)
        d = np.full(len(s.xy), 1e9)  # metres from the nearest street that crosses level: flush over all of it, and gently up from its edge
        for x, z, i in s.level:
            r = roads[i]; k = s.tree.query(Point(x, z), predicate="dwithin", distance=60); l = LineString(r["p"]); o = np.array([l.distance(Point(s.xy[n])) for n in k]) - r["hw"] - SIDE; d[k] = np.minimum(d[k], o)
            if (up := float(s.h[k][(o < 0) & (np.hypot(*(s.xy[k] - (x, z)).T) < r["hw"] + 12)].max(initial=0))) > .1: print(f"  level crossing with its track {up:.2f} m above the street: {r['name']} at {x:.0f} {z:.0f}")
        s.h = np.minimum(s.h, np.maximum(d, 0) * .04 + np.maximum(d - 10, 0) ** 2 * .02)
        for q in bores: s.h = q.track(s.xy, s.h, g)

    def crossings(s, roads):
        """Where a road crosses one track or several side by side: (x, z, its direction, metres from the first track to the last, half its width)"""
        o = []
        for x, z, i in s.level:
            r = roads[i]; l = LineString(r["p"]); t = l.project(Point(x, z)); a, b = l.interpolate(max(0, t - 3)), l.interpolate(min(l.length, t + 3)); u = np.array([b.x - a.x, b.y - a.y]); u /= max(.01, np.hypot(*u))
            for g in o:
                if r["name"] == g[0] and abs(g[1] @ u) > .9 and math.dist((x, z), g[3]) < 32 and abs((np.array((x, z)) - g[3]) @ (-g[1][1], g[1][0])) < 5: g[2].append((x, z)); break
            else: o.append((r["name"], u, [(x, z)], np.array((x, z)), r["hw"]))
        q = []
        for _, u, P, m, hw in o: v = [(np.array(p) - m) @ u for p in P]; c = m + u * (min(v) + max(v)) / 2; q.append((float(c[0]), float(c[1]), math.atan2(u[1], u[0]), float(max(v) - min(v)), float(hw)))
        return q

    def tracks(s, inside):
        """What the game reads of each: flags (1 bridge), metres free below it, what is known of its look, points with their heights above the ground"""
        for w in s.way:
            if w["tunnel"] and not w.get("bore"): continue
            p = [(s.xy[n][0], float(s.h[n]), s.xy[n][1]) for n in w["n"]]; keep = [inside(q[0], q[2]) for q in p]
            if w["bridge"] or all(keep): run = [p] if all(keep) else []
            else:
                run = [[]]
                for q, k in zip(p, keep): run[-1].append(q) if k else run.append([])
            yield from ((int(w["bridge"]), w["clear"], w["known"], q) for q in run if len(q) > 1)
