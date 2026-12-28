---
type: Guide
title: How to write a story for Forest City
description: The table a story is made of, every step and condition, what the kit does by itself, and how to test it.
tags: [gridlock, stories, missions, authoring]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-25T12:00:00-05:00"
sources:
  - id: kit
    resource: https://github.com/MarcGodard/forestcity-519/blob/main/src/stories.h
    title: src/stories.h (types, steps, engine)
  - id: example
    resource: https://github.com/MarcGodard/forestcity-519/blob/main/src/tale_kettle.h
    title: src/tale_kettle.h (the shortest story there can be)
---

# How to write a story

A story is a file of its own, `src/tale_<key>.h`, and one line in
`src/tales.inc`. Nothing else is touched. Copy `src/tale_kettle.h`: two
chapters, a choice and what comes of it, in fifty lines. The types and all
steps stand at the top of `src/stories.h`; when this page and that file
disagree, the file is right.

Stories exist only in London and only in the game played alone. The kit sees to
that, and says so on the page of the stories.

## What the kit does by itself

- People stand at their places at their hours, turn to the player, and say a
  greeting that can depend on what he did.
- A marker on the map for every story that can begin or go on (switch "Story"
  in the legend), a ring at the feet of who gives it, "E: talk to".
- One chapter runs at a time. It is the job `Missions::STORY`.
- STORIES in the pause menu and on the phone (T): what is open, the next step,
  when it goes on, what is finished. ENTER sets the pin, or leaves the chapter.
- Leaving: T on the phone, the page, death, arrest, another game, going online.
  A chapter that is not finished is forgotten whole: choices too. It can begin
  again at once.
- After a failure "T: try again" goes back to the beginning of the step that
  failed, with people, passenger and the cars of the story where they were. A
  car of his own, a tow truck for example, stays where he left it.
- What he paid in a chapter is paid, also when he leaves it and begins again: the
  same option costs nothing and brings no karma a second time.
- A step with a car of the story fails when that car is wrecked or gone.
- Saving by name. You may add stories, chapters and notes later. Never change
  the `key` of a story or a chapter that players have.

## The table

```
Story{key, title, about, people, cars, chapters, stays, prices, draw}
Person{name, look, place, hours, greetings, pose}
Car{slot 0..3, kind VK_..., place, colour, health, condition, writing on a truck}
Chapter{key, title, who gives it, call or nullptr, When, steps, rewards, end line, place}
Reward{pay, karma, why, car kind or -1, colour, gear, condition}
```

- At most 7 people. Their number is their place in the list: name them with an
  `enum`. `YOU` is the player. A person with `nullptr` for a look is a voice on
  the phone.
- `folk(seed, woman, age 0..1, top, colour of top, colour of trousers)` gives
  somebody to start from. Change what you like: see `Look` in
  `src/characters.h`. In winter he gets a coat by himself.
- Cars stand at their place outside the chapters too, locked, while their
  condition fits. The first line of a slot that fits counts, so a car can be
  rusty first and blue later.
- `stays` is a function called every tick near the first person once all is
  over: a service, a chat, a place to sit. `r.ask("...")` shows "E: ..." and is
  true when he does it. See the end of `src/tale_garage.h`.
- The last line of the file puts it into the game: `static Add add(S);`. With
  `static Add add(S, OFF);` nobody meets it, on no page either; a save keeps
  what it knows of it. The script words find it all the same.
- `draw` (last field): what the story draws itself, within 150 m of any of its
  people or in a chapter.
- `prices`: `{kerb(x, z), percent, condition}`, the shop whose door is within
  5 m of there asks that much less from then on.

## Places

`at(x, z, yaw)` is exactly there. `kerb(x, z)` is the pavement nearest to it,
looking at the road, and is always free ground: prefer it. Metres, x to the
east, z to the south. Yaw in degrees: 0 east, 90 south, 180 west, 270 north.

To find places: `taleshops=a` lists every door that sells `a` (letters: see
`SELLS` in `tools/city_shops.py`), `talelot=x,z,r` finds the nearest open lot
with r metres of tarmac round it, good for cars, `corner=RICHMOND,OXFORD` in a script tells where two streets
meet, `hours=m` which shops are near, the lists in `src/work.h`,
`src/bank.h` and `Gigs::named()` have doors with coordinates.

Keep 4 m away from doors of shops, bus stops and other people of stories, or two
things want E.

## Steps

| Step | What he does |
|---|---|
| `talk({{WHO, "..."}, {YOU, "..."}})` | goes there, the camera cuts between them. With a passenger it is said on the way. Use `.onBench()` for two people already placed side by side facing the same way, the player on the right and the other person in PK_SIT |
| `say({...})` | words while the game goes on, from the seat beside him or the phone |
| `go(place, "task", radius)` | gets there, by whatever |
| `drive(place, "task", car)` | gets there in a car and stops. Without a slot: any car |
| `take(place, THING, "the box", "task")` | walks up, E. THING lies there |
| `give(WHO, "the box", "task")` | walks up to a person, E |
| `leave(place, THING, "the box", "task")` | puts it down |
| `find(place, area, THING, "task")` | searches a circle, has to see it. From outside, the marker stands where the circle begins. NOTHING: it is something of the city |
| `findCar(slot, middle, area, "task")` | the same for a car of the story |
| `follow(WHO, {places}, "task")` | walks behind somebody, who waits for him |
| `followCar(slot, WHO, {places}, "task", near, far, speed)` | behind a car. near above 0: closer than that and he is noticed |
| `tow(slot, WHO, place, "task")` | that car on a strap behind any other, WHO steers it. Jerks open the strap |
| `ride(WHO, "task", slot)`, `out(WHO)` | somebody gets in beside him, and out |
| `wait(When(), "task")` | E lets the time pass until then, at the most two days |
| `choose("question", {{"text", "note", value}})` | E takes it, T, W and S go on. An option may have a condition, a cost and karma behind the value: `{"Pay for both", "both", 1, {}, 40, 2}` |
| `hold(place, seconds, "shovel the walk", "task")` | "Hold E", a bar that fills. `.sound(SX_SCRAPE)` |
| `still(place, seconds, "NAME OF THE BAR", "task")` | stands there without moving |
| `spend(dollars)` | out of his pocket |
| `put(WHO, place)`, `walk(WHO, place, gone)` | where somebody stands from now on. He is there when the player comes round the corner, also when it is far away now |
| `seat(slot, place)` | in the dark: a car at another place |
| `pass(minutes, "words")` | a cut, and it is later |
| `until(function, "task")` | anything else: a function of `Run &` and the seconds since the last tick, true when done |

Things: `BOX TOOLBOX WHEEL BAG LETTER CAN RADIO ENGINE PLANT`.

Hung on a step:

- `.by(seconds)` too late fails the chapter. `.by(90, "late")` writes the note
  `late` instead and goes on: better, because it can matter later.
- `.also(function)`: of `Run &` and the seconds since the last tick, called every
  tick while the step lasts: words at a place on the road, a clock.
- `.from(.6f)`: a bar of `.smooth` that does not begin full.
- `.whole(.2f)` or `.whole(.2f, "dented")`: how much of its health the car may
  lose on this step.
- `.smooth("EGGS", "broken")`: a bar that goes down with knocks and hard brakes.
- `.later(60, {{WHO, "..."}})`: words that come so many seconds into the step,
  which goes on.
- `.if_(condition)` leaves the step out, `.in(slot)` only with that car,
  `.onFoot()`, `.within(radius)`, `.help("hint")` for a search.

A note is written as 1 when it happens and is 0 before.

## Conditions and time

`liked(karma)`, `money(dollars)`, `is("note", value)`, `least("note", value)`, `after("chapter key")`, `over()`,
joined with `&&`, `||`, `!`. They fit on steps, single lines, options, cars,
greetings, rewards, prices and `When().if_()`.

`When()` with `.days(1)` since the chapter before, `.hours(9, 18)`,
`.sunset(-1, .5f)` and `.sunrise(...)` in hours after it,
`.week(bits)` (1 is Sunday, 62 Monday to Friday), `.season(Env::WINTER)`,
`.rain() .snow() .white() .dry()`, `.karma(20)`, `.say("own words")`. The page
works out when that will be, the rain included. A season can be months away:
the page then offers to let the
time go by (ENTER twice: a cut, he wakes up at home an hour and a half before it
can begin), also for the first chapter, as for everything more
than two hours away.

## Rules of the house

- A person in London, Ontario, does this with things that are in the game. Each
  chapter has a choice, a skill or a surprise.
- At least one choice changes a later chapter, and at the end something stays.
- Two or three `talk` a chapter at the most, five lines each. Short, dry, warm.
- People are made up. Streets are real. No brands, no facts about real places
  that nobody has checked.
- No em or en dashes.

## Testing

Script words for `GRIDLOCK_SHOTS` (all of them stand in `linux/play.inc`):

- `tales=-1` checks every story without playing it: places in water, in walls or
  without a way to them, shop doors too near, notes that nobody writes, texts
  that are too long. Run it first.
- `tale=key,n` puts the player before the person of chapter n, with the chapters
  before it done. `talenote=key,note,value` sets what he did.
- `talelog` tells every second what the chapter is doing (give a span).
- `taleplay=k` goes through chapters by itself: presses E, jumps from goal to
  goal, takes option k of every question (give a span). For the logic only: it
  drives nothing.
- `gigrun=14,1,1` beside `taleplay` (same span): he really drives, with keys,
  wherever the step wants him in a car, tows included. It heals the car.
- `talewait=key` lets the days until the next chapter go by and stands him before
  who gives it. `taledent=.3` dents his car. `talebook` tells which are on.
- `talego` takes him to the goal of the step at once, on foot or in his car, so
  that a chapter can be gone through quickly with E.

Play it with keys at least once from the first prompt to the end, leave it in
the middle, and load it again.
