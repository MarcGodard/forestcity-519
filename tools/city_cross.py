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


def signals(nodes, roads, data):
    """Signals on the city's list that the map lacks. The byte that says signal: 1, 2 more where a crossing is two lines instead of a ladder, 4 more where only people on foot call it."""
    deg = Counter(n for r in roads for n in (r["n0"], r["n1"])); J = [i for i in range(len(nodes)) if deg[i] >= 3]; tell = Counter()
    for key, more, reach in (("signals", 0, 24), ("for_walkers", 4, 16)):
        have = [(n[0], n[2]) for n in nodes if n[3]]
        for x, z in data.get(key, []):
            if any(math.dist((x, z), q) < 40 for q in have): tell[key + " as mapped"] += 1; continue
            g = [i for i in J if math.dist((x, z), (nodes[i][0], nodes[i][2])) < reach]
            if not g: tell[key + " with no junction there"] += 1; continue
            if more: g = [min(g, key=lambda i: math.dist((x, z), (nodes[i][0], nodes[i][2])))]
            m = [sum(nodes[i][k] for i in g) / len(g) for k in (0, 2)]; tell[key + " added"] += 1
            for i in g: nodes[i][3:6] = [1 | more, *m]
    for q in data.get("places", []):
        l = [a.get("cross") for a in q["arms"]]
        if l.count("lines") > l.count("ladder"):
            for n in nodes:
                if n[3] and math.dist((n[0], n[2]), (q["x"], q["z"])) < 40: n[3] |= 2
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
            j = split(nodes, roads, i, e, bay); n += 1
            if j == i: continue
            for t in ("f", "b", "mid", "hw", "turn", "ask", "read"): roads[j][t] = q[t]
            if e and "rows" in r: r["long"] = r.get("long", L) * length(r["p"]) / L
            elif "rows" in r: r["rows"] = [(q[0] - bay / k, *q[1:]) for q in r["rows"]]; r["long"] = r.get("long", L) - bay / k
    print("  approaches cut off:", n)


AFTER = 110  # metres from a crossing within which no lane ends as long as the asphalt has room for it


def exits(nodes, roads):
    """A lane that ends a few steps behind a crossing backs the traffic up into it. Where the asphalt beyond is wide enough it goes on: the first metres of the next piece get as many lanes that way."""
    ends = defaultdict(list); n = 0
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
            r = roads[q]; r["b" if f else "f"] = out; r["turn"] = (r["f"], 0, 0, r["b"], 0, 0) if r["b"] else (r["f"], 0, 0, 0, 0, 0); r["hw"] = max(r["hw"], need / 2 + .3); r["rows"] = []; n += 1
            if f: b["long"] = b.get("long", L) * length(b["p"]) / L
            else: b["rows"] = [(q_[0] - far / k, *q_[1:]) for q_ in b.get("rows", [])]; b["long"] = b.get("long", L) - far / k
            break
    print("  lanes led on behind a crossing:", n)
