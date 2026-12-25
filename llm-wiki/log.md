# Knowledge Bundle Maintenance Log

## 2026-12-25

- [Realism list](realism-list.md): thirty differences between game and photographs or
  published figures, ranked. No game code changed.
- A second round against the photographs: colour of sky, river, asphalt, snow, lines and
  night; the city beyond 1.5 km is one picture made of the overview, with its lamps at night.
- Thirteen of them done, all light and ground: sunrise and sunset agree within some two
  minutes with published ones on seven dates; `suns` in `linux/play.inc` prints them.
- [Remembered places](remembered-places.md) added: thirteen places of the owner's list
  built or traced (`src/kit_remember.inc`, `src/remember.h`), the rest are lines people
  say. Kipps Lane Fish & Chips, the lit marquee of the Palace and the roof at York and
  Clarence are in `tools/cities/london-on.json` and show after the next bake.

## 2026-12-24

- Stop and yield signs stand where one stops (`fixtures()` in `tools/city_bake.py`):
  the City's points are symbols on a map, up to 25 m off and in gardens, its
  photographs show the painted bars close to the game's own lines. One sign for each
  end of a road, in doubt the side street stops. Goes in with the next bake.
- Streets the map has as closed for works are open: `opened` in
  `tools/cities/london-on.json` (Dundas Street west of Highbury Avenue, Kilally
  Road and Sandford Street until 2027). New subdivisions stay out until they are in the
  map as streets. Highbury Avenue North keeps one half with both directions, as mapped
  now: with both halves open they meet in one point at Dundas Street and traffic jams.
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
