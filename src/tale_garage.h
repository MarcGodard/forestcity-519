// ONE MORE SUMMER: an older man with a small garage in Old East gets the car of his youth back on the road. The people are made up, and so is the garage; the streets are not.
namespace tale {
namespace garage {
enum { WALT, KEN, EDNA, NORA, BUYER };
enum { HERS = 1, SOLD, YOURS };  // the note "end": what became of the car
static Look walt() {
  Look l = folk(212, false, .95f, 2, 0x2f4a6a, 0x3a4048);
  l.hatT = 2, l.hat = rgb(0x24364a), l.beard = 2, l.hair = rgb(0xc4c0b8), l.glasses = 1, l.belly = .45f, l.scale = .97f;
  return l;
}
static Look ken() {
  Look l = folk(77, false, .5f, 1, 0x5c5546, 0x3b4d6e);
  return l.hatT = 1, l.hat = rgb(0x8a2c1c), l.beard = 3, l.belly = .5f, l;
}
static Look edna() {
  Look l = folk(130, true, .85f, 5, 0x4c2a4e, 0x2a2b30);
  return l.hairT = 5, l.glasses = 3, l;
}
static Look nora() {
  Look l = folk(19, true, .1f, 1, 0xc07a1c, 0x2a3650);
  return l.hairT = 4, l.hair = rgb(0x4a2f1a), l.glasses = 0, l;
}
static Look buyer() {
  Look l = folk(305, false, .7f, 3, 0x2a2b30, 0x23262e);
  return l.hairT = 8, l.glasses = 1, l;
}
static const Spot WORKSHOP = at(2362, -1656, -22), BENCH = at(2361.5f, -1650, 250);
static const unsigned RUST = 0x6a5a4c, DUST = 0x4d473f, PRIMER = 0x7c8084, BLUE = 0x2456a8;
// What is left of it: his shop does your cars for half of what others ask.
static void bench(Run &r) {
  Vehicle *v = r.his();
  if (!v || v->s().cls != VC_CAR || !near2(onLand(BENCH.at()), hero.p, 11, 4) || len(v->v) > 1) return;
  if (!Garages::hurt(*v) || v->wrecked) return;
  const long d = std::max(10L, Garages::price(*v) / 2);
  if (gEnv.hour < 8 || gEnv.hour >= 18) return gDash.own("Gibbons Auto opens at 8. For you the coffee is on at 7:30.");
  if (r.ask("have it fixed, $" + commas(d) + ", the price for friends") && places.spend(d)) places.dip([v] { Places::mend(*v), gEnv.pass(45), gDash.say("AS GOOD AS IT GETS", "Three quarters of an hour and two coffees later", Stories::COL, 3); });
}
static const Story S = {
    "garage",
    "ONE MORE SUMMER",
    "Walt has fixed other people's cars for fifty years. There is one of his own he would like to drive again.",
    {
        {"WALT", walt, BENCH, When().hours(8, 22),  // his own car keeps him there late; repairs end at six, see bench()
         {{"Shop's open. The coffee is older than you are."},
          {"There he is. Mind the drip pan.", after("find")},
          {"She drives it to school every day. Parks it crooked. It's perfect.", over() && is("end", HERS)},
          {"Paid the roof, paid the hydro. The spot where she stood still has the oil stain. I leave it.", over() && is("end", SOLD)},
          {"How is she running? No, don't tell me. I can hear it from here.", over() && is("end", YOURS)}}},
        {"KEN", ken, at(3546, -899, 0), When().hours(9, 19).if_(!after("tow"))},
        {"EDNA", edna, kerb(4560, -1480), When().hours(9, 17).if_(!after("parts"))},
        {"NORA", nora, at(2358.5f, -1651.5f, 250), When().hours(10, 18).if_(after("rain") && (!over() || is("end", HERS))), {{"Grandpa says you can drive. From him that is a medal."}, {"He pretends he is only here for the coffee. He checks my brake lines.", over()}}},
        {"MR. HALE", buyer, kerb(-250, -1700), When().hours(9, 18).if_({[](const Memory &) { return false; }})},
    },
    {
        {0, VK_MUSCLE, at(3552.6f, -894.1f, 60), DUST, .55f, !after("tow"), 0, true, true},
        {0, VK_MUSCLE, WORKSHOP, RUST, .55f, after("tow") && !after("parts"), 0, true},
        {0, VK_MUSCLE, WORKSHOP, PRIMER, .95f, after("parts") && !after("rain")},
        {0, VK_MUSCLE, WORKSHOP, BLUE, 1, after("rain") && !over()},
        {0, VK_MUSCLE, WORKSHOP, BLUE, 1, over() && is("end", HERS)},
    },
    {
        {"find", "THE ONE HE SOLD", WALT, nullptr, When().hours(8, 18),
         {
             talk({{WALT, "You are standing on my drip pan. That's all right. It has had worse."},
                   {WALT, "Nineteen seventy-one I bought a Bandit, new. Blue. In ninety-four the roof went, so the car went."},
                   {YOU, "And now?"},
                   {WALT, "A fellow saw one like it. On the lot behind the towers south of Dundas, under twenty years of dust."},
                   {WALT, "She has a dent over the left rear wheel. That was a goose. Look for me, eh? My eyes are not what they were."}}),
             findCar(0, at(3552, -900), 55, "Look for an old Bandit among the parked cars").help("It is no longer blue. Two doors, a long hood, the colour of rust"),
             say({{YOU, "Walt? It is here. It has the dent."}, {WALT, "The goose. Well, I'll be. Find out who has it."}}),
             talk({{KEN, "That thing? It came with the lot. It has not moved since my kids were in diapers."},
                   {YOU, "The man who bought it new would like it back."},
                   {KEN, "Would he. Two hundred and it's gone. Or he does the brakes on my truck, and we call it even."}}),
             choose("What do you tell Ken?", {{"Here is your money", "deal", 1, {}, 200}, {"Walt will do your brakes", "deal", 2}}),
             talk({{KEN, "Pleasure. The key is in it. Not that it matters.", is("deal", 1)}, {KEN, "Deal. Tell him the truck squeals like a pig in a bathtub.", is("deal", 2)}}),
             say({{WALT, "Leave her where she is, she won't run. I'll call you, and we fetch her on a strap."}}),
         },
         {{120, 3, "Found an old friend's car"}},
         "One Bandit, slightly used"},

        {"tow", "TWENTY FEET OF STRAP", WALT, "It's Walt. I have a tow strap, and no truck to put it on. You have wheels? Come by.", When().hours(8, 21),
         {
             talk({{WALT, "You paid him? Out of your own pocket? I'll remember that.", is("deal", 1)},
                   {WALT, "You promised him WHAT? With my back? No, no. Brakes are fair.", is("deal", 2)},
                   {WALT, "The motor is seized, so she comes home on a strap. You pull, I steer. I have done it before. Once."},
                   {WALT, "Start slow. Brake slow. If the strap jerks, it lets go, and then I am sitting in traffic in 1971."}}),
             ride(WALT, "Bring a car round for Walt, one with some pull"),
             say({{WALT, "Easy on Dundas, there are more holes than road."}}),
             drive(at(3546, -888), "Drive Walt to the lot behind the towers").within(16),
             out(WALT),
             tow(0, WALT, WORKSHOP, "Tow the Bandit to Walt's shop, gently").within(13),
             talk({{WALT, "Not one jerk. My own father could not do that, and he towed for a living.", !least("snaps", 1)},
                   {WALT, "You lost me once. I waved at a bus. It waved back.", is("snaps", 1)},
                   {WALT, "I have met everybody on that road by now. Nice people.", least("snaps", 2)},
                   {WALT, "Would you look at that. She remembers the door."}}),
         },
         {{150, 3, "Brought Walt's car home", -1, 0, 0, least("snaps", 1)}, {260, 4, "Brought Walt's car home", -1, 0, 0, !least("snaps", 1)}},
         "She is home"},

        {"parts", "NOBODY MAKES THESE", WALT, "Walt here. Motor turns! It needs three things nobody makes any more. I know a lady.", When().days(1).hours(9, 15),
         {
             talk({{WALT, "A carburetor, a hubcap and a headlight glass. Edna has the first and the last. Her husband kept everything."},
                   {WALT, "She leaves for bingo soon, so don't stop for gum. And the glass is the only one in the county. Drive like it's an egg."}}),
             go(kerb(4560, -1480), "See Edna before she leaves for bingo", 6).by(330, "late"),
             talk({{EDNA, "You must be Walt's. I was putting my coat on.", !is("late")},
                   {EDNA, "I have been standing here in my coat for ten minutes, young man. They have called the first numbers.", is("late")},
                   {EDNA, "The carburetor is in the box. The glass is wrapped in Harold's good sweater. Bring back the sweater."}}),
             take(kerb(4566, -1478), BOX, "the box with the glass", "Take the box beside Edna"),
             go(at(2368, -1662), "Bring the box to Walt's street. Drive like it's an egg", 25).smooth("THE GLASS", "cracked"),
             say({{WALT, "Me again. I had the fourth hubcap in my hand, and it rolled off. Down behind the shop, on the other lot. Have a look, would you?"}}),
             find(at(2339, -1691.1f), 38, WHEEL, "Find what rolled away, on the lot behind the shop").help("It stopped where the pavement does"),
             take(at(2339, -1691.1f), WHEEL, "the wheel", "Pick it up"),
             give(WALT, "the parts", "Bring it all to Walt"),
             talk({{WALT, "Not a scratch on that glass. I could kiss you. I won't.", !is("cracked")},
                   {WALT, "A crack. Right across. No, leave it. So she squints a little on the left. So do I.", is("cracked")},
                   {WALT, "Edna called. She missed the jackpot by one number, and it is your fault.", is("late")},
                   {WALT, "Give me two nights. And then I want rain."}}),
         },
         {{180, 3, "Ran for parts"}},
         "Two of them nobody makes, one rolled away"},

        {"rain", "RAIN ON THE GLASS", WALT, "Hear that on the roof? That's rain. She's ready. Get over here.", When().days(2).hours(8, 21).rain().say("Walt wants rain for the first drive"),
         {
             talk({{WALT, "Any car runs in the sun. If she starts wet, she starts."},
                   {YOU, "You drive. It is your car."},
                   {WALT, "They took my licence in the fall. The eyes. So you are my eyes, and I am the radio."}}),
             ride(WALT, "Get in, and let Walt in beside you", 0),
             say({{WALT, "Clutch is heavy. Marg used both feet. Down to the forks, where the river splits. Take your time."}}),
             drive(kerb(-462, 128), "Drive Walt to the forks of the Thames, in one piece", 0).whole(.22f, "dented").within(16),
             say({{WALT, "Stop here a minute. Leave the wipers on."},
                  {WALT, "I asked her right here. It rained like this. She said: roll up the window first, you fool."},
                  {WALT, "Fifty-one years. All right. Home, before I get wet from the inside."}}),
             pass(20, "The rain on the roof, and nobody said much"),
             drive(WORKSHOP, "Drive Walt home", 0).whole(.22f, "dented").within(11),
             out(WALT),
             talk({{WALT, "She pulls a little to the left. I'd know that anywhere."},
                   {WALT, "New dents. Good. Now she is yours a little, too.", is("dented")},
                   {WALT, "Not one dent. In this town. In the rain.", !is("dented")},
                   {WALT, "My granddaughter comes on the weekend. Nora. Then we have to talk about what happens to this car."}}),
         },
         {{200, 5, "Took Walt down to the river"}},
         "She started wet"},

        {"summer", "ONE MORE SUMMER", WALT, "Walt. Nora's here, and a man rang about the car. Come and help an old fool decide.", When().days(2).hours(10, 17),
         {
             talk({{WALT, "Here is how it is. I can't drive her. A car that stands dies, I tell people that every day."},
                   {NORA, "I would drive it. I take the auto course at the college. I would fix it, too."},
                   {WALT, "And a Mr. Hale up in Old North offers nine thousand. The shop roof is leaking again. It always is."},
                   {WALT, "Or you take her. You found her. You tell me, I am no good at this."}}),
             choose("What should become of the blue Bandit?", {{"She belongs to Nora", "end", HERS}, {"Sell her, and fix the roof", "end", SOLD}, {"I will keep her on the road", "end", YOURS}}),

             talk({{WALT, "Nora. Yes. I think I knew that. Get in, girl. No. You get in the OTHER side. First he shows you the clutch."}}).if_(is("end", HERS)),
             ride(NORA, "Get in, and let Nora in beside you", 0).if_(is("end", HERS)),
             say({{NORA, "He never let anybody but Grandma drive this. Left at the lights? I have class at the college."}}).if_(is("end", HERS)),
             drive(kerb(3850, -3010), "Drive Nora to the college, and mind the clutch", 0).smooth("NORA'S NERVES", "rough").if_(is("end", HERS)),
             say({{NORA, "Smooth. Okay. I can do that. Give me the key. I'll drive it home myself."}}).if_(is("end", HERS) && !is("rough")),
             say({{NORA, "So that is how NOT to do it. Good to know. Give me the key."}}).if_(is("end", HERS) && is("rough")),
             out(NORA).if_(is("end", HERS)),

             talk({{WALT, "Nine thousand is a roof. All right. Bring her to him clean. He looks at every inch, that kind."}}).if_(is("end", SOLD)),
             drive(kerb(-250, -1700), "Bring the Bandit to Mr. Hale in Old North, without a scratch", 0).whole(.12f, "scratched").if_(is("end", SOLD)),
             talk({{BUYER, "Exquisite. I shall keep it under a sheet.", !is("scratched")},
                   {BUYER, "There is a mark here. And here. I will have to take something off for that.", is("scratched")},
                   {YOU, "Drive it now and then. He would like that."},
                   {BUYER, "Drive it? In the street? Well. On his birthday, perhaps."}}).if_(is("end", SOLD)),

             talk({{WALT, "You. Ha. I was hoping you would say it, so that I did not have to."},
                   {WALT, "One condition. Sundays, when it rains, you come by."}}).if_(is("end", YOURS)),
             drive(kerb(2140, -1500), "Take her once round the block, so that Walt can hear her go", 0).within(20).if_(is("end", YOURS)),
             say({{WALT, "I can hear you from here. Second gear. Now. There. That's her."}}).if_(is("end", YOURS)),
         },
         {{300, 8, "Helped Walt let go", -1, 0, 0, is("end", HERS)},
          {1500, 4, "Got Walt a new roof", -1, 0, 0, is("end", SOLD) && !is("scratched")},
          {900, 3, "Got Walt a new roof", -1, 0, 0, is("end", SOLD) && is("scratched")},
          {0, 5, "Keeps Walt's car on the road", VK_MUSCLE, BLUE, 0, is("end", YOURS)}},
         "Gibbons Auto fixes your cars at half price from now on"},
    },
    bench,
};
static Add add(S);
}  // namespace garage
}  // namespace tale
