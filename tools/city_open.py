#!/usr/bin/env python3
"""Fetches the layers a city publishes itself (ArcGIS servers) into citydata/<name>/open/<layer>.json, for city_bake.py.

  python3 -I tools/city_open.py london-on [layer ...]

tools/cities/<name>.json, key "open": layer name to address of the layer, .../MapServer/13. Each file: list of [attributes kept, [[lat, lon], ...]].
Pages already here are not asked for again; delete the .part folder of a layer to begin anew.
"""
import concurrent.futures as F, json, os, sys, time, urllib.parse, urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KEEP = ("Elevation", "VolumeCount", "MaxSpeed", "WallType", "SignCode", "PublicCartoSymbolType", "SidewalkType", "Rotation", "PoleMaterial", "Year", "Diameter", "CommonName", "ConstructionDate", "FlowType", "YearBuilt", "ArchitecturalStyle", "Width", "Material", "From_Name", "To_Name")
NAMED = {"quarter": "GIS_FeatureKey"}  # layers of which a name is kept as well
LIGHTS = {"lamp": ("GIS_ID", "Use1"), "lamp_pole": ("GIS_ID", "PoleUse", "FeedSubtype"), "feed": ("FeedSubtype",), "hydro": ("SubHydroFeature",)}


def ask(url, tries=5, **q):
    q["f"] = "json"
    r = urllib.request.Request(url + "/query?" + urllib.parse.urlencode(q), headers={"User-Agent": "Mozilla/5.0 (compatible; reference-viewer)"})
    for n in range(tries):
        try:
            d = json.load(urllib.request.urlopen(r, timeout=60))
            if "error" not in d: return d
            e = d["error"]
        except Exception as x: e = x
        time.sleep(2 + 4 * n)
    raise RuntimeError(f"{url}: {e}")


def main():
    name = sys.argv[1]
    with open(f"{ROOT}/tools/cities/{name}.json") as f: layers = json.load(f).get("open", {})
    for k, url in layers.items():
        if sys.argv[2:] and k not in sys.argv[2:]: continue
        cache = "lamp-id" if k == "lamp" else k  # earlier lamp pages lack GIS_ID
        d = f"{ROOT}/citydata/{name}/open/{cache}.part"; os.makedirs(d, exist_ok=True)
        ids = sorted(ask(url, where="1=1", returnIdsOnly="true")["objectIds"]); key = ask(url, where="1=1", resultRecordCount=1, returnGeometry="false", outFields="*").get("objectIdFieldName") or "OBJECTID"
        def page(n):
            p = f"{d}/{n}.json"
            if os.path.exists(p): return p
            def get(part):  # long lines make a page too heavy for some servers: then in halves
                try: return ask(url, 5 if len(part) < 20 else 1, where=f"{key}>={part[0]} AND {key}<={part[-1]}", outFields="*", outSR=4326, geometryPrecision=6)["features"]
                except RuntimeError:
                    if len(part) < 20: raise
                    m = len(part) // 2; return get(part[:m]) + get(part[m:])
            o = []
            for a in get(ids[n:n + 1000]):
                g = a.get("geometry") or {}; t = {n: v for n, v in a["attributes"].items() if n in KEEP or n == NAMED.get(k) or n in LIGHTS.get(k, ())}
                if k == "lamp_pole": o.append([t, []])  # table joined to lamp by GIS_ID
                for l in g.get("paths") or g.get("rings") or ([[[g["x"], g["y"]]]] if "x" in g else []): o.append([t, [[y, x] for x, y, *_ in l]])
            with open(p + "~", "w") as f: json.dump(o, f, separators=(",", ":"))
            os.replace(p + "~", p); return p
        with F.ThreadPoolExecutor(4) as pool: parts = list(pool.map(page, range(0, len(ids), 1000)))
        o = []
        for p in parts:
            with open(p) as f: o += json.load(f)
        with open(f"{ROOT}/citydata/{name}/open/{k}.json", "w") as f: json.dump(o, f, separators=(",", ":"))
        print(k, len(ids), "records,", len(o), "pieces", flush=True)


main()
