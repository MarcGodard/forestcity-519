---
type: Story Plan
title: Lefts Only
description: Story about racing, from a dead car in a field to a race against number 8 at Delaware Speedway, eight chapters. Built in src/tale_oval.h; what was built differently stands first, the plan below it.
tags: [stories, plan, racing, speedway]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-25T13:00:00-05:00"
sources:
  - id: speedway
    resource: ../speedway.md
    title: Delaware Speedway in the game, race nights, open laps, what is measured
---

# LEFTS ONLY

Key `oval`, file `src/tale_oval.h`. Page: "A dead race car, a man with a big lawn, and number 8, who is always in front."

The car stood in a field on Brigham Road for eleven years. Walt has a lawn, tools and an opinion. Denise
Pinnegar drives number 8, the fastest in the game's field (`RACER[1]`, D. Pinnegar, skill .97),
and has no time for him. Over a summer of Fridays she becomes the one who tells him the truth, then the one he
helps home, and in the end she keeps her car on the same lawn. On the track they stay rivals.

**Story and race nights.** The race nights are the game's own (`src/racing.h`) and stay so: sign in at
the shed in the infield, Fridays, May to September. No chapter runs during one: `desk()` takes nobody who has a job.
The story stands between them and reads what came of them: `racing.starts`, `top`, `wins`, `day`, by a `Cond` out of a lambda.
He races when he likes, and the next chapter knows. All drivers are made up.

**Needs the wider map.** The pack in `final` ends at x -12030; the track lies at -13700. Chapters 1, 2, 5, 6 and 7 lie
inside today's pack and can be built and played now. Chapters 3, 4 and the race of 8 wait for the bake.

Step names are those of the kit (`llm-wiki/stories.md` on branch `stories`).

## As built

`src/tale_oval.h` is right where this page differs. All eight chapters are built. Changed while playing:

- WALT is EARL: there is a Walt with a car in ONE MORE SUMMER already.
- **His car is number 1** ("she cost one dollar"), five paints at the end of `RACER` in `src/stock.h`: rust, primer, and one
  for each sponsor. The sponsors are WOODHULL TURF, MAUDE TOWS and THIRD CUP COFFEE, since the plan's names stand on other cars.
- **No race car as a reward to drive on the street.** After chapter 3 Earl brings it to the shed on race nights: sign in without
  the 240 for the house car and without a bill for dents; open laps for nothing (`crewPaint()`, read by `Speedway::desk()`).
- **Chapter 3** measures. Three cones in each turn: turn in, inside, way out. Behind her a bar tells how much of the way he is
  in her tracks, and after each turn she names the one thing that was wrong (too early, not inside, not out to the wall, on the
  grass). Alone he has a clock: how far over 24 s, and in which pair of turns he leaves how many tenths. Then, if he likes, 21.5.
  He may stop after three laps; the story goes on.
- **Chapter 4**: old wheel off, new one on, 60 s; the gun clicks when a nut is tight, held longer it strips. Without a race he
  can begin it only out of season (October to April), else it waits for his first feature.
- **Chapter 5**: she follows the way he has driven. The bar falls when he is closer than 7 m or farther than 36, or beside her.
- **Chapter 8 is a race**: six laps, two cars, a standing start at the line. She gives him four fifths of what her clock and his are
  apart, so he wins by being a little better than he was. It does not wait for a Friday. Beaten her in a feature
  (`Speedway::ahead8`), she mentions it.

Numbers, by keys through a script: careful hands do 22.0 s alone, she does 19.3. Tow 200 s for 1.95 km. An egg stays whole at
45 km/h, which is just in time.

## People

| | Who | Look | Stands at |
|---|---|---|---|
| WALT | raced in the seventies, says so, 77 | coverall, straw hat, thin | `at(-10578, 2873, 45)`, on his lawn, Gideon Drive at Woodhull Road, 8 to 20 |
| DENISE | number 8, 39, welds for a living | ponytail, work jacket | `at(-13716, 5938)` in the infield, Tuesdays 10 to 20 from chapter 3; from chapter 8 on `at(-10573, 2877, 45)` beside Walt |
| CORA | grows grass on Gideon Drive and sells it by the roll, 50 | rubber boots, sun hat | `at(-11304, 3946)`, 8 to 18 |
| RUDY | one coffee trailer, SECOND GROOVE, 33 | apron, beard | `at(-10047, 2474)`, 7 to 15, Gideon at Tote Road |
| MAUDE | towing, Kilworth, 64 | vest, short grey hair | `at(-10600, 2790)`, Woodhull Road, 8 to 18 |

## Places

| Place | Where | Looked at in a picture |
|---|---|---|
| The car in the field | beside Brigham Road, open grass, no fence, `at(-11647, 4423, 251)` | yes |
| Walt's | a long low house alone on a lawn, west of Gideon at Woodhull; its drive comes in from Woodhull Road at -10562, 2858, and the game parks cars at its end, keep off -10585, 2884. He works on the grass, there is no shed. Race car `at(-10574, 2885, 313)` | yes |
| Gideon Drive between them | 1.95 km | yes |
| Track | middle -13706, 5926; the sign in -13710, 5932: keep 5 m off | see [Delaware Speedway](../speedway.md) |
| The breakdown | Gideon Drive, `at(-11618.6, 4281.4, 315)` | no |
| Egg road | from Walt's by Gideon to Tote Road and to its south end, `at(-9775, 3280)`: 1.6 km | no |

Cars: slot 0 the race car (`VK_STOCK`): rusty brown, health .3; primer grey and whole after chapter 2; from chapter 6 in the colour he
picked. Slot 1 Denise's number 8 (`VK_STOCK`, `stockPaint(1)`); in chapter 5 her pickup (`VK_PICKUP`, black), `at(-11618.6, 4281.4, 315)`. Slot 2 Walt's pickup (`VK_PICKUP`, old blue), `at(-10569, 2866, 313)`.

## 1. ELEVEN YEARS OF GRASS (`tow`)

**When** 9 to 17, no snow. **Gives** WALT. **Hands** he tows, 1.95 km, with Walt steering the wreck behind him.

- Steps: `talk` WALT; `ride(WALT, "Take Walt's pickup, or anything that pulls")`; `drive(at(-11655, 4412), "The brown car on Brigham Road").within(12)`; `out(WALT)`; `say`; `tow(0, WALT, at(-10574, 2885, 313), "Tow it to Walt's, gently")`, `say` on the way; `talk` WALT.
- **Skill** soft on the gas, and brake long before: Walt has no brakes.
- **Surprise** things fall off behind them. He may hear it. That is chapter 2.
- **Fails** strap open: hook up again where they stand. A car wrecked: T, from the field.

> WALT: You drive? I mean drive. Or do you mean you have a licence.
> YOU: I get around.
> WALT: There's a late model in a field on Brigham Road. Hubert's. He says a dollar. I have the dollar.
> WALT (at the car): Eleven years. A groundhog had the back seat. There is no back seat. He made one.
> WALT: You pull, I steer. She's got no brakes, so if you stop, I'm coming with you.
> (300 m) WALT: Good. Boring. Boring is good.
> (near -11100, 3680, a clunk) WALT: That was nothing.
> (near -10700, 3115, a bang) WALT: That was something.
> (hard brake) WALT: Hello! I'm right here!
> WALT: Would you look at that. She rolls. Mostly she rolls.

End line: "Sold, one dollar". Pays 0, karma 1.

## 2. WHAT FELL OFF (`fell`)

**When** 8 to 19, after chapter 1. **Gives** WALT. **Hands** he searches the ditch along Gideon Drive for three things by where he heard them.

- Steps: `talk` WALT; `find(at(-11112, 3718), 130, WHEEL, "The clunk was at the bend")`; `find(at(-10706, 3104), 110, CAN, "The bang was on the long straight")`; `find(at(-11566, 4240), 120, TOOLBOX, "And something went right at the start, Walt thinks")`, each with `take` and `say`; `leave(at(-10571, 2891), TOOLBOX, "all of it")`; `choose`; `talk` WALT; `pass(600, "Walt works. He says it's thinking")`.
- **Skill** yesterday's ears, today's eyes. At 60 he sees nothing; on foot or by bicycle he does.
- **Surprise** the toolbox is not from the car: D. PINNEGAR is scratched into the lid.
- **Choice** "Walt could use a set like that" / "Keep it for D. Pinnegar" (note `box`). It opens chapter 4 differently.
- **Fails** cannot.

> WALT: We're a wheel short. I noticed at breakfast.
> WALT: I heard a clunk, a bang, and one I didn't like to mention.
> YOU (toolbox, phone): There's a name on this.
> WALT: That's not mine. I'd remember a socket set like that. I'd have a photo of it.
> WALT (kept): Pinnegar. You'll meet her. Lord help you, you'll meet her from behind.
> WALT (his): You sure? Ah well. I'm old. I'll feel bad later.
> WALT: Give me a night. Then we go left.

End line: "Complete, some of it hers". Pays 0.

## 3. HER LINE (`line`)

**When** a Tuesday, May to September, 10 to 17, dry. **Gives** WALT by phone, at the track, `at(-13716, 5944)`. Slot 0 waits at the way out of the pits. **Hands** he learns a line by driving in the tracks of somebody who has one.

- Steps: `talk` WALT, DENISE; `drive(<oval, station 0>, "Out onto the track", 0).within(14)`; `followCar(1, DENISE, <24 points of the oval, three times>, "Stay on number 8", 0, 45, 24)`, `say` each lap; `until` (one lap alone under 24 s; time and best on the screen); `talk` DENISE.
- **Skill** three laps behind her at 24, 27 and 30 m/s. Then alone. 24 s is a fair wall: the others do 19 to 21 in a race.
- **Fails** loses her: T, "Lost? It's an oval." Car wrecked: T.
- **Author** the points come from `gTown.oval.place(s, 0)`, never typed in.

> DENISE: Is that Hubert's car? I thought the groundhog was driving it.
> WALT: Three laps behind you, Denise. That's all he asks.
> DENISE: He didn't ask. Fine. Stay off my bumper and don't be creative.
> (lap 1) DENISE: You're braking where you're scared. Brake before you're scared.
> (lap 2) DENISE: Out to the wall. It won't bite. It bites if you touch it.
> (lap 3) DENISE: Hm.
> (alone, over 24) WALT: That was a nice drive. Now a quick one.
> (under 24) WALT: Twenty-three and change! In a flower bed!
> DENISE: Friday, then. You'll start wherever they put you. Stay there till you know why.

End line: "Hm". Pays 100. The page then says: "Race on a Friday. Sign in at the shed in the infield, 5 to 9:30 PM".

## 4. SEVENTY-FIVE SECONDS (`pit`)

**When** once `racing.starts > 0`; a Tuesday, 10 to 18. **Gives** DENISE by phone, in the infield. **Hands** he puts four wheels to number 8 on foot, against her watch.

- Steps: `talk` DENISE; `until`, or four pairs of `take(at(-13724, 5950), WHEEL, "a wheel")` and `leave` at the corners of slot 1, which stands `at(-13716, 5949, 90)`, all in 75 s; `choose`; `talk` DENISE.
- **Skill** near ones first, and never the long way round. She counts out loud. As often as he likes; after three tries "It'll do".
- **Choice** with `box`: "This yours?" (note `friend`) / "Later" (she sees the lid anyway). Without: "Walt has your sockets" (note `friend`) / "Nothing".
- **Fails** too slow: again from the first wheel.

> DENISE (top 1 to 3): Podium. In a flower bed. I looked at the sheet twice.
> DENISE (top 4 to 8): You were in everybody's way out there. But politely.
> DENISE (top 9 up): You finished. Half of them don't. Don't let it go to your head.
> DENISE: My cousin does my wheels, and he's getting married. Four wheels, seventy-five seconds.
> (halfway) DENISE: Thirty. It's a wheel, not a baby.
> (done) DENISE: He never once did that under eighty. Don't tell him before the cake.
> DENISE (box): I lost that at the gate in 2019. I accused three people. I wrote one of them a letter.
> DENISE (Walt has it): Walt. Of course. I'll go and get it, and he'll make me eat something.

End line: "Hands". Pays 250, karma 2, with `friend` 5.

## 5. NO LIGHTS (`lights`)

**When** two days later, 22 to 3, dry, May to September. **Gives** DENISE by phone, on Gideon Drive, `at(-11626, 4277)` beside her dark pickup. **Hands** he drives ahead of somebody who sees only what he lights. 1.9 km.

- Steps: `talk` DENISE; `choose`; `until` (he drives to `at(-10574, 2885)`, she follows in slot 1; he has to stay 8 to 35 m ahead with his lights on, a bar SHE SEES YOU), `say` on the way; `talk` DENISE.
- **Choice** "Stay close, I'll go first" / "I'll call Maude" (note `sent`, the chapter ends there; she is not angry, that is worse).
- **Skill** not pulling away. Two bends.
- **Fails** bar empty: she stops and honks, he has to go back. Three times: Maude comes, note `sent`.

> DENISE (phone): You up? I'm on Gideon Drive. I'm the dark bit.
> DENISE: Alternator. It all went out, one after the other. Like a birthday cake.
> YOU: Stay on my lights.
> DENISE: Don't be creative.
> (first bend) DENISE (phone): You brake before you're scared now. Who taught you that?
> (second bend) DENISE (phone): That was rhetorical.
> DENISE: Can I leave her here tonight? Walt won't mind.
> YOU: Walt will bring you a sandwich.
> DENISE: He's got room for two here. Funny. I never noticed.
> DENISE (sent): It's fine. Maude's on her way. That's what one does. Good night.

End line: "Eight to thirty-five metres". Pays 0, karma 5. `sent`: karma 0, "Maude came at one".

## 6. A NAME ON THE DOOR (`name`)

**When** two days later, 8 to 13. **Gives** WALT. **Hands** he asks three people for money and has to hear what each wants instead.

- Steps: `talk` WALT; `talk` CORA, `choose`; `talk` MAUDE, `choose`; `talk` RUDY, `choose`; `choose` whose name; `go(at(-10571, 2891), "Back to Walt's", 8)`; `pass(120, "Two coats and some swearing")`; `talk` WALT.
- **Skill** each says in passing what is missing. The answer that fits brings 600, any other 250. Right ones: note `cora`, `maude`, `rudy`.
- **Choice** one door, one name (note `door` 1, 2, 3), and that offer is what he gets:
  - CORA, GIDEON SOD, green `0x2f7a3a`.
  - MAUDE, KILWORTH TOWING, yellow `0xe9b71d`. Afterwards `prices`: 30 percent off at the repair shop in Byron, door -6793.6, 2618.6.
  - RUDY, SECOND GROOVE, cream `0xd8c8a4`. Afterwards coffee from him for nothing, `r.ask`, heals.
- **Fails** cannot.

> WALT: Tires, two hundred each. Pride's free, but it doesn't grip.

> CORA: Racing? I grow grass. Nobody's ever cheered.
> "People should cheer for grass" / "It's good advertising" / "They crash on it sometimes".
> CORA (cheer): They should, shouldn't they? Six hundred. And I want to hear it from the bench.
> CORA (else): Two-fifty, and mind my edges when you turn around.

> MAUDE: You know when people call me? Three in the morning. From a ditch.
> "That's good business" / "I'll stay out of the ditch" / "Is that a no?"
> MAUDE (ditch): Say it again and I'll write it down. Six hundred, and I'm keeping the paper.
> MAUDE (else): Two-fifty. You'll pay it back at three in the morning.

> RUDY: I get six people on a Sunday. Four of them are lost.
> "I'd drink a lot" / "Lost people buy coffee" / "I'll park her here Sundays".
> RUDY (Sundays): Right by the menu board. Six hundred. Do I have six hundred? I do now.
> RUDY (else): Two-fifty. And a muffin. The muffin's older than the offer.

> WALT: Now she's got a name on her. Now it matters if you finish.

End line: "Still wet, don't touch". Pays 600 or 250.

## 7. THE EGG (`egg`)

**When** it rains, 9 to 19, May to September. **Gives** DENISE by phone, at Walt's. **Hands** quick and smooth on a wet road with an egg on the dash.

- Steps: `talk` DENISE; `drive(at(-9775, 3280), "Out to the end of Tote Road. Keep the egg", 0).smooth("EGG", "egg1").by(150)`; `say`; `drive(at(-10574, 2885), "And back", 0).smooth("EGG", "egg2").by(150)`; `talk` DENISE; `choose`.
- **Skill** 1.6 km each way in the wet. Slow enough for the egg, quick enough for her watch: about 45 km/h all the way, so no stopping and no bravery.
- **Choice** the bet: "Loser rakes Walt's lawn all fall" / "Loser cooks for Walt" (note `bet` 1, 2).
- **Fails** too late: T. Broken eggs only change the lines.

> DENISE (phone): Rained out. Come to Walt's. Bring the car. I've got the egg.
> DENISE: Everybody thinks fast is feet. It's hands. Hands and an egg.
> YOU: What if it breaks?
> DENISE: I brought a dozen. I've met you.
> (halfway, whole) DENISE (phone): Still an egg? Huh.
> (halfway, broken) DENISE (phone): I heard that from here. There's another one in the door.
> DENISE (both whole): Look at that. You drive like you've got something to lose.
> DENISE (one broken): One out of two. That's breakfast.
> DENISE (both): Well. Nobody goes hungry.
> DENISE: Next dry Friday. You and me. The other eighteen can do what they like.

End line: "Sunny side up". Pays 100.

## 8. WHOEVER'S SECOND (`second`)

**When** once he has driven a feature after chapter 7 (`racing.day` later than the day of the chapter), a day later, 9 to 18. **Gives** DENISE by phone, at Walt's. **Hands** he settles a bet, and makes room.

- Steps: `talk` by result; the loser pays. He lost: `until` (E held at five spots of the lawn, 5 s each), or with `bet` 2 `take(at(-10047, 2468), BAG, "Walt's supper")` at Rudy's and `give(WALT)`. She lost: `choose`; `take(at(-10563, 2888), TOOLBOX, "her toolbox")`; `leave(at(-10571, 2891), TOOLBOX, "her toolbox")`; `talk` DENISE, WALT.
- **Result** he was ahead of number 8 (extra work 2); until that exists: he came home in the first three.
- **Choice** when she rakes: "Give me the other rake" (note `rake`) / "You missed a spot".
- **Fails** cannot.
- **Stays** number 8 stands at Walt's, `at(-10566, 2893, 313)`, Denise beside him. `r.ask("have her look at the car")`: his race car is whole again, once a day, with one line of advice. The race car is his (`Reward` car `VK_STOCK`), so he signs in without the 240 for the house car. She races him every Friday and does not lift.

> DENISE (he won): I saw your bumper all night. It has a dent in it shaped like a duck.
> DENISE (she won): You were good. You were really good. The rake's behind the pickup.
> DENISE (she won, `bet` 2): You were really good. Walt likes gravy.
> WALT: I've had this lawn since 1981 and nobody ever bet on it.
> DENISE (rake): You know you don't have to.
> YOU (rake): I know.
> DENISE (spot): That's a shadow. ...Fine. That's a leaf.
> DENISE: They're selling my shop. I need room for one car, and somebody who can hold a wheel.
> WALT: There's room. It's very tidy.
> DENISE: Fridays I'll put you in the wall if you're slow. The other six days...
> YOU: The other six days we share the sockets.
> DENISE: Don't be creative.

Advice: "Cool tonight. It'll stick. Go early." "The man in front of you is proud. Wait for it." "Finish. I'm not welding on a Saturday." "Brake before you're scared. That one's free every time."

End line: "Two cars, one set of sockets". Pays 500, karma 5, the race car.

## Extra work

1. The baked wider pack. All points west of x -12030 have to be checked again then.
2. Chapter 8: `racing.h` keeps his place, not hers. One number in the save, whether he was ahead of number 8 in the last feature, about five lines in `finish()`.
3. Chapter 3: `followCar` along the oval at up to 30 m/s. The driver of the streets may cut the bank; `Speedway::drive` with one entry is the better hand. And a lap clock in an `until`; the one of open laps reads only when no job runs.
4. Chapter 5: a car that follows him, some thirty lines: `Driver::drive` with his place as goal, her lights off.
5. Chapter 6: his colour on the car, and whose name: `StockPaint` tells number and board by the colour, any other colour becomes the house car, number 50. Three more paints for him, or only the colour changes and the name is talk.
6. Order of includes: `tales.inc` after `racing.h`, for conditions that read the race nights.
7. `Reward` with `VK_STOCK`: a race car as his own, parked at home, driven on the street. `desk()` takes any stock car he sits in, the garage may not know it.
8. Holding E at a spot with a bar: the same as in [Oak Street](oak-street.md), build it once.
