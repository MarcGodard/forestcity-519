#!/usr/bin/env python3
"""Street photos next to the game, seen from the same spot. For looking only: photos stay in citydata/ (never in git).

    python3 tools/city_photos.py london-on 42.9925,-81.2525 [radius m, 500 at most] [how many] [game binary]
      -> citydata/london-on/photos/pairs/<lat,lon>-<k>.jpg, left the photo, right the game, eight to a sheet
Source: KartaView (CC BY-SA), taken from cars, 2017 to 2019 here. Needs ImageMagick. One game at a time (2.3 GB each): build/game.lock."""
import base64, json, math, os, subprocess, sys, tempfile, urllib.request
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def get(url):
    with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (compatible; reference-viewer)"}), timeout=40) as r: return r.read()


def main():
    name, at = sys.argv[1], sys.argv[2]
    rad, want = int((sys.argv[3:] or [300])[0]), int((sys.argv[4:] or [16])[0])
    exe = (sys.argv[5:] or [ROOT + "/build/tank/gridlock"])[0]
    lat, lon = map(float, at.split(","))
    lat0, lon0 = json.load(open(f"{ROOT}/tools/cities/{name}.json"))["centre"]
    ky = 110574 + 1119.6 * math.sin(math.radians(lat0)) ** 2  # as in city_bake.py
    kx = 111320 * math.cos(math.radians(lat0)) * (1 + .00335 * math.sin(math.radians(lat0)) ** 2)
    d = f"{ROOT}/citydata/{name}/photos"; os.makedirs(d + "/pairs", exist_ok=True)
    q = []
    for page in range(1, 9):
        r = (json.loads(get(f"https://api.kartaview.org/2.0/photo/?lat={lat}&lng={lon}&radius={rad}&itemsPerPage=100&page={page}")).get("result") or {}).get("data") or []
        q += r
        if len(r) < 100: break
    pick = []  # one for a place and a way of looking, the best lit hour first
    for p in sorted(q, key=lambda p: abs(int(p["shotDate"][11:13]) - 13)):
        if not p.get("heading") or not float(p["heading"]): continue
        x, z, h = (float(p["lng"]) - lon0) * kx, (lat0 - float(p["lat"])) * ky, float(p["heading"])
        if any(math.hypot(x - a, z - b) < 28 and abs((h - c + 180) % 360 - 180) < 50 for a, b, c, *_ in pick): continue
        pick.append((x, z, h, p["id"], p["fileurlProc"], p["shotDate"][:10]))
    print(len(q), "photos,", len(pick), "views"); pick = pick[:want]

    def load(p):
        f = f"{d}/{p[3]}.jpg"
        if not os.path.exists(f):
            try: b = get("https://cdn.kartaview.org/pr:sharp/" + base64.urlsafe_b64encode(p[4].encode()).decode().rstrip("="))
            except OSError: return None
            if b[:2] != b"\xff\xd8": return None
            open(f, "wb").write(b)
        return f
    with ThreadPoolExecutor(6) as ex: got = [(p, f) for p, f in zip(pick, ex.map(load, pick)) if f]
    with tempfile.TemporaryDirectory(dir=d) as t:
        open(t + "/list", "w").write("".join(f"{t}/{k} 800 600 14 {p[0]:.1f} 1.6 {p[1]:.1f} {p[2] - 90:.0f} 3\n" for k, (p, _) in enumerate(got)))
        subprocess.run(["flock", ROOT + "/build/game.lock", exe], env={**os.environ, "GRIDLOCK_SHOTS": t + "/list", "GRIDLOCK_SEASON": os.environ.get("GRIDLOCK_SEASON", "1")}, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600, cwd=ROOT)
        for s in range(0, len(got), 8):
            a = []
            for k, (p, f) in list(enumerate(got))[s:s + 8]: a += ["-label", f"{p[0]:.0f},{p[1]:.0f} to {p[2]:.0f}  {p[5]}", "jpeg:" + f + "[800x600]", "-label", "game", f"ppm:{t}/{k}"]
            o = f"{d}/pairs/{at}-{s // 8}.jpg"
            subprocess.run(["montage", *a, "-tile", "4x", "-geometry", "480x360+3+3", "-quality", "88", o], check=True); print(o)


main()
