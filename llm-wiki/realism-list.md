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
15 lawns, 16 farmland through the year, 18 night down town, 19 shadow under cars,
28 winter twigs. The numbers of the others stay.

## First ten

5. **Trees** are too low and too sparse from afar: tallest leafy kind 12.5 m
   (`src/kit_trees.inc:23`), real ones 15 to 20 m and closed over the street. Plan below.
9. **People** (mostly done on branch `folk`, 2026-12-25): what is left is hair as one
   shell with loose locks on it, front fringes alike on many women, collars and laps
   modelled in few corners, skin a little orange in a low sun.

## The rest, in order

13. No cars at the kerb of shopping streets (`src/traffic.h:324`). Small.
14. Fronts nobody described: same beige stone (`src/renderer.h:776`). The panes are done.
17. Hydro poles: wires break into dots from afar. Colour and transformers are done.
20. Highway: no tractor with trailer, cracks of a side street. Small.
21. Every signal has the same 44 s, people get 7 s for any width (`src/map.h:641`, `:656`).
22. Nobody hesitates at green (`src/traffic.h:1628`); some cars roll in 3 to 4 s after red.
25. On foot 4.0 m/s without SHIFT; people walk 1.1 to 1.4 (`src/player.h:701`). Owner decides.
26. Sound: highway quieter than a side street, night as loud as day (`src/audio.h:6199`).
29. Hard braking for nothing, 12 to 18 times in 70 s; see the branch `jams` first.
30. Two of five stops on a wet road took 47 and 52 m in place of 34. Cause unknown.

## Plan for taller trees (5)

1. Two leafy kinds more, 17 m and 21 m, crowns 7 to 9 m to a side, first fork at 5 to 6 m
   so that buses pass (`treeForm()`, `PROPS`). About a day with pictures; the shape code stays.
2. Bake: the City's tree list has the trunk in cm for most street trees (`kin()` in
   `tools/city_bake.py`), the lidar the height (`tools/city_heights.py` reads houses only so
   far). 45 cm and more becomes 17 m, 70 cm and more 21 m. One bake; the file grows by nothing,
   kind and size are bytes that exist. An older game must not read the new kinds as others:
   raise the version of the pack.
3. Walls and wires cut boughs already (`World::woodMesh()`); above 9 m there are fewer to cut.
4. From afar (`src/kit_town.inc:2043`): keep small trees to 1500 m as one crossed card each.
5. Cost: a crown twice as wide covers four times the points of the picture. Leaves are drawn
   by cover first, so colour is paid once; guess 1 to 1.5 ms in a street of old trees at
   5120 x 1440, .5 ms for the far cards. Shadows of leaves cost about as much again unless
   the far cascades take the cards. Measure step 1 in one street before the bake.

## Right as it is

Sedan from 50, 80, 100 km/h: 11.5, 26.8, 39.6 m dry; 14.4, 34.1, 50.8 m wet. 0 to 100 in
8.3 s, turning circle 9.4 m at its middle, leans 2.6 degrees at .8 g. The 23 m from 80
that were feared were not seen. Crowd walks 1.05 to 1.62 m/s. Overcast sky, rain, lanes and signs.

## Not looked at

Highway 401 itself, a street of factories, a path in the woods; sounds only by numbers.
