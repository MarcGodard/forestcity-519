#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.1"]
# ///
"""uv run tools/city_surface.py london-on

Keys are OSM way numbers or trail_X_Z at the middle of a missing City
trail run, in centimetres east and south of the pack origin. The seen file
holds direct readings above .6 as [surface, width in metres]. "none" marks
a missing path. Never spread it to the next way.
"""
import json, math, re, sys, zlib
from collections import Counter, defaultdict
from pathlib import Path

from shapely import LineString, MultiLineString, Point, Polygon, STRtree, build_area

from city_paths import PATHS, Near, join, missing, title
from city_signs import Pack, ROOT

CITIES = Path(ROOT) / "tools/cities"
WORK = Path(ROOT) / "build/astra"
# Paved and unpaved give only a family. Use the usual local material in each.
SURFACES = {
    "asphalt": "asphalt paved",
    "concrete": "concrete concrete:plates concrete:lanes cement",
    "limestone": "fine_gravel crushed_stone crushed_limestone limestone compacted",
    "gravel": "gravel pebblestone coarse_gravel",
    "earth": "earth ground dirt mud sand unpaved dirt;grass dirt/sand/grass",
    "grass": "grass grass_paver",
    "woodchips": "woodchips wood_chips mulch",
    "wood": "wood boardwalk",
    "stone": "stone paving_stones sett bricks cobblestone stepping_stones",
}
MATERIAL = {tag: surface for surface, tags in SURFACES.items() for tag in tags.split()}
SOURCES = ("tag", "same", "hint", "photo", "guess")
ESA = ("MEDWAY VALLEY", "MEDWAY CREEK", "SIFTON BOG", "KAINS WOODS", "MEADOWLILY",
       "WESTMINSTER PONDS", "WARBLER WOODS", "COVES", "KILALLY WOODS")


class Way:
    def __init__(self, key, tags, points):
        self.line = LineString(points)
        self.mid = self.line.interpolate(.5, normalized=True)
        self.key = key or f"trail_{round(self.mid.x * 100)}_{round(self.mid.y * 100)}"
        self.ends = points[0], points[-1]
        self.t = tags.copy()
        self.kind = tags.get("highway", "trail")
        self.name = title(tags.get("name", ""))
        self.bridge = tags.get("bridge", "no") != "no"
        # No rule sees its own surface. Metal, mixed and a trail name have no translation.
        self.raw = self.t.pop("surface", "")
        self.tag = MATERIAL.get(self.raw)


def ground(t):
    n, l, u, a = (t.get(k) for k in ("natural", "leisure", "landuse", "amenity"))
    if n == "wood" or u == "forest": return "wood"
    if n == "wetland" or "wetland" in t: return "wetland"
    if u in ("farmyard", "farmland", "meadow", "orchard"): return "farm"
    if l == "golf_course": return "golf"
    if l == "nature_reserve": return "reserve"
    if a == "school": return "school"
    if l in ("park", "pitch", "playground") or u == "recreation_ground": return "park"
    if a == "parking": return "lot"
    if t.get("place") == "square" or (t.get("highway") == "pedestrian" and t.get("area") == "yes"): return "plaza"


def read(city):
    folder = Path(ROOT) / "citydata" / city
    c = Pack(city)
    ways, seen, mapped = [], set(), Near(8)
    areas, lines = defaultdict(list), defaultdict(list)

    def coords(w):
        return [c.xy(g["lat"], g["lon"]) for g in w["geometry"]]

    for file in sorted(folder.glob("*.json")):
        with file.open() as f: data = json.load(f)
        for w in data:
            key = w["type"], w["id"]
            if key in seen or key[0] == "node": continue
            seen.add(key)
            t = w.get("tags", {})
            land = ground(t)
            if key[0] == "relation":
                if not land: continue
                rings = [coords(m) for m in w["members"] if m.get("geometry")]
                poly = build_area(MultiLineString(rings))
            else:
                h = t.get("highway")
                if not (land or h in PATHS) or len(w.get("geometry", ())) < 2: continue
                p = coords(w)
                if h in PATHS and t.get("footway") not in ("sidewalk", "crossing"):
                    ways.append(Way(str(w["id"]), t, p))
                    mapped.add(p)
                if not land or len(p) < 4 or p[0] != p[-1]: continue
                poly = Polygon(p)
            areas[land].append(poly)
            if any(s in title(t.get("name", "")) for s in ESA): areas["esa"].append(poly)
    if not ways: sys.exit(f"No paths in {folder}")

    def layer(name):
        with (folder / f"open/{name}.json").open() as f:
            for t, p in json.load(f):
                if len(p) >= 2: yield t, [c.xy(*q) for q in p]

    # A road beside a trail need not be the path. Test against the ways above.
    links = [(2, "", p) for _, p in layer("trail")]
    trails = {}
    for _, _, line in join(links):
        for p in missing(line, mapped):
            w = Way(None, {}, p)
            if w.key in trails and not w.line.equals(trails[w.key].line):
                raise ValueError(f"Two trails share {w.key}")
            trails[w.key] = w
    ways.extend(trails.values())
    lines["trail"] = [LineString(p) for _, _, p in links]
    with (CITIES / f"{city}.bikes.json").open() as f:
        lines["bike"] = [LineString([c.xy(*q) for q in b["line"]]) for b in json.load(f)["lines"]]
    for t, p in layer("sidewalk"):
        if t.get("Material") == "Concrete": lines["sidewalk"].append(LineString(p))
    for _, p in layer("walkway"): lines["link"].append(LineString(p))
    for _, p in layer("wild"):
        if len(p) >= 4: areas["trees"].append(Polygon(p))
    woods = STRtree(areas["wood"] + areas["trees"])
    land = [k for k, group in areas.items() for _ in group]
    polygons = STRtree([g for group in areas.values() for g in group])
    routes = {k: STRtree(group) for k, group in lines.items()}
    for w in ways:
        # Sample along the way so a single crossing cannot make a bike route.
        samples = [w.line.interpolate(r, normalized=True) for r in (.1, .3, .5, .7, .9)]
        hits = defaultdict(set)
        for j, i in zip(*polygons.query(samples, predicate="intersects")):
            hits[land[i]].add(j)
        w.land = {k for k in hits if len(hits[k]) >= 3}
        for k, radius in (("bike", 13), ("sidewalk", 2), ("link", 4), ("trail", 6)):
            along, _ = routes[k].query(samples, predicate="dwithin", distance=radius)
            if len(set(along)) >= 4: w.land.add(k)
        sidewalks = routes["sidewalk"]
        w.side = sum(len(sidewalks.query(Point(p), predicate="dwithin", distance=3)) > 0 for p in w.ends)
        w.town = len(sidewalks.query(w.mid, predicate="dwithin", distance=150)) > 0
        i, j = c.where(w.mid.x, w.mid.y)
        w.inside = 0 <= i < c.nx and 0 <= j < c.nz
        w.bike = w.kind == "cycleway" or w.t.get("bicycle") in ("designated", "yes")
    return ways, woods


def continuations(ways):
    ends, names = defaultdict(list), defaultdict(list)
    for w in ways:
        if w.name: names[w.name].append(w)
        if w.bridge or w.kind == "steps" or w.ends[0] == w.ends[1]: continue
        for i, end in enumerate(w.ends):
            q = w.line.interpolate(min(8, w.line.length) * (1 if not i else -1))
            ends[end].append((w, math.atan2(q.y - end[1], q.x - end[0])))
    for w in ways:
        w.same = None
        # A deck or a flight of steps often changes surface at the join.
        if w.bridge or w.kind == "steps": continue
        neighbours = []
        for end in w.ends:
            arm = next((a for v, a in ends[end] if v is w), None)
            if arm is None: break
            straight = [v for v, a in ends[end] if v is not w and math.cos(a - arm) < -.8]
            if len(straight) != 1: break
            neighbours.append(straight[0])
        # London splits a continuous path at junctions and changes of access.
        if len(neighbours) == 2 and neighbours[0] is not neighbours[1]:
            a, b = neighbours
            if a.tag and a.tag == b.tag:
                w.same = a.tag, "both ends"
                continue
        # Named trails here often have many separately mapped pieces.
        if w.name:
            other = [v.tag for v in names[w.name] if v is not w and not v.bridge and v.tag]
            if len(other) >= 2 and len(set(other)) == 1: w.same = other[0], "same name"
    return ends


def predict(w):
    if w.same: return w.same
    t, h, land, name = w.t, w.kind, w.land, w.name
    length = w.line.length
    wild = land & {"trees", "wood", "reserve", "wetland", "esa"}
    # Sifton Bog and the wet ravines have raised plank walks.
    if t.get("bridge") == "boardwalk" or "BOARDWALK" in name: return "wood", "boardwalk"
    if w.bridge:
        if wild and h != "cycleway": return "wood", "trail bridge"
        # The larger street bridges carry concrete walks and paved cycle tracks.
        if "sidewalk" in land or w.side:
            return ("asphalt" if h == "cycleway" else "concrete"), "street bridge"
        if h == "cycleway": return "asphalt", "cycle bridge"
        return "wood", "footbridge"
    # London builds concrete stairs in town and timber steps in the woods.
    if h == "steps": return ("wood", "forest steps") if wild else ("concrete", "town steps")
    # The Thames Valley Parkway is asphalt nearly everywhere.
    if "THAMES VALLEY PARKWAY" in name or "THOMAS VALLEY PARKWAY" in name: return "asphalt", "Parkway"
    # Riders cut single tracks in the woods at Fanshawe and Boler.
    if any(k.startswith("mtb:") for k in t) or t.get("sport") == "mtb": return "earth", "mountain bike"
    # The Thames Valley Trail and Fanshawe Trail are worn into the soil.
    if "THAMES VALLEY TRAIL" in name or "FANSHAWE TRAIL" in name: return "earth", "hiking trail"
    # Hiking grades and faint tracks mark rough trails in the valley.
    if "sac_scale" in t: return "earth", "hiking grade"
    if "trail_visibility" in t:
        # An obvious open trail can be a mown lane across a field.
        if t["trail_visibility"] == "excellent" and not wild: return "grass", "mown trail"
        return "earth", "trail visibility"
    # Narrow shortcuts wear through grass to the soil.
    width = re.match(r"\d+(?:\.\d+)?", t.get("width", ""))
    metres = float(width[0]) if width else None
    if t.get("informal") == "yes" or (metres and metres < 1): return "earth", "worn shortcut"
    # Farm lanes lose their gravel as the track grade falls.
    grade = t.get("tracktype")
    if grade == "grade1": return "asphalt", "sealed track"
    if grade == "grade2": return "gravel", "stone track"
    if grade in ("grade3", "grade4"): return "earth", "rough track"
    if grade == "grade5" or "farm" in land: return "grass", "field track"
    # London paves its separated bike lanes and wide shared paths.
    if h == "cycleway" and t.get("cycleway") == "crossing": return "asphalt", "bike crossing"
    if h == "cycleway" and (length >= 35 or not w.side): return "asphalt", "through cycleway"
    if t.get("segregated") == "yes" or ("bike" in land and t.get("bicycle") == "designated"):
        return "asphalt", "City bike route"
    if metres and metres >= 1.8: return "asphalt", "wide path"
    # Tiny pieces along the street can be part of the concrete walk.
    if h == "cycleway": return "concrete", "sidewalk cycleway"
    # Cart paths carry vehicles between holes.
    if "golf" in t or "golf" in land: return "asphalt", "golf carts"
    # The ESAs have trodden earth with a few chipped paths and boardwalks.
    if "esa" in land or any(s in name for s in ESA): return "earth", "ESA"
    if h == "track":
        # The City's trails often use dirt tracks. Other lanes carry trucks on gravel.
        return ("earth", "trail track") if "trail" in land else ("gravel", "vehicle track")
    # Horse trails at Komoka and motor trails east of town run on soil.
    if h == "bridleway" or t.get("horse") == "designated": return "earth", "bridleway"
    if h == "path" and t.get("motor_vehicle") == "designated": return "earth", "motor trail"
    if wild:
        # The City's shared paths carry on into the woods from paved parks.
        if w.bike and "segregated" in t and "trail" in land: return "asphalt", "wooded bikeway"
        # Worn woodland paths off the City's network seldom reach a sidewalk.
        if not w.bike and not w.side and "trail" not in land: return "earth", "woodland footpath"
        return "earth", "woodland"
    # London's lit walks near buildings tend to be poured concrete.
    if t.get("lit") == "yes": return ("asphalt" if w.bike or h == "path" else "concrete"), "lit walk"
    # Downtown squares have decorative pavers.
    if "plaza" in land or (h == "pedestrian" and math.hypot(w.mid.x, w.mid.y) < 750):
        return "stone", "plaza"
    # Suburban through routes for bikes are usually paved.
    if t.get("bicycle") in ("designated", "yes"):
        if "park" in land: return "asphalt", "park bikeway"
        if length >= 50: return "asphalt", "shared path"
    # Links between suburban streets are asphalt or continue a concrete sidewalk.
    if "link" in land: return "asphalt", "street link"
    if "sidewalk" in land or w.side == 2: return "concrete", "sidewalk link"
    # Paths around school fields and in suburban parks are mostly asphalt.
    if "park" in land or "school" in land:
        if not w.town and length >= 100: return "earth", "outlying park"
        return "asphalt", "park or school"
    # Walking lanes through lots share the asphalt under the cars.
    if "lot" in land: return "asphalt", "parking lot"
    if w.side and h == "footway":
        # Straight approaches often extend the slabs of the street sidewalk.
        if length <= 1.02 * math.dist(*w.ends): return "concrete", "straight spur"
        return "concrete", "sidewalk spur"
    # Beyond the last streets the City also maps informal trails.
    if "trail" in land:
        return ("asphalt", "town trail") if w.town else ("earth", "outlying trail")
    # Long walks away from streets include worn paths through open land.
    if length >= 100 and not w.town: return "earth", "country walk"
    if h == "path" or length >= 100: return "asphalt", "other path"
    return "concrete", "other walk"


def test(ways):
    scores = defaultdict(Counter)
    for w in ways:
        surface, rule = predict(w)
        w.answer, w.rule = surface, rule
        s = scores[rule]
        if w.tag:
            s["n"] += 1
            s["hit"] += surface == w.tag
            # Paved and unpaved alone cannot confirm an exact material.
            if w.raw not in ("paved", "unpaved"):
                s["specific"] += 1
                s["correct"] += surface == w.tag
        else:
            s["used"] += 1
    sources = {}
    print("One tag hidden at a time. Specific omits paved and unpaved.")
    print(f'{"Rule":20} {"Right":>11} {"Rate":>7} {"Specific":>11} {"Used":>6}  Source')
    for rule, s in sorted(scores.items(), key=lambda pair: -pair[1]["n"]):
        n, hit, count, correct = s["n"], s["hit"], s["specific"], s["correct"]
        source = "guess"
        # A lone example is too little to call a hint. Check both sets.
        if count >= 5 and 100 * hit >= 85 * n and 100 * correct >= 85 * count:
            source = "same" if rule in ("both ends", "same name") else "hint"
        sources[rule] = source
        rate = f"{hit/n:.1%}" if n else "-"
        print(f'{rule:20} {f"{hit}/{n}":>11} {rate:>7} {f"{correct}/{count}":>11} {s["used"]:6}  {source}')
    for source in ("same", "hint", "guess", "all"):
        rows = [s for rule, s in scores.items() if source in ("all", sources[rule])]
        n, hit = sum(s["n"] for s in rows), sum(s["hit"] for s in rows)
        if n: print(f"{source:20} {hit:6}/{n} {hit/n:7.1%}")
    return sources, scores


def revised(w):
    # Short shared links between houses often have concrete slabs.
    if w.rule == "shared path" and w.line.length < 150 and w.t.get("bicycle") == "designated":
        return "concrete"
    # Park paths stay paved away from streets and between sidewalks.
    if w.rule == "outlying park" and w.kind != "trail": return "asphalt"
    if w.rule == "sidewalk link" and "park" in w.land and "sidewalk" not in w.land and w.line.length >= 100:
        return "asphalt"
    return w.answer


def review(ways, seen):
    scores = defaultdict(Counter)
    trails = defaultdict(Counter)
    for w in ways:
        before = w.answer
        if w.source == "guess": w.answer = revised(w)
        if w.key not in seen: continue
        surface, _ = seen[w.key]
        if surface not in SURFACES and surface != "none": raise ValueError(w.key)
        if w.kind == "trail": trails[w.rule][surface] += 1
        # Reserve a third by way so two views always stay together.
        held = zlib.crc32(w.key.encode()) % 3 == 0
        groups = [w.rule]
        if w.source == "guess": groups.append("All guesses")
        for group in groups:
            c = scores[group]
            c["n"] += 1
            c["right"] += before == surface
            if held:
                c["test"] += 1
                c["old"] += before == surface
                c["new"] += w.answer == surface
            elif before != w.answer:
                c["changed"] += 1
                c["better"] += w.answer == surface
        if not w.tag: w.answer, w.source = surface, "photo"

    def rate(hit, n):
        return f"{hit}/{n} {hit/n:.1%}" if n else "-"

    print("\nDirect readings by way. Training column shows only changed guesses.")
    print(f'{"Original rule":20} {"Original":>15} {"Training":>15} {"Held before":>15} {"Held after":>15}')
    for rule, c in sorted(scores.items()):
        print(f'{rule:20} {rate(c["right"], c["n"]):>15} {rate(c["better"], c["changed"]):>15}'
              f' {rate(c["old"], c["test"]):>15} {rate(c["new"], c["test"]):>15}')
    print("City trail lines with no visible path")
    for rule, c in sorted(trails.items()):
        print(rule, rate(c["none"], c.total()), "majority" if 2 * c["none"] > c.total() else "")


def extend(ways, ends):
    # Include branches that meet the middle of a known path.
    known = defaultdict(set)
    for w in ways:
        if w.source != "guess":
            for point in w.line.coords: known[point].add(w.answer)
    offers = defaultdict(set)
    for w in ways:
        if w.source != "photo" or w.answer == "none": continue
        for end in w.ends:
            here = w
            while not known[end] - {w.answer}:
                arms = ends[end]
                angle = next((a for v, a in arms if v is here), None)
                if angle is None: break
                straight = [(v, a) for v, a in arms if math.cos(a - angle) < -.8]
                if len(straight) != 1: break
                there, back = straight[0]
                if sum(math.cos(a - back) < -.8 for _, a in arms) != 1: break
                if there.source == "photo" or w.answer in offers[there]: break
                # A single way cannot take a new surface halfway along.
                if any(known[p] - {w.answer} for p in there.line.coords[1:-1]): break
                offers[there].add(w.answer)
                a, b = there.ends
                end = b if end == a else a
                here = there
    for w, materials in offers.items():
        if len(materials) == 1 and not w.tag:
            w.answer, w.source = materials.pop(), "photo"


def places(w, woods):
    # Look near the middle, or one third and two thirds along a long way.
    line, length = w.line, w.line.length
    targets = (.33, .67) if length >= 600 else (.5,)
    first = None
    for target in targets:
        distances = range(math.ceil(length * .1), math.ceil(length * .9), 3)
        for d in [target * length] + sorted(distances, key=lambda d: abs(d - target * length)):
            p = line.interpolate(d)
            if first is not None and first.distance(p) < 100: continue
            if len(woods.query(p, predicate="dwithin", distance=2)): continue
            a, b = line.interpolate(max(0, d - 3)), line.interpolate(d + 3)
            span = a.distance(b)
            if span < .8 * min(6, d + 3, length - d + 3, length): continue
            first = p
            yield dict(id=w.key, x=round(p.x, 2), z=round(p.y, 2), dx=round((b.x - a.x) / span, 5),
                       dz=round((b.y - a.y) / span, 5), length=round(length, 2), guess=w.answer, why=w.rule)
            break


def doubts(ways, woods, scores):
    def rank(w):
        if (w.bike or "bike" in w.land or w.rule == "mountain bike") and w.line.length >= 100: group = 0
        elif w.land & {"park", "reserve", "esa"}: group = 1
        else: group = 2
        return group, -w.line.length, w.key

    def unsure(w):
        if w.source == "guess": return True
        s = scores[w.rule]
        return w.source == "hint" and (s["specific"] < 20 or s["hit"] < .9 * s["n"])

    out = []
    for w in sorted((w for w in ways if w.inside and unsure(w)), key=rank):
        out.extend(places(w, woods))
        if len(out) >= 400: break
    return out[:400]


def table(ways, columns, field):
    km = Counter()
    for w in ways:
        for row in (w.answer, "total"):
            for column in (getattr(w, field), "total"):
                km[row, column] += w.line.length / 1000
    print(f'\n{"km":10}' + "".join(f"{k:>11}" for k in (*columns, "total")))
    for row in (*SURFACES, "total"):
        print(f"{row:10}" + "".join(f"{km[row, k]:11.2f}" for k in (*columns, "total")))


def put(city):
    ways, woods = read(city)
    ends = continuations(ways)
    sources, scores = test(ways)
    path = CITIES / f"{city}.surfaces.json"
    readings = CITIES / f"{city}.seen.json"
    for w in ways:
        w.source = sources[w.rule]
        if w.tag: w.answer, w.source = w.tag, "tag"
    if readings.exists():
        review(ways, json.loads(readings.read_text()))
        extend(ways, ends)
    answers = {w.key: [w.answer, w.source] for w in ways}
    shots = doubts(ways, woods, scores)
    WORK.mkdir(parents=True, exist_ok=True)
    (WORK / "doubts.json").write_text("[\n" + ",\n".join(map(json.dumps, shots)) + "\n]\n")
    path.write_text("{\n" + ",\n".join(f'  "{k}": {json.dumps(answers[k])}' for k in sorted(answers)) + "\n}\n")
    print(f"{len(answers)} surfaces, {len(shots)} places to check on {len({q['id'] for q in shots})} ways")
    unknown = Counter(w.raw for w in ways if w.raw and not w.tag)
    if unknown: print("No direct translation for", dict(unknown))
    absent = [w for w in ways if w.answer == "none"]
    print(f"Excluded {len(absent)} absent paths, {sum(w.line.length for w in absent)/1000:.2f} km")
    ways = [w for w in ways if w.answer != "none"]
    table(ways, SOURCES, "source")
    table(ways, ("cycleway", "path", "footway", "track", "bridleway", "steps", "pedestrian", "trail"), "kind")
    print("\nCycleways and other ways marked bicycle=yes or bicycle=designated")
    table((w for w in ways if w.bike), SOURCES, "source")


if __name__ == "__main__": put(*sys.argv[1:])
