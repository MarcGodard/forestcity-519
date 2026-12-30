#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.1", "numpy", "mapbox-earcut", "scipy", "pillow", "rasterio", "zopfli"]
# ///
"""Turn citydata/<name>/*.json (tools/city_fetch.py) into cities/<name>.city, the file the game reads.

  uv run tools/city_bake.py london-on
  uv run tools/city_bake.py london-on --chains   only lists the names invented for chains
  KEEP=build/state.o uv run --with cloudpickle tools/city_bake.py london-on     only what comes before the tiles, for tools/city_patch.py, which then bakes a few tiles in minutes
  uv run tools/city_bake.py london-on --text     only colours, words, shop fronts and looks anew, in the pack that is there

Optional tools/cities/<name>.json: name, tag, centre, core_km, spawn, districts, heights, chains (see city_shops.py). All coordinates lat, lon.
Format: see src/city_pack.h, which reads it. Game metres: x east, z south, origin at centre.
"""
import glob, hashlib, json, math, os, re, struct, sys, time, zlib
from collections import Counter, defaultdict
from multiprocessing import Pool

import mapbox_earcut as earcut
import numpy as np
import shapely, shapely.affinity, shapely.ops
from shapely import STRtree
from shapely.geometry import LineString, MultiPolygon, Point, Polygon, box
from shapely.geometry.polygon import orient
from shapely.ops import polygonize

import city_hills as hills
import city_homes as homes
import city_houses as houses
import city_lots as lots
import city_places as places
import city_play as play
import city_rail as railway
import city_cross as crossings
import city_feeds as feeds
import city_roads as survey
import city_shore as shore
import city_under as under
import city_walks as walks
import city_paths as paths
import city_fences as boundaries
import city_bikes as bikes, city_bus as bus, city_fronts as fronted, city_hours as hours, city_shops as shops, city_signs as signs, city_transit as transit, city_turns as barred, city_wires as overhead, city_yards as yards

def unary_union(l):
    try: return shapely.ops.unary_union(l)
    except shapely.errors.GEOSException: return shapely.union_all([g if g.is_valid else g.buffer(0) for g in l], grid_size=.001)  # now and then two outlines all but touch


VERSION = 16
CORES = max(1, min((os.cpu_count() or 4) - 4, len(os.sched_getaffinity(0)) if hasattr(os, "sched_getaffinity") else 99))  # no more than it was given (taskset)
T = 256.0          # tile
Q = 64.0           # vertex steps a metre
SHOULDER, RISE = 1.3, 2.5  # metres of gravel beside a country road, and of slope up to the fields
CELL = 8.0         # overview raster
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROAD, WALK, GRASS, LOT, WATER, WOOD, FARM, SAND, YARD, PITCH, DECK, PATH, PAVED, APRON, GRAVEL, BANK, SETT, SOFFIT, NCLS = range(19)
SOFT = {GRASS, WOOD, FARM, SAND, YARD, PITCH, PAVED}  # what slopes beside water
HOUSE, SHED, ROW, OFFICE, FLATS, STORE, PLANT, CIVIC, CHURCH, CANOPY, GLASS, PARKADE, STATION, POLICE = range(14)

# class: half width of a lane-less road, lanes each way, speed m/s, rank
WAYS = {"motorway": (5.6, 2, 27, 0), "trunk": (5.6, 2, 22, 0), "motorway_link": (3.4, 1, 17, 1), "trunk_link": (3.4, 1, 15, 1),
        "primary": (6.4, 1, 15, 2), "secondary": (6.0, 1, 14.5, 2), "tertiary": (5.2, 1, 13, 3), "primary_link": (3.2, 1, 11, 3),
        "secondary_link": (3.2, 1, 11, 3), "tertiary_link": (3.2, 1, 11, 3), "unclassified": (4.2, 1, 13, 4), "residential": (4.3, 1, 11, 5),
        "living_street": (3.6, 1, 7, 5), "road": (4.2, 1, 11, 4)}


def rnd(*k):
    return int.from_bytes(hashlib.blake2b(repr(k).encode(), digest_size=4).digest(), "little") / 2**32


def num(s, d=None):
    try: return float(str(s).split()[0].replace("m", ""))
    except Exception: return d


class City: pass


# ---- looks: what the city file or a tag says about a building, as "key=value" lines the game reads (TownLook) ----
KINDS = {"house": HOUSE, "row": ROW, "office": OFFICE, "flats": FLATS, "store": STORE, "plant": PLANT, "civic": CIVIC, "church": CHURCH, "glass": GLASS, "parkade": PARKADE, "canopy": CANOPY}
OWN = {"new", "id", "at", "name", "h", "y", "floors", "kind", "parts", "m", "box", "inset", "poly", "outline", "note"}  # used here; the rest is passed on
COLOURS = {"white": "e4e2da", "beige": "d0c4a4", "red": "9a4a3a", "brown": "7a5a44", "grey": "a4a4a0", "gray": "a4a4a0", "yellow": "d0b888", "black": "3a3a3c", "blue": "7a8ca0", "green": "7a8a70", "orange": "b87a4c", "tan": "c4ac84"}


def look(d, own=OWN):  # null in a part: not taken over from the building
    flat = lambda v: ",".join(map(flat, v)) if isinstance(v, list) else str(int(v)) if isinstance(v, bool) else str(v)
    return "".join(f"{k}={flat(v)}\n" for k, v in sorted(d.items()) if k not in own and v is not None)


def tagged(t):
    """Colour and material somebody mapped."""
    o = {}
    c = str(t.get("building:colour", "")).lower().lstrip("#")
    c = COLOURS.get(c, c if len(c) == 6 and all(x in "0123456789abcdef" for x in c) else None)
    if c: o["wall"] = c
    m = t.get("building:material")
    if m in ("brick", "stone", "metal"): o["mat"] = m
    elif m in ("siding", "wood", "vinyl", "stucco", "plaster"): o["mat"] = "plain"
    return o


def frame(g, face):
    """Middle of the smallest rectangle around an outline, and of its two directions the one nearest to a compass bearing (else the longer)."""
    R = np.array(g.minimum_rotated_rectangle.exterior.coords)[:4]
    a, b = R[1] - R[0], R[2] - R[1]
    u = (a if np.hypot(*a) > np.hypot(*b) else b); u = u / np.hypot(*u)
    if face is not None:
        d = np.array([math.sin(math.radians(face)), -math.cos(math.radians(face))])
        u = max((u, -u, np.array([-u[1], u[0]]), np.array([u[1], -u[0]])), key=lambda q: float(q @ d))
    return R.mean(axis=0), u


def part(c, g, spec, p):
    """Outline of one more volume of a building: "inset" metres in from the outline, "poly" points from the city centre (x east, z south), or "box" [forward, right, depth, width] from the middle. Metres."""
    if "poly" in p: q = Polygon(p["poly"]).buffer(-p.get("inset", 0), join_style=2)
    elif "box" in p:
        o, u = frame(g, spec.get("face")); v = np.array([-u[1], u[0]]); f, r, d, w = p["box"]
        q = Polygon([o + u * (f + i * d / 2) + v * (r + j * w / 2) for i, j in ((1, 1), (1, -1), (-1, -1), (-1, 1))])
    else: q = g.buffer(-p.get("inset", 0), join_style=2)
    if q.geom_type == "MultiPolygon": q = max(q.geoms, key=lambda x: x.area)
    return orient(q.simplify(.1), 1)


def load(name):
    c = City(); c.name = name
    d = f"{ROOT}/citydata/{name}"
    c.bbox = json.load(open(d + "/area.txt"))["bbox"]
    p = f"{ROOT}/tools/cities/{name}.json"
    c.cfg = json.load(open(p)) if os.path.exists(p) else {}
    s, w, n, e = c.bbox
    lat0, lon0 = c.cfg.get("centre", [(s + n) / 2, (w + e) / 2])
    c.ll = (lat0, lon0)
    ky = 110574 + 1119.6 * math.sin(math.radians(lat0)) ** 2 * 1.0
    kx = 111320 * math.cos(math.radians(lat0)) * (1 + .00335 * math.sin(math.radians(lat0)) ** 2)
    c.xy = lambda la, lo: ((lo - lon0) * kx, (lat0 - la) * ky)
    x0, z1 = c.xy(s, w); x1, z0 = c.xy(n, e)
    g = lambda v: math.floor(v / T) * T
    c.x0, c.z0 = g(x0) + T, g(z0) + T
    c.nx, c.nz = int((x1 - c.x0) // T), int((z1 - c.z0) // T)
    seen, c.el = set(), []
    for f in sorted(glob.glob(d + "/*.json")):
        for q in json.load(open(f)):
            k = (q["type"], q["id"])
            if k not in seen:
                seen.add(k); c.el.append(q)
    c.banked = json.load(open(f"{ROOT}/tools/cities/{name}.banks.json"))  # tools/city_banks.py
    p = f"{ROOT}/tools/cities/{name}.courts.json"  # tennis and pickleball as measured on the city's aerial
    d = json.load(open(p)) if os.path.exists(p) else {}
    c.courts, gone = [q for q in d.get("courts", []) if not q.get("indoor") and q.get("pad")], {*d.get("no_courts", []), *c.cfg.get("gone", [])}  # gone: pulled down or replaced by a better outline
    c.removed = [g for q in c.el if q["type"] == "way" and q["id"] in gone for g in [geom(c, q)] if g]
    c.el = [q for q in c.el if q["id"] not in gone or q["type"] != "way"]
    as_known = {i: t for _, ids, t in c.cfg.get("opened", []) for i in ids}  # closed for works, which the map tells as of today: tags as people know the street, null takes one away
    for q in c.el:
        if q["type"] == "way" and q["id"] in as_known: q["tags"] = {k: v for k, v in {**q["tags"], **as_known.pop(q["id"])}.items() if v is not None}
    if as_known: print("  to be opened, but no longer in the map:", *as_known)
    for q in c.cfg.get("buildings", []):  # on no map: drawn from the outline given
        if not q.get("new"): continue
        g = [{"lat": lat0 - z / ky, "lon": lon0 + x / kx} for x, z in [*q["outline"], q["outline"][0]]]
        c.el.append({"type": "way", "id": q["id"], "nodes": [*range(len(g) - 1), 0], "geometry": g, "tags": {"building": "yes"}})
    fill(c, f"{ROOT}/tools/cities/{name}.fill", lambda x, z: {"lat": lat0 - z / ky, "lon": lon0 + x / kx})
    return c


def fill(c, p, ll):
    """What tools/city_fill.py found where the map has streets only: from here on like houses of the map. Of barns the place is known, looks are a guess."""
    c.grown, c.high, F = set(), {}, c.cfg.get("fill")
    if not F: return
    if not os.path.exists(p + ".json"): sys.exit(f"{p}.json is missing: run tools/city_fill.py first")
    gone = set(c.cfg.get("gone", []))  # demolition since the last height survey
    with open(p + ".json") as f: B = json.load(f)["b"]
    for k, h, x, z, *d in B:
        P = [(x, z)]
        for a, b in zip(d[::2], d[1::2]): P.append((P[-1][0] + a, P[-1][1] + b))
        k, h, i = k & 3, h / 10, -(abs(x) * 1000000 + abs(z) * 10 + (x > 0) + 2 * (z > 0)); u = rnd(i, "barn"); t = {"building": ("house", "shed", "barn", "yes")[k]}; q = {}
        if i in gone: continue
        if k == 0: t["building:levels"] = 1 if h < 5.4 else 2
        else: t["height"] = max(2.2, h - (1.6 if k == 2 else .3))
        if k == 2:
            s = sorted(math.dist(P[a], P[a + 1]) for a in range(2))[0] / 10; q = {**F["barns"][int(u * len(F["barns"]))], "gable": round(min(3.2, .22 * s), 1)}
        g = [ll(a / 10, b / 10) for a, b in [*P, P[0]]]; c.el.append({"type": "way", "id": i, "nodes": [*range(len(P)), 0], "geometry": g, "tags": t, "look": q, "fill": True})
    for x, z, h in np.load(p + ".npz")["tree"] / 10:
        x, z = float(x), float(z); q = ll(x, z); x, z = c.xy(q["lat"], q["lon"]); c.high[round(x, 1), round(z, 1)] = float(h); c.el.append({"type": "node", "id": -int(abs(x) * 10) * 1000000 - int(abs(z) * 10) - 5 * 10**13, **q, "tags": {"natural": "tree"}})
    for _, s, w, n, e in F["frames"]:  # tiles that lie in there as a whole: their trees are known
        x0, z1 = c.xy(s, w); x1, z0 = c.xy(n, e); c.grown |= {(i, j) for i in range(c.nx) for j in range(c.nz) if c.x0 + i * T >= x0 - T / 2 and c.x0 + (i + 1) * T <= x1 and c.z0 + j * T >= z0 and c.z0 + (j + 1) * T <= z1}


def geom(c, q):
    if q["type"] == "way":
        p = [c.xy(g["lat"], g["lon"]) for g in q.get("geometry", []) if g]
        if len(p) < 4 or q["nodes"][0] != q["nodes"][-1]: return None
        g = Polygon(p)
    else:
        L = {"outer": [], "inner": []}
        for m in q.get("members", []):
            p = [c.xy(g["lat"], g["lon"]) for g in m.get("geometry", []) if g]
            if len(p) > 1: L["inner" if m.get("role") == "inner" else "outer"].append(LineString(p))
        o = unary_union(list(polygonize(unary_union(L["outer"])))) if L["outer"] else Polygon()
        i = unary_union(list(polygonize(unary_union(L["inner"])))) if L["inner"] else Polygon()
        g = o.difference(i)
    if not g.is_valid: g = g.buffer(0)
    return None if g.is_empty else g


SUBURB, OLD, NEW, POSTWAR = range(4)  # how old a house is: about 1970 to 1999, before 1945, since 2000, 1945 to 1970. Top two bits of its kind


def ages(c):
    """Tells the age of a place. The city's lines round a house carry the year they were drawn, 1999 for all before 2000 and a later one also where an old house was drawn again: few of 1999 is a new
    quarter. Between the older two its street lamps decide: arms on wooden poles came before the post tops. Checked in build/look/out/general2.md, item 1."""
    from scipy.spatial import cKDTree
    old = [(*c.xy(q[0], q[1]), 1000 * q[2]) for q in c.cfg.get("old", [])] or [(0, 0, 3000 * c.cfg.get("core_km", .8))]  # where the houses date from before the cars: middle and km
    built = [(*c.xy(*l[0]), t.get("Year") or 0) for t, l in opened(c.name, "built")]; year = np.array([q[2] for q in built]); yt = cKDTree([q[:2] for q in built]) if built else None
    lamp = [(*c.xy(*l[0]), 0 if k == "1" and t.get("PoleMaterial") == "Wood" else 2 if k == "P" and t.get("PoleMaterial") != "Concrete" else 1 if k == "P" else 3) for t, l in opened(c.name, "lamp") for k in ((t.get("PublicCartoSymbolType") or "?")[0],)]
    kind = np.array([q[2] for q in lamp]); lt = cKDTree([q[:2] for q in lamp]) if lamp else None
    quarter = [(y, Polygon(p)) for _, y, p in c.cfg.get("fill", {}).get("estates", [])]
    def era(x, z):
        for y, g in quarter:
            if g.contains(Point(x, z)): return OLD if y < 1945 else POSTWAR if y < 1970 else SUBURB if y < 2000 else NEW
        if any(math.hypot(x - ox, z - oz) < r for ox, oz, r in old): return OLD
        k = yt.query_ball_point((x, z), 100) if yt else []
        if len(k) < 3: return NEW
        share = (year[k] <= 1999).mean(); n = np.bincount(kind[lt.query_ball_point((x, z), 110)], minlength=4)[:3] if lt else np.zeros(3); wood = n.sum() > 0 and n.argmax() == 0
        return (POSTWAR if wood else SUBURB) if share > .2 else POSTWAR if wood and share >= .02 else NEW
    return era


def garage(b):
    """Width of the garage door in the front of a house, 0 for none; from .7 m off the left end of the wall. The same rule is in Kit::houseFront(), kit_town.inc."""
    P = b[0].exterior.coords; w = math.dist(P[b[6]], P[b[6] + 1]) if b[6] + 1 < len(P) else 0; era = b[1] >> 6
    if "home=1" in b[11]: return 4.9 if w > 9 else 0  # rooms are laid out for it
    if w < (6 if era == NEW else 7) or (b[4] * 40503 & 0xffff) >= 65536 * (.6, 0, .95, .1)[era]: return 0
    return 4.9 if w > (7.5 if era == NEW else 11) and era != POSTWAR else 2.6


# ---- roads ----
def lanes(t, cls):
    hw, each, spd, rank = WAYS[cls]
    one = t.get("oneway") in ("yes", "1", "true", "-1") or t.get("junction") == "roundabout" or cls in ("motorway", "motorway_link")
    n = num(t.get("lanes"))
    v = num(t.get("maxspeed"))
    if v: spd = max(6, min(31, v / 3.6 * (1.609 if "mph" in t["maxspeed"] else 1) * .97))
    if one:
        f, b = int(n or max(1, each)), 0
    else:
        n = int(n or 2 * each)
        f = int(num(t.get("lanes:forward"), max(1, n // 2))); b = int(num(t.get("lanes:backward"), max(1, n // 2)))
    f, b = min(f, 4), min(b, 4)
    if n:
        tot = n * 3.4
        if rank >= 3 and n <= 2 and not one: tot = max(tot, 2 * hw)
        hw = tot / 2 + (.3 if rank else 1.5)
    if one and rank >= 3 and f == 1: hw = max(hw, 3.6)
    return hw, f, b, spd, rank, t.get("oneway") == "-1"


def turns(t, d, n):
    """Of the n lanes of a direction ("", ":forward", ":backward"): how many from the left only turn left, how many from the right only turn right."""
    q = [set(v.split(";")) for v in (t.get("turn:lanes" + d) or "").split("|")]
    if len(q) != n: return 0, 0
    only = lambda v, s: bool(v) and all(x.endswith(s) for x in v)
    l = next((i for i, v in enumerate(q) if not only(v, "left")), n); r = next((i for i, v in enumerate(q[::-1]) if not only(v, "right")), n)
    return (0, 0) if l + r > n else (min(l, 3), min(r, 3))


def circles(segs, pos):
    """Roundabouts nobody has tagged as such: one way pieces that close to a circle, driven counterclockwise. Where two divided roads cross, the square between them is one way round as well, but far from round."""
    out = defaultdict(list); n = 0
    for s in segs:
        if not s["b"]: out[s["ids"][0]].append(s)
    ln = lambda s: sum(math.dist(pos[a], pos[b]) for a, b in zip(s["ids"], s["ids"][1:]))
    for s in segs:
        todo = [] if s["b"] or s["ring"] else [([s], ln(s))]
        while todo:
            p, l = todo.pop(); e = p[-1]["ids"][-1]
            if e == s["ids"][0]:
                q = Polygon([pos[i] for r in p for i in r["ids"][1:]]) if len(p) > 1 else None
                if q and l > 45 and q.is_valid and not q.exterior.is_ccw and 4 * math.pi * q.area / l ** 2 > .9:
                    n += 1; todo = []
                    for r in p: r["ring"] = True
            elif len(p) < 14: todo += [(p + [r], l + ln(r)) for r in out[e] if l + ln(r) < 200 and all(r is not k for k in p)]
    print("  roundabouts by their shape:", n)


def hubs(roads):
    """What lies inside the roundabouts."""
    return list(polygonize([LineString(r["p"]) for r in roads if r["ring"]]))


def graph(c):
    use, pos, ways = defaultdict(int), {}, []
    c.dips, c.banks = under.dips(c.el, c.xy, WAYS, {i: q for q in c.cfg.get("rail_bridges", []) for i in q["ways"]})
    sig = []
    for q in c.el:
        t = q.get("tags", {})
        if q["type"] == "node" and t.get("highway") == "traffic_signals": sig.append(c.xy(q["lat"], q["lon"]))
        if q["type"] != "way" or t.get("highway") not in WAYS or t.get("area") == "yes" or len(q["nodes"]) < 2: continue
        hw, f, b, spd, rank, rev = lanes(t, t["highway"])
        ids = q["nodes"]; pts = [c.xy(g["lat"], g["lon"]) for g in q["geometry"]]
        if rev: ids, pts = ids[::-1], pts[::-1]
        for i, p in zip(ids, pts): pos[i] = p; use[i] += 1
        use[ids[0]] += 1; use[ids[-1]] += 1
        level = int(num(t.get("layer"), 1 if t.get("bridge") not in (None, "no") else 0))
        name = (t.get("name") or t.get("ref") or "").upper(); dip = q["id"] in c.dips
        n = int(num(t.get("lanes"), 0)); nf = int(num(t.get("lanes:forward"), n // 2)); nb = int(num(t.get("lanes:backward"), n // 2))
        turn = (nf, *turns(t, ":forward", nf), nb, *turns(t, ":backward", nb)) if b else (n, *turns(t, "", n), 0, 0, 0)
        told = any(k.startswith(("lanes:forward", "lanes:backward", "turn:lanes")) for k in t)  # somebody has counted each direction
        ways.append(dict(n=n, turn=turn, told=told, mid=0.0, cls=t["highway"], posted=num(t.get("maxspeed")) is not None, ids=ids, hw=hw, f=f, b=b, spd=spd, rank=rank, name=name, bridge=t.get("bridge") not in (None, "no"), level=level,
                         tunnel=t.get("tunnel") not in (None, "no") and not dip, ring=t.get("junction") == "roundabout", dip=(q["id"], pts[0], pts[-1]) if dip else None))
    enter = crossings.read(f"{ROOT}/tools/cities/{c.name}.roads.json").get("entrances", [])  # of plazas and schools, where the city has signals: the first metres are a street with two lanes
    if enter:
        want = {i for q in enter for i in q["nodes"]}; at_ = {i: c.xy(g["lat"], g["lon"]) for q in c.el if q["type"] == "way" and "highway" in q.get("tags", {}) for i, g in zip(q["nodes"], q["geometry"]) if i in want}
        for q in enter:
            ids = [i for i in q["nodes"] if i in at_]
            if len(ids) < len(q["nodes"]) or not any(i in pos for i in ids): print("  no such entrance in the map:", q["x"], q["z"]); continue
            for i in ids: pos[i] = at_[i]; use[i] += 1
            use[ids[0]] += 1; use[ids[-1]] += 1
            ways.append(dict(n=2, turn=(1, 0, 0, 1, 0, 0), told=False, mid=0.0, cls="entrance", posted=True, ids=ids, hw=3.7, f=1, b=1, spd=7, rank=5, name="", bridge=False, level=0, tunnel=False, ring=False, dip=None))
    segs = []
    for w in ways:
        a = 0
        for i in range(1, len(w["ids"])):
            if use[w["ids"][i]] > 1 or i == len(w["ids"]) - 1:
                if w["ids"][a] != w["ids"][i] or i - a > 2: segs.append(dict(w, ids=w["ids"][a:i + 1]))
                a = i
    # closed rings: cut in half
    o = []
    for s in segs:
        if s["ids"][0] == s["ids"][-1]:
            m = len(s["ids"]) // 2; o += [dict(s, ids=s["ids"][:m + 1]), dict(s, ids=s["ids"][m:])]
        else: o.append(s)
    segs = o; circles(segs, pos)
    # join runs through nodes where nothing meets
    key = lambda s: (round(s["hw"], 2), s["f"], s["b"], s["n"], s["name"], s["rank"], s["bridge"], s["tunnel"], s["ring"], s["turn"])
    at = defaultdict(list)
    for s in segs:
        s["ok"] = True
        at[s["ids"][0]].append(s); at[s["ids"][-1]].append(s)
    for n in list(at):
        if len(at[n]) != 2: continue
        a, b = at[n]
        if a is b or not a["ok"] or not b["ok"] or key(a) != key(b): continue
        A, B = a["ids"], b["ids"]
        if A[-1] == n and B[0] == n: ids = A + B[1:]
        elif B[-1] == n and A[0] == n: ids = B + A[1:]
        elif a["b"] == 0 or a["f"] != a["b"] or any(a["turn"][k] for k in (1, 2, 4, 5)): continue
        elif A[-1] == n: ids = A + B[::-1][1:]
        else: ids = A[::-1] + B[1:]
        if ids[0] == ids[-1]: continue
        for s in (a, b):
            s["ok"] = False
            for e in (s["ids"][0], s["ids"][-1]):
                if s in at[e]: at[e].remove(s)
        m = dict(a, ids=ids, ok=True, dip=a["dip"] or b["dip"])
        at[ids[0]].append(m); at[ids[-1]].append(m); segs.append(m)
    segs = [s for s in segs if s["ok"]]
    # junctions closer together than a car is long are one
    rep = {}
    def find(i):
        while rep.get(i, i) != i: i = rep[i]
        return i
    ln = lambda ids: sum(math.dist(pos[a], pos[b]) for a, b in zip(ids, ids[1:]))
    deg = lambda i: len(at[i])
    for s in sorted(segs, key=lambda s: ln(s["ids"])):
        a, b = s["ids"][0], s["ids"][-1]
        if ln(s["ids"]) < 9 and not s["bridge"] and find(a) != find(b) and deg(a) > 1 and deg(b) > 1:
            rep[find(a)] = find(b); s["ok"] = False
    group = defaultdict(list)
    for i in list(rep) + list(set(rep.values())): group[find(i)].append(i)
    for r, l in group.items():
        l = set(l); p = tuple(sum(pos[i][k] for i in l) / len(l) for k in (0, 1))
        for i in l: pos[i] = p
    segs = [s for s in segs if s["ok"]]
    # largest connected piece only: nobody can leave the others
    par = {}
    def top(i):
        while par.setdefault(i, i) != i: par[i] = par[par[i]]; i = par[i]
        return i
    for s in segs: par[top(find(s["ids"][0]))] = top(find(s["ids"][-1]))
    size = defaultdict(int)
    for s in segs: size[top(find(s["ids"][0]))] += 1
    big = max(size, key=size.get)
    segs = [s for s in segs if top(find(s["ids"][0])) == big]
    nid, nodes, roads = {}, [], []
    B = box(c.x0 + 2, c.z0 + 2, c.x0 + c.nx * T - 2, c.z0 + c.nz * T - 2)
    def node(i):
        i = find(i)
        if i not in nid: nid[i] = len(nodes); nodes.append([pos[i][0], 0.0, pos[i][1], 0, 0.0, 0.0])
        return nid[i]
    for s in segs:
        p = [pos[i] for i in s["ids"]]
        l = LineString(p)
        if not B.contains(l):
            m = B.intersection(l)
            if m.is_empty: continue
            m = max(getattr(m, "geoms", [m]), key=lambda g: g.length)
            if m.geom_type != "LineString" or m.length < 15: continue
            p2 = list(m.coords)
            for e, k in ((0, 0), (-1, -1)):
                if math.dist(p2[e], p[k]) > .5:
                    s["ids"] = list(s["ids"]); s["ids"][k] = ("cut", s["ids"][k], len(roads), k); pos[s["ids"][k]] = p2[e]
            p = p2
        q = [p[0]]
        for v in p[1:-1]:
            if math.dist(v, q[-1]) > 1.5: q.append(v)
        while len(q) > 1 and math.dist(q[-1], p[-1]) < 1.5: q.pop()
        q.append(p[-1])
        q = list(LineString(q).simplify(.25).coords)
        a, b = node(s["ids"][0]), node(s["ids"][-1])
        if a == b and LineString(q).length < 40: continue
        roads.append(dict(s, p=q, n0=a, n1=b, h=[0.0] * len(q)))
    roads = survey.join(roads)
    at = defaultdict(set)
    for r in roads: at[r["n0"]].add(r["name"]); at[r["n1"]].add(r["name"])
    for r in roads:  # a half of a road where somebody forgot the name and only its number is left
        k = sorted(n for n in at[r["n0"]] & at[r["n1"]] if not n.isdigit() and n)
        if r["name"].isdigit() and not r["ring"] and len(k) == 1: r["name"] = k[0]
    crossings.one(nodes, roads, crossings.read(f"{ROOT}/tools/cities/{c.name}.roads.json"))
    # signals: OSM marks stop lines or crossing points; the junctions near one get it, and one clock for the group
    if sig:
        d = defaultdict(int)
        for r in roads: d[r["n0"]] += 1; d[r["n1"]] += 1
        tree = STRtree([Point(p) for p in sig])
        J = [i for i in range(len(nodes)) if d[i] >= 3]
        hot = [i for i in J if len(tree.query(Point(nodes[i][0], nodes[i][2]).buffer(24), predicate="intersects"))]
        ht = STRtree([Point(nodes[i][0], nodes[i][2]) for i in hot])
        for i in hot:
            g = [hot[k] for k in ht.query(Point(nodes[i][0], nodes[i][2]).buffer(38), predicate="intersects")]
            nodes[i][3] = 1
            nodes[i][4] = sum(nodes[k][0] for k in g) / len(g); nodes[i][5] = sum(nodes[k][2] for k in g) / len(g)
    crossings.approaches(nodes, roads, crossings.read(f"{ROOT}/tools/cities/{c.name}.crossings.json"))
    # where somebody mapped the lanes to turn from, the count of lanes beside them is no guess either
    mapped = {(r["name"], n) for r in roads if any(r["turn"][k] for k in (1, 2, 4, 5)) for n in (r["n0"], r["n1"])}
    for _ in range(3): mapped |= {(r["name"], n) for r in roads if r["n"] and ((r["name"], r["n0"]) in mapped or (r["name"], r["n1"]) in mapped) for n in (r["n0"], r["n1"])}
    for r in roads: r["sure"] = bool(r["n"] and r["name"] and (r["name"], r["n0"]) in mapped and (r["name"], r["n1"]) in mapped)
    whole, small = survey.asphalt([[c.xy(*p) for p in l] for _, l in opened(c.name, "road")])
    if whole:
        lim = [(LineString([c.xy(*p) for p in l]), t["MaxSpeed"]) for t, l in opened(c.name, "speed") if t.get("MaxSpeed") and len(l) > 1]
        survey.survey(nodes, roads, whole, [(LineString([c.xy(*p) for p in l]), t["VolumeCount"]) for t, l in opened(c.name, "volume") if t.get("VolumeCount") and len(l) > 1])
        crossings.between(nodes, roads, crossings.read(f"{ROOT}/tools/cities/{c.name}.roads.json")); crossings.cuts(nodes, roads, survey.lay); crossings.exits(nodes, roads); bikes.lay(nodes, roads, crossings.read(f"{ROOT}/tools/cities/{c.name}.bikes.json"), c.xy, [[c.xy(g["lat"], g["lon"]) for g in q["geometry"]] for q in c.el if q["type"] == "way" and (q.get("tags", {}).get("highway") == "cycleway" or q.get("tags", {}).get("bicycle") == "designated" and q["tags"].get("highway") in ("path", "footway"))], crossings.divide); survey.grows(nodes, roads); crossings.faults(nodes, roads, survey.half, 60 if os.environ.get("FAULTS") else 5)
        pads(c, roads); lt = STRtree([l for l, _ in lim])
        for r in roads:  # posted by the city where OpenStreetMap has no sign
            if r["posted"] or r["rank"] < 2: continue
            l = LineString(r["p"]); P = [l.interpolate(f, normalized=True).buffer(7) for f in (.3, .5, .7)]
            k = [set(lt.query(p, predicate="intersects")) for p in P]; k = k[0] & k[1] & k[2]
            if k: r["spd"] = max(8, lim[min(k)][1] / 3.6 * .97); r["posted"] = True
        c.asphalt = survey.surface(whole, small)
    else: c.asphalt = []
    for r in roads:  # what survives of it: high bits of the two counts in the pack
        nf, lf, rf, nb, lb, rb = r["turn"]; mine = r["mid"] > 2.5; bits = []
        for n, l, q, k in ((nf, lf, rf, r["f"]), (nb, lb, rb, r["b"])):
            bay = mine and l == 1 and n == k + 1
            if not bay and n != k: l = q = 0
            bits.append((0 if bay else l) << 3 | q << 5 | bay << 7)
        r["bits"] = bits
    heights(c, nodes, roads)
    c.bulbs = survey.bulbs(roads, STRtree(c.asphalt), small)
    c.isles = survey.islands(nodes, roads, small, c.bulbs) if whole else []  # after the halves of a street in a cut were moved apart for its piers
    dug = [LineString(r["p"]).buffer(r["hw"]) for r in roads if r.get("works")]
    if dug: c.isles = [g for g in c.isles if not any(b.intersects(g) and b.intersection(g).area > .5 * g.area for b in dug)]  # the median they are building there
    return nodes, roads


def pads(c, roads):
    """Bus stops stand where the lanes end (townStops() in src/map.h), so where a road has a paved shoulder a piece of pavement takes its place there."""
    l = [r for r in roads if r["rank"] >= 2 and not r["bridge"] and not r["tunnel"]]; L = [LineString(r["p"]) for r in l]; t = STRtree(L)
    for q in c.el:
        if q["type"] != "node" or q.get("tags", {}).get("highway") != "bus_stop": continue
        p = Point(c.xy(q["lat"], q["lon"])); i = min(t.query(p.buffer(30)), key=lambda i: L[i].distance(p) - l[i]["hw"], default=None)
        if i is None or not l[i].get("edge"): continue
        r, g = l[i], L[i]; s = g.project(p); a, b = max(0, s - 9), min(g.length, s + 9)
        if b - a < 4: continue
        o = shapely.ops.substring(g, a, b).buffer(r["hw"] + r["edge"] + .4, cap_style=2); o = o.difference(g.buffer(r["hw"]))
        r.setdefault("pads", []).extend(k for k in getattr(o, "geoms", [o]) if k.distance(p) < 5 and k.area > 1 and k.distance(p) == min(v.distance(p) for v in getattr(o, "geoms", [o])))


def heights(c, nodes, roads):
    """The ground fitted to the roads, and bridges over other roads with the ways up to them. Bridges over water are part of the ground."""
    L = [LineString(r["p"]) for r in roads]
    tree = STRtree(L)
    over = defaultdict(list)
    for i, r in enumerate(roads):
        if not r["bridge"]: continue
        for k in tree.query(L[i], predicate="crosses"):
            o = roads[k]
            if k != i and {o["n0"], o["n1"]}.isdisjoint({r["n0"], r["n1"]}) and o["level"] < r["level"]: over[i].append(k)
    c.rail = R = railway.Rails([(q["id"], [c.xy(g["lat"], g["lon"]) for g in q["geometry"]], q["tags"]) for q in c.el if q["type"] == "way" and q.get("tags", {}).get("railway") in ("rail", "light_rail") and len(q["geometry"]) > 1], {i: q for q in c.cfg.get("rail_bridges", []) for i in q["ways"]}, c.banks)
    known = {i: q for q in c.cfg.get("rail_bridges", []) for i in q["ways"]}; c.cuts = under.plan(nodes, roads, R, lambda i: known.get(i, {}))
    L = [LineString(r["p"]) for r in roads]  # some have moved aside
    R.meet(roads, L, c.cuts); c.bores = under.bores(R, roads, known)
    for i in R.over: over[i]  # these roads are raised as well
    p = f"{ROOT}/tools/cities/{c.name}.levels.json"; q = json.load(open(p)) if os.path.exists(p) else []  # surveyed where tracks cross on a bridge, see tools/city_levels.py
    c.walls = [under.Wall(q) for q in c.cfg.get("walls", [])]
    c.land.lay(nodes, roads, over, R, c.cuts, c.bores, hills.Levels(q, c.cfg.get("levels_zero", 0)), c.walls)
    c.land.decks(nodes, roads, over, R)
    for q in c.cuts: q.sink(c.land.at, roads)
    R.lay(c.land.at, roads, c.bores)
    c.low = []  # what lies on the ground: of a raised road only its ends
    for r in roads:
        if max(r["h"]) < .03: r["h"] = [0.0] * len(r["p"]); c.low.append(r); continue
        run = []
        for p, h in [*zip(r["p"], r["h"]), (None, 9)]:
            if h < .3: run.append(p); continue
            if len(run) > 1: c.low.append(dict(r, p=run, h=[0.0] * len(run), grow={}))
            run = []


# ---- areas ----
def creek(c, q):  # how wide it is: a laser sees the channel, in high grass more than there is
    t = q["tags"]; w = c.banked["wide"].get(str(q["id"]), 16) / 10
    return num(t.get("width")) or {"river": 14, "canal": 8}.get(t["waterway"]) or (min(max(w * .8, 2.4), 9) if t.get("name") else min(max(w * .6, 1.2), 2.6))


def areas(c):
    A = defaultdict(list)
    lu = []
    for q in c.el:
        if q["type"] == "node": continue
        t = q.get("tags", {})
        if "building" in t: continue
        hw = t.get("highway")
        if q["type"] == "way" and hw in ("service", "footway", "cycleway", "path", "pedestrian", "track", "steps") and t.get("tunnel") in (None, "no"):
            p = [c.xy(g["lat"], g["lon"]) for g in q["geometry"]]
            if t.get("area") == "yes":
                g = geom(c, q)
                if g: A["paved" if hw != "service" else "lot"].append(g)
                continue
            if t.get("service") == "parking_aisle": A["aisle"].append(LineString(p))
            if hw == "service": A["service"].append((LineString(p), 1.7 if t.get("service") == "driveway" else 3.0))
            elif hw == "track": A["dirt"].append((LineString(p), 1.5))
            elif t.get("footway") != "crossing": A["path"].append((LineString(p), 1.5 if hw in ("cycleway", "path") else .95, t.get("footway") == "sidewalk"))
            continue
        if q["type"] == "way" and t.get("railway") in ("rail", "light_rail"): continue
        if q["type"] == "way" and t.get("waterway") in ("river", "stream", "canal") and t.get("tunnel") in (None, "no"):
            w = creek(c, q)
            A["stream"].append((LineString([c.xy(g["lat"], g["lon"]) for g in q["geometry"]]), w)); continue
        if q["type"] == "way" and t.get("aeroway") in ("runway", "taxiway") and q["nodes"][0] != q["nodes"][-1]:
            A["lot"].append(LineString([c.xy(g["lat"], g["lon"]) for g in q["geometry"]]).buffer(22 if t["aeroway"] == "runway" else 9, cap_style=2)); continue
        k = None
        l, n, le = t.get("landuse"), t.get("natural"), t.get("leisure")
        if n == "water" or t.get("waterway") == "riverbank" or l in ("reservoir", "basin"): k = "water"
        elif n in ("wood", "scrub") or l == "forest": k = "wood"
        elif n in ("sand", "beach"): k = "sand"
        elif t.get("amenity") == "parking" and t.get("parking") not in ("underground", "multi-storey"): k = "rough" if t.get("surface") in ("unpaved", "gravel", "fine_gravel", "compacted", "dirt", "earth", "ground", "grass") else "lot"  # no asphalt and no lines where the map says so
        elif t.get("aeroway") in ("apron", "runway", "taxiway"): k = "lot"
        elif le == "pitch" and set(t.get("sport", "").split(";")) & {"skateboard", "bmx", "basketball", "tennis", "pickleball"}: k = "paved"  # a pitch is grass underfoot
        elif le in ("pitch", "track"): k = "pitch"
        elif l in ("farmland", "orchard", "farmyard", "greenhouse_horticulture"): k = "farm"
        elif l in ("retail", "commercial", "industrial", "residential", "construction", "brownfield", "greenfield", "garages") or t.get("amenity") in ("school", "university", "college", "hospital"): k = "use"
        elif le in ("park", "garden", "golf_course", "nature_reserve", "playground") or l in ("grass", "cemetery", "recreation_ground", "meadow", "village_green"): k = "green"
        if not k: continue
        g = geom(c, q)
        if g is None: continue
        if k == "use":
            u = l if l in ("retail", "commercial", "industrial", "residential") else "waste" if l in ("construction", "brownfield", "greenfield") else "civic" if t.get("amenity") else "industrial"
            lu.append((g, u))
        elif k == "green": A["green"].append(g); A["park" if le in ("park", "nature_reserve") else "lawn"].append(g)
        else: A[k].append(g)
        if t.get("amenity") == "parking" and k == "lot": A["stalls"].append(g)
    for q in c.courts: A["paved"].append(Polygon(q["pad"]).buffer(0))
    for q in c.cfg.get("plazas", []): A["paved"].append(Polygon(q["ring"]))
    for q in c.cfg.get("parking_lots", []):
        if "ring" in q: A["lot"].append(Polygon(q["ring"]))
    c.lu = lu; c.waste = [g for g, u in lu if u == "waste"]; c.dug = [LineString([c.xy(g["lat"], g["lon"]) for g in q["geometry"]]) for q in c.el if q["type"] == "way" and len(q.get("geometry", [])) > 1 and (q.get("tags", {}).get("highway") == "construction" or q.get("tags", {}).get("building") == "construction")]; c.parking = A["stalls"]; c.schools = [g for g in (geom(c, q) for q in c.el if q["type"] != "node" and q.get("tags", {}).get("amenity") in ("school", "kindergarten") and "building" not in q["tags"]) if g is not None]
    c.oval = oval(c, A)
    return A


def oval(c, A):
    """The grounds of a race track (tools/city_speedway.py): what is paved, what is gravel, and where neither trees nor fences may stand. Its heights go into the text of the pack, see src/speedway.h."""
    p = f"{ROOT}/tools/cities/{c.name}.speedway.json"
    if not os.path.exists(p):
        if c.cfg.get("speedway_drives"): sys.exit(f"{p} is missing: run tools/city_speedway.py first, or the pack loses its race track")
        return None
    with open(p) as f: q = json.load(f)
    if not box(c.x0, c.z0, c.x0 + c.nx * T, c.z0 + c.nz * T).contains(box(*q["box"])): sys.exit(f"the race track lies outside this pack: citydata/{c.name} lacks the strip it stands on, see llm-wiki/speedway.md")
    W = Polygon(q["wall"]); G_ = unary_union([Polygon(g).buffer(0) for g in q["gravel"]]); pave = less(W.buffer(.2), unary_union([Polygon(g).buffer(0) for g in q["island"]])); ids = set(c.cfg.get("speedway_drives", [])); way = []
    for e in c.el:  # its own drives are gravel
        if e["id"] in ids and e["type"] == "way": way.append(LineString([c.xy(g["lat"], g["lon"]) for g in e["geometry"]]))
    if way: far = [k for k in A["service"] if any(k[0].equals(l) for l in way)]; A["service"] = [k for k in A["service"] if k not in far]
    A["paved"].append(Polygon(q["plaza"]).buffer(0))
    return {"slab": cut(Polygon(q["concrete"]).buffer(0), pave), "pave": pave, "gravel": less(unary_union([G_] + [l.buffer(2.7) for l in way]), pave), "wall": W, "bare": unary_union([W.buffer(9), Polygon(q["plaza"]).buffer(5), Polygon([W.exterior.interpolate(W.exterior.project(Point(x, z))).coords[0] for x, z in q["plaza"]] + q["plaza"][::-1]).convex_hull])}


def medians(c, A):
    """Grass with trees between the rows of a parking lot, where somebody looked: no stall and no parked car on it. And drives that are bare earth."""
    for q in c.cfg.get("earth", []):
        r = Polygon(q["ring"]); on = [g for g in A["lot"] if g.intersects(r)]; A["lot"] = [g for g in A["lot"] if not g.intersects(r)] + [p for g in on for p in polys(less(g, r))]; A["earth"] += [p for g in on for p in polys(cut(g, r))]
    m = [Polygon(q["ring"]) for q in c.cfg.get("medians", [])]
    if not m: return
    t = STRtree(m)
    for k, room in (("lot", 0), ("stalls", .3)): A[k] = [p for g in A[k] for p in (polys(less(g, unary_union([m[i].buffer(room) for i in t.query(g)]))) if len(t.query(g, predicate="intersects")) else [g])]
    A["green"] += m


def grounds(c, A, B, roads):
    """The land of plants, plazas and what lies waste, none of which is one slab: asphalt where the city drew a yard, close round the halls elsewhere, and grass. What somebody marks as construction is mostly
    a field for years: bare earth only along the streets being built in it or laid already for houses to come, and the fence of the site round that."""
    core = 1000 * c.cfg.get("core_km", .8); far = lambda g: g.representative_point().distance(Point(0, 0)) > core
    plant = [g for g, u in c.lu if u == "industrial"]; shop = [g for g, u in c.lu if u in ("retail", "commercial") and far(g)]; line = lambda k, n=2: [LineString([c.xy(*p) for p in l]) for _, l in opened(c.name, k) if len(l) >= n]
    halls = [b[0] for b in B if b[10] <= 0]; ht = STRtree(halls); A["earth"], A["grove"], A["front"], c.sites = [], [], [], []
    edge = line("lotedge"); yard, lane = [], []
    gone = [k for k in ("lotedge", "lotmark", "wild") if k in c.cfg.get("open", {}) and not os.path.exists(f"{ROOT}/citydata/{c.name}/open/{k}.json")]
    if gone: sys.exit(f"citydata/{c.name}/open lacks {', '.join(gone)}: industrial land would lose its yards or trees. First: python3 -I tools/city_open.py {c.name} {' '.join(gone)}")
    if edge: yard, lane = yards.lay(plant + shop + c.waste, {"edge": edge, "drive": line("drive"), "mark": [Point(c.xy(*l[0])) for _, l in opened(c.name, "lotmark")], "house": halls, "street": c.asphalt, "rail": [LineString(c.rail.xy[w["n"]]) for w in c.rail.way if not w["tunnel"]]}, lambda: Pool(CORES))
    had = STRtree(A["lot"]); share = lambda g: sum(A["lot"][i].intersection(g).area for i in had.query(g, predicate="intersects")) / g.area
    park = [g for g in yard if 300 < g.area < 9000 and share(g) < .3 and len(ht.query(g, predicate="dwithin", distance=25))]; yt = STRtree(yard + lane + A["lot"])
    def close(g, bare, drawn): on = [halls[i] for i in ht.query(g, predicate="intersects")]; return list(polys(cut(yards.apron(on, [drawn if len(yt.query(h, predicate="dwithin", distance=6)) else bare for h in on]), g)))
    round_ = [k for g in plant for k in close(g, 14, 4)]; A["front"] = [k for g in shop for k in close(g, 12, 4)]
    A["stalls"] += park; A["lot"] += yard + lane + round_
    st = STRtree(c.dug) if c.dug else None; laid = [LineString(r["p"]) for r in roads if r["cls"] in ("residential", "unclassified", "tertiary") and not r["bridge"]]; lt = STRtree(laid)
    for g in c.waste:
        on = [(c.dug[i], 16) for i in st.query(g, predicate="intersects")] if st else []
        on += [(laid[i], 60) for i in lt.query(g, predicate="intersects") if laid[i].intersection(g.buffer(-8)).length > 40]  # not the one that only passes by
        if not on: continue
        e = cut(unary_union([l.buffer(w) for l, w in on]).buffer(14).buffer(-14), g.buffer(-3)); e = less(e, unary_union([halls[i].buffer(9) for i in ht.query(e, predicate="intersects")])); A["earth"] += list(polys(e))
        if g.area < 80000: c.sites += [LineString(q.exterior.coords) for q in polys(g.buffer(-1.5))]
    wt = STRtree(plant + shop + c.waste); wild = [Polygon(l.coords) for l in line("wild", 4)]; A["grove"] = [w if w.is_valid else w.buffer(0) for w in wild if len(wt.query(w, predicate="intersects"))]
    ha = lambda l: f"{sum(g.area for g in l) / 1e4:.0f} ha"
    print(f"  land of plants {ha(plant)}, of plazas {ha(shop)}: {len(yard)} yards {ha(yard)}, drives {ha(lane)}, round halls {ha(round_)}; waste {len(c.waste)} areas {ha(c.waste)}, earth {ha(A['earth'])}, {len(c.sites)} fenced; {len(park)} more parking lots, {len(A['grove'])} groves", flush=True)


def garage_levels(c, B, plan):
    """A door too far above or below the drive would be a window in townStyled. Plan a parking space instead."""
    for i, q in plan.items():
        if not q["garage"] or B[i][1] & 63 != HOUSE: continue
        b = B[i]; rec = c.plan[id(b)]
        a, u, out, _ = houses.frame(list(b[0].exterior.coords)[:-1], rec[2])
        p = a + u * (.1 * rec[3] + .05 * rec[4]) + out * .3
        if abs(c.land.at(*p) - c.base[b[8:10]]) < .48:
            # On a recessed garage the next wing can block the way in.
            f, v, n, _ = houses.frame(list(b[0].exterior.coords)[:-1], b[6])
            x, z, _ = q["drive"]
            start = f + v * x + n * z
            if not b[0].intersects(LineString([start + n * .35, start + n * 16]).buffer(1.05, cap_style=2)): continue
        q["garage"] = None
        c.plan[id(b)] = houses.bare(rec)


def driveways(B, roads, A, plan={}, bulbs=()):
    """A strip to a garage, past a house or to a parking space. Return changes to the plan, None where there is no way in."""
    walks_ = STRtree([LineString(p) for _, p in walks.layer(G, G.name, "sidewalk")]) if plan else None
    way = [r for r in roads if r["rank"] >= 2 and not r["bridge"] and not r["tunnel"]]; street = [LineString(r["p"]).buffer(r["hw"], quad_segs=4) for r in way]
    # A drive ends at the near lip of a turning circle.
    street.extend(q.ground for q in bulbs if q.ground is not None)
    st = STRtree(street)
    over = STRtree([LineString(r["p"]) for r in roads if r["rank"] < 2 or r["bridge"] or r["tunnel"]]); bt = STRtree([b[0] for b in B]); paths = STRtree([l for l, _ in A["service"]]); o = []; other = {}; why = Counter()
    for i, b in enumerate(B):
        if b[1] & 63 != HOUSE or b[10]: continue
        P = b[0].exterior.coords; e = b[6]
        if e + 1 >= len(P): continue
        s, t = np.array(P[e + 1]), np.array(P[e]); w = math.dist(s, t)  # seen from the street the wall goes from s to t
        if w < 3:
            if plan.get(i, {}).get("garage"): other[i] = None
            continue
        u = (t - s) / w; out = np.array([-u[1], u[0]])
        if b[0].contains(Point((s + t) / 2 + out * .3)): out = -out
        g = garage(b); known = plan.get(i); beside = [(w + 1.9, 0, 1.35, -6), (-1.9, 0, 1.35, -6)]
        bare = known and not known["drive"] and not known["drawn"]  # the city's map ends before this house: it has a drive all the same
        if bare: known = None
        elif known and not known["drive"]: why["none on the city's map"] += 1; continue
        pad = known and not known["garage"]
        if pad:
            x, z, h = known["drive"]; h = max(1.2, h)
            # A narrow side drive often overlaps a measured wall by a few hand spans.
            along = (np.array(P) - s) @ u
            beside = sorted([(along.min() - 1.55, 0, 1.3, -6), (along.max() + 1.55, 0, 1.3, -6)], key=lambda q: abs(q[0] - x))
            tries = [(x, z, h, 0)]
            if h > 1.35: tries.append((x, z, 1.3, 0))
            if abs(beside[0][0] - x) < 1.7: tries.insert(0, beside.pop(0))
            if z < -3: tries.append((x, z, min(h, 1.3), 5.8))
            tries.extend(beside)
        elif known:
            x, z, h = known["drive"]
            tries = [(x, z, h, 0), (x, z, known["garage"][2] / 2 + .05, 0)]
        elif bare: tries = beside
        else: tries = [(.7 + g / 2, 0, 2.6 if g > 3 and b[1] >> 6 == NEW else g / 2 + .05, .1)] if g else beside
        for n, (x, z, half, back) in enumerate(tries):
            at = s + u * x + out * z; ray = LineString([at, at + out * (56 if known else 80 if bare else 34)]); far = 1e9
            for k in st.query(ray, predicate="intersects"): far = min(far, ray.intersection(street[k]).distance(Point(at)))
            if far > 1e8: bad = "no street before it"; continue
            if not 4 < far < (56 if known else 75 if bare else 26): bad = "too near or far"; continue
            if len(over.query(LineString([at, at + out * far]), predicate="intersects")): bad = "a highway or a bridge between"; continue
            if pad or bare or not known and not g:
                # Leave lawn before the foremost wall, including a bay beside the old centre line.
                space = LineString([at + out * (back - 1.2), at + out * far]).buffer(max(1.45, half + .12), cap_style=2)
                wall = shapely.get_coordinates(b[0].intersection(space))
                if len(wall):
                    if not known: bad = "a house in the way"; continue
                    front = ((wall - at) @ out).max()
                    end = far - .45
                    line = LineString([at + out * front, at + out * far])
                    for j in walks_.query(line, predicate="intersects"):
                        end = min(end, front + Point(line.coords[0]).distance(walks_.geometries[j]) - .95)
                    back = max(back, front + min(1.15, max(.65, end - front - 5)))
                    if end - back < 4.35: bad = "no room to park"; continue
            if back >= far: bad = "too near or far"; continue
            # A wing can hide even a garage picked by the old rule.
            if not pad and not bare and b[0].intersects(LineString([at + out * (back + .35), at + out * (far + .5)]).buffer(1.05, cap_style=2)):
                bad = "a house in the way"; continue
            l = LineString([at + out * back, at + out * (far + .5)]); strip = l.buffer(half + .1, cap_style=2)
            if known: strip = strip.buffer(-min(.55, half - .9))  # as mapped, two of them may share a strip and run along a wall
            if any(j != i for j in bt.query(strip, predicate="intersects")): bad = "a house in the way"; continue
            hit = paths.query(strip, predicate="intersects")
            if len(hit):
                if not known or pad:
                    if pad: other.setdefault(i, (x, z + back, half))
                    bad = "a lane is there already"; continue
                # A shared lane may turn across the garden well short of the garage.
                start = Point(l.coords[0])
                lane = unary_union([A["service"][k][0].buffer(A["service"][k][1], cap_style=2) for k in hit])
                join = l.intersection(lane)
                if not join.is_empty:
                    gap = start.distance(join)
                    if gap < .25: bad = "a lane is there already"; break
                    l = shapely.ops.substring(l, 0, gap + 1)
            o.append((l, half))
            if pad or bare:
                other[i] = (x, z + back, half)
                bad = "beside the house" if back < 0 else "parking space" if back > 0 else "as mapped"
            else:
                bad = "by the old rule" if not known else "narrower" if n else "as mapped"
                if known and n: other[i] = (x, z, half)
            break
        else:
            if known and bad != "a lane is there already" and i not in other: other[i] = None
        why[bad] += 1
    A["service"] += o; print(f"  {len(o)} driveways;", dict(why.most_common())); return other


# ---- buildings ----
ONE = None  # set before the workers fork


def work(part): return ONE(part)


def missing_houses(c, A, built, use, streets, kerb, walks_):
    """Recent closed outlines from the city on empty residential frontages. Open lines may belong to several houses."""
    if use is None or not len(streets): return
    bounds = box(c.x0, c.z0, c.x0 + c.nx * T, c.z0 + c.nz * T)
    keep = [Point(p).buffer(3) for p in c.cfg.get("fill", {}).get("drop", [])] + c.removed
    keep += [g for k in ("green", "lot", "rough", "paved", "pitch", "water", "wood") for g in A[k]]
    keep += [l for l, *_ in A["service"] + A["path"]] + c.asphalt
    keep += [l for l, w in walks_]
    occupied = STRtree(keep); added = []
    for t, line in opened(c.name, "built"):
        if (t.get("Year") or 0) < 2020 or len(line) < 4 or line[0] != line[-1]: continue
        g = Polygon([c.xy(*p) for p in line])
        if not 85 <= g.area <= 400 or not g.is_valid or not bounds.contains(g): continue
        if len(built.query(g, predicate="dwithin", distance=.3)): continue
        land = {c.lu[i][1] for i in use.query(g.centroid, predicate="within")}
        if land != {"residential"} or g.area < .6 * g.minimum_rotated_rectangle.area: continue
        if not len(streets.query(g, predicate="dwithin", distance=23)) or len(kerb.query(g, predicate="intersects")): continue
        if len(occupied.query(g, predicate="dwithin", distance=1)) or any(g.distance(p) < .3 for p in added): continue
        added.append(g)
        x, z = g.centroid.coords[0]
        # A stable seed by position, separate from the map and the houses from fill().
        i = -10**14 - round(x * 10) * 1000000 - round(z * 10)
        yield {"type": "way", "id": i, "tags": {"building": "house"}, "nodes": [*range(len(line) - 1), 0],
               "geometry": [{"lat": a, "lon": b} for a, b in line]}


def setback(g, walks_):
    """Take the surveyed sidewalk out of a ground floor only where it skirts the building."""
    hit = walks_.query(g, predicate="intersects")
    if not len(hit): return g
    keep = max(polys(less(g, unary_union(walks_.geometries[hit]))), key=lambda p: p.area, default=None)
    if keep is None or keep.area < .8 * g.area or g.area - keep.area < .1 or keep.interiors: return g
    # A slight bend in the survey can divide a straight shop wall into bays too short for the front.
    p = keep.simplify(.3)
    if not keep.buffer(.12).covers(p): p = keep.simplify(.12)
    return orient(p, 1) if len(p.exterior.coords) <= 256 else g


def buildings(c, roads, A, roofs):
    B = []
    spec = {q["id"]: q for q in c.cfg.get("buildings", []) if "id" in q}
    placed = [(Point(c.xy(*q["at"])), q) for q in c.cfg.get("buildings", []) if "at" in q]
    use = STRtree([g for g, _ in c.lu]) if c.lu else None; learn = STRtree(c.schools)
    named = [r for r in roads if r["rank"] >= 2]
    lines = [LineString(r["p"]) for r in named]
    rt = STRtree(lines)
    core = 1000 * c.cfg.get("core_km", .8)
    # Nothing stands in the street: outlines and road widths are both a little off, and some buildings bridge a road. What lies on it is cut away.
    street = [r for r in c.low if not r["tunnel"] and not r["bridge"]]
    kerb = [survey.strip(r, 1, cap_style=2, quad_segs=3) for r in street]
    legs = defaultdict(list)  # over a junction traffic takes the short way from street to street
    for r in street:
        for n, p in ((r["n0"], r["p"]), (r["n1"], r["p"][::-1])): legs[n].append((LineString(p), r["hw"]))
    for v in legs.values():
        if len(v) < 2: kerb.append(Point(v[0][0].coords[0]).buffer(v[0][1] + 3.5)); continue  # they turn round there
        reach = max(w for _, w in v) + 4
        bit = [shapely.ops.substring(l, 0, min(l.length, reach)).buffer(w, cap_style=2, quad_segs=2) for l, w in v]
        # The ground runs of a raised road inherit both node numbers. An end halfway along it is no part of the junction.
        kerb.append(unary_union([bit[i].union(bit[j]).convex_hull for i in range(len(bit)) for j in range(i)
                                 if math.dist(v[i][0].coords[0], v[j][0].coords[0]) <= reach]))
    kerb.extend(b.ground for b in c.bulbs.values() if b.ground is not None)
    kerb.extend(Point(c.xy(q["lat"], q["lon"])).buffer(9) for q in c.el if q["type"] == "node" and q.get("tags", {}).get("highway") == "turning_circle")
    kt = STRtree(kerb)
    walks_ = [(LineString(p), .65 if t.get("Width") == "< 1.5m" else .85) for t, p in walks.layer(c, c.name, "sidewalk")]
    paving = STRtree([l.buffer(w + .15, quad_segs=3) for l, w in walks_])
    mid = [LineString(r["p"]) for r in street]; mt = STRtree(mid); wide = STRtree(c.asphalt)
    lane = [(l, w) for l, w in c.lanes if l.length > 12]
    lt = STRtree([l for l, _ in lane])
    yard = [LineString([c.xy(*p) for p in l]) for w in ("fence", "wall") for _, l in opened(c.name, w) if len(l) > 1]; yt = STRtree(yard)
    def off(g, garage):
        k = kt.query(g, predicate="intersects")
        z = [kerb[i] for i in k]
        for i in wide.query(g, predicate="intersects"):  # and the asphalt as surveyed, as far out as tile() draws it
            z.append(c.asphalt[i].intersection(g).intersection(unary_union([mid[j].buffer(street[j]["hw"] + 9, cap_style=2) for j in mt.query(g.buffer(20)) if street[j]["rank"] >= 2])))
        if not garage:  # a lane that comes out again on the other side; one that ends inside is a loading dock or the way down to the cars
            for i in lt.query(g.buffer(3.2), predicate="intersects"):
                l, w = lane[i]
                if any(g.contains(Point(e)) for e in (l.coords[0], l.coords[-1])): continue
                # A drive beside the wall needs room for a car. Its guessed full width can take half a house.
                width = w + .3 if l.intersects(g) else 1.5
                if l.distance(g) >= width: continue
                q = l.buffer(width, cap_style=2, quad_segs=2)
                if q.intersection(g).area < .3 * g.area: z.append(q)
        if not z: return list(getattr(g, "geoms", [g])), 0
        o = less(g, unary_union(z)); a = g.area
        o = [p for p in getattr(o, "geoms", [o]) if p.geom_type == "Polygon" and p.area > max(9, .08 * a) and p.buffer(-1).area > 0]
        return (o if sum(p.area for p in o) > .35 * a else []), a - sum(p.area for p in o)
    poi = []
    for q in c.el:
        t = q.get("tags", {})
        if q["type"] == "node" and ("shop" in t or t.get("amenity") in ("restaurant", "bar", "pub", "cafe", "fast_food", "bank", "pharmacy", "theatre", "cinema")):
            poi.append(Point(c.xy(q["lat"], q["lon"])))
    pt = STRtree(poi) if poi else None
    # the building a police station's marker lies in or next to
    law = {}
    solid = [(q, g) for q in c.el if q["type"] != "node" and q.get("tags", {}).get("building", "no") != "no" for g in [geom(c, q)] if g]
    st = STRtree([g for _, g in solid])
    # The lidar fill can include a second copy of a mapped building or of a wing drawn by hand.
    wings = STRtree([Polygon(p["poly"]).buffer(0) for v in spec.values() for p in v.get("parts", []) if p.get("y") == 0 and "poly" in p])
    for q in c.el:
        amenity = q.get("tags", {}).get("amenity")
        if amenity not in ("police", "fuel"): continue
        m = Point(c.xy(q["lat"], q["lon"])) if q["type"] == "node" else geom(c, q)
        if m is None: continue
        if amenity == "fuel":
            # A plain rectangle centred on the pumps is their roof. A shop attached to it changes the shape.
            for i in st.query(m.centroid, predicate="within"):
                b, g = solid[i]
                if b["tags"] != {"building": "yes"} or not 70 <= g.area <= 320: continue
                if g.centroid.distance(m.centroid) < 2.5 and g.area > .94 * g.minimum_rotated_rectangle.area:
                    spec.setdefault(b["id"], {"kind": "canopy", "h": 6, "floors": 1})
            continue
        near = [k for k in st.query(m.buffer(60)) if solid[k][1].area > 180]
        if near:
            k = min(near, key=lambda k: solid[k][1].distance(m) - min(solid[k][1].area, 3000) * .004)
            law[solid[k][0]["id"]] = q["tags"].get("name", ""); print("  police:", q["tags"].get("name"), f"{solid[k][1].area:.0f} m2, {solid[k][1].distance(m):.0f} m off")
    global ONE
    def one(some):
        B = []
        for q in some:
            t = q.get("tags", {})
            if q["type"] == "node" or t.get("building", "no") in ("no", "bridge"): continue
            g = geom(c, q)
            if g is None: continue
            known = spec.get(q["id"], {})
            # A shop unit drawn inside a larger building still needs its sign on the outside wall.
            unit = t.get("indoor") or t.get("shop") or t.get("amenity") in ("restaurant", "fast_food", "cafe", "bar", "pub")
            if unit and not known and t["building"] == "yes" and not any(k in t for k in ("height", "building:levels", "building:part")):
                if any(h.area > 1.5 * g.area and cut(g, h).area > .96 * g.area
                       for i in st.query(g) for parent, h in [solid[i]] if not parent.get("fill")): continue
            if "outline" in known: g = Polygon(known["outline"])
            g = unary_union([Polygon(p.exterior) for p in getattr(g, "geoms", [g]) if p.geom_type == "Polygon"])
            if q.get("fill"):
                other = [solid[i][1] for i in st.query(g, predicate="intersects") if not solid[i][0].get("fill")]
                other.extend(wings.geometries[wings.query(g, predicate="intersects")])
                if other:
                    left = less(g, unary_union(other).buffer(.15, join_style=2))
                    piece = max(polys(left), key=lambda p: p.area, default=None)
                    if piece is None or piece.area < .35 * g.area or piece.buffer(-1).is_empty: continue
                    if not piece.interiors: g = piece
            # A parking aisle can run on a deck or belong to a previous lot. A fire engine goes through the hall.
            free, lost = off(g, "outline" in known or known.get("kind") in ("parkade", "canopy") or
                             t.get("amenity") in ("parking", "fuel", "fire_station") or t["building"] in ("parking", "roof", "carport", "fire_station"))
            if lost > 1: B.append((None, lost, g.area, bool(free), q["id"]))
            if q["id"] in spec: free = sorted(free, key=lambda p: -p.area)[:1]  # its towers and wings are placed once
            for g in free:
                if g.area < 9: continue
                s = g.simplify(.35)
                # Keep the recesses of a school or mall. Leave room in the byte for corners added back at the street.
                for e in (.7, 1, 1.5, 2, 3, 4, 6, 9, 13):
                    if len(s.exterior.coords) <= 161: break
                    s = max(off(g.simplify(e), True)[0], key=lambda v: v.area, default=s).simplify(.1)
                if len(s.exterior.coords) > 256:
                    print("  too many corners on building", q["id"]); continue
                if not s.is_valid or s.geom_type != "Polygon": continue
                s = orient(s, 1)
                # A sign can be mapped on the pavement in front of the shop.
                shops = len(pt.query(s.buffer(4), predicate="intersects")) if pt else 0
                if t["building"] != "roof" and t.get("amenity") != "fuel" and known.get("kind") != "canopy":
                    s = setback(s, paving)
                # A narrow fold can cross itself when the tile rounds its corners to 1/64 metre.
                if s.minimum_clearance < .025:
                    fixed = shapely.set_precision(s, 1 / 64)
                    if fixed.geom_type == "Polygon" and fixed.area >= 9: s = orient(shapely.set_precision(fixed, 0), 1)
                m = s.representative_point(); A = s.area; x, z = m.x, m.y
                u = None
                if use:
                    k = use.query(m, predicate="within")
                    if len(k): u = c.lu[min(k, key=lambda i: c.lu[i][0].area)][1]
                b = t["building"]; r = rnd(q["id"])
                D = math.hypot(x, z)
                fl = num(t.get("building:levels")); H = num(t.get("height"))
                sh = t.get("shop") or t.get("amenity")
                if q["id"] in law: k = POLICE
                elif b == "roof" or sh == "fuel": k = CANOPY
                elif b in ("church", "cathedral", "chapel", "mosque", "synagogue", "temple", "kingdom_hall") or t.get("amenity") == "place_of_worship": k = CHURCH
                elif t.get("amenity") == "fire_station" or b == "fire_station": k = STATION
                elif b in ("garage", "shed", "garages", "carport", "farm_auxiliary", "barn", "cowshed"): k = SHED if A < 90 else PLANT
                elif t.get("amenity") == "parking" or b == "parking": k = PARKADE
                elif b in ("house", "detached", "semidetached_house", "terrace", "bungalow", "static_caravan"): k = HOUSE
                elif b in ("apartments", "dormitory"): k = FLATS
                elif b in ("school", "college", "university", "hospital", "public", "civic", "government") or u == "civic": k = CIVIC
                elif b in ("industrial", "warehouse", "hangar", "manufacture"): k = PLANT
                elif D < core and (A > 90 or shops):
                    k = OFFICE if (fl or 0) > 5 or b == "office" or A > 9500 or (A > 1100 and fl is None and not shops and r < .45) else ROW  # one outline is often a whole row of old shops
                elif b == "office": k = OFFICE
                elif b in ("retail", "commercial", "supermarket") or sh or shops: k = STORE if A > 420 or shops > 4 else ROW
                elif u in ("retail", "commercial"): k = STORE if A > 380 else ROW
                elif u == "industrial": k = PLANT
                elif A < 48: k = SHED
                elif A < 420: k = HOUSE
                elif A < 700 and u == "residential": k = FLATS if r < .5 else HOUSE
                else: k = FLATS if u == "residential" else CIVIC if A < 2500 else PLANT
                if k == STORE and (fl or 0) > 4: k = OFFICE  # a tower with shops at its foot
                era = c.era(x, z); lk = {}
                # A row of little shops on an old main street can share one large
                # outline. A store with a parking lot out front stands further back.
                if k == STORE and era == OLD and shops >= 2 and A < 1500 and b != "supermarket":
                    if any(named[j]["rank"] <= 3 and s.distance(lines[j]) <= named[j]["hw"] + 6 for j in rt.query(s.buffer(24))):
                        k = ROW
                if k == CIVIC and "schools" in c.cfg and (b == "school" or len(learn.query(m, predicate="within"))):  # an ordinary school: low, of brick, single windows; what is tiny is a portable classroom
                    kind_ = "portable" if A < 130 else "old" if era == OLD else "new"; l_ = c.cfg["schools"][kind_]; lk = dict(l_[int(r * 7919) % len(l_)])
                    if fl is None: fl = 1 if A < 130 else 2 if A > 6500 or era == OLD or r < .2 else 1  # most are of one storey, as those we know
                    if H is None and kind_ == "portable": H = 3.3
                guess = k == ROW and fl is None and H is None and not known
                if k == ROW and fl is None and H and H < 5.9: fl = 1
                if fl is None:
                    fl = {HOUSE: 1 if (A > 80 and r < .45, A > 150 and r < .55, r < .12, A > 80 and r < .80)[era] else 2, SHED: 1, ROW: 2 + (r < .45) + (r < .12) if D < core or era == OLD else 1 + (r < .12), OFFICE: 3 + int(r * r * 14), FLATS: 3 + int(r ** 3 * 14) if A > 650 else 3,
                          STORE: 1, PLANT: 1, CIVIC: 2 if A > 900 else 1, CHURCH: 2, CANOPY: 1, PARKADE: 4, STATION: 2, POLICE: 2, GLASS: 20}[k]
                f1 = {HOUSE: 2.8, FLATS: 2.95, OFFICE: 3.6, ROW: 3.5, STORE: 6.2, PLANT: 7.5, CIVIC: 3.8, SHED: 2.6, CHURCH: 4.5, CANOPY: 5, PARKADE: 3.1, STATION: 4.2, POLICE: 4, GLASS: 3.8}[k]
                H = H or fl * f1 + (.9 if k in (ROW, OFFICE) else .4)
                sp = spec.get(q["id"]) or next((v for p, v in placed if s.contains(p)), None)
                lk = {**({} if sp else lk), **q.get("look", {}), **tagged(t)}
                if sp:
                    k = KINDS.get(sp.get("kind"), k); H = sp.get("h", H); fl = sp.get("floors", fl); lk.update(sp)
                # which walls look at a street
                P = np.array(s.exterior.coords)[:-1]
                n = len(P); front = 0; best = (0, 1e9, -1)
                near = rt.query(s.buffer(45 if k != HOUSE else 60))
                if len(near):
                    for i in range(n):
                        a, e = P[i], P[(i + 1) % n]; d = e - a; Ls = math.hypot(*d)
                        if Ls < 2: continue
                        o = np.array([d[1], -d[0]]) / Ls; mid = (a + e) / 2
                        for j in near:
                            w = lines[j].interpolate(lines[j].project(Point(mid))); v = np.array([w.x, w.y]) - mid; L = math.hypot(*v)
                            if L > 60 or L < .1: continue
                            cs = float(v @ o) / L
                            if cs > .8:
                                if i < 32 and L < named[j]["hw"] + 14 and k in (ROW, OFFICE, GLASS): front |= 1 << i
                                sc = cs * min(Ls, 14) / (L + 12)
                                if k == HOUSE and len(yt.query(LineString([mid + o * .5, mid + v * (1 - (named[j]["hw"] + .5) / L)]) if L > named[j]["hw"] + 1.5 else Point(mid), predicate="intersects")): sc *= .3  # its back yard: many houses turn their backs to a main road
                                if sc > best[0]: best = (sc, L, i)
                    if best[2] >= 0 and best[2] < 32: front |= 1 << best[2]
                if guess and fl > 1 and not sp:
                    low = roofs.low_shop(s, max(0, best[2]))
                    if low: H, fl = low, 1
                if k == ROW and "show" in lk:  # also round a corner set back behind a terrace
                    show = lk["show"] if isinstance(lk["show"], list) else [lk["show"]]
                    front = 0
                    for i, (dx, dz) in enumerate((np.roll(P, -1, axis=0) - P)[:32]):
                        if any(math.cos(math.atan2(dz, dx) - math.radians(a)) > .97 for a in show): front |= 1 << i
                B.append((s, k | era << 6, H, min(255, int(fl)), int(r * 65535), front, max(0, best[2]), (t.get("name") or "")[:40].upper(), x, z, 0.0, look(lk)))
                for p in (sp or {}).get("parts", []):
                    g2 = part(c, s, sp, p)
                    if g2.geom_type != "Polygon" or g2.area < 1: print("  no such part:", sp.get("name"), p); continue
                    h2 = p["h"]; y2 = p.get("y", H)
                    if y2 == 0 and KINDS.get(p.get("kind"), k) != CANOPY: g2 = setback(g2, paving)
                    l2 = {a: b for a, b in lk.items() if a not in ("type", "sign", "G", "base", "lawn", "cyl", "crenel", "open")}; l2.update(p)
                    B.append((g2, KINDS.get(p.get("kind"), k), h2, min(255, int(p.get("floors", max(1, (h2 - y2) / max(2.5, H / max(1, fl)))))), int(r * 65535), 0, 0, "", x, z, y2, look(l2)))
        return B
    ONE = one
    el = [q for q in c.el if q["type"] != "node" and "building" in q.get("tags", {})]
    el.extend(missing_houses(c, A, st, use, rt, kt, walks_))
    with Pool(CORES) as pool:
        for r in pool.imap(work, [el[i:i + 1500] for i in range(0, len(el), 1500)]): B += r
    ONE = None
    cut_ = [b for b in B if b[0] is None]; B = [b for b in B if b[0] is not None]
    print(f"  in the street: {len(cut_)} buildings, {sum(not b[3] for b in cut_)} taken out, the rest cut back; worst", [(b[4], round(b[1])) for b in sorted(cut_, key=lambda b: -b[1])[:8]])
    # where two outlines lie over each other the lower building draws in a hand's breadth: two walls in one plane flicker
    ot = STRtree([b[0] for b in B]); drawn = 0
    for i, b in enumerate(B):
        for j in ot.query(b[0], predicate="intersects"):
            o = B[j]
            if j == i or o[8:10] == b[8:10] or (o[2], j) < (b[2], i) or b[0].intersection(o[0]).area < .5: continue
            g = b[0].buffer(-.08, join_style=2)
            if g.geom_type == "Polygon" and g.area > 9: B[i] = (orient(g, 1), *b[1:]); drawn += 1
            break
    print(f"  overlapping outlines drawn in: {drawn}")
    way = Counter()
    for l, w in lane:  # lanes that still run in at one side of a building and out at another
        for i in ot.query(l, predicate="crosses"):
            g = B[i][0]; q = l.intersection(g)
            if B[i][10] <= 0 and B[i][1] & 63 not in (PARKADE, CANOPY) and not any(g.contains(Point(e)) for e in (l.coords[0], l.coords[-1])) and q.length > 4: way[i] = max(way[i], q.length)
    print(f"  lanes through buildings: {len(way)}", [(round(B[i][8]), round(B[i][9]), B[i][1] & 63, round(B[i][0].area), round(n)) for i, n in way.most_common(40)])
    on = [b for b in B if any(b[0].intersection(kerb[i].buffer(-.9)).area > 1 for i in kt.query(b[0], predicate="intersects"))]
    print(f"  still in it: {len(on)}", [(b[7], round(b[8]), round(b[9]), "from %.0f m up" % b[10]) for b in on][:9])
    return B


def convex(P):
    """Triangles of a simple polygon merged into convex pieces of at most six corners. Returns index lists."""
    n = len(P)
    tri = earcut.triangulate_float64(np.asarray(P, np.float64), np.array([n], np.uint32)).reshape(-1, 3)
    parts = [list(map(int, t)) for t in tri]
    area = lambda q: sum(P[q[i]][0] * P[q[(i + 1) % len(q)]][1] - P[q[(i + 1) % len(q)]][0] * P[q[i]][1] for i in range(len(q)))
    parts = [q if area(q) > 0 else q[::-1] for q in parts]
    def ok(q):
        for i in range(len(q)):
            a, b, c = P[q[i - 1]], P[q[i]], P[q[(i + 1) % len(q)]]
            if (b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0]) < -1e-3: return False
        return True
    go = True
    while go:
        go = False
        for i in range(len(parts)):
            for j in range(i + 1, len(parts)):
                a, b = parts[i], parts[j]
                if len(a) + len(b) - 2 > 6: continue
                for x in range(len(a)):
                    u, v = a[x], a[(x + 1) % len(a)]
                    if v in b and b[(b.index(v) + 1) % len(b)] == u:
                        k = b.index(u); q = a[x + 1:] + a[:x + 1]; m = q + [b[(k + y) % len(b)] for y in range(1, len(b) - 1)]
                        if ok(m): parts[i] = m; del parts[j]; go = True
                        break
                if go: break
            if go: break
    return parts


# ---- tiles, in worker processes ----
G = None


def polys(g):
    if g.is_empty: return
    for q in getattr(g, "geoms", [g]):
        if q.geom_type == "Polygon" and q.area > .02: yield q
        elif hasattr(q, "geoms"): yield from polys(q)


def cut(g, b):
    try: return g.intersection(b)
    except Exception: return shapely.intersection(shapely.make_valid(g).buffer(0), shapely.make_valid(b).buffer(0), grid_size=.001)


def less(a, b):
    try: return a.difference(b)
    except Exception: return shapely.difference(shapely.make_valid(a).buffer(0), shapely.make_valid(b).buffer(0), grid_size=.001)


def pick(k, b):
    t, l = G.tree[k]
    return [l[i] for i in t.query(b)] if t is not None else []


def fences(b, open_, houses, q16):
    """Choose a material for survey lines. Hedges are 3, and 128 marks a lot fence whose kind city_fences.py keeps."""
    o = []; courts = [g for q in G.courts for g in [Polygon(q["pad"]).exterior] if g.distance(b) < 3]
    for l, kind in pick("fence", b):
        g = less(l.simplify(.15).intersection(b), open_)
        if isinstance(kind, bool): kind = 3 if kind else None  # old tile patch cache: hedge or survey
        if kind is None:
            m = l.interpolate(.5, normalized=True)
            u = rnd(int(m.x / 40), int(m.y / 40), 7)
            kind = 4 if any(p.distance(m) < 1.6 for p in courts) else (0 if u < .5 else 1 if u < .8 else 2) if shapely.contains_xy(houses, m.x, m.y) else 2
        for q in getattr(g, "geoms", [g]):
            if q.geom_type == "LineString":
                C_ = [q16(a) for a in q.coords]
                o += [(*a, *e, kind) for a, e in zip(C_, C_[1:]) if math.dist(a, e) > .5 * Q]
    return o


def steps(a):
    """Numbers as steps from the one before, and of those the low bytes first: packs to three quarters."""
    d = np.diff(a.astype(np.int64), prepend=0).astype(f"<i{a.itemsize}"); return np.frombuffer(d.tobytes(), np.uint8).reshape(-1, a.itemsize).T.tobytes()


def lace(v, ix):
    """Corners in the order they are first used, by triangles that go from neighbour to neighbour: then each corner is told by how long ago it was new, 0 for the next one, which packs to a fraction."""
    T = [tuple(ix[n:n + 3]) for n in range(0, len(ix), 3)]; at = defaultdict(list)
    for n, t in enumerate(T):
        for a, b in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0])): at[(a, b) if a < b else (b, a)].append(n)
    done = bytearray(len(T)); new = {}; code = []; order = []
    for s in range(len(T)):
        if done[s]: continue
        stack = [s]
        while stack:
            n = stack.pop()
            if done[n]: continue
            done[n] = 1; a, b, c = T[n]
            while a not in new and (b in new or c in new): a, b, c = b, c, a  # what is known already comes first
            while c in new and not (a in new and b in new): a, b, c = c, a, b
            for k in (a, b, c):
                if k not in new: code.append(0); new[k] = len(order); order.append(v[k])
                else: code.append(len(order) - new[k])
            stack += [m for e in ((a, b), (b, c), (c, a)) for m in at[e if e[0] < e[1] else e[::-1]] if not done[m]]
    return order, code


def shop_walk(buildings, walk, kerbs):
    # Carry the concrete out to the kerb along each shop window.
    pads = []
    if walk.is_empty or kerbs.is_empty: return pads
    for b in buildings:
        if b[10] > 0: continue
        seats = G.seats.get(id(b), ())
        walls = {q[0] for q in seats}
        court = float(b[11].split("forecourt=")[1].split("\n")[0]) if "forecourt=" in b[11] else 0
        if court: walls.add(b[6])
        if b[1] & 63 in (ROW, STORE):
            walls.add(b[6])
            walls.update(e for e in range(32) if b[5] >> e & 1)
        if not walls: continue
        p = b[0].exterior.coords
        for e in walls:
            if e + 1 >= len(p): continue
            a, v = np.array(p[e]), np.subtract(p[e + 1], p[e])
            w = math.hypot(*v)
            if w < 1: continue
            u = v / w
            n = np.array([u[1], -u[0]])
            mid = a + v * .5
            # The survey gives a narrow path down the middle even on a shopping
            # street paved wall to kerb. Keep lawns at houses and deep setbacks.
            reach = max(10, court)
            ray = LineString([mid, mid + n * reach])
            if not ray.intersects(kerbs) or not ray.intersects(walk): continue
            end = Point(mid).distance(cut(ray, kerbs))
            if end < 1.2: continue
            row = seats and b[1] & 63 in (ROW, STORE) and end <= 7
            if not court and LineString([a, a + v]).distance(walk) > (3.2 if row else 1.2): continue
            extra = .75 if row or court else .2
            face = LineString([a - u * extra, a + v + u * extra])
            depth = court if court and e == b[6] else min(10, end + 1.5)
            pads.append(face.buffer(-depth, single_sided=True))
    return pads


def raised(c):
    # Follow a lane to the back of its lot, even across a tile edge.
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    strips = [l.buffer(w, cap_style=2, quad_segs=3) for l, w in c.tree["service"][1]]
    ground = strips + c.tree["lot"][1]
    t = STRtree(ground)
    if not ground:
        c.tree["raised"] = tree([])
        return
    i, j = t.query(ground, predicate="intersects")
    n = len(ground)
    _, group = connected_components(coo_matrix((np.ones(len(i), bool), (i, j)), (n, n)), directed=False)
    pave = [l.buffer(w, quad_segs=3) for l, w in c.tree["pave"][1]]
    if pave: pave.extend(l.buffer(w, quad_segs=2) for l, w, sidewalk in c.tree["path"][1] if sidewalk)
    verge = [less(survey.strip(r, 4.6 if r["core"] else 3.4, cap_style=2, quad_segs=3), survey.strip(r, 0 if r["core"] else 1.7))
             for r in c.tree["road"][1] if r["rank"] >= 2 and not r["tunnel"] and c.town(r) and (r["core"] or not r["real"])]
    on = np.zeros(n, bool)
    if pave or verge:
        _, k = t.query(pave + verge, predicate="intersects")
        on[group[k]] = True
    c.tree["raised"] = tree([g for k, g in enumerate(ground) if on[group[k]]])


def tile(ij):
    i, j = ij
    x0, z0 = G.x0 + i * T, G.z0 + j * T
    b = box(x0, z0, x0 + T, z0 + T); M = b.buffer(42, join_style=2); out = bytearray()
    U = lambda l: cut(unary_union([g if g.is_valid else g.buffer(0) for g in l]), M) if l else Polygon()
    rd = pick("road", M)
    low = rd
    def bufs(l, d=0): return [survey.strip(r, d, quad_segs=6) for r in l]
    road = U(bufs(low) + pick("mouth", M))
    road = road.buffer(3.2, quad_segs=4).buffer(-3.2, quad_segs=4)  # round kerbs where roads meet
    bulbs = pick("bulb", M)
    isles = U(pick("isle", M)); real = [shapely.make_valid(shapely.clip_by_rect(g, *M.bounds)) for g in pick("asphalt", M)]
    if real:  # as surveyed, wherever a road of ours is; what passes overhead is not on the ground
        near = U([survey.strip(r, 9, cap_style=2, quad_segs=3) for r in low if r["rank"] >= 2])
        measured = cut(U(real), near)
        if bulbs: measured = U([measured] + [q.ground for q in bulbs])
        deck = U([survey.strip(r, 2) for r in pick("deck", M)])
        road = unary_union([road, *polys(less(measured, deck))])  # areas only: clipping leaves lines behind
        road = road.buffer(1.6, quad_segs=3).buffer(-1.6, quad_segs=3)  # between the two of them slivers are left, and would be pavement in the road
    circ = [Point(p).buffer(8.5) for p in pick("round", M)]
    if circ: road = unary_union([road] + circ)
    pads = U([g for r in low for g in r.get("pads", ())]); road = less(road, pads)
    mapped = G.tree["pave"][0] is not None
    ramps = pick("ramp", M) if mapped else []
    refuge = Polygon()
    if ramps and not isles.is_empty:
        # A split crossing has a paved landing in the middle. Keep only the
        # part of the surveyed island that already cleared the wheel tracks.
        refuge = cut(isles, U(pick("refuge", M)))
        isles = less(isles, less(U([l.buffer(1.3, quad_segs=3) for l in ramps]), refuge))
        if bulbs: isles = U([isles] + [q.keep for q in bulbs if q.keep is not None])
    kerbs = road; road = less(road, isles)  # kerbs: out to the sides, islands or not
    dip = U([q.area(q.W) for q in pick("cut", M)])
    held = U([w.line.buffer(.7) for w in pick("held", M)])  # a wall between two streets
    serv = less(U([l.buffer(w, cap_style=2, quad_segs=3) for l, w in pick("service", M)]), unary_union([dip, held]))  # what led into the street ends at its wall
    blds = U([q[0] for q in pick("bld", M)])
    lines = pick("stream", M); run = U([l.buffer(w / 2, quad_segs=3) for l, w in lines]); bed_ = U([l.buffer(.1, quad_segs=1) for l, _ in lines])
    # a creek that comes too near a street without crossing it gives way, and so it does before a house
    aside = [g for g in polys(cut(run, U([q for q in (road, serv) if not q.is_empty]))) if not g.intersects(bed_)] if lines else []
    heads = [shore.head(*q[1:]) for q in pick("culvert", M)]
    water = less(less(U(pick("water", M) + [run]), unary_union(aside + [g for g, _ in heads])), blds.buffer(.6)) if lines or heads else U(pick("water", M))
    if G.land.on and not water.is_empty:
        few = not pick("water", M) and all(w < 3 for _, w in lines); still = unary_union([q for q in (road, serv, blds) if not q.is_empty] + [g for g, _ in heads] + [l.buffer(.3) for l, _ in pick("quay", M)])
        mouth = unary_union([g for g, _ in heads]) if heads else None; walls_ = [l for l, _ in pick("quay", M) if l.length > 3]
        if walls_: water = shore.reclaim(walls_, water)
        water = shore.wobble(shore.waves(water.simplify(.08), still, 7 if few else 4, .25 if few else .55).simplify(.1), 20 if few else 9, None, mouth)
    # Keep the paved fronts downtown and the old rule beyond the survey.
    town = [r for r in low if r["rank"] >= 2 and not r["tunnel"] and G.town(r)]
    D = [r for r in town if r["core"]]
    out_ = [r for r in town if not r["core"] and not (mapped and r["real"])]
    def band(roads, d):
        return U([survey.strip(r, d, cap_style=2, quad_segs=4) for r in roads])
    # A rounded end at the edge of M must not tilt a long kerb in the tile.
    rim = kerbs.segmentize(20) if mapped else kerbs
    walk = band(out_, 3.4)
    verge = band(out_, 1.7)
    if real and not mapped:  # a road survey alone still gives the turning lanes
        walk = cut(kerbs.buffer(3.4, quad_segs=3), band(out_, 8.4))
        verge = unary_union([verge, less(cut(kerbs.buffer(1.7, quad_segs=3), band(out_, 6.7)), band(D, 4.6))])
    if D:
        front = cut(rim.buffer(4.6, quad_segs=3), band(D, 9.6)) if real or mapped else band(D, 4.6)
        walk = unary_union([walk, front])
    if not walk.is_empty: walk = walk.buffer(2, quad_segs=3).buffer(-2, quad_segs=3)
    corner = U([Point(p).buffer(11) for p in pick("cross", M)])
    verge = less(verge, corner)
    paving = pick("pave", M)
    surveyed = [l.buffer(w, quad_segs=3) for l, w in paving]
    wk = [less(walk, verge), pads] + surveyed
    beside = walks.along_kerb(kerbs, paving)
    for r in low:
        if not r.get("kerb_walks"): continue
        # On a divided stretch the middle is a refuge, not a sidewalk.
        zone = LineString(r["p"]).buffer(r["hw"] + 7, single_sided=not r["b"], cap_style=2)
        beside.append(cut(zone, rim.buffer(1.8, quad_segs=3)))
    if beside: wk.append(less(U(beside), unary_union([water, blds, held, dip])))
    # At rebuilt bridges the survey still runs along the old span, across the tracks below.
    old = [LineString([a, b]).buffer(r["hw"] + 14, cap_style=2) for r in pick("deck", M) if r.get("kerb_walks")
           for a, b, h, k in zip(r["p"], r["p"][1:], r["h"], r["h"][1:]) if min(h, k) > .6]
    if old: wk = [less(U(wk), U(old))]
    landing = Polygon()
    if ramps:
        # The mapped end can be at the kerb or part way up the sidewalk.
        # Leave room for a level landing behind the slope and a flare on
        # either side. Keep the cut on the outside, away from medians.
        axes = []
        for l in ramps:
            a, b_ = np.asarray(l.coords)
            u = (b_ - a) / l.length
            axes.append(LineString([a - 2 * u, b_ + 2 * u]))
        axis = shapely.MultiLineString(axes)
        landing = cut(axis.buffer(2, quad_segs=3), rim.buffer(1.65, quad_segs=4))
        wk.extend([landing, cut(U([l.buffer(1.3, quad_segs=3) for l in ramps]), rim.buffer(5, quad_segs=4))])
    walk = less(U(wk), kerbs)
    hub = pick("hub", M)
    if hub: walk = less(walk, U(hub))  # nobody walks round the island of a roundabout
    # Compare middle lines before widening them, or a second strip can survive.
    paths = pick("path", M)
    extra = Polygon()
    trails = [l.buffer(w, quad_segs=2) for l, w, s in paths if not s]
    trails += [l.buffer(w, quad_segs=2) for l, w in pick("short", M)]
    if any(s for l, w, s in paths):
        if mapped:
            beside = U([l.buffer(4, quad_segs=4) for l, w in paving])
            extra = U([less(l, beside).buffer(w, quad_segs=2) for l, w, s in paths if s])
        else:
            beside = band(town, 9)
            trails += [less(l.buffer(w, quad_segs=2), beside) for l, w, s in paths if s]
    path = U(trails)
    if not path.is_empty or not extra.is_empty:
        # The walk stops at the end of the street. A path can pass behind it.
        stop = unary_union([kerbs, band(out_, 3.6)]) if mapped else road.buffer(3.6)
        if not extra.is_empty: walk = unary_union([walk, less(extra, stop)])
        path = less(less(path, stop), walk)
        path = path.buffer(-.4, join_style=2).buffer(.4, join_style=2)
    fronts = shop_walk(pick("bld", M), walk, kerbs)
    if fronts:
        shop = less(U(fronts), unary_union([kerbs, blds, water, serv, *pick("lot", M)]))
        walk = unary_union([walk, shop])
        shapely.prepare(shop)
    slab = less(U(pick("slab", M)), unary_union([kerbs, serv, water, blds])); pit = less(U(pick("pit", M)), unary_union([road, serv, walk, water, blds]))  # of playgrounds and skate parks, city_play.py
    if not slab.is_empty: walk = unary_union([walk, slab])
    aisles = pick("painted_lane", M)
    if aisles:
        stripe = cut(serv, U(aisles))
        walk = less(walk, stripe)
    foot = unary_union([walk, path])
    measured = [r for r in town if mapped and r["real"] and not r["core"]]
    if measured: verge = unary_union([verge, cut(rim.buffer(1.7, quad_segs=3), band(measured, 6.7))])
    if not verge.is_empty: verge = less(less(verge, kerbs), foot)
    both = unary_union([road, serv])
    returns = cut(less(both.buffer(1.6, quad_segs=4).buffer(-1.6, quad_segs=4), both), verge) if not verge.is_empty and not serv.is_empty else Polygon()
    # A hair left by rounding can open a driveway along the whole kerb.
    if not returns.is_empty: returns = cut(returns, returns.buffer(-.04, quad_segs=2).buffer(.1, quad_segs=2))
    serv = unary_union([serv, returns])
    # a road without pavement has a gravel shoulder level with it, and then the land rises to its own height: no step to hit
    bare_ = [r for r in low if not r["tunnel"] and r["cls"] != "entrance" and not (r["rank"] >= 2 and G.town(r))]
    keep_ = unary_union([kerbs, serv, foot, verge, water, blds]) if bare_ else None
    gravel = less(U([survey.strip(r, SHOULDER, quad_segs=6) for r in bare_]), keep_) if bare_ else Polygon()
    race = G.oval and G.oval["bare"].union(G.oval["gravel"]).intersects(M); track = cut(G.oval["pave"], M) if race else Polygon(); clear_ = cut(G.oval["bare"], M) if race else Polygon()
    if race: keep_ = unary_union([road, serv, foot, verge, water, blds, track]); gravel = unary_union([less(gravel, track), less(cut(G.oval["gravel"], M), keep_)])
    bank = less(less(unary_union([gravel, track]).buffer(RISE, join_style=2, mitre_limit=2), keep_), gravel) if bare_ or race else Polygon()
    dirt = U([l.buffer(w, quad_segs=2) for l, w in pick("dirt", M)])
    lot = U(pick("lot", M)); pave = U(pick("paved", M)); isle_ = []; walled = blds; fore = Polygon(); slabs = [q[0] for q in pick("bld", M) if q[1] & 63 == CANOPY and q[10] <= 0]
    if slabs:  # a lot leaves out every building, and a roof without walls stood over a lawn: by a lot or a drive the lot goes on below it and round it, elsewhere it has a slab
        ground = unary_union([q for q in (lot, serv) if not q.is_empty]); by = [g for g in slabs if not ground.is_empty and g.distance(ground) < 9]; slabs = [g for g in slabs if not any(g is q for q in by)]
        if by:
            walled = U([q[0] for q in pick("bld", M) if not any(q[0] is g for g in by)]); near = unary_union([g.buffer(12) for g in by])
            fore = less(less(unary_union([*[g.buffer(4, join_style=2) for g in by], cut(unary_union([ground, *by]).buffer(4.5, join_style=2).buffer(-4.5, join_style=2), near)]), walled), unary_union([q for q in (road, walk, verge, water) if not q.is_empty]))
            lot = unary_union([lot, fore])
    if not lot.is_empty:  # a tree on a parking lot has an island, and one that is green all the way down a wide one: the game cuts leaves away that hang over asphalt
        shapely.prepare(lot); isle_ = [p.buffer(3 if G.kin.get((p.x, p.y), (0, 0))[0] > 0 else 1.7, quad_segs=1) for p in pick("tree", M) if lot.contains(p)]
        if isle_: lot = less(lot, unary_union(isle_))
    isle_ = unary_union(isle_) if isle_ else Polygon(); shapely.prepare(isle_)
    # The walk runs through. Only the strip from the street up to it slopes.
    drives = unary_union([serv, less(lot, walled)])
    high = U(pick("raised", M))
    # The ground round petrol pumps is made here. It lies as high as the lot or drive beside it.
    if not high.is_empty and not fore.is_empty: high = unary_union([high, *[g for g in polys(fore) if g.distance(high) < .01]])
    apron = wide = Polygon()
    trim = mapped and not verge.is_empty and not walk.is_empty
    if trim or not high.is_empty: near = rim.buffer(6, quad_segs=4)
    if trim:
        # Keep grass only where half a metre fits between the walk and kerb.
        grass = less(near, unary_union([kerbs, foot, drives, water, blds, dip, held, isle_]))
        room = unary_union([g for g in polys(grass) if g.area >= 4])
        scraps = less(grass, room.buffer(-.25, quad_segs=3).buffer(.27, quad_segs=3))
        fill = [g for g in polys(scraps) if g.distance(walk) < .02 and g.distance(verge) < .02]
        if fill:
            walk = unary_union([walk, *fill])
            foot = unary_union([walk, path])
    if not high.is_empty:
        high = cut(drives, unary_union([high] + [g for g in polys(returns) if g.distance(high) < .01]))
        # Close narrow tongues of lawn between neighbouring mouths.
        mouths = cut(high, near)
        closed = unary_union([mouths, kerbs]).buffer(.32, quad_segs=3).buffer(-.32, quad_segs=3)
        # A small hole inside an apron follows its slope.
        holes = [p for g in polys(mouths) for h in g.interiors if (p := Polygon(h)).area < 4]
        fill = less(unary_union([cut(closed, mouths.buffer(.65)), *holes]), unary_union([drives, kerbs, blds, water, dip, held, isle_]))
        high = unary_union([high, fill])
        # Where the slabs reach the kerb, leave a short bevel at the street.
        bevel = rim.buffer(.85, quad_segs=4)
        close = cut(cut(bevel, walk), high.buffer(1))
        if not close.is_empty:
            back = cut(close.buffer(2.4, quad_segs=4), rim.buffer(2.4, quad_segs=4))
            # Join thin scraps of verge to the concrete beside the drive.
            front = cut(close.buffer(.75, quad_segs=3), bevel)
            walk = unary_union([walk, less(unary_union([back, front]), unary_union([kerbs, blds, water, dip, held]))])
            if aisles: walk = less(walk, stripe)
            foot = unary_union([walk, path])
        parts = less(less(cut(high, near), kerbs), less(walk, bevel))
        strips = [g for g in polys(parts) if g.distance(road) < .02]
        apron = unary_union(strips)
        # Measure the lot or lane itself. Two house drives can share a mouth.
        lip = rim.buffer(.5, quad_segs=4).boundary
        lanes = [l.buffer(w, cap_style=2) for l, w in pick("service", M) if w > 4.5]
        frontage = cut(lip, unary_union([lot, *lanes]))
        wide = unary_union([g for g in strips if g.length > 18 and cut(frontage, g).length > 9])
        # A marked lane wears asphalt even on the slope up to a narrow lot.
        if aisles: wide = unary_union([wide, cut(apron, stripe)])
    use = pick("lu", M)
    hard = U(pick("front", M))  # of the rest of such land grounds() knows
    if any(r["core"] for r in rd) or G.core(x0 + T / 2, z0 + T / 2):
        cx = cut(Point(0, 0).buffer(G.corer), M)
        hard = unary_union([hard, cx])
    green = U(pick("green", M)); home = U([g for g, u in use if u == "residential"])
    lay = []
    left = less(b, Polygon())
    def take(k, g):
        nonlocal left
        if g.is_empty: return
        h = cut(g, left)
        if not h.is_empty: lay.append((k, h)); left = less(left, g)
    span = less(unary_union([g for g in polys(cut(unary_union([path, dirt]), water)) if G.spans(g)] or [Polygon()]), unary_union([road, serv, walk] + [survey.strip(r, 9, cap_style=2, quad_segs=3) for r in pick("road", M) + pick("deck", M) if r["bridge"]]))  # a path goes over a creek on planks; beside a street that has a pavement there is one already
    # The median rides on the same deck. The river runs under it too.
    dk = unary_union(list(polys(unary_union([cut(unary_union([kerbs, walk, serv]), water), span]))))
    take(DECK, cut(cut(road, water), b))
    if not isles.is_empty and not dk.is_empty: take(PAVED, cut(isles, dk))
    if not dk.is_empty: take(WALK, cut(cut(walk, water), b))
    if not dip.is_empty: take(GRAVEL, U([q.gravel for q in pick("cut", M) if hasattr(q, "raise_")])); take(ROAD, U([q.area(q.R) for q in pick("cut", M) if not hasattr(q, "raise_")])); take(WALK, dip)
    flush = 1024
    for circle in hub:
        # The outside of the central island is a paved apron for trucks.
        # Use the actual inner kerb, including any part of the island
        # beyond the road strips. Larger circles have wider aprons.
        centre = less(circle, road)
        width = min(4, max(.8, (math.sqrt(circle.area / math.pi) - 9) * .3))
        take(PAVED, less(centre, centre.buffer(-width)))
        # The islands between entries and exits are concrete too. Where
        # a turning vehicle swept part of one away keep the surface flush.
        mouths = less(circle.buffer(18), circle)
        take(PAVED, cut(cut(isles, kerbs), mouths))
        tips = [g for g in pick("asphalt", M) if 3 < g.area < 180 and mouths.contains(g.centroid)]
        if tips: take(APRON | flush, cut(cut(U(tips), mouths), road))
    if not isles.is_empty:
        if not refuge.is_empty: take(PAVED, cut(refuge, kerbs))
        # On a broad island the surveyed sidewalk continues across the grass.
        for g in polys(cut(isles, kerbs)):
            if survey.width(g) < 2.3: take(PAVED, g)
            else:
                across = [q for q in surveyed if q.intersects(g)]
                if across:
                    way = cut(g, U(across))
                    take(WALK, way)
                    foot = unary_union([foot, way])  # keep tree trunks off it
                take(GRASS, g)
    # Where the wheel tracks clipped a small refuge, keep that part
    # concrete too, just above the tyre marks so nobody hits a kerb.
    if ramps: take(APRON | flush, cut(U(pick("splitter", M)), road))
    if not dk.is_empty: take(DECK, cut(less(cut(serv, water), walk), b)); take(PATH, cut(span, b))
    take(WATER, water); take(APRON, cut(G.oval["slab"], track) if race else track); take(LOT, track); take(SETT, cut(road, U([LineString(r["p"]).buffer(r["hw"] + .1, cap_style=2) for r in low if r["sett"]]))) ; take(ROAD, road)
    # Both kinds of apron slope. The wide ones wear the asphalt of the lot.
    slope, drop = 256, 512
    if ramps:
        # Separate the two flares from the middle so the lip has vertices
        # at both ends of the flush part, even on a long straight kerb.
        landing = cut(landing, walk)
        take(APRON | drop, cut(landing, axis.buffer(1.2, quad_segs=3)))
        take(APRON | drop, landing)
    take(LOT | slope, wide); take(APRON | slope, apron)
    # Small lawns between a shop and the through walk, where shop_walk would fill the setback.
    for g in getattr(G, "lot_lawns", ()):
        if g.intersects(b): take(GRASS, g)
    take(WALK, walk); take(LOT | 128, high)
    take(LOT, serv); take(SAND, pit); take(LOT, less(lot, walled)); take(PATH, path); take(GRAVEL, gravel); take(BANK, bank); take(PAVED, pave)
    if slabs: take(PAVED, unary_union([g.buffer(.3, join_style=2) for g in slabs]))
    take(GRASS, isle_)
    take(SAND, U(pick("sand", M))); take(GRAVEL, U(pick("earth", M)));  # sand glares from the air like a beach
    take(PITCH, U(pick("pitch", M))); take(SAND, dirt); take(WOOD, U(pick("wood", M))); take(GRASS, green)
    take(PAVED, less(hard, U(pick("wood", M)))); take(FARM, U(pick("farm", M))); take(YARD, home)
    lay.append((GRASS, left))
    if not dk.is_empty: lay += [(WATER, cut(dk, b)), (SOFFIT, cut(dk, b))]
    banks = None
    if not water.is_empty and G.land.on:
        firm = U([shapely.make_valid(g) for g in pick("firm", M)]); rails = [l.buffer(3.2, cap_style=2) for l in pick("rail", M)]
        quays = shore.Quays([l for l, _ in pick("quay", M) if l.length > 3 and (l.length > 40 or path.is_empty or not shore.Quays([l], water).front.intersects(path))], water)  # a short one behind a path would press a dent into it
        level = [q for q in (road, serv, walk, gravel, U(pick("earth", M)), bank, lot, pit, slab, pave, less(dirt, span), blds.buffer(1), dip.buffer(.8), held, less(less(path, span).buffer(.5), quays.front), firm, quays.back, *[g for g, _ in heads], *[shore.behind(*q[1:], water) for q in pick("culvert", M)], *rails, *[survey.strip(r, 6) for r in low if r["rank"] == 0]) if not q.is_empty]
        thin = U([l.buffer(w / 2 + .3) for l, w in lines]); shapely.prepare(thin)
        small = not pick("water", M) and all(w < 3 for _, w in lines); banks = shore.Shore(G.land, water, unary_union(level) if level else Polygon(), G.land.bank_slope, small, lambda q: np.where(shapely.dwithin(shapely.points(q), thin, 12) if lines else False, 9.0, 18.0), quays, mouth)
        if banks.all.is_empty: banks = None
    V = defaultdict(lambda: ([], [])); sunk = []; seen = defaultdict(dict)
    def corners(k, g, low_=False):
        v, ix = V[k, low_]; R = [np.array(g.exterior.coords)[:-1]] + [np.array(h.coords)[:-1] for h in g.interiors]; P = np.concatenate(R); e = np.cumsum([len(r) for r in R]).astype(np.uint32)
        if low_ in (slope, drop, flush):
            P = shapely.get_coordinates(shapely.constrained_delaunay_triangles(g)).reshape(-1, 4, 2)[:, :3].reshape(-1, 2)
            t = np.arange(len(P))
        elif low_ and k != LOT:  # from one side of a ring to the other, not along it: a triangle with all its corners on one line of a slope is a terrace. A long border is cut up, or a splinter beside it carries the depth of its far end along it: a crack
            t = shapely.get_coordinates(shapely.get_parts(shapely.constrained_delaunay_triangles(shore.wobble(g, banks.long * 1.1, (x0, z0, T), banks.fine)))).reshape(-1, 4, 2)[:, :3].reshape(-1, 2); P = t; t = np.arange(len(t))
        else:
            try: t = earcut.triangulate_float64(P, e)
            except Exception: return
        at = seen[k, low_]; m = []
        for a in P:  # rings and neighbours share their corners
            a = q16(a); i = at.get(a)
            if i is None: i = at[a] = len(v); v.append(a)
            m.append(i)
        for a in t.reshape(-1, 3):
            a = [m[int(n)] for n in a]; A, B_, C_ = (v[n] for n in a)
            ar = (B_[0] - A[0]) * (C_[1] - A[1]) - (B_[1] - A[1]) * (C_[0] - A[0])
            if ar: ix += a if ar < 0 else a[::-1]
    q16 = lambda p: (int(round((p[0] - x0) * Q)), int(round((p[1] - z0) * Q)))
    ras = np.full((32, 32), GRASS, np.uint8)
    cx, cz = np.meshgrid(x0 + (np.arange(32) + .5) * CELL, z0 + (np.arange(32) + .5) * CELL)
    for n, (k, g) in enumerate(lay):
        raised_ = k & ~127
        k &= 127
        under = not dk.is_empty and n >= len(lay) - 2
        if not under:
            f = g.simplify(.06, preserve_topology=True); shapely.prepare(f); ras[shapely.contains_xy(f, cx, cz)] = k
        if raised_:
            for p in polys(shapely.set_precision(g, 1 / Q)): corners(k, p, raised_)
            continue
        if banks and k == WATER:
            for p in banks.pools(g): corners(k, p, True)
            continue
        trail = banks and k == PATH and not quays.front.is_empty and g.intersects(quays.front)  # one that runs on the low ground before a wall
        if banks and (k in SOFT or trail) and not under:
            if trail: h = less(cut(g, quays.front), span); parts, r_ = banks.split(h); g = unary_union([less(g, h), r_])
            else: parts, g = banks.split(g.simplify(.06, preserve_topology=True))
            for p, f in parts:
                if (banks.low if f else banks.drop)(shapely.get_coordinates(p.boundary.segmentize(6))).max() < .03: corners(k, p); continue
                corners(GRASS if k == PAVED else k, p, 1 + f); sunk.append(p)  # a yard as the map has it ends where the bank begins
            for p in polys(g): corners(k, p)  # not simplified again: its corners along the bank would go, and leave a slit
            continue
        if k != WALK or (high.is_empty and landing.is_empty): g = g.simplify(.06, preserve_topology=True)
        for p in polys(g): corners(k, p)
    if sunk:
        a = unary_union(sunk); shapely.prepare(a); ras[shapely.intersects(a, shapely.box(cx - CELL / 2, cz - CELL / 2, cx + CELL / 2, cz + CELL / 2))] |= 128
    V = {k: q for k, q in V.items() if q[1]}
    out += struct.pack("<B", len(V))
    for (k, low_), (v, ix) in V.items():
        v, ix = lace(v, ix); v = np.array(v, "<i2"); out += struct.pack("<BII", k | bool(low_) << 7, len(v), len(ix)) + steps(v[:, 0]) + steps(v[:, 1])
        if low_ and k in (APRON, LOT):  # signed centimetres below road level
            depth = np.full(len(v), -14, "<i2")
            if low_ == flush:
                depth.fill(-1)
            elif low_ == drop:
                P = shapely.points(np.array(v, float) / Q + (x0, z0))
                rise = np.maximum(shapely.distance(P, kerbs) / 1.65, (shapely.distance(P, axis) - 1.2) / .8)
                depth = -np.rint(14 * np.clip(rise, 0, 1)).astype("<i2")
            elif low_ == slope:
                P = shapely.points(np.array(v, float) / Q + (x0, z0))
                d = shapely.distance(P, road)
                to = np.minimum(6 - d, shapely.distance(P, walk)) if not walk.is_empty else 6 - d
                depth = -np.rint(14 * np.clip(d / np.maximum(.85, d + to), 0, 1)).astype("<i2")
            out += steps(depth)
        elif low_:  # how far below the land each corner is, of water how far its bed is below the surface: centimetres
            q = np.array(v, float) / Q + (x0, z0); out += steps(np.round(100 * (banks.bed(q) if k == WATER else (banks.low if low_ == 2 else banks.drop)(q))).astype("<i2"))
        if k == BANK and len(v):  # how far up each corner is
            P = shapely.points(np.array(v, float) / Q + (x0, z0))
            d0, d1 = shapely.distance(P, unary_union([gravel, road, track])), shapely.distance(P, less(M, unary_union([gravel, road, track, serv, lot, bank]).buffer(.02)))
            out += np.where(d0 < .06, 0, np.round(255 * d0 / np.maximum(d0 + d1, .01))).astype(np.uint8).tobytes()
        i_ = np.array(ix, "<u2" if len(v) < 65536 else "<u4"); out += np.frombuffer(i_.tobytes(), np.uint8).reshape(-1, i_.itemsize).T.tobytes()
    # edges, land or kerb on the left as drawn; clipped to this tile
    def edge(g, keep=None):
        o = []
        for p in polys(g):
            p = orient(p, 1)
            for r in [p.exterior] + list(p.interiors):
                l = LineString(r.coords).simplify(.08)
                l = l.intersection(b) if keep is None else l.intersection(b).intersection(keep)
                for s in getattr(l, "geoms", [l]):
                    if s.geom_type != "LineString": continue
                    C_ = [q16(a) for a in s.coords]
                    o += [(*a, *e) for a, e in zip(C_, C_[1:]) if a != e]
        return o
    # Even a mapped drive through a turning circle ends at the island.
    lots = unary_union([road, less(unary_union([less(drives, walk), high]), isles)])
    no_kerb = unary_union([gravel.buffer(.1) if not gravel.is_empty else gravel, dk.boundary.buffer(.1) if not dk.is_empty else dk])  # the side of a deck has its own wall
    if not dip.is_empty: no_kerb = unary_union([no_kerb, dip.buffer(.12)])  # it has walls
    if not landing.is_empty: apron = unary_union([apron, landing])
    if not apron.is_empty: no_kerb = unary_union([no_kerb, cut(apron, road.buffer(.03)).buffer(.08)])
    soft = None if no_kerb.is_empty else less(box(x0 - 41, z0 - 41, x0 + T + 41, z0 + T + 41), no_kerb)
    nb = box(x0 - 41, z0 - 41, x0 + T + 41, z0 + T + 41)
    # no bank under a deck, it would stick out of the asphalt; no parapet across the ends of a bridge
    if not high.is_empty:
        # Only the sides of the ramp need a face. The lot is level with the lawn.
        soft = less(nb if soft is None else soft, less(high, unary_union([road, apron])).buffer(.12))
    E = [edge(cut(lots, nb), soft), edge(cut(water, nb), None if dk.is_empty else less(nb, dk.buffer(.05))), edge(cut(dk, nb), water.buffer(-.3)) if not dk.is_empty else [],
         edge(cut(water, nb), dk.buffer(.05)) if not dk.is_empty else []]  # last: the banks a deck rests on
    top = []
    if banks:
        rail_ = [l for l, r_ in pick("quay", M) if r_]; up_ = [(a, e, h, g, 0) for a, e, h, g in banks.upright([((a[0] / Q + x0, a[1] / Q + z0), (a[2] / Q + x0, a[3] / Q + z0)) for a in E[1]]) if not any(l.distance(Point((a + e) / 2)) < .4 for l in quays.lines)]
        up_ += [(a, e, 0, 0, 1 + any(l.distance(Point((a + e) / 2)) < .1 for l in rail_)) for a, e in shore.faces(quays, b, water)]
        E[1] = [(*q16(a), *q16(e)) for a, e, *_ in up_]; top = [(-n, -n) if n else (round(h * 100), round(g * 100)) for _, _, h, g, n in up_]
    E.append([(*q16(a), *q16(e)) for _, (a, e) in heads if x0 <= (a[0] + e[0]) / 2 < x0 + T and z0 <= (a[1] + e[1]) / 2 < z0 + T])  # walls round the mouth of a pipe, which lies to their left
    for e in E: out += struct.pack("<I", len(e)) + np.array(e, "<i2").tobytes()
    out += struct.pack("<I", len(top)) + np.array(top, "<i2").tobytes()  # of the second kind, how far below the land it ends; -1: a wall of the city, -2: with a rail
    # buildings that stand here
    bl = []; sh = []; kinds = []
    for B_ in pick("bld", b):
        s, k, H, fl, seed, front, main, nm, x, z, y0, lk = B_
        o = s.representative_point()  # a wing goes with the tile it stands in, not with that of its building
        if not (x0 <= o.x < x0 + T and z0 <= o.y < z0 + T): continue
        P = [q16(a) for a in list(s.exterior.coords)[:-1]]
        P = [p for n, p in enumerate(P) if p != P[n - 1]]
        if len(P) < 3 or max(max(map(abs, p)) for p in P) > 32000: continue
        cp = convex(P); kinds.append(G.plan.get(id(B_)) if len(P) == len(s.exterior.coords) - 1 else None)
        ends = np.array(s.exterior.coords); mid = [((P[n][0] + P[(n + 1) % len(P)][0]) / 2, (P[n][1] + P[(n + 1) % len(P)][1]) / 2) for n in range(len(P))]
        for e, u, k_, t_, ch_, *at_ in G.seats.get(id(B_), []):  # corners may have been dropped: its wall is the one with the same middle
            m = q16((ends[e] + ends[e + 1]) / 2); w = min(range(len(P)), key=lambda n: math.dist(mid[n], m))
            sh.append((len(bl), w, 255 - int(u * 255), ord(shops.KINDS[k_][0].upper() if ch_ else shops.KINDS[k_][0]), G.sid.get(t_, 0), shops.SELLS.get(k_, 0), G.week.get(tuple(at_), -1)))
        bl.append(struct.pack("<BBHHhHHIBHB", k, fl, min(65535, int(H * 100)), int(y0 * 100), int(round(G.base[x, z] * 100)), G.lid[lk], seed, front, main, G.sid.get(nm, 0), len(P)) + np.array(P, "<i2").tobytes() +
                  struct.pack("<B", len(cp)) + b"".join(struct.pack("<B", len(q)) + bytes(q) for q in cp))
    out += struct.pack("<H", len(bl)) + b"".join(bl)
    out += struct.pack("<H", len(sh)) + b"".join(struct.pack("<HBBBHB", *q[:6]) for q in sorted(sh))
    tracks = unary_union([l.buffer(2.6) for l in pick("rail", M)])
    clear_foot = foot.buffer(.15, quad_segs=2)
    fe = fences(b, unary_union([road.buffer(.3), serv, blds, tracks, dip.buffer(.8), held, pit.buffer(.5), slab.buffer(.2), clear_foot]), prepared(unary_union([q[0].buffer(24, quad_segs=2) for q in pick("bld", M) if q[1] & 63 in (HOUSE, ROW)] or [Polygon()])), q16)
    out += struct.pack("<H", len(fe)) + b"".join(struct.pack("<hhhhB", *f) for f in fe)
    # trees: mapped ones, woods, street trees and yards
    tr = []
    deck = U([LineString(r["p"]).buffer(r["hw"] + 1) for r in pick("deck", M)] + [tracks.buffer(.6), dip.buffer(.9), held])  # nothing grows through a raised road or on a track
    full = unary_union([road, serv, foot, water, blds, lot, deck, pit, clear_, gravel if race else Polygon()]).buffer(1.2)
    shapely.prepare(full); tight = unary_union([road.buffer(.5), unary_union([serv, water, foot, lot]).buffer(.35), deck, blds.buffer(2.2)]); shapely.prepare(tight)
    pads = [(*q["m"], q["r"] + 7) for q in G.cfg.get("things", []) if q["type"] == "helipad"]
    def add(x, z, k, s):
        if any(math.hypot(x - a, z - b) < r for a, b, r in pads): return  # rotors
        if x0 <= x < x0 + T and z0 <= z < z0 + T and len(tr) < 1400: tr.append((*q16((x, z)), k, s))
    known = ij in G.known; bad = unary_union([road.buffer(.3), serv, water, deck, blds.buffer(.8)]); shapely.prepare(bad); tread = unary_union([foot, pit]).buffer(.45, quad_segs=2); shapely.prepare(tread)
    aged_ = U([LineString(r["p"]).buffer(45) for r in pick("road", M) if r["old"]]) if known else Polygon(); shapely.prepare(aged_)
    street = U([LineString(r["p"]).buffer(r["hw"] + 4.8) for r in pick("road", M) if r["rank"] >= 2]) if known else Polygon(); shapely.prepare(street)
    for p in pick("tree", b):
        x, z = offroad(p.x, p.y, .7) if known else (p.x, p.y)
        on_path = (known or mapped) and shapely.contains_xy(tread, x, z)
        in_walk = on_path and (G.core(x, z) and walk.contains(Point(x, z)) or fronts and shapely.contains_xy(shop, x, z)) and 0 < road.distance(Point(x, z)) < 1.5
        if on_path and not in_walk:  # leave room to pass a trunk
            q = shapely.ops.nearest_points(tread.boundary, Point(x, z))[0]; e = math.hypot(q.x - x, q.y - z)
            if e > 2.6: continue
            if e > .01: x, z = q.x + (q.x - x) / e * .05, q.y + (q.y - z) / e * .05
        if bad.contains(Point(x, z)): continue
        u = rnd(x, z); room_ = G.gap.get((p.x, p.y), 9); v = u * 7919 % 1  # to the next tree: a crown is about as wide as that
        if known and room_ < 2.2 and u < .5: continue
        grown = .62 if aged_.contains(Point(x, z)) else .34  # of those with room for it
        s = 150 if not known or in_walk else int(74 + v * 20) if room_ < 3.6 else int(78 + v * 34) if room_ < 5.5 else 135 + int(v * 110) if u * 104729 % 1 < grown else int(88 + v * 42)
        k = int(u * 5)
        if known and s != 150:
            green, cm = G.kin.get((p.x, p.y), (-1, 0))
            if cm: s = 80 if cm < 12 else 100 if cm < 22 else 120 if cm < 35 else 165 if cm < 45 else 215 if cm < 52 else 240 if cm < 75 else 250  # from 233 on 17 m, from 246 on 21 m, see leafy() in src/kit_trees.inc
            if green < 0: green = 0 if isle_.contains(Point(p.x, p.y)) or rnd(int(x // 12), int(z // 12)) >= (.2, .1, .15, .16)[G.era(x, z)] or shapely.contains_xy(street, x, z) else 2 if v < .26 else 1  # in the yards, where nobody has written it down: so many are green on the spring aerial
            if green: k = 7 if green == 2 else 5 if (cm >= 25 if cm else s >= 112) else 6; s = {5: 165, 6: 100, 7: 80}[k]  # evergreen: high, half grown, a column
        elif known and not in_walk: s = 151
        if (h := G.high.get((round(p.x, 1), round(p.y, 1)))) is not None:  # as high as the lidar saw it; which are green is a guess
            s = int(min(250, max(74, 74 + (h - 3) * 14.5))); k = int(u * 5)
            if v < .2: k = 5 if h > 11 else 6 if h > 6 else 7; s = {5: 165, 6: 100, 7: 80}[k]
        add(x, z, k, s)
    def scatter(g, gap, kinds, keep, sz):
        if g.is_empty or g.area < 20: return
        n = int(T / gap); rng = np.random.default_rng(i * 9973 + j * 7 + int(gap * 10))
        X, Z = np.meshgrid(np.arange(n), np.arange(n))
        X = x0 + (X + rng.random(X.shape)) * gap; Z = z0 + (Z + rng.random(Z.shape)) * gap
        m = shapely.contains_xy(g, X, Z) & ~shapely.contains_xy(full, X, Z) & (rng.random(X.shape) < keep)
        for x, z in zip(X[m], Z[m]): add(x, z, int(rng.integers(kinds)), int(rng.integers(*sz)))
    def layer(*k): return unary_union([g for q, g in lay if q in k]) if any(q in k for q, _ in lay) else Polygon()
    scatter(layer(WOOD), 6.8, 5, .85, (120, 255))
    scatter(cut(less(U(pick("grove", M)), layer(WOOD)), b), 7.5, 5, .6, (110, 235))  # clumps and avenues on the land of plants
    for q in G.play.trees: add(*q)
    if not known and ij not in G.grown:
        scatter(layer(YARD), 15, 5, .42, (70, 200)); scatter(layer(GRASS), 26, 5, .22, (90, 220))
        scatter(cut(layer(GRASS), U(pick("park", b))), 11, 5, .5, (150, 255))  # a park is mostly old trees
    for r in pick("road", M) if not known and ij not in G.grown else ():  # street trees, in the verge or just behind the pavement
        if r["core"] or r["tunnel"] or not G.town(r) or r["rank"] < 3: continue
        aged = r["old"]; l = LineString(r["p"]); gap = 10.5 if aged else 15
        for sd in (-1, 1):
            for n in range(int((l.length - 24) / gap) + 1 if l.length > 30 else 0):
                u = rnd(r["sid"], n, sd, r["n0"])
                if u > (.72 if aged else .42): continue
                d = 12 + n * gap + (u * 40 % 1 - .5) * 4; p, q = l.interpolate(d), l.interpolate(d + 1); e = math.hypot(q.x - p.x, q.y - p.y) or 1
                o = r["hw"] + (4.9 if r["rank"] < 5 or u * 97 % 1 < .5 else .85)
                x, z = p.x - (q.y - p.y) / e * o * sd, p.y + (q.x - p.x) / e * o * sd
                if not shapely.contains_xy(tight, x, z): add(x, z, int(u * 1000) % 5, (178 if aged else 118) + int(u * 7919) % (75 if aged else 60))
    out += struct.pack("<H", len(tr)) + b"".join(struct.pack("<hhBB", *t) for t in tr)
    here = lambda x, z: x0 <= x < x0 + T and z0 <= z < z0 + T
    ours = unary_union([pit, slab])
    fx = [q for q in pick("fixed", b) if here(q[1], q[2]) and (deck.is_empty or not deck.contains(Point(q[1], q[2]))) and not ours.contains(Point(q[1], q[2]))]
    # offroad knows the lane widths. The surveyed asphalt can reach past them.
    # Move a lamp or hydrant just onto the walk, never a pole carrying wires.
    if real and fx and not walk.is_empty:
        for n, (k, x, z, a) in enumerate(fx):
            if k not in (LAMP, LAMP2, POSTTOP, HYDRANT) or not shapely.contains_xy(road, x, z): continue
            p = Point(x, z); lip = shapely.ops.nearest_points(road.boundary, p)[0]; d = lip.distance(p)
            if not .001 < d < 2: continue
            u, v = lip.x + (lip.x - x) * .55 / d, lip.y + (lip.y - z) * .55 / d
            q = Point(u, v)
            if not here(u, v) or not walk.contains(q) or bad.contains(q) or landing.contains(q) or ours.contains(q): continue
            if any(i != n and math.hypot(u - t[1], v - t[2]) < .9 for i, t in enumerate(fx)) or any(q.distance(t) < 1 for t in pick("tree", q.buffer(1))): continue
            fx[n] = (k, u, v, a)
    out += struct.pack("<BH", ij in G.known, len(fx)) + b"".join(struct.pack("<BhhB", k, *q16((x, z)), int(a / math.tau * 256) % 256) for k, x, z, a in fx)
    wr = [q for q in pick("wire", b) if here((q[0] + q[2]) / 2, (q[1] + q[3]) / 2)]
    out += struct.pack("<H", len(wr)) + b"".join(struct.pack("<hhhh", *q16(q[:2]), *q16(q[2:])) for q in wr)
    wl = []; clear = unary_union([road.buffer(.6), serv, water, blds.buffer(.25), deck, dip.buffer(4), pit.buffer(.3), slab.buffer(.1), clear_foot])
    high_ = [q.buffer(1.5) for q, _ in pick("quay", M)]
    for l, k in pick("wall", b):
        if high_: l = l.difference(unary_union(high_))  # the same wall, built as one that holds a bank: see city_shore.py
        if l.is_empty: continue
        g = less(l.simplify(.12).intersection(b), clear)
        for q in getattr(g, "geoms", [g]):
            if q.geom_type == "LineString" and q.length > 1.2:
                P = [q16(a) for a in q.coords]; wl += [(k, P[n:n + 200]) for n in range(0, len(P) - 1, 199)]
    out += struct.pack("<H", len(wl)) + b"".join(struct.pack("<BB", k, len(P)) + np.array(P, "<i2").tobytes() for k, P in wl)
    if G.plan and bl: out += houses.block(kinds)
    out += hours.block([q[6] for q in sorted(sh)])
    return ij, zlib.compress(bytes(out), 9), ras


def opened(name, layer):  # what tools/city_open.py fetched
    p = f"{ROOT}/citydata/{name}/open/{layer}.json"
    if not os.path.exists(p): return []
    with open(p) as f: return json.load(f)


def offroad(x, z, d):  # out of the carriageway: the widths of the roads are a guess, the place of the thing is not
    p = Point(x, z)
    if any(g.contains(p) for g in pick("isle", p)): return x, z
    for _ in range(2):
        for r in pick("road", p.buffer(12)):
            l = LineString(r["p"]); e = l.distance(p); w = r["hw"] + r.get("edge", 0) + d
            if e < w and e > .05:
                q = l.interpolate(l.project(p)); p = Point(q.x + (p.x - q.x) / e * w, q.y + (p.y - q.y) / e * w)
    return p.x, p.y


LAMP, POSTTOP, HYDRANT, POLE, POLELAMP, STOP, YIELD, MAIL, RACK, BENCH, TRASH, PHONE, LAMP2, BOARD, BOARD2, LOTLIGHT = range(16)


def fixtures(c, name, roads, nodes, B):
    """What the city has on its own maps: street lights, hydrants, poles with the wires between them, stop and yield signs. Also marks the ends of roads where one must stop."""
    got = {k: [(*c.xy(*l[0]), t) for t, l in opened(name, k)] for k in ("lamp", "hydrant", "pole", "sign", "tree")}
    for k, d in (("hydrant", 16), ("pole", 1.8), ("lamp", 1.2)):  # a replaced one stays on the city's list beside the new one
        t = STRtree([Point(q[:2]) for q in got[k]]); gone = set()
        for i, q in enumerate(got[k]):
            if i not in gone: gone |= {int(j) for j in t.query(Point(q[:2]), predicate="dwithin", distance=d) if j > i}
        got[k] = [q for i, q in enumerate(got[k]) if i not in gone]
    got["pole"] = [q for q in got["pole"] if all(math.dist(q[:2], n) > 2 for n in c.cfg.get("nopole", []))]  # lights of a plaza among them, that the newest aerial shows without a wire
    c.known = {(int((x - c.x0) // T) + a, int((z - c.z0) // T) + b) for k in got for x, z, _ in got[k] for a in (-1, 0, 1) for b in (-1, 0, 1)}
    o = []; wires = []; bt = STRtree([b[0] for b in B])
    def stands(x, z):
        p = Point(x, z)
        if any(g.contains(p) for g in pick("isle", p)): return True
        return not any(LineString(r["p"]).distance(p) < r["hw"] + r.get("edge", 0) + .15 for r in pick("road", p.buffer(12))) and not len(bt.query(p, predicate="intersects"))
    lamps = [q for q in got["lamp"] if (q[2].get("PublicCartoSymbolType") or "?")[0] in "12P"]
    if got["pole"]:
        # a pole without a light carries wires if it stands in a line of its like. A light on an arm can hang on such a pole
        P = np.array([q[:2] for q in got["pole"]]); L_ = np.array([q[:2] for q in got["lamp"]]); lt = STRtree(shapely.points(L_))
        lit = np.zeros(len(P), bool); lit[lt.query(shapely.points(P), predicate="dwithin", distance=2.2)[0]] = True
        bare = P[~lit]; arm = np.array([q[:2] for q in lamps if q[2]["PublicCartoSymbolType"][0] == "1"])
        V = np.concatenate([bare, arm]); nb = len(bare); far = np.hypot(*V.T) > c.corer
        vt = STRtree(shapely.points(V)); a, b = vt.query(shapely.points(V), predicate="dwithin", distance=62)
        m = (a < b) & (a < nb) & far[a] & far[b]; a, b = a[m], b[m]; d = np.hypot(*(V[a] - V[b]).T); m = d > 14; a, b, d = a[m], b[m], d[m]
        seg = shapely.linestrings(np.stack([V[a], V[b]], 1)); hit = np.zeros(len(a), bool); hit[bt.query(seg, predicate="intersects")[0]] = True
        at = defaultdict(list); mate = {}
        def root(i):
            while mate.get(i, i) != i: i = mate[i]
            return i
        for k in np.argsort(d):
            i, j = int(a[k]), int(b[k])
            if hit[k] or len(at[i]) > 1 or len(at[j]) > 1: continue
            u = (V[j] - V[i]) / d[k]
            if any(np.dot(V[n] - V[i], u) > -.75 * math.dist(V[n], V[i]) for n in at[i]) or any(np.dot(V[n] - V[j], -u) > -.75 * math.dist(V[n], V[j]) for n in at[j]): continue
            at[i].append(j); at[j].append(i); mate[root(i)] = root(j)
        size = defaultdict(int)
        for i in list(at): size[root(i)] += i < nb
        lots_ = STRtree(c.parking); lot = {int(i): int(k) for i, k in zip(*lots_.query(shapely.points(bare), predicate="within"))}; full = Counter(root(i) for i in lot if i in at)
        on = [i for i in at if at[i] and size[root(i)] > 2 and full[root(i)] <= size[root(i)] / 2]; put = {}  # a row of them on a parking lot are its lights
        for i in on:
            x, z = offroad(*V[i], .5); n = at[i]; e = V[n[-1]] - V[n[0]] if len(n) > 1 else V[n[0]] - V[i]; w = math.atan2(e[1], e[0]) + math.pi / 2  # its crossarm lies across the wires
            if i >= nb:
                r = min(pick("road", Point(x, z).buffer(30)), key=lambda r: LineString(r["p"]).distance(Point(x, z)), default=None)
                if r: l = LineString(r["p"]); q = l.interpolate(l.project(Point(x, z))); w = math.atan2(q.y - z, q.x - x)
            put[i] = (x, z); o.append((POLE if i < nb else POLELAMP, x, z, w))
        wires = [(*put[i], *put[j]) for i in on for j in at[i] if i < j]
        hung = {tuple(V[i]) for i in on if i >= nb}
        n = set(on)
        for i, k in lot.items():  # one without wires on a parking lot lights it
            q = Point(V[i])
            if i in n or any(l.distance(q) < w + .2 for l, w in pick("service", q.buffer(4))): continue
            E = np.array(c.parking[k].minimum_rotated_rectangle.exterior.coords)[:3]; e = max((E[1] - E[0], E[2] - E[1]), key=lambda v: math.hypot(*v)); o.append((LOTLIGHT, *V[i], math.atan2(e[1], e[0])))
    else: hung = set()
    had = []; post = STRtree([Point(q[1:3]) for q in o]) if o else STRtree([Point(0, 0)])
    told = [q["m"] for q in c.cfg.get("things", []) if q.get("type") == "board" and "m" in q]  # described by hand
    for _, l in opened(name, "board"):  # signs that stand by themselves at the road, each a line as wide as it is: those of shops, offices and schools
        P = np.array([c.xy(*p) for p in l]); m = Point((P[0] + P[-1]) / 2); d = P[-1] - P[0]; w = math.hypot(*d)
        if not 1.5 <= w <= 7: continue
        road = min((r for r in pick("road", m.buffer(32)) if r["rank"] in (2, 3)), key=lambda r: LineString(r["p"]).distance(m), default=None)
        if road is None or not .5 < LineString(road["p"]).distance(m) < 32: continue
        near = {B[i][1] & 63 for i in bt.query(m, predicate="dwithin", distance=60)}
        if not near & {STORE, ROW, OFFICE, CIVIC} or any(B[i][1] & 63 == CANOPY for i in bt.query(m, predicate="dwithin", distance=30)) or any(math.dist(q, m.coords[0]) < 25 for q in had) or any(math.dist(q, m.coords[0]) < 18 for q in told): continue  # a petrol station has its own
        d /= w; w = min(1.5, w / 2) if w >= 2.4 else 1.0; l = LineString(road["p"]); q = l.interpolate(l.project(m)); v = np.array([m.x - q.x, m.y - q.y]); x, z = offroad(m.x, m.y, 3.6 + w * abs(float(d @ v)) / math.hypot(*v)); g = LineString([(x - d[0] * w, z - d[1] * w), (x + d[0] * w, z + d[1] * w)])
        if len(bt.query(g.buffer(.5), predicate="intersects")) or len(post.query(g, predicate="dwithin", distance=.6)) or not all(stands(*q) for q in g.coords) or any(l.distance(g) < v + .4 for l, v in pick("service", g.buffer(5))): continue
        had.append((x, z)); o.append((BOARD if w > 1.1 else BOARD2, x, z, math.atan2(d[1], d[0])))
    for x, z, t in lamps:
        if (x, z) in hung: continue
        k = t["PublicCartoSymbolType"]; o.append((POSTTOP if k[0] == "P" else LAMP2 if k[0] == "2" else POLELAMP if "ood" in (t.get("PoleMaterial") or "") and math.hypot(x, z) > c.corer else LAMP, *offroad(x, z, .5), math.radians(-(t.get("Rotation") or 0) - 90)))
    for x, z, _ in got["hydrant"]: x, z = offroad(x, z, .7); o.append((HYDRANT, x, z, rnd(x, z) * math.tau))
    for q in c.el:  # and what people have mapped, turned to the road it stands on
        k = {"post_box": MAIL, "letter_box": MAIL, "bicycle_parking": RACK, "bench": BENCH, "waste_basket": TRASH, "telephone": PHONE}.get(q.get("tags", {}).get("amenity"))
        if k is None or q["type"] != "node": continue
        x, z = offroad(*c.xy(q["lat"], q["lon"]), .8); r = min(pick("road", Point(x, z).buffer(60)), key=lambda r: LineString(r["p"]).distance(Point(x, z)), default=None); ux, uz = 1, 0
        if r: l = LineString(r["p"]); p = l.interpolate(l.project(Point(x, z))); ux, uz = p.x - x, p.y - z
        o.append((k, x, z, math.atan2(-uz, -ux) if k in (MAIL, PHONE) else math.atan2(ux, -uz)))
    ends = defaultdict(list)
    for i, r in enumerate(roads):
        if r["rank"] < 2 and not r["town"]: continue
        for e, n in ((1, r["n1"]), (0, r["n0"])):
            if r["f"] if e else r["b"]: ends[n].append((i, e))
    ns = [n for n in ends if not nodes[n][3]]; nt = STRtree([Point(nodes[n][0], nodes[n][2]) for n in ns]); lone = 0
    deg = Counter(n for r in roads for n in (r["n0"], r["n1"])); reach = defaultdict(float); lesser = defaultdict(int)
    for r in roads:
        for n in (r["n0"], r["n1"]): reach[n] = max(reach[n], r["hw"]); lesser[n] = max(lesser[n], r["rank"])
    found = []
    for x, z, t in got["sign"]:
        k = {"STOP": STOP, "YIEL": YIELD}.get(t.get("SignCode"))
        if k is None: continue
        best = None
        for m in nt.query(Point(x, z).buffer(30), predicate="intersects"):
            for i, e in ends[ns[m]]:
                p = roads[i]["p"] if e else roads[i]["p"][::-1]; g = LineString(p); h = Point(p[-1]); f = g.interpolate(max(0, g.length - 14)); l = h.distance(f)
                if l < 1 or k == STOP and deg[ns[m]] == 1 and g.length < 6: continue
                ux, uz = (h.x - f.x) / l, (h.y - f.y) / l
                s = (h.x - x) * ux + (h.y - z) * uz; side = (x - h.x) * -uz + (z - h.y) * ux  # how far short of the junction it stands, and how far to the right of those who come
                if s < 1 or side < roads[i]["hw"] * .4 or side > roads[i]["hw"] + 14 or deg[ns[m]] == 2 and s > 20: continue  # where only two roads meet nothing crosses: that far off it is for another place
                main = roads[i]["rank"] < lesser[ns[m]]
                if main and side > roads[i]["hw"] + 9: continue
                over = max((roads[k]["hw"] for k, _ in ends[ns[m]] if k != i), default=4)
                v = deg[ns[m]] == 2, abs(s - over - 3) * .5 + abs(side - roads[i]["hw"] - 2) + 5 * (k == STOP and main)  # a joint only without a junction near, and in doubt the side street stops
                if best is None or v < best[0]: best = (v, i, e, math.atan2(-uz, -ux), ns[m])
        if best is None: lone += 1; continue  # that of a parking lot, most likely
        found.append((k, *best, x, z))
    # Some dots belong to a parking lot or the other arm of a staggered junction.
    checked = {}
    data = crossings.read(f"{ROOT}/tools/cities/{name}.roads.json")
    for x, z, streets in data.get("stops", []):
        n = ns[nt.nearest(Point(x, z))]
        if math.dist((nodes[n][0], nodes[n][2]), (x, z)) > 4: continue
        arms = [(i, e) for i, e in ends[n] if roads[i]["name"] in streets]
        if not arms: continue
        checked[n] = arms
        for i, e in arms:
            p = roads[i]["p"] if e else roads[i]["p"][::-1]; g = LineString(p)
            f = g.interpolate(max(0, g.length - 14)); a = math.atan2(f.y - p[-1][1], f.x - p[-1][0])
            found.append((STOP, (True, 100), i, e, a, n, *p[-1]))
    # The city's symbols can be 25 m back, and the plate "all way" drawn as one more.
    had = set(); moved = Counter(); gt = STRtree([Point(q[:2]) for q in got["tree"]] or [Point(1e9, 0)]); post = STRtree([Point(q[1:3]) for q in o] or [Point(1e9, 0)])
    def free(x, z, walk):
        p = Point(x, z)
        return (stands(x, z) and not len(bt.query(p, predicate="dwithin", distance=.6)) and not len(gt.query(p, predicate="dwithin", distance=1)) and not len(post.query(p, predicate="dwithin", distance=.9))
                and not any(l.distance(p) < w + .5 for l, w in pick("service", p.buffer(5))) and not any(g.contains(p) for g in pick("asphalt", p)) and not any(l.distance(p) < .4 for l, _ in pick("fence", p.buffer(1)))
                and (walk or not any(g.contains(p) for g in pick("paved", p)) and not any(q[0].distance(p) < q[1] + .1 for q in pick("path", p.buffer(3)))))
    for k, _, i, e, a, n, x, z in sorted(found):
        if k == STOP:
            if n in checked and (i, e) not in checked[n]: continue
            if roads[i]["ring"]: continue
            # A change of lane count alone is no place for a stop.
            if deg[n] == 2 and roads[i]["name"] and any(j != i and roads[j]["name"] == roads[i]["name"] for j, _ in ends[n]): continue
        if (i, e) in had: moved["one more for the same end"] += 1; continue
        had.add((i, e)); r = roads[i]; g = LineString(r["p"] if e else r["p"][::-1]); w = r["hw"] + r.get("edge", 0); end = .8 if deg[n] == 2 else 5.2 if deg[n] < 2 else reach[n] + 4.2
        # On a flared corner follow the walk back to the stop bar.
        if k == STOP and deg[n] >= 3 and g.length >= reach[n] + 10:
            near = Point(g.coords[-1])
            backs = []
            ramps, lines = c.tree["ramp"]
            for j in ramps.query(near.buffer(reach[n] + 14)) if ramps is not None else ():
                if r["rank"] > 4 and not c.markings[j] & 1: continue
                line = lines[j]
                h = g.intersection(line)
                if h.geom_type != "Point" or h.is_empty: continue
                at = g.length - g.project(h)
                if not reach[n] + 6 < at < reach[n] + 14 or at + 8 > g.length: continue
                if min(line.project(h), line.length - line.project(h)) < r["hw"] * .7: continue
                backs.append(at + 2.15)
            if backs: end = min(backs)
        if k == STOP:
            # At broad flares and entrances the real bar can lie a car length farther back.
            for X, Z, street, bx, bz in data.get("bars", []):
                if street != r["name"] or math.dist(g.coords[-1], (X, Z)) > 2: continue
                p = Point(bx, bz)
                back = g.length - g.project(p)
                if 3 < back < min(35, g.length - 3) and g.distance(p) <= w + 1:
                    end = r.setdefault("bar", {})[e] = round(back, 2)
                    # A bend beyond the bar must not turn the sign away from the driver.
                    before, after = (g.interpolate(g.length - end + u) for u in (-1, 1))
                    a = math.atan2(before.y - after.y, before.x - after.x)
                    break
        x, z = offroad(x, z, .8); p = Point(x, z); s = g.length - g.project(p) - end; out = g.distance(p) - w
        # A stop should stand close to the bar, on the driver's right.
        near = -2 <= s <= 3 if k == STOP else -3 <= s <= 5
        if not (near and out <= 3.6 and stands(x, z) and (k != STOP or not any(q.contains(p) for q in pick("asphalt", p)))):
            def at(s, out):
                d = max(0, g.length - end - s); p, q = g.interpolate(max(0, d - .5)), g.interpolate(min(g.length, d + .5)); l = p.distance(q); m = g.interpolate(d)
                return m.x - (q.y - p.y) / l * (w + out), m.y + (q.x - p.x) / l * (w + out)
            along = ([s] if near else []) + [1, 2, 0, 3, -1, 4, 5]
            q = next((q for walk, far in ((False, False), (True, False), (True, True)) for s_ in along for d in ((4, 5, 6) if far else (1.8, 1.2, 2.5, 3.2, .8)) if free(*(q := at(s_, d)), walk)), None)
            if q is None and k == STOP:
                # Look beyond the flare before giving up on the corner.
                q = next((q for d in (7, 8, 9.5) for s_ in along if free(*(q := at(s_, d)), True)), None)
            if q is None and k == STOP and abs(s) > 6:
                # A hedge or drive can leave only the narrow verge.
                q = next((q for s_ in along for d in (.9, 1.6, 2.5, 3.5, 5) if stands(*(q := at(s_, d))) and not any(t.contains(Point(q)) for t in pick("asphalt", Point(q)))), None)
            moved["left where drawn: no room" if q is None else "moved along" if not near else "moved to the kerb"] += 1
            if q: x, z = q
            elif not stands(x, z): x, z = at(1, .9)
        else: moved["as drawn"] += 1
        if k == STOP and stands(x, z): r["halt"] = r.get("halt", 0) | (1 if e else 2)
        o.append((k, x, z, a))
    print("  stop and yield signs:", dict(moved))
    for i, (k, x, z, a) in enumerate(o):  # a light in a cut stands on its wall
        for g in c.cuts + c.bores:
            t = g.axis.project(Point(x, z)); q = g.axis.interpolate(t); d = q.distance(Point(x, z))
            if k in ((LAMP, LAMP2, POLELAMP, POSTTOP) if g in c.cuts else (LAMP, LAMP2, POLELAMP, POSTTOP, POLE)) and .5 < t < g.axis.length - .5 and .1 < d < g.W + .9 and not g.lid[0] - 1 < t < g.lid[1] + 1: v = (g.W + 1) / d; o[i] = (k, q.x + (x - q.x) * v, q.y + (z - q.y) * v, a)
    n = len(o); o = [q for q in o if stands(q[1], q[2])]; print("  left out, in a road or a house:", n - len(o))
    c.tree["wall"] = tree([(LineString([c.xy(*p) for p in l]), t.get("WallType") or 0) for t, l in opened(name, "wall") if len(l) > 1], lambda q: q[0])
    c.tree["fixed"] = tree(o, lambda q: Point(q[1], q[2])); c.tree["wire"] = tree(wires, lambda q: Point((q[0] + q[2]) / 2, (q[1] + q[3]) / 2))
    print("  from the city:", dict(Counter("lamp posttop hydrant pole polelamp stop yield mail rack bench trash phone lamp2 board board2 lotlight".split()[q[0]] for q in o)), "wires", len(wires), "signs that belong to no road", lone, "trees", len(got["tree"]))
    return [Point(q[:2]) for q in got["tree"]]


def kin(c, name, trees):
    """What the city's foresters say about a tree of the map: (0 leafy, 1 spruce, fir or pine, 2 cedar; centimetres through the trunk or 0)."""
    l = opened(name, "tree2")
    if not l: return {}
    kind = lambda n: 1 if n.startswith(("Spruce", "Pine", "Fir", "Hemlock", "Douglas")) else 2 if n.startswith(("Cedar", "Juniper", "Yew", "Arbor")) else 0
    i, k = STRtree([Point(c.xy(*q[1][0])) for q in l]).query_nearest(trees, max_distance=3, all_matches=False)
    o = {(trees[a].x, trees[a].y): (kind(l[b][0].get("CommonName") or ""), l[b][0].get("Diameter") or 0) for a, b in zip(i, k)}
    print("  trees with a kind and a size:", len(o), "of", len(trees), dict(Counter(q[0] for q in o.values()))); return o


def unpainted(c, name, roads, B, bt):
    """Collectors without a yellow line: up to 5000 cars a day; where nobody counted, as along the rest of the street, else among houses only. bt: middles of B."""
    vol = [(LineString([c.xy(*p) for p in l]), t["VolumeCount"]) for t, l in opened(name, "volume") if t.get("VolumeCount") and len(l) > 1]; vt = STRtree([l for l, _ in vol]); many = {}
    main = [i for i, r in enumerate(roads) if r["rank"] == 3 and r["b"]]; at = defaultdict(list)
    for i in main:
        r = roads[i]; m = LineString(r["p"]).interpolate(.5, normalized=True); k = vt.query(m.buffer(9), predicate="intersects")
        if len(k): many[i] = max(vol[j][1] for j in k)
        for n in (r["n0"], r["n1"]): at[n, r["name"]].append(i)
    todo = list(many)
    for i in todo:
        for n in (roads[i]["n0"], roads[i]["n1"]):
            for j in at[n, roads[i]["name"]] if roads[i]["name"] else ():
                if j not in many: many[j] = many[i]; todo.append(j)
    for i in main:
        if i in many: roads[i]["plain"] = many[i] <= 5000; continue
        k = [B[j][1] & 63 for j in bt.query(LineString(roads[i]["p"]).buffer(45), predicate="intersects")]; roads[i]["plain"] = len(k) > 3 and all(q in (HOUSE, SHED) for q in k)
    print("  collectors:", len(main), "pieces, counted or beside a count", len(many), "without a line", sum(roads[i]["plain"] for i in main))


def prepared(g):
    shapely.prepare(g); return g


def forecourts(c, B, roads, A):
    """Every petrol station gets a roof over its pumps where the map has none: on open ground beside it, along the road."""
    say_ = [0, 0]; T_ = STRtree([b[0] for b in B]); R_ = STRtree([LineString(r["p"]) for r in roads]); L_ = STRtree(A["lot"]); S_ = STRtree([l for l, w in A["service"]]); new = []
    for q in c.el:
        t = q.get("tags", {})
        if t.get("amenity") != "fuel": continue
        g = None if q["type"] == "node" else geom(c, q)
        p = Point(c.xy(q["lat"], q["lon"])) if g is None and q["type"] == "node" else g.centroid if g is not None else None
        if p is None: continue
        if any(B[i][1] & 63 == CANOPY for i in T_.query(p.buffer(45), predicate="intersects")) or any(b[0].distance(p) < 45 for b in new): say_[0] += 1; continue
        M = p.buffer(48); near = [roads[i] for i in R_.query(M, predicate="intersects")]
        room = M.difference(unary_union([B[i][0].buffer(3.5) for i in T_.query(M)] + [LineString(r["p"]).buffer(r["hw"] + 5.5) for r in near]))
        hard = unary_union([A["lot"][i] for i in L_.query(M)] + [A["service"][i][0].buffer(7) for i in S_.query(M)] + ([g] if g is not None else []))
        a = 0.0
        if near:
            l = LineString(min(near, key=lambda r: LineString(r["p"]).distance(p))["p"]); d = l.project(p); e, f = l.interpolate(max(0, d - 2)), l.interpolate(d + 2); a = math.atan2(f.y - e.y, f.x - e.x)
        for ground in (room.intersection(hard), room):
            shapely.prepare(ground); best = None
            for i in range(-11, 12):
                for j in range(-11, 12):
                    for w, dp in ((15, 8.4), (10, 7)):
                        s = shapely.affinity.translate(shapely.affinity.rotate(box(-w / 2, -dp / 2, w / 2, dp / 2), a, origin=(0, 0), use_radians=True), p.x + i * 4, p.y + j * 4)
                        k = math.hypot(i, j) * 4 + (6 if w < 12 else 0)
                        if (best is None or k < best[0]) and ground.contains(s.buffer(.8)): best = (k, s)
            if best: break
        if not best: continue
        s = orient(best[1], 1); x, z = s.centroid.x, s.centroid.y
        new.append((s, CANOPY, 6.0, 1, int(rnd(q["id"]) * 65535), 0, 0, "", x, z, 0.0, "")); say_[1] += 1
    B += new; print("  petrol stations:", say_[0], "with a roof on the map,", say_[1], "given one,", len(new))


def parked_planes(c):
    """Kinds 10 and 11: light planes on the smaller aprons, helicopters on helipads and one beside the planes. The name says which way they face, in degrees."""
    o = []; keep = []; ways = []; ap = []
    for q in c.el:
        t = q.get("tags", {}); k = t.get("aeroway")
        if k == "helipad":
            p = Point(c.xy(q["lat"], q["lon"])) if q["type"] == "node" else geom(c, q).centroid
            if all(p.distance(e) > 30 for e in keep): keep.append(p); o.append((11, 90, p.x, p.y))
        elif k in ("taxiway", "runway") and q["type"] == "way": ways.append(LineString([c.xy(g["lat"], g["lon"]) for g in q["geometry"]]).buffer(8 if k == "taxiway" else 30))
        elif k == "apron" and (g := geom(c, q)) is not None and 500 < g.area < 14000: ap.append(g)
    clear = unary_union(ways + [q[0].buffer(2) for g in ap for q in pick("bld", g.buffer(10))]) if ap else None
    for g in sorted(ap, key=lambda g: -g.area):
        free = g.difference(clear).buffer(-5.5); E = np.array(g.minimum_rotated_rectangle.exterior.coords)[:3]
        e = max((E[1] - E[0], E[2] - E[1]), key=lambda v: math.hypot(*v)); u = e / math.hypot(*e); v = np.array([-u[1], u[0]])
        if free.is_empty: continue
        m = np.array(g.centroid.coords[0]); n = 0
        for r in (-1, 0, 1):
            for k in range(-6, 7):
                p = Point(m + u * k * 13.5 + v * r * 19)
                if n < 8 and free.contains(p) and all(p.distance(q) > 12 for q in keep):
                    keep.append(p); n += 1; o.append((11 if len(o) == 6 else 10, int(math.degrees(math.atan2(v[1], v[0])) + (rnd(int(p.x), int(p.y)) - .5) * 12) % 360, p.x, p.y))
    say_ = sum(q[0] == 10 for q in o); print("  parked at the airport:", say_, "planes; helicopters:", len(o) - say_, o[:9])
    return o


def stalls(g):  # of one parking lot
    M = g.buffer(12)
    solid = unary_union([q[0].buffer(.7) for q in pick("bld", M)] + [LineString(r["p"]).buffer(r["hw"] + r.get("edge", 0) + ((4.8 if r["core"] else 3.6) if r["rank"] >= 2 and G.town(r) else .6)) for r in pick("road", M)] + pick("water", M) + [q[0].buffer(.35) for q in pick("fence", M)] + [p.buffer(1.7) for p in pick("tree", M)] + [Point(q[1:3]).buffer(.35) for q in pick("fixed", M) if q[0] in (BOARD, BOARD2, LOTLIGHT)]); yellow = 2 * (rnd(round(g.centroid.x), round(g.centroid.y)) < .5)  # half the lots
    ways = unary_union([l.buffer(w - .05 if w < 3 else lots.HALF - .5, cap_style=2) for l, w in pick("service", M)])
    doors = [q[0] for q in pick("bld", g.buffer(30)) if q[0].area > 350]
    try: return [[*r[:6], r[6] + yellow] for p in polys(g) for r in lots.rows(p, [l for q in pick("aisle", p) for l in getattr(q.intersection(p.buffer(1)), "geoms", [q.intersection(p.buffer(1))]) if l.geom_type == "LineString" and l.length > 5], ways, solid, unary_union(doors) if doors else None)]
    except shapely.errors.GEOSException: return []


def tighter(d):
    if not d: return d
    import zopfli.zlib
    u = zlib.decompress(d); return min(zopfli.zlib.compress(u, numiterations=5), d, key=len)


def squeeze(path):
    """The same tiles in 4 % fewer bytes, any zlib reads them: takes minutes, so once, at the very end. GitHub refuses a file of 100 MB."""
    with open(path, "rb") as f: a = f.read()
    at = 16 + struct.unpack_from("<I", a, 12)[0]; n = (struct.unpack_from("<I", a, at)[0] - at) // 12; D = np.frombuffer(a, "<u4", 3 * n, at).reshape(-1, 3).copy()
    with Pool(CORES) as p: body = p.map(tighter, [a[q:q + l] for q, l, _ in D.tolist()], 16)
    D[:, 1] = [len(d) for d in body]; D[:, 0] = at + 12 * n + np.concatenate([[0], np.cumsum(D[:-1, 1].astype(np.int64))])
    with open(path + ".tmp", "wb") as f: f.write(a[:at] + D.astype("<u4").tobytes()); f.writelines(body)
    os.replace(path + ".tmp", path); print(f"{path} {len(a) / 1e6:.1f} MB, squeezed {os.path.getsize(path) / 1e6:.1f} MB")


def by_town(c, p):
    """A street or a lot is about, and no water but the creek's own: where such a creek ends there is a pipe."""
    near = lambda k, d: (t := c.tree[k][0]) is not None and len(t.query(Point(p), predicate="dwithin", distance=d)) > 0
    return (near("road", 70) or near("lot", 40)) and not near("water", 6)


def tree(l, f=lambda g: g): return (STRtree([f(g) for g in l]) if l else None, l)


def doors(c, B, roads, sid):
    """Before the doors of churches of every faith (12) and of kitchens that feed people (13, more under "kitchens"): where a good deed is done, see deeds.h."""
    at = []
    for q in c.el:
        t = q.get("tags", {}); k = 12 if t.get("amenity") == "place_of_worship" else 13 if t.get("social_facility") in ("food_bank", "soup_kitchen") else 0
        if not k or "name" not in t: continue
        g = Point(c.xy(q["lat"], q["lon"])) if q["type"] == "node" else geom(c, q)
        if g is not None and not g.is_empty: at.append((k, t["name"], g))
    at += [(13, n, Point(c.xy(la, lo))) for n, la, lo in c.cfg.get("kitchens", [])]
    own = [b for b in B if b[10] <= 0]; bt = STRtree([b[0] for b in own]); rt = STRtree([LineString(r["p"]) for r in roads]); o = []; lost = 0
    for k, n, g in at:
        on = [i for i in bt.query(g.buffer(12), predicate="intersects") if own[i][0].area > 60]
        on = [i for i in on if own[i][0].distance(g) < .5] or on
        if not on: lost += 1; continue
        b = own[min(on, key=lambda i: (own[i][1] & 63 != CHURCH, -own[i][0].area)) if g.area else min(on, key=lambda i: own[i][0].distance(g))]
        E = list(b[0].exterior.coords)[:-1]; m = b[6] % len(E); (x0, z0), (x1, z1) = E[m], E[(m + 1) % len(E)]; L = math.hypot(x1 - x0, z1 - z0) or 1
        x, z = (x0 + x1) / 2, (z0 + z1) / 2; nx, nz = (z1 - z0) / L, (x0 - x1) / L
        if b[0].contains(Point(x + nx * .3, z + nz * .3)): nx, nz = -nx, -nz
        for d in (4.5, 3.5, 2.5, 1.6):  # clear of steps and a tower, not in the street, not in the next house
            p = Point(x + nx * d, z + nz * d)
            if all(p.distance(LineString(roads[i]["p"])) > roads[i]["hw"] + .8 for i in rt.query(p.buffer(20))) and not any(own[i][0].contains(p) for i in bt.query(p)): break
        o.append((k, sid(n[:40].upper()), p.x, p.y))
    print(f"  doors for good deeds: {sum(q[0] == 12 for q in o)} churches, {sum(q[0] == 13 for q in o)} kitchens, {lost} without a building", flush=True)
    return o


def arrows(name, buses):
    p = f"{ROOT}/tools/cities/{name}.arrows.json"; a = json.load(open(p))["arrows"] if os.path.exists(p) else []
    # The observed turns take precedence over the map.
    return buses + "".join(f"{x:.0f} {z:.0f} {d} {w};" for x, z, d, w in a)


def told(cfg, name, buses=""):  # the text part of a pack: colours, words, fronts and looks of shops, arrows on the asphalt
    a = arrows(name, buses)
    p = f"{ROOT}/tools/cities/{name}.speedway.json"; o = json.load(open(p)) if os.path.exists(p) else {}
    flat = lambda v: v if isinstance(v, str) else " ".join(f"{x:g}" for q in v for x in (q if isinstance(q, list) else [q])) if isinstance(v, list) else str(v)
    race = "".join(f"oval_{k}={flat(v)}\n" for k, v in o.items() if k not in ("note", "island", "gravel", "plaza", "pitback")) + "".join(f"oval_{k}{n}={flat(v)}\n" for k in ("island", "pitback") for n, v in enumerate(o.get(k, [])))
    return (f"arrows={a}\n" if a else "") + "".join(f"{k}={v}\n" for k, v in [*cfg.get("look", {}).items(), *(("pal_" + k, " ".join(v)) for k, v in cfg.get("palette", {}).items()), *(("word", f"{k}|{v}") for k, v in cfg.get("words", {}).items()), *(("front", front(k, v)) for k, v in cfg.get("fronts", {}).items()), *(("style", front(k, v)) for k, v in cfg.get("looks", {}).items()), *(("street_" + k, v) for k, v in cfg.get("look_streets", {}).items()), *houses.told(cfg)]) + race


def retell(name):
    """Only that text anew, in a second: for colours, plans and signs. What "w", "h", "rows", "G" and "row" do to the houses needs a bake."""
    p = f"{ROOT}/cities/{name}.city"; al = open(p, "rb").read(); m, v, n, z = struct.unpack_from("<4sIII", al); h = zlib.decompress(al[16:16 + z]); q = 0
    for _ in range(3): q += 2 + struct.unpack_from("<H", h, q)[0]
    k = struct.unpack_from("<I", h, q)[0]; old = h[q + 4:q + 4 + k].decode()
    # Preserve the map's bus lanes on a text-only update without citydata.
    buses = "".join(row + ";" for l in old.splitlines() if l.startswith("arrows=") for row in l[7:].split(";") if re.fullmatch(r"-?\d+ -?\d+ \d+ [TB]*B[TB]*", row))
    t = (told(json.load(open(f"{ROOT}/tools/cities/{name}.json")), name, buses) + "".join(l + "\n" for l in old.split("\n") if l.startswith(("bikes=", "week=", "noturn=", "walk=", "path=", "bulb=", "ramp=", "bar=")))).encode()
    kinds = lambda b: re.findall(rb"^house=([^|]*)", b, re.M)
    if kinds(h[q + 4:q + 4 + k]) != kinds(t)[:len(kinds(h[q + 4:q + 4 + k]))]: sys.exit("the kinds of houses are others or in another order, and the tiles know them by number: uv run tools/city_houses.py " + name)
    if v != VERSION: sys.exit("needs a bake")
    h = h[:q] + struct.pack("<I", len(t)) + t + h[q + 4 + k:]; y = zlib.compress(h, 9); at = 16 + z
    d = bytearray(al[at:]); by = len(y) - z; o = q + 4 + len(t)
    c = struct.unpack_from("<H", h, o)[0]; o += 2
    for _ in range(c): o += 2 + struct.unpack_from("<H", h, o)[0]
    c = struct.unpack_from("<H", h, o)[0]; o += 2 + 22 * c; nx, nz = struct.unpack_from("<II", h, o + 24)
    for i in range(nx * nz): struct.pack_into("<I", d, 12 * i, struct.unpack_from("<I", d, 12 * i)[0] + by)
    with open(p + ".tmp", "wb") as f: f.write(struct.pack("<4sIII", m, v, len(h), len(y)) + y); f.write(d)
    os.rename(p + ".tmp", p); print(p, len(t), "bytes of text")


def front(name, k): return f"{name}|" + ";".join(f"{a}={b}" for a, b in k.items() if a not in ("note", "entry", "depth", "sideentry"))  # see kit_fronts.inc


def road_bytes(r):
    fl = r["bridge"] | r["tunnel"] << 1 | r["town"] << 2 | r["core"] << 3 | r["ring"] << 4 | r.get("halt", 0) << 5 | r.get("plain", False) << 7
    return struct.pack("<HBBBBfffIIH", r["sid"], r["rank"], r["f"] | r["bits"][0], r["b"] | r["bits"][1], fl, r["hw"], r["mid"], r["spd"], r["n0"], r["n1"], len(r["p"])) + b"".join(struct.pack("<fff", p[0], y, p[1]) for p, y in zip(r["p"], r["h"]))


def keep(c, B, path):
    """All tile() needs, for tools/city_patch.py. What goes by the identity of a building goes by its number there."""
    import cloudpickle
    n = {id(b): i for i, b in enumerate(B)}; d = dict(c.__dict__); d["seats"], d["plan"] = ({n[k]: v for k, v in q.items()} for q in (c.seats, c.plan)); d["all"] = B; d.pop("el")
    was = c.__dict__; c.__dict__ = d
    with open(path, "wb") as f: cloudpickle.dump(c, f, protocol=5)
    c.__dict__ = was


def revive(c):
    global G
    G = c; c.seats, c.plan = ({id(c.all[k]): v for k, v in q.items()} for q in (c.seats, c.plan))
    c.over_at = lambda head: len(head) - len(c.land.pack()) - c.nx * c.nz * 1024


def main():
    global G
    name = sys.argv[1]; t0 = time.time()
    if "--text" in sys.argv: return retell(name)
    say = lambda *a: print(f"[{time.time() - t0:5.1f}s]", *a, flush=True)
    c = G = load(name); c.land = hills.Land(c, name, ROOT); say(len(c.el), "elements,", c.nx, "x", c.nz, "tiles")
    more = places.load(ROOT, name, c.el)
    way = [LineString([c.xy(g["lat"], g["lon"]) for g in q["geometry"]]) for q in c.el if q["type"] == "way" and q.get("tags", {}).get("highway") in ("primary", "secondary", "tertiary")]; mt = STRtree(way)
    c.el += [q for q in more if q["street"] and len(mt.query(Point(c.xy(q["lat"], q["lon"])), predicate="dwithin", distance=45))]  # those make a shop of the house they are in, the others do not
    biz = [q for q in c.el if shops.wanted(q.get("tags", {}))]; n = {q["id"] for q in biz}; biz += [q for q in more if q["id"] not in n and shops.wanted(q["tags"])]
    def stands(q, m, x, z):
        g = q if q["type"] == "node" else q.get("geometry", [{}])[0]
        return shops.flat(m) == shops.flat(q["tags"].get("name", "")) and math.dist(c.xy(g["lat"], g["lon"]), (x, z)) < 60
    gone = c.cfg.get("closed", [])  # shops the map still has
    for m, x, z in gone:
        if not any(stands(q, m, x, z) for q in biz): print("  closed, but no longer on the map:", m)
    biz = [q for q in biz if not any(stands(q, *s) for s in gone)]
    for m, new, x, z in c.cfg.get("renamed", []):  # the map has the name wrong; kind and hours stay
        hit = [q for q in biz if stands(q, m, x, z)]
        if not hit: sys.exit(f"renamed: no {m} at {x}, {z}")
        for q in hit: q["tags"] = {**q["tags"], "name": new}
    shown, made = shops.name_all([q["tags"] for q in biz], c.cfg)
    say(len(biz), "businesses,", len(made), "chains with", sum(m[1] for m in made.values()), "branches,", sum(s is None for s in shown), "left out")
    if "--chains" in sys.argv:
        for n, (k, m, real) in made.items(): print(f"{m:4} {k:12} {n:26}", " | ".join(real)[:150])
        print("own names:", " | ".join(sorted({s[1] for s in shown if s and not s[2]}))); return
    feeds.required(name)
    nodes, roads = graph(c); say(len(nodes), "junctions,", len(roads), "roads,", sum(n[3] > 0 for n in nodes), "with signals")
    known = houses.Known(name, c.xy, c.cfg)
    A = areas(c); c.lanes = list(A["service"]); c.era = ages(c); B = buildings(c, roads, A, known); grounds(c, A, B, roads); medians(c, A); forecourts(c, B, roads, A); say(len(B), "buildings; houses by age:", dict(Counter("suburb old new postwar".split()[b[1] >> 6] for b in B if b[1] & 63 == HOUSE)))
    c.play = play.lay(c, B, roads, A, geom, opened); why = Counter(w or "built" for w in c.play.told.values()); say("playgrounds and skate parks:", dict(why))
    c.land.level(c.play.flat); c.land.level([b[0] for b in B if b[1] & 63 in (POLICE, CHURCH) and b[10] <= 0]); A["stream"] = shore.beside(A["stream"], [(LineString(r["p"]), r["hw"] + r.get("edge", 0)) for r in c.low if not r["tunnel"]]); c.land.water([q for g in A["water"] for q in polys(g)], A["stream"], c.banked["at"])
    # Halls set the ground height. The rest must wait for the slopes around courts and halls to settle.
    halls = {b[8:10] for b in B if "open=1" in b[11]}
    c.base = c.land.floors([b for b in B if b[8:10] in halls])
    flat = []
    for q in c.cfg.get("things", []):
        if q["type"] != "hall": continue
        p = Point(q["m"]); b = min((b for b in B if b[10] <= 0 and "open=1" in b[11]), key=lambda b: b[0].exterior.distance(p), default=None)  # square to its wall
        if b is None or b[0].exterior.distance(p) > 5: sys.exit(f"hall {q.get('title')} at {q['m']}: no building with \"open\" there")
        E = list(b[0].exterior.coords); m, n = min(zip(E, E[1:]), key=lambda e: LineString(e).distance(p))
        p = LineString((m, n)).interpolate(LineString((m, n)).project(p)); L = math.dist(m, n); o = ((n[1] - m[1]) / L, (m[0] - n[0]) / L); s = (-o[1], o[0])
        if b[0].contains(Point(p.x + o[0], p.y + o[1])): o = (-o[0], -o[1])
        s = (o[1], -o[0])  # to the right as one comes in
        q["m"] = [p.x, p.y]; q["face"] = math.degrees(math.atan2(o[1], o[0])) + 90; q["up"] = round(c.base[b[8], b[9]], 2)
        print("  hall:", q["title"], q["rooms"], f"floor {q['up']}, land at the door {float(c.land.at(p.x + o[0] * 3, p.y + o[1] * 3)):.2f}")
        flat.append((Polygon([(p.x + o[0] * u + s[0] * v, p.y + o[1] * u + s[1] * v) for u, v in ((3, -q["left"]), (3, q["right"]), (-q["depth"], q["right"]), (-q["depth"], -q["left"]))]), q["up"]))
    c.land.level([g for g, _ in flat], [h for _, h in flat]); c.land.level([Polygon(q["pad"]) for q in c.courts] + [Polygon(q["level"]) for q in c.cfg.get("things", []) if "level" in q]); c.rail.lay(c.land.at, roads, c.bores); say("the lie of the land")  # again: some of it is level now
    c.base.update(c.land.floors([b for b in B if b[8:10] not in halls]))
    at = []; bt0 = STRtree([b[0] for b in B]); when = {}; c.week = {}; set_ = c.cfg.get("hours", []); used = set(); count = Counter()  # when: place of a shop -> its week
    def opens(names, x, z, text):
        for n, (m, X, Z, own) in enumerate(set_):  # what somebody has told us goes before the map
            if shops.flat(m) in names and math.dist((x, z), (X, Z)) < 60: used.add(n); text = own; count["set by hand"] += 1
        if text and not (w := hours.week(text)): count["not to be read"] += 1; print("    hours not to be read:", *names, "|", text)
        elif text: count["read"] += 1; when[x, z] = w
    for n, X, Z, own in set_:
        if own and not hours.week(own): sys.exit(f"hours of {n}: cannot read {own!r}")
    fronts = c.cfg.get("fronts", {})
    for q, s in zip(biz, shown):
        if not s: continue
        g = Point(c.xy(q["lat"], q["lon"])) if q["type"] == "node" else geom(c, q)
        if g is None: continue
        p = g if q["type"] == "node" else g.representative_point()
        if str(q["id"])[0] == "o":  # from home, says the map
            i = min(bt0.query(g.buffer(14)), key=lambda i: B[i][0].distance(g), default=None)
            if i is None or B[i][1] & 63 in (HOUSE, SHED, FLATS): continue
        if shops.public(q["tags"]) and "building" not in q["tags"] and q["type"] != "node":  # a school is mapped as its grounds: the name goes on the largest house there
            on = [i for i in bt0.query(g, predicate="intersects") if B[i][0].centroid.within(g)]
            if not on: continue
            p = B[max(on, key=lambda i: B[i][0].area)][0].representative_point()
        opens([shops.flat(q["tags"].get("name", "")), shops.flat(s[1])], p.x, p.y, q["tags"].get("opening_hours"))
        at.append((p.x, p.y, q["type"] != "node", (q["tags"].get("addr:street") or "").upper(), *s, 0 if s[1] in fronts else 2 if str(q["id"])[0] == "o" else 1))
    at += [(x, z, False, "", shops.kind_of({k: v}), n, False, 0) for n, k, v, x, z in c.cfg.get("shops", [])]  # seen on a photograph, on no map
    for n, k, v, x, z in c.cfg.get("shops", []): opens([shops.flat(n)], x, z, None)
    if len(used) < len(set_): sys.exit(f"hours of shops that are not there: {[q[0] for n, q in enumerate(set_) if n not in used]}")
    seats, lost = shops.seat(at, B, roads, A["lot"])
    if fronts: say("known fronts without a wall:", sorted(set(fronts) - {q[3] for v in seats.values() for q in v}))
    fronted.HOUSE, fronted.SHED, fronted.ROW = HOUSE, SHED, ROW
    seats, own, away = fronted.cut(B, seats, fronts, (HOUSE, SHED, ROW, STORE, OFFICE, FLATS, CIVIC)); say(own, "known fronts have a house of their own;", dict(away))
    # A shared upper floor belongs to the building left after cutting out
    # individual fronts. Its shops keep their separate names, bays and doors.
    for f in c.cfg.get("shop_rows", []):
        p = Point(f["m"])
        i = next((i for i in seats if B[i][1] & 63 in (ROW, STORE) and B[i][0].contains(p) and
                  not any(k in B[i][11] for k in ("own=", "type=", "facade="))), None)
        if i is None:
            print("  no shop row at", f["m"], f.get("name", "")); continue
        b = B[i]
        B[i] = (b[0], ROW | b[1] & ~63, fronted.height(f), 1 + fronted.rows(f), *b[4:11], look(f) + b[11])
    for i, v in seats.items():
        if "own=1" not in B[i][11] and any(q[2] in ("civic", "fire") for q in v) and B[i][1] & 63 in (HOUSE, SHED, STORE, PLANT, OFFICE, ROW, FLATS) and (len(v) == 1 or v[0][2] == "fire"): B[i] = (B[i][0], B[i][1] & ~63 | CIVIC, *B[i][2:])
    halls = 0; pews = [b[0] for b in B if b[1] & 63 == CHURCH and b[10] <= 0]; ct = STRtree(pews)
    for i, b in enumerate(B):  # what is built onto a church belongs to it: a hall, not a row of shops
        if b[1] & 63 in (ROW, STORE, OFFICE, FLATS) and i not in seats and b[10] <= 0 and "type=" not in b[11] and len(ct.query(b[0], predicate="dwithin", distance=1.5)): B[i] = (b[0], b[1] & ~63 | CIVIC, *b[2:]); halls += 1
    say(halls, "church halls")
    c.seats = {id(B[i]): v for i, v in seats.items()}
    weeks = sorted({when[tuple(q[5:7])] for v in seats.values() for q in v if tuple(q[5:7]) in when}); c.week = {p: weeks.index(w) for p, w in when.items() if w in weeks}
    say("opening hours:", dict(count), "on", sum(tuple(q[5:7]) in when for v in seats.values() for q in v), "shops,", len(weeks), "different weeks")
    say(sum(map(len, seats.values())), "shops on", len(seats), "buildings; without a place:", dict(lost))
    for_sale = homes.pick(c, B, roads, set(seats), HOUSE, rnd, [LineString([c.xy(*p) for p in l]) for k in ("fence", "hedge", "wall") for _, l in opened(name, k) if len(l) > 1], [Point(c.xy(*l[0])) for _, l in opened(name, "tree")])
    c.plan = {}; plan = {}
    if known.ready:
        some = [i for i, b in enumerate(B) if b[1] & 63 in (HOUSE, FLATS) and b[10] <= 0 and not b[7] and i not in seats and houses.plain(b[11])]
        for i, r in zip(some, houses.plan(known, [(list(B[i][0].exterior.coords)[:-1], B[i][6], B[i][1] & 63, B[i][1] >> 6, B[i][4]) for i in some], [b[0] for b in B if b[10] <= 0], CORES)):
            if r: c.plan[id(B[i])] = r[0]; plan[i] = r[1]
        houses.tally(list(plan.values())); say("kinds of houses")
        # Leave a short step at the highest planned entrance, even when it is on a different wall.
        if plan:
            sills = [(B[i][8:10], x, z, h) for i, info in plan.items() for x, z, h in info.pop("doors")]
            for (key, _, _, h), y in zip(sills, c.land.low(*np.array([p[1:3] for p in sills]).T)):
                c.base[key] = max(c.base[key], float(y) - h + .08)
            del sills
    del known
    garage_levels(c, B, plan)
    for i, d in driveways(B, roads, A, plan, c.bulbs.values()).items(): c.plan[id(B[i])] = houses.moved(c.plan[id(B[i])], *d) if d else houses.bare(c.plan[id(B[i])])
    say("driveways")  # after the houses for sale: those have a garage of their own kind
    as_shown = {(q["tags"]["name"][:40]).upper(): s[1] if s else "" for q, s in zip(biz, shown) if "name" in q["tags"]}
    real = {shops.words_of(n) for m in made.values() for n in m[2]}
    def public(n):  # a name as it may be shown: no chain goes into the pack
        n = n.upper(); f = shops.words_of(n)
        return as_shown[n[:40]] if n[:40] in as_shown else "" if any(r in f for r in real) else n
    c.corer = 1000 * c.cfg.get("core_km", .8)
    c.core = lambda x, z: math.hypot(x, z) < c.corer
    for r in roads:
        m = r["p"][len(r["p"]) // 2]; r["core"] = c.core(*m) and r["rank"] >= 2
    for b in B:  # a church in its lawn, also down town where the rest is paved
        if "lawn=" in b[11] and not b[10]: A["green"].append(b[0].buffer(float(b[11].split("lawn=")[1].split("\n")[0]), join_style=2))
    P = [Point(b[8], b[9]) for b in B]; bt = STRtree(P)
    dens = {}
    def town(r):
        k = id(r)
        if k not in dens: dens[k] = r["core"] or len(bt.query(LineString(r["p"]).buffer(45), predicate="intersects")) * 60 > LineString(r["p"]).length
        return dens[k]
    both = walks.kerb_walks(name)
    for r in roads:
        r["kerb_walks"] = both(r["name"], r["p"])
        r["town"] = (town(r) or r["kerb_walks"]) and r["cls"] != "entrance"
        if not r["posted"] and r["rank"] >= 2 and r["cls"] != "living_street":  # nobody mapped a sign: the law's usual limit, km/h
            r["spd"] = {"country": 80, "town": 50, "residential": 40, **c.cfg.get("limits", {})}["country" if not r["town"] else "residential" if r["cls"] == "residential" else "town"] / 3.6 * .97
    for r in roads: r["old"] = c.era(*r["p"][len(r["p"]) // 2]) == OLD
    unpainted(c, name, roads, B, bt)
    for r in roads:  # streets paved with stone: a name and a circle it applies in (place, km)
        m = r["p"][len(r["p"]) // 2]
        r["sett"] = any(r["name"] == q["name"].upper() and math.dist(m, c.xy(*q["at"])) < 1000 * q["km"] for q in c.cfg.get("setts", []))
    own = {(r["n0"], r["n1"], r["ids"][0], len(r["ids"])): r for r in roads}
    for r in c.low: r.update({k: v for k, v in own[r["n0"], r["n1"], r["ids"][0], len(r["ids"])].items() if k not in ("p", "h", "grow")})
    c.town = lambda r: r["town"]
    deg = defaultdict(int)
    for r in roads:
        if r["town"]: deg[r["n0"]] += 1; deg[r["n1"]] += 1
    cross = [Point(nodes[i][0], nodes[i][2]) for i, d in deg.items() if d >= 3]
    pos = {}
    rnds = [Point(c.xy(q["lat"], q["lon"])) for q in c.el if q["type"] == "node" and q.get("tags", {}).get("highway") == "turning_circle"]
    trees = [Point(c.xy(q["lat"], q["lon"])) for q in c.el if q["type"] == "node" and q.get("tags", {}).get("natural") == "tree"]
    lawn = [box(*q[1:]) for q in c.cfg.get("open_lawns", [])]  # name, x0, z0, x1, z1: no fences there. The survey does not tell a knee high chain from one to climb
    lines = [(LineString([c.xy(*p) for p in l]), 3 if k == "hedge" else None)
             for k in ("fence", "hedge") for _, l in opened(name, k) if len(l) > 1]
    lines = [(l, k) for l, k in lines if k == 3 or not any(b.contains(l) for b in lawn)]
    lines.extend((l, None) for l in c.sites)
    c.lot_lawns = [Polygon(ring) for lot in c.cfg.get("parking_lots", []) for ring in lot.get("lawns", [])]
    lines.extend((LineString(f["line"]), f["kind"] | 128) for lot in c.cfg.get("parking_lots", []) for f in lot.get("fences", []))
    c.tree = {"road": tree(c.low, lambda r: LineString(r["p"])), "isle": tree(c.isles), "hub": tree(hubs(roads)), "asphalt": tree(c.asphalt), "deck": tree([r for r in roads if max(r["h"]) >= .03], lambda r: LineString(r["p"])), "bld": tree(B, lambda q: q[0]), "round": tree(rnds), "cross": tree(cross), "tree": tree(trees),
              "fence": tree(lines, lambda q: q[0]),
              "lu": tree(c.lu, lambda q: q[0])}
    for k in ("service", "stream", "path", "dirt"): c.tree[k] = tree(A[k], lambda q: q[0])
    for k in ("water", "lot", "paved", "green", "park", "sand", "pitch", "wood", "farm", "aisle", "earth", "grove", "front"): c.tree[k] = tree(A[k])
    walks.surveyed(c)
    trees = [p for p in trees if (int((p.x - c.x0) // T), int((p.y - c.z0) // T)) not in c.known] + own if (own := fixtures(c, name, roads, nodes, B)) else trees
    c.tree["cut"] = tree(c.cuts + c.bores, lambda q: q.gravel if q in c.bores else q.area(q.W + .1))
    c.tree["held"] = tree(c.walls, lambda w: w.line)
    c.tree["culvert"] = tree([(Point(p), p, u, w) for p, u, w in shore.culverts(c.el, c.xy, lambda q: creek(c, q), lambda p: by_town(c, p))], lambda q: q[0])
    c.tree["firm"] = tree([box(*q["box"]) for q in c.cfg.get("shores_as_they_are", [])])
    c.tree["quay"] = tree([(LineString(q["line"]), q.get("rail", 0)) for q in c.cfg.get("quays", [])], lambda q: q[0])
    c.spans = shore.spans(c.el, c.xy)
    c.tree["pit"] = tree([g.buffer(0) for g in c.play.pit]); c.tree["slab"] = tree([g.buffer(0) for g in c.play.hard])
    c.tree["tree"] = tree(trees); c.tree["rail"] = tree([LineString(c.rail.xy[w["n"]]) for w in c.rail.way if not w["tunnel"]])
    if own: i, d = STRtree(trees).query_nearest(trees, exclusive=True, return_distance=True, all_matches=False); c.gap = {(trees[a].x, trees[a].y): float(e) for a, e in zip(i[0], d)}; c.kin = kin(c, name, trees)
    else: c.gap = {}; c.kin = {}
    say("street furniture")
    with Pool(CORES) as pool: found = [r for l in pool.imap(stalls, A["stalls"], 16) for r in l]
    # Small lots where a double row does not fit. From the corner at the
    # aisle, along is a compass bearing, side 1 on the right. Keep the
    # automatic rows first so other lots keep their choice of cars.
    for lot in c.cfg.get("parking_lots", []):
        for row in lot["rows"]:
            a = math.radians(row["along"])
            # Above blue and yellow in the side byte, one bit for repairs, then four for
            # parked cars in small private lots. Number places from one at the aisle corner.
            parked = row.get("parked", [])
            if any(not 1 <= i <= min(4, row["n"]) for i in parked): raise ValueError(row)
            flags = (4 if row.get("worn") else 0) | sum(8 << (i - 1) for i in set(parked))
            found.append([*row["p"], math.sin(a), -math.cos(a), row["side"], row["n"], flags])
    q = [lots.quads(*r[:5], [0], d1=lots.D, slim=.2)[0].union(lots.quads(*r[:5], [r[5] - 1], slim=.2)[0]).convex_hull for r in found]; t = STRtree(q); c.rows = []
    for n, r in enumerate(found):  # lots drawn over each other
        if not any(k < n for k in t.query(q[n], predicate="intersects")) and not any(g.area(g.W).intersects(q[n]) for g in c.cuts + c.bores): c.rows.append(r)
    say(len(A["stalls"]), "parking lots,", sum(r[5] for r in c.rows), "stalls in", len(c.rows), "rows")
    p = f"{ROOT}/tools/cities/{name}.numbers.txt"; known = open(p, encoding="utf-8").read().split("\n") if os.path.exists(p) else [""]  # line n: the name that has number n
    NEW = 10000  # new names get theirs from here on, whatever the length of the file: never change it
    if len(known) > NEW: sys.exit(f"{p}: more than {NEW} lines")
    # The game draws front, stock and wear by the number of a name: it stays the same whoever comes or goes. A name not in the file gets one from its letters.
    S = [""] * len(known); c.sid = {"": 0}; number = {s: n for n, s in enumerate(known)}
    def sid(s):
        s = s.encode("ascii", "ignore").decode()[:60]
        if s not in c.sid:
            n = number.get(s) or 0; again = 0
            while not n or n < len(S) and S[n]:  # taken: two new names of one number. Who comes later tries the next one of its own
                if again == 1: print(f"  {s!r} has the number of {S[n]!r}: a line of its own at the end of {name}.numbers.txt would settle it")
                n = NEW + zlib.crc32(f"{s}{'#' * again}".encode()) % 50000; again += 1
            S.extend([""] * (n + 1 - len(S))); S[n] = s; c.sid[s] = n
        return c.sid[s]
    for r in (*roads, *c.low): r["sid"] = sid(r["name"])
    for b in B:
        if len(c.sid) < 40000: c.sid[b[7]] = sid(public(b[7]))
    for v in seats.values():
        for q in v: sid(q[3])
    L = [""]; c.lid = {"": 0}
    def lid(s):
        if s not in c.lid: c.lid[s] = len(L); L.append(s)
        return c.lid[s]
    for b in B: lid(b[11])
    things = []
    for q in c.cfg.get("things", []) + for_sale:
        x, z = c.xy(*q["at"]) if "at" in q else q["m"]
        a = math.radians(q.get("face", 180) - 90); ln = wd = 0
        if q.get("on") == "bridge":  # stands on the bridge nearest to that place
            r = min((r for r in roads if r["bridge"]), key=lambda r: LineString(r["p"]).distance(Point(x, z)))
            e, f = r["p"][0], r["p"][-1]; x, z = (e[0] + f[0]) / 2, (e[1] + f[1]) / 2; a = math.atan2(f[1] - e[1], f[0] - e[0]); ln = math.dist(e, f); wd = r["hw"]
        if "of" in q:  # goes by the floor of that building, not by the ground it stands on
            b = min((b for b in B if b[10] <= 0), key=lambda b: b[0].distance(Point(*q["of"]))); q = {**q, "up": round(c.base[b[8], b[9]], 2)}
        if "by" in q: q = {**q, "up": round(float(c.land.at(*q["by"])), 2)}  # by the ground at another place: a sign on a canopy
        things.append((lid(look({k: v for k, v in q.items() if k not in ("face", "on", "of", "by")}, {"at", "m", "name", "note", "level"})), x, z, a, ln, wd))
    for q in c.courts:  # the coloured ground once, then each court on it
        a = math.radians(q["face"] - 90); x, z = np.mean(q["pad"], axis=0);
        things.append((lid(look({"type": "pad", "col": q["around"], "lights": q.get("lights", 0), "pad": [round(v, 1) for p in q["pad"] for v in p]})), float(x), float(z), a, 0.0, 0.0))
        for p in q["at"]: things.append((lid(look({"type": "court", "sport": q["sport"], "col": q["court"]})), *p, a, 0.0, 0.0))
    things += [(lid(t), x, z, *(a or [0.0]), 0.0, 0.0) for t, x, z, *a in c.play.things]
    things += [(lid("type=railcross\n"), *q) for q in c.rail.crossings(roads)]
    for q in c.cuts:
        m = q.axis.interpolate(.5, normalized=True); things.append((lid(look(q.look(), ())), m.x, m.y, 0.0, float(q.axis.length), float(q.W)))
        print(f"  underpass: {roads[q.roads[0]]['name']} at {m.x:.0f} {m.y:.0f}, {q.axis.length:.0f} m long, {2 * q.R:.1f} wide, lid {q.lid[0]:.0f} to {q.lid[1]:.0f}, {q.d.max():.1f} m deep, steepest {q.steep:.1%}, roads on it {[roads[k]['name'] for k, *_ in q.over]}, houses in it {sum(b[0].intersects(q.area(q.W + under.WALL)) for b in B)}")
    for q in c.walls:
        q.settle(c.land.at); m = q.axis.interpolate(.5, normalized=True); things.append((lid(look(q.look(), ())), m.x, m.y, 0.0, float(q.axis.length), float(q.W)))
        print(f"  wall: {q.known['name']}, {q.line.length:.0f} m long, {float(np.max(c.land.at(*q.line.coords.xy) - q.y)):.1f} m high at most, houses across it {sum(b[0].intersects(q.line) for b in B)}")
    for q in c.bores:
        m = q.axis.interpolate(.5, normalized=True); things.append((lid(look(q.look(), ())), m.x, m.y, 0.0, float(q.axis.length), float(q.W)))
        print(f"  tracks below a street: at {m.x:.0f} {m.y:.0f}, {q.axis.length:.0f} m long, {2 * q.R:.1f} wide, lid {q.lid[0]:.0f} to {q.lid[1]:.0f}, floor {q.y[0]:.1f} to {q.y[-1]:.1f}, land raised by {q.up:.1f} m at most, streets {sorted({roads[i]['name'] for i in q.roads})}, houses in it {sum(b[0].intersects(q.area(q.W + under.WALL)) for b in B)}")
    rail = [(f, room, lid(look(kn, {"ways", "free", "name", "note"})) if kn else 0, p) for f, room, kn, p in c.rail.tracks(lambda x, z: c.x0 + 2 < x < c.x0 + c.nx * T - 2 and c.z0 + 2 < z < c.z0 + c.nz * T - 2)]
    nm = c.cfg.get("name", name)
    di = [(sid(d[0]), *c.xy(d[1], d[2])) for d in c.cfg.get("districts", [])]
    if not di: di = [(sid(q["tags"]["name"].upper()), *c.xy(q["lat"], q["lon"])) for q in c.el if q["type"] == "node" and "place" in q.get("tags", {}) and "name" in q["tags"]]
    KI = {"fuel": 1, "hospital": 2, "police": 3, "school": 4, "fire_station": 5}
    def called(n):  # police and fire go by the names of the game
        for old, new in c.cfg.get("services", {}).items(): n = n.replace(old, new)
        return n
    pois = []
    for q in c.el:
        t = q.get("tags", {}); k = KI.get(t.get("amenity"), 6 if t.get("sport") == "skateboard" else 0)
        if t.get("highway") == "bus_stop" and q["type"] == "node": pois.append((8 if t.get("shelter") == "yes" else 9 if t.get("shelter") == "no" else 7, 0, *c.xy(q["lat"], q["lon"]))); continue
        if not k: continue
        if q["type"] == "node": p = c.xy(q["lat"], q["lon"])
        else:
            g = geom(c, q)
            if g is None: continue
            p = (g.centroid.x, g.centroid.y)
        pois.append((k, sid(public(t.get("name", "")) if k == 1 else called(t.get("name", "")).upper()), *p))
    pois += doors(c, B, roads, sid)
    pois += parked_planes(c)
    bl = bus.lines(ROOT, name); say(len(bl), "bus lines,", sum(len(l) for _, l in bl), "stops")
    ways_ = [r for r in roads if r["rank"] >= 2 and not r["bridge"] and not r["tunnel"]]; near_ = STRtree([LineString(r["p"]) for r in ways_]); off_ = lambda a, b: (lambda p: (lambda v: v and min(v)[1])([(near_.geometries[i].distance(p) - ways_[i]["hw"], ways_[i]["cls"]) for i in near_.query(p, predicate="dwithin", distance=45)]))(Point(c.xy(a, b))) == "entrance"
    bl = [(s, [q for q in l if not off_(*q[1:])]) for s, l in bl]; say(sum(len(l) for _, l in bl), "of them on a street: an entrance is a dead end for a bus")
    for s, l in bl: pois.append((20, sid(s), *c.xy(*l[0][1:]))); pois += [(21, sid(n), *c.xy(a, b)) for n, a, b in l]  # a sign, then its stops in order
    sx, sz = c.xy(*c.cfg.get("spawn", c.ll))
    if os.environ.get("KEEP"):
        c.forks = {i: r for i, r in enumerate(roads) if r.get("fork")}
        keep(c, B, os.environ["KEEP"]); say("kept for tools/city_patch.py"); return
    raised(c)
    say("tiles")
    jobs = [(i, j) for j in range(c.nz) for i in range(c.nx)]
    if len(sys.argv) > 2 and sys.argv[2].isdigit():  # squares of tiles round the middle or each x z after it, for trying things
        r = int(sys.argv[2]); w = [*map(float, sys.argv[3:])] or [0, 0]; mid = [(int((x - c.x0) // T), int((z - c.z0) // T)) for x, z in zip(w[::2], w[1::2])]; jobs = [q for q in jobs if any(abs(q[0] - a) <= r and abs(q[1] - b) <= r for a, b in mid)]
    data, ov = {}, np.full((c.nz * 32, c.nx * 32), GRASS, np.uint8)
    # fork: workers share what is loaded
    with Pool(CORES) as pool:
        for n, (ij, z, ras) in enumerate(pool.imap_unordered(tile, jobs, 16)):
            data[ij] = z; ov[ij[1] * 32:ij[1] * 32 + 32, ij[0] * 32:ij[0] * 32 + 32] = ras
            if n % 2000 == 1999: say(n + 1, "of", len(jobs))
    st = lambda s: struct.pack("<H", len(s.encode())) + s.encode()
    h = bytearray()
    h += st(nm) + st(c.cfg.get("tag", "")) + st("Map data (c) OpenStreetMap contributors, ODbL. Places (c) Overture Maps Foundation, CDLA Permissive 2.0. Heights at railway bridges and of houses, outlines of some buildings: Natural Resources Canada, contains information licensed under the Open Government Licence - Canada" + c.cfg.get("credit", ""))
    t = (told(c.cfg, name, c.bus_arrows) + bikes.text(roads) + "".join(f"bar={i} {e} {d}\n" for i, r in enumerate(roads) for e, d in r.get("bar", {}).items()) + "".join(f"{k}={v}\n" for k, v in survey.bulb_text(c.bulbs)) + "".join(f"{k}={v}\n" for k, v in walks.ramp_text(c)) + "".join(f"week={w}\n" for w in weeks)).encode(); h += struct.pack("<I", len(t)) + t  # grows with every front: more than 64 KB may come
    h += struct.pack("<H", len(L)) + b"".join(st(s) for s in L)
    h += struct.pack("<H", len(things)) + b"".join(struct.pack("<Hfffff", *q) for q in things)
    h += struct.pack("<ddffIIff", *c.ll, c.x0, c.z0, c.nx, c.nz, sx, sz)
    h += struct.pack("<I", len(S)) + b"".join(st(s) for s in S)
    h += struct.pack("<I", len(nodes)) + b"".join(struct.pack("<fffBff", *n) for n in nodes)
    h += struct.pack("<I", len(roads))
    for r in roads: h += road_bytes(r)
    h += struct.pack("<I", len(di)) + b"".join(struct.pack("<Hff", *d) for d in di)
    h += struct.pack("<I", len(pois)) + b"".join(struct.pack("<BHff", *p) for p in pois)
    h += struct.pack("<I", len(rail)) + b"".join(struct.pack("<BfHH", f, room, lk, len(p)) + np.array(p, "<f4").tobytes() for f, room, lk, p in rail)
    h += struct.pack("<I", len(c.rows)) + b"".join(struct.pack("<ffhbB", x, z, int(round(math.atan2(uz, ux) * 10000)), s * (1 + hc), n) for x, z, ux, uz, s, n, hc in c.rows)
    big = [b for b in B if b[2] > 22 and "type=" not in b[11]]
    h += struct.pack("<I", len(big))
    for b in big:
        q = b[0].minimum_rotated_rectangle  # stands inside the real one, which hides it when loaded
        for k in range(8):
            if b[0].buffer(-.25).contains(q): break
            q = shapely.affinity.scale(q, .92, .92)
        r = np.array(q.exterior.coords)[:4]
        h += struct.pack("<ffHH", b[2] + c.base[b[8], b[9]], b[10] + c.base[b[8], b[9]], b[4], c.lid[b[11]]) + r.astype("<f4").tobytes()
    h += ov.tobytes() + c.land.pack()
    z = zlib.compress(bytes(h), 9)
    os.makedirs(ROOT + "/cities", exist_ok=True)
    p = f"{ROOT}/cities/{name}.city"
    with open(p + ".tmp", "wb") as f:
        f.write(struct.pack("<4sIII", b"GRDC", VERSION, len(h), len(z)) + z)
        at = f.tell() + 12 * c.nx * c.nz; dirb = bytearray(); body = []
        for j in range(c.nz):
            for i in range(c.nx):
                d = data.get((i, j), b""); raw = len(zlib.decompress(d)) if d else 0
                dirb += struct.pack("<III", at, len(d), raw); at += len(d); body.append(d)
        f.write(dirb); f.writelines(body)
    os.rename(p + ".tmp", p)
    boundaries.put(name, p, p)
    signs.put(name); overhead.put(name)
    walks.put(name); paths.put(name)
    barred.put(name); transit.bake(name)  # into the pack as it is now, the last one beside it; each also works alone
    squeeze(f"{ROOT}/cities/{name}.city"); say("squeezed")
    say(p, f"{os.path.getsize(p) / 1e6:.1f} MB, header {len(z) / 1e6:.1f} MB")


if __name__ == "__main__": main()
