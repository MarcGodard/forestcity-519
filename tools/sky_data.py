#!/usr/bin/env python3
"""The night sky for src/heaven.h: writes src/heaven_data.inc from published tables.

  uv run --with numpy --with pillow python3 -I tools/sky_data.py <folder>

folder holds, as they come:
  bsc/bsc5.dat.gz        http://tdc-www.harvard.edu/catalogs/bsc5.dat.gz (Bright Star Catalogue, 5th revised edition)
  vsop/VSOP87D.ear ...   https://ftp.imcce.fr/pub/ephem/planets/vsop87/  (ear mer ven mar jup sat)
  moon/lroc_color_2k.jpg https://svs.gsfc.nasa.gov/4720
  mw/gaia.csv            Gaia archive: SELECT source_id/140737488355328 AS hp, COUNT(*) AS n, SUM(POWER(10.0,-0.4*phot_g_mean_mag)) AS f
                         FROM gaiadr3.gaia_source_lite WHERE phot_g_mean_mag BETWEEN 8 AND 17 GROUP BY hp
"""
import base64, csv, gzip, math, sys, zlib
import numpy as np
from PIL import Image

src = sys.argv[1]
out = open(__file__.rsplit("/", 2)[0] + "/src/heaven_data.inc", "w")
out.write("// Written by tools/sky_data.py, not by hand. Sources and licences: README.\n")


def blob(name, raw):
    z = base64.b64encode(zlib.compress(bytes(raw), 9)).decode()
    out.write(f"static const Packed {name}{{{len(raw)}, {len(z)},\n")
    out.write("\n".join('"' + z[i : i + 150] + '"' for i in range(0, len(z), 150)) + "};\n")
    print(name, len(raw), "->", len(z))


# ---- stars: brightest first, place of 2027.0 in J2000 axes, in planes so that they pack ----
stars = []
for l in gzip.open(src + "/bsc/bsc5.dat.gz", "rt", encoding="latin1"):
    l = l.rstrip("\n").ljust(197)
    if not l[75:77].strip() or not l[102:107].strip():
        continue
    ra = (int(l[75:77]) + int(l[77:79]) / 60 + float(l[79:83]) / 3600) * 15
    de = (int(l[84:86]) + int(l[86:88]) / 60 + int(l[88:90]) / 3600) * (-1 if l[83] == "-" else 1)
    v = float(l[102:107])
    bv = float(l[109:114]) if l[109:114].strip() else 0.4
    pr, pd = (float(x) if x.strip() else 0 for x in (l[148:154], l[154:160]))
    if v > 6.5:
        continue
    de2 = de + pd * 27 / 3600
    ra2 = ra + pr * 27 / 3600 / math.cos(math.radians(de))
    stars.append((v, ra2 % 360, de2, bv))
stars.sort()
a = np.array(stars)
ra = np.round(a[:, 1] / 360 * (1 << 20)).astype(int) & 0xFFFFF
de = np.round((a[:, 2] + 90) / 180 * 0xFFFFF).astype(int)
mag = np.round((a[:, 0] + 2) * 100).astype(int)
bv = np.clip(np.round((a[:, 3] + 0.5) * 100), 0, 255).astype(int)
planes = [ra & 255, ra >> 8 & 255, de & 255, de >> 8 & 255, ra >> 16 | de >> 16 << 4, mag & 255, mag >> 8, bv]
out.write(f"enum {{ STARS = {len(a)} }};\n")
blob("STAR_PACK", np.concatenate(planes).astype(np.uint8).tobytes())

# ---- the planets: VSOP87D, longitude, latitude and distance in the ecliptic of the date, as far as a few seconds of arc ----
terms, series = [], []
CUT = {"ear": 6e-6, "mer": 1e-5, "ven": 1e-5, "mar": 1.5e-5, "jup": 1.5e-5, "sat": 2e-5}
for p in ("mer", "ven", "ear", "mar", "jup", "sat"):
    got = {}
    for l in open(f"{src}/vsop/VSOP87D.{p}"):
        if "VARIABLE" in l:
            var, pw = int(l[41]) - 1, int(l[59])
            continue
        A, B, C = float(l[79:97]), float(l[97:111]), float(l[111:131])
        far = A * 0.05**pw / (1 if var < 2 else {"mer": 0.4, "ven": 0.7, "ear": 1, "mar": 1.5, "jup": 5.2, "sat": 9.5}[p])
        if abs(far) > CUT[p] / 3:  # good through 1950 to 2075
            got.setdefault((var, pw), []).append((A, B, C))
    for var in range(3):
        for pw in range(4):
            t = got.get((var, pw), [])
            series.append(len(t))
            terms += t
out.write(f"static const uint8_t VSOP_N[6][3][4] = {{{', '.join(map(str, series))}}};\n")
out.write("static const double VSOP[][3] = {\n")
line = ""
for A, B, C in terms:
    s = "{%.8g,%.7g,%.11g}," % (A, B, C)
    if len(line) + len(s) > 158:
        out.write(line + "\n")
        line = ""
    line += s
out.write(line + "};\n")
print("terms", len(terms), "longest", max(series))

# ---- the near side of the moon and a little past its edge: longitude -100 .. 100, latitude -90 .. 90 ----
im = Image.open(src + "/moon/lroc_color_2k.jpg").convert("L")
w, h = im.size
im = im.crop((int(w * (80 / 360)), 0, int(w * (280 / 360)), h)).resize((256, 256), Image.LANCZOS)
m = np.asarray(im).astype(int) >> 2
d = np.diff(np.concatenate([np.zeros((256, 1), int), m], 1), axis=1) & 255
blob("MOON_PACK", d.astype(np.uint8).tobytes())


# ---- the Milky Way: light of all stars too faint for the eye, by galactic longitude and the root of the latitude ----
def nest(n, p):  # healpix, nested: pixel -> direction
    f = p // (n * n)
    q = p % (n * n)
    x = np.zeros_like(p)
    y = np.zeros_like(p)
    for i in range(8):
        x |= (q >> (2 * i) & 1) << i
        y |= (q >> (2 * i + 1) & 1) << i
    jr = np.array([2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4])[f] * n - x - y - 1
    nr = np.where(jr < n, jr, np.where(jr > 3 * n, 4 * n - jr, n))
    z = np.where(jr < n, 1 - nr**2 / (3 * n * n), np.where(jr > 3 * n, nr**2 / (3 * n * n) - 1, (2 * n - jr) * 2 / (3 * n)))
    ks = np.where((jr < n) | (jr > 3 * n), 0, (jr - n) & 1)
    jp = (np.array([1, 3, 5, 7, 0, 2, 4, 6, 1, 3, 5, 7])[f] * nr + x - y + 1 + ks) // 2
    jp = np.where(jp > 4 * nr, jp - 4 * nr, np.where(jp < 1, jp + 4 * nr, jp))
    phi = (jp - (ks + 1) / 2) * (math.pi / 2 / nr)
    s = np.sqrt(1 - z * z)
    return np.stack([s * np.cos(phi), s * np.sin(phi), z], -1)


rows = [(int(r["hp"]), float(r["f"])) for r in csv.DictReader(open(src + "/mw/gaia.csv"))]
flux = np.zeros(12 * 64 * 64)
for k, f in rows:
    flux[k] = f
G = np.array([[-0.0548755604, -0.8734370902, -0.4838350155], [0.4941094279, -0.4448296300, 0.7469822445], [-0.8676661490, -0.1980763734, 0.4559837762]])
v = nest(64, np.arange(len(flux))) @ G.T
W, H = 360, 96
u = (np.arange(W) + 0.5) / W * 2 * math.pi
r = (np.arange(H) + 0.5) / H * 2 - 1
b = np.sign(r) * r * r * math.pi / 2
g = np.zeros((H, W))
for j in range(H):
    d = np.stack([np.cos(b[j]) * np.cos(u), np.cos(b[j]) * np.sin(u), np.full(W, np.sin(b[j]))], -1)
    s = math.radians(0.75 + 1.6 * min(1, abs(math.degrees(b[j])) / 30))  # single stars show where there is little else
    k = np.exp((d @ v.T - 1) / (s * s))
    g[j] = (k @ flux) / k.sum(1)
print("light", np.percentile(g, [1, 10, 50, 90, 99, 100]))
g = np.sqrt(np.clip(g / np.percentile(g, 99.7), 0, 1))
blob("MILKY_PACK", np.round(g * 255).astype(np.uint8).tobytes())
Image.fromarray(np.round(g * 255).astype(np.uint8)).resize((1440, 768)).save(src + "/milky.png")
