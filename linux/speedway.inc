// Lines of a GRIDLOCK_SHOTS list for the speedway, included by play.inc:
//   ovallap grip seconds [kind]  one car alone, driven by a driver who believes in so much side grip: his laps, how far he got off the line
//   ovalshow seconds [every]  a feature as from the stands, on a Friday night: flags, places, spins, who hit whom; every: a line on the field so often
//   ovalnight seconds [own]  signs in, a driver of the game does his driving: time trials, heat, feature, money; own 1: with a car of his own
//   ovalhour h  the clock    ovalcar name w h t k ahead right up  t seconds on, the car in place k (from 0) seen from there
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
    fprintf(stderr, "ovalshow: ended at stage %d, %d went wrong; money %+ld, starts %d wins %d best %.3f; hour %.2f\n", speedway.stage, spins, hero.cash - cash, speedway.starts, speedway.wins, speedway.best, gEnv.hour);
    for (auto &q : speedway.e) fprintf(stderr, "   %d %s skill %.2f place %d laps %d best %.3f last %.3f\n", RACER[q.paint].no, RACER[q.paint].who, q.skill, q.place, q.laps, q.best, q.last);
  }
  static bool line(const char *l) {
    float a, b = 0, c = 0;
    if (const int n = sscanf(l, "ovallap %f %f %f", &a, &b, &c); n >= 2) return lap(a, b, n > 2 ? (int)c : VK_STOCK), true;
    if (sscanf(l, "ovalshow %f %f", &a, &b) >= 1) return show(a, b, false, false), true;
    if (sscanf(l, "ovalnight %f %f %f", &a, &b, &c) >= 1) return show(a, b, true, c > 0), true;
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
