---
type: Codebase Map
title: Forest City Codebase Map
description: Which source file owns which game system, in the order gridlock.cpp includes them, with the platform layer, city tools and data.
tags: [gridlock, code, navigation]
status: draft
generated:
  by: anthropic/claude-opus-5-5
  at: "2026-12-22T22:00:00-05:00"
sources:
  - id: main
    resource: https://github.com/MarcGodard/forestcity-519/blob/main/gridlock.cpp
    title: gridlock.cpp (include order and section list)
  - id: src
    resource: https://github.com/MarcGodard/forestcity-519/tree/main/src
    title: src/ headers, each opening with its section banner
---

# Codebase Map

`gridlock.cpp` is the only translation unit on macOS. It includes the headers
below in a fixed order, and later headers use earlier ones directly; there are
no separate interfaces. The section numbers come from each file's opening
banner. Line counts are approximate (2026-12-22, about 80,000 in `src/`).
Trust the files over this table when they disagree.

## Game sections, in include order

| File | Section | Owns |
|---|---|---|
| `src/math.h` | 1 | vectors, matrices, core math |
| `src/cost.h` | - | what a picture costs the main thread: `LAP("name")`, draw calls, bytes to the card, parts that can be left out; used by `linux/bench.inc` (word `bench` of `linux/play.inc`) and `tools/tour.py` |
| `src/slowlog.h`, `tools/slow.py` | `GRIDLOCK_SLOWLOG=FILE`: a line for every picture that stumbles and every 2 s below 55 a second, with place, reason and the parts that took longest; `tools/slow.py FILE` sums it up by place. The owner's test copy writes `slow.log` |
| `src/heaven.h` | 1b | where sun, moon, planets and stars stand for a place and a moment, with phase, magnitude, moon's own axes, eclipses; only math. `heavens()` in `renderer.h` has it for this moment. Data: `src/heaven_data.inc`, from `tools/sky_data.py` |
| `src/renderer.h`, `src/skinning.h` | 2 | one vertex format, the "uber" material shader, procedural surfaces, shadows (`GRIDLOCK_GLSL` hook). Transform feedback poses people once for all views (`GRIDLOCK_SKIN`). In a crowded mall `Renderer::render` uses `Veil` before `Skinning::run` to skip hidden people under cover |
| `src/night.inc` | 2 | draws it: points for stars, planets and satellites, meteors, northern lights, what `FS_SKY` needs for sun, moon and Milky Way; the light of the city overhead and how far the eye is used to the dark (`Night::faintest`) |
| `src/signage.h` | 3 | shop signs, posters and tags painted into one atlas |
| `src/underpass.h` | - | streets that dip below the tracks (Richmond, Wellington, Frank's Lane): where a cut runs and how deep; `Town::lift()` is the ground with it, `Town::land()` without. Also the railway in its cutting below the roundabout at Hale and Trafalgar Street (`rail`), where it is the other way round: under the lid `lift()` is the street, and `Town::height()` gives the floor to who asks from below |
| `src/hours.h` | - | real opening hours of shops: open until when, next opening, the week in words, public holidays of Ontario; the pack has them from `tools/city_hours.py` |
| `src/city_pack.h` | 4a | reading `cities/<name>.city`; picking the city (`GRIDLOCK_CITY`). `Town::parse` reads arm counts (survey bit 4 and FX_ARMS, also the flags for Fixed::poleScale and byRail) and house services (FX_DROP and FX_EAVE, tags together give the wall height in cm). FX_RISER and FX_GUY follow the foot of the pole. Pylon tags give the form and crossarm direction of a transmission tower, repeated at each end of a span |
| `src/highway.h` | 4a | hard and gravel shoulders of the highways, cut out of the land of a tile when it is read (`TC_HARD`); line of the wall in the middle of the 401 (`TownSides`) |
| `src/transit.h` | 4a2 | reading `cities/<name>.bus`: which trips run on a date, where a bus is at a time, the next ones at a stop |
| `src/speedway.h` | 4a3 | Delaware Speedway: its own ground every 2 m, wall, drivers' line, metres round the track. Sources and guesses: [speedway](speedway.md) |
| `src/plaza_shops.h`, `src/plaza_sherwood.inc` | - | `Plaza::survey` registers street directories when Town loads the name table. `fits` matches a footprint and `place` gives Town::settle the new street doors for shopping and the map. `sherwood` follows the 2026 directory at Sherwood Forest. |
| `src/plaza_northland.inc`, `src/kit_northland.inc` | - | `Plaza::northland` groups three buildings and the Highbury pylon. `townBoards` skips the small automatic sign at its foot. `townNorthland` faces the anchors and the strip. The grocery trades at the shared doors in `northlandEntry`, with cart windows along `northlandMarket`. |
| `src/plaza_oxbury.inc`, `src/kit_oxbury.inc` | - | `Plaza::oxbury` assigns the Oxford Street doors and clears the old bank from the gym tower. `townOxbury` uses the baked sign panels with `oxburyGym`, `oxburyMarket` and the grocery side windows in `oxburyReturn`. In city_pack.h `Plaza::pave` gives gaps between parking rows their surface before indexing the ground, using `oxburyLot` and `oakridgeLot`. The same `lotAt`, `near` and `inLot` tests let `Plaza::fell` clear trees on those paved triangles. |
| `src/plaza_oakridge.inc`, `src/kit_oakridge.inc` | - | `Plaza::oakridge` sets the directory at Hyde Park Road. `townOakridge` draws the row in `oakridgeShops` with `oakridgeArch` and `oakridgeAwning`, plus `oakridgeBank`, `oakridgeDrugs` and `oakridgeMarket`. `Plaza::place` also sets the supermarket roof height. |
| `src/plaza_gibraltar.inc`, `src/kit_gibraltar.inc` | - | `Plaza::gibraltar` groups the stalls by door. At survey time, after pack weeks in city_pack.h, `Front::week` can set separate weekend and weekday hours. `shopGlass` passes the trading days to `interior` in renderer.h with a typical time span. `townGibraltar` and `gibraltarEntry` build the painted brick market and tables. `gibraltarSurplus` faces the return of the adjacent store and `gibraltarHoops` spans the outdoor parking bays. |
| `src/plaza_adelaide.inc`, `src/kit_adelaide.inc` | - | `Plaza::adelaide` places the street doors of 769 Southdale East. `townAdelaide` builds the medical corner and the vacant units. `adelaideRoof` follows the walls with a folded metal canopy. `adelaideIsland` trims the ends of the parking rows. |
| `src/plaza_southdale.inc`, `src/kit_southdale.inc` | - | `Plaza::southdale` places street doors at 775 Southdale East. `townSouthdale` draws the covered walk with `southdalePier` supports on the sloping lot. `townBoards` uses `southdaleBoard` for the two-sided directory by the entrance with separate solids for the panels. `Plaza::fell` clears its post. |
| `src/malls.h`, `src/mall_white.inc` | - | Survey of White Oaks. `Mall::white` lays out each `row`, `wall`, `hall` and run of `stock`. `at`, `world` and `along` place them. `building` matches the footprint and `level` sets the approaches when the city loads. `clearing` keeps a way out of the big stores at closing. `nearby` and `approach` locate the buildings and their doors. `privateArea` keeps shoppers away from receiving. `open` sets hours for `World::shutters` and `lighting` in the renderer. In world_stream.h `passGrille`, `setGrille` and `releaseGrilles` let people out after closing and admit responding officers. |
| `src/mall_bank.inc` | - | `MasonBank::grade` shapes the lots at entrances 1 and 6. `Town::detail` in city_pack.h chooses the `FineLand` grid shared with the speedway in speedway.h. `Town::land` and `drape` in kit_town.inc use its triangles for ground and pavement. `MasonBank::garden` clears mapped ledges, hedges and trees in `townLedges` and `Mall::approach`. |
| `src/mall_mason.inc` | - | Masonville Place. `Mall::mason` and `masonUpper` share the survey axes. `gamesFrame` and `cabinets` place the machines, `gamesRoom` locates the public area and its stair after hours. `cinemaFrame`, `cinemaRoom` and `Screen` place the second late entrance, auditoriums and audience. In renderer.h `indoorLight`, `cinemaRoom` and `gamesRoom` light the late shift. `masonGrade` brings the two high lots to the upper doors. `gallery` marks the cuts between floors and `belt` carries a rider on each escalator. |
| `src/mall_west.inc` | - | `Mall::westGrade` levels the approaches. `Mall::west` surveys the main arcade at Westmount Commons and its office gallery. `window` marks display fronts without an entrance or till. `hasDescent` locates a way down for the crowd and police when the doors are on another floor. |
| `src/mall_cherry.inc` | - | `Mall::cherry` lays out Cherryhill Village Mall and the library branch. `cherryGrade` in malls.h brings the lots to the four doors. `Mall::open` sets library hours. `libraryRoom` separates the readers and staff from the shopping crowd. |
| `src/mall_citi.inc` | - | `Mall::citi` surveys the north block of Citi Plaza, from Clarence to Wellington. `open` has separate hours for the Friends Book Store and the bank. The south block and the bridges over King keep their pack footprints. |
| `src/mall_tills.inc` | - | In Mall, `till` places the counter and clerk. `checkouts` matches the directory to shopping, food and the cash machines. `menu` and `salon` keep what is for sale and what is on display together. `Shopping::look_` and `Door::title` use them in place of the old doors on the exterior. |
| `src/water.h` | - | London's water places: Fanshawe Dam, the rink, the jets, the bog's boardwalk; also levels the road over the dam as the pack is read |
| `src/grounds.h` | - | grounds for sports: rinks, basketball courts (positions from OpenStreetMap), the toboggan hill, holes of the disc golf course, the two tennis domes at the university with their doors; levels the land under rinks and domes as the pack is read |
| `src/town_lines.h` | 4c | where the lanes of a city pack's roads are painted and driven: which piece runs on into which, tapers, splits, lanes to turn from (`TownRoad::line`); paint, wheel tracks and traffic all read it. `busLane` checks the red paint for drawing, traffic and parking. For measured stop bars, `bar=` in the pack gives `TownLines::crossings` the distance used for the sign by `fixtures` |
| `src/town_words.h` | — | every sign text and spoken line passes through `here()`; a city's `words` override New York's |
| `src/json.h` | - | a small JSON reader, for `net.h` and `ads.h` |
| `src/map.h` | 4 | Midtown's real grid, 34th to 60th Street, 12th Avenue to 1st. Also the lane graph for both maps. In a town `RoadMap::reserveLanes` keeps car links off the red lanes except for right turns |
| `src/ads.h` | 4b | ads: reads `ads/ads.json` and its PNGs into the atlas, decides by date and place who hangs where (outside businesses only online), changes signs out of sight, counts views of business ads for `net.h` to send |
| `src/crossings.h` | — | where streets meet rails: tracks laid flat, how rough each crossing is (wheels, sounds) |
| `src/wreck.h` | — | which buildings and playground pieces of a city pack are broken into or have come down |
| `src/world_kit.h` | 5 | tiles built on worker threads; `struct Kit`, assembled from the `kit_*.inc` files |
| `src/world_stream.h` | — | the loaded city: streaming tiles, lawn trees and fences per 64 m square. `InWay::sizeTree` keeps trunks below wires, `beside` and `clips` trim branches in `woodMesh` along spans and service drops |
| `src/mall_map.inc` | - | `Chart::mallPlan` on the radar draws halls, partitions, stairs and gates from MallPaths. Shop glazing and doors share `Mall::panes` and `opening` with the building. |
| `src/mall_paths.h` | - | `MallPaths` on the tile worker reads the finished floor and fixtures. `cell`, `point`, `inside`, `World::mallAt` and `World::onMallRoof` locate people. `shelter` measures roof cover for `shaded` and the renderer’s `roofShade`. In a crowded hall `bodyCover` finds the nearest surface including strands of hair, then `bodySeen` lights it once. `cook` separates fittings by height and keeps them apart from walls. The depth pass in `Renderer::play` leaves distant stock and streets outside for the colour pass. `Veil` uses indoor surfaces too. `hidesShadow` tests moving shadows behind the walls, including the 175 m map in enclosed views. `stroll` chooses a clear aisle, `routes` selects the day or night distances, and `escape` follows `aisle` and `next` toward an open door. |
| `src/mall_seats.inc` | - | In Homes, `cinemaSeat` finds an empty recliner, `watching` switches to `screenView` and `showSeat` draws the stand prompt. Mall::Screen shares `depth`, `halfWidth`, `giant` and `height` with the builder. The film `northbound` in renderer.h runs from scene time, also during a replay. `tableSeat`, `dining` and `tableView` use the food court chairs and the last order from Shopping. `hasOrder` and `serve` take that order to the table or the cinema seat. |
| `src/mall_tray.h` | - | `MallTray::order` matches each dish to a meal and `fork` selects utensils. `Shopping::carry` and `MallTray::carry` bring the tray from the counter. `pose` and `draw` place the food by the hands, also for guests and replays. `guestSeated` in net.h keeps other players' chairs free of local diners. |
| `src/mall_life.inc` | - | In Life, `mallCrowd` seats diners and casts shoppers, staff and a guard. `mallMove` feeds the usual steering. Trays travel in the sitting pose of `carry`. The voices, clatter and ventilation use `place`, `within` and `chunk` in audio.h. |
| `src/weather.h` | 2b | which sky there is: London's own online, spells by date and hour alone, the option, the pink glasses. Everybody else reads `gEnv`: `rain` (how hard it falls), `white` (as snow), `snow` (on the ground), `wet`, `fog`, `cloud`, `temp` |
| `src/stamps.h` | - | London stamp book. `Stamps::earn` records firsts during play, `load` restores a book, `has` checks a frame, `rank` and `level` give the benefits by count. Its fields are in `SaveData::each` and follow the account; `Net::report` sends the figures to the server |
| `src/gear.h` | - | what he owns besides clothes and weapons, by number, in the save: on him, with him (four places in his pockets, ten with a backpack; weapons count, big ones twice) or at home, where arrest and hospital take nothing. The table says what each does; where it does it, search for `Gear::NAME`. Seen on him: `Shopping::equip()`, lamps: `Player::lit()` |
| `src/characters.h`, `src/recorded.h` | 6 | 23 pose points, limb solving and dressing. `walkSkel()` blends walks and runs from `cities/people.motion`, resting poses and gestures use `cities/people.actions`. See `Footwork` and `personSkel()` in `street_life.h` for feet, benches and conversation. `townsman()` and `tailored()` give street people build, background and cut. `clearArms()` keeps arms out of the trunk |
| `src/bodies.h`, `src/figures.h` | 6 | skin and dress the MakeHuman meshes from `people_data.inc`, with the `person()` shader in `renderer.h`. The older shapes use `face()` and `garment()` as a fallback. For the scripted Rocketbox comparison see `src/rocket_cast.h` in `street_life.h`, `linux/play.inc` and `tools/people/rocket.md` |
| `src/seasons.h` | 6 | what people wear outside by season: `outside()` dresses a look, the wardrobe in `street_life.h` keeps the result |
| `src/tank.h` | — | the Sherman in the park |
| `src/lav.h` | - | the eight wheeled LAV from the works on Oxford Street East: shape and measures; `crash.h` balances eight wheels on four contact points |
| `src/vehicles.h` | 7 | cars, trucks, motorcycles, bicycles: one description and state (≈7,200 lines) |
| `src/car_shapes.inc` | 7 | shells of today, part of `CarBuild`: crossover (police too), pickup with an open bed, sedan (taxi too), hatchback, minivan, high van, and a tractor with a 53-foot trailer: two vehicles with a joint, `Garage::joint()` in `crash.h` when he drives or something hits them, `Traffic::drag()` on the lane; trailers on yards: end of `Traffic::homeCars()`; what an older game online sees instead: `elder()` in `vehicles.h` |
| `src/car_work.inc` | 7 | included twice: bodies of the work truck `VK_WORK` (dump box, water tank, car deck) for `CarBuild`, and their moving parts for `CarArt`: angled front blade, wing blade, lamps, `ploughGear` and `towGear` |
| `src/car_pumper.inc` | 7 | body of the fire engine `VK_PUMPER` for `CarBuild`: cab, pump panel, hose bed, ladder, lamps, monitor (`pumpGun`), hose ports (`pumpPort`). Older games online see a truck: `elder()` |
| `src/custom.h`, `src/custom_parts.h` | 7a | what the custom shop has done to a car: a few small numbers (`Custom`, new ones only at the end, they go into saves), every set of them once in `gKits`, the index in `Vehicle::kit` and `VehS::kit`; the shared pictures of the flames; rims. Drawn by `coat()` in the scene shader of `renderer.h`. Not yet sent to other players |
| `src/holes.h` | 7b | bullet holes: the newest 400, in walls, glass, posts, trees and cars. The place comes from the drawn triangles, which a worker makes anew for the tile or car that was hit; the art is a few small meshes drawn as instances. What takes them away: `healed` (repair), `fell` (post), `struck` and `recheck` (walls), `tidied` |
| `src/live_radio.h` | — | a city's real stations, beside its pack (`cities/<name>.radio`) |
| `src/audio.h` | 8 | all synthesised sound and the music (≈6,300 lines). `Noises::handsetSound` makes the buzz, tap and hinge. `Game::hands` follows the two pulses on a pad |
| `src/recordings.h` | 8a | recorded dogs, birds, doors, horns, thunder, feet: read from `cities/world.sounds`, each as loud as the calculated sound it replaces; `GRIDLOCK_CALCULATED=1` keeps the old ones, to compare |
| `src/voices.h` | 8b | who says what aloud: ten voices, each line of `street_talk.inc` as a clip in `cities/voices.sounds`; everybody in the street keeps one voice (`Npc::voice`), lines he can say aloud come first; also shouts, screams, the murmur of a crowd |
| `src/noise.h` | 7b | how loud things are, in dBA by octave: vehicles (CNOSSOS table F-1), air, ground and walls between, the roads of the whole city added up from the map (`Roads`), trains, and `Band8`, a noise of any eight octaves. The bed of a place and all tyres go through it; `Ears` in `audio.h` fills it in. 0 dBFS is 95 dBA (`FULL_DB`) |
| `src/town_sounds.inc` | 8 | birds of southern Ontario, church bell, bus doors, feet on snow, gravel and leaves, inside `struct Noises` |
| `src/living_sounds.inc` | 8 | goose, hiss, train horn and wheels, inside `struct Foley` |
| `src/sim.h` | — | driving-realism settings for the player's car; `feet()` eases keys, lets pedals and wheels through |
| `src/plat_pad.h`, `src/pads.h` | — | controllers: what the platform hands over (`linux/pad.cpp` reads evdev and makes the virtual pad for scripts; `windows/pad.cpp` XInput and raw input, whose reports `windows/pad_hid.h` reads; `src/pad_mac.h` the GameController framework); what each button does by situation, and which button stands for a key in hints (`Pads::caps`, drawn by `Ink::padCap`) |
| `src/rims.h`, `src/wheel_page.h` | — | steering wheels: what each axis and button means (kept in `controllers.txt`), listening for them, what the motor is told (`Rims::force`; the force itself comes from `Sim::pull`, `kick`, `rough` set in `driveCar`, mixed in `Game::hands`); the page under Options. Lever, clutch and stalling: `Sim::engage` and `driveCar`. Only `linux/pad.cpp` reads wheels, with a thread that lets the motor go when the game falls silent |
| `src/cleared.h` | - | ground the player's plough has cleared or the water truck washed, by squares of a metre: `Snow::at` feels it, `sweptAt` in the shader draws it through the chart of ice |
| `src/snow.h` | — | winter under the wheels: grip and drag of salted road, packed side street, loose snow and ice; ploughed banks as felt; tracks of traffic and the snowplow |
| `src/windshield.h` | — | rain and snow on the glass of vehicles close by, the shape of each windshield, wipers and their motors. Its shader needs no memory: a drop shows if it fell after the blade was last there. `Wet`: height of the ground round the camera, where drops burst (`VS_RAIN` in `renderer.h`) |
| `src/cycling.h` | — | the rider of the player's bicycle: power, tiredness, rolling and air drag, the wind over the streets; the wheels, lean, brakes and falls are `BikeSim` in `crash.h` |
| `src/crash.h` | 9 | rigid bodies on sprung wheels with a deformable node lattice: driving and crashing. `wiredPole` checks for a cable at a fallen pole |
| `src/wires.h` | 9 | `sync` wipes cables and transformers from a tile when the pole falls. `Kit::Cable::grounded` holds a riser or guy at its foot. Live wires spark until the breaker gives up |
| `src/trains.h` | — | trains of a city pack by the hour of `Env::railHour()`: timetable with its sources, lines traced along the tracks, consists, gates and bell of the level crossings, where traffic waits, the holiday train |
| `src/turf.h` | | blades of grass on lawns within 14 m of the camera (`Turf`): what grows where is asked of the ground by squares of a quarter metre, a few hundred a picture; the painted grass of `FS_SCENE` goes on further out |
| `src/play.h` | - | seats of the playground swings, moving in the wind |
| `src/drivers.h` | 10 | computer drivers (`Pilot`) chasing, fleeing, racing |
| `src/street_life.h` | 11 | the crowd: who is out, where they go, what they do |
| `src/street_talk.inc` | 11 | what people say in a city pack (polite Londoners), in place of the New York lines in `street_life.h` |
| `src/mall_police.inc` | - | In player.h, `Police::mallWatch` handles the guard, damage and calls. `mallDispatch` sends officers to doors and follows the stairs between floors using the matching flight in `Mall::descents` for the arcade, receiving or the Westmount gallery. Responders use the unlocked White Oaks plan even after closing. `mallSearch` follows the route to the last report. `Police::go` walks the stair and holds the doors. |
| `src/police.h` | 12 | wanted stars, officers, roadblocks, helicopter |
| `src/skating.h` | 13 | 120 Hz skateboard simulation and tricks |
| `src/edge.h` | 5b | what lies past the last tile of a city pack: hills and roads that run on, where they come apart into lines, the last line, who may go how far. Its shader half is in `GLSL_COMMON` of `renderer.h` |
| `src/handset_world.h` | 14 | `HandsetWorld::target` and `pose` bring his hand up. The pose, `Snap::phoneLift` and `phoneFold` go into replays and clips. `draw` puts the two halves in his grip and lights his face, `guest` recognises the grip in the ordinary online pose |
| `src/player.h` | 14 | the player on foot, swimming, climbing, fighting, entering vehicles (≈5,200 lines) |
| `src/army.h` | - | what comes for a tank after twenty minutes at five stars: the clock, two armoured vehicles and a tank, and how armour breaks in steps (`Vehicle::beaten`) |
| `src/wildlife.h` | — | geese of the river parks, squirrels, the December lights in Victoria Park, the player and a train; the birds sit behind the pigeons in `Snap::bird` |
| `src/replay.h` | 15 | every tick recorded; Z replays; cameras |
| `src/collection.h` | — | collection day: bags, green bins and blue boxes at the kerb, the two trucks that fetch them and their crews |
| `src/traffic.h` | 16 | road traffic: who appears where, which are real cars, junctions, stopping at a sign even on a short approach (`needsStop`), how far over or under the limit each kind drives in a city pack (`goes()`), slow drivers and learners |
| `src/kerb.h` | 16 | cars at the kerb of a city pack: where there is room (`kerbParks()` in town_lines.h), how many at what hour, what holds a place free |
| `src/buses.h` | 16b | the buses of the timetable: which are near, their way lane by lane, stops, time points, ways over plazas without lanes |
| `src/places.h` | 17 | pickups, lost tapes, stunt jumps, spray shops, stalls |
| `src/karma.h` | 17b | what the town thinks of the player (-100..100, city packs only), the crimes that lower it, his clothes by it |
| `src/person.h` | 17c | the player's own character as twenty small numbers: palettes, how they become a `Look`, reading one from another player. Same table as `PERSON` in `src/player.js` of forestcity-519-server |
| `src/missions.h` | 18 | the twelve jobs and their shared machinery. `Missions::cabFare` sets the taxi fare before bonuses |
| `src/shopping.h` | — | what the shops of a city pack sell at their doors: food, clothes, cars, repairs |
| `src/custom_shop.h` | 22b | the custom shop: its bay on a lot, who is served, the page with the car on a turntable, prices |
| `src/garage.h` | — | real repair garages one drives into (things of type `garage`, built by `src/kit_garage.inc`): opening hours, doors, honest prices. No stolen cars, no crime at their doors |
| `src/deeds.h` | 11c | good deeds: churches, food for the kitchens, an old lady at a crosswalk |
| `src/old86.h` | - | the bell of the old steam engine |
| `src/town_places.h` | — | New York's lists of places re-seated on a city pack's pavements |
| `src/ink.h` | 19 | flat drawing: lettering, icons, plates |
| `src/hud.h` | 20 | everything drawn over the picture during play |
| `src/gps.h` | 20b | the next turn over the round map: read off the lanes of the route that `Chart::routing` finds |
| `src/city_plan.h` | 21 | the whole-city map drawing (M) |
| `src/bank.h` | 21a | the bank: savings and an investment, what a day of the bank is, its page (opened by `Shopping::teller` through `Front::openBank`). Its doors are the bank chains of the pack (`Shopping::bank`, sells `m`); the list in `Bank::all()` is only for the map, made with the script word `bank=-1` |
| `src/homes.h` | 21b | houses for sale: price, listing card, buying, sleeping there, sold signs, where his car waits; moving to any dwelling from the big map (H) |
| `src/work.h` | - | places that give work by the shift: where, open when, what they pay; two a day alone, one in 20 real minutes among others. `Work::Shift::until`, `pay` and `Work::rest` also serve the phone. Only a completed shift at a door sets `worked` |
| `src/casino.h` | 11d | slots, blackjack and roulette in the casino hall, for the money in his pocket |
| `src/handset_route.h` | 11f | `JobMap` keeps the pickup and destination routes for the time estimate and prepares a small street map on the same worker. `ground` and `point` put the streets, the driver and the second drop on the map |
| `src/gigs.h` | 11f | the phone (T): driving people and delivering for the apps CANOE and CHIPMUNK. Offers from the pack's doors by hour and weather, stars, goods that cool and break. `Gigs::price` pays both apps per estimated real minute through the last stop. `tipFor` serves `paid` and the scripted samples in `gigrow`. A trip taken is the job `Missions::GIG` |
| `src/gig_offers.inc` | 11f | Inside Gigs. `fill` builds one choice at a time through `seek`, `clearChoices` discards stale routes. `variety` sets terms, `special` names them, `allowance` adjusts time, `total`, `metres`, `seconds` and `estimate` count both stops. `placesOnPage` and `nextRank` follow the saved rating. `browsing` and `showBids` handle the list. `selectBid` hands a whole trip to the cover or straight to `accept`. `Customer` keeps a five-star customer for a personal request. Script word `gigstars` sets the rating. `giglog` prints choices and results |
| `src/trades.h` | 11i | work with working vehicles (`Missions::TRADE`): trucking from dock to dock with coupling by hand; `trades_plough.inc` the city's truck, snow or water; `trades_tow.inc` the tow truck, deck and winch; `trades_repo.inc` repossession, a rank of towing; `trades_bins.inc` the garbage round, with what `collection.h` has laid out. Places at docks and waiting vehicles: `trades_places.inc`, found by the script word `docks`. Tests: `linux/trades.inc` |
| `src/fire.h` | 11i2 | fires: `Fires` keeps what burns (hot points with fuel under them), water, the hose and monitor of the player, and the engine with crew that comes to burning cars and bad crashes. All of it lives in one game only. Online others see truck, lamps and water, because `Vehicle::jet` and `used` travel in `VehS::ex`. `fx_hose.inc` makes the stream from those numbers, in replays too. The job: `trades_fire.inc`. Stations: rows `VK_PUMPER` in `trades_places.inc`, found by the script word `halls`. Tests: `linux/fire.inc` |
| `src/riding.h` | 11g | taking the bus: waiting, paying, seat, bell, doors, skipping ahead; the others on board. `Riding::busName` wraps names on the sign at the stop and on the phone |
| `src/bus_page.h` | 11h | routes, stops and next buses on the map (T), how to get somewhere by bus, the rows on the phone |
| `src/stories.h` | 11i | stories in chapters: the table they are written in, the steps, people and cars that stand about, memory in the save, the page STORIES, the marker. A running chapter is the job `Missions::STORY`. Guide: [stories](stories.md) |
| `src/tales.inc`, `src/tale_*.h` | - | the stories themselves, a file each. `tale_oval.h` (Lefts Only) also holds laps behind and against number 8, and who brings his race car to the shed; hands for testing it: `linux/tale_oval.inc` |
| `src/plays.h` | 11j | small games on a panel for a step of a story (`play()`): memory, two coins by ear, a stove, seats, a seam, quiz, slips, a stone, humidity, sitting still, follow spot, laser tag, tent ropes, a cut, a grill, trays, two prints. Keys through `playKeys` in `missions.h` |
| `src/mall_work.h` | - | `Missions::MALL`, through `mallShift` and `mallOff`. `MallWork::init`, `start` and `offer` put jobs on the map and at the desk, kitchen and dock. `step` runs them with `Plays::tick`, `off` ends them. `wage` and `paid` share `Work::unavailable` and `clockOut` with the other shifts. `place` and `bag` describe the search, `write` and `draw` keep the objects in replays. |
| `src/mall_arcade.h`, `src/mall_redline.inc`, `src/mall_orbit.inc` | - | At High Score, `HighScore::step` finds the machine, `coin` starts a run and `keys` takes control with the casino pad layout. `Game::doing` sets `cabinet` for continuous steering in pads.h. `atCabinet` keeps phone offers away. `finish` updates the record. `write` seats the driver and puts hands on the controls for replays and other players. `film` frames the glass for `draw`. `Redline::drive` runs the traffic and scores the passes. Its `sunset`, `point`, `track` and `car` draw the road. `Orbit::fly` moves the ship between rings. `at` places each `rock` and fuel `cell` around the `planet` for `draw`. The cabinet screens in renderer.h animate when idle. `Saves::marks`, `take` and `apply` in front.h keep the records in the cabinet row of SaveData. The script word `mallpeople` also reports a run in progress. |
| `src/observatory.h` | 11k | the Hume Cronyn Observatory: dome, slit, finder, eyepiece, and the evening's three things out of `heavens()` |
| `src/tale_locals.h` | - | one small task for each local business, switched off on request. In The Short Pencil, `shopkeeper` dresses Len at the counter. The task uses Humid and `keepDry` for the trip back to Frank. `bleachers`, `scorebook` and `backAtGate` stage the last scene at Labatt Park. In stories.h `Step::onBench` selects a seated talk. In missions.h `Missions::onBench` selects `benchPose` for the game snapshot and `benchView` for the camera. See [locals](locals.md) |
| `src/tale_oak.h`, `src/stray.h` | - | OAK STREET: beside its table the snow that is pushed off a drive, the street without current (`Renderer::outage`), the closed street, somebody who follows him through a house; a dog off the leash (`Stray`: gait, sitting, sniffing, barking), for any story |
| `src/carvings.h` | 11e | the line each carving and animal of `kit_odd.inc` says to a player on foot |
| `src/remember.h` | 11g | the line of each place of `kit_remember.inc` for a player on foot; the party in the pit is `posts()` in `street_life.h`, its fire kind 7 of `World::emit`, its cars `Spot::pit` |
| `src/parts.h` | - | switches of the newest parts: load limit, wares, cards, fair, coach, freight cars |
| `src/cards.h` | 11h | forty cards of London in red tins at the places they show: riddles, which only at night or in snow, the sets and the gear they give, the pictures as short lines of shapes. Where a tin really lies: script word `cards=-1` |
| `src/rails.h` | 16e | riding trains: a coach at the station, a day away and back; the ladder and roof of a freight car, bridges to duck under, jumping off; the railway watch. The mode is `PM_RIDE` as on the bus, `gRail` in `trains.h` says which car |
| `src/fair.h` | 11i | the Western Fair in its ten days of September: wheel, three games, food, visitors, lamps, and how all of it looks |
| `src/racing.h` | 16d | the speedway: race nights (time trial, heat, feature, flags, pace car), drivers of the game, open laps with a clock, purse, lamps, crowd, starter |
| `src/stock.h` | - | the twenty stock cars: number, colours, driver, board, skill; body in `src/car_stock.inc` |
| `src/sports.h` | 11i | games he plays himself (`PM_SPORT`, alone only): hooks into player, camera and picture, partners, bets, ladders of rivals, rematches, own recording of ball and partners for the replay. Script word `sport` |
| `src/sport_ice.h`, `src/sport_sled.h`, `src/sport_hoops.h`, `src/sport_tennis.h`, `src/sport_fish.h`, `src/sport_disc.h` | 11i | one game each: skating and shinny, tobogganing, basketball, tennis, fishing, disc golf |
| `src/sports_all.h` | 11i | the list of them, fishing places, their markers, figures for tests |
| `src/burgle.h`, `src/burgle_*.inc` | 21c | break-ins, alone only: trying any door and what stops him there (`burgle_lines.inc`), some thirty places that stand empty and how each is found (`burgle_places.inc`: only hints, the place is looked for by what stands near them), the tasks at door, window and lock, noise and who hears it, alarm, dog, what is carried out and what it weighs, the invented pawnbroker (`burgle_pawn.inc`), the night watch as a job (`burgle_guard.inc`, `burgle_watch.inc`), and all that is drawn (`burgle_draw.inc`). Which houses for sale are locked at night: `Kit::homeVacant`. Script words: `linux/burgle.inc` |
| `src/dens.h` | - | the rooms behind doors the map does not have: warehouse, shop, storage unit, freight car. One stands at a time inside the real walls (`Burgle::stand`), whose solids sink until he leaves |
| `src/saves.h` | 22 | the saved games: five places alone, the copy of the game online, the options, what is kept when something gives way. One game in place of another is `Game::load`, into the shared world and back `Game::come`, `Game::home` |
| `src/wire.h` | 25 | WebSocket client on its own thread; TLS from the system's libssl by dlopen; `Web`, plain HTTPS questions to the website (`GRIDLOCK_SITE` names another, plain http only on 127.0.0.1); `Secret` for passwords |
| `src/net.h` | 26 | multiplayer: other players and their cars, shared wreckage, chat, sign-in, London's own date and hour, and the game online of the account: which copy of it is the newest (`choose`, `mine`), starting over. Bytes match `src/protocol.js` in forestcity-519-server; `GRIDLOCK_SERVER` names another server |
| `src/clips.h` | 27 | saving clips: copying the recording (`ClipTape`), the job for the second program, its queue, when to hint. With `src/qr.h` (QR codes) and `src/phone.h` (the page a phone on the wifi gets) |
| `src/clip_page.h` | 27 | the page CLIPS: list, cut, send, delete, and the note in the corner |
| `src/games_page.h` | - | the page SAVED GAMES |
| `src/stamp_art.inc` | - | `Stamps::print` has the text and art, `picture` draws a stamp, `show` waits for a free corner of the HUD |
| `src/things_page.h` | - | the page GEAR (I on foot, or the menu): what is on him, with him and at home, swapping, the album of cards and the stamp book (`book`, `horizon`). Script words `things` and `book` in `linux/play.inc` |
| `src/person_page.h` | - | the page CHARACTER: its rows, and the person beside them in a studio high over the town |
| `src/account.h` | 26b | creating an account and signing in inside the game: pages, typing, the website's API; hands its session to the server of the worlds. To try it: `dev/site.js` in forestcity-519-server |
| `src/friends.h` | 26c | contacts and texts on the phone and under Multiplayer, trading numbers beside another player (E, T). The server keeps it all, `src/friends.js` in forestcity-519-server |
| `src/update.h` | 29 | the game updates itself: feed, download, signature (`src/sign/`: TweetNaCl and BLAKE2b, both public domain), unpacking, and the exchange that may be cut off at any moment. Tests: `tools/update_test.py`. Releases: `scripts/README.md`. `GRIDLOCK_UPDATES` names a feed on 127.0.0.1 |
| `src/speed.h` | 30b | how fast the pictures come, in all and by dark, rain, highway, inside a car, crowd; the machine; the diary, a short log in fixed words |
| `src/jpeg.h` | - | a small jpg writer |
| `src/trouble.h` | 30c | "something is wrong here" (key 0, View and Menu, pause page): picture without names of others (`Ink::blank`, `Front::unnamed`), his words, facts, the page |
| `src/report.h` | 30 | consent (`asks`, `choose`), what waits to be sent and the sending of crash reports, speed and his own words; shapes are checked by `src/inbox.js` in forestcity-519-server. Crash reports: what is written while the program dies, how a start that never reached the title is told from one that was closed, sending at the next start. Names for the addresses: `tools/crash_names.py`; the server's half is `src/reports.js` in forestcity-519-server. Its handler may use only calls that are safe in a dying program |
| `src/beam.h` | - | a secret, told nowhere a player reads: Control+Shift+T on the map (Shift+T for who has every card and tape, `Cards::whole`; only he is told) arms the next click, and he dissolves in light and stands there, with what he drives. When not (`why`), how a place is found (`foot`, `wheels`), the light; the leap itself is `Game::beamed`. Test: `linux/beam.inc` |
| `src/firsts.inc` | - | `Stamps::remember` credits older saves, `step` checks the player and weather, `road` samples the nearest lane and signals, `policeAbove` checks the span. One-off events call `stamps.earn` where they happen. `streets`, `street` and `streetBits` count named streets once per book and record them four to a digit |
| `src/handset.h` | 23 | the folding phone in the game (T). `Handset::step` raises and opens it, `draw` places its body and hinge, `cover` shows an offer, `desktop` draws the apps over `london`, `keys` and `over` select them. `Gigs::open` and `page` handle the choices, including lists from the trades. T closes every phone list. Arrows or pad cross choose and E or A selects while movement stays free. `active` includes incoming offers. Only `choosing` takes the mouse and pad for an open page or bus list, where `Missions::gigIdle` holds back offers. `home`, `timetable`, `onJob` and `first` track pages and scrolling. `body`, `lens`, `rail` and `hinge` draw the case. `c`, `status`, `sky`, `badge`, `icon`, `footer` and `list` draw the screen, including the Wallet. `Hud::strip` follows the offer, selection and typing controls |
| `src/handset_bus.inc` | 23 | Inside Handset. `buses` shows departures from `BusPage::close` and opens a stop on the map. `lineBadge` uses the map colours, `until` counts down. `nextStop` on the cover, `stops` for the choices at the pole and aboard (`ridingList`, `fromStop`, `stopCount`). The bell, doors and skipping ahead stay in `Riding` |
| `src/handset_contacts.inc` | 23 | `message` and `request` light the cover for a `preview`. `Gigs::inBook` keeps a conversation open when a trip ends. `contacts`, `portrait`, `bubbles` and `bookKeys` use the same contacts, texts and actions as Multiplayer (`Friends::rows`, `steer`). `inbox` in linux/play.inc gives a sample exchange off line |
| `src/handset_local.inc` | 23 | London texts in Contacts. `Handset::post` waits for quiet between jobs. `nextText` draws on a paid trip, a completed shift or `thanks` for a finished story. `loadMail` restores those story notes and clears temporary contacts when a game loads. `openBook`, `tabs`, `playersWaiting` and `directory` separate multiplayer from `localTexts`. `answer` labels the action for `reply`, including pinning the door or opening a new comparison with the same customer first. Script word `mail` in linux/play.inc advances the wait and logs the result |
| `src/handset_stories.inc` | 23 | Inside Handset. `caller` and `callingStory` read the speaker from `Dash::Line`, `call` draws the outside display. `library` shows the current `chapter` or the `shelf` from `fromStory`. `openStories` and `pickStory` use the order and choices of `Stories::rows` and `steer` |
| `src/handset_jobs.inc` | 23 | The two job apps inside Handset. `offer` on the cover, `offers` for comparison, `trip` on the tall screen with a second question before cancelling, `route` draws their map with `stroke`, `street` takes the name before the district and `Riding::busName` wraps it at a fixed height, `rating` shows the stars and `colour` picks the app colours |
| `src/front.h` | 23 | title flight, pause menu, options (`GRIDLOCK_SEASON`), `Tally::step` and `Front::figures` / `stats` for time, travel and records |
| `src/game.h` | 24 | game loop |
| `src/film.h` | 28 | the game started a second time (`GRIDLOCK_CLIP`, a job file) to film a `ClipTape` off screen, sound included, through ffmpeg; framing for upright pictures. Linux only. A new field that a replay reads from outside the `Snap` has to go into `ClipTape` too, and so do the ads that hung (`ClipTape::Hung`): the film is never online |
| `src/window_mac.h` | — | Cocoa through the Objective-C runtime (macOS only) |

## World kit pieces (`src/kit_*.inc`, included inside `struct Kit`)

| File | Builds |
|---|---|
| `kit_props.inc` | street furniture; bags, blue box, green bin and can of collection day (`Kit::townCollection()` in `kit_town.inc`) |
| `kit_fences.inc` | `townFences` fits the lines of TownTile to the grade with `yardSpan` and swings `yardGate` leaves clear of openings. `yardKind` selects a prototype. `yardPanel` builds it with `yardPost`, `yardTimber`, `yardBoards`, `yardBars`, `yardWire` and `yardHardware`. `isFence` in world_kit.h puts bays, leaves and end posts into the same wood meshes. `Kit::stand` and `World::place` use the same width and rise. |
| `kit_trees.inc` | trees of a city pack, near and far: a form for each kind of prop, limbs, boughs; `World::woodMesh` leaves out boughs in walls, wires and over roads; their pictures are layers 7 to 10 of `Renderer::makeLeaves` |
| `kit_vehicles.inc` | vehicle meshes, parked and moving |
| `kit_buildings.inc` | façades and shop windows |
| `kit_party_block.inc`, `kit_party_surroundings.inc` | the block-party street and its surroundings, including the pin heights for zero, one and two crossarms on hydro poles |
| `kit_city.inc` | ordinary blocks: streets, sidewalks, lots, buildings, near and far versions |
| `kit_west_side.inc`, `kit_east_side.inc` | Manhattan landmarks and Central Park |
| `kit_river_bridge.inc` | the river, the bridge |
| `kit_jersey.inc` | New Jersey terrain and roads |
| `kit_grid.inc` | `townGrid` builds transmission towers, spans and substations, near and far. `gridBase` and `gridSag` give heights for the cables and tree clearance |
| `kit_town.inc` | one tile of a city pack including roads, walks across widened bridges (`townDeck`), marked crossings over streets and parking aisles (`townCrosswalk` and `townPaint`), lamp posts with red banners and the shared upper floors of shop rows. `townFurniture` and `townStop` keep hydro supports at stops. `poleBase` measures the foot on raised roads and railway banks. `wirePost` and `wireFoot` locate supports across tile boundaries, `farWires` and `farPole` keep the run in view past the detail cutoff. `townWires` finds the pins, uses `crossarms` to hang the lines and attaches risers, stays and house services |
| `kit_yards.inc` | before the houses of a city pack: finding the driveway each has and keeping parking spaces clear of walls (`houseDrive`, cars on them: `Traffic::driveways`), shrubs, hedges and beds along the front |
| `kit_docks.inc` | truck yards: worn asphalt or concrete bays round plants (`yardAt`), and at the places of `trades_places.inc` roller doors with numbers, bumpers, painted bays, tyre and oil marks |
| `kit_styles.inc` | houses by the part of town they stand in: kinds of houses are data ("houses" in the city's JSON, keys in its top comment), storeys, roofs, garage, door and drive are each house's own (`TownHouse::plan`). For repeated townhouse doors, `homeUnitDrive` checks the pavement before drawing a garage. Without a plan a house is drawn by `townHouse()` and `townOldHouse()` as before |
| `kit_house_parts.inc` | what those houses are made of close by: holes in the wall with sashes, doors and garage doors in them (whole again from afar, `Vtx::lod`), gutters, porches and what stands on them, meters, coolers, bins, ivy, paths, drives, pumpkins and strings of light by the date (`homeTime()`) |
| `kit_signs.inc` | road signs of Ontario: faces, one kind of prop for all, where they stand; those on the city's own map come through `tools/city_signs.py` |
| `kit_fronts.inc` | known shop fronts in a city pack ("fronts" in its JSON, by name on the board); its top comment lists the keys |
| `kit_landmarks.inc` | known buildings and street features including patios and park gates. The top comment lists building keys |
| `kit_plant.inc` | gate and water tower, and the keys of things a city's file can place: `vehicle` (tank, lav), `map` (name on the big map), `say` (a line on coming near) |
| `kit_baracoa.inc` | `townBaracoa` in townBuilding replaces the generic front at 173 Wharncliffe South. `baracoaBoard` draws the shop and roadside signs, `baracoaRoof` the dormers, `baracoaPorch` the enclosed porch and old front wall, `baracoaStore` the shop and cabinet, `baracoaErie` the south wall and planting. In linux/malls.inc `mallRun` accepts `footrun` for paths in world coordinates. |
| `kit_sherwood.inc` | `townPlaza` in kit_plazas.inc matches the street doors to `townSherwood`. `sherwoodEntry` builds the charcoal portals beside the grocery, optical and library. |
| `kit_plazas.inc`, `kit_argyle.inc` | `plazaRows` matches older Argyle boards to the trading names. `plazaWalk` follows the lot grade and `plazaWindow` uses the trade and hours from the pack. `townArgyle` in townBuilding puts the stepped entrances along the outdoor strip at Dundas and Clarke. |
| `kit_citi.inc` | `citiHall` places the library frontage, floor bands, directory and `citiPalm`. `citiArcade`, `citiLanding` and `citiLantern` make the galleries and octagonal skylight over `citiStair`. `citiPassage` fits out the two diagonal entrance halls. `citiVacant` closes unused bays. `citiPorch` and `citiOutside` meet the two street grades. In `townBuilding`, `citiSouth` adds the glass front on Wellington south of King. |
| `kit_cherry.inc` | `cherryHall` places the tables, kiosk and `cherryMural`. `cherryLibrary` fits out the reading room. `cherryEnds` adds the two ceiling features, benches and produce stand. `cherryOutside` and `cherryPorch` build the street fronts and arched entrances. |
| `kit_west.inc` | `westHall` builds the coffee court, colonnade and living wall. `westBrick`, `westPorch` and `westOutside` build the entrances and street fronts. The peaked glazing uses `mallVault` in kit_mall_roof.inc. `PR_CAFE` in world_kit.h gives the smaller court its round tables. `Mall::Staff` in malls.h puts the security shift and lost bags on this floor. `Mall::open` keeps separate coffee hours for the till, grille and server. |
| `kit_mall_gallery.inc` | `mallGallery` puts in stairs and paired escalators. `mallRail` frames the openings in the balcony. `mallTreads` draws both moving flights at the pace of `Mall::belt` using the replay clock. |
| `kit_white_outside.inc` | `whiteOutside` faces the walls at White Oaks. `whiteEast` builds the Wellington entrance and patio, `whiteGlass` the shop windows and `whiteBed` the raised flower beds. `whitePlaza` and `whiteOval` shape the forecourt and seating islands along the drop-off lane. `whiteHome` and `whiteHomeDoor` face the furniture store on Wellington and the south lot. `whiteWest` builds the southwest and garage entrances. The snack counter has its own hours in `Mall::open` and a roller grill in `mallKitchen`. On Bradley Avenue `whiteBradley` and `whiteTower` frame the public entrance, `whiteMarket` and `whiteMarketDoor` face the north anchor. `whiteSteps` meets the lowered south driveway, `whiteSouth` builds the gable and `whiteCarling` the poster wall. `Plaza::inLot` locates the parking and loading bays. `Mall::approach` in malls.h keeps fences and trees off the paved entrance. |
| `kit_mason_bank.inc` | `masonBank` builds the retaining walls and beds in `masonGarden`, both walks with `evergreen`, `masonBench` and `masonFence`, and `masonSteps` down beside the restaurant. |
| `kit_mason_outside.inc` | `masonBrick` and `masonOutside` face the anchor walls. `masonPorch` frames the six street doors. `masonMarquee` builds the cinema canopy and `masonArcade` wraps the corner of the entertainment wing. |
| `kit_mason_cinema.inc` | `masonCinema` builds the lobby, popcorn counters and ticket kiosks. `masonScreen` makes the stepped aisles and seats. The moving picture on the screen comes from the M_INDOOR shader. |
| `kit_mason_games.inc` | `masonGames` fits the corner lobby, arcade, restaurant, billiards and stage at Masonville. |
| `kit_mason_service.inc` | `masonService` fits out receiving, the roof stair, the cart route and Guest Services. `Mall::courtOffset` in malls.h places shift props and the delivery point along the diagonal of the dining room. |
| `kit_mason_store.inc` | `masonStore` fits out the shared department store and its checkouts at the south end. |
| `kit_mason.inc` | `masonHall` puts the columns, lights, seating and plants along the two levels of the gallery. `masonDining` fits the seating area between the counters. `masonGuide` hangs the direction signs. `masonLanding` faces the escalator in stone and wood. |
| `kit_mall_special.inc` | `mallRestaurant` sets tables and a kitchen behind the windows. `mallSports` displays winter gear. `mallComputers` sets out laptops and monitors. `mallShowroom` dresses the bay for a sedan from the parking spots in `Traffic`. |
| `kit_mall_roof.inc` | `mallRoof` cuts openings for stairs and skylights. `mallVault` builds the lanterns and the curved trusses, `mallAir` the raised decks, ducts, vents and solid cover, `mallFlight` the stairs between decks. `Deck::turn` aligns each anchor roof with its own walls. In `mallAir`, `plant` sets equipment on the matching deck. |
| `kit_mall_service.inc` | `mallStair` reaches the roof through the opening cut by `mallRoof`. `mallPallet` and `whiteService` furnish receiving. `mallHiring` posts vacancies. |
| `kit_mall_menu.inc` | `mallMenu` fits the light boxes and wall finish to each counter. `mallDish` illustrates the order on the menu. |
| `kit_mall_goods.inc` | `mallShelf` builds the different trades’ displays. `mallPoster` and `mallSides` dress walls and shop interiors. `mallChair` makes the barber stations. `mallAmenity` makes a directory from the surveyed bays, cash machines and waste stations. |
| `kit_white_sport.inc` | At White Oaks `whiteSport` fits the sports anchor and counter to the bend in the hall. `whiteRunners` builds the shoe wall. The winter gear comes from `mallSports`. `whiteSportGlass` places the windows beside the entrance on the square. `whiteCycle`, `whiteBikes` and `whiteTeam` stock the racing and team aisles. |
| `kit_white_home.inc` | `whiteFurniture` sets the ceiling, snack tables and checkouts at White Oaks. `whiteRoom` uses `whiteRooms` in mall_white.inc for the displays. `whitePacks` lays out numbered warehouse bays, `whitePickup` supplies the service hall and pickup area, `whiteBistro` furnishes the snack bar. |
| `kit_white_market.inc` | `whiteMarket` places the checkouts, overhead lights, `marketCoolers` and `marketBin` beneath the signs at White Oaks. `whiteAisles` in mall_white.inc is the shelf and sign plan. `marketRoom` keeps the early opening for the crowd and guard. `mallCartons` builds the breakable shelves. `cartonFace` sets the number of packages per row for the indoor finish in renderer.h. `WhiteAisle::print` selects the product and colour through the shelf tag in world_stream.h and DebS::kit for fallen shelves in crash.h. |
| `kit_malls.inc` | `townMall` in place of the shell in `townStands`. `mallDoor`, `mallWall`, `mallBay`, `whiteWave` and `mallHall` build the interior under `mallRoof`. `insideMall` selects the finish for M_INDOOR. `mallGoods`, `mallProp`, `mallPlants`, `mallCounter`, `mallKitchen`, `mallWindow` and `mallGrille` furnish them. Numbers for fallen fixtures in replays use `DebS::fixture` and `prop`. |
| `kit_casino.inc` | the casino's hall: where each machine and table stands (also for `casino.h`), carpet, bar, lounge |
| `kit_rail.inc` | railways: track, banks, plate bridges, level crossings, the low bridge on Talbot Street with its signs |
| `kit_under.inc` | walls, railings, lid, piers and lamps of the cuts of `src/underpass.h`; `townBore()`: the cutting of a railway, and walls between two streets |
| `kit_church.inc` | churches to walk into: plan (doors, room), cutting them out of the outside, benches, altar, glass; keeps hedges off their doors |
| `kit_ground.inc` | ground floor and sign of any shop in a city pack: where doors and windows are, recess, arches, boards, letters, hanging signs, marquee; values come from the front or from a common look ("looks" in its JSON). Top comment lists the keys |
| `kit_parts.inc` | parts one front may take by a key, wall, sign and pavement: window heads, corner stones, stairs, balconies, emblems, second lines, flags, tubs, patios, folding gates, painted murals. Top comment lists the keys and the typefaces |
| `kit_wear.inc` | what age and use put on street walls: `piercedWall()` and `sashWindow()` (holes with depth), `stained()` (dirt by the roughness of a corner, brick and stone only), `plainFront()` (a house of its own for every bay of a row nobody described), gear on fronts, doors, backs and roofs, `shopGlass()` (which hours a shop is lit) |
| `kit_shops.inc` | city-pack shop names over doors; in winter plough banks and the packed snow of side streets |
| `kit_play.inc` | playgrounds (pit, kerb, tower with slides, swings and small things) and skate parks (banks, quarters, ledges, stairs, bowls), out of the lists `tools/city_play.py` leaves in the pack; things on measured grounds (`townYard`) |
| `kit_sports.inc` | ice, boards, baskets, court lines, the jump on the hill, disc golf baskets and tees, the tennis domes with their halls, out of `src/grounds.h` |
| `kit_ads.inc` | billboards: wooden frame, steel mast, screen; where they stand is `cities/<name>.boards.json` |
| `kit_wreck.inc` | holes in walls and heaps of rubble |
| `kit_roadside.inc` | signs over the 401 and before it, high masts, noise walls out of surveyed fences, road works on Wellington, the signal bridge at Hale, bare walls of big stores, halls of other faiths |
| `kit_highway.inc` | beside the lanes of the 401, 402 and ramps: concrete wall in the middle, rumble strips, gravel past the hard shoulder, steel rails where the land falls away and before sign posts |
| `kit_dead_end.inc` | dead end and road closed signs, drums and barricades where a road leaves the map |
| `kit_homes.inc` | houses for sale to walk into: plan of the rooms, walls, stairs, furniture, the sign on the lawn |
| `kit_odd.inc` | what only Londoners know: Hamilton Road tree trunk carvings, metal rhino, sea lion, metal trees, bicycle on a bus shelter, beaver fence; `Clay` skins smoothly joined lumps |
| `kit_remember.inc` | places Londoners remember: ball field of Labatt Park, drive-in sign and screens, periscope, posters, ghost signs, plaque, fire ring in the old pit; `pasts()` is the list with what is read there and what people nearby say; `pitParty()`, `clubNight()` say when. Sources and guesses: [remembered places](remembered-places.md) |
| `kit_fair.inc` | the fair's days, hours, ground plan and signs, and its solids, which `World::fair` sinks out of the world for the rest of the year |
| `kit_speedway.inc` | walls, fence, stands, pits, masts, boards and paint of the speedway |
| `kit_water.inc` | the water places of `water.h` and Engine 86, in real heights; what moves on them is `src/fx_water.inc`, included inside `struct Fx` |

## Platform layer

- macOS: system frameworks, included in `gridlock.cpp`; window in
  `src/window_mac.h`.
- Linux: `linux/port.h` declares stand-ins for the Apple calls the game makes;
  `paint.cpp` (Core Graphics/Core Text on Cairo and FreeType), `sound.cpp`
  (ALSA), `screen.cpp` (X11, GLX, XInput2), `window.inc` (replaces the Cocoa
  window), `play.inc` (scripted takes for `GRIDLOCK_SHOTS`; `stampWord` in `stamps.inc` for `book`, `first` and `figures`, phone tests with `handset`, `phonecheck` (sample the replay, check the grip, time drawing, test a clip in memory and log input), `mouse` for buttons through `Held::set` and wheel notches, `storycall`, `busseat`, `buspole`, `navup`, `navdown`, `navleft`, `navright`, `touch`, `back` and `plug=4` for a pad without a device, the lines for the buses: `buses.inc`, for the speedway: `speedway.inc`, for guns and the army: `army.inc`, for the stories: `tales.inc`, `oak.inc`; the word `malls`, `mallWalk` and `mallFloor` in `malls.inc` check routes through the shops and halls using loaded solids. `mallFixtures` checks that damage reports identify a single fixture across both floors. `mallPeople` checks food court seats and trays and counts the crowd, broken fixtures and responding officers for `mallpeople` and `mallalarm` tests their flight. `mallbag` goes to the lost bag on the security shift. `mallRun` for `mallrun` steers on foot through survey points. `malllevel` starts on a selected storey. `padtest` feeds a script’s buttons and sticks to `Pads::readPads` without a kernel device. The word `letters`, shops whose name cannot be read: `letters.inc`; the words for banks: `banks.inc`; `linewalk` builds the whole city and checks supports, guy anchors, crossings, eave contact and clearance over tracks and streets, and samples trimmed trees, `linecheck` counts cables, triangles and missing supports after streaming, `pole` knocks one over, the word `listen`, sound as WAV files with the parts apart: `listen.inc`; break-ins: `burgle.inc`), `backing.inc` (its test of cars passing through each other). Fonts in
  `linux/fonts`.
  City checks in `linux/stroll.inc` inside `Take` include `knees` (walks with changes of pace), `swimAcross`
  (`bridge=-1`, both ways at every bridge), `streets` (`streets=1`, signs,
  crossings, bars and bus lanes), `driveEnds` (`streets=2`, drives against walls, grass before garage doors including townhouses)
  and `streetTraffic` (span of `streets=3`, who stops and who uses the red lanes).
- Windows: `linux/port.h`, `paint.cpp`, `window.inc` and `play.inc` as well, with
  `windows/screen.cpp` (Win32, WGL, raw mouse), `sound.cpp` (WASAPI), `posix.cpp`
  and `include/` (the POSIX calls the game makes; files and sockets told apart by
  linker `--wrap`), `gl.h` (list of newer OpenGL calls: add one here when the
  linker misses it). `PORTED` is defined on Linux and Windows.
- TLS: OpenSSL at run time on Linux and Windows, Secure Transport on a Mac
  (`src/wire.h`).
- `GAME_TEST` leaves out the window layer entirely.

- Installers: `windows/setup.nsi` (Windows setup, NSIS), `scripts/dmg.py` (window of the
  Mac disk image), their pictures from `tools/setup_art.py`; tests `tools/setup_test.py`
  (Windows, wine) and `tools/dmg_test.sh` (Mac).

## City tools and data

| Path | Role |
|---|---|
| `tools/city_fetch.py` | download OpenStreetMap data into `citydata/<name>/` |
| `tools/city_open.py` | fetch a city's own open-data layers (ArcGIS) |
| `tools/city_levels.py` | heights of street and track at railway bridges, and of walls between streets, out of the federal lidar model, once, into `tools/cities/<name>.levels.json`; the baker takes both from there |
| `tools/city_hills.py` | heights of land and water from a city's contour lines, bridge approaches meeting the ground at junctions in `decks`, used by the baker |
| `tools/city_rail.py` | heights of the railway tracks, their banks, bridges and crossings, used by the baker |
| `tools/city_under.py` | streets mapped as tunnels under a track: the cut they go down in; tracks mapped as tunnels under a street (`Bore`): the cutting, and the street raised over it; banks between two streets that a wall holds (`Wall`, "walls" in the city's file). Used by the baker |
| `tools/sound_check.py` | measures the takes of the word `listen`: dBA, L10, L90, octaves, clipping, clicks, repeats |
| `tools/sound_bake.py`, `tools/sounds.json` | cuts and cleans recordings (CC0 only, checked against the licence list of FSD50K) into `cities/world.sounds`; the makers go to `cities/SOUNDS.md`. One dog or one pair of shoes per voice |
| `tools/voice_bake.py`, `tools/voices.json`, `tools/voices_lines.py` | has the lines of `street_talk.inc` spoken by ElevenLabs (`make`, the owner's key and money: only what is missing) and packs them (`pack`). A changed line has to be made anew or it is silent. Paid clips are kept outside git |
| `tools/tour.py` | the fixed tour for frame times and pictures: `times`, `pictures`, `parts`, `half`, then `table`, `passes`, `work`, `hitches` |
| `tools/sky_check.py`, `tools/sky_check.cpp` | compares `src/heaven.h` with JPL Horizons and the US Naval Observatory: places at five dates, rise and set, two eclipses |
| `tools/sky_data.py` | writes `src/heaven_data.inc` from the published tables it names |
| `tools/city_roads.py` | widths, lanes, medians and islands out of a city's own outline of the asphalt, used by the baker |
| `tools/city_cross.py` | lanes at crossings: cuts the approach to a signal off as a road of its own with the lane to turn left from, puts in what was read off photographs, signals only the city lists; used by the baker |
| `tools/city_bikes.py` | bicycle lanes from the city's own list (`fetch` renews it): which roads have one, how wide, green or white, posts or kerb; tracks behind the kerb where the map has their path. Goes into the pack as the text line `bikes=`, which older readers pass over |
| `tools/city_aerial.py` | lays the city's aerial photographs beside pictures of the game from above ("top" in `linux/window.inc`), and compares the readings with the pack |
| `tools/city_bus.py` | bus lines and their stops from an open transit schedule (GTFS), used by the baker |
| `tools/city_transit.py` | the city's real buses out of the agency's open schedule (GTFS): every route and branch with its streets, stops with name and number, all trips by day; writes `cities/<name>.bus` beside the pack. Belongs to one bake: run it again after each (city_bake.py does) and for a new schedule. What does not fit: `tools/cities/<name>.bus.txt` |
| `tools/bus_check.py` | compares that file with the schedule: every trip of every day, every way against the agency's line |
| `tools/city_places.py` | businesses from Overture Maps that OpenStreetMap lacks, used by the baker |
| `tools/city_fronts.py` | `cut` gives each described front a house of its own and uses `entry_wall` to place a door, including a `sideentry` on the finished outline |
| `tools/city_shops.py` | shop names and invented chain names, used by the baker |
| `tools/city_hours.py` | opening hours of shops: reads `opening_hours` of the map into the weeks of the pack, the last part of a tile; run alone it tests itself |
| `tools/city_signs.py` | turns the city's own road signs to their roads, used by the baker or alone. `Pack` reads roads, tracks and elevated track sections for editing tiles in place |
| `tools/city_turns.py` | turns that are not allowed, from OpenStreetMap, into the pack (`noturn=`); traffic and GPS have no lane for them |
| `tools/city_walks.py` | surveyed sidewalks, crossings and openings in islands for the baker. `along_kerb` keeps walks beside widened roads. `kerb_walks` covers streets that moved under construction, including their bridges. Lines `walk=` and `ramp=` of the pack |
| `tools/city_walk.py` | walks every sidewalk, path, crossing, median and curb of a pack, with `linux/stroll.inc` (words `sidewalks`, `walknet`); tables and lists of pictures, see [streets](streets.md) |
| `tools/city_patch.py` | bakes some tiles, or all, into a pack that is there |
| `tools/city_paths.py` | bicycle paths and trails for both maps, lines `path=` |
| `tools/radio_test.py` | four seconds of every real station with a given program, as the game asks for them; GitHub runs it on a Mac and on Windows |
| `tools/city_fences.py`, `tools/city_fence_check.py` | `put` reads the fence block of an existing pack and writes a copy. `contacts` and `join` bring ends together, `finishes` picks materials, `crossings`, `buildings` and `trim` clear paving and walls. `prune` removes loose pieces. `gaps` finds facing ends for `entrances`. `openings` tests both swings of `leaves`. `check` compares runs, loose ends, widths, paving and wall contacts. Both city_bake and city_patch finish fences before signs. `populated` skips missing tiles in a sample bake. For a patch, `read` includes raw lines in the surrounding `neighbourhood` and `write` replaces only patched tiles. |
| `tools/city_wires.py` | `put` runs the survey rebuild for full and partial bakes or on an existing pack. Without a survey it extends the rows between lit poles. Pack geometry for checks and siting poles in `footprints`, `crossings` and `ground` |
| `tools/city_wire_check.py` | `check` walks all spans and poles of a pack, `gaps` finds breaks in rows, `priority` orders the optional CSV by area and traffic volume |
| `tools/city_feeds.py` | `survey` reads the lighting circuits, `network` builds distribution and places transformers, `put` rewrites the wires in a pack |
| `tools/city_poles.py` | `Streets` checks the actual tiles for a clear site (`hard`, `clear`, `site`) and street alignment (`beside`), `Posts` finds nearby supports. `rounded` and `close` for spatial checks |
| `tools/city_lines.py` | `Lines.surveyed` follows lighting routes, `mapped` adds rural feeders from OpenStreetMap, `crossroads` carries aligned runs past traffic lights, `rows`, `countryside` and `connect` complete runs, `post`, `infill`, `around` and `join` site the poles and spans. `corners` and `junctions` share poles at intersections using `split`, `ties` closes short breaks, `traces` fits crossings read off aerial photos. `buried`, `free`, `room`, `angle`, `middle` test a link, `link` and `remove` change the graph, `components` walks the result for `prune` and `finish` |
| `tools/city_grid.py`, `tools/cities/london-on.power.json` | `transmission` fits towers, long spans and transformer banks to the pack. `tag` packs the form and direction. Routes and yards from OpenStreetMap and the City |
| `tools/city_services.py` | `services` runs one drop to an older home when clear, using footprints and eaves read in `Streets`. `over_road` tests the low part against paved road triangles. `cans` groups these by pole for transformers |
| `tools/city_hardware.py` | `arms` follows the size of the street along a run, `levels` raises a row over another or a railway using pole heights from `terrain`, `anchor` finds space for a guy, `fittings` puts these and the risers on the completed lines |
| `tools/city_homes.py` | picks the houses that are for sale, used by the baker; prices per area in `tools/cities/<name>.json` |
| `tools/city_heights.py` | heights of the houses out of the federal lidar, a patch of a metre a cell each, into `citydata/` |
| `tools/city_fill.py` | buildings the map lacks, out of the federal lidar and the City's own outlines, made square, with their heights and the trees round them, into `tools/cities/<name>.fill.json` and `.fill.npz`; the baker treats them like mapped ones. `--split` only counts. Run it again when the map is fetched anew |
| `tools/city_yards.py` | what is paved on industrial land, flooded out from the City's lot marks to its drawn edges; used by the baker (`grounds()`), which also keeps construction and brownfield land from being concrete |
| `tools/city_speedway.py` | outlines, ground and drivers' line of the speedway into `tools/cities/<name>.speedway.json`, which the bake puts into the pack |
| `tools/city_banks.py` | profiles of every creek and shore out of the federal lidar, once, into `tools/cities/<name>.banks.json` |
| `tools/city_shore.py` | the slopes beside water, for the baker; see [banks](banks.md) |
| `tools/city_ground.py` | looks for grooves, holes, steps and seams in the ground of a pack, and draws it from above; run it after a bake |
| `tools/city_land.py` | federal lidar as height points every 16 m where the City has no contour lines |
| `tools/city_houses.py` | `Known.low_shop` checks store roofs for guessed upper floors. Year, kind, storeys, roof, garage, door and driveway of every house, out of the heritage register, the dates of the sewers, the lidar and the city's base map; used by the baker, or alone on the pack that is there |
| `tools/city_bake.py` | build `cities/<name>.city`. `garage_levels` and `driveways` fit garage approaches, side drives and parking spaces to the house walls and ground. Applies `shop_rows` after cutting individual fronts, lays forecourts and plazas, and adds small `parking_lots` to the rows from `tools/city_lots.py`. `VERSION` must match the reader |
| `tools/city_play.py` | lays out every playground and skate park inside its outline, used by the baker; what is known of a city's own in `tools/cities/<name>.play.json`; its `grounds`: yards measured by hand, with wood, clearings, slabs, trees, parked cars, things of wood |
| `tools/ads.py` | checks, mends and previews the ads in `ads/`; its table of sizes is `Ads::form` in `src/ads.h` |
| `tools/ads_art.py` | draws the made-up ads and the game's own |
| `CONTRIBUTING.md`, `.github/pull_request_template.md` | rules for pull requests of strangers: in sight the real London, out of sight invented; rights stay with them, MIT |
| `ads/` | the ads: `ads.json`, pictures, and how to add one (`ads/README.md`) |
| `cities/<name>.boards.json` | billboards of a city with source and how sure each is; kept by hand, read by the game |
| `tools/city_info.py` | print what a pack holds |
| `tools/cities/<name>.json` | per-city settings: title, start, districts, palette, words, landmarks |
| `tools/cities/<name>.courts.json` | tennis and pickleball courts measured on aerial photos: place, direction, colours |
| `tools/cities/<name>.crossings.json` | lanes, medians and crosswalks of crossings as read off the city's aerial photographs, with the year; places of signals from its open data. `mouths` gives measured widths and positions of entrances across marked walks |
| `tools/cities/<name>.numbers.txt` | the number of every name of a pack, by line. Fronts are drawn by it, so it only ever grows |
| `tools/cities/<name>.arrows.json` | arrows on the asphalt as read off the same photographs: place, driving direction, a letter for each lane. Goes into the text part of the pack (`city_bake.py <name> --text` is enough); `src/town_lines.h` finds the road, and an arrow whose lane is missing stays away |
| `tools/cities/<name>.roads.json` | lanes, middle and kerbs of main roads every 200 m between the crossings, read off the same photographs. `stops` names the approaches that stop at ambiguous junctions in `fixtures`, `bars` locates their measured stop lines and `kerb_walks` gives the stretches with sidewalks on both sides. `between()` in city_cross.py uses it, `city_aerial.py <name> between` compares; `entrances`: driveways of plazas and schools the city has a signal at |
| `tools/cities/<name>.bikes.json` | bicycle lanes and tracks as the city lists them, and the points where the lane is green on its photographs |
| `cities/` | baked packs and radio lists the game reads |
