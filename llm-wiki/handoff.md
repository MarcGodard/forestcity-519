---
type: Handoff
title: Where Work Stands
description: State after 0.4.2, unfinished branches and how to go on with each, the list for the next small update, and how a release is made.
tags: [gridlock, state, handoff]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-26T20:30:00-05:00"
sources:
  - id: releases
    resource: https://github.com/MarcGodard/forestcity-519/releases
    title: Releases
---

# Where Work Stands, 26 December 2026, evening

## Out

- **0.4.2** is the current release: tag `v0.4.2`, website, signed offer in `updates/stable.json`. 0.4.1 came the same day.
  Network version 10 (`src/net.h`, server `src/protocol.js`), so 0.4.1 and 0.4.2 play together. The server did not change.
- Played by a person: Linux only. Nobody has reported from Windows or Mac yet. The self-update was tried on Linux up to 0.4.1, not yet to 0.4.2.
- The owner's plan: 5 to 10 friends test now, then small updates. A release needs his yes each time. Old saves may break, but the notes must say so.

New in 0.4.2, for whoever looks for a side effect: `VEH_MAX` 200 (was 72, wrecks filled it and all other cars were only drawn, so shots and
people went through); `Traffic::ROOM`, `DRIVE`, `STAND` share it out; `Traffic::harden()` makes real what a shot of the player would meet far away;
`carRay()` follows the outline of the cabin. Known limits: 54 parked cars are real at most, about 28 m around him in the fullest lot; with some 90 wrecks
the farthest goes, in sight too. A blast far away does not reach the cars beside the one that is hit. Tests: words `litter`, `ghosts`, `farshot`, `lot`, `solid`.

## Branches with unfinished work

| Branch | What | Next |
|---|---|---|
| `views` | Cameras and mirrors of all vehicles, by Astra. Reviewed, fixed, measured (driver's seat of a car 10 % more, the rest the same) and merged into `final` | The owner drives it, then main |
| `crossings` | Crosswalks and intersections as on the City's aerial photographs, by Astra; Hamilton, Egerton and Trafalgar looks right since turn 4 | See below |
| `voice` | Players speak to each other, calls, radios. Server half: branch `voice` there. See `voice.md` | Never tried with a real microphone. Both need main merged and a new network version |
| `traffic-next` | Signals on the far side, cars by the City's counts, lines at STOP signs | Started only |
| `film-tools` | Words the trailer was filmed with, on 0.3 | Bring over when clips are made again |
| `playtest` | The game step by step without a window, for testers that see only pictures | Findings: [play tests](playtest-findings.md) |
| `photos` | One commit: the room behind a shop window reaches round the corner | Compare with `windowRoom` in main, probably mostly there |

### Going on with the crosswalks

Astra had finished turn 5 of 16 when this was written. Task, notes and programs: `scripts/dev/astra-crossings/` on the branch; the working copy
is the worktree `gridlock-02-streets`, folder `build/crossjob`, newer than the branch while the loop runs. The loop belongs to the session that started it.
If it stopped, look at the last line of `loop.log`: after "turn N ended" the requests of `ask.txt` were not carried out yet, after "carried out" go on with

    bash build/crossjob/loop.sh N+1 >> build/crossjob/loop.log 2>&1

(for "turn N ended" run the `gather` step of N first). At the end: a full bake (25 minutes), the walk through the whole city of
[streets](streets.md) against 0.4.1, traffic and people looked at, a review, pictures to the owner. Places he named: 33 and 124
(Hamilton, Egerton, Trafalgar), 36 (King and Wellington), 54 (Adelaide and King).

The branch also holds data for paved and unpaved paths (`tools/city_surface.py`, `tools/cities/london-on.surfaces.json`), not used by the bake yet.

## Already in `final`, not in a release yet

- Cameras and mirrors of all vehicles.
- Options, Sound: volume for everything, for radio and music, for the rest (0 to 10, saved). Radio only is about 10 dB under everything.
- Option Music also stops the music of the menu.
- Skateboard stays on the back until ridden again; key 5 (or the last step of the weapon wheel) takes it in the hand, it swings like the bat. Not with a gun, in water or on a fence.
- The vehicles at the start stand on the sidewalk (BMX) and in real parking places, not in the street.
- Idling tank, bus and truck beside the player are 6 to 12 dB quieter; cars as before. Rule in `src/audio.h`: everything over a knee is held down.
- Recorded sounds instead of calculated ones: dogs, crow, gull, geese, jay, robin, church bell, thunder, breaking glass, horns, car door, feet on eight grounds, jackhammer, hammer, air brake, bus door. Still calculated: cardinal, chickadee, sparrow, pigeons, guns, crashes, engines, rain, wind, voices.
- People in the street say their lines aloud: ten made-up voices, `src/voices.h`, `tools/voice_bake.py`. **`cities/voices.sounds` is not in git**: first ElevenLabs has to answer whether it may lie
  in a public repository and be used after the subscription ends (the owner asks). Until then a build from GitHub is silent there. The clips that were paid for are in
  `~/Documents/Forest City files/voices/`, `voice_bake.py pack` makes the file from them. Not spoken yet: what is said about remembered places (`kit_remember.inc`), stories, jobs.

## Speed, measured on 26 December 2026 (GTX 1080, card awake)

`python3 tools/tour.py times downtown-walk`: median 7.6 ms, 95% under 10.4 ms at 1920 x 1080, so the owner's goal (90 fps for 95%) is met there. `wide` (5120 x 1440, 4.2 million points): 12.2 and 16.4 ms,
card-bound: walls and ground 6.5 ms, all shadows 0.8. 80 people close by: the processor takes 13.6 ms and sends 18 MB a picture. So the card has to move the bodies (Astra, branch `people`); shadows and
hidden things are not worth work now. Never measure with a bare `bench` take: with the screens asleep the driver holds the card at 708 MHz and all is up to three times as slow. `tools/tour.py` keeps it awake.

## List for the next small update

- Streets, of 0.4.1: 226 gaps in sidewalks (40 before), 3,216 crumbs of curb, 423 medians missing; a step at two gas stations ((-468, 552) and (-15104, 3056));
  a small island of grass on Piccadilly Street; orange plates gone at some corners; parking lots 14 cm above the shoulder without a curb;
  a dark line on some river banks; Wellington at Exeter.
- The sign on the side of Forest City Surplus and its glass corner.
- King and Wellington (410, -17): the owner saw, on a picture from above, that a building seems to stand over the road. Look at the block west of Wellington,
  where its edge runs across King Street: from the street, and against the City's aerial photograph (`tools/city_aerial.py`, place 36). Not checked yet whether the outline or the road is wrong.
- A semi with trailer against a train is not tested. "Armies beaten back" in the stats was never seen with a real win.
- When drivers make room for a siren.
- [Play tests](playtest-findings.md) and [what looks least like London](realism-list.md).

## Later

The first two were put off by the owner on 26 December 2026; the next small update does not wait for them.

- What friends report, from the game (key 0) and the website form. Crash reports need the symbols of the release run, kept on GitHub for 90 days.
- People: arms, back of the knees, brass buttons, cameras of tourists, better faces.
- Movement and faces of people: [Microsoft Rocketbox](https://github.com/microsoft/Microsoft-Rocketbox) (MIT), 115 rigged figures and 417 recordings of
  movement. First only the walking, on our own people, side by side on one street. Never the figures of children. Surfaces by scan: ambientCG, Poly Haven (CC0).
  Found through hhaidar/toronto-simulator, whose own code must not be used: its licence forbids games like this one.
- Streets redrawn one area at a time by Astra, each compared with photographs until it resembles the real one. Proposed first: Richmond Row, after the crosswalks (both change the same pack).
  Photographs: KartaView (about 100 within 500 m there, nearly all of 2017; ask for 100 a page, 500 returns nothing), the City's aerial photographs of 2026, what Astra finds, best of all video
  filmed by the owner or friends. Mapillary: the owner looked on 26 December 2026, London is very sparse. Not Street View: Google's rules forbid software that analyzes its images.
- Houses of Woodfield and Old East street by street from photographs (the research is private, for looking only); a planning program for signals (SUMO);
screens and controller; tests on Windows and Mac; a second city.

## What the owner decided and keeps

- Realism before anything else. In sight the real London, out of sight may be invented; see `CONTRIBUTING.md`.
- No children, no strollers, no wounds or blood, no jokes about homeless or sick people, no real shop shown as shady, no real person copied, shelters never marked.
- Independent businesses by name, chains with invented names, no real logos. Tasks and ads of a business only after its yes (`NOT_YET`, `AGREED` in `src/tale_locals.h`).
- Break-ins: nobody at home, no street addresses. No aim help. The army comes after ten minutes of five stars in a tank.
- Photographs, from the air or of houses, are for looking only: never in the repository or the game.
- The secret ways to travel and the places of hidden things stay out of notes, website, pictures and commit messages.
- No long dashes in text. Comments short, and why instead of what.

## How a release is made

1. Notes on top of `scripts/release-notes.md`. Server first when the network version changed: its `main` is live at once, so look at `/worlds` for players before.
2. Push `main` and `final`, then tag `vX`. GitHub builds the three systems in about 12 minutes and publishes only when all three are there.
   A trial without a release: push to branch `ship`.
3. Text of the home page: version, what is new, sizes. No links to the zip files there.
4. The owner runs `bash scripts/publish-update.sh X`. Agents never sign.
5. Commit `updates/stable.json` to `main`. Games see it within about five minutes.

`final` is the branch between releases. Work happens in worktrees; `scripts/dev/` has the queues for this computer and the VM.
