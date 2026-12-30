#!/usr/bin/env python3
"""Audit a London pack against the recorded aerial readings and the Linux take.

python3 tools/city_line_check.py cities/london-on.city build/check [lines.txt [before/faults.csv]]
Use streets=6 for lines.txt and flow=2 for measured approach queues in adjacent p*.log.
Counts are review flags. A change of direction, a split and a real island can all interrupt paint.
"""
import csv
import json
import math
import sys
from collections import Counter, defaultdict
from pathlib import Path

import city_aerial as aerial


def write(path, fields, rows):
    with path.open("w", newline="") as f:
        w = csv.writer(f)
        w.writerow(fields.split())
        w.writerows(rows)


def streets(p):
    names = {r["name"] for r in p.road if r["rank"] <= 2 and r["name"]}
    names.update(("WHITE OAK ROAD", "KING STREET", "QUEENS AVENUE", "RIDOUT STREET NORTH",
                  "RIDOUT STREET SOUTH", "DUNDAS STREET", "WELLINGTON STREET", "WESTERN ROAD",
                  "YORK STREET", "HORTON STREET EAST", "HORTON STREET WEST", "RIVERSIDE DRIVE"))
    for i, r in enumerate(p.road):
        if (r["name"] in names or r["rank"] <= 2 or
                any(p.node[r[k]]["signal"] & 1 for k in ("n0", "n1")) or
                any(-650 < x < 1700 and -1000 < z < 850 for x, z in r["p"])):
            yield i


def points(p, data):
    for q in data:
        a = math.radians(q["to"])
        u, v = math.sin(a), -math.cos(a)
        found = []
        for i, r in enumerate(p.road):
            if not r["name"].startswith(q["road"]) or r["rank"] > 4:
                continue
            for x, y in zip(r["p"], r["p"][1:]):
                j, k = [(s - q["x"]) * u + (t - q["z"]) * v for s, t in (x, y)]
                if (j < 0) == (k < 0):
                    continue
                f = j / (j - k)
                if math.dist((x[0] + f * (y[0] - x[0]), x[1] + f * (y[1] - x[1])), (q["x"], q["z"])) < 24:
                    found.append((i, int(k < j)))
                    break
        yield q, found


def angle(a, b):
    return abs((a - b + 180) % 360 - 180)


def trace(files):
    dirs, links, stops, queues = {}, {}, {}, {}
    rows, arrows, cuts, wheels = (defaultdict(list) for _ in range(4))
    medians = defaultdict(list)
    hops, tyres = defaultdict(list), defaultdict(list)
    inner, left_only = set(), set()
    driven = Counter()
    for line in files.open():
        kind, road, *a = line.split()
        i = int(road)
        if kind == "D":
            d, n, left, right, bay, row, nxt, shift, bar, bare, on, walk, mid = a
            dirs[i, int(d)] = dict(n=int(n), left=int(left), right=int(right), bay=int(bay), row=row,
                                   nxt=int(nxt), shift=int(shift), bar=float(bar), bare=float(bare), on=int(on),
                                   walk=int(walk), mid=float(mid))
        elif kind == "K":
            rows[i, int(a[0])].append(list(map(float, a[1:])))
        elif kind == "U":
            d, lane, lid, length, red, early, turns = a
            links[i, int(d), int(lane)] = int(lid), float(length), int(red), float(early), turns
        elif kind == "A":
            d, lane, mark, s, x, z, drawn = a
            arrows[i, int(d), int(lane)].append((mark, float(s), float(x), float(z), int(drawn)))
        elif kind == "B":
            stops[i, int(a[0])] = tuple(map(float, a[1:]))
        elif kind == "S":
            cuts[i].append((a[0], *map(float, a[1:])))
        elif kind == "M":
            medians[i].append(tuple(map(float, a)))
        elif kind == "I":
            if int(a[0]):
                inner.add(i)
            if int(a[1]):
                left_only.add(i)
        elif kind == "J":
            hops[i].append((int(a[0]), int(a[1]), int(a[2]), float(a[3])))
        elif kind == "F":
            tyres[i].append(tuple(map(float, a)))
        elif kind == "W":
            wheels[i].append(tuple(map(float, a)))
    for path in files.parent.glob("p*.log"):
        for l in path.open():
            if l.startswith("waiting: "):
                _, lane, span = l.split()
                queues[int(lane)] = max(queues.get(int(lane), 0), float(span))
            if l.startswith("crossed: "):
                _, gen, bus, link, lane, turn, x, z, kind = l.split()
                driven[int(lane), int(link), int(turn), int(bus) >= 0, int(kind)] += 1
    return dirs, links, rows, stops, arrows, cuts, wheels, queues, medians, hops, inner, left_only, tyres, driven


def check(pack, folder, take=None, before=None):
    folder.mkdir(exist_ok=True, parents=True)
    p = aerial.Pack(pack)
    def survey(name):
        return json.loads((Path(aerial.ROOT) / "tools/cities" / (pack.stem + "." + name + ".json")).read_text())
    select = set(streets(p))
    faults = {}
    totals = defaultdict(Counter)
    counts = Counter()
    def name(i):
        return p.road[i]["name"] or "(unnamed)"
    def issue(i, d, why, pos, detail, key=""):
        if i not in select:
            return
        uid = f"{i}/{d}/{why}/{key}"
        faults[uid] = [uid, name(i), i, d, round(pos[0], 1), round(pos[1], 1), why, detail]
    def size(i, d):
        return dirs[i, d]["n"] if (i, d) in dirs else p.road[i]["fb"[d]]
    def middle(i):
        return dirs[i, 0]["mid"] if (i, 0) in dirs else p.road[i]["mid"]
    (dirs, links, rows, bars, arrows, cuts, wheels, queues, medians,
     hops, inner, left_only, tyres, driven) = trace(take) if take else [{} for _ in range(14)]
    origin = {v[0]: key for key, v in links.items()}
    incoming = defaultdict(list)
    dest = {}
    for lid, steps in hops.items():
        for link, to, turn, span in steps:
            dest[link] = to
            if turn == 0 and lid in origin and to in origin:
                incoming[to].append((lid, span))
    def movement(lane, link):
        # Link numbers change when any preceding street gains a lane.
        end = origin.get(dest.get(link))
        return f"{lane:g}/" + ("/".join(map(str, end)) if end else ("bus" if link >= 0 else "road"))
    def exits(lid, depth=0):
        # Cross both halves of a divided road before judging the arrow.
        out = set()
        for _, to, turn, length in hops.get(lid, ()):
            if not turn and depth < 4 and (to in inner or to in left_only and lid in left_only):
                out.update(exits(to, depth + 1))
            else:
                out.add({-1:"L", 0:"T", 1:"R", 2:"U"}[turn])
        return "".join(sorted(out)) or "-"
    write(folder/"traffic.csv", "street road direction lane id link turn bus surface samples",
          ([name(origin[lid][0]), *origin[lid], lid, link, turn, int(bus), surface, count]
           for (lid,link,turn,bus,surface), count in driven.items() if lid in origin))
    pieces = []
    by_node = defaultdict(list)
    for i in sorted(select):
        r = p.road[i]
        L = aerial.length(r["p"])
        t = totals[name(i)]
        t["m"] += L
        t["roads"] += 1
        for d in (0, 1):
            n = size(i, d)
            if not n:
                continue
            t["directed"] += L
            nd = r["n0" if d else "n1"]
            sig = int(bool(p.node[nd]["signal"] & 1))
            t["signals"] += sig
            by_node[nd].append((i, d))
            left, right, bay = r["turn"][d] & 3, r["turn"][d] >> 2 & 3, r["turn"][d] >> 4
            if (i, d) in dirs:
                t["sampled"] += L
                left, right, bay = (dirs[i, d][k] for k in ("left", "right", "bay"))
            pieces.append([name(i), i, d, round(L, 2), *map(round, r["p"][d-1]), n, left, right, bay, round(middle(i), 2), sig])
    write(folder/"blocks.csv", "street road direction metres end_x end_z lanes left right centre_bay middle_m signal", pieces)

    mids = []
    for j, (q, found) in enumerate(points(p, survey("roads")["points"])):
        n = [sum(size(i, d ^ k) for i, d in found) for k in (0, 1)]
        mid = [middle(i) for i, _ in found]
        pos = q["x"], q["z"]
        raised = len(mid) > 1 or min(mid, default=0) < 0
        shared = any(v > 2.5 for v in mid)
        m = q["mid"]
        issues = []
        for k, s in enumerate((q["on"], q["back"])):
            lo, hi = (int(t.replace("L", "")) for t in (s.split("-")[0], s.split("-")[-1]))
            got = n[k] + int(shared and "L" in s and (lo == hi or n[k] < hi))
            if not lo <= got <= hi:
                issues.append(f"lanes {k} expected {s} saw {got}")
        if m == "t" and not shared:
            issues.append("missing two way turn lane")
        if len(found) == 1 and take:
            nearby = [w for _, x, z, a, b, edge, w, kind, *_ in medians[found[0][0]] if math.dist(pos, (x,z)) < 6]
            raised = max(nearby, default=0) > .5
        if m == "0" and raised or m.startswith("m") and not raised:
            issues.append("median type")
        if shared and m != "t" and "L" not in q["on"] + q["back"]:
            issues.append("extra centre lane")
        if found:
            i, d = found[0]
            totals[name(i)]["readings"] += 1
            if issues:
                issue(i, d, "midblock reading", pos, ", ".join(issues), j)
        mids.append([q["road"], *pos, q["on"], q["back"], m, *n, "/".join(str(round(v, 1)) for v in mid),
                     " ".join(str(i) for i, _ in found), ", ".join(issues) if found else "unmatched"])
    write(folder/"mid.csv", "street x z on back middle fwd reverse pack_mid roads review", mids)

    places = aerial.places(p)
    crossings = survey("crossings")
    seen = set()
    arms = []
    for j, q in enumerate(crossings["places"]):
        pos = q["x"], q["z"]
        place = min(places, key=lambda a: math.dist((a["x"], a["z"]), pos))
        if math.dist((place["x"], place["z"]), pos) > 42:
            continue
        seen.update(place["nodes"])
        candidates = aerial.arms(p, place)
        for a in q["arms"]:
            raw = a["in"]
            w = raw.replace("s", "").replace("b", "")
            expected = int(w) if w.isdigit() else len(w)
            score = lambda c: angle(c["g"], a["to"]) + (10 if c["name"] != a["road"] else 0)
            opts = [c for c in candidates if c["into"] and score(c) < 50]
            if not opts:
                arms.append([a["road"], *pos, a["to"], raw, "", "", "", "", "unmatched"])
                continue
            arm = min(opts, key=score)
            ids = [(i, int(p.road[i]["n0"] in place["nodes"])) for i in arm["roads"]]
            i, d = next((v for v in ids if size(*v)), ids[0])
            info = dirs.get((i, d), {})
            got = sum(size(*v) for v in ids) + int(middle(i) > 2.5 and info.get("bay", p.road[i]["turn"][d] >> 4))
            raised = len(ids) > 1 or middle(i) < 0
            notes = []
            if got != expected:
                notes.append("count")
            if take and len(ids) == 1 and p.road[i]["b"]:
                raised = any(w > .5 and 8 < math.dist(pos, (x,z)) < 45
                             for _, x, z, a0, a1, edge, w, kind, *_ in medians[i])
            if a.get("out") and arm["out"] and sum(size(t, 1-e) for t, e in ids) != a["out"]:
                notes.append("outgoing count")
            if (a.get("median") == "line" and raised) or (a.get("median") == "raised" and not raised and p.road[i]["b"]):
                notes.append("median")
            if info and info["walk"] >= 0 and a.get("cross") in ("ladder", "lines"):
                if (a["cross"] == "lines") != bool(info["walk"] & 4):
                    notes.append("crosswalk")
            if i in select:
                totals[name(i)]["arms"] += 1
            if notes:
                issue(i, d, "junction reading", pos, f"{raw} saw {got} " + " ".join(notes), j)
            arms.append([a["road"], *pos, a["to"], raw, got, a.get("median", ""), a.get("cross", ""), i, " ".join(notes)])
    write(folder/"arms.csv", "street x z bearing reading lanes median cross road review", arms)
    write(folder/"signals.csv", "node x z names place_reading",
          ([k, round(p.node[k]["x"]), round(p.node[k]["z"]), " / ".join(sorted({name(i) for i, d in v})), int(k in seen)]
           for k, v in by_node.items() if p.node[k]["signal"] & 1))

    if take:
        reference = []
        ends = defaultdict(list)
        marks = defaultdict(list)
        def bucket(x, z):
            return int(x//50), int(z//50)
        for (i, d), line in rows.items():
            if not line:
                continue
            a = line[d-1]
            b = next((v for v in (line if d else reversed(line)) if abs(v[0]-a[0]) > 12), line[-d])
            bearing = math.degrees(math.atan2(a[1]-b[1], b[2]-a[2]))
            ends[bucket(a[1], a[2])].append((i,d,a[1],a[2],bearing))
        for (i,d,k), group in arrows.items():
            for mark, station, x, z, fits in group:
                if fits and mark == "L":
                    marks[bucket(x,z)].append((i,d,x,z))
        for x,z,heading,row in survey("arrows")["arrows"]:
            u,v = bucket(x,z)
            cells = [(u+dx,v+dz) for dx in (-1,0,1) for dz in (-1,0,1)]
            if row.startswith("-"):
                found = [(math.hypot(x-X,z-Z), i,d) for c in cells for i,d,X,Z in marks[c] if math.hypot(x-X,z-Z) < 12]
                reference.append([x,z,heading,row,*((min(found)[1:]) if found else ("","")), "left nearby" if found else "check"])
                continue
            found = [(math.hypot(x-X,z-Z) + .2*angle(heading,h) + 20*(dirs[i,d]["row"] != row), i,d)
                     for c in cells for i,d,X,Z,h in ends[c] if angle(heading,h) < 34 and math.hypot(x-X,z-Z) < 32]
            if not found:
                reference.append([x,z,heading,row,"","","unmatched"])
                continue
            _,i,d = min(found)
            h = dirs[i,d]
            shown = "".join(next((m for m,s,X,Z,t in arrows[i,d,k] if t), "B" if links.get((i,d,k),(0,0,0))[2] else ".")
                            for k in range(-h["bay"],h["n"]))
            reference.append([x,z,heading,row,i,d,shown])
            if shown != row:
                issue(i, d, "arrow row reading", (x,z), f"{row} saw {shown}")
        write(folder/"arrows.csv", "x z bearing reading road direction observed", reference)
    bays = {}
    through = []
    for (i, d), h in dirs.items():
        if i not in select or not h["n"]:
            continue
        r = p.road[i]
        end = r["p"][d-1]
        n = h["n"]
        nod = r["n0" if d else "n1"]
        sig = p.node[nod]["signal"] & 1
        line = rows[i, d]
        if not line:
            continue
        L = line[-1][0]
        nxt = divmod(h["nxt"], 2)
        if rows.get(nxt) and not sig and h["on"]:
            u, v = line[d-1], rows[nxt][-nxt[1]]
            for k in range(n):
                j = k + h["shift"]
                if j < 0 or j >= dirs[nxt]["n"]:
                    continue
                for part, a, b in (("divider", 5+k, 5+j), ("path", 6+n+k, 6+dirs[nxt]["n"]+j)):
                    if part == "divider" and (not j or not k) and (k != j or d or not r["b"]):
                        continue
                    pt = lambda t, m: (t[1] + t[3]*t[m], t[2] + t[4]*t[m])
                    step = math.dist(pt(u, a), pt(v, b))
                    if step > .4:
                        issue(i, d, part + " step", end, f"{step:.2f} m to {nxt} lane {j}", k)
        if sig and (i, d) not in bars and L > 25:
            issue(i, d, "check stop bar", end, f"{L:.1f} m approach")
        for k in range(-h["bay"], n):
            key = i, d, k
            if key not in links:
                if any(t for _,_,_,_,t in arrows[key]):
                    issue(i, d, "arrow without lane", end, f"lane {k}", k)
                continue
            lid, length, red, early, turns = links[key]
            if hops and lid in inner:
                continue
            if hops:
                far = exits(lid)
                if set(turns) != set(far):
                    through.append([name(i), i, d, k, lid, turns, far])
                turns = far
            drawn = set()
            for mark, s, x, z, fits in arrows[key]:
                if fits:
                    drawn.add(mark)
                else:
                    issue(i, d, "clipped arrow", (x,z), mark, k)
            if not red and drawn and not drawn.issubset(turns):
                issue(i, d, "arrow without turn", end, f"lane {k} shows {sorted(drawn)} links {turns}", k)
            elif not red and drawn.intersection("LR") and "T" in turns:
                issue(i, d, "turn arrow allows through", end, f"lane {k} links {turns}", k)
            if not red and turns == "-" and sig:
                issue(i, d, "no exit", end, f"lane {k}", k)
            if not (k < h["left"] or k >= n-h["right"] or drawn.intersection("LR")) or red:
                continue
            samples = []
            for t in (line if d else reversed(line)):
                s = (t[0] if d else L-t[0]) - h["bar"]
                if k < 0:
                    other = rows[i, 1-d][len(samples) if d else -1-len(samples)]
                    width = t[6+2*n] if len(t) > 6+2*n else abs(t[5] - other[5])
                else:
                    width = abs(t[6+k]-t[5+k])
                samples.append((s, width))
            def reach(limit):
                for (s, a), (e, b) in zip(samples, samples[1:]):
                    if e <= 0 or b >= limit:
                        continue
                    return max(0, s + (e-s) * (a-limit)/(a-b)) if a >= limit else max(0, s)
                return max(0, samples[-1][0])
            full = min(reach(2.6), max(0, length-early))
            taper = max(0, reach(.5)-reach(2.6))
            q = queues.get(lid, 0)
            bays[lid] = [name(i), i, d, k, turns, full, taper, q, lid]
    for lid, row in bays.items():
        street, i, d, k, turns, full, taper, q, _ = row
        end = p.road[i]["p"][d-1]
        sig = p.node[p.road[i]["n0" if d else "n1"]]["signal"] & 1
        # Follow a dedicated bay back across short splits until its taper.
        seen = {lid}
        at = lid
        while len(seen) <= 8:
            prev = [(u, span) for u, span in incoming[at] if u in bays and u not in seen
                    and bays[u][0] == street and bays[u][4] in (turns, "T") and span < 18]
            if len(prev) != 1 or turns not in ("L", "R"):
                break
            # A stop bar can lie at the beginning of a short last
            # piece. The dedicated lane already exists behind it.
            _, length, _, early, _ = links[origin[at]]
            if early > 1 and length - early > 1:
                break
            u, span = prev[0]
            if len(hops[u]) != 1 or bays[u][5] <= 0 or at in inner:
                break
            if (bays[u][3] < 0) != (k < 0) or dirs[origin[u][:2]]["bar"] or taper > 1:
                break
            full += max(0, span - max(0, early - length) + bays[u][5])
            taper = bays[u][6]
            seen.add(u)
            at = u
        if sig and full < 14:
            issue(i, d, "short bay", end, f"lane {k} {full:.1f} m", k)
        if q > full+1:
            issue(i, d, "queue past bay", end, f"lane {k} {q:.1f} m vs {full:.1f} m", k)
        row.extend([round(full,1), round(taper,1), len(seen)])
    write(folder/"connections.csv", "street road direction lane lane_id first beyond", through)
    write(folder/"bays.csv", "street road direction lane turns usable_m taper_m max_standing_m lane_id run_m run_taper_m pieces",
          ([*r[:5], round(r[5],1), round(r[6],1), *r[7:]] for r in bays.values()))
    islands = []
    for i, samples in medians.items():
        for s,x,z,a,b,edge,w,kind,*span in samples:
            if w < .5:
                continue
            if edge < a-.45 or edge+w > b+.45:
                issue(i,-1,"median beyond line",(x,z),f"kerb {edge:.1f} to {edge+w:.1f} vs {a:.1f} to {b:.1f}")
            lo, hi, refuge = span or (a, b, 0)
            overlap = max(0, min(hi,edge+w)-max(lo,edge))
            if i in select:
                islands.append([name(i), i, s, x, z, kind, edge, w, a, b, lo, hi, int(refuge), round(overlap,2)])
            if middle(i) > 2.5 and overlap > 1:
                issue(i,-1,"island in centre lane",(x,z),f"overlap {overlap:.1f} m, refuge {int(refuge)}")
    write(folder/"islands.csv", "street road s x z surface edge width inner1 inner0 bay_low bay_high refuge overlap", islands)
    # Compare visible strip centre lines, excluding intentional joins.
    spatial = defaultdict(list)
    for i, sections in cuts.items():
        if i not in select or p.road[i]["flags"] & 3:
            continue
        for ink, x, z, X, Z, missing, surface, *rest in sections:
            u, v = X-x, Z-z
            if missing > .05 or u*u+v*v < .04:
                continue
            buckets = [(a,b) for a in range(int(min(x,X)//12), int(max(x,X)//12)+1)
                       for b in range(int(min(z,Z)//12), int(max(z,Z)//12)+1)]
            for cell in buckets:
                for j, colour, a, b, c, e in spatial[cell]:
                    cross = u*e-v*c
                    if abs(cross) < .02:
                        continue
                    s = ((a-x)*e-(b-z)*c)/cross
                    t = ((a-x)*v-(b-z)*u)/cross
                    if .03 < s < .97 and .03 < t < .97:
                        issue(i, -1, "crossing stripes", (x+s*u,z+s*v), f"{ink} across {colour} of {j}", j)
                spatial[cell].append((i, ink, x, z, u, v))
    for i, sections in cuts.items():
        for ink, x, z, X, Z, missing, surface, *rest in sections:
            if missing > .6:
                why = "paint clipped by island" if surface in (1,2,8,12) else "paint clipped"
                edge = f", edge {rest[0]:g}" if rest and rest[0] != surface else ""
                issue(i, -1, why, (x,z), f"{ink} {missing:.1f} m surface {surface:g}{edge}", ink)
    for i, obs in tyres.items():
        for d, lane, link, x, z, metres, surface in obs:
            if any((d, lane, link) == a[:3] for a in wheels[i]):
                continue
            if surface in (1, 2, 12):
                issue(i, int(d), "wheel over kerb", (x,z),
                      f"lane {lane:g} link {link:g} surface {surface:g}", movement(lane, link))
    for i, obs in wheels.items():
        for d, lane, link, x, z, metres, surface in obs:
            if metres >= 1.5:
                issue(i, int(d), "turn off asphalt" if link >= 0 else "path off asphalt", (x,z),
                      f"lane {lane:g} {metres:.1f} m surface {surface:g}", movement(lane, link))
    write(folder/"faults.csv", "key street road direction x z reason detail", sorted(faults.values()))
    old = list(csv.DictReader(before.open())) if before else []
    for row in old:
        t = totals[row["street"]]
        t["before"] += 1
        t["cleared"] += row["key"] not in faults
    old_keys = {q["key"] for q in old}
    for uid, street, i, _, x, z, why, _ in faults.values():
        counts[why] += 1
        totals[street]["flags"] += 1
        totals[street]["new"] += int(bool(old) and uid not in old_keys)
        totals[street][why] += 1
    fields = "roads m directed sampled signals arms readings before cleared new flags"
    write(folder/"streets.csv", "street " + fields + " reasons", ([street, *(round(t[k]) for k in fields.split()),
          ", ".join(f"{k} {t[k]}" for k in sorted(counts) if t[k])] for street,t in sorted(totals.items())))
    print(len(totals), "names", len(select), "roads", round(sum(t["m"] for t in totals.values())), "m",
          len(mids), "midblock readings", len(arms), "arms", len(bays), "turn lanes")
    print(counts)


if __name__ == "__main__":
    check(*map(Path, sys.argv[1:]))
