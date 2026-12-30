#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.1", "numpy"]
# ///
"""Finish the surveyed lines in a raw city bake. Work across tile boundaries.

  uv run tools/city_fences.py cities/london-on.city build/yards.city

Only the fence list changes. Widths in the pack, including those of gate leaves,
are measured along the line. An open gate reserves the full gap between posts.
"""
import math, struct, sys, time
from collections import Counter, defaultdict

import numpy as np
import shapely as sh

from city_signs import Pack, shapes
from city_wires import footprints, ground

WICKET, DOUBLE, OPEN = 16, 32, 64
ROAD, WALK, DRIVE = {0, 10, 16}, {1, 11}, {3, 13}
T = 256
ITEM = struct.Struct("<hhhhB")


def block(u):
    q = shapes(u)
    n = struct.unpack_from("<H", u, q)[0]; q += 2
    for _ in range(n):
        q += 20 + 4 * u[q + 19]
        k = u[q]; q += 1
        for _ in range(k): q += 1 + u[q]
    q += 2 + 8 * struct.unpack_from("<H", u, q)[0]
    return q, q + 2 + ITEM.size * struct.unpack_from("<H", u, q)[0]


def neighbourhood(c, only):
    """Recreate raw boundary lines without writing the neighbouring tiles."""
    return {(x, z) for i, j in only for x in range(i - 1, i + 2) for z in range(j - 1, j + 2)
            if 0 <= x < c.nx and 0 <= z < c.nz} - only


def populated(c):
    # Skip absent tiles in a sample bake, and only inflate what we need.
    for j in range(c.nz):
        for i in range(c.nx):
            if c.raw(i, j): yield i, j


def read(c, only=None, margin=None):
    rows, kinds, walls, uses = [], [], [], []
    for i, j in populated(c):
        if only is not None and (i, j) not in only and (i, j) not in margin: continue
        x, z = c.x0 + i * T, c.z0 + j * T
        u = c.tile(i, j)
        if only is None or (i, j) in only:
            a, b = block(u)
            data = u[a + 2:b]
        else:
            data = margin[i, j]
        for l, m, r, s, k in ITEM.iter_unpack(data):
            rows.append(((x + l / 64, z + m / 64), (x + r / 64, z + s / 64)))
            kinds.append(k)
        header = []
        for p in footprints(u, x, z, header):
            k, _, _, y, *_ = header[-1]
            if y or k & 63 == 9: continue
            walls.append(sh.Polygon(p))
            uses.append(k & 63)
    return np.asarray(rows, float).reshape(-1, 2, 2), np.asarray(kinds, int), sh.STRtree(walls), np.array(uses, int)


def length(d):
    return np.hypot(d[..., 0], d[..., 1])


def directions(rows):
    d = rows[:, 1] - rows[:, 0]
    return d / np.maximum(length(d)[:, None], .001)


def contacts(rows, walls, radius):
    """Where each end could meet a wall or the side of another row."""
    p = rows.reshape(-1, 2)
    pts = sh.points(p)
    lines = sh.STRtree(sh.linestrings(rows))
    own = np.arange(len(p)) // 2
    u = directions(rows)[own]
    u[::2] *= -1
    best = np.full(len(p), np.inf)
    hit = p.copy()
    wall = np.full(len(p), -1)
    for tree in (walls, lines):
        e, f = tree.query(pts, predicate="dwithin", distance=radius)
        if tree is lines:
            ok = own[e] != f
            e, f = e[ok], f[ok]
        if not len(e): continue
        link = sh.shortest_line(pts[e], tree.geometries[f])
        at = sh.get_coordinates(link)[1::2]
        d = length(at - p[e])
        # Do not drag a line sideways to a parallel wall or back onto itself.
        facing = np.sum((at - p[e]) * u[e], axis=1)
        ok = ((d < .18) | (facing > .78 * d)) & (d + .001 < best[e])
        order = np.lexsort((f, d, e))
        order = order[ok[order]]
        pick = order[np.unique(e[order], return_index=True)[1]]
        ids = e[pick]
        hit[ids] = at[pick]
        best[ids] = d[pick]
        wall[ids] = f[pick] if tree is walls else -1
    return best, hit, wall


def join(rows, walls):
    dist, hit, _ = contacts(rows, walls, .78)
    # Both tips may point at each other. Move both to the same point.
    p = rows.reshape(-1, 2)
    key = {tuple(q): i for i, q in enumerate(p) if dist[i] > .02}
    for i in np.flatnonzero((dist > .02) & np.isfinite(dist)):
        j = key.get(tuple(hit[i]))
        if j is not None and i < j and np.array_equal(hit[j], p[i]):
            hit[i] = hit[j] = (p[i] + p[j]) * .5
    print("Near misses joined", np.count_nonzero((dist > .02) & np.isfinite(dist)), flush=True)
    return np.rint(hit.reshape(rows.shape) * 64) / 64


def finishes(c, rows, kinds, houses, uses):
    # Pick by the nearest house so one choice does not paint a whole block.
    mid = rows.mean(axis=1)
    wood = kinds <= 1
    homes = sh.STRtree(houses.geometries[np.isin(uses, (0, 2))])
    draw = np.full(len(rows), 99)
    ids = np.flatnonzero(wood)
    if len(homes) and len(ids):
        x, z = np.rint(sh.get_coordinates(sh.centroid(homes.geometries)).T * 64).astype(np.int64)
        choice = ((x * 73856093) ^ (z * 19349663)) % 120
        a, b = homes.query_nearest(sh.points(mid[ids]), max_distance=25, all_matches=False)
        draw[ids[a]] = choice[b]
    kinds[wood & (draw < 10)] = 5
    kinds[wood & (draw >= 10) & (draw < 20)] = 8
    road, width = [], []
    for r in c.roads:
        if r["tunnel"] or r["bridge"] or not r["town"]: continue
        for a, b in zip(r["p"], r["p"][1:]):
            road.append((a, b))
            width.append(r["hw"])
    if not road: return
    # A low fence by the street, in front of a house on the same side.
    curb = sh.STRtree(sh.linestrings(road))
    near = np.flatnonzero((kinds != 3) & (kinds != 4) & (length(rows[:, 1] - rows[:, 0]) < 36))
    if not len(near): return
    pts = sh.points(mid[near])
    (a, b), d = curb.query_nearest(pts, max_distance=16, all_matches=False, return_distance=True)
    ok = d < np.asarray(width)[b] + 5.2
    a, b = a[ok], b[ok]
    edge = sh.get_coordinates(sh.shortest_line(curb.geometries[b], pts[a]))[::2]
    indices = near[a]
    inward = mid[indices] - edge
    inward /= np.maximum(.01, length(inward)[:, None])
    beyond = sh.points(mid[indices] + inward * 7)
    found = homes.query(beyond, predicate="dwithin", distance=5)[0]
    front = indices[np.unique(found)]
    front = front[wood[front]]
    kinds[front] = np.where(draw[front] < 53, 7, 6)
    # Iron railings at the street side of civic buildings and churches.
    civic = sh.STRtree(houses.geometries[np.isin(uses, (7, 8))])
    found = civic.query(beyond, predicate="dwithin", distance=10)[0]
    kinds[indices[np.unique(found)]] = 6


def crossings(c, rows, padding=0):
    """Intersect with the actual paving triangles. Merge at their internal edges."""
    tree = sh.STRtree(sh.linestrings(rows))
    cuts = defaultdict(list)
    along = directions(rows)
    for i, j in populated(c):
        x, z = c.x0 + i * T, c.z0 + j * T
        if not tree.query(sh.box(x - padding, z - padding, x + T + padding, z + T + padding)).size: continue
        u = c.tile(i, j)
        for k, types in enumerate((ROAD, WALK, DRIVE)):
            tri = ground(u, x, z, types)
            if not tri: continue
            tris = sh.polygons(np.asarray(tri))
            # The two new tips are rounded to 1/64 m. Allow for a line grazing the paving.
            if padding: a, b = tree.query(tris, predicate="dwithin", distance=padding)
            else: a, b = tree.query(tris, predicate="intersects")
            if not len(a): continue
            surface = sh.buffer(tris[a], padding, quad_segs=1) if padding else tris[a]
            g = sh.intersection(surface, tree.geometries[b])
            points, owners = sh.get_coordinates(g, return_index=True)
            f = b[owners]
            s = np.sum((points - rows[f, 0]) * along[f], axis=1)
            at = np.flatnonzero(np.diff(owners, prepend=-1))
            for n, lo, hi in zip(f[at], np.minimum.reduceat(s, at), np.maximum.reduceat(s, at)):
                if hi - lo > .0001: cuts[n].append((lo, hi, k))
    return cuts


def buildings(rows, walls, cuts):
    """Clip against the final house polygons, leaving the end post against the wall."""
    d = directions(rows)
    probe = sh.linestrings(rows + d[:, None] * np.array([.035, -.035])[None, :, None])
    i, j = walls.query(probe, predicate="dwithin", distance=.016)
    if not len(i): return
    # One concave wall can cut the same fence more than once.
    wall = sh.buffer(walls.geometries[j], .025, quad_segs=2)
    pieces, owner = sh.get_parts(sh.intersection(sh.linestrings(rows[i]), wall), return_index=True)
    points, index = sh.get_coordinates(pieces, return_index=True)
    f = i[owner[index]]
    along = np.sum((points - rows[f, 0]) * d[f], axis=1)
    at = np.flatnonzero(np.diff(index, prepend=-1))
    for n, a, b in zip(f[at], np.minimum.reduceat(along, at), np.maximum.reduceat(along, at)):
        cuts[n].append((a, b, 3))
    print("At walls", len(np.unique(i)), flush=True)


def trim(rows, kinds, cuts):
    out, material = [], []
    def keep(a, b):
        if b - a < .32: return
        out.append((p + a * dir_, p + b * dir_))
        material.append(kind)
    for i, (p, q) in enumerate(rows):
        kind = kinds[i]
        if i not in cuts:
            out.append((p, q)); material.append(kind)
            continue
        size = math.dist(p, q)
        dir_ = (q - p) / size
        start = 0
        for a, b, k in sorted(cuts[i]):
            margin = .024 if k == 3 else .36 if kind == 3 else .18
            keep(start, a - margin)
            start = max(start, b + margin)
        keep(start, size)
    return np.rint(np.asarray(out).reshape(-1, 2, 2) * 64) / 64, np.asarray(material, int)


def gaps(rows, ends, walls):
    """Two ends looking at one another across a short clear opening."""
    p = rows.reshape(-1, 2)
    u = np.repeat(directions(rows), 2, axis=0)
    u[::2] *= -1
    pts = sh.points(p[ends])
    a, b = ends[sh.STRtree(pts).query(pts, predicate="dwithin", distance=5.99)]
    d = p[b] - p[a]
    w = length(d)
    ok = (a < b) & (w >= .93)
    ok &= (np.sum(u[a] * d, axis=1) > .955 * w) & (np.sum(u[b] * d, axis=1) < -.955 * w)
    pairs = np.stack((a[ok], b[ok]), axis=1)
    if not len(pairs): return pairs
    seg = p[pairs]
    probe = sh.linestrings(seg * .96 + seg[:, ::-1] * .04)
    free = np.ones(len(seg), bool)
    for tree in (walls, sh.STRtree(sh.linestrings(rows))):
        free[tree.query(probe, predicate="intersects")[0]] = False
    seen = set()
    out = []
    for i in np.argsort(w[ok], kind="stable"):
        l, r = pairs[i]
        if free[i] and l not in seen and r not in seen:
            out.append((l, r)); seen.update((l, r))
    return np.array(out, int).reshape(-1, 2)


def prune(rows, kinds, walls):
    """Peel off short, unsupported pieces until both ends have something to meet."""
    a, b = rows.transpose(1, 0, 2)
    swap = (b[:, 0] < a[:, 0]) | ((a[:, 0] == b[:, 0]) & (b[:, 1] < a[:, 1]))
    _, ids = np.unique(np.where(swap[:, None, None], rows[:, ::-1], rows).reshape(-1, 4), axis=0, return_index=True)
    print("Duplicates", len(rows) - len(ids))
    ids.sort()
    rows, kinds = rows[ids], kinds[ids]
    short = np.flatnonzero(length(rows[:, 0] - rows[:, 1]) < 3)
    pts = sh.points(rows[short].reshape(-1, 2))
    attached = np.zeros(len(pts), bool)
    attached[walls.query(pts, predicate="dwithin", distance=.115)[0]] = True
    e, f = sh.STRtree(sh.linestrings(rows)).query(pts, predicate="dwithin", distance=.115)
    ok = f != short[e // 2]
    e, f = e[ok], f[ok]
    keep = np.ones(len(rows), bool)
    while True:
        supported = attached.copy()
        supported[e[keep[f]]] = True
        cut = short[keep[short] & ~supported.reshape(-1, 2).all(axis=1)]
        if not len(cut): break
        keep[cut] = False
    print("Loose pieces removed", np.count_nonzero(~keep), flush=True)
    return rows[keep], kinds[keep]


def leaves(gaps):
    """Same posts and swing as Kit::yardGate. Try both sides by reversing the gap."""
    w = length(gaps[:, 1] - gaps[:, 0])
    pair = w > 1.6
    gate = np.r_[np.arange(len(w)), np.flatnonzero(pair)]
    side = np.arange(len(gate)) >= len(w)
    reach = np.where(pair, w * .5 - .087, w - .15)[gate]
    d = directions(gaps)[gate]
    out = np.column_stack((-d[:, 1], d[:, 0]))
    u = np.where(side[:, None], -d, d)
    hinge = gaps[gate, side.astype(int)] + out * .098
    tip = hinge + (out * .6 - u * .8) * reach[:, None]
    return gate, np.stack((hinge, tip), axis=1)


def openings(c, rows, kinds, walls, pairs):
    extra = rows.reshape(-1, 2)[pairs]
    if not len(extra): return []
    options = np.concatenate((extra, extra[:, ::-1]))
    gate, swings = leaves(options)
    probe = sh.linestrings(swings)
    free = np.ones(len(options), bool)
    for tree in (walls, sh.STRtree(sh.linestrings(rows))):
        free[gate[tree.query(probe, predicate="dwithin", distance=.075)[0]]] = False
    cuts = crossings(c, np.concatenate((extra, swings)))
    for i in cuts:
        if i >= len(extra): free[gate[i - len(extra)]] = False
    # Two openings can swing into the same corner. Reserve the first swing.
    conflicts = defaultdict(set)
    a, b = sh.STRtree(probe).query(probe, predicate="dwithin", distance=.12)
    for i, j in zip(gate[a], gate[b]):
        if i != j: conflicts[i].add(j)
    add = []
    count = Counter()
    for i, (a, b) in enumerate(extra):
        surfaces = {k for _, _, k in cuts.get(i, ())}
        if 0 in surfaces: continue
        k = kinds[pairs[i, 0] // 2]
        w = math.dist(a, b)
        # Double leaves on a narrow walk keep both sides of the path clear.
        if 1.6 < w < 2.4 and not surfaces: continue
        if w > 3.6 and not surfaces and k not in (2, 4, 6): continue
        swing = i if free[i] else i + len(extra)
        if not free[swing]: continue
        if swing != i: a, b = b, a
        for j in conflicts[swing]: free[j] = False
        count["walk" if 1 in surfaces else "drive" if 2 in surfaces else "yard"] += 1
        add.append((a.copy(), b.copy(), k | OPEN | (WICKET if w <= 1.6 else DOUBLE)))
    print("Open gates", dict(count), flush=True)
    return add


def entrances(c, rows, kinds, walls, homes):
    rows, kinds = prune(rows, kinds, walls)
    size = length(rows[:, 1] - rows[:, 0])
    d, _, h = contacts(rows, walls, .2)
    # The little return across a side yard, between house and boundary.
    house = np.zeros(len(h), bool)
    house[h >= 0] = homes[h[h >= 0]]
    bridge = house.reshape(-1, 2).any(axis=1) & (h.reshape(-1, 2) < 0).any(axis=1)
    bridge &= d.reshape(-1, 2).max(axis=1) < .115
    solid = np.flatnonzero(bridge & (size >= .93) & (size < 4.25) & (kinds != 4))
    # Skip returns running alongside the house and rows that overlap another fence.
    test = rows[solid] * .76 + rows[solid, ::-1] * .24
    probe = sh.linestrings(test)
    clear = np.ones(len(solid), bool)
    clear[walls.query(probe, predicate="dwithin", distance=.145)[0]] = False
    e, f = sh.STRtree(sh.linestrings(rows)).query(probe, predicate="dwithin", distance=.09)
    clear[e[solid[e] != f]] = False
    solid = solid[clear]
    pairs = gaps(rows, np.flatnonzero(d > .19), walls)
    add = openings(c, rows, kinds, walls, pairs)
    for i in solid:
        # Hinge on the fence side. A wider return has a fixed panel beside it.
        if house[2*i]: rows[i] = rows[i, ::-1].copy()
        if size[i] > 1.6:
            a, b = rows[i]
            split = np.rint((a + (b-a) * (1.1 / size[i])) * 64) / 64
            add.append((split, b.copy(), kinds[i]))
            rows[i, 1] = split
        kinds[i] |= WICKET
    print("Gates at houses", len(solid), flush=True)
    if add:
        rows = np.concatenate([rows, np.array([(a, b) for a, b, _ in add])])
        kinds = np.concatenate([kinds, np.array([k for _, _, k in add])])
    return rows, kinds


def write(c, path, rows, kinds, only):
    data = defaultdict(bytearray)
    present = set(populated(c))
    for ((a, b), k) in zip(rows.tolist(), kinds.tolist()):
        x, z = (a[0] + b[0]) * .5, (a[1] + b[1]) * .5
        i, j = c.where(x, z)
        if (i, j) not in present:
            # A row on a seam belongs to the tile that was baked.
            neighbours = ((u, v) for u in range(i - 1, i + 2) for v in range(j - 1, j + 2) if (u, v) in present)
            i, j = min(neighbours, key=lambda q: (x - c.x0 - (q[0] + .5) * T)**2 + (z - c.z0 - (q[1] + .5) * T)**2)
        if only is not None and (i, j) not in only: continue
        data[i, j].extend(ITEM.pack(*c.q16(i, j, *a), *c.q16(i, j, *b), k))
    new = {}
    written = 0
    for i, j in present if only is None else present & only:
        u = c.tile(i, j)
        a, b = block(u)
        items = data.pop((i, j), b"")
        written += len(items) // ITEM.size
        buf = struct.pack("<H", len(items) // ITEM.size) + items
        if u[a:b] != buf: new[i, j] = u[:a] + buf + u[b:]
    c.save(new, path)
    return written


def put(name, path, out, only=None, margin=None):
    start = time.monotonic()
    c = Pack(name, path)
    rows, kinds, walls, uses = read(c, only, margin)
    known = kinds >= 128  # a lot fence out of the city's file: stays where and what it is
    lot, sort = rows[known], kinds[known] & 15
    rows, kinds = rows[~known], kinds[~known]
    if np.any(kinds > 4): raise ValueError("use a raw bake before the fences were finished")
    print("Survey", len(rows), "lines", len(uses), "buildings", flush=True)
    if not len(rows): return c.save({}, out)
    rows = join(rows, walls)
    ok = length(rows[:, 1] - rows[:, 0]) > .31
    rows, kinds = rows[ok], kinds[ok]
    finishes(c, rows, kinds, walls, uses)
    cuts = crossings(c, rows, .022)
    print("Paving touched", len(cuts), flush=True)
    buildings(rows, walls, cuts)
    rows, kinds = trim(rows, kinds, cuts)
    rows, kinds = entrances(c, rows, kinds, walls, np.isin(uses, (0, 2)))
    rows, kinds = np.concatenate([rows, lot]), np.concatenate([kinds, sort])
    print("Materials", dict(sorted(Counter((kinds & 15).tolist()).items())), flush=True)
    written = write(c, out, rows, kinds, only)
    print("Wrote", written, "records to", out, "in", round(time.monotonic() - start), "s", flush=True)


if __name__ == "__main__":
    src, dst = sys.argv[1:]
    put("london-on", src, dst)
