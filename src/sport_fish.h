// ============================================================================
//  FISHING, a part of 11i. SPORTS
//     From the bank of the Thames and of Fanshawe Lake. Throw it out, strike
//     when it really goes under, then give and take: a line that is too tight
//     breaks, one that is slack comes back empty. Against somebody it is the
//     biggest one in four minutes. Everything goes back into the water.
// ============================================================================

struct Fishing : Sport {
  struct Kind {
    const char *name;
    float lo, hi, pull;   // kilograms, how hard it fights
    int water;            // 1 river, 2 lake
    float day, dusk, night;  // how likely, by the hour
    unsigned back, side;
    float deep;           // height of the body as a share of its length
  };
  static const std::vector<Kind> &kinds() {
    static const std::vector<Kind> K = {
        {"smallmouth bass", .3f, 2.4f, .80f, 3, 3, 5, 1, 0x4a4a2a, 0x9a8a50, .30f}, {"rock bass", .1f, .45f, .35f, 3, 4, 3, 1, 0x4a4030, 0x8a7848, .40f},
        {"walleye", .5f, 3.8f, .62f, 3, 1, 5, 4, 0x4a4424, 0xa89850, .22f},        {"northern pike", .9f, 7.5f, .92f, 3, 1.4f, 1.6f, .3f, 0x2f4024, 0x7a8a4a, .17f},
        {"common carp", 1.8f, 11.f, .88f, 3, 2.2f, 1.6f, 2, 0x5a4424, 0xa88444, .33f},     {"channel catfish", .7f, 6.f, .74f, 1, .6f, 2, 5, 0x2e3236, 0x7a8084, .22f},
        {"crappie", .1f, .7f, .28f, 2, 3, 4, 1, 0x3a4038, 0xa8b0a8, .42f},          {"yellow perch", .08f, .4f, .25f, 2, 3, 2, .4f, 0x54502a, 0xc0a040, .30f}};
    return K;
  }
  int sort() const override { return FISH; }
  const std::vector<Rival> *rivals() const override { return &ladder(); }
  const char *where() const override { return "I'm down by the water."; }
  bool season() const override { return open(); }
  static const std::vector<Rival> &ladder() {
    static const std::vector<Rival> all = {
        {"EARL", "Got a spare rod in the truck. Biggest fish before my thermos is empty.", "And with my rod, too.", "They know my boots by now.", .15f, 311, false},
        {"BEV", "I tie my own flies. This one's cat hair. Don't tell the cat.", "Beginner's worm. I'll never live it down.", "It's the cat hair. Every time.", .5f, 322, true},
        {"DOC", "Retired Tuesday. Been here since. Biggest one buys breakfast.", "Next week. I know a deeper spot.", "Patience, my friend. It is a treatment.", .9f, 333, false}};
    return all;
  }
  struct Bank {
    const char *name;
    float x, z, yaw;  // where one stands, and the way the water lies
    int water;
  };
  static const std::vector<Bank> &banks();  // sports_all.h
  static constexpr float LASTS = 240, ROD = 2.0f;
  enum { READY, BACK, FLIES, WAITS, FIGHT, HOLDS } st = READY;
  int spot = -1, foe = 0;
  bool match = false, here = false;
  float t = 0, left = 0, power = 0, over_ = -1;
  vec3 stand, lure, lv, tip;
  float yaw = 0, aim = 0;
  // the one on the hook
  int kind = -1;
  float kg = 0, dist = 0, side = 0, sway = 0, tired = 0, tight = 0, hot = 0, slack = 0, runT = 0, way = 1, biteT = 0, realT = 0, dipT = 9, reel = 0;
  bool real = false;
  float mine = 0, theirs = 0, theirT = 0;
  int mineK = -1, caught = 0;
  int look = -1;
  Rng r{(uint32_t)time(nullptr) * 9u + 2};

  static bool open() { return gEnv.season != Env::WINTER && gEnv.snow < .2f; }
  static bool wet(vec2 p) { return gTown.wet(p.x, p.y); }
  vec3 f() const { return yawDir(yaw + aim); }
  static vec3 other(const Bank &k) {
    const vec3 F = yawDir(k.yaw);
    return vec3{k.x, 0, k.z} - vec3{-F.z, 0, F.x} * 6.f - F * .6f;
  }  // where he stands, six metres along the bank
  void idle(float dt) override {
    here = false;
    (void)dt;
    foe = sports.facing(FISH, ladder());
    int n = -1;
    float best = 70;
    for (size_t i = 0; i < banks().size(); i++)
      if (const float d = len(vec2{hero.p.x - banks()[i].x, hero.p.z - banks()[i].z}); d < best) best = d, n = (int)i;
    if (n < 0) return void(spot = -1);
    const Bank &k = banks()[(size_t)n];
    if (!open() || (gEnv.hour < 5 && gEnv.hour > 1)) {
      spot = -1;
      if (best < 5 && Sports::free() && !open()) gDash.hint("A good spot, once the ice is out", .2f);
      return;
    }
    if (spot != n || look < 0) {
      spot = n;
      Look l = Sports::person(ladder()[(size_t)foe].seed, ladder()[(size_t)foe].fem);
      l.hatT = 3, l.hat = rgb(0x6a6040), l.wear = (l.wear & ~WR_SHORTS) | WR_VEST * 0;
      if (foe == 2) l.age = .9f, l.hair = rgb(0xc8c4bc);
      look = sports.cast(l);
    }
    here = true, sports.busy = this;
    if (!Sports::free() || (best > 5 && len(flat(hero.p) - flat(other(k))) > 3.5f)) return;  // whoever is to be asked is walked up to
    const bool own = sports.champion(FISH, ladder());
    if (!Sports::alone()) return;
    if (!sports.ask(own && sports.again(FISH) > gEnv.day ? std::string("cast a line beside ") + ladder()[(size_t)foe].who : std::string("fish against ") + ladder()[(size_t)foe].who + ", the biggest one in four minutes")) return;
    (void)k;
    places.dip([this] {
      if (hero.mode != PM_FOOT || spot < 0) return sports.settleBack();
      const Bank &k = banks()[(size_t)spot];
      match = true, over_ = -1, left = LASTS, mine = theirs = 0, mineK = -1, caught = 0;
      theirT = r.r(25, 60), yaw = k.yaw, aim = 0, st = READY, kind = -1, t = 0;
      stand = onLand({k.x, gTown.lift(k.x, k.z) + 1, k.z});
      sports.begin(this);
      mcam.yaw = yaw;
      put();
      gDash.talk(ladder()[(size_t)foe].who, ladder()[(size_t)foe].hello);
      gDash.hint("Hold [SPACE] to draw back, let go to cast. When the float goes right under, strike with [SPACE]", 9);
    });
  }
  void put() { hero.p = stand, hero.v = {0, 0, 0}, hero.yaw = wrapPi(yaw + aim); }
  float level() const { return waterY(lure.x, lure.z); }
  void choose() {
    const float h = gEnv.hour, dusk = std::max(expf(-sq(h - 6.5f) / 3), expf(-sq(h - 20) / 3)), night = h > 21.5f || h < 5 ? 1.f : 0.f, day = std::max(0.f, 1 - dusk - night);
    const int w = banks()[(size_t)spot].water;
    float sum = 0;
    const auto weight = [&](const Kind &k) { return k.water & w ? k.day * day + k.dusk * dusk + k.night * night : 0.f; };
    for (auto &k : kinds()) sum += weight(k);
    float x = r.f() * sum;
    kind = 0;
    for (size_t i = 0; i < kinds().size(); i++)
      if ((x -= weight(kinds()[i])) < 0) {
        kind = (int)i;
        break;
      }
    const float far_ = sat(len(flat(lure - stand)) / 24), big = powf(r.f(), lerp(3.2f, 1.6f, far_));  // the big ones stand further out
    kg = lerp(kinds()[(size_t)kind].lo, kinds()[(size_t)kind].hi, big);
  }
  static float sq(float a) { return a * a; }
  void bites() {
    biteT = r.r(4, 13) * (gEnv.rain > .1f && gEnv.rain < .6f ? .65f : 1) * (gEnv.hour > 11 && gEnv.hour < 16 ? 1.3f : 1);
    real = false, dipT = 9;
  }
  void lose(const char *why) {
    gDash.hint(why, 2.4f);
    st = READY, t = 0, kind = -1, reel = 0;
  }
  void play(const Input &in, float dt) override {
    t += dt;
    const bool a = in.down[K_OLLIE] || in.down[K_FIRE], hit = in.hit[K_OLLIE] || in.hit[K_FIRE];
    const float x = in.across();
    if (over_ < 0) left -= dt;
    if (over_ < 0 && (theirT -= dt) < 0) {
      const float k = ladder()[(size_t)foe].skill;
      theirT = r.r(35, 80) * lerp(1.25f, .8f, k);
      const Kind &q = kinds()[(size_t)r.i((int)kinds().size())];
      if (q.water & banks()[(size_t)spot].water) {
        const float w = lerp(q.lo, q.hi, powf(r.f(), lerp(3.4f, 1.9f, k)));
        gDash.talk(ladder()[(size_t)foe].who, fmt(w > theirs ? "Look at that. %.1f kilos of %s." : "Small one. %.1f. Back you go, %s.", w, q.name), 2.6f);
        theirs = std::max(theirs, w);
      }
    }
    dipT += dt;
    reel = damp(reel, 0, 6, dt);
    switch (st) {
      case READY:
        aim = clampf(aim + x * .8f * dt, -.75f, .75f);
        if (hit && t > .25f && over_ < 0) st = BACK, power = 0, t = 0;
        break;
      case BACK:
        aim = clampf(aim + x * .6f * dt, -.75f, .75f);
        power = .5f - .5f * cosf(std::min(t, 6.f) * 2.6f);
        if (!a) {
          st = FLIES, t = 0;
          lure = tip;
          const float v = lerp(6.f, 17.f, power);
          lv = f() * (v * .82f) + vec3{0, v * .56f, 0};
          snd.play(SX_WHOOSH, .25f, 0, 1.5f);
        }
        break;
      case FLIES:
        if (t < .16f) {
          lure = tip;
          break;
        }
        lv.y -= 9.8f * dt, lv = lv * (1 - .16f * dt), lure += lv * dt;
        if (wet({lure.x, lure.z}) && lure.y < level() + .02f) {
          lure.y = level();
          fx.splash(lure, .18f), snd.at(SX_SPLASH, lure, .25f, 1.9f);
          st = WAITS, t = 0, bites();
        } else if (lure.y < W.ground(lure.x, lure.z, lure.y + .5f).y || t > 5)
          lose("That one landed in the grass");
        break;
      case WAITS: {
        lure.y = level();
        const vec3 d = flat(stand - lure);
        if (a && t > .4f && !real) lure += norm(d) * (.9f * dt), reel = 1;  // a little life in it
        if (len(d) < 3.2f || !wet({lure.x, lure.z})) {
          lose("Reeled in empty");
          break;
        }
        if ((biteT -= dt * (reel > .3f ? 1.25f : 1)) < 0 && !real) {
          if (r.chance(.45f)) dipT = 0, biteT = r.r(.7f, 2.6f), snd.at(SX_DROP, lure, .12f, 1.8f);  // only a nibble
          else real = true, realT = 0, dipT = 0, choose(), snd.at(SX_SPLASH, lure, .22f, 1.5f), fx.ripple(lure.x, lure.z);
        }
        if (real && (realT += dt) > .85f) real = false, bites(), gDash.hint("It has had your bait and left", 2);
        if (hit) {
          if (real) {
            st = FIGHT, t = 0, dist = len(d), sway = 0, tired = 0, tight = .45f, hot = slack = 0, runT = 0, side = 0;
            snd.play(SX_SWING, .3f, 0, 1.3f);
            gDash.hint("Hold [SPACE] to reel, ease off when it runs. Lean the rod against it with [A] [D]", 5);
          } else if (dipT < .5f)
            bites(), gDash.hint("Too soon. That was only a nibble", 1.8f);
        }
        break;
      }
      case FIGHT: {
        const Kind &k = kinds()[(size_t)kind];
        const float force = k.pull * lerp(.62f, 1.05f, sat(kg / 5)) * (1 - .72f * tired);
        if ((runT -= dt) < 0) runT = r.r(.8f, 2.4f), way = r.chance(.6f) ? -way : way, sway = r.r(.35f, 1.f);
        const float pulls = force * (.45f + .75f * sway), against = -x * way;
        tired = std::min(1.f, tired + dt * (.018f + .045f * sat(against) + (a ? .018f : 0)) / lerp(.5f, 1.8f, sat(kg / 6)));
        const float want = pulls + (a ? .34f : -.10f) - .16f * sat(against) + .16f * sat(-against);
        tight = damp(tight, std::max(0.f, want), 3.2f, dt);
        if (a) dist -= std::max(.1f, 1.7f - 1.5f * pulls) * dt, reel = 1;
        else dist += std::max(0.f, pulls - .28f) * 2.1f * dt;
        side = clampf(side + way * (.25f + .6f * sway) * (1 - .6f * tired) * dt * 3 / std::max(4.f, dist), -.8f, .8f);
        const vec3 q = stand + yawDir(yaw + aim + side) * dist;
        if (wet({q.x, q.z})) lure = q;
        else side *= 1 - 2 * dt, lure = damp(lure, stand + yawDir(yaw + aim + side) * dist, 3, dt);
        lure.y = level() - .12f;
        if (r.chance(dt * (1 + 6 * sway * force))) fx.splash({lure.x, level(), lure.z}, .10f + .22f * sat(kg / 5) * sway), snd.at(SX_SPLASH, lure, .10f + .25f * sat(kg / 4), 1.3f);
        if (a && fmodf(t, .11f) < dt) snd.play(SX_CLICK, .10f, 0, 2.1f);
        if (!a && pulls > .35f && fmodf(t, .06f) < dt) snd.play(SX_CLICK, .14f, 0, 2.6f);
        hot = tight > 1 ? hot + dt : std::max(0.f, hot - dt), slack = tight < .10f ? slack + dt : 0;
        if (hot > .45f) {
          snd.play(SX_CLANK, .3f, 0, 2.4f);
          lose(kg > 4 ? "Snap. That was a big one" : "Snap. Too tight");
        } else if (slack > 1.3f || dist > 46)
          lose(dist > 46 ? "All the line is out. Gone" : "The line went slack, and it shook itself off");
        else if (dist < 3.4f) {
          st = HOLDS, t = 0, caught++;
          snd.play(SX_CHEER, .25f);
          const bool best = kg > mine;
          if (best) mine = kg, mineK = kind;
          if (stamps.live) stamps.book.fish++, stamps.earn(Stamps::FISH);
          int &b = sports.best(FISH);
          const int g = (int)lroundf(kg * 1000);
          gDash.say(fmt("%.2f KG", kg), std::string("A ") + k.name + (g > b && b ? ". Your biggest ever" : best ? ". Your best today" : ""), 0x7af08a, 3);
          b = std::max(b, g);
        }
        break;
      }
      case HOLDS:
        if (t > 3.6f || (hit && t > 1)) {
          st = READY, t = 0, kind = -1;
          const vec3 p = stand + yawDir(yaw) * 3.4f;
          snd.at(SX_SPLASH, p, .3f, 1.2f);
          if (wet({p.x, p.z})) fx.splash({p.x, waterY(p.x, p.z), p.z}, .3f);
        }
    }
    put();
    if (over_ < 0 && left <= 0 && st != FIGHT && st != HOLDS) over_ = 0;
    if (over_ >= 0 && (over_ += dt) > .8f) {
      over_ = -1e9f;
      const bool win = mine > theirs;
      if (mine > 0 || theirs > 0) sports.settle(FISH, ladder(), foe, win, fmt("%.1f : %.1f kg", mine, theirs), "THE WOODEN SPOON BAIT");
      else {
        sports.settleBack();
        gDash.say("NOTHING", "Neither of you. Your money comes back", 0xe8e4da, 3);
      }
      gone();
    }
    if (in.hit[K_ENTER] && over_ == -1) {
      sports.pot = 0;
      gone();
    }
  }
  void gone() {
    sports.away([this] { if (match) leave(), sports.end(hero.p, hero.yaw); });
  }
  void leave() override { match = false, spot = -1, look = -1, st = READY; }

  // ---- how it looks ----
  struct Way {
    vec3 d;  // the rod points there
    float bend = 0;
  };
  Way rod() const {
    const vec3 F = f(), U{0, 1, 0}, R_ = cross(F, U);
    if (st == BACK) return {norm(lerp(F * .8f + U * .55f, U * .9f - F * .55f, smooth(0, .3f, t))), .06f};
    if (st == FLIES) return {norm(lerp(lerp(U * .9f - F * .55f, F + U * .15f, smooth(0, .16f, t)), F * .85f + U * .45f, smooth(.3f, 1, t))), .25f * sinf(PI * sat(t / .3f))};
    if (st == FIGHT) {
      const float lean = -way * .0f + leaned;
      return {norm(F * .75f + U * lerp(.55f, .95f, sat(tight)) + R_ * (lean * .55f)), .15f + .62f * sat(tight)};
    }
    if (st == HOLDS) return {norm(F * .5f + U * .8f + R_ * .35f), 0};
    return {norm(F * .85f + U * (.45f + .1f * sat(1 - dipT * 3))), .02f};
  }
  float leaned = 0;
  Skel angler(vec3 p, float yaw_, const Look &l, const Way &w, bool holds, float crank, vec3 *a, vec3 *b) const {
    const vec3 F = yawDir(yaw_), U{0, 1, 0}, R_ = cross(F, U);
    Move m;
    m.crouch = holds ? 0 : .06f + .20f * w.bend;
    BodyIn in = moveBody({0, 0, 0}, yaw_, m, l, gTime);
    in.spine = norm(in.spine - F * (.22f * w.bend) + R_ * (.10f * dot(w.d, R_)));
    if (holds) {  // both hands under it, the rod leans on him
      for (int q = 0; q < 2; q++) reachTo(in, q, in.pelvis + F * .40f + U * .26f + R_ * (q ? .17f : -.17f), -U * .8f + R_ * (q ? .6f : -.6f), 1, U * .08f);
      in.look = norm(F - U * .35f);
    } else {
      const vec3 h = in.pelvis + F * .30f + U * (.20f + .10f * std::max(0.f, w.d.y)) + R_ * .10f;
      reachTo(in, 1, h, -U * .7f + R_ * .6f - F * .3f, 1);
      gripAlong(in, 1, w.d);
      const vec3 c = h + w.d * .10f - U * .05f - R_ * .07f;
      const float k = gTime * 11;
      reachTo(in, 0, c + (F * cosf(k) + U * sinf(k)) * (.035f * crank), -U * .7f - R_ * .7f, 1, R_ * .09f);
    }
    Skel s = sized(solveBody(in), {0, 0, 0}, l.scale);
    for (vec3 &j : s.j) j += p;
    const vec3 g = holds ? p + F * .28f + R_ * .48f + U * .12f : Sports::grip(s, 1);
    *a = g, *b = g + w.d * ROD - U * (ROD * .42f * w.bend) + flat(w.d) * (ROD * .16f * w.bend);
    return s;
  }
  Skel body() const override {
    vec3 a, b;
    return angler(stand, yaw + aim, player.look, rod(), st == HOLDS, reel, &a, &b);
  }
  vec3 theirFloat;
  void frame(SportFrame &g) override {
    if (spot < 0) return;
    const Bank &k = banks()[(size_t)spot];
    const vec3 F = yawDir(k.yaw), R_{-F.z, 0, F.x};
    if (match) {
      leaned = damp(leaned, st == FIGHT ? -way * .8f : 0, 4, DT);
      SportMan &m = g.man[g.n++];
      m.look = -1, m.kit = SportMan::ROD, m.n = {1, 0, 0};
      m.sk = angler(stand, yaw + aim, player.look, rod(), st == HOLDS, reel, &m.a, &m.b);
      tip = m.b;
      g.p = lure, g.ball = 4, g.up = {0, 1, 0};
      if (st == READY || st == BACK || (st == FLIES && t < .16f)) g.p = lure = tip - vec3{0, .45f, 0};
      if (st == WAITS) {
        const float d = real ? .16f : dipT < .45f ? .05f * sinf(PI * dipT / .45f) : 0;
        g.p.y = level() - d + .012f * sinf(gTime * 2.2f);
      }
      if (st == HOLDS && kind >= 0) {
        const float L = size();
        g.ball = 5, g.turn = (float)kind, g.p = m.sk.j[J_HAL] * .5f + m.sk.j[J_HAR] * .5f + vec3{0, .085f, 0}, g.up = R_ * -L;
      }
    }
    vec3 p = other(k);
    p.y = gTown.lift(p.x, p.z) + CURB;
    SportMan &m = g.man[g.n++];
    m.look = (int16_t)look, m.kit = SportMan::ROD, m.n = {0, 0, 0};
    const float u = fmodf(gTime, 23) / 23;
    Way w{norm(F * .85f + vec3{0, .42f + .05f * sinf(gTime * .7f), 0}), .03f};
    m.sk = angler(p, k.yaw, sports.looks[look], w, false, u > .8f, &m.a, &m.b);
  }
  float size() const {  // metres, from the weight
    const Kind &k = kinds()[(size_t)std::max(0, kind)];
    return clampf(powf(kg / (118 * k.deep * k.deep), 1 / 3.f) * 1.05f, .16f, 1.15f);
  }
  static float thin(vec3 p, float) { return .0012f + .00022f * len(p - player.camEye); }  // a line is seen by its glint, further than it is thick
  static void draw(MB &m, const SportMan &q, float d) {
    if (!(q.kit & SportMan::ROD)) return;
    // the rod: straight at the hand, its curve grows to the tip
    const vec3 F = norm(q.b - q.a);
    vec3 d0 = norm(F + vec3{0, .001f, 0});
    const float L = ROD, chord = len(q.b - q.a), drop = std::max(0.f, L - chord);
    d0 = norm(q.b - q.a + vec3{0, drop * 1.6f + (q.n.x > .5f ? 0.f : 0.f), 0});
    vec3 was = q.a - d0 * .32f;
    m.st = S(0x9a7850, M_PLAIN, .8f);
    m.cyl(was, q.a + d0 * .22f, .014f, .012f, 8);
    m.st = S(0x26282c, M_METAL, .35f, 0, .5f);
    const vec3 rl = q.a + d0 * .10f - vec3{0, .055f, 0}, sd = norm(cross(d0, vec3{0, 1, 0}));
    m.cyl(rl - sd * .022f, rl + sd * .022f, .030f, .030f, 10);
    m.cyl(q.a + d0 * .10f, rl, .006f, .006f, 5, false);
    m.st = S(0x2c3a30, M_PLAIN, .3f);
    vec3 p0 = q.a + d0 * .22f;
    const vec3 c = q.a + d0 * (chord * .62f);
    for (int i = 1; i <= 8; i++) {
      const float t = i / 8.f, s = 1 - t;
      const vec3 a = q.a + d0 * .22f, p = a * (s * s) + c * (2 * s * t) + q.b * (t * t);
      m.cyl(p0, p, lerp(.0085f, .0042f, (i - 1) / 8.f), lerp(.0085f, .0042f, t), 5, false);
      p0 = p;
    }
    if (d > 45) return;
    m.st = S(0xd8dce0, M_PLAIN, .4f);
    if (q.n.x > .5f && (Sports::ballKind == 4)) {
      const vec3 e = Sports::ballAt;
      const float sag = std::min(1.2f, len(e - q.b) * .05f) * sat(1.2f - drop * 4);
      vec3 w = q.b;
      for (int i = 1; i <= 12; i++) {
        const float t = i / 12.f;
        const vec3 p = lerp(q.b, e, t) - vec3{0, 4 * sag * t * (1 - t), 0};
        m.cyl(w, p, thin(w, d), thin(p, d), 3, false);
        w = p;
      }
    } else if (q.n.x < .5f) {  // his hangs in the water before him
      const vec3 o = q.b + flat(F) * 4.5f, e{o.x, waterY(o.x, o.z), o.z};
      if (gTown.wet(e.x, e.z)) m.cyl(q.b, e, .003f, .003f, 3, false);
    }
  }
  static void fish(MB &m, vec3 p, vec3 along, int kind) {
    const Kind &k = kinds()[(size_t)std::max(0, std::min((int)kinds().size() - 1, kind))];
    const float L = len(along), H = L * k.deep * .5f;
    const vec3 x = along / L, U{0, 1, 0}, z = cross(x, U);
    m.X = ::frame(x, U, z, p);
    const vec3 back = rgb(k.back), side = rgb(k.side), belly{.82f, .80f, .70f};
    static const float at[] = {-.46f, -.38f, -.25f, -.08f, .10f, .27f, .38f, .46f, .50f}, w[] = {.16f, .26f, .55f, .90f, 1, .88f, .66f, .38f, .10f};
    std::vector<Ring> g;
    for (int i = 0; i < 9; i++) g.push_back({{at[i] * L, 0, 0}, {0, 0, H * w[i] * .46f}, {0, H * w[i], 0}, side, M_PLAIN, .28f});
    m.st = S(side, M_PLAIN, .28f);
    m.loft(g.data(), (int)g.size(), 12);
    m.st = S(back, M_PLAIN, .35f);
    m.ball({.06f * L, H * .42f, 0}, {L * .34f, H * .60f, H * .36f}, 12, 7);
    m.st = S(belly, M_PLAIN, .3f);
    m.ball({.08f * L, -H * .46f, 0}, {L * .30f, H * .56f, H * .34f}, 12, 7);
    m.st = S(back * .8f, M_PLAIN, .5f);
    const auto fin = [&](vec3 a, vec3 b, vec3 c, vec3 d) { m.quad(a, b, c, d), m.quad(d, c, b, a); };
    fin({-.44f * L, 0, 0}, {-.62f * L, -H * .95f, 0}, {-.55f * L, 0, 0}, {-.62f * L, H * .95f, 0});
    fin({-.16f * L, H * .8f, 0}, {.16f * L, H * .9f, 0}, {.08f * L, H * 1.5f, 0}, {-.14f * L, H * 1.25f, 0});
    fin({-.24f * L, -H * .5f, 0}, {-.20f * L, -H * 1.15f, 0}, {-.10f * L, -H * 1.05f, 0}, {-.06f * L, -H * .75f, 0});
    for (float s : {-1.f, 1.f}) {
      m.st = S(0xe0c860, M_PLAIN, .2f);
      m.ball({.40f * L, H * .22f, s * H * .22f}, {.018f * L + .003f, .018f * L + .003f, .004f}, 8, 5);
      m.st = S(0x101010, M_PLAIN, .1f);
      m.ball({.40f * L, H * .22f, s * (H * .22f + .003f)}, {.009f * L + .002f, .009f * L + .002f, .004f}, 6, 4);
    }
    m.X = mat4();
  }
  vec3 eye, at;
  bool view(View &v, float, float, int mode, const Snap &s) override {
    const float dt = sports.since(s), D = mode == 1 ? 6.f : mode == 2 ? 2.4f : 3.7f;
    const vec3 F = yawDir(s.heading), R_{-F.z, 0, F.x};
    vec3 e = s.pos - F * D + R_ * .9f + vec3{0, 1.35f + D * .22f, 0}, a = s.pos + F * 9.f + vec3{0, .2f, 0};
    if (st == WAITS || st == FIGHT) a = lerp(s.pos + vec3{0, .9f, 0} + F * 3.f, lure, .55f);
    if (st == HOLDS) e = s.pos + F * 2.0f + R_ * .9f + vec3{0, 1.45f, 0}, a = s.pos + vec3{0, 1.15f, 0};
    e.y = std::max(e.y, gTown.lift(e.x, e.z) + .8f);
    if (sports.viewT < .1f || (st == HOLDS) != close_) eye = e, at = a, close_ = st == HOLDS;
    eye = damp(eye, e, 4, dt), at = damp(at, a, 4, dt);
    v = View();
    v.eye = eye, v.at = at, fov = damp(fov, st == FIGHT || st == WAITS ? .66f : 1.02f, 3, dt), v.fov = fov, v.keep = hero.p;
    return true;
  }
  bool close_ = false;
  float fov = 1;
  void show() override {
    Sports::board("YOU", fmt("%.1f", mine), fmt("%.1f", theirs), ladder()[(size_t)foe].who, fmt("%d:%02d left, kilograms", std::max(0, (int)left) / 60, std::max(0, (int)left) % 60));
    if (st == BACK) Sports::power(power, .82f, 1, "HOW FAR");
    if (st == FIGHT) Sports::power(tight / 1.25f, .18f, .78f, fmt("LINE, %d M OUT", (int)dist).c_str());
  }
  std::vector<KeyRow> keys() const override {
    if (st == FIGHT) return {{"SPACE", "Reel"}, {way > 0 ? "A" : "D", "Lean against it"}, {"F", "Go home"}};
    if (st == WAITS) return {{"SPACE", "Strike, or draw it in"}, {"F", "Go home"}};
    return {{"A D", "Turn"}, {"SPACE", "Hold, let go: cast"}, {"F", "Go home"}};
  }
};
static Fishing fishing;
