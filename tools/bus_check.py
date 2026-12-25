#!/usr/bin/env python3
"""Compares cities/<name>.bus, as the game reads it, with the agency's schedule it was made from: every trip of every day (number, words, stops in order, times), and the streets of every
way against the agency's own line, both ways round.   python3 tools/bus_check.py london-on > table.txt"""
import math, struct, sys, zlib, glob
from collections import Counter, defaultdict
from city_signs import ROOT, Pack
from city_transit import read, sign, mend


def load(path):
    with open(path, "rb") as f: b = f.read()
    h = zlib.decompress(b[12:]); p = 0
    def g(f):
        nonlocal p
        r = struct.unpack_from("<" + f, h, p); p += struct.calcsize("<" + f); return r
    def w():
        nonlocal p
        n = g("B")[0]; p += n; return h[p - n:p].decode()
    def items():
        a, b, n = g("ffH"); o = []
        for _ in range(n): q = g("H")[0]; o.append(-1 - g("H")[0] if q == 65535 else q)
        return a, b, o
    _, first = g("II"); days = g(f"{g('H')[0]}H"); stops = []
    for _ in range(g("H")[0]): a = g("Hffffb"); stops.append((*a, w()))
    for _ in range(g("B")[0]): w(); g("I")
    ways = []
    for _ in range(g("H")[0]): g("B"); no, to = w(), w(); it = items(); ways.append((no, to, it, [g("HfB") for _ in range(g("H")[0])]))
    prof = [g(f"{n}H") for n in (g("H")[0] for _ in range(g("H")[0]))]; yards = []
    for _ in range(g("H")[0]): a, b, n = g("ffH"); yards.append((a, b, [g("ff") for _ in range(n)]))
    [items() for _ in range(g("H")[0])]; n = g("I")[0]; trips = list(zip(*(g(f"{n}{c}") for c in "HIHH")))
    return first, days, stops, ways, prof, yards, trips


def path(c, yards, it):
    """The way as points every few metres."""
    a, b, l = it; o = []
    for i, q in enumerate(l):
        if q < 0: o += yards[-1 - q][2]; continue
        p = c.roads[q >> 1]["p"]; p = p[::-1] if q & 1 else p
        L = sum(math.dist(x, y) for x, y in zip(p, p[1:])); s0 = a if i == 0 else yards[-1 - l[i - 1]][1] if l[i - 1] < 0 else 0; s1 = (b if b >= 0 else L) if i == len(l) - 1 else yards[-1 - l[i + 1]][0] if l[i + 1] < 0 else L; at = 0
        for x, y in zip(p, p[1:]):
            d = math.dist(x, y)
            for k in range(int(d // 4) + 1):
                if s0 - .1 <= at + k * 4 <= s1 + .1: t = k * 4 / max(d, 1e-6); o.append((x[0] + (y[0] - x[0]) * t, x[1] + (y[1] - x[1]) * t))
            at += d
    return o


def fine(p):
    o = []
    for a, b in zip(p, p[1:]):
        n = int(math.dist(a, b) // 5) + 1; o += [(a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n) for k in range(n)]
    return o + p[-1:]


def apart(p, q):
    """How far each point of p lies from the nearest of q."""
    cell = defaultdict(list)
    for x, z in q: cell[int(x // 40), int(z // 40)].append((x, z))
    return [min((math.dist((x, z), k) for a in (-1, 0, 1) for b in (-1, 0, 1) for k in cell.get((int(x // 40) + a, int(z // 40) + b), ())), default=99) for x, z in p]


def main(name):
    c = Pack(name); f = read(sorted(glob.glob(f"{ROOT}/citydata/{name}/gtfs/*.zip"))[-1]); first, days, stops, ways, prof, yards, trips = load(f"{ROOT}/cities/{name}.bus")
    # what the game has on each day
    game = defaultdict(Counter); bad = Counter(); byday = Counter()
    for w, t0, pr, mask in trips:
        no, to, _, st = ways[w]; t = t0; l = [(stops[st[0][0]][0], stops[st[0][0]][6], t0)]
        for k in range(1, len(st)): t += prof[pr][2 * k - 2]; l.append((stops[st[k][0]][0], stops[st[k][0]][6], t)); t += prof[pr][2 * k - 1]
        game[mask][no, to, tuple(l)] += 1
    real = defaultdict(Counter); shape = defaultdict(set)
    for t, q in f["trips"].items():
        l = sorted(f["seq"][t]); s = f["stop"]; no, to = sign(f["short"][q["route_id"]][0], q["trip_headsign"], s[l[-1][1]][0]); real[q["service_id"]][no, to, tuple((s[x[1]][1], s[x[1]][0], x[2] if k else x[3]) for k, x in enumerate(l))] += 1
        shape[no, to].add(q["shape_id"])
    wrong = Counter(); n = Counter()
    for i, d in enumerate(sorted(f["days"])):
        a, b = Counter(), Counter()
        for m, q in game.items():
            if m & days[i]: a.update(q)
        for s in f["days"][d]: b.update(real[s])
        for k, v in b.items(): n[k[0], k[1]] += v
        for k, v in ((b - a) + (a - b)).items(): wrong[k[0], k[1]] += v
        byday[d.strftime("%a"), sum(b.values()), sum(a.values())] += 1
    print(f"Trips of {len(days)} days, {sum(n.values())} in all: number, words, stops in order and every time compared; different: {sum(wrong.values())}\n")
    print("day, trips in the schedule, trips in the game, how many such days"); [print("  ", *k, v) for k, v in sorted(byday.items(), key=str)]
    print(f"\n{'':5}{'sign':54}{'trips':>7}{'wrong':>7}{'line in 15 m':>14}{'way in 15 m':>13}{'mean m':>8}{'worst m':>9}")
    tot = [0, 0, 0, 0]
    by = defaultdict(list)
    for w in ways: by[w[0], w[1]].append(w)
    for k in sorted(by, key=lambda k: (int("".join(q for q in k[0] if q.isdigit())), k)):
        a = []; b = []
        lines = [fine([c.xy(x, z) for _, x, z in sorted(f["shape"][s])]) for s in shape[k]]; pts = [q for l in lines for q in l]; mine = [fine(path(c, yards, w[2])) for w in by[k]]; allm = [q for l in mine for q in l]
        for l in lines: a += min((apart(l, m) for m in mine), key=sum)
        for m in mine: b += min((apart(m, l) for l in lines), key=sum)
        tot[0] += sum(q < 15 for q in a); tot[1] += len(a); tot[2] += sum(q < 15 for q in b); tot[3] += len(b)
        print(f"{k[0]:5}{k[1][:53]:54}{n[k]:7}{wrong[k]:7}{100 * sum(q < 15 for q in a) / len(a):13.1f}%{100 * sum(q < 15 for q in b) / len(b):12.1f}%{sum(a) / len(a):8.1f}{max(a):9.0f}")
    print(f"\nall: {100 * tot[0] / tot[1]:.2f}% of the agency's lines within 15 m of the way in the game, {100 * tot[2] / tot[3]:.2f}% of the ways within 15 m of the agency's lines")


if __name__ == "__main__": main(sys.argv[1])
