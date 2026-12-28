  // ==== the pumper: a call, there on the clock, out with it ====
  struct Alarm {
    int kind = 0, lane = -1;
    vec3 at, p, out;  // the lane before it; what burns; away from the wall
    std::string street;
    float near_ = 0;
    long pay = 0;
  } alarm;
  Missions::Slot engine_, burning;  // the truck of the job; the car that burns
  uint32_t blaze = 0;
  float took = 0, saved = 0;
  bool dressed_ = false;
  static bool hallAt(vec3 p, float r_) {
    for (auto &s : stands())
      if (s.kind == VK_PUMPER && len(s.at - vec2{p.x, p.z}) < r_) return true;
    return false;
  }
  static bool hallNear(vec3 p, float from, vec3 &o) {
    float best = 1e9f;
    for (auto &s : stands())
      if (const float d = len(s.at - vec2{p.x, p.z}); s.kind == VK_PUMPER && d < best && d > from) best = d, o = ground(s.at);
    return best < 1e8f;
  }
  static Vehicle *pumper() { return hero.riding() && hero.veh >= 0 && Fires::pumps(cars.v[hero.veh]) ? &cars.v[hero.veh] : nullptr; }
  static std::string hallName() {  // as he says it: Forest City Fire
    std::string s = gTown.say("fire", "");
    s += (s.empty() ? "" : " ") + gTown.say("fire2", "FIRE");
    for (size_t i = 1; i < s.size(); i++)
      if (s[i - 1] != ' ') s[i] = (char)tolower((unsigned char)s[i]);
    return s;
  }
  static const char *burns(int k) {
    static const char *N[] = {"Car on fire", "Dumpster on fire", "Grass fire", "Smoke from a kitchen"};
    return N[k];
  }
  static bool seenFrom(vec2 a, vec2 b) {  // no house between them
    for (int k = gTown.iz(std::min(a.y, b.y) - 30); k <= gTown.iz(std::max(a.y, b.y) + 30); k++)
      for (int i = gTown.ix(std::min(a.x, b.x) - 30); i <= gTown.ix(std::max(a.x, b.x) + 30); i++)
        for (auto &h : gTown.get(i, k).house)
          for (size_t n = 0, m = h.p.size() - 1; n < h.p.size(); m = n++) {
            const auto side = [](vec2 p, vec2 q, vec2 o) { return (q.x - p.x) * (o.y - p.y) - (q.y - p.y) * (o.x - p.x) > 0; };
            if (side(a, b, h.p[m]) != side(a, b, h.p[n]) && side(h.p[m], h.p[n], a) != side(h.p[m], h.p[n], b)) return false;
          }
    return true;
  }
  // Somewhere for it, in the map alone: nothing there is loaded yet.
  bool place_(Alarm &q) {
    const Lane &l = gMap.lane[q.lane];
    const TownRoad &w = gTown.road[l.road];
    vec3 d;
    const float s = l.len * r.r(.3f, .7f);
    q.at = gMap.at(q.lane, s, &d);
    const vec3 rt{-d.z, 0, d.x};
    const float edge = w.hw - Kit::offRoad(w, {q.at.x, q.at.z});
    if (q.kind == Fires::CAR) {
      q.p = q.at + rt * std::max(0.f, edge - 1.4f), q.out = d;
      return gTown.at(q.p.x, q.p.z) == TC_ROAD;
    }
    if (q.kind == Fires::GRASS) {
      const float o = edge + r.r(6, 13);
      q.p = q.at + rt * o;
      for (float a : {-3.f, 0.f, 3.f, 6.f})  // more or less all of it lawn or meadow
        for (float b : {-3.f, 3.f})
          if (const vec3 e = q.p + rt * a + d * b; gTown.at(e.x, e.z) != TC_GRASS) return false;
      return true;
    }
    for (int b = gTown.iz(q.at.z - 40); b <= gTown.iz(q.at.z + 40); b++)
      for (int a = gTown.ix(q.at.x - 40); a <= gTown.ix(q.at.x + 40); a++) {
        const TownTile &t = gTown.get(a, b);
        for (auto &h : t.house) {
          if (h.p.size() < 4 || h.y0 > .5f) continue;
          const bool home = h.kind == TB_HOUSE || h.kind == TB_ROW, shop = h.kind == TB_STORE || h.kind == TB_PLANT;
          if (q.kind == Fires::HOUSE ? !home : !shop) continue;
          for (size_t i = 0, j = h.p.size() - 1; i < h.p.size(); j = i++) {
            const vec2 e = h.p[j], u0 = h.p[i] - e, m = e + u0 * .5f, to = vec2{q.at.x, q.at.z} - m;
            const float L = len(u0), D = len(to);
            if (L < 3.5f || D > 34 || D < 9) continue;
            const vec2 u = u0 * (1 / L), n = dot(vec2{u.y, -u.x}, to) > 0 ? vec2{u.y, -u.x} : vec2{-u.y, u.x};
            if (dot(n, to) < D * (q.kind == Fires::HOUSE ? .85f : .3f)) continue;
            const vec2 o = m + n * 1.5f;
            if (!seenFrom({q.at.x, q.at.z}, m + n * .3f)) continue;
            if (q.kind != Fires::HOUSE) {
              const TownClass c = gTown.at(o.x, o.y);
              if (c != TC_LOT && c != TC_YARD && c != TC_PAVED) continue;
            }
            q.p = ground(o), q.out = {n.x, 0, n.y};
            return true;
          }
        }
      }
    return false;
  }
  bool ring_(int want = -1) {
    const int n = rank(FIRE);
    for (int k = 0; k < 20000; k++) {
      Alarm q;
      q.lane = r.i((int)gMap.lane.size());
      const Lane &l = gMap.lane[q.lane];
      if (l.link || l.right >= 0 || l.len < 50 || l.road < 0 || l.road >= (int)gTown.road.size()) continue;
      const TownRoad &w = gTown.road[l.road];
      if (w.rank < 4 || w.rank > 7 || w.tunnel() || w.bridge() || w.dips || w.low || w.hw < 3.4f || !*gTown.text(w.name)) continue;
      q.near_ = len(flat(l.p[0] - hero.p));
      if (q.near_ < 450 || q.near_ > 1500 + 500.f * n) continue;
      if (want >= 0) q.kind = want;
      else do q.kind = r.i(4);
      while ((q.kind == Fires::GRASS && !Fires::dry()) || (q.kind == alarm.kind && r.chance(.8f)));
      if (!place_(q)) continue;
      q.near_ = len(flat(q.at - hero.p)), q.street = nice(gTown.text(w.name));
      q.pay = lroundf((q.near_ * 1.35f / 12 + 130) / 60 * 52 * (1 + .08f * n) * (q.kind == Fires::HOUSE ? 1.3f : 1.f) / 5) * 5;
      alarm = q;
      return true;
    }
    return false;
  }
  void fireman(float dt) {  // in the cab without a job: E
    Vehicle *c = pumper();
    (void)dt;
    if (!c || missions.cur >= 0 || missions.restT > 0 || hero.heat > 0 || gigs.phone() || gDash.owned() || len(c->v) > .5f || gHose.gun) return;
    gDash.hint("E: take the next call", .2f);
    if (!gKeys.act) return;
    gKeys.act = false;
    if (gEnv.live) return gDash.hint("Calls are for your own game: others here would not see the fire", 4);
    if (!ring_()) return gDash.hint("A quiet night. Ask again", 3);
    alarmed(*c);
  }
  void alarmed(Vehicle &c) {
    missions.sideBegin(Missions::TRADE);
    drop();
    as = FIRE, st = 0, shape = 1, took = saved = 0, blaze = 0, burning = Missions::Slot(), engine_ = {c.id, c.gen};
    clock = whole = alarm.near_ * 1.35f / 12.5f + 30;
    if (!dressed_) player.look = Fires::gear_(player.look), dressed_ = true;
    snd.play(SX_PAGER, .8f), snd.play(SX_BELL, .6f);
    static const char *S[][2] = {{"A car, engine compartment, nobody in it. They have moved the other cars.", "Vehicle fire. The owner says it always did run hot."},
                                 {"Dumpster behind the store. It is close to the wall.", "Dumpster fire. An actual one, this time."},
                                 {"Grass along the road, and the wind is getting up.", "Grass fire. Somebody left a barbecue to look after itself. Again."},
                                 {"Smoke from a kitchen window. Everybody is out and counted, the cat too.", "Kitchen fire. Everybody is out on the lawn. Supper is not."}};
    gDash.talk("FIRE DISPATCH", hallName() + ". " + alarm.street + ". " + S[alarm.kind][r.i(2)]);
    gDash.hint("H: siren, hold it: horn. Cars make way for you", 6);
  }
  void fireOut() {  // the end of it, one way or another
    if (Fires::Blaze *b = fires.of(blaze)) b->his = false, b->met = b->cold > 0;  // burns on: then for those who come by themselves
    if (Vehicle *c = of(burning)) c->mission = false, c->health = std::min(c->health, .2f), c->engine = false, traffic.stray.push_back({c->id, c->gen, gTime});
    burning = Missions::Slot(), blaze = 0;
    fires.letGo();
    if (dressed_) dressed_ = false, shopping.dress(shopping.outfit, shopping.hair);
  }
  // Now that the ground there is loaded: the real wall, the real car.
  bool ignite() {
    const float late = took / std::max(1.f, whole), fuel = clampf(1 - .42f * powf(late, 1.3f), .15f, 1.f);
    if (alarm.kind == Fires::CAR) {
      const int k = std::array<int, 5>{VK_SALOON, VK_HATCH, VK_CROSS, VK_MINIVAN, VK_PICKUP}[r.i(5)], i = put(k, ground({alarm.p.x, alarm.p.z}), atan2f(alarm.out.z, alarm.out.x), cars.paintFor(k));
      if (i < 0) return false;
      cars.v[i].locked = true, burning = {i, cars.v[i].gen};
      blaze = fires.light(Fires::CAR, cars.v[i].p, .7f, i);
    } else if (alarm.kind == Fires::HOUSE) {
      const vec3 o = alarm.p + alarm.out * 4.f + vec3{0, W.ground(alarm.p.x, alarm.p.z, alarm.p.y + 1).y - alarm.p.y + 1.75f, 0}, d = alarm.out * -1.f;
      const vec3 u{-d.z, 0, d.x};
      vec3 best;
      float far_ = -1;
      for (float z : {0.f, 1.2f, -1.2f, 2.2f, -2.2f}) {  // flat for the width of a window, not a porch post
        const float a = W.ray(o + u * z, d, 9), b = W.ray(o + u * (z - .5f), d, 9), c = W.ray(o + u * (z + .5f), d, 9);
        if (a < 9 && fabsf(a - b) < .05f && fabsf(a - c) < .05f && a > far_) far_ = a, best = o + u * z + d * a;
      }
      if (far_ < 0) return false;
      blaze = fires.light(Fires::HOUSE, best, .7f, -1, alarm.out);
    } else
      blaze = fires.light(alarm.kind, {alarm.p.x, W.ground(alarm.p.x, alarm.p.z, alarm.p.y + 1).y, alarm.p.z}, .7f, -1, alarm.kind == Fires::BIN ? alarm.out : vec3{0, 0, 1});
    Fires::Blaze *b = fires.of(blaze);
    if (!b) return false;
    b->his = b->met = true;
    for (auto &q : b->s) q.fuel *= fuel;
    return true;
  }
  void fireJob(float dt) {
    Vehicle *t = of(engine_);
    if (giveUp("CALL GIVEN UP", "Another hall takes it", .3f, dt)) return;
    if (!t || t->wrecked) return failed("NO TRUCK", "The other halls have heard already", .1f);
    took += dt, clock -= dt;
    Fires::Blaze *b = fires.of(blaze);
    const vec3 f = b ? b->p : alarm.p;
    const float D = len(flat(hero.p - f));
    if (!b && D < 240 && tileReady(alarm.p)) {  // from far enough off that nobody sees it begin
      if (!ignite() && D < 60) {  // his own car stands there, or no such wall: the next one
        if (!ring_()) return failed("FALSE ALARM", "Somebody had burnt the toast", care[FIRE]);
        took = 0, clock = whole = alarm.near_ * 1.35f / 12.5f + 30;
        gDash.talk("FIRE DISPATCH", "Disregard, it was toast. But we have another one: " + alarm.street + ".");
        return;
      }
      b = fires.of(blaze);
    }
    if (!st) {
      if (!truckLost(pumper(), dt, [](const Vehicle &q) { return q.kind == VK_PUMPER; })) return;
      gDash.timer = std::max(0.f, clock);
      missions.goal(D < 80 ? f : alarm.at, std::string(burns(alarm.kind)) + " on " + alarm.street, 3, D > 80);
      if (clock < -180) return failed("TOO LATE", "Another hall was there first", .2f);
      if (b && D < 42 && len(t->v) < .5f) {
        st = 1, saved = clock > 0;
        gDash.talk("CAPTAIN", alarm.kind == Fires::HOUSE ? "Through the window, and low." : alarm.kind == Fires::GRASS ? "Start at the edge it is running to." : "Water on the hottest part, and do not stand in the smoke.");
        gDash.hint("Hold the button: the monitor on the roof. Or get out and take a hose at the panel: slower, but it lasts", 8);
      }
      return;
    }
    if (!b || len(t->p - f) > 160) return failed("CALL GIVEN UP", "You were needed there", .1f);
    const float hot = b->heat(), left = b->fuel();
    gDash.meter = hot, gDash.meterName = fmt("FIRE   SAVED SO FAR %d%%", (int)roundf(left * 100));
    missions.goal(f, "Put it out", .1f, false);
    if (!gHose.held && hero.mode == PM_FOOT) gDash.blip(t->p, 0x4aa8ff, BI_CAR, true);
    if (left < .03f) return failed("BURNED DOWN", "It is out. There was nothing left to burn", .05f);
    if (b->cold < 2.2f) return;
    shape = clampf(left * 1.15f, .1f, 1);
    const int n = rank(FIRE);
    const bool quick = saved > .5f;
    const long sum = std::max(25L, lroundf(alarm.pay * (.35f + .65f * shape + (quick ? .15f : 0)) / 5) * 5);
    const int pc = (int)roundf(left * 100);
    const int kind = alarm.kind;
    finish(FIRE, sum, fmt("%d%% saved", pc) + (quick ? ", there in good time" : ", a little late"));
    if (left > .5f) karma.add(3, "Put a fire out");
    static const char *G[] = {"The owner asks if you do weddings.", "One bin. Somewhere a raccoon is lighting a candle for you.", "The grass will be back in two weeks. So will the cigarettes.", "They will repaint. The neighbours have brought sandwiches."};
    gDash.talk("CAPTAIN", std::string(left > .5f ? G[kind] : "It is out, and nobody is hurt. That is what counts.") + promoted(FIRE, n));
  }
