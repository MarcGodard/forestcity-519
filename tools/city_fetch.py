#!/usr/bin/env python3
"""Download OpenStreetMap data for a city into citydata/<name>/*.json (cached, resumable).

  tools/city_fetch.py london-on 42.82 -81.40 43.08 -81.10     south west north east
  tools/city_fetch.py london-on 42.82 -81.45 43.08 -81.40 w   a strip beside what is there: its pieces begin with that letter, area.txt grows
"""
import json, os, sys, time, urllib.parse, urllib.request
from concurrent.futures import ThreadPoolExecutor

HOSTS = ["https://overpass-api.de/api/interpreter", "https://overpass.private.coffee/api/interpreter",
         "https://maps.mail.ru/osm/tools/overpass/api/interpreter"]
STEP = .065  # degrees a piece
Q = """[out:json][timeout:120];(
way["highway"]({b});way["building"]({b});relation["building"]({b});
way["natural"~"^(water|wood|scrub|beach|sand)$"]({b});relation["natural"~"^(water|wood)$"]({b});
way["waterway"~"^(river|stream|canal|riverbank|dam|weir)$"]({b});relation["waterway"="riverbank"]({b});
way["landuse"]({b});relation["landuse"]({b});way["leisure"]({b});relation["leisure"]({b});
way["amenity"~"^(parking|school|university|college|hospital|place_of_worship|fuel)$"]({b});
way["railway"~"^(rail|light_rail|tram)$"]({b});way["aeroway"]({b});way["barrier"~"^(fence|wall|hedge)$"]({b});
node["highway"~"^(traffic_signals|stop|crossing|bus_stop|street_lamp|turning_circle)$"]({b});
node["natural"="tree"]({b});node["place"]({b});
node["shop"]({b});node["amenity"]({b});node["leisure"]({b});node["tourism"]({b});
);out body geom qt;"""


TURNS = """[out:json][timeout:120];relation["type"="restriction"]({b});out body;"""  # for city_turns.py


def get(job):
    path, b, k, what = job
    if os.path.exists(path): return True
    q = what.replace("{b}", ",".join("%.5f" % v for v in b)).encode()
    for n in range(10):
        host = HOSTS[(k + n) % len(HOSTS)]
        try:
            r = urllib.request.Request(host, urllib.parse.urlencode({"data": q}).encode(), {"User-Agent": "gridlock-city-pack/1.0"})
            d = json.load(urllib.request.urlopen(r, timeout=150))
            if "runtime error" in d.get("remark", ""): raise RuntimeError(d["remark"][:80])
            with open(path + ".tmp", "w") as f: json.dump(d["elements"], f, separators=(",", ":"))
            os.rename(path + ".tmp", path)
            print(os.path.basename(path), len(d["elements"]), flush=True)
            return True
        except Exception as e:
            print(" retry", os.path.basename(path), host.split("/")[2], repr(e)[:90], flush=True)
            time.sleep(min(60, 4 * 1.6 ** n))
    return False


def main():
    name, (s, w, n, e) = sys.argv[1], map(float, sys.argv[2:6]); more = sys.argv[6] if len(sys.argv) > 6 else ""
    d = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "citydata", name)
    os.makedirs(d, exist_ok=True)
    ny, nx = max(1, round((n - s) / STEP)), max(1, round((e - w) / STEP / 1.35))
    all_ = [s, w, n, e]
    if more: with_ = json.load(open(d + "/area.txt"))["bbox"]; all_ = [f(a, b) for f, a, b in zip((min, min, max, max), all_, with_)]
    json.dump({"bbox": all_}, open(d + "/area.txt", "w"))
    jobs = [(f"{d}/{more}{j}_{i}.json", (s + (n - s) * j / ny, w + (e - w) * i / nx, s + (n - s) * (j + 1) / ny, w + (e - w) * (i + 1) / nx), i + j * nx, Q)
            for j in range(ny) for i in range(nx)]
    os.makedirs(d + "/turn", exist_ok=True); jobs.append((f"{d}/turn/{more}turn.json", (s, w, n, e), 0, TURNS))
    with ThreadPoolExecutor(3) as ex: ok = list(ex.map(get, jobs))
    print("done" if all(ok) else "INCOMPLETE: run again", sum(ok), "of", len(ok))
    sys.exit(not all(ok))


main()
