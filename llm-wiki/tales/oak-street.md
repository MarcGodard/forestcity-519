---
type: Story Plan
title: Oak Street
description: Story plan about neighbours in one street through four seasons, seven chapters, with places, steps, failures and all spoken lines. Not built yet.
tags: [stories, plan, neighbours, seasons]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-25T13:00:00-05:00"
sources:
  - id: homes
    resource: https://github.com/MarcGodard/forestcity-519/blob/main/src/homes.h
    title: Houses for sale, one of them on Oak Street
---

# OAK STREET

Key `oak`, file `src/tale_oak.h`. Page: "Sixty houses, one snow blower, and a dog called Kevin."

Oak Street runs one block, 470 m, from Pine Street down to Trafalgar Street, near Hamilton Road. Halina, 81,
takes the player for the man she phoned about the snow. He never quite gets round to correcting her. A
year later somebody makes the same mistake in front of the same house. Nothing here is about money. The people are made up, no
house number is ever said.

Step names are those of the kit (`llm-wiki/stories.md` on branch `stories`).

## People

| | Who | Look | Stands at |
|---|---|---|---|
| HALINA | 81, feeds people as an argument | headscarf, long coat, tiny | `kerb(3104, -59)`, before the house for sale, 8 to 20; after chapter 6 `kerb(3502, -816)` |
| TERRENCE | 70, owns the only snow blower, keeps lists | parka, ear flaps, straight back | `kerb(3092, -41)`, across from her, 7 to 21 |
| SAM | night nurse, 35, just up or nearly asleep | scrubs under a coat | `kerb(3111, 16)`, 6 to 9 and 15 to 19 |
| JOY | half of the young couple, 29, sings without noticing | bright jacket, curls | `kerb(3130, 26)`, 9 to 21 |
| MARCEL | the other half, 31, owns fish | toque, beard, cardigan | `kerb(3131, 30)`, 9 to 21 |
| BETH | looks at houses, 40 | practical coat, notebook | from chapter 5; after it `kerb(3104, -59)` |

KEVIN is a dog, brown and white, Joy and Marcel's. He is no person of the kit, see extra work.

## Places

| Place | Where | Looked at in a picture |
|---|---|---|
| Halina's house | the game's house for sale on Oak Street, front door 3108.7, -56.2, one storey, rooms to walk into | yes |
| Both ends of the street | `kerb(3072, -105)` north, `kerb(3196, 232)` south | yes, north also in winter |
| Field by Pine Street | `at(3500, -100)`, open grass | yes |
| St. Julien Park, path under trees | `at(4200, 940)`, 1.8 km by street | yes |
| Butcher, Egerton at Trafalgar | door 3067.3, 330.1; stand `kerb(3064, 322)` | no |
| Halina's flat | the tall grey block on Ashland Avenue, `kerb(3502, -816)`, truck `at(3504.5, -819.8, 69)`, 1.5 km by street | yes |
| Truck on Oak Street | `at(3109.3, -21.7, 252)` | no |

Cars: slot 0 a rented box truck (`VK_TRUCK`, white), chapter 6 only.

**Seasons.** A chapter that waits for a season can wait months. The page says so ("From MAR 16"), and SEASON in the pause menu
turns the calendar today. Better is extra work 1. Inside a chapter no season is waited for.

## 1. THE MAN WITH THE SHOVEL (`snow`), winter

**When** 5:30 to 6:30, `.white()`. **Gives** HALINA, no call: she waves at whoever passes. **Hands** he shovels three drives in the right order.

- Steps: `talk` HALINA; `until` (three spots, any order: on the drives beside the houses: Halina `at(3107, -49)`, Sam `at(3106, 8)`, Joy and Marcel `at(3135, 36)`; E held 8 s at each, a scrape, a bar; Sam's within 60 s, else note `sam`); `say` as each is done; `pass(5, "The plough goes by")`; `choose`; `pass(20, "Barley soup")`; `talk` HALINA.
- **Skill** the order. Hers is nearest, but Sam comes home first. She says so in passing.
- **Surprise** the plough fills the first one again.
- **Choice** "Do it again" (note `again`, one more spot, `until`) / "Go in, the soup is hot".
- **Fails** cannot.

> HALINA: There you are! I phoned at five. You're the man with the shovel.
> YOU: I'm not really...
> HALINA: Mine, the nurse, the young ones. The nurse is home any minute, he's been on his feet since yesterday.
> TERRENCE (as he passes): I do my own. What are you charging her?
> SAM (in time): Oh, thank you. Thank whoever. Good night.
> SAM (late): It's okay. The seat goes back. I've slept in worse. I've slept in Sarnia.
> TERRENCE (the plough): Every time. He waits round the corner, you know. He waits.
> HALINA (again): Twice! For nothing! Sit. You're too thin to argue.
> HALINA (soup): Good. Snow is patient. Soup isn't.
> HALINA: How much do I owe you?
> YOU: The soup's fine.

End line: "Paid in barley soup". Pays 0, karma 4, heals.

## 2. DARK (`dark`), winter

**When** a day later, 18 to 21, `.white()`. **Gives** HALINA by phone. **Hands** he goes from door to door in the dark, and one does not answer.
A branch is on the wires. The whole block is out.

- Steps: `talk` HALINA; `take(kerb(3102, -64), BAG, "three candles")`; `give(SAM, "a candle")`, `say`; `give(JOY, "a candle")`, `say`; `go(kerb(3092, -41), "Terrence does not answer")`; `find(at(3079, -40), 25, RADIO, "Something hums behind his house")`; `talk` TERRENCE; `choose`; `talk` by choice; `put` all at Halina's gate; `pass(150, "Six people, one gas stove")`; `talk` HALINA, TERRENCE.
- **Surprise** Terrence is not in trouble. He sits beside a generator, embarrassed, because it has one plug.
- **Choice** who gets it: "Marcel's fish" / "Sam's fridge, for the insulin" / "Terrence's own furnace" (note `plug` 1, 2, 3). Who listened to Sam knows the answer.
- **Fails** cannot. Nobody comes to harm in this story, not even a fish.

> HALINA (phone): It's dark. Is it dark by you? Come, I have candles and a gas stove.
> HALINA: One candle each. And tell them to bring what's thawing. We eat it before it turns.
> SAM: Lovely. My insulin was in the fridge. Now it's in a cooler on the step. It's a big fridge out there.
> JOY: Marcel's hugging the fish tank. Not holding. Hugging. He says it helps.
> TERRENCE: I heard you knock. I was going to answer. It's a small generator.
> TERRENCE: One plug. I've been sitting here working out who I'm going to be unfair to.
> MARCEL (fish): They're swimming. Terrence. They're swimming. I'll name one after you.
> SAM (fridge): It was fine on the step, I did say. No, it's very kind.
> TERRENCE (furnace): Then I'm warm and nobody likes me. No. Take it to the fish.
> HALINA: Pierogi, fish sticks, and what is that?
> TERRENCE: Venison. From 2016. I kept meaning to have people over.

End line: "The power came back at ten. Nobody noticed". Pays 0, karma 5.

## 3. KEVIN (`dog`), spring

**When** 8 to 16, spring, dry. **Gives** JOY by phone, at her place. **Hands** he asks around, follows a bark, and then must not run.

- Steps: `talk` JOY, MARCEL; `talk` TERRENCE; `take(kerb(3064, 322), BAG, "one sausage")`; `go(at(3500, -100), "The field by Pine Street", 30)`; `say`; `go(at(4180, 925), "The big park, by the path under the trees", 25)`; `until` (Kevin sits `at(4212, 952)` and barks; he lets the player come while he walks; running or a vehicle within 25 m sends him 40 m on; with him at arm's length E gives the sausage); `until` (he trots along at the player's side, back to `kerb(3130, 26)`; on foot, or he jumps into a car); `talk` JOY, MARCEL.
- **Skill** slowness. And his ears: the bark has a side and a distance.
- **Surprise** Terrence has been feeding him for a year and is afraid of being found out.
- **Fails** scared off four times: Kevin goes home by himself, note `himself`, and it still counts.

> JOY: Kevin's out. The gate was open. He's brown and white and he answers to nothing.
> YOU: Not to Kevin?
> MARCEL: We thought it would be funny to call it across a park. It's not. It's really not.
> TERRENCE: What dog. ...He likes the field, mornings. Then the big park, after the second sausage.
> TERRENCE: I don't feed him. If anybody asks. He has a very sad face.
> YOU (in the field): Kevin! ...No. It's really not.
> JOY (brought): KEVIN! You idiot. You beautiful idiot.
> MARCEL (brought): Is he heavier? We only buy him the light kind.
> JOY (himself): He's on Halina's step. He's been on Halina's step a while. His feet are disgusting.

End line: "Answers to sausage". Pays 80, karma 3.

## 4. OAK STREET, CLOSED (`party`), summer

**When** 14 to 18, summer, dry. **Gives** MARCEL by phone, at his place. **Hands** he seats four people on one bench so that nobody goes home early.
He knows everything he needs, if he listened. The bench stands on the lawn, its left end by the gate, its right end by the food.

- Steps: `talk` MARCEL, HALINA; `talk` TERRENCE, SAM; `take(kerb(3093, -37), RADIO, "Terrence's radio")`; `leave(kerb(3126, 60), RADIO, "the radio")`; `choose` three times ("Left end, by the gate" / "Next to them" / "Next again"; the last place is who is left, and whoever sits is not offered again); `pass(90, "Potato salad, then more potato salad")`; `talk` by result.
- **Skill** one order works, left to right as they sit: SAM, TERRENCE, JOY, HALINA. Sam has to leave early, so the gate. Halina has to be by the food. Joy sings, and Terrence hears only on the right.
- **Surprise** in the right order Terrence dances. Every wrong one has its own small disaster, first of the list that fits.
- **Fails** cannot. Note `table` 1 if right.

> MARCEL: We have a permit. We have a bench. We have four people who shouldn't sit just anywhere.
> HALINA: I sit by the food. I made the food. I want to see who takes seconds.
> TERRENCE: Take the radio. Slower. My left ear's no good, I like to hear what I'm missing.
> SAM: I'm on at seven. If I'm in the middle I'll have to climb over somebody. Again.
> (right) JOY: Is Terrence... is that dancing?
> (right) TERRENCE: It's my hip. It does that. Turn it up.
> (Sam not at the gate) SAM: Sorry. Sorry. Could you just... sorry. Is that the time?
> (Halina not by the food) HALINA: Somebody has put raisins in it. I can tell from here.
> (Joy not on his right) TERRENCE: She's been singing? The whole time? Why did nobody say?

End line: "The street opened again at eleven. Officially at nine". Pays 0, karma 4, right 6.

## 5. OPEN HOUSE (`house`), autumn

**When** 10 to 16, autumn. **Gives** HALINA by phone. **Hands** he shows her house, room by room, and is asked things.
The stairs to the cellar have got longer, she says. She has taken a flat with an elevator. The agent has a cold.

- Steps: `talk` HALINA; `put(BETH, kerb(3106, -53))`; `talk` BETH; `go` through the open front door to the living room, the kitchen, the back bedroom, `walk(BETH, ...)` to each; `choose` at each and once more outside; `talk` BETH; `talk` TERRENCE. Points inside from `Kit::Home::at()` of that house, not typed in.
- **Choice** four questions, true or smooth. "Is it quiet?" "The plough at six. Otherwise yes" / "Silent". "What's that on the wall?" "Soup" / "I see nothing". "Will I like the neighbours?" "They'll feed you" / "You won't notice them". "Why is she leaving?" "The stairs. Not the street" / "No idea". Each true one adds to note `true`.
- **Surprise** the true answers sell the house. The smooth ones send her to Terrence, and he sells it.
- **Fails** cannot.

> HALINA: A woman is coming at two. The agent has a cold. You have shoes. You show it.
> YOU: I don't know anything about houses.
> HALINA: You know this one. You've eaten in it.
> BETH: Fifty-one years in one house. What did they do right?
> BETH (three or four true): Plough at six, soup on the wall, and they'll feed me. You're the worst agent I ever met. I'll take it.
> BETH (else): You're very good at this. That's what worries me. I'm going to ask the man with the hat.
> TERRENCE (else): I told her about the plough. And the venison. She laughed. I don't know what I did.
> TERRENCE (true): So that's that, then. I never even fixed her gate.

End line: "Sold, soup included". Pays 200, karma 2.

## 6. NINE HUNDRED METRES (`move`), autumn

**When** two days later, 9 to 15, dry. **Gives** TERRENCE by phone, at his place. **Hands** he loads a truck in an order that matters, drives a parade of one, then a piano, 1.5 km.

- Steps: `talk` TERRENCE; `choose` twice; `pass(60, "Everybody lifts, nobody helps")`; `ride(HALINA, "Halina rides in front", 0)`; `put` SAM, JOY and MARCEL along the kerb between `kerb(3126, 60)` and `kerb(3180, 180)`; `drive(at(3196, 264, 72), "Once down the street first. Slowly", 0)`, `say`; `drive(at(3504.5, -819.8, 69), "Halina's life to Ashland Avenue", 0).smooth("PIANO", "tune")`; `out(HALINA)`; `talk` HALINA; `take(kerb(3498, -826), PLANT, "the plant")`.
- **Choice and skill** "What goes in first?" "The piano" / "The china" / "The bed". "What goes in last?" "The china" / "The piano" / "The beds". Piano first and china last: `smooth` as usual. Else the PIANO bar starts lower, note `loose`. The plant rides on her knees, she says.
- **Surprise** the lap down the street, and all of them at the kerb.
- **Fails** the truck wrecked: T, from the kerb on Oak Street. `tune`: the piano has a new note, and she likes it.
- **Stays** Halina lives at `kerb(3502, -816)`.

> TERRENCE: I made a list. The piano, then what holds the piano. Then a line I can't read.
> HALINA: I'm not crying, it's the wind. Drive down to the end first. I want them to see I have a driver.
> SAM (at the kerb): Come for supper! No. We'll come for supper!
> HALINA: Like a parade. A very short parade.
> HALINA (on the way): The first winter I knew nobody. I phoned a man for the snow. He never came. I shovelled it with a pan.
> HALINA: Tenth floor. I can see my own chimney.
> HALINA (tune): Listen! That one was dead for thirty years. Did you hit something? Hit it again.
> HALINA: The plant goes with you. It doesn't like elevators.

End line: "Nine hundred metres, as Halina flies". Pays 250, karma 4.

## 7. SNOW AGAIN (`again`), winter

**When** 5:30 to 6:30, `.white()`. **Gives** BETH, no call: she stands at the gate and waves. **Hands** for once he does nothing, and passes something on.

- Steps: `talk` BETH; `find(at(3092, -36), 40, NOTHING, "Every drive is done. Somebody is hiding a snow blower")`; `talk` TERRENCE; `choose`; `talk` BETH; `wait(When().hours(7.5f, 9), "Sit on the step until it is light")`; `say` HALINA.
- **Surprise** Terrence has done the whole street since four.
- **Choice** Beth holds a shovel: "I'm the man with the shovel" / "You'll want to keep that" (note `beth`).
- **Fails** cannot.
- **Stays** before the old house, winter mornings with snow: `r.ask("do the drives")` as in chapter 1, 120 dollars and soup, once a day; with `beth` she does Sam's and the player finds one less. Sundays 12 to 16 at Ashland Avenue `r.ask("go up for lunch")`: an hour passes, heals him, karma 1.

> BETH: Oh, thank goodness. I phoned at five. Are you the man with the shovel?
> YOU: ...Yes.
> BETH: Only, it's done. Somebody's done all of it. I don't understand this street.
> TERRENCE: I was testing the machine.
> YOU: On every drive?
> TERRENCE: It's a thorough test.
> BETH (keep it): Me? I don't know anybody here yet.
> YOU (keep it): That's how it starts.
> BETH (the man): Then you'd better come in. There's a card on the stove. It says barley.
> HALINA (phone): I'm looking at your chimney. Is she giving you soup? ...Barley. Good. I left her the card.

End line: "The plough waited round the corner". Pays 0, karma 6.

## Extra work

1. Seasons: on the page of the stories "E: let the weeks go by" for a chapter that waits for a season: a cut that sets `gEnv.day` to the first day that fits, as SEASON in the menu does. Whoever builds it checks what else counts days: bank, shifts, speedway.
2. Chapter 1: holding E at a spot with a bar, some fifteen lines; LEFTS ONLY uses the same for its broom. The plough is only told of, sending a real one by is not needed.
3. Chapter 2: a street without light, lamps and windows off within 300 m of 3130, 60. Large for what it gives. Until then the hour and the words do it: the lines only say that the houses are dark, so at least the windows of this block should go out.
4. Chapter 3: a dog without an owner. The drawing is there (`dog()` in `street_life.h`); sitting, walking by itself, barking from a place and coming along is about eighty lines. The largest piece here, and worth it.
5. Chapter 5: BETH walking through a house of the game, and the player may own that very house: then the chapter stays before the door and says nothing of selling. A sold sign for a sale that is not his: `Kit::homeSold` knows only his own.
6. Chapter 4: a bench on the lawn, or everybody stands.
7. A thing in chapter 6 whose bar starts lower: `smooth` with a beginning, or leave `loose` to one line.
