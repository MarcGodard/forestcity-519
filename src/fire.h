// ============================================================================
//  11i2. FIRE
//     What burns, the water that puts it out, and the engines that come. A
//     blaze is a handful of hot points with fuel under them: they feed each
//     other, water where the stream lands cools them, what is wet burns no
//     more. The player's hose and monitor and those of a crew are the same:
//     numbers in the truck (Vehicle::jet), see fx_hose.inc for the stream.
//     Engines are sent for burning cars and bad crashes near the player, one
//     at a time. They do their way from the hall by the clock and appear on
//     the last two hundred metres of it. Jobs: trades_fire.inc.
// ============================================================================
struct Fires {
  enum Kind { CAR, BIN, GRASS, HOUSE, SMASH, OPEN };  // SMASH: a wreck that only smokes; OPEN: whatever somebody else has set down there, nothing is drawn for it
  static constexpr float TANK = 2270, HAND = 9.5f, GUN = 55, LINE = 52;  // litres; litres a second of a hand line and of the monitor (about life's 570 and 3300 a minute); metres of hose
  struct Spot {
    vec3 p;
    float heat = 0, fuel = 1, wet = 0;
  };
  struct Blaze {
    uint32_t id = 0;
    int kind = CAR, car = -1;
    uint32_t gen = 0;
    vec3 p, out{0, 0, 1};  // out: of a house, away from the wall
    std::vector<Spot> s;
    float t = 0, cold = 0, size = 1, rate = 1;  // cold: seconds since it went out; rate: how fast it eats
    bool his = false, met = false, called = false;    // called: by call(), whoever is after the player; of his job; an engine has been sent
    int tries = 0;
    float heat() const {
      float h = 0;
      for (auto &q : s) h += q.heat;
      return h / std::max<size_t>(1, s.size());
    }
    float fuel() const {
      float h = 0;
      for (auto &q : s) h += q.fuel;
      return h / std::max<size_t>(1, s.size());
    }
  };
  std::vector<Blaze> all;
  uint32_t ids = 0;
  Rng r{(uint32_t)time(nullptr) * 17u + 3};
  Blaze *of(uint32_t id) {
    for (auto &b : all)
      if (b.id == id) return &b;
    return nullptr;
  }
  static bool dry() { return gTown.on && !Snow::lies() && gEnv.wet < .25f && gEnv.temp > 6; }  // grass burns only then

  // For everybody else: an engine for this place, and what it finds there. flames 0: it only smokes. car: which vehicle, if it is one. Gives the number of the
  // blaze (see of(); gone when it is out and forgotten), 0 if there is no room. One engine at a time: this one is next.
  uint32_t call(vec3 p, float flames = .8f, int car = -1) {
    const uint32_t id = light(flames > 0 ? car >= 0 ? CAR : OPEN : SMASH, p, flames > 0 ? flames : .3f, car);
    if (Blaze *b = of(id)) b->called = true, restT = 0;
    return id;
  }
  uint32_t light(int kind, vec3 p, float heat, int car = -1, vec3 out = {0, 0, 1}) {
    if (all.size() > 7) {  // the one that has been out longest makes room
      size_t k = all.size();
      for (size_t i = 0; i < all.size(); i++)
        if (all[i].cold > 0 && !all[i].his && (k == all.size() || all[i].cold > all[k].cold)) k = i;
      if (k == all.size()) return 0;
      all[k] = all.back(), all.pop_back();
    }
    Blaze b;
    b.id = ++ids, b.kind = kind, b.p = p, b.out = out, b.car = car;
    if (car >= 0) b.gen = cars.v[car].gen;
    const auto add = [&](vec3 q, float h, float fuel = 1) {
      Spot e;
      e.p = q, e.heat = h, e.fuel = fuel;
      b.s.push_back(e);
    };
    if (car >= 0) {
      const VehSpec &s = cars.v[car].s();
      for (float x : {.70f, .30f, -.15f, -.60f})
        for (float z : {-.45f, .45f}) add({x * s.half.x, s.cy + s.half.y * (fabsf(x) < .4f ? .15f : .05f), z * s.half.z}, kind == SMASH ? (x > .5f ? .3f : 0) : heat * (x > .2f ? 1 : .4f));
      if (kind == SMASH)
        for (auto &q : b.s) q.fuel = q.heat > 0 ? 1.f : 0.f;
    } else if (kind == GRASS) {
      const vec3 w = norm(vec3{r.r(-1, 1), 0, r.r(-1, 1)} + vec3{.01f, 0, 0}), v{-w.z, 0, w.x};
      for (int i = 0; i < 18; i++) {
        const vec3 q = p + w * ((i / 3) * 1.5f + r.r(-.4f, .4f)) + v * ((i % 3 - 1) * 1.5f + r.r(-.5f, .5f));
        const Ground g = W.ground(q.x, q.z, p.y + 1.5f);
        if (g.surf == SF_GRASS || i < 3) add({q.x, g.y + .1f, q.z}, i < 5 ? heat : 0);
      }
    } else if (kind == HOUSE) {
      const vec3 u{-out.z, 0, out.x};
      for (int i = 0; i < 4; i++) add(p + u * ((i & 1) * .5f - .25f) + vec3{0, (i >> 1) * .5f - .3f, 0} - out * .25f, heat);
    } else
      for (int i = 0; i < 4; i++) add(p + vec3{((i & 1) - .5f) * .9f, 1.05f, ((i >> 1) - .5f) * .6f}, heat);
    b.size = kind == BIN ? .9f : kind == GRASS ? .75f : 1;
    all.push_back(b);
    return b.id;
  }
  vec3 at(const Blaze &b, const Spot &q) const { return b.car >= 0 ? cars.v[b.car].at(q.p) : q.p; }
  // Water arrives at p, so many litres. Returns how much of it fell on something hot.
  float douse(vec3 p, float litres) {
    float hit = 0;
    for (auto &b : all)
      if (len(b.p - p) < 14)
        for (auto &q : b.s) {
          const float d = len(at(b, q) - p), k = smooth(b.kind == HOUSE ? 1.6f : 3.f, .7f, d);
          if (k <= 0) continue;
          hit += k * q.heat;
          q.heat = std::max(0.f, q.heat - k * litres * .028f), q.wet = std::min(1.f, q.wet + k * litres * .03f);
        }
    return hit;
  }
  float tickT = 0;
  void burn(float dt) {
    for (size_t i = 0; i < all.size();) {
      Blaze &b = all[i];
      Vehicle *c = b.car >= 0 ? &cars.v[b.car] : nullptr;
      if ((c && (!c->on || c->gen != b.gen)) || len(b.p - hero.p) > 420 || (b.cold > 25 && !b.his && ((b.kind != BIN && b.kind != HOUSE) || (len(b.p - hero.p) > 60 && unseen(b.p, 150))))) {  // the dumpster and the black window stay while he can see them
        all[i] = all.back(), all.pop_back();
        continue;
      }
      i++;
      if (c) b.p = c->p;
      b.t += dt;
      bool hot = false;
      const float rain = 1 + 1.5f * gEnv.rain;
      for (auto &q : b.s) {
        float next = 0;
        for (auto &e : b.s)
          if (&e != &q) next = std::max(next, e.heat * smooth(b.kind == GRASS ? 2.6f : 1.6f, .3f, len(e.p - q.p)));
        q.wet = std::max(0.f, q.wet - dt * .015f);
        if (q.fuel > 0 && q.wet < .35f && (q.heat > 0 || next > .45f)) q.heat = std::min(1.f, q.heat + dt * (b.kind == SMASH ? 0 : .035f + .06f * next) / rain);
        else if (q.fuel <= 0 || q.wet >= .35f) q.heat = std::max(0.f, q.heat - dt * (q.fuel <= 0 ? .08f : .10f));
        if (q.heat < .03f && q.wet > .1f) q.heat = 0;
        q.fuel = std::max(0.f, q.fuel - dt * q.heat * b.rate / (b.kind == GRASS ? 60.f : b.kind == SMASH ? 200.f : 130.f));
        hot |= q.heat > 0;
      }
      b.cold = hot ? 0 : b.cold + dt;
      if (c) {
        if (b.kind == CAR) c->burn = std::max(c->burn, sat(1.1f - b.fuel()) * (c->wrecked ? 1 : .8f)), c->engine = false;
        c->lights = hot && b.kind == CAR ? c->lights | VL_FIRE : c->lights & ~VL_FIRE;
        if (c->wrecked && c->fireT < 16) c->fireT = hot ? 16 : 61;  // from now on it is these flames, not those of crash.h
        if (!hot && c->wrecked) c->fireT = std::max(c->fireT, 61.f);
        if (!hot && b.kind == SMASH) c->boil = 0, c->health = std::max(c->health, .41f), c->engine = false;  // cooled down: it smokes no more
      }
      look(b, dt);
    }
    gHot.clear();
    for (auto &b : all)
      if (const float h = b.kind == SMASH ? 0 : b.heat(); h > .02f) gHot.push_back({b.p, sqrtf(h)});
  }
  void look(Blaze &b, float dt) {  // flames, smoke, steam
    const float d = len(b.p - hero.p);
    if (d > 260) return;
    const float few = lerp(1.f, .35f, smooth(40, 200, d)), n = (float)b.s.size();
    for (auto &q : b.s) {
      if (q.heat <= 0) continue;
      const vec3 p = at(b, q);
      const float h = q.heat * b.size;
      if (b.kind != SMASH && r.chance((b.kind == HOUSE ? 3.5f : b.kind == GRASS ? 5.5f : 8.f) * (.3f + h) * few * dt)) {
        const vec3 w = b.kind == HOUSE ? b.out * r.r(.4f, 1.1f) : vec3{r.r(-.25f, .35f), 0, r.r(-.25f, .25f)};
        fx.fire(p + vec3{r.r(-.25f, .25f), r.r(-.1f, .2f), r.r(-.25f, .25f)}, w + vec3{0, r.r(1.2f, 2.4f) * (.5f + .5f * h), 0}, (b.kind == GRASS ? .55f : .85f) * (.45f + .6f * h) * r.r(.8f, 1.25f), r.r(.4f, .8f));
      }
      const float dark = b.kind == CAR ? .95f : b.kind == BIN ? .75f : b.kind == GRASS ? .30f : b.kind == HOUSE ? .55f : .25f;
      if (r.chance((b.kind == SMASH ? 7.f : 18.f / n) * (.35f + h) * few * dt)) {
        const vec3 w = b.kind == HOUSE ? b.out * r.r(.5f, 1.2f) : vec3{r.r(.1f, .6f), 0, r.r(-.2f, .3f)};
        fx.smoke(p + vec3{r.r(-.2f, .2f), .5f, r.r(-.2f, .2f)}, w + vec3{0, r.r(1.4f, 2.6f), 0}, r.r(1.f, 1.9f) * (b.kind == SMASH ? .6f : 1), dark * lerp(1.f, .25f, sat(q.wet * 1.6f)), r.r(2.6f, 5));
      }
    }
  }
  // What a stream does where it ends: every tick, for the hoses of this game.
  void water(float dt) {
    static float stepT = 0;
    if ((stepT += dt) < 1 / 30.f) return;
    const float q = stepT;
    stepT = 0;
    for (auto &j : fx.jets) {
      if (!j.wet || j.car < 0) continue;
      const Vehicle &c = cars.v[j.car];
      if (!c.on || c.gen != j.gen || len(j.land - hero.p) > 150) continue;
      const float hot = c.guest ? 0 : douse(j.land, (j.big ? GUN * .55f : HAND) * q);  // much of what the monitor throws goes past
      if (hot > .05f) {
        if (r.chance(.75f)) fx.smoke(j.land + vec3{r.r(-.4f, .4f), .3f, r.r(-.4f, .4f)}, {r.r(-.4f, .6f), r.r(1.6f, 3.2f), r.r(-.4f, .4f)}, r.r(1.1f, 2.1f) * (j.big ? 1.4f : 1), .02f, r.r(1.4f, 2.8f));
        if (fmodf(gTime, .9f) < q) noiseAt(SX_HISS, j.land, .25f, r.r(.8f, 1.1f));
      }
      wet(j.land, j.big ? 2.2f : 1.3f);
    }
  }
  static void wet(vec3 p, float R_) {
    const Ground g = W.ground(p.x, p.z, p.y + .5f);
    if (p.y - g.y > 2.5f || (g.surf != SF_ASPHALT && !Snow::lies())) return;
    if (swept.white != Snow::lies()) swept.clear(), swept.white = Snow::lies();
    for (int z = (int)floorf(p.z - R_); z <= (int)floorf(p.z + R_); z++)
      for (int x = (int)floorf(p.x - R_); x <= (int)floorf(p.x + R_); x++)
        if (len(vec2{x + .5f - p.x, z + .5f - p.z}) < R_) swept.set(x, z, Swept::BARE);
  }

  // ---- the player: monitor from the cab, hose on foot ----
  static bool pumps(const Vehicle &c) { return c.on && c.kind == VK_PUMPER && !c.wrecked && !c.guest; }
  static Vehicle *hosed() { return gHose.held && gHose.car >= 0 && cars.v[gHose.car].on && cars.v[gHose.car].gen == gHose.gen ? &cars.v[gHose.car] : nullptr; }
  int was_ = 0;
  void letGo() {
    const bool had = gHose.held;
    if (Vehicle *c = hosed()) c->jet[0] = c->jet[6] = 0;
    if (gHose.held) hero.weapon = hero.has[was_] ? was_ : WP_FISTS;
    gHose = HoseHeld(), gHose.lift = had;
  }
  static void shut(Vehicle &c) {
    for (float &q : c.jet) q = 0;
  }
  static void aim(Vehicle &c, float open, vec3 from, vec3 dir, float side) {
    const vec3 o = from - c.p;
    c.jet[0] = open, c.jet[1] = o.x, c.jet[2] = o.y, c.jet[3] = o.z, c.jet[4] = atan2f(dir.z, dir.x), c.jet[5] = asinf(clampf(dir.y, -1, 1)), c.jet[6] = side;
  }
  float sayT = 0;
  // How hard it pushes: a pump that has nothing left coughs.
  static float press(const Vehicle &c) { return c.used >= 1 ? 0 : c.used > .93f ? .35f + .5f * fabsf(sinf(gTime * 7)) : 1; }
  void his(float dt) {
    sayT = std::max(0.f, sayT - dt);
    const bool cab = hero.mode == PM_CAR && !hero.dead && !hero.busted;
    if (!cab) gHose.gun = false;
    for (auto &c : cars.v) {  // every pumper: time at rest, for the sound of its siren, and the tap
      if (!c.on || c.kind != VK_PUMPER || c.guest) continue;
      c.loadT = len(c.v) < .5f ? std::min(9.f, c.loadT + dt) : 0;
      if (c.wrecked || c.up().y < .5f || (c.jet[0] > 1 && !(cab && hero.veh == c.id)) || (c.jet[6] != 0 && &c != hosed() && &c != truck())) shut(c);  // nobody at it: no water
      if (c.loadT > 1 && c.used > 0) fill(c, dt);  // while it sprays too: a hydrant nearly keeps up with the monitor
    }
    if (gHose.held && (!hosed() || !pumps(*hosed()) || hero.mode != PM_FOOT || hero.dead || hero.busted)) letGo();
    if (Vehicle *c = cab && hero.veh >= 0 && pumps(cars.v[hero.veh]) ? &cars.v[hero.veh] : nullptr) {
      const bool on = gHose.gun && c->loadT > .3f && c->used < 1;
      if (on || c->jet[0] > 0) {
        const float open = damp(c->jet[0] > 1 ? c->jet[0] - 1 : 0, on ? press(*c) : 0, 6, dt);
        const quat q = qmul(qaxis({0, 1, 0}, -c->aim), qaxis({0, 0, 1}, c->tilt));
        const vec3 d = c->dir(qrot(q, {1, 0, 0})), m = c->at(CarBuild::pumpGun()) + d * .62f;
        aim(*c, open > .03f ? 1 + open : 0, m, d, 0);
        c->used = std::min(1.f, c->used + open * GUN / TANK * dt);
      }
      if (c->used >= 1 && gHose.gun && sayT <= 0) gDash.hint("The tank is empty. Stand near a hydrant, or go back to the hall", 4), sayT = 6;
      return;
    }
    if (Vehicle *c = hosed()) {
      const vec3 port = c->at(CarBuild::pumpPort(gHose.side)), e = flat(hero.p - port);
      if (len(e) > LINE) hero.p -= e * ((len(e) - LINE) / len(e)), gDash.hint("That is all the hose there is", .3f);
      const vec3 dir = player.aimW > .3f ? player.aimDir : yawDir(hero.yaw), hands = (player.sk.j[J_HAL] + player.sk.j[J_HAR]) * .5f;
      gHose.open = damp(gHose.open, gHose.pull ? press(*c) : 0, 7, dt);
      aim(*c, gHose.open > .03f ? std::min(1.f, gHose.open) : 0, hands + dir * .42f, dir, gHose.side);
      c->used = std::min(1.f, c->used + gHose.open * HAND / TANK * dt);
      const bool by = len(e) < 2.2f;
      if (by) {
        gDash.own("E: hang up the hose");
        if (gKeys.act) return gKeys.act = false, noiseAt(SX_CLANK, port, .3f, 1.4f), letGo();
      } else if (c->used >= 1 && gHose.pull && sayT <= 0)
        gDash.hint("The tank is empty. The truck has to stand near a hydrant", 4), sayT = 6;
      else if (!gHose.pull)
        gDash.hint(fmt("Hold the button for water. In the tank: %.0f litres", (1 - c->used) * TANK), .2f);
      for (auto &b : all)  // too near
        for (auto &q : b.s)
          if (b.kind != SMASH && q.heat > .4f && len(at(b, q) - hero.p - vec3{0, 1, 0}) < 1.5f) {
            hero.hurt(.05f * dt), gDash.hint("Too hot. Step back, the water reaches further than you think", .3f);
            return;
          }
      return;
    }
    if (hero.mode != PM_FOOT || gDash.owned() || missions.talking()) return;
    for (auto &c : cars.v)
      if (pumps(c) && c.driver == DR_NONE && c.jet[6] == 0 && len(c.v) < .3f && c.up().y > .8f)
        for (float s : {-1.f, 1.f}) {
          const vec3 l = c.local(hero.p) - CarBuild::pumpPort(s);
          if (fabsf(l.x) > 1.1f || fabsf(l.z) > 1.2f) continue;
          gDash.own("E: take the hose");
          if (!gKeys.act) return;
          gKeys.act = false;
          gHose = HoseHeld(), gHose.held = true, gHose.car = c.id, gHose.gen = c.gen, gHose.side = s;
          was_ = hero.weapon, hero.weapon = WP_FISTS;
          c.engine = true;
          noiseAt(SX_CLANK, c.at(CarBuild::pumpPort(s)), .5f, 1.1f);
          return;
        }
  }
  static bool hydrant(const Vehicle &c) {
    bool ok = false;
    W.near(c.p.x, c.p.z, 13, [&](int, const Solid &s) { return ok = s.prop >= 0 && W.props[s.prop].kind == PR_HYDRANT && !W.props[s.prop].broken; });
    return ok;
  }
  float tapT = 0;
  uint32_t tapped = 0;
  void fill(Vehicle &c, float dt) {
    if ((tapT -= dt) <= 0) tapT = 1.5f, tapped = hydrant(c) || (hall && hall(c.p, 25)) ? c.gen : tapped == c.gen ? 0 : tapped;
    if (tapped != c.gen) return;
    c.used = std::max(0.f, c.used - 45 / TANK * dt);
    if (len(c.p - hero.p) < 40 && !gHose.held && c.jet[0] < .02f) gDash.hint(fmt("On the hydrant: %.0f of %.0f litres", (1 - c.used) * TANK, TANK), .3f);
  }

  // ---- the engine that comes ----
  bool (*hall)(vec3 p, float r) = nullptr;          // is there a fire station? Both from trades.h
  bool (*nearestHall)(vec3 p, float from, vec3 &at) = nullptr;
  struct Engine {
    enum { AWAY, GO, OUT, WORK, PACK, HOME };
    bool on = false;
    int st = AWAY, car = -1;
    uint32_t gen = 0, blaze = 0;
    float t = 0, still = 0, eta = 0, near_ = 1e9f, lag = 0;  // near_: how close it has come; lag: seconds since then
    vec3 to, home;
    std::vector<vec3> way;
    Pilot pilot;
    struct Man {
      int npc = -1, id = 0;
      float stuck = 0, away = 0, wait = 0;  // wait: for the next point of his trail; away: seconds since he was no longer doing as told: thrown down, or he had to jump
      std::vector<vec3> trail;    // how he got there, and so how he gets back
    } man[3];
    float block = 0;              // for how long the stream has ended right before the nozzle: a bus has stopped there, a post
    float hurtT = 0;              // for how long one of them has been on the ground
  } e;
  float seekT = 0, restT = 8;
  int sent = 0, done_ = 0, lost = 0;  // for tests
  std::atomic<float> slow{0};  // the longest look for a way, in ms
  static float wayLen(const std::vector<vec3> &w) {
    float l = 0;
    for (size_t i = 1; i < w.size(); i++) l += len(w[i] - w[i - 1]);
    return l;
  }
  std::future<std::vector<vec3>> job;  // the way there, looked for over the whole map: that is not for the thread of the game
  uint32_t jobFor = 0;
  vec3 jobHome, jobTo;
  void send(Blaze &b) {  // one look at a time: another hall, then another lane near the fire
    b.met = ++b.tries > 6;
    vec3 home;
    if (!nearestHall || !nearestHall(b.p, 200, home)) return;  // the one next door is out already: nobody sees it pull out of a closed door
    if (b.tries % 2 == 0 && !nearestHall(b.p, len(flat(home - b.p)) + 1, home)) return;
    float s;
    int l = gMap.nearest(b.p, &s, {0, 0, 0}, false, 60);
    if (b.tries > 2) {
      static std::vector<int> ln;
      gMap.around(b.p, 40, ln);
      if (ln.empty()) return;
      l = ln[(size_t)r.i((int)ln.size())], s = 0;
      for (float d = 1e9f, k = 0; k < gMap.lane[l].len; k += 4)
        if (const float q = len(gMap.at(l, k) - b.p); q < d) d = q, s = k;
    }
    if (l < 0) return;
    jobFor = b.id, jobHome = home, jobTo = gMap.at(l, s);
    if (len(jobTo - b.p) > 70) return;
    job = std::async(std::launch::async, [this, a = jobHome, z = jobTo] {
      const auto t0 = std::chrono::steady_clock::now();
      auto w = gMap.route(a, z);
      slow = std::max(slow.load(), std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count());
      return w;
    });
  }
  void found() {
    if (!job.valid() || job.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
    auto w = job.get();
    Blaze *b = of(jobFor);
    if (!b || e.on || b->cold > 0 || w.size() < 2) return;
    e = Engine(), e.way = std::move(w), e.home = jobHome, e.to = jobTo;
    e.on = true, e.blaze = b->id, b->met = true;
    e.eta = clampf(12 + (wayLen(e.way) - 220) / 17.f, 10, 38);  // turned out and most of the way: he has not got all day
    sent++;
  }
  void seek() {  // what near him needs one
    if (!gTown.on) return;
    const bool calm = gEnv.rain <= .8f && hero.stars() <= 1;
    for (auto &c : cars.v) {
      if (!calm) break;
      if (!c.on || c.guest || c.s().cls != VC_CAR || armoured(c.kind) || flies(c.kind) || c.kind == VK_STOCK || len(c.p - hero.p) > 230) continue;
      const bool fire = c.wrecked && c.fireT < 14, smash = !c.wrecked && !c.mission && c.driver == DR_NONE && !c.his && c.health > 0 && len(c.v) < .3f && c.hitV > 6 && c.hitT < 60 && (c.hitV > 11 || c.health < .22f || c.up().y < .5f);
      if (!fire && !smash) continue;
      bool known = false;
      for (auto &b : all) known |= b.car == c.id && b.gen == c.gen;
      if (!known) light(fire ? CAR : SMASH, c.p, .8f, c.id);
    }
    if (e.on || restT > 0 || job.valid()) return;
    for (auto &b : all)
      if ((calm || b.called) && !b.his && !b.met && b.cold <= 0 && len(b.p - hero.p) < 220 && b.t > 3) return send(b);
  }
  Vehicle *truck() { return e.on && e.car >= 0 && cars.v[e.car].on && cars.v[e.car].gen == e.gen ? &cars.v[e.car] : nullptr; }
  Life::Npc *body(const Engine::Man &m) const {
    if (m.npc < 0) return nullptr;
    Life::Npc &n = life.npc[m.npc];
    return n.on && n.id == m.id && n.puppet && n.rag < 0 ? &n : nullptr;
  }
  static Look gear_(Look l) {  // coat and trousers with bands that shine back, a helmet with a brim
    l.topT = 2, l.pat = 0, l.top = l.top2 = l.pants = rgb(0x8d7443), l.legT = 0, l.baggy = 1.35f;
    l.skirt = l.open = l.stripes = l.phones = l.capBack = l.shirt = false, l.longS = true;
    l.shoeT = 2, l.shoe = rgb(0x17171a), l.sole = rgb(0x0e0e10);
    l.hatT = 11, l.hat = rgb(0xe0b81c), l.wear = WR_GLOVES | WR_BUNKER, l.glove = rgb(0x2a2620);
    l.bag = l.hold = 0, l.part = PART_DRESSED;
    if (l.hairT == 1 || l.hairT == 2 || l.hairT == 5 || l.hairT == 6 || l.hairT == 10 || l.hairT == 14) l.hairT = 4;
    return l;
  }
  static float floorAt(vec3 p) { return W.ground(p.x, p.z, p.y + .5f).y; }
  bool walk(Engine::Man &m, Life::Npc &n, vec3 to, float dt, float sp) {
    const Vehicle &c = cars.v[e.car];
    const vec3 a = c.local(n.p), b = c.local(to), h = c.s().half;
    vec3 q = to;  // round the truck, not through it
    if (a.z * b.z < 0 && fabsf(a.x) < h.x + .6f && !(b.x > h.x + .5f && a.x > h.x + .5f)) q = c.at({a.x + b.x > 0 ? h.x + 1.1f : -h.x - 1.1f, 0, a.z}), q = fabsf(a.x) > h.x + .5f ? c.at({a.x, 0, b.z}) : q;
    else if (a.z * b.z < 0 && fabsf(a.x) < h.x + 1.4f) q = c.at({a.x, 0, sgn(b.z) * (h.z + .9f)});
    const vec3 g = flat(q - n.p), last = flat(to - n.p);
    if (len(last) < .15f) return n.v = {0, 0, 0}, m.stuck = 0, true;
    vec3 d = g / std::max(.01f, len(g));
    if (m.stuck > .6f) d = norm(d + vec3{-d.z, 0, d.x} * (fmodf(gTime + m.id, 7) < 3.5f ? 1.4f : -1.4f));
    const vec3 was = n.p;
    n.p += d * std::min(len(last), sp * dt);
    vec3 w;
    W.collide(n.p, .27f, .4f, 1.6f, w);
    for (auto &o : cars.v)
      if (carNear(o, n.p, .5f))
        if (const float k = carBall(o, n.p + vec3{0, .8f, 0}, .32f, w); k > 0 && fabsf(w.y) < .7f) n.p += norm(flat(w)) * k;
    n.p.y = damp(n.p.y, floorAt(n.p), 14, dt);
    n.v = (n.p - was) / dt;
    m.stuck = len(flat(n.p - was)) < sp * dt * .35f ? m.stuck + dt : std::max(0.f, m.stuck - dt * .5f);
    if (len(n.v) > .3f) n.yaw += wrapPi(Life::toYaw(d) - n.yaw) * (1 - expf(-9 * dt));
    if (m.stuck > 9) return m.stuck = 0, true;  // it has to do from here
    return false;
  }
  vec3 door(const Vehicle &c, int i) const { return c.at({i ? 1.45f : 3.6f, 0, i == 2 ? 1.75f : -1.75f}); }
  void crewOut(Vehicle &c) {
    for (int i = 0; i < 3; i++) {
      Rng q((int)(c.gen * 31 + i * 7));
      vec3 p = door(c, i);
      p.y = floorAt(p);
      Engine::Man &m = e.man[i];
      m = Engine::Man();
      m.npc = life.hire(gear_(randomLook(q)), p, c.yaw() + (i == 2 ? PI / 2 : -PI / 2));
      if (m.npc >= 0) m.id = life.npc[m.npc].id;
    }
    noiseAt(SX_DOOR, c.p, .6f);
  }
  static Life::Npc *whoever(const Engine::Man &m) {  // him, whatever state he is in
    if (m.npc < 0) return nullptr;
    Life::Npc &n = life.npc[m.npc];
    return n.on && n.id == m.id ? &n : nullptr;
  }
  // He is of the crew no longer: somebody of the street, on his feet or on the ground, whom street_life.h looks after.
  static void leave(Engine::Man &m) {
    if (Life::Npc *n = whoever(m); n && n->puppet) {
      n->hold = HD_NONE, n->phone = n->a = n->b = 0;
      if (n->rag >= 0) n->puppet = false;
      else life.release(m.npc);
    }
    m = Engine::Man();
  }
  void crewIn() {  // nobody sees it
    for (auto &m : e.man) {
      if (body(m)) life.drop(m.npc);
      leave(m);
    }
  }
  // Who has been knocked down gets up by himself and comes back; until then the others leave the fire alone, one bends over him. True: that is what they are at.
  bool tend(Vehicle &c, float dt) {
    Life::Npc *down = nullptr;
    bool any = false;
    for (auto &m : e.man) {
      Life::Npc *n = whoever(m);
      if (!n) {
        m = Engine::Man();
        continue;
      }
      any = true;
      if (n->puppet && n->rag < 0) {
        m.away = 0;
        continue;
      }
      if (n->puppet) n->hold = HD_NONE, n->phone = n->a = n->b = 0, n->puppet = false;
      m.away += dt;
      if (n->rag >= 0 || n->mode == Life::M_DOWN) down = n;
      else if (len(n->p - c.p) > 70 || m.away > 90) leave(m);
      else if (n->mode == Life::M_WALK && m.away > 2.5f) n->puppet = true, n->mode = Life::M_PUPPET, n->link = -1, m.away = m.stuck = 0;
    }
    if (!any) return false;
    if (!body(e.man[1])) std::swap(e.man[1], e.man[body(e.man[2]) ? 2 : 0]);  // somebody has to hold the hose
    e.hurtT = down ? e.hurtT + dt : 0;
    if (!down || e.hurtT < .8f || e.hurtT > 45) return false;
    shut(c);
    bool first = true;
    for (auto &m : e.man)
      if (Life::Npc *n = body(m)) {
        const vec3 to = down->p + norm(flat(n->p - down->p) + vec3{.001f, 0, 0}) * (first ? .75f : 2.2f);
        const bool there = len(flat(n->p - to)) < .5f ? n->v = {0, 0, 0}, true : walk(m, *n, to, dt, 3.2f);
        if (there) n->yaw += wrapPi(Life::toYaw(norm(flat(down->p - n->p) + vec3{.001f, 0, 0})) - n->yaw) * (1 - expf(-8 * dt));
        if (first && there && n->a < .05f) life.speak(*n, L_DOWN, true);
        n->hold = first && there ? HD_REACH : HD_NONE, n->phone = damp(n->phone, first && there ? 1 : 0, 6, dt), n->a = damp(n->a, first && there ? 1 : 0, 4, dt), n->b = 0;
        first = false;
      }
    return true;
  }
  static const Lines L_DOWN;
  void over() {  // it is nobody's any more: the traffic has it
    if (Vehicle *c = truck()) {
      shut(*c), c->siren = false, c->mission = false;
      if (c->driver == DR_CIVIL && !traffic.adopt(c->id, true)) c->in = VehCtl(), c->in.brk = 1, traffic.stray.push_back({c->id, c->gen, gTime});
    }
    for (auto &m : e.man) leave(m);
    e = Engine(), restT = 45;
  }
  bool hidden(vec3 p) const { return unseen(p, 90) || (e.t > e.eta + 12 && len(p - hero.p) > 190); }  // he stares down the only street: then small and far off
  // A free place on its way, so many metres before the end, where he does not look.
  bool spot(float lo, float hi, float off, vec3 &g, vec3 &u) const {
    float left = 0;
    for (size_t i = e.way.size() - 1; i > 0; i--) {
      const vec3 a = e.way[i], d = a - e.way[i - 1];
      const float L = len(d);
      for (float s = 0; s < L; s += 12) {
        const float l = left + s;
        if (l < lo || l > hi) continue;
        const vec3 p = a - d * (s / std::max(.1f, L));
        if (len(p - hero.p) < off || len(p - hero.p) > 330 || !tileReady(p) || !hidden(p) || cars.nearest(p, 9) >= 0) continue;
        float at_;
        u = norm(flat(d));
        if (const int k = gMap.nearest(p, &at_, u, false, 12); k >= 0) return g = gMap.at(k, at_, &u), true;
      }
      left += L;
    }
    return false;
  }
  bool aside(vec3 &g, vec3 &u) {  // he looks down the street it would come by: then out of another one
    static std::vector<int> ln;
    gMap.around(e.to, 260, ln);
    for (int k = 0; k < 10 && !ln.empty(); k++) {
      const int l = ln[(size_t)r.i((int)ln.size())];
      if (gMap.lane[l].link) continue;
      g = gMap.at(l, gMap.lane[l].len * r.r(.2f, .8f), &u), u = norm(flat(u));
      if (len(g - hero.p) < 90 || len(g - e.to) < 90 || !tileReady(g) || !hidden(g) || cars.nearest(g, 9) >= 0) continue;
      auto w = gMap.route(g, e.to, u);
      if (w.size() >= 2 && wayLen(w) < 600 && std::all_of(w.begin(), w.end(), [](vec3 p) { return tileReady(p) && len(p - hero.p) < 330; })) return e.way = std::move(w), true;
      return false;  // one look a time: it is close by, but there may be no way
    }
    return false;
  }
  bool appear() {  // on its way, some two hundred metres off
    vec3 g, u;
    if (police.room() < 3 || (!spot(130, 420, 90, g, u) && !(e.t > e.eta + 4 && aside(g, u)))) return false;
    const int c = cars.spawn(VK_PUMPER, g, atan2f(u.z, u.x), VM_SIM);
    if (c < 0) return false;
    Vehicle &v = cars.v[c];
    v.driver = DR_CIVIL, v.mission = v.engine = v.siren = v.locked = true, v.used = 0;
    e.car = c, e.gen = v.gen, e.t = 0, e.st = Engine::GO;
    rolls(v, u);
    return true;
  }
  void rolls(Vehicle &v, vec3 u) {
    v.v = u * 12.f, v.w = {0, 0, 0};
    for (float &w : v.wv) w = 12 / v.s().wheelR;
    e.pilot = Pilot(), e.pilot.care = Pilot::CLIPS, e.near_ = 1e9f, e.lag = 0;
  }
  bool hop(Vehicle &v, float D) {  // hopeless there, and nobody looks: further on
    vec3 g, u;
    if (!unseen(v.p, 60) || !spot(45, D - 15, 60, g, u)) return false;
    v.p = g + vec3{0, v.p.y - floorAt(v.p), 0}, v.q = qaxis({0, 1, 0}, -atan2f(u.z, u.x));
    rolls(v, u);
    return true;
  }
  void engine(float dt) {
    restT -= dt;
    found();
    if ((seekT -= dt) <= 0) seekT = .7f, seek();
    if (!e.on) return;
    e.t += dt;
    Blaze *b = of(e.blaze);
    if (e.st == Engine::AWAY) {
      if (!b || b->cold > 0 || len(b->p - hero.p) > 330) return void(e = Engine());
      if (e.t < e.eta) return;
      if (fmodf(e.t, .5f) < dt && !appear() && e.t > e.eta + 30) b->met = b->tries > 3, e = Engine(), restT = 10, lost++;
      return;
    }
    Vehicle *c = truck();
    if (!c || c->wrecked || c->driver == DR_PLAYER || c->health < .1f || c->up().y < .4f) {
      if (c) c->mission = c->siren = false, shut(*c);
      if (c && c->driver == DR_CIVIL) c->driver = DR_NONE, c->in = VehCtl(), c->in.brk = 1;
      for (auto &m : e.man) leave(m);
      e = Engine(), restT = 90;
      return;
    }
    const float v = len(c->v), D = len(flat(c->p - e.to)), far_ = len(c->p - hero.p);
    if (far_ > 380 || !tileReady(c->p)) {  // he has gone elsewhere
      if (b && b->tries < 4) b->met = false;
      crewIn(), cars.remove(c->id), e = Engine(), restT = 20;
      return;
    }
    c->fuel = std::max(c->fuel, .5f), c->health = std::max(c->health, .5f);
    if (e.st == Engine::WORK || e.st == Engine::PACK) {
      if (tend(*c, dt)) {
        c->in = VehCtl(), c->in.hand = true, c->in.brk = 1;
        return;
      }
      if (e.hurtT > 45 && e.st == Engine::WORK) shut(*c), e.st = Engine::PACK, e.t = 0, e.hurtT = 0, b ? void(b->met = b->tries > 3) : void();  // the next ones have to see to the fire
      if (e.st == Engine::WORK && !whoever(e.man[0]) && !whoever(e.man[1]) && !whoever(e.man[2])) {  // nobody left: it stands there
        shut(*c), c->siren = c->mission = c->engine = false, c->driver = DR_NONE, c->in = VehCtl(), c->in.hand = true;
        traffic.stray.push_back({c->id, c->gen, gTime});
        if (b) b->met = b->tries > 3;
        e = Engine(), restT = 60;
        return;
      }
    }
    switch (e.st) {
      case Engine::GO: {
        e.still = v < 1 ? e.still + dt : 0;
        if (!b) return void((e.st = Engine::HOME, e.t = 0, c->siren = false));
        const float stand = len(flat(c->p - b->p));
        if (D < 14 || stand < 15 || (D < 45 && e.still > 2) || (D < 100 && e.lag > 12)) {
          c->in = VehCtl(), c->in.brk = 1;
          if (v < .4f) c->in.hand = true, e.st = Engine::OUT, e.t = 0;
          return;
        }
        if (D < e.near_ - 4) e.near_ = D, e.lag = 0;
        if ((e.lag += dt) > 14 && fmodf(e.lag, 2) < dt && hop(*c, D)) return;
        if (e.t > 80) {
          if (unseen(c->p, 60)) return cars.remove(c->id), void((e = Engine(), restT = 30, lost++));
          e.st = Engine::HOME, e.t = 0, c->siren = false;
          return;
        }
        e.pilot.care = e.lag > 7 && v < 4 ? Pilot::SHOVES : Pilot::CLIPS;  // they had time to make way
        c->in = e.pilot.drive(*c, e.to, {0, 0, 0}, std::min(17.f, 4 + D * .28f), true, dt);
        return;
      }
      case Engine::OUT:
        c->in = VehCtl(), c->in.hand = true, c->in.brk = 1;
        if (e.t > .9f) crewOut(*c), e.st = Engine::WORK, e.t = 0;
        return;
      case Engine::WORK:
        c->in = VehCtl(), c->in.hand = true, c->in.brk = 1;
        work(*c, b, dt);
        if (!b || b->cold > 6 || e.t > 110 || (e.t > 50 && c->jet[0] < .05f && b->cold <= 0)) done_ += b && b->cold > 0, shut(*c), e.st = Engine::PACK, e.t = 0;  // the last: a fence, they do not get there
        return;
      case Engine::PACK: {
        c->in = VehCtl(), c->in.hand = true, c->in.brk = 1;
        bool all_ = true;
        for (int i = 0; i < 3; i++) {
          Engine::Man &m = e.man[i];
          Life::Npc *n = body(m);
          if (!n) {
            all_ &= !whoever(m) || e.t > 60;  // on his way back to them
            continue;
          }
          n->hold = HD_NONE, n->phone = n->a = 0;
          const vec3 in = door(*c, i);
          if (!m.trail.empty() && len(flat(in - n->p)) < 12 && W.clear(n->p + vec3{0, .9f, 0}, in + vec3{0, .9f, 0})) m.trail.clear();
          if (!m.trail.empty()) {  // back as he came, round every fence
            if (walk(m, *n, m.trail.back(), dt, 2.2f) || len(flat(m.trail.back() - n->p)) < .6f || (m.wait += dt) > 4) m.trail.pop_back(), m.stuck = m.wait = 0;
            all_ = false;
          } else if (const bool there = walk(m, *n, in, dt, 1.9f) && len(flat(in - n->p)) < 2.5f; there || (e.t > 15 && unseen(n->p, 20)))
            life.drop(m.npc), m = Engine::Man(), noiseAt(SX_DOOR, c->p, .4f, .9f);
          else if (e.t > 90) leave(m);  // he walks home
          else all_ = false;
        }
        if (all_) e.st = Engine::HOME, e.t = 0, c->siren = false, e.pilot = Pilot(), e.pilot.care = Pilot::MINDS;
        return;
      }
      case Engine::HOME:
        if ((e.t > 20 && far_ > 110 && unseen(c->p, 90)) || (len(flat(c->p - e.home)) < 30 && unseen(c->p, 25))) return cars.remove(c->id), void((e = Engine(), restT = 45));
        if (e.t > 6 && fmodf(e.t, 7) > 4.8f) {  // one of the traffic from here on, as a cruiser does it
          c->in = VehCtl(), c->in.brk = .6f;
          if (v < 1 && (c->mission = false, traffic.adopt(c->id))) return void((e = Engine(), restT = 45));
          c->mission = true;
          return;
        }
        c->in = e.pilot.drive(*c, e.home, {0, 0, 0}, 12, false, dt);
        if (e.t > 70) over();
        return;
    }
  }
  vec3 post{0, 0, 0};  // where the man with the nozzle stands
  void work(Vehicle &c, Blaze *b, float dt) {
    if (!b) return;
    for (auto &m : e.man)
      if (const Life::Npc *n = body(m); n && (m.trail.empty() || len(flat(n->p - m.trail.back())) > 1.2f)) m.trail.push_back(n->p);
    const vec3 f = b->p;
    const float side = c.local(f).z < 0 ? -1.f : 1.f;
    bool wall = false;
    for (auto &j : fx.jets) wall |= j.gen == c.gen && j.wet && len(j.land - Fx::ago(j, 0).p) < 2.5f;
    e.block = wall ? e.block + dt : std::max(0.f, e.block - dt * .4f);
    const bool other = wall && e.block > 1.5f && e.block - dt <= 1.5f;
    if (e.t <= dt * 1.5f || other || (fmodf(e.t, 16) < dt && b->cold <= 0)) {  // beside the truck, eight metres from what burns, with a free view of it; later round to where it still burns
      const bool first = e.t < 8;
      vec3 hottest = f;
      float h_ = 0;
      for (auto &q : b->s)
        if (q.heat > h_) h_ = q.heat, hottest = at(*b, q);
      float best = 1e9f;
      post = c.at({2, 0, side * 2.4f});
      for (int i = 0; i < 24; i++) {
        const float a = TAU * i / 24;
        const vec3 p0 = f + vec3{cosf(a), 0, sinf(a)} * (b->kind == SMASH ? 5.f : 8.f), p{p0.x, floorAt({p0.x, f.y + .5f, p0.z}), p0.z}, eye = p + vec3{0, 1.2f, 0};
        if (fabsf(p.y - f.y) > 1.5f || cars.nearest(p, .8f) >= 0 || !W.clear(eye, f + vec3{0, 1.f, 0}) || (other && len(p - post) < 3)) continue;
        int in = -1;
        const vec3 to = f + vec3{0, .9f, 0} - eye;
        if (const float L = len(to); carsRay(eye, to / L, L, &in) < L - .1f && in >= 0 && in != b->car) continue;
        const float cost = first && !other ? len(p - c.at({1, 0, side * 2})) : len(p - hottest) * 4 + len(p - post) * .3f;
        if (cost < best) best = cost, post = p;
      }
    }
    Life::Npc *n = body(e.man[1]), *h = body(e.man[2]), *p = body(e.man[0]);
    if (p) {  // the driver at his panel
      if (walk(e.man[0], *p, c.at({-.1f, 0, -1.95f}), dt, 1.6f)) p->yaw += wrapPi(c.yaw() + PI / 2 - p->yaw) * (1 - expf(-8 * dt)), p->hold = HD_REACH, p->phone = std::min(1.f, p->phone + dt * 2), p->a = 0, p->b = .35f + .2f * sinf(gTime * .7f);
    }
    if (n) {
      n->hold = HD_HOSE, n->phone = std::min(1.f, n->phone + dt * 3);
      const bool close = len(flat(f - n->p)) < 11 && W.clear(n->p + vec3{0, 1.2f, 0}, f + vec3{0, 1, 0});
      const bool there = e.block > 1.5f && wall ? walk(e.man[1], *n, post, dt, 2.4f) && false : (close && (e.man[1].stuck > .5f || (c.jet[0] > .1f && len(post - n->p) < 1.5f))) || walk(e.man[1], *n, post, dt, 2.4f) || (close && fmodf(e.t, 16) > 8);  // wreckage lies about: from where he stands it does as well
      vec3 aim_ = f + vec3{0, .7f, 0};
      float hot = 0;
      for (auto &q : b->s)  // at the hottest place, swinging over the rest
        if (q.heat > hot) hot = q.heat, aim_ = at(*b, q);
      if (there) n->yaw += wrapPi(Life::toYaw(norm(flat(aim_ - n->p) + vec3{.001f, 0, 0})) - n->yaw) * (1 - expf(-7 * dt));
      const vec3 F = yawDir(n->yaw), Rt{-F.z, 0, F.x}, muzzle = n->p + F * .78f + Rt * .12f + vec3{0, 1.14f, 0}, g = aim_ - muzzle;
      const float L = std::max(1.f, len(flat(g))), V = 25, up = atan2f(g.y, L) + .5f * asinf(clampf(9.8f * L * (1 + .02f * L) / (V * V), 0, 1)), sway = .10f * sinf(gTime * 1.7f);
      n->a = there ? up : -.2f;
      const float yaw = n->yaw + (there ? sway : 0);
      const vec3 d{cosf(yaw) * cosf(n->a), sinf(n->a), sinf(yaw) * cosf(n->a)};
      const float want = there && hot > 0 && e.t > 3 ? press(c) : there && b->cold > 0 && b->cold < 2.5f ? .8f : 0;
      const float open = damp(c.jet[0], want, 4, dt);
      aim(c, open > .02f ? open : 0, muzzle, d, side);
      c.used = std::min(.9f, c.used + open * HAND / TANK * dt);
    } else
      shut(c);
    if (h) {  // two steps behind him, or beside the wreck
      const vec3 to = n && b->kind != SMASH ? n->p - yawDir(n->yaw) * 1.7f : f + norm(flat(c.p - f)) * 3.f;
      if (walk(e.man[2], *h, to, dt, 2.1f)) h->yaw += wrapPi(Life::toYaw(norm(flat(f - h->p) + vec3{.001f, 0, 0})) - h->yaw) * (1 - expf(-5 * dt));
      h->hold = b->kind == SMASH ? HD_NONE : HD_HOSE, h->a = -.25f, h->phone = b->kind == SMASH ? 0.f : std::min(1.f, h->phone + dt * 3);
    }
  }
  void clear() {
    if (Vehicle *c = truck()) c->driver != DR_PLAYER ? cars.remove(c->id) : void(c->mission = false);
    crewIn();
    e = Engine(), all.clear(), restT = 8, gHot.clear();
    letGo();
  }
  void step(float dt) {
    if (!gTown.on) return;
    for (auto &b : all)  // crash.h clears it every tick, burn() has only every other
      if (b.kind == CAR && b.cold <= 0 && b.car >= 0 && cars.v[b.car].on && cars.v[b.car].gen == b.gen) cars.v[b.car].lights |= VL_FIRE;
    his(dt);
    water(dt);
    if ((tickT += dt) >= 1 / 30.f) burn(tickT), tickT = 0;
    engine(dt);
  }

  // ---- pictures: the hose on the ground, the nozzle, a window that burns, a dumpster ----
  void hoseLine(MB &b, const VehS &o, const View &v) const {
    if (o.ex[8] == 0 || len(o.p - v.eye) > 90) return;
    const float side = o.ex[8] > 0 ? 1.f : -1.f;
    const vec3 X0 = o.p + qrot(o.q, CarBuild::pumpPort(side) - vec3{0, .02f, side * .02f}), X1 = o.p + qrot(o.q, CarBuild::pumpPort(side) + vec3{.1f, -.8f, side * .5f}), z = Fx::nozzle(o);
    const vec3 d{cosf(o.ex[6]) * cosf(o.ex[7]), sinf(o.ex[7]), sinf(o.ex[6]) * cosf(o.ex[7])}, back = flat(d);
    const vec3 foot = z - norm(back + vec3{1e-3f, 0, 0}) * 1.3f;
    std::vector<vec3> p{X0, X0 + (X1 - X0) * .4f + vec3{0, .25f, 0}};
    const vec3 e = flat(foot - X1), n{-e.z, 0, e.x};
    const float L = len(e);
    const int N = std::max(4, std::min(22, (int)(L / 1.1f) + 3));
    for (int i = 0; i <= N; i++) {
      const float t = (float)i / N, bow = sinf(t * PI) * (.22f * sinf(t * 5.3f + o.gen % 7) + .10f * sinf(t * 13));
      vec3 q = X1 + e * t + n * (L > 1 ? bow * std::min(1.f, 6 / L) : 0);
      q.y = W.ground(q.x, q.z, lerp(X1.y, foot.y, t) + 1).y + .032f;
      p.push_back(q);
    }
    p.push_back(z - d * .75f - vec3{0, .32f, 0}), p.push_back(z - d * .45f - vec3{0, .04f, 0}), p.push_back(z - d * .22f);
    const bool near_ = len(z - v.eye) < 25;
    b.st = S(o.ex[2] > .02f ? 0xd8b428 : 0xc6a01e, M_CLOTH, .85f);
    std::vector<vec3> q;
    if (near_)
      for (size_t i = 0; i + 1 < p.size(); i++)
        for (int k = 0; k < 3; k++) {
          const vec3 a = i ? p[i - 1] : p[i], c = p[i], f = p[i + 1], g = i + 2 < p.size() ? p[i + 2] : p[i + 1];
          const float t = k / 3.f, t2 = t * t, t3 = t2 * t;
          q.push_back((c * 2.f + (f - a) * t + (a * 2.f - c * 5.f + f * 4.f - g) * t2 + (c * 3.f - a - f * 3.f + g) * t3) * .5f);
        }
    q.push_back(p.back());
    b.tube(near_ ? q : p, .026f, near_ ? 7 : 4);
    b.st = S(0x17181a, M_PLAIN, .5f), b.cyl(z - d * .24f, z - d * .10f, .030f, .034f, 10), b.cyl(z - d * .10f, z, .040f, .046f, 12);
    b.st = S(0xb01a18, M_PLAIN, .35f), b.cyl(z - d * .12f, z - d * .09f, .049f, .049f, 12);
    b.st = S(0x222426, M_RUBBER, .6f), b.cyl(z - d * .20f, z - d * .23f - vec3{0, .13f, 0}, .015f, .018f, 7);
    b.st = S(0xb4b8bc, M_METAL, .3f, 0, .8f), b.cyl(z - d * .16f, z - d * .20f + vec3{0, .09f, 0}, .009f, .009f, 6);
  }
  void draw(MB &b, const Snap &s, const View &v) const {
    if (!gTown.on) return;
    for (auto &o : s.veh_)
      if (o.kind == VK_PUMPER) hoseLine(b, o, v);
    for (auto &q : all) {
      if (len(q.p - v.eye) > 200) continue;
      if (q.kind == BIN) R.inst(&W.propMesh[PR_DUMPSTER], mTrans(q.p) * mQuat(qbasis(q.out, {0, 1, 0})));
      if (q.kind != HOUSE) continue;
      const vec3 u{-q.out.z, 0, q.out.x}, c = q.p + q.out * .03f;
      const auto pane = [&](vec3 m, float w, float h) { b.quad(m - u * w - vec3{0, h, 0}, m + u * w - vec3{0, h, 0}, m + u * w + vec3{0, h, 0}, m - u * w + vec3{0, h, 0}), b.quad(m + u * w - vec3{0, h, 0}, m - u * w - vec3{0, h, 0}, m - u * w + vec3{0, h, 0}, m + u * w + vec3{0, h, 0}); };
      const float h = q.heat();
      b.st = S(0xd8d6cc, M_PLAIN, .7f), pane(c, .62f, .62f);
      b.st = S(vec3{.012f, .011f, .010f}, M_PLAIN, .9f), pane(c + q.out * .01f, .54f, .54f);
      if (h > .02f) b.st = S(vec3{1, .42f, .10f}, M_GLOW, .5f, .55f * h * (.8f + .2f * sinf(s.t * 19) * sinf(s.t * 31))), pane(c + q.out * .014f + vec3{0, -.12f, 0}, .46f, .36f);
      b.st = S(vec3{.03f, .028f, .026f}, M_PLAIN, .95f);  // soot above it
      for (int i = 0; i < 4; i++) pane(c + q.out * .004f + vec3{0, .66f + i * .16f, 0}, .50f - .09f * i, .08f);
    }
  }
};
static const char *const L_DOWN_v[] = {"Man down! Shut the line!", "Hey. Look at me. Don't get up yet.", "Easy. Easy. I've got you.", "Dispatch, one of ours is down."};
const Lines Fires::L_DOWN{L_DOWN_v, 4};
static Fires fires;
const Vehicle *Fx::carPool = cars.v;
float Fx::carHit(const Vehicle &c, vec3 o, vec3 d, float best) { return carRay(c, o, d, best); }
