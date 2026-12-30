---
type: Design
title: Forest City menus
description: Layout, focus, back actions and input for the title and pause pages.
tags: [gridlock, menus, input]
status: draft
sources:
  - id: front
    resource: https://github.com/MarcGodard/forestcity-519/blob/main/src/front.h
    title: Front
  - id: ink
    resource: https://github.com/MarcGodard/forestcity-519/blob/main/src/ink.h
    title: Ink
---

# Forest City menus

## Two places

Keep the pine, FOREST CITY, city name, shade and first column fixed at the
title. A page opens beside the choice. Hold the camera while it is open.
Keep the top slot free for Update even before the check finishes. Only Update
uses amber. Keep the same choice under the pointer when the offer arrives.

Pause belongs to the street. Dim the scene, keep a mint heading and give the
first column room for the extra choices. Start the list and the page beside
it at the same height, 122 in pause or 182 at the title. Use the same rows
and input inside both menus. A page opened from pause returns there. A shortcut from play
returns to play.

Use the 720 high Ink canvas. Allow about 50 at each side and the bottom 66
for hints. Keep both columns together near the centre on very wide screens.
On three screens lay out on the middle one. The headset uses the same sheet.
See [VR and three screens](vr.md) for projection and pointer coordinates.
When space runs out, replace the list under the heading. Use this layout
for wide tables too. Keep a preview beside the editor when choosing a saved
game, clothing or paint. The map needs the whole sheet.

## Drawing

- Use the title lettering (FN_CAPS) for headings and commands. Use FN_BODY
  for text, names and values. Typical sizes are 26 for headings and main
  choices, 20 for rows, 18 for text and 16 for hints. Keep the wordmark large.
- A row has a dark green ground and a light label inset 16. Aim for a 40
  high button with 5 clear between rows. Give the whole button one target.
  Use a scrolling window on long lists. Keep the focused row in view and
  show which end has more. Only visible rows take clicks.
- Fill the focused row with mint and use dark lettering. Outline the parent
  choice while its page has focus. Outline a focused text field so that the
  caret stays legible. Outline the focused amber button in white.
- Align details on the right and leave space between columns. Put a value
  that can change between left and right arrows. Omit the arrows on commands
  and fixed values. Fold long words in paragraphs. Scroll typed text to
  keep the caret in view.
- Ask a short question above the choices. Give a destructive action a coral
  mark, name what will be lost and start on the safe choice. Keep both
  confirmations where there are two. Asking for consent starts with neither
  answer selected. Leaving without answering keeps it undecided. In pause
  the Quit question starts on Cancel. Warn when a save is missing or failed.
  Saved games shows the live character even before the first save.
- In Stories, name the action for the current chapter in the hints. Back
  from Pass time returns to that story. The bank outlines the account in use
  and fills the focused action. Keep the cash balance visible above both
  accounts and show how much each action would move.
- In Multiplayer, keep the list position when returning from Contacts. Match
  the person by identity, since a new request can arrive above them. Use the
  arrows to choose a reply and the Send label to send it. In a long thread,
  scroll by line with the wheel, scroll buttons or left and right on Write.
  Back from an account code or a contact question restores its original row.
- In Gear, keep the same tabs above the list, album and stamp book. Use the
  bumpers to switch sections. Q still advances the album and T goes back.
  Mark each item as worn, carried or at home. Show where it will go on a
  separate button. Confirm sending gear home from the street. Keep the
  selection on the same item after it moves. The last card has its own
  button under the completed sets so the mouse can reach the portrait.
- At Custom Works, separate the paint samples from the label so each can
  be clicked. Keep the car on its own side of the page. Drag there to turn
  it. The wheel scrolls the list or zooms over the car. Use J and L to turn,
  I and K to tilt, Z and X to zoom. On a pad use the right stick and triggers.
  Keep the total and cash visible. Only paying on the bill changes the car.
- On the map keep the scale beside the location. Leave the bottom free for
  hints. Keep the map key and bus numbers beside the land. Pointing at a
  panel must not set a pin. Keep the key in the same order whichever
  markers load first. The trip list replaces the route numbers so that
  transfers fit. Outline the trip on the map and fill the focused choice.
  Back from a list returns to the land. Keep the first home question clear
  of both the map key and the card for the house under the cursor.

## Moving around

Use the same name on the row and the page. Keep option identifiers independent
of display order. Remember the row that opened a page. Back cancels one step
and restores that row. Use the top right for the Back button. Keep hints in
one line along the bottom in the order Choose, Change, Select, Back. Show
only available actions. Use the current device's keys or buttons. A still
pointer must leave keyboard and pad focus alone.

F focuses the map key. With buses on, I focuses the route numbers or the
trips. On a pad use up or down on the cross for the map key and left for
buses. Keep the left stick for panning. The right bumper can arm travel
once the player has earned it.

Use the same rectangles for painting and pointing. Check the result with
the scripted takes in [the codebase map](codebase-map.md), including long
names, a late offer, full save slots and returns from nested pages. Exercise
the real input path as well as drawing sample pages.
