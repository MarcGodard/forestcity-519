# Forest City driving views

Open `gallery.html` in this folder for 14 before and after pairs and 85 selected drives. Click a picture for its original size. Start with the sedan looking back, the semi with a trailer, and the bus coming out of V. All picture names below are relative to this folder.

## What I drove

The London runs covered all 28 drivable kinds, plus the semi with its trailer. I cycled through the available cameras and used V in each. For cars and trucks that meant near chase, far chase, hood and driver. Each `rN/all.list` records the inputs and each `rN/run.log` records what the game reported.

* Yellow cab, sedan, compact, sports car, muscle car, SUV, limousine, police SUV, crossover, pickup, saloon, hatchback, minivan and stock car.
* Van, box truck, city bus, semi alone and coupled, work truck and fire engine. Additional bodies included the ambulance, garbage and recycling trucks, tow truck and snowplough with its blade.
* Sport bike, chopper, scooter and BMX in their three views. Tank and LAV with their sights. Helicopter and plane at street level only.

I repeated the sedan reversing and hitting a truck in all four views. Other runs sampled side and roof landings, a high speed night crash and ejection, a bus hitting from behind, tight turns, trailer backing, walls and eaves, bus stops, damaged doors, rain and snow. I used 16:9, 4:3 and a wide 7:3 view. These are targeted tests across the fleet. I did not crash every vehicle in every view.

## What changed and why

* **Driver and V.** Looking back often showed a headrest, the driver's own head or the inside of a trailer. The passenger car driver now leans between the seats and looks through the rear window. Looking left moves the eye past the headrest. V takes priority over free look. In chase, holding V keeps the same end in sight through the automatic turn in reverse. A fresh press once the camera has turned lets you check ahead.
* **Vehicles without a clear view back.** I chose a reversing camera at the back of the last body for hood view, closed cabs and the Vesper GT. It follows a hinged trailer. On bikes the view starts behind the rider. I removed the aircraft mirror that showed the tail from inside.
* **Mirrors.** The driver's seat had a floating display as well as a cabin mirror. Side mirrors on cars cropped a single picture from the tail, losing a passing taxi too soon. The seat now uses the mounted mirrors alone. Each visible side mirror has its own view from the glass. The inside mirror sees through the cabin where possible. The van and sports car use a view past their solid partitions. The hood keeps a wide display or the truck's pair of side views.
* **Mounts and damage.** I aimed the housings towards the driver, moved obstructed mirrors clear of pillars and added a windscreen mount. Reflections move with swinging doors and dented panels. The London bus brackets stay on the body when its doors fold. A separate bus seating adjustment keeps the upright headrest out of the camera when returning from V. I also closed gaps in day cab trim and corrected missing corners on rounded seats.
* **Framing and impact.** Chase distance accounts for vehicle size and camera pitch. The camera follows the body centre through a roll, stays level outside, and rises when a wall or tall vehicle leaves little room. The hood camera clears the fire engine roof and moves towards the front lip when inverted to stay above the road. Switching to an onboard view now cuts directly to it so the camera never travels through the roof. The camera moves to the side during truck entry and banks less on a leaning bike.
* **Articulated trucks.** The trailer used to count as traffic blocking the camera, so it faded out and the chase view climbed over it. The camera now frames both ends of the coupled rig, keeps the box solid and swings out on tight turns to show the tractor.

The changes are in `src/replay.h`, `src/player.h`, `src/game.h`, `src/vehicles.h`, `src/car_shapes.inc`, `src/crash.h` and `src/renderer.h`. I added `tip=` and `truck=` to `linux/play.inc` for repeatable rolls and truck variants. No city pack, road, save or network format changes. No commit.

## Pictures worth comparing

Round 1 is the original game. The last six pairs show fixes between later builds. Paint, traffic and screen size vary.

| What to look for | Before | After |
| --- | --- | --- |
| Rear window from the sedan | r1/car01_sedan0008.jpg | r12/car01_sedan0008.jpg |
| Whole trailer in chase | r1/car29_rig0001.jpg | r12/car29_rig0001.jpg |
| Road behind the trailer | r1/car29_rig0006.jpg | r12/car29_rig0006.jpg |
| Box truck wheels above the controls | r1/car09_truck0001.jpg | r12/car09_truck0001.jpg |
| Road over the fire engine nose | r1/mir28_pumper0002.jpg | r11/mir28_pumper0002.jpg |
| Clear view behind the scooter | r1/car16_scooter0006.jpg | r12/car16_scooter0006.jpg |
| One cabin mirror with three targets | r1/mir01_sedan0006.jpg | r10/mir01_sedan0006.jpg |
| Semi passenger mirror past the pillar | r1/mir24_semi0005.jpg | r11/mir24_semi0005.jpg |
| Passing taxi in the left mirror | r4/pass1L0007.jpg | r5/pass1L0007.jpg |
| Truck mirror after a night impact | r11/hit9v30006.jpg | r12/hit9v30006.jpg |
| Sedan upside down | r3/roof00005.jpg | r4/roof00005.jpg |
| Tractor visible around the trailer | r9/longR0007.jpg | r10/longR0007.jpg |
| Bus backing against the church | r8/park100010.jpg | r11/park100010.jpg |
| Road returns after V on the bus | r12/car10_bus0009.jpg | r13/car10_bus0009.jpg |

## Verification and limits

The Linux offscreen runs built and rendered the changes. All five parts of each of the last two rounds exited successfully. Round 12 returned 288 of 288 frames and round 13 returned 276 of 276. I checked the final sheets and individual frames, including the repeated bus turn and both steering directions after V. The requested C++17 syntax check passed. All 895 distinct gallery images decoded locally.

For mirror checks I placed a bus behind on the left, a taxi in the middle and a police SUV on the right. I compared the exterior reference with the reflections, then watched traffic pass on each side by day and at night. The stock car still has a cage bar near the top of its rear view. Pillars and trailer sides can still hide traffic. These are fixed mirror views with approximate optics. A dent moves the reflection origin but does not precisely re-aim the glass for every crease.

Some early capture batches were killed or timed out. I repeated incomplete drives in later batches. Six individual last frames in round 8 were accidentally overwritten while making a contact sheet. I recovered smaller copies from the intact sheets and repeated those drives in round 9. The gallery does not use those six copies.

I judged sampled frames and logs on Linux. I did not hand drive, assess continuous camera motion, benchmark the extra side views, or test macOS, New York or airborne flight. The aircraft still share the same forward view in modes 2 and 3. The trailer has no driver of its own.
