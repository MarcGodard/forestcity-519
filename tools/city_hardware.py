"""Choose attachments from the completed runs, including both sides of tile seams."""
import math
from collections import Counter

import numpy as np
from shapely import LineString, Point, STRtree, polygons

from city_lines import angle, components, middle
from city_poles import close
from city_wires import ground

RISER, GUY, ARMS = 34, 35, 36


def arms(lines):
    """Keep the same crossarms through a junction, even when the kerb moves."""
    st = lines.street
    roads = [r for r in st.roads if 2 <= r["rank"] <= 3]
    tree = STRtree([LineString(r["p"]) for r in roads])
    count = Counter()
    for a, row in lines.power.items():
        for b in row:
            if a >= b: continue
            m = Point(middle(a, b))
            for i in tree.query(m, predicate="dwithin", distance=24):
                r, l = roads[i], tree.geometries[i]
                if l.distance(m) > r["hw"] + 10: continue
                t = l.project(m)
                p, q = l.interpolate(max(0, t - 10)), l.interpolate(t + 10)
                if abs((a[0] - b[0]) * (p.x - q.x) + (a[1] - b[1]) * (p.y - q.y)) < .88 * p.distance(q) * math.dist(a, b): continue
                n = 2 if r["town"] and r["rank"] == 2 else 1
                count[a], count[b] = max(count[a], n), max(count[b], n)
    # Fill holes over a side street or when the survey bends round a driveway.
    for p in sorted(lines.power):
        adj = lines.power[p]
        for a in adj:
            for b in adj:
                if a < b and angle(p, a, b) < -.75:
                    count[p] = max(count[p], min(count[a], count[b]))
    return {p: n for p, n in count.items() if n and p not in lines.narrow}


TALL, RAIL = 4, 8


def terrain(c):
    """Base heights of the poles, on the same grid triangles as Town::land."""
    w, h = c.nx * 16 + 1, c.nz * 16 + 1
    grid = np.frombuffer(c.head, "<i2", w * h, len(c.head) - 4 * w * h).reshape(h, w)
    grid = grid.cumsum(1, dtype=np.int16).cumsum(0, dtype=np.int16) * .01
    def land(p):
        x, z = (p[0] - c.x0) / 16, (p[1] - c.z0) / 16
        i, j = int(x), int(z)
        u, v = x - i, z - j
        a = grid[j, i] * (1 - max(u, v)) + grid[j + 1, i + 1] * min(u, v)
        return a + (grid[j, i + 1] if u > v else grid[j + 1, i]) * abs(u - v)
    return land


def levels(lines, counts):
    """Where two rows cross over asphalt, carry one above the other."""
    spans = sorted((a, b) for a in lines.adj for b in lines.adj[a] if a < b)
    tree = STRtree([LineString(pair) for pair in spans])
    flags = Counter()
    for i in lines.street.tracks.query(tree.geometries, predicate="dwithin", distance=2)[0]:
        a, b = spans[i]
        if b not in lines.power[a]: continue
        for p in (a, b):
            flags[p] = TALL | RAIL
            counts[p] = max(counts.get(p, 0), 1)
    # A longer span hangs lower. Raise the naturally higher run first,
    # keeping it above both crossings of a divided road.
    land = terrain(lines.street.c)
    def weight(i, hit):
        a, b = spans[i]
        d = tree.geometries[i].length
        t = math.dist(a, hit) / d
        y = land(a) * (1 - t) + land(b) * t - min(1.02, .0004 * d * d) * 4 * t * (1 - t)
        return (b in lines.power[a], flags[a] + flags[b], round(y, 1), counts.get(a, 0) + counts.get(b, 0))
    low = set()
    for i, j in sorted(zip(*tree.query(tree.geometries, predicate="crosses"))):
        if i >= j: continue
        hit = tree.geometries[i].intersection(tree.geometries[j]).coords[0]
        if weight(i, hit) < weight(j, hit): i, j = j, i
        for upper, lower in ((i, j), (j, i)):
            a, b = spans[upper]
            if b not in lines.power[a] or a in low or b in low: continue
            flags[a] |= TALL
            flags[b] |= TALL
            low.update(spans[lower])
            break
    return flags


def anchor(st, p, yaw, walks):
    """The yellow guard must fit on the verge, including its buried anchor."""
    c = st.c
    for turn in (0, 1, -1, 2, -2, 3, -3):
        step = (round(yaw * 256 / math.tau) + turn * 10) % 256
        a = step * math.tau / 256
        q = p[0] + 4.2 * math.cos(a), p[1] + 4.2 * math.sin(a)
        if not st.clear(q): continue
        wire = LineString([p, q])
        if close(st.houses, wire, 1) or close(st.ramps, wire, 1.5) or close(st.fixed, wire, .6): continue
        # Include the pavement and paths across a tile boundary.
        x, z, xx, zz = wire.bounds
        i0, j0 = c.where(x - .3, z - .3)
        i1, j1 = c.where(xx + .3, zz + .3)
        tiles = [(i, j) for i in range(i0, i1 + 1) for j in range(j0, j1 + 1)]
        for i, j in tiles:
            if (i, j) not in st.tiles: break
            if (i, j) not in walks:
                u = c.tile(i, j)
                tr = ground(u, c.x0 + i * 256, c.z0 + j * 256, {0, 1, 3, 4, 7, 9, 10, 11, 12, 13, 14, 16})
                walks[i, j] = STRtree(polygons(tr) if tr else [])
            if close(walks[i, j], wire, .25): break
        else: return step


def fittings(lines, served):
    st = lines.street
    c = st.c
    counts = arms(lines)
    flags = levels(lines, counts)
    for p in sorted(counts.keys() | flags.keys()):
        yield ARMS, p, counts.get(p, 0) | flags[p]
    degree = Counter(n for r in st.roads for n in r["ends"])
    dead = STRtree([Point(c.nodes[n]) for n in degree if degree[n] == 1])
    walks = {}
    for row in components(lines.power):
        # A last house, a dead end or the edge of town needs no pipe. At
        # least one pole supplies each detached run from underground.
        # The lower cables go below the tracks.
        risers = set(row) & lines.stops
        risers.update(p for p in row if flags[p] & RAIL)
        ends = []
        for p in row:
            if len(lines.power[p]) != 1: continue
            x, z = p
            pt = Point(p)
            edge = min(x - c.x0, z - c.z0, c.x0 + c.nx * 256 - x, c.z0 + c.nz * 256 - z) < 65
            if edge: continue
            buried = close(lines.underground, pt, 12)
            ends.append((not buried, p))
            if buried or not (close(dead, pt, 28) or p in served): risers.add(p)
        if ends and not risers: risers.add(min(ends)[1])
        if not risers and all(len(lines.power[p]) > 1 for p in row):
            risers.add(min(row, key=lambda p: (not close(lines.underground, Point(p), 8), p)))
        for p in sorted(risers):
            yield RISER, p, round(lines.yaw[p] * 256 / math.tau + 128) % 256
        for p in row:
            # Pull against the resultant tension at a bend or a tap.
            u = v = 0
            for q in sorted(lines.power[p]):
                d = math.dist(p, q)
                u += (p[0] - q[0]) / d
                v += (p[1] - q[1]) / d
            if math.hypot(u, v) < .53: continue
            direction = anchor(st, p, math.atan2(v, u), walks)
            if direction is not None: yield GUY, p, direction
