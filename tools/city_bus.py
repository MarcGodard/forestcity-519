"""Bus lines from a transit agency's open schedule (GTFS), for the bus shifts in missions.h. Used by city_bake.py.

  curl -L -o citydata/<name>/gtfs/<any>.zip <address>     London: https://www.londontransit.ca/gtfsfeed/google_transit.zip
"""
import csv, glob, io, re, zipfile
from collections import Counter, defaultdict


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


if __name__ == "__main__":
    import sys
    for s, l in lines(".", sys.argv[1]): print(s, len(l), l[0], l[-1][0])
