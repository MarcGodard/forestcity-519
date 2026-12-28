#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.1", "numpy", "mapbox-earcut", "scipy", "pillow", "rasterio", "zopfli", "cloudpickle"]
# ///
"""Bakes only some tiles anew into a pack that is there: minutes instead of a full bake.

  KEEP=build/state.o uv run --with cloudpickle tools/city_bake.py london-on      once: all that comes before the tiles, 15 minutes
  uv run tools/city_patch.py build/state.o cities/london-on.city x0 z0 x1 z1 [out.city]     those tiles with tile() as it is now, in metres; "all" for the whole city

Good for changes in tile() and what it calls. What changes streets, houses, heights or names is in the head of the pack: that needs city_bake.py.
One exception is a fork remeasured between the same two nodes. Use a fresh state and include the whole fork.
A tile takes its shapes from the same lines as its neighbours, so old and new ones meet as long as the change does nothing at their common edge: seams() tells of kerbs that end there.
A pack from before driveways rose to the sidewalk (no line walk=) has its lots 14 cm lower: bake all of it, seams() does not see that step.
"""
import gc, math, os, struct, sys, zlib; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from multiprocessing import Pool
import cloudpickle, numpy as np
import city_bake as bake, city_signs as signs, city_wires as overhead


def seams(c, new):
    """Kerbs at the edges of new tiles that do not go on in the tile beside them."""
    def ends(u, side):
        p = signs.shapes(u); q = 1
        for _ in range(u[0]):
            k, nv, ni = struct.unpack_from("<BII", u, q); q += 9 + 4 * nv + (2 * nv if k & 128 else 0) + (nv if k == 15 else 0) + ni * (2 if nv < 65536 else 4)
        n = struct.unpack_from("<I", u, q)[0]; e = np.frombuffer(u, "<i2", 4 * n, q + 4).reshape(-1, 2).astype(int); a, v = side; return sorted(e[e[:, a] == v][:, 1 - a].tolist())
    bad = 0; E = 256 * 64
    for (i, j), u in new.items():
        for (a, b), s, t in (((i + 1, j), (0, E), (0, 0)), ((i - 1, j), (0, 0), (0, E)), ((i, j + 1), (1, E), (1, 0)), ((i, j - 1), (1, 0), (1, E))):
            if (a, b) in new and (a, b) < (i, j) or not (0 <= a < c.nx and 0 <= b < c.nz): continue
            w = new.get((a, b)) or c.tile(a, b)
            if not w: continue
            x, y = ends(u, s), ends(w, t); lone = [p for p in x if not any(abs(p - q) < 7 for q in y)] + [q for q in y if not any(abs(p - q) < 7 for p in x)]
            if lone: bad += len(lone); print(f"  seam at {c.x0 + i * 256 + (s[0] == 0) * s[1] / 64 + (s[0] == 1) * lone[0] / 64:.1f} {c.z0 + j * 256 + (s[0] == 1) * s[1] / 64 + (s[0] == 0) * lone[0] / 64:.1f}: {len(lone)} kerbs") if bad < 40 else None
    return bad


def main():
    state, path, *w = sys.argv[1:]; name = os.path.basename(path).split(".")[0]
    bake.feeds.required(name)
    with open(state, "rb") as f: G = cloudpickle.load(f)
    bake.walks.surveyed(G)
    bake.raised(G)
    bake.revive(G); c = signs.Pack(name, path)
    looks = sorted(G.lid, key=G.lid.get)
    if looks != c.looks: sys.exit("the looks in this pack are others than in the state: needs city_bake.py")
    if max(G.sid.values()) >= len(c.str) or any(c.str[r["sid"]] != r["name"].encode("ascii", "ignore").decode()[:60] for r in G.tree["road"][1]): sys.exit("the names in this pack are others than in the state")
    if w[0] == "all": jobs = [(i, j) for j in range(c.nz) for i in range(c.nx)]; w = w[1:]
    else:
        x0, z0, x1, z1 = map(float, w[:4]); w = w[4:]; a, b = c.where(x0, z0); e, d = c.where(x1 - .01, z1 - .01); jobs = [(i, j) for j in range(max(0, b), min(c.nz, d + 1)) for i in range(max(0, a), min(c.nx, e + 1))]
    # Keep the old turns outside a partial patch.
    tiles = set(jobs)
    # Replace from the end, before retell() moves the whole road table.
    for i, r in sorted(getattr(G, "forks", {}).items(), reverse=True):
        if not all(c.where(*p) in tiles for p in r["p"]): continue
        old = c.roads[i]
        if old["ends"] != (r["n0"], r["n1"]) or old["name"] != r["sid"] or any(math.dist(old["p"][j], r["p"][j]) > .01 for j in (0, -1)):
            sys.exit("fork has other ends in the pack: needs city_bake.py")
        c.head = c.head[:c.road_at[i]] + bake.road_bytes(r) + c.head[c.road_at[i + 1]:]
        print("  fork:", r["name"], i, r["f"], r["b"], "lanes,", r["hw"] * 2, "m")
    # Like the walk and path tables, the lane labels are citywide.
    if a := bake.arrows(name, G.bus_arrows): c.retell("arrows", [("arrows", a)])
    turns = {n: b for n, b in G.bulbs.items() if c.where(*c.nodes[n]) in tiles}
    start, size = c.text
    old = [("bulb", l[5:]) for l in c.head[start:start + size].decode().splitlines() if l.startswith("bulb=") and int(l[5:].split()[0]) not in turns]
    c.retell("bulb", old + list(bake.survey.bulb_text(turns)))
    def inside(line):
        _, x, z, u, v = map(float, line.split())
        return c.where((x + u) * .5, (z + v) * .5) in tiles
    start, size = c.text
    old = [("ramp", l[5:]) for l in c.head[start:start + size].decode().splitlines() if l.startswith("ramp=") and not inside(l[5:])]
    c.retell("ramp", old + [(k, v) for k, v in bake.walks.ramp_text(G) if inside(v)])
    new = {}; tight = {}; M = c.nx * 32; gc.collect(); gc.freeze()  # or every worker copies the state as it counts references
    at = G.over_at(c.head); head = bytearray(c.head)
    margin = {}
    ring = bake.boundaries.neighbourhood(c, tiles) if len(tiles) < c.nx * c.nz else set()
    with Pool(int(os.environ.get("N", min(6, bake.CORES)))) as p:
        for ij, z, ras in p.imap_unordered(bake.tile, jobs + sorted(ring), 4):
            if ij in ring:
                u = zlib.decompress(z)
                a, b = bake.boundaries.block(u)
                margin[ij] = u[a + 2:b]
                continue
            new[ij] = zlib.decompress(z); tight[ij] = z
            for r in range(32): o = at + (ij[1] * 32 + r) * M + ij[0] * 32; head[o:o + 32] = ras[r].tobytes()
        c.head = bytes(head); out = w[0] if w else path; print(len(new), "tiles,", sum(u != c.tile(*k) for k, u in new.items()), "changed (fences, signs and wires come after);", seams(c, new), "loose kerbs"); c.save(new, out, tight)
        bake.boundaries.put(name, out, out, tiles, margin)
        signs.put(name, out); overhead.put(name, out, tiles)
        bake.walks.put(name, out); bake.paths.put(name, out)
        c = signs.Pack(name, out); got = {}
        if os.environ.get("QUICK"): return print(out, f"{os.path.getsize(out) / 1e6:.1f} MB, not squeezed")
        for k, d in zip(jobs, p.map(bake.tighter, [c.raw(*k) for k in jobs], 4)): got[k] = d
    c.graft(got, out); print(out, f"{os.path.getsize(out) / 1e6:.1f} MB")


if __name__ == "__main__": main()
