// SMALL TASKS AT LOCAL BUSINESSES, one each: llm-wiki/locals.md. Everybody in them is made up.
// The first word of each line is its switch. OFF when a business wants out.
namespace tale {
namespace locals {
enum { A, B, C_, D };  // people of a task, in the order of its list
template <unsigned SEED, int FEM, int AGE, unsigned TOP, unsigned LEGS = 0x2a2b30>
static Look one() { return folk(SEED, FEM, AGE / 100.f, 1 + SEED % 3, TOP, LEGS); }
static Look shopkeeper() {
  Look l{};
  l.part = PART_DRESSED;
  l.age = .72f, l.skin = rgb(0xe0b291), l.hair = rgb(0xb8b6ae), l.hairT = 11;
  l.face = 3, l.town = 83, l.eyes = 1, l.glasses = 1;
  l.shirt = l.longS = true, l.top = l.top2 = rgb(0x8296a3), l.pat = 2;
  l.belly = .23f, l.pants = rgb(0x393735), l.legT = 2;
  l.shoeT = 1, l.shoe = rgb(0x463732), l.sole = rgb(0x302c29);
  return l;
}
static bool forced() {  // for the scripted runs only
  static const bool f = getenv("GRIDLOCK_SHOTS") && getenv("GRIDLOCK_LOCALS");
  return f;
}
static const int ANY = 127, TUE_SAT = 0x7c, MON_FRI = 0x3e, SAT = 0x40;
static When open(float from, float to, int days = ANY) { return When().days(1).hours(from, to).week(days); }
struct Task {
  Task(Switch yes, const char *key, const char *title, const char *about, std::vector<Person> who, When when, std::vector<Step> step, long pay, float good, const char *why, const char *end, std::vector<Car> car = {},
       std::function<void(Run *, const Memory &, MB &, const Snap &, const View &)> draw = nullptr) {
    static std::deque<Story> keep;  // they are kept by their address
    Story s{key, title, about, std::move(who), std::move(car), {{"do", title, A, nullptr, when, std::move(step), {{pay, good, why}}, end}}};
    s.draw = std::move(draw), s.again = true;
    keep.push_back(std::move(s)), Add(keep.back(), forced() ? ON : yes);
  }
};
static vec3 land2(vec2 p) { return onLand({p.x, gTown.lift(p.x, p.y) + 1, p.y}); }

// ---- cones along a street: up to 40, and stop with the nose at each ----
struct Cones {
  vec2 a, u;  // the start, and which way it goes
  std::vector<float> at;
  float side = 3.9f;
  int i = 0, miss = 0;
  bool fast = false;
  vec2 cone(size_t k) const { return a + u * at[k] + vec2{-u.y, u.x} * side; }
  void draw(MB &b) const {
    for (size_t k = 0; k < at.size(); k++) {
      const vec3 p = land2(cone(k));
      b.X = mTrans(p);
      b.st = S(0x26262a, M_RUBBER, .9f), b.box({0, .02f, 0}, {.19f, .02f, .19f});
      b.st = S(0xe85a14, M_PLAIN, .6f), b.cyl({0, .04f, 0}, {0, .7f, 0}, .14f, .03f, 14);
      b.st = S(0xf0f0ec, M_PLAIN, .5f), b.cyl({0, .34f, 0}, {0, .48f, 0}, .092f, .072f, 14);
    }
    b.X = mat4();
  }
  bool step(Run &r, float) {
    Vehicle *v = r.car(0);
    if (!v || !missions.atWheel(0, "Get back in the car")) return false;
    const float s = dot(vec2{v->p.x, v->p.z} - a, u) + v->s().half.x, left = at[i] - s, off = fabsf(dot(vec2{v->p.x, v->p.z} - a, {-u.y, u.x})), kmh = v->speed() * 3.6f;
    const vec2 c = cone(i);
    gDash.goalOn = true, gDash.goal = land2(c), gDash.task = fmt("Cone %d of %d: get up to 40, then stop with the nose beside it", i + 1, (int)at.size());
    beacons.add(land2(c), .5f, 0xffc030);
    if (off > 14 || left > at[0] + 30) return fast = false, false;
    if (kmh > 39 && left > 0) fast = true;
    if (left > 0 && !fast && left < 30) gDash.hint("That was not 40. Turn round and come again", .3f);
    const auto next = [&](bool ok, const std::string &what) {
      gDash.say(ok ? "GOOD BRAKES" : "NOT QUITE", what, ok ? 0x7af08a : 0xf08a6a, 2);
      fast = false, miss += !ok;
      if (miss > 1) return r.fail("The third cone has seen things"), false;
      return ++i == (int)at.size();
    };
    if (fast && left < -2.5f) return next(false, fmt("%.0f metres too far", -left));
    if (fast && v->speed() < .4f) return next(left < 3.5f, left < 0 ? fmt("%.1f metres past it", -left) : fmt("%.1f metres before it", left));
    return false;
  }
};
static bool court_open() {
  int y, m, d;
  Env::dateOf(gEnv.day, y, m, d);
  return m >= 5 && m <= 10;
}
// ---- a clay court and the mat that is drawn over it ----
struct Court {
  static constexpr int NX = 36, NZ = 18;
  vec2 c{-1405.2f, 1480.25f}, u{.4154f, .9096f};
  char done[NX * NZ] = {};
  int n = 0;
  vec2 trail{0, 0};
  vec2 local(vec3 p) const { const vec2 d = vec2{p.x, p.z} - c; return {dot(d, u), dot(d, {-u.y, u.x})}; }
  vec3 world(float x, float z) const { return land2(c + u * x + vec2{-u.y, u.x} * z); }
  bool step(Run &, float) {
    const vec2 h = local(hero.p);
    const vec2 d = trail - h;
    if (len(d) > 1.3f) trail = h + d * (1.3f / len(d));
    const bool on = fabsf(h.x) < NX / 2 + 2 && fabsf(h.y) < NZ / 2 + 2 && hero.mode == PM_FOOT;
    gDash.meter = n / (NX * NZ * .96f), gDash.meterName = "THE COURT";
    if (!on) return gDash.goalOn = true, gDash.goal = world(0, 0), gDash.task = "Onto the court, on foot, with the mat behind you", false;
    gDash.task = "Draw the mat over all of it, line beside line";
    for (int j = 0; j < NZ; j++)
      for (int i = 0; i < NX; i++) {
        char &q = done[j * NX + i];
        if (!q && len(vec2{i + .5f - NX / 2, j + .5f - NZ / 2} - trail) < 1.25f) q = 1, n++;
      }
    return n >= NX * NZ * .96f;
  }
  void draw(MB &b) const {
    const float a = atan2f(u.y, u.x);
    b.st = S(0x4c6a5c, M_PLAIN, .95f);
    for (int j = 0; j < NZ; j++)
      for (int i = 0, k; i < NX; i = k) {
        for (k = i; k < NX && done[j * NX + k] == done[j * NX + i]; k++) {}
        if (!done[j * NX + i]) continue;
        b.X = mAt(world((i + k) * .5f - NX / 2, j + .5f - NZ / 2) + vec3{0, .05f, 0}, a);
        b.box({0, 0, 0}, {(k - i) * .5f, .004f, .5f});
      }
    const vec2 h = local(hero.p), d = h - trail;
    b.X = mAt(world(trail.x, trail.y) + vec3{0, .07f, 0}, a + atan2f(d.y, d.x));
    b.st = S(0x5a4630, M_CLOTH, .95f), b.box({0, 0, 0}, {.45f, .02f, 1.0f});
    b.st = S(0x8a6a44, M_WOOD, .8f), b.box({.47f, .03f, 0}, {.04f, .04f, 1.05f});
    b.X = mat4();
  }
};
template <class T>
static Step with(std::shared_ptr<T> now, T fresh, const std::string &task) {
  return until([=](Run &r, float dt) {
    if (r.t <= dt * 1.5f) *now = fresh;
    return now->step(r, dt);
  }, task);
}
// ---- a wall and no tape ----
struct Paces {
  Spot from;
  int i = 0, miss = 0;
  bool here = false;
  bool step(Run &r, float) {
    static const int M_[] = {10, 25, 40};
    const float d = len(flat(from.at() - hero.p));
    if (!here) {
      missions.goal(from.at(), "Stand at the corner where he points", 1);
      return here = near2(from.at(), hero.p, 1.6f, 4), false;
    }
    gDash.task = fmt("Walk %d metres away from the corner, and say when", M_[i]);
    beacons.add(from.at(), .4f, 0xc9a6ff);
    if (d < 4 || !r.ask(fmt("stop, that is %d metres", M_[i]))) return false;
    const float off = fabsf(d - M_[i]) / M_[i];
    gDash.say(off < .06f ? "ON THE NOSE" : off < .2f ? "CLOSE ENOUGH" : "NOT QUITE", fmt("It was %.1f", d), off < .2f ? 0x7af08a : 0xf08a6a, 2.5f);
    if (off >= .2f && ++miss > 1) return r.fail("The house would be a garage"), false;
    return ++i == 3;
  }
};
// ---- a car into a gap, by the hand's breadth ----
struct Gap {
  vec2 at;
  float yaw;
  bool step(Run &r, float) {
    Vehicle *v = r.car(0);
    if (!v || !missions.atWheel(0, "Get into the black car, it stands in the way")) return false;
    const float x = len(vec2{v->p.x, v->p.z} - at), a = fabsf(wrapPi(v->yaw() - yaw)), k = std::min(a, PI - a);
    missions.goal(land2(at), "Between the two, straight, and not a scratch", 2);
    if (v->speed() > .25f || x > 1.4f) return false;
    if (x < .75f && k < .12f) return true;
    gDash.hint(k >= .12f ? "It stands crooked" : "Not quite in the middle", .3f);
    return false;
  }
};

static auto cones = std::make_shared<Cones>();
static const Cones ROW{{-5638 + .365f * 1.8f, -4005 + .931f * 1.8f}, {.9309f, -.3652f}, {62, 122, 180}};
static auto court = std::make_shared<Court>();
static auto paces = std::make_shared<Paces>();
static auto gap = std::make_shared<Gap>();
static float frame = 1;  // how well the picture car has been in the picture
static const vec2 LOT{-2338, 1466};  // the paving beside the shop
static const float LOTYAW = 62 * PI / 180;
static Spot lot(float along, float out, float yaw) { return at(LOT.x + -.883f * along - .469f * out, LOT.y + .469f * along - .883f * out, yaw); }  // metres to the left as one comes out, and out
// ---- the road of the film is closed while it runs: nobody new drives in, and who is there goes while it is dark or out of sight ----
struct Road {
  vec2 a{-6690, -7728}, u{-.9285f, .3714f};  // from the picture car, the way it goes
  std::vector<int> lane;
  bool on_(vec3 p, float wide) const { const vec2 d = vec2{p.x, p.z} - a; return fabsf(dot(d, {-u.y, u.x})) < wide && dot(d, u) > -260 && dot(d, u) < 1250; }
  void step(bool shut) {  // in every picture
    if (shut && lane.empty())
      for (size_t i = 0; i < gMap.lane.size(); i++)
        if (const Lane &l = gMap.lane[i]; !l.link && !l.p.empty() && !traffic.geo[i].shut && on_(l.p[l.p.size() / 2], 9)) traffic.geo[i].shut = true, lane.push_back((int)i);
    if (!shut) {
      for (int k : lane) traffic.geo[k].shut = false;
      return lane.clear();
    }
    for (auto &c : cars.v)
      if (c.on && !c.mission && !c.his && c.id != hero.veh && on_(c.p, 6) && (len(c.p - hero.p) > 70 || places.busy())) cars.remove(c.id);
  }
};
static Road road;
static const vec2 PIPE{-754.3f, 1763.2f};

// The paper survives a dash to the car. Shelter stops the damage.
static void keepDry(Run &r, float dt) {
  const Vehicle *v = hero.riding() && hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
  if (hero.mode == PM_SWIM || (v && v->wetT > .5f)) return r.fail("The parcel went under");
  if (hero.mode == PM_RIDE || (v && v->s().cls == VC_CAR)) return;
  if (gEnv.rain > .18f && gEnv.white < .5f && W.ray(hero.p + vec3{0, 1.35f, 0}, {0, 1, 0}, 16) >= 16) {
    r.calm -= gEnv.rain * dt / 55;
    if (r.calm <= 0) return r.fail("The paper soaked through");
  }
}

// The gap in the south fence is the way in. The last conversation is up on the third tier.
static const Spot gate = at(-749.4f, 86.6f, 75);
static void bleachers(Run &r, float) {
  if (r.still != 2) return;
  const float yaw = -.79f;
  const vec3 row = norm(vec3{21.8f, 0, 21.7f}), p = onLand(gTown.up({-747, 5, 60.14f}));
  CastMember &a = missions.act[A];
  a.put(r.id(A), p, yaw + .22f), a.pose = PK_SIT;
  player.toFoot(p + row * 1.05f, yaw - .22f);
  mcam.yaw = cam.yaw = yaw;
}
static void backAtGate(Run &r, float) {
  if (r.still != 2) return;
  const vec3 p = gate.at();
  missions.act[A].put(r.id(A), p, PI / 2);
  player.toFoot(Player::freeNear(onLand(p + vec3{0, 0, 1.6f}), p.y + 1), -PI / 2);
  mcam.yaw = cam.yaw = hero.yaw;
}

static void scorebook(Run *r, const Memory &, MB &b, const Snap &, const View &) {
  if (!r || !missions.onBench()) return;
  const vec3 row = norm(flat(hero.p - missions.act[A].p));
  b.X = mAt(missions.act[A].p + row * .53f, -.79f);
  b.st = S(0x4a281d, M_CLOTH, .75f);
  b.box({0, .018f, 0}, {.134f, .018f, .181f});
  for (float d : {-.087f, .087f}) {
    b.st = S(0xffefca, M_PLAIN, .8f);
    b.box({0, .038f, d}, {.125f, .004f, .084f});
    b.st = S(0x778399, M_PLAIN, .85f);
    for (int i = -4; i <= 4; ++i) {
      b.box({i * .022f, .043f, d}, {.0008f, .0005f, .07f});
      b.box({0, .043f, d + i * .017f}, {.102f, .0005f, .0006f});
    }
  }
  b.st = S(0xe99b21, M_PLAIN, .6f);
  b.cyl({.013f, .049f, .091f}, {-.062f, .049f, .053f}, .005f, .005f, 6);
  b.st = S(0xcfad83, M_PLAIN, .7f);
  b.cyl({.013f, .049f, .091f}, {.026f, .049f, .098f}, .005f, .001f, 6);
  b.X = mat4();
}

static const Task ALL[] = {
    {ON, "reverie", "THE COURSES", "Reverie on Piccadilly Street. The kitchen says every order once.",
     {{"JO", one<611, 1, 35, 0xe8e6e0>, at(-309, -1182.5f, 66), open(17, 20, 0x70)}},
     open(17, 20, 0x70),
     {talk({{A, "You have ears? Good. Our runner went home with a cold."}, {A, "I say it once. You say it back. Table four does not wait."}}), pass(2, "Through to the pass"), play(Courses())},
     90, 2, "Kept three tables fed", "Nobody waited"},

    {ON, "coins", "THE JAR", "London Coin Centre on Talbot Street. Somebody has brought in a jar of old change.",
     {{"MR. ABBOTT", one<622, 0, 75, 0x5a6a58>, at(-116.4f, 222.3f, -20), open(9.5f, 16.5f, 0x3e)}},
     open(9.5f, 16.5f, 0x3e),
     {talk({{A, "Forty pounds of change. Her uncle's. Most of it buys a coffee."}, {A, "The old ones have silver in them. Don't look at them. Anybody can look. Listen."}}), pass(2, "At the counter"), play(Ring())},
     80, 1, "Sorted a jar of change", "He slides an old dime over: for your ears"},

    {ON, "abruzzi", "THREE PANS", "Abruzzi on King Street. It is going to be one of those evenings.",
     {{"GINA", one<633, 1, 45, 0xe8e6e0>, at(-80.6f, 172.9f, -111), open(17, 21, 0x7e)}},
     open(17, 21, 0x7e),
     {talk({{A, "You have cooked before? No? Perfect. Then you have no bad habits."}, {A, "Three pans. Each one is done when it is done, not when you are."}}), pass(2, "Into the kitchen"), play(Stove(false))},
     110, 1, "Stood in at a kitchen", "Twelve plates, and one for you"},

    {ON, "taverna", "THE BOOK AT THE DOOR", "Taverna 13thirtyone on Hyde Park Road. The door is full and the room is not.",
     {{"PAUL", one<644, 0, 40, 0x24262c>, at(-6454.5f, -989.6f, 159), open(12, 20)}},
     open(12, 20),
     {talk({{A, "Six groups, six tables, and all of them know what they want."}, {A, "The ones who smile the most are never the ones who booked. Seat them, would you?"}}), pass(1, "At the door"), play(Seats())},
     90, 1, "Found everybody a table", "The whole room sits"},

    {ON, "coakleys", "ONE STITCH AT A TIME", "Coakleys on York Street. A sole wants to be sewn on before closing.",
     {{"ART", one<655, 0, 65, 0x6a4a30>, at(-200.6f, 416.2f, -110), open(9, 17, TUE_SAT)}},
     open(9, 17, TUE_SAT),
     {talk({{A, "Hold the shoe, watch the needle. She has one speed. Hers."}, {YOU, "And if I miss?"}, {A, "Then somebody has a wet foot in November."}}), pass(2, "At the machine"), play(Stitch())},
     85, 1, "Sewed on a sole", "That one goes round the block again"},

    {ON, "singing", "OVER AND EASY", "The Singing Chef on Fanshawe Park Road West, at breakfast.",
     {{"BERT", one<666, 0, 50, 0xe8e6e0>, at(-7108, -2947, 158), open(8, 13, 0x7d)}},
     open(8, 13, 0x7d),
     {talk({{A, "Over easy means over, and easy. Most people forget the second half."}, {A, "Sunny side up you never touch. Over hard you touch, and then you wait."}}), pass(2, "To the stove"), play(Stove(true))},
     95, 1, "Got breakfast right", "Nine tables hum along"},

    {ON, "balbonis", "TWO DOZEN, STILL WARM", "Balboni's Donut Shop on Hamilton Road, and an office downtown that has a meeting.",
     {{"LORNA", one<677, 1, 40, 0xc86a7a>, at(2864.2f, 365.9f, -87), open(8, 12)}, {"DEV", one<678, 0, 30, 0x4a5a78>, kerb(225, -98), When().hours(8, 13).if_({[](const Memory &) { return false; }})}},
     open(8, 11.5f),
     {talk({{A, "Two dozen, glazed ten minutes ago. If the lid touches them, it is a dozen and a mess."}, {A, "Dundas and Wellington. Brake like your grandmother is holding the coffee."}}),
      take(at(2868.5f, 365.7f), BOX, "the box", "Take the box beside Lorna"),
      go(kerb(225, -98), "Bring the donuts to Dundas and Wellington, gently", 14).smooth("THE GLAZE", "stuck").by(400, "cold"),
      give(B, "the box", "Give Dev the box"),
      talk({{B, "They are still warm. You have just saved a budget meeting.", !is("stuck") && !is("cold")}, {B, "Half of them live on the lid now. Those are mine, then.", is("stuck")}, {B, "Cold? No. Rested. That is what I will tell them.", is("cold") && !is("stuck")}})},
     120, 1, "Donuts in one piece", "Two dozen, one meeting"},

    {ON, "jills", "THE RIGHT POT", "Jill's Table on King Street. Four people know what they want to cook, and not in what.",
     {{"HELEN", one<688, 1, 60, 0x4a6a7a>, at(-92.7f, 177.4f, -111), open(10, 16.5f, 0x7e)}},
     open(10, 16.5f, 0x7e),
     {talk({{A, "He wants to make paella in a soup pot. Help me save him from that."}, {A, "I take the till, you take the wall with the pots."}}),
      play(Quiz("THE WALL WITH THE POTS", "Somebody is making pancakes in a stockpot",
                {{"\"Paella for eight. It has to have the crust at the bottom.\"", {"Wide, flat and thin, two handles", "Tall stockpot", "Small saucepan", "Wok"}, "Too deep: it steams, and there is no crust"},
                 {"\"A stew, four hours in the oven, and I don't want to look at it.\"", {"Heavy iron pot with a heavy lid", "Thin steel pan", "Glass salad bowl", "Crepe pan"}, "It wants iron all round, and a lid"},
                 {"\"Custard. Mine is always scrambled eggs.\"", {"A bowl over a pot of hot water", "Cast iron, very hot", "Roasting tray", "Wok"}, "Custard wants no fire under it, only steam"},
                 {"\"Eggs for one. They stick. Everything sticks.\"", {"Small carbon steel pan, well seasoned", "Stockpot", "Paella pan for eight", "Copper jam pot"}, "One egg gets lonely in there"},
                 {"\"Bread like in the bakery, with the crackling crust.\"", {"Iron pot with a lid, hot from the oven", "Muffin tin", "Saucepan", "Steamer basket"}, "The lid keeps the steam, the steam makes the crust"}}, 2))},
     75, 1, "Found the right pot", "Nobody burns anything tonight"},

    {ON, "endo", "FOUR CLAWS", "Endo Jewellers on Richmond Street. A small stone, and a hand that has had coffee.",
     {{"RUTH", one<699, 1, 55, 0x2a2a3a>, at(-233.2f, -1166.4f, -24), open(10, 17, TUE_SAT)}},
     open(10, 17, TUE_SAT),
     {talk({{A, "Breathe out, then move. Never the other way round."}, {A, "You hold the stone over the setting. I bend the claws. If it falls, we both crawl."}}), pass(2, "At the bench"), play(Claws())},
     130, 1, "A steady hand", "It will hold for eighty years"},

    {ON, "baracoa", "THE SHORT PENCIL", "Frank is at the south gate of Labatt Park. His granddaughter is writing down his stories. She has a question about the ninth inning.",
     {{"FRANK", one<709, 0, 79, 0x40594d, 0x766451>, gate, open(10, 17, 0x7e)},
      {"LEN", shopkeeper, at(-1011.31f, 1344.405f, 90), When().hours(10, 18).week(0x7e)}},
     open(10, 17, 0x7e),
     {talk({{A, "My granddaughter's writing up how I met her gran. She's bringing the old scorebook. I'd better be here when she gets back."},
            {A, "Could you pick up my cigar at Baracoa on Wharncliffe? I've paid. It's about as long as my pencil."},
            {YOU, "Can I see the pencil?"}, {A, "Len's got it."}}),
      go(at(-1011.91f, 1346.22f), "Find Len at Baracoa, 173 Wharncliffe Road South", 1.62f).onFoot(),
      wait(When().hours(10, 18).week(0x7e), "Wait for Baracoa to open"),
      talk({{YOU, "I'm after a cigar about the length of a pencil."}, {B, "Frank's? Depends what inning it is."},
            {B, "I've got the pencil taped to his order. Mind the cabinet while I find it? A little air or water. Aim for seventy."}}),
      play(Humid()),
      give(A, "the parcel", "Back to Frank at the ballpark. Keep it dry and in one piece").smooth("PARCEL").also(keepDry),
      pass(1, "Two seats by the first base line").also(bleachers),
      talk({{A, "Right here, ninth inning, 1968. A woman caught a foul ball. I asked for her number."},
            {A, "She wrote it on my arm. Rained all the way home down Wharncliffe. Last digit washed off."},
            {YOU, "Did you find her?"}, {A, "Made nine good friends on the phone. Married the tenth."},
            {A, "Between us, it was the sixth inning. Don't tell my granddaughter. She's enjoying herself."}}).onBench(),
      pass(1).also(backAtGate)},
     0, 1, "Kept Frank company", "The score is still in dispute", {}, scorebook},

    {ON, "willies", "THE TWELFTH HAIRCUT", "Willie's Clippers on Richmond Street. Somebody is learning, on somebody.",
     {{"SAM", one<721, 0, 20, 0x3a4a6a>, kerb(-318, -1322), open(10, 17, 0x7e)}},
     open(10, 17, 0x7e),
     {talk({{A, "I have done this eleven times. Ten of them were a melon."}, {A, "You only have to sit still. When I say chin down, chin down. When the fly says something, nothing."}}), pass(5, "In the chair"), play(Chair()),
      until([](Run &r, float) { return shopping.dress(shopping.outfit, 1 + (gEnv.day * 7 + r.s) % 900), true; })},
     40, 2, "Sat still for somebody", "The eleventh who is not a melon"},

    {ON, "german", "LINE BESIDE LINE", "The German Canadian Club on Cove Road has clay courts, and clay wants to be drawn smooth in the morning.",
     {{"INGRID", one<732, 1, 65, 0xe0e4e0>, at(-1404, 1462.1f, 66), open(8, 19).if_({[](const Memory &) { return court_open(); }})}},
     open(8, 19).dry().if_({[](const Memory &) { return court_open(); }}).say("From May to October, when the clay is dry"),
     {talk({{A, "The mat is behind you, the court is before you. Line beside line."}, {A, "The court remembers where you were lazy. And so do I."}}), with(court, Court(), "").by(600)},
     100, 2, "Drew a clay court smooth", "Not one footprint", {},
     [](Run *r, const Memory &, MB &b, const Snap &, const View &) {
       if (r && r->at == 1) court->draw(b);
     }},

    {ON, "laser", "TWO KINDS OF LIGHT", "Laser Quest on Carling Street: a stage at one end, laser tag at the other.",
     {{"TESS", one<743, 1, 30, 0x5a2a6a>, at(-67.8f, -71.2f, 70), open(18, 22, 0x78)}},
     open(18, 22, 0x78),
     {talk({{A, "Two holes tonight. One is behind the follow spot, sound check in five minutes."}, {A, "The other is on the blue team. They are accountants. Do not go easy on them."}}),
      choose("Where do you help out?", {{"Behind the light", "tag", 0}, {"On the blue team", "tag", 1}}), pass(2, "Inside, where it is dark"),
      say({{A, "She says she'll stand still. She has never stood still."}}).if_(is("tag", 0)), play(Follow()).if_(is("tag", 0)), play(Tag()).if_(is("tag", 1))},
     110, 1, "Helped out in the dark", "Somebody claps"},

    {ON, "covergirls", "TWENTY METRES", "Cover Girls Auto Detailing on Springbank Drive. The car is done, and in the way.",
     {{"NADIA", one<754, 1, 35, 0x2a2a30>, lot(-6, -3, -118), open(9, 16, 0x7e)}},
     open(9, 16, 0x7e),
     {talk({{A, "Three hours of polish. You have twenty metres to ruin it."}, {A, "Between the red one and the van. He picks it up at four, and he looks."}}), with(gap, Gap{LOT, LOTYAW}, "").whole(.012f)},
     100, 1, "Parked it without a mark", "He looks, and finds nothing",
     {{0, VK_SEDAN, lot(-13, 3, 152), 0x14161c}, {1, VK_COMPACT, lot(-2.75f, 0, 62), 0x9a1c1c}, {2, VK_MINIVAN, lot(2.95f, 0, 62), 0xb8bcc2}}},

    {ON, "noulty", "THE SHOEBOX", "Noulty Financial on North Routledge Park. Somebody has kept all his receipts. All of them.",
     {{"GRANT", one<765, 0, 45, 0x3a4a5a>, at(-7055.3f, -1937.9f, -21), open(9, 16, MON_FRI)}},
     open(9, 16, MON_FRI),
     {talk({{A, "One of these numbers is a phone number. I would like to know which."}, {A, "Four slips, one line wrong in each. You look, I make the coffee."}}), play(Slips())},
     90, 1, "Found the mistakes", "It adds up"},

    {ON, "utc", "THE DOME IS FULL", "The University Tennis Centre on Lambton Drive. Somebody wants to play, and both domes are taken.",
     {{"PRIYA", one<770, 1, 25, 0xe8e8ec>, kerb(-1660, -2560), open(8, 19).dry()}},
     open(8, 19).dry().if_({[](const Memory &) { return Tennis::open(); }}).say("From spring to autumn, when it is dry"),
     {talk({{A, "Both domes are full until tonight, and my partner is stuck on the 401."}, {A, "The courts in Gibbons Park are free, down by the river. Take one tie-break there and I'll believe you can hold a racket."}}),
      go(at(-915, -1922), "To the courts in Gibbons Park", 24),
      until([won = std::make_shared<int>(0)](Run &r, float dt) {
        if (r.t <= dt * 1.5f) *won = sports.won(Sport::TENNIS);
        sports.let = .5f;
        if (!sports.now) missions.goal(land2({-915.3f, -1908.5f}), "Win a tie-break on one of these courts", 6);
        return sports.won(Sport::TENNIS) > *won;
      })},
     80, 1, "Won a tie-break", "She has heard about it already"},

    {ON, "abtents", "FOUR ROPES", "A&B Event and Tent Rental on Hyde Park Road. A tent goes up, and the wind has seen it.",
     {{"WES", one<776, 0, 35, 0x6a5a2a>, at(-7119.9f, -2659.4f, -22), open(9, 16, MON_FRI)}},
     open(9, 16, MON_FRI).dry(),
     {talk({{A, "A tent wants to be a kite. We talk it out of it."}, {A, "Pull one rope, and the two beside it go soft. That is the whole secret, and nobody believes it."}}), play(Ropes())},
     120, 1, "Put up a tent", "It stands, and it stays"},

    {ON, "fixright", "NEW BRAKES", "Fix Right Auto on Aldersbrook Road. New brakes want to be tried by somebody who is not in love with the car.",
     {{"TONY", one<787, 0, 50, 0x2a4a6a>, at(-4984.6f, -3721, 180), open(8, 17, 0x7e)}},
     open(8, 17, 0x7e),
     {talk({{A, "New brakes, old cones. I would like to keep both."}, {A, "Medway Park Drive is nice and straight. Forty, then stop with the nose at the cone. Three times."}}),
      drive(at(-5633, -4005), "Take the car to the west end of Medway Park Drive", 0).within(12), with(cones, ROW, ""),
      drive(at(-4984.6f, -3721, 180), "Bring the car back to Tony", 0).within(12), talk({{A, "No smoke, no screaming, all cones. She can go home."}})},
     110, 1, "Tried somebody's brakes", "They hold",
     {{0, VK_SEDAN, at(-4984.5f, -3711, 71), 0x3a5a4a}},
     [](Run *r, const Memory &, MB &b, const Snap &, const View &) {
       if (r && (r->at == 1 || r->at == 2)) ROW.draw(b);
     }},

    // ---- without a place of their own ----
    {ON, "daughters", "BY EYE", "A stall at the farmers' market with beef from 3 Daughter Farms. People want so and so much, please.",
     {{"CASSIE", one<798, 1, 30, 0x8a3a3a>, kerb(-128, 150), open(8, 13, SAT)}},
     open(8, 13, SAT),
     {talk({{A, "They ask for four hundred grams. Nobody knows what that looks like. You will, in ten minutes."}, {A, "Eyes on the meat, not on the scale. The scale is only there for them."}}), play(Cut())},
     85, 1, "Helped at the market", "Your eye is worth a scale"},

    {ON, "arnolds", "THE TILL", "A stall at the farmers' market with chicken from Arnolds Family Farm. A quarter of an hour, no more.",
     {{"DOUG", one<809, 0, 55, 0x5a6a3a>, at(-116, 128, 90), open(9, 13, SAT)}},
     open(9, 13, SAT),
     {talk({{A, "I have to move the truck. Can you take the till? They pay with a fifty. They always pay with a fifty."}}), play(Change())},
     80, 1, "Kept a till straight", "Right to the nickel"},

    {ON, "jackpine", "KEEP IT COLD", "Jack Pine Meadows brings lamb and eggs into the city from far away. Three doors are still open.",
     {{"MARLENE", one<820, 1, 50, 0x4a6a4a>, kerb(-3390, -520), open(10, 17)}, {"MR. OKAFOR", one<821, 0, 60, 0x6a5a48>, kerb(-2510, -1090), When().hours(9, 18).if_({[](const Memory &) { return false; }})},
      {"JUNE", one<822, 1, 75, 0x7a5a78>, kerb(-1180, -420), When().hours(9, 18).if_({[](const Memory &) { return false; }})}, {"THE CORMIERS", one<823, 1, 35, 0x3a5a7a>, kerb(-720, 1480), When().hours(9, 18).if_({[](const Memory &) { return false; }})}},
     open(10, 17),
     {talk({{A, "Two hours on the road, and now my truck wants a tow. The lamb does not care whose fault it is."}, {A, "Three boxes, three doors. There is ice for eight minutes. The eggs are in the last one, so mind the holes."}}),
      take(kerb(-3384, -520), BOX, "the cooler", "Take the cooler beside Marlene"),
      go(kerb(-2510, -1090), "First box: a man who is already at the door", 9).by(170, "warm"), give(B, "the first box", "Give him his lamb"),
      say({{B, "I have had the oven on since noon. Bless you."}}),
      go(kerb(-1180, -420), "Second box: an old lady in Blackfriars, she waves", 9).by(150, "warm"), give(C_, "the second box", "Give June her box"),
      say({{C_, "Lamb! My husband would have cried. Go on, go on, there is another one in there."}}),
      go(kerb(-720, 1480), "Last box, with the eggs: a family in Old South", 9).by(190, "warm").smooth("THE EGGS", "broken"), give(D, "the last box", "Give them the last box"),
      talk({{D, "Still frozen at the edges. How far did this come?", !is("warm")}, {D, "It is a little soft. Then it is tonight, and not on Sunday.", is("warm")}, {D, "And omelette. We are having omelette.", is("broken")}})},
     160, 2, "Three doors, one cooler", "All of them ate at home"},

    {ON, "sikorski", "TWELVE ON THE GRILL", "Sausages from Sikorski, a grill in the park, and somebody who has to look for the buns.",
     {{"STAN", one<831, 0, 55, 0xa84a2a>, at(150, -470, 90), open(11, 18).season(Env::SUMMER)}},
     open(11, 18).season(Env::SUMMER).dry(),
     {talk({{A, "The buns are in the other car. Everything is always in the other car."}, {A, "Twelve on the grill. The middle is for people in a hurry. We are not in a hurry."}}), play(Grill())},
     90, 1, "Kept the grill", "Twelve, and none of them black enough to write with"},

    {ON, "greens", "TO THE LINE", "Forest City Microgreens grows salad on shelves. Shelves have to be watered, and not flooded.",
     {{"MIRA", one<842, 1, 30, 0x4a8a4a>, kerb(-130, 196), open(7, 12)}},
     open(7, 12),
     {talk({{A, "Six trays. To the line, not to the edge. They are two inches tall, they cannot swim."}, {A, "The hose stops when it wants to. You have to want it sooner."}}), pass(2, "Between the shelves"), play(Trays())},
     75, 1, "Watered a very small field", "Not one of them drowned"},

    {ON, "daveheat", "IT CAN'T BREATHE", "Dave Heating & Cooling is stuck on another call, and here is a furnace that keeps going out.",
     {{"MRS. PELLETIER", one<853, 1, 70, 0x6a5a7a>, kerb(-745, 1771), open(8, 18).white()}, {"THE HEATING MAN", nullptr, Spot(), When()}},
     open(8, 18).white(),
     {talk({{A, "It starts, it stops. It starts, it stops. I am wearing two hats."}, {A, "He is on the phone. He says he can hear what it is, but he needs somebody with boots."}}),
      say({{B, "The furnace is fine. A furnace that is fine and goes out can't breathe. Two white pipes, outside, low on a wall."}}),
      find(at(PIPE.x, PIPE.y), 26, NOTHING, "Look round the outside of the house for two white pipes").help("Low down, beside the front steps, where the snow lies deepest"),
      hold(at(PIPE.x, PIPE.y + .7f), 5, "dig out the pipes", "Dig the snow away from the pipes").sound(SX_SCRAPE), say({{B, "Hear that? That is a furnace taking a breath. Keep them clear and call me in July."}}),
      talk({{A, "It is running. It is RUNNING. One hat, I think."}})},
     120, 3, "Got somebody's furnace going", "Twenty-one degrees and rising", {},
     [](Run *r, const Memory &, MB &b, const Snap &, const View &) {
       if (!r) return;
       const float left = r->at < 3 ? 1.f : r->at == 3 ? 1 - sat(r->still / 5) : 0.f;
       const vec3 p = land2(PIPE);
       b.X = mTrans(p), b.st = S(0xe8e8e4, M_PLAIN, .4f);
       for (float x : {-.14f, .14f}) b.cyl({x, .38f, -.5f}, {x, .38f, -.1f}, .035f, .035f, 12), b.cyl({x, .38f, -.1f}, {x, .28f, -.02f}, .035f, .035f, 12);
       if (left > .02f) b.st = S(0xeef2f6, M_PLAIN, .95f), b.cyl({0, 0, -.15f}, {0, .42f * left, -.15f}, .62f, .20f, 16);
       b.X = mat4();
     }},

    {ON, "skinner", "NO TAPE", "Somebody of Skinner & Skinner Architects stands before an old wall and has left the tape in the car.",
     {{"PHIL", one<864, 0, 45, 0x4a4a52>, at(-219, 383.5f, 100), open(9, 17, MON_FRI)}},
     open(9, 17, MON_FRI),
     {talk({{A, "The tape is in the other car. It is always in the other car."}, {A, "But you have legs. Ten metres, twenty-five, forty, from this corner. You say when, I put a stone there."}}), with(paces, Paces{at(-222.3f, 387.2f)}, "")},
     100, 1, "Measured a street with his feet", "Within a foot. His foot"},

    {ON, "ddd", "FIVE THINGS", "Somebody of ddd.ca has two prints of one plan on the hood of a car. They were the same on Thursday.",
     {{"KIM", one<875, 1, 35, 0x5a6a7a>, kerb(330, -250), open(9, 17, MON_FRI)}},
     open(9, 17, MON_FRI),
     {talk({{A, "One is what we drew. One is what somebody changed on Friday."}, {A, "Five things. I have looked at it for so long that I see seven."}}), play(Prints())},
     90, 1, "Saw the difference", "The door goes back where it was"},

    {ON, "freshmeat", "ONE TAKE", "FreshMeat, a film by Pageman Productions, needs a driver for one shot. It is a slow car chase. Budget reasons.",
     {{"ROBIN", one<886, 1, 40, 0x24262c>, kerb(-6720, -7718), open(19, 23)}, {"THE CAMERA TRUCK", one<887, 0, 30, 0x3a3a3a>, kerb(-6726, -7716), When().if_({[](const Memory &) { return false; }})}},
     open(19, 23).dry(),
     {talk({{A, "The road is ours till ten. The camera is on the truck and looks back at you. Ten metres behind it, all the way."}, {A, "Closer and we see the plate, farther and we see nothing. And stop on the tape, or we do it again. We have no money for again."}}),
      pass(3, "The road is closed"), go(at(-6690, -7728), "Get into the picture car", 14).in(0),
      until([](Run &r, float) { return frame = 1, missions.atWheel(0, "Get into the picture car") && r.car(0); }),
      followCar(1, B, {at(-7000, -7604), at(-7300, -7484), at(-7600, -7364)}, "Stay ten metres behind the camera", 0, 60, 11).also([](Run &r, float dt) {
        const Vehicle *a = r.car(0), *t = r.car(1);
        if (!a || !t || r.t < 9) return;
        const float d = len(flat(a->p - t->p)) - a->s().half.x - t->s().half.x;
        frame = clampf(frame + (d > 5 && d < 15 ? dt * .05f : -dt * .16f), 0, 1);
        gDash.meter = frame, gDash.meterName = d < 5 ? "TOO CLOSE" : d > 15 ? "TOO FAR" : "IN THE PICTURE";
        if (frame <= 0) r.fail("Cut! That was somebody else's film");
      }),
      drive(at(-7650, -7344), "Stop on the tape", 0).within(3.2f), talk({{B, "Got it. It looks fast. I don't know why, but it looks fast."}})},
     180, 1, "Drove in one take", "Your bumper is in a film",
     {{0, VK_MUSCLE, at(-6690, -7728, 158), 0x7a1418}, {1, VK_PICKUP, at(-6706, -7721.5f, 158), 0x24262a}},
     [](Run *r, const Memory &, MB &b, const Snap &, const View &) {
       if (!r || r->at < 4) return;
       b.X = mAt(land2({-7650, -7344}) + vec3{0, .02f, 0}, 158 * PI / 180), b.st = S(0xf0d020, M_PLAIN, .6f);
       b.box({3.2f, 0, 0}, {.05f, .004f, 1.2f}), b.box({2.9f, 0, 0}, {.3f, .004f, .05f});
       b.X = mat4();
     }},
};
static void roads() { road.step(stories.run_ && std::string("freshmeat") == stories.run_->story.key); }
}  // namespace locals
}  // namespace tale
