# Forest City driving views after the 0.4.1 merge

I addressed all five review findings. Open `review.html` for 18 drives with playback, frame stepping and synchronized comparisons. Start with the sudden turn beside the church, leaving the trailer and the box truck with missing doors. The final build's 11 contact sheets are below the playback controls. The original fleet gallery is linked at the top.

## What I drove

The first pass covered all 28 drivable kinds in London and a coupled semi. I cycled the available views and used V, including near chase, far chase, hood and seat in cars. I reversed and crashed the sedan in all four views. Other drives covered rolls, night impacts, speed, tight turns, rear impacts, trailer backing, passing traffic, rain and snow. That work corrected framing through rolls, obstructed forward and rear views, duplicate mirrors, reflections and mounting points, and trailer visibility. `REPORT1.md` lists the vehicles, the first changes and 14 comparisons.

After the merge I repeated the problem cases with a sedan, taxi, police SUV, van, box truck, city bus, fire engine and semi with and without a trailer. I tested slow and quick pans, a sudden 135 degree change, driving parallel to a church, backing into walls and vehicles, coupling in a yard, releasing the hitch, removing doors and watching traffic pass by day and at night.

## What changed and what the drives showed

Round 15 is the baseline after the merge. I compared matched frames at up to 30 pictures per second and logged motion at 60 simulation ticks per second. The distances below measure camera movement relative to the vehicle. Each round has its own `all.list` and `run.log`.

### 1. Chase view beside walls

The camera could jump straight overhead in one tick. It now eases upward at up to 5 radians per second. A fast mouse pan slows sideways while the lens rises past eaves. The game checks the wall at each intermediate angle and looks ahead for corners when the car moves across the picture. The camera starts lifting below 96% of normal clearance and waits for 104% before releasing. It settles more slowly between projecting columns.

| Biggest change in one tick | Before, r15 | After, r20 |
| --- | ---: | ---: |
| Sedan mouse pan, climb | 40.9 degrees | 4.8 degrees |
| Sedan mouse pan, eye movement | 3.90 m | 0.57 m |
| Sudden 135 degree input, climb | 78.2 degrees | 4.8 degrees |
| Sudden 135 degree input, eye movement | 8.67 m | 0.60 m |

In `r18/edge0` the clearance crossed 96% six times. The camera entered the raised state once at 1.30 s and left at 2.98 s. In r19 the church briefly hid the bus and rig even with the smoother climb. Slowing the sideways swing on long vehicles kept them visible in r20 and the final r21 repeats.

### 2. Coupling and releasing a trailer

The aim point used to move nearly 3 m in one tick. The camera now follows tractor movement immediately and blends the extra length, height and shift toward the trailer over one second. After release it checks traffic from the tractor while the aim point clears the box. This also stopped the trailer flashing transparent during release.

The largest aim point step fell from 2.97 m to 0.17 m on both attachment and release. Looking straight down the rig, the largest eye movement on release fell from 13.94 m to 0.72 m. I tested a scripted attachment and also reversed onto a parked trailer in both chase views. In the final `pin` drive the game reported a hitch gap of 4 mm at 2.3 s and 1 mm at 3.0 s.

### 3. Reversing into a wall

The reversing camera sat on the tail, leaving too little room for the 16 cm near plane. It now sits 32 cm inside the last body, checks for obstructions from farther inside and omits that body from this view. With a trailer it rides at the back of the trailer.

In the straight reverse tests the smallest measured distance along the centre of the view rose from 0 to 22 cm for the sedan and from 1.3 to 34.9 cm for the bus. The wall stayed visible at contact. I also checked angled approaches, a parked taxi and traffic behind a rig.

### 4. Missing doors in hood view

A lost door blacked out its half of the split display. Hood view now uses the original mounting position for that side. The driver's seat still loses a mirror attached to a missing door. The London bus keeps its body brackets. I removed one door and then both. In `r21/doorpass0010.jpg` the semi still shows a yellow taxi on the left and a police SUV on the right.

### 5. Cost of the car's side mirrors

I kept every visible mirror current so a passing car moves on every picture. The small door mirrors skip the extra depth pass and use less fine and distant geometry. The centre mirror, large truck mirrors and hood display keep their detail.

| Average counted draw calls per visible side | r15 left | r16 left | r15 right | r16 right |
| --- | ---: | ---: | ---: | ---: |
| Sedan | 388 | 152 | 443 | 215 |
| Taxi | 381 | 148 | 439 | 214 |

This saved about 51% to 61% of the counted calls in those side views. Traffic varied between runs. These are renderer counters for the individual mirrors. I did not measure GPU time or overall frame rate. In `r18/costwide0002.jpg` all three reflections are visible together. The final sedan frames `r21/cost10010.jpg` and `r21/cost10012.jpg` show the taxi and police SUV on their respective sides.

## Pictures to compare

Names are relative to this folder. The bus and rig pairs compare two stages of the wall fix. Step through the surrounding frames to judge motion. The log gives a clearer measure of reverse clearance than the wall texture alone.

| What to watch | Before | After |
| --- | --- | --- |
| Mouse pan beside the church | r15/panwall0008.jpg | r20/panwall0008.jpg |
| First frame of the sudden turn | r15/snapwall0005.jpg | r20/snapwall0005.jpg |
| Bus clearing the church | r19/pan100003.jpg | r20/pan100003.jpg |
| Rig clearing the tower | r19/panrig0005.jpg | r20/panrig0005.jpg |
| Tractor position as the trailer appears | r15/hook0006.jpg | r16/hook0006.jpg |
| Horizon after release | r15/dropback0007.jpg | r17/dropback0007.jpg |
| Wall at the sedan's tail | r15/tail0007.jpg | r16/tail0007.jpg |
| Both box truck doors gone | r15/door90005.jpg | r17/door90005.jpg |
| Semi display after damage | r15/door240006.jpg | r16/door240006.jpg |
| Taxi in the sedan's left mirror | r15/cost10005.jpg | r16/cost10005.jpg |

## Verification and limits

The second pass changed `src/replay.h`, `src/crash.h` and `src/renderer.h`. I removed temporary diagnostics before the final Linux build. All five parts of r21 exited successfully. I checked all 11 sheets, decoded all 270 frames and inspected individual pictures. The requested C++17 syntax check passed. One r16 process exited with 137. I repeated the missing box truck and wall drives in r17. I checked the gallery's 554 frame paths, paired times and contact sheets locally. I did not test playback in a browser.

Tight spaces can still call for a rapid climb to an almost overhead view. The end of a long trailer can reach the bottom of the picture during a swing. Some scripted starts briefly show the bus interior or trailer surface as the vehicle appears around the camera. The hitch measurements cover changes while already driving. I tested deliberate release and did not separately force a crash to tear off the trailer.

These were scripted Linux drives. I did not hand drive, repeat the entire fleet after the merge, crash every vehicle in every camera, test macOS or New York, or fly the aircraft. The first pass checked aircraft at street level. The trailer has no independent driver. I left the city pack, roads, saves and network format unchanged and made no commit.
