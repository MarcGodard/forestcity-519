// ============================================================================
//  11c. GOOD DEEDS
//     A quiet hour in a church, an old lady who wants to get over the road,
//     a box of food from the grocer to people who need it. Where the churches
//     and kitchens are stands in the city pack (poi 12 and 13).
// ============================================================================
struct Deeds {
  static constexpr unsigned GOOD = 0x7af08a;
  int prayed = 0;     // day of the last visit to a church
  CastMember lady;
  int ladySt = 0;  // 1 waits at the kerb, 2 on his arm, 3 over the road and on her way
  vec3 a, b;       // the crosswalk
  int nd = -1, ph = 0;
  float ladyT = 25, wait = 0, lone = 0;
  Rng r{(uint32_t)time(nullptr) * 31u};

  void reset(int day, bool food) { prayed = day, karma.box = food, lady = CastMember(), ladySt = 0, ladyT = 25; }
  static void good(float k, const char *why, const std::string &line) {
    karma.add(k, why);
    snd.play(SX_BELL, .5f);
    gDash.say("GOOD DEED", line, GOOD, 3);
  }
  static const Town::Place *nearest(int kind) {
    const Town::Place *o = nullptr;
    const vec2 h{hero.p.x, hero.p.z};
    for (auto &q : gTown.poi)
      if (q.kind == kind && (!o || len(q.p - h) < len(o->p - h))) o = &q;
    return o;
  }
  static vec3 door(const Town::Place &q) { return gTown.up({q.p.x, 1, q.p.y}); }
  static Look ladyLook(Rng &r) {
    Look l = citizenLook(r);
    l.fem = true;
    l.phones = l.stripes = l.open = l.skirt = l.capBack = false;
    l.hatT = l.hold = l.beard = l.wear = 0;
    l.hairT = 9;
    l.hair = rgb(r.chance(.5f) ? 0xb8b6b2 : 0xd0ccc4);
    l.topT = 3;
    static const unsigned coat[] = {0x7a5a78, 0x5a6a86, 0x8a6a4a, 0x6a7a62};
    l.top = rgb(coat[r.i(4)]);
    l.pants = rgb(0x4a4440);
    l.shoeT = 1;
    l.shoe = rgb(0x3a2c24);
    l.bag = 2;
    l.bagC = rgb(0x8a3a3a);
    l.glasses = true;
    l.belly = 0;
    l.scale = .92f;
    l.bulk = .98f;
    return l;
  }
  void church() {
    const Town::Place *q = nearest(12);
    if (!q || len(q->p - vec2{hero.p.x, hero.p.z}) > 160) return;
    const vec3 p = door(*q);
    gDash.blip(p, 0xf4e6b0, BI_FRIEND, false, gTown.text(q->name));
    if (!near2(p, hero.p, 60, 12)) return;
    beacons.add(onLand(p), .9f, 0xf4e6b0, false);
    if (hero.mode != PM_FOOT || !near2(p, hero.p, 3, 4)) return;
    const std::string name = gTown.text(q->name);
    if (hero.heat > 0) return gDash.hint(name + ": not with the police at the door", .2f);
    if (prayed == gEnv.day) return gDash.hint(name + ": you have been in today", .2f);
    gDash.hint("E: sit in for an hour  (" + name + ")", .2f);
    if (!gKeys.act || places.busy()) return;
    gKeys.act = false;
    prayed = gEnv.day;
    places.dip([name] {
      gEnv.pass(60);
      hero.hp = std::min(1.f, hero.hp + .3f);
      good(karma.v < 0 ? 10.f : 6.f, "An hour of peace", name);  // more for those who need it
    });
  }
  void food() {
    if (!karma.box) return;
    const Town::Place *q = nearest(13);
    if (!q) return void(karma.box = false);
    const vec3 p = door(*q);
    gDash.blip(p, GOOD, BI_FRIEND, true, gTown.text(q->name));
    if (!gDash.pinOn) {
      gDash.task = std::string("Bring the food to ") + gTown.text(q->name);
      gDash.goalOn = true;
      gDash.goal = p;
    } else if (gDash.goalOn)
      gDash.clearJob();  // his own pin first
    if (!near2(p, hero.p, 90, 12)) return;
    beacons.add(onLand(p), 1.4f, GOOD);
    if (!near2(p, hero.p, hero.riding() ? 9.f : 3.f, 4)) return;
    if (hero.mode != PM_FOOT) return gDash.hint("Carry it to the door", .2f);
    if (hero.heat > 0) return gDash.hint("Lose the police first. These people have enough trouble.", .2f);
    karma.box = false;
    gDash.clearJob();
    good(12, "Food for those in need", gTown.text(q->name));
  }
  bool lost(vec3 p) const { return len2(flat(p - hero.p)) > 110 * 110; }
  // Somebody at a crosswalk he is walking up to.
  void seat() {
    std::vector<int> at;
    for (size_t i = 0; i < life.net.link.size(); i++) {
      const auto &l = life.net.link[i];
      if (l.kind != WalkNet::CROSS || l.len < 6 || l.len > 24) continue;
      const float d = len(flat(l.p - hero.p));
      if (d > 22 && d < 60 && fabsf(l.p.y - hero.p.y) < 5 && Driver::loaded(l.p)) at.push_back((int)i);
    }
    if (at.empty()) return;
    const auto &l = life.net.link[at[r.i((int)at.size())]];
    a = l.p, b = l.p + l.d * l.len, nd = l.nd, ph = l.ph;
    lady.put(C_FARE, a, atan2f(l.d.z, l.d.x));
    lady.look = ladyLook(r);
    ladySt = 1;
  }
  static bool clear(vec3 a, vec3 b) {  // nothing fast bears down on the crosswalk
    const vec3 m = (a + b) * .5f;
    for (auto &c : cars.v)
      if (c.on && len(c.v) > 2.5f && len(flat(c.p - m)) < 45 && dot(flat(m - c.p), c.v) > 0 && fabsf(cross(norm(flat(c.v)), flat(m - c.p)).y) < 9) return false;
    return true;
  }
  void old(float dt) {
    ladyT = std::max(0.f, ladyT - dt);
    if (!ladySt) {
      if (ladyT > 0 || hero.riding() || hero.heat > 0 || gEnv.hour < 8 || gEnv.hour > 20.5f || gEnv.rain > .5f) return;
      ladyT = 4;
      return seat();
    }
    lady.step(dt);
    if (!lady.on || lost(lady.p)) {
      lady.on = false;
      ladySt = 0;
      ladyT = 60;
      return;
    }
    const float d = len(flat(lady.p - hero.p));
    const bool foot = hero.mode == PM_FOOT;
    if (ladySt < 3) gDash.blip(lady.p, GOOD, BI_FRIEND, false, "Somebody needs a hand");
    if (ladySt == 1) {
      const vec3 w = hero.p - lady.p;
      if (d < 8) lady.face = atan2f(w.z, w.x);
      if (!foot || d > 2.4f || hero.heat > 0) return;
      gDash.hint("E: help her over the road", .2f);
      if (!gKeys.act) return;
      gKeys.act = false;
      ladySt = 2, wait = lone = 0;
      static const char *hi[] = {"Oh, bless you. They drive like maniacs here.", "Such nice manners. Slowly now, my hip is new.", "You remind me of my grandson. He is a dentist."};
      gDash.talk("OLD LADY", hi[r.i(3)]);
    } else if (ladySt == 2) {
      const bool started = len(flat(lady.p - a)) > 1.2f;
      lone = d > 5 || !foot ? lone + dt : 0;
      if (lone > 9 || hero.heat > 0) {
        gDash.talk("OLD LADY", "Well! I will manage by myself, thank you.");
        lady.walk(started ? b : a, 1.2f, started);
        ladySt = started ? 3 : 1;
        return;
      }
      if (!started) {  // the light, or a gap
        wait += dt;
        const bool go = nd >= 0 ? gMap.walk(nd, ph, gTime, 6) : clear(a, b) || wait > 12;
        if (!go || lone > 0) {
          gDash.hint(lone > 0 ? "She is waiting for you" : nd >= 0 ? "Wait for the light" : "Wait for a gap", .2f);
          lady.walk(a, 1);
          return;
        }
      }
      if (lone > .5f && len(flat(lady.p - b)) > 3)
        lady.walk(lady.p, 1);
      else if (len(flat(lady.to - b)) > .1f)  // once: walk() forgets how long she has been stuck
        lady.walk(b, 1.25f);
      if (lone <= 0) gDash.hint("Stay at her side", .2f);
      if (len(flat(lady.p - b)) > .8f) return;
      static const char *ty[] = {"There we are. Take a butterscotch, dear.", "My hero. And they say the young have no manners.", "Thank you, dear. Button up, it gets cold."};
      gDash.talk("OLD LADY", ty[r.i(3)]);
      good(8, "Helped an old lady", "She is over the road, and so is her shopping");
      hero.hp = std::min(1.f, hero.hp + .1f);
      const vec3 on = norm(flat(b - a));
      lady.walk(b + on * 2.f + vec3{-on.z, 0, on.x} * 30.f, 1.1f, true);
      ladySt = 3;
    }
  }
  void step(float dt) {
    karma.hear(dt);
    traffic.onCross = {0, 0, 0};
    if (!gTown.on || hero.dead || hero.busted) return;
    if (const int s = karma.step(); s != karma.step_) {
      const bool up = s > karma.step_;
      karma.step_ = s;
      shopping.dress(0, 0);
      gDash.say(Karma::title(s), up ? "People have noticed. So has your mirror" : "Word gets around, and you look the part", up ? GOOD : 0xff5a4a, 4);
    }
    if (ladySt == 2 && len(flat(lady.p - a)) > 1.2f && len(flat(lady.p - b)) > .8f) traffic.onCross = lady.p;
    if (missions.cur >= 0) {  // he has a job now: she gets over by herself
      if (ladySt == 2) ladySt = 3, lady.walk(b, 1.25f, true);
      lady.step(dt);
      return;
    }
    church();
    food();
    old(dt);
  }
  void draw(MB &m, const Snap &s, const View &v) {
    if (lady.on || replay.on) lady.draw(m, s, v, !gDash.line.empty() && gDash.line.front().who == "OLD LADY");
  }
};
static Deeds deeds;
