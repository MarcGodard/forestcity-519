#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["shapely>=2.1", "numpy"]
# ///
"""Check both the surveyed pack and the one with gates. Use --sites to list examples."""
import sys
from collections import Counter, defaultdict

import numpy as np
import shapely as sh

from city_fences import OPEN, DOUBLE, WICKET, Pack, contacts, crossings, leaves, length, read


def runs(rows, size):
    # Same 6 cm grid for counting joined lengths in both packs.
    _, node, degree = np.unique(np.rint(rows.reshape(-1, 2) * 16).astype(int), axis=0, return_inverse=True, return_counts=True)
    a, b = node.reshape(-1, 2).T
    par = np.arange(len(degree))
    while True:
        x, y = par[a], par[b]
        ok = x != y
        if not np.any(ok): break
        np.minimum.at(par, np.maximum(x[ok], y[ok]), np.minimum(x[ok], y[ok]))
        while not np.array_equal(par, par[par]): par = par[par]
    lengths = np.bincount(par[a], weights=size)
    lengths = lengths[lengths > 0]
    print(len(lengths), "rows shorter than 1.2/2.4/5/8m", [int((lengths < d).sum()) for d in (1.2, 2.4, 5, 8)], "unpaired tips", int((degree == 1).sum()))


def check(path, sites=False):
    c = Pack("london-on", path)
    rows, kinds, walls, _ = read(c)
    size = length(rows[:, 1] - rows[:, 0])
    single, double, opened = (kinds & k != 0 for k in (WICKET, DOUBLE, OPEN))
    n = np.maximum(1, np.floor(size / 2.4 + .5)).astype(int)
    print(path, len(rows), "lines", round(size.sum() / 1000), "km", n[~(single | double)].sum(), "ordinary panels")
    runs(rows, size)
    dist, _, _ = contacts(rows, walls, .15)
    loose = np.any(dist.reshape(-1, 2) > .15, axis=1)
    print("Tips clear by >15 cm", np.count_nonzero(dist > .15), "short lines with a loose tip <1.2/2.4/3m", [int(((size < d) & loose).sum()) for d in (1.2, 2.4, 3)])
    print("Gates single/double/open", single.sum(), double.sum(), opened.sum(), "out of range", np.count_nonzero((single & ((size < .9) | (size > 1.601))) | (double & ((size <= 1.6) | (size > 6)))))
    gate, swing = leaves(rows[opened])
    segments = np.concatenate((rows[~opened], swing))
    # Test the body of the panel separately from the posts against the wall.
    probe = sh.linestrings(segments * .92 + segments[:, ::-1] * .08)
    inside = np.unique(walls.query(probe, predicate="intersects")[0])
    isgate = np.r_[(single | double)[~opened], np.ones(len(swing), bool)]
    print("Lines through buildings", len(inside), "of which gates", np.count_nonzero(isgate[inside]))
    cuts = crossings(c, np.concatenate((rows, swing)))
    if len(swing):
        e, f = sh.STRtree(probe).query(probe[-len(swing):], predicate="intersects")
        print("Swung leaves touching paving", sum(i >= len(rows) for i in cuts), "other panels", np.count_nonzero(e + len(probe) - len(swing) != f))
    blocked, span = Counter(), Counter()
    samples = defaultdict(list)
    for i, cut in cuts.items():
        if i >= len(rows): continue
        if opened[i]:
            span[min(k for _, _, k in cut)] += 1
            continue
        for s in (np.arange(n[i]) + .5) * size[i] / n[i]:
            for a, b, k in cut:
                if a <= s <= b:
                    if sites and blocked[k] < 4: print("Blocked", k, rows[i].tolist(), kinds[i], a, b, s)
                    blocked[k] += 1
                    break
    print("Panel centres on road, walk, drive", [blocked[k] for k in range(3)], "open gates there", [span[k] for k in range(3)], flush=True)
    if not sites: return
    for i in np.flatnonzero(single | double | ((size > 5) & (kinds > 4))):
        a, b = rows[i]
        mid = (a + b) * .5
        if length(mid) > 5000: continue
        label = str(kinds[i])
        if opened[i] and i in cuts:
            label = "path" if any(k == 1 for _, _, k in cuts[i]) else "drive"
        samples[label].append((length(mid), *a, *b, kinds[i]))
    for k, group in sorted(samples.items()):
        for q in sorted(group)[::max(1, len(group)//4)][:4]:
            print("site", k, " ".join("%.2f" % v for v in q[1:5]), q[5])


if __name__ == "__main__":
    for path in sys.argv[1:]:
        if path != "--sites": check(path, "--sites" in sys.argv)
