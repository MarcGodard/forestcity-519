# Forest City

London, Ontario, as it stands: every street and building, 28 by 28 km, with its real shops, bus lines and radio stations. Steal any car, drive a cab or a city bus, skate downtown, buy a house, help an old lady over the road, or run from the police.

<p align="center">
  <a href="dundas.jpg"><img src="dundas.jpg" width="49%" alt="Dundas Street in downtown London"></a>
  <a href="bus.jpg"><img src="bus.jpg" width="49%" alt="Driving a city bus in London"></a>
</p>

It compiles as one program: [`gridlock.cpp`](gridlock.cpp) pulls in the parts in [`src`](src). It generates the streets, vehicles, people, sound effects and music at startup. It grew out of GRIDLOCK '02, the game from Bijan Bowen’s Claude Opus 5.6 test, whose New York is still inside: see [Cities](#cities).

## Run it on macOS

You’ll need Apple’s Command Line Tools. If you don’t have them, run `xcode-select --install` in Terminal first.

Choose **Code → Download ZIP**, unzip the folder, then open Terminal in the folder containing `gridlock.cpp` and run

```sh
clang++ -std=c++17 -O2 gridlock.cpp -o forest-city \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox -framework Security -lz
./forest-city
```

The game uses macOS frameworks and needs no extra assets or libraries. Choose **Options, Full screen** or press **Command F** to switch to full screen.

## Run it on Linux

You need an OpenGL 4.1 graphics driver, a C++ compiler and a few development packages. On Ubuntu or Debian:

```sh
sudo apt install g++ make pkg-config zlib1g-dev libegl-dev libcairo2-dev libfreetype-dev libfontconfig-dev \
  libasound2-dev libx11-dev libxi-dev libxfixes-dev libxrandr-dev libgl-dev
make run
```

The first build takes a few minutes. The `linux/` folder stands in for the Apple frameworks, and `linux/fonts` holds openly licensed fonts (SIL OFL, and Apache 2.0 for Permanent Marker and Luckiest Guy; listed in `linux/fonts/LICENCES.txt`) in place of the macOS ones. Choose **Options, Full screen** or press **F11** to switch to full screen.

## Cities

The game starts in London. Every city is a file in `cities/`, made from OpenStreetMap, and keeps its own saved games. With more than one, pick it on the title screen under **CITY**, or name it: `./forest-city kingston-on`. The New York of 2002 with its twelve jobs is not on the menu for now, but `./forest-city new-york` still opens it.

<p align="center">
  <a href="hells-kitchen.jpg"><img src="hells-kitchen.jpg" width="40%" alt="New York: skating toward a block party in Hell’s Kitchen"></a>
  <a href="midtown.jpg"><img src="midtown.jpg" width="40%" alt="New York: a yellow cab in Midtown at dusk"></a>
</p>

To add one, give a name and the south, west, north and east edges in degrees:

```sh
python3 tools/city_fetch.py kingston-on 44.20 -76.62 44.30 -76.42
uv run tools/city_bake.py kingston-on
```

`tools/cities/<name>.json` is optional. It sets the title, where the game starts, district names, how known buildings look, the colours of brick and trim (`palette`), where the old streets are (`old`), what is said and written there instead of the New York words (`words`), streets paved with stone (`setts`), memorials and bridge trusses, and what is printed on police cars, taxis and shirts; see `london-on.json`. Layers a city publishes itself (fences, hedges) are fetched with `python3 -I tools/city_open.py <name>` from the addresses under `open`; London: City of London Open Data. A building is named by its OpenStreetMap way `id` or a point `at` in it; the keys that shape it are listed at the top of `src/kit_landmarks.inc`. The builder needs [uv](https://docs.astral.sh/uv/). Shops stand where they are mapped, under their own names; a chain gets an invented one, the same for all its branches, from `chains` (by kind) or `chain_words`, and `chain_names` lists chains the map does not mark as such. `uv run tools/city_bake.py <name> --chains` prints them. `shops` adds shops seen on a photograph but on no map: name, map tag, its value, x, z in metres east and south of the origin. `fronts` says how a known shop front looks, by the name on its board; its keys are listed at the top of `src/kit_fronts.inc`. `houses` holds the kinds of houses by age, size and quarter: `uv run tools/city_heights.py <name>` measures roofs once, `uv run tools/city_houses.py <name>` puts new kinds into the pack that is there (with `--text` of the builder for the colours). `opened` lists streets closed for works that shall be open: why, way ids, and the map's tags to set (null takes one away). `hours` sets the opening hours of a shop, for owners who tell us theirs, and goes before those of the map: real or shown name, x, z, and the hours as OpenStreetMap writes them, `["Corner Bakery", 120, -40, "Tu-Fr 07:00-17:00; Sa 08:00-14:00; Su,Mo off"]`; empty for not known. `python3 tools/city_hours.py "..."` tells whether they can be read. `kitchens` adds places that feed people (name, latitude, longitude) to those on the map. A transit agency's open schedule (GTFS, a zip in `citydata/<name>/gtfs`) becomes the city's buses, with their routes, stops and times, with `python3 tools/city_transit.py <name>`; that writes `cities/<name>.bus`, is all it takes for a new schedule, and has to be run after every bake (the builder does). London: London Transit open data.

London uses the City's [streetlight feed routes](https://maps.london.ca/server/rest/services/Streetlights/MapServer/6), pole attributes and hydro features. Run `python3 -I tools/city_open.py london-on lamp lamp_pole feed hydro pole` before baking. The survey covers lighting. The bake estimates other distribution lines, house connections, transformers and underground transitions where maps are missing. Rural feeders, transmission corridors and stations in `tools/cities/london-on.power.json` use OpenStreetMap and the City's [base maps](https://maps.london.ca/server/rest/services/OpenData/OpenData_BaseMaps/MapServer).

Full and partial bakes rebuild the network citywide once the streets are in place. To apply just this step to an existing pack run `uv run tools/city_wires.py london-on`. A final path selects another pack to update in place. To list the ends, possible gaps and siting problems in traffic order, run `uv run tools/city_wire_check.py london-on cities/london-on.city build/lines.csv`.

Map data © OpenStreetMap contributors, available under the [Open Database License](https://www.openstreetmap.org/copyright).

City of London, Ontario: these data sets are publicly available from the City under its [Terms of Use](https://london.maps.arcgis.com/sharing/rest/content/items/e31458fd0c7e41dd9f93144a9550781d/data): Bike Routes - On Street, Billboards, Building Outlines, Buildings, Contours, Fences, Driveways (topo), Electrical Substation Complex, Fire Hydrants, Forestry, Hedges, Heritage Properties (year and style only), Parking Lots (edges and marks), Planning Districts, Roads (topo), Sanitary Sewers (with their dates), Signalized Intersections, Speed Limits, Steps, Street Lighting, Traffic Signs, Traffic Volumes, Trails, Transmission Lines, Trees, Utility Poles, Vegetation, Walkways and Walls, all from [opendata.london.ca](https://opendata.london.ca). The city files hold them in modified form. Whoever distributes them or provides access to them, in original or modified form, includes a copy of these Terms of Use or their address (https://london.maps.arcgis.com/sharing/rest/content/items/e31458fd0c7e41dd9f93144a9550781d/data), and ensures that the recipients agree to and are bound by them, without any further restrictions. The City does not sponsor, approve or endorse this game. The lanes, crossings and arrows were read by eye from the City's aerial photographs; the photographs are not part of the game.

Other sources of the city files:

- More businesses: [Overture Maps Foundation](https://overturemaps.org), places, under [CDLA Permissive 2.0](https://cdla.dev/permissive-2-0/); some of them from Foursquare, Copyright 2024 Foursquare Labs, Inc., under [Apache 2.0](https://www.apache.org/licenses/LICENSE-2.0) and changed here, and from AllThePlaces (CC0 1.0).
- Bus lines of London: available from London Transit under its [Terms of Use](https://www.londontransit.ca/open-data/ltcs-open-data-terms-of-use/), on its [Open Data page](https://www.londontransit.ca/open-data/).
- Heights of streets and tracks at railway bridges, of houses and their roofs, of the land west of the city and of the speedway, of the water and the banks of creeks, rivers and ponds: High Resolution Digital Elevation Model of Natural Resources Canada. Contains information licensed under the [Open Government Licence - Canada](https://open.canada.ca/en/open-government-licence-canada).
- Outlines of buildings that the map lacks, mostly in Komoka, Kilworth and Delaware: Automatically Extracted Buildings of Natural Resources Canada and the same elevation model, made square and changed. Contains information licensed under the [Open Government Licence - Canada](https://open.canada.ca/en/open-government-licence-canada).
- Heights beyond the City's contour lines: [Terrain Tiles](https://github.com/tilezen/joerd/blob/master/docs/attribution.md). Canada terrain data contains information licensed under the Open Government Licence - Canada; global GMTED2010 and SRTM terrain data courtesy of the U.S. Geological Survey; ETOPO1 terrain data U.S. National Oceanic and Atmospheric Administration.

The passenger trains keep the times of the schedule of [VIA Rail](https://www.viarail.ca/en/developer-resources): contains information licensed under the [Open Government Licence - Canada](https://open.canada.ca/en/open-government-licence-canada). Photographs from Wikimedia Commons and KartaView served only to look at, how a shop front or a street appears; none is part of the game.

## Ads

Billboards, buses and bus shelters show what lies in [`ads/`](ads). [How to add one](ads/README.md). The billboards stand where the City of London's open base map and its photographs from the air have them, see the sources above.

## First ride

Press **G** to grab your skateboard, **W** to push and **Space** to ollie. Land a trick or wreck a car, then hit **Z** to watch the replay.

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move or steer |
| Mouse | Look around |
| F | Get in or out of a vehicle |
| G | Get on or off the skateboard |
| Space | Jump, ollie, hop or use the handbrake |
| Shift | Sprint, manual or wheelie |
| On a bicycle (with Options, Driving, Realistic) | W pedals, Shift with it sprints and tires, S brakes safely, S with Shift brakes hard, X is the manual, G gets off to push and back on |
| E | Talk, buy something or answer the phone |
| T | Take out the phone or put it away. On a job offer, T declines and E accepts without opening it |
| X or Ctrl | Crouch, sneak |
| J or left mouse button, K | Punch or fire, kick |
| Q or right mouse button | Aim |
| 1 to 4 or mouse wheel, on foot | Change weapon |
| 5, on foot | Take the skateboard in hand and swing it |
| H | Horn, bell or siren |
| V | Look back |
| Enter | Write to the others, online |
| Left, right mouse button in a car | Turn signals |
| B, N in a car | Next and previous radio station |
| 1 to 5 in a car | Straight to one of the first five stations |
| Q in a car | Radio off and on |
| C | Next camera; in a car the fourth one is the driver's seat |
| Shift, X in a car | Gear up, gear down (with Options, Gearbox, Manual) |
| M | Open the city map. There, H makes the house under the cursor your home |
| Z | Replay the last trick, stunt or crash |
| 0 | Something is wrong here: a picture, your words and the facts, sent only if you say so |
| Y | Save the last seconds (or the replay on screen) as a video. Again while it says saved: send it to your phone. Hold it: your clips |
| Tab | Show all controls |
| Esc | Pause |

With the phone open, choose with the **arrows** and press **E**, or point and click. **WASD** still moves or steers. At a bus stop **E** opens departures. On board, **T** opens the stops. Use the same arrows and **E** in either list and **T** to close it.

Open **CANOE** in a car or **CHIPMUNK** to deliver. Compare pay, distance including pickup, time and special requests. **E** takes the highlighted trip. **T** puts the phone away and keeps you online. Between trips **T** brings back the offers with **Go offline** selected, so **T** then **E** still signs off. Choose **Home** for the other apps. Both apps pay for estimated travel time and stops. The quote stays fixed if you take a detour. Tips come on top. Both apps use the same rating. At 4.80 stars you get three choices and 10% extra pay. At 4.90 you can take long trips and earn 15% extra. Below four stars you get one offer at a time.

**Contacts** also holds texts from London. **T** then **E** reads a new one. Choose a message with up and down. **E** can mark a shift on the map, answer a friend from a story or bring up a regular's offer. You still choose whether to take the trip. A regular tips extra for five stars. With other players online, use left and right to switch between **London** and **Players**. Story notes stay with your save. Shift invitations and repeat customers last for this play session.

On a pad, bring the phone up with **left on the cross** on foot, **right** on a board or two wheels, or **LB** in a car. **View + LB** also works, including with manual gears. Use the cross to choose, **A** to select and **B** to go back or close. The left stick still moves or steers. With just an offer showing, use **X** to accept on foot or in a car, **left on the cross** on a board or two wheels. The phone button declines.

The map legend's **Paths and trails** switch shows or hides paths on both the city map and the radar.

### Sports

Alone, at the real places, each in its season. Walk up, **E** begins, **T** changes the bet, **F** ends it at any moment. Whoever you beat makes room for somebody better; the last one wants the trophy back a week later.

| What | Where | How |
|---|---|---|
| Skating | Victoria Park, winter, 9:00 to 23:00 | push, lean, stop across; a lap along the boards, either way round, is timed |
| Shinny, three a side to five | King's outdoor rink, winter, from 8:00 | hold and let go to shoot, but keep it down; **E** passes or calls for it |
| Tobogganing | the hill of the Thames Valley golf course, with snow | push off, lie back, steer early; there is a jump |
| Basketball, one on one to eleven | over seventy outdoor courts, once the snow is gone | let go at the top of the jump |
| Tennis, a tie-break to seven | the public courts, spring to autumn | swing just before the ball is there, hold a way to aim |
| Disc golf, six holes | Rivers Edge, spring to autumn | aim, tilt, let go near the top of the bar |
| Fishing, the biggest in four minutes | the Forks and Fanshawe Lake, spring to autumn | strike when the float goes right under, then give and take |

### With a controller

Xbox, PlayStation and Switch Pro pads work when they are plugged in or paired, also in the middle of a game, and the screen shows their buttons while you use them. Touch a key and it shows keys again. PlayStation: A is cross, B circle, X square, Y triangle. Nintendo Switch: buttons go by their place, so A here is the lower one, printed B.

| Button | On foot | Car | Board, BMX, motorcycle |
| --- | --- | --- | --- |
| Left stick | Walk, all the way: run (press it or hold LB: sprint) | Steer | Steer, balance |
| Right stick | Look around | Look around | Look around |
| RT, LT | Punch or fire, aim | Gas, brake and reverse | Go, brake; in the air the two grabs |
| A | Jump, climb | Handbrake | Ollie, hop, slide |
| B | Crouch | Horn, siren | Heelflip, tailwhip |
| X | Talk, buy, answer | Hold to fill up | Kickflip, barspin; at a bumper: hold on to it. |
| Y | Get in | Get out | Get off, get in |
| LB, RB | Sprint, kick | Gear down, up (Gearbox, Manual). RB in a tank: fire | LB with A, B, X, Y: four more tricks. RB: manual, wheelie. Bicycle: RB sprints and brakes hard, LB with RB is the manual |
| Down on the cross | Skateboard | Next radio station | Step off the board; get off the bicycle and push it; radio on a motorcycle |
| Left, right on the cross | Phone or retry, next weapon | Turn signals | Left to talk, fill up or start a race. Right for phone |
| Up on the cross | Camera | Camera | Camera |

Menu pauses. View opens the map: there up and down on the cross go to the switches of the legend, A turns one on or off. In **Character**, LB and RB switch tabs and the right stick turns the character. View held makes other buttons mean: A all controls, B back on the wheels, X save a clip, Y replay, LB try again. In a helicopter the triggers climb and sink; in a plane the left stick pulls up and pushes down.

Pads shake with kerbs, slides and crashes. Options, Vibration turns it off. On the Mac they do not shake yet.

### With a steering wheel

Linux only so far. Plug it in, then Options, Steering wheel, **Set up step by step**: turn the wheel to both ends, press each pedal, the handbrake and the paddles when asked. Pedals, shifter and wheel may be different devices, and pedals may share one axis or run backwards. Known Logitech and Thrustmaster wheels steer, go and brake before any setting up. The same page has:

- how far the wheel turns and at how many degrees the car is at full lock, play around the middle, where pedals begin, a curve for each pedal;
- **Gear lever**: reverse and up to seven gears, one after the other. With Gearbox on manual the lever or the paddles choose the gear, reverse too, and the brake only brakes. The clutch works by degrees; whether the lever needs it and whether the engine can stall are up to you, both off at first;
- **Force** and **Test force**. The wheel pulls only after it was tried once: the game pulls gently and sees which way it goes. It feels the front tyres, kerbs, holes, rough ground and crashes, goes light when they slide or on ice, and lets go when you pause, leave the window or quit;
- a button for each thing on the wheel.

On foot use the keyboard. Settings are kept in `controllers.txt` beside the saved games. If the game says it may not read the wheel, your user needs access to `/dev/input`.

### With a VR headset

Windows and Linux, new and still being tried: it was built with a simulated headset, not yet with a real one. The game speaks [OpenXR](https://www.khronos.org/openxr/) with OpenGL, which SteamVR, Meta Quest Link and Monado take. Start the program of your headset, then **Options, Headset and screens, VR headset**. There is nothing to choose on a Mac. Off, which it is until you turn it on, it does nothing at all.

- **At the wheel** you sit in the car and look around with your head. Steering wheel, controller and keys work as ever. **C** makes the middle where you look now; seat height and distance can be set by the centimetre. The horizon stays level on hills unless you want to tilt with the car.
- **On foot** you see through your own eyes and walk where you look. The mouse or the right stick turns you by 30 degrees, by 45 or smoothly, and the rim of the view darkens while you run. A large screen instead is one option away.
- **On the skateboard and two wheels** the game plays on a large screen before you. Through your eyes is for people who are never sick.
- Films, replays, crashes, sports and the title always play on the large screen: no camera but your head ever moves your view. Map, phone, menus and dials hang before you as a sheet of glass.

If the game goes down while the headset starts, VR is off at the next start.

### With three screens

**Options, Headset and screens, Three screens** draws each of three monitors side by side with its own perspective, the writing on the middle one. Give it the width of a picture, the distance of your eyes, the angle of the side screens and their frames. Behind the wheel things then have their true size, or as wide a view as ever if you prefer. The window has to span all three: full screen (F11) does while the option is on, also with Surround and Eyefinity. One wide screen stays as it is.

These settings are kept in `views.txt` beside the saved games.

The bar under your health is your name in town. Crime pulls it down. Sitting in at a church (press **E** anywhere near one and you walk in), walking an old lady over the road, bringing a box from the grocer (**T** at the door) to the food bank and honest work pull it up. You dress the part, from punk to a suit and tie.

Shops keep their real hours where the map knows them, and the door says so: until when it is open, or when it opens, and **E** at a closed one reads the whole week. Alone, shops without known hours keep the usual ones of their kind; online they are always open.

Places with a briefcase on the map give work by the shift (a truck there is one that waits for a driver): stand at the green light and press **E**. Alone, four hours pass, as they do in church, in bed, in a cell and in hospital, and two shifts a day are the most. Online, date and hour are London's own and nobody can move them, so you are paid at once and can work again after 20 minutes.

A red pumper waits before every fire station. In its cab **E** takes the next call: a car, a dumpster, dry grass, smoke from a kitchen. Race there with the siren (tap **H**; held down it is the air horn), then hold the mouse button for the monitor on the roof, or take a hose at the pump panel. The tank holds 2,270 litres; near a hydrant or before a station it fills again. You are paid by what is left to save and how soon you were there. Without you an engine comes by itself to cars that burn near you.

Online the weather is London's own at that moment, down to the snow on the ground. Alone a new game starts on a sunny afternoon in July and follows its own calendar from there: spells of rain, snow and fog as the month has them, never in the first half hour. **SEASON** on the title starts at another time of the year, **OPTIONS, Weather** overrides what falls. And somebody you help may give you a pair of rose-coloured glasses: with them on it is always July, for you alone.

Banks are on the map too: **E** at the door opens your accounts. Savings grow by 1 percent a day. An investment brings about 2 percent a day, with days between 4 percent down and 8 percent up. Nobody takes money out of the bank: police and hospital only get what is in your pocket. A day counts when the date changes, in your own game or in real life (also while you are away, up to a week), and ten minutes of play have to pass for every day that was paid.

**Squirrel** on the phone catches clean landings, long grinds, wheelies, close passes and more in London. When the black squirrel appears, open the phone with **T** and choose **Squirrel**, then **Stash this clip**. Keep up to 36 on this computer for each saved game or online account. Your best stunt each London day gets a private Golden Acorn, even offline. Choose **Watch replay** to watch in the city, **Z** for another angle and **P** or **T** to go back. On a pad use **Y** and **B**. With the mouse, click for another angle and right click to go back.

Online, open **Stunt of the Day** to watch and like approved clips. The top score each London day wins a Golden Acorn. Likes break ties and the operator can pick a winner. To enter, stash a fresh online clip worth at least 500 points and choose **Enter daily contest** before the timer runs out. Sharing and showing your name both start off. Only **Send for review** submits your clip. A reviewer checks it before anyone else can watch. No injuries or police chases. Winners may appear on social media. **My posts** lets you take down an entry at any time. The contest keeps clips for 14 London days.

Clips (Linux, needs `ffmpeg`) go to `Forest City` in your videos folder, upright for phones unless you choose wide, with the sounds of the street but never the real radio. Under **Pause, Clips** they can be cut, sent to a phone on the same wifi with a code on the screen, or deleted.

The game saves by itself. There are five places for games you play alone: **SAVED GAMES** on the title and under Pause goes on with one, names it, copies or deletes it. Online there is one game for each account, apart from those. It comes with you to every computer, and when you leave the world you are back in your game alone, where you stood. **MULTIPLAYER, START OVER** begins it anew.

Online, E beside another player offers him your number; if he says yes too, you have each other in **Contacts** on the phone (T, or Pause, MULTIPLAYER). There you see who is online and in which world, write texts that wait until the other one is back, and show yourself to somebody on the map: you see each other only when both have turned that on, and never near home. The same page blocks and reports people, also strangers who are near or have just said something; they are not told.

The files are in `~/.local/share/gridlock-02` on Linux, `~/Library/Application Support/GRIDLOCK 02` on macOS and `%LOCALAPPDATA%\Forest City` on Windows, a folder for each city: `game1.txt` to `game5.txt`, `online.*.txt`, `options.txt`. Games that were deleted, replaced or gave way to a newer one lie in `kept`. To get one back, close the game and copy it over a `game` file. `save.txt` is the game of version 0.1: it goes on in a place of its own, and if you go back to that version and play, that game comes along the next time as well.

## Help build it

You know London and want to add or correct something? [CONTRIBUTING.md](CONTRIBUTING.md) has the rules for pull requests. In short: what you can see is the real London, what you cannot see is yours to invent. Photos and corrections without code go to [forestcity519.ca/improve](https://forestcity519.ca/improve/).

## Licence

The code of Forest City is under the [MIT licence](LICENSE), © 2026 Marc Godard and Jon Kostyniuk.

The pedestrian recordings in `cities/people.motion` and `cities/people.actions` (and the comparison cast `cities/people.rigs`, which is not in the repository: `tools/people/rocket.md`) are adapted from the [Microsoft Rocketbox Avatar Library](https://github.com/microsoft/Microsoft-Rocketbox), Copyright (c) 2020 Microsoft. Keep the [MIT licence](cities/rocketbox-LICENSE.txt) with the data. Set `GRIDLOCK_MOTION=0` to compare the original walk or `GRIDLOCK_SKIN=0` to pose meshes on the CPU. See [recorded walks and adult rigs](tools/people/rocket.md) for the conversion and crowd test.

It grew out of [GRIDLOCK '02](https://github.com/OminousIndustries/gridlock-02) by Bijan Bowen, who [gave it to the public domain](https://github.com/OminousIndustries/gridlock-02/blob/main/LICENSE). His part stays there. Thank you, Bijan.

The check of update signatures uses [TweetNaCl](https://tweetnacl.cr.yp.to) by Daniel J. Bernstein and others and [BLAKE2b](https://github.com/mjosaarinen/blake2_mjosref) by Markku-Juhani O. Saarinen, both in the public domain.

Not covered by the MIT licence:

- **City files** (`cities/`) hold OpenStreetMap data under the [Open Database License](https://www.openstreetmap.org/copyright), with open data of other sources named above and in `tools/cities/`. Keep the credit when you pass them on, and the City of London's Terms of Use with them.
- **The night sky** (`src/heaven_data.inc`, written by `tools/sky_data.py`): stars from the Bright Star Catalogue, 5th revised edition (D. Hoffleit and W. H. Warren Jr., 1991, Astronomical Data Center, NASA); planets from VSOP87 (P. Bretagnon and G. Francou, Bureau des longitudes, now IMCCE); the face of the moon from the [CGI Moon Kit](https://svs.gsfc.nasa.gov/4720) of NASA's Scientific Visualization Studio (Lunar Reconnaissance Orbiter, public domain); the Milky Way from star counts of the European Space Agency's mission [Gaia](https://www.cosmos.esa.int/gaia), processed by the Gaia Data Processing and Analysis Consortium ([DPAC](https://www.cosmos.esa.int/web/gaia/dpac/consortium)).
- **Weather** online: Data Source: Environment and Climate Change Canada, under their [Data Server End-use Licence](https://eccc-msc.github.io/open-data/licence/readme_en/).
- **People** (`src/people_data.inc`): bodies, faces, clothes, shoes and hair start from the base mesh, shapes and clothes of [MakeHuman](https://github.com/makehumancommunity/makehuman) (commit a8bc2d5) and its system assets pack, released under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) by Data Collection AB, Joel Palmius and Jonas Hauquier. Reworked by `tools/people`. None of MakeHuman's program code is used, and no scan of a person.
- **Recorded sounds** (`cities/world.sounds`): dogs, birds, doors, horns, thunder, footsteps and more, by people on [Freesound](https://freesound.org) who gave them to everybody ([CC0](https://creativecommons.org/publicdomain/zero/1.0/)), picked out of the set [FSD50K](https://zenodo.org/records/4060432). Every recording and who made it: [`cities/SOUNDS.md`](cities/SOUNDS.md). Thank you, all of you.

- **Radio**: the packages for players hold a small build of [ffmpeg](https://ffmpeg.org) (`scripts/build-radio.sh`) that receives the real stations, a program of its own under the LGPL. Its source lies beside every release as `radio-source.tar.xz`.
- **Voices** (`cities/voices.sounds`): what people say in the street, made with ElevenLabs. Part of the game, to be passed on only with it, not on its own. The game runs without the file.

- **VR**: the packages for Windows and Linux hold the [OpenXR loader](https://github.com/KhronosGroup/OpenXR-SDK) of the Khronos Group (`scripts/build-openxr.sh`, unchanged, Apache License 2.0), and `src/openxr_api.inc` is cut out of its headers (Apache 2.0 or MIT).
- **Fonts** (`linux/fonts`) keep their own licences: SIL OFL, and Apache 2.0 for Permanent Marker and Luckiest Guy. All of them, with the texts: `linux/fonts/LICENCES.txt`.
