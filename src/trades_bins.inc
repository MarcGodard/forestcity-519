  // ==== the garbage round: he drives, two at the back walk. What stands there, and when, is collection.h ====
  struct Hand {
    uint32_t set = 0;  // id of the house, 0: on his step
    int item = -1;
    bool has = false, back = false, off = false;  // has: it is in his hands, back: and empty. off: down from the truck
    float t = 0;
    Look look;
    int lk = 0;
  } hand[2];
  int houses = 0, aim = 0, things = 0;
  float packT = 0, lostT = 0;
  vec2 area{0, 0};
  std::set<uint32_t> been;
  static Vehicle *packer() { return hero.riding() && hero.veh >= 0 && hauls(cars.v[hero.veh].kind, cars.v[hero.veh].col) && !cars.v[hero.veh].wrecked ? &cars.v[hero.veh] : nullptr; }
  static int binsOf(const Vehicle &c) { return hauls(c.kind, c.col) - 1; }  // 0 garbage and green bins, 1 blue boxes
  static Rounds::Set *house(uint32_t id) {
    for (auto &o : rounds.set)
      if (o.id == id) return &o;
    return nullptr;
  }
  // The nearest side street where it is the day. False: not today.
  static bool dueNear(vec2 &at) {
    float bd = 6000;
    const int day = Rounds::dayFor();
    for (auto &q : gTown.road) {
      if (q.rank < 5 || q.rank > 7 || q.fwd + q.back > 2 || q.tunnel() || q.bridge() || q.dips || q.p.empty() || !*gTown.text(q.name) || !q.town()) continue;
      const vec3 m = q.p[q.p.size() / 2];
      const float d = len(vec2{m.x - hero.p.x, m.z - hero.p.z});
      if (d > bd || !Rounds::due(m, day)) continue;
      int n = 0;
      Kit::housesNear({m.x, m.z}, 60, [&](const TownHouse &h) { n += Kit::dwelling(h); });
      if (n >= 6) bd = d, at = {m.x, m.z};
    }
    return bd < 6000;
  }
  int dueDay = -1;  // asked for that day and place: is there a round to start?
  vec2 dueAt{0, 0};
  bool isDue = false;
  void binman() {  // in the cab without a job: E
    Vehicle *c = packer();
    if (!c || missions.cur >= 0 || missions.restT > 0 || hero.heat > 0 || gigs.phone() || gDash.owned() || len(c->v) > .5f) return;
    if (gEnv.live) return;
    if (gEnv.hour < 7 || gEnv.hour > 11.5f) return gDash.hint("The rounds start from 7 to 11:30 AM, Monday to Friday", .2f);
    if (Rounds::holiday(gEnv.day)) return gDash.hint("No collection today: a holiday", .2f);
    if (const vec2 p{hero.p.x, hero.p.z}; dueDay != gEnv.day || len(p - dueAt) > 400) dueDay = gEnv.day, dueAt = p, isDue = dueNear(area);
    if (!isDue) return gDash.hint("No street round here has its collection today", .2f);
    gDash.hint("E: start a round, two at the back", .2f);
    if (!gKeys.act) return;
    gKeys.act = false;
    if (!dueNear(area)) return void(isDue = false);
    missions.sideBegin(Missions::TRADE);
    drop();
    as = BINS, shape = 1, knockT = sayT = lostT = packT = 0, houses = things = 0, aim = 10 + 3 * rank(BINS), been.clear();
    for (auto &h : hand) h = Hand(), h.look = rounds.clothes(), h.lk = gWardrobe.put(h.look);
    clock = whole = len(area - vec2{hero.p.x, hero.p.z}) * 1.35f / 6 + aim * 27.f + 90;
    rounds.hold(binsOf(*c), ground(area));
    gigs.feelStart();
    gDash.talk("CREW", r.chance(.5f) ? "Stop just past the things, so that we have them at the back. And stop, please. Really stop." : "Morning. We walk, you drive. Nobody jumps until it stands.");
  }
  void crewIn(Vehicle *c) {  // all aboard, and what was in their hands stands where it was
    for (int k = 0; k < 2; k++) {
      Hand &h = hand[k];
      if (Rounds::Set *o = h.set ? house(h.set) : nullptr; o && h.item >= 0 && h.item < o->n) {
        o->it[h.item].his = false;
        if (h.has) o->it[h.item].p = o->it[h.item].home;
      }
      h.set = 0, h.item = -1, h.has = h.back = h.off = false;
      missions.act[k].on = false;
      if (c) c->crew[k] = as == BINS ? h.lk : 0;
    }
  }
  void round_(float dt) {
    Vehicle *c = packer();
    clock -= dt, sayT = std::max(0.f, sayT - dt), knockT = std::max(0.f, knockT - dt);
    if (hero.veh < 0 || !c) {  // they wait at the truck
      Vehicle *b = of(lorry);
      crewIn(b);
      if (giveUp("ROUND LEFT", "The two at the back take the bus home", .4f, dt)) return void(b ? (b->crew[0] = b->crew[1] = 0) : 0);
      if (!truckLost(nullptr, dt, [](const Vehicle &q) { return hauls(q.kind, q.col) > 0; }) && as != BINS && b) b->crew[0] = b->crew[1] = 0;
      return;
    }
    lorry = {c->id, c->gen}, away = 0;
    if (quitT > 0 && gKeys.retry.hit) crewIn(c), c->crew[0] = c->crew[1] = 0;
    if (giveUp("ROUND LEFT", "The two at the back take the bus home", .4f, dt)) return;
    const int kind = binsOf(*c);
    float bad;
    const int f = gigs.feel(dt, bad, 9);
    if (f & 1 && knockT <= 0) {
      shape = std::max(0.f, shape - .08f - bad * .3f), knockT = 1.5f;
      if (sayT <= 0) gDash.talk("CREW", "Hey! There are people on the back of this!"), sayT = 9;
    }
    gDash.timer = std::max(0.f, clock);
    gDash.countName = "HOUSES", gDash.count = houses, gDash.countMax = aim;
    // the blade sweeps after everything that is tipped in
    if (packT > 0) packT = std::max(0.f, packT - dt), c->run[0] = 1 - packT / 1.8f;
    else c->run[0] = 0;
    const vec3 mouth = c->at({-4.3f, 0, 0});
    const float v = len(c->v);
    bool out = false;
    for (auto &h : hand) out |= h.off;
    if (out && v > 1.6f) {
      if (sayT <= 0) gDash.talk("CREW", "Wait! We are not on yet!"), sayT = 6, shape = std::max(0.f, shape - .05f);
      if (len(flat(missions.act[hand[0].off ? 0 : 1].p - mouth)) > 22) crewIn(c), out = false;
    }
    for (int k = 0; k < 2; k++) work(*c, k, kind, v, mouth, dt);
    Rounds::Set *best = nullptr;  // where to next
    float bd = 1e9f;
    const vec3 ahead = c->at({4, 0, 0});
    for (auto &o : rounds.set)
      if (o.shown && Rounds::open(o, kind))
        if (const float d = len(flat(o.p - ahead)) + (dot(o.p - c->p, c->fwd()) < -7 ? 45.f : 0); d < bd) bd = d, best = &o;
    if (best && len(flat(best->p - hero.p)) < 230) {
      lostT = 0;
      missions.goal(best->p, out ? "Let them load" : v < .4f && reach_(mouth, best->p) ? "Let them load" : kind ? "Blue boxes: stop just past the next ones" : "Garbage and green bins: stop just past the next ones", 1.2f, !out);
      if (!out && v > .4f && v < 6 && reach_(mouth, best->p)) gDash.hint("Good. Stop here", .2f);
    } else {
      const vec3 to = ground(area);
      if (len(flat(to - hero.p)) < 70 && (lostT += dt) > 5) {  // all gone here
        lostT = 0;
        const vec2 was = area;
        if (!dueNear(area) || len(area - was) < 60) aim = std::max(1, houses);
        else rounds.hold(kind, ground(area));
      }
      missions.goal(to, "Drive to where it is collection day", 3, false);
    }
    if (out || packT > 0 || (houses < aim && clock > -240 && gEnv.hour < 17)) return;
    if (!houses) {
      crewIn(c), c->crew[0] = c->crew[1] = 0;
      return failed("ROUND OVER", "Nobody came, and the bins still stand there", .3f);
    }
    const int n = rank(BINS);
    const float share_ = (float)houses / std::max(1, aim);
    const long sum = std::max(20L, lroundf((whole / 60 * 44 * (1 + .08f * n) * share_ * (.5f + .5f * shape) * (clock > 0 ? 1.1f : .85f)) / 5) * 5);
    crewIn(c), c->crew[0] = c->crew[1] = 0;
    const int h_ = houses, t_ = things;
    finish(BINS, sum, fmt("%d houses, %d things, ", h_, t_) + (clock > 0 ? "home before lunch" : "a long morning"));
    karma.add(2, "Clean streets");
    gDash.talk("CREW", std::string(shape > .9f ? "Good stops. The last driver thought we could fly." : "We walk home. No offence.") + promoted(BINS, n));
  }
  Missions::Slot lorry;
  static bool reach_(vec3 mouth, vec3 p) { return len(flat(p - mouth)) < 8.5f; }
  void work(Vehicle &c, int k, int kind, float v, vec3 mouth, float dt) {
    Hand &h = hand[k];
    CastMember &a = missions.act[k];
    const vec3 foot = c.at({-4.9f, .3f, k ? .7f : -.7f});
    c.crew[k] = h.off ? 0 : h.lk;
    h.t += dt;
    Rounds::Set *o = h.set ? house(h.set) : nullptr;
    if (!h.off) {
      if (v > .3f) h.t = 0;
      if (v > .3f || h.t < .5f + .3f * k) return;
    }
    const auto next = [&] {  // the nearest thing nobody has
      float bd = 1e9f;
      h.set = 0, h.item = -1;
      for (auto &q : rounds.set)
        if (q.shown && q.laid && reach_(mouth, q.p))
          for (int i = 0; i < q.n; i++)
            if (Rounds::waits(q.it[i], q, kind))
              if (const float d = len(flat(q.it[i].p - (h.off ? a.p : foot))); d < bd) bd = d, h.set = q.id, h.item = i;
      if (h.set) house(h.set)->it[h.item].his = true;
      h.has = false, h.t = 0;
    };
    if (h.set && (!o || h.item >= o->n)) h.set = 0, h.item = -1, h.has = false, o = nullptr;
    if (!h.set) {
      if (v < .3f) next();
      if (h.set && !h.off) h.off = true, a.put(C_FARE, foot, c.yaw() + PI), a.look = h.look;
      if (!h.set && h.off) {  // back on
        a.walk(foot, 2.2f);
        if (len(flat(a.p - foot)) < 1.0f || h.t > 9) h.off = false, a.on = false, h.t = 0;
      }
      return;
    }
    Rounds::Item &m = o->it[h.item];
    if (!h.has) {
      a.walk(m.p, 2.1f);
      if (len(flat(a.p - m.p)) > .95f && h.t < 9) return;
      h.has = true, h.back = false, h.t = 0;
      return;
    }
    m.p = a.p + yawDir(a.yaw) * .48f + vec3{0, .28f, 0}, m.yaw = a.yaw;
    if (h.back) {  // the empty one goes where it came from
      a.walk(m.home, 2.1f);
      if (len(flat(a.p - m.home)) > .7f && h.t < 9) return;
      m.p = m.home, m.his = false;
      h.set = 0, h.item = -1, h.has = h.back = false, h.t = 0;
      return;
    }
    a.walk(foot, 1.8f);
    if (len(flat(a.p - foot)) > .8f && h.t < 9) return;
    rounds.fetch_(*o, m);
    things++, packT = std::max(packT, 1.8f);
    noiseAt(m.st == Rounds::GONE ? SX_THUD : SX_DEBRIS, mouth, .4f, .9f), noiseAt(SX_PACKER, mouth, .35f, 1);
    if (!Rounds::open(*o, kind) && been.insert(o->id).second) houses++;
    if (m.st == Rounds::GONE) m.his = false, h.set = 0, h.item = -1, h.has = false;
    else h.back = true;
    h.t = 0;
  }
