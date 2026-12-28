"""One service drop per old home, from the nearest clear distribution pole."""
from collections import Counter
import math

import shapely as sh
from shapely import LineString, Point, STRtree

from city_lines import middle
from city_poles import close, rounded
from city_wires import ground

DROP, EAVE = 37, 38


def services(lines):
    st = lines.street
    pavement = {}
    def over_road(line):
        x, z, xx, zz = line.bounds
        i, j = st.c.where(x, z)
        a, b = st.c.where(xx, zz)
        for u in range(i, a + 1):
            for v in range(j, b + 1):
                if (u, v) not in st.tiles: continue
                if (u, v) not in pavement:
                    triangles = ground(st.c.tile(u, v), st.c.x0 + 256 * u, st.c.z0 + 256 * v, {0, 10, 16})
                    pavement[u, v] = STRtree(sh.polygons(triangles) if triangles else [])
                if close(pavement[u, v], line, .1): return True
        return False
    points = sorted(p for p, row in lines.power.items() if row)
    poles = STRtree([Point(p) for p in points])
    runs = STRtree([LineString([a, b]) for a, row in lines.adj.items() for b in row if a < b])
    for i, (height, low) in st.eaves.items():
        h = st.houses.geometries[i]
        if low < 260 or not h.is_valid: continue
        choices = []
        for j in poles.query(h, predicate="dwithin", distance=29):
            p = points[j]
            q = rounded(sh.shortest_line(poles.geometries[j], h).coords[-1])
            choices.append((math.dist(p, q), p, q))
        for d, p, q in sorted(choices):
            wire = LineString([p, q])
            if any(k != i for k in st.houses.query(wire, predicate="dwithin", distance=.65)): continue
            if len(runs.query(wire, predicate="crosses")): continue
            if close(st.tracks, wire, 4) or close(st.decks, wire, 1): continue
            # Avoid low drops over the carriageway, especially on narrow lots.
            if low < 540:
                tail = LineString([wire.interpolate(d * .4).coords[0], q])
                if over_road(tail): continue
                if any(st.lines.geometries[k].distance(tail) < st.roads[k]["hw"] for k in st.lines.query(tail, predicate="dwithin", distance=22)): continue
            ij = st.c.where(*middle(p, q))
            if ij in st.tiles:
                yield ij, p, q, height
                break


def cans(lines, served, mapped, risers):
    """Share a transformer with the next pole or two on the same circuit."""
    loads = Counter(served)
    supplied = set()
    def supply(p):
        supplied.add(p)
        for q in lines.power[p]:
            supplied.add(q)
            for r in lines.power[q]:
                if math.dist(p, q) + math.dist(q, r) <= 72: supplied.add(r)
    for p in mapped: supply(p)
    for p in sorted(loads, key=lambda p: (p in risers, -loads[p], p)):
        if p in supplied: continue
        # Opposite the lamp, or beside the pipe on a riser.
        turn = 64 if p in risers else 128
        yield p, round(lines.yaw[p] * 256 / math.tau + turn) % 256
        supply(p)
