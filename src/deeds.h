// ============================================================================
//  11c. GOOD DEEDS
//     A quiet hour in a church, an old lady who wants to get over the road,
//     a box of food from the grocer to people who need it. Where the churches
//     and kitchens are stands in the city pack (poi 12 and 13).
// ============================================================================
struct Deeds {
  static constexpr unsigned GOOD = 0x7af08a;
  bool hinted = false;  // of the first one, in this game
  int prayed = 0;     // day of the last visit to a church
  CastMember lady;
  int ladySt = 0;  // 1 waits at the kerb, 2 on his arm, 3 over the road and on her way
  vec3 a, b;       // the crosswalk
  int nd = -1, ph = 0;
  float ladyT = 25, wait = 0, lone = 0;
  Rng r{(uint32_t)time(nullptr) * 31u};

  void reset(int day, bool food) { hinted = false, prayed = day, karma.box = food, at = Church(), stop(), lady = CastMember(), ladySt = 0, ladyT = 25; }
  static void gift(const char *who) {
    if (gear.has(Gear::ROSE)) return;
    const std::string where = gear.give(Gear::ROSE);
    gDash.talk(who, "Here, dear. These always helped me with the weather.");
    gDash.say("ROSE-COLOURED GLASSES", "Yours now. " + where, 0xffa8c0, 6);
  }
  static void good(float k, const char *why, const std::string &line, const char *who) {
    gift(who);
    karma.add(k, why);
    karma.deeds++;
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
    l.age = 1;
    l.scale = .92f;
    l.bulk = .98f;
    return l;
  }
  // The church he is at: its building, if the map drew one there as a church, else the bare spot before its door.
  struct Church {
    const Town::Place *poi = nullptr;
    bool built = false;
    float base = 0;
    Kit::Church c;
    std::vector<vec2> p;
    vec3 spot(vec2 q, float y = 0) const {
      vec3 o = c.at(q, y);
      o.y += base;
      return o;
    }
  } at;
  std::vector<vec3> way;  // the way in, the next point first
  bool sits = false;      // no room to walk into: the hour begins at the door
  float goT = 0, slowT = 0, near_ = 0;
  void find(const Town::Place *q) {
    if (at.poi == q) return;
    at = Church();
    at.poi = q;
    way.clear();
    float best = 14;
    for (int j = -1; j <= 1; j++)
      for (int i = -1; i <= 1; i++) {
        const float x = q->p.x + i * 40, z = q->p.y + j * 40;
        if (!(x >= gTown.x0 && z >= gTown.z0 && x < gTown.x1 && z < gTown.z1)) continue;
        const TownTile &t = gTown.get(gTown.ix(x), gTown.iz(z));
        for (size_t n = 0; n < t.house.size(); n++) {
          const TownHouse &h = t.house[n];
          if (!Kit::isChurch(h) || h.y0 > 0 || gWrecks.of(Wrecks::id(t, (int)n)).down) continue;
          if (const float d = off(h.p, q->p); d < best) best = d, at.built = true, at.base = h.base, at.c = Kit::churchPlan(h), at.p = h.p;
        }
      }
  }
  static float off(const std::vector<vec2> &p, vec2 q) {  // metres from an outline, 0 within
    float d = 1e9f;
    bool in = false;
    for (size_t a = 0, b = p.size() - 1; a < p.size(); b = a++) {
      const vec2 e = p[a] - p[b];
      d = std::min(d, len(q - p[b] - e * clampf(dot(q - p[b], e) / std::max(.01f, dot(e, e)), 0, 1)));
      if ((p[a].y > q.y) != (p[b].y > q.y) && q.x < (p[b].x - p[a].x) * (q.y - p[a].y) / (p[b].y - p[a].y) + p[a].x) in = !in;
    }
    return in ? 0 : d;
  }
  // Round the corners of a building to the door that is the least walk away.
  void route() {
    way.clear();
    sits = !at.built || !at.c.open;
    if (!at.built) {
      way = {onLand(door(*at.poi))};
      return;
    }
    const Kit::Church &c = at.c;
    float x1 = c.nx1, z1 = c.T.b;
    for (auto &d : c.door) x1 = std::max(x1, d.p.x);
    const vec2 lo{c.nx0 - 2, -z1 - 2}, hi{x1 + c.approach - .2f, z1 + 2}, C[] = {{hi.x, lo.y}, {hi.x, hi.y}, {lo.x, hi.y}, {lo.x, lo.y}};
    const float A = hi.y - lo.y, B = hi.x - lo.x, L = 2 * (A + B);
    const auto along = [&](vec2 q) {  // where on the walk round it, from the front left corner
      q = {clampf(q.x, lo.x, hi.x), clampf(q.y, lo.y, hi.y)};
      const float d[] = {hi.x - q.x, hi.y - q.y, q.x - lo.x, q.y - lo.y};
      const int e = int(std::min_element(d, d + 4) - d);
      return e == 0 ? q.y - lo.y : e == 1 ? A + hi.x - q.x : e == 2 ? A + B + hi.y - q.y : A + B + A + q.x - lo.x;
    };
    const float K[] = {0, A, A + B, 2 * A + B}, s = along(c.local(hero.p));
    float least = 1e9f;
    if (c.open)
      for (auto &d : c.door)  // on the steps or in the doorway already: straight in
        if (const vec2 e = c.local(hero.p) - d.p; fabsf(e.x * d.n.y - e.y * d.n.x) < d.w * .5f && dot(e, d.n) < c.approach && dot(e, d.n) > -d.in - 1.1f) {
          way = {at.spot(d.p - d.n * (d.in + 1.1f), at.c.floor)};
          return;
        }
    for (auto &d : c.door) {
      const vec2 out = d.p + d.n * c.approach;
      const float e = along(out);
      for (float w : {1.f, -1.f}) {
        const float go = fmodf((e - s) * w + 2 * L, L);
        if (go >= least) continue;
        least = go;
        std::vector<std::pair<float, vec2>> k;
        for (int i = 0; i < 4; i++)
          if (const float f = fmodf((K[i] - s) * w + 2 * L, L); f < go) k.push_back({f, C[i]});
        std::sort(k.begin(), k.end(), [](auto &a, auto &b) { return a.first < b.first; });
        way.clear();
        for (auto &q : k) way.push_back(at.spot(q.second));
        way.push_back(at.spot(out));
        if (!c.open)
          way.push_back(at.spot(d.p + d.n * .8f));
        else
          way.push_back(at.spot(d.p + d.n * .4f, at.c.floor)), way.push_back(at.spot(d.p - d.n * (d.in + 1.1f), at.c.floor));
      }
    }
  }
  void hour(const std::string &name) {
    prayed = gEnv.day;
    places.dip([name] {
      if (!gEnv.live) gEnv.pass(60);
      hero.hp = std::min(1.f, hero.hp + .3f);
      stamps.earn(Stamps::PEW);
      good(karma.v < 0 ? 10.f : 6.f, "An hour of peace", name, "A LADY IN THE NEXT PEW");  // more for those who need it
    });
  }
  void church(float dt) {
    const Town::Place *q = nearest(12);
    const bool walks = !way.empty();
    if (!q || len(q->p - vec2{hero.p.x, hero.p.z}) > 160) return void(walks ? stop() : (void)0);
    if (!walks) find(q);
    const std::string name = gTown.text(at.poi->name);
    const vec3 p = at.built ? at.spot(at.c.door[0].p + at.c.door[0].n * 1.6f) : door(*at.poi);
    gDash.blip(p, 0xf4e6b0, BI_FRIEND, false, gTown.text(at.poi->name));
    if (walks) return step_(dt, name);
    if (hero.mode != PM_FOOT && (hero.mode != PM_BOARD || sk8.st != SK_GROUND || sk8.tow >= 0 || sk8.towCan >= 0)) return;
    const vec2 h{hero.p.x, hero.p.z};
    const bool in = at.built && at.c.inside(at.c.local(hero.p)) && fabsf(hero.p.y - at.base - CURB - at.c.floor) < 1.5f;
    if (!in && (at.built ? off(at.p, h) > 11 || fabsf(hero.p.y - at.base) > 4 : !near2(p, hero.p, 9, 4))) return;
    const bool done = prayed == gEnv.day;
    if (!in && nearer()) return;
    if (hero.heat > 0) return gDash.hint(name + ": not with the police behind you", .2f);
    if (done && (in || !at.built || !at.c.open)) return gDash.hint(name + ": you have sat in today", .2f);
    gDash.hint((in ? "E: sit in for an hour  (" : "E: go in  (") + name + ")", .2f);
    if (!gKeys.act || places.busy()) return;
    gKeys.act = false;
    if (in) return hour(name);
    if (hero.mode == PM_BOARD) player.leaveBoard();
    route();
    goT = slowT = 0, near_ = 1e9f;
    player.lead({1e-3f, 0, 0});
  }
  // Something else at arm's length that E is for: it comes first.
  bool nearer() const {
    if (ladySt && ladySt < 3 && len(flat(lady.p - hero.p)) < 6) return true;
    for (auto &q : PICKS)
      if (q.price && len(flat(q.p - hero.p)) < 2.5f) return true;
    return len(flat(SAFE.p - hero.p)) < 3 || len(flat(MOTORS.p - hero.p)) < 3;
  }
  void stop() { way.clear(); }
  void step_(float dt, const std::string &name) {
    if (hero.mode != PM_FOOT || hero.heat > 0 || !player.led || gKeys.act.hit) return gKeys.act.hit = false, stop();  // he has thought better of it
    float left = len(flat(way[0] - hero.p));
    for (size_t i = 1; i < way.size(); i++) left += len(flat(way[i] - way[i - 1]));
    gDash.own((at.built && at.c.door.size() < 2 ? "In by the front door" : "In by the nearest door") + (left > 12 ? fmt(", %.0f m.", ceilf(left / 5) * 5) : std::string(".")) + "  Any key: stop");
    vec3 d = flat(way[0] - hero.p);
    if (len(d) < .45f) {
      way.erase(way.begin());
      slowT = 0, near_ = 1e9f;
      if (way.empty()) {
        stop();
        if (sits && prayed != gEnv.day) hour(name);
        return;
      }
      d = flat(way[0] - hero.p);
    }
    goT += dt;
    if (len(d) < near_ - .15f) near_ = len(d), slowT = 0;
    if ((slowT += dt) > 1.6f || goT > 45) {  // a tree, a fence, another house: the rest of the way in the dark
      const vec3 to = way.back(), was = way.size() > 1 ? way[way.size() - 2] : way.back() - d;
      stop();
      const bool sat = sits && prayed != gEnv.day;
      places.dip([to, was, sat] {
        if (sat && !gEnv.live) gEnv.pass(60);
        const vec3 f = flat(to - was);
        player.toFoot(onLand(to + vec3{0, .4f, 0}), atan2f(f.z, f.x));
        mcam.yaw = cam.yaw = hero.yaw;
      });
      if (sat) stamps.earn(Stamps::PEW), gift("A LADY IN THE NEXT PEW"), prayed = gEnv.day, karma.add(karma.v < 0 ? 10.f : 6.f, "An hour of peace");
      return;
    }
    player.lead(norm(d) * (way.size() < 2 ? .6f : 1.f));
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
    stamps.earn(Stamps::FOOD);
    good(12, "Food for those in need", gTown.text(q->name), "SOMEBODY AT THE DOOR");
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
    lady.heeds = true;
    ladySt = 1;
    if (!gear.has(Gear::ROSE) && !hinted) hinted = true, gDash.hint("Somebody at the crosswalk could use a hand: walk up to the green light", 7);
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
      const bool late = gEnv.hour < 8 || gEnv.hour > 20.5f || gEnv.rain > .5f;  // the first one is out whatever the hour: he is to meet her early on
      if (ladyT > 0 || hero.riding() || hero.heat > 0 || (late && gear.has(Gear::ROSE)) || W.mallAt(hero.p)) return;
      ladyT = 4;
      return seat();
    }
    lady.step(dt);
    if (!lady.on || lost(lady.p)) {
      lady.on = false;
      ladySt = 0;
      ladyT = gear.has(Gear::ROSE) ? 60 : 15;
      return;
    }
    const float d = len(flat(lady.p - hero.p));
    const bool foot = hero.mode == PM_FOOT;
    if (ladySt < 3) gDash.blip(lady.p, GOOD, BI_FRIEND, false, "Somebody needs a hand");
    if (ladySt == 1) {
      if (hero.heat <= 0) beacons.add(onLand(lady.p), .8f, GOOD);  // among the others at the light nobody finds her
      const vec3 w = hero.p - lady.p;
      if (d < 8) lady.face = atan2f(w.z, w.x);
      if (!foot || d > 3.5f || hero.heat > 0) return;  // no further: shop doors and carts want E too
      gDash.hint("E: help her over the road", .2f);
      if (!gKeys.act) return;
      gKeys.act = false;
      ladySt = 2, wait = lone = 0;
      static const char *hi[] = {"Oh, bless you. They never slow down on this street.", "Such nice manners. Slowly now, my hip is new.", "You remind me of my grandson. He is a dentist."};
      gDash.talk("OLD LADY", hi[r.i(3)]);
    } else if (ladySt == 2) {
      const bool started = len(flat(lady.p - a)) > 1.2f;
      lone = d > 7 || !foot ? lone + dt : 0;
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
      stamps.earn(Stamps::LADY);
      good(8, "Helped an old lady", "She is over the road, and so is her shopping", "OLD LADY");
      hero.hp = std::min(1.f, hero.hp + .1f);
      const vec3 on = norm(flat(b - a));
      lady.walk(b + on * 2.f + vec3{-on.z, 0, on.x} * 30.f, 1.1f, true);
      ladySt = 3;
    }
  }
  void step(float dt) {
    karma.hear(dt);
    lowBridge.hear(dt);
    traffic.onCross = {0, 0, 0};
    if (hero.dead || hero.busted) stop();
    if (!gTown.on || hero.dead || hero.busted) return;
    if (const int s = karma.step(); s != karma.step_) {
      const bool up = s > karma.step_;
      karma.step_ = s;
      shopping.me.v[Person::OWN] = 0;
      shopping.dress(0, shopping.me.made() ? shopping.hair : 0);  // his hair is his own once he has made himself
      gDash.say(Karma::title(s), up ? "People have noticed. So has your mirror" : "Word gets around, and you look the part", up ? GOOD : 0xff5a4a, 4);
    }
    if (ladySt == 2 && len(flat(lady.p - a)) > 1.2f && len(flat(lady.p - b)) > .8f) traffic.onCross = lady.p, traffic.crossTo = b;
    if (missions.cur >= 0 && !way.empty()) stop();
    if (missions.cur >= 0) {  // he has a job now: she gets over by herself
      if (ladySt == 2) ladySt = 3, lady.walk(b, 1.25f, true);
      lady.step(dt);
      return;
    }
    food();
    old(dt);
    church(dt);
  }
  void draw(MB &m, const Snap &s, const View &v) {
    if (lady.on || replay.on) lady.draw(m, s, v, !gDash.line.empty() && gDash.line.front().who == "OLD LADY");
  }
};
static Deeds deeds;
