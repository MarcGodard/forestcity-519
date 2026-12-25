---
type: Story Plan
title: High Water
description: Story plan about the city's past, solved by looking, eight chapters, with places, steps, failures, all spoken lines, and what in it is fact. Not built yet.
tags: [stories, plan, history, river, photographs]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-25T13:00:00-05:00"
sources:
  - id: flood
    resource: https://thamesriver.on.ca/water-management/flooding-on-the-thames-river/1937-flood/
    title: Upper Thames River Conservation Authority, the flood of April 1937
  - id: bridge
    resource: https://en.wikipedia.org/wiki/Blackfriars_Street_Bridge
    title: Blackfriars Street Bridge
  - id: hotel
    resource: https://images.ourontario.ca/london/3702035/data
    title: London Room, the sign of Hotel London comes down
  - id: tram
    resource: https://www.londontransit.ca/looking-through-the-decades/
    title: London Transit, looking through the decades
  - id: dam
    resource: https://thamesriver.on.ca/wp-content/uploads/25Years-ch2-problems-of-water.pdf
    title: Upper Thames River Conservation Authority, 25 years, the dam
  - id: hill
    resource: https://www.londonhistory.org/_files/ugd/9a2f52_84b294616a1547888f5091e3186dc730.pdf
    title: London and Middlesex Historical Society, Reservoir Hill
---

# HIGH WATER

Key `water`, file `src/tale_water.h`. Page: "Old photographs, a river, and a tin that was only to be kept until the water went down. The people are made up. The water was not."

Iris has her father's photographs. In April of 1937 Arthur Tennant, nineteen, delivered milk by day and
rowed people out of upstairs windows by night. One woman handed him a biscuit tin and said: keep it till the
water goes down. He never found her again. He hid the tin where no water comes, and told nobody
where, because nobody asked. The player finds it by standing where Arthur stood.

Step names are those of the kit (`llm-wiki/stories.md` on branch `stories`). A question with a right answer:
the wrong one gets a `say`, then the same `choose` once more with `.if_()`.

## What is certain, and may be said as fact

Known from what a search engine told of these pages on 2026-12-25; none was opened. Whoever builds this opens each once first.

| Fact | Source | Used in |
|---|---|---|
| The river crested on April 26, 1937 (a Monday by the calendar). Some 1,100 homes ruined along the river, London hit hardest. People died: nobody in the story jokes about the flood itself | flood | 3, 5 |
| Blackfriars Bridge is wrought iron, a bowstring, of 1875 | bridge | 1, 3 |
| Hotel London stood at Dundas and Wellington; its sign came down on May 22, 1972 | hotel | 2 |
| The last streetcar ran on November 27, 1940 | tram | 2 |
| Fanshawe Dam was built from 1950 to 1952, because of the floods | dam | 3, 6 |
| Reservoir Hill was also called Chestnut Hill and Hungerford Hill; the waterworks pumped up there from 1878 | hill | 7 |

Guesses, never said as fact: that the hotel stood on the southeast corner (a caption of the London Room puts it on the left, looking
west, just before the southwest corner); when the river wall on the west bank got its present form.

## People

| | Who | Look | Stands at |
|---|---|---|---|
| IRIS | kept the maps in a library for 35 years, 79 | small, white bun, raincoat, glasses | `kerb(-877, -560)`, Wilson Avenue, 9 to 20 |
| JO | mends old photographs, 44, says little | apron, short hair, glasses | `kerb(-188, -1236)`, Piccadilly Street, 10 to 18 |
| STAN | remembers everything, some of it right, 88 | ball cap, old team jacket | `at(-774, -14, 45)`, by home plate, 11 to 18 |
| PEGGY | 94, was five that April | blue coat, sits | `kerb(40, -460)`, Clarence Street by Victoria Park, 11 to 17 |
| LOU | knows a fellow, 80 | hat, moustache | `kerb(-94, 97)`, Covent Market Place, 9 to 17 |

## Places

| Place | Where | Looked at in a picture |
|---|---|---|
| West end of the bridge | Blackfriars Street, `at(-673, -609, 10)` looks along the arches | yes |
| Dundas and Wellington | north pavement, `at(419, -187, 130)` looks at the corner | the street, from the other side |
| River wall, north to south | path `at(-726, -480)`, `at(-720, -420)`, `at(-726, -360)`, `at(-726, -240)`, `at(-708, -180)` | both ends |
| Fanshawe Dam | pavement `at(5496.8, -6394.4, 270)` | yes |
| Foot of Reservoir Hill | Springbank Drive, `kerb(-4780, 2944)` | yes |
| Paths on the hill | `at(-4760, 3130)`, `at(-4640, 3110)`, `at(-4740, 3270)` | the first |

No cars of its own. Everything can be done on foot, by bus or with whatever he has.

## 1. STAND WHERE HE STOOD (`stand`)

**When** 9 to 19. **Gives** IRIS. **Hands** he compares a photograph with the world, on foot, 230 m away.

- Steps: `talk` IRIS; `take(kerb(-877, -553), LETTER, "the first photograph")`; `find(at(-673, -609), 130, NOTHING, "In the picture: two iron arches, one behind the other, close enough to touch").within(3).help("He stood on the side that got wet")`; `choose`; `talk` IRIS.
- **Skill** the arches lie one behind the other only from the pavement at the west end.
- **Choice** "What does the picture not have?" "The river wall" (right) / "The arches" / "The river".
- **Fails** cannot.
- **Stays** from now on the tasks give clues, no markers.

> IRIS: You have young eyes. Mine have read too many street names.
> IRIS: My father took this. I know what is in it. I want to know where his feet were.
> YOU: Why his feet?
> IRIS: He put something away once, dear, and he only ever told me with pictures.
> IRIS (phone, wrong): Look again. It is a picture of something missing.
> IRIS: No wall yet. What does it say on the back? My eyes.
> YOU: "From here you could see our roof. A.T."
> IRIS: Then he was thinking of home. Good. There are more of them.

End line: "Both feet found". Pays 100, karma 1.

## 2. THE SHADOW ON DUNDAS (`noon`)

**When** a day later, 9 to 14, dry. **Gives** IRIS by phone, at her place. **Hands** he waits for the sun to stand where it stood, then dates a picture.
A big hotel with its name on the roof. It is gone. The shadow of a lamp post falls straight at the photographer.

- Steps: `talk` IRIS; `go(at(419, -187), "The north side of Dundas, just east of Wellington", 4).onFoot()`; `wait(When().hours(12.3f, 14), "Wait until the shadows point at you")`; `choose`; `say` IRIS.
- **Choice** "When did he take it?" 1931 / 1955 / 1975. The question carries what he sees: "No streetcar wires over the street. The name still on the roof."
- **Fails** cannot. Note `quick` if right at once.

> IRIS: The hotel is easy, everybody's aunt was married there. The year is not.
> IRIS: The last streetcar ran in November 1940. They took the hotel's sign down in May of 1972.
> IRIS: So look at the wires, look at the roof, and don't guess.
> IRIS (phone, wrong): No, dear. Wires first, then the sign. Once more.
> IRIS (phone, right): Fifty-five. You would have liked the map room. What's on the back?
> YOU: "Asked at the desk again. Nobody of that name."
> IRIS (phone): Eighteen years after, and he was still asking. Asking for whom?

End line: "Right to the year". Pays 150, with `quick` 220.

## 3. THREE WHO REMEMBER (`three`)

**When** a day later, 11 to 16, dry. **Gives** IRIS by phone, at her place. **Hands** he hears three people out and decides whom to believe.
Three people, three names. Two of them also say something he can disprove: he has stood on that bridge, and Iris tells him about the dam.

- Steps: `talk` IRIS; `talk` STAN; `talk` LOU; `talk` PEGGY; `choose`; `say` IRIS.
- **Choice** "Mrs. Carter" / "Mrs. Foyle" / "Mrs. Doyle". Right: Doyle, note `name` 3, 120 dollars more. Wrong goes on, the lid of the tin corrects him in chapter 7.
- **Fails** cannot.

> IRIS: Somebody gave him something, the night of the water. Three people say they know who. They can't stand each other.
> IRIS: One thing to go by. The dam at Fanshawe came after, in 1952. It came because of it.

> STAN: Carter. Mrs. Carter. I stood on Blackfriars and watched, on those big stone arches.
> STAN: Well, not me. My brother. He'd tell it better. He'd tell it longer.

> LOU: Foyle, with an F. My father knew a fellow.
> LOU: Would have been a lot worse, too, but the dam held it back.

> PEGGY: I was five. It was a Monday. My shoes went down the stairs without me.
> PEGGY: He came to Mrs. Doyle's window, upstairs, in a boat with no paint.
> PEGGY: She gave him a tin before she gave him her hand.

> IRIS (phone, Doyle): Peggy. Yes. The others have told it so often that it's theirs now.
> IRIS (phone, Carter): On stone arches, was he? You've stood on that bridge, dear. Well, we'll see.
> IRIS (phone, Foyle): Held it back, fifteen years early. That's a good dam. Well, we'll see.

End line: "A boat with no paint". Pays 150, karma 2.

## 4. GLASS (`glass`)

**When** a day later, 10 to 16. **Gives** IRIS. **Hands** twelve glass negatives, 1.7 km through town, by whatever he likes.

- Steps: `talk` IRIS; `take(kerb(-877, -553), BOX, "the box of glass")`; `give(JO, "the glass", "Bring the glass to Jo on Piccadilly Street. All twelve").smooth("GLASS", "cracked")`; `talk` JO.
- **Skill** legs, bicycle, bus or car: his own choice. Walking breaks nothing and takes its time.
- **Fails** cannot. `cracked`: one plate is lost, and the clue in chapter 7 is shorter.
- Jo says who she is, in passing. The game does not remark on it, no hint, no colour.

> IRIS: Twelve glass plates. They came through a flood in a bread box. Now they have to cross Richmond Street.
> JO: Put it down. No. There. Softly.
> JO (whole): Twelve. People usually bring me eleven and a story.
> JO (cracked): Eleven, and a story. Go on. I like the stories.
> JO: Wilson Avenue? My gran had a room there, till the water. She was a Doyle. They didn't say much.
> JO: One of these he took at the dam. Give me a few days.

End line: "Mind the step". Pays 200, cracked 120.

## 5. THE WAY HE ROWED (`row`)

**When** a day later, 17 to 20, dry. **Gives** IRIS by phone, at `at(-726, -480)` on the river wall. **Hands** he walks beside her, at her pace, and holds his tongue. 320 m.

- Steps: `talk` IRIS; `follow(IRIS, {at(-720, -420)}, "Walk with Iris")`, `say`; the same to `at(-726, -360)`, `at(-726, -240)`, `at(-708, -180)`; `choose`; `talk` IRIS.
- **Surprise** nothing happens, and it is the best chapter. If he runs ahead she stops; she does not scold.
- **Choice** "One thing, and the boat is waiting. What do you take?" "The pictures" / "The cat" / "Dry socks" (note `one` 1, 2, 3). It comes back in chapter 8.
- **Fails** walks off: she goes home, "It will be here tomorrow. So will I, I expect."

> IRIS: Give me your arm. It's not for me, it's so you don't run.
> (1) IRIS: He rowed here. Not on the river. Here, where the gardens are.
> (2) IRIS: He said the quiet was the odd thing. No motors. Just people saying thank you, out of windows.
> (3) IRIS: They wrote down how many houses. They never wrote down the pianos.
> (4) IRIS: I grew up behind a wall and thought all rivers had one.
> IRIS (pictures): So would I. That's the trouble with this family.
> IRIS (cat): Good. The cat would not have taken you.
> IRIS (socks): Ha! The only sensible answer I ever got.

End line: "Slowly is also a way to get there". Pays 0, karma 4.

## 6. HOLD STILL (`still`)

**When** a day later, the hour round sunset, dry. **Gives** JO by phone, on the dam, `kerb(5497, -6380)`. **Hands** he stands still for forty seconds while the shutter is open.
One plate shows Arthur on the new dam, pointing. Jo wants the same light, the same place, and somebody in his shoes. The way out there, 10.7 km, is his own time, before the chapter.

- Steps: `talk` JO; `go(at(5496.8, -6394.4), "Stand on his mark", 1.2f).onFoot()`; `until` (within 0.3 m for 40 s, a bar STILL; turning the head is allowed); `talk` JO.
- **Skill** the goose. Every step starts the bar again; after three times Jo takes what she has, note `blurred`.
- **Fails** cannot.

> JO: He's pointing at something. Nobody dresses up to point at a duck.
> JO: The shutter's open forty seconds. Don't be interesting.
> (10 s) JO: There's a goose behind you. Don't look.
> (25 s) JO: It's quite close now.
> JO (still): Got it. You can breathe. The goose never moved either. Professional.
> JO (blurred): You look like weather. It'll do.
> JO: The back says "Not here. Where the water never comes. Chestnut Hill." Ask your map lady.

End line: "One goose, slightly blurred". Pays 200.

## 7. CHESTNUT HILL (`hill`)

**When** a day later, 9 to 17. **Gives** IRIS. **Hands** a name that is on no map any more, then a search in the woods.

- Steps: `talk` IRIS; `choose`; `go(kerb(-4780, 2944), "Go to the foot of the hill", 12)`; `find(at(-4757, 3124), 120, BOX, ...)`; `choose`; `take(at(-4757, 3124), BOX, "the tin")`; `say`.
- **Choice** 1 "Which one was Chestnut Hill?" "The hill at the university" / "The old gravel pit in Byron" / "Reservoir Hill".
- **Skill** the woods. Task when the glass was whole: "Up the path in the middle of the wood, where it bends. In the roots, under a flat stone". When `cracked`: "Up on the hill, where a path bends. The rest of the plate is missing". The other bends, `at(-4640, 3110)` and `at(-4740, 3270)`, are the wrong ones.
- **Choice** 2 "Open it" (note `open`) / "It isn't mine". The lid says MRS. M. DOYLE. KEEP DRY.
- **Fails** cannot. Nothing is dug up: no spades in a city park.

> IRIS: Chestnut Hill. I kept that map for thirty-five years and nobody ever asked for it.
> IRIS: The waterworks pumped up there, and then they called it after the waterworks. So which hill, dear?
> IRIS (phone, wrong): High and dry, but no waterworks. Again.
> (open: read on the screen) A wedding picture. Eleven dollars. A key, for a door that floated away.
> YOU (phone, open): I looked.
> IRIS (phone, open): Of course you looked. Is it dry?
> YOU (phone, not open): There's a name on it. Doyle.
> IRIS (phone, not open): And you left the lid on. You've more manners than I have.
> IRIS (phone, `name` not 3): Doyle! Peggy will be unbearable.

End line: "All these years, and dry". Pays 250, karma 2.

## 8. TILL THE WATER GOES DOWN (`doyle`)

**When** the day after, 11 to 17. **Gives** IRIS. **Hands** he has to know whom it belongs to, from one sentence in chapter 4.

- Steps: `talk` IRIS; `choose`; `give(PEGGY, ...)` with `talk` if he chose her, then `choose` again without her; `give(JO, "the tin", "Bring the tin to Jo")`; `put(IRIS, kerb(-182, -1238))`; `talk` JO; `talk` JO, IRIS.
- **Choice** "Who gets the tin?" "Peggy, who saw it" / "The library" / "Jo". The library: Iris answers at once and he chooses again. Jo first: note `straight`, 200 more.
- **Surprise** he can know it. Jo cannot.
- **Fails** cannot.
- **Stays** Iris and Jo sit at the river wall, `at(-726, -480)`, on dry evenings from 17 to 20: `r.ask("sit with them")`, a quiet minute, heals him, karma 1, once a day.

> IRIS: I know where every street in this town is, and I don't know where she went.
> IRIS (library): They'd number it and be very kind to it. Think, dear. Who said that name, and didn't notice?
> PEGGY: Me? I only lost shoes. Give it to somebody who lost her.
> YOU: This is Mrs. Doyle's. He was to keep it till the water went down.
> JO: That's my gran's hand.
> JO (open): You looked. It's all right. I'd have looked. Is that her? She had hair!
> JO (not open): You carried it here and never looked. Sit down. You'll look now.
> JO: She always said a boy had gone off with it. A nice boy, she said. With a boat.
> IRIS (one 1): You said you'd take the pictures. He took hers.
> IRIS (one 2): No cat in it, then? Well. You can't have everything.
> IRIS (one 3): And dry, after all that. You two would have got on.
> JO: Somebody should tell her he didn't. I go Sundays. I'll tell her Sunday.

End line: "The water went down". Pays 400, karma 8.

## Extra work

1. Chapter 6: standing still, an `until` of about ten lines, and an hour that follows the sun: a `Cond` with `Env::daylight(day)`, or `When` with fixed hours by season.
2. Chapter 2 on a grey day has no shadows: `.dry()` does not ask for sun. The line is true enough; a `Cond` on `gEnv.cloud` would be better.
3. Nice, not needed: the photographs as pictures, taken by the game itself (sepia, grain; 1 and 6 are possible, the hotel is not), shown as a card while `find` runs. Until then the task line carries the picture in words. No photograph from an archive goes into the repository.
4. Nice: a goose that really walks up in chapter 6.
