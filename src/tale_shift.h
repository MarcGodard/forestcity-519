// SECOND SHIFT: a small plant that makes the hinges for school bus doors, one last order, and a favour at night. Plan: llm-wiki/tales/second-shift.md
namespace tale {
namespace shift {
enum { ROSA, WENDELL, IMRAN, GUS, LYLE, GUS_TUESDAY };

// In winter each keeps what he is known by, instead of the coat and the black toque that everybody gets.
static Look cold(Look l, int topT, unsigned top, int pat = 0) {
  if (gEnv.season != Env::WINTER) return l;
  l.topT = topT, l.top = rgb(top), l.pat = pat, l.shirt = false, l.longS = true;
  l.wear |= WR_GLOVES, l.glove = rgb(0x26272b), l.shoeT = 2, l.part = PART_DRESSED;
  return l;
}
static Look rosa() {
  Look l = folk(23, true, .7f, 2, 0x3a4650, 0x33363c);
  l.hairT = 9, l.hair = rgb(0xa8a49e), l.wear = WR_VEST, l.scale = .92f, l.shoeT = 2, l.glasses = 1, l.makeup = 1;
  return cold(l, 2, 0x3a4650);
}
static Look wendell() {
  Look l = folk(36, false, .7f, 0, 0x8a2c26, 0x3a4456);
  l.shirt = l.longS = true, l.pat = 1, l.top2 = rgb(0x1e1c1c), l.hatT = 2, l.hat = rgb(0x2f4a36), l.belly = .9f, l.bulk = 1.14f, l.scale = 1.04f, l.legT = 1, l.shoeT = 2, l.beard = 2;
  return cold(l, 5, 0x7a2a24);
}
static Look imran() {
  Look l = folk(77, false, .1f, 0, 0x9ab4cc, 0x3c3a38);
  l.skin = rgb(0x9a6a48), l.hair = rgb(0x1a1412), l.hairT = 11, l.shirt = l.longS = true, l.glasses = 1, l.bag = 1, l.shoeT = 1, l.beard = 0;
  return cold(l, 5, 0x2c4c78);
}
static Look gus() {
  Look l = folk(64, false, .95f, 0, 0x6a5a40, 0x4c463e);
  l.longS = true, l.pat = 8, l.hatT = 4, l.hat = rgb(0x5a5348), l.shoeT = 1, l.scale = .96f, l.beard = 0;
  l = cold(l, 3, 0x5a4a38);
  return gEnv.season == Env::WINTER ? l.wear |= WR_SCARF, l : l;
}
static Look lyle() {
  Look l = folk(52, false, .5f, 2, 0x8a7450, 0x2e3238);
  l.shoeT = 2, l.beard = 0, l.hatT = 0;
  return cold(l, 2, 0x8a7450, 4);
}

static Cond stage(int a, int b) {  // so many chapters done
  return {[=](const Memory &m) { return m.n >= a && m.n <= b; }};
}
static bool clock(float a, float b) { return gEnv.hour >= a && gEnv.hour < b; }
static int right(const Memory &m) { return m.get("black") + m.get("double") + m.get("milk") + m.get("large"); }
static Cond cups(int a, int b) {
  return {[=](const Memory &m) { const int n = right(m); return n >= a && n <= b; }};
}
static Cond poor() {
  return {[](const Memory &) { return hero.cash < 300; }};
}
static bool tuesday(const Memory &m) { return m.over() && m.get("cookies") && Env::weekday(gEnv.day) == 2 && clock(10, 14); }
// ---- who is about, and when: it changes from chapter to chapter ----
static When rosaIs() {
  return When().if_({[](const Memory &m) { return clock(m.n == 5 || m.n == 6 ? 9 : 14, 22) || (m.n == 7 && clock(3, 10)); }});
}
static When wendellIs() {
  return When().if_({[](const Memory &m) { return m.over() ? m.get("kept") && clock(8, 17) : m.n == 7 ? clock(3, 10) : (m.n == 0 || m.n == 2 || m.n == 6) && clock(9, 13); }});
}
static When imranIs() {
  return When().if_({[](const Memory &m) { return (m.n != 5 && clock(9, 18)) || (m.n == 7 && clock(3, 10)); }});
}
static When gusIs() {
  return When().if_({[](const Memory &m) { return clock(10, 18) && !tuesday(m); }});
}

// The only bridge that is too low for a truck stands at -614, -1120. The way round: Piccadilly, over the tracks on Richmond, back along Oxford.
static void roof(Run &r, float) {  // the bridge says it itself, see LowBridge; he can back out and go round
  static int had = 0;
  if (r.t < .1f) had = lowBridge.caught;
  if (lowBridge.caught > had) r.m.set("roof", 1);
}
// ---- the freight across Richmond Street: the gates are down from 17.39 to 19.07, it stands and backs up at 17.9 ----
static const Trains::Cross *gates() {
  for (auto &c : trains.cross)
    if (len(flat(c.p - vec3{-215, 0, -1137})) < 30) return &c;
  return nullptr;
}
static bool bell(Run &r, float) {  // Imran goes on until it rings. Late in the day the train has been already
  static const char *T[] = {"It has no moving parts. People love moving parts. I do not know why.", "You see, the old one was not broken as such. It was undecided.", "Rosa said buy one. I bought two. Do not tell Rosa.",
                             "I explained it to a lady on the bus. She got off early.", "Is that a bell? No. That is my phone."};
  missions.noGoal("Imran is explaining the switch");
  const auto *c = gates();
  if (c && c->shut > .15f && hero.p.z < c->p.z) return gDash.line.clear(), r.m.set("freight", 1), true;
  if (!c || !clock(17, 17.5f) || len(flat(hero.p - c->p)) > 90) return true;
  if (const int k = (int)(r.t / 9); r.k <= (size_t)k && k < 5 && r.t > 2) r.say(IMRAN, T[k]), r.k = k + 1;
  return false;
}
static void train(float to) {  // it goes by the clock: its last cars roll out of the way then
  places.dip([to] { gEnv.pass(std::max(0.f, to - gEnv.hour) * 60); });
}
static void shutOut(Run &r, float) {  // too slow: it comes before he is over there
  const auto *c = gates();
  const CastMember *a = r.person(WENDELL);
  if (!c || c->shut < .5f || hero.p.z < c->p.z || len(flat(hero.p - c->p)) > 90) return;
  if (!r.m.get("south")) r.m.set("south", 1), r.say(WENDELL, "There it goes. Get comfortable. Or go round by Adelaide.");
  if (gEnv.hour < 18.9f && a && len(flat(a->p - hero.p)) < 4 && hero.mode == PM_FOOT && r.ask("count the cars with Wendell")) train(18.97f);
}
static bool stands(Run &r, float) {  // the train is in the way, and there is time to talk
  static const char *Q[][2] = {{"What does it do, the switch?", "It says: there is metal here. That is all it ever says. Nineteen dollars."},
                               {"And without it?", "The press does not know if there is a hinge in it. So it stops. I respect that."},
                               {"How is the job?", "Rosa scares me and Joan feeds me. It evens out."},
                               {"Are all the presses that picky?", "Number nine is worse. It has not run since March. Nobody left can set it. There was a Gus."}};
  missions.noGoal("Wait for the train. It is long");
  const auto *c = gates();
  if (!c || c->shut <= .05f || len(flat(hero.p - c->p)) > 130 || hero.p.z > c->p.z + 8) return true;
  float v = 0;
  for (int i = 0; i < trains.runs; i++)
    for (auto &q : c->on)
      if (trains.run[i].line == q.first && fabsf(trains.run[i].mid(trains.run[i].n() / 2) - q.second) < 1000) v = trains.run[i].v;
  if (v < -.3f && !r.m.get("back")) r.m.set("back", 1), r.say(IMRAN, "It is going back. Why is it going back?");
  const CastMember *a = r.person(IMRAN);
  if (r.k < 4 && a && len(flat(a->p - hero.p)) < 4 && hero.mode == PM_FOOT && gDash.line.empty() && r.ask("talk to Imran, there is time")) r.say(YOU, Q[r.k][0]), r.say(IMRAN, Q[r.k][1]), r.k++;
  else if (r.k >= 4 && !r.m.get("count") && gEnv.hour < 18.9f && gDash.line.empty() && a && len(flat(a->p - hero.p)) < 4 && hero.mode == PM_FOOT && r.ask("count the cars with him")) {
    r.m.set("count", 1), r.say(YOU, "One. Two. Is that a tank car? Three."), r.say(IMRAN, "Eighty-four. And once it went backwards. I told you.");
    train(18.97f);
  }
  return false;
}
// Lyle, seen from behind: a man with time. He leaves when there is a car behind him, or the first stop sign would decide it; he keeps to red lights, which who drives for missions.h does
// not, and he dawdles when nobody is in his mirror.
static void lyleDrives(Run &r, float dt) {
  static vec3 pin;
  static bool red = false;
  Vehicle *v = r.car(1);
  const Vehicle *his = r.his();
  if (!v) return;
  const auto hold = [&](vec3 p) { v->p.x = p.x, v->p.z = p.z, v->v = v->w = {0, 0, 0}, missions.drv[1].still = r.heldT = 0; };  // heldT: or he is set down past the gate after 36 s
  if (!r.m.get("off")) {
    red = false;
    if (his && his->s().cls != VC_BICYCLE && len(his->v) > 2 && len(flat(his->p - v->p)) < 30) return r.m.set("off", 1);
    hold(at(6634.7f, -636).at()), r.awayT = 0;
    return gDash.hint(his ? "He is on his last bite. Get behind him" : "Get a car first. He is on his last bite", .2f);
  }
  if (len(v->v) < 5) r.still = std::max(0.f, r.still - dt / 6);  // everybody stands behind him at a light
  missions.drv[1].still = missions.drv[1].ai.stuck = 0, missions.drv[1].ai.jams = 0;  // in a queue he waits: Pilot would back out of it, take side streets and in the end turn up somewhere else
  v->health = std::max(v->health, .5f);  // ten minutes of nudges in a queue do not end the chapter, a real crash does
  const vec3 f = norm(flat(v->fwd()));
  const float away = len(flat(v->p - hero.p));
  float most = away > 110 ? 6 : 99, at_;
  const int in = gMap.nearest(v->p, &at_, f, true, 6);
  bool rails = false;
  for (auto &e : trains.cross)
    if (const vec3 q = flat(e.p - v->p); len(q) < 70) {
      const float x = dot(q, f);
      rails |= len(q) < 25;
      if (e.shut <= .02f || x < 0 || fabsf(cross(f, q).y) > 9) continue;
      r.heldT = 0;
      if (const float left = x - e.half - v->s().half.x - 4; left > -2) most = std::min(most, sqrtf(5.2f * std::max(0.f, left)));
    }
  if (away > 140 && !rails && (in < 0 || !gMap.lane[in].link)) most = std::min(most, clampf((165 - away) * .25f, 0, 6));  // a train or a light came between them: he has time, and nobody loses him by bad luck
  const int on = gMap.nearest(v->p, &at_, f, false, 6);
  if (on >= 0)
    if (const Lane &q = gMap.lane[on]; q.n1 >= 0 && gMap.node[q.n1].signal && gMap.lamp(q, gTime) != SG_GREEN)
      if (const float left = q.len - at_ - 4; left > -1 && left < 40) most = std::min(most, sqrtf(5.2f * std::max(0.f, left)));
  if (most > 1) red = false;
  else {
    if (!red) red = true, pin = v->p;
    return hold(pin);
  }
  if (const float s = len(v->v); s > most) v->v *= std::max(most / s, 1 - dt * 6 / s);  // 6 m/s2 at the most
}
static bool thumps(Run &r, float) {  // number nine, through the wall
  if (r.t > .6f + r.k * 1.25f) snd.play(SX_THUD, .9f, 0, .55f), snd.play(SX_CLANK, .35f, 0, .6f), r.k++;
  return r.k >= 4 && r.t > 5;
}
static bool dawn(Run &r, float) {
  missions.noGoal("Wait for the light with the others");
  const float up = Env::daylight(gEnv.day).x + .15f;
  if (gEnv.hour >= up) return true;
  if (hero.mode != PM_FOOT || len(flat(hero.p - vec3{6592, 0, 183})) > 14) return missions.goal(r.land(at(6592, 183)), "Stand with them on the lawn"), false;
  if (r.ask("wait for the light"))
    places.dip([up] {
      gEnv.pass((up - gEnv.hour) * 60 + 1);
      if (stories.run_) stories.run_->spot[WENDELL] = at(6605, 179, 150), stories.run_->stand(WENDELL);
    });
  return false;
}
static void after_(Run &r) {  // once a day somebody has to carry the coffee
  static const char *T[] = {"Joan says you're a saint.", "Press two wants to know if you're single.", "Milk in first. He nearly smiled.", "Number nine says hello. It says it loudly."};
  const CastMember &a = stories.all_[r.s].stand[ROSA];
  if (!a.on || hero.mode != PM_FOOT || len(flat(a.p - hero.p)) > 2.6f || !clock(14, 22) || r.m.get("tray") == gEnv.day || !r.ask("take a tray round")) return;
  r.m.set("tray", gEnv.day);
  places.dip([] {
    gEnv.pass(20);
    places.pay(90, "Four coffees, carried inside");
    gDash.talk("ROSA", T[gEnv.day & 3]);
  });
}

static const Spot DESK = at(6594, 181, 45), DOCK = at(6604, 190), TRUCK = at(6690.9f, 165.8f, 339), BUN = at(6580, -667);
static const unsigned GREEN = 0x7f9a80, WHITE = 0xe6e6e2;

static const Story S = {
    "shift", "SECOND SHIFT", "A small plant, one last order, and a favour that should have been refused.",
    {
        {"ROSA", rosa, DESK, rosaIs(),
         {{"Mind the forklift."},
          {"Four of four. I still tell people about it.", stage(1, 7) && cups(4, 4)},
          {"Hello, coffee. Joan has forgiven you.", stage(1, 7) && cups(0, 3)},
          {"There is a gap in my floor, and I walk round it.", stage(5, 5)},
          {"The second shift is in. Hear it?", over()}}},
        {"WENDELL", wendell, at(6700, 170, 200), wendellIs(), {{"She's a good truck. The lettering came with her. So did the clutch."}, {"Days. I'm asleep by ten. My back sends its love.", over()}}},
        {"IMRAN", imran, at(6590, 186, 45), imranIs(), {{"Oh. Hello. I am on a break. It is a planned break."}, {"I tell everybody about our train. Nobody else has waited for it.", stage(3, 7) && is("way", 1)}, {"It pulls left. I hear it now. I hear it at home.", over()}}},
        {"GUS", gus, kerb(3711, 488), gusIs(), {{"Listen to that. No, wait for the end. There."}, {"Nine still running? You tell the boy: ears.", stage(7, 99)}}},
        {"LYLE", lyle, at(7739, 598, 180), When().hours(9, 17).if_(stage(6, 99)), {{"I ask for papers now. It has been very quiet."}}},
        {"GUS", gus, at(6586, 181, 45), When().if_({tuesday}), {{"Tuesdays I teach. He writes it down. You can't write it down."}}},
    },
    {
        {0, VK_TRUCK, at(-496.2f, -802, 249.5f), GREEN, 1, stage(1, 1), 2},
        {0, VK_TRUCK, at(6172, -3905, 90), GREEN, .9f, stage(4, 4), 2},
        {0, VK_TRUCK, TRUCK, GREEN, .9f, stage(0, 7) || !is("kept", 0), 2},
        {1, VK_PICKUP, at(6634.7f, -636, 70), WHITE, 1, stage(5, 5)},
        {1, VK_PICKUP, at(7701.6f, 611.3f, 339), WHITE, 1, stage(6, 99)},
    },
    {
        {"coffee", "FOUR COFFEES", ROSA, nullptr, When().hours(14, 20),
         {
             talk({{ROSA, "You are not on my list. Can you carry four coffees?"},
                   {YOU, "Probably."},
                   {ROSA, "I say it once. Mine is black. Imran, double-double."},
                   {ROSA, "Press two, tea, milk in first. Joan, large, one sugar."},
                   {ROSA, "They have ten minutes. So do you."}}),
             go(BUN, "Four coffees, from the bakery on Charterhouse Crescent", 4).onFoot(),
             choose("At the counter: for Rosa", {{"One milk", "black", 0}, {"Black", "black", 1}, {"Double-double", "black", 0}}),
             choose("For Imran", {{"Tea", "double", 0}, {"Black", "double", 0}, {"Double-double", "double", 1}}),
             choose("For press two", {{"Tea, black", "milk", 0}, {"Tea, milk in first", "milk", 1}, {"Coffee, milk", "milk", 0}}),
             choose("For Joan", {{"Large, one sugar", "large", 1}, {"Small, one sugar", "large", 0}, {"Large, no sugar", "large", 0}}),
             take(BUN, BAG, "the tray", "Take the tray"),
             give(ROSA, "the coffee", "Back to Rosa. Hot, and still in the cups").smooth("COFFEE", "spilt").by(300, "cold"),
             talk({{ROSA, "Four of four. I have people here twenty years who can't do that.", cups(4, 4)},
                   {ROSA, "Press two has a coffee now. He is being brave about it.", cups(2, 3) && !is("milk")},
                   {ROSA, "Close. Somebody in there is being brave about it.", cups(2, 3) && is("milk")},
                   {ROSA, "Interesting. Everybody has somebody else's.", cups(0, 1)},
                   {ROSA, "And the bag is drinking the rest.", is("spilt")},
                   {ROSA, "Cold. It is wet, it is brown, it counts.", is("cold")},
                   {ROSA, "Leave me your number. I have a driver with a back."}}),
         },
         {{120, 1, "Four coffees"}, {60, 0, "", -1, 0, 0, cups(4, 4)}}, "Break is over"},

        {"bridge", "THREE POINT THREE", WENDELL, "You're Rosa's coffee guy? Wendell. I'm on Talbot Street and I can't stand up straight. Bring legs.", When().days(1).hours(9, 17),
         {
             talk({{WENDELL, "Hinges. The man from the school buses waits just past the tracks. Then my back went. I heard it go."},
                   {YOU, "Which way?"},
                   {WENDELL, "Up Talbot, all the way. Can't miss it. I'm going to lie on this lawn for a while."}}),
             drive(at(-632, -1161), "To the other side of the tracks. Straight up Talbot, he says", 0).whole(.4f).by(300, "missed").later(15, {{WENDELL, "Quick thought. How tall is a truck?"}}).also(roof),
             pass(10, "Six skids, one man, no comment"),
             say({{WENDELL, "You went round! I've been up Talbot twice. Well. Once and a half.", !is("missed") && !is("roof")},
                  {WENDELL, "You found the bridge. Everybody finds the bridge. The roof comes out of my half.", is("roof")},
                  {WENDELL, "He went for a coffee. He'll be back. Nobody else has hinges.", is("missed")}}),
         },
         {{350, 2, "Got the hinges to the school buses", -1, 0, 0, !is("missed") && !is("roof")}, {200, 1, "Got the hinges to the school buses", -1, 0, 0, is("missed") || is("roof")}}, "Six skids lighter", kerb(-480, -806)},

        {"train", "THE 5:54", WENDELL, "Wendell. We're down for want of a switch the size of a thumb. Meet me on Richmond, by the tracks, before five.", When().days(1).hours(12, 17),
         {
             talk({{WENDELL, "Imran bought one downtown. He gets off the bus on the far side, at five."},
                   {WENDELL, "Run over and get it off him. Don't let him start talking."}}),
             wait(When().hours(17, 24), "Wait for Imran's bus"),
             put(IMRAN, kerb(-243, -1184)),
             talk({{IMRAN, "Oh good. So this is a proximity switch, and what is interesting..."}, {YOU, "Just the switch, Imran."}, {IMRAN, "Yes. Here. But what is interesting is..."}}).also(shutOut),
             until(bell),
             say({{YOU, "The gates, Imran."}, {IMRAN, "Oh. Yes. That is going to be long."}}).if_(is("freight")),
             choose("The whole freight, and Wendell on the other side", {{"Wait for it", "way", 1}, {"Go round by the Adelaide underpass", "way", 2}, {"Climb between the cars", "way", 3}}).if_(is("freight")),
             say({{IMRAN, "No. My uncle worked the yards for thirty years. You never go between them. Never."}}).if_(is("way", 3)),
             choose("Then what?", {{"Wait for it", "way", 1}, {"Go round by the Adelaide underpass", "way", 2}}).if_(is("way", 3)),
             say({{IMRAN, "I counted the cars once. Eighty-four. I was late then, too."}}).if_(is("way", 1)),
             until(stands).if_(is("way", 1)),
             give(WENDELL, "the switch", "Over the tracks, to Wendell").by(120, "late").if_(!is("way", 2)),
             give(WENDELL, "the switch", "By Adelaide Street under the tracks, to Wendell").by(310, "late").if_(is("way", 2)),
             talk({{WENDELL, "You waited. Nobody waits. Beautiful.", is("way", 1) && !is("late")},
                   {WENDELL, "Round by Adelaide, at this hour, and you beat it. Look at that.", is("way", 2) && !is("late")},
                   {WENDELL, "That was quick. He must have a cold.", !is("freight") && !is("late")},
                   {WENDELL, "I heard the whole train. Twice. Rosa sent them home at seven.", is("late")}}),
         },
         {{260, 2, "One hour of hinges, saved", -1, 0, 0, !is("late")}, {140, 1, "Brought the switch", -1, 0, 0, is("late")}}, "It says: there is metal here", kerb(-176, -1090)},

        {"favour", "THE FAVOUR", WENDELL, "You up? It's a favour. A small one. It weighs a ton. I'm at the plant.", When().days(1).hours(22, 3),
         {
             talk({{WENDELL, "Truck goes to Falcon Street. A man takes the keys. That's the whole thing."},
                   {YOU, "At this hour."},
                   {WENDELL, "The traffic's better. Please. I'm two payments behind on her."}}),
             choose("He does not look at you when he says it", {{"Just drive", "looked", 0}, {"Look in the back first", "looked", 1}}),
             take(at(6684.2f, 168.4f), NOTHING, "a look under the blanket", "Look in the back of the truck").if_(is("looked")),
             talk({{YOU, "A block of steel. It says NO. 9 on it, in chalk. That's off press nine."},
                   {WENDELL, "It's spare. It's mostly spare. They haven't run it since March."}}).if_(is("looked")),
             choose("Still going?", {{"Drive it", "refused", 0}, {"No. I'm going home", "refused", 1}}),
             talk({{WENDELL, "No, no. You're right. I'll do it. My back's not so bad."}}).if_(is("refused")),
             put(LYLE, kerb(6010, -712)).if_(!is("refused")),
             drive(at(5999.5f, -728.4f, 70), "Falcon Street. No hurry", 0).whole(.3f).if_(!is("refused")),
             talk({{LYLE, "You're not Wendell."}, {YOU, "He's lying down."}, {LYLE, "Everybody I deal with is lying down. Here. For your evening."}}).if_(!is("refused")),
             choose("Four hundred dollars, in twenties", {{"Take it", "paid", 1}, {"It's between you and Wendell", "paid", 0}}).if_(!is("refused")),
         },
         {{400, -3, "Took money and asked nothing", -1, 0, 0, is("paid")}, {0, 3, "Said no to a friend", -1, 0, 0, is("refused")}}, "Nobody asked anything", at(6700, 170, 200)},

        {"nine", "PRESS NINE", ROSA, "It's Rosa. Come to the plant. I am missing something, and it is not small.", When().days(1).week(62).hours(14, 18),
         {
             talk({{ROSA, "The new order runs on number nine. So I went to look at number nine."},
                   {IMRAN, "There is no number nine. There is a press, and a very clean rectangle."},
                   {ROSA, "A ton doesn't walk. Who had a truck here at night?"}}),
             choose("She counts everything. She is counting you", {{"I drove it. I didn't ask", "owned", 1, !is("refused") && !is("looked")}, {"I drove it, and I knew what it was", "owned", 1, !is("refused") && is("looked")}, {"Ask Wendell", "owned", 2}, {"I don't know", "owned", 3}}),
             talk({{ROSA, "You didn't ask. Well. You're telling me now. Sit up straight.", is("owned", 1) && !is("looked")},
                   {ROSA, "You knew. And you're standing here anyway. Hm. Sit up straight.", is("owned", 1) && is("looked")},
                   {ROSA, "Wendell. I was at his wedding. Both of them.", is("owned", 2)},
                   {ROSA, "Hm. You went a funny colour, but fine.", is("owned", 3)}}),
             say({{WENDELL, "It's me. Lyle sent a picture of my truck. Orange squares on a big tank, a billboard, tracks. That's all I can see."},
                  {WENDELL, "Tell Rosa... no. I'll tell Rosa."}}),
             findCar(0, at(6215, -3880), 380, "Find the truck. Orange squares on a tank, tracks beside it").help("There is one tank like that in town, off Oxford Street East"),
             take(at(6174.4f, -3902.6f), NOTHING, "the paper on the seat", "Look into the cab"),
             say({{YOU, "One block tool steel, 950 kilos. Bought as scrap. L., Pension Lane."}, {ROSA, "Scrap. My number nine. Find me this L."}}),
         },
         {{150, 0, ""}, {0, 2, "Told Rosa the truth", -1, 0, 0, is("owned", 1)}, {0, -4, "Lied to Rosa", -1, 0, 0, is("owned", 3) && !is("refused")}}, "Bought as scrap"},

        {"lyle", "SCRAP PRICE", IMRAN, "Imran, from the plant. I think I have found L. He is at the bakery. I am behind a bush. Please come.", When().days(1).hours(9, 17),
         {
             talk({{IMRAN, "White pickup. He has been eating one bun for twenty minutes."}, {IMRAN, "I am not made for this. You go."}}),
             followCar(1, LYLE, {at(7017, 341), at(7086, 520), at(7267, 776), at(7701.6f, 611.3f, 339)}, "Stay behind the white pickup, not too close", 12, 200, 12).also(lyleDrives),
             put(LYLE, at(7709, 610.8f, 160)),
             talk({{LYLE, "You drove behind me the whole way. You signal very nicely."},
                   {YOU, "The block from Wendell's truck. It's a die. It makes the hinge on a school bus door."},
                   {LYLE, "Nobody told me. They just sell it to me at night. Nine hundred."}}),
             choose("Number nine, on two planks behind his shed",
                    {{"Your paper says scrap. I'll pay scrap", "offer", 2, {}, 300},
                     {"Nine hundred, then", "offer", 1, {}, 900},
                     {"Forty people make bus doors with that", "offer", 3, liked(20) && !is("paid")},
                     {"Here's your four hundred back", "offer", 4, is("paid"), 400},
                     {"I haven't got it. Rosa pays you", "offer", 5, poor()}}),
             talk({{LYLE, "I'd have taken three. Sorry. Forget I said that.", is("offer", 1)},
                   {LYLE, "You read my own paper to me. That's fair, and I hate it.", is("offer", 2)},
                   {LYLE, "My sister drove one of those buses. No. Keep your money.", is("offer", 3)},
                   {LYLE, "The very same twenties. That's a first.", is("offer", 4)},
                   {LYLE, "Then it comes off what she gives you. I'll phone her.", is("offer", 5)},
                   {LYLE, "Take my pickup, it's strapped down. Brake early. She's heavy behind."}}),
             drive(DOCK, "Bring number nine home in his pickup", 1).smooth("NO. 9", "scratched"),
             talk({{ROSA, "There he is. Put him down like a baby.", !is("scratched")}, {ROSA, "What's this scratch? Never mind. We'll say it was always there.", is("scratched")}}),
         },
         {{200, 4, "Brought number nine home", -1, 0, 0, !is("offer", 5)}, {0, 4, "Brought number nine home", -1, 0, 0, is("offer", 5)}}, "Press nine is press nine again", BUN},

        {"gus", "THE MAN WHO COULD HEAR IT", NOBODY, "Rosa. Nine is home and nobody left can set it. Gus can. He's on Hamilton Road, listening to the bears. Bring a car.", When().days(1).hours(10, 16),
         {
             talk({{GUS, "They play the same song every day and I still like it."}, {YOU, "Rosa needs you. Number nine."}, {GUS, "Nine pulls left. I told them in '98. Has your car got heat?"}}),
             ride(GUS, "Get a car. Gus does not do bicycles"),
             say({{GUS, "Go up by Dundas, would you? The old cookie works. It's not far. It's a bit far."}}),
             choose("They are waiting at the plant", {{"All right, past the cookies", "cookies", 1}, {"Straight there, they're waiting", "cookies", 0}}),
             say({{GUS, "No, no. Straight is good. It'll be there tomorrow. So will I, probably."}}).if_(!is("cookies")),
             drive(kerb(3229, -1281), "Past the old cookie works, on Dundas").within(14).if_(is("cookies")),
             say({{GUS, "My mother packed boxes in there. You could tell her shift by the smell of her coat."}, {GUS, "All right. That's enough of that. Drive."}}).if_(is("cookies")),
             drive(DOCK, "Bring Gus to the plant").by(780, "slow"),
             out(GUS),
             walk(GUS, at(6596, 184)),
             until([](Run &r, float) {
               const CastMember *a = r.person(GUS);
               return !a || a->there() || r.t > 15;
             }),
             talk({{ROSA, "I had tea ready. Then I had cold tea ready.", is("slow")}, {ROSA, "Gus. You got old."}, {GUS, "You got loud. Where is he?"}}),
             pass(180, "Three hours, one hammer"),
             until(thumps),
             talk({{GUS, "You, with the glasses. Close your eyes. Hear that? That's nine being nine."},
                   {IMRAN, "I hear a loud bang."},
                   {GUS, "Good. That's all there is to know. The rest is forty years."},
                   {IMRAN, "Could you come on Tuesdays?", is("cookies")},
                   {GUS, "Tuesdays. If somebody drives me past the cookies.", is("cookies")}}),
         },
         {{300, 3, "Fetched the man who could hear it", -1, 0, 0, !is("cookies")}, {300, 5, "Went the long way for Gus", -1, 0, 0, is("cookies")}}, "It pulls left", kerb(3711, 488)},

        {"last", "LAST SKID", ROSA, "Rosa. The last skid went out at three. If you're up, come and stand on the lawn. We do it for every last skid.", When().days(2).week(62).sunrise(-2.5f, -.2f),
         {
             talk({{ROSA, "Forty thousand hinges. Somewhere there's a school bus that will shut properly."}, {IMRAN, "It pulls left. I corrected for it."}}),
             until(dawn),
             talk({{ROSA, "And him over there. A ton, at night. What do I do with him?"}}),
             choose("Wendell is looking at his boots", {{"Let him drive for you. In daylight", "kept", 1}, {"That's for him to say", "kept", 2}, {"I'd get another truck", "kept", 0}}),
             walk(WENDELL, at(6597, 184)).if_(!is("kept", 0)),
             until([](Run &r, float) {
               const CastMember *a = r.person(WENDELL);
               return !a || a->there() || r.t > 15;
             }, "Wendell comes over").if_(!is("kept", 0)),
             walk(WENDELL, at(6690, 172), true).if_(is("kept", 0)),
             talk({{WENDELL, "I'll take the days. My back hates nights anyway."}, {ROSA, "Six o'clock Monday. And you phone me before you're two payments behind."}}).if_(is("kept", 1)),
             talk({{WENDELL, "I was short, and I was ashamed, and I picked the wrong one. That's all of it."}, {ROSA, "Six o'clock Monday. Bring your own coffee. No. Bring four."}}).if_(is("kept", 2)),
             talk({{ROSA, "Probably. Yes. He could have asked me, you know. That's the part I mind."}}).if_(is("kept", 0)),
             say({{ROSA, "Mine's black. In case you forgot."}}),
         },
         {{800, 6, "The second shift stays on"}}, "The second shift stays on"},
    },
    after_};
static Add add(S);
}  // namespace shift
}  // namespace tale
