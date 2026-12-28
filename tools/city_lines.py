"""Rebuild overhead distribution from pole surveys and streetlight circuits."""
import json, math, os
from collections import Counter, defaultdict

from shapely import LineString, Point, STRtree

from city_poles import Posts, Streets, close, rounded
from city_signs import ROOT
from city_wires import POLE, POLELAMP, country

LAMP = 0


def angle(p, a, b):
    return ((a[0] - p[0]) * (b[0] - p[0]) + (a[1] - p[1]) * (b[1] - p[1])) / (math.dist(p, a) * math.dist(p, b))


def middle(a, b):
    return (a[0] + b[0]) / 2, (a[1] + b[1]) / 2


def components(adj):
    seen = set()
    for p in sorted(adj):
        if p in seen or not adj[p]: continue
        row = [p]; seen.add(p)
        for a in row:
            for b in sorted(adj[a] - seen): row.append(b); seen.add(b)
        yield row


class Lines:
    def __init__(self, c, buried, overhead):
        self.street = Streets(c)
        self.adj, self.power = defaultdict(set), defaultdict(set)
        self.kinds, self.yaw = {}, {}
        self.known, self.stops, self.rural = set(), set(), set()
        self.underground = STRtree([LineString(l) for l in buried])
        self.aerial = STRtree([LineString(l) for l in overhead])
        self.count = Counter()
        self.narrow = set()
        self.cuts = STRtree([])

    def post(self, p, kind=POLE, limit=6, yaw=0):
        q = self.street.site(p, limit, yaw + math.pi / 2)
        if q:
            self.street.posts.add(q)
            self.kinds[q], self.yaw[q] = kind, yaw
        return q

    def buried(self, a, b):
        # An underground crossing does not interrupt the row above it.
        if a in self.known and b in self.known and math.dist(a, b) < 60: return False
        m = Point(middle(a, b))
        if close(self.aerial, m, 5): return False
        for i in self.underground.query(m, predicate="dwithin", distance=13):
            l = self.underground.geometries[i]
            t = l.project(m)
            p, q = l.interpolate(max(t - 8, 0)), l.interpolate(t + 8)
            if abs((p.x - q.x) * (a[0] - b[0]) + (p.y - q.y) * (a[1] - b[1])) > .83 * math.dist(a, b) * p.distance(q):
                return True
        return False

    def link(self, a, b, why):
        if b in self.adj[a]: return
        self.adj[a].add(b); self.adj[b].add(a)
        if LAMP not in (self.kinds[a], self.kinds[b]):
            self.power[a].add(b); self.power[b].add(a)
        self.count[why] += 1

    def room(self, p, q, cosine=.68):
        return all(angle(p, q, r) < cosine for r in self.power.get(p, ()))

    def remove(self, a, b):
        for p, q in ((a, b), (b, a)):
            self.adj[p].remove(q)
            self.power[p].discard(q)

    def free(self, a, b, clearance=1.25, rail=False):
        path = LineString([a, b])
        return (self.street.c.where(*middle(a, b)) in self.street.tiles
                and not close(self.street.houses, path, clearance)
                and (rail or not close(self.street.high_tracks, path, 3))
                and not close(self.cuts, path, 3))

    def infill(self, a, b):
        # Where the middle falls on asphalt, try either side of the crossing.
        d = math.dist(a, b)
        n = math.ceil(d / 51)
        row = [a]
        u, v = (b[0] - a[0]) / d, (b[1] - a[1]) / d
        for i in range(1, n):
            for delta in (0, 7, -7, 14, -14):
                t = i * d / n + delta
                p = a[0] + u * t, a[1] + v * t
                q = self.street.site(p, 6, math.atan2(v, u))
                if q and 16 <= math.dist(row[-1], q) <= 65 and math.dist(q, b) <= 65 * (n - i):
                    row.append(q)
                    break
            else: return
        return row[1:]

    def around(self, a, b):
        # An extra bend can clear a projecting shop on a narrow pavement.
        d = math.dist(a, b)
        if not 14 < d <= 65 or not self.street.beside(a, b): return
        u, v = (b[0] - a[0]) / d, (b[1] - a[1]) / d
        for off in (1, -1, 2, -2, 3, -3, 4, -4):
            for t in (.5, .35, .65, .2, .8):
                if min(t, 1 - t) * d < 6: continue
                q = rounded((a[0] + d * t * u - off * v, a[1] + d * t * v + off * u))
                if not self.room(a, q) or not self.room(b, q) or not self.street.clear(q): continue
                if self.free(a, q) and self.free(q, b): return q

    def join(self, a, b, why):
        """Take in intervening poles. Lay nothing until the whole route fits."""
        d = math.dist(a, b)
        if d < 5 or b in self.adj.get(a, ()): return
        line = LineString([a, b])
        along = []
        for p in self.street.posts.near(middle(a, b), d / 2):
            if p in (a, b) or self.kinds.get(p, LAMP) == LAMP: continue
            if line.distance(Point(p)) > (3.4 if p in self.known else 2.2): continue
            if min(math.dist(p, q) for q in (a, b)) > (4 if p in self.known else 13): along.append(p)
        row = [a] + sorted(along, key=lambda p: math.dist(a, p)) + [b]
        full = [a]
        for u, v in zip(row, row[1:]):
            dist = math.dist(u, v)
            if dist > (86 if why == "mapped" else 65):
                extra = self.infill(u, v)
                if extra is None: return
                full.extend(extra)
            elif why in ("feed", "facing", "tie", "branch", "short") and v not in self.adj.get(u, ()) and not self.free(u, v):
                if LAMP in (self.kinds[u], self.kinds[v]): return
                if why != "feed" and (u not in self.known or v not in self.known): return
                q = self.around(u, v)
                if q is None: return
                full.append(q)
            full.append(v)
        for u, v in zip(full, full[1:]):
            if v in self.adj.get(u, ()): continue
            turn = .85 if why in ("feed", "mapped") else .68
            if math.dist(u, v) < 4 or not self.room(u, v, turn) or not self.room(v, u, turn): return
            if not self.free(u, v): return
        for q in full:
            if q not in self.kinds:
                self.kinds[q], self.yaw[q] = POLE, 0
                self.street.posts.add(q)
        for u, v in zip(full, full[1:]): self.link(u, v, why)

    def surveyed(self, name, lamps, hydro, overhead):
        c = self.street.c
        with open(f"{ROOT}/citydata/{name}/open/lamp.json") as f:
            arms = {c.xy(*l[0]): math.radians(-(t.get("Rotation") or 0) - 90) for t, l in json.load(f)
                    if str(t.get("PublicCartoSymbolType")).startswith("1")}
        lit = Posts()
        for p in lamps: lit.add(p)
        self.survey_posts = Posts()
        with open(f"{ROOT}/citydata/{name}/open/pole.json") as f:
            bare = sorted(c.xy(*l[0]) for t, l in json.load(f))
        for p in bare: self.survey_posts.add(p)

        # Snap by original survey position even if the landing forced a shift.
        at, foot = Posts(), {}
        def support(p, kind=POLE, yaw=0):
            near = at.nearest(p, 4)
            if near: return foot[near]
            q = self.post(p, kind, 6, yaw)
            if q:
                at.add(p); foot[p] = q
                if kind != LAMP: self.known.add(q)
            return q

        used, signals = set(), set()
        for p, yaw in sorted(arms.items()):
            feed, use = lamps[p]
            if feed != "OHF" and use not in ("JU-H", "JUHT"): continue
            q = support(p, LAMP if use in ("SU", "JU-T") else POLELAMP, yaw)
            if q:
                used.add(p)
                if use == "JU-T": signals.add(q)
        # Keep the other streetlights in their original places.
        self.keep = {p for p in self.street.lamps if lit.nearest(p, 7) not in used and p not in self.kinds}
        for p in self.keep: self.street.posts.add(p)
        for p, k, yaw in hydro:
            if k not in (1, 4, 6): continue
            q = support(p)
            if q and k == 1: self.stops.add(q)

        paths = []
        for path in overhead:
            if LineString(path).length < 5: continue
            row = []
            for p in LineString(path).simplify(3).coords:
                near = at.nearest(p, 9)
                if near: q = foot[near]
                elif self.survey_posts.nearest(p, 4) or not lit.nearest(p, 5): q = support(p)
                else: q = None
                if row and q and 5 < math.dist(row, q) <= 165: paths.append((row, q))
                row = q
        # Many unlabelled poles are lights on a lot. Only admit bare supports
        # on clear ground, away from streetlights and buried neighbourhoods.
        for p in bare:
            if math.hypot(*p) < 750 or lit.nearest(p, 3) or at.nearest(p, 5): continue
            if close(self.underground, Point(p), 12) and not close(self.aerial, Point(p), 5): continue
            if self.street.posts.nearest(p, 11) or close(self.aerial, Point(p), 6): continue
            self.post(p, limit=1.25)
        print(len(self.known), "surveyed supports,", len(self.kinds), "candidates,", len(paths), "feed segments", flush=True)
        self.crossroads(signals, paths)
        for a, b in sorted(paths, key=lambda s: (math.dist(*s), s)): self.join(a, b, "feed")

    def crossroads(self, signals, paths):
        # Some lighting feeds end at traffic lights on both sides of a
        # junction while the upper wires pass straight through.
        feeds = defaultdict(set)
        for p, q in paths:
            feeds[p].add(q); feeds[q].add(p)
        for p in sorted(signals):
            if self.kinds[p] != LAMP or math.hypot(*p) < 750: continue
            for a in sorted(feeds[p] & self.known):
                if math.dist(a, p) < 12: continue
                for q in sorted(self.street.posts.near(p, 60), key=lambda q: math.dist(p, q)):
                    if q == p or math.dist(p, q) < 10 or angle(p, a, q) > -.97: continue
                    if q not in signals and q not in self.known: continue
                    if not self.street.beside(p, q) or not self.free(p, q): continue
                    if not any(angle(q, p, b) < -.97 for b in feeds[q] & self.known if b != p): continue
                    for t in (p, q):
                        if t in signals:
                            self.kinds[t] = POLELAMP
                            self.known.add(t)
                    paths.append((p, q))
                    break
                if p in self.known: break

    def rows(self):
        # Look for a third pole on the same alignment. A lone pair could
        # as easily be the floodlights of a sports field.
        pairs, by = [], defaultdict(list)
        for a in sorted(self.kinds):
            if self.kinds[a] == LAMP: continue
            for b in self.street.posts.near(a, 64):
                if b <= a or self.kinds.get(b, LAMP) == LAMP: continue
                d = math.dist(a, b)
                if d < (11 if a in self.known and b in self.known else 18): continue
                by[a].append(b); by[b].append(a)
                if self.room(a, b) and self.room(b, a): pairs.append((d, a, b))
        def straight(p, q):
            return max((-angle(p, q, r) for r in by[p] if r != q), default=0)
        choices = []
        for d, a, b in pairs:
            cos = max(straight(a, b), straight(b, a))
            surveyed = a in self.known and b in self.known
            if cos < (.85 if surveyed else .95): continue
            if not surveyed and cos < .989 and not self.street.beside(a, b): continue
            if self.buried(a, b): continue
            choices.append((d + (1 - cos) * 200 - 15 * surveyed, a, b))
        for _, a, b in sorted(choices):
            if self.room(a, b, -.73) and self.room(b, a, -.73): self.join(a, b, "row")

    def prune(self):
        for row in components(self.adj):
            if not self.known.isdisjoint(row): continue
            # Discard short, ragged groups of unclassified posts on lots.
            if len(row) >= 5:
                bends = [angle(p, *self.adj[p]) for p in row if len(self.adj[p]) == 2]
                if len(row) >= 9 or sum(c > -.94 for c in bends) <= 1: continue
            for p in row:
                self.adj.pop(p); self.power.pop(p, None)
        self.street.posts = Posts()
        for p in list(self.kinds):
            if p in self.adj or p in self.known or self.kinds[p] != POLE: self.street.posts.add(p)
            else: del self.kinds[p]
        for p in self.keep: self.street.posts.add(p)

    def mapped(self, name):
        """Use mapped rural feeders before putting poles on country roads."""
        path = f"{ROOT}/tools/cities/{name}.power.json"
        if not os.path.exists(path): return
        with open(path) as f: data = json.load(f)
        self.traces(data.get("distribution", []))
        cuts = [LineString(l) for l in data.get("buried", {}).values()]
        # Leave room to connect the two risers to their overhead runs.
        self.cuts = STRtree([LineString([l.interpolate(12), l.interpolate(-12)]) for l in cuts if l.length > 24])
        for l in cuts:
            for p in (l.coords[0], l.coords[-1]):
                q = self.street.posts.nearest(p, 7) or self.post(p)
                if q in self.kinds:
                    self.known.add(q)
                    self.stops.add(q)
        for row in data.get("minor", {}).values():
            previous = None
            for p in row:
                q = self.street.posts.nearest(p, 9)
                if q not in self.kinds or self.kinds[q] == LAMP: q = self.post(p, limit=8)
                if q is None: continue
                self.known.add(q)
                if previous and previous != q and math.dist(previous, q) < 160:
                    self.join(previous, q, "mapped")
                previous = q

    def countryside(self):
        c = self.street.c
        for x, z, yaw in country(c, self.kinds, [], 60):
            q = self.post((x, z), POLE, 3, yaw)
            if q: self.rural.add(q)
        for a in sorted(self.rural):
            for b in sorted(self.street.posts.near(a, 63), key=lambda q: math.dist(a, q)):
                if b <= a or b not in self.rural or math.dist(a, b) < 19: continue
                if self.room(a, b, -.75) and self.room(b, a, -.75) and self.street.beside(a, b) and not self.buried(a, b):
                    self.join(a, b, "country")

    def connect(self):
        # Different lighting circuits often meet on the same distribution line.
        choices = []
        for a in sorted(self.kinds):
            if self.kinds[a] == LAMP or len(self.power[a]) > 1: continue
            for b in self.street.posts.near(a, 180):
                if a == b or self.kinds.get(b, LAMP) == LAMP or b in self.adj[a]: continue
                d = math.dist(a, b)
                if d < 6 or not self.room(a, b) or not self.room(b, a): continue
                f = max((-angle(a, b, q) for q in self.power[a]), default=0)
                g = max((-angle(b, a, q) for q in self.power[b]), default=0)
                if f < g: f, g = g, f
                if g > .91 and f > .94 and (d <= 132 or g > .978 and self.street.beside(a, b)):
                    why = "facing"
                elif f > .94 and d < 78 and (g > -.6 or d < 50):
                    why = "branch"
                elif d < 48 and self.street.beside(a, b) and (not self.power[a] or f > .67):
                    why = "bend"
                else: continue
                if self.buried(a, b) and not (g > .96 and d < 65): continue
                if min(math.hypot(*a), math.hypot(*b)) < 750 and d > 45 and not close(self.aerial, Point(middle(a, b)), 6): continue
                choices.append((d - 40 * f - 32 * g, a, b, why))
        for _, a, b, why in sorted(choices):
            if len(self.power[a]) >= 2 or len(self.power[b]) >= 4: continue
            if self.room(a, b) and self.room(b, a): self.join(a, b, why)

    def split(self, a, b, p):
        if b not in self.adj[a] or p in (a, b): return False
        if any(math.dist(p, q) < 4 or not self.free(p, q) for q in (a, b)): return False
        self.remove(a, b)
        self.link(a, p, "split")
        self.link(b, p, "split")
        return True

    def corners(self):
        # Project an open end to the cross street. Meet on a pole, never
        # on the wire between two poles.
        spans = sorted((a, b) for a in self.power for b in self.power[a] if a < b)
        tree = STRtree([LineString(edge) for edge in spans])
        choices = []
        for a in sorted(self.power):
            if len(self.power[a]) != 1 or a in self.stops or math.hypot(*a) < 750: continue
            b, = self.power[a]
            k = 56 / math.dist(a, b)
            ray = LineString([a, (a[0] + k * (a[0] - b[0]), a[1] + k * (a[1] - b[1]))])
            for i in tree.query(ray, predicate="intersects"):
                u, v = spans[i]
                if a in (u, v) or b in (u, v): continue
                hit = ray.intersection(tree.geometries[i])
                if hit.geom_type != "Point": continue
                p = hit.x, hit.y
                d = math.dist(p, a)
                if d < 8 or min(math.dist(p, q) for q in (u, v)) < 8 or abs(angle(p, a, u)) > .55: continue
                if not self.street.beside(a, p) or not self.street.beside(u, v) or self.buried(a, p): continue
                choices.append((d, a, u, v, p))
        for _, a, u, v, p in sorted(choices):
            if len(self.power[a]) != 1 or v not in self.adj[u]: continue
            q = self.street.site(p, 3)
            if not q or not self.free(a, q): continue
            self.kinds[q] = POLE
            if self.split(u, v, q):
                self.street.posts.add(q)
                self.link(a, q, "tee")
            else: del self.kinds[q]

    def junctions(self):
        # Share a support on the verge. Keep crossings over asphalt independent.
        spans = sorted((a, b) for a in self.adj for b in self.adj[a] if a < b)
        tree = STRtree([LineString(edge) for edge in spans])
        for i, j in sorted(zip(*tree.query(tree.geometries, predicate="crosses"))):
            if i >= j: continue
            a, b = spans[i]
            u, v = spans[j]
            if b not in self.adj[a] or v not in self.adj[u]: continue
            if any(self.kinds[p] == LAMP for p in (a, b, u, v)): continue
            hit = tree.geometries[i].intersection(tree.geometries[j])
            p = hit.x, hit.y
            x = min((a, b), key=lambda q: math.dist(p, q))
            y = min((u, v), key=lambda q: math.dist(p, q))
            if math.dist(p, x) < 6 and angle(x, u, v) < -.55 and self.split(u, v, x): continue
            if math.dist(p, y) < 6 and angle(y, a, b) < -.55 and self.split(a, b, y): continue
            if min(math.dist(p, q) for q in (x, y)) < 8 or abs(angle(p, a, u)) > .65: continue
            q = self.street.site(p, 2)
            if not q or any(not self.free(q, t) for t in (a, b, u, v)): continue
            self.kinds[q] = POLE
            self.street.posts.add(q)
            self.split(a, b, q)
            self.split(u, v, q)

        # Include posts added after the spans were built, even across tiles.
        for _ in range(3):
            sites = sorted(p for p in self.adj if self.adj[p] and self.kinds[p] != LAMP)
            tree = STRtree([Point(p) for p in sites])
            spans = sorted((a, b) for a in self.adj for b in self.adj[a] if a < b)
            lines = [LineString(edge) for edge in spans]
            changed = False
            for i, j in zip(*tree.query(lines, predicate="dwithin", distance=1.85)):
                a, b = spans[i]
                if self.split(a, b, sites[j]): changed = True
            if not changed: break

    def ties(self, reach=78):
        # Revisit breaks after junctions have split the cross street.
        for p in sorted(self.power):
            if len(self.power[p]) != 1 or p in self.stops: continue
            prev, = self.power[p]
            for q in sorted(self.street.posts.near(p, reach), key=lambda q: math.dist(p, q)):
                if not self.power.get(q) or q in (p, prev) or q in self.stops: continue
                d = math.dist(p, q)
                if d < 6 or angle(p, prev, q) > -.96 or not self.room(q, p): continue
                facing = any(angle(q, p, r) < -.96 for r in self.power[q])
                if not facing and d > 48: continue
                if self.buried(p, q) and (not facing or d > 45): continue
                if not self.street.beside(p, q) and (not facing or d > 32): continue
                # Across a wider break, require a surveyed pole inside the row.
                if d > 78:
                    if min(math.hypot(*p), math.hypot(*q)) < 750: continue
                    path = LineString([p, q])
                    if not any(path.distance(Point(r)) < 5 for r in self.survey_posts.near(middle(p, q), d / 2 - 15)): continue
                self.join(p, q, "tie")
                if len(self.power[p]) > 1: break

    def traces(self, traces):
        # Crossings visible from above that cannot be inferred from lighting.
        for trace in traces:
            row = []
            for p in trace["points"]:
                q = self.street.posts.nearest(p, 5)
                if q not in self.kinds: q = self.post(p)
                if q is None: break
                row.append(q)
            if len(row) != len(trace["points"]): continue
            for a, b in zip(row, row[1:]):
                if b in self.power[a] or a == b or not self.free(a, b, .55, trace.get("rail")): continue
                if not self.room(a, b, .85) or not self.room(b, a, .85): continue
                if math.dist(a, b) > (130 if trace.get("river") else 80): continue
                for p in (a, b):
                    if self.kinds[p] == LAMP:
                        self.kinds[p] = POLELAMP
                        for q in self.adj[p]:
                            if self.kinds[q] != LAMP:
                                self.power[p].add(q)
                                self.power[q].add(p)
                    self.known.add(p)
                if not self.free(a, b, rail=trace.get("rail")): self.narrow.update((a, b))
                self.link(a, b, "trace")

    def border(self, row, margin=65):
        c = self.street.c
        return any(min(x - c.x0, z - c.z0, c.x0 + c.nx * 256 - x, c.z0 + c.nz * 256 - z) < margin for x, z in row)

    def short(self, most=5, reach=130):
        """No row of a few poles by itself: tie it to the next line along the street, else take it down."""
        def small(): return [r for r in components(self.adj) if len(r) <= most and not self.border(r)]
        before = len(small())
        for _ in range(3):
            joined = False
            for row in small():
                if any(q not in row for p in row for q in self.adj[p]): continue  # tied by the one before
                choices = []
                for p in row:
                    if self.kinds[p] == LAMP: continue
                    for q in self.street.posts.near(p, reach):
                        if q in row or not self.power.get(q) or self.kinds.get(q, LAMP) == LAMP: continue
                        d = math.dist(p, q)
                        if d < 6 or not self.street.beside(p, q) and d > 48: continue
                        if not self.room(p, q) or not self.room(q, p) or self.buried(p, q): continue
                        choices.append((d - 25 * (len(self.power[p]) == 1), p, q))
                for _, p, q in sorted(choices):
                    self.join(p, q, "short")
                    if self.adj[p] - set(row): joined = True; break
            if not joined: break
        rest = small()
        for row in rest:
            for p in row:
                self.adj.pop(p); self.power.pop(p, None)
        print(before, "short rows,", len(rest), "taken down")

    def finish(self):
        for row in components(self.adj):
            if len(row) >= 3 and not self.known.isdisjoint(row): continue
            # Short detached rows along paths and parking aisles are usually lights.
            if len(row) >= 5:
                on_road = sum(self.street.beside(p, q) for p in row for q in self.adj[p] if p < q)
                if on_road * 3 >= len(row) or len(row) >= 13: continue
            for p in row:
                self.adj.pop(p); self.power.pop(p, None)
        # A rejected candidate in the middle can have blocked an entire span.
        self.street.posts = Posts()
        for p in sorted(self.kinds):
            if self.adj.get(p) or self.kinds[p] != POLE: self.street.posts.add(p)
        for p in self.keep: self.street.posts.add(p)
        self.ties(130)
        self.short()
        for p, k in list(self.kinds.items()):
            if not self.adj.get(p):
                if k == POLE: del self.kinds[p]
                else: self.kinds[p] = LAMP
            elif k != LAMP:
                neighbours = sorted(self.power[p] or self.adj[p])
                a, b = min(((a, b) for a in neighbours for b in neighbours if a < b),
                           key=lambda t: angle(p, *t), default=(neighbours[0], p))
                yaw = math.atan2(b[1] - a[1], b[0] - a[0]) + math.pi / 2
                if k == POLELAMP:
                    # Keep the light facing the street as the arm follows the row.
                    turn = math.cos(yaw - self.yaw[p])
                    if abs(turn) < .7: continue
                    if turn < 0: yaw += math.pi
                self.yaw[p] = yaw
        print("Span sources before pruning", dict(self.count))
        return {(a, b) for a in self.adj for b in self.adj[a] if a < b}
