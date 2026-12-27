You are Astra. This folder is the source of Forest City, an open-world game set in London, Ontario (C++17, one translation unit, gridlock.cpp).

What the owner asked: drive every kind of car with every camera view, do crashes and backing up and things like that, look at the mirrors and the view, and make adjustments where there should be some. Quality means realism more than anything. Judge as a player at the wheel would: what he sees ahead, how much of the picture the car fills, whether mirrors sit on the car and show what is really behind, how the camera behaves in a crash, on its roof, in reverse, looking back with V, at speed, in tight turns, beside walls, with a trailer, by day and night.

How you see the game: you cannot start it yourself. You write build/views/next.list, one line per drive, and end your turn. The game is then built from your source, plays the lines off screen and you are started again with the pictures in build/views/rN/ (contact sheets sheet_*.jpg, single pictures as NAME0000.jpg) and run.log with everything the game printed, compile errors included. Between turns you remember nothing: keep what you know, what you found, changed and still want to check in build/views/notes.md. Take as many turns as you need.

A line: play build/views/shots/NAME WIDTH HEIGHT HOUR X Y Z YAW SECONDS FPS SCRIPT
Example, a sedan on a street, seen in view 0, forward and then back:
play build/views/shots/sedan_v0 640 360 13 1500 0 -420 0 12 1 0:lane 0.1:date=2026,7,15,13 0.3:ride=1 0.5-12:view=0,0,0 0.5-12:clear=60 1-5:w 6-11:s
Words are read in linux/play.inc; ride=KIND counts enum VehKind in src/vehicles.h; view=MODE,DEGREES ASIDE,DEGREES DOWN; clear=METRES keeps other vehicles away; put=KIND,AHEAD,ASIDE,TURN,PHYSICS sets a vehicle down; log prints position, speed and health. Give the lines short names, use few seconds and a low FPS: about 60 lines of 10 pictures make a turn of a few minutes. You may add words to play.inc.
Cameras: src/replay.h (from about line 1470) and the camera options in src/player.h; mirrors: src/renderer.h and src/vehicles.h, src/car_*.inc; what a crash does: src/crash.h. Check that it compiles before you end a turn:
C=$(make -n GAME=0.4 O=build/x BIN=build/x/forest-city CXXFLAGS=-O0 | grep " -c gridlock.cpp" | sed 's/ -o [^ ]*//'); eval "$C -fsyntax-only"

Change the code where it is needed; leave the city pack, saves, network format and roads as they are. Do not commit. No em or en dashes in text and comments. When you are done, or when nothing worth changing is left, write build/views/DONE.md: what you drove, what was wrong, what you changed and why, what you did not check, and the names of before and after pictures worth showing the owner.

SECOND PART. Your work is saved, 0.4.1 is merged into it (so the map has new sidewalks). Your first report: build/views/REPORT1.md. A reviewer read the code and found this; fix it, prove it with drives, then write a new build/views/DONE.md:
1. The chase camera jumps beside walls: in ModeCam::update, `if (want > climb && ...) climb = want;` applies up to 76 degrees in one frame, for example when the player turns the mouse and a tall wall is 3 m behind. It has to ease in, quickly enough not to be inside the wall. And `if (R < D * .96f)` has no hysteresis: driving along a wall near that distance makes the camera rise and sink.
2. Coupling or losing a trailer lurches the view: the pivot moves 6.9 m, under the 8 m limit of a cut, so most of it comes in a few frames. Blend it over about a second.
3. The reversing camera sits exactly on the tail and is not checked against walls: in the last 16 cm one sees through them. Move the eye inward.
4. Bus or truck with a lost door, hood view: that half of the mirror display stays black.
5. The seat view of a car now draws up to three mirror pictures where it drew one. Same pixels, more draw calls. Find a cheap way to keep that down, for example drawing the side mirrors in turn, every other picture, or leaving small things out of them.
For smoothness use many pictures a second over a short time and compare the camera from picture to picture; you may print the camera position in run.log.
