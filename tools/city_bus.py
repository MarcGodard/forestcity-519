"""Bus lines from a transit agency's open schedule (GTFS), for the bus shifts in missions.h. Used by city_bake.py.

  curl -L -o citydata/<name>/gtfs/<any>.zip <address>     London: https://www.londontransit.ca/gtfsfeed/google_transit.zip
"""
import csv, glob, io, re, zipfile
from collections import Counter, defaultdict


def lanes(c, ways):
    """Bus lanes as rows of the existing lane letters. A way can cover several blocks
    or end halfway along one. Match the street at the middle of each baked piece."""
    import city_cross as cross
    by_name = defaultdict(list)
    for q in ways:
        p = [c.xy(g["lat"], g["lon"]) for g in q["geometry"]]
        t = q["tags"]
        by_name[t["name"].upper()].append((p, t))
    rows = []
    for r in c.tree["road"][1]:
        if r["name"] not in by_name or cross.length(r["p"]) < 13: continue
        m = cross.cut(r["p"], cross.length(r["p"]) / 2)[0][-1]
        d, p, t = min(((cross.near(m, p), p, t) for p, t in by_name[r["name"]]), key=lambda v: v[0])
        if d > 5: continue
        a, b = r["p"][0], r["p"][-1]
        if (b[0] - a[0]) * (p[-1][0] - p[0][0]) + (b[1] - a[1]) * (p[-1][1] - p[0][1]) <= 0: continue
        back = t.get("bus:lanes:backward", "")
        for e, n in enumerate((r["b"], r["f"])):
            if n < 2: continue
            use = back if not e else t.get("bus:lanes:forward", t.get("bus:lanes", ""))
            w = ["T"] * n
            if use.split("|")[-1] == "designated": w[-1] = "B"
            # A bus running against a one way street has the far left lane.
            # The map counts it in the width but cars still go one way.
            if not r["b"] and n >= 3 and back == "designated": w[0] = "B"
            if "B" in w:
                x, z = b if e else a
                rows.append(f"{x:.0f} {z:.0f} {round(cross.bearing(r, e) + 180) % 360} {''.join(w)};")
    return "".join(sorted(set(rows)))


def lines(root, name):
    """[(sign, [(stop, lat, lon)])]: of every route and direction the way most of its buses go."""
    out = []
    for p in sorted(glob.glob(f"{root}/citydata/{name}/gtfs/*.zip")):
        z = zipfile.ZipFile(p); rows = lambda n: csv.DictReader(io.TextIOWrapper(z.open(n), "utf-8-sig"))
        short = {r["route_id"]: r["route_short_name"].lstrip("0") for r in rows("routes.txt")}; kinds = defaultdict(Counter); one = {}
        for t in rows("trips.txt"):
            k = t["shape_id"], t["trip_headsign"]; kinds[t["route_id"], t["direction_id"]][k] += 1; one.setdefault((t["route_id"], t["direction_id"], *k), t["trip_id"])
        want = {}
        for (r, d), c in kinds.items():
            k = min(c, key=lambda k: (-c[k], k)); want[one[r, d, *k]] = (short[r], k[1])
        seq = defaultdict(list)
        for s in rows("stop_times.txt"):
            if s["trip_id"] in want: seq[s["trip_id"]].append((int(s["stop_sequence"]), s["stop_id"]))
        stop = {s["stop_id"]: (re.sub(r"\s+(NB|SB|EB|WB|NS|FS)\b.*$|\s*-\s*#.*$", "", s["stop_name"]).strip().upper().replace("UNIVERSTIY", "UNIVERSITY"), float(s["stop_lat"]), float(s["stop_lon"])) for s in rows("stops.txt")}
        for t, (r, sign) in sorted(want.items(), key=lambda q: (int(re.sub(r"\D", "", q[1][0]) or 0), q[1])):
            l = [stop[i] for _, i in sorted(seq[t]) if i in stop]; l = [q for n, q in enumerate(l) if not n or q[1:] != l[n - 1][1:]]
            if len(l) > 4: out.append((re.sub(rf"^{r} (TO )?(?={r})|^{r} (?={r}[A-Z]? )", "", f"{r} {sign}".upper()).replace("HOSPTIAL", "HOSPITAL"), l))
    return out


def markings():
    """Update the London transit and crossing markings for existing packs."""
    from pathlib import Path
    import json
    root = Path(__file__).resolve().parents[1]
    data = json.loads((root / "tools/cities/london-on.arrows.json").read_text())
    lines = ["// python3 tools/city_bus.py --markings"]
    for x, z, X, Z, row, curb, median in data["transit"]:
        if not re.fullmatch("[LBM]?T+(BR?)?", row) or len(row) > 7:
            raise ValueError(row)
        def spans(runs):
            if len(runs) > 16:
                raise ValueError(runs)
            parts = []
            prev = 0
            for start, end, *period in runs:
                if runs != [[-1, -1]] and (prev == -1 or start < prev or end != -1 and end <= start):
                    raise ValueError(runs)
                if period not in ([], [2], [6]):
                    raise ValueError(period)
                parts.append(f"{{{start}, {end}, {period[0] if period else 0}}}")
                prev = end
            return "{" + ", ".join(parts) + "}"
        lines.append(f'{{{{{x}, {z}}}, {{{X}, {Z}}}, "{row}", {spans(curb)}, {spans(median)}}},')
    (root / "src/london_transit.inc").write_text("\n".join(lines) + "\n")
    lines = ["// python3 tools/city_bus.py --markings", "static const Town::Ramp londonWalks[] = {"]
    for x, z, X, Z, offset in data["walks"]:
        lines.append(f"    {{{{{x}, {z}}}, {{{X}, {Z}}}, 1, {offset * 10}}},")
    lines += ["};", "static const TownCrossride londonCrossrides[] = {"]
    for x, z, angle, offset, style in data["crossrides"]:
        if style not in (0, 1, 2) or (offset and not 25 <= abs(offset) <= 120):
            raise ValueError((x, z, offset, style))
        lines.append(f"    {{{{{x}, {z}}}, {angle}, {offset * 10}, {style}}},")
    lines += ["};", "static const TownHatch londonHatch[] = {"]
    for x, z, X, Z, start, end, width in data["hatch"]:
        if not 0 <= start <= end or not -1 <= width <= 30 or (width <= 0 and end == start):
            raise ValueError((start, end, width))
        lines.append(f"    {{{{{x}, {z}}}, {{{X}, {Z}}}, {start}, {end}, {width}}},")
    lines.append("};")
    (root / "src/london_crossrides.inc").write_text("\n".join(lines) + "\n")



if __name__ == "__main__":
    import sys
    if sys.argv[1:] == ["--markings"]:
        sys.exit(markings())
    for s, l in lines(".", sys.argv[1]): print(s, len(l), l[0], l[-1][0])
