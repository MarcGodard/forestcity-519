---
type: Design Note
title: Voice, Calls and Radios
description: What has to be decided before players can talk to each other, what it costs and what the server must carry. Nothing of it is built.
tags: [online, voice, design]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-25T01:30:00-05:00"
sources:
  - id: state
    resource: project-state.md
    title: The owner's wishes of 2026-12-24, under "Chat" and "Voice"
---

# Voice, Calls and Radios

Wanted by the owner: near voice that fades and has a side, duller through walls and car bodies; calls to a
contact that sound like a phone; radios for a crew, one channel, press to talk, some kilometres. Off until
turned on, press to talk, nothing recorded.

## What stands already

- Contacts, blocks and reports by account (`src/friends.h`, `src/friends.js` of the server). A call goes only to a
  contact, a block has to silence voice as it does chat, both ways and at once (`Player.deaf`).
- The server knows who is within earshot (100 m, `World.said`) and who hides near his home: nobody hears him,
  and that must hold for voice too, or a voice tells where he lives.
- The game mixes its own sound (`src/audio.h`), so side, distance, walls and the narrow band of a phone or radio
  are its own work whoever carries the packets.
- The way in is a Cloudflare tunnel: WebSocket only, no UDP.

## What must be decided (owner)

1. **Carrier.** LiveKit or our own packets over the WebSocket there is.
   - *LiveKit* (Apache 2.0): UDP, echo and loss handled, one room for each world, call and radio channel. But its C++
     client brings all of WebRTC, some tens of MB for each system, against the rule of one program without
     third-party libraries (`AGENTS.md`), and it needs a server with open UDP ports. Marc has one for `rtc/`: shared or its own?
   - *Own*: Opus frames of 20 or 40 ms as binary messages of a new kind. One small library (BSD licence; Linux, macOS and
     Windows) and no new server. Over TCP a lost packet holds up all behind it, so there are gaps on bad lines, and
     voice waits behind positions. Echo cancelling would be ours to add, or headphones are asked for.
   - Suggested: try the second with two players on a real line first. It needs no new server, and it shows whether anybody uses voice.
2. **Microphone and echo.** Capture has to be written for ALSA, Core Audio and WASAPI. macOS asks for permission
   and wants a reason in the app's bundle; an unsigned app may be asked again after each update.
3. **Press to talk**: which key and which button. Few are free on a pad.
4. **Who may speak**: minimum age, whether a new account waits, and whether strangers near by are heard at all at first
   or only contacts.
5. **Reports.** Nothing is recorded, so a report of what somebody said has no evidence. Either that is accepted
   (block, count the reports), or the game of the reporter keeps the last 30 seconds in memory and sends them only
   with a report. The second needs words in the privacy notice and terms, and a look at the law on recording.
6. **Radios**: price, range, and what a crew is (who starts it, who lets others in, how many). Crews need tables of
   their own beside the contacts.

## What the server must carry

Reckoned, not measured. Opus at 24 kbit/s with 40 ms frames is about 3 kB/s, with headers 4 to 5 kB/s for each voice.

| Case | Into the server | Out of it |
|---|---|---|
| One speaks, 5 near by | 5 kB/s | 25 kB/s |
| A full world of 32 in one place, 4 speak at once | 20 kB/s | 620 kB/s |
| One call, both speak | 10 kB/s | 10 kB/s |

An hour of the worst case is about 2.2 GB. The server passes frames on unread, as it does poses: no mixing, so little
work for the processor. It has to hold to: at most 8 voices for each listener, the nearest; a limit of frames a second for
each speaker; frames dropped rather than queued when a line is behind (`BUFFER_MAX` in `src/world.js`); and who may hear
whom asked again when somebody blocks, hides or leaves.

Unknown until asked: whether Cloudflare is content with steady voice through the tunnel; its terms have limits on
media. With LiveKit the traffic goes past the tunnel to a server of its own, whose traffic counts there.

## Order

1. One voice from game to game on the local server, with side and distance. 2. Hearing test on two real lines, with
numbers for delay and gaps. 3. Decide the carrier. 4. Near voice behind an option that is off. 5. Calls. 6. Crews and radios.
