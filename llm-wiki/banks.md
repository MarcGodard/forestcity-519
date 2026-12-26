---
type: Reference
title: Banks of Creeks and Rivers
description: Where the slopes, water levels and river walls come from, how the pack stores them, how the game stands on them, and how to test a change.
tags: [london, water, terrain, pack]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-25T21:30:00-05:00"
sources:
  - id: hrdem
    resource: https://open.canada.ca/data/en/dataset/957782bf-847c-4644-a757-e383c0057995
    title: High Resolution Digital Elevation Model (lidar, 1 m), Natural Resources Canada, Open Government Licence - Canada
  - id: city-walls
    resource: https://maps.london.ca/server/rest/services/OpenData/OpenData_BaseMaps/MapServer/48
    title: Walls, open data of the City of London, under its Terms of Use
  - id: commons
    resource: https://commons.wikimedia.org/
    title: Wikimedia Commons, photographs at the Forks, Harris Park and along the Thames, looked at only
---

# Banks of Creeks and Rivers

Owner, 2026-12-25: creeks were deep cracks; he wants to climb down, more of a slope, with retaining
walls in some places, above all along the Thames in the city.

## Measured

`tools/city_banks.py` lays a cross profile every 25 m over every creek, river and pond of the map (65,517)
and reads them off the lidar: level of the water, height and reach of the bank, width of the channel.
Result: `tools/cities/london-on.banks.json`. Middle values: creeks 0.7 m high, river shores 1.0 m.
The grid is Lambert and lies turned by 12 degrees here; every point is projected by itself.
Run it again only when the map's water changes.

## Baked

- `Land.water()` in `tools/city_hills.py`: level of the water per corner of the 16 m grid, never above the
  land (0.45 m below it at least, 1.0 at a river) and never deeper below the lowest land near it than the
  bank is high and 0.6 m more: outside the city lidar and contour lines do not agree.
- `tools/city_shore.py`: rings round the water. Each corner knows how far it lies below the land. What is
  laid flat (streets, paths, lots, houses, tracks, courts) keeps its height; the bank gets steeper
  towards it, and what finds no room stays an upright shore.
- `quays` in `tools/cities/london-on.json`: river walls out of the City's layer Walls, on their true line
  (within 7 m of the shore, the West London dyke up to 26 m). Before a wall lies low ground down to the
  water, as the aerial photographs show; paths on it go down with it. `rail`: 1 where one is known or
  likely. What a wall is made of is guessed but for the Forks. The low ground is the strip between wall and
  nearest water, never past another wall, and runs out to nothing where it ends in a lawn. Where the map
  has the wall standing in the river, the land is filled up to it: the wall is surveyed, the shore is not. `shores_as_they_are`: boxes that keep
  upright shores. `riversteps` among the things: the City's steps down a bank.
- A bank ends at the first path, street or lot. Going on behind it dug a pit there. It ends at the mouth
  of a pipe as well (`behind()`), or the head wall stood on a hill of its own. A creek that just stops
  near a street or a lot has a pipe there; a ditch under the edge of a street is moved out beside it.
- What cracks the ground: a long side with no corners on it (a splinter carries the depth of its far end
  along it), one of two neighbours simplified after they were cut, and `segmentize()` of a polygon, which
  mends the result and may drop most of it. Use it on the outline.
- The two tiles at an edge may have other rings: both put a corner there every two metres.
- A path crosses a creek on planks, and a river where the map has a bridge; a lane goes over a culvert.
- A layer of a tile with bit 128 in its class has a number for each corner: centimetres below the land, for
  water the depth of its bed. Bit 128 in the overview: a bank in this cell. All corners and indices
  are stored as steps, low bytes first, triangles from neighbour to neighbour (`lace()`), which made room
  for the banks: since the shores wave they take some 10 % all the same. `squeeze()` at the end of a bake wins 4 % back.

## In the game

- `Town::lift()` is the ground with its banks. `Town::plain()` is without: decks, raised roads and tops of
  walls go by that. `Town::dip()` is the difference; it unpacks a tile, so never ask while one is read.
- Land lies `CURB` above the grid, water does not: a slope starts `CURB` higher than hill minus deep.
- Rings need `constrained_delaunay_triangles`. Ear clipping joins corners along one ring, and the slope
  becomes terraces; it also throws away corners on a straight side.
- The rim of a shore is no material of its own: how much bare earth shows goes into the roughness of the
  grass, which is blended between corners, and so does the depth of water. `param` and `emis` are flat over
  a triangle and show its edges. A colour redder than green makes the grass shader draw a ploughed field.
- Wading below 1.15 m, else he swims. A car fords what does not reach its middle.

## Tests

`uv run tools/city_ground.py cities/london-on.city all` after every bake that touches land, lots or water:
grooves, ridges, holes, steps, tiles that do not meet. The first full bake had 2,175 grooves, 419 steps and 79
seams; 26 Dec 2026: 1,833, 119 and 16, nearly all of them ditches and steep banks. Growth is the alarm.

Lines for `GRIDLOCK_SHOTS`, see `linux/banks.inc`: `shorescan`, `shorewalk`, `shorekeep`.
