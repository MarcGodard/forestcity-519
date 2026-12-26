// Lines of a GRIDLOCK_SHOTS list for the speedway, included by play.inc:
//   ovallap grip seconds [kind]  one car alone, driven by a driver who believes in so much side grip: his laps, how far he got off the line
//   ovalshow seconds [every]  a feature as from the stands, on a Friday night: flags, places, spins, who hit whom; every: a line on the field so often
//   ovalnight seconds [own]  signs in, a driver of the game does his driving: time trials, heat, feature, money; own 1: with a car of his own
//   ovalhour h  the clock    ovalcar name w h t k ahead right up  t seconds on, the car in place k (from 0) seen from there
//   ovalkeys k  a person at the keys: 0 open laps with a spin, 1 leaves in the middle of the heat, 2 heat and feature with a wreck on lap 3, 3 to the title and loads, 4 when one can come, 5 stops and trails far behind, 6 the car dies in the time trials, 8 and 9 as 5 at 16 and 22 m/s, 7 the first car is wrecked just after the pace car went in, 10 takes a car out of the show, drives about among them, signs in with it
//   ovaltrips n  n ways by car between random lanes: which there are not, which take a turn that is not allowed    ovalway x z  drives by road from there to the shed in the infield, ovalback x z  back again, ovalgo x z u v  from there to u, v    ovalat x z  over every lane that passes there
//   ovalsolo v  one car laps alone, never faster than v    ovalwall  throws cars at the whole wall, the gate shut: how many come through
//   ovalpic name w h t x y z yaw pitch  a picture t seconds further on, y above the ground
static void ovalShot(const View &v, const char *name, int w, int h);  // at the end of play.inc
struct OvalTake {
  static inline int shown_ = 0;
  static void go(float secs) {
    for (int i = 0; i < secs * 60; i++) game.advance(1 / 60.f, true);
  }
  static void friday(float hour) {
    gEnv.day = Env::dayOf(2027, 7, 16), gEnv.hour = hour, gEnv.season = Env::seasonOf(gEnv.day), gEnv.rain = gEnv.wet = 0;
    game.mode = Game::PLAY, hero.cash = 5000, hero.hp = 1, hero.heat = 0;
    const vec2 p = Speedway::SHED;
    ::W.stream({p.x, 0, p.y}, {0, 0, 0}, true);
    player.toFoot(onLand({p.x, gTown.lift(p.x, p.y) + 1, p.y}), -1.57f);
  }
  static void field(const char *w) {
    fprintf(stderr, "%s t %.1f stage %d flag %d pace %.0f/%.1f%s", w, speedway.t, speedway.stage, speedway.flag, speedway.paceS, speedway.paceV, speedway.paceIn ? "in" : "");
    for (int i : speedway.order) {
      const auto &q = speedway.e[i];
      fprintf(stderr, "  %d%s:%.2f/%+.1f>%+.1f %.0f%s", RACER[q.paint].no, q.you ? "*" : "", q.prog(), q.left, q.want, q.car >= 0 ? len(cars.v[q.car].v) : -1.f, q.out ? "X" : q.home ? "H" : q.spun ? "S" : "");
    }
    fprintf(stderr, "\n");
  }
  static void lap(float mu, float secs, int kind) {
    friday(12), gEnv.day++;
    speedway.clear();
    Speedway::Entry a;
    a.mu = mu, a.skill = 1, a.paint = 1;
    a.car = speedway.put(kind, 20, 0, stockPaint(1), 25);
    if (a.car < 0) return void(fprintf(stderr, "ovallap: no car\n"));
    a.gen = cars.v[a.car].gen;
    fprintf(stderr, "ovallap: grip %.2f, computed %.2f s on a line of %.0f m\n", mu, speedway.profile(mu).lap, gTown.oval.round);
    speedway.e.push_back(a), speedway.order = {0}, speedway.signedIn = false, speedway.stage = Speedway::GREEN, speedway.laps = 999;
    bool gone = false;
    float off = 0, vmin = 99, vmax = 0, last = 0;
    for (int i = 0; i < secs * 120; i++) {
      gEnv.hour = 12;
      auto &q = speedway.e[0];
      q.nerve = 1, q.push = 9, q.snap = 0;
      speedway.track(DT), speedway.steer(DT), cars.step(DT);
      const Vehicle &c = cars.v[q.car];
      const float v = len(flat(c.v));
      if (!c.on || c.gen != q.gen) return void(fprintf(stderr, "ovallap: gone\n"));
      off = std::max(off, fabsf(q.left)), vmin = std::min(vmin, v), vmax = std::max(vmax, v);
      if (i % 120 == 0 && i < 24 * 120) fprintf(stderr, "  s %.0f left %+.2f v %.1f may %.1f steer %+.2f thr %.2f brk %.2f slip %+.3f gear %d rpm %.0f\n", q.s, q.left, v, speedway.limit(speedway.profile(mu), q.s, 0), c.in.steer, c.in.thr, c.in.brk, atan2f(dot(c.v, c.right()), std::max(1.f, dot(c.v, c.fwd()))), c.gear, c.rpm);
      if (q.out && !gone) {
        gone = true;
        fprintf(stderr, "ovallap: out at %.1f %.1f %.1f (ground %.2f), health %.2f broken %x wrecked %d up %.2f\n", c.p.x, c.p.y, c.p.z, gTown.lift(c.p.x, c.p.z), c.health, c.broken, c.wrecked, c.up().y);
        for (auto &o : cars.v)
          if (o.on && o.id != c.id && len(o.p - c.p) < 9) fprintf(stderr, "   beside it kind %d driver %d at %.1f %.1f\n", o.kind, o.driver, o.p.x, o.p.z);
        return speedway.clear();
      }
      if (q.last != last) fprintf(stderr, "ovallap: %.3f s, up to %.1f m off, %.0f to %.0f km/h, health %.2f\n", last = q.last, off, vmin * 3.6f, vmax * 3.6f, c.health), off = vmax = 0, vmin = 99;
    }
    speedway.clear();
  }
  static void show(float secs, float every, bool night, bool own) {
    friday(night ? 17.5f : 19.f);
    speedway.clear(), speedway.day = 0, speedway.robot = true;
    if (!night) player.toFoot(onLand({-13622, gTown.lift(-13622, 5900) + 1, 5900}), PI), speedway.field(false), speedway.line(2);
    else speedway.begin(false);
    if (night) speedway.renting = !own;
    int stage = -1, flag = -1, spins = 0;
    std::vector<char> was(20, 0);
    float slid[20] = {};
    int hits = 0;
    float lastV[VEH_MAX] = {};
    const long cash = hero.cash;
    for (int i = 0; i < secs * 60; i++) {
      if (speedway.stage == Speedway::WAIT && speedway.t > 6 && places.dipT < 0) {
        const int n = speedway.session == 1 ? 2 : 1;
        places.dip([n] { speedway.line(n); });
      }
      game.advance(1 / 60.f, true);
      if (!night && !speedway.racing() && speedway.stage != Speedway::OVER) break;
      if (night && (!speedway.signedIn || (hero.veh < 0 && i % 60 == 0))) fprintf(stderr, "  he: mode %d dead %d busted %d veh %d hp %.2f heat %.1f at %.0f %.0f\n", (int)hero.mode, hero.dead, hero.busted, hero.veh, hero.hp, (float)hero.heat, hero.p.x, hero.p.z);
      if (night && !speedway.signedIn) break;
      if (speedway.stage != stage || speedway.flag != flag) stage = speedway.stage, flag = speedway.flag, field("--");
      for (size_t k = 0; k < speedway.e.size() && k < was.size(); k++) {
        const auto &q = speedway.e[k];
        const char s = q.out ? 2 : q.spun ? 1 : 0;
        const int at = q.car;
        if (at >= 0 && q.gen == cars.v[at].gen) {
          const Vehicle &c = cars.v[at];
          const float sl = atan2f(dot(c.v, c.right()), std::max(1.f, dot(c.v, c.fwd())));
          if (c.hitT < .012f && c.hitV > 13 && hits++ < 40 && c.hitV > lastV[q.car] + .1f) {
            fprintf(stderr, "     %d hit %.0f at %.1f %.2f %.1f, blame %d, stage %d:", RACER[q.paint].no, c.hitV, c.p.x, c.p.y, c.p.z, c.blame, speedway.stage);
            for (auto &o : cars.v)
              if (o.on && o.id != c.id && len(o.p - c.p) < 7) fprintf(stderr, " car %d k%d d%d %.1f %.1f v%.0f", o.id, o.kind, o.driver, o.p.x, o.p.z, len(o.v));
            for (auto &w : ::W.sol)
              if (len(vec2{w.cx, w.cz} - vec2{c.p.x, c.p.z}) < 4 + std::max(w.hx, w.hz)) fprintf(stderr, " solid t%d %.1f %.1f h %.2f %.2f y %.2f %.2f dir %.2f %.2f prop %d", w.t, w.cx, w.cz, w.hx, w.hz, w.y0, w.yb, w.cs, w.sn, w.prop);
            fprintf(stderr, "\n");
          }
          lastV[q.car] = c.hitT < .3f ? c.hitV : 0;
          if (fabsf(sl) > .35f && !(slid[k] > 0) && len(c.v) > 8) fprintf(stderr, "     %d lets go at %.0f m, %+.1f to %+.1f, %.1f m/s of %.1f, touched %.2f s ago by %.1f, stage %d\n", RACER[q.paint].no, q.s, q.left, q.want, len(c.v), speedway.limit(speedway.profile(q.mu), q.s, q.lane), c.hitT, c.hitV, speedway.stage), slid[k] = 3;
          slid[k] -= 1 / 60.f;
        }
        if (s != was[k] && s) spins++, fprintf(stderr, "   %d %s at %.0f m, %+.1f, health %.2f, off %x, up %.1f\n", RACER[q.paint].no, s == 2 ? "is out" : "stands or faces the wrong way", q.s, q.left, q.car >= 0 ? cars.v[q.car].health : -1, q.car >= 0 ? cars.v[q.car].broken >> VP_WHEEL_FL & 15 : 99, q.car >= 0 ? cars.v[q.car].up().y : 0);
        was[k] = s;
      }
      if (every > 0 && i % std::max(1, (int)(every * 60)) == 0) field("  ");
    }
    fprintf(stderr, "ovalshow: ended at stage %d, %d went wrong; money %+ld, starts %d wins %d best %.3f; hour %.2f; against number 8: %d\n", speedway.stage, spins, hero.cash - cash, speedway.starts, speedway.wins, speedway.best, gEnv.hour, speedway.ahead8);
    for (auto &q : speedway.e) fprintf(stderr, "   %d %s skill %.2f place %d laps %d best %.3f last %.3f\n", RACER[q.paint].no, RACER[q.paint].who, q.skill, q.place, q.laps, q.best, q.last);
  }
  // ---- as a person plays it: only keys, each decision a sixth of a second late, both hands off now and then ----
  static inline Input old_;
  static void over() {  // tells how his car came past the wall
    static bool out = false;
    static float was = 0;
    if (hero.veh < 0 || cars.v[hero.veh].kind != VK_STOCK) return void(out = false);
    const Vehicle &c = cars.v[hero.veh];
    float left;
    const float s = gTown.oval.along({c.p.x, c.p.z}, &left), by = -left - gTown.oval.wide(s).x;
    if ((by > .3f) != out) out = by > .3f, fprintf(stderr, "%s the wall at s %.0f, %.1f %.2f %.1f (ground %.2f), was %.2f now %.2f, %.1f m/s, up %.2f, hit %.1f %.2f s ago\n", out ? "PAST" : "back over", s, c.p.x, c.p.y, c.p.z, gTown.lift(c.p.x, c.p.z), was, by, len(c.v), c.up().y, c.hitV, c.hitT);
    was = by;
  }
  static void press(std::vector<int> keys, float secs = 0) {  // held for so long, or a tap
    for (int i = 0; i < std::max(1, (int)(secs * 60)); i++) {
      Input in;
      for (int k : keys) in.down[k] = true, in.hit[k] = !old_.down[k];
      for (int k = 0; k < K_COUNT; k++) in.rel[k] = old_.down[k] && !in.down[k];
      in.any = !keys.empty();
      old_ = in, game.in = in;
      game.advance(1 / 60.f, true);
      over();
      for (int k = 0; k < K_COUNT; k++) game.in.hit[k] = game.in.rel[k] = false;
    }
  }
  static inline float crawl = 99;  // no faster than this
  static std::vector<int> hands() {  // what he presses now to get round
    static std::deque<std::vector<int>> late;
    std::vector<int> k;
    const Speedway::Entry *q = speedway.me();
    if (hero.veh < 0 || !q) return late.clear(), k;
    const Vehicle &c = cars.v[hero.veh];
    const Oval &O = gTown.oval;
    float left;
    const float s = O.along({c.p.x, c.p.z}, &left), v = dot(c.v, c.fwd());
    const bool slow = speedway.stage == Speedway::PACE || speedway.stage == Speedway::CAUTION;
    float lane = O.wide(s).y < 3 ? -1.2f : slow && speedway.stage == Speedway::PACE ? Speedway::abreast(s, q->grid & 1) : 0;
    float vt = std::min(speedway.limit(speedway.profile(1.25f), s + v * .7f, lane) * .86f, slow ? 40.f : 99.f);
    for (auto &o : speedway.e)
      if (&o != q && o.car >= 0 && o.left < Speedway::GONE)
        if (const float d = fmodf(o.s - s + 1.5f * O.round, O.round) - O.round * .5f; d > 0 && d < 45 && fabsf(o.left - left) < 2.6f) {
          const float w = dot(cars.v[o.car].v, cars.v[o.car].fwd());
          if (slow || d < 14) vt = std::min(vt, std::max(0.f, w + (d - 11) * .7f));
          if (!slow && d < 26 && w < v + 1) lane = o.left > -1 ? o.left - 3.2f : o.left + 3.2f;
        }
    if (slow && speedway.pace >= 0 && !speedway.paceIn)
      if (const float d = fmodf(speedway.paceS - s + 1.5f * O.round, O.round) - O.round * .5f; d > -5 && d < 60) vt = std::min(vt, std::max(5.f, speedway.paceV + (d - 14) * .7f));
    vt = std::min(vt, crawl);
    const vec2 to = O.place(s + 9 + std::max(0.f, v) * .5f, lane);
    const vec3 l = c.local({to.x, c.p.y, to.y});
    static int n = 0;
    const float off = atan2f(l.z, std::max(1.f, l.x)), now = .012f + (++n % 6) * .022f;
    if (off > now) k.push_back(K_RIGHT);
    if (off < -now) k.push_back(K_LEFT);
    if (v < vt) k.push_back(K_UP);
    if (v > vt + 2.5f) k.push_back(K_DOWN);
    static int stuck = 0;  // nose in a wall: back off, the wheel the other way
    stuck = stuck < 0 ? stuck + 1 : fabsf(v) < 1 && vt > 3 ? stuck + 1 : 0;
    if (stuck > 90) stuck = -100;
    if (stuck < 0) k = {K_DOWN, off > 0 ? K_LEFT : K_RIGHT};
    late.push_back(k);
    if (late.size() < 10) return {};
    k = late.front(), late.pop_front();
    return k;
  }
  static void tell(const char *w) {
    const Speedway::Entry *q = speedway.me();
    fprintf(stderr, "keys: %-34s stage %d in %d lap %d last %.2f place %d | mode %d veh %d health %.2f hp %.2f cash %ld at %.0f %.0f hour %.2f | cars there %d | %s%s\n", w, speedway.stage, speedway.signedIn, q ? q->laps : -9, q ? q->last : 0, q ? q->place : 0, (int)hero.mode, hero.veh,
            hero.veh >= 0 ? cars.v[hero.veh].health : -1, hero.hp, hero.cash, hero.p.x, hero.p.z, gEnv.hour, (int)std::count_if(cars.v, cars.v + VEH_MAX, [](const Vehicle &c) { return c.on && c.kind == VK_STOCK; }), gDash.big.empty() ? "" : (gDash.big.front().a + ", " + gDash.big.front().b).c_str(), gDash.tipT > 0 ? (" / " + gDash.tip).c_str() : "");
  }
  template <class F>
  static bool until(float secs, F &&f) {
    for (int i = 0; i < secs * 60; i++) {
      if (f()) return true;
      if (static int at = 0; at != speedway.stage * 10 + (speedway.me() && speedway.me()->out)) at = speedway.stage * 10 + (speedway.me() && speedway.me()->out), field(fmt("   %.0f s", i / 60.f).c_str());
      if (hero.dead != gone_) gone_ = hero.dead, tell(gone_ ? "HE IS DEAD" : "alive again");
      press(speedway.robot ? std::vector<int>() : hands());
    }
    return false;
  }
  static inline bool gone_ = false;
  static void sign(float hour, bool night) {
    speedway.clear(), speedway.robot = false, speedway.day = 0;
    friday(hour);
    if (!night) gEnv.day += 1;
    old_ = Input(), press({}, 1);
    tell("at the shed"), press({K_ACT}), press({}, 2), tell("E pressed");
  }
  static void crash() {  // straight on in the turn, foot down
    tell("before the wall"), press({K_UP}, .9f);
    for (int i = 0; i < 10; i++) {
      press({K_UP, K_RIGHT}, .25f);
      if (float left; hero.veh >= 0) {
        const vec3 p = cars.v[hero.veh].p;
        const float s = gTown.oval.along({p.x, p.z}, &left);
        fprintf(stderr, "   at %.1f %.1f %.1f, s %.0f left %+.1f wall %.1f, %.1f m/s, gate shut %d\n", p.x, p.y, p.z, s, left, -gTown.oval.wide(s).x, len(cars.v[hero.veh].v), gTown.oval.shut);
      }
    }
    tell("into the wall");
  }
  static void person(int k) {
    if (k == 0) {  // open laps, a spin, out of the car
      sign(12, false);
      until(100, [] { return speedway.me() && speedway.lap > 0 && speedway.me()->laps >= 2; }), tell("two laps round");
      fprintf(stderr, "keys: clock last %.3f best %.3f kept %.3f\n", speedway.lap, speedway.lapBest, speedway.best);
      press({K_UP, K_LEFT, K_OLLIE}, 1.4f), press({}, 3), tell("spun with the handbrake");
      until(75, [] { return false; }), tell("and on, 75 s later");
      fprintf(stderr, "keys: clock last %.3f best %.3f kept %.3f\n", speedway.lap, speedway.lapBest, speedway.best);
      press({K_DOWN}, 2), press({}, 1.5f), press({K_ENTER}), press({}, 7), tell("got out");
      return;
    }
    if (k == 4) {  // when one can come: arrivals, the stands, the shed while they race, too late
      for (float h : {17.5f, 18.75f, 21.f, 21.6f, 16.5f}) sign(h, true), press({}, 3), tell(fmt("arrived %.2f", h).c_str());
      speedway.clear(), speedway.showDay = -1, friday(18.75f), press({}, 20), tell("20 s at the shed, no E");
      player.toFoot(onLand({-13622, gTown.lift(-13622, 5891) + 6, 5891}), PI), press({}, 5), tell("on the benches"), press({}, 40), tell("40 s on");
      const vec2 p = Speedway::SHED;
      player.toFoot(onLand({p.x, gTown.lift(p.x, p.y) + 1, p.y}), -1.57f), press({}, 1), press({K_ACT}), press({}, 3), tell("E at the shed in the show");
      speedway.leave(), friday(18.75f), player.toFoot(onLand({-13622, gTown.lift(-13622, 5891) + 6, 5891}), PI), press({}, 5), tell("benches again, same night");
      gEnv.day += 7, gEnv.rain = .6f, player.toFoot(onLand({p.x, gTown.lift(p.x, p.y) + 1, p.y}), -1.57f), press({}, 2), tell("rain");
      return;
    }
    if (k == 10) {
      speedway.clear(), speedway.day = 0, speedway.showDay = -1, friday(18.75f), player.toFoot(onLand({-13622, gTown.lift(-13622, 5891) + 6, 5891}), PI), press({}, 3), tell("the show");
      const auto in = [](int i, const char *w) {
        if (i < 0) return;
        const Vehicle &c = cars.v[i];
        hero.veh = -1, player.toFoot(c.p + c.right() * -1.6f, 0), press({}, .1f), cars.v[i].v = {0, 0, 0}, speedway.enter(i), press({}, .5f), press({K_UP}, 3);
        fprintf(stderr, "keys: %s: in %d of %d, driver %d, mission %d, thr %.2f, pace %d\n", w, hero.veh, i, cars.v[i].driver, cars.v[i].mission, cars.v[i].in.thr, speedway.pace);
      };
      in(speedway.pace, "pace car"), in(speedway.e[speedway.order[3]].car, "field car");
      Vehicle &c = cars.v[hero.veh];
      speedway.seat(c, 300, 0, 9);  // on their line, slower than they
      int hits = 0;
      for (int i = 0; i < 40 * 60; i++) {
        press(cars.v[hero.veh].v.x * cars.v[hero.veh].v.x + cars.v[hero.veh].v.z * cars.v[hero.veh].v.z < 100 ? std::vector<int>{K_UP} : std::vector<int>{});
        if (hero.veh >= 0 && cars.v[hero.veh].hitT < 1 / 50.f && cars.v[hero.veh].hitV > 4) hits++;
        if (hero.veh >= 0 && i % 240 == 0) speedway.seat(cars.v[hero.veh], gTown.oval.along({cars.v[hero.veh].p.x, cars.v[hero.veh].p.z}), 0, 9);
      }
      fprintf(stderr, "keys: 40 s on their line at 9 m/s: hit %d times, health %.2f\n", hits, hero.veh >= 0 ? cars.v[hero.veh].health : -1);
      tell("among them"), speedway.leave(), press({}, 1);
      if (hero.veh >= 0) cars.v[hero.veh].p = {Speedway::SHED.x + 3, gTown.lift(Speedway::SHED.x + 3, Speedway::SHED.y) + .1f, Speedway::SHED.y}, cars.v[hero.veh].v = {0, 0, 0};
      press({}, 1), tell("at the shed in a car of theirs");
      return;
    }
    sign(17.5f, true);
    if (k == 6) {  // the car dies in the time trials
      until(20, [] { return false; }), cars.v[hero.veh].health = 0, press({}, 6), tell("dead car"), press({}, 7), press({K_ACT}), press({}, 2), tell("E: heat"), press({}, 40), tell("40 s on");
      return;
    }
    if (!until(150, [] { return speedway.stage == Speedway::WAIT; })) return tell("no time set");
    tell("time trials done"), press({}, 6), press({K_ACT}), press({}, 2), tell("E: heat");
    if (k == 1) {  // leaves in the middle of the heat
      until(200, [] { return speedway.stage == Speedway::GREEN && speedway.me() && speedway.me()->laps >= 2; }), tell("lap 3 of the heat");
      press({K_DOWN}, 3), press({}, 2), press({K_ENTER}), press({}, 5), tell("got out on the track"), press({}, 12), tell("12 s later"), press({K_UP}, 5), tell("walks away");
      return;
    }
    if (k == 7) speedway.robot = true;  // a good driver, so that he is still in it himself
    if (k == 5 || (k > 6 && k < 10)) {  // stops on the track, brings out the yellow, then dawdles far behind
      until(200, [] { return speedway.stage == Speedway::GREEN && speedway.me() && speedway.me()->laps >= 1; }), press(k == 7 ? std::vector<int>() : std::vector<int>{K_DOWN}, 4), tell("stands on the track");
      if (k != 7) crawl = k == 5 ? 11 : k == 8 ? 16 : 22;
      if (speedway.stage != Speedway::CAUTION) speedway.caution();
      static bool hit = false;
      static float secs = 0;
      hit = k != 7, secs = 0;
      const bool ok = until(240, [] {
        secs += 1 / 60.f;
        if (!hit && speedway.paceIn)
          for (int i : speedway.order)
            if (auto &a = speedway.e[i]; !a.out && !a.you && speedway.car(a)) {
              hit = true, cars.v[a.car].health = 0, fprintf(stderr, "keys: %d wrecked %.0f s after the yellow, at %.0f m\n", RACER[a.paint].no, secs, a.s);
              break;
            }
        return speedway.stage == Speedway::GREEN;
      });
      fprintf(stderr, "keys: green after %.0f s\n", secs);
      tell(ok ? "green without him" : "NO GREEN IN 240 s"), crawl = 99;
      if (k == 7) return void(speedway.robot = false);
      until(400, [] { return speedway.stage == Speedway::OVER; }), tell("heat over"), press({}, 9), tell("then");
      return;
    }
    if (k == 3) {  // quits to the title and loads another game
      until(200, [] { return speedway.stage == Speedway::GREEN && speedway.me() && speedway.me()->laps >= 1; }), tell("lap 2 of the heat");
      const SaveData d = saves.take();
      press({K_PAUSE}), press({}, 1), fprintf(stderr, "keys: paused, mode %d\n", (int)game.mode), press({K_PAUSE}), press({}, .5f), tell("and on");
      game.mode = Game::TITLE, front.title = true, press({}, 3), tell("title");
      game.load(d, false), game.mode = Game::PLAY, front.title = false, press({}, 2), tell("loaded"), press({K_UP}, 3), tell("plays on");
      sign(18, true), tell("signs in once more");
      return;
    }
    // 2: heat, then the feature, a wreck on its third lap
    if (!until(420, [] { return speedway.stage == Speedway::OVER; })) tell("no end of the heat");
    tell("heat over"), until(30, [] { return speedway.stage == Speedway::WAIT; }), press({}, 6), press({K_ACT}), press({}, 2), tell("E: feature");
    until(300, [] { return speedway.stage == Speedway::GREEN && speedway.me() && speedway.me()->laps >= 2; }), crash();
    press({K_UP, K_RIGHT}, 5), tell("still on the gas"), press({}, 25), tell("30 s later"), press({}, 20), tell("and 20 s"), press({K_UP}, 4), tell("walks"), press({}, 60), tell("stays a minute");
    const vec2 p = Speedway::SHED;
    player.toFoot(onLand({p.x, gTown.lift(p.x, p.y) + 1, p.y}), -1.57f), press({}, 1), press({K_ACT}), press({}, 3), tell("E again the same night");
    player.toFoot(onLand({-13622, gTown.lift(-13622, 5891) + 6, 5891}), PI), gEnv.hour = 19, press({}, 5), tell("benches after his race");
  }
  // Throws a car at every piece of the wall, at three angles and two speeds, the gate shut: says where one comes through.
  static void walls() {
    friday(12), speedway.clear();
    int n = 0, through = 0, struck = 0;
    Oval &O = gTown.oval;
    for (float s = 0; s < O.round; s += Kit::ovalGate(O.place(s, -O.wide(s).x) + vec2{0, -4}) ? .25f : 4)
      for (int k = 0; k < 8; k++) {
        const int i = speedway.put(VK_STOCK, s, -O.wide(s).x + 5, stockPaint(1), 0);
        if (i < 0) continue;
        Vehicle &c = cars.v[i];
        const vec2 o = O.place(s, -O.wide(s).x) - O.place(s, 0);
        const float turn = (k % 3 + 1) * .4f * (dot(c.right(), vec3{o.x, 0, o.y}) > 0 ? -1.f : 1.f);
        c.q = qmul(qaxis({0, 1, 0}, turn), c.q), c.v = c.fwd() * (k / 3 ? 42.f : 24.f), c.driver = DR_NONE;
        int by = -1;  // or it slides along the wall and another one hits it in the side
        if (k > 5) {
          if ((by = speedway.put(VK_STOCK, s - 14, -O.wide(s).x + 12, stockPaint(2), 0)) < 0) continue;
          vec2 way;
          const vec2 q = O.place(s, -O.wide(s).x + 1.2f, &way);
          speedway.seat(c, s, -O.wide(s).x + 1.2f, k > 6 ? 30.f : 0), speedway.seat(cars.v[by], s, -O.wide(s).x + 9, 0);
          Vehicle &h = cars.v[by];
          h.q = qmul(qaxis({0, 1, 0}, 1.4f * (dot(h.right(), vec3{o.x, 0, o.y}) > 0 ? -1.f : 1.f)), h.q), h.v = h.fwd() * 38 + c.v, h.driver = DR_NONE, c.driver = DR_NONE;
        }
        const vec3 at = c.p;
        float off = 0;
        vec2 side;
        Oval::beside(O.wall, true, {at.x, at.z}, off, side);
        if (!Oval::inside(O.wall, at.x, at.z)) {  // the driving line reaches a little further than the wall in places
          cars.remove(i);
          if (by >= 0) cars.remove(by);
          continue;
        }
        for (int j = 0; j < 150; j++) O.shut = true, cars.step(DT);
        float left;
        const float e = O.along({c.p.x, c.p.z}, &left);
        n++, struck += c.hitV > 5;
        if (left < -O.wide(e).x - 3 || !Oval::inside(O.wall, c.p.x, c.p.z)) through++, fprintf(stderr, "ovalwall: through, from s %.0f (%.1f %.1f, %.2f off the wall) k %d to %.1f %.1f %.1f\n", s, at.x, at.z, off, k, c.p.x, c.p.y - gTown.lift(c.p.x, c.p.z), c.p.z);
        if (by >= 0) {
          const Vehicle &h = cars.v[by];
          if (!Oval::inside(O.wall, h.p.x, h.p.z)) through++, fprintf(stderr, "ovalwall: the other one through, from s %.0f k %d to %.1f %.1f\n", s, k, h.p.x, h.p.z);
          cars.remove(by);
        }
        cars.remove(i);
      }
    gTown.oval.shut = false;
    fprintf(stderr, "ovalwall: %d thrown, %d struck, %d through\n", n, struck, through);
  }
  // n ways by car between random lanes: how many there are not, and how many take a turn that is not allowed.
  static void trips(int n) {
    Rng q{5};
    std::vector<int> all;
    for (size_t i = 0; i < gMap.lane.size(); i++)
      if (!gMap.lane[i].link && !gMap.lane[i].bay) all.push_back((int)i);
    int none = 0, bad = 0, west = 0;
    double km = 0;
    for (int i = 0; i < n; i++) {
      const Lane &a = gMap.lane[all[q.i((int)all.size())]], &b = gMap.lane[all[q.i((int)all.size())]];
      const vec3 p = a.p[a.p.size() / 2], g = b.p[b.p.size() / 2];
      std::vector<RoadMap::Leg> legs;
      const auto w = gMap.route(p, g, norm(flat(a.p[1] - a.p[0])), &legs);
      if (w.empty()) {
        if (none++ < 20) fprintf(stderr, "ovaltrips: no way from %.0f %.0f to %.0f %.0f\n", p.x, p.z, g.x, g.z);
        continue;
      }
      for (size_t k = 1; k < w.size(); k++) km += len(w[k] - w[k - 1]) / 1000;
      west += g.x < -10500;
      int was = -1;
      for (auto &l : legs) {
        const Lane &x = gMap.lane[l.lane];
        if (x.link) continue;
        const int h = x.road * 2 + x.against;
        if (was >= 0 && h != was && gTown.bars(was, h)) bad++ < 20 ? (void)fprintf(stderr, "ovaltrips: not allowed at %.0f %.0f\n", x.p[0].x, x.p[0].z) : (void)0;
        was = h;
      }
    }
    fprintf(stderr, "ovaltrips: %d ways, %.0f km, %d to the west of the old map; none %d, turns not allowed %d\n", n, km, west, none, bad);
  }
  // From x, z by road to via[0], on over the others to the shed in the infield, at the speed of the signs and with nobody about: does one get there, and how far does he come off the way?
  static inline float deck[2] = {1e9f, 1e9f};  // heights of both ends where they are not those of the land
  static void way(float x, float z, std::vector<vec2> via, int kind, bool back) {
    friday(12), gEnv.day++, speedway.clear();
    const vec2 S = Speedway::SHED;
    const vec3 a{x, gTown.lift(x, z), z}, b{S.x, gTown.lift(S.x, S.y), S.y}, m{via[0].x, gTown.lift(via[0].x, via[0].y), via[0].y};
    ::W.stream(back ? b : a, {0, 0, 0}, true);
    auto w = back ? gMap.route(m, a) : gMap.route(a, m);
    if (w.size() < 3 && via.size() > 1) return void(fprintf(stderr, "ovalway: no way\n"));
    if (w.size() < 3) w = {a, a, a};  // told below
    w.pop_back();
    fprintf(stderr, "ovalway: the road ends at %.0f %.0f, %.0f m from the shed\n", w.back().x, w.back().z, len(flat(w.back() - b)));
    w.erase(w.begin());
    for (vec2 q : via) w.push_back({q.x, 0, q.y});
    w.push_back(b);
    if (back) {  // out by the same drive, then the lanes the other way
      std::vector<vec3> o{{-13716, 0, 5880}, {-13720, 0, 5840}};
      for (size_t i = via.size(); i--;) o.push_back({via[i].x, 0, via[i].y});
      for (auto &q : gMap.route(m, a)) o.push_back(q);
      w = o;
    }
    if (via.size() == 1) {
      w = gMap.route({x, deck[0] < 1e8f ? deck[0] : a.y, z}, {m.x, deck[1] < 1e8f ? deck[1] : m.y, m.z});  // by road only
      if (w.size() < 3) return void(fprintf(stderr, "ovalway: no way\n"));
    }
    std::vector<vec3> p;
    for (size_t i = 0; i + 1 < w.size(); i++)
      for (float L = len(flat(w[i + 1] - w[i])), d = 0; d < L; d += 2) p.push_back(lerp(w[i], w[i + 1], d / L));
    const vec3 to = p[5] - p[0];
    const int id = cars.spawn(kind, onLand(p[0] + vec3{0, 1, 0}), atan2f(to.z, to.x), VM_SIM, {.5f, .1f, .1f});
    if (id < 0) return;
    speedway.enter(id);
    size_t at = 0;
    float off = 0, still = 0, secs = 0, top = 0, gate = -1;
    bool in = false;
    for (int i = 0; i < 2400 * 60; i++) {
      if (hero.veh != id) return void(fprintf(stderr, "ovalway: out of the car at %.0f %.0f\n", hero.p.x, hero.p.z));
      Vehicle &c = cars.v[id];
      if (i % 30 == 0)
        for (auto &o : cars.v)
          if (o.on && o.id != id && len(o.p - c.p) < 60) cars.remove(o.id);
      for (size_t k = at; k < at + 20 && k < p.size(); k++)
        if (len(flat(p[k] - c.p)) < len(flat(p[at] - c.p))) at = k;
      const float v = std::max(0.f, dot(c.v, c.fwd())), d = len(flat(p[at] - c.p));
      off = std::max(off, d), top = std::max(top, v), secs += 1 / 60.f;
      if (at + 10 >= p.size()) return void(fprintf(stderr, "ovalway: there after %.0f s and %.1f km, up to %.1f m off the way, %.0f km/h at the most, health %.2f, gate passed at %.0f s\n", secs, p.size() * .002f, off, top * 3.6f, c.health, gate));
      const vec3 g = p[std::min(p.size() - 1, at + 2 + (size_t)(v * .35f))], l = c.local({g.x, c.p.y, g.z});
      float may = 20;
      for (size_t k = at; k + 6 < p.size() && k < at + 40; k += 3) {
        const vec3 u = flat(p[k + 3] - p[k]), q = flat(p[k + 6] - p[k + 3]);
        const float turn = fabsf(cross2({u.x, u.z}, {q.x, q.z})) / std::max(.1f, len(u) * len(q)), far_ = (k - at) * 2.f;
        may = std::min(may, sqrtf((turn > .02f ? 1.7f * 6 / turn : 1600) + 6 * far_));
      }
      may = std::min(may, 3 + (p.size() - at) * .5f);
      Input k;
      const float o = atan2f(l.z, std::max(1.f, l.x));
      if (v < 1) still += 1 / 60.f;
      else still = 0;
      const bool back = fmodf(still, 5.f) > 3;
      k.down[K_RIGHT] = back ? o < 0 : o > .02f + .03f * (i % 3), k.down[K_LEFT] = back ? o > 0 : o < -.02f - .03f * (i % 3);
      k.down[K_UP] = !back && v < may, k.down[K_DOWN] = back || v > may + 2;
      if (i % 1800 == 0 || (still > 5 && i % 60 == 0)) fprintf(stderr, "ovalway: %.0f s, %.0f %.0f %.1f, %.0f m, %.1f m/s of %.1f, %.1f off, next %.0f %.0f, keys %d%d%d%d mode %d\n", secs, c.p.x, c.p.z, c.p.y - gTown.lift(c.p.x, c.p.z), at * 2.f, v, may, d, p[at].x, p[at].z, k.down[K_UP], k.down[K_DOWN], k.down[K_LEFT], k.down[K_RIGHT], (int)hero.mode);
      if (still > 25 || d > 30) return void(fprintf(stderr, "ovalway: lost at %.0f %.0f, %.0f m of %.0f, %.1f m off the way, health %.2f\n", c.p.x, c.p.z, at * 2.f, p.size() * 2.f, d, c.health));
      const bool now_ = Oval::inside(gTown.oval.wall, c.p.x, c.p.z);
      if (now_ && !in) gate = secs, fprintf(stderr, "ovalway: inside the wall at %.0f %.0f after %.0f s\n", c.p.x, c.p.z, secs);
      in = now_;
      const float well = c.health;
      hero.heat = 0, c.fuel = 1, game.in = k, game.advance(1 / 60.f, true);
      if (c.health < well - .004f) {
        fprintf(stderr, "ovalway: bump at %.0f %.0f, %.1f m/s, %.1f off, health %.2f, hit %.1f:", c.p.x, c.p.z, v, d, c.health, c.hitV);
        for (auto &o : cars.v)
          if (o.on && o.id != id && len(o.p - c.p) < 9) fprintf(stderr, " car kind %d driver %d %.0f m/s", o.kind, o.driver, len(o.v));
        ::W.near(c.p.x, c.p.z, 5, [&](int, const Solid &q) {
          fprintf(stderr, " solid t%d prop %d %.1f %.1f of %.2f %.2f y %.2f to %.2f", q.t, q.prop < 0 ? -1 : (int)::W.props[q.prop].kind, q.cx - c.p.x, q.cz - c.p.z, q.hx, q.hz, q.y0 - c.p.y, std::max(q.ya, q.yb) - c.p.y);
          return false;
        });
        fprintf(stderr, "\n");
      }
    }
  }
  static bool line(const char *l) {
    if (int n; sscanf(l, "ovaltrips %d", &n) == 1) return trips(n), true;
    if (float x, z, u, v; sscanf(l, "ovalgo %f %f %f %f", &x, &z, &u, &v) == 4) return way(x, z, {{u, v}}, VK_SALOON, false), true;
    if (float x, z; sscanf(l, "ovalat %f %f", &x, &z) == 2) {  // over every lane that passes there, 90 m before it to 60 m behind it, by the lanes' own middle
      std::set<int> done;
      for (size_t i = 0; i < gMap.lane.size(); i++) {
        const Lane &q = gMap.lane[i];
        for (float s = 0; s < q.len; s += 4)
          if (const vec3 p = gMap.at((int)i, s); len(vec2{p.x - x, p.z - z}) < 14 && !q.link && done.insert((int)i).second) {
            const vec3 a = gMap.at((int)i, std::max(0.f, s - 90)), b = gMap.at((int)i, std::min(q.len - .5f, s + 60));
            fprintf(stderr, "ovalat %.0f %.0f, lane %zu of %s\n", x, z, i, gTown.road[q.road].name >= 0 ? gTown.text(gTown.road[q.road].name) : "-");
            if (len(flat(b - a)) > 30) deck[0] = a.y, deck[1] = b.y, way(a.x, a.z, {{b.x, b.z}}, VK_SALOON, false), deck[0] = deck[1] = 1e9f;
            break;
          }
      }
      return true;
    }
    if (float x, z; sscanf(l, "ovalway %f %f", &x, &z) == 2 || sscanf(l, "ovalback %f %f", &x, &z) == 2)  // in by the drive from Gideon Drive to the gate in turn two
      return way(x, z, {{-13827, 5579}, {-13768, 5697}, {-13752, 5727}, {-13743, 5740}, {-13744.5f, 5772}, {-13740, 5790}, {-13726, 5810}}, VK_SALOON, l[4] == 'b'), true;
    if (!strncmp(l, "ovalwall", 8)) return walls(), true;
    if (float cap; sscanf(l, "ovalsolo %f", &cap) == 1) {
      friday(12), gEnv.day++, speedway.clear();
      Speedway::Entry q;
      q.car = speedway.put(VK_STOCK, 20, 0, stockPaint(1), 15), q.gen = cars.v[q.car].gen, q.cap = cap;
      float off = 0, most = 0, round = 0, was = 20;
      for (int i = 0; i < 60 * 120; i++) speedway.solo(q, DT), cars.step(DT), off = std::max(off, fabsf(q.left)), most = std::max(most, len(cars.v[q.car].v)), round += fmodf(q.s - was + 1.5f * gTown.oval.round, gTown.oval.round) - gTown.oval.round * .5f, was = q.s;
      fprintf(stderr, "ovalsolo: 60 s at %.0f m/s at most: %.0f m, %.1f m/s, up to %.1f m off the line, health %.2f\n", cap, round, most, off, cars.v[q.car].health);
      return cars.remove(q.car), true;
    }
    float a, b = 0, c = 0;
    if (const int n = sscanf(l, "ovallap %f %f %f", &a, &b, &c); n >= 2) return lap(a, b, n > 2 ? (int)c : VK_STOCK), true;
    if (sscanf(l, "ovalshow %f %f", &a, &b) >= 1) return show(a, b, false, false), true;
    if (sscanf(l, "ovalnight %f %f %f", &a, &b, &c) >= 1) return show(a, b, true, c > 0), true;
    if (sscanf(l, "ovalkeys %f", &a) == 1) return person((int)a), true;
    if (sscanf(l, "ovalhour %f", &a) == 1) return gEnv.hour = a, true;
    char name[200];
    int w, h;
    if (float t, ahead, right, up; sscanf(l, "ovalcar %199s %d %d %f %d %f %f %f", name, &w, &h, &t, &shown_, &ahead, &right, &up) == 8) {
      go(t);
      if (shown_ < 0 || shown_ >= (int)speedway.order.size()) return true;
      const auto &q = speedway.e[speedway.order[shown_]];
      if (q.car < 0) return true;
      const Vehicle &c = cars.v[q.car];
      View v;
      v.eye = c.p + c.fwd() * ahead + c.right() * right + vec3{0, up, 0}, v.at = c.p + vec3{0, .6f, 0};
      ovalShot(v, name, w, h);
      return true;
    }
    float t, x, y, z, yaw, pitch;
    if (sscanf(l, "ovalpic %199s %d %d %f %f %f %f %f %f", name, &w, &h, &t, &x, &y, &z, &yaw, &pitch) == 9) {
      go(t);
      View v;
      const vec3 d{cosf(yaw * PI / 180) * cosf(pitch * PI / 180), sinf(pitch * PI / 180), sinf(yaw * PI / 180) * cosf(pitch * PI / 180)};
      v.eye = {x, gTown.lift(x, z) + y, z}, v.at = v.eye + d * 10;
      ovalShot(v, name, w, h);
      return true;
    }
    return false;
  }
};
