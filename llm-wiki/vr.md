---
type: Reference
title: VR and three screens
description: How one moment becomes several pictures, what may move the view of a headset and what may not, what it costs, how to test it without a headset, and what still needs a real one.
tags: [vr, openxr, screens, renderer, testing]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-28T20:00:00-05:00"
sources:
  - id: openxr
    resource: https://registry.khronos.org/OpenXR/specs/1.1/html/xrspec.html
    title: OpenXR 1.1 specification, Khronos Group
  - id: loader
    resource: https://github.com/KhronosGroup/OpenXR-SDK
    title: OpenXR SDK, release 1.1.65, headers and loader
  - id: matrix
    resource: https://github.khronos.org/OpenXR-Inventory/runtime_extension_support.html
    title: OpenXR runtime extension support, which runtimes take OpenGL
---

# VR and three screens

Both are off by default. Turn them on under Options, Headset and screens. The game keeps these settings in `views.txt` beside the saves.
Off, nothing of it runs: no library is opened, and `Renderer::render` makes the one picture it always made.

## Several pictures of one moment

- `Renderer::lenses` holds a `Facet` for each: place, axes, tangents to its four edges, where it goes. Empty: the camera
  of `View`. Perspectives need not be symmetric; shaders that rebuild places from depth take the middle from `uFwd`
  (not a unit vector then) or `uP[2].xy`.
- Done once: light, shadows, posing people, bent cars, the mirrors of the car, exposure (first lens), levels of detail
  (from `View::eye`, or the two eyes would disagree). Done for each: culling, the veil of walls, all of the main view,
  reflections, bloom, last pass.
- `Targets::also` keeps the last picture of the second and third lens, since drops on glass look into it.
  Whatever is emptied as it is drawn has to look at `Renderer::more` (see `Windshields::draw`).
- `gWide` tells everybody who culls by the angle in `View` that the picture reaches further.
- What is written goes on a sheet of its own (`gSheet.clear`: alpha has to come out right). `gSheet.VP` projects a place
  onto that sheet as seen from the head. New marks in the HUD that stand before something need `Hud::project` or `gSheet.at`.

## Rules for a headset

- Nothing but his head, the car he sits in and turns in steps moves the view. Shake, nodding, zoom and `View::roll` are left out.
- `Visor::fits` decides between his own eyes and the large screen. The large screen is the answer to every camera that
  is not his: `Game::filmed`, replays, death, a car on its roof, sports, rides, swimming, tanks, aircraft and [menus](menus.md) with a character or car preview.
  A new camera that takes the picture away from the player is noticed by itself when it moves `v.eye` in `Game::advance`.
- C sets the middle anew while he sees through his own eyes, else it changes the camera as ever.
- The runtime may leave another OpenGL context current and other state behind: every call into it ends in `Headset::settle`.
- Formats: finished colours go into an sRGB image with `GL_FRAMEBUFFER_SRGB` off, so nothing is converted twice. Reading one back needs `Pane::lay(..., linear)`.
- `starting 1` in `views.txt` while a headset is being started: found at the next start it turns VR off.

## What it costs

Measured before this on a GTX 1080 downtown: 7.6 ms at 1920 x 1080, 12.2 ms at 4.2 million points ([handoff](handoff.md)).
So about 3 ms that do not go by points and 2.2 ms for each million. A second eye draws the geometry again.
**Reckoned from that, not measured:** 72 pictures a second leave about 3 million points for both eyes, about 1250 across each;
90 leave about 2 million, 1000 across. The sharpness follows the card (`Visor::soften` goes on below the usual steps).
Measure with `tools/tour.py vr` and `tools/tour.py three` when nobody plays; the wide figures are points across an eye.

## Testing

- `vr=yaw,pitch,roll,ahead,up,right,wide` in a `GRIDLOCK_SHOTS` take: a make-believe headset without any runtime. A picture more
  than 2.5 times as wide as high shows left eye, right eye and sheet side by side. `screens=i,v` sets a line of `Views::all()`.
- `tools/vr_test.sh` in the image of `tools/vr_test.Dockerfile`: the real path through the loader, GLX and Monado, whose window
  shows what the glass would. `GRIDLOCK_VR=1` lets takes run in a window for that.

What was looked at on 2026-12-28, all in software: seat, bus, foot, aiming, board, motorcycle, crash, rain, night, map, phone,
options, replay, title in both eyes; Monado's own window with the head turning; Monado ending under way; no runtime, a broken manifest, a
runtime without its service and one that crashes. With both off, three takes (one 5120 x 1440, one at night in the rain) were the same to
the last point as before the change.

## Headsets on Linux with a GTX 1080 (December 2026)

[VR on Linux](https://vronlinux.org/docs/hardware/) rates standalone headsets that stream (Quest 2, 3, 3S, Pro, Pico 4) best: WiVRn, ALVR or Steam Link.
[Its page on cards](https://vronlinux.org/docs/hardware/graphics-cards/) calls the GTX 10 series acceptable, reprojection partial, driver 565 or newer, and says the
Valve Index does not work with it. NVIDIA's 580 drivers are the last for these cards. Streaming also takes some of the card for making the film.

## Not known without a real headset

Whether size, seat height and distance feel right; comfort; SteamVR, WiVRn and Meta Quest Link, which were never tried; the mask of hidden corners (Monado has none);
frame times; Windows as a whole beyond compiling. Motion controllers are not read. Canted displays are handled but untried.
