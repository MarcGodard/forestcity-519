"""Find room in the actual streets of a pack, including across tile boundaries."""
import math, struct
from collections import defaultdict

import shapely as sh
from shapely import LineString, Point, Polygon, STRtree

from city_signs import fixed
from city_wires import crossings, footprints, ground


def rounded(p):
    return round(p[0] * 64) / 64, round(p[1] * 64) / 64


def close(tree, shape, distance):
    return len(tree.query(shape, predicate="dwithin", distance=distance)) != 0


class Posts:
    """A growing set. Keep the exact foot of each support as its key."""
    def __init__(self):
        self.cells = defaultdict(list)

    def add(self, p):
        self.cells[int(p[0] // 32), int(p[1] // 32)].append(p)

    def near(self, p, d):
        x, z = p
        for i in range(int((x - d) // 32), int((x + d) // 32) + 1):
            for j in range(int((z - d) // 32), int((z + d) // 32) + 1):
                for q in self.cells.get((i, j), ()):
                    if math.dist(p, q) <= d: yield q

    def nearest(self, p, d):
        return min(self.near(p, d), key=lambda q: math.dist(p, q), default=None)


class Streets:
    def __init__(self, c):
        self.c = c
        self.tiles, self.paving = set(), {}
        houses, fixed_points = [], []
        self.lamps, self.eaves = {}, {}
        for i, j, u in c.tiles():
            self.tiles.add((i, j))
            x, z = c.x0 + 256 * i, c.z0 + 256 * j
            s, e = fixed(u)
            headers = []
            base = len(houses)
            houses.extend(Polygon(l) for l in footprints(u, x, z, headers))
            # HOU1 follows spans and low walls, as in Town::parse.
            t = e + 2 + 8 * struct.unpack_from("<H", u, e)[0]
            n = struct.unpack_from("<H", u, t)[0]; t += 2
            for _ in range(n): t += 2 + 4 * u[t + 1]
            plans = u[t:t + 4] == b"HOU1"
            t += 4
            for ix, (k, floors, height, raised, floor, look) in enumerate(headers):
                old = k >> 6 in (1, 3)
                low = 360 if k >> 6 == 1 else max(260, height - 40)
                if plans and u[t]:
                    old = u[t + 1] <= 170
                    low = min((10 * u[t + 21 + b * 11] for b in range(u[t + 12])), default=low)
                    t += 13 + u[t + 12] * 11
                else: t += 1
                if old and not raised and k & 63 == 0 and "facade=" not in c.looks[look]:
                    self.eaves[base + ix] = (floor + min(570, low - 20), low)
            for k, a, b, yaw in struct.iter_unpack("<BhhB", u[s + 2:e]):
                p = x + a / 64, z + b / 64
                if k in (0, 4): self.lamps[p] = yaw
                elif k != 3 and k < 32: fixed_points.append(Point(p))
        self.houses = STRtree(houses)
        self.ramps = STRtree([LineString(l) for l in crossings(c)])
        self.tracks = STRtree([LineString(l) for l in c.rails if len(l) >= 2])
        self.high_tracks = STRtree([LineString(pair) for pair in c.high_tracks])
        self.fixed = STRtree(fixed_points)
        self.roads = [r for r in c.roads if not r["tunnel"]]
        self.lines = STRtree([LineString(r["p"]) for r in self.roads])
        self.decks = STRtree([LineString(r["p"]).buffer(r["hw"] + 1) for r in self.roads if r["bridge"]])
        self.posts = Posts()

    def hard(self, p, margin, industrial=False):
        # Most queries need just one tile. Keep only its triangles, in a spatial index.
        c = self.c
        i, j = c.where(*p)
        if (i, j) not in self.tiles: return True
        x, z = p
        for a in range(c.where(x - margin, z)[0], c.where(x + margin, z)[0] + 1):
            for b in range(c.where(x, z - margin)[1], c.where(x, z + margin)[1] + 1):
                if (a, b) not in self.tiles: continue
                key = a, b, industrial
                if key not in self.paving:
                    classes = {0, 4, 10, 11, 13, 14, 16}
                    if not industrial: classes.add(3)
                    tri = ground(c.tile(a, b), c.x0 + 256 * a, c.z0 + 256 * b, classes)
                    self.paving[key] = STRtree(sh.polygons(tri) if tri else [])
                if close(self.paving[key], Point(p), margin): return True
        return False

    def clear(self, p):
        pt = Point(p)
        return (not self.hard(p, .36) and not close(self.ramps, pt, 1.65) and not close(self.tracks, pt, 4)
                and not close(self.decks, pt, .5) and not close(self.houses, pt, 1.55) and not close(self.fixed, pt, 1.05)
                and self.posts.nearest(p, 3.5) is None)

    def site(self, p, limit, direction=0):
        # Prefer a small move along the run, especially at driveways.
        for d in (0, .65, 1.25, 2, 3, 4.5, 6, 8):
            if d > limit: break
            for k in range(12 if d else 1):
                a = direction + (k % 2) * math.pi + (k // 2) * math.pi / 6
                q = rounded((p[0] + d * math.cos(a), p[1] + d * math.sin(a)))
                if self.clear(q): return q

    def beside(self, a, b):
        """A wire parallel to a nearby street, including across an intersection."""
        x, z = b[0] - a[0], b[1] - a[1]
        d = math.hypot(x, z)
        m = Point(a[0] + x / 2, a[1] + z / 2)
        for i in self.lines.query(m, predicate="dwithin", distance=23):
            l = self.lines.geometries[i]
            if self.roads[i]["rank"] < 2 or l.distance(m) > self.roads[i]["hw"] + 12: continue
            t = l.project(m)
            u, v = l.interpolate(max(0, t - 9)), l.interpolate(t + 9)
            if abs((u.x - v.x) * x + (u.y - v.y) * z) > .92 * d * u.distance(v): return True
        return False
