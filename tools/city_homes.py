"""Houses for sale: picks some of a city's houses that rooms fit into, spread over all of it, and says what the game needs to lay the rooms out (src/kit_homes.inc).
Listings are made up: no real offer, price, photo or street number goes into the pack. "homes" in tools/cities/<name>.json holds what a square foot costs where."""
import math
from shapely import STRtree
from shapely.geometry import Point, Polygon, LineString

WALL = .3    # thickness of the outer walls
STOREY = 3.0
GARAGE = 5.9  # along the front wall, and as deep; townHouse() draws its door at .7 to 5.6


def fits(poly, main):
    """Rooms behind the front wall: where the door is, the way in, and how far they go in, to the left and to the right of it. None if they do not fill the house."""
    P = list(poly.exterior.coords)[:-1]; n = len(P)
    a, b = P[(main + 1) % n], P[main]; w = math.dist(a, b)
    if not 7.6 <= w <= 13.6 or abs(w - 9) < .1: return None  # at 9 m the game may decide otherwise about the garage
    r = ((b[0] - a[0]) / w, (b[1] - a[1]) / w); i = (-r[1], r[0])
    at = lambda s, t: (a[0] + r[0] * s + i[0] * t, a[1] + r[1] * s + i[1] * t)
    if not poly.contains(Point(at(w / 2, .5))): i = (-i[0], -i[1])
    room = poly.buffer(-(WALL - .06), join_style=2); N = 13.4
    while N > 8 and not room.contains(Polygon([at(WALL, WALL), at(w - WALL, WALL), at(w - WALL, N), at(WALL, N)])): N -= .2
    if N <= 8 or N > 13.3 or w * N < .84 * poly.area: return None  # too shallow, too deep, or more house than rooms
    dx = w * .62 if w > 9 else w * .5
    return dict(w=w, N=round(N, 2), L=round(dx - WALL, 2), R=round(w - WALL - dx, 2), door=at(dx, 0), out=(-i[0], -i[1]), garage=int(w > 9), rect=[at(s, t) for s in (WALL, w / 2, w - WALL) for t in (0, N / 2, N)])


def suits(f, floors):
    if f["garage"]: return f["w"] >= (12.4 if floors > 1 else 11.2) and f["N"] >= 10.4
    return f["w"] >= 8.7 if floors > 1 else f["N"] >= 8.4


def pick(c, B, roads, busy, HOUSE, rnd, barriers, trees, count=150):
    """barriers: fences, hedges and low walls, none of which may stand between the door and the street. trees: the crown of one too near would grow in at a window; and where none are known the baker plants some, nobody knows where. Changes B: a storey is as high as a room there, and none of them is of the old kind, which has its door elsewhere. Returns things of type "home"."""
    cfg = c.cfg.get("homes")
    if not cfg: return []
    lines = [LineString(r["p"]) for r in roads]; rt = STRtree(lines); bt = STRtree([b[0] for b in B]); wt = STRtree(barriers); tt = STRtree(trees)
    fit = []
    for k, b in enumerate(B):
        if b[1] & 63 != HOUSE or b[10] or k in busy or not 75 < b[0].area < 190 or b[3] not in (1, 2): continue
        f = fits(b[0], b[6])
        if not f or not (suits(f, 1) or suits(f, 2)): continue
        d, o = f["door"], f["out"]; base = c.base[b[8], b[9]]
        if max(float(c.land.at(*p)) for p in f["rect"]) > base + .25: continue  # no lawn on the floor
        step = [float(c.land.at(d[0] + o[0] * t, d[1] + o[1] * t)) - base for t in (1.8, 4)]
        if not -.2 < step[0] < .15 or abs(step[1]) > .8: continue
        near = [i for i in rt.query(Point(d).buffer(26)) if lines[i].distance(Point(d)) < 26 and roads[i]["name"]]
        front = [i for i in near if roads[i]["rank"] >= 3 and not roads[i]["bridge"] and (lambda q: (q.x - d[0]) * o[0] + (q.y - d[1]) * o[1] > .8 * q.distance(Point(d)))(lines[i].interpolate(lines[i].project(Point(d))))]
        if not front: continue
        lawn = Polygon([(d[0] + o[0] * t - o[1] * s, d[1] + o[1] * t + o[0] * s) for t, s in ((.3, -3), (.3, 3), (6, 3), (6, -3))])
        if any(i != k and B[i][0].intersects(lawn) for i in bt.query(lawn)): continue
        way = LineString([(d[0] + o[0] * t, d[1] + o[1] * t) for t in (.2, 9)]).buffer(1.2)
        if len(wt.query(way, predicate="intersects")): continue
        if trees and (len(tt.query(b[0], predicate="dwithin", distance=4.5)) or not len(tt.query(b[0], predicate="dwithin", distance=60))): continue
        road = min(front, key=lambda i: lines[i].distance(Point(d)))
        fit.append((k, f, roads[road]["name"]))
    size = 2400.0
    while True:  # one to a square, so that there is one near wherever he drives
        cell = {}
        for q in fit: cell.setdefault((math.floor(q[1]["door"][0] / size), math.floor(q[1]["door"][1] / size)), []).append(q)
        if len(cell) >= count or size < 300: break
        size *= .95
    di = [(d[0], *c.xy(d[1], d[2])) for d in c.cfg.get("districts", [])]; area = dict(map(tuple, cfg["areas"]))
    o = []; tally = {}
    for g, l in sorted(cell.items())[:: max(1, len(cell) // count)]:
        # the kinds take turns: bungalow or two storeys, with and without a garage
        k, f, street, n = min(((*q, n) for q in l for n in (1, 2) if suits(q[1], n)), key=lambda q: (tally.get((q[3], q[1]["garage"]), 0), q[3] != B[q[0]][3], rnd(B[q[0]][4], 7)))  # how many storeys was a guess
        b = B[k]; tally[n, f["garage"]] = tally.get((n, f["garage"]), 0) + 1
        B[k] = (b[0], b[1] & 63 if b[1] >> 6 == 1 else b[1], n * STOREY + .4, n, *b[4:11], b[11] + "home=1\n")
        d = min(di, key=lambda q: math.dist(q[1:], f["door"]))[0]
        foot = area.get(d, cfg["usual"]) * (.88 + .24 * rnd(b[4], 3))
        o.append({"type": "home", "m": list(f["door"]), "face": math.degrees(math.atan2(f["out"][1], f["out"][0])) + 90, "up": round(c.base[b[8], b[9]], 2), "depth": f["N"], "left": f["L"], "right": f["R"],
                  "floors": n, "garage": f["garage"], "street": street.upper(), "area": d, "foot": round(foot), "seed": b[4]})
    print("  houses for sale:", len(o), "of", len(fit), "that rooms fit into, one to", round(size), "m;", {f"{'two storeys' if a > 1 else 'bungalow'}{', garage' if g else ''}": n for (a, g), n in sorted(tally.items())}, "dearest and cheapest foot", max(q["foot"] for q in o), min(q["foot"] for q in o))
    return o
