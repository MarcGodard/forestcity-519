#!/usr/bin/env python3
"""Bicycle lanes and tracks: from the list a city keeps of its own to the roads of the pack. Used by city_bake.py.

  python3 -I tools/city_bikes.py london-on      asks the city's server again and writes tools/cities/<name>.bikes.json; the kinds of its green paint stay

What the pack gets is text that older readers pass over: bikes=road way kind s0 s1 off w;...
way: 0 right of the road's own direction, 1 left of it; 2 more: used both ways. kind: 1 white line, 2 a painted strip to the cars, 3 posts or a kerb to the cars, 4 behind the kerb; 8 more: green.
s0 s1: metres along the road. off: from the road's line to the middle of the lane, w: its width. Lanes on the asphalt lie inside hw, which stays the kerb: off + w / 2 = hw. What is left to the cars: cars().
From the City of London's open data, Bike Routes - On Street: https://opendata.london.ca/datasets/b9ccfd746f2640b78cc18d2b78ef586a_20 under its Terms of Use, see README.md.
"""
import json, math, os, re, sys
from collections import Counter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WIDE = {1: (0.0, 1.5), 2: (.6, 1.5), 3: (.5, 1.6)}  # metres kept from the cars, and of its own
KIND = (("buffered", 2), ("protected", 3), ("cycle track", 4), ("multi-use", 4), ("bike lane", 1))


def kind(s): return next((k for w, k in KIND if w in (s or "").lower()), 0)


def match(roads, lines):
    """What runs beside each road: {road: [[way, kind, s0, s1, both ways]]}. lines: as in the file, points in metres."""
    import numpy as np, shapely
    from shapely import STRtree
    from shapely.geometry import LineString, Point
    seg, of = [], []
    for k, q in enumerate(lines):
        for a, b in zip(q["at"], q["at"][1:]):
            if math.dist(a, b) > .5: seg.append(LineString([a, b])); of.append((k, ((b[0] - a[0]) / math.dist(a, b), (b[1] - a[1]) / math.dist(a, b))))
    t = STRtree(seg); word = lambda n: (n.split() or [""])[0]; out = {}
    half = [i for i, r in enumerate(roads) if not r["b"] and r["rank"] < 6]; ht = STRtree([LineString(roads[i]["p"]) for i in half])
    for i, r in enumerate(roads):
        if not 1 < r["rank"] < 6 or r["ring"] or r["cls"] == "entrance": continue
        l = LineString(r["p"]); L = l.length; n = max(3, int(L / 8)); rows = []
        for j in range(n):
            s = L * (j + .5) / n; p, a, b = l.interpolate(s), l.interpolate(max(0, s - 2)), l.interpolate(min(L, s + 2)); d = math.dist((a.x, a.y), (b.x, b.y)) or 1; u = (b.x - a.x) / d, (b.y - a.y) / d; best = None
            for k in t.query(p, predicate="dwithin", distance=17):
                q, v = of[k]; c = u[0] * v[0] + u[1] * v[1]; e = seg[k].distance(p); same = word(lines[q]["street"]) == word(r["name"])
                if abs(c) < .9 or not same and e > 7: continue
                if best is None or e + 8 * (not same) < best[0]: best = (e + 8 * (not same), lines[q], c > 0)
            rows.append((s, best and (best[1]["right"], best[1]["left"], best[1]["both"]) if best is None or best[2] else (best[1]["left"], best[1]["right"], best[1]["both"])))
        if not any(q for _, q in rows): continue
        m = l.interpolate(.5, normalized=True); d = r["p"][-1][0] - r["p"][0][0], r["p"][-1][1] - r["p"][0][1]
        twin = not r["b"] and any(roads[half[k]]["name"] == r["name"] and (lambda q: q[-1][0] - q[0][0])(roads[half[k]]["p"]) * d[0] + (lambda q: q[-1][1] - q[0][1])(roads[half[k]]["p"]) * d[1] < 0 for k in ht.query(m, predicate="dwithin", distance=30))
        for way in (0, 1):
            if way and twin: continue
            run = None
            for j, (s, q) in enumerate(rows):
                k = (q[way], q[2]) if q and q[way] else None
                if run and k == run[0]: run[2] = j
                else:
                    if run: out.setdefault(i, []).append((way, run))
                    run = [k, j, j] if k else None
            if run: out.setdefault(i, []).append((way, run))
        out[i] = [[way, k[0], 0.0 if a == 0 else L * a / n, L if b == n - 1 else L * (b + 1) / n, k[1]] for way, (k, a, b) in out.get(i, [])]
        out[i] = [q for q in out[i] if q[3] - q[2] > min(20, L * .6)]
        if not out[i]: del out[i]
    return out


def lay(nodes, roads, data, xy, paths, divide):
    """r["bike"] = [[way, kind, s0, s1, off, w]] for every road that has some. A track behind the kerb only where the map has its path: laid by the list alone it lay beside the real one more often than on it.
    A lane on the asphalt runs along a whole road: roads are cut where one begins. hw is the kerb and stays it, what is left to the cars: cars().
    paths: lines of the map that bicycles have for themselves."""
    from shapely import STRtree
    from shapely.geometry import LineString
    lines = data.get("lines", [])
    if not lines: return
    for q in lines: q["at"] = [xy(*p) for p in q["line"]]
    n = 0
    for i, l in match(roads, lines).items():
        r = roads[i]; L = LineString(r["p"]).length; at = sorted({round(s, 1) for q in l if q[1] < 4 for s in q[2:4] if 40 < s < L - 40}); j = i; was = 0
        for s in at:
            if s - was < 40 or r["bridge"] or r["tunnel"]: continue
            k = divide(nodes, roads, j, s - was)
            if k == j: break
            j, was = k, s; n += 1
    t = STRtree([LineString(p) for p in paths]); km = Counter(); moved = []; one = 0
    for i, l in match(roads, lines).items():
        r = roads[i]; g = LineString(r["p"]); L = g.length; low = ((r["f"] + r["b"]) * 3.0 + abs(r["mid"])) / 2 + (.15 if r["b"] else .05); bike = []
        on = [q for q in l if q[1] < 4]
        for q in on[:]:  # beside a lane to turn right from it lies between that and the others, dashed: none there
            if r["turn"][5 if q[0] else 2]: on.remove(q); km["ends before a right turn lane"] += L / 1000
        best = {}  # one kind a side, the longest
        for q in on: best[q[0]] = max(best.get(q[0], q), q, key=lambda q: q[3] - q[2])
        on = list(best.values()); tight = lambda w: low + max(WIDE[q[1]][0] for q in on) + w if r["b"] else low + sum(WIDE[q[1]][0] + w for q in on) / 2
        if on:  # a half of a road, or a one way street, has its lane on one side and must not grow to the other: there it fits or it stays away
            room = r["hw"] + r.get("edge", 0); need = tight(1.2)
            if need - room > (1.6 if r["b"] else 0): km["no room"] += L / 1000 * len(on); print("  no room for bicycles:", r["name"], [round(v) for v in g.interpolate(.5, normalized=True).coords[0]], f"{room:.1f} of {need:.1f} m"); on = []
        if on:
            r["hw"] = max(room, need); r.pop("edge", None); moved.append((max(0, need - room), L)); one += len(on) == 1; spare = r["hw"] - need
            for way, k, *_ in on: w = min(WIDE[k][1], 1.2 + spare * (1 if r["b"] else 2 / len(on))); bike.append([way, k, 0.0, L, r["hw"] - w / 2, w]); km[k] += L / 1000
        for way, k, a, b, both in l:
            if k < 4: continue
            w = 3.0 if both else 1.5; o = r["hw"] + r.get("edge", 0); sd = -1 if way else 1; d = []; m = max(3, int((b - a) / 10))
            for j in range(m):
                s = a + (b - a) * (j + .5) / m; p, u, v = g.interpolate(s), g.interpolate(max(0, s - 1)), g.interpolate(min(L, s + 1)); e = math.dist((u.x, u.y), (v.x, v.y)) or 1; nx, nz = -(v.y - u.y) / e * sd, (v.x - u.x) / e * sd
                c = LineString([(p.x + nx * o, p.y + nz * o), (p.x + nx * (o + 25), p.y + nz * (o + 25))]); h = [p.distance(x) for x in (c.intersection(t.geometries[y]) for y in t.query(c, predicate="intersects")) if not x.is_empty]
                if h: d.append(min(h))
            there = len(d) > .5 * m; km["4" if there else "4, not on the map"] += (b - a) / 1000
            if there: bike.append([way + 2 * both, 4, a, b, sorted(d)[len(d) // 2], w])
        if bike: r["bike"] = bike
    for r in roads:  # green where somebody saw it
        for q in r.get("bike", ()):
            if any(math.dist(p, spot(r, q, (q[2] + q[3]) / 2)) < 6 for p in data.get("green", ())): q[1] += 8
    print("  bicycles, km:", {k: round(v, 1) for k, v in km.items()}, "roads cut for them:", n, "with lanes on one side only:", one, "of", len(moved), "kerb moved out, km:", round(sum(b for a, b in moved if a > .3) / 1000, 1))


def spot(r, q, s):
    """Where the lane q of road r is after s metres."""
    from shapely.geometry import LineString
    g = LineString(r["p"]); p, u, v = g.interpolate(s), g.interpolate(max(0, s - 1)), g.interpolate(min(g.length, s + 1)); e = math.dist((u.x, u.y), (v.x, v.y)) or 1; o = q[4] * (-1 if q[0] & 1 else 1)
    return p.x - (v.y - u.y) / e * o, p.y + (v.x - u.x) / e * o


def cars(r):
    """Half the width left to the cars, and how far to the right of the road's line its middle lies: only a road one way gives them all that is beside the lane, the others keep their line."""
    a = [r["hw"], r["hw"]]
    for q in r.get("bike", ()):
        if q[1] & 7 < 4: a[q[0] & 1] = min(a[q[0] & 1], q[4] - q[5] / 2 - WIDE[q[1] & 7][0])
    return (min(a), 0.0) if r["b"] else ((a[0] + a[1]) / 2, (a[0] - a[1]) / 2)


def text(roads):
    l = [f"{i} {q[0]} {q[1]} {q[2]:.0f} {q[3]:.0f} {q[4]:.2f} {q[5]:.2f};" for i, r in enumerate(roads) for q in r.get("bike", ())]
    return "bikes=" + "".join(l) + "\n" if l else ""


def fetch(name):
    import time, urllib.parse, urllib.request
    with open(f"{ROOT}/tools/cities/{name}.json") as f: base = json.load(f)["bikes"]
    out = []
    for url in base:
        q = dict(where="1=1", outFields="*", outSR=4326, geometryPrecision=6, f="json")
        d = json.load(urllib.request.urlopen(urllib.request.Request(url + "/query?" + urllib.parse.urlencode(q), headers={"User-Agent": "Mozilla/5.0 (compatible; reference-viewer)"}), timeout=90)); time.sleep(1)
        for f in d["features"]:
            a = f["attributes"]; l, r = kind(a["LeftSide"]), kind(a["RightSide"])
            if a["Status"] != "Existing" or not (l or r): continue
            both = "bi-" in (a["UniorBidirectional"] or "").lower(); k = 1 if "north" in (a["RefDirection"] or "").lower() else 0
            for p in f["geometry"]["paths"]:
                p = [[y, x] for x, y, *_ in p]
                if p[-1][1 - k] < p[0][1 - k]: p = p[::-1]  # the way its left and right are meant
                out.append(dict(street=(a["Street"] or "").strip().upper(), left=l, right=r, both=both, line=p))
    out.sort(key=lambda q: (q["street"], q["line"][0])); p = f"{ROOT}/tools/cities/{name}.bikes.json"; old = json.load(open(p)) if os.path.exists(p) else {}
    with open(p, "w") as f:
        f.write('{"about": ' + json.dumps("Bicycle lanes and tracks from City of London Open Data, Bike Routes - On Street (https://opendata.london.ca/datasets/b9ccfd746f2640b78cc18d2b78ef586a_20), Terms of Use: https://london.maps.arcgis.com/sharing/rest/content/items/e31458fd0c7e41dd9f93144a9550781d/data. left, right: kinds as in tools/city_bikes.py, 0 none, looking along the line (latitude, longitude). green: x, z of places where the photographs show green paint") + ',\n"green": ' + json.dumps(old.get("green", [])) + ',\n"lines": [\n' + ",\n".join(json.dumps(q) for q in out) + "\n]}\n")
    print(len(out), "stretches", dict(Counter(k for q in out for k in (q["left"], q["right"]))))


if __name__ == "__main__": fetch(sys.argv[1])
