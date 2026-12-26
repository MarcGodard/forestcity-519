---
type: Design Note
title: Voice, Calls and Radios
description: How players speak with each other, who hears whom, what was measured, and what is still to be tried on real lines and computers.
tags: [online, voice, design]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-25T23:30:00-05:00"
sources:
  - id: state
    resource: project-state.md
    title: The owner's wishes of 2026-12-24, under "Chat" and "Voice"
---

# Voice, Calls and Radios

Built on branch `voice` of both repositories, not live. Game: `src/voice.h`, microphones in `linux/mic.cpp`,
`windows/mic.cpp`, `src/mic_mac.h`. Server: `src/voice.js`, `src/crews.js`. Messages: the head of `src/protocol.js` there.

## Decided

- **Carrier:** our own binary packets on the WebSocket there is. No LiveKit, no new server.
- **Codec:** Opus 1.6.1, wideband, 24 kbit/s, frames of 40 ms. In `vendor/opus` as plain files, only what the game needs, and
  built by `scripts/opus.sh` in two seconds with gcc 14, clang 14 and MinGW, so all builds stay without a download.
  A codec of our own at 64 kbit/s would have cost 2.5 times the traffic and has no answer to a missing frame. It sits behind `Speech` in
  `voice.h`; programs with `GAME_TEST` need no library.
- **Off** until turned on (MULTIPLAYER, VOICE: contacts, or everybody near by who wants that too: strangers need it on both sides).
  The microphone is open only while voice is on and he is in a shared world. Its sound is thrown away in its own
  thread until the key is down. A mark beside the map shows it.
- **Keys:** `~` left of 1 (all letters were taken), on a pad View with RB; for the radio `6`, View with the right stick pressed.
- **Who hears whom** is asked on the server for every frame: block (both ways), report, removal, hiding near home, distance.
  In a call or by radio those near by hear nothing: a key says who is meant.
- **Nothing is kept.** The server passes frames on unread. In the game voices are mixed in after everything else, on the way to
  the loudspeaker (`Audio::over`); clips and replays make their sound anew from the diary, which has no voice.
- **Reports** therefore have no evidence of what was said. They count, and silence at once.

## How it holds together

- `VERSION` did not change. The server says `voice: 1` in `welcome`, a game answers with `voice`, and only then anything of it is sent.
  A 0.3 game in the same world gets none of it, a new game on an old server shows no voice.
- The line's own thread takes voice frames (`Wire::early`), so they do not wait for a picture; with the window hidden there are two a second.
- Evening out: two frames wait at first, one more after every stall (up to six), one less after eight quiet seconds. A missing frame
  is guessed twice, then silence. What piles up behind a stall is shortened, first in pauses, so nobody speaks late for good.
- While he speaks the street and the others are turned down, so his microphone hears less of them. There is no echo cancelling.
- One listener gets eight voices at most: call, radio, then the nearest. A speaker may send 27 frames a second, a listener with more than
  16 kB waiting misses frames.
- A call that is not answered looks the same whether nobody was there, voice was off, the line busy, the answer no or the caller blocked.
- A crew is in memory only. Who does not know each other can be in one crew; its first member lets in and puts out. The server
  tells the distance of a radio in four steps, and of who hides from the map nothing but that he is in range.

## Measured

Game to game on a local server, made-up speech as microphone (`build/voice` had the scripts; words `voices`, `ears`, `voicelog`, `ring`,
`crew` of `linux/play.inc`), 2026-12-25:

- From the microphone to the loudspeaker's buffer 90 to 96 ms near by, 91 in a call, 94 by radio; the buffers of real devices come on top.
- With a line of 40 ms 130 ms. With stalls of 200 ms on 1, 3, 5 % of the packets: 208, 287, 309 ms in the middle; 2.7, 3.2, 4.6 % of the speech silent;
  about 5 % of the frames cut out to catch up.
- Loudness at 1.5, 5, 10, 20, 30, 50, 60 m: -18, -23, -28, -34, -38, -44, -49 dB, nothing from 70 m. A house between: 11.5 dB less.
- Sound thread: 10 of 10,000 microseconds for a voice, at worst 123.
- Server, 8 speak without a pause for ten minutes: 20 players 2.4 % of a core and 1.86 MB/s out, 32 players 3.5 % and 4.39 MB/s;
  32 without voice 2.4 % and 3.62 MB/s (`dev/voice-load.js` there).

## Not tried yet

- Any real microphone, on any system. Refusing it on Windows and Mac is written after the documentation.
- The Mac at all: compiled there only once CI runs for this branch.
- Two real lines through the Cloudflare tunnel, and whether Cloudflare is content with steady voice through it.
- Echo with loudspeakers, and how it is to speak while playing.
