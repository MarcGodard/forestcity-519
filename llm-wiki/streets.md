---
type: Reference
title: Sidewalks, Paths, Curbs and Dead Ends
description: Where sidewalks and paths come from, how the pack tells the game about them, how a program walks the whole city, and how single tiles are baked again.
tags: [london, streets, sidewalks, paths, pack]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-26T15:00:00-05:00"
sources:
  - id: city-sidewalks
    resource: https://maps.london.ca/server/rest/services/OpenData/OpenData_Transportation/MapServer/4
    title: Sidewalks, open data of the City of London, under its Terms of Use
  - id: city-walkways
    resource: https://maps.london.ca/server/rest/services/OpenData/OpenData_Transportation/MapServer/6
    title: Walkways, the same
  - id: city-trails
    resource: https://maps.london.ca/server/rest/services/OpenData/OpenData_BaseMaps/MapServer/43
    title: Trails, the same
---

# Sidewalks, Paths, Curbs and Dead Ends

Owner, 2026-12-26: walk every street without cars and people and find what is wrong.

## What was wrong

Until 0.4 the baker laid a sidewalk by rule on both sides of nearly every street: 2,685 km. The City has
surveyed 1,687 km, on one side of many streets, on none of others, and a metre or two from where the rule
put it. Most fences, hedges, poles and houses "on the sidewalk" stood right; the sidewalk did not.

## Now

- `tools/city_walks.py` brings the survey into the baker (`pave`), crossings of OpenStreetMap (`ramp`: from
  sidewalk to curb, and an opening in an island) and the City's walkways. A street the City has not measured
  (villages) keeps the rule; so do paved fronts down town (`core`).
- Lines in the text of the pack: `walk=` (road, side, offsets every 5 m: where people on foot go,
  `TownRoad::walk`), `ramp=` (crossings with their paint and plates), `bulb=` (how cars turn in a dead end),
  `path=` (both maps, `tools/city_paths.py`). A pack without them behaves as before.
- At a driveway the sidewalk runs through at its own height and the drive climbs to it: layers `TC_LOT` and
  `TC_APRON` may carry heights, in the place where a bank has its depth, below zero.
- People on foot follow the pack, and so do cars in dead ends: two players online need the same one.

## People on foot

`WalkNet::buildTown` in `src/street_life.h` fits the rounded `path=` lines to the ground and joins them
to other paths and the ends of crossings and sidewalks. Check the ground and bridge clearance before
joining a gap. At Oxford and Blackfriars some mapped trail runs meet asphalt at grade in the pack.
`Traffic::parkway` in `src/traffic.h` uses the same links for a bicycle on the Thames Valley Parkway.

`Life::footfall` estimates moving people per 100 m of one sidewalk. At 1.3 m/s each corresponds to 46.8
passers an hour. The [Dundas count, figure 3](https://london.lillianskinner.ca/Meetings%2FCivic%20Works%20Committee%2F2021%2F11-02%2FAgenda_Revised.pdf#page=16)
recorded 4,490 on both sides from 7 am to 11 pm on 8 September 2021. The hourly curve integrates to
about that many. Where a study gives crossings, use the relevant leg or average the four approaches.
See [Kent](https://london.ca/sites/default/files/2025-11/1094X_550%20Ridout%20Street%20North%20and%2082-90%20Kent%20Street_OPA%20and%20ZBA%20Application_Traffic%20Report.pdf#page=43),
[Dundas at Quebec](https://london.ca/sites/default/files/2025-06/Transportation%20Impact%20Assessment.pdf#page=102),
[Beaverbrook](https://london.ca/sites/default/files/2023-11/T21505-Beaverbrook-TIS-FullReportAODA_20231109.pdf#page=124)
and [Western](https://pub-london.escribemeetings.com/filestream.ashx?DocumentId=118674).
Other blocks, hours and recreational use are estimates.

The script word `walkers=100` counts people nearby and metres of each kind of way within a 100 m
radius. It includes distant figures. Crossings, people at sites and Parkway riders have separate counts.

## Walk the city

    uv run tools/city_walk.py look cities/london-on.city build/walk      7 minutes, five cores
    GRIDLOCK_WAYS=build/walk/ways.bin, word sidewalks=k,n                parts of 48, four games at once in 26 GB: each holds 5 to 6 GB and grows
    uv run tools/city_walk.py table build/walk [batch]

The first reads the pack and the open data, the second asks the bodies of the game itself what stands in the way.
Word `walknet` tells what lies under the ways of people on foot. Numbers are there to be compared, not to reach zero:
paths through buildings, bridges and stairs are found as well.

Whole city, places, pack of 0.4 and pack of 0.4.1 (2026-12-26):

| Found | 0.4 | 0.4.1 |
|---|---|---|
| sidewalk that London does not have | 7,301 (1,117 km) | 1,921 (123 km, most in villages the City has not measured) |
| surveyed sidewalk missing | 1,221 | 14 |
| sidewalk or path shut by something | 969 | 339 |
| sidewalk or path narrowed | 1,325 | 235 |
| cycleway, path, footpath missing | 982 | 22 |
| path stops short of the street | 190 | 28 |
| curb without its face | 2,199 (58 km) | 1,183 (9 km) |
| curb under a car's wheel across a junction | 2,294 | 153 |
| median across a crossing | 318 | 5 |
| people's ways along streets on a sidewalk | 79 % | 99 % |
| sidewalk with a gap | 40 | 226 |
| curb: spike, jog, crumb | 2,197 | 3,216 |
| median missing or cut short | 343 | 423 |

The last three rows are worse. Gaps are mostly some metres at a drive or a corner; spikes and crumbs looked at from above are a hand
wide. "Drop on the way" of 10 m and more is the checker, which begins on an awning above the sidewalk.

## Single tiles

    KEEP=build/state.o uv run --with cloudpickle tools/city_bake.py london-on
    uv run tools/city_patch.py build/state.o cities/london-on.city x0 z0 x1 z1

The state is all that comes before the tiles (18 minutes, 400 MB). With it 16 tiles take 40 seconds and the whole city
a quarter of an hour. Good for changes in `tile()` and in `tools/city_walks.py`. Streets, houses, heights and names are
in the head of the pack and need `city_bake.py`. With nothing changed in the code every tile came out byte for byte.

## Traps

- The City's line of a sidewalk is its middle. Its width comes from the attribute, not from `walkedge`.
- `road.json` has every curb; streets of OpenStreetMap lie up to some metres beside its middle.
- A new layer in `citydata` is on one computer only until it is copied to the other.
- What changes the ground before a door changes the door: steps are built where it is no longer sidewalk.
- Lots and drives by a sidewalk lie 14 cm higher than before. Ground that `tile()` makes itself (forecourts) has to join `raised`, or it lies in a hole.
- `Town::get` keeps every tile it unpacks: whoever asks about the whole city at the start holds a `Town::Glance`.
- Left: lots against gravel shoulders, decks of service roads and the speedway track have a step of 14 cm without a face, about 1 km in all (first run); medians not touched.
