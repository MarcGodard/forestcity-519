---
type: Handoff
title: Where Work Stands
description: State after 0.6, unfinished branches and how to go on with each, the list for the next small update, and how a release is made.
tags: [gridlock, state, handoff]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-30T11:10:00-05:00"
sources:
  - id: releases
    resource: https://github.com/MarcGodard/forestcity-519/releases
    title: Releases
---

# Where Work Stands, 30 December 2026

After 0.6 the owner takes a long break from the game, to see whether people pick it up. He posts, writes to the radio stations and asks friends to test.
Whoever goes on: this page, then [project state](project-state.md) for his plans (bigger planes, then four reasons to come back, then more realism).

## Needs attention from player reports, 1 January 2027

Manual review of Sitetra reports through 1 January. Still to reproduce. The server inbox has the pictures by report number.

* **Road collision, report 2.** Version 0.6, build `5e748a4f59`, Wortley Road in Wortley Village at (-564, 733), height -1. The player was on foot when reporting broken road geometry that crashes vehicles. Drive across the spot in both directions and check the road surface and collision geometry. Linux, Radeon 8060S.
* **Flashing, report 1.** Version 0.5.1, build `6bb19df5bd`, Richmond Street in Richmond Row at (-83, -528), height 4. Skateboard, winter afternoon, Apple M4. Compare with the window glow fix below on a current build before calling it resolved.
* **Linux startup.** Version 0.3, build `23c63cd708`, Ubuntu 25.04 x86_64. OpenGL 4.1 unavailable at window creation. The repeat summary counted two failures on one computer. Check current startup and the driver guidance.
* **Frame times.** Seven daily summaries, 26 December to 1 January, 50 sessions. Worst daily slowest 5% value by GPU in milliseconds was 16.6 on GTX 1080, 20.9 on M4 Pro, 26.9 on M4 and 25.4 on Quadro T2000. Check M4 and Quadro frame pacing with more samples. Only two M4 sessions and one Quadro session.

## Out

- **0.6**: out since 30 December, 12:15; the update is offered in the game too. Notes in `scripts/release-notes.md`. Network version still 11 (`src/net.h`, server `src/protocol.js`), so 0.5 and later play together; races need 0.5.2 on both sides. Old saves load.
  Parking spots count differently since 0.6: a car somebody took in an older game can be another one now.
- **Squirrel's daily contest is off.** The game has it, the live server does not: its branch `stunt` waits. Without it the clips stay on the player's computer, and nothing says otherwise.
  Every clip needs a person to look at it (`node src/acorn.js waiting|preview|approve|refuse`). Push the branch to the server's `main` when somebody does that every day; the game needs no new version.
- Server: 3 worlds of 32. Made-up players on 30 December, one core: 512 online take a quarter of it and 155 MB. What runs out first is the upload: 20 Mbit/s for 96 players in groups of 8,
  86 with each world in one spot. More room: `WORLDS` (names, with commas) and `WORLD_MAX` in its settings. 32 has no other reason. More than 32 in one world was never tried in the game itself.
- Real stations play in the cars. The owner asks them for leave; one that says no comes out of `cities/london-on.radio`.
- On trial, never tried with the real thing: steering wheels, headsets ([VR](vr.md)), three screens. The Windows half of "a large window goes full screen" was only compiled.
- A Mac mini M4 with 0.5.1 showed black car windows in a white glow in winter (a report from the game). Reason: windows of cars close by look into the picture before (`src/windshield.h`), one value
  that is no number came back larger each time, and the bloom made a lamp of it. Since 0.5.2 `sound()` and `odd()` in `src/renderer.h` keep such values out, by their bits: Apple's compiler leaves out
  `x != x`. What makes the first one on Apple chips is not known. Branch `mac-look` has a program that draws one place on Apple graphics and counts them; on 29 December GitHub had no such Mac free.
  A second report of the same on 29 December, 0.5.1 as well. Nobody with such a Mac has said yet that it is gone.
- A test copy for the owner needs a version above the release (`GAME=0.6.0.9` in `build/hisbuild.sh`), or it offers him the release as an update and is replaced by it.
- Played by a person: Linux only.
- A release needs the owner's yes each time.

### Lines of the major streets, what is left

`tools/city_line_check.py` counts places to look at: 3,156 before, 2,225 now, most of them small. Not done: King at the King York Link (blocks of red differ), Wellington south of Horton (two lanes where there are more, red at the curb missing),
the short blocks of red on King at Covent Market Place. Readings from the City's aerial pictures are in `tools/cities/london-on.arrows.json`; `python3 tools/city_bus.py --markings` writes `src/london_transit.inc` and
`src/london_crossrides.inc` from them. They find their road by its end points within 2 m: after a bake that moves a road its row is passed over without a word, so compare the two files and the pictures.

### Full lots cost

516 lamps and 9,019 cars at dealers: beside the largest lot 96 pictures a second instead of 116 at 5120 x 1440 (GTX 1080), a used lot at night 80 instead of 126. Everywhere else as before.

New in 0.4.2, for whoever looks for a side effect: `VEH_MAX` 200 (was 72, wrecks filled it and all other cars were only drawn, so shots and
people went through); `Traffic::ROOM`, `DRIVE`, `STAND` share it out; `Traffic::harden()` makes real what a shot of the player would meet far away;
`carRay()` follows the outline of the cabin. Known limits: 54 parked cars are real at most, about 28 m around him in the fullest lot; with some 90 wrecks
the farthest goes, in sight too. A blast far away does not reach the cars beside the one that is hit. Tests: words `litter`, `ghosts`, `farshot`, `lot`, `solid`.

## Branches with unfinished work

| Branch | What | Next |
|---|---|---|
| `posts` | Pictures and texts of more shops, churches and landmarks for the website, by Astra: worktree `gridlock-02-posts`, `build/postjob` | Fronts and buildings she mended: review, merge, new bake |
| `voice` | Players speak to each other, calls, radios. Server half: branch `voice` there. See `voice.md` | Never tried with a real microphone. Both need main merged and a new network version |
| `traffic-next` | Signals on the far side, cars by the City's counts, lines at STOP signs | Started only |
| `films` | Words and small changes the films of 30 December were made with, on 0.6 | Bring over when films are made again; `film-tools` is the older one, on 0.3 |
| `mac-look` | Draws one place on Apple graphics on GitHub's Macs and counts broken numbers | Start it when somebody reports a white glow on 0.5.2 or later |
| `playtest` | The game step by step without a window, for testers that see only pictures | Findings: [play tests](playtest-findings.md) |
| `photos` | One commit: the room behind a shop window reaches round the corner | Compare with `windowRoom` in main, probably mostly there |

Citi Plaza really stands over King Street at Wellington (map and photograph agree); its walls stood too near the street and two of its bridges ended short of the south
wall. Mended. An Astra job goes on after a stop with `bash build/richjob/loop.sh N+1 >> build/richjob/loop.log`, N the last turn that was "carried out".

The data for paved and unpaved paths (`tools/city_surface.py`, `tools/cities/london-on.surfaces.json`) is not used by the bake yet.

## New in 0.5, with what is known to be left

- Cameras and mirrors of all vehicles.
- Options, Sound: volume for everything, for radio and music, for the rest (0 to 10, saved). Radio only is about 10 dB under everything.
- Option Music also stops the music of the menu.
- Skateboard stays on the back until ridden again; key 5 (or the last step of the weapon wheel) takes it in the hand, it swings like the bat. Not with a gun, in water or on a fence.
- The vehicles at the start stand on the sidewalk (BMX) and in real parking places, not in the street.
- Idling tank, bus and truck beside the player are 6 to 12 dB quieter; cars as before. Rule in `src/audio.h`: everything over a knee is held down.
- Recorded sounds instead of calculated ones: dogs, crow, gull, geese, jay, robin, church bell, thunder, breaking glass, horns, car door, feet on eight grounds, jackhammer, hammer, air brake, bus door. Still calculated: cardinal, chickadee, sparrow, pigeons, guns, crashes, engines, rain, wind, voices.
- People in the street say their lines aloud: ten made-up voices, `src/voices.h`, `tools/voice_bake.py`, `cities/voices.sounds`. Made with ElevenLabs on the owner's paid plan. The file is not under the
  licence of the code: `cities/SOUNDS.md` and the README say so, and that notice has to stay. The clips that were paid for are in `~/Documents/Forest City files/voices/`, `voice_bake.py pack` makes the
  file from them. Not spoken yet: what is said about remembered places (`kit_remember.inc`), stories, jobs.

- Crossings, stop lines, lights, poles and curb ramps found from the mapped walks, green bicycle crossings, red bus lanes (paint only: cars still drive there), an island at Hamilton and Trafalgar.
  Known: lines or ladder is a guess where nothing is mapped; a stop sign on Attawandaron Gate (-4782, -3462) is rolled through, its bar lies before its lane; 18 road signs stand on
  a landing (`clearCrossings` in `src/city_pack.h` moves poles, not signs); no crossing painted at 306, 990, 1080, 1081 of `tools/city_aerial.py`.
- People walk, turn, sit and talk from recorded motion (`src/recorded.h`), the card bends their bodies (`src/skinning.h`). `GRIDLOCK_MOTION=0`, `GRIDLOCK_SKIN=0` for the old way. Known: a knee can jump when
  somebody changes speed fast. Eight full Rocketbox adults exist for scripted pictures only (`tools/people/rocket.md`, not in the repository); the owner has not chosen faces yet.
- Overhead wires along the feeds the City has mapped.
- Buildings clear of streets and sidewalks, whole, feet on the ground; 97 that were missing (branch `blocks`, merged).
- The real radio on all three systems with a small ffmpeg of our own beside the game (`scripts/build-radio.sh`, `tools/radio_test.py`). Five stations (Corus music, Bell) let in Canada only: the test takes a refusal from abroad for an answer.
- A new game alone starts on a sunny afternoon in July. The game's icon on Linux.

- He swims under bridges (`Player::climbOut`). Tried at 24 of 50 bridges, words `bridge=n` and `swims`: at one, (-3453, 1372), he still climbs up on it from the east; a pier in the middle stops him until he swims around it.
- Not looked at: old single-storey stores that became rows outside Richmond. New Apostolic's door cannot be walked through.

What older notes keep for 0.5 (racing with friends, bigger planes, stunt of the day) is 0.6.

## Speed, measured on 26 December 2026 (GTX 1080, card awake)

`python3 tools/tour.py times downtown-walk`: median 7.6 ms, 95% under 10.4 ms at 1920 x 1080, so the owner's goal (90 fps for 95%) is met there. `wide` (5120 x 1440, 4.2 million points): 12.2 and 16.4 ms,
card-bound: walls and ground 6.5 ms, all shadows 0.8. 80 people close by: the processor takes 13.6 ms and sends 18 MB a picture. So the card has to move the bodies (Astra, branch `people`); shadows and
hidden things are not worth work now. Never measure with a bare `bench` take: with the screens asleep the driver holds the card at 708 MHz and all is up to three times as slow. `tools/tour.py` keeps it awake.

## List for the next small update

- Streets, of 0.4.1: 226 gaps in sidewalks (40 before), 3,216 crumbs of curb, 423 medians missing; a step at two gas stations ((-468, 552) and (-15104, 3056));
  a small island of grass on Piccadilly Street; orange plates gone at some corners; parking lots 14 cm above the shoulder without a curb;
  a dark line on some river banks; Wellington at Exeter.
- The sign on the side of Forest City Surplus and its glass corner.
- A semi with trailer against a train is not tested. "Armies beaten back" in the stats was never seen with a real win.
- When drivers make room for a siren.
- [Play tests](playtest-findings.md) and [what looks least like London](realism-list.md).

## Later

[Host the baked map outside git](https://github.com/MarcGodard/forestcity-519/blob/main/scripts/README.md#future-city-pack-hosting): every bake adds a 90 MB file to the history.

The first two were put off by the owner on 26 December 2026; the next small update does not wait for them.

- What friends report, from the game (key 0) and the website form. Crash reports need the symbols of the release run, kept on GitHub for 90 days.
- People: arms, back of the knees, brass buttons, cameras of tourists, better faces.
- Movement and faces of people: [Microsoft Rocketbox](https://github.com/microsoft/Microsoft-Rocketbox) (MIT), 115 rigged figures and 417 recordings of
  movement. First only the walking, on our own people, side by side on one street. Never the figures of children. Surfaces by scan: ambientCG, Poly Haven (CC0).
  Found through hhaidar/toronto-simulator, whose own code must not be used: its licence forbids games like this one.
- Streets redrawn one area at a time by Astra, each compared with photographs until it resembles the real one. First pass on Richmond Row from Dundas to Oxford, 27 December. Bake London again at merge.
  Photographs: KartaView (about 100 within 500 m there, nearly all of 2017; ask for 100 a page, 500 returns nothing), the City's aerial photographs of 2026, what Astra finds, best of all video
  filmed by the owner or friends. Mapillary: the owner looked on 26 December 2026, London is very sparse. Not Street View: Google's rules forbid software that analyzes its images.
- Houses of Woodfield and Old East street by street from photographs (the research is private, for looking only); a planning program for signals (SUMO);
screens and controller; tests on Windows and Mac; a second city.

## What the owner decided and keeps

- Realism before anything else. In sight the real London, out of sight may be invented; see `CONTRIBUTING.md`.
- Leave seasonal and event decorations out of the permanent street, including road paint, banners and window displays. Keep the red banners on Richmond north of Central.
- No children, no strollers, no wounds or blood, no jokes about homeless or sick people, no real shop shown as shady, no real person copied, shelters never marked.
- Independent businesses by name and, since 28 December 2026, with the emblem from their own sign; chains with invented names and never a logo. Local tasks are `ON` by default as of 28 December 2026. Use `OFF` in `src/tale_locals.h` when a business wants out. Ads still require its permission.
- Break-ins: nobody at home, no street addresses. No aim help. The army comes after ten minutes of five stars in a tank.
- Photographs, from the air or of houses, are for looking only: never in the repository or the game.
- The secret ways to travel and the places of hidden things stay out of notes, website, pictures and commit messages.
- No long dashes in text. Comments short, and why instead of what.

## How a release is made

1. Notes on top of `scripts/release-notes.md`. Server first when the network version changed: its `main` is live at once, so look at `/worlds` for players before.
2. Push `main` and `final`, then tag `vX`. GitHub builds the three systems and publishes only when all three are there: 25 to 50 minutes, the Mac is the slow one.
   A trial without a release: push to branch `ship`.
3. Text of the home page: version, what is new, sizes. No links to the zip files there.
4. The owner runs `bash scripts/publish-update.sh X`. Agents never sign.
5. Commit `updates/stable.json` to `main`. Games see it within about five minutes.
6. Checksums on the downloads page, see `scripts/README.md`; timeline and count on the versions page.

`final` is the branch between releases (`main`, `next` and `final` are the same commit at 0.6). Work happens in worktrees; `scripts/dev/` has the queues for this computer and the VM.
