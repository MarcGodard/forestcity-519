#!/usr/bin/env python3
"""Lays the city's own aerial photographs beside pictures of the game, crossing by crossing. The photographs are for looking only: never commit or paint from them.

  python3 -I tools/city_aerial.py london-on places            build/cross/places.json: every crossing of a bigger road, the most important first
  python3 -I tools/city_aerial.py london-on photos 1 100      photographs of places 1 to 100 into build/aerial/
  python3 -I tools/city_aerial.py london-on shots 1 100       build/cross/shots.txt for GRIDLOCK_SHOTS, straight down onto the same ground ("top" in linux/window.inc)
  python3 -I tools/city_aerial.py london-on sheets 1 100      pairs with number and name, two places to a sheet, into build/cross/sheets/
  python3 -I tools/city_aerial.py london-on road "Oxford Street"   build/cross/along.txt for GRIDLOCK_SHOTS and photographs every 110 m along it
  python3 -I tools/city_aerial.py london-on strips "Oxford Street"  photograph over game, the road lying flat, into build/cross/strips/
  python3 -I tools/city_aerial.py london-on mids "Oxford Street"    build/cross/mid_*.jpg: every 200 m between the crossings, metres on the side, to read lanes and kerbs from
  python3 -I tools/city_aerial.py london-on between          what tools/cities/<name>.roads.json knows (read off those) against the lanes the pack has there
  python3 -I tools/city_aerial.py london-on compare           what tools/cities/<name>.crossings.json knows against what the pack has
"""
import io, json, math, os, struct, sys, time, urllib.parse, urllib.request, zlib
from collections import defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORK, AIR = ROOT + "/build/cross", ROOT + "/build/aerial"
ACROSS, PX = 130, 1000  # metres and points of a picture
FINE = 1500  # points of the photograph of a whole place, for the approaches
YEAR = int(os.environ.get("AERIAL", 2026))  # road works in one year: look at an earlier one


class Pack:
    """Junctions and roads out of the head of a .city file, see Town::load in src/city_pack.h."""
    def __init__(o, path):
        with open(path, "rb") as f: m, v, n, z = struct.unpack("<4sIII", f.read(16)); h = zlib.decompress(f.read(z))
        p = 0
        def g(fmt):
            nonlocal p
            r = struct.unpack_from("<" + fmt, h, p); p += struct.calcsize("<" + fmt); return r
        def st():
            nonlocal p
            k = g("H")[0]; p += k; return h[p - k:p].decode()
        for _ in range(3): st()
        k = g("I")[0]; p += k
        for _ in range(g("H")[0]): st()
        for _ in range(g("H")[0]): g("Hfffff")
        o.lat, o.lon, o.x0, o.z0, o.nx, o.nz, _, _ = g("ddffIIff")
        o.str = [st() for _ in range(g("I")[0])]; o.node = []; o.road = []
        for _ in range(g("I")[0]): x, y, w, s, a, b = g("fffBff"); o.node.append(dict(x=x, z=w, signal=s, group=(a, b)))
        for _ in range(g("I")[0]):
            nm, rank, f, b, fl, hw, mid, spd, n0, n1, n = g("HBBBBfffIIH"); q = [g("fff") for _ in range(n)]
            o.road.append(dict(name=o.str[nm] if nm < len(o.str) else "", rank=rank, f=f & 7, b=b & 7, turn=(f >> 3, b >> 3), flags=fl, hw=hw, mid=mid, spd=spd, n0=n0, n1=n1, p=[(a, c) for a, _, c in q], y=[y for _, y, _ in q]))
        o.ends = defaultdict(list)
        for i, r in enumerate(o.road): o.ends[r["n0"]].append((i, 0)); o.ends[r["n1"]].append((i, 1))
    def ll(o, x, z):  # as load() in city_bake.py lays it out
        a = math.radians(o.lat); return o.lat - z / (110574 + 1119.6 * math.sin(a) ** 2), o.lon + x / (111320 * math.cos(a) * (1 + .00335 * math.sin(a) ** 2))


def length(p): return sum(math.dist(a, b) for a, b in zip(p, p[1:]))


def arms(P, q):
    """The roads that meet at a place, both halves of a divided one as one arm, clockwise from north: letter, name, bearing, lanes coming in and going out, mid."""
    s = set(q["nodes"]); o = []
    for i, e in {t for n in q["nodes"] for t in P.ends[n]}:
        r = P.road[i]
        if (r["n0"] in s and r["n1"] in s) or r["rank"] > 5: continue
        p = r["p"][::-1] if e else r["p"]; at = 0; w = p[-1]
        for a, b in zip(p, p[1:]):  # where it is 30 m on
            d = math.dist(a, b)
            if at + d >= 30: k = (30 - at) / d; w = (a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k); break
            at += d
        g = math.degrees(math.atan2(w[0] - p[0][0], p[0][1] - w[1])) % 360; o.append(dict(name=r["name"], g=g, into=r["f"] if e else r["b"], out=r["b"] if e else r["f"], mid=r["mid"], hw=r["hw"], rank=r["rank"], roads=[i], ring=bool(r["flags"] & 16), at=p[0]))
    o.sort(key=lambda a: a["g"]); m = []
    for a in o:
        for b in m:
            t = abs((a["g"] - b["g"] + 180) % 360 - 180)
            one = not (a["into"] and a["out"]) and not (b["into"] and b["out"])
            if one and t < 32 and a["name"] == b["name"] and (not a["into"]) != (not b["into"]) or one and t < 22 and (not a["name"]) != (not b["name"]):
                if not b["name"]: b["name"], b["at"], b["g"] = a["name"], a["at"], a["g"]
                b["into"] += a["into"]; b["out"] += a["out"]; b["mid"] = -max(1, math.dist(a["at"], b["at"]) - a["hw"] - b["hw"]); b["roads"] += a["roads"]; break
        else: m.append(a)
    for k, a in enumerate(m): a["k"] = chr(65 + k)
    return m


def places(P):
    """Crossings, the nodes of a divided one taken together. Each: number, x, z, names, kind, nodes."""
    hot = set()
    for n, e in P.ends.items():
        R = [P.road[i] for i, _ in e]; q = {r["name"] for r in R if r["rank"] <= 4 and r["name"]}
        if len(e) < 3: continue
        top = any(r["rank"] <= 3 for r in R)
        if P.node[n]["signal"] or top and (len(q) > 1 or sum(r["rank"] <= 4 for r in R) > 2 and any(r["flags"] & 16 or not r["name"] for r in R)): hot.add(n)
    up = {n: n for n in hot}
    def find(i):
        while up[i] != i: i = up[i]
        return i
    for r in P.road:  # short pieces between them belong to the crossing
        a, b = r["n0"], r["n1"]
        if a in hot and b in hot and length(r["p"]) < (60 if r["flags"] & 16 else 38): up[find(a)] = find(b)
    G = defaultdict(list)
    for n in hot: G[find(n)].append(n)
    o = []
    for l in G.values():
        s = set(l); R = {i for n in l for i, _ in P.ends[n]}; out = [P.road[i] for i in R if not (P.road[i]["n0"] in s and P.road[i]["n1"] in s)]
        best = {}
        for r in out:
            if r["name"]: best[r["name"]] = min(best.get(r["name"], 9), r["rank"])
        names = sorted(best, key=lambda k: (best[k], k)); ranks = sorted(best.values()); lanes = sum(r["f"] + r["b"] for r in out if r["rank"] <= 4)
        ring = any(P.road[i]["flags"] & 16 for i in R); sig = any(P.node[n]["signal"] for n in l)
        ramp = all(r["rank"] <= 1 or not r["name"] for r in out) and not sig
        x, z = (sum(P.node[n][k] for n in l) / len(l) for k in "xz")
        second = ranks[1] if len(ranks) > 1 else 5
        kind = "ramp" if ramp else "roundabout" if ring else "signals" if sig else "stop"
        o.append(dict(x=round(x, 1), z=round(z, 1), names=names, kind=kind, lanes=lanes, nodes=sorted(l), order=(ramp, max(second, 2), kind == "stop", -lanes)))
    o.sort(key=lambda q: q["order"])
    for i, q in enumerate(o): q["n"] = i + 1; del q["order"]
    return o


# ---- photographs ----
def utm(lat, lon, lon0=-81.0):
    """Metres in zone 17, NAD83, as the photographs are laid."""
    a, f = 6378137.0, 1 / 298.257222101; n = f / (2 - f); A = a / (1 + n) * (1 + n * n / 4 + n ** 4 / 64); al = (n / 2 - 2 * n * n / 3 + 5 * n ** 3 / 16, 13 * n * n / 48 - 3 * n ** 3 / 5, 61 * n ** 3 / 240)
    s = math.sin(math.radians(lat)); e = 2 * math.sqrt(n) / (1 + n); t = math.sinh(math.atanh(s) - e * math.atanh(e * s)); d = math.radians(lon - lon0)
    x = math.atan2(t, math.cos(d)); y = math.atanh(math.sin(d) / math.hypot(1, t))
    E = y + sum(c * math.cos(2 * (j + 1) * x) * math.sinh(2 * (j + 1) * y) for j, c in enumerate(al)); N = x + sum(c * math.sin(2 * (j + 1) * x) * math.cosh(2 * (j + 1) * y) for j, c in enumerate(al))
    return 500000 + .9996 * A * E, .9996 * A * N


def photo(P, x, z, across=ACROSS, px=FINE, year=YEAR):
    """The ground round x, z as the game lies: north up, so many metres high and wide."""
    from PIL import Image
    p = f"{AIR}/{year}_{x:.0f}_{z:.0f}_{across}_{px}m.jpg"
    if not os.path.exists(p):
        h = across / 2; C = [utm(*P.ll(x + a * h, z + b * h)) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]  # corners from the upper left
        X0, X1 = min(c[0] for c in C) - 1, max(c[0] for c in C) + 1; Y0, Y1 = min(c[1] for c in C) - 1, max(c[1] for c in C) + 1; n = int(px * (X1 - X0) / across); m = int(px * (Y1 - Y0) / across)
        q = dict(bbox=f"{X0},{Y0},{X1},{Y1}", bboxSR=26917, imageSR=26917, size=f"{n},{m}", format="jpg", f="image")
        r = urllib.request.Request(f"https://maps.london.ca/server/rest/services/Aerial{year}/MapServer/export?" + urllib.parse.urlencode(q), headers={"User-Agent": "Mozilla/5.0 (compatible; reference-viewer)"})
        for k in range(4):
            try: b = urllib.request.urlopen(r, timeout=60).read(); im = Image.open(io.BytesIO(b)).convert("RGB"); break
            except Exception as e:
                if k == 3: raise
                time.sleep(3 + 5 * k)
        at = lambda c: ((c[0] - X0) / (X1 - X0) * im.width, (Y1 - c[1]) / (Y1 - Y0) * im.height)
        im = im.transform((px, px), Image.QUAD, [v for k in (0, 3, 2, 1) for v in at(C[k])], Image.BICUBIC); im.save(p + ".tmp", "JPEG", quality=92); os.rename(p + ".tmp", p); time.sleep(.25)
    return p


def lettered(P, q, im, font):
    from PIL import ImageDraw
    d = ImageDraw.Draw(im); h = PX / 2
    def put(x, y, t): b = d.textbbox((x, y), t, font=font); d.rectangle((b[0] - 3, b[1] - 3, b[2] + 3, b[3] + 3), "black"); d.text((x, y), t, "yellow", font=font)
    put(6, 6, f"{q['n']} {' / '.join(q['names'][:3])}")
    for a in arms(P, q):
        u, v = math.sin(math.radians(a["g"])), -math.cos(math.radians(a["g"])); ox, oy = ((a["at"][k] - q[c]) * PX / ACROSS for k, c in ((0, "x"), (1, "z"))); k = 0
        while max(abs(ox + u * k), abs(oy + v * k)) < h - 40 and k < 2000: k += 10
        put(h + ox + u * k - 8, min(h + oy + v * k, PX - 40), a["k"] + ("" if a["name"] else "?"))
    return im


def pictures(P, l, what, only=None, grid=(5, 4, 500)):
    from PIL import Image, ImageDraw, ImageFont
    if what == "photos":
        import concurrent.futures as F
        with F.ThreadPoolExecutor(3) as ex: list(ex.map(lambda q: photo(P, q["x"], q["z"]), l))
    elif what == "shots":
        os.makedirs(WORK + "/game", exist_ok=True)
        with open(WORK + "/shots.txt", "w") as f:
            for q in l: f.write(f"build/cross/game/{q['x']:.0f}_{q['z']:.0f}.ppm {PX} {PX} 12 {q['x']} {ACROSS} {q['z']} 0 top\n")
    elif what == "arms":  # every approach turned so that those who arrive drive up the picture: their lanes right of the middle, from left to right
        os.makedirs(WORK + "/arms", exist_ok=True); font = ImageFont.truetype(ROOT + "/linux/fonts/" + sorted(f for f in os.listdir(ROOT + "/linux/fonts") if f.endswith("ttf"))[0], 24)
        (nx, ny, H), W, m = grid, 400, .1; T = [(q, a) for q in l for a in arms(P, q) if not only or a["k"] in only[str(q["n"])]]
        for n in range(0, len(T), nx * ny):
            im = Image.new("RGB", (nx * (W + 4), ny * (H + 4))); first = T[n][0]["n"]
            for j, (q, a) in enumerate(T[n:n + nx * ny]):
                k = FINE / ACROSS; u, v = math.sin(math.radians(a["g"])), -math.cos(math.radians(a["g"]))  # away from the crossing
                ox, oy = FINE / 2 + (a["at"][0] - q["x"]) * k, FINE / 2 + (a["at"][1] - q["z"]) * k
                if len(a["roads"]) > 1: r = P.road[a["roads"][1]]; e = r["p"][-1 if r["n1"] in q["nodes"] else 0]; ox, oy = (ox + FINE / 2 + (e[0] - q["x"]) * k) / 2, (oy + FINE / 2 + (e[1] - q["z"]) * k) / 2
                at = lambda x, y: (ox + (v * (x - W * .38) * m + u * (y * m - 1)) * k, oy + (-u * (x - W * .38) * m + v * (y * m - 1)) * k)
                t = Image.open(photo(P, q["x"], q["z"])).transform((W, H), Image.QUAD, [c for z in ((0, 0), (0, H), (W, H), (W, 0)) for c in at(*z)], Image.BICUBIC); d = ImageDraw.Draw(t); s = f"{q['n']}{a['k']} {a['name'][:16]}"
                d.rectangle(d.textbbox((4, H - 32), s, font=font), "black"); d.text((4, H - 32), s, "yellow", font=font); im.paste(t, (j % nx * (W + 4), j // nx * (H + 4)))
            im.save(f"{WORK}/arms/{first:04}_{n:04}.jpg", quality=90)
    else:
        os.makedirs(WORK + "/sheets", exist_ok=True); font = ImageFont.truetype(ROOT + "/linux/fonts/" + sorted(f for f in os.listdir(ROOT + "/linux/fonts") if f.endswith("ttf"))[0], 22)
        for a in range(0, len(l), 2):
            T = l[a:a + 2]; im = Image.new("RGB", (2 * PX + 10, len(T) * (PX + 34)), "black"); d = ImageDraw.Draw(im)
            for j, q in enumerate(T):
                y = j * (PX + 34); d.text((8, y + 3), f"{q['n']}  {' / '.join(q['names'][:4])}  ({q['kind']})  x {q['x']:.0f} z {q['z']:.0f}", "white", font=font)
                im.paste(Image.open(photo(P, q["x"], q["z"])).resize((PX, PX), Image.LANCZOS), (0, y + 34)); g = f"{WORK}/game/{q['x']:.0f}_{q['z']:.0f}"
                if os.path.exists(g + ".ppm"): im.paste(Image.open(g + ".ppm"), (PX + 10, y + 34))
            im.save(f"{WORK}/sheets/{T[0]['n']:04}.jpg", quality=88)


STEP = 110


def along(P, name):
    """Points on a road from end to end, the two halves of a divided one taken together. Each: x, z, bearing."""
    want = name.upper(); l = []; R = [r for r in P.road if r["name"].upper().startswith(want) and r["rank"] <= 4]
    def at(p, s):
        for a, b in zip(p, p[1:]):
            d = math.dist(a, b)
            if s <= d and d > 0: return a[0] + (b[0] - a[0]) * s / d, a[1] + (b[1] - a[1]) * s / d, math.atan2(b[1] - a[1], b[0] - a[0])
            s -= d
    fine = [(*q, i) for i, r in enumerate(R) for s in range(2, int(length(r["p"])), 8) if (q := at(r["p"], s))]
    if not fine: return []
    mx, mz = (sum(q[k] for q in fine) / len(fine) for k in (0, 1)); t = .5 * math.atan2(2 * sum((q[0] - mx) * (q[1] - mz) for q in fine), sum((q[0] - mx) ** 2 - (q[1] - mz) ** 2 for q in fine))
    fine.sort(key=lambda q: q[0] * math.cos(t) + q[1] * math.sin(t))
    for x, z, a, i in fine:
        twin = [q for q in fine if not R[i]["b"] and q[3] != i and not R[q[3]]["b"] and math.cos(q[2] - a) < -.9 and 5 < math.dist(q[:2], (x, z)) < 40]
        if twin: q = min(twin, key=lambda q: math.dist(q[:2], (x, z))); x, z = (x + q[0]) / 2, (z + q[1]) / 2
        if math.cos(a - t) < 0: a += math.pi
        if all(math.dist((x, z), q[:2]) > STEP - 8 for q in l): l.append((round(x, 1), round(z, 1), a))
    return l


def strips(P, name, what):
    from PIL import Image, ImageDraw, ImageFont
    l = along(P, name); G = WORK + "/along/"; O = WORK + "/strips/"; os.makedirs(G, exist_ok=True); os.makedirs(O, exist_ok=True); print(name, len(l), "points")
    if what == "road":
        import concurrent.futures as F
        with open(WORK + "/along.txt", "a") as f:
            for x, z, _ in l: f.write(f"build/cross/along/{x:.0f}_{z:.0f}.ppm {PX} {PX} 12 {x} {ACROSS} {z} 0 top\n")
        with F.ThreadPoolExecutor(3) as ex: list(ex.map(lambda q: photo(P, q[0], q[1], px=PX), l))
        return
    font = ImageFont.truetype(ROOT + "/linux/fonts/" + sorted(f for f in os.listdir(ROOT + "/linux/fonts") if f.endswith("ttf"))[0], 20); W, H = 960, 330; k = PX / ACROSS; h, v = STEP / 2 * k, STEP / 2 * k * H / W
    for n in range(0, len(l), 10):
        im = Image.new("RGB", (2 * W + 10, 5 * (2 * H + 12)), "black"); d = ImageDraw.Draw(im)
        for j, (x, z, a) in enumerate(l[n:n + 10]):
            c, s = math.cos(a), math.sin(a); Q = [t for u, w in ((-h, -v), (-h, v), (h, v), (h, -v)) for t in (PX / 2 + c * u - s * w, PX / 2 + s * u + c * w)]
            X, Y = j % 2 * (W + 10), j // 2 * (2 * H + 12); g = f"{G}{x:.0f}_{z:.0f}.ppm"
            im.paste(Image.open(photo(P, x, z, px=PX)).transform((W, H), Image.QUAD, Q, Image.BICUBIC), (X, Y))
            if os.path.exists(g): im.paste(Image.open(g).transform((W, H), Image.QUAD, Q, Image.BICUBIC), (X, Y + H + 2))
            t = f"{n + j} x {x:.0f} z {z:.0f}"; d.rectangle(d.textbbox((X + 4, Y + 4), t, font=font), "black"); d.text((X + 4, Y + 4), t, "yellow", font=font)
        im.save(f"{O}{name.replace(' ', '_')}_{n:03}.jpg", quality=88)


def compare(P, name):
    """What was read off the photographs against the pack: a count of every kind of difference, then the worst places."""
    import re
    from collections import Counter
    c = Counter(); bad = []; L = places(P); ladder = Counter()
    for e in json.load(open(f"{ROOT}/tools/cities/{name}.crossings.json"))["places"]:
        if not e["arms"]: continue
        q = min(L, key=lambda q: math.dist((q["x"], q["z"]), (e["x"], e["z"]))); T = arms(P, q); w = 0; c["places"] += 1; say = []
        for a in e["arms"]:
            t = lambda b: abs((b["g"] - a["to"] + 180) % 360 - 180) + (0 if b["name"] == a["road"] else 10); l = [b for b in T if t(b) < 35]
            if not any(b["into"] for b in l): l = [b for b in T if t(b) < 60 and b["into"]] or l  # the way in of a roundabout lies well off the way out
            if not l: c["road not there"] += 1; w += 3; continue
            m = [b for b in l if b["into"]]; b = min(m or l, key=t); s = re.sub("[bs]", "", a["in"]); c["approaches"] += 1
            n = int(s[0]) if s[0].isdigit() else len(s); left = 0 if s[0].isdigit() else len(s) - len(s.lstrip("L"))
            r = P.road[next((i for i in b["roads"] if (P.road[i]["b"] or P.road[i]["n1"] in q["nodes"])), b["roads"][0])]; bay = b["mid"] > 2.5; got = b["into"] + bay
            if got < n: c["lanes missing"] += 1; w += n - got; say.append(f"{a['road'].title()} {got} of {n}")
            if got > n: c["lanes too many"] += 1; w += got - n; say.append(f"{a['road'].title()} {got}, not {n}")
            if got < n and left and not bay: c["  of these the left lane"] += 1
            if a.get("out") and b["out"] and b["out"] != a["out"]: c["wrong number of lanes leaving"] += 1; w += .5
            if a.get("median") == "raised" and b["mid"] >= 0 and r["b"]: c["raised median not there"] += 1; w += .5
            if a.get("median") == "line" and b["mid"] < 0: c["median that is none"] += 1; w += .5
            if a.get("cross") == "lines" and P.node[q["nodes"][0]]["signal"]: c["ladder painted where two lines are"] += 1
            if "s" in a["in"]: c["right turn behind an island (have)"] += 1
            if "b" in a["in"]: c["bicycle lane (none painted)"] += 1
        bad.append((w, q["n"], " / ".join(e["names"][:2]).title(), "; ".join(say)))
    for k, v in c.items(): print(f"{v:5}  {k}")
    for b in sorted(bad, reverse=True)[:14]: print(b)


def mids(P, name):
    """Points between the crossings of a road, 185 m or more apart, numbered as in build/cross/mids_*.json; right of the bearing is below."""
    from PIL import Image, ImageDraw, ImageFont
    import concurrent.futures as F
    global STEP
    STEP = 25; sig = [(n["x"], n["z"]) for n in P.node if n["signal"] & 1]; J = [(P.node[n]["x"], P.node[n]["z"]) for n, e in P.ends.items() if len({P.road[i]["name"] for i, _ in e if 2 <= P.road[i]["rank"] <= 4}) > 1]; l = []
    for q in along(P, name):
        if abs(q[0]) < 8500 and abs(q[1]) < 8500 and min(math.dist(q[:2], v) for v in sig) > 78 and min(math.dist(q[:2], v) for v in J) > 45 and all(math.dist(q[:2], v[:2]) > 185 for v in l): l.append(q)
    n = name.upper().replace(" ", "_"); json.dump(l, open(f"{WORK}/mids_{n}.json", "w")); W, H, m = 760, 480, 15.2; k = 1000 / 72; font = ImageFont.load_default(20)
    with F.ThreadPoolExecutor(3) as ex: pic = list(ex.map(lambda q: photo(P, q[0], q[1], across=72, px=1000), l))
    for b in range(0, len(l), 6):
        im = Image.new("RGB", (2 * W + 10, 3 * (H + 8))); d = ImageDraw.Draw(im)
        for j, (x, z, a) in enumerate(l[b:b + 6]):
            c, s = math.cos(a), math.sin(a); h, v = W / 2 / m * k, H / 2 / m * k; X, Y = j % 2 * (W + 10), j // 2 * (H + 8)
            im.paste(Image.open(pic[b + j]).transform((W, H), Image.QUAD, [t for u, w in ((-h, -v), (-h, v), (h, v), (h, -v)) for t in (500 + c * u - s * w, 500 + s * u + c * w)], Image.BICUBIC), (X, Y))
            for t in range(-15, 16):
                y = Y + H / 2 + t * m; w = 10 if t % 5 else 26; d.line((X, y, X + w, y), "yellow", 1 if t % 5 else 2); d.line((X + W - w, y, X + W, y), "yellow", 1)
                if t % 5 == 0 and t: d.text((X + 28, y - 11), str(t), font=font, fill="yellow")
            d.rectangle((X + W / 2 - 70, Y, X + W / 2 + 90, Y + 24), "black"); d.text((X + W / 2 - 60, Y + 1), f"{b + j}  {x:.0f} {z:.0f}", font=font, fill="yellow")
        im.save(f"{WORK}/mid_{n}_{b:03}.jpg", quality=88)
    print(name, len(l), "points")


def between(P, name):
    """Lanes read off the photographs between the crossings against the pack. On two halves the lane to turn left from counts with its side."""
    from collections import Counter
    c = defaultdict(Counter)
    for q in json.load(open(f"{ROOT}/tools/cities/{name}.roads.json"))["points"]:
        g = math.radians(q["to"]); u = math.sin(g), -math.cos(g); n = [0, 0]; mid = []; say = []; d = c[q["road"]]; d["places"] += 1
        for r in P.road:
            if not r["name"].upper().startswith(q["road"]) or r["rank"] > 4: continue
            for a, b in zip(r["p"], r["p"][1:]):
                x, y = ((v[0] - q["x"]) * u[0] + (v[1] - q["z"]) * u[1] for v in (a, b))
                if (x < 0) == (y < 0): continue
                t = x / (x - y)
                if abs((a[1] + (b[1] - a[1]) * t - q["z"]) * u[0] - (a[0] + (b[0] - a[0]) * t - q["x"]) * u[1]) < 24: k = y < x; n[k] += r["f"]; n[not k] += r["b"]; mid.append(r["mid"]); break
        if not mid: d["road not there"] += 1; continue
        halves = len(mid) > 1; bay = any(m > 2.5 for m in mid); left = q["mid"] == "t" or "L" in q["on"] + q["back"]; may = "-" in q["on"] + q["back"]
        for k, w in enumerate((q["on"], q["back"])):
            v = [int(t) for t in w.replace("L", "").split("-")]; l = "L" in w and not halves
            if n[k] < v[0] - (l and len(v) == 1): say.append("lanes missing")
            if n[k] > max(v[0] - (l and len(v) == 1), v[-1] - l): say.append("lanes too many")
        if left and not bay and not may and (q["mid"] == "t" or not halves): say.append("lane in the middle missing")
        if bay and not left: say.append("lane in the middle that is none")
        if q["mid"] == "0" and (halves or min(mid) < 0): say.append("median that is none")
        for t in say: d["  " + t] += 1
        if say: d["wrong"] += 1; print(q["road"].title(), round(q["x"]), round(q["z"]), "photograph", q["on"], q["back"], q["mid"], "pack", *n, [round(m, 1) for m in mid])
    for r, d in c.items(): print(r.title(), dict(d))


def main():
    name, what = sys.argv[1:3]; P = Pack(f"{ROOT}/cities/{name}.city"); os.makedirs(WORK, exist_ok=True); os.makedirs(AIR, exist_ok=True)
    if what == "places":
        l = places(P); json.dump(l, open(WORK + "/places.json", "w"), indent=0); k = defaultdict(int)
        for q in l: k[q["kind"]] += 1
        print(len(l), "places:", dict(k)); return
    if what == "compare": return compare(P, name)
    if what == "between": return between(P, name)
    if what == "mids": return mids(P, sys.argv[3])
    if what in ("road", "strips"): return strips(P, sys.argv[3], what)
    l = json.load(open(WORK + "/places.json"))
    a, b = (int(v) for v in sys.argv[3:5]) if len(sys.argv) > 4 else (1, len(l)); pictures(P, l[a - 1:b], what)


if __name__ == "__main__": main()
