---
type: Story Plan
title: Second Shift
description: Story plan about work and pride in a factory city, eight chapters, with places, steps, failures and all spoken lines. Not built yet.
tags: [stories, plan, work, trucks, trains]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-25T13:00:00-05:00"
sources:
  - id: trains
    resource: https://github.com/MarcGodard/forestcity-519/blob/main/src/trains.h
    title: Timetable of the trains, the freight that stands across Richmond Street
---

# SECOND SHIFT

Key `shift`, file `src/tale_shift.h`. Page: "A small plant, one last order, and a favour that should have been refused."

Gore Road Stamping makes the hinges for school bus doors. One order keeps the second shift alive.
The player starts by fetching coffee. Later he drives a truck somewhere at night because a tired man asks him
to, and learns after the weekend what was in it. Nobody here is a crook, only short of money. The plant and
everybody in it are made up; the building on Firestone Boulevard carries no name in the game.

Notes that matter later: `looked` (he opened the back), `refused`, `paid` (he took Lyle's 400), `told` (who told Rosa),
`cookies` (Gus and the detour), `kept` (Wendell stays).

Step names are those of the kit (`llm-wiki/stories.md` on branch `stories`). A question with a right answer:
the wrong one gets a `say`, then the same `choose` once more with `.if_()`.

## People

| | Who | Look | Stands at |
|---|---|---|---|
| ROSA | runs the second shift, 58, counts everything | small, grey hair tied, yellow vest | `at(6594, 181, 45)`, 14 to 22 |
| WENDELL | one truck, one bad back, 61 | big, cap, plaid, belly | `kerb(75, 568)` for chapter 2, `kerb(-176, -1090)` for 3, then `at(6700, 170)` |
| IMRAN | engineer, 24, first job, talks when nervous | shirt, glasses, backpack | `at(6590, 186, 45)`, 9 to 18 |
| GUS | set dies for forty years, retired, 74 | cardigan, flat cap | `kerb(3711, 488)`, 10 to 18, by the carved band on Hamilton Road |
| LYLE | buys what others sell, polite | clean work jacket | `kerb(6010, -712)` in chapter 4, `at(7739, 598)` in 6 |

## Places

| Place | Where | Looked at in a picture |
|---|---|---|
| Plant, lawn before the fence | Firestone Boulevard, `at(6594, 181)`; the game's FACTORY JOB has its door at 6598.8, 176: keep 4 m off | yes |
| Truck at the plant | `at(6690.9, 165.8, 339)` | no |
| Bakery | Charterhouse Crescent at Clarke Road, door 6573.4, -681.1; stand `at(6580, -667)` | no |
| Truck on Horton Street | `at(44.7, 569.2, 160)` | no |
| Low bridge, 3.3 m | Talbot Street between Horton and York, tracks about -36, 425 | the street, not the bridge |
| Bus station | York Street, truck `at(-106.8, 339.3, 341)` | no |
| Level crossing | Richmond Street, tracks at -215, -1137; south `kerb(-176, -1090)`, north `kerb(-243, -1184)` | south side |
| Night drop | Falcon Street, truck `at(5998.8, -729.6, 70)` | yes |
| Yard with the view | north of Oxford Street East, paved: truck `at(6172, -3905, 90)`. An orange and white checkered water tower stands due south over the fence, a billboard and a railway beside it | yes, from 6158, -3920 |
| Lyle's yard | Pension Lane by McMillan Street, `at(7739, 598)`, pickup `at(7700.9, 609.4, 339)` | yes |
| Old cookie works | Dundas Street, `kerb(3229, -1281)` | yes |

Cars: slot 0 Wendell's box truck (`VK_TRUCK`, faded green), slot 1 Lyle's pickup (`VK_PICKUP`, white).

## 1. FOUR COFFEES (`coffee`)

**When** any day 14 to 20. **Gives** ROSA. **Hands** memory and a careful drive, 1.7 km each way.
Rosa says four orders once. The task line only says "Four coffees". At the bakery he picks each cup from three, then brings them back without spilling.

- Steps: `talk` ROSA; `go(at(6580, -667), "Four coffees, from the bakery on Charterhouse Crescent", 5)`; `choose` four times; `take(at(6580, -667), BAG, "the tray")`; `give(ROSA, "the coffee").smooth("COFFEE", "spilt").by(260, "cold")`; `talk`.
- **Fails** never. A wrong cup, a spill or a cold tray only change the lines. Four right: note `sharp`, 60 dollars more.
- **Stays** Rosa's greeting uses his result.

> ROSA: You are not on my list. Can you carry four coffees?
> YOU: Probably.
> ROSA: I say it once. Mine is black. Imran, double-double. Press two, tea, milk in first. Joan, large, one sugar.
> ROSA: They have ten minutes. So do you.

Choices: "Rosa" (Black / One milk / Double-double), "Imran" (Tea / Black / Double-double), "Press two"
(Tea, black / Tea, milk in first / Coffee, milk), "Joan" (Large, one sugar / Small, one sugar / Large, no sugar).

> ROSA (all right): Four of four. I have people here twenty years who can't do that.
> ROSA (one or two wrong): Joan got a tea. She is being brave about it.
> ROSA (three or more): Interesting. Everybody has somebody else's.
> ROSA (spilt): And the bag is drinking the rest.
> ROSA (cold): Cold. It is wet, it is brown, it counts.

End line: "Break is over". Pays 120, karma 1.

## 2. THREE POINT THREE (`bridge`)

**When** next day, 9 to 17. **Gives** WENDELL by phone, on Horton Street. **Hands** a truck through town, 670 m as he describes it.
Wendell's back has given out half way. The hinges must make the coach to Windsor. His directions lead
under the bridge that eats trucks. The box is 3.16 m high and does not fit; the yellow signs say 3.3, and the bridge is a little lower than its sign.

- Steps: `talk` WENDELL; `drive(at(-106.8, 339.3, 341), "To the bus station on York. Straight up Talbot, he says", 0).whole(.25f).by(330, "missed")`; `pass(10, "Six skids, one porter, no comment")`; `say` WENDELL.
- **Skill** read the sign, find another way. Richmond (133, 343) and Wellington (490, 210) dip under the same tracks and are high enough.
- **Fails** the roof hits: the bridge says its own line (it does in the game already), `whole` is used up, T starts again on Horton. Too late: the next coach takes it, note `missed`.

> WENDELL (phone): You're Rosa's coffee guy? I'm on Horton Street and I can't stand up. Bring legs.
> WENDELL: Hinges, for the Windsor coach. My back went. I heard it go.
> YOU: Which way?
> WENDELL: Up Talbot, across York. Can't miss it. I'm going to lie on this lawn for a while.
> (phone, 60 s after he sets off) WENDELL: Quick thought. How tall is a truck?
> WENDELL (in time): You went round! I've been up Talbot twice. Well. Once and a half.
> WENDELL (missed): There's another at six. Windsor's not going anywhere.

End line: "The roof is still on". Pays 350, missed 200.

## 3. THE 5:54 (`train`)

**When** 17:15 to 17:40. **Gives** WENDELL, south of the tracks, `kerb(-176, -1090)`. No truck here, it would block the street.
**Hands** patience. The press is down for want of a switch the size of a thumb. Imran has bought one and stands
north of the tracks. He explains too much, the gates fall. The freight comes and
stops across the street for about a hundred seconds. Then it backs up.

- Steps: `talk` WENDELL; `go(kerb(-243, -1184), "Imran is on the other side of the tracks")`; `talk` IMRAN; `take(kerb(-243, -1180), LETTER, "the switch")`; `until` (the gates are down); `choose`; `give(WENDELL, "the switch").by(260, "late")`.
- **Choice** "Wait for it" / "Go round by the Adelaide underpass" / "Climb between the cars". Waiting wins. Adelaide is 1.4 km east and the same back: allowed, and late. Climbing: Imran stops him, `choose` again without that line.
- **Surprise** the train moves, the wrong way.
- **Fails** only if the train hits him. Late: note `late`, the shift goes home early.

> WENDELL: Imran's got the switch. He's over there, waving. Don't let him start talking.
> IMRAN: Oh good. So this is a proximity switch, and what is interesting...
> YOU: The gates, Imran.
> IMRAN: Oh. Yes. That is going to be long.
> IMRAN (climb): No. My uncle worked the yards for thirty years. You never go between them. Never.
> IMRAN (waiting): I counted the cars once. Eighty-four. I was late then, too.
> IMRAN (it backs up): It is going back. Why is it going back?
> WENDELL (in time): You waited. Nobody waits. Beautiful.
> WENDELL (late): I heard the whole train. Twice. Rosa sent them home at six.

End line: "One hour of hinges, saved", late "Tomorrow, then". Pays 260, late 140.

## 4. THE FAVOUR (`favour`)

**When** one day later, 22 to 3. **Gives** WENDELL by phone, beside his truck at the plant, `at(6700, 170)`. **Hands** a night drive, 2.6 km, and one question he may ask or not.

- Steps: `talk` WENDELL; `choose` 1; `talk` (if `looked`); `choose` "Still going?" "Drive it" / "No. I'm going home" (note `refused`, the rest `.if_(!is("refused"))`); `drive(at(5998.8, -729.6, 70), "Falcon Street. No hurry", 0).whole(.3f)`; `talk` LYLE; `choose` 2.
- **Choice** 1: "Just drive" / "Look in the back first" (note `looked`). Under a blanket lies a block of steel, chalked NO. 9.
- **Choice** 2, Lyle holds out 400 dollars: "Take it" (note `paid`) / "It's between you and Wendell".
- **Fails** the truck wrecked: T again. Leaves the truck for good: the chapter is forgotten and may begin again.

> WENDELL (phone): You up? It's a favour. A small one. It weighs two tons.
> WENDELL: Truck goes to Falcon Street. A man takes the keys. That's the whole thing.
> YOU: At this hour.
> WENDELL: The traffic's better. Please. I'm two payments behind on her.
> YOU (looked): That's from press nine.
> WENDELL (looked): It's spare. It's mostly spare. They haven't run it since March.
> WENDELL (refused): No, no. You're right. I'll do it. My back's not so bad.
> LYLE: You're not Wendell.
> YOU: He's lying down.
> LYLE: Everybody I deal with is lying down. Here. For your evening.

End line: "No questions asked", refused "Slept fine". `paid` 400 and karma -3, `refused` karma 3.

## 5. PRESS NINE (`nine`)

**When** Monday to Friday, a day later, 14 to 19. **Gives** ROSA by phone. **Hands** he looks for a truck with one picture to go by.
The order has changed and needs die no. 9. There is a clean rectangle on the floor where it stood.

- Steps: `talk` ROSA, IMRAN; `choose`; `talk` ROSA (answer); `say` WENDELL; `findCar(0, at(6300, -3850), 420, "Find the truck. Orange checks, and tracks beside it").help("There is one tower like that in town, out on Oxford East")`; `take(at(6172, -3913), LETTER, "the paper on the seat")`; `say` ROSA.
- **Choice** "I drove it. I didn't ask" (`told` 1, not offered when `refused`) / "Ask Wendell" (`told` 2) / "I don't know" (`told` 3, karma -4 unless `refused`).
- **Skill** from which street does one see orange checks, a billboard and a railway together? Slot 0 stands `at(6172, -3905, 90)` now.
- **Fails** cannot. The truck waits there.

> ROSA: The new order runs on number nine. Go look at number nine.
> IMRAN: There is no number nine. There is a very clean rectangle.
> ROSA: Two tons don't walk. Who had a truck here on the weekend?
> ROSA (told 1): You didn't ask. Well. You're telling me now. Sit up straight.
> ROSA (told 2): Wendell. I was at his wedding. Both of them.
> ROSA (told 3): Hm. You went a funny colour, but fine.
> WENDELL (phone): Lyle sent me a picture of the truck. Orange squares on a big tank, that's all I can see. Tell Rosa... no. I'll tell Rosa.

The paper: "1 block tool steel, 1900 kg. Bought as scrap. L., Pension Lane."

> ROSA (phone): Scrap. My number nine. Find me this L.

End line: "Bought as scrap". Pays 150.

## 6. SCRAP PRICE (`lyle`)

**When** next day, 9 to 17. **Gives** IMRAN by phone, at the bakery, `at(6580, -667)`. **Hands** he follows a pickup unnoticed, then talks a price down, then carries two tons home softly.

- Steps: `talk` IMRAN; `followCar(1, LYLE, {at(6900, 80), at(7110, 575), at(7194, 805), at(7700.9, 609.4, 339)}, "Stay behind the white pickup, not too close", 18, 160, 12)`, it starts `at(6591, -669.3, 159)`, 2.3 km; `talk` LYLE; `choose`; `talk`; `drive(at(6640, 188), "Bring number nine home in his pickup", 1).smooth("NO. 9", "scratched")`, 1.9 km; `say` ROSA.
- **Choice** he wants 900. "Nine hundred, then" (900) / "Your paper says scrap. I'll pay scrap" (300) / "Forty people make bus doors with that" (nothing; only with karma 20 or more and not `paid`) / "Here's your four hundred back" (400; only when `paid`).
- **Surprise** Lyle did not know what it was, and lends his own pickup.
- **Fails** too close or lost: T, the follow begins again. Not enough money: a line, and he may choose another offer.

> IMRAN: White pickup. He has been eating one bun for twenty minutes.
> IMRAN: I am not made for this. You go.
> LYLE: It's a block. I buy blocks.
> YOU: It's a die. It makes the hinge on a school bus door.
> LYLE: Nobody told me. They just sell it to me at night. Nine hundred.
> LYLE (scrap): You read my own paper to me. That's fair, and I hate it.
> LYLE (forty people): My sister drove one of those buses. Take my pickup. Brake early.
> LYLE (900): I'd have taken three. Sorry. Forget I said that.
> LYLE (400): The very same twenties. That's a first.
> ROSA (whole): There he is. Put him down like a baby.
> ROSA (scratched): What's this scratch? Never mind. We'll say it was always there.

End line: "Press nine is press nine again". Pays 200, karma 4.

## 7. THE MAN WHO COULD HEAR IT (`gus`)

**When** next day, 10 to 16. **Gives** ROSA by phone, at Gus's place on Hamilton Road. **Hands** he brings an old man across town, 3.3 km, and decides whether his detour matters.
Nobody left can set number nine. Gus can. He is listening to the carved bears.

- Steps: `talk` GUS; `ride(GUS, "Get a car. Gus does not do bicycles")`; `say`; `choose`; `drive(kerb(3229, -1281), "Past the old cookie works").within(14).if_(is("cookies"))`; `say`; `drive(at(6640, 188), "Bring Gus to the plant").by(780, "slow")`; `out(GUS)`; `talk` GUS, IMRAN; `pass(180, "Three hours, one hammer")`.
- **Choice** "All right, past the cookies" (note `cookies`, 5 km more) / "Straight there, they're waiting". With `cookies` he comes back every Tuesday to teach Imran.
- **Fails** Gus left behind in the car or the car wrecked: he takes the bus home, T from Hamilton Road. Slow costs a line only.

> GUS: They play the same song every day and I still like it.
> YOU: Rosa needs you. Number nine.
> GUS: Nine pulls left. I told them in '98. Has your car got heat?
> GUS (on the way): Go up by Dundas, would you? The old cookie works. It's not far. It's a bit far.
> GUS (there): My mother packed boxes in there. You could tell her shift by the smell of her coat.
> GUS (there): All right. That's enough of that. Drive.
> GUS (straight): No, no. Straight is good. It'll be there tomorrow. So will I, probably.
> GUS: You, with the glasses. Close your eyes. Hear that? That's nine being nine.
> IMRAN: I hear a loud bang.
> GUS: Good. That's all there is to know. The rest is forty years.
> ROSA (slow): I had tea ready. Then I had cold tea ready.

End line: "It pulls left". Pays 300, karma 3, with `cookies` 5.

## 8. LAST SKID (`last`)

**When** Monday to Friday, two days later, 5 to 6:30. **Gives** ROSA by phone, at the plant. **Hands** he waits in the cold with the others, then has a say about somebody's job.
The last skids went out at four. All stand on the lawn. Wendell stands at the far end, alone, `at(6612, 176)`.

- Steps: `go(at(6592, 183), "Stand with them on the lawn", 5)`; `wait(When().hours(6.8f, 8), "Wait for the light")`; `talk` ROSA, IMRAN; `choose`; `walk(WENDELL, at(6597, 184))` or `walk(WENDELL, at(6690, 172), true)`; `talk`.
- **Choice** "Let him drive for you. In daylight" (note `kept` 1) / "That's for him to say" (`kept` 2) / "I'd get another truck" (`kept` 0).
- **Fails** cannot.
- **Stays** 14 to 22 `r.ask("take a tray round")` once a day: 90 dollars and one of four thank yous. `kept`: Wendell and his truck stand at the plant. `cookies`: Gus stands beside Imran on Tuesdays, 10 to 14.

> ROSA (phone): If you're up, come and stand on the lawn. We do it for every last skid.
> ROSA: Forty thousand hinges. Somewhere there's a school bus that will shut properly.
> IMRAN: It pulls left. I corrected for it.
> ROSA: And him over there. Two tons, at night. What do I do with him?
> WENDELL (kept 1): I'll take the days. My back hates nights anyway.
> WENDELL (kept 2): I was short, and I was ashamed, and I picked the wrong one. That's all of it.
> ROSA (kept 2): Six o'clock Monday. Bring your own coffee. No. Bring four.
> ROSA (kept 0): Probably. Yes. He could have asked me, you know. That's the part I mind.
> ROSA: Black. In case you forgot.

Thank yous: "Joan says you're a saint." "Press two wants to know if you're single." "Milk in first. He nearly smiled." "Number nine says hello. It says it loudly."

End line: "The second shift stays on". Pays 800, karma 6.

## Extra work

1. Chapter 3: an `until` that reads the gates (`trains.cross` near -215, -1137), and a measurement of where head and tail of the freight of 17.9 stand and when. If the talk ends too early, Imran goes on talking until the bell rings.
2. Chapter 6: offers that cost money: an `until` with `places.spend`, or an option with a price in the kit. An option that needs karma: a `Cond` out of a lambda.
3. Nothing else. All of it can be done with the steps of the kit.
