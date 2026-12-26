  // ---- the other side: a night watch at a warehouse (included inside struct Burgle). Rounds with a flashlight, doors to try, and now and then somebody who should not be there ----
  struct Watch {
    bool on = false, in = false, thief = false, met = false, held = false;
    int place = -1, k = 0, day = -1, leg = 0;  // day: the night he last worked, in the save
    std::vector<vec3> post;
    float t = 0;
  } guard;
  std::vector<Place> watch;
  static constexpr long WATCH_PAY = 252;  // four hours at 21 dollars, times three as in work.h
  static const std::vector<vec2> &watchHints() {
    static const std::vector<vec2> H = {
#include "burgle_watch.inc"
    };
    return H;
  }
  void initWatch() {
    watch.clear();
    if (gTown.file != "london-on") return;
    for (vec2 q : watchHints()) {
      watch.push_back({DEPOT, q});
      chart.fixed.push_back({gTown.up({q.x, 1, q.y}), 0x7af08a, BI_WORK, false, "NIGHT WATCH"});
    }
  }
  void rounds(const Place &p) {  // four walls to look at, on the way round
    guard.post.clear();
    Kit::housesNear({p.door.x, p.door.z}, 3, [&](const TownHouse &h) {
      const vec3 m = off(p.door, p.in, 3, 0, 0);
      if (Kit::houseOff(h, {m.x, m.z}) > 0 || !guard.post.empty()) return;
      std::vector<vec3> all_;
      const size_t n = h.p.size();
      for (size_t e = 0; e < n; e++) {
        const vec2 a = h.p[(e + 1) % n], b = h.p[e], r = norm(b - a), q = (a + b) * .5f - vec2{r.y, -r.x} * 1.1f;
        if (len(b - a) > 5 && ground(q) && len(q - vec2{p.door.x, p.door.z}) > 6) all_.push_back({q.x, gTown.lift(q.x, q.y), q.y});
      }
      const auto turn = [&](vec3 q) { return wrapPi(atan2f(q.z - m.z, q.x - m.x) - atan2f(p.door.z - m.z, p.door.x - m.x)); };
      std::sort(all_.begin(), all_.end(), [&](vec3 a, vec3 b) { return turn(a) < turn(b); });
      const size_t want = std::min((size_t)4, all_.size());
      for (size_t i = 0; i < want; i++) guard.post.push_back(all_[i * all_.size() / want]);
    });
  }
  void offWatch(const char *why) {
    if (guard.in) {  // out of the hall before it goes, or he stands in the wall of the real house
      const bool there = holds(hero.p) && !hero.dead && !hero.busted;
      const vec3 o = outside();
      strike();
      if (there) player.toFoot(Player::freeNear({o.x, gTown.lift(o.x, o.z) + .4f, o.z}, gTown.lift(o.x, o.z) + 1.4f), hero.yaw);
    }
    missions.act[7].on = false;
    guard.on = guard.in = false;
    if (why) gDash.say("OFF THE WATCH", why, 0xe8e4da, 4);
  }
  void guarding(float dt) {
    if (watch.empty()) return;
    for (auto &p : watch)
      if (!p.ready && len(p.hint - vec2{hero.p.x, hero.p.z}) < 420) {
        seat(p);
        break;
      }
    if (!guard.on) return hiring();
    const Place &p = watch[(size_t)guard.place];
    if (hero.dead || hero.busted || hero.heat > 0) return offWatch("A watchman with the police behind him is no watchman. No pay.");
    if (gEnv.live || missions.cur >= 0) return offWatch("Something else came up. No pay.");
    if (places.dipT < 0 && guard.in ? !holds(hero.p) : len(flat(hero.p - p.door)) > 170) return offWatch("You left your post. No pay.");
    guard.t += dt;
    if (places.dipT >= 0) return;
    if (gKeys.retry && (guard.in || guard.k >= (int)guard.post.size())) gKeys.retry = false, torch = !torch;
    if (!guard.in) {
      if (guard.k < (int)guard.post.size()) {
        const vec3 q = onLand(guard.post[(size_t)guard.k] + vec3{0, 1, 0});
        beacons.add(q, .6f, 0x7af08a), gDash.blip(q, 0x7af08a, BI_GOAL, true);
        if (!near2(q, hero.p, 1.7f, 3)) {
          gDash.hint(fmt("Night watch: door %d of %d. Walk round the building.   T: no way to this one", guard.k + 1, (int)guard.post.size()), .2f);
          if (gKeys.retry) gKeys.retry = false, guard.k++;
          return;
        }
        gDash.own("E: try the door and turn the key in the clock");
        if (!gKeys.act) return;
        gKeys.act = false;
        static const char *const ok[] = {"Locked. As it should be.", "Locked. A raccoon signs off on it.", "Locked. Somebody has drawn a moustache on the sign.", "Locked. The wind tried it too."};
        noiseAt(SX_CLICK, q + vec3{0, 1, 0}, .7f, .6f);
        guard.k++;
        think(guard.k == (int)guard.post.size() ? guard.thief ? "This one gives. The lock is bent. Somebody is inside." : "Locked. That was the last one outside. Now the hall." : ok[(guard.k + p.seed) % 4]);
        return;
      }
      const vec3 q = off(p.door, p.in, -1.1f, 0, 0), g = onLand(q + vec3{0, 1, 0});
      beacons.add(g, .6f, 0x7af08a), gDash.blip(g, 0x7af08a, BI_GOAL, true);
      if (!near2(g, hero.p, 1.8f, 3)) return gDash.hint("Night watch: the hall is next, through the front door", .2f);
      gDash.own("E: go in and have a look");
      if (!gKeys.act) return;
      gKeys.act = false, torch = true;
      places.dip([this] {
        if (!guard.on) return;
        const Place &w = watch[(size_t)guard.place];
        stand(Den::DEPOT, {w.door.x, w.floor, w.door.z}, w.in);
        player.toFoot(world({.9f, .02f, 0}), w.in), mcam.yaw = cam.yaw = w.in, mcam.pitch = .06f;
        guard.in = true, guard.k = 0, guard.met = guard.held = false, guard.leg = 0;
        if (guard.thief) {
          CastMember &a = missions.act[7];
          a.put(C_FARE, world(den[room].hide + vec3{0, .3f, 0}), wrapPi(w.in + PI), w.seed + (uint32_t)night());
          Rng r(w.seed + (uint32_t)night());
          a.look = thugLook(r), a.pose = PK_COWER;
        }
      });
      return;
    }
    inside_(dt, p);
  }
  void inside_(float dt, const Place &p) {
    (void)dt;
    CastMember &a = missions.act[7];
    const vec3 q = local(hero.p);
    if (guard.thief && !guard.held) {
      const vec3 d = a.p + vec3{0, .9f, 0} - (hero.p + vec3{0, 1.5f, 0});
      if (!guard.met) {
        gDash.hint("Night watch: somebody is in here. Find him with the flashlight", .2f);
        if (a.on && torch && len(d) < 8 && dot(norm(d), hero.look) > .86f && W.clear(hero.p + vec3{0, 1.5f, 0}, a.p + vec3{0, 1.1f, 0})) {
          static const char *const L[] = {"I was looking for the washroom.", "This is not the bus station, then?", "Do not shoot! You have a flashlight. All right. Do not shine.", "I work here! No? Then I am leaving."};
          gDash.talk("A VOICE", L[p.seed / 7 % 4]);
          guard.met = true, a.pose = 0, guard.leg = 0, noiseAt(SX_SHOUT, a.p + vec3{0, 1.5f, 0}, .5f);
        }
        return;
      }
      static const vec3 way_[] = {{15.4f, 0, 5.3f}, {15.2f, 0, .1f}, {.8f, 0, 0}};
      if (a.on && guard.leg < 3) {
        a.walk(world(way_[guard.leg]), 3.5f, guard.leg == 2);
        if (len(flat(world(way_[guard.leg]) - a.p)) < .6f && guard.leg < 2) guard.leg++;
      }
      if (!a.on) {
        guard.thief = false;
        karma.add(3, "Kept watch");
        return think("Gone, and he left everything where it was. He even closed the door.");
      }
      if (len(flat(a.p - hero.p)) > 1.7f) return gDash.hint("Night watch: he runs for the door. Let him, or stand in his way", .2f);
      gDash.own("E: a hand on his shoulder");
      if (!gKeys.act) return;
      gKeys.act = false, guard.held = true, a.walk(a.p, 1), a.to = a.p, a.pose = PK_COWER, guard.thief = false;
      karma.add(5, "Caught him, gently");
      gDash.talk("A VOICE", "Fine. Fine! Is there coffee, at least?");
      return think("He sits down and waits for the cruiser. You give him half your sandwich.");
    }
    const vec3 to = guard.k == 0 ? vec3{14.9f, 0, .1f} : guard.k == 1 ? vec3{1.6f, 0, 3.0f} : vec3{.9f, 0, 0}, w = world(to);
    beacons.add(w + vec3{0, .02f, 0}, .5f, 0x7af08a, false);
    if (len(vec2{q.x - to.x, q.z - to.z}) > 1.3f) return gDash.hint(guard.k == 0 ? "Night watch: the roller door at the far end" : guard.k == 1 ? "Night watch: sign the book on the desk" : "Night watch: all quiet. Out by the front door", .2f);
    gDash.own(guard.k == 0 ? "E: rattle the roller door" : guard.k == 1 ? "E: sign the book" : "E: lock up and hand over");
    if (!gKeys.act) return;
    gKeys.act = false;
    if (guard.k == 0) noiseAt(SX_CLANK, w + vec3{0, 1, 0}, .6f, .6f), think("Shut. It rattles like a drawer full of spoons.");
    if (guard.k == 1) snd.play(SX_PUSH, .3f, 0, 1.6f), think(guard.held ? "\"One visitor. Polite.\"" : "\"Nothing to report.\" The same as every night since 1987.");
    if (guard.k++ < 2) return;
    places.dip([this] {
      if (!guard.on) return;
      const Place &w_ = watch[(size_t)guard.place];
      const vec3 o = off(w_.door, w_.in, -1.3f, 0, 0);
      strike(), missions.act[7].on = false;
      player.toFoot(Player::freeNear({o.x, gTown.lift(o.x, o.z) + .4f, o.z}, gTown.lift(o.x, o.z) + 1.4f), wrapPi(w_.in + PI)), mcam.yaw = cam.yaw = hero.yaw;
      guard.on = guard.in = false;
      if (!gEnv.live) gEnv.pass(std::max(30.f, Work::HOURS * 60 - guard.t * gEnv.rate()));
      Work::paid(WATCH_PAY, "$" + commas(WATCH_PAY) + ". It is " + Env::clock(gEnv.hour) + ", and nobody has stolen a thing.");
    });
  }
  void hiring() {
    if (!alone() || missions.cur >= 0 || phase != IDLE || hero.mode != PM_FOOT || hero.dead || hero.busted) return;
    for (size_t i = 0; i < watch.size(); i++) {
      const Place &p = watch[i];
      if (!p.ready || p.gone || len(flat(p.door - hero.p)) > 60) continue;
      const vec3 q = onLand(off(p.door, p.in, -1.3f, 1, 0));
      beacons.add(q, .7f, 0x7af08a, false);
      if (!near2(q, hero.p, 1.6f, 3) || places.dipT >= 0) continue;
      if (hero.heat > 0) return gDash.hint("Nobody hires a watchman with the police behind him.", .2f);
      if (gEnv.hour < 20 && gEnv.hour >= 2) return gDash.hint("Night watch: begins from 8 PM to 2 AM. Bring your own eyes.", .2f);
      if (guard.day == night()) return gDash.hint("One watch a night. The day man wants something to do as well.", .2f);
      if (karma.v < -40) return gDash.hint("The foreman has heard of you. \"You? In here? At night?\"", .2f);
      gDash.hint(fmt("E: night watch, four hours, $%ld", WATCH_PAY), .2f);
      if (!gKeys.act) return;
      gKeys.act = false;
      const int day = night();
      guard = Watch(), guard.on = true, guard.place = (int)i, guard.day = day;
      guard.thief = (mix(p.seed, (uint32_t)day * 131u) & 255) < 150;
      rounds(p);
      return gDash.say("NIGHT WATCH", "Every door outside, then the hall. Four hours, and the coffee is yours.", 0x7af08a, 4);
    }
  }
