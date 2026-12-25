// ============================================================================
//  16e. RIDING TRAINS
//     As a passenger: a coach that stands at the station, a seat by the window,
//     out of town and a day somewhere else. Or on a freight car: he runs beside
//     it, grabs the ladder, climbs to the roof, walks from car to car, ducks
//     under bridges and jumps off before the city ends. Where the train is
//     follows from the clock alone (trains.h), so nothing waits for him.
//     The mode is PM_RIDE as on the bus; gRail in trains.h says it is a train.
// ============================================================================
struct Rails {
  enum { OFF, COACH, LADDER, ROOF };
  static constexpr float FLOOR = 1.30f, SEAT = FLOOR + .46f, PITCH = 1.67f;
  Trains::Train t;           // his train as it is now
  vec3 l;                    // where he is on the car: along it, above the rails, to its right
  float yaw = 0, ph = 0, sp = 0, hop = -1, since = 0, rode = 0, side = 1, ducked = 0, told = 0;
  float go = 0, across = 0;
  bool enter = false, jump = false, crouch = false;
  const char *to = "";
  int fare = 0;
  float watchT = 0;

  // ---- frames ----
  struct Axes {
    vec3 c, f, n;  // middle on the rails, along, to the right
    vec3 at(vec3 q) const { return c + f * q.x + vec3{0, q.y, 0} + n * q.z; }
    vec3 local(vec3 p) const {
      const vec3 d = p - c;
      const float x = dot(flat(d), norm(flat(f)));
      return {x, d.y - f.y * x, dot(d, n)};
    }
  };
  static Axes axes(const Trains::Train &t, int j) {
    const auto q = trains.pose(t, j);
    return {q.c, q.f, norm(cross(q.f, vec3{0, 1, 0}))};
  }
  bool find() {
    for (int i = 0; i < trains.runs; i++)
      if (trains.run[i].id == gRail.id && trains.run[i].line == gRail.line) return t = trains.run[i], true;
    return false;
  }
  static const Trains::Entry &entry(const Trains::Train &t) {
    int n;
    return Trains::plan(n)[t.entry];
  }
  static float roofOf(const Trains::Train &t, int j) {  // what stands there, as Trains::draw() has it
    if (j < t.locos) return 0;
    const int k = Trains::lookOf(t, j);
    return k == Trains::M_TANK ? 4.2f : k == Trains::M_FLAT ? 3.65f : k == Trains::M_HOPPER ? 4.2f : 4.3f;
  }

  // ---- on and off ----
  void start(int how, const Trains::Train &q, int j, vec3 at) {
    gRail = {how, q.id, q.line, j};
    t = q, l = at, since = rode = told = 0, hop = -1;
    player.aiming = false;
    hero.mode = PM_RIDE, hero.veh = -1;
    player.sinceMode = 0;
    mcam.mode = how == COACH ? 0 : 1;
  }
  void end() { gRail.on = 0; }
  void off(vec3 out, float hard) {  // leaves the freight car with its speed. hard: how badly he lands, 0 no harm
    const Axes a = axes(t, gRail.car);
    const vec3 v = flat(a.f) * t.v;
    const bool roof = gRail.on == ROOF;
    hero.p = a.at(l) + out * .5f;
    end();
    if (fabsf(t.v) < 3.2f && !roof) {
      player.toFoot(onLand(hero.p + vec3{0, .6f, 0}), atan2f(v.z + out.z * .1f, v.x + out.x * .1f));
      player.hv = v * .8f;
    } else {
      player.toFoot(hero.p, atan2f(a.f.z, a.f.x));
      player.thrown(v + out * 3.2f + vec3{0, roof ? 1.2f : 1.6f, 0});
      if (hard > 0) hero.hurt(hard);
    }
    if (rode > 60) gDash.say(rode > 995 ? fmt("%.1f KM", rode / 1000) : fmt("%d M", (int)rode / 10 * 10), hero.dead ? "And then the ground." : "By rail, without a ticket.", 0xe8b0ff, 3.5f);
  }
  // The harm of a jump: by how fast it goes and from how high. Who tucks in (X) and rolls gets away with half.
  float harm() const { return std::max(0.f, (fabsf(t.v) - 4) * .035f + (gRail.on == ROOF ? .16f : 0)) * (crouch ? .4f : 1); }

  // ---- every tick ----
  void keys(const Input &in) {
    enter |= in.hit[K_ENTER], jump |= in.hit[K_OLLIE], crouch = in.down[K_X];
    go = in.along(), across = in.across();
    if (fabsf(go) < .3f) go = 0;
  }
  void step(float dt) {
    if (trains.line.empty() || gRail.on > ROOF) return;  // above that: fair.h
    if (gRail.on && hero.mode != PM_RIDE) end();
    if (gRail.on) {
      const bool f = enter, j = jump;
      enter = jump = false;
      if (!find()) return lost();
      if (hero.dead || hero.busted) return off(axes(t, gRail.car).n * side, 0);
      since += dt;
      gRail.on == COACH ? coach(dt, f) : freight(dt, f, j);
    } else {
      enter = jump = false;
      if (hero.mode == PM_FOOT && !hero.dead && !hero.busted && !missions.talking() && !places.busy() && !gigs.phone()) {
        if (Parts::freight) beside();
        if (Parts::coach && !gDash.owned()) platform();
      }
      if (gear.on(Gear::WATCH)) watch(dt);
    }
  }
  void lost() {  // the train has left the timetable under him
    end();
    if (len(hero.p - onLand(hero.p + vec3{0, 1, 0})) > 60) hero.p = SAFE.p;
    player.toFoot(Player::freeNear(onLand(hero.p + vec3{0, 1, 0}), hero.p.y + 1), hero.yaw);
  }
  void still() {
    const Axes a = axes(t, gRail.car);
    hero.p = a.at(l), hero.v = flat(a.f) * t.v, hero.yaw = atan2f(a.f.z, a.f.x) + yaw;
  }

  // ---- as a passenger ----
  static constexpr float ST_X = 242, ST_Z = 290, PLATFORM = 12;
  static float seatX(int k) { return -6.75f + k * PITCH; }
  void platform() {
    if (hero.heat > 0 || missions.cur >= 0) return;
    for (int i = 0; i < trains.runs; i++) {
      const Trains::Train &q = trains.run[i];
      if (q.kind != Trains::COACHES || !trains.close[i] || fabsf(q.v) > .15f) continue;
      const auto &e = entry(q);
      if (e.no == 83) continue;
      for (int j = q.locos; j < q.n(); j++) {
        const Axes a = axes(q, j);
        const vec3 p = a.local(hero.p);
        if (fabsf(p.x) > 9 || fabsf(p.z) > 3.6f || fabsf(p.y) > 2) continue;
        const int cost = price(e.to);
        gDash.own(fmt("E: get on the %s to %s, $%d return", Env::clock(e.off).c_str(), e.to, cost));
        if (!gKeys.act) return;
        gKeys.act = false;
        if (!places.spend(cost)) return;
        const int k = 2 + (q.id * 7 + j) % 5;
        side = p.z > 0 ? 1 : -1, to = e.to, fare = cost;
        start(COACH, q, j, {seatX(k) - .12f, SEAT, side * 1.02f});
        yaw = 0;
        mcam.yaw = atan2f(a.f.z, a.f.x) + side * .7f, mcam.pitch = .02f;
        gDash.talk("CONDUCTOR", fmt("Welcome aboard. This is train %d to %s. Please keep your feet off the seats.", e.no, e.to), 5);
        return;
      }
    }
  }
  // On the platform with no train in: to wait for the next one. The last thing in a tick to want E, so whatever else is there has it, see game.h.
  void ask() {
    if (!Parts::coach || trains.line.empty() || gRail.on || gEnv.live || hero.mode != PM_FOOT || hero.dead || hero.busted || hero.heat > 0) return;
    if (len(vec2{hero.p.x - ST_X, hero.p.z - ST_Z}) > 45 || missions.cur >= 0 || missions.talking() || places.busy() || gigs.phone() || gDash.owned() || Keys::spoken(Keys::RANKS)) return;
    float off = 99;
    for (size_t w = 0; w < trains.line.size(); w++) off = std::min(off, trains.nearD[w]);
    if (!gEnv.calm && fabs(gEnv.lag) > .01) {  // trains that got ahead while he rode a bus go by the clock on the wall again, as long as none is to be seen
      bool any = false;
      for (int i = 0; i < trains.runs; i++) any |= trains.close[i];
      if (!any) gEnv.lag = 0;
    }
    const float h = gEnv.railHour();
    const Trains::Entry *e = Trains::nextOut(h);
    if (!e) return;
    const float w = fmodf(e->at - h + 48, 24.f);
    if (w > 23.5f) return;  // it is coming in
    if (off > PLATFORM) {
      if (gDash.tipT <= .4f) gDash.hint(fmt("London station. Next train: the %s to %s. Wait for it beside the tracks", Env::clock(e->off).c_str(), e->to), .4f);
      return;
    }
    gDash.own(fmt("E: wait for the %s to %s", Env::clock(e->off).c_str(), e->to));
    if (!gKeys.act.hit) return;  // only looks: to ask would claim the key
    gKeys.act = false;
    places.dip([w] { gEnv.pass(std::max(0.f, w * 60 - .8f)); });  // it is rolling in
  }
  static int price(const char *to) { return !strcmp(to, "Toronto") ? 60 : !strcmp(to, "Windsor") ? 55 : 30; }
  void coach(float dt, bool f) {
    const auto &e = entry(t);
    rode += fabsf(t.v) * dt;
    const bool stands = fabsf(t.v) < .15f && rode < 30;
    l.y = SEAT + (fabsf(t.v) > 1 ? .004f * sinf(gTime * 11) : 0);
    still();
    if (stands) {
      gDash.hint(fmt("Leaves at %s.   [F] Get off again", Env::clock(e.off).c_str()), .2f);
      if (f) {
        const vec3 p = axes(t, gRail.car).at({l.x, 0, side * 2.8f});
        end();
        hero.cash += fare;
        player.toFoot(Player::freeNear(onLand(p + vec3{0, .8f, 0}), p.y + 2), hero.yaw);
        gDash.talk("CONDUCTOR", "Changed your mind? Here is your money.");
        return;
      }
    } else {
      if (since < 40 || told < 1) gDash.hint(fmt("E: sleep until %s   [F] Off at the next station", to), .2f);
      if (told < 1 && rode > 500) told = 1, gDash.talk("CONDUCTOR", "Tickets, please. Thank you. That seat is yours all the way.");
      if (told < 2 && rode > 2600) told = 2, gDash.talk("SOMEBODY ACROSS THE AISLE", t.id % 2 ? "I take this train every week. I have never seen the back of my own house look so good." : "If we are on time, I owe my sister five dollars.");
      if (f) return away(true);
    }
    if (!gigs.phone()) {
      if (gKeys.act && !stands) return gKeys.act = false, away(false);
      gKeys.act = gKeys.retry = false;
    }
    if (t.mid(gRail.car) > trains.line[t.line].len() - 170) away(false);
  }
  // The rest of the day is told, not shown. He comes back by the next train that suits.
  void away(bool soon) {
    const std::string where = to;
    const float h = gEnv.hour;
    places.dip([this, soon, where, h] {
      const bool T = where == "Toronto", W_ = where == "Windsor";
      float back = soon ? fmodf(h + 1.6f, 24.f) : T ? h < 13.5f ? 20.1f : 9.2f : W_ ? h < 11 ? 19.6f : 10.8f : 9.95f;
      if (!gEnv.live) gEnv.pass(fmodf(back - h + 48, 24.f) * 60), gEnv.lag = 0;
      end();
      float s = 0;
      const Trains::Line &L = trains.line[Trains::EAST];
      Trains::dist(L, {ST_X, 0, ST_Z}, s);
      const vec3 p = trains.on(L, s + 20), d = norm(flat(trains.on(L, s + 24) - p)), n{-d.z, 0, d.x};
      W.stream(p, {0, 0, 0}, true);
      vec3 q = Player::freeNear(onLand(p + n * -4.5f + vec3{0, 1.2f, 0}), p.y + 2);
      player.toFoot(q, atan2f(-n.z, -n.x));
      mcam.yaw = cam.yaw = hero.yaw;
      traffic.last = {1e6f, 0, 0};
      if (soon) return gDash.say("ONE STATION", "A nice town, a bench, a bus back. " + Env::clock(gEnv.hour) + ".", 0xffc020, 4);
      hero.hp = 1;
      static const char *TO[] = {"You stood under the big tower, paid nineteen dollars for a sandwich, and understood nothing about the subway.",
                                 "You walked until your shoes gave up. Everybody there was late for something.", "You saw the lake. It looked like the sea and smelled like Tuesday."},
                 *WI[] = {"You looked at Detroit across the river. Detroit looked back.", "You had the pizza everybody talks about. They are right to talk.", "It was two degrees warmer. People there mention it a lot."},
                 *SA[] = {"You waved at a ship as long as a street. The ship was busy.", "You had fries under the bridge. The gulls had most of them.", "You slept in a chair at the station. The chair has seen worse."};
      static int n_ = 0;
      n_++;
      std::string up = where;
      for (char &c : up) c = (char)toupper((unsigned char)c);
      gDash.say(up + ", AND BACK", Env::date(gEnv.day, false) + ", " + Env::clock(gEnv.hour), 0xffc020, 4);
      gDash.hint((T ? TO : W_ ? WI : SA)[n_ % 3], 9);
    });
  }

  // ---- on a freight car ----
  void beside() {
    for (int i = 0; i < trains.runs; i++) {
      const Trains::Train &q = trains.run[i];
      if (q.kind != Trains::FREIGHT || !trains.close[i]) continue;
      const int k = std::max(q.locos, std::min(q.n() - 1, Trains::nearest(q, trains.nearS[q.line])));
      for (int j = std::max(q.locos, k - 2); j <= std::min(q.n() - 1, k + 2); j++) {
        const Axes a = axes(q, j);
        const vec3 p = a.local(hero.p);
        if (fabsf(p.x) > 9 || fabsf(p.z) > 2.9f || fabsf(p.y) > 1.6f) continue;
        const float dv = fabsf(q.v - dot(hero.v, norm(flat(a.f))));
        gDash.own(dv < 3.2f ? "E: grab the ladder" : dv < 5.5f ? "E: grab the ladder. It is faster than you" : "E: grab the ladder. It is far too fast");
        if (!gKeys.act) return;
        gKeys.act = false;
        side = p.z > 0 ? 1 : -1;
        const float luck = dv < 3.2f ? 1 : dv < 5.5f ? 1 - (dv - 3.2f) / 2.3f : 0;
        if (gRng.f() > luck) {  // it takes his arm along, and then not
          const vec3 out = a.n * side;
          hero.hurt(.12f + dv * .025f);
          player.thrown(flat(a.f) * (q.v * .55f) + out * 3.5f + vec3{0, 2.2f, 0});
          noiseAt(SX_THUD, hero.p, .8f, .8f);
          gDash.hint(hero.dead ? "" : "It did not wait. Run beside it, as fast as you can, before you grab", 5);
          return;
        }
        start(LADDER, q, j, {p.x > 0 ? 8.1f : -8.1f, 1.25f, side * 1.74f});
        yaw = -side * PI / 2;
        mcam.yaw = atan2f(a.f.z, a.f.x) - side * .35f, mcam.pitch = .1f;
        snd.play(SX_CATCH, .7f, 0, .7f);
        return;
      }
    }
  }
  float room() const {  // metres of air over the roof here
    const vec3 p = axes(t, gRail.car).at({l.x, roofOf(t, gRail.car) + .15f, 0});
    const float r = W.ray(p, {0, 1, 0}, 3);
    return r > .01f ? .15f + r : 9;  // 0: inside a pier that stands in the track, as at some bridges of the pack. Trains go through those, he with them
  }
  bool low(float ahead) const {  // something hangs over the track, so far ahead, too low to stand
    const auto &L = trains.line[t.line];
    const float s = t.mid(gRail.car) + l.x + ahead;
    if (s > L.len() - 30) return false;
    const vec3 p = trains.on(L, s) + vec3{0, roofOf(t, gRail.car) + .5f, 0};
    if (!Driver::loaded(p)) return false;
    const float r = W.ray(p, {0, 1, 0}, 1.5f);
    return r > .01f && r < 1.35f;
  }
  void freight(float dt, bool f, bool j) {
    const auto &L = trains.line[t.line];
    const vec3 out = axes(t, gRail.car).n * side;
    rode += fabsf(t.v) * dt;
    const float left = L.len() - t.mid(gRail.car) - 60;
    if (left < 0) return gDash.hint("That was the end of town.", 3), off(out, harm());
    const char *more = left < 30 * std::max(4.f, fabsf(t.v)) ? "The train leaves town. Jump!" : nullptr;
    if (gRail.on == LADDER) {
      const float top = roofOf(t, gRail.car);
      l.y += clampf(go, -1, 1) * 1.1f * dt, sp = go != 0 ? 1.1f : 0, ph += sp * dt * 5;
      yaw = -side * PI / 2;
      still();
      if (f || j || l.y < .75f) return off(out, harm());
      if (l.y > top - .9f) {
        gRail.on = ROOF, l = {clampf(l.x, -7.4f, 7.4f), top, 0}, yaw = 0, hop = -1;
        return still();
      }
      if (more) gDash.hint(more, .2f);
      else if (since < 14 || fabsf(t.v) < 3) gDash.hint(fabsf(t.v) < 3 ? "[W] Up to the roof   [F] Let go" : "[W] Up to the roof   [F] Jump, hold [X] to roll", .2f);
      return;
    }
    // on the roof
    const Axes a = axes(t, gRail.car);
    const float look = cosf(wrapPi(mcam.yaw - atan2f(a.f.z, a.f.x))) >= 0 ? 1.f : -1.f, d = go * look, v = crouch ? .9f : 2.4f;
    const bool air = hop >= 0;
    if (d != 0) yaw = d > 0 ? 0 : PI;
    sp = damp(sp, air ? 3.6f : fabsf(d) * v, 10, dt);
    ph += sp * dt * TAU / cycleOf(player.look, std::max(sp, .5f));
    if (j && !air && !crouch) hop = 0, snd.play(SX_PUSH, .3f, 0, 1.3f);
    const float dir = cosf(yaw);
    if (air) hop += dt, l.x += dir * 3.6f * dt;
    else l.x += d * v * dt;
    const float end_ = 8.35f;
    if (fabsf(l.x) > end_) {
      const int k = gRail.car + (l.x > 0 ? -1 : 1);
      const bool there = k >= t.locos && k < t.n();
      if (!air || !there) l.x = clampf(l.x, -end_, end_);  // the edge: that takes a jump
      else if (fabsf(l.x) > Trains::CAR * .5f) gRail.car = k, l.x -= sgn(l.x) * Trains::CAR;
    }
    const float top = roofOf(t, gRail.car), arc = air ? 4 * .62f * (hop / .62f) * (1 - hop / .62f) : 0;
    if (air && hop > .62f) {
      hop = -1;
      if (fabsf(l.x) > end_ + .1f) {  // short of the next one: down between the cars, and away to the side
        hero.p = axes(t, gRail.car).at(l);
        return off(out, .35f);
      }
      snd.play(SX_LAND, .4f);
    }
    l.y = damp(l.y - 0, top, 14, dt);
    l.z = .03f * sinf(gTime * 3.1f) * sat(fabsf(t.v) / 9);
    const vec3 foot = l;
    l.y += arc;
    still();
    l = foot;
    if (const float r = fabsf(t.v) > 1 ? room() : 9; r < (crouch ? .95f : 1.62f) + arc) {
      noiseAt(SX_THUD, hero.p, 1, .7f);
      return off(out, .45f + fabsf(t.v) * .01f);
    }
    if (f) return off(out, harm());
    bool duck = false;
    if (fabsf(t.v) > 1)
      for (float s = 0; s < 34 && !duck; s += 2.f) duck = low(s);
    if (duck) gDash.hint("[X] Get down!", .2f), ducked = 1;
    else if (more) gDash.hint(more, .2f);
    else if (since < 26) gDash.hint(fabsf(l.x) > 7 && gRail.car + (l.x > 0 ? -1 : 1) >= t.locos && gRail.car + (l.x > 0 ? -1 : 1) < t.n() ? "[SPACE] Over to the next car" : "[W] [S] Walk   [SPACE] Jump   [X] Get down   [F] Off, with [X] to roll", .2f);
    if (!gigs.phone()) gKeys.act = false;
  }

  // ---- the railway watch ----
  void watch(float dt) {
    if ((watchT -= dt) > 0 || hero.riding() || gDash.tipT > 0 || missions.cur >= 0) return;
    watchT = 1.5f;
    int n;
    const Trains::Entry *e = Trains::plan(n), *best = nullptr;
    const float h = gEnv.railHour(), sec = 60 / Env::FAST;
    float when = 1.2f;
    for (int w = 0; w < (int)trains.line.size(); w++) {
      if (trains.nearD[w] > 45) continue;
      const auto &L = trains.line[w];
      float s = trains.nearS[w];
      for (int i = 0; i < n; i++)
        if (e[i].way == w)
          if (const float d = fmodf(e[i].at + (s - L.ref) / L.v / sec - h + 48, 24.f); d < when) when = d, best = e + i;
    }
    if (!best || best == last) return;
    last = best, watchT = 20;
    gDash.hint(fmt("Your watch: %s at %s", best->no ? (std::string("the train to ") + best->to).c_str() : "a freight", Env::clock(fmodf(h + when, 24.f)).c_str()), 5);
  }
  const Trains::Entry *last = nullptr;

  // ---- how it looks ----
  Skel skel() const {
    NpcS n;
    n.id = 7, n.p = hero.p, n.yaw = hero.yaw, n.phase = ph, n.speed = sp;
    static const Snap s{};
    if (gRail.on == COACH) n.pose = PK_SIT, n.a = 0;
    else if (gRail.on == ROOF && crouch) n.pose = PK_COWER;
    Skel k = npcSkel(n, player.look, s);
    if (gRail.on == LADDER) {  // hands and feet on the rungs, one after the other
      const vec3 in = yawDir(hero.yaw), rt{-in.z, 0, in.x};
      const float a = sinf(ph) * .16f;
      for (int q : {0, 1}) {
        const float s_ = q ? 1.f : -1.f, u = a * s_;
        const int S_ = q ? J_SHR : J_SHL, H = q ? J_HIPR : J_HIPL;
        const vec3 hand = hero.p + in * .27f + rt * (s_ * .20f) + vec3{0, 1.55f + u, 0}, was = k.j[S_ + 2];
        vec3 e = hand;
        k.j[S_ + 1] = ik2(k.j[S_], e, .29f * player.look.scale, .26f * player.look.scale, rt * s_ - vec3{0, .6f, 0});
        k.j[S_ + 2] = e;
        const int pm = q ? J_PMR : J_PML;
        k.j[pm] = k.j[pm] - was + e;
        vec3 foot = hero.p + in * .13f + rt * (s_ * .12f) + vec3{0, .14f + std::max(0.f, -u) * 1.6f, 0}, d = foot - k.j[H + 2];
        for (int g : {H + 2, (int)(q ? J_TOER : J_TOEL), (int)(q ? J_SOR : J_SOL)}) k.j[g] += d;
        k.j[H + 1] = ik2(k.j[H], k.j[H + 2], THIGH * player.look.scale, SHIN * player.look.scale, in + rt * (s_ * .5f));
      }
    }
    return k;
  }
  bool view(View &v, float yaw_, float pitch, int mode, const Snap &s) const {
    if (!gRail.on) return false;
    const vec3 d = yawDir(yaw_) * cosf(pitch) - vec3{0, sinf(pitch), 0};
    if (mode == 0) {
      v.eye = s.sk.j[J_HEAD] + vec3{0, .06f, 0};
      v.at = v.eye + d * 6.f;
      v.fov = 1.12f, v.live = false;
    } else if (gRail.on == COACH) {
      const vec3 o = s.pos + vec3{0, 1.4f, 0}, k = norm(vec3{-d.x, std::max(.14f, -d.y + .18f), -d.z});
      const float R_ = mode == 1 ? 15.f : 26.f;
      v.eye = o + k * std::max(7.f, std::min(R_, W.ray(o + k * 6.f, k, R_) + 5.5f));
      v.at = o, v.fov = 1.f;
    } else {
      const vec3 o = s.pos + vec3{0, 1.35f, 0}, rt{-sinf(yaw_), 0, cosf(yaw_)}, k = norm(vec3{-d.x, -d.y + .12f, -d.z});
      const float R_ = mode == 1 ? 4.2f : 9.f;
      v.eye = o + k * std::max(.8f, std::min(R_, W.ray(o, k, R_ + .3f) - .3f)) + rt * .35f;
      v.at = o + rt * .35f, v.fov = 1.1f;
      v.live = false;
    }
    v.keep = s.pos;
    return true;
  }
  // Those who sit in the coach with him, always the same on the same train.
  void draw(MB &b, const Snap &s, const View &v) {
    if (gRail.on != COACH || s.mode != PM_RIDE) return;
    static int whose = -1;
    static std::vector<Look> look;
    static std::vector<vec3> at;
    static std::vector<int> does;
    if (whose != gRail.id * 64 + gRail.car) {
      whose = gRail.id * 64 + gRail.car;
      look.clear(), at.clear(), does.clear();
      Rng r((uint32_t)whose);
      const int mine = (int)lroundf((l.x + .12f - seatX(0)) / PITCH);
      for (int k = 0; k < 9; k++)
        for (int z = 0; z < 4; z++) {
          if ((k == mine && (z < 2) == (side < 0)) || !r.chance(.34f)) continue;
          static const float Z[] = {-1.02f, -.52f, .52f, 1.02f};
          Look o = outside(citizenLook(r));
          o.bag = 0;
          look.push_back(o), at.push_back({seatX(k) - .12f, SEAT, Z[z]}), does.push_back(r.i(5));
        }
    }
    const Axes a = axes(t, gRail.car);
    for (size_t i = 0; i < look.size(); i++) {
      NpcS n;
      n.id = (int16_t)(i * 5 + 3), n.p = a.at(at[i]), n.yaw = atan2f(a.f.z, a.f.x), n.pose = PK_SIT, n.a = 0, n.phase = i * 1.3f;
      if (does[i] == 1) n.hold = HD_TEXT, n.phone = 1;
      if (len(n.p - v.eye) > 40) continue;
      drawPerson(b, does[i] == 1 ? personSkel(n, look[i], s) : npcSkel(n, look[i], s), look[i], len(n.p - v.eye) < 4 ? 1 : 2);
    }
  }
};
static Rails rails;
