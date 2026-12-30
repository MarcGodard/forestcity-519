---
type: Reference
title: Small Tasks at Local Businesses
description: One small task for each local business, what is played, how it fails and pays, and the switch for a business that wants out.
tags: [london, shops, tasks, gameplay]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-25T12:30:00-05:00"
sources:
  - id: kit
    resource: https://github.com/MarcGodard/forestcity-519/blob/main/src/stories.h
    title: src/stories.h (the kit the tasks are written in)
---

# Small tasks at local businesses

They stand in `src/tale_locals.h`, a line of a table each, in the
[story kit](stories.md); the small games on a panel are in `src/plays.h`. The first
word of each entry is its switch. Tasks start `ON`. Set one to `OFF` when
a business wants out. Its people, marker and story listing disappear.
Its shop front stays on the map.

Everybody who speaks is made up. No task says anything about a business that is
not public, and none says anything bad. A grandfather may ask for one cigar
he has paid for. Only adults take part. No cigarettes, cigar brands or cigar
logos, praise of tobacco, health or strength benefit, or money from the shop.
No task sells or praises drink. An independent shop can have its own emblem.
Chains have invented names and signs.

Most tasks pay a little. Each can be left at any moment and done again on
another day. Failing never costs money and he may try again at once.

## With a place

| Business | Hour | What he does | Kind of play | How it fails | He gets |
|---|---|---|---|---|---|
| Reverie, Piccadilly Street | Thu to Sat, 17 to 20 | The kitchen calls the courses of one table once. He says them back in order, three tables, each longer | memory | two wrong plates | $90, karma 2 |
| London Coin Centre, Talbot Street | Mon to Fri, 9:30 to 16:30 | A jar of old change. Two coins at a time are dropped on the counter, he says which one is silver: it rings longer and higher | listening | three wrong of eight | $80, and he keeps one old dime |
| Abruzzi, King Street | Mon to Sat, 17 to 21 | Friday rush, somebody called in sick: three pans, each done at its own moment | busy kitchen: timing | three plates go back | $110 |
| Taverna 13thirtyone, Hyde Park Road | 12 to 20 | The book at the door: six groups, six tables. Who sits where, before the door is full | puzzle | nobody left who fits | $90 |
| Coakleys, York Street | Tue to Sat, 9 to 17 | Sews a sole on: one stitch on every beat of the machine, which gets faster | rhythm | five stitches beside the welt | $85 |
| The Singing Chef, Fanshawe Park Road West | Tue to Sun, 8 to 13 | Breakfast: eggs the way each table wants them, over easy, over hard, sunny side up. Turn them, or do not | busy kitchen: orders | three tables get the wrong eggs | $95 |
| Balboni's Donut Shop, Hamilton Road | 8 to 11:30 | Two dozen, still warm, to Dundas and Wellington. Glaze sticks to the lid if he brakes hard | delivery, driving with care | the box is on the floor | $120 |
| Jill's Table, King Street | Mon to Sat, 10 to 16:30 | Four customers say what they want to cook. He takes the right pot from the wall | choosing | two wrong pots | $75 |
| Endo Jewellers, Richmond Street | Tue to Sat, 10 to 17 | Holds a stone over its setting while the hand shakes, until the four claws are down | steady hand | the stone falls three times | $130 |
| Baracoa, Wharncliffe Road South | Mon to Sat, 10 to 17 | Pick up Frank's parcel, mind the humidity gauge and get back to the ballpark for his story | keeping a balance, carrying | the gauge runs away twice, a soaking or hard knocks | karma 1 |
| Willie's Clippers, Richmond Street | Mon to Sat, 10 to 17 | Sits as the model for somebody who learns to cut. He must not move, whatever is said or flies past | sitting still | he moves three times | a free haircut, $40 |
| German Canadian Club, Cove Road | May to October, 8 to 19, dry | Drags the mat over a clay court before the first players come, line beside line, nothing left out | covering ground on foot | ten minutes are over | $100 |
| Lazer Quest, 149 Carling Street, south sidewalk | Wed to Sat, 18 to 22 | He chooses: the follow spot at a sound check, or a round of laser tag for the blue team, all of them grown up | tracking, or cover and fire | too long in the dark, or hit three times | $110 |
| Cover Girls Auto Detailing, Springbank Drive | Mon to Sat, 9 to 16 | Moves a customer's freshly polished car from the wash to its place, between two others | parking to the hand | one scratch | $100 |
| Fix Right Auto, Aldersbrook Road | Mon to Sat, 8 to 17 | Tries new brakes on Medway Park Drive: up to 40, then stop with the nose at a cone, three cones | braking to a point | past two cones | $110 |
| Noulty Financial, North Routledge Park | Mon to Fri, 9 to 16 | A shoebox of receipts and four sums on paper. One line in each is wrong | finding the mistake | two sums wrong | $90 |
| University Tennis Centre, Lambton Drive | 8 to 19, spring to autumn, dry | Both domes are full, so he plays in Gibbons Park: takes a tie-break off somebody of the ladder there, with the tennis of `src/sport_tennis.h` | tennis | he loses: he may ask for another | $80 |
| A&B Event and Tent Rental, Hyde Park Road | Mon to Fri, 9 to 16 | Four ropes hold a tent. One tightened loosens the next: all four between the marks, then a gust | balance of four | the tent lies down | $120 |

## Without a place

They call, or somebody of theirs stands at a house, a field or a market that is
not theirs. No address of theirs is in the game.

| Business | Hour | Where, what he does | Kind of play | How it fails | He gets |
|---|---|---|---|---|---|
| 3 Daughter Farms | Saturday, 8 to 13 | A stall at a farmers' market: cuts to a weight without looking at the scale | one cut, by eye | three far off | $85 |
| Arnolds Family Farm | Saturday, 9 to 13 | Runs a stall at a farmers' market for a quarter of an hour: gives change, quickly | sums in the head | till out three times | $80 |
| Jack Pine Meadows | 10 to 17 | Lamb and eggs from far away, and their truck wants a tow. Three doors in the city while the ice lasts, the eggs last | delivery against the clock | never: late is soft lamb, knocks are omelette | $160, karma 2 |
| Sikorski Meats | June to September, 11 to 18 | A grill in the park with twelve sausages, hot in the middle and cool at the edge. Moves them about | busy kitchen: heat | four are black | $90 |
| Forest City Microgreens | 7 to 12 | Fills six trays to the line. The water comes on slowly and stops late | letting go in time | three flooded | $75 |
| Dave Heating & Cooling | 8 to 18, when snow lies | A furnace that keeps going out. The reason is outside at the house: a pipe under snow | looking | does not find it | $120, karma 3 |
| Skinner & Skinner Architects | 9 to 17 | No tape at hand: walks away from the corner of an old wall and says stop at 10, 25 and 40 metres | judging a distance | more than a fifth off twice | $100 |
| ddd.ca | Mon to Fri, 9 to 17 | Two prints of the same plan. Five things are not the same | spot the difference | five wrong guesses | $90 |
| FreshMeat / Pageman Productions | 19 to 23 | Drives the picture car in one take: ten metres behind the camera truck, on a closed road, and stops on the tape | holding speed and place | out of the picture for too long | $180 |

Brydges Design has no task: nothing public was found on what it does. A second
Balboni's stands in the plaza at Fanshawe Park Road and Wonderland Road, which
unit is a guess.

Two deliveries, Balboni's and Jack Pine Meadows, and no two alike: one is about
the road, one about the clock.

## Lines

| Who | Says |
|---|---|
| Reverie, a cook | "I say it once. Table four: beet, trout, duck, plum. Go." |
| Coin Centre, at the counter | "Don't look at them. Anybody can look. Listen." |
| Abruzzi, in the kitchen | "You have cooked before? No? Perfect. Then you have no bad habits." |
| Taverna, at the door | "Eight people without a booking. They are smiling. Be careful." |
| Coakleys, at the machine | "She has one speed. Hers." |
| The Singing Chef, at the stove | "Over easy means over, and easy. Most people forget the second half." |
| Balboni's, with the box | "Brake like your grandmother is holding the coffee." |
| Jill's Table, behind the counter | "He wants to make paella in a soup pot. Help me save him from that." |
| Endo, at the bench | "Breathe out, then move. Never the other way round." |
| Baracoa, at the cabinet | "Frank's? Depends what inning it is." |
| Willie's Clippers, the learner | "I have done this eleven times. Ten of them were a melon." |
| German Canadian Club, at the net | "Line beside line. The court remembers where you were lazy." |
| Lazer Quest, at the door | "She says she'll stand still. She has never stood still." |
| Cover Girls, with the key | "Three hours of polish. You have twenty metres to ruin it." |
| Noulty Financial, with the shoebox | "One of these numbers is a phone number. I would like to know which." |
| University Tennis Centre, at the door | "Take one tie-break off anybody there and I'll believe you can hold a racket." |
| A&B, holding a rope | "A tent wants to be a kite. We talk it out of it." |
| Fix Right Auto, with the cones | "New brakes. The cones are old. I would like to keep both." |
| 3 Daughter Farms, at the stall | "Eyes on the meat, not on the scale. The scale is only there for them." |
| Jack Pine Meadows, by the road | "The lamb does not care whose fault it is." |
| Arnolds Family Farm, at the stall | "They pay with a fifty. They always pay with a fifty." |
| Sikorski Meats, at the grill | "The middle is for people in a hurry. We are not in a hurry." |
| Forest City Microgreens, with the hose | "It stops when it wants to. You have to want it sooner." |
| Dave Heating & Cooling, on the phone | "Furnace is fine. A furnace that is fine and goes out can't breathe. Go look outside." |
| Skinner & Skinner, at the wall | "The tape is in the other car. It is always in the other car." |
| ddd.ca, over two prints | "One is what we drew. One is what somebody changed on Friday." |
| FreshMeat, on the card of the task | "It is a slow car chase. Budget reasons." |

## The observatory

The Hume Cronyn Memorial Observatory belongs to the university and is no
business: its task has no switch. On a clear night he goes up, opens the slit,
turns the dome and finds the moon, a planet and a star cluster where they really
stand: `heavens()` says where, `src/observatory.h` does the rest. What is not up
is replaced by a cluster or a double star that is. The four big moons of Jupiter
follow the short formulas of Meeus, chapter 44; the faint members of a cluster
are scattered by hand. Cloud, rain and fog close the dome. Building after the photograph on
Wikimedia Commons (CC BY-SA 4.0): grey stone, dome of dark grey metal, not
white, a ring to turn it, a refractor of 254 mm on a tall pier.

## Testing

`GRIDLOCK_LOCALS=1` beside `GRIDLOCK_SHOTS` turns all of them on, in scripted
runs only. `tales=-1` checks their places, `talefind=NAME` tells where a door is,
`taleplay` plays the panels as well: every small game has a `can()` that knows
how to win it. Keys of the tasks: `reverie coins abruzzi taverna coakleys singing
balbonis jills endo baracoa willies german laser covergirls noulty utc abtents
fixright daughters arnolds jackpine sikorski greens daveheat skinner ddd
freshmeat`, and `cronyn`.

Words for the outdoor ones: `talemat=v` draws the mat over the court (give a
span), `talecar=x,z,yaw` puts the car he sits in there, `taleplay=1,0,14` follows
the camera truck at 14 m. `load=1` opens the page of a new game: whatever stands
after it in the same list does not begin.

### State, 25 December 2026, evening

On the build with `final` of that evening:

- All 27 tasks and `cronyn` played to the end by script and paid. In a car the
  script drove by the keys for covergirls (into the gap) and fixright (the
  cones); in freshmeat, jackpine and balbonis it was put from place to place, so
  nobody has driven those yet.
- By hand: the panel of jills on keys and pad, lost and offered again; F in the
  middle of coins and cronyn, and coins begun again; death, arrest and another
  game loaded with the panel of coins open; noulty on the next day.
- The other panels only played themselves.
- Compiles for Windows.

Open:

- The ground of a task may shift with a new pack. After the full bake: `tales=-1`,
  and look at Fix Right, Cover Girls, the German club and the pipes of daveheat.
- macOS is not tried.

Waits for others:

- A full bake: six shops, the front of Endo, the observatory and three things on
  it are in `tools/cities/london-on.json`. A trial bake of them went through with
  every front on a wall, and pictures of all of them were looked at.
- **The second Balboni's stands in a guessed unit** of the plaza at Fanshawe Park
  Road and Wonderland Road, on the Fanshawe side. Which door it is has to be
  looked up.
