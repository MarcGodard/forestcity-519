#!/usr/bin/env python3
"""The buses of a city as its transit agency runs them: every route and branch with the streets it takes, every stop, every trip, out of the agency's open schedule (GTFS).
Writes cities/<name>.bus, a file of its own beside the pack, which src/transit.h reads. A new schedule, or a new bake of the pack, needs just this again (half a minute). tools/bus_check.py compares the result with the schedule, trip by trip and street by street:

  curl -L -o citydata/<name>/gtfs/<any>.zip <address>     London: https://www.londontransit.ca/gtfsfeed/google_transit.zip
  python3 tools/city_transit.py london-on                 says what of the schedule does not fit the streets of the pack, whole list in tools/cities/<name>.bus.txt

The way of a bus is a list of halves of roads (number * 2 + 1 if against its points), so the file belongs to one bake: a stamp over the roads tells, and the game leaves out a file that
is not of its pack. Dates outside of the schedule: src/transit.h takes the same kind of day.
"""
import csv, glob, heapq, io, json, math, os, re, struct, sys, zipfile, zlib
from bisect import bisect_right
from collections import Counter, defaultdict
from multiprocessing import Pool
from city_signs import ROOT, Pack

VERSION = 1
STEP = 15    # metres from one place of the agency's line to the next
REACH = 45   # how far off it a road may lie
CELL = 64
FIX = {"HOSPTIAL": "HOSPITAL", "UNIVERSTIY": "UNIVERSITY", "HIGHBUR ": "HIGHBURY ", "WHANCLIFFE": "WHARNCLIFFE", "WHARNCLIFFFE": "WHARNCLIFFE", "MASVONVILLE": "MASONVILLE", "EXTER ": "EXETER ", "ALDERBROOK": "ALDERSBROOK"}


# ---- the streets ----
class Net:
    """Pieces of streets: the roads of the pack, cut where a lane of a plaza, a campus or a hospital leaves them, and those lanes, which the pack only has as asphalt."""
    def __init__(self, c, lots=(), against=()):
        self.pack = c.roads; self.r = []; self.len = []; self.cum = []; self.grid = defaultdict(list); self.out = defaultdict(list); cuts = defaultdict(list); fresh = len(c.nodes); ids = {}
        size = [sum(math.dist(a, b) for a, b in zip(r["p"], r["p"][1:])) for r in c.roads]; self.size = size; cell = defaultdict(list)
        for i, r in enumerate(c.roads):
            for k, (a, b) in enumerate(zip(r["p"], r["p"][1:])):
                for x in range(int((min(a[0], b[0]) - 25) // CELL), int((max(a[0], b[0]) + 25) // CELL) + 1):
                    for z in range(int((min(a[1], b[1]) - 25) // CELL), int((max(a[1], b[1]) + 25) // CELL) + 1): cell[x, z].append((i, k))
        cum = lambda p: [0] + [sum(math.dist(p[j], p[j + 1]) for j in range(k + 1)) for k in range(len(p) - 1)]
        def hit(x, z):
            best = None
            for i, k in cell.get((int(x // CELL), int(z // CELL)), ()):
                r = c.roads[i]; a, b = r["p"][k], r["p"][k + 1]; l = math.dist(a, b)
                if l < 1e-3 or r["rank"] < 2: continue
                t = max(0, min(l, ((x - a[0]) * (b[0] - a[0]) + (z - a[1]) * (b[1] - a[1])) / l)); d = math.hypot(x - a[0] - (b[0] - a[0]) * t / l, z - a[1] - (b[1] - a[1]) * t / l)
                if d < 25 and (best is None or d < best[0]): best = d, i, cum(r["p"])[k] + t
            return best
        extra = []
        for w in lots:  # their joints: with each other, and with the roads of the pack where the map has a street there
            k0 = 0
            for k, (n, p, st, many) in enumerate(w["n"]):
                if n not in ids and (st or many):
                    h = hit(*p) if st else None
                    if h and 6 < h[2] < size[h[1]] - 6: ids[n] = fresh; cuts[h[1]].append((h[2], fresh)); fresh += 1
                    elif h: ids[n] = c.roads[h[1]]["ends"][h[2] > 6]
                    else: ids[n] = fresh; fresh += 1
                if n not in ids and k in (0, len(w["n"]) - 1): ids[n] = fresh; fresh += 1
                if n in ids and k > k0: extra.append(dict(p=[q[1] for q in w["n"][k0:k + 1]], ends=(ids[w["n"][k0][0]], ids[n]), f=1, b=0 if w["one"] else 1, rank=6, tunnel=0, town=0, name=None, src=None)); k0 = k
        for i, r in enumerate(c.roads):
            at = [(0, r["ends"][0])] + sorted(cuts[i]) + [(size[i], r["ends"][1])]; d = cum(r["p"]) if len(at) > 2 else None
            for (s0, n0), (s1, n1) in zip(at, at[1:]):
                p = r["p"]
                if d:
                    def on(s):
                        k = max(1, min(len(d) - 1, bisect_right(d, s))); t = max(0, min(1, (s - d[k - 1]) / max(1e-6, d[k] - d[k - 1]))); return p[k - 1][0] + (p[k][0] - p[k - 1][0]) * t, p[k - 1][1] + (p[k][1] - p[k - 1][1]) * t
                    q = [on(s0)] + [p[k] for k in range(len(p)) if s0 + .01 < d[k] < s1 - .01] + [on(s1)]
                else: q = p
                self.r.append(dict(r, p=q, ends=(n0, n1), src=(i, s0, s1)))
        self.r += extra
        for i, r in enumerate(list(self.r)):  # a street one way that a bus takes the other way: a lane for it alone
            if not r["src"] or bool(r["f"] & 7) == bool(r["b"] & 7): continue
            p = r["p"] if r["b"] & 7 else r["p"][::-1]; e = r["ends"] if r["b"] & 7 else r["ends"][::-1]
            if any((int(x // 50), int(z // 50)) in against for x, z in p): self.r.append(dict(p=p, ends=e, f=1, b=0, rank=6, tunnel=0, town=0, name=r["name"], src=None))
        for i, r in enumerate(self.r):
            d = [0]
            for a, b in zip(r["p"], r["p"][1:]): d.append(d[-1] + math.dist(a, b))
            self.cum.append(d); self.len.append(d[-1])
            if r["f"] & 7: self.out[r["ends"][0]].append(2 * i)
            if r["b"] & 7: self.out[r["ends"][1]].append(2 * i + 1)
            for k, (a, b) in enumerate(zip(r["p"], r["p"][1:])):
                for x in range(int((min(a[0], b[0]) - REACH) // CELL), int((max(a[0], b[0]) + REACH) // CELL) + 1):
                    for z in range(int((min(a[1], b[1]) - REACH) // CELL), int((max(a[1], b[1]) + REACH) // CELL) + 1): self.grid[x, z].append((i, k))
        t = [l[7:] for l in c.head[c.text[0]:c.text[0] + c.text[1]].decode().splitlines() if l.startswith("noturn=")]
        self.bars = {tuple(map(int, q.split(":"))) for q in (t[0].split() if t else [])}
    def half(self, h):
        q = self.r[h >> 1]["src"]; return None if q is None else q[0] * 2 + (h & 1)
    def barred(self, g, h): return (self.half(g), self.half(h)) in self.bars
    def end(self, h): return self.r[h >> 1]["ends"][0 if h & 1 else 1]
    def at(self, h, s):
        """Place and heading, s metres along that half."""
        i = h >> 1; d = self.cum[i]; p = self.r[i]["p"]
        if h & 1: s = d[-1] - s
        k = max(1, min(len(d) - 1, bisect_right(d, s))); a, b = p[k - 1], p[k]; l = max(1e-6, d[k] - d[k - 1]); t = max(0, min(1, (s - d[k - 1]) / l)); u = ((b[0] - a[0]) / l, (b[1] - a[1]) / l)
        return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t), ((-u[0], -u[1]) if h & 1 else u)
    def near(self, x, z, u=None):
        """Halves of roads by here: (cost, half, metres along, metres off). u: heading."""
        best = {}
        for i, k in self.grid.get((int(x // CELL), int(z // CELL)), ()):
            r = self.r[i]; a, b = r["p"][k], r["p"][k + 1]; l = math.dist(a, b)
            if l < 1e-3: continue
            ux, uz = (b[0] - a[0]) / l, (b[1] - a[1]) / l; t = max(0, min(l, (x - a[0]) * ux + (z - a[1]) * uz)); d = math.hypot(x - a[0] - ux * t, z - a[1] - uz * t)
            if d > REACH: continue
            for g in (0, 1):
                if not r["b" if g else "f"] & 7: continue
                c = 0 if u is None else u[0] * ux + u[1] * uz
                if g: c = -c
                e = (d / 9) ** 2 / 2 + (0 if u is None else 2.5 * (1 - c) ** 2) + (0 if r["src"] else 1.5); h = 2 * i + g; s = self.cum[i][k] + t
                if h not in best or e < best[h][0]: best[h] = e, h, (self.len[i] - s if g else s), d
        return sorted(best.values())[:9]
    def ways(self, h, most):
        """From the end of a half: {half: (cost, metres to its start, the halves between)}."""
        o = {}; q = [(0, 0, h, ())]; seen = set()
        while q:
            c, d, g, w = heapq.heappop(q)
            if g in seen: continue
            seen.add(g)
            for n in self.out[self.end(g)]:
                e = c + (150 if n == g ^ 1 else 0) + (25 if self.barred(g, n) else 0) + (0 if (self.r[g >> 1]["src"] is None) == (self.r[n >> 1]["src"] is None) else 20)
                if n not in o or e < o[n][0]: o[n] = e, d, w
                if n not in seen and d + self.len[n >> 1] < most: heapq.heappush(q, (e + self.len[n >> 1], d + self.len[n >> 1], n, w + (n,)))
        return o


def match(net, line):
    """The halves a bus takes that goes along this line of the agency, and where it leaves the streets: [(from, to)] in metres of the line."""
    cum = [0]
    for a, b in zip(line, line[1:]): cum.append(cum[-1] + math.dist(a, b))
    L = cum[-1]; n = max(2, int(L // STEP) + 1); pts = []; k = 1
    for j in range(n):
        s = L * j / (n - 1)
        while k < len(cum) - 1 and cum[k] < s: k += 1
        t = (s - cum[k - 1]) / max(1e-6, cum[k] - cum[k - 1]); a, b = line[k - 1], line[k]; pts.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
    step = L / (n - 1); layer = None; at = []; memo = {}; off = []; since = 0
    for j, (x, z) in enumerate(pts):
        a, b = pts[max(0, j - 1)], pts[min(n - 1, j + 1)]; l = max(1e-6, math.dist(a, b)); c = net.near(x, z, ((b[0] - a[0]) / l, (b[1] - a[1]) / l))
        if not c: since += 1; continue  # no street here: the next place that has one goes on from there
        new = {}
        if layer is None: new = {h: (e, s, None, ()) for e, h, s, _ in c}
        else:
            go = step * (since + 1); most = 90 + 3 * go
            for h0, (e0, s0, _, _) in layer.items():
                if (h0, most) not in memo: memo[h0, most] = net.ways(h0, most)
                w = memo[h0, most]; rest = net.len[h0 >> 1] - s0
                for e, h, s, _ in c:
                    f = None
                    if h == h0 and s > s0 - 8: f = abs(s - s0 - go) / 12, ()
                    if h in w and (f is None or h != h0):
                        g = abs(rest + w[h][1] + s - go) / 12 + (w[h][0] - w[h][1]) / 12
                        if f is None or g < f[0]: f = g, w[h][2] + (h,)
                    if f and (h not in new or e0 + e + f[0] < new[h][0]): new[h] = e0 + e + f[0], s, h0, f[1]
            if not new:  # nothing leads on from there: a gap of the pack, he has to be put across
                off.append((j, "gap")); m = min(layer, key=lambda h: layer[h][0]); new = {h: (layer[m][0] + 400 + e, s, m, (None, h)) for e, h, s, _ in c}
        at.append(new); layer = new; since = 0
    h = min(layer, key=lambda q: layer[q][0]); last = layer[h][1]; way = []
    for q in reversed(at):
        _, s, p, w = q[h]; way[:0] = w if p is not None else (h,)
        first = s
        if p is None: break
        h = p
    return way, first, last, pts, step, [o[0] * step for o in off]


def follow(net, way, first, last, pts, step):
    """How far the way strays from the line: stretches of the line more than 30 m off it, (metre, length, place)."""
    cell = defaultdict(list)
    for h in way:
        if h is None: continue
        s = 0
        while s < net.len[h >> 1] + 4: p = net.at(h, s)[0]; cell[int(p[0] // 32), int(p[1] // 32)].append(p); s += 5
    out = []; run = None
    for j, p in enumerate(pts + [None]):
        far = p and not any(math.dist(p, q) < 30 for a in (-1, 0, 1) for b in (-1, 0, 1) for q in cell.get((int(p[0] // 32) + a, int(p[1] // 32) + b), ()))
        if far: run = run or [j, p]
        elif run: out.append((run[0] * step, (j - run[0]) * step, run[1])); run = None
    return out


def seat(net, way, first, last, stops):
    """Metres along the way of every stop, in order, and how far off it lies (to the right). Of the places where the way comes by, those that keep the order and are near."""
    base = [0]; cell = defaultdict(list)
    for h in way: base.append(base[-1] + net.len[h >> 1])
    for n, h in enumerate(way):
        s = 0
        while s <= net.len[h >> 1]:
            p, u = net.at(h, s); cell[int(p[0] // 64), int(p[1] // 64)].append((base[n] + s, p, u)); s += 2
    lo, hi = base[0] + first, base[-2] + last; pick = []
    for x, z in stops:
        c = []
        for a in (-1, 0, 1):
            for b in (-1, 0, 1):
                for s, p, u in cell.get((int(x // 64) + a, int(z // 64) + b), ()):
                    d = math.dist((x, z), p)
                    if d < 100: c.append((s, d, (x - p[0]) * -u[1] + (z - p[1]) * u[0]))
        c.sort(); keep = []
        for q in c:  # the nearest place of each time it comes by
            if keep and q[0] - keep[-1][0] < 30: keep[-1] = min(keep[-1], q, key=lambda k: k[1] + (0 if k[2] > 0 else 12))
            else: keep.append(q)
        pick.append(keep or [(None, 999, 0)])
    INF = 1e9; best = [[(q[1] + (0 if q[2] > 0 else 15), -1) for q in pick[0]]]
    for i in range(1, len(pick)):
        row = []
        for q in pick[i]:
            b = (INF, -1)
            for k, p in enumerate(pick[i - 1]):
                back = 0 if q[0] is None or p[0] is None or q[0] > p[0] + 5 else 2000
                e = best[-1][k][0] + q[1] + (0 if q[2] > 0 else 15) + back
                if e < b[0]: b = e, k
            row.append(b)
        best.append(row)
    k = min(range(len(best[-1])), key=lambda q: best[-1][q][0]); o = []
    for i in range(len(pick) - 1, -1, -1): o.append(pick[i][k]); k = best[i][k][1]
    return o[::-1], base


def items(net, way, first, last, yards):
    """The way as the game reads it: halves of roads of the pack, and between them numbers of lanes that are not in it. Each of those knows where on the half before it leaves and where on the next it joins."""
    o = []; k = 0
    while k < len(way):
        h = net.half(way[k])
        if h is not None:
            j = k
            while j + 1 < len(way) and net.half(way[j + 1]) == h: j += 1
            o.append(h); k = j + 1; continue
        j = k; p = []
        while j < len(way) and net.half(way[j]) is None:
            q = net.r[way[j] >> 1]["p"]; q = q[::-1] if way[j] & 1 else q; s0 = first if j == 0 else 0; s1 = last if j == len(way) - 1 else 1e9; at = 0
            for a, b in zip(q, q[1:]):
                l = math.dist(a, b)
                if l > 1e-6 and at + l > s0 and at < s1:
                    for t in (max(0, (s0 - at) / l), min(1, (s1 - at) / l)):
                        c = a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t
                        if not p or math.dist(p[-1], c) > .5: p.append(c)
                at += l
            j += 1
        if len(p) < 2: k = j; continue  # the bus stays where it is
        def on(h, end):  # metres along the whole half
            q = net.r[h >> 1]["src"]; s = q[2] if end != bool(h & 1) else q[1]; return net.size[q[0]] - s if h & 1 else s
        y = on(way[k - 1], True) if k else -1, on(way[j], False) if j < len(way) else -1, tuple((round(x, 1), round(z, 1)) for x, z in p)
        o.append((yards.setdefault(y, len(yards)),)); k = j
    def start(h, s): q = net.r[h >> 1]["src"]; return s if q is None else (net.size[q[0]] - q[2] if h & 1 else q[1]) + s
    if not o: return o, 0, 0
    return o, 0 if type(o[0]) is tuple else start(way[0], first), -1 if type(o[-1]) is tuple else start(way[-1], last)


def lead(net, a, sa, b, sb):
    """From where one trip ends to where the bus begins its next one: pieces, both ends included."""
    if a == b and sb >= sa - 3: return [a, b][:1]
    best = {}; q = [(0, 0, a, None)]; n = 0
    while q:
        c, _, h, was = heapq.heappop(q)
        if h in best: continue
        if was is not None: best[h] = was
        if h == b and was is not None: break
        if c > 4000: return None
        for k in net.out[net.end(h)]:
            n += 1; e = c + (150 if k == h ^ 1 else 0) + (25 if net.barred(h, k) else 0) + net.len[k >> 1] * (1 if net.r[k >> 1]["src"] else 1.3)
            if k not in best: heapq.heappush(q, (e, n, k, h))
    if b not in best: return None
    o = [b]; h = best[b]
    while h != a: o.append(h); h = best[h]
    return [a] + o[::-1]


# ---- the schedule ----
def sec(t): h, m, s = t.split(":"); return int(h) * 3600 + int(m) * 60 + int(s)
def mend(s):
    s = " ".join(s.split()); u = s.upper() + " "
    for a, b in FIX.items(): u = u.replace(a, b)
    return u.strip()


def read(path):
    z = zipfile.ZipFile(path); rows = lambda n: csv.DictReader(io.TextIOWrapper(z.open(n), "utf-8-sig"))
    f = dict(short={r["route_id"]: (r["route_short_name"].lstrip("0"), r["route_color"] or "808080") for r in rows("routes.txt")}, trips={t["trip_id"]: t for t in rows("trips.txt")}, stop={}, shape=defaultdict(list), seq=defaultdict(list), days=defaultdict(set))
    for s in rows("stops.txt"): f["stop"][s["stop_id"]] = re.sub(r"\s+(FS|NS)\d*\b", "", re.sub(r"\s*-\s*#.*$", "", mend(s["stop_name"]))), int(s["stop_code"] or 0), float(s["stop_lat"]), float(s["stop_lon"])
    for s in rows("shapes.txt"): f["shape"][s["shape_id"]].append((int(s["shape_pt_sequence"]), float(s["shape_pt_lat"]), float(s["shape_pt_lon"])))
    for s in rows("stop_times.txt"): f["seq"][s["trip_id"]].append((int(s["stop_sequence"]), s["stop_id"], sec(s["arrival_time"]), sec(s["departure_time"]), s["timepoint"] == "1", s["pickup_type"] != "1", s["drop_off_type"] != "1"))
    import datetime as dt
    day = lambda s: dt.date(int(s[:4]), int(s[4:6]), int(s[6:]))
    for r in rows("calendar.txt"):
        a, b = day(r["start_date"]), day(r["end_date"])
        for n in range((b - a).days + 1):
            d = a + dt.timedelta(n); f["days"][d]
            if r[("monday", "tuesday", "wednesday", "thursday", "friday", "saturday", "sunday")[d.weekday()]] == "1": f["days"][d].add(r["service_id"])
    for r in rows("calendar_dates.txt"): (f["days"][day(r["date"])].add if r["exception_type"] == "1" else f["days"][day(r["date"])].discard)(r["service_id"])
    return f


def sign(no, text, last):
    """(number, words) as over the windshield: 2A, ARGYLE MALL VIA HALE & TRAFALGAR."""
    t = mend(text); m = re.match(rf"({no}[A-Z]?)\s+(TO )?(.*)", t)
    if m and m[3]: return m[1], m[3]
    return no, t or mend(last)


def lots(c, name, lines):
    """Lanes the map has and the pack does not, near where a line of the agency is not on a street: [{n: [(node, place, a street of the pack is there, others meet there)], one}].
    And where a line runs against a street one way."""
    bare = Net(c); far = set(); wrong = set(); heads = lambda n, h, s, u: n.at(h, s)[1][0] * u[0] + n.at(h, s)[1][1] * u[1] > .3
    for l in lines:
        for a, b in zip(l, l[1:]):
            L = math.dist(a, b)
            for k in range(int(L // 10) + 1):
                t = k * 10 / max(L, 1e-6); x, z = a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t; u = ((b[0] - a[0]) / max(L, 1e-6), (b[1] - a[1]) / max(L, 1e-6))
                n = bare.near(x, z, u)
                if n and not any(q[3] < 14 and heads(bare, q[1], q[2], u) for q in n): wrong.add((int(x // 50), int(z // 50)))
                if min((q[3] for q in n), default=99) > 14: far |= {(int(x // 50) + i, int(z // 50) + j) for i in (-2, -1, 0, 1, 2) for j in (-2, -1, 0, 1, 2)}
    ways = {}; street = set(); count = Counter()
    for p in glob.glob(f"{ROOT}/citydata/{name}/[0-9]*.json"):
        with open(p) as h:
            for q in json.load(h):
                t = q.get("tags", {}); k = t.get("highway")
                if q["type"] != "way" or not k or q["id"] in ways: continue
                if k in ("service", "busway", "construction", "pedestrian") and t.get("service") not in ("driveway", "drive-through", "alley", "parking_aisle;driveway"): ways[q["id"]] = q
                elif k in ("motorway", "trunk", "primary", "secondary", "tertiary", "unclassified", "residential", "living_street") or k.endswith("_link"): street.update(q["nodes"])
    o = []
    for q in ways.values():
        p = [c.xy(g["lat"], g["lon"]) for g in q["geometry"]]
        if any((int(x // 50), int(z // 50)) in far for x, z in p): o.append((q, p)); count.update(set(q["nodes"]))
    return [dict(n=[(n, a, n in street, count[n] > 1) for n, a in zip(q["nodes"], p)], one=q["tags"].get("oneway") == "yes") for q, p in o], wrong


_net = None
def job(a):
    line, stops = a; way, first, last, pts, step, gaps = match(_net, line); stray = follow(_net, way, first, last, pts, step)
    return way, first, last, stray, gaps, len(line) and sum(math.dist(p, q) for p, q in zip(line, line[1:]))


def bake(name, path=None):
    global _net
    zips = sorted(glob.glob(f"{ROOT}/citydata/{name}/gtfs/*.zip"))
    if not zips: return print("no transit schedule in citydata: no buses on their routes")
    c = Pack(name); f = read(zips[-1]); path = path or f"{ROOT}/cities/{name}.bus"; note = []
    say = lambda k, *a: note.append((k, " ".join(map(str, a))))
    street = lambda h: "a lane off the street" if net.r[h >> 1]["name"] is None else c.str[net.r[h >> 1]["name"]] or "a street without a name"
    def by(p):  # the street nearest to a place
        q = net.near(*p); return street(q[0][1]) if q else "no street near"
    # patterns: the same route, words, line and stops
    pat = defaultdict(list)
    for t, l in f["seq"].items(): l.sort(); q = f["trips"][t]; pat[q["route_id"], q["direction_id"], q["trip_headsign"], q["shape_id"], tuple(x[1] for x in l), tuple((x[4], x[5], x[6]) for x in l)].append(t)
    key = sorted(pat, key=lambda k: (int(re.sub(r"\D", "", k[0]) or 0), k)); xy = {i: c.xy(s[2], s[3]) for i, s in f["stop"].items()}
    shape = {}
    for k in key: shape.setdefault(k[3], None)
    line = {s: [c.xy(a, b) for _, a, b in sorted(f["shape"][s])] for s in shape}
    _net = net = Net(c, *lots(c, name, line.values()))
    with Pool(min(12, os.cpu_count())) as p:
        for s, r in zip(line, p.imap(job, [(line[s], None) for s in line], 1)): shape[s] = r
    used = sorted({s for k in key for s in k[4]}, key=lambda s: (f["stop"][s][1], s)); no = {s: i for i, s in enumerate(used)}
    # services and days
    serv = sorted({t["service_id"] for t in f["trips"].values()}, key=int); bit = {s: 1 << i for i, s in enumerate(serv)}; days = sorted(f["days"]); mask = [sum(bit[s] for s in f["days"][d] if s in bit) for d in days]
    epoch = days[0].toordinal() - 719163
    blob = bytearray(); put = lambda fmt, *a: blob.extend(struct.pack("<" + fmt, *a)); word = lambda s: (put("B", len(s.encode())), blob.extend(s.encode()))
    stamp = 2166136261
    for r in c.roads:
        for v in r["ends"]: stamp = (stamp ^ v) * 16777619 & 0xffffffff
    put("II", stamp, epoch); put("H", len(days)); [put("H", m) for m in mask]
    # stops: which side of which street, from the patterns that serve them
    where = {}; pats = []; prof = {}; rows = []; table = []; yards = {}; raw = []
    for k in key:
        way, first, last, stray, gaps, L = shape[k[3]]; r, d, head, sh, stops, how = k; label = sign(f["short"][r][0], head, f["stop"][stops[-1]][0]); tag = f"{label[0]} {label[1]} ({len(pat[k])} trips)"
        if None in way: say("gap", tag, "the streets of the pack do not lead on"); way = [h for h in way if h is not None]
        got, base = seat(net, way, first, last, [xy[s] for s in stops]); at = []; at0 = first
        for n, (s, g) in enumerate(zip(stops, got)):
            if g[0] is None or g[1] > 45: say("stop", f"#{f['stop'][s][1]} {f['stop'][s][0]}", f"{'100 or more' if g[0] is None else round(g[1])} m off the way of", tag)
            elif g[2] < 0: say("left", f"#{f['stop'][s][1]} {f['stop'][s][0]}", "lies left of the way of", tag)
            m = g[0] if g[0] is not None else (at[-1] + 1 if at else 0)
            if at and m <= at[-1]: say("order", f"#{f['stop'][s][1]} {f['stop'][s][0]}", "comes too early on the way of", tag); m = at[-1] + 1
            if g[0] is None: how = how[:n] + ((False, False, False, True),) + how[n + 1:]
            at.append(m)
            if g[0] is not None and (s not in where or g[1] < where[s][0]): n = max(0, bisect_right(base, m) - 1); n = min(n, len(way) - 1); where[s] = g[1], way[n], m - base[n]; where[s] = (g[1], *net.at(way[n], m - base[n]))
        for s, l, p in stray: say("street", tag, f"{round(l)} m of the line have no street of the pack, by {by(p)}")
        for a, b in zip(way, way[1:]):
            if net.barred(a, b): say("turn", f"{street(a)} into {street(b)}", "not allowed to others, taken by", tag)
            if b == a ^ 1: say("back", f"{street(a)}", "turns round in the street:", tag)
        D = sum(net.len[h >> 1] for h in way) - first - (net.len[way[-1] >> 1] - last); miss = sum(q[1] for q in stray)
        table.append((label, len(pat[k]), len(stops), L, D, miss, max(g[1] for g in got)))
        at = [m - at0 for m in at]; raw.append((way, first, last)); pats.append((r, label, items(net, way, first, last, yards), at, stops, how, D)); i = len(pats) - 1
        for t in pat[k]:
            l = f["seq"][t]; t0 = l[0][3]; q = tuple(v for a, b in zip(l, l[1:]) for v in (b[2] - a[3], b[3] - b[2])); n = prof.setdefault(q, len(prof)); rows.append([i, t0, n, bit[f["trips"][t]["service_id"]], f["trips"][t]["block_id"], l[-1][3], t])
    put("H", len(used))
    lost = 0
    for s in used:
        nm, code, *_ = f["stop"][s]; x, z = xy[s]; w = where.get(s)
        if not w: lost += 1
        w = w or (0, (x, z), (1, 0)); put("Hffffb", code, x, z, *w[1], int(round(math.atan2(w[2][1], w[2][0]) * 40))); word(nm)  # where it is, where the bus stands and how that is headed
    rts = sorted(f["short"], key=int); put("B", len(rts))
    for r in rts: word(f["short"][r][0]); put("I", int(f["short"][r][1], 16))
    put("H", len(pats))
    for r, label, (way, a, b), at, stops, how, D in pats:
        put("B", rts.index(r)); word(label[0]); word(label[1]); put("ffH", a, b, len(way)); [put("H", h) if type(h) is int else put("HH", 65535, h[0]) for h in way]; put("H", len(stops))
        for m, s, h in zip(at, stops, how): put("HfB", no[s], max(0, min(D, m)), h[0] | h[1] << 1 | h[2] << 2 | (len(h) > 3) << 3)
    put("H", len(prof))
    for q in prof: put("H", len(q)); [put("H", v) for v in q]
    # the bus goes on with its next trip where that begins close by
    rows.sort(key=lambda q: (q[1], q[0], q[3])); by_ = defaultdict(list); nxt = {}
    for i, q in enumerate(rows): by_[q[3], q[4]].append(i)
    for l in by_.values():
        for a, b in zip(l, l[1:]):
            if math.dist(xy[pats[rows[a][0]][4][-1]], xy[pats[rows[b][0]][4][0]]) < 250 and rows[b][1] >= rows[a][5]: nxt[a] = b
    ends = {}; leads = {}; none = 0
    for i, (r, label, way, at, stops, how, D) in enumerate(pats): ends[i] = raw[i]
    for a, b in list(nxt.items()):
        k = rows[a][0], rows[b][0]
        if k not in leads:
            (wa, _, la), (wb, fb, _) = ends[k[0]], ends[k[1]]; l = lead(net, wa[-1], la, wb[0], fb); leads[k] = l and items(net, l, la, fb, yards)
        if leads[k] is None: del nxt[a]; none += 1
    leads = {k: v for k, v in leads.items() if v}; order = {k: i for i, k in enumerate(leads)}
    put("H", len(yards))
    for a, b, p in yards: put("ffH", a, b, len(p)); [put("ff", *q) for q in p]
    put("H", len(leads))
    for way, a, b in leads.values(): put("ffH", a, b, len(way)); [put("H", h) if type(h) is int else put("HH", 65535, h[0]) for h in way]
    put("I", len(rows))
    for fmt, col in (("H", 0), ("I", 1), ("H", 2), ("H", 3)): [put(fmt, q[col]) for q in rows]
    [put("H", nxt.get(i, i) - i if nxt.get(i, i) - i < 65536 else 0) for i in range(len(rows))]
    [put("H", order[rows[i][0], rows[nxt[i]][0]] if i in nxt else 65535) for i in range(len(rows))]
    z = zlib.compress(bytes(blob), 9)
    with open(path + ".tmp", "wb") as o: o.write(b"GRDB" + struct.pack("<II", VERSION, len(blob)) + z)
    os.replace(path + ".tmp", path)
    kinds = dict(street="Streets the pack does not have", gap="No way on", turn="Turns not allowed to others", back="Turns round in the street", stop="Stops off the way", left="Stops on the left of the way", order="Stops out of order")
    with open(f"{ROOT}/tools/cities/{name}.bus.txt", "w") as o:
        print(f"{len(rts)} routes, {len(pats)} ways, {len(used)} stops, {len(rows)} trips, {days[0]} to {days[-1]}, from {os.path.basename(zips[-1])}. Written by tools/city_transit.py.\n", file=o)
        print(f"{'':5}{'sign':52}{'trips':>6}{'stops':>6}{'line km':>9}{'way km':>8}{'missing m':>10}{'worst stop m':>13}", file=o)
        for (a, b), n, st, L, D, miss, w in table: print(f"{a:5}{b[:51]:52}{n:6}{st:6}{L / 1000:9.2f}{D / 1000:8.2f}{miss:10.0f}{w:13.0f}", file=o)
        for k, t in kinds.items():
            l = Counter(q for a, q in note if a == k); print(f"\n{t}: {len(l)}", file=o); [print("  " + q, file=o) for q in sorted(l)]
    n = Counter(a for a, q in set(note)); print(path, os.path.getsize(path), "bytes,", len(pats), "ways,", len(rows), "trips,", len(used), "stops,", lost, "of them nowhere,", len(nxt), "trips go on as another,", len(leads), "ways between,", none, "without one,", len(yards), "lanes the pack only has as asphalt,", round(sum(math.dist(a, b) for y in yards for a, b in zip(y[2], y[2][1:]))), "m;", dict(n))


if __name__ == "__main__": bake(*sys.argv[1:])
