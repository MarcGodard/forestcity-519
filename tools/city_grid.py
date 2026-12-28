"""Transmission rights of way and transformer stations, in the same tiles as distribution."""
import json, math, os
from collections import Counter, defaultdict

from shapely import Point, Polygon, STRtree

from city_poles import Posts, close, rounded
from city_signs import ROOT

TOWER, FROM, TO, STATION = 39, 40, 41, 42
LATTICE, STEEL, SINGLE, TERMINAL, END_SINGLE = range(5)


def tag(form, a, b):
    # A crossarm is the same after half a turn.
    yaw = math.atan2(b[1] - a[1], b[0] - a[0]) + math.pi / 2
    return (form << 5) | (round(yaw * 32 / math.pi) % 32)


def transmission(name, st, extra):
    path = f"{ROOT}/tools/cities/{name}.power.json"
    if not os.path.exists(path): return
    with open(path) as f: data = json.load(f)
    yards = STRtree([Polygon(p) for p in data["yards"].values()])
    # Some mapped tower sites and fenced stations lie in industrial paving.
    industrial = set(map(tuple, data.get("industrial", [])))
    posts, feet, form = Posts(), {}, {}
    links, adj = set(), defaultdict(set)
    c = st.c

    def site(p, a, b, size):
        # An imported point may land on a track or the roadway. Slide
        # along the corridor first, keeping the path of the conductors.
        yaw = math.atan2(b[1] - a[1], b[0] - a[0])
        paved = tuple(p) in industrial
        for d in (0, 2, 5, 9, 15, 24, 36, 50):
            for turn in ((0, math.pi, 1.57, -1.57) if 0 < d <= 9 else (0, math.pi) if d else (0,)):
                q = rounded((p[0] + d * math.cos(yaw + turn), p[1] + d * math.sin(yaw + turn)))
                pt = Point(q)
                if posts.nearest(q, 11) or st.posts.nearest(q, size + 1): continue
                if st.hard(q, size, (paved and d <= 9) or close(yards, pt, 0)): continue
                if close(st.houses, pt, size + .8) or close(st.ramps, pt, size + 1): continue
                if close(st.tracks, pt, size + 3) or close(st.decks, pt, size) or close(st.fixed, pt, size + .5): continue
                return q

    for line in data["lines"]:
        kind = {"single": SINGLE, "double": LATTICE, "steel": STEEL}[line["form"]]
        row = [tuple(p) for p in line["points"]]
        supports = [row[0]]
        for a, b in zip(row, row[1:]):
            gap = math.dist(a, b)
            n = math.ceil(gap / (290 if kind == SINGLE else 445))
            for i in range(1, n):
                supports.append(tuple(x + (y - x) * i / n for x, y in zip(a, b)))
            supports.append(b)
        last = None
        for i, p in enumerate(supports):
            if p not in feet:
                end = i in (0, len(supports) - 1) and close(yards, Point(p), 35)
                k = (END_SINGLE if kind == SINGLE else TERMINAL) if end else kind
                a, b = supports[max(0, i - 1)], supports[min(i + 1, len(supports) - 1)]
                q = site(p, a, b, 4.9 if k in (LATTICE, SINGLE) else 2.6 if end else 1.3)
                if not q and k in (LATTICE, SINGLE):
                    q = site(p, a, b, 1.3)
                    if q: k = STEEL
                if not q:
                    print("No tower site", p, line["route"])
                    continue
                posts.add(q)
                feet[p], form[q] = q, k
            q = feet[p]
            while last and math.dist(last, q) > 480:
                at = tuple((x + y) / 2 for x, y in zip(last, q))
                mid = site(at, last, q, 4.9)
                style = kind
                if not mid:
                    mid = site(at, last, q, 1.3)
                    style = STEEL
                if not mid: break
                form[mid] = style
                posts.add(mid)
                links.add(tuple(sorted((last, mid))))
                last = mid
            if last and last != q: links.add(tuple(sorted((last, q))))
            last = q

    for a, b in sorted(links):
        adj[a].add(b); adj[b].add(a)
    tags = {}
    for p, neighbours in sorted(adj.items()):
        a, b = sorted(neighbours, key=lambda q: (-math.dist(p, q), q))[:2] if len(neighbours) > 1 else (p, min(neighbours))
        tags[p] = tag(form[p], a, b)
        extra[c.where(*p)].append((TOWER, p, tags[p]))
    for a, b in sorted(links):
        ij = c.where((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        if ij not in st.tiles or math.dist(a, b) > 500:
            raise ValueError(f"Transmission span needs a support: {a}, {b}")
        extra[ij].extend(((FROM, a, tags[a]), (TO, b, tags[b])))

    stations = 0
    for p in data["centres"]:
        yard = yards.geometries[yards.nearest(Point(p))]
        a, b = max(zip(yard.exterior.coords, list(yard.exterior.coords)[1:]), key=lambda pair: math.dist(*pair))
        q = site(p, a, b, 5.7)
        if q and yard.contains(Point(q)):
            extra[c.where(*q)].append((STATION, q, tag(0, a, b)))
            posts.add(q)
            stations += 1
    print(len(links), "transmission spans,", dict(Counter(form.values())), "supports by type,", stations, "station banks")
