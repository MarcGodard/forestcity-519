---
type: Findings
title: Play Tests by Astra
description: What ten scripted play sessions found on 25 December 2026, with places; some of it is fixed since.
tags: [gridlock, bugs, playtest]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-26T20:30:00-05:00"
sources:
  - id: code
    resource: https://github.com/MarcGodard/forestcity-519/blob/main/linux/play.inc
    title: Scripted runs
---

Not gone through since 0.4 and 0.4.1: look at the place or the code before you fix one. The program that plays step by step is on branch `playtest` (`linux/step.inc`).

# Play tests by Astra, checked

Pictures: build/playtest/out/SESSION/room/pics/NNNN.jpg. "seen": I looked at the picture. "code": I found the reason in the source.

## Broken
1. A bus trip planned on the map is dropped the moment one gets off at the right stop: "You have left your bus trip", pin and last walk gone. newcomer 0079, 0080. Queens at Ridout, x -371 z -7. code: src/bus_page.h tick(): `nearest` still holds the distance to the stop where he got on (0 m), so `d > nearest + 160` is true before `step++` is reached. Happens on every ride longer than 160 m.

## Looks wrong
1. City bus, rear doors open: the lower half of the doorway is a solid white panel, seats stand right behind it. newcomer 0072, 0074. Dundas at Adelaide, x 1432 z -571. seen.

## Confusing
1. At the bus stop pin E sells a $165 outfit of the shop behind it, the panel of the stop does not come; one has to step into the road for it. newcomer 0063 to 0065, x 1431 z -572. seen.
2. The bus one waits for stands there with open doors, and the only hint is "F Steal the City Bus". Nothing says to go to the front door (7 m from the pin). newcomer 0070 to 0075. seen.
3. In the bus the list of stops says "E Go there" while the bar below says "E Ring the bell"; the stop of one's own trip is not marked in the list. newcomer 0079. seen.
4. Map with a bus trip: the panel covers the place one wants to go to and the end of the walk. newcomer 0059. seen.
5. The hint at the stop says "M Routes, trips", but M opens the plain map, T is needed for the buses. newcomer 0057. seen.
6. Church: E starts a walk of about 26 s round the building with no word about it. newcomer 0015 to 0019, x -58 z -451. seen.

## Ideas
1. Big banners after a good deed sit over the figure and come one after the other. newcomer 0033. seen.
2. The phone has "next" (T) but no "back".

# Session 2 flyer and 3 driver (build with final of 25 Dec, 22:40)

## Broken
1. Looking to the side from the curb lane puts the camera inside or under a shop awning: a dark blue slab covers most of the picture. driver 0010, 0011, 0014. Richmond at Carling, x -20 z -76, looking to 277 degrees. seen; the awning of the shop on the right is in 0009.

## Looks wrong
1. A car that is made see-through because it stands between camera and player keeps its driver solid: he sits in mid air over the hood. driver 0063, Highway 401, x 2057 z 7935. seen.
2. Scraping the median at 96 km/h offers the replay "HARD STOP". driver 0058.
3. No stop line on Carling where it meets Talbot under a STOP sign. driver 0019, 0020, x -190 z -20. For traffic.

## For villages, to check there
- bare slabs, Evans Boulevard and Maguire Drive (Pond Mills): x 5010 to 5550, z 2550 to 3190. flyer 0041, 0046.
- bare slabs, Buroak Drive (Masonville): around x -5700 z -4900. flyer 0066, 0071.
- trees growing out of slabs, Scanlan Street (Argyle): x 8920 z 80. flyer 0027.
- lone house in a field without a drive, near Colonel Talbot Road: x -5530 z 5740. flyer 0085.

Fixed in final the same night (6f596cb): awning in front of the camera, driver in mid air, HARD STOP on a scrape.

# Session 4 jobs and 5 stories (final of 25 Dec, 22:40)

## Broken
1. Garbage truck on a Sunday: the hint "E: start a round, two at the back" stays, E does nothing. jobs 0066 to 0071, x 1210 z 6661. code: src/trades_bins.inc binman(): dueNear() fails and says "No street round here has its day today" once, the next tick writes the old hint over it. On Monday it works (0088).
2. People of a story have no body: one can walk into Walt and talk from inside him. stories 0075 to 0079, x 2361 z -1650, on foot, no rig jump. (0030, 0062 look the same but there the rig had put the player on the spot.)
3. In a talk the player does not turn to who speaks: he stands with his back to Iris. stories 0007, 0009. seen.

## Looks wrong
1. ONE MORE SUMMER: the Bandit is to have a dent over the left rear wheel and twenty years of dust. It is shiny and whole. stories 0084, 0086, 0087, x 3552 z -900. seen.
2. The big banner after a night in the cells runs under the phone when that is open. jobs 0028. seen.
3. Coffee shop job: the ring lies half inside the bank of ploughed snow. jobs 0084, x 47 z -34. seen.
4. List of chapters done: "The shadow on dundas", small d. stories 0049. seen.

## Confusing
1. "ENTER: let the time go by until then" for 9:00 wakes him at 7:31, for 11:00 at 9:30. stories 0021 to 0024, 0049, 0050. If that is time for the way, it should say so.
2. "Get back in the truck, or the job is over" while he sits in another work truck; the new truck gives no work until the 90 s are over, and nothing says so. jobs 0050 to 0055.

## Ideas
1. Show Iris's photograph; the story is about looking at it, and only a line of text describes it. stories 0008 to 0011.
2. Pay: one box of tarts, 889 m, brought $502; four hours in the coffee shop $216. (The rig had shortened the way, so time and tip were at their best.)

# Sessions 6 second flight, 7 on foot, 8 winter, and a replay (final of 25 Dec, 23:42; the baked city is still the old one)

## Replay of fixes
- A scrape along the median at speed is called SCRAPED BY now. check 0010.
- Awning at Richmond and Carling: at x -20 z -76 the view is clear (check 0002, 0003). Five metres on, x -21 z -81, the awning still covers the lower right third of the picture (check 0004).

## Broken
1. Saint Paul's: standing inside the open doors, E "go in" sets him back on the grass before the steps, then he walks in. foot 0041, 0042, 0043; x -15 z -231 to x -19 z -230.
2. Fishing at the Forks: right beside Earl there is no hint and E does nothing, some metres north of him it works. foot 0055 to 0065, x -573 z 261.

## Looks wrong
1. Filthy Rebena Vintage sells clothes at 11 in the morning behind a closed grille. foot 0006, 0011, x 57 z -24. seen.
2. Falling snow: rear window white from outside, inside mirror quite clear. winter 0038, 0039, 0051. seen.
3. Falling snow has the icon with rain drops beside the clock. winter 0025, 0026, 0051. seen.
4. Parked car with bare roof between hedges and steps full of snow, while it snows. winter 0021, x 968 z -1682. seen.
5. HUGE AIR, 109 m, 2 m up, $815 for leaving the 402 over a grass bank at 97 km/h; he had moved about 100 m between two pictures and in the first he is on the grass. Not proven. check 0009, 0010.

## For villages: more bare slabs
- Killally Road (Fanshawe): x 2720 to 3460, z -5980 to -5570. flyer2 0041 to 0050.
- Upperpoint Avenue (Byron): x -9010 to -8865, z 2610 to 2790. flyer2 0061 to 0064.
- White Oak Road: x -185 to -60, z 5435 to 5545. flyer2 0029 to 0032.
- Triangle of slabs across a dark yard, near Newbold Court: x 2830 to 2875, z 5370 to 5460. flyer2 0023 to 0026.

# Sessions 9 crimes and 10 menus (same build)

## Broken
1. A stolen police car clears all stars: sit in it, press E "Answer police calls", and with officers aiming at him the stars are gone at once; E again hands the badge back. crime 0063, 0064 (3 stars), 0066, 0067 (5), 0069, 0070 (2, earned without the rig). code: src/missions.h 3261 offers the job whatever the stars are.
2. Camera flat on the pavement, nothing else to see, when he stands at the wall of a house and turns. crime 0012, 0013, x -1 z 12, looking to 77 degrees. Seen once.
3. Copy of a saved game: "since Dec 26" becomes "since Dec 2 (copy)". menus2 0075, 0079. code: src/games_page.h 71 cuts the name at 26 letters.

## Looks wrong
1. The bus panel lies over the text RELEASED before the police station. crime 0025, 0043, every time, as he wakes up at a bus stop.
2. Stats count distances in MI, everything else is metric. menus2 0050.
3. Police cars and station still say London Police: the new name is only in tools/cities/london-on.json and waits for the bake. crime 0027, 0069.

## Confusing
1. The fine is told nowhere: after an arrest or hospital half the money is gone ($100 to 50, 50 to 25, 25 to 13, 13 to 7). crime 0025, 0043, 0049, 0057.
2. "Hurt? Eat a hot dog from a cart" at 10 % health under fire of five stars. crime 0055.
3. The map offers "H Live here" on a house that has to be bought. menus2 0037.
4. Options, Gearbox with Driving on Arcade: arrows that do nothing. menus2 0067, 0068.
5. Big TROUBLE banner over the road in a chase. crime 0038. (Same thing the owner said about points.)
