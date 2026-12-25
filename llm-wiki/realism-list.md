---
type: Reference
title: What Looks and Moves Least Like the Real London
description: Ranked list of differences between the game and photographs or published figures of London, Ontario, with cause in the code, remedy and guessed cost.
tags: [london, realism, photos, accuracy, physics]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-25T02:00:00-05:00"
sources:
  - id: commons
    resource: https://commons.wikimedia.org/
    title: Wikimedia Commons, photos of London, Ontario
  - id: kartaview
    resource: https://kartaview.org/
    title: KartaView street photos, 2017 and 2018
  - id: statcan
    resource: https://www150.statcan.gc.ca/n1/daily-quotidien/251017/dq251017c-eng.htm
    title: Statistics Canada, vehicle registrations 2024
  - id: fmvss
    resource: https://www.law.cornell.edu/cfr/text/49/571.121
    title: 49 CFR 571.121, stopping distances of trucks and buses
---

# What Looks and Moves Least Like the Real London

Compared on 2026-12-25 at commit 74400f0: some 35 photographs with place, direction,
date and hour beside the like view in the game, and drives by script on a level
road. Most disturbing first. Line numbers are those of that commit. Take an entry off
the list when it is done. The photographs are for looking only and not in the repository.

## Done

1 sun and lamps by the date, 2 light of a clear day, 3 cars (`src/car_shapes.inc`),
4 the city from the air, by day and night (`World::farPicture()`, `Renderer::farLamps()`), 6 Thames, 7 calendar of the trees,
8 asphalt near the eye, 10 leaves without a mirror, 11 haze, 12 clouds of each day,
13 cars at the kerb (`src/kerb.h`), 20 highways (`src/highway.h`, `kit_highway.inc`, `roadSigns()`),
14 fronts nobody described, 17 hydro poles and wires,
15 lawns, 16 farmland through the year, 18 night down town, 19 shadow under cars,
28 winter twigs, light under trees and between houses (`skyOver()` in `src/renderer.h`), snow banks (`Bank` in
`src/kit_shops.inc`), kerbs, slabs and wear of streets, collection day (`Kit::townCollection()`),
31 clean flat fronts of shopping streets (`src/kit_wear.inc`, brick and render in `src/renderer.h`),
33 houses close by (`src/kit_house_parts.inc`: windows and doors that sit in the wall, gutters and spouts, porches with things on
them, meters, coolers, bins, paths, drives of several kinds, lawns without a kerb beside a drive, garages, sheds and decks, what hangs
out in October and December). The numbers of the others stay.

## First ten

5. **Trees**: kinds of 17 and 21 m are built (`PR_TALL`, `leafy()` in `src/kit_trees.inc`), and woods have
   them at once. Those of the streets come with the next full bake (`kin()` in `tools/city_bake.py`:
   trunks of 52 and 75 cm).
9. **People** (branch `folk`, 2026-12-25): what is left is the seam where a sleeve meets the
   trunk, a jagged line at the top of the thigh, stiff aprons and scarf ends, skirts that open at
   the knee when running, few body shapes, hands with few poses.

## The rest, in order

21. Every signal has the same 44 s, people get 7 s for any width (`src/map.h:641`, `:656`).
22. Nobody hesitates at green (`src/traffic.h:1628`); some cars roll in 3 to 4 s after red.
25. On foot 4.0 m/s without SHIFT; people walk 1.1 to 1.4 (`src/player.h:701`). Owner decides.
26. Sound (branch `real-sound`, 2026-12-25): levels now come from published figures (`src/noise.h`), measured with the word `listen` and
   `tools/sound_check.py`, heard by nobody yet. Left: more cars drive at 23:00 than in life (about .4 of those at 14:00 where the clock in
   `src/traffic.h` says .22), so a street sinks by 3 to 7 dB and not by 10; a bus or truck at arm's length is pressed by the limiter.
29. Hard braking for nothing, 12 to 18 times in 70 s; see the branch `jams` first.
31. Beside the highways: reeds and high grass in the ditches, hedgerows at the fences. Everything is mown there.
    No snow fence was seen on any photograph of the 401, 402 or the parkway, so none is built.
30. Two of five stops on a wet road took 47 and 52 m in place of 34. Cause unknown.
32. Shopping streets, what is left: people behind the glass are flat and stand still, the houses mirrored in it are made
   up (`across()` in `src/renderer.h`), flat roofs seen from above have no seams, described fronts have no fire stairs
   unless their key says so, curtain walls mirror a coarse skyline. Small each.
35. Dundas after sunset is about twice as bright as its photograph.
36. A worn lane still ends in a faint rectangle at some junctions.
37. Paint of cars mirrors the sky and a coarse skyline, not the houses beside them.

34. Houses, what is left: chance decides colour and porch, not the house that stands there; dormers and gables come in few shapes, no
   gambrel, no bay over two storeys, no turret; roofs have no sag and no moss; hedges and fences are the four panels of `PR_FENCE`.

## Right as it is

Sedan from 50, 80, 100 km/h: 11.5, 26.8, 39.6 m dry; 14.4, 34.1, 50.8 m wet. 0 to 100 in
8.3 s, turning circle 9.4 m at its middle, leans 2.6 degrees at .8 g. The 23 m from 80
that were feared were not seen. Crowd walks 1.05 to 1.62 m/s. Overcast sky, rain, lanes and signs.

## Not looked at

A street of factories, a path in the woods; sounds only by numbers.
