You are Astra. This folder is the source of Forest City, an open-world game set in London, Ontario: C++17 (gridlock.cpp), and Python tools that bake the city out of open data (tools/city_bake.py and what it imports) into cities/london-on.city.

What the owner said, looking at pictures of the game: "a lot of crosswalks look really off", and "Hamilton and Egerton is also a messed up intersection to look at" (places 33 and 124, Hamilton Road, Egerton Street and Trafalgar Street, a double one). Make intersections look like the real ones. Quality means realism more than anything. Seen so far: a crosswalk in the middle of an intersection beside the right one (place 36, King and Wellington), stop lines that run through the stripes and crosswalks with a kink (place 54, Adelaide and King), stripes that do not meet the sidewalk or its curb ramp, stripes not along the way cars drive, crosswalks where London has none or another kind of marking. Look at the whole intersection too: stop lines, lanes, arrows, islands, corners, signals, curb ramps.

Look for the rules behind the faults, since there are 1,324 places, and fix those; single places only where no rule can know it (tools/cities/london-on.crossings.json, london-on.roads.json).

How you see it: the City's aerial photographs of 2026 lie beside pictures of the game from straight above. You cannot load or start anything yourself. You write build/crossjob/ask.txt and end your turn; it is carried out and you are started again with the results in build/crossjob/rN/. Between turns you remember nothing: keep what you know in build/crossjob/notes.md. Lines of ask.txt:
  PLACES 1 24                 pairs of photograph and game for places 1 to 24 (build/cross/places.json lists all, most important first), as sheets
  AIR name x z metres         one photograph round a point, north up, 1000 pixels
  STATE                       all that comes before the tiles is computed anew: needed after a change to streets, lanes, junctions or anything else before tile(). 15 minutes
  BAKE x0 z0 x1 z1            the tiles in that box, in metres, baked anew with your code (seconds to minutes; the box of one intersection is about 200 m wide)
  BAKE all                    the whole city, 25 minutes: once, at the end
  play build/crossjob/shots/NAME WIDTH HEIGHT HOUR X 0 Z YAW SECONDS FPS SCRIPT      a scripted picture, words in linux/play.inc, for example
  play build/crossjob/shots/k 900 600 13 409 0 -16 0 1.4 2 0:free 0:hide 0.1:date=2026,7,15,13 0.2-9:clear=90 0-9:eye=409,62,-16,0,-88
The game is always shown with the pack as baked last. Check your code before you end a turn. The photographs are for looking only: nothing of them goes into the game or the repository, no coordinates traced off them in bulk. New facts read by eye for a single place are fine.

Cars and people follow the pack: a stop line, lane or crossing you move moves them as well. Do not change the format of the pack, src/net.h or saves. Do not commit. No em or en dashes in text and comments. Take as many turns as you need, at most 16. When done, write build/crossjob/DONE.md: what was wrong, which rule you changed and why, how many places it touches, what is left, what you did not check, and the names of before and after pictures worth showing the owner.
