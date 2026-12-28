#!/usr/bin/env python3
"""Road signs a city has on its own map ("sign" in citydata/<name>/open), turned to those they are for. The last thing city_bake.py does; by itself this writes them
into the pack that is there, in a second, without a bake:

  python3 tools/city_signs.py london-on [other.city]

They go into the list of fixed things of each tile as kinds 16 to 31, see TownTile::FX_SIGN in src/city_pack.h: no new format, and a game that does not know them skips them.
"""
import json, math, os, struct, sys, zlib
from collections import Counter, defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FIRST, LAST = 16, 31
ONEWAY_R, ONEWAY_L, NOENTRY, STOPAHEAD, LIGHTAHEAD, YIELDAHEAD, CURVE_R, CURVE_L, SLOW_R, SLOW_L, BENDS_R, BENDS_L, BOARD, BOARD_B, BOARD_L, BOARD_R = range(FIRST, LAST + 1)
KIND = {"STAH": STOPAHEAD, "TSAH": LIGHTAHEAD, "YAHD": YIELDAHEAD, "CRVR": CURVE_R, "CURV": CURVE_R, "CRVL": CURVE_L, "CRVRS": SLOW_R, "CRVLS": SLOW_L, "RCRVR": BENDS_R, "RCRVL": BENDS_L,
        "CHBN": BOARD, "CHBB": BOARD_B, "CHBL": BOARD_L, "CHBR": BOARD_R, "ONEW": ONEWAY_R, "NOEN": NOENTRY}
CELL = 64; T = 256


def place(signs, roads):
    """signs: (x, z, code). roads: dicts with p (points), hw, f, b (lanes each way), rank. Gives (kind, x, z, yaw it faces)."""
    grid = defaultdict(list)
    for r in roads:
        if r.get("tunnel"): continue
        for (ax, az), (bx, bz) in zip(r["p"], r["p"][1:]):
            l = math.hypot(bx - ax, bz - az)
            if l < .5: continue
            s = (ax, az, (bx - ax) / l, (bz - az) / l, l, r)
            for i in range(int(min(ax, bx) // CELL), int(max(ax, bx) // CELL) + 1):
                for j in range(int(min(az, bz) // CELL), int(max(az, bz) // CELL) + 1): grid[i, j].append(s)
    def near(x, z, R):
        got = {}
        for i in range(int((x - R) // CELL), int((x + R) // CELL) + 1):
            for j in range(int((z - R) // CELL), int((z + R) // CELL) + 1):
                for s in grid.get((i, j), ()): got[id(s)] = s
        for ax, az, ux, uz, l, r in got.values():
            t = max(0, min(l, (x - ax) * ux + (z - az) * uz)); qx, qz = ax + ux * t, az + uz * t; d = math.hypot(x - qx, z - qz)
            if d < R: yield d - r["hw"], qx, qz, ux, uz, r
    out, lost, had = [], Counter(), defaultdict(list)
    for x, z, code in signs:
        k = KIND.get(code)
        if k is None: continue
        if any(math.dist((x, z), q) < 1.5 for q in had[k]): lost["double"] += 1; continue
        if k in (BOARD, BOARD_B, BOARD_L, BOARD_R):  # beyond the end or the bend of a road: before the eyes of whoever comes
            best = None
            for e, qx, qz, ux, uz, r in near(x, z, 60):
                for s in ((1, -1) if r["b"] and r["f"] else (1,) if r["f"] else (-1,)):
                    for ax, az in ((qx, qz), (qx - ux * s * 12, qz - uz * s * 12)):
                        a = ((x - ax) * ux + (z - az) * uz) * s; o = abs((x - ax) * uz - (z - az) * ux)
                        if 6 < a < 50 and o < 5 and (best is None or o + .08 * a < best[0]): best = (o + .08 * a, math.atan2(-uz * s, -ux * s))
            if best is None: lost[code] += 1; continue
            yaw = best[1]
        else:
            one = k in (ONEWAY_R, NOENTRY)
            c = [q for q in near(x, z, 26) if q[0] < 11 and (not one or not (q[5]["f"] and q[5]["b"]))]
            if not c: lost[code] += 1; continue
            e, qx, qz, ux, uz, r = min(c, key=lambda q: q[0] + (0 if one or q[5]["rank"] > 1 else 4))
            if not r["f"]: ux, uz = -ux, -uz
            right = (x - qx) * -uz + (z - qz) * ux > 0
            if k == NOENTRY: yaw = math.atan2(uz, ux)
            elif k == ONEWAY_R:  # across the street, the arrow along it
                n = (uz, -ux) if right else (-uz, ux); f = (-n[0], -n[1]); yaw = math.atan2(n[1], n[0])
                if ux * -f[1] + uz * f[0] < 0: k = ONEWAY_L
            else:
                s = 1 if right or not (r["f"] and r["b"]) else -1; yaw = math.atan2(-uz * s, -ux * s)
            room = .9 - e  # off the road: its width is a guess, or was widened
            if room > 0:
                d = math.hypot(x - qx, z - qz)
                if d < .3: lost[code] += 1; continue
                x += (x - qx) / d * room; z += (z - qz) / d * room
        had[k].append((x, z)); out.append((k, x, z, yaw))
    return out, lost


def read(name):
    with open(f"{ROOT}/citydata/{name}/open/sign.json") as f: return [(*l[0], t.get("SignCode")) for t, l in json.load(f)]


class Pack:
    """A baked city, to change the lists of its tiles in place: roads, and tiles as they are unpacked."""
    def __init__(self, name, path=None):
        with open(path or f"{ROOT}/cities/{name}.city", "rb") as f: self.al = al = f.read()
        _, v, _, z = struct.unpack_from("<4sIII", al); h = zlib.decompress(al[16:16 + z]); p = 0
        with open(f"{ROOT}/tools/city_bake.py") as f:
            if f"\nVERSION = {v}\n" not in f.read(): sys.exit("this pack is of another version: needs a bake")
        def g(fmt):
            nonlocal p
            r = struct.unpack_from("<" + fmt, h, p); p += struct.calcsize("<" + fmt); return r
        def st():
            nonlocal p
            k = struct.unpack_from("<H", h, p)[0]; p += 2 + k; return h[p - k:p].decode()
        for _ in range(3): st()
        k = g("I")[0]; self.head, self.text = h, (p, k); p += k
        self.looks = [st() for _ in range(g("H")[0])]
        k = g("H")[0]; p += 22 * k
        self.lat, self.lon, self.x0, self.z0, self.nx, self.nz, _, _ = g("ddffIIff"); self.at = 16 + z
        self.str = [st() for _ in range(g("I")[0])]
        k = g("I")[0]; self.nodes = [g("fffBff")[:3:2] for _ in range(k)]; self.roads = []
        self.road_at = []
        for _ in range(g("I")[0]):
            self.road_at.append(p)
            nm, rank, f, b, fl, hw, _, _, n0, n1, k = g("HBBBBfffIIH"); q = g(f"{3 * k}f")
            self.roads.append(dict(ends=(n0, n1), p=list(zip(q[::3], q[2::3])), hw=hw, f=f, b=b, rank=rank, tunnel=fl & 2, bridge=fl & 1, town=fl & 4, core=fl & 8, name=nm))
        self.road_at.append(p)
        k = g("I")[0]; p += 10 * k; k = g("I")[0]; p += 11 * k; self.rails = []  # past districts and points of interest
        self.high_tracks = []
        for _ in range(g("I")[0]):
            _, _, _, k = g("BfHH"); q = g(f"{3 * k}f")
            row = list(zip(q[::3], q[2::3]))
            self.rails.append(row)
            self.high_tracks.extend((a, b) for i, (a, b) in enumerate(zip(row, row[1:])) if max(q[3*i+1], q[3*i+4]) > 1.2)
    def xy(self, a, b):  # as c.xy of the baker
        e = math.sin(math.radians(self.lat)) ** 2
        return (b - self.lon) * 111320 * math.cos(math.radians(self.lat)) * (1 + .00335 * e), (self.lat - a) * (110574 + 1119.6 * e)
    def raw(self, i, j): a, l, _ = struct.unpack_from("<III", self.al, self.at + 12 * (j * self.nx + i)); return self.al[a:a + l]
    def tile(self, i, j):
        a, l, _ = struct.unpack_from("<III", self.al, self.at + 12 * (j * self.nx + i)); return zlib.decompress(self.al[a:a + l]) if l else None
    def tiles(self):
        for j in range(self.nz):
            for i in range(self.nx):
                u = self.tile(i, j)
                if u: yield i, j, u
    def where(self, x, z): return int((x - self.x0) // T), int((z - self.z0) // T)
    def q16(self, i, j, x, z): return int(round((x - self.x0 - i * T) * 64)), int(round((z - self.z0 - j * T) * 64))
    def retell(self, key, lines):  # other lines for one key of the text part
        p, k = self.text; o = [l for l in self.head[p:p + k].decode().splitlines() if not l.startswith(key + "=")] + [f"{a}={b}" for a, b in lines]
        t = "".join(l + "\n" for l in o).encode(); self.head = self.head[:p - 4] + struct.pack("<I", len(t)) + t + self.head[p + k:]; self.text = p, len(t)
    def graft(self, packed, path): self.save({}, path, packed)
    def save(self, new, path, packed={}):  # new: (i, j): unpacked tile. packed: as they go into the file
        at = self.at; dirb = bytearray(self.al[at:at + 12 * self.nx * self.nz]); body = []; z = zlib.compress(self.head, 9); top = self.al[:8] + struct.pack("<II", len(self.head), len(z)) + z; pos = len(top) + len(dirb)
        for k in range(self.nx * self.nz):
            a, l, raw = struct.unpack_from("<III", dirb, 12 * k); d = self.al[a:a + l]; u = new.get((k % self.nx, k // self.nx))
            if u is not None: raw = len(u); d = packed.get((k % self.nx, k // self.nx)) or zlib.compress(u, 9)
            else: d = packed.get((k % self.nx, k // self.nx), d)
            struct.pack_into("<III", dirb, 12 * k, pos, len(d), raw); pos += len(d); body.append(d)
        with open(path + ".tmp", "wb") as f: f.write(top + dirb); f.writelines(body)
        os.replace(path + ".tmp", path)


def put(name, path=None):
    if not os.path.exists(f"{ROOT}/citydata/{name}/open/sign.json"): return
    c = Pack(name, path); path = path or f"{ROOT}/cities/{name}.city"
    o, lost = place([(*c.xy(a, b), k) for a, b, k in read(name)], c.roads); by = defaultdict(list); new = {}; n = 0
    for q in o: by[c.where(q[1], q[2])].append(q)
    for i, j, u in c.tiles():
        s, e = fixed(u); k = struct.unpack_from("<H", u, s)[0]; old = [u[s + 2 + 6 * m:s + 8 + 6 * m] for m in range(k)]; keep = [q for q in old if not FIRST <= q[0] <= LAST]
        l = keep + [struct.pack("<BhhB", k, *c.q16(i, j, x, z), int(w / math.tau * 256) % 256) for k, x, z, w in by.get((i, j), ())]; n += len(l) - len(keep)
        if l != old: new[i, j] = u[:s] + struct.pack("<H", len(l)) + b"".join(l) + u[e:]
    c.save(new, path); print(path, n, "signs; no road for", dict(lost))


def steps(u, q, n, size):
    """Numbers out of a tile, as steps() of city_bake.py wrote them."""
    import numpy as np
    d = np.frombuffer(u, np.uint8, n * size, q).reshape(size, n).T.copy().view(f"<i{size}").ravel(); return np.cumsum(d, dtype=np.int64) & (1 << 8 * size) - 1


def laced(u, q, n, size):
    """Triangles out of a tile, as lace() of city_bake.py told them."""
    import numpy as np
    o = []; new = 0
    for c in np.frombuffer(u, np.uint8, n * size, q).reshape(size, n).T.copy().view(f"<u{size}").ravel().tolist():
        if c: o.append(new - c)
        else: o.append(new); new += 1
    return o


def shapes(u):
    """Where the areas and edges of an unpacked tile end and its houses begin."""
    q = 1
    for _ in range(u[0]):
        k, nv, ni = struct.unpack_from("<BII", u, q); q += 9 + 4 * nv + (2 * nv if k & 128 else 0) + (nv if k == 15 else 0) + ni * (2 if nv < 65536 else 4)
    for _ in range(5): q += 4 + 8 * struct.unpack_from("<I", u, q)[0]
    return q + 4 + 4 * struct.unpack_from("<I", u, q)[0]


def fixed(u):
    """Where the list of fixed things of an unpacked tile begins and ends: as Town::parse() reads it."""
    q = shapes(u); c = struct.unpack_from("<H", u, q)[0]; q += 2
    for _ in range(c):
        q += 19; q += 1 + 4 * u[q]; k = u[q]; q += 1
        for _ in range(k): q += 1 + u[q]
    q += 2 + 8 * struct.unpack_from("<H", u, q)[0]; q += 2 + 9 * struct.unpack_from("<H", u, q)[0]; q += 2 + 6 * struct.unpack_from("<H", u, q)[0]
    q += 1  # known
    return q, q + 2 + 6 * struct.unpack_from("<H", u, q)[0]


if __name__ == "__main__": put(*sys.argv[1:])
