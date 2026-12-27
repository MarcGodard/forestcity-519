// LEFTS ONLY: a dead stock car, a man with a big lawn, and number 8, who is always in front. Plan: llm-wiki/tales/lefts-only.md
// Two laps of its own at the speedway (learning her line, six laps against her) and a pit stop stand here; whoever drives there is Speedway::solo().
static int crewPaint();  // below; racing.h asks for it
namespace tale {
namespace oval {
enum { EARL, DENISE, CORA, RUDY, MAUDE, HERS };  // HERS: Denise once she has moved in
enum { RUST = 0x6f4a33, PRIMER = 0x8b8e90, GREEN = 0x2f7a3a, YELLOW = 0xf0c419, CREAM = 0xd8c8a4, EIGHT = 0x1d4fa3 };  // the first five are those of car number 1 in stock.h
static const Spot LAWN = at(-10578, 2873, 45), BESIDE = at(-10573, 2877, 45), FIELD = at(-11647, 4423, 251), SPOT0 = at(-10574, 2885, 313), HEAP = at(-10579, 2883),
                  INFIELD = at(-13713.4f, 5943.4f, 120), PITS = at(-13716, 5944, 90), OWN = at(-13700, 5950, 90), EIGHTS = at(-13716, 5952, 90), ROAD = at(-11618.6f, 4281.4f, 315), VAN = at(-10043.2f, 2480.5f, 71), SOD = at(-11304, 3946), COFFEE = at(-10047, 2474);

static Look own(Look l) {  // working clothes, not what the season would choose for somebody on the street; a coat in the cold all the same
  if (usualWarmth() > 3) tailored(l), l.part = PART_DRESSED;
  return l;
}
static Look earl() {
  Look l = folk(212, false, 1, 0, 0x4a5a6e, 0x4a5a6e);
  return l.hatT = 3, l.hat = rgb(0xd8c48a), l.shirt = true, l.longS = true, l.bulk = .86f, l.belly = 0, l.shoeT = 2, l.beard = 0, own(l);
}
static Look denise() {
  Look l = folk(77, true, .45f, 2, 0x3c4450, 0x2c3038);
  return l.hairT = 4, l.hair = rgb(0x5a3a22), l.pat = 1, l.shoeT = 2, l.makeup = 0, own(l);
}
static Look cora() {
  Look l = folk(133, true, .6f, 0, 0x7f9a5c, 0x4c5a66);
  return l.hatT = 3, l.hat = rgb(0xe0d0a0), l.shirt = l.longS = true, l.legT = 1, l.shoeT = 2, l.shoe = rgb(0x2f4a34), own(l);
}
static Look rudy() {
  Look l = folk(94, false, .3f, 0, 0x8a3a30, 0x34383e);
  return l.beard = 2, l.hairT = 13, l.hair = rgb(0x2a1c14), l.wear = WR_APRON, l.legT = 1, own(l);
}
static Look maude() {
  Look l = folk(181, true, .85f, 0, 0x50565c, 0x2f3a4c);
  return l.wear = WR_VEST, l.hairT = 0, l.hair = rgb(0xa8a6a2), l.longS = true, l.shoeT = 2, own(l);
}
static Cond at_(int from, int to) {  // so many chapters are done
  return {[=](const Memory &m) { return m.n >= from && m.n <= to; }};
}
static Cond placed(int from, int to) {  // his best place in a feature
  return {[=](const Memory &) { return speedway.top >= from && speedway.top <= to; }};
}
static const Cond raced{[](const Memory &) { return speedway.starts > 0; }}, winter{[](const Memory &) { return !Speedway::season(gEnv.day); }};
static bool on_(int chapter) { return stories.run_ && stories.run_->c == chapter && !strcmp(stories.run_->story.key, "oval"); }
static const Cond dark{[](const Memory &m) { return m.n == 4 && (on_(4) || (gEnv.day >= m.day + 1 && (gEnv.hour >= 21 || gEnv.hour < 4))); }};
static const Cond racing{[](const Memory &) { return speedway.signedIn || Speedway::night(); }};  // both cars are at the track, or on it
static const Cond coffee{[](const Memory &m) { return (gEnv.hour >= 6.5f && gEnv.hour < 15.5f) || (m.n == 7 && m.get("bet") == 2); }};  // that night Rudy cooks for three

// ---- 1. what he hears behind him ----
struct Heard {
  float x, z, R;
  int who, noise, thing;
  const char *text;
};
static const Heard NOISE[] = {
    {-11566, 4240, 60, NOBODY, SX_STEP_METAL, TOOLBOX, ""},
    {-11400, 4040, 90, EARL, -1, 0, "Good. Boring. Boring is good."},
    {-11112, 3718, 60, EARL, SX_CLANK, WHEEL, "That was nothing."},
    {-10900, 3400, 80, EARL, -1, 0, "I raced in seventy-four, you know. Second in points. Ask me who was first. Don't."},
    {-10706, 3104, 60, EARL, SX_CRASH, CAN, "That was something."},
};
static Step towHome() {
  Step s = tow(0, EARL, SPOT0, "Tow her to Earl's, gently. She has no brakes");
  return s.also([](Run &r, float dt) {
    static uint32_t said;
    static float v0, wait;
    if (r.t <= dt * 1.5f) said = 0, v0 = 0, wait = 0;
    const Vehicle *c = r.car(0), *h = r.his();
    if (!c || !h || !r.hook) return;
    wait = std::max(0.f, wait - dt);
    for (size_t i = 0; i < sizeof NOISE / sizeof *NOISE; i++)
      if (const Heard &q = NOISE[i]; !(said >> i & 1) && len(flat(c->p - vec3{q.x, c->p.y, q.z})) < q.R) {
        said |= 1u << i;
        if (q.noise >= 0) noiseAt(q.noise, c->p, .8f);
        if (q.thing) r.down.push_back({q.thing, onLand(at(q.x, q.z).at())});
        if (q.who != NOBODY) r.say(q.who, q.text);
      }
    const float v = len(h->v);
    if (v0 - v > 5.5f * dt && v > 3 && wait <= 0) r.say(EARL, "Hello! I'm right here!"), wait = 15;
    v0 = v;
  });
}

// ---- where the two turns are: turn in, the inside, and out at the wall again ----
struct Turn {
  float in, mid, out;
};
static const Turn *turns() {
  static Turn t[2];
  static float made = 0;
  const Oval &O = gTown.oval;
  if (made == O.round) return t;
  made = O.round;
  const auto &v = speedway.profile(1.4f).v[3];  // on the line itself
  const int n = (int)v.size();
  for (int k = 0; k < 2; k++) {
    const int a = k ? n / 2 : 0, b = k ? n : n / 2;
    int m = a;
    for (int i = a; i < b; i++)
      if (v[i] < v[m]) m = i;
    float bend;
    int i = m, j = m;
    const float ds = O.round / n;
    while (i > a - n / 8 && (O.place(i * ds, 0, nullptr, &bend), bend > .009f)) i--;
    while (j < b + n / 8 && (O.place(j * ds, 0, nullptr, &bend), bend > .009f)) j++;
    t[k] = {i * ds, m * ds, j * ds};
  }
  return t;
}
static float ahead(float a, float b) {  // metres from a on to b, the way they race
  const float R = gTown.oval.round, d = fmodf(b - a + 2 * R, R);
  return d;
}

// ---- somebody's laps: what the clock says, and how he took the last turn ----
struct Laps {
  int hint = -1, laps = -1;  // -1: has not been over the line
  float s = 0, left = 0, t = 0, off = 0, last = 0, best = 0, v = 0;
  float half[2] = {}, slow = 99, in = 0, mid = 0, out = 0, fast = 0, close_ = 0, all = 0;
  bool clean = false, seen = false;
  int turn = -1;  // the one he has just come out of, for one tick
  // true: a lap is over, `last` 0 if it does not count
  bool step(const Vehicle &c, float dt) {
    const Oval &O = gTown.oval;
    const float was = s;
    s = O.along({c.p.x, c.p.z}, &left, &hint), v = len(flat(c.v));
    t += dt, turn = -1;
    if (!seen) return seen = true, false;
    if (left > O.wide(s).y + 1.5f && (off += dt) > .7f) clean = false;
    const Turn *q = turns();
    const auto over = [&](float at) { return ahead(was, at) < 20 && ahead(was, at) <= ahead(was, s) && ahead(was, s) < 40; };
    for (int k = 0; k < 2; k++) {
      if (over(q[k].in)) in = left, fast = v, slow = 99;
      if (over(q[k].mid)) mid = left;
      if (over(q[k].out)) out = left, turn = k;
    }
    slow = std::min(slow, v);
    if (over(O.round * .5f)) half[0] = t;
    if (was > O.round * .8f && s < O.round * .2f) {
      const bool ok = clean && laps >= 0 && t > 14;
      laps++, half[1] = t - half[0], last = ok ? t : 0, t = off = 0, clean = true;
      if (ok && (best <= 0 || last < best)) best = last;
      return laps > 0;
    }
    if (was < O.round * .2f && s > O.round * .8f) laps--, clean = false;
    return false;
  }
};
static Laps his, hers;
static Speedway::Entry eight;
struct Trace {  // how she went, every four metres
  float left = 0, v = 0;
  bool on = false;
} way[256];

// Number 8 laps, no faster than cap. He is in her eyes, see Speedway::guest.
static Vehicle *lap8(Run &r, float cap, float dt) {
  Vehicle *v = r.car(1);
  if (!v) return nullptr;
  speedway.booked = true;
  for (int k = 0; k < 2; k++)
    if (Vehicle *f = r.car(k)) f->fuel = 1;  // Earl has a can
  if (eight.gen != v->gen || eight.car != v->id) {
    eight = Speedway::Entry(), eight.paint = 1, eight.skill = RACER[1].skill, eight.mu = Speedway::HOT * (.9f + .1f * eight.skill);
    eight.car = v->id, eight.gen = v->gen, hers = Laps();
    v->mode = VM_SIM, v->engine = true, v->mission = true;
    r.wheel(1, DENISE);
  }
  eight.cap = std::max(cap, .1f), eight.push = 9, eight.snap = 0, eight.nerve = 1;
  speedway.guest = false;
  if (const Vehicle *h = r.his()) {
    static int hint = -1;
    vec2 d;
    speedway.guest = true, speedway.guestS = gTown.oval.along({h->p.x, h->p.z}, &speedway.guestLeft, &hint);
    gTown.oval.place(speedway.guestS, 0, &d), speedway.guestV = dot(h->v, vec3{d.x, 0, d.y});
    if (speedway.guestLeft > gTown.oval.wide(speedway.guestS).y + 3) speedway.guest = false;
  }
  speedway.solo(eight, dt);
  if (cap < 1) v->in = VehCtl(), v->in.brk = 1;
  hers.step(*v, dt);
  Trace &q = way[std::min(255, (int)(hers.s / 4))];
  q = {hers.left, hers.v, true};
  return v;
}
static void still8(Run &r) {
  if (Vehicle *v = r.car(1)) v->in = VehCtl(), v->in.brk = 1, v->driver = DR_NONE;
  eight = Speedway::Entry(), speedway.guest = false;
}
static void park(Run &r, int slot, const Spot &p) { r.reseat(seat(slot, p)); }

// What she would say about the turn he has just come out of. good: he was on her line
static const char *about(const Laps &q, bool &good) {
  const Turn &t = turns()[q.turn];
  const auto she = [](float s) { const Trace &w = way[std::min(255, (int)(fmodf(s, gTown.oval.round) / 4))]; return w.on ? w.left : 0; };
  static int n = 0;
  n++, good = false;
  if (!q.clean) return n & 1 ? "That was grass. Grass is Cora's business." : "The black part. Stay on the black part.";
  if (q.in - she(t.in) > 2.4f) return n & 1 ? "You turned in early. Wait for the first cone." : "Too soon. Out by the wall till the cone, then turn.";
  if (q.mid - she(t.mid) < -2.2f) return n & 1 ? "You missed the inside. Second cone. Touch it with your mirror." : "All that room on the inside, and nobody in it.";
  if (q.out - she(t.out) > 2.6f) return n & 1 ? "Let her run out to the wall. It won't bite. It bites if you touch it." : "Open your hands. Out to the third cone.";
  good = true;
  return n % 3 == 0 ? "There. That one was mine." : n % 3 == 1 ? "Yes. Again." : "Hm.";
}
static bool done_for(const Vehicle &c) { return c.wrecked || c.health <= 0 || c.broken >> VP_WHEEL_FL & 15 || c.up().y < .3f; }
// Nobody has to begin again for a dent: in the dark Earl beats it out, and the car rolls on the back stretch. True while that lasts.
static bool rolling(Run &r, const char *words, int &state, bool both = false) {  // state: 0 wanted, 1 dark, 2 done; both: number 8 as well, ahead of him
  if (state == 0 && places.dipT < 0) {
    state = 1;
    places.dip([&r, &state, both] {
      if (stories.run_ != &r) return;
      state = 2;
      if (Vehicle *h = r.car(0)) Places::mend(*h), speedway.seat(*h, gTown.oval.round * .56f, 0, 20), speedway.enter(h->id);
      if (Vehicle *c = both ? r.car(1) : nullptr) Places::mend(*c), speedway.seat(*c, gTown.oval.round * .56f + 16, 0, 20), eight.hint = hers.hint = -1, eight.spun = hers.seen = false, eight.stopT = 0;
      his = Laps();
    });
    if (words) r.say(both ? DENISE : EARL, words);
  }
  return state != 2;
}
// ---- 3. three laps behind her, and more if he makes it up as he goes ----
static bool behind(Run &r, float dt) {
  static int done, fix;
  static float quiet, share, stood;
  static bool gone, warned, both;
  if (r.t <= dt * 1.5f) done = 0, stood = 0, warned = both = false, fix = 2, quiet = 0, share = .5f, gone = false, his = Laps(), eight = Speedway::Entry(), std::fill(way, way + 256, Trace());
  if (fix == 2 && r.car(0) && r.car(1) && (stood > 6 || done_for(*r.car(1)))) fix = 0, both = true, stood = 0;
  if (fix == 0 || fix == 1 || (r.car(0) && done_for(*r.car(0)) && (fix = 0, true))) {
    if (r.car(0) && rolling(r, fix ? nullptr : both ? "I said behind me, not into me. Earl! Hammer." : "Hold on. I have a hammer, and I have an opinion.", fix, both)) return r.car(1) ? lap8(r, 9, dt), false : false;
    both = false;
  }
  if (!missions.atWheel(0, "Get in your car, number 1")) {
    if (r.car(1)) lap8(r, .1f, dt);
    return false;
  }
  const Vehicle *h = r.car(0), *c = r.car(1);
  if (!c) return r.fail("She has gone home"), false;
  quiet = std::max(0.f, quiet - dt);
  his.step(*h, dt);
  const float gap = ahead(his.s, hers.s), R = gTown.oval.round, far_ = gap > R * .7f ? 0 : gap;
  static const float pace[] = {22, 25, 28, 28, 28};
  if (!gone && len(flat(h->p - c->p)) < 45 && len(h->v) > 1.5f) gone = true;
  float cap = !gone ? .1f : pace[std::min(done, 4)];
  if (gone && far_ > 32) cap = std::max(9.f, cap - (far_ - 32) * .35f);  // she waits
  lap8(r, cap, dt);
  stood = gone && hers.v < 1.5f ? stood + dt : 0;  // nose to the wall, or behind his car: nobody but her counts the laps
  gDash.goalOn = true, gDash.goal = c->p, gDash.blip(c->p, 0xffd040, BI_GOAL, true);
  const Trace &w = way[std::min(255, (int)(his.s / 4))];
  if (w.on && his.v > 8) share = damp(share, fabsf(his.left - w.left) < 1.7f && far_ < 60 ? 1 : 0, .35f, dt);
  gDash.meter = sat(share), gDash.meterName = "ON HER LINE";
  gDash.task = !gone ? "Pull out behind number 8" : fmt("Stay in her tracks: lap %d of 3", std::min(done + 1, 3));
  if (!warned && gone && ahead(his.s, turns()[1].mid) < 60) warned = true, r.say(DENISE, "Mind the pit wall, coming out of four. It has never once moved over."), quiet = 5;
  if (his.turn >= 0 && quiet <= 0 && gone && his.laps >= 0 && far_ < 90) {
    bool good;
    const char *q = about(his, good);
    if (gDash.line.empty()) r.say(DENISE, q), quiet = 7;
  }
  if (far_ > 170 && quiet <= 0) r.say(DENISE, "Lost? It's an oval."), quiet = 12;
  static int was;
  if (r.t <= dt * 1.5f) was = 0;
  if (hers.laps > was && hers.laps > 0) {
    was = hers.laps;
    if (far_ < 120) done++;
    if (done == 1) r.say(DENISE, "You're braking where you're scared. Brake before you're scared."), quiet = 6;
    if (done == 3 && share < .4f) r.say(DENISE, "Two more. You're still making it up."), quiet = 6;
  }
  return (done >= 3 && share >= .4f) || done >= 5;
}
// ---- 3. alone, against the clock ----
static constexpr float WALL = 24, MORE = 21.5f;
static bool alone(Run &r, float dt, float wall) {
  static int n, fix;
  static float ref[2], quiet;
  if (r.t <= dt * 1.5f) {
    n = 0, quiet = 0, his = Laps(), fix = eight.car >= 0 ? 0 : 2;
    const auto &p = speedway.profile(1.15f).v[3];  // somebody who does it well, without risking his neck
    ref[0] = ref[1] = 0;
    for (size_t i = 0; i < p.size(); i++) ref[i >= p.size() / 2] += gTown.oval.round / p.size() / p[i];
  }
  speedway.booked = true;
  for (int k = 0; k < 2; k++)
    if (Vehicle *f = r.car(k)) f->fuel = 1;  // Earl has a can
  if (eight.car >= 0) {  // she has gone in while it was dark
    if (places.dipT >= 0 && fix == 2) still8(r), park(r, 1, EIGHTS), r.away[DENISE] = false;
    else lap8(r, 16, dt);
  }
  const Vehicle *h = r.car(0);
  if (!h) return missions.atWheel(0, "Your car"), false;
  if (fix == 2 && done_for(*h)) fix = 0;
  if (fix != 2 && rolling(r, fix || !done_for(*h) ? nullptr : "Hold on. I have a hammer, and I have an opinion.", fix)) return false;
  if (!missions.atWheel(0, "Back in the car")) return false;
  quiet = std::max(0.f, quiet - dt);
  const bool lap = his.step(*h, dt);
  gDash.goalOn = false;
  gDash.task = his.best > 0 ? fmt("Under %.3g seconds. Your best: %.3f", wall, his.best) : his.laps < 0 ? fmt("Alone now. Up to the line, then a lap under %.3g seconds", wall) : fmt("A lap under %.3g seconds", wall);
  if (lap) {
    n++;
    if (his.last <= 0) r.say(EARL, "Doesn't count. You were in the lawn. I know lawns."), quiet = 6;
    else {
      gDash.say(fmt("%.3f", his.last), his.last < wall ? fmt("%.2f under", wall - his.last) : fmt("%.2f too slow", his.last - wall), his.last < wall ? 0x7af08a : 0xf2f0ea, 3);
      if (const int b = (int)(his.best * 100); !r.m.get("lap") || b < r.m.get("lap")) r.m.set("lap", b);
      if (his.last < wall) return true;
      const float a = his.half[0] - ref[0], b = his.half[1] - ref[1];
      const int k = b > a;
      const char *where = k ? "turns three and four" : "turns one and two";
      if (n == 1 && wall == WALL) r.say(EARL, "That was a nice drive. Now a quick one.");
      if (std::max(a, b) < 6) r.say(DENISE, fmt("You leave %.1f in %s.", std::max(a, b), where));
      if (n > 1) r.say(DENISE, his.slow < 17 ? "Off the brake sooner. She'll hold more than you think." : n % 2 ? "Slow in, then on the gas and stay on it." : "Look at the next cone, not the one you're at.");
      quiet = 8;
    }
  } else if (his.turn >= 0 && his.laps >= 0 && quiet <= 0 && gDash.line.empty()) {
    bool good;
    if (const char *q = about(his, good); !good) r.say(DENISE, q), quiet = 9;
  }
  if (n >= 3 && his.v < 1.2f && r.ask(his.best > 0 ? "call it a day" : "give up for today")) return r.m.set("slow", 1), true;
  if (n == 3 && lap) gDash.hint("Stop anywhere to call it a day", 6);
  return false;
}

// ---- 4. four wheels against her watch: old one off, to the pile, new one back, tight ----
static constexpr float WATCH = 60;
static bool wheels(Run &r, float dt) {
  static int off, on, tries, hand, at_w;  // off, on: a bit for each corner; hand: 0 nothing, 1 the old wheel, 2 a new one, 3 at the nuts
  static bool halfway, said, held;
  static float nut, t;
  Vehicle *c = r.car(1);
  if (!c) return missions.goal(EIGHTS.at(), "Number 8, in the infield"), false;
  const auto corner = [&](int w) { return onLand(c->at({w < 2 ? c->s().axF : c->s().axR, .2f, (w & 1 ? 1.f : -1.f) * (c->s().half.z + .62f)})); };
  const vec3 stack = onLand(c->at({-7.5f, .3f, 1.2f})), old = onLand(c->at({-7.7f, .3f, 0}));
  const auto fresh = [&] { off = on = hand = 0, at_w = -1, halfway = said = held = false, nut = 0, t = -1, c->broken = c->loose = 0; };
  if (r.t <= dt * 1.5f) tries = 0, fresh();
  c->mode = VM_PARKED;
  if (t >= 0) t += dt;
  gDash.timer = t < 0 ? -1 : std::max(0.f, WATCH - t);
  const int left = 4 - __builtin_popcount(on), away = __builtin_popcount(off);
  if (t > WATCH * .5f && !said) said = true, r.say(DENISE, left > 2 ? "Thirty. It's a wheel, not a baby." : "Thirty. Don't look at me, look at the wheel.");
  if (t > WATCH && !halfway) halfway = true, r.say(DENISE, "Sixty. Finish it anyway. A car goes nowhere on three.");
  r.down.clear();
  for (int i = 0; i < 4 - (__builtin_popcount(on) + (hand > 1)); i++) r.down.push_back({WHEEL, stack + vec3{0, .2f * i, 0}});
  for (int i = 0; i < away - (hand == 1); i++) r.down.push_back({WHEEL, old + vec3{0, .2f * i, 0}});
  if (hand) player.stowT = .4f;  // both hands: the board goes on his back
  if (hand == 1 || hand == 2) r.down.push_back({WHEEL, hero.p + yawDir(hero.yaw) * .42f + vec3{0, .95f - (hero.p.y - onLand(hero.p).y), 0}});
  if (!r.afoot()) return missions.goal(c->p, "Get out. This is done on foot"), false;
  int w = -1;
  float best = 2.1f;
  if (hand != 1)
    for (int i = 0; i < 4; i++)
      if (hand == 0 ? !(off >> i & 1) : hand == 2 ? off >> i & 1 && !(on >> i & 1) : i == at_w) {
        const float d = len(flat(corner(i) - hero.p));
        if (hand != 3) beacons.add(corner(i), .45f, 0xffc030);
        if (d < best) best = d, w = i;
      }
  // The gun: loosen until it is off; tighten until it clicks, and let go before it strips
  const auto gun = [&](float secs) {
    const float was = nut;
    r.asks = true, r.yes = false;
    if (gKeys.held) nut += dt / secs;
    if (gKeys.held && fmodf(nut * 14, 1) < dt * 14 / secs) snd.play(SX_CHATTER, .35f);
    return was;
  };
  if (hand == 0) {
    gDash.goalOn = true, gDash.goal = c->p, gDash.task = t < 0 ? "Old wheels off, new ones on. Her watch starts with the first nut" : fmt("The next one: %d to go", left);
    if (w < 0) return nut = 0, false;
    if (w != at_w) nut = 0, at_w = w;
    gDash.own("Hold E: loosen"), gDash.meter = sat(1 - nut), gDash.meterName = "NUTS";
    gun(1.1f);
    if (nut > 0 && t < 0) t = 0;
    if (nut < 1) return false;
    off |= 1 << w, c->broken |= 1u << (VP_WHEEL_FL + w), hand = 1, nut = 0, snd.play(SX_CLANK, .5f);
    return false;
  }
  if (hand == 1) {
    missions.goal(stack, "The old one on the pile, a new one from it", .8f);
    if (!near2(stack, hero.p, 2.2f, 3) || !r.ask("swap it for a new one")) return false;
    hand = 2, snd.play(SX_CATCH, .7f);
    return false;
  }
  if (hand == 2) {
    gDash.goalOn = true, gDash.goal = c->p, gDash.task = "To the corner that has none";
    if (w < 0 || !r.ask("put it on")) return false;
    hand = 3, at_w = w, nut = 0, held = false, snd.play(SX_CLANK, .4f);
    c->broken &= ~(1u << (VP_WHEEL_FL + w));
    return false;
  }
  if (w < 0) return missions.goal(corner(at_w), "The nuts are loose. Back to that wheel"), false;
  gDash.goalOn = false, gDash.task = "Tighten it. Let go when it clicks";
  gDash.own(nut >= .78f ? "LET GO" : "Hold E: tighten");
  gDash.meter = sat(nut), gDash.meterName = nut >= .78f ? "TIGHT" : "NUTS";
  const float was = gun(2.2f);
  if (gKeys.held) {
    held = true;
    if (was < .78f && nut >= .78f) snd.play(SX_CLANK, .8f, 0, 1.5f);
    if (nut > 1.06f) nut = .35f, snd.play(SX_CLANK, .8f, 0, .6f), gDash.hint("Too far. Off a bit, and again", 1.5f);
    return false;
  }
  if (!held) return false;
  held = false;
  if (nut < .78f) return nut = std::max(0.f, nut - .1f), false;
  on |= 1 << w, hand = 0, nut = 0, at_w = -1;
  if (on != 15) return false;
  r.down.clear();
  for (int i = 0; i < 4; i++) r.down.push_back({WHEEL, old + vec3{0, .2f * i, 0}});
  gDash.say(fmt("%.1f SECONDS", t), t <= WATCH ? "Her cousin never did it under seventy" : "Her cousin does it in seventy", t <= WATCH ? 0x7af08a : 0xf2f0ea, 4);
  if (t <= WATCH) return r.m.set("quick", t < 45 ? 2 : 1), true;
  if (++tries >= 3) return r.say(DENISE, "It'll do. He's no faster, and he complains."), true;
  r.say(DENISE, tries == 1 ? "Again. Don't run past the pile, it doesn't move." : "Again. Walk less, hold steadier.");
  fresh();
  return false;
}

// ---- 5. she sees only what he lights ----
// T after a night in a cell or a hospital bed: it is day by then. This happens at night, so the next one comes.
static void night(Run &, float) {
  if (gEnv.hour < 4.5f || gEnv.hour >= 21 || places.dipT >= 0) return;
  places.dip([] { if (on_(4)) clockOn((int)((22.1f - gEnv.hour) * 60)); });
}
static bool lights(Run &r, float dt) {
  static bool met;
  static std::vector<vec3> crumb;
  static size_t k;
  static float see, quiet, stopT;
  static int lost, said;
  if (r.t <= dt * 1.5f) crumb.clear(), k = 0, see = 1, quiet = 0, lost = said = 0, stopT = 0, met = false;
  night(r, dt);
  Vehicle *c = r.car(1), *h = r.his();
  if (!c) return missions.goal(ROAD.at(), "Back to Denise. She stands in the dark"), false;
  if (c->wrecked) return r.fail("That truck goes nowhere tonight"), false;
  c->lights = 0;  // of all things this
  c->driver = DR_RACER, c->engine = true, c->mode = VM_SIM, c->in = VehCtl(), c->idle = 0;
  if (r.t <= dt * 1.5f) r.wheel(1, DENISE);
  if (!met && !(met = h && len(flat(h->p - c->p)) < 32)) return c->in.brk = 1, missions.goal(c->p, "Back to Denise. She stands in the dark"), false;  // he comes from far away: she waits, and counts nothing yet
  quiet = std::max(0.f, quiet - dt);
  const vec3 end = SPOT0.at();
  const float gap = h ? len(flat(h->p - c->p)) : len(flat(hero.p - c->p));
  if (h && (crumb.empty() || len(flat(h->p - crumb.back())) > 2.5f)) crumb.push_back(h->p);
  while (k + 1 < crumb.size() && (len(flat(crumb[k] - c->p)) < 6.5f + c->speed() * .35f || dot(flat(crumb[k] - c->p), c->fwd()) < 0)) k++;
  const bool lit = h && h->lights & VL_HEAD, front = h && dot(flat(h->p - c->p), c->fwd()) > 0;
  const bool ok = lit && front && gap > 7 && gap < 36;
  see = clampf(see + (ok ? dt / 5 : gap > 60 || !front ? -dt / 3 : -dt / 6), 0, 1);
  const float v = std::max(0.f, dot(c->v, c->fwd()));
  float want = !crumb.empty() && k < crumb.size() ? clampf((h ? len(h->v) : 0) + (gap - 15) * .45f, 0, 17) * smooth(0, .45f, see) : 0;
  if (gap < 8.5f) want = 0;
  if (k < crumb.size()) {
    const vec3 l = c->local(crumb[k]);
    c->in.steer = Pilot::wheel(*c, 2 * l.z / std::max(9.f, l.x * l.x + l.z * l.z));
    if (l.x < 1) want = std::min(want, 2.f);
  }
  c->in.thr = sat((want - v) * .35f), c->in.brk = v > want + .8f || want <= .1f ? sat((v - want) * .25f + .1f) : 0;
  gDash.meter = see, gDash.meterName = "SHE SEES YOU";
  if (!h) return missions.goal(c->p, "Get back in the car. She sees nothing without you"), false;
  gDash.goalOn = true, gDash.goal = end, gDash.task = !lit ? "Your lights are out as well" : gap > 36 ? "Slower. She is losing you" : !front && gap < 60 ? "Get in front of her" : gap < 7 && len(h->v) < 1 ? "Drive on, she follows" : "Light her way to Earl's";
  gDash.blip(c->p, 0xffd040, BI_GOAL, true);
  const float way_ = len(flat(c->p - end));
  if (said < 1 && way_ < 1450) said = 1, r.say(DENISE, "You brake before you're scared now. Who taught you that?");
  if (said < 2 && way_ < 900) said = 2, r.say(DENISE, "That was rhetorical.");
  if (see <= 0) {
    if (stopT == 0) {
      lost++;
      c->in.horn = true;
      r.say(DENISE, lost == 1 ? "I'm looking at a field. I think it's a field. Come back." : lost == 2 ? "Dark again. I can hear a cow." : "No. I'll call Maude. She has a big yellow light and no imagination.");
    }
    if (stopT > 22) stopT = -dt;  // he does not come back: she says so again
    if ((stopT += dt) > 3 && lost >= 3) return still8(r), r.m.set("sent", 1), true;
    c->in.horn = stopT < 1.2f;
    c->in.thr = 0, c->in.brk = 1;
  } else if (see > .3f)
    stopT = 0;
  if (len(flat(h->p - end)) > 24 || gap > 40) return false;
  if (len(h->v) > 1.2f || v > 1) return gDash.hint("Stop here", .2f), false;
  c->in = VehCtl(), c->in.brk = 1, c->driver = DR_NONE, c->engine = false;
  missions.act[DENISE].put(r.id(DENISE), c->at({0, .4f, -c->s().half.z - .7f}), c->yaw()), r.away[DENISE] = false;
  return true;
}

// ---- 8. six laps, two cars ----
static constexpr int DUEL = 6;
static bool duel(Run &r, float dt) {
  static int phase, said;
  static float t, head, pitT, stuck, quiet;
  if (r.t <= dt * 1.5f) phase = said = 0, t = pitT = stuck = quiet = 0;
  Vehicle *h = r.car(0), *c = r.car(1);
  if (phase == 0) {
    if (!missions.atWheel(0, "Get in your car, number 1") || !c || places.dipT >= 0) return false;
    // So much that he wins if he stays within half a second of the best he has ever done here
    const float mine = r.m.get("lap") ? r.m.get("lap") * .01f : 26, two = speedway.best > 12 ? std::min(mine, speedway.best) : mine;
    head = clampf((two + .5f) * DUEL - 117.5f, 0, 60);  // what six laps take her from a standing start
    if (head < 1.5f) head = 0;
    phase = 1;
    places.dip([] {
      if (!stories.run_) return;
      Run &r = *stories.run_;
      if (Vehicle *h = r.car(0)) Places::mend(*h), speedway.seat(*h, gTown.oval.round - 9, head > 0 ? 0 : 3.4f, 0);
      if (Vehicle *c = r.car(1)) Places::mend(*c), speedway.seat(*c, gTown.oval.round - (head > 0 ? 18 : 9), 0, 0);
      his = Laps(), eight = Speedway::Entry(), t = 0, phase = 2;
      if (head > 0) r.say(DENISE, fmt("I did the sums. You get %.0f seconds. Then I come and get you.", head));
      else r.say(DENISE, "No head start. You don't need one any more. I hate that.");
      r.say(EARL, "Six laps. Yellow means wait. Even for you two.");
    });
    return false;
  }
  if (phase == 1) return places.dipT < 0 && (t += dt) > 3 ? phase = 0, t = 0, false : false;
  if (phase == 5) return true;
  if (!h || !c) return r.fail("There are not two cars any more"), false;
  t += dt, quiet = std::max(0.f, quiet - dt);
  if (phase == 2) {
    lap8(r, .1f, dt);
    speedway.flag = Speedway::F_YELLOW;
    h->v = {0, h->v.y, 0};
    gDash.goalOn = false, gDash.task = "Wait for the green flag";
    if (t > 8.5f && gDash.line.empty() || t > 14) phase = 3, t = 0, speedway.flag = Speedway::F_NONE, speedway.wave(Speedway::F_GREEN), gDash.say("GO", head > 0 ? fmt("She starts in %.0f seconds", head) : "", 0x5fe07a, 1.6f), snd.play(SX_CHECKPOINT, .8f);
    return false;
  }
  const bool off = hero.veh != h->id;
  pitT = off ? pitT + dt : 0;
  const bool dead = done_for(*h) || pitT > 10;
  if (off) gDash.hint("Back in the car, or she has won", .3f);
  const bool mine = !off && his.step(*h, dt);
  lap8(r, t < head ? .1f : 60, dt);
  if (t > head + 3 && hers.v < 3) stuck += dt;
  else stuck = 0;
  if (stuck > (len(flat(c->p - hero.p)) > 30 ? 2.5f : 7)) stuck = 0, Places::mend(*c), speedway.seat(*c, hers.s, 0, 10);
  const float R = gTown.oval.round, by = (std::max(his.laps, 0) * R + his.s) - (std::max(hers.laps, 0) * R + hers.s) + (his.laps < 0 ? -R : 0) - (hers.laps < 0 ? -R : 0), secs = by / std::max(24.f, by > 0 ? hers.v : his.v);
  gDash.goalOn = false;
  gDash.blip(c->p, 0xffd040, BI_GOAL, true);
  gDash.task = fmt("Lap %d of %d. ", std::min(std::max(his.laps, 0) + 1, DUEL), DUEL) + (t < head ? fmt("She starts in %.0f", head - t) : by > 0 ? fmt("She is %.1f s behind", secs) : fmt("She is %.1f s ahead", -secs));
  if (mine && his.last > 0 && his.laps < DUEL) gDash.say(fmt("%.3f", his.last), his.last <= his.best ? "Your best tonight" : "", 0xf2f0ea, 2);
  if (mine && his.last <= 0 && his.laps < DUEL) r.say(EARL, "Mind the lawn!");
  if (said < 1 && t > head && his.laps >= 1) said = 1, r.say(DENISE, "Here I come. Don't be creative.");
  if (said < 2 && t > head + 5 && by > 0 && secs < 2.5f) said = 2, r.say(EARL, "She's in your mirrors! Drive the cones, not the mirrors!");
  if (said < 3 && his.laps == DUEL - 1) said = 3, speedway.wave(Speedway::F_WHITE), r.say(EARL, "Last one! Last one!");
  const bool won = his.laps >= DUEL, lost = hers.laps >= DUEL || dead;
  if (!won && !lost) return false;
  r.m.set("won", won && !dead);
  if (dead) r.m.set("wall", 1);
  r.m.set("lap", his.best > 0 && (!r.m.get("lap") || his.best * 100 < r.m.get("lap")) ? (int)(his.best * 100) : r.m.get("lap"));
  gDash.say(won ? "NUMBER 1" : "NUMBER 8", won ? fmt("By %.1f seconds", secs) : dead ? "The wall was second" : fmt("By %.1f seconds", -secs), won ? 0xffd23a : 0xf2f0ea, 4);
  speedway.wave(Speedway::F_CHECKER), phase = 4;
  places.dip([] {
    phase = 5;
    if (!stories.run_) return;
    Run &r = *stories.run_;
    still8(r);
    if (Vehicle *h = r.car(0)) Places::mend(*h);
    park(r, 1, EIGHTS), park(r, 0, OWN);
    player.toFoot(Player::freeNear(onLand(at(-13712, 5944).at()), gTown.lift(-13712, 5944) + 1), -PI / 2);
    r.away[DENISE] = false;
  });
  return false;
}

// ---- Earl's rake: upright before him while he stands by a heap, over the leaves while he works ----
static struct Rake {
  vec3 top, head;
  float phase = 0, down = 0, seen = -9;  // seen: gTime when he last had it
} tool;
static void raking(vec3 heap, float dt) {
  const vec3 d = flat(heap - hero.p);
  if (hero.mode != PM_FOOT || hero.dead || len(d) > 3) return void(tool.seen = -9);
  const bool works = gKeys.held && len(flat(hero.v)) < .8f && len(d) < 2.2f;
  if (tool.seen < gTime - .3f || tool.seen > gTime) tool.phase = tool.down = 0;
  tool.seen = gTime, tool.down = damp(tool.down, works ? 1 : 0, 8, dt), tool.phase = works ? tool.phase + dt * 5.2f : 0;
  if (works && len(d) > .5f) hero.yaw = lerpAng(hero.yaw, atan2f(d.z, d.x), std::min(1.f, 7 * dt));
  const vec3 U{0, 1, 0}, f = yawDir(hero.yaw), r = cross(f, U), g = onLand(hero.p);
  const float pull = cosf(tool.phase), lift = std::max(0.f, -sinf(tool.phase)) * .10f;  // to him along the grass, back through the air
  tool.top = lerp(g + f * .42f + r * .10f + U * 1.62f, g + f * (.20f + .06f * pull) + r * .07f + U * 1.34f, tool.down);
  tool.head = lerp(g + f * .46f + r * .10f, onLand(g + f * (1.12f + .30f * pull)) - r * .24f + U * lift, tool.down) + U * .02f;
  const vec3 a = tool.head - tool.top;
  player.lever[1] = tool.top + a * lerp(.24f, .08f, tool.down), player.lever[0] = tool.top + a * lerp(.40f, .31f, tool.down);
  player.leverEye = works ? heap : hero.p + f * 6 + U * 1.5f, player.leverOn = true, player.stowT = .4f;
}
static void drawRake(MB &b) {
  if (fabsf(gTime - tool.seen) > .1f || player.leverW < .3f) return;
  const vec3 a = norm(tool.top - tool.head), side = norm(cross(a, yawDir(hero.yaw))), neck = tool.head + a * .30f;
  b.X = mat4(), b.st = S(0xb08a54, M_WOOD, .6f), b.cyl(neck, tool.top, .014f, .014f, 8);
  b.st = S(0x2f7a48, M_PLAIN, .5f), b.cyl(neck - a * .04f, neck + a * .08f, .022f, .019f, 8);
  for (int i = 0; i < 9; i++) b.cyl(neck, tool.head + side * ((i - 4) * .062f), .007f, .005f, 5);
  b.cyl(lerp(neck, tool.head, .62f) - side * .155f, lerp(neck, tool.head, .62f) + side * .155f, .006f, .006f, 5);
}

// ---- cones at her turn in, at the inside and at the way out; what lies on the lawn in the fall ----
static const Spot LEAVES[] = {at(-10584, 2866), at(-10569, 2872), at(-10582, 2879), at(-10590, 2872), at(-10575, 2863)};
static void draw(Run *r, const Memory &m, MB &b, const Snap &, const View &v) {
  b.X = mat4();
  const Oval &O = gTown.oval;
  if (const vec3 g = onLand(SOD.at()); len(g - v.eye) < 160)  // rolls of grass on two pallets
    for (int i = 0; i < 2; i++) {
      const vec3 q = g + vec3{1.7f + 1.5f * i, 0, 1.4f - 1.2f * i};
      b.st = S(0x9a7a50, M_WOOD, .9f), b.box(q + vec3{0, .07f, 0}, {.6f, .06f, .5f});
      for (int k = 0; k < 9 - 3 * i; k++) {
        const int row = k < 4 ? 0 : k < 7 ? 1 : 2;
        const vec3 c = q + vec3{(row == 0 ? k - 1.5f : row == 1 ? k - 5.f : k - 7.5f) * .29f, .27f + row * .245f, 0};
        b.st = S(0x2b4220, M_CLOTH, 1), b.cyl(c - vec3{0, 0, .42f}, c + vec3{0, 0, .42f}, .14f, .14f, 14);
        b.st = S(0x5a4028, M_PLAIN, 1), b.cyl(c - vec3{0, 0, .425f}, c + vec3{0, 0, .425f}, .11f, .11f, 14);
      }
    }
  if (const vec3 g = onLand(COFFEE.at()); len(g - v.eye) < 160 && coffee.ok(m)) {  // a table, two urns, cups, a board
    b.X = mTrans(g + vec3{1.1f, 0, .4f}) * mQuat(qaxis({0, 1, 0}, -71 * PI / 180));
    b.st = S(0xe8e4da, M_PLAIN, .6f), b.box({0, .74f, 0}, {.75f, .02f, .32f});
    b.st = S(0x5a5e62, M_METAL, .5f);
    for (float x : {-.68f, .68f})
      for (float z : {-.26f, .26f}) b.cyl({x, 0, z}, {x, .73f, z}, .015f, .015f, 6);
    for (float x : {-.45f, -.1f}) b.st = S(0xb8bcc0, M_METAL, .25f), b.cyl({x, .76f, -.05f}, {x, 1.12f, -.05f}, .12f, .12f, 16), b.st = S(0x1a1a1c, M_PLAIN, .5f), b.cyl({x, 1.12f, -.05f}, {x, 1.17f, -.05f}, .09f, .05f, 12);
    b.st = S(0xf2efe6, M_PLAIN, .8f), b.cyl({.3f, .76f, 0}, {.3f, 1.02f, 0}, .04f, .045f, 12), b.cyl({.42f, .76f, .05f}, {.42f, .92f, .05f}, .04f, .045f, 12);
    b.st = S(0x23282a, M_PLAIN, .9f), b.box({1.35f, .45f, .1f}, {.03f, .42f, .27f});
    b.st = S(0x8a6238, M_WOOD, .8f), b.box({1.35f, .89f, .1f}, {.035f, .025f, .30f}), b.box({1.35f, .02f, .1f}, {.035f, .025f, .30f});
    b.st = S(0xd8d4c8, M_PLAIN, 1);
    for (int i = 0; i < 5; i++) b.box({1.315f, .74f - i * .12f, .1f + (i & 1) * .02f}, {.002f, .012f, .16f - .03f * (i % 3)});
    b.X = mat4();
  }
  if (r && O.on && (r->c == 2 || r->c == 3 || r->c == 7) && len(vec2{v.eye.x, v.eye.z} - O.place(0)) < 500) {
    const auto cone = [&](vec2 p) {
      const vec3 g{p.x, gTown.land(p.x, p.y), p.y};
      b.st = S(0xe8571c, M_PLAIN, .6f), b.box(g + vec3{0, .02f, 0}, {.19f, .02f, .19f}), b.cyl(g + vec3{0, .03f, 0}, g + vec3{0, .72f, 0}, .14f, .03f, 12);
      b.st = S(0xf2f0ea, M_PLAIN, .5f), b.cyl(g + vec3{0, .34f, 0}, g + vec3{0, .48f, 0}, .093f, .068f, 12);
    };
    for (int k = 0; k < 2; k++)
      for (int i = 0; i < 3; i++) {
        const Turn &t = turns()[k];
        const float s = i == 0 ? t.in : i == 1 ? t.mid : t.out;
        const vec2 w = O.wide(s);
        cone(O.place(s, i == 1 ? w.y + .5f : .45f - w.x));
      }
    if (const auto &q = O.pitwall; q.size() > 1)  // three before each end of the pit wall: it stands where a tired man cuts the corner
      for (int e = 0; e < 2; e++)
        for (int i = 1; i < 4; i++) {
          const vec2 a = e ? q.back() : q[0], d = a - (e ? q[q.size() - 2] : q[1]);
          cone(a + d * ((i * 2.2f - .8f) / std::max(.01f, len(d))));
        }
  }
  if (r && r->c == 7) drawRake(b);
  if (r && r->c == 7)
    for (int i = r->m.get("raked"); i < 5; i++) {
      const vec3 g = onLand(LEAVES[i].at());
      if (len(g - v.eye) > 90) continue;
      Rng q((uint32_t)(i * 71 + 5));
      for (int k = 0; k < 90; k++) {
        const float a = q.f() * 2 * PI, d = sqrtf(q.f()) * 1.15f;
        const unsigned c[] = {0xa8622a, 0xc48a2e, 0x8a4a22, 0xb87430};
        b.X = mTrans(g + vec3{cosf(a) * d, .03f + .16f * (1.15f - d), sinf(a) * d}) * mQuat(qaxis(norm(vec3{q.f() - .5f, .6f, q.f() - .5f}), q.f() * 3));
        b.st = S(c[k & 3], M_PLAIN, .9f), b.box({0, 0, 0}, {.07f, .006f, .05f});
      }
      b.X = mat4();
    }
}
static Step rake(int i, const char *task) {
  return hold(LEAVES[i], 3.5f, "rake", task).also([=](Run &, float dt) { raking(LEAVES[i].at(), dt); });
}
static Step raked(int n) {
  return until([=](Run &r, float) { return r.m.set("raked", n), true; });
}

static Step coat(int minutes) {  // in the dark: later, and the car whole and in the paint of what he has decided
  return until([=](Run &r, float dt) {
    if (r.t <= dt * 1.5f) r.still = 0;
    if (r.still == 0 && places.dipT < 0) {
      r.still = 1;
      places.dip([=] {
        if (!stories.run_) return;
        Run &r = *stories.run_;
        clockOn(minutes), r.still = 9;
        const int d = r.m.get("door");
        if (Vehicle *v = r.car(0)) Places::mend(*v), v->col = rgb(d == 1 ? GREEN : d == 2 ? YELLOW : d == 3 ? CREAM : PRIMER);
      });
    }
    return r.still == 9;
  });
}

// ---- once all is over: two cars on a lawn, and somebody who looks at his ----
static void lawn(Run &r) {
  if (len(flat(LAWN.at() - hero.p)) > 14) return;
  static const char *ADVICE[] = {"Cool tonight. It'll stick. Go early.", "The man in front of you is proud. Wait for it.", "Finish. I'm not welding on a Saturday.", "Brake before you're scared. That one's free every time.", "Earl says you should smile more in the car. I said nobody sees it.", "Your left front works too hard. So do you."};
  Vehicle *v = nullptr;
  float best = 12;
  for (auto &c : cars.v)
    if (c.on && !c.mission && c.s().cls == VC_CAR && c.gen == missions.gift.gen && len(c.p - hero.p) < best) best = len(c.p - hero.p), v = &c;
  if (hero.mode != PM_FOOT || !gDash.line.empty() || r.m.get("tip") == gEnv.day % 100000) return;
  if (len(flat(BESIDE.at() - hero.p)) > 4.5f) return;
  if (!r.ask(v && v->health < .97f ? "have her look at your car" : r.m.get("door") == 3 ? "have one of Rudy's coffees" : "ask how the track is")) return;
  r.m.set("tip", gEnv.day % 100000);
  if (v && v->health < .97f) Places::mend(*v), snd.play(SX_CLANK, .6f);
  else if (r.m.get("door") == 3) hero.hp = 1;
  r.say(HERS, ADVICE[gEnv.day % 6]);
}

static const Story S = {
    "oval", "LEFTS ONLY", "A dead race car, a man with a big lawn, and number 8, who is always in front.",
    {
        {"EARL", earl, LAWN, When().hours(8, 20),
         {{"Nice day for it. Whatever it is."},
          {"She's drying. Don't breathe on her.", at_(1, 5)},
          {"She has a name on her now. Look at that.", at_(6, 7)},
          {"Two cars and two rakes. I should have started this years ago.", over() && is("rake")},
          {"Two cars. My lawn has never been so popular.", over() && !is("rake")}}},
        {"DENISE", denise, INFIELD, When().hours(10, 20).week(30).if_(at_(2, 3) || at_(7, 7)), {{"Mind the oil."}, {"Still in one piece? Good. Friday's long.", at_(3, 3)}}},
        {"CORA", cora, SOD, When().hours(8, 18), {{"Grass. By the roll. It's quieter than cows."}, {"I sat on the bench on Friday. I cheered. It was all right.", is("door", 1)}, {"How's the grass at the track? They won't tell me.", after("name") && !is("door", 1)}}},
        {"RUDY", rudy, COFFEE, When().hours(7, 15), {{"Coffee's fresh. Fresh is a point of view."}, {"Somebody asked for the race car. Bought a muffin, too.", is("door", 3)}}},
        {"MAUDE", maude, at(-10600, 2790), When().hours(8, 18), {{"If it's stuck, I'm Maude."}, {"I pulled her truck out that night. She tipped in advice.", is("sent")}, {"I've still got that paper. 'I'll stay out of the ditch.'", is("maude")}}},
        {"DENISE", denise, BESIDE, When().hours(9, 20).if_(over() && !racing), {{"The nine sixteenths is mine. The rest is ours."}}},
    },
    {
        {0, VK_STOCK, FIELD, RUST, .5f, at_(0, 0)},
        {0, VK_STOCK, SPOT0, RUST, .5f, at_(1, 1)},
        {0, VK_STOCK, OWN, PRIMER, 1, at_(2, 2) && !racing},
        {0, VK_STOCK, OWN, GREEN, 1, at_(7, 7) && is("door", 1) && !racing},
        {0, VK_STOCK, OWN, YELLOW, 1, at_(7, 7) && is("door", 2) && !racing},
        {0, VK_STOCK, OWN, CREAM, 1, at_(7, 7) && is("door", 3) && !racing},
        {0, VK_STOCK, SPOT0, PRIMER, 1, at_(3, 5) && !racing},
        {0, VK_STOCK, SPOT0, GREEN, 1, is("door", 1) && !racing},
        {0, VK_STOCK, SPOT0, YELLOW, 1, is("door", 2) && !racing},
        {0, VK_STOCK, SPOT0, CREAM, 1, is("door", 3) && !racing},
        {1, VK_STOCK, EIGHTS, EIGHT, 1, (at_(2, 3) || at_(7, 7)) && !racing},
        {1, VK_PICKUP, ROAD, 0x17181b, 1, dark},
        {1, VK_STOCK, at(-10571.2f, 2887.7f, 313), EIGHT, 1, over() && !racing},
        {2, VK_PICKUP, at(-10569, 2866, 313), 0x5b7f9e, .8f},
        {3, VK_VAN, VAN, 0xb9a582, 1, coffee},
    },
    {
        {"tow", "ELEVEN YEARS OF GRASS", EARL, nullptr, When().hours(9, 17).dry(),
         {
             talk({{EARL, "You drive? I mean drive. Or do you mean you have a licence."},
                   {YOU, "I get around."},
                   {EARL, "There's a stock car in a field on Brigham Road. Hubert's. He says a dollar. I have the dollar."}}),
             ride(EARL, "Take Earl's pickup, or anything that pulls, and let him in"),
             drive(at(-11655, 4412), "The brown car in the field on Brigham Road").within(12).later(6, {{EARL, "Eleven years she's been standing there. Hubert's wife grows geraniums in her."}}),
             out(EARL),
             say({{EARL, "A groundhog had the back seat. There is no back seat. He made one."}, {EARL, "You pull, I steer. She's got no brakes, so if you stop short, I'm coming with you."}}),
             towHome(),
             talk({{EARL, "Would you look at that. She rolls. Mostly she rolls."}, {YOU, "What fell off?"}, {EARL, "We'll know when we need it."}}),
         },
         {{0, 1, "Pulled a man and his car home"}}, "Sold, for one dollar"},

        {"fell", "WHAT FELL OFF", EARL, "It's Earl. We're a wheel short. I noticed at breakfast.", When().days(1).hours(8, 18),
         {
             talk({{EARL, "I heard a clunk, a bang, and one I didn't like to mention."}, {YOU, "Where?"}, {EARL, "Behind us. You go slow and look in the ditch. At sixty you see nothing but ditch."}}),
             find(at(-10706, 3104), 110, CAN, "The bang was on the long straight. Search the ditch along Gideon Drive").help("Slow down, or walk. It is on the grass beside the road"),
             take(at(-10706, 3104), CAN, "the gas can", "The gas can from Earl's truck"),
             say({{EARL, "That's off my own truck. I blamed the car. Don't tell her."}}),
             find(at(-11112, 3718), 130, WHEEL, "The clunk was farther on, toward the field").help("Slow down, or walk. It is on the grass beside the road"),
             take(at(-11112, 3718), WHEEL, "the wheel", "The wheel"),
             find(at(-11566, 4240), 120, TOOLBOX, "And something went right at the start, not far from the field").help("Slow down, or walk. It is on the grass beside the road"),
             take(at(-11566, 4240), TOOLBOX, "the toolbox", "A red toolbox"),
             say({{YOU, "There's a name on this. D. Pinnegar."}, {EARL, "That's not mine. I'd remember a socket set like that. I'd have a photo of it."}}),
             leave(HEAP, TOOLBOX, "all of it", "Bring it all to Earl"),
             choose("Whose sockets are they?", {{"Keep them for D. Pinnegar", "box", 1}, {"Earl could use a set like that", "box", 0}}),
             talk({{EARL, "Pinnegar. Number 8. You'll meet her. Heaven help you, you'll meet her from behind.", is("box")},
                   {EARL, "You sure? Ah well. I'm old. I'll feel bad later.", !is("box")},
                   {EARL, "Give me a night. Then we go left."}}),
             coat(600),
         },
         {{60, 1, "Looked in every ditch"}}, "Complete. Some of it is hers"},

        {"line", "HER LINE", EARL, "Earl. She runs! I took her out to the speedway. There's somebody here you should follow.", When().days(1).week(30).hours(10, 18).dry(),
         {
             talk({{DENISE, "Is that Hubert's car? I thought the groundhog was driving it."},
                   {EARL, "Three laps behind you, Denise. That's all he asks."},
                   {DENISE, "He didn't ask. Fine. I put cones out. Turn at the first, touch the second, run out to the third."},
                   {DENISE, "Stay in my tracks, off my bumper, and don't be creative."}}),
             go(OWN, "Your car stands in the infield, number 1", 6),
             until(behind),
             say({{DENISE, "Hm. Now without me. The others do twenty in a race. You do twenty-four, then we talk."}}),
             until([](Run &r, float dt) { return alone(r, dt, WALL); }),
             say({{EARL, "Under twenty-four! In a flower bed!"}, {DENISE, "That's a lap. The others do twenty and a half. All night."}}).if_(!is("slow")),
             choose("More?", {{"I can find another two seconds", "more", 1}, {"That will do for today", "more", 0}}).if_(!is("slow")),
             until([](Run &r, float dt) { return r.m.set("slow", 0), alone(r, dt, MORE) && (r.m.get("slow") ? r.m.set("more", 0), r.m.set("slow", 0), true : true); }).if_(!is("slow") && is("more")),
             say({{EARL, "I had to look twice, and I was looking!"}, {DENISE, "Hm. HM."}}).if_(is("more")),
             until([](Run &r, float dt) {
               static bool dark_;
               if (r.t <= dt * 1.5f) dark_ = false;
               if (!dark_ && r.t > 2 && places.dipT < 0) {
                 dark_ = true;
                 places.dip([] {
                   if (!stories.run_) return;
                   still8(*stories.run_), park(*stories.run_, 1, EIGHTS), park(*stories.run_, 0, OWN), stories.run_->away[DENISE] = false;
                   player.toFoot(Player::freeNear(onLand(at(-13712, 5944).at()), gTown.lift(-13712, 5944) + 1), -PI / 2);
                   stories.run_->still = 9;
                 });
               }
               return r.still == 9;
             }),
             talk({{DENISE, "You braked before you were scared. I saw it. Don't tell anybody I said so.", is("more")},
                   {DENISE, "Friday, then. You'll start wherever they put you. Stay there till you know why.", !is("slow")},
                   {DENISE, "You're slow. But you're slow in the right place. That can be fixed.", is("slow")},
                   {EARL, "I'll have her at the shed every Friday. No rent. She's yours, I only feed her."}}),
         },
         {{100, 1, "Learned a line", -1, 0, 0, !is("more")}, {250, 2, "Learned a line, and then some", -1, 0, 0, is("more")}}, "Race on Fridays, May to September. Sign in at the shed, 5 to 9:30 PM",
         PITS},

        {"pit", "SIXTY SECONDS", DENISE, "Denise. Number 8. You have two hands? Come out to the track.",
         When().days(1).week(30).hours(10, 18).dry().if_(raced || winter).say("Race on a Friday first: sign in at the shed at the speedway, 5 to 9:30 PM"),
         {
             talk({{DENISE, "Podium. In a flower bed. I looked at the sheet twice.", raced && placed(1, 3)},
                   {DENISE, "You were in everybody's way out there. But politely.", raced && placed(4, 8)},
                   {DENISE, "You finished. Half of them don't. Don't let it go to your head.", raced && placed(9, 99)},
                   {DENISE, "No races till May. So I do the boring things. They win races, the boring things.", !raced},
                   {DENISE, "My cousin does my wheels, and he's getting married. Four wheels, sixty seconds."},
                   {DENISE, "Old one off, new one on. Hold the gun till it clicks, then let go. Past that you strip it, and I hear it."}}),
             until(wheels),
             say({{DENISE, "Under forty-five. I'm not saying anything. I'm just looking at the watch.", is("quick", 2)}, {DENISE, "He never once did that under seventy. Don't tell him before the cake.", least("quick", 1)}}),
             choose("There is the matter of a toolbox", {{"This yours? It has your name on it", "friend", 1, is("box")}, {"Say nothing, the lid says it", "friend", 0, is("box")}, {"Earl has your sockets", "friend", 1, !is("box")}, {"Nothing. It is a matter for Earl", "friend", 0, !is("box")}}),
             talk({{DENISE, "I lost that at the gate in 2019. I accused three people. I wrote one of them a letter.", is("box")},
                   {DENISE, "And you were going to tell me when?", is("box") && !is("friend")},
                   {DENISE, "Earl. Of course. I'll go and get it, and he'll make me eat something.", !is("box") && is("friend")},
                   {DENISE, "You look like a man with something on his mind. Keep it. I have wheels to check.", !is("box") && !is("friend")}}),
         },
         {{250, 5, "Four wheels and the truth", -1, 0, 0, is("friend")}, {250, 2, "Four wheels", -1, 0, 0, !is("friend")}}, "Hands"},

        {"lights", "NO LIGHTS", DENISE, "You up? It's Denise. I'm on Gideon Drive. I'm the dark bit.", When().days(1).hours(22, 3).dry(),
         {
             talk({{DENISE, "Alternator. It all went out, one after the other. Like a birthday cake."}, {DENISE, "She runs. She just doesn't see. I'm two kilometres from Earl's."}}).also(night),
             choose("What do you do?", {{"I go first. Stay on my lights", "sent", 0}, {"I'll call Maude, she has a truck", "sent", 1}}).also(night),
             say({{DENISE, "Not too close, not too far. And don't be creative."}}).if_(!is("sent")),
             drive(at(-11609, 4272), "Get your car on the road in front of her", -1).within(14).also(night).if_(!is("sent")),
             until(lights).if_(!is("sent")),
             talk({{DENISE, "Can I leave her here tonight? Earl won't mind."}, {YOU, "Earl will bring you a sandwich."}, {DENISE, "He's got room for two here. Funny. I never noticed."}}).if_(!is("sent")),
             say({{DENISE, "It's fine. Maude's on her way. That's what one does. Good night."}}).if_(is("sent")),
         },
         {{0, 5, "Lit somebody home", -1, 0, 0, !is("sent")}, {0, 0, "", -1, 0, 0, is("sent")}}, "Good night",
         at(-11626, 4277, 0)},

        {"name", "A NAME ON THE DOOR", EARL, "Earl here. Tires are two hundred each. We need somebody's name on that car.", When().days(1).hours(8, 13),
         {
             talk({{EARL, "Pride's free, but it doesn't grip. Four tires, eight hundred."}, {EARL, "Cora grows grass on Gideon Drive. Maude tows, just up the road. Rudy has the coffee van, Gideon at Tote Road."}, {EARL, "Listen first. Then ask. I always did it the other way round, and look at my lawn."}}),

             talk({{CORA, "Racing? I grow grass. I drive past that oval every day. All that noise, for a car."}, {CORA, "Eleven hectares, and in thirty years nobody's ever cheered."}}),
             choose("What do you say to Cora?", {{"It's good advertising", "cora", 0}, {"People should cheer for grass", "cora", 1}, {"They crash on it sometimes", "cora", 0}}),
             talk({{CORA, "They should, shouldn't they? Six hundred. And I want to hear it from the bench.", is("cora")}, {CORA, "Two-fifty, and mind my edges when you turn around.", !is("cora")}}),

             talk({{RUDY, "A race car. Fast people don't stop for coffee, that's the whole trouble with them."}, {RUDY, "I get six people on a Sunday. Four of them are lost."}}),
             choose("What do you say to Rudy?", {{"I'd drink a lot of it", "rudy", 0}, {"Lost people buy coffee", "rudy", 0}, {"I'll park her here on Sundays", "rudy", 1}}),
             talk({{RUDY, "Right by the menu board. Six hundred. Do I have six hundred? I do now.", is("rudy")}, {RUDY, "Two-fifty. And a muffin. The muffin's older than the offer.", !is("rudy")}}),

             talk({{MAUDE, "You know when people call me? Three in the morning. From a ditch. In good shoes."}, {MAUDE, "Racers are the worst. They think a ditch is something that happens to others."}}),
             choose("What do you say to Maude?", {{"That's good business", "maude", 0}, {"I'll stay out of the ditch", "maude", 1}, {"Is that a no?", "maude", 0}}),
             talk({{MAUDE, "Say it again and I'll write it down. Six hundred, and I'm keeping the paper.", is("maude")}, {MAUDE, "Two-fifty. You'll pay it back at three in the morning.", !is("maude")}}),

             choose("One car, one name. Whose?", {{"WOODHULL TURF, Cora, green", "door", 1}, {"MAUDE TOWS, yellow", "door", 2}, {"THIRD CUP COFFEE, Rudy, cream", "door", 3}}),
             go(HEAP, "Back to Earl's, and tell him the colour", 8),
             coat(180),
             say({{EARL, "Two coats, and some swearing."}}),
             talk({{EARL, "Now she's got a name on her. Now it matters if you finish."}}),
         },
         {{600, 2, "Somebody's name on the car", -1, 0, 0, (is("door", 1) && is("cora")) || (is("door", 2) && is("maude")) || (is("door", 3) && is("rudy"))},
          {250, 1, "Somebody's name on the car", -1, 0, 0, !((is("door", 1) && is("cora")) || (is("door", 2) && is("maude")) || (is("door", 3) && is("rudy")))}},
         "Still wet, don't touch"},

        {"egg", "THE EGG", DENISE, "Rained out. Come to Earl's. Bring a car. I've got the egg.", When().days(1).hours(9, 20).rain(),
         {
             talk({{DENISE, "Everybody thinks fast is feet. It's hands. Hands and an egg."},
                   {DENISE, "It sits on your dash. End of Tote Road, and back. Not three minutes each way."},
                   {YOU, "What if it breaks?"},
                   {DENISE, "I brought a dozen. I've met you."}}),
             drive(at(-9775, 3280), "Out to the end of Tote Road. Quick, and keep the egg", -1).within(10).smooth("THE EGG", "egg1").by(165, "late"),
             say({{DENISE, "Still an egg? Huh.", !is("egg1")}, {DENISE, "I heard that from here. There's another one in the door.", is("egg1")}}),
             drive(at(-10568, 2880), "And back to Earl's", -1).within(12).smooth("THE EGG", "egg2").by(165, "late"),
             talk({{DENISE, "Look at that. You drive like you've got something to lose.", !is("egg1") && !is("egg2") && !is("late")},
                   {DENISE, "Two eggs. And I could have walked it. Next time with some gas.", !is("egg1") && !is("egg2") && is("late")},
                   {DENISE, "One out of two. That's breakfast.", (is("egg1") && !is("egg2")) || (!is("egg1") && is("egg2"))},
                   {DENISE, "Well. Nobody goes hungry.", is("egg1") && is("egg2")},
                   {DENISE, "Next dry evening, then. You and me, six laps, nobody else in the way."}}),
             choose("And the loser?", {{"Rakes Earl's lawn", "bet", 1}, {"Cooks for Earl", "bet", 2}}),
             say({{DENISE, "Deal. He's got a lot of lawn.", is("bet", 1)}, {DENISE, "Deal. He likes gravy. I should warn you about the gravy.", is("bet", 2)}}),
         },
         {{150, 3, "Kept an egg whole", -1, 0, 0, !is("egg1") && !is("egg2")}, {80, 1, "Made breakfast", -1, 0, 0, is("egg1") || is("egg2")}}, "Sunny side up",
         BESIDE},

        {"second", "WHOEVER'S SECOND", DENISE, "It's dry. The track's empty till eight. Bring the helmet.", When().days(1).week(30).season(Env::SPRING).season(Env::SUMMER).season(Env::AUTUMN).hours(15, 19).dry(),
         {
             put(EARL, PITS),
             talk({{DENISE, "Earl does the flags. He brought his own hat."},
                   {EARL, "I've been the flag before. In seventy-six. The real one had a cold."},
                   {DENISE, "You were ahead of me on Friday. I've thought about nothing else.", {[](const Memory &) { return speedway.ahead8 == 1; }}},
                   {DENISE, "Six laps. Same cones. I won't lift, and don't you dare lift either."}}),
             until(duel),
             talk({{DENISE, "I saw your bumper all night. It has a dent in it shaped like a duck.", is("won")},
                   {DENISE, "You were good. You were really good. The rake's behind the pickup.", !is("won") && !is("wall") && is("bet", 1)},
                   {DENISE, "You were good. You were really good. Earl likes gravy.", !is("won") && !is("wall") && is("bet", 2)},
                   {DENISE, "The wall was second. You were third. It was a good wall, though.", !is("won") && is("wall")},
                   {EARL, "I've had this lawn since 1981 and nobody ever bet on it.", is("bet", 1)}, {EARL, "Nobody's cooked for me since 1998. I'm not picky. I'm hungry.", is("bet", 2)}}),
             put(DENISE, BESIDE), put(EARL, LAWN),
             go(at(-10570, 2882), "Back to Earl's. A bet is a bet", 14),

             rake(0, "Rake Earl's lawn, by the drive").if_(!is("won") && is("bet", 1)), raked(1).if_(!is("won") && is("bet", 1)),
             rake(1, "The next heap").if_(!is("won") && is("bet", 1)), raked(2).if_(!is("won") && is("bet", 1)),
             rake(2, "The next heap. He is pointing at it").if_(!is("won") && is("bet", 1)), raked(3).if_(!is("won") && is("bet", 1)),
             say({{EARL, "Lovely. And under the tree of the neighbour. He won't mind."}}).if_(!is("won") && is("bet", 1)),
             rake(3, "By the house").if_(!is("won") && is("bet", 1)), raked(4).if_(!is("won") && is("bet", 1)),
             rake(4, "The last one").if_(!is("won") && is("bet", 1)), raked(5).if_(!is("won") && is("bet", 1)),

             put(RUDY, COFFEE).if_(!is("won") && is("bet", 2)),
             go(at(-10047, 2468), "You can't cook. Rudy can. His van, Gideon at Tote Road", 4).if_(!is("won") && is("bet", 2)),
             take(at(-10047, 2468), BAG, "Earl's supper", "Supper for three, in a bag").if_(!is("won") && is("bet", 2)),
             say({{RUDY, "I don't do suppers. I did three."}}).if_(!is("won") && is("bet", 2)),
             give(EARL, "supper", "Bring it to Earl while it is warm").if_(!is("won") && is("bet", 2)),
             say({{EARL, "Did you make this?"}, {YOU, "I drove it."}, {EARL, "Best I ever had."}}).if_(!is("won") && is("bet", 2)),

             talk({{DENISE, "A bet is a bet. Give me that rake. Not a word."}}).if_(is("won") && is("bet", 1)),
             talk({{DENISE, "A bet is a bet. It's gravy. There's something under the gravy. Not a word."}}).if_(is("won") && is("bet", 2)),
             choose("She is paying up", {{"Give me the other rake", "rake", 1, is("bet", 1)}, {"You missed a spot", "rake", 0, is("bet", 1)}, {"I'll do the dishes", "rake", 1, is("bet", 2)}, {"Is there more gravy?", "rake", 0, is("bet", 2)}}).if_(is("won")),
             say({{DENISE, "You know you don't have to."}, {YOU, "I know."}}).if_(is("won") && is("rake")),
             say({{DENISE, "That's a shadow. ...Fine. That's a leaf."}}).if_(is("won") && !is("rake") && is("bet", 1)),
             say({{DENISE, "There is always more gravy. That's the trouble with it."}}).if_(is("won") && !is("rake") && is("bet", 2)),
             rake(0, "Rake with her, by the drive").if_(is("won") && is("rake") && is("bet", 1)), raked(1).if_(is("won") && is("rake") && is("bet", 1)),
             rake(1, "And the next heap").if_(is("won") && is("rake") && is("bet", 1)), raked(2).if_(is("won") && is("rake") && is("bet", 1)),
             pass(60, "The lawn has never looked like this").if_(is("bet", 1)),
             pass(60, "Earl has seconds").if_(is("bet", 2)),
             raked(5),
             talk({{DENISE, "They're selling my shop. I need room for one car, and somebody who can hold a wheel."},
                   {EARL, "There's room. It's very tidy."},
                   {DENISE, "Fridays I'll put you in the wall if you're slow. The other six days..."},
                   {YOU, "The other six days we share the sockets."},
                   {DENISE, "Don't be creative."}}),
         },
         {{500, 5, "Made room for number 8"}}, "Two cars, one set of sockets",
         INFIELD},
    },
    lawn,
    {{at(-6793.6f, 2618.6f), 30, is("door", 2)}},
    draw,
};
static Add add(S);
}  // namespace oval
}  // namespace tale
// The paint of his own race car once Earl brings it to the shed on race nights, -1: he has none.
static int crewPaint() {
  if (!Stories::on()) return -1;
  for (size_t i = 0; i < Stories::book().size() && i < stories.all_.size(); i++)
    if (Stories::book()[i] == &tale::oval::S) {
      const tale::Memory &m = stories.all_[i].m;
      return m.n < 3 ? -1 : m.get("door") && m.n > 5 ? STOCK_RENT + 2 + m.get("door") : STOCK_RENT + 2;
    }
  return -1;
}
