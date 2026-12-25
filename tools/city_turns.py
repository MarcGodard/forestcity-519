#!/usr/bin/env python3
"""Turns that are not allowed, out of OpenStreetMap's relations. city_bake.py does it near its end; by itself this writes them into the pack that is there:

  python3 tools/city_turns.py london-on [other.city]

One line in the text part: noturn=a:b a:b ..., a and b are halves of roads, number * 2 + 1 if against its points. Older games do not read it. Left out: what only
counts at certain hours, and U turns, which nobody in the game makes where he has a choice. And where the ban only sends people round the corner on a lane of its own
(most right turns at big lights) while the pack has no such lane: there the turn at the light stands for it.
"""
import heapq, json, math, os, sys
from collections import Counter, defaultdict
from city_signs import ROOT, Pack

NEAR = 14  # metres a junction may have been moved by the bake
LIKE = 40  # degrees
BACK, ON = 250, 160  # metres before and after a junction in which such a lane leaves and comes in
CARS = {a + b for a in ("motorway", "trunk", "primary", "secondary", "tertiary") for b in ("", "_link")} | {"unclassified", "residential", "living_street"}


def heading(p, q): return math.degrees(math.atan2(q[1] - p[1], q[0] - p[0]))
def off(a, b): return abs((a - b + 180) % 360 - 180)


def along(l, d=12):
    """Heading of a line at its start, over the first metres."""
    s = 0
    for a, b in zip(l, l[1:]):
        s += math.dist(a, b)
        if s >= d: break
    return heading(l[0], b)


class Net:
    """Where cars may go in OpenStreetMap itself."""
    def __init__(self, ways, xy):
        self.on, self.by, self.at, self.lane = defaultdict(list), defaultdict(list), {}, defaultdict(list)  # lane: only what serves to turn, a link or without a name
        for w in ways.values():
            t = w["tags"]
            if t["highway"] not in CARS: continue
            p = [xy(g["lat"], g["lon"]) for g in w["geometry"]]; one = t.get("oneway"); self.at.update(zip(w["nodes"], p))
            if not one and (t.get("junction") == "roundabout" or t["highway"].startswith("motorway")): one = "yes"
            own = t["highway"].endswith("_link") or "name" not in t
            for a, b, p0, p1 in zip(w["nodes"], w["nodes"][1:], p, p[1:]):
                d = math.dist(p0, p1)
                if one != "-1": self.on[a].append((b, d)); self.by[b].append((a, d)); own and self.lane[a].append((b, d))
                if one not in ("yes", "-1", "1", "true"): self.on[b].append((a, d)); self.by[a].append((b, d)); own and self.lane[b].append((a, d))
    def straight(self, via, way, to, far):
        """Nodes from via on, first along heading way, then as straight as it goes: [(node, metres)]."""
        o = [(via, 0)]; n = via; s = 0
        while s < far:
            l = [(off(heading(self.at[n], self.at[q]), way), q, d) for q, d in to[n] if self.at[q] != self.at[n]]
            if not l or min(l)[0] > (LIKE if n == via else 50): break
            _, q, d = min(l); s += d
            if any(q == k for k, _ in o): break
            way = heading(self.at[n], self.at[q]); n = q; o.append((n, s))
        return o[1:]
    def round(self, via, a, b):
        """Is there a lane round this junction for who comes with heading a and leaves with heading b, hardly longer than the way over it?"""
        up, down = self.straight(via, a + 180, self.by, BACK), dict(self.straight(via, b, self.on, ON))
        if not up or not down: return False
        back = up[-1][1]; q = [(back - s, n) for n, s in up]; best = {n: s for s, n in q}; heapq.heapify(q)
        while q:
            x, n = heapq.heappop(q)
            if n in down and x < back + down[n] + 60: return True
            if x > best[n] or x > back + ON + 60: continue
            for k, d in self.lane[n]:
                if k != via and x + d < best.get(k, 1e9): best[k] = x + d; heapq.heappush(q, (x + d, k))
        return False


def read(name, xy):
    """(x, z), headings in, headings out, only: each restriction that holds all day. A way that goes on past the junction could be meant either way: it has two."""
    d = f"{ROOT}/citydata/{name}"; ways = {}; lost = Counter()
    for f in os.listdir(d):
        if f.endswith(".json"):
            with open(f"{d}/{f}") as h: ways.update((q["id"], q) for q in json.load(h) if q["type"] == "way" and "highway" in q.get("tags", {}))
    rel = []
    for f in sorted(os.listdir(d + "/turn")):
        with open(f"{d}/turn/{f}") as h: rel += json.load(h)
    with open(f"{ROOT}/tools/cities/{name}.json") as f: known = {q["id"] for q in json.load(f).get("turns_allowed", [])}
    o = []
    for r in rel:
        if r["id"] in known: lost["allowed by hand"] += 1; continue
        k = r["tags"].get("restriction", ""); m = defaultdict(list)
        for q in r["members"]: m[q["role"]].append(q)
        if not k or k == "no_u_turn": lost["hours or U turn"] += 1; continue
        if [q["type"] for q in m["via"]] != ["node"]: lost["over a way"] += 1; continue
        via = m["via"][0]["ref"]; arms = {}
        for e in ("from", "to"):
            arms[e] = []
            for q in m[e]:
                w = ways.get(q["ref"])
                if not w or via not in w["nodes"]: continue
                i = w["nodes"].index(via); p = [xy(g["lat"], g["lon"]) for g in w["geometry"]]; at = p[i]
                arms[e] += [along(l) for l in (p[i::-1], p[i:]) if len(l) > 1]
        if not arms["from"] or not arms["to"]: lost["its street is not here"] += 1; continue
        o.append((at, [a + 180 for a in arms["from"]], arms["to"], k.startswith("only_"), via))
    return o, lost, Net(ways, xy)


def match(rules, nodes, roads, net):
    """Pairs of halves of roads."""
    into, out = defaultdict(list), defaultdict(list)
    for i, r in enumerate(roads):
        n0, n1 = r["ends"]; a, b = along(r["p"]), along(r["p"][::-1])
        if r["f"] & 7: out[n0].append((i * 2, a)); into[n1].append((i * 2, b + 180))
        if r["b"] & 7: out[n1].append((i * 2 + 1, b)); into[n0].append((i * 2 + 1, a + 180))
    cell = defaultdict(list); bad = {}; lost = Counter()
    for i, (x, z) in enumerate(nodes): cell[int(x // 32), int(z // 32)].append(i)
    for (x, z), fr, to, only, via in rules:
        near = [i for a in (-1, 0, 1) for b in (-1, 0, 1) for i in cell[int(x // 32) + a, int(z // 32) + b] if math.dist((x, z), nodes[i]) < NEAR]
        best = None
        for n in near:
            for h, a in into[n]:
                for g, b in out[n]:
                    if g >> 1 == h >> 1: continue
                    e = min(off(a, q) for q in fr), min(off(b, q) for q in to)
                    if max(e) < LIKE:
                        q = sum(e) + math.dist((x, z), nodes[n]) * 3, n, h, g
                        if not best or q < best: best = q
        if not best: lost["no such junction"] += 1; continue
        _, n, h, g = best
        ways = [q for q, _ in out[n] if q >> 1 != h >> 1]; no = [q for q in ways if q != g] if only else [g]
        bad.update(((h, q), via) for q in no)
    head = {h: a for l in into.values() for h, a in l}, {h: a for l in out.values() for h, a in l}
    size = [sum(math.dist(a, b) for a, b in zip(r["p"], r["p"][1:])) for r in roads]; first = lambda h: roads[h >> 1]["ends"][h & 1]
    def far(s, g):  # metres from the start of s to the start of g
        q = [(0, s)]; best = {s: 0}
        while q:
            x, h = heapq.heappop(q)
            if h == g: return x
            if x > best[h] or x > BACK * 3: continue
            for k, _ in out[roads[h >> 1]["ends"][1 - (h & 1)]]:
                if k >> 1 != h >> 1 and (h, k) not in bad and x + size[h >> 1] < best.get(k, 1e9): best[k] = x + size[h >> 1]; heapq.heappush(q, (best[k], k))
        return 1e9
    gone = []
    for (h, g), via in bad.items():
        if off(head[1][g], head[0][h]) > 125 or not net.round(via, head[0][h], head[1][g]): continue  # a hairpin off the end of such a lane stays forbidden
        s, back = h, size[h >> 1]
        while back < BACK:
            l = [(off(a, head[1][s]), k) for k, a in into[first(s)] if k >> 1 != s >> 1 and (k, s) not in bad]
            if not l or min(l)[0] > 35: break
            s = min(l)[1]; back += size[s >> 1]
        if far(s, g) > back + 150: gone.append((h, g))
    for q in gone: del bad[q]
    lost["a lane round the corner that the pack has not"] = len(gone); bad = set(bad)
    for h in {h for h, _ in bad}:  # nobody is left without a way on
        n = roads[h >> 1]["ends"][0 if h & 1 else 1]; ways = [q for q, _ in out[n] if q >> 1 != h >> 1]
        if all((h, q) in bad for q in ways): bad -= {(h, q) for q in ways}; lost["no way on"] += 1
    return sorted(bad), lost


def put(name, path=None):
    if not os.path.exists(f"{ROOT}/citydata/{name}/turn/turn.json"): return print("no turns that are not allowed: tools/city_fetch.py gets them")
    c = Pack(name); path = path or f"{ROOT}/cities/{name}.city"; rules, a, net = read(name, c.xy); bad, b = match(rules, c.nodes, c.roads, net)
    c.retell("noturn", [("noturn", " ".join(f"{h}:{g}" for h, g in bad))]); c.save({}, path)
    print(path, len(bad), "turns not allowed, of", len(rules), "rules; left out:", dict(a + b))


if __name__ == "__main__": put(*sys.argv[1:])
