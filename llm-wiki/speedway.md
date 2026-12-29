---
type: Reference
title: Delaware Speedway
description: What the track in the game is built from, what is measured and what is guessed, what the wider map changes for saves, buses and other players, and how racing among friends online works, with what was measured.
tags: [london, speedway, racing, map, online]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-25T06:00:00-05:00"
sources:
  - id: hrdem
    resource: https://open.canada.ca/data/en/dataset/957782bf-847c-4644-a757-e383c0057995
    title: High Resolution Digital Elevation Model (lidar, 1 m), Natural Resources Canada, Open Government Licence - Canada
  - id: ontario-imagery
    resource: https://ws.geoservices.lrc.gov.on.ca/
    title: Aerial imagery services of Ontario GEO, 16 cm, 2013 to 2027, looked at only
  - id: wikipedia
    resource: https://en.wikipedia.org/wiki/Delaware_Speedway
    title: Delaware Speedway, history, size, banking, capacity
  - id: commons
    resource: https://commons.wikimedia.org/
    title: Wikimedia Commons and Flickr (CC BY), photographs of race days, looked at only
---

# Delaware Speedway

1640 Gideon Drive, middle at x -13706 z 5926. Owner's order: [project state](project-state.md).
Its name is real. Boards, drivers, numbers, colours, purse and rules of the evening are made up.

## Files

`tools/city_land.py` (lidar points where the City has no contours), `tools/city_speedway.py`
(outlines read off the photographs, ground out of the lidar, the drivers' line by simulated lap
time) write `tools/cities/london-on.speedway.json`; `tools/city_bake.py` puts it in the pack
(`oval()`, stops the bake when the file is missing or the track lies outside). Game: `src/speedway.h`, `src/kit_speedway.inc`, `src/stock.h`, `src/car_stock.inc`,
`src/racing.h`. Tests: `linux/speedway.inc`.

The new strip west of -81.40 has its heights from `city_land.py` in `open/contour.json` (since
2026-12-25 in the shared `citydata`, before only in the folder of the speedway). Without them the land is guessed from coarse tiles and every building there
stands some 3 m deep in the ground, while the track itself, which brings its own heights, looks right.
It happened once, when a link replaced that file. `measured` in `tools/cities/london-on.json` lists the
frames that need heights of their own; the bake prints the share and stops below 95 percent.

## Measured

- Lidar and aerial photograph agree within half a metre.
- Wall 772 m round, 311 m north to south, 135 m east to west: "half a mile" (805 m) is nominal.
- Bank beside the wall: 1.4 to 2.4 degrees on the straights, 4.4 to 5.6 in the turns, up to 7.8 in
  turn two. Published guess: 5 to 7.
- Track 13 to 22 m wide without the concrete apron. The two ends are not alike, as the track's
  own site says.
- Stands lie on the hillside: 5.7 m of rise over 17 m; the yard behind lies 8 to 10 m above the
  track. Race control about 10 m high, concession roof 3 m, shed in the infield 3.2 m.
- The gate in the wall is at the northwest, turn two.

## Published

- Quarter mile of dirt 1952, paved 1960, half a mile since August 1969. Friday nights, about 7:30
  to 11 PM.
- Lap records: Pro Late Model 17.928 s (2022), NASCAR Canada 18.894, Super Stock 19.731, V8 Stock
  21.121, Bone Stock 23.000, Super Modified 15.383.
- Late model: 2800 lb with driver, 58 percent on the left, sealed crate V8 of about 450 hp.

## Guessed

Height of wall (0.95 m), fence (4.3 m) and lamp masts (17, 13.5 and 9 m); number of lamps; rows of
benches; what stands under the tower; tyre grip, drag and gearing of the car; everything about
how an evening runs. The line the drivers take is computed (666 m, tightest radius 39 m), and
matches the dark rubber on the photographs.

## What the wider pack changes

The pack reaches to longitude -81.45 instead of -81.40, so x0 moves west and nx grows.

| What | Effect | To do |
|---|---|---|
| Numbers of tiles, roads, lanes, nodes | all new, as after every bake | nothing: none is kept in a save |
| `Wrecks::id` (uses nx, goes over the line) | a ruined house has another number for a 0.2 player. The receiver compares places and drops what lies over 2 m off, so nothing false falls, but he does not see that ruin | `Net::VERSION` up with the release that carries this pack |
| Parked cars online | counted over the tiles, differ | same |
| Player of 0.2 in the same world | he sees others drive on past his edge of the world, over bare ground; the server takes places up to 40 km out | same: a new version keeps them apart |
| `Net::VERSION` | 7 online today | 8 on branch `speedway` of the game and of forestcity-519-server (one commit from its `origin/main`). A push to the server's `main` is live at once, so it is merged on the day of the release, server first; games of 0.2 are then told to update |
| Saves of 0.2 | hold places in metres round the same origin: homes, position, pins stay right | nothing |
| Pin | was held to 9999 m, the speedway lies at 13700 | widened to 30000. An older game moves such a pin to its edge |
| A player of 0.2 with his home at the old western edge | a save keeps no position, he wakes at home. Homes are found by their front door within 4 m (rented ones: the nearest house within 80 m); one that is gone is paid back | after the full bake compare the doors for sale of both packs, a bake may choose other houses |
| Size | 77.6 MB instead of 72.8, 110 x 111 tiles; baked 2026-12-25 in 16 minutes on the VM | nothing |
| Ways by car | `ovaltrips 1500`: 12 of 1500 random pairs have no way (16 in the old pack), all but a few from one-way stubs of highways at the edge; no turn that is not allowed | nothing |
| Solid things in the road | `inroad` over the whole city, then `ovalat` over every lane at the suspicious places: one left, Coldstream Road at x -13415 z 2400, where the foot of the railway bridge stands in the eastbound lane | the side of that bridge |
| Villages | OpenStreetMap has streets but 16 to 24 buildings in each. Outlines, heights and trees come from the federal lidar (`tools/city_fill.py`); when a quarter was built (`estates`) is told by its look on aerial photographs, so a guess, as are walls and colours | full bake |
| Bus file | its stamp covers the nodes of the roads: an old `.bus` is refused | `tools/city_transit.py` after every bake; the bake runs it |
| Map page, edge of the world | go by x0, x1 and by roads that reach the border | nothing. Roads that leave town now do so 4 km further west |
| Districts | outside the City's list the game said BYRON | DELAWARE, KOMOKA, KILWORTH, LOBO added |
| City's open data (contours, trees, lamps, hydrants) | ends at the city limits | lidar for the ground, OpenStreetMap for the rest |

## Race night as built

Fridays, May to September, dry: sign in at the shed in the infield from 5 to 9:30 PM (fee 60, house
car 240 more, up to 500 of its damage). Two laps for time, a heat of 8 cars and 8 laps, the feature
of 16 cars and 20 laps with the first six the other way round, purse 1500 down to 150. Rolling start
two abreast; yellow for whoever stands or lies in the way, pace car, single file, green when the
line is closed; white, chequered. Laps under yellow count, and the race grows by as many. The clock
runs as in life meanwhile. All other days 10 AM to 8 PM: open laps with a clock, house car 90, his
own car free. Best lap, starts, wins are lines `speedway_*` of the save, which 0.2 passes over.

- One evening a day. The show for spectators (a feature without him) starts only when he stands or
  sits by the benches after 6:30 PM, once a night, never when he has raced. The shed still takes him
  while it runs; that ends the show.
- Yellow: the pace car leads for one lap and goes in on the next back stretch, whatever the gaps are.
  Green when the first car still running reaches the line, 20 s after the pace car went in at the
  latest. Nothing a player does can hold it up; over 45 m behind he is passed over, "back in line" is
  only a word to him. Measuring gaps was tried twice and hung twice.
- Whatever the speedway put on the track is never his own car at the desk, also when he has taken it.
- Leaves the car: 12 s, then out. One evening a night, also when it ends after the heat.
- Title or loading in the middle of it: fee back (`Speedway::owed`). Dead or arrested: car stays.
- A dead stock car smokes and stands, it never burns or blows up (`smoke` in `crash.h`): he is
  belted into it.
- Seats within 1.5 m of him and of the camera stay empty, and the crowd is drawn nearest first: a
  head that fills the picture cost 3.5 ms at 1080p.

The others drive the car the player has, by the same physics (`driveCar`). `Speedway::profile()`
works out how fast each place can be taken for so much grip; what a driver believes in, his slips
and his patience come from `StockPaint::skill`. Tested: `ovallap`, `ovalshow`, `ovalnight` in
`linux/speedway.inc`; `ovalkeys 0..10` plays it with keys alone, as a person does: open laps and a
spin, leaving in the middle, a wreck on lap 3, title and load, hours of arrival, trailing far
behind, a car that dies in the time trials. Alone 19.0 to 19.2 s a lap, in a race 19.1 to 21, two or three yellows in 20
laps. The record of a real Pro Late Model is 17.9, of a Super Stock 19.7.

A yellow near the end adds laps, so that nobody wins behind the pace car. The evening's clock is
`Oval::calm`, read by `Riding::ask()`, which decides about the clock every tick.

A place looked at with `name ... top` cuts away whatever lies more than 5.5 m above its middle
(`Game::chartOf`), so the hill of the stands shows as a flat green field there. It is not missing.

Two traps. Walls are contacts of one unbroken line (`Contacts::rims`), since cars at 40 m/s hung on
the ends of separate boxes; a car squeezed into the wall by another keeps its side
(`Contacts::walled`), else it comes out behind it. `ovalway 0 0` drives there from downtown, 23 km by road and in by the gate. `ovalwall` throws 1500 cars at the wall: none may
come through. And the drivers' line hugs the wall on the straights and the grass in
the turns, so "beside it" is on the inside there and on the outside here: `Speedway::abreast()`.

## Racing against friends online

Built 2026-12-28 on the branches `race` of the game (`src/rivals.h`) and of the server (`src/races.js`).
Everything is on the page RACES AT THE SPEEDWAY among the contacts (phone, or MULTIPLAYER in the menu),
and E at the shed opens it. A game of 0.5 or 0.5.1 hears nothing of it: both sides say `race: 1` when they
meet, the two new binary kinds are passed over by others, so `Net::VERSION` stays 11.

- **Best laps.** Every lap in a late model with the clock running, driven on the line, is handed in when it is
  his best, with a recording of ten places a second (1.6 KB). Contacts see the list and race a lap as a car one sees
  through and drives through; its owner need not be there. The server checks that it is once round, no
  jump in it, not through the infield, 15 s at the least. Who changes his game can still draw one: it
  earns nothing.
- **A race.** One contact opens it, the others get a line on the phone. Up to 8 people, on request game
  drivers up to 16 cars. All are carried to the track and back again to where they stood, car included.
  Free, and pays nothing: no money, so nothing to cheat for. The track is dry and the hour does not matter.
- **Through the city.** The same room with the host's pin as the finish: everybody within 120 m of him, in what he
  has, in the ordinary shared world. Only green, arrival and result are shared; cars are seen as ever online,
  0.13 s late, traffic is each one's own.

How it works, where it differs from the first design:

- The server is race control, not the host: lots for the grid, the instant of green, times at the line,
  result (`result()`, a function of the times alone, so the order in which messages arrive does not matter). A host who leaves
  changes nothing about it. `runs` is the game that drives the game's cars; when it is silent for 0.9 s
  (left, paused, stalled) another one takes them over where they are.
- Standing start, brakes held by the game until the shared instant. A rolling start needs a pace car that all see
  at the same place, and somebody always sleeps.
- No full course yellow: three minutes of racing cannot spare two behind a pace car. Yellow lamps and flag only
  warn. A car that is broken, stuck or off the track is put back after 2.6 s (stuck: 7), slow and
  not to be touched until it is clear. Costs about 8 s, wins nothing.
- `Rivals::carry()`: others are drawn where they are by now. 30 pictures a second with place, speed, turn and gain, stamped on
  the clock of the server (`told()`, quickest answer of the last 24), carried on for the age of the picture; from a
  tenth of a second on they turn as the track does. What a new picture changes wears off in 0.1 s.
- Contact: each game works out what a touch does to its own car, and what it did to the other one stays with
  that one (`Far::push`) until his own game says so; else he would be a wall and both would be thrown apart.
- Older than 0.34 s, or 0.28 s on the average, and nobody can touch him: he is drawn thin.
- Two traps. The clock of a game that has just come in is not known yet: nothing may be sent or said ready before
  `timed()`, one picture stamped with the wrong clock lay in the future and froze that car for the whole race.
  And the clock goes by the steps of the game (`beat()`), not by the picture: these come in bursts.

Measured 2026-12-28 on the dev VM: real games in containers of their own, delay and loss by `tc netem`, driven by
the driver of the game, each car's place in its own game against where another game drew it at that moment.

| Way there and back | Loss | Off by, half the time / 95 % | Beside another car | Not to be touched |
|---|---|---|---|---|
| 40 ms, two cars | 0 | 0.02 / 0.06 m | 0.02 / 0.06 m | 0 % |
| 80 ms, 8 cars | 0 | 0.04 / 0.11 m | 0.03 / 0.10 m | 0 % |
| 80 ms, 16 cars | 0 | 0.02 / 0.09 m | 0.03 / 0.09 m | 0.4 % |
| 150 ms, two cars | 0 | 0.04 / 0.20 m | 0.04 / 0.21 m | 0 % |
| 150 ms, 8 cars | 0.2 % each way, jitter 8 ms | 0.09 / 0.31 m | 0.13 / 0.41 m | 0.3 % |
| 150 ms, 8 cars | 1 % each way, jitter 8 ms | 0.13 / 2.57 m | 0.10 / 0.39 m | 72 % (limits were stricter then) |

- Everything goes over one TCP line, so what is lost holds up all behind it for a quarter of a second or more: loss hurts, delay hardly.
- Two cars that lean on each other for two seconds at a time, at 24 m/s: no bounce, no spin, hardest blow 5.5 m/s, health 0.98
  after ten seconds of touching at 80 and at 150 ms.
- Host gone without a word at 35 s: another game had the game's cars 0.9 s later, the race went on to its result. Host
  frozen for 4 s: the same, and he came back into the race. In every race that ended all games had the same result.
- Line cut in the middle of a race, also while he is in the menu, and leaving by himself: he stands where he was before the race, the others race on.
- Eight people and 16 cars as plain connections without a game: relay 0.3 ms (99 %: 1.1), server at 3 % of a core.
- Host's processor time a picture with 16 cars: 2.4 ms for the game's steps. The picture itself was not timed on a real card: it is the one of a race night.
- Never more than three games at once were tried, and no person has raced in it yet.

Wheel: with the help of the keys off, full lock is 24 degrees at the front wheels, and at the limit the hands turn 65 to 75
degrees with a wheel of 900. The motor was at its end (0.96 of 1) from 1 degree of slip on, so through all of a
turn the hands felt the same; now it has a share of its own for racing tyres (`Sim::share`): 0.3 below 1 degree of slip, 0.6
to 2, 0.7 to 3, and less again once the front slides. Tested with `wheelfeel`,
numbers only: nobody has held a real wheel in it.

Not done: leagues and seasons, voice in a race beyond what there is, spectators (others in the world see the cars at 20 Hz as
ever), a rolling start.
