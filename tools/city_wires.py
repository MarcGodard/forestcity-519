#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.1", "numpy"]
# ///
"""Rewire a city pack after the streets, buildings and crossings are in place.

  uv run tools/city_wires.py london-on [other.city]

Where a lighting survey exists, replace the network citywide, including after
a partial bake. Else extend the original pole rows and fill in country roads.
"""
import math, struct, sys
from collections import Counter, defaultdict

from city_signs import ROOT, Pack, fixed, laced, shapes, steps

POLE, POLELAMP = 3, 4
CELL = 64


def string(poles, wires, roads, walls):
    """poles: (x, z) that can carry a wire. wires: (x, z, x, z) already there. walls: segments of buildings. Gives more wires, each along its street and straight on from the last."""
    def grid(items, box):
        g = defaultdict(list)
        for q in items:
            a, b, c, d = box(q)
            for i in range(int(a // CELL), int(c // CELL) + 1):
                for j in range(int(b // CELL), int(d // CELL) + 1): g[i, j].append(q)
        return g
    seg = lambda s: (min(s[0], s[2]), min(s[1], s[3]), max(s[0], s[2]), max(s[1], s[3]))
    P = sorted(set(poles)); pg = grid(range(len(P)), lambda i: (*P[i], *P[i])); wg = grid(walls, seg)
    rg = grid([(*a, *b, r["hw"]) for r in roads if r["rank"] >= 2 and not r.get("tunnel") for a, b in zip(r["p"], r["p"][1:])], lambda s: (lambda q: (q[0] - 14, q[1] - 14, q[2] + 14, q[3] + 14))(seg(s)))
    def pole(x, z):
        c = (i for a in (-1, 0, 1) for b in (-1, 0, 1) for i in pg.get((int(x // CELL) + a, int(z // CELL) + b), ()))
        i = min(c, key=lambda i: math.dist(P[i], (x, z)), default=None); return i if i is not None and math.dist(P[i], (x, z)) < 1 else None
    at = defaultdict(list)
    for a, b, c, d in wires:
        i, j = pole(a, b), pole(c, d)
        if i is not None and j is not None: at[i].append(j); at[j].append(i)
    def street(x, z, ux, uz):  # beside a road, and along it
        best = None
        for ax, az, bx, bz, hw in rg.get((int(x // CELL), int(z // CELL)), ()):
            l = math.hypot(bx - ax, bz - az)
            if l < .1: continue
            vx, vz = (bx - ax) / l, (bz - az) / l; t = max(0, min(l, (x - ax) * vx + (z - az) * vz)); d = math.hypot(x - ax - vx * t, z - az - vz * t) - hw
            if best is None or d < best[0]: best = (d, abs(ux * vx + uz * vz))
        return best is not None and best[0] < 13 and best[1] > .93
    def crosses(a, b):
        side = lambda p, q, r: (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])
        for i in range(int(min(a[0], b[0]) // CELL), int(max(a[0], b[0]) // CELL) + 1):
            for j in range(int(min(a[1], b[1]) // CELL), int(max(a[1], b[1]) // CELL) + 1):
                for w in wg.get((i, j), ()):
                    c, d = w[:2], w[2:]
                    if side(a, b, c) * side(a, b, d) < 0 and side(c, d, a) * side(c, d, b) < 0: return True
        return False
    pair = []
    for i, p in enumerate(P):
        for a in (-1, 0, 1):
            for b in (-1, 0, 1):
                for j in pg.get((int(p[0] // CELL) + a, int(p[1] // CELL) + b), ()):
                    if j > i and 14 < (d := math.dist(p, P[j])) < 62: pair.append((d, i, j))
    more = []
    for d, i, j in sorted(pair):
        if len(at[i]) > 1 or len(at[j]) > 1 or j in at[i]: continue
        a, b = P[i], P[j]; ux, uz = (b[0] - a[0]) / d, (b[1] - a[1]) / d
        def bends(c, u, v): return any((P[n][0] - c[0]) * u + (P[n][1] - c[1]) * v > -.75 * math.dist(P[n], c) for n in at[n0])
        n0 = i
        if bends(a, ux, uz): continue
        n0 = j
        if bends(b, -ux, -uz) or not street((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, ux, uz) or crosses(a, b): continue
        at[i].append(j); at[j].append(i); more.append((i, j))
    # a single span between two lamps is no line
    seen = {}
    for i in at:
        if i in seen or not at[i]: continue
        run = [i]; seen[i] = run
        for k in run:
            for n in at[k]:
                if n not in seen: seen[n] = run; run.append(n)
    return [(*P[i], *P[j]) for i, j in more if len(seen[i]) > 2]


def footprints(u, ox, oz, headers=None):  # of the houses of an unpacked tile
    q = shapes(u); c = struct.unpack_from("<H", u, q)[0]; q += 2
    for _ in range(c):
        if headers is not None: headers.append(struct.unpack_from("<BBHHhH", u, q))
        k = u[q + 19]; v = struct.unpack_from(f"<{2 * k}h", u, q + 20); q += 20 + 4 * k; P = [(ox + a / 64, oz + b / 64) for a, b in zip(v[::2], v[1::2])]
        if k >= 3: yield P
        k = u[q]; q += 1
        for _ in range(k): q += 1 + u[q]


def walls(u, ox, oz):
    for p in footprints(u, ox, oz):
        yield from ((*a, *b) for a, b in zip(p, p[1:] + p[:1]))


def crossings(c):
    # Include both landings, as in Town::onCrossing.
    at, n = c.text
    for line in c.head[at:at + n].splitlines():
        if not line.startswith(b"ramp="): continue
        x, z, a, b = map(float, line.split()[1:5])
        d = math.hypot(a - x, b - z)
        if d < 2: continue
        u, v = 2 * (a - x) / d, 2 * (b - z) / d
        yield (x - u, z - v), (a + u, b + v)


HARD = {0, 1, 3, 4, 10, 11, 13, 14, 16}  # TownClass: roads, pavements, paths, lots and drives, water, decks, gravel


def ground(u, ox, oz, classes=HARD):  # triangles of what no pole stands in
    q = 1; o = []
    for _ in range(u[0]):
        k, nv, ni = struct.unpack_from("<BII", u, q); q += 9; low = k & 128; k &= 127
        if k in classes:
            x, z = (((steps(u, q + 2 * nv * n, nv, 2) + 32768) % 65536 - 32768) / 64 for n in (0, 1)); i = laced(u, q + (6 if low else 4) * nv, ni, 2 if nv < 65536 else 4); P = [(ox + a, oz + b) for a, b in zip(x.tolist(), z.tolist())]
            o += [(P[a], P[b], P[c]) for a, b, c in zip(i[::3], i[1::3], i[2::3])]
        q += 4 * nv + (2 * nv if low else 0) + (nv if k == 15 else 0) + ni * (2 if nv < 65536 else 4)
    return o


def country(c, poles, walls, spacing=110):
    """A row of poles along one side of each country road without any."""
    g = defaultdict(list); out = []
    for p in poles: g[int(p[0] // 256), int(p[1] // 256)].append(p)
    near = lambda x, z, R: any(math.dist(p, (x, z)) < R for i in range(int((x - R) // 256), int((x + R) // 256) + 1) for j in range(int((z - R) // 256), int((z + R) // 256) + 1) for p in g.get((i, j), ()))
    segs = defaultdict(list); wg = defaultdict(list); lots = {}
    for r in c.roads:
        for a, b in zip(r["p"], r["p"][1:]):
            for i in range(int((min(a[0], b[0]) - 20) // CELL), int((max(a[0], b[0]) + 20) // CELL) + 1):
                for j in range(int((min(a[1], b[1]) - 20) // CELL), int((max(a[1], b[1]) + 20) // CELL) + 1): segs[i, j].append((*a, *b, r["hw"]))
    tg = defaultdict(list)  # railway tracks
    for l in c.rails:
        for a, b in zip(l, l[1:]):
            for i in range(int((min(a[0], b[0]) - 8) // CELL), int((max(a[0], b[0]) + 8) // CELL) + 1):
                for j in range(int((min(a[1], b[1]) - 8) // CELL), int((max(a[1], b[1]) + 8) // CELL) + 1): tg[i, j].append((*a, *b))
    for w in walls: wg[int(w[0] // CELL), int(w[1] // CELL)].append(w)
    def off(x, z, s):
        ax, az, bx, bz = s[:4]; l = (bx - ax) ** 2 + (bz - az) ** 2 or 1; t = max(0, min(1, ((x - ax) * (bx - ax) + (z - az) * (bz - az)) / l)); return math.hypot(x - ax - (bx - ax) * t, z - az - (bz - az) * t)
    def hard(x, z):
        k = c.where(x, z)
        if k not in lots: u = c.tile(*k); lots[k] = ground(u, c.x0 + k[0] * 256, c.z0 + k[1] * 256) if u else []
        for a, b, d in lots[k]:
            if min(a[0], b[0], d[0]) - 1.5 > x or max(a[0], b[0], d[0]) + 1.5 < x or min(a[1], b[1], d[1]) - 1.5 > z or max(a[1], b[1], d[1]) + 1.5 < z: continue
            if any(off(x, z, (*p, *q)) < 1 for p, q in ((a, b), (b, d), (d, a))): return True
            s = [(q[0] - p[0]) * (z - p[1]) - (q[1] - p[1]) * (x - p[0]) for p, q in ((a, b), (b, d), (d, a))]
            if min(s) >= 0 or max(s) <= 0: return True
        return False
    W, H = c.nx * 256, c.nz * 256
    for r in c.roads:
        if r["town"] or r["tunnel"] or r["bridge"] or not 2 <= r["rank"] <= 4 or not (r["f"] and r["b"]): continue
        L = sum(math.dist(a, b) for a, b in zip(r["p"], r["p"][1:]))
        if L < 60: continue
        a, b = r["p"][0], r["p"][-1]; e = (abs(b[0] - a[0]) > abs(b[1] - a[1])); s = 1 if ((b[0] - a[0]) if e else (b[1] - a[1])) > 0 else -1  # one side along the whole road, whichever way its pieces were drawn
        if r["name"] & 1: s = -s
        n = max(1, round(L / 48)); at = 0; todo = [(k + .5) * L / n for k in range(n)]
        for p, q in zip(r["p"], r["p"][1:]):
            l = math.dist(p, q)
            while todo and todo[0] <= at + l:
                t = todo.pop(0) - at; ux, uz = (q[0] - p[0]) / l, (q[1] - p[1]) / l
                for d in (0, 5, -5, 9, -9):
                    x, z = p[0] + ux * (t + d) - uz * s * (r["hw"] + 4.6), p[1] + uz * (t + d) + ux * s * (r["hw"] + 4.6)
                    if not (4 < x - c.x0 < W - 4 and 4 < z - c.z0 < H - 4) or near(x, z, spacing): break  # the city knows of poles here
                    k = (int(x // CELL), int(z // CELL))
                    if any(off(x, z, g_) < g_[4] + 2 for g_ in segs.get(k, ())) or any(off(x, z, w) < 3 for i in (-1, 0, 1) for j in (-1, 0, 1) for w in wg.get((k[0] + i, k[1] + j), ())) or hard(x, z) or any(off(x, z, t) < 7 for t in tg.get(k, ())): continue
                    out.append((x, z, math.atan2(uz, ux) + math.pi / 2)); break
            at += l
    return out


def put(name, path=None, only=None):
    import city_feeds
    if city_feeds.required(name): return city_feeds.put(name, path)
    # Without a survey, only extend the rows in freshly baked tiles.
    c = Pack(name, path); path = path or f"{ROOT}/cities/{name}.city"
    poles, wires, W = [], [], []
    for i, j, u in c.tiles():
        ox, oz = c.x0 + i * 256, c.z0 + j * 256; s, e = fixed(u)
        for k in range(struct.unpack_from("<H", u, s)[0]):
            t, a, b, _ = struct.unpack_from("<BhhB", u, s + 2 + 6 * k)
            if t in (POLE, POLELAMP): poles.append((ox + a / 64, oz + b / 64))
        for k in range(struct.unpack_from("<H", u, e)[0]):
            a, b, d, f = struct.unpack_from("<hhhh", u, e + 2 + 8 * k); wires.append((ox + a / 64, oz + b / 64, ox + d / 64, oz + f / 64))
        W += walls(u, ox, oz)
    if not poles: return  # a city without such a list
    new = {}; by = defaultdict(list); row = []
    for q in country(c, poles, W):  # rounded as the pack has them, so that the wires find them again
        k = c.where(*q[:2]); a, b = c.q16(*k, *q[:2]); by[k].append((a, b, q[2])); row.append((c.x0 + k[0] * 256 + a / 64, c.z0 + k[1] * 256 + b / 64))
    for (i, j), l in by.items():
        if only and (i, j) not in only: continue
        u = c.tile(i, j)
        if not u: continue
        s, e = fixed(u); n = struct.unpack_from("<H", u, s)[0]
        new[i, j] = u[:s] + struct.pack("<H", n + len(l)) + u[s + 2:e] + b"".join(struct.pack("<BhhB", POLE, a, b, int(w / math.tau * 256) % 256) for a, b, w in l) + u[e:]
    more = string(poles + row, wires, c.roads, W); by = defaultdict(list)
    for w in more: by[c.where((w[0] + w[2]) / 2, (w[1] + w[3]) / 2)].append(w)
    for (i, j), l in by.items():
        if only and (i, j) not in only: continue
        u = new.get((i, j)) or c.tile(i, j)
        if not u: continue
        _, e = fixed(u); n = struct.unpack_from("<H", u, e)[0]
        new[i, j] = u[:e] + struct.pack("<H", n + len(l)) + u[e + 2:e + 2 + 8 * n] + b"".join(struct.pack("<hhhh", *c.q16(i, j, *w[:2]), *c.q16(i, j, *w[2:])) for w in l) + u[e + 2 + 8 * n:]
    c.save(new, path); print(path, len(poles), "poles,", len(row), "more in the country,", len(wires), "wires and", len(more), "more")


if __name__ == "__main__": put(*sys.argv[1:])
