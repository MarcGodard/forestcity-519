"""Lanes where roads meet. Used by city_bake.py, before city_roads.py measures the asphalt.

OpenStreetMap often gives a road one count of lanes from end to end; the lane to turn left from that nearly every approach to a signal has is then nowhere. On the
city's aerial photographs 9 of 10 such approaches have one, and where the map does count each direction it is right 9 times of 10. So approaches() cuts the last
metres before a signal off as a road of their own and asks for that lane ("ask"); city_roads.py grants it if the asphalt is wide enough. What was read off the photographs
(tools/cities/<name>.crossings.json, made with tools/city_aerial.py) goes before both.
"""
import json, math, os, re
from collections import Counter, defaultdict

BAY = 46  # metres of an approach with lanes of its own, where nobody has measured it


def length(p): return sum(math.dist(a, b) for a, b in zip(p, p[1:]))


def cut(p, s):
    """The line in two, s metres from its start."""
    at = 0
    for i, (a, b) in enumerate(zip(p, p[1:])):
        d = math.dist(a, b)
        if at + d >= s and d > 0:
            q = tuple(a[k] + (b[k] - a[k]) * (s - at) / d for k in (0, 1)); return [*p[:i + 1], q], [q, *p[i + 1:]]
        at += d
    return p, []


def bearing(r, e, reach=30):  # away from its end e, as the arms of a place are given
    p = r["p"][::-1] if e else r["p"]; q = cut(p, min(reach, length(p) * .9))[0][-1]
    return math.degrees(math.atan2(q[0] - p[0][0], p[0][1] - q[1])) % 360


def halt(nodes, roads, p):
    """A place to stop on the road that passes there, or on both of its halves: the numbers of the new nodes."""
    l = sorted((near(p, r["p"]), i) for i, r in enumerate(roads) if 1 < r["rank"] < 6 and not r["ring"] and not r["bridge"] and not r["tunnel"]); o = []
    for d, i in l[:4]:
        r = roads[i]
        if d > 16 or r["name"] != roads[l[0][1]]["name"] or o and (r["b"] or roads[l[0][1]]["b"]): continue
        at = best = 0; m = 1e9
        for a, b in zip(r["p"], r["p"][1:]):
            L = math.dist(a, b); t = max(0, min(1, ((p[0] - a[0]) * (b[0] - a[0]) + (p[1] - a[1]) * (b[1] - a[1])) / max(1e-9, L * L))); q = math.dist(p, (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
            if q < m: m, best = q, at + L * t
            at += L
        if not 12 < best < at - 12: continue
        split(nodes, roads, i, 1, at - best); o.append(len(nodes) - 1)
    return o


def signals(nodes, roads, data):
    """Signals on the city's list that the map lacks. The byte that says signal: 1, 2 more where a crossing is two lines instead of a ladder, 4 more where only people on foot call it."""
    deg = Counter(n for r in roads for n in (r["n0"], r["n1"])); J = [i for i in range(len(nodes)) if deg[i] >= 3]; tell = Counter()
    for key, more, reach in (("signals", 0, 24), ("for_walkers", 4, 16)):
        have = [(n[0], n[2]) for n in nodes if n[3]]
        for x, z in data.get(key, []):
            if any(math.dist((x, z), q) < 40 for q in have): tell[key + " as mapped"] += 1; continue
            g = [i for i in J if math.dist((x, z), (nodes[i][0], nodes[i][2])) < reach]
            if not g and more: g = halt(nodes, roads, (x, z)); tell["for_walkers between two junctions"] += bool(g)
            if not g: tell[key + " with no junction there"] += 1; continue
            if more and len(g) > 1 and deg[g[0]] >= 3: g = [min(g, key=lambda i: math.dist((x, z), (nodes[i][0], nodes[i][2])))]
            m = [sum(nodes[i][k] for i in g) / len(g) for k in (0, 2)]; tell[key + " added"] += 1
            for i in g: nodes[i][3:6] = [1 | more, *m]
    two = data.get("two_lines", []) + [(q["x"], q["z"]) for q in data.get("places", []) for l in [[a.get("cross") for a in q["arms"]]] if l.count("lines") > l.count("ladder")]
    for n in nodes:
        if n[3] and any(math.dist((n[0], n[2]), p) < 40 for p in two): n[3] |= 2
    print("  signals:", dict(tell))


def read(path):
    if not os.path.exists(path): return {}
    with open(path) as f: return json.load(f)


def split(nodes, roads, i, e, s):
    """Cuts the last s metres before its end e off road i; the number of the piece there."""
    r = roads[i]; near, rest = cut(r["p"][::-1] if e else r["p"], s)
    if len(rest) < 2: return i
    q = near[-1]; n = len(nodes); nodes.append([q[0], 0.0, q[1], 0, 0.0, 0.0])
    a = dict(r, p=near[::-1] if e else near, h=[0.0] * len(near)); r["p"], r["h"] = rest[::-1] if e else rest, [0.0] * len(rest)
    if e: a["n0"], r["n1"] = n, n
    else: a["n1"], r["n0"] = n, n
    roads.append(a); return len(roads) - 1


def near(m, p):  # metres from a point to a line
    o = 1e9
    for a, b in zip(p, p[1:]):
        x, z = b[0] - a[0], b[1] - a[1]; t = max(0, min(1, ((m[0] - a[0]) * x + (m[1] - a[1]) * z) / max(1e-9, x * x + z * z))); o = min(o, math.dist(m, (a[0] + x * t, a[1] + z * t)))
    return o


SWING = 45


def one(nodes, roads, data):
    """Stretches where the photographs show one road and the map has two halves, or one half only while the other is dug up ("joined", "both ways", and "named", in <name>.roads.json): one road with lanes both ways."""
    for q in data.get("named", []):  # a half whose name nobody wrote down
        l = [r for r in roads if not r["name"] and r["rank"] < 5 and near((q["x"], q["z"]), r["p"]) < 4]
        for r in l: r["name"] = q["road"]
        if not l: print("  no road without a name:", q)
    for q in data.get("both ways", []):
        l = [r for r in roads if r["name"].startswith(q["road"]) and not r["b"] and near((q["x"], q["z"]), r["p"]) < 15]
        for r in l: r["f"], r["b"] = q["lanes"]; r["n"] = sum(q["lanes"]); r["told"] = False; r["turn"] = (0, 0, 0, 0, 0, 0); r["hw"] = r["n"] * 1.8
        if not l: print("  no such half of a road:", q)
    for q in data.get("joined", []):
        a, b = q["from"], q["to"]; L = math.dist(a, b); u = (b[0] - a[0]) / L, (b[1] - a[1]) / L; at = lambda p: (p[0] - a[0]) * u[0] + (p[1] - a[1]) * u[1]
        def halves(): return [i for i, r in enumerate(roads) if r["name"].startswith(q["road"]) and not r["b"] and min(near((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t), r["p"]) for t in ((k + .5) / max(5, int(L / 40)) for k in range(max(5, int(L / 40))))) < 30 and max(at(p) for p in r["p"]) > 8 and min(at(p) for p in r["p"]) < L - 8]
        for i in halves():  # nothing of them sticks out at the ends
            r = roads[i]; e = at(r["p"][-1]) > at(r["p"][0])  # runs from a to b
            for m in (0, L):
                S = [at(p) for p in r["p"]]
                if not min(S) + 12 < m < max(S) - 12: continue
                g = 0
                for v, w in zip(r["p"], r["p"][1:]):
                    x, y = at(v), at(w); d = math.dist(v, w)
                    if (x < m) != (y < m): g += d * (m - x) / (y - x); break
                    g += d
                split(nodes, roads, i, e if m else not e, length(r["p"]) - g if (e if m else not e) else g)
        H = [i for i in halves() if -20 < (at(roads[i]["p"][0]) + at(roads[i]["p"][-1])) / 2 < L + 20]; way = [[], []]
        for i in H: way[at(roads[i]["p"][-1]) < at(roads[i]["p"][0])].append(i)
        if not way[0] or not way[1]: print("  not two halves there:", q["road"], a); continue
        N = {n: (at((nodes[n][0], nodes[n][2])), k) for k in (0, 1) for i in way[k] for n in (roads[i]["n0"], roads[i]["n1"])}; G = []
        for n, (x, k) in sorted(N.items(), key=lambda v: v[1][0]):
            if G and (x - G[-1][0][0] < 22 and k not in [v[2] for v in G[-1]] or x - G[-1][0][0] < 9): G[-1].append((x, n, k))
            else: G.append([(x, n, k)])
        def line(k, x):  # where that half is x metres on
            for i in way[k]:
                for v, w in zip(roads[i]["p"], roads[i]["p"][1:]):
                    s, t = sorted((at(v), at(w)))
                    if s - .01 <= x <= t + .01 and t > s: f = (x - at(v)) / (at(w) - at(v)); return v[0] + (w[0] - v[0]) * f, v[1] + (w[1] - v[1]) * f
        def mid(x):
            l = [p for p in (line(0, x), line(1, x)) if p]; return tuple(sum(p[c] for p in l) / len(l) for c in (0, 1)) if l else None
        to = {}; C = []
        for g in G:
            x = sum(v[0] for v in g) / len(g); n = max(g, key=lambda v: nodes[v[1]][3])[1]; m = mid(x) or (sum(nodes[v[1]][0] for v in g) / len(g), sum(nodes[v[1]][2] for v in g) / len(g))
            nodes[n][0], nodes[n][2] = m; C.append((x, n))
            for v in g: to[v[1]] = n
        base = roads[way[0][0]]; back = roads[way[1][0]]; new = []
        for (x, n), (y, m) in zip(C, C[1:]):
            k = max(1, int((y - x) / 15)); p = [(nodes[n][0], nodes[n][2]), *(v for j in range(1, k) if (v := mid(x + (y - x) * j / k))), (nodes[m][0], nodes[m][2])]
            new.append(dict(base, p=p, h=[0.0] * len(p), n0=n, n1=m, b=back["f"], n=base["f"] + back["f"], told=False, turn=(0, 0, 0, 0, 0, 0), hw=base["hw"] + back["hw"], mid=0.0, works=bool(q.get("works"))))
        gone = set(H)
        for i, r in enumerate(roads):
            if i in gone: continue
            if r["n0"] in to and r["n1"] in to and to[r["n0"]] == to[r["n1"]] and length(r["p"]) < 60: gone.add(i); continue  # from one half to the other
            for k, e in (("n0", 0), ("n1", -1)):
                if r[k] not in to: continue
                r["slim"] = bool(q.get("works")); r[k] = to[r[k]]; m = nodes[r[k]][0], nodes[r[k]][2]; p = list(r["p"]); L_ = length(p)
                if r["name"].startswith(q["road"]) and L_ > 30:  # its last metres swing over to where the other half meets it, no more than the lanes take to blend (led() in city_roads.py)
                    if e: p = p[::-1]
                    d = m[0] - p[0][0], m[1] - p[0][1]; reach = min(SWING, L_ * .9); o = []
                    for j in range(int(reach / 8) + 1): v = p[0] if not j else cut(p, j * 8)[0][-1]; t = 1 - j * 8 / reach; t = t * t * (3 - 2 * t); o.append((v[0] + d[0] * t, v[1] + d[1] * t))
                    p = o + cut(p, reach)[1]; r["h"] = [0.0] * len(p)
                    if e: p = p[::-1]
                p[e] = m; r["p"] = p
        roads[:] = [r for i, r in enumerate(roads) if i not in gone] + new; print("  joined:", q["road"], len(H), "halves are", len(new), "roads")


def approaches(nodes, roads, data):
    signals(nodes, roads, data); places = [q for q in data.get("places", []) if q["arms"]]
    tell = Counter(); ends = defaultdict(list)
    for i, r in enumerate(roads):
        if r["tunnel"] or r["bridge"] or r["ring"]: continue
        for e, n in enumerate((r["n0"], r["n1"])):
            if 1 < r["rank"] < 6 or r["rank"] < 2 and nodes[n][3]: ends[n].append((i, e))  # a parkway has its lanes to turn from too, a ramp has not
    def left(i, e):  # can he turn left where he comes to the end e of road i?
        r = roads[i]; h = bearing(r, e) + 180
        return any(-160 < (bearing(roads[j], f) - h + 180) % 360 - 180 < -35 and (roads[j]["b"] if f else roads[j]["f"]) for j, f in ends[r["n1"] if e else r["n0"]] if j != i)
    def over(i, e):  # the short piece straight on from there to the second half of a divided road, and its far end
        r = roads[i]; h = bearing(r, e) + 180
        for j, f in ends[r["n1"] if e else r["n0"]]:
            q = roads[j]
            if j != i and abs((bearing(q, f) - h + 180) % 360 - 180) < 35 and length(q["p"]) < 45 and (q["b"] if f else q["f"]) and nodes[q["n0"] if f else q["n1"]][3]: return j, 1 - f
    want = {}; asks = {}
    for q in places:
        near = [n for n in ends if abs(nodes[n][0] - q["x"]) < 45 and abs(nodes[n][2] - q["z"]) < 45]; far = lambda n: math.dist((nodes[n][0], nodes[n][2]), (q["x"], q["z"]))
        for a in q["arms"]:
            best = None
            for n in near:
                for i, e in ends[n]:
                    r = roads[i]; o = r["n0"] if e else r["n1"]; t = abs((bearing(r, e) - a["to"] + 180) % 360 - 180)
                    if t > 28 or not (r["f"] if e else r["b"]) or far(o) < far(n) + 8: continue
                    v = t + far(n) * .5 + (0 if r["name"] == a["road"] else 12) + (30 if not r["name"] and not r["b"] and r["f"] == 1 else 0)  # not the turn behind the island
                    if nodes[n][3] and nodes[o][3] and length(r["p"]) < 45 and math.dist(nodes[n][4:6], nodes[o][4:6]) < 26: v += 30  # between the halves: no arm, unless there is no other
                    if best is None or v < best[0]: best = (v, i, e)
            if best is None: tell["arms not found"] += 1
            else: want[best[1], best[2]] = a
    for n in list(ends):
        for i, e in ends[n]:
            a = want.get((i, e)); r = roads[i]
            if a is None and (not nodes[n][3] or nodes[n][3] & 4): continue
            two = r["b"] > 0; t = list(r["turn"]); d = 0 if e else 3; o = 3 - d
            if not two and not e: continue  # leads away
            if a:
                s = re.sub("[bs]", "", a["in"]); k = int(s[0]) if s[0].isdigit() else len(s); l = len(s) - len(s.lstrip("L")); g = len(s) - len(s.rstrip("R"))
                if s[0].isdigit(): l, g = (t[d + 1], t[d + 2]) if t[d] == k else (int(k > 1 and two), 0)
                if a.get("unsure") and r["told"]: continue
                if r["told"] and t[d] == k and (two or t[d + 1:d + 3] == [l, g]): tell["as mapped"] += 1; r["read"] = True; continue
                ask = [k, l, g]; out = a.get("out", min(t[o] or (r["b"] if e else r["f"]) or 1, max(1, k - l - g))); tell["as read"] += 1  # as many go on as come from there
            else:
                if r["told"] or not two or r["rank"] > 5: continue
                k = max(1, r["f"] if e else r["b"])
                if r["n"] % 2 and r["n"] > 1: continue  # an odd count has that lane in it
                m = None if left(i, e) else over(i, e)
                if not left(i, e) and not (m and left(*m)): tell["nowhere to the left"] += 1; continue
                ask = [k + 1, 1, 0]; out = max(1, r["b"] if e else r["f"]); tell["supposed"] += 1
            if ask[1] and not left(i, e): asks[i, e] = ask
            if length(r["p"]) < 1.7 * BAY:  # too short to cut: all of it
                was = r.setdefault("ask", {}); was[d] = ask
                if two: was.setdefault(o, [out, 0, 0])
                r["read"] = r.get("read", False) or bool(a)
            else: r.setdefault("cuts", []).append((e, {d: ask, o: [out, 0, 0]} if two else {0: ask}, bool(a)))
    for n in ends:  # and where the map has counted the lanes
        for i, e in ends[n]:
            t = roads[i]["turn"]; d = 0 if e else 3
            if nodes[n][3] and roads[i]["told"] and t[d + 1] and (roads[i]["b"] or e) and not left(i, e): asks.setdefault((i, e), list(t[d:d + 3]))
    for (i, e), (k, l, g) in asks.items():  # the left turn is only past the first half of a divided road: the piece between the halves has that lane as well
        m = over(i, e)
        if not m or not left(*m): continue
        j, f = m; r = roads[j]; d = 0 if f else 3
        if not r["b"]: continue
        was = r.setdefault("ask", {})
        was[d] = [k - g, 1, 0]
        if was.get(3 - d, [0, 0, 0])[1] == 0: was[3 - d] = [max(1, r["b"] if f else r["f"]), 0, 0]
        r["read"] = True; tell["pieces between"] += 1
    print("  approaches:", dict(tell))


def less(r, wider):  # the lanes it gets more lie on its paved shoulders
    if "edge" in r:
        r["edge"] -= max(0, wider)
        if r["edge"] < .5: del r["edge"]


def cuts(nodes, roads, lay):
    """The approaches cut off, now that every road lies in the middle of its asphalt and is measured along its whole length ("rows": metres from its start, width, gap in the middle).
    lay: of city_roads.py, gives a road that asks for lanes its lanes, or says no."""
    n = 0
    for i in range(len(roads)):
        r = roads[i]
        todo = r.pop("cuts", []); bay = min(BAY, length(r["p"]) * .45) if len(todo) > 1 else BAY  # both ends need theirs
        for e, ask, read in todo:
            L = length(r["p"]); k = L / max(1, r.get("long", L)); rows = [q for q in r.get("rows", []) if 9 < (L - q[0] * k if e else q[0] * k) < bay]
            q = {**r, "ask": {d: list(v) for d, v in ask.items()}, "read": read}
            if not lay(q, rows) or (q["f"], q["b"], q["mid"], q["turn"]) == (r["f"], r["b"], r["mid"], r["turn"]): continue
            j = i if L < bay + 8 else split(nodes, roads, i, e, bay); n += 1
            if j == i:  # hardly longer than that: all of it
                less(r, q["hw"] - r["hw"])
                for t in ("f", "b", "mid", "hw", "turn", "ask", "read"): r[t] = q[t]
                continue
            less(roads[j], q["hw"] - r["hw"])
            for t in ("f", "b", "mid", "hw", "turn", "ask", "read"): roads[j][t] = q[t]
            if e and "rows" in r: r["long"] = r.get("long", L) * length(r["p"]) / L
            elif "rows" in r: r["rows"] = [(q[0] - bay / k, *q[1:]) for q in r["rows"]]; r["long"] = r.get("long", L) - bay / k
    print("  approaches cut off:", n)


def divide(nodes, roads, i, s):
    """Road i in two, s metres from its start, each with what was measured along it. The number of the second part."""
    r = roads[i]; L = length(r["p"]); k = L / max(1, r.get("long", L)); rows = r.get("rows", []); todo = r.pop("cuts", []); j = split(nodes, roads, i, 1, L - s)
    if j == i: r["cuts"] = todo; return i
    q = roads[j]; r["rows"], q["rows"] = [v for v in rows if v[0] * k < s], [(v[0] - s / k, *v[1:]) for v in rows if v[0] * k >= s]; r["long"], q["long"] = s / k, r.get("long", L) - s / k
    r["cuts"], q["cuts"] = [c for c in todo if not c[0]], [c for c in todo if c[0]]; return j


def lanes_read(s):
    """"3L", "2-3": fewest and most lanes that go on, and whether the innermost one is to turn left from (True), or may be (None)."""
    l = "L" in s; v = [int(k) for k in s.replace("L", "").split("-")]
    return (v[0] - l, v[0] - l, l) if len(v) == 1 else (v[0], max(v[0], v[-1] - l), None if l else False)


REACH = 50  # metres to each side for which a reading speaks when the road is another one farther on


def between(nodes, roads, data):
    """What the photographs show between the crossings (tools/cities/<name>.roads.json, every 200 m) goes before the count of the map, for the stretch it was read on or from one reading to the next like it."""
    tell = Counter(); by = defaultdict(list); of = defaultdict(list)
    for i, r in enumerate(roads):
        if r["name"] and r["rank"] < 5 and not r["ring"]: by[r["name"]].append(i)
    for q in data.get("points", []):
        g = math.radians(q["to"]); u = math.sin(g), -math.cos(g); hit = []
        for name in by:
            if not name.upper().startswith(q["road"]): continue
            for i in by[name]:
                r = roads[i]; at = 0
                for a, b in zip(r["p"], r["p"][1:]):
                    d = math.dist(a, b); x, y = ((v[0] - q["x"]) * u[0] + (v[1] - q["z"]) * u[1] for v in (a, b))
                    if (x < 0) != (y < 0):
                        t = x / (x - y); w = -(a[0] + (b[0] - a[0]) * t - q["x"]) * u[1] + (a[1] + (b[1] - a[1]) * t - q["z"]) * u[0]
                        if abs(w) < 24: hit.append((i, at + d * t, y > x)); break
                    at += d
        if not hit: tell["no road there"] += 1
        on, back = lanes_read(q["on"]), lanes_read(q["back"]); wide = q["right"] - q["left"]; gap = float(q["mid"][1:]) if q["mid"][0] == "m" else 0
        for i, s, ahead in hit:
            r = roads[i]; A, B = (on, back) if ahead else (back, on)
            if r["b"]: of[i].append((s, A[:2], B[:2], True if q["mid"] == "t" or A[2] or B[2] else None if None in (A[2], B[2]) or q["mid"] == "m" else False, gap, wide, False))
            elif len(hit) > 1:  # a half: the lane to turn from is one of its lanes
                k = (A[0] + bool(A[2]), A[1] + (A[2] is not False)); of[i].append((s, k, (0, 0), False, 0, 0, A[2] is not False))
    for i, l in of.items():
        l.sort(key=lambda v: v[0]); r = roads[i]
        if r.get("ask") or r["told"] and r["turn"][0] <= r["f"] + (r["mid"] > 2.5) and any(r["turn"][k] for k in (1, 2, 4, 5)) and length(r["p"]) < 160 and nodes[r["n1"]][3]: tell["an approach already"] += 1; continue
        fits = lambda v, c: v[1][0] <= c[0] <= v[1][1] and v[2][0] <= c[1] <= v[2][1] and (v[3] is None or v[3] == c[2])
        def best(v, c): return (min(max(c[0], v[1][0]), v[1][1]), min(max(c[1], v[2][0]), v[2][1]), c[2] if v[3] is None else v[3])
        base = r["f"], r["b"], r["mid"] > 2.5; L = length(r["p"])
        # a lane to turn from is short: the one reading that saw it does not speak for the whole half
        if not any(fits(v, base) for v in l) and not (len(l) == 1 and not r["b"] and l[0][6]): base = min((best(v, base) for v in l), key=lambda c: (c[0] + c[1], c[2]))
        runs = []
        for n, v in enumerate(l):
            c = best(v, base)
            if c == base: continue
            a, b = max(0, v[0] - REACH), min(L, v[0] + REACH); a, b = 0 if a < 45 else a, L if L - b < 45 else b
            if n and best(l[n - 1], base) != c: a = max(a, (l[n - 1][0] + v[0]) / 2)  # the next one knows better from halfway
            if n + 1 < len(l) and best(l[n + 1], base) != c: b = min(b, (l[n + 1][0] + v[0]) / 2)
            if runs and runs[-1][2] == c and not any(runs[-1][3] < q[0] < v[0] for q in l): runs[-1][1] = b; runs[-1][3] = v[0]; runs[-1][4].append(v)
            else: runs.append([a, b, c, v[0], [v]])
        cutat = []; at = 0
        for a, b, c, _, vs in runs:
            if a > at + 1: cutat.append((at, a, base, []))
            cutat.append((max(a, at), b, c, vs)); at = b
        if at < L - 1: cutat.append((at, L, base, []))
        rest = [v for v in l if best(v, base) == base]; j = i; start = 0; parts = []
        for k, (a, b, c, vs) in enumerate(cutat):
            parts.append((j, c, vs or rest))
            if k + 1 < len(cutat):
                m = divide(nodes, roads, j, b - start); start = b
                if m == j: break
                j = m
        for j, c, vs in parts:
            q = roads[j]; was = q["f"], q["b"], q["mid"] > 2.5; W = sorted(v[1] for v in q.get("rows", [])); W = W[int(len(W) * .35)] if W else 2 * q["hw"] if q["rank"] > 1 else max(2 * q["hw"], sum(c[:2]) * 3.5 + .6)  # nobody measures across a parkway
            q["f"], q["b"] = c[:2]; gap = sorted(v[4] for v in vs)[(len(vs) - 1) // 2] if vs else 0; t = c[0] + c[1]
            if c[1]: q["mid"] = max(2.6, min(3.6, W - t * 3.0)) if c[2] else 0.0 if vs and gap == 0 else q["mid"] if q["mid"] < 0 else -(gap + .7) if gap > 1.4 else 0.0
            if (*c[:2], c[2]) != was: q["turn"] = (c[0], 0, 0, c[1], 0, 0); tell["pieces with other lanes"] += 1
            q["hw"] = max(t * 2.8 + abs(q["mid"]), min(W, t * 3.7 + abs(q["mid"]) + 5)) / 2
            wide = sorted(v[5] for v in vs)[len(vs) // 2] / 2 - q["hw"] if vs and c[1] else 0
            if .5 < wide: q["edge"] = min(wide, 3.0); tell["with paved shoulders"] += 1  # which the city's map leaves out: asphalt beyond hw, where the white line stays
        tell["cut"] += len(parts) - 1
    # At a shallow fork the two readings can both include the other road.
    # Keep the junctions fixed and follow the two sides of the island.
    for q in data.get("forks", []):
        for i in by[q["road"]]:
            r = roads[i]
            if max(math.dist(q["from"], r["p"][0]), math.dist(q["to"], r["p"][-1])) > 6: continue
            if "lanes" in q and not r["b"]:
                r.update(f=q["lanes"], mid=0, turn=(q["lanes"], 0, 0, 0, 0, 0))
            r.update(p=[r["p"][0], *map(tuple, q["via"]), r["p"][-1]], hw=q["width"] / 2, rows=[], fork=True)
            tell["forks"] += 1
            break
        else: print("  no such fork:", q["road"], q["from"])
    print("  between the crossings:", dict(tell))


AFTER = 110  # metres from a crossing within which no lane ends as long as the asphalt has room for it


def exits(nodes, roads):
    """A lane that ends a few steps behind a crossing backs the traffic up into it. Where the asphalt beyond is wide enough it goes on: the first metres of the next piece get as many lanes that way."""
    ends = defaultdict(list); n = 0
    for r in roads:
        if r.get("slim") and not r["b"]: r["hw"] = min(r["hw"], r["f"] * 1.85 + .5)  # the ground dug up beside it was measured with it
    for i, r in enumerate(roads): ends[r["n0"]].append((i, 0)); ends[r["n1"]].append((i, 1))
    for m, v in list(ends.items()):
        if len(v) != 2 or nodes[m][3] or v[0][0] == v[1][0]: continue
        for (i, e), (j, f) in (v, v[::-1]):
            a, b = roads[i], roads[j]; out, on = a["f"] if e else a["b"], b["b"] if f else b["f"]
            if not on or out <= on or a["rank"] > 3 or length(a["p"]) > 60 or any(r["bridge"] or r["tunnel"] or r["ring"] or r.get("dip") for r in (a, b)) or bool(a["b"]) != bool(b["b"]): continue
            L = length(b["p"]); k = L / max(1, b.get("long", L)); need = (b["f"] + b["b"] + out - on) * 2.9 + max(0, b["mid"]); far = 0
            for s, W, gap in sorted((L - q[0] * k if f else q[0] * k, q[1], q[2]) for q in b.get("rows", [])):
                if W - (gap or 0) < need: break
                far = s
            far = min(far, AFTER - length(a["p"]), L * .7)
            if far < 25: continue
            q = split(nodes, roads, j, f, far)
            if q == j: continue
            r = roads[q]; r["b" if f else "f"] = out; r["turn"] = (r["f"], 0, 0, r["b"], 0, 0) if r["b"] else (r["f"], 0, 0, 0, 0, 0); was = r["hw"]; r["hw"] = max(was, need / 2 + .3); less(r, r["hw"] - was); r["rows"] = []; n += 1
            if f: b["long"] = b.get("long", L) * length(b["p"]) / L
            else: b["rows"] = [(q_[0] - far / k, *q_[1:]) for q_ in b.get("rows", [])]; b["long"] = b.get("long", L) - far / k
            break
    print("  lanes led on behind a crossing:", n)


def faults(nodes, roads, half, show=0):
    """What must not be on any road: two halves, or a half and the whole road, whose lanes run through each other (more than they do in the last metres before they meet), and asphalt that gets wider in a step. Kerbs of two halves meet before every place where the halves join: that count only tells when it grows."""
    ends = defaultdict(list); by = defaultdict(list); through = []; steps = []; kerbs = 0
    for i, r in enumerate(roads):
        if r["ring"] or r["bridge"] or r["tunnel"] or r.get("dip") or r["rank"] < 1: continue
        ends[r["n0"]].append((i, 0)); ends[r["n1"]].append((i, 1))
        if r["name"] and 1 < r["rank"] < 5 or not r["b"] and r["rank"] < 2: by[r["name"]].append(i)
    lanes = lambda r: min(3.5, 2 * r["hw"] / r["f"]) * r["f"] / 2
    for l in by.values():
        for i in l:
            r = roads[i]; L = length(r["p"])
            for j in l:
                q = roads[j]
                if r["b"] or j <= i and not q["b"] or j == i or min(near(p, q["p"]) for p in r["p"]) > 60: continue
                worst = far = 0
                for s in range(2, int(L), 3):
                    a, b = cut(r["p"], s); m = a[-1]; d = near(m, q["p"]) if b else 99
                    if d > 14: continue
                    k = min(range(1, len(q["p"])), key=lambda k: near(m, q["p"][k - 1:k + 1])); u = [y - x for x, y in zip(a[-2], m)]; v = [y - x for x, y in zip(q["p"][k - 1], q["p"][k])]
                    if (abs if q["b"] else float)(u[0] * v[0] + u[1] * v[1]) * (-1 if q["b"] else 1) > -.8 * math.hypot(*u) * math.hypot(*v): continue  # not one there and one back
                    if min(math.dist(m, q["p"][0]), math.dist(m, q["p"][-1])) < d + .5 and d > 1: continue  # past its end
                    o = lanes(r) + (q["hw"] if q["b"] else lanes(q)) - d
                    if not q["b"] and r["hw"] + r.get("edge", 0) + q["hw"] + q.get("edge", 0) > d + .5: kerbs += 3
                    if o > .5: far += 3; worst = max(worst, o); at = m
                if far > SWING: through.append((far, round(worst, 1), r["name"], *map(round, at)))
    for n, v in ends.items():
        if len(v) != 2 or v[0][0] == v[1][0]: continue
        (a, e), (b, f) = ((roads[i], e) for i, e in v)
        if bool(a["b"]) != bool(b["b"]) or min(a["rank"], b["rank"]) < 2: continue
        d = abs(half(a, e * length(a["p"]), length(a["p"])) - half(b, f * length(b["p"]), length(b["p"])))
        if d > 1: steps.append((round(d, 1), a["name"], round(nodes[n][0]), round(nodes[n][2])))
    print("  halves that run through each other:", len(through), "with", sum(q[0] for q in through), "m, their kerbs:", kerbs, "m, steps in the asphalt:", len(steps))
    for q in (*sorted(through, reverse=True)[:show], *sorted(steps, reverse=True)[:show]): print("   ", *q)
