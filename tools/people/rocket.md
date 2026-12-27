# Recorded walks and adult rigs

Run `./forest-city` for recorded motion on pedestrians. Try `GRIDLOCK_MOTION=0 ./forest-city` for the old motion or `GRIDLOCK_SKIN=0 ./forest-city` for CPU skinning. The player keeps the existing controls and poses. There is no runtime FBX reader.

| File under `cities/` | Use |
| --- | --- |
| `people.motion` | Six walks and four runs on our people. Missing file or unrecognized header selects the original motion. |
| `people.actions` | Upper body motion for standing, conversation and sitting. The scripted `action` cue also uses these recordings and adds a turn and two runs per sex. |
| `people.rigs` | Eight complete adults with walks, standing and six seconds of conversation. Only the scripted `rocket` cue reads these. |
| `rocketbox-LICENSE.txt` | Include with any of the above. |

All three binary files are little endian and independent of the city format. Normal play uses 548,300 bytes of motion data. For a release without the comparison cast, omit `people.rigs` (29,359,238 bytes) from the distribution of `cities/`.

## Compare in the game on Linux

After `make`, run this from the repository root. It writes a silent film in `build/people/` using ffmpeg. The man on the left has the original Rocketbox skin and skeleton. The one on the right is a Forest City pedestrian with recorded motion.

```sh
mkdir -p build/people/show
cat > build/people/show.list <<'TAKE'
play build/people/pair.mp4 1000 800 13 409 0 -16 0 3.5 30 0:free 0:hide 0:plain=1 0:lineup=cast,0,2,415,-16,180,1.05,1,0,0 0:rocket=1,2,1 0.1:date=2026,7,15,13 0-9:clear=90 0-9:stroll=1.38,.32,2.38,1.20
TAKE
GRIDLOCK_CITY=london-on GRIDLOCK_SHOTS=build/people/show.list GRIDLOCK_SAVES="$PWD/build/people/show" ./forest-city
```

The cues are described in `linux/play.inc`. Put `lineup` before `rocket`. With zero speed in `stroll`, add `0-9:action=1,0,1` for standing or `0-9:action=2,6,1` for conversation from second six at normal speed. Full rigs support those two actions and walking. Use `acting` after `stroll` to test turns, conversation and bench transitions on our pedestrians in the street pose code. For gait comparisons use `0:motion=0` or `0:motion=1` with separate takes and identical cast and camera. The slide diagnostic measures net movement over the middle of each completed stance at steady speed on a straight path, before terrain correction.

Run `python3 tools/people/rocket_bench.py` on the graphics card you want to support. The five 1080p takes use the same 80 places. They compare our original walk on CPU and GPU, recorded motion on GPU, then the eight Rocketbox adults repeated at full detail on CPU and GPU. The camera travels with them. Each take has five seconds to warm up and measures the next eight seconds of simulation, without a frame cap. Check the last images and log under `build/people/bench/`. Repeat on the same system to check noise. Other street activity and the rest of the city are included. This stresses the renderer and bypasses the usual limits on high detail pedestrians.

In the log, `sent` counts tracked renderer uploads in KiB per frame. The `skin` section gives frame averages for pose draws, pose bytes, new mesh bytes and the vertex and index bytes the CPU path would send for the same poses. Resident mesh and output buffer bytes are totals at the end of each take, shared across takes and excluding colour maps. `bodyCalls` counts moving body material draws across views, including shadows. The pose draws are separate. Compare CPU and GPU frame times as well as the CPU sections for drawing people, mesh uploads and posing.

## Rebuild the data offline

Use the [Microsoft Rocketbox Avatar Library](https://github.com/microsoft/Microsoft-Rocketbox/tree/0943055db6ec570bcef9f2c8b41c9e5467c808f9) under `build/people/box/` and [ufbx](https://github.com/ufbx/ufbx) 0.25.0 under `build/people/ufbx/`. Use the actual files, including textures. The game only needs the converted data. Inputs are relative to `Assets/`.

* Walks and runs use `Animations/all_animations_max_motextr_xy/`. Take `walk_neutral`, `walk_neutral_02`, `walk_slow_01`, `run_neutral` and `run_fast_01`, each with both `m_` and `f_` prefixes and the `.max.fbx` suffix.
* Actions use the same naming with `run_neutral` and `run_fast_01` in `xy`, `turn_left_90` in `xyz`, and `idle_neutral_01`, `gestic_talk_neutral_01` and `sit_chair_idle_neutral_01` in `static`. Replace the final `xy` of the folder name for those other sets.
* Rigs use `walk_neutral`, `idle_neutral_01` and `gestic_talk_neutral_01` for each sex. Under `Avatars/`, use the eight folders in `CAST` in `rocket_cast.py`. Each needs `Export/<folder name>.fbx` and its `Textures/*_color.tga` files. The material names in the FBX identify the textures. The converter assumes these exact adults, bone names, units and material order.

From the repository root, build the helper once. Each Python command replaces its own output. Skip the last two for the walks alone.

```sh
g++ -std=c++17 -O2 -Ibuild/people/ufbx tools/people/rocket_fbx.cpp build/people/ufbx/ufbx.c -o build/people/readfbx
uv run --with numpy python3 tools/people/rocket_motion.py
uv run --with numpy python3 tools/people/rocket_actions.py
uv run --with numpy --with Pillow python3 tools/people/rocket_cast.py
```

The game advances each pedestrian by distance. The walk converter aligns support with the existing phase and keeps the motion around that path. The game fits elbows and knees, rolls each foot around the heel and ball and reserves occupied hands. Our bodies use a jaw hinge and finger shapes. The full rig comparison interpolates 80 bones relative to their parents, including fingers, jaw and eyelids, then applies inverse binds.

For both kinds of people, a vertex shader blends up to four influences per vertex once per picture. OpenGL 4.1 transform feedback writes the result for all views to share. The GPU keeps each dressed mesh and detail level until it leaves the clothing cache. Held objects and the distant stick figures still use the small moving mesh. Fixed seated stand-ins are posed once when built.

Microsoft Rocketbox Avatar Library, Copyright (c) 2020 Microsoft. See the [MIT licence](../../cities/rocketbox-LICENSE.txt). The offline helper uses ufbx, Copyright (c) 2020 Samuli Raivio. Keep the MIT notice from its LICENSE if redistributing that code or the compiled helper.
