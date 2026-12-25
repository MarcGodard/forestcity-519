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

## First ten

1. **Sun**: `Env::orb()` (`src/renderer.h:1961`) is Manhattan's, turned for its street
   grid. In London it stands up to 57 degrees off in the afternoon, sets some 40 minutes
   too early in summer, and `night()` (`:1952`) lights the lamps with the real sun
   14 degrees up. Remedy: 42.98 north, no turn, noon at 13.45 (12.45 in winter), night by
   height of the sun. Tried, agrees with a photo that has the sun in it. No cost.
2. **Light of a clear day**: no deep shade and a brown veil. Darkest 5% of a picture .07
   in photos, .22 in the game. `ambient()` (`:525`) times 1.42, 1.33, 1.20; grade (`:1259`)
   lifts black and warms; meter (`:1224`). Tried neutral and weaker: .10. No cost.
   Overcast and rain are already close.
3. **Cars** are of 1995 and there is no pickup; real mix 42% multi purpose, 35% cars, 23%
   pickups and vans. `anyCar()` (`src/traffic.h:309`), shells (`src/vehicles.h:1796`).
   First: hardly any muscle cars, dark glass and seats, lamps and wheels of today; then
   a pickup, then new shells.
4. **From the air** the city ends after 1.5 km in green fields (`FAR_R`,
   `src/world_stream.h:478`), and no lamp is lit at night. Remedy: a very coarse level of
   the whole city, lamps as points. Middle cost.
5. **Trees** are too low and too sparse from afar: tallest leafy kind 12.5 m
   (`src/kit_trees.inc:23`), real ones 15 to 20 m and closed over the street; small ones
   are left out far away (`src/kit_town.inc:2043`). Needs kinds of 17 and 21 m and a bake
   (`tools/city_bake.py:995`). Middle cost.
6. **Thames**: navy sea waves; real: flat, olive, mirrors its banks, gravel edge.
   `src/renderer.h:912`, `:400`, `:357`, colour `src/kit_town.inc:11`. Small cost.
7. **Calendar of the trees**: full red on 3 October (real: green), leaves and blossom from
   16 March (real: bare until late April). `seasonOf()` (`src/renderer.h:1939`) knows
   nothing between four states. Remedy: day of the year in the leaf shader, duller colours.
8. **Asphalt**: brown clouds without stone, thick smooth cracks; fine contrast a third to
   two thirds of a photo's. `src/renderer.h:835`. Needs fine detail near the eye. Small.
9. **People**: clothes without collar, buttons, zip or print; folded arms go through the
   body; red skin; pink and purple winter jackets where London wears black, navy and grey.
   `src/characters.h:1096`, `:2213`, `src/renderer.h:1059`. None to small.
10. **Leaves mirror the sky** and turn blue in the shade: id 12 passes `rough<.86`
    (`src/renderer.h:1047`). Tried `shine` 0: gone. Saves a little.

## The rest, in order

11. Haze hides downtown at 2.7 km and the low sky is cream or lilac, not blue
    (`src/renderer.h:2910`, `:2861`). None.
12. Clouds are flat scraps, always the same (`src/renderer.h:1108`). Small.
13. No cars at the kerb of shopping streets (`src/traffic.h:324`). Small.
14. Fronts nobody described: same beige stone, royal blue panes (`src/renderer.h:776`).
15. Lawns and verges without blades (`src/renderer.h:922`). Small to middle.
16. Farmland is lawn: no ploughed field, corn, wide gravel, hedgerow. Small.
17. Hydro poles: clean beige, no transformers, wires break into dots. None.
18. Night down town: all amber, violet sky; real lamps mostly white, brighter shops. None.
19. Wide black cloud under every car (`src/renderer.h:1135`). None.
20. Highway: no tractor with trailer, cracks of a side street. Small.
21. Every signal has the same 44 s, people get 7 s for any width (`src/map.h:641`, `:656`).
22. Nobody hesitates at green (`src/traffic.h:1628`); some cars roll in 3 to 4 s after red.
23. His bus: 0 to 50 in 5.5 s, brakes with .74 g (`src/vehicles.h:161`).
24. Truck stops from 100 in 47 m; real ones 60 to 94 m (`src/vehicles.h:140`).
25. On foot 4.0 m/s without SHIFT; people walk 1.1 to 1.4 (`src/player.h:701`). Owner decides.
26. Sound: highway quieter than a side street, night as loud as day (`src/audio.h:6199`).
27. Inside the car: beige, thin wheel, FM radio (`src/vehicles.h:1566`). None.
28. Winter twigs lilac or white, real ones dark (`src/renderer.h:959`, `:1052`). None.
29. Hard braking for nothing, 12 to 18 times in 70 s; see the branch `jams` first.
30. Two of five stops on a wet road took 47 and 52 m in place of 34. Cause unknown.

## Right as it is

Sedan from 50, 80, 100 km/h: 11.5, 26.8, 39.6 m dry; 14.4, 34.1, 50.8 m wet. 0 to 100 in
8.3 s, turning circle 9.4 m at its middle, leans 2.6 degrees at .8 g. The 23 m from 80
that were feared were not seen. Crowd walks 1.05 to 1.62 m/s. Overcast sky, rain, lanes and signs.

## Not looked at

Highway 401 itself, a street of factories, a path in the woods; sounds only by numbers.
