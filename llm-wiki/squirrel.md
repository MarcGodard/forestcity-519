---
type: Reference
title: Squirrel and Stunt of the Day
description: How London stunts are noticed, scored, kept and replayed on the folding phone, and what goes into a portable recording.
tags: [london, replay, stunts, phone]
status: draft
generated:
  by: openai/gpt-6
  at: "2026-12-29T12:00:00-05:00"
sources:
  - id: game
    resource: https://github.com/MarcGodard/forestcity-519/tree/main/src
    title: Game headers, especially stunts.h, pocket.inc and squirrel_replay.h
---

# Squirrel

The [owner's idea](project-state.md) is a daily prize for play in London. The
phone borrows its name and curled tail from the black squirrels in the city.

## Finding a run

After each tick enters the replay, `Stunts::record` keeps a parallel ring of
wheel contacts, safety and visibility. An injury, a chase or a change of mode
cuts the run even between samples. Every tenth of a second `watch` looks for
air, a rail, a manual, riding on two wheels, a drift or a close call. A quiet
second lets it catch linked moves and the landing. It cuts up to eight seconds.
The last half second must be clear. The brief cue waits at least 15 seconds
before it can appear again.

`StuntScore` judges the recorded movement. It measures distance in millimetres,
adds turns, height and time, rewards metal rails, drops and tight passes, then
applies a multiplier for links. A pass needs a visible approach and exit.
Clearing a car during a jump earns 220 extra points. The judge measures a turn
over two frames to ignore vibration. It needs 300 points for a private find.
A jump must change height. For a car the path must also curve and the
vertical speed must fall during flight. On two wheels the car must lean
toward the side touching the road. A manual needs a tilted board or one
wheel raised for at least half the move. On a bike the judge distinguishes
a wheelie from a stoppie by the wheel still on the ground. A grind has
to cover a distance consistent with the recorded speed.
The board's existing combo, the money it pays and Z replay stay independent.
`src/stunts.js` in the server repository scores the same samples.

## Keeping it

Open T and choose Squirrel. A new find selects its icon briefly. E stashes it.
The app freezes that selection while open. The old video clips page lives here
too and Y still makes a film. The list of private Golden Acorns takes the highest
score for each real day in London, Ontario, regardless of the game's clock.

`Squirrel` keeps 36 numbered files under `squirrel/gameN` or
`squirrel/online.<account>` beside saves on this computer. Each SQS1 file
holds a day number, one portable recording and a checksum. Loading it derives
the score, title and district again. Unreadable files keep their slots and appear
last in My stash. If all slots are taken, Make room in stash keeps the fresh
find on hand while the player reviews a clip for removal. Every removal
needs confirmation, even for an unreadable file. The files stay separate
from game saves.

## Playing it

`ClipTape::Pocket` in `src/pocket.inc` and the server's `src/pocket.js` read
SQ01. The ordinary clip maker can use native memory from its own build. Only
SQ01 is portable. It has a 92 KiB ceiling, fixed little endian integers and a
CRC32 for corruption. Both readers check bounds, poses, continuity, track
lengths and the exact end. To catch a car driving through a person between
samples, they trace the torso through the vehicle's inner box at 10 Hz.
They also reject abrupt reversals in the traffic. The driver of a city bus sits over five metres
forward, so the readers measure the pose from that seat. No names, text,
commands, native addresses, meshes, camera or audio come from the tape.

The player and board or vehicle are sampled at 30 Hz. At 10 Hz it keeps up to
eight vehicles, ten pedestrians and two other players without their names.
The receiving game supplies scenery. It can differ where a building or prop
was broken. It omits traffic beyond those limits, live missions, ad placements,
bullet holes and traffic lights' signals. The light phase and the occupants
of passenger seats are absent from the tape. Drivers in background traffic
and pedestrians use simplified looks.

`SquirrelReplay` rebuilds snapshots for `mixSnap`, plans a moving camera with
room for the landing and slows the picture near the best move. On a jump
over a car it frames both vehicles. The windshield follows the recorded
weather. A separate effects pass keeps only the shadows of this cast.
It recreates grinding sparks and dust from the board, and tyre marks
and dust for drifts from slip and the wheel contacts on local ground.
Z changes the angle and starts again. Back returns to the clip. The player's own recorder
stays in place. To test with scripted takes see `findcheck`, `pocket` and
`sq` in `linux/play.inc`.

## Shared contest

Open Stunt of the Day in Squirrel to browse today, earlier days and the
Golden Acorns, or to change Sharing. Each day's list continues below its last
clip. My posts includes pending entries. Take down works there even with
sharing off. Turning off Show my name also removes earlier bylines.

To enter, stash a fresh online find, choose Enter daily contest, then Send
for review. This asks separately on every clip. Stashing alone keeps it
private. The phone keeps the option for just under two minutes from the
start of the recording, while the server can still check the run. The entry
button counts down that time. A break during the run that puts recording
time more than 200 ms out of step with the online clock leaves a private
clip. A pause after the landing still counts toward the time to enter.

A new game negotiates `squirrel: 1` with the server at sign-in. `Contest` in
`src/squirrel_net.inc` handles one request at a time. The two settings default
off. Sending a clip takes a separate action and requires a fresh online stash
entry worth at least 500 points. Binary message 6 carries one SQ01 each way.
Each reply echoes a request number. Late replies after a timeout are
ignored. A settings change requires both switches to match what the player
chose. A watch request names a clip id. The game checks the returned id, recording,
title, duration, location, links and score before allowing replay.

In the server repository, `src/witness.js` compares the tape to the last two
minutes of ordinary movement accepted by the world. It checks time, location,
pose, board and vehicle. For each pose it can remember up to four nearby
poses actually sent to the player. The history shares one copy per pose
between nearby players. A bystander from another game is kept
only if the server can match the whole track to a single visitor. It omits
duplicates and unverified tracks from the shared copy. No player id goes
into SQ01. Traffic, wheel contacts and the police are simulated
locally. These checks cannot establish that every part of a run was genuine.
The operator reviews the clip before approval.

`src/squirrel.js` keeps settings, recordings and likes in players.db. The day
comes from the end of the run on the server clock in America/Toronto, including the
fraction of a second from the last movement packet to the last frame. Approval
opens a clip to other players. Two SQLite triggers keep the counts in
`clip_likes` in step with votes, including when a voter deletes an account.
Likes on the day break ties on points, followed
by submission order. A vote updates the entry's Golden Acorn on the phone.
Going back after voting reloads the standings. The operator can pick another approved entry. Taking
one down deletes the recording and its votes. Entries expire after 14 London
calendar days. See the server README for `node src/acorn.js` commands.

## Filming a winner

On Linux the server operator can run
`node src/acorn.js film YYYY-MM-DD /path/to/forest-city winner.mp4`.
Use `preview ID` in place of `film YYYY-MM-DD` for a private review before
approval. For a separate container see `winner-tape` in the server README.

The game accepts a file or standard input through `--acorn` and
`--review-stunt`. `Film::stunt` checks SQ01 and the contest score before
loading the city. It uses the phone replay with a camera fitted to the
portrait frame for the prize. The title stays below the action and the
acorn appears near the peak. The operator gets a local MP4 without names.
The game and server never post it.
