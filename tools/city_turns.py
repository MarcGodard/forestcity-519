#!/usr/bin/env python3
"""Turns that are not allowed, out of OpenStreetMap's relations. city_bake.py does it near its end; by itself this writes them into the pack that is there:

  python3 tools/city_turns.py london-on [other.city]

One line in the text part: noturn=a:b a:b ..., a and b are halves of roads, number * 2 + 1 if against its points. Older games do not read it. Left out: what only
counts at certain hours, and U turns, which nobody in the game makes where he has a choice.
"""
import json, math, os, sys
from collections import Counter, defaultdict
from city_signs import ROOT, Pack

NEAR = 14  # metres a junction may have been moved by the bake
LIKE = 40  # degrees


def heading(p, q): return math.degrees(math.atan2(q[1] - p[1], q[0] - p[0]))
def off(a, b): return abs((a - b + 180) % 360 - 180)


def along(l, d=12):
    """Heading of a line at its start, over the first metres."""
    s = 0
    for a, b in zip(l, l[1:]):
        s += math.dist(a, b)
        if s >= d: break
    return heading(l[0], b)


def read(name, xy):
    """(x, z), headings in, headings out, only: each restriction that holds all day. A way that goes on past the junction could be meant either way: it has two."""
    d = f"{ROOT}/citydata/{name}"; ways = {}; lost = Counter()
    for f in os.listdir(d):
        if f[:1].isdigit() and f.endswith(".json"):
            with open(f"{d}/{f}") as h: ways.update((q["id"], q) for q in json.load(h) if q["type"] == "way" and "highway" in q.get("tags", {}))
    with open(d + "/turn/turn.json") as f: rel = json.load(f)
    o = []
    for r in rel:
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
        o.append((at, [a + 180 for a in arms["from"]], arms["to"], k.startswith("only_")))
    return o, lost


def match(rules, nodes, roads):
    """Pairs of halves of roads."""
    into, out = defaultdict(list), defaultdict(list)
    for i, r in enumerate(roads):
        n0, n1 = r["ends"]; a, b = along(r["p"]), along(r["p"][::-1])
        if r["f"] & 7: out[n0].append((i * 2, a)); into[n1].append((i * 2, b + 180))
        if r["b"] & 7: out[n1].append((i * 2 + 1, b)); into[n0].append((i * 2 + 1, a + 180))
    cell = defaultdict(list); bad = set(); lost = Counter()
    for i, (x, z) in enumerate(nodes): cell[int(x // 32), int(z // 32)].append(i)
    for (x, z), fr, to, only in rules:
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
        bad.update((h, q) for q in no)
    for h in {h for h, _ in bad}:  # nobody is left without a way on
        n = roads[h >> 1]["ends"][0 if h & 1 else 1]; ways = [q for q, _ in out[n] if q >> 1 != h >> 1]
        if all((h, q) in bad for q in ways): bad -= {(h, q) for q in ways}; lost["no way on"] += 1
    return sorted(bad), lost


def put(name, path=None):
    if not os.path.exists(f"{ROOT}/citydata/{name}/turn/turn.json"): return print("no turns that are not allowed: tools/city_fetch.py gets them")
    c = Pack(name); path = path or f"{ROOT}/cities/{name}.city"; rules, a = read(name, c.xy); bad, b = match(rules, c.nodes, c.roads)
    c.retell("noturn", [("noturn", " ".join(f"{h}:{g}" for h, g in bad))]); c.save({}, path)
    print(path, len(bad), "turns not allowed, of", len(rules), "rules; left out:", dict(a + b))


if __name__ == "__main__": put(*sys.argv[1:])
