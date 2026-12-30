# Knowledge Bundle Maintenance Log

## 2026-12-29

- Added [Menus](menus.md) for the title and pause layouts, focus and navigation.

## 2026-12-28

- [VR and three screens](vr.md) added: OpenXR headset and one perspective for each of three monitors, both off by default, tried with a simulated headset only.

## 2026-12-27

- Marked the older [storefront scores](storefronts.md) for Richmond Row and
  added the routes for shared shop rows and street features to the
  [codebase map](codebase-map.md). Recorded the owner's guidance on temporary
  street decorations in the [handoff](handoff.md).

## 2026-12-26

- [Handoff](handoff.md) and [play tests](playtest-findings.md) added, stale branch list and bus notes taken out of the project state; `scripts/dev/` holds the queues.
- [Sidewalks, paths, curbs and dead ends](streets.md) added: sidewalks where the City has surveyed them, people on
  them, round dead ends, driveways the sidewalk runs through, plates and zebras. `tools/city_walk.py` walks the whole
  city after a bake. Online version 10: people and cars follow the new pack.

## 2026-12-25

- [Banks of creeks and rivers](banks.md) added: slopes and water levels out of the lidar, river walls out of the
  City's data, pack version 16.
- Armour has a gunner's sight instead of a bonnet view, and guns aim at people in the sight: before,
  a shell or pistol round went for the wall behind them. Words `range` and `view` in `linux/army.inc`.
- Shops that closed or moved, by public web pages: `closed`, `shops` and the new `renamed` (map has the
  name wrong; kind and hours stay) in `tools/cities/london-on.json`. A closed shop stays until it is known
  who has its place. Shows after the next bake. A front drawn from a photo goes to the next tenant.
- The rest of that list is entered (`shopmap`). A new address counts only when the building is certain: open data or
  Nominatim first, then the building outline over the City's aerial photograph. Otherwise the old sign only goes.
  A chain that comes in gets a plain word for its trade. Upper floors, basements and booths get no sign.
- Names have fixed numbers (`tools/cities/london-on.numbers.txt`, line n holds name n, as in the pack of 0.3). The game
  draws front, stock and wear by them, and before, one shop more or less gave most shops of the city another front. New
  names get a number from their letters; never sort or shorten that file.
- Whoever has a name shows it, and signs fit between window, canopy and ledge (`groundFloor()` in `src/kit_ground.inc`).
  Script word `letters` counts what cannot be read, `letters=1` tells which buildings look different.
- The shared `citydata` now holds the strip west of -81.40 too, a bake works from any worktree.
- High Water is built (`src/tale_water.h`): its page holds the facts and where they were read.
- Gear with room for it, forty cards of London, trains to ride and the Western Fair in its days
  of September: `src/gear.h`, `cards.h`, `rails.h`, `fair.h`, `things_page.h`, `kit_fair.inc`.
  After a bake that moves houses or paths run `cards=-1` and look at every tin.
- The sky of the hour: sun, moon, planets, stars, Milky Way, eclipses (`src/heaven.h`, `src/night.inc`),
  checked by `tools/sky_check.py`; satellites and northern lights are made up, only their rarity and
  the places and nights of the meteor showers are real.
- [Delaware Speedway](speedway.md) added: map to longitude -81.45, track, stock cars, race
  nights; what is measured, what is guessed, what a wider pack changes.
- [Realism list](realism-list.md): thirty differences between game and photographs or
  published figures, ranked. No game code changed.
- Old trees: kinds of 17 and 21 m, by the trunks in the City's list, for the next full bake.
- A second round against the photographs: colour of sky, river, asphalt, snow, lines and
  night; the city beyond 1.5 km is one picture made of the overview, with its lamps at night.
- Thirteen of them done, all light and ground: sunrise and sunset agree within some two
  minutes with published ones on seven dates; `suns` in `linux/play.inc` prints them.
- [Remembered places](remembered-places.md) added: thirteen places of the owner's list
  built or traced (`src/kit_remember.inc`, `src/remember.h`), the rest are lines people
  say. Kipps Lane Fish & Chips, the lit marquee of the Palace and the roof at York and
  Clarence are in `tools/cities/london-on.json` and show after the next bake.
- Traffic that never cleared had causes in the lanes, not in the drivers' manners: roads
  whose lanes bend had the green at the same time as the road they cross; where two divided
  roads cross nobody could turn left, so the turning lane merged into the next one; lanes
  longer than what is simulated round the player got all their cars into that part. See
  `buildTown()`, `bays()` and `home()` in `src/map.h`, `coverage()` in `src/traffic.h`.
  Those who turn left from either side met head on in the middle (`pass()`), and only one
  at a time waits there now.
  Script word `flow` now ends with the lanes where cars were held up and what the first
  of each queue waited for, `lanes=r` tells where each lane goes on.
  More that never cleared: a truck turning right face to face with a car at the stop line
  (the car backs off now), three lanes that each filled the same exit, creeping queues
  taken for room. Measure ten minutes, not three, and keep the player off the road: standing
  in the middle of a crossing he holds it up (`foe 3000` in `junction`).
- Signals differ by the size of the crossing (42 to 68 s a round, 83 or 98 with arrows).
  Offline they run on `gTime`, which starts at 0 in every program. Online `gSignals` puts
  them on the clock of the trains (`Net::lamps()`), at once when he comes in, later drawn
  there by a quarter second a second, so no green goes out without its yellow. The note
  before, that everybody saw the same, was wrong. Versions up to 0.2 keep their own clock.
- Two lanes to turn left where divided roads cross go on an arrow only (`Lane::arrow`; one side of a road, or both sides lock in the middle; ask
  `gMap.lamp(lane)`, not `light()`). A short arrow for single lanes was tried: 11 % less
  got through.
- Tried at Wharncliffe / Horton (three lanes into one, no lights) and dropped: sharing the
  room between all lanes, whoever stands inside first, holding back in turns.
- After a scrape in a crossing a driver goes back to his own lane if it lies ahead, else takes
  any path near his heading (`rejoin()`, script word `rejoin`); he used to get out and leave
  the car there, which locked it. People and cars waited for each other in crossings
  (`Npc::lets`).
- `at red` in `flow` counted those who only finish crossing (`inBox()`, both ends signalled).
  What was left were drivers making way for a siren over a red light, which nobody does now.
  Each red and each overlap over .4 m names itself in the log.
- Queues got away slowly because of the first car to turn left: its path had a kink in the
  middle of a divided crossing, driven at 1.5 m/s. `sweep()` in `src/map.h` makes one curve
  of it. It keeps clear of those who turn left from the other side, or both lock in the middle. He waits before
  the way of those who come straight on; `sweeps` lists what still comes near it. And nobody at a green light lets in who stands at the red one.
- Behind the player's own siren cars at a red light close up, steer aside, and the first ones roll
  up to 5 m into the crossing (`Agent::part`, `edge`). For other sirens nobody passes a red light.
- A replay and a clip keep `gSignals` for every tick: online it jumps with every pause.
- Two face to face: who gives way stays back until the other one is past (`Agent::letsT`).
  Whoever has room behind him goes back, if the one who should cannot.
- Where a lane ends the one whose nose is ahead goes. Nobody passes something on the other
  side of the road when a queue stands behind it: he never got back in.
- Parked cars on narrow streets (`src/kerb.h`), where the others go round them over the other lane:
  one here and there, and none within some 45 m of a crossing. Closer, a queue forms behind one and
  nobody gets by any more: Victoria / Colborne let half as many through.
- One take says little: the same place locks or not by how the minutes fall. Compare the
  sums of twenty takes with other starting hours (17.02, 17.05, 17.08).
- Tried and dropped: a queue may stand on a junction where nobody crosses anybody, as where
  a lane to turn right leaves (Commissioners / Pond Mills); no lane to turn left that begins
  on a piece under 30 m. Neither was better.
- Highbury Avenue North over the tracks has two lanes each way again, as on the City's
  photographs of 2024: tags in `opened`, all on the half that is open now. Joining both
  halves was tried: asphalt of the works stays lying beside it and the crossing at Dundas
  Street gets crooked. This replaces the note of the day before.

## 2026-12-24

- Stop and yield signs stand where one stops (`fixtures()` in `tools/city_bake.py`):
  the City's points are symbols on a map, up to 25 m off and in gardens, its
  photographs show the painted bars close to the game's own lines. One sign for each
  end of a road, in doubt the side street stops. Goes in with the next bake.
- Streets the map has as closed for works are open: `opened` in
  `tools/cities/london-on.json` (Dundas Street west of Highbury Avenue, Kilally
  Road and Sandford Street until 2027). New subdivisions stay out until they are in the
  map as streets.
- Crash reports (`src/report.h`, `scripts/README.md`), and symbols of each release kept
  as artifacts of its run.
- A setup for Windows and a disk image for the Mac (`scripts/README.md`), unsigned; the
  zips stay for the updater.
- Hartman's Automotive Repair, Dundas Street, stands as in life and repairs cars in
  opening hours: `src/garage.h`, a thing of type `garage` in `london-on.json`. The
  owner's rule: legit only, nothing shady beside it or under its name.
- The game updates itself (`src/update.h`, `scripts/README.md`): tag, try, then
  offer it with `scripts/publish-update.sh`.
- Fronts take ornament, emblems and lettering of their own by keys in their
  description (`src/kit_parts.inc`). [Storefronts](storefronts.md) scored again:
  the same 73, 78% before, 81% now. Fonts and licences: `linux/fonts/LICENCES.txt`.
- 32 more storefronts from photos of 2026, 2025 and 2017, then two more: 107 on
  the list. Emblems
  are own shapes that suit the trade, none after a real one.
- A shop mapped at a wall on a parking lot opens onto the lot, not onto the street of
  its address (`seat()` in `tools/city_shops.py`): 55 shops changed walls.

## 2026-12-23

- Added [storefronts](storefronts.md): 57 shop fronts laid beside a real photo
  and scored, 67% on average, with what is still off for each.
- Described fronts got a house, a ground floor and a sign of their own; the
  same list scored again by whoever built them: 56 fronts, 79% on average.
- Storefronts scored a third time by someone else, photo beside game picture: 17
  more confirmed, some flattering scores lowered, the rest listed with the reason.

## 2026-12-22

- Project state records the London bus, what was and was not checked, and the
  next steps, with local `main` on top of origin's `3c5cb9d`. Q2 answered (origin
  merged the agent context); Q1 narrowed to later work.
- Set up the agent context following the owner's agent-context setup guidelines
  v1.2: the `AGENTS.md` router; this bundle with project state, codebase map and
  open questions; `scripts/check_repo_context.py`, run by `make check`.
