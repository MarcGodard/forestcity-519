---
type: Project State
title: Forest City Fork State
description: Where this fork stands, its branches and remotes, how it is built, and what has and has not been verified.
tags: [gridlock, state, handoff, fork]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-22T22:20:00-05:00"
sources:
  - id: readme
    resource: https://github.com/MarcGodard/forestcity-519/blob/main/README.md
    title: Forest City README
  - id: origin
    resource: https://github.com/MarcGodard/forestcity-519
    title: origin repository (MarcGodard)
  - id: upstream
    resource: https://github.com/OminousIndustries/gridlock-02
    title: upstream repository (original publication)
---

# Current State

## Lineage

- **upstream** (OminousIndustries/gridlock-02): Bijan Bowen's original release,
  one commit with `gridlock.cpp` as a single file and the two screenshots. The
  game came from a Claude model test.
- **origin** (MarcGodard/forestcity-519): Marc Godard's fork. Split the program by
  its own sections into `src/`, added the Linux port (`linux/`, `Makefile`),
  off-screen screenshots (`GRIDLOCK_SHOTS`), and city packs from OpenStreetMap
  with London, Ontario as the first (`cities/london-on.city`). Many feature
  commits since then: seasons and snow, fences and hedges from city open data,
  real shop names, public buildings, divided roads, the tank, radio.
- **Now**: 0.5 is out; where work stands and what comes next is in [the handoff](handoff.md). This page keeps the background.

## The London bus

City packs get a bus modelled on London Transit's New Flyer Xcelsior XD40; New
York keeps its own, and its pictures were byte-identical before and after.
Everything is behind `gTown.on`.

- `src/vehicles.h`: `fitBus()` sets the longer size (12.4 m) in `VEH`; the
  `town*` members of `CarBuild` (`townSide`, `townNose`, `townBrow`,
  `townMirrors`, `townTail`, `townHood`, `townLivery`) build the shape and livery.
- `src/game.h`: `Game::init` calls `fitBus()` first and then remakes the bus in
  `gHull`, which is built before the city is known.
- `src/map.h`: name, fleet numbers and dot-matrix signs. Route lines come from
  the city's `words`; they were not checked against a current timetable.
- `src/crash.h`: rear passengers moved with the seats; `gHull` no longer const.
- `tools/cities/london-on.json`: `bus_name`, `bus_band`, `bus_band2` replace the
  unused `bus_stripe` keys. The code defaults equal London's values, so no
  rebake is needed for them.
- The slanted stripes only suggest the agency's "LT" logo, on purpose.

Checked on macOS, on top of `3c5cb9d`: release build without warnings, pictures
from several sides, a crash with a truck, breaking into a building, boarding with
F, turning circle, braking, and five game minutes of traffic at two places. Not
checked: play by hand, the Linux build, frame rate.

## Building and running

- macOS: the `clang++` line in the README (Cocoa, OpenGL, CoreText,
  CoreGraphics, AudioToolbox, Security, zlib). Produces `./forest-city`, which Git ignores.
- Linux: `make` / `make run`; `make dev` is a quicker `-O1` build in
  `build/dev/`.
- Windows: `make -f windows/Makefile` with MinGW (Fedora `mingw64-*`), system
  calls in `windows/`. No clips there.
- Packages to hand out, unsigned: `scripts/package-*.sh` (Windows setup, Mac disk
  image, Linux tar.gz, and the zips the updater loads), each with its
  `read-me-*.txt`. Mac on a Mac, Linux on Ubuntu 22.04 with `CXX=clang++`.
- `.github/workflows/build.yml` compiles Mac and Windows on GitHub's machines and
  writes errors into annotations, which need no login to read.
- Release: tag `v<number>` on `main` and push the tag. `.github/workflows/release.yml`
  builds all three packages and publishes them; the website links to
  `releases/latest/download/<name>`. Server first when the network version changed.
- `make check` runs the agent-context check and needs only `python3`.
  `pkg-config` is only called by the Linux link recipe, so the target works on
  macOS.
- City pipeline: `tools/city_fetch.py`, optional `tools/city_open.py`, then
  `uv run tools/city_bake.py <name>` (needs `uv`). Raw downloads go in the
  ignored `citydata/`.

- Updates: `scripts/README.md`. A release is offered to players only once
  `updates/stable.json` on `main` says so.

## Verification limits

- There is no automated test suite. A successful build only shows that the code
  compiles; gameplay and visuals need a run or a `GRIDLOCK_SHOTS` take.
- `GRIDLOCK_SHOTS` scripted runs are implemented in `linux/play.inc` and are
  Linux-only. On macOS, a small program that defines `GAME_TEST`, includes
  `gridlock.cpp` and opens an off-screen OpenGL context can do the same. The two
  used for the bus are local only, in the ignored `build/bus-checks/` (`run.sh`).

## Cautions

- `cities/london-on.city` is about 87 MB of baked, tracked output. A change to
  `tools/city_bake.py` (its `VERSION`) or to `src/city_pack.h` can require a
  rebake.

## Plans and ideas of the owner, 24 to 26 December

In the order they were written; much of it is built. What is next: [handoff](handoff.md).

A first test version for friends on Windows, Mac and Linux; nothing new goes in
until it is out (owner, 2026-12-24). After it, in this order, agreed the same day:

Later that day: the version of 4a3cd6b is on main and on the server (network version 6), but the
owner waits for "the next big version" before trying. That one takes in points 1 to 3 below as far
as they are ready (branches `people`, `wheel`); the owner tries it, then friends get it.


1. Pick your own look: page in the menu for body, face, skin, hair, beard, glasses
   and clothes (`struct Look`), seen by others online. Needs a new network version.
2. Controller, then steering wheel, pedals and shifter with force feedback.
   Gas and brake are on or off until then.
3. More realistic people, everybody on the street included, without losing frames.
Order since 2026-12-24, evening (owner): 0.2, Delaware Speedway, tasks and jobs that make people
explore the city (point 6, moved up), sports, screens and VR, stunt of the day. The numbers below
are older than that. For exploring: jobs that lead to every part of town, places to find with
something true to tell about them, small and shops' own ones later, the same list for friends online.
With them as many London easter eggs as possible (owner, 2026-12-24): things people who have lived
here all their life love and others barely notice. Never pointed out by the game. Check every one
with a source first, no real person made fun of, no logos. First ideas, all to be checked:
Slippery the seal who got away from Storybook Gardens (1958), the proposal on stage at the London
Gardens (1968), the light left on at Banting's window, metal trees downtown, the smell of cereal
in the east end, old names people still say for the arena, Wonderland Gardens, Guy Lombardo on an
old radio, Flat Stanley, mail and tourists meant for the other London, a count of trucks at the
Talbot Street bridge, geese that own the river path.
Already in the game (`src/kit_odd.inc`): the rhino, Slippery, the carvings of Hamilton Road, metal
trees, the bicycle on a shelter. The owner wants it nostalgic. Told by people from here, with what
a search found: the Ice House (arena, London Gardens before; the Knights until 2002), Wally World
(water park in the south, closed 2005, two slides went to East Park), McCormick's (cookies and
candy, 1156 Dundas, 1914 to 2008), Kellogg's (Dundas, until 2014), mini golf down the middle of
Masonville mall (1991), Mustang Drive-In (2551 Wilton Grove Road, since 1950). Not found yet:
Marla Mae, Twistee Treat, Kmart, the Dreamers ball diamonds. Idea: a night now and
then when old London is back. Brands get made-up names.
The old laser tag hall now houses [Lazer Quest](https://lazer.quest/), an independent venue
on the south side at 149 Carling Street. The City lists the same property as 146 Dundas.
The owner requested its current name and emblem. The hours in
[Two Kinds of Light](locals.md) are when TESS is outside. The venue posts its own times by event.
What stands since 2026-12-25, with sources and guesses: [remembered places](remembered-places.md).
Rule of the owner, same day: build only what enough is known about; the rest becomes something people
in the street say (`src/street_talk.inc`). Also named: the Ridout Tavern (King and Ridout, one photo
caption of 1966), Olive Garden (place unknown), Old Victoria Hospital (South Street, 1899, closed
2013, main building torn down 2015, bell tower; with respect, no ghosts and no jokes on patients), an ice
cream place at Highbury and Kilally (Shaw's, nothing found about that one).
Labatt Park (stands are in the game, the field is bare grass: all ball diamonds of the city need
their dirt, bases, mound, lines and backstop, with the bake for the speedway): baseball since May 1877, called the oldest ground in
steady use in the world, Tecumseh Park until about 1937. Enough known to build: a game on a summer
evening, a home run to hit, an old time match in the clothes of 1877 on an old London night.
The NAC, concert club at 60 Wharncliffe Road North, 1992 to 1998, later The Drink, then Cowboys
Ranch: a queue, a bouncer and bass through the wall, own music, invented bands. No photo yet.
Monopoly, nightclub at Richmond and Queens by the old post office (one photo, about 2001): only talk
so far, and never by that name.
Mother's, pizza parlour of a chain, 650 Richmond Street at Pall Mall (library photo of 1972): stained
glass lamps, silent movies on a screen, servers in old uniforms. Enough known to build, other name.
Ace Arcade, 396 Clarence Street, middle of the eighties to about 2000, now a parking lot: mock
Egyptian inside, over forty games, pool tables, a rough name. Wizard's, 184 Dundas Street, early
eighties to 2006, of a chain (other name). Enough to build: small games of our own to really play,
high scores shared online, one with a truck and the Talbot Street bridge.
Palace Theatre, 710 Dundas (in the game): its sign has to glow at night; silent films inside, it opened
with one in March 1929. Bus station, 101 York at Talbot: waiting room, board, coaches, people who want
a ride. Captain John's and Suzy Wong's: nothing found, only talk.
O-Pee-Chee (gum and hockey cards, founded in London 1911): plant of 1928 at 430 Adelaide, x 1460
z -668, in the map as apartments; new plant in the east end 1989, cards until 1994. Build: ghost sign
on the wall (own name), and our own card set (places and people of the game, no real players, no real
name) hidden round the city as part of the explore tasks: finding all of them is the reason to go
everywhere. Look of the old front still to find.
Call the Office (music club, 216 York at Clarence, old hotel of the 1870s, closed 2020, documentary
2026): enough to build, likely building 62094495 at x 261 z 180, check against a photo. Live music at
night, look-alike sign. Novack's (211 King, 1939-2012) stands already; add its submarine periscope, one
could look through it over downtown. Byron hills: old gravel pit x -5285 z 3975, bush party by night
with a fire and music, adults only. East of Adelaide (EOA): only talk, never as an insult.
The city's murder cases of the 60s to 80s: left out on purpose, real victims with family here.
Western Fair (Queens Park, the track is in the map at x 2601 z -745; every September since the 1880s
there): big one, build it by date: about ten days in September a midway with rides, lights at night,
steel coaster of 1976 as a look-alike, fries, barns. The rest of the year its lots stay empty.
Jim Bob Ray's (Richmond Row, 20 years and more, since 2015 a brew pub): enough for the place, look of
the old front still to find. Stobie's (484 Richmond, x -52 z -300, in the map): a slice eaten there,
small sign on the side of an old building. Kipps Lane Fish & Chips (1050 Kipps Lane, same family since
1972, not in our map data): add with its name. "Traffic though there isn't any" and "how close the
country is": talk; the second is also a job, eggs or sweet corn from a farm stand to the market.

Film references, approved by the owner 2026-12-24 (the whole list), after 0.2. Rule: rare, could happen in the real
London, never named or explained, never in the way of a task. Voice in the corn by a ball diamond at dusk;
rusty tanker that will not stop following on a country road; clock downtown stuck at 10:04 in a thunderstorm;
the same black cat twice; a stage lamp falls out of a clear sky (belongs with the edge of the map);
two brothers in toques and earflaps outside a brewery; three hockey players with thick glasses.
Chains (owner, same evening): not themselves, but a place that looks and feels alike under a name and
with figures of our own: the Italian one with endless breadsticks, the pizza place with the singing
animals and the games (Chuck E. Cheese in their words). Where they stood in London is not known yet.
Old Chicago, 153 Carling Street: only the address known, so only talk. Idea for a task: a round of
the old night spots on foot, a story at every door, a long line for a taxi at the end.

4. Sports to play at the real courts (before the screens by the owner's wish, 2026-12-24): hoops
   first (one ball, one player, no rules to explain), then tennis against somebody of the game,
   then both against a friend online. Baskets have to be built and placed first: the map has
   courts but no hoops.
   With them, right after 0.2 (owner, 2026-12-24): Delaware Speedway, 1640 Gideon Drive, a paved
   oval of half a mile (0.805 km), turns banked 5 to 7 degrees (estimated), stock cars on Friday
   nights in summer. Its middle is at x -13706 z 5926, 1.5 km past the west edge of the pack
   (longitude -81.40): fetch and bake to about -81.45 first. Then stands, pits, lights; race
   nights with an entry fee and prize money, also against friends online; open laps on other
   days. Drivers of the game have to learn an oval. Its name, but no logo or sponsors of the real
   races without their yes.
5. Three screens and driver's view, then 3D, a headset wanted ("3d vr").
6. Jobs without an update (owner's idea, 2026-12-24; after 3 and 5 by their wish, nobody
   plays much over the holidays). The game knows a few kinds of job (deliver, pick up,
   drive somebody, find, beat the clock); the server hands out the list, the owner keeps
   it on the website. First a phone with a few jobs a day, the same for everybody,
   and something to earn, also together with friends. Then shops: a job that leads to
   their door, marked "Sponsored", about one in four, only for shops the owner says have
   agreed, words approved by the owner, only totals counted, never who.
7. Stunt of the day on Instagram (owner's idea, 2026-12-24, after VR by their wish; they said
   "of the hour", a day was proposed until enough people play). Best stunt or play among those
   who turned sharing on (off at first, name shown only if they say so), checked by the server,
   none below a minimum score, approved by hand at first. No chat, nobody hurt, no police chase.
   Missing: clips as video on Windows and Mac, a score for cars, video posts in Sitetra (posts
   pictures only today). The terms and privacy pages on the website promise these rules already.
   With it, also the owner's idea: a made-up photo app on the phone in the game, called
   Squirrel (chosen by the owner, 2026-12-24, after London's black squirrels: a clip is stashed,
   the best of the day is the Golden Acorn; own look, not Instagram's) to watch these clips and like them. Same phone as the ride, delivery
   and job apps. To try first: send the recording (`ClipTape`) and let each game replay it,
   instead of a video, which would need a decoder on three systems.

Shop hours (2026-12-24): the real ones where known, and shown. Unknown: open 24 hours online
until a shop tells us, by kind of shop when alone.

Saves (2026-12-24): five places for games alone. Online one character an account, its own game
apart from those alone, with a way to start over. Every save online has an id and names the ones
it grew out of; the server takes nothing that did not grow out of what it has. What an account
has started over from lies on the server for 30 days, for a rescue by hand.

Money (2026-12-24): the owner wants it easy enough to earn for the game to be fun. Nothing is
made to pay less for the sake of real prices; what pays too little is raised. The bank is in
(`src/bank.h`). A shift pays three times the real wage, a cab about double what it did, a bus
five times; a cab fare no longer wants ten kilometres; every car lot also has a used compact.

Steam, free to play (owner, 2026-12-24: doable, but wait): after the speedway and after friends
have played on real Windows and Mac computers. By Valve's pages of that day: US$100 a game, the
owner's legal name, bank and tax form; 21 days after paying, a "coming soon" page for two weeks,
review about a week. No advertising that earns money (real shops as part of the place are fine,
paid billboards and sponsored jobs stay out of that version), AI made content is declared, own
updater off, credits of the map data in the game, a yes from Jon, who shares the copyright.

## Parked ideas

"Real or game?" and "Guess the street", quizzes made to be shared: the owner wants
the game to be more realistic first (2026-12-23). Not to be started before they say so.

Construction sites at random places (2026-12-23): later. Until then real road works are
left out of the map, which shows the finished road. Aerial photos of real ones are kept
for inspiration in `citydata/london-on/construction/` (not in git), with an `index.txt`.

Real road works from the City's live list (2026-12-29): the owner wants it once realism is
nailed down, not before they say so.
`https://maps.london.ca/RenewLondonWebService/RoadClosureService.svc/GetRoadClosures`, XML,
no key: street, polyline in lat and lon, kind of work, start and end. That day 272 entries,
229 running, about 20 roads closed, 183 lane restrictions. Plan: the server fetches it once a
day and hands it to the game, players' computers never ask the City; begin with the closed
roads and the larger lane closures; drums, detour signs, a crew; traffic, buses, jobs and
races find a way round; a switch in Options. Check the City's terms for the data first.

## Accounts in the game

MULTIPLAYER creates an account and signs in without the browser (`src/account.h`), tried
only against a stand-in for the website. Needs the server with the message `account`; an
older one sends the player to the browser. The macOS side (typing, CMD V) was never built.

## The second city

Far off: the owner wants London to be amazing before any other city is made, so no
work goes into this until they say so.

Decided by the owner on 2026-12-23: Pachuca, Hidalgo, Mexico. Not started; no
date set. Known so far, from the code only:

- A city is `tools/cities/<name>.json` plus the baked `cities/<name>.city`.
  Code that belongs to London alone asks for `gTown.file` "london-on"
  (`src/trains.h`, `water.h`, `kit_odd.inc`, `carvings.h`, `game.h`); a start
  without a city chosen also goes there (`src/city_pack.h`).
- What stands behind `gTown.on` was written for London and is not neutral: house
  types, police and bus paint, speech, seasons with snow, road signs, plates.
  Each needs a choice per city before a second one can look like itself.
- To find out first: how complete OpenStreetMap is there (buildings above all),
  a height model fine enough for steep streets, and free street photos.

Weather (2026-12-24): online the sky of the real London, measured, also the snow on the ground (`src/weather.js` of the server); alone spells that suit
the month, always the same for a date and hour, dry for the first quarter of an hour of a new game. "Rose-coloured glasses" make it a dry summer day for this player only, others keep the real sky. They are earned, easily and early: a gift for the first good deed.
Instruments (owner, same day): after 0.2 a horizon and height dial for aircraft, then odometer and warning lights.
Gear section (owner's idea, 2026-12-24, after 0.2 with the exploring tasks): page GEAR in the pause menu; things earned by
doing something in the city, never by money alone, each with one small effect and a line on where it came
from; what is not found yet shows as a grey shape with a hint. Today he owns only the outfit he bought last:
clothes bought stay in it too. First item, in 0.2: the pink glasses.
Crash reports (owner, 2026-12-24, for 0.2, branch `reports`): game -> game server, grouped there -> the website's public
/error-report, which files them in Sitetra's error log under the site. No key and no change to Sitetra needed.
Chat (owner, 2026-12-24): only who is within 100 m hears it (server, `World.said`), never the whole world. Right after 0.2,
before the speedway: trade numbers with somebody met in the game, then text from anywhere on the phone; block and
report on a player.
Built (2026-12-25), game side in `final`, server on its branch `friends` (497aba9), not live: `src/friends.h`, server `src/friends.js`. No new network
version: each half says that it knows the phone, else none of it is sent. Before the server goes live the website's privacy page has to name
what is kept (table in the server's README). What voice needs: [design note](voice.md).
Voice (owner, same day): like chat, heard by who is around, fading with distance and from the side he stands on; through
a car body or a wall duller. With a phone: call a friend whose number he has, sounding like a phone. Two-way radios,
to be bought for a gang (a crew of friends): one channel, press to talk, crackle, only some kilometres. Order: numbers,
texts and block/report first, then near voice, then calls, then crews with radios. Off until he turns it on, press to
talk by default, nothing recorded. Look at LiveKit (MIT/Apache) as the carrier before writing our own.

0.2 is out since 2026-12-24 (tag v0.2, server version 7 live, website links to setup and disk image). Update feed still to be signed.
Night of 2026-12-25, all on `final` (a35bde0, Windows, Mac and Linux builds passed), nothing released: crash reports; stop signs, three streets, Highbury
bridge, turns not allowed; resting car solid; lights fall with posts; bullet holes; rubble; fog, ice, wet roads, drops, wipers; vehicles of today;
people; thirteen remembered places; buses by the real schedule; traffic that clears; friends (game side). Server main 03fb61a is live (wet roads).
Coming, each on its branch: `speed` and `photoreal` (go in together), fixes on `bus`, `jams`, `motors`, `folk`, then `speedway` (needs a wider pack).
Decided (owner, 2026-12-25): contacts see each other on the map, near home too, unless one hides from all at once; strangers never; texts stay 30 days, reports 90; an account deleted on the website goes on the game server
by itself. Waits for the owner: the paragraph on the website's privacy page, and the right `users` get for the site token (server's README); then the server's `friends` may go live. After each bake: `python3 tools/city_transit.py london-on`, or no scheduled buses run.

Order after 0.2 (owner, 2026-12-24): 1 crash reports; 2 speed and quality together: 90 fps on a GTX 1080 at 1080p down town
for 95% of the frames, never looking worse, fewer hitches, automatic settings for weak computers, planes and helicopters
measured on routes of their own (far buildings and trees, loading ahead, haze), with horizon and height dial;
3 numbers, texts, block and report, then near voice, calls, crews with radios; 4 Delaware Speedway; 5 tasks, easter eggs,
gear, cards, film references, the fair; 6 sports; 7 three screens and VR; 8 Squirrel and the stunt of the day.
0.2.1 (owner, 2026-12-24: publish once tested): crash reports, stop signs that stand too far back, a moving car he backed through,
Dundas (McCormick to Highbury), Kilally Road and Sandford Street open although OpenStreetMap has them under construction.
Riding trains (owner's idea, same day), with the exploring tasks: run beside a slow freight, grab the ladder, walk the roofs, low bridges,
falls that hurt, police at the next crossing; standing on moving things first (flat car, pickup, bus), also for others online.
Quality means realism more than anything (owner, 2026-12-24): a change is better when it looks and moves more like the real London, measured
against photos and the way things behave, not when it is prettier, sharper or more colourful. Time won goes there first.

Weather one can feel (owner, 2026-12-24: fog, wet roads and ice patches, drops on windshields): fog brings headlights, slower traffic and its own icon;
ice is to be seen as a dull shine; wet roads freeze without snow, bridges first; roads stay wet far longer than a minute, longest when it is cold;
drops on the windshield from the driver's seat and on glass seen from outside, streaking back with speed, swept by wipers that move with the rain, snow
building up between sweeps. Dry under bridges and roofs. All of it measured with the speed work: drops only where a camera is near the glass.

Taking the bus (owner, 2026-12-24: "take a bus (and look up the routes and stuff)"; numbers, letters, signs, stops, streets and times must match for people who ride the
real ones; no logo). Built on branch `bus`: `cities/london-on.bus` (all 38 routes, 1,947 stops, 14,500 trips), belongs to one bake, so `python3 tools/city_transit.py london-on` after
every bake (`city_bake.py` does it); without it no bus of a line runs and stderr says so. What does not fit is in `tools/cities/london-on.bus.txt`, `tools/bus_check.py` compares
every trip with the schedule. Outside the dates of the schedule a day runs like the last of its kind, statutory holidays like a Sunday.
- Only buses within 385 m are drivers of Traffic; all others follow from the clock. Alone the clock is 20 times life, so it goes at life's pace while he waits at a stop, rides,
  follows a trip or drives a bus for his job, and slower still (`Env::pace`) while his bus is late. Among others the clock is everybody's: a bus he rides through the rush falls behind;
  he can skip ahead, and one 12 minutes down turns back at a time point (`Run::turns`).
- A bus never goes through a car: who blocks it gets the horn and backs off (`Agent::push`), a parked one is gone round, on a plaza too (`Run::side`); behind another bus at the
  pole it opens its doors where it is. Only people on foot make way for one that creeps.
- One pole for all ways of a stop that halt within 22 m, a second one with the same number where others halt (`poles()` in map.h, `poleOf()`).
- E and T at a stop come after doors, shops and the phone: `Keys::STOP`. On board they are his ride's.
- Tests: `busride`, `bustake`, `busends`, `busrest`, `buscheck`, `busclock`, `busnext`, `busmap`, `buswatch` lines, see `linux/buses.inc`.

Decided by the owner on 2026-12-25:
- Steering: more fun than true ("loosen the realism on the turning radius"). Keys and controller turn tighter and hold better in bends than life (`nimble` in
  crash.h). "Save the extra realism for the racing sim": race cars and a real steering wheel keep measured circles and tyres.
- Fire trucks are built on branch `fire`: pumper at eleven stations, fires and water (`src/fire.h`), an engine with three of a crew for wrecks near the player, four kinds of calls
  (`src/trades_fire.inc`). The pack has eleven stations with a building; one point near x -3553 z -7516 has none and gets no truck. Fires and engines that come by themselves are each game's own:
  online others see the player's truck, its lamps, hose and water, not what burns, so calls are refused there. A shared fire would need a message through the server.
- Who is shot stays down for a while, no blood. Cars pull over for the player's siren. First thing after 0.3 ("top of the list"): fire trucks. A red pumper at the
  real fire stations to drive, lights and siren by Vehicle::wails(), engines that come to burning cars and bad crashes, and jobs: race to a fire and put it out in time.
  Then voice near by, calls and crews with radios; then human models and faces (moved up from "later"); then the stories `tale-shift` and `tale-oval`, `locals` with a full bake,
  small leftovers of 0.3 (bridge side on Coldstream Road, last eaves, crowd at the speedway, woods in winter), voices of sports and trades, houses in Komoka, Kilworth and Delaware.
  From the traffic work, also 0.4: branch `traffic` has the siren, the bus that waited for left turners, arrivals and the worst jams (numbers and how to measure: head of `linux/play.inc`,
  words `gate`, `heeds`, `through=v,1`, `held`, `junction`). Cars at 23:00 were checked and are right: comment at `townTraffic()` in `src/traffic.h`. Still open: cars that brush each other by
  half a metre where two lanes turn into one, and a river that once lost its reflections with the camera still (seen in takes for pictures, not reproduced).
  Ads of businesses (owner, 2026-12-25): paid per view, not per month. The server keeps what is left of each pack and tells the game which ads run, so they come and stop without a new version;
  sponsored tasks use the same road. A view counts once in some minutes per player, and fewer an hour than now. Near an ad a prompt "view close up": the ad large on the screen, name and
  address of the shop, a pin on the map, its website only after he says yes. Close looks are counted beside the views, as a sum, never by whom. Not while driving fast, one key to leave.
  After that: racing sim (three screens, wheels, racing friends), VR, Squirrel with the stunt of the day, jobs without an update, film references, Steam.
- Split agreed by the owner on 2026-12-25: 0.4 is fire trucks (`fire`), traffic and siren (`traffic`), glitches (`looks`), voice (`voice`), ads close up, per view and sponsored tasks
  (`adview`), shops corrected (next bake), shells and bullets that hit trains (owner shot one with the tank and it went straight through: `W.ray` and `carsRay` know no trains; `Trains::touch` does): bang, hole,
  smoke or fire on that car, the brakes come on when alone, fire engine and police come. Creeks and rivers with banks one can climb down (branch `banks`, owner: "every single creek is a deep crack"), retaining walls where the city has them. The timetable goes by the clock and stays the same for everybody: a hit train only loses time on it when he plays alone (`Trains::hurt`; `Trains::engine` is set to `Fires::call` where `fire` is merged). 0.5: people and faces, `tale-shift`, `tale-oval`, `locals`, houses in Komoka, Kilworth and Delaware.
- Army (owner said yes, 2026-12-25), for 0.4, same branch as shells that hit trains: five stars in the tank or the armoured vehicle starts a hidden clock of 10 minutes real time (owner, 2026-12-26,
  until he has tried it; 20 was too long.). Today nothing stops a tank: `Garage::hurt` takes 3 %, spikes nothing. No clock on screen, police radio tells: army called, five minutes out, two minutes out.
  Losing the police stops it, changing vehicles does not. Then two armoured vehicles and a tank from different sides, police pull back and close streets. Hits break it in steps: smoke, a track off
  (turns only), turret jams, fire and he must get out; the back is weakest. Theirs break too. On foot the army holds fire and police arrest. Ordinary cars at five stars stay as they are.
  Branch `army4` has it for 0.4 (`src/army.h`, 2026-12-26). How hard it is: `THEIR_SHELL` and `THEIR_ROUND`, the share of what his own hits do. Measured with scripted fights (`duel`, `armylog` in `linux/army.inc`),
  which aim better than a person: who only sits there burns after 140 to 265 s, who stands and shoots wins in 60 to 160 s,
  who drives and shoots wins in 50 to 115 s and is hardly hit. Rather easy: if the owner finds it so, raise those two. Police bullets no longer wear armour down,
  a tank that stood among them blew up after six minutes. Their tank is `ARMY_TANK`, plates over name and mark. Nobody has played it by hand yet.
  Next big job after the map, ahead of bus trips.
- Real houses, street by street (owner, 2026-12-26), after the army. Trial on Princess Avenue: Astra found and looked at photographs of 14 of some 40 houses there and describes each (storeys, wall,
  trim, roof, porch, windows, ornament); texts alone name style and year of nearly all, from the City's heritage register, which covers the whole city. Photographs stay outside the repository, they are
  for looking only. Order: 1. the house kit learns the missing parts, chosen per house in the data: carved front gable, canted bay and oriel, porch kinds, curved window heads with hoods, eave brackets,
  side hall front. 2. Astra fills them in per street and compares picture and photograph. 3. Houses without a photograph take style and year from the register, else what is usual in their street.
- Casino (owner, 2026-12-26, low priority): every game in the hall can be played, and like the real thing. Today: slots, blackjack, roulette. Missing: poker (a table with others), baccarat, craps, the
  wheel of fortune, and machines that differ from each other; chips, cards and hands that are seen to move, dealers who deal.
- Owner, 2026-12-26: wants an update out for his friends the same night. Set by the agent: it is a step on the way, not 0.4: what is merged by then, new map, all steps of the release day below; army, traffic, people, break-ins and voice stay for 0.4.
  Changed the same day by the owner: 0.4 itself today if possible, released with or without him playing it first, friends report what they find. Branch `zero4`: final plus trades, people, tale-shift, traffic,
  armour-army, breakin. What is not solid stays out. Not in it: voice (no real microphone tried), real houses, bus trips, ads. `final` stays the fallback (0.3.1).
  Released as v0.4 on 2026-12-26 from `zero4`. The owner does not mind starting over: an old save is no reason to hold something back, but the notes say so when others would lose theirs.
  Left for the next update: tourists' cameras and brass buttons on the new people, the board stands off the pack, ragged shade under raised arms, a hole at the knee of a crouching skirt; Wellington and Exeter jams at 17:00, a third of
  the drivers never moves for the siren (SUMO as a tool on our side for signal times and counts, its rule: left lane to the left, all others to the right, nobody changes lanes); STREETS batches (branch `streets`).
- 0.4 release day: the pack goes from 15 to 16 with `banks` and the ground beside water moves by metres. Nothing online compares packs, only `VERSION` in `src/net.h`: raise it there and in the
  server together, server first, or 0.3 and 0.4 players meet at different heights.
- Bigger planes (owner, 2026-12-25), for 0.5. Today `VK_PLANE` is one small propeller plane, nothing larger stands at the airport or flies over. In this order: a regional plane with two propellers and
  a mid-size jet at the terminal, that land and take off over the city a few times a day and are heard below; then the regional plane to fly, with a job (passengers or freight on time); the jet
  to fly last, the map is small for it. Invented airlines, no real liveries.
- Owner, 2026-12-25, evening: all of 0.5 belongs to 0.4 now, also people and faces, break-ins and the houses of Komoka, Kilworth and Delaware. Villages, `locals` and `banks` share one full bake.
- After 0.4 comes a break (owner, 2026-12-25): 5 to 10 friends test for a long time, on the public 0.4. Meanwhile only fixes of what they find, as small updates, nothing new for 0.5.
  For 0.4 therefore: (a) a key "something is wrong here": he writes a sentence, the game adds picture, street and place, version, graphics card and the end of the log, shows what goes along, sends
  only when he says so. Extend `src/report.h` (sends crashes already, `POST /report`) and its server side, limits on size and number, kept where only the operator reads. Works alone and online.
  Built on branch `report` of both repositories (2026-12-25), with the speed of each session: key 0; asked once at the first start of 0.4, nothing goes before the answer; an old `reports.off` stays no.
  The server keeps both as files for 90 days (`src/inbox.js`); the website's error log hears of each report, without its picture, and of the speed once a day. Server first, then the game: an old server says 404 and the game waits.
  (b) the server and voice with 10 to 20 made-up players at once, for hours, before the release. (c) updates from 0.3 to 0.4 on Windows and Mac tried by the owner.
- After the long test, 0.5: racing with wheels, three screens and friends, stunt of the day and Squirrel, jobs that come without an update, bigger planes (moved up from 0.6). Then Steam, VR,
  film references. Set by the agent on 2026-12-25 after he asked what is in 0.5 now.
- A reason to come back (owner, 2026-12-29, after an article on game loops): these four come BEFORE more work on realism, once stunt of the day and the bigger planes are done.
  1. Ranks that open doors. Today `src/stamps.h` gives 5 percent more breath and an extra pocket. Instead: better jobs, the bus yard, the airfield, a race team.
  2. A small business to buy: people to hire, a front that changes on the street. The big one, and what money is for: nine hours of play leave some $95,000 and little to want.
  3. Today in London, a card on the phone: one job, one event, one place a day, the stunt of the day beside it.
  4. A quiet next goal when a game is opened, such as what is missing for a house he looked at. The smallest.
  Not wanted: XP bars, streaks for coming daily, grinding. Real shops are not for sale, the businesses to buy are invented.
  Ask of each new thing: is it fun for five minutes without a reward; does it give something he wants to use tomorrow; is London more real by it, or less; does he know what to do next.
- From a friend who played 0.3 (2026-12-25), for 0.4: signals on the far side by OTM Book 12, cars per street by the City's daily counts, small streets quieter, signs by OTM (all branch `traffic`). Speed
  limits and the bus timetable are the City's and the transit agency's open data already. Dundas Street between downtown and Lyle rougher: closed fronts, posters, murals and tags on blank walls, worn
  walks, buzzing neon, people out late, a cruiser passing more often. With respect: nobody homeless or sick as a joke, no shelter marked, no real shop shown as run down or shady. No machete and nobody made
  after a real person of the street: an everyday thing instead, a hockey stick. Bus and city police are FOREST CITY TRANSIT and FOREST CITY POLICE (owner, 2026-12-25, changed his mind); O.P.P. stays.
- Astra's finds still open for 0.4 (branch playtest, sessions 4 and 5, 2026-12-25; 1 and 9 went to `trades`):
  - people of a story have no body: he walks into them and talks from inside;
  - in a talk he does not turn to the one who speaks, and stands with his back to them;
  - ONE MORE SUMMER: the Bandit has neither the dent over the left rear wheel nor the dust its text speaks of;
  - the banner after a night in the cells runs under the open phone;
  - the ring of the coffee shop job, x 47 z -34, lies half in the ploughed snow;
  - "The shadow on dundas" in the list of finished chapters wants a capital D;
  - "Let the time go by until then" wakes him 90 minutes early: say that this is time for the trip;
  - sessions on foot, in winter and a second flight, 2026-12-26: Saint Paul's Cathedral, E inside the open doors puts him back on the grass; no hint for fishing right beside Earl at the Forks, x -573 z 261 (`banks` moves the spot, look again); awning still over a third of the picture at x -21 z -81; Filthy Rebena Vintage, x 57 z -24, sells behind a closed grille; in falling snow the rear window is white but the inside mirror clear, and the icon by the clock shows rain; a parked car without snow at x 968 z -1682; "HUGE AIR, 109 m" over a grass bank of the 401, too long, not proven;
  - crimes and menus, 2026-12-26: a stolen police car wipes all stars, E takes a police call at once whatever the stars (`src/missions.h` 3261), the worst of them; copying a saved game cuts its name (`src/games_page.h` 71); camera saw only pavement beside a wall at x -1 z 12, once; bus panel over RELEASED; stats count miles beside km/h; nothing says that an arrest or the hospital takes half the money; "Eat a hot dog" under fire; "H Live here" on a house that must be bought; arrows at Gearbox do nothing with Arcade; TROUBLE and HUGE AIR banners stand over the road;
  - full bake of `banks` and `villages` ran on 2026-12-26 (30 min, pack in gridlock-02-banks/build/full, 92.1 MB against 77.6: GitHub takes no file over 100, make it smaller). It crashed while loading, fixed in `banks` (`town_lines.h`). Not in final yet: long dark strips and a crease in the lawn at the Forks near x -600 z 290, picture gridlock-02-banks/build/chk/forks; a glittering line along the water there. Building sites, slabs, overpasses and villages looked right from the air. Still to do: hidden cards, walk, frame times (Forks 17.1 against 15.4 ms), grey strip behind Mud Creek, a reviewer for `banks` and `trades`;
  - RULE (owner, 2026-12-26): a story is always available if possible, at any hour, season and weather. Done so far: Doreen on, Walt until nine, closed ones grey on the map, any wait over two hours can be skipped.
    Open: something for the night (`tale-shift`, SECOND SHIFT, is one: moved up), for rain and winter, and a check that walks through a year hour by hour and names the gaps;
  - STREETS (owner, 2026-12-26), next big job, before the army: walk every street without cars and people and find what is wrong: fences and buildings across sidewalks, medians in the wrong
    place, bad curves, missing walkways and paths. A program goes along every sidewalk, path and median of the pack, Astra looks at pictures of what it cannot judge and of streets chosen by lot.
    All bike paths and walking trails belong on the small map and the big one. Fences and hedges on sidewalks and paths are left out since 0.3.1 (`townFences`);
  - people in stories speak their lines out loud, realistic voices (owner, 2026-12-26, for later);
  - ideas: show the photograph in HIGH WATER; pay is out of balance (a box of tarts over 889 m $502, four hours of coffee $216).
- Owner, 2026-12-25, night: the new people are good enough for 0.4, only faults are fixed; the army clock never resets by getting out, only busted, dead or police lost; sponsored task $49 a month, ads $10 per 1,000 views; he tests 0.4 on a Windows computer and a Mac too before friends get it.
- Left open by the branches that stopped on 2026-12-25, for 0.4:
  - grass blades (`src/turf.h`) are switched off in `game.h`: from 5 m on they stand out as black specks;
  - Coldstream Road, x -13415 z 2400: the railway bridge is narrower than the road (`tools/city_rail.py`, then bake); Hamilton Road 2398, 330: stop line across the side street's crossing; doors on a high plinth without steps; snow banks flat and stretched;
  - traffic: merged for 0.4, the ten crossings repeated on the merged state and one new jam taken out on `traffic4` (nobody passes a left turner on the left in the queue at a light any more). Unfinished on `traffic-next`, local in gridlock-02-traffic: signal heads face the wrong way in 0.3 (690 of 1509 approaches see none), some crossings lose all lights with the first fix; the City's daily counts were only a check and never set the cars, quiet streets carry 416 an hour instead of about 30; no stop line at any of 4375 STOP signs; 156 km of road have another limit than the City's. Counts and limits need a bake;
  - voice (branch `voice` of both repositories, game ea6ca70, server b5abdac): complete, waits for a reviewer. Two hours with 20 speakers: memory levels off at 10 MB of heap. Untried: any real microphone, a Mac, two real lines through the tunnel, a 0.3 game beside it, two on the same bus;
  - tales: SECOND SHIFT is on since `traffic4`, all eight chapters played by script; LEFTS ONLY is in, race night by keys was never played;
  - fire: of a crew that packs up two men could not reach the door for a minute; a car and a grass call were never put out by the test's crude aim;
  - people (branch `people4`): what is left open is in its commits; pictures of anybody in working clothes, of the stories, in ties: script line `duty` in `linux/play.inc`;
- Break-ins (owner, 2026-12-25), for 0.4: only select houses, and invented shops, warehouses, storage units, freight cars. Anywhere else the door says why not, in the voice of who stands there:
  "There are cameras here", "I hear a dog", a light goes on, a neighbour looks out; many lines, one place keeps its own. Select houses are ones nobody lives in (empty, for sale, being built), never
  one that stands for a real family's home, and real shops always refuse. By night, a door or window to force, alarm or dog by chance, what the backpack holds, the meter drops, wanted if seen,
  sold at an invented pawn shop. The other side: a job as night guard. Needs a few rooms inside, done well.
- Break-ins, state on 2026-12-25 (branch `breakin`, stopped for the week's usage, goes on Monday 28 December after 17:00). Works: trying any door, 37 places (14 houses for sale, 8 shops of invented chains, 8 warehouses,
  4 storage rows, 3 freight cars), three ways in, alarm, dog, flashlight, load, the pawnbroker LOST & PROFIT (Talbot Pawn is a real shop, not used), night watch at 3 warehouses. Alone only.
  On 2026-12-26 (branch `breakin4`), by script on the merged state: every kind in, loot, out; the sale; caught. A place is bare with the first thing taken, no longer when he leaves, so a save made inside knows it; an arrest anywhere
  empties the bag; inside with stars the police come in after 45 s by the clock alone, in a yard no car reached the door. Saves with loot and bare places, and one from before break-ins, load.
  Open: (c) a lone "I" inside a hint is drawn as the key I (seen once), so read the lines of `burgle_lines.inc` on the screen, 16 have one; (d) the prompt does not come at doors on top of high stairs,
  and lamp and curtain were not seen on a picture yet; (e) not played: the back ways out, the alarm box, the dog awake, the night watch letting him run, the pad, a second visit; (f) by script the police saw him once at the first shop and once at the window of the second house, both right; (g) mingw, Mac and clang 14 not compiled
  (clang 14 is in the image `forest-old` of the dev VM, mingw in `forest-win`); (h) online: the server would have to hold which place is open, bare or taken from, and rooms of `dens.h` sink solids of the city for this player only.
- 0.3 waits for nothing else: buses, trucks, weather, look, speed (sunset too), traffic, speedway with the wide map, friends (numbers, texts, map of contacts), skateboard away.
  He plays a test copy first. Old saves need not load and 0.2 need not work beside it: nobody plays yet.
- Realism may cost some frame rate. How far was set by the agent and told to him, he did not object: 72 a second for 95 % of pictures on a GTX 1080 at 1080p.
- For the version after 0.3, each on a branch of its own: `stories` with `tale-shift`, `tale-water`, `tale-oak`, `tale-oval`; `trades` (trailers, plough, tow, garbage, then repossession);
  `sports`; `explore` (gear page, load of 4 or 10 with a backpack, weapons count, 40 cards, trains, fair); `locals` (shops; each task with a switch to take it out; observatory);
  `custom` (paint, stripes, flames, wheels at a shop); `real-downtown`, `real-houses`, `real-street`, `motors`, `real-sound`, `real-sky` (stars, moon and planets as over London at that minute).
- Tracks in snow and ice fade. Passing cars may play a real station loud enough to look for it on the dial; no broadcast music in clips.
- Map online: contacts see each other with name at once, one switch hides from all, strangers have no dot. Texts 30 days, reported ones 90, read only for reports, suspected abuse and upkeep.
- Later: human bodies and faces. After four rounds of formulas in `src/characters.h` they still read as dolls close by, and that is all right for now. Next step then: a prototype on a base
  mesh with a free licence (MakeHuman and the like, check each licence), twelve people beside the present ones, before anything is changed.
