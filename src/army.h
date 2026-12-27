// ============================================================================
//  THE ARMY
//     Police have nothing that stops a tank. Five stars in one, or in the
//     armoured vehicle, start a clock of ten minutes of real time that no
//     screen shows: the police radio tells of it. Then two armoured vehicles
//     and a tank come from different sides, and the police pull back. Armour
//     breaks in steps, his and theirs alike: smoke, a track off, the turret
//     stuck, fire. Getting out does not stop the clock, only busted, dead or
//     police lost do. An invented unit without name or badge.
// ============================================================================
struct Army {
  static constexpr float CALL = 10 * 60, AGAIN = 8 * 60;  // seconds until they are there, and until others are
  static constexpr float THEIR_SHELL = .10f, THEIR_ROUND = .028f;  // share of what the same hit from him does to a tank: three of them against one, and they hardly miss who stands still
  enum { SMOKE = 1, TRACK, JAM, FIRE };
  static int step_(float beaten) { return beaten >= 1 ? FIRE : beaten >= .75f ? JAM : beaten >= .5f ? TRACK : beaten >= .25f ? SMOKE : 0; }
  struct Unit {
    bool on = false, out = false, sees = false;
    int car = -1, left = 0;  // left: rounds of this burst
    uint32_t gen = 0;
    Pilot pilot;
    float fire = 4, still = 0, drive = 0, look = 0, spread = 1, idle = 0;  // idle: seconds it has been good for nothing
  };
  Unit u[3];
  std::vector<std::pair<int, uint32_t>> wreck;  // left by their crews, game.h gives them to the traffic to clear away
  float clock = -1, again = 0;  // clock: seconds since the army was called, below 0 it has not been
  int told = 0, waves = 0, shots = 0, hits = 0;
  bool lost = false;  // one of them was left behind
  bool here = false, spent = false;  // spent: the units in the list are those of the last fight
  Rng r{4711};

  static bool steel() { return hero.mode == PM_CAR && hero.veh >= 0 && armoured(cars.v[hero.veh].kind); }
  static Look soldier(Rng &r) {
    Look l = roleLook(RL_COP, r);
    l.hatT = 7, l.topT = 5, l.shoeT = 2, l.baggy = 1.3f, l.belly = 0, l.wear = WR_BELT;
    l.hat = rgb(0x3e4430), l.top = rgb(0x4a5038), l.top2 = rgb(0x363c28), l.pants = rgb(0x454b34), l.shoe = rgb(0x2a241c);
    return l;
  }

  // ---- what a hit does. size: 1 a shell, .3 a round of 25 mm. dir: the way it flies ----
  void hit(int i, vec3 p, vec3 dir, float size, int by) {
    Vehicle &c = cars.v[i];
    if (!c.on || c.wrecked || c.guest || !armoured(c.kind)) return;  // guest: whoever drives it counts for himself
    const float x = qrot(qconj(c.q), dir).x;
    const int side = x > .6f ? 2 : x < -.6f ? 0 : 1;  // front, side, back
    static const float SHELL[3] = {.16f, .25f, .48f}, ROUND[3] = {.018f, .034f, .085f};
    const int was = step_(c.beaten);
    const bool his = by == DR_PLAYER;
    const float thin = (c.kind != VK_LAV ? 1 : his ? 1.4f : 1.25f) * (size > .9f || (his && c.kind == VK_LAV) ? 1 : .7f);
    c.beaten += (size > .9f ? SHELL[side] * (his ? 1 : THEIR_SHELL) : ROUND[side] * (his ? 1 : THEIR_ROUND)) * thin;
    const int now = step_(c.beaten);
    c.blame = by;
    fx.sparks(p, dir * -4.f, size > .9f ? 40 : 10);
    noiseAt(SX_THUD, p, size > .9f ? 1.2f : .5f, size > .9f ? .4f : .9f);
    if (i == hero.veh && hero.mode == PM_CAR) player.shake = std::max(player.shake, size > .9f ? .6f : .12f);
    if (now == was) return;
    if (now >= TRACK && was < TRACK) noiseAt(SX_SCRAPE, p, 1, .5f), fx.dust(p, {0, 1, 0}, 1);
    if (now == FIRE) c.ablaze = 14, fx.explode(c.at({-1.5f, 1.8f, 0}), .7f), noiseAt(SX_BOOM, p, .9f, 1.3f);
    if (i == hero.veh && hero.mode == PM_CAR) {
      const bool lav = c.kind == VK_LAV;
      gDash.hint(now == SMOKE ? "Smoke from the engine. The back is the weakest." : now == TRACK ? lav ? "The drive is gone: it only crawls" : "A track is off: it only turns" : now == JAM ? "The turret is stuck: turn the hull to aim" : "It burns! Get out: [F]", 5);
    }
  }
  // Smoke and flames of whatever has been hit, and the end of what burns.
  void burn(float dt) {
    for (auto &c : cars.v) {
      if (!c.on || c.beaten < .25f || c.wrecked || !armoured(c.kind)) continue;
      const vec3 back = c.at({c.kind == VK_LAV ? 1.8f : -1.9f, 2.0f, c.kind == VK_LAV ? .5f : 0});  // over the engine
      if (r.chance(c.beaten >= .5f ? .16f : .07f)) fx.smoke(back, c.v * .5f + vec3{r.r(-.3f, .3f), 2, r.r(-.3f, .3f)}, c.beaten >= .5f ? 1.7f : 1.f, .8f, 3.5f);
      if (c.ablaze <= 0) continue;
      if (r.chance(.6f)) fx.fire(back + vec3{r.r(-.7f, .7f), 0, r.r(-.7f, .7f)}, {0, r.r(1.5f, 3.5f), 0}, r.r(.7f, 1.4f), .6f);
      if (c.id == hero.veh && hero.mode == PM_CAR) gDash.hint("It burns! Get out: [F]", .3f);
      if ((c.ablaze -= dt) <= 0) cars.explode(c.id, c.blame);
    }
  }

  // ---- calling them ----
  void radio(const char *s) { gDash.talk("DISPATCH", s), police.talkT = 5; }
  void home() {  // nobody looks for him any more
    if (here && !hero.dead && !hero.busted) stamps.earn(Stamps::ARMY);
    if (here) radio("The army is going back to barracks. Thank you, everybody.");
    clock = -1, told = waves = 0, here = lost = false, police.back = false, spent = true;  // else wrecks of this fight count among the next three
    for (auto &q : u)
      if (q.on && !q.out) cars.v[q.car].engine = true;
  }
  void step(float dt) {
    burn(dt);
    if (hero.dead || hero.busted || hero.heat <= 0) {
      if (clock >= 0) home();
    } else if (clock < 0) {
      if (hero.stars() == 5 && steel()) clock = 0;
    } else {
      clock += dt;
      static const float AT[] = {6, CALL - 300, CALL - 120};
      static const char *SAY[] = {"That is a tank. Nothing we have will stop it. The army has been called.", "The army is five minutes out. Keep him in sight and keep your distance.", "The army is two minutes out. Close the streets and get everybody off them."};
      if (told < 3 && clock > AT[told]) {
        while (told < 2 && clock > AT[told + 1]) told++;
        radio(SAY[told++]);
      }
      if (clock >= CALL && !here && (again -= dt) <= 0) again = 1, arrive();
    }
    police.back = here && steel();
    int left = 0;
    for (auto &q : u)
      if (q.on) unit(q, dt), left += q.on && !q.out;
    if (here && !left && again <= 0) {
      here = false, spent = true, clock = CALL - (lost ? 60 : AGAIN), told = 3, again = 0, waves += !lost;
      if (!hero.dead && !hero.busted) stamps.earn(Stamps::ARMY);
      if (lost) return lost = false, radio("The army has lost him. They are looking, and they are a minute behind.");  // he got away from them, he did not beat them
      radio("That was all the army had here. The next ones are eight minutes out.");
      gDash.say("ARMY BEATEN BACK", "Eight minutes to get away", 0xffb52e, 4);
    }
    if (here && again > 0) again -= dt;
  }
  void arrive() {  // one a second, each from another side
    for (auto &q : u)
      if (q.on && q.out && spent) q.on = false;
    spent = false;
    int have = 0;
    while (have < 3 && u[have].on) have++;
    if (have == 3) return void((here = true, again = 0));
    if (police.room() < 2) return;
    vec3 p;
    float yaw;
    for (int t = 0; t < 12; t++) {
      if (!police.spot(130, 230, 0, p, yaw)) return;
      const vec3 e = norm(flat(p - hero.p));
      bool apart = true;
      for (auto &q : u)
        if (q.on) apart &= dot(e, norm(flat(cars.v[q.car].p - hero.p))) < (t < 8 ? .2f : .75f);
      if (!apart) continue;
      Unit &q = u[have];
      q = Unit();
      q.car = cars.spawn(have == 1 ? VK_TANK : VK_LAV, p + vec3{0, .1f, 0}, yaw, VM_SIM, have == 1 ? ARMY_TANK : vec3{-1, 0, 0});
      if (q.car < 0) return;
      Vehicle &c = cars.v[q.car];
      c.driver = DR_COP, c.mission = c.engine = c.kept = true, c.v = c.fwd() * 6.f;  // kept: nobody climbs into one with a crew
      q.on = true, q.gen = c.gen, q.fire = r.r(3, 6);
      if (have == 0) radio("The army is here. All units, pull back and close the streets.");
      if (have == 2) here = true, again = 0;
      return;
    }
  }

  // ---- one of them ----
  void leave(Unit &q, Vehicle &c) {  // the crew gets out and runs
    q.out = true;
    wreck.push_back({c.id, c.gen});
    c.driver = DR_NONE, c.in = VehCtl(), c.in.hand = true, c.mission = c.kept = false;
    for (int k = 0; k < 2; k++) {
      const vec3 p = c.at({-1, 0, (k ? -1.f : 1.f) * (c.s().half.z + .8f)});
      if (const int w = police.thug(p, c.yaw(), WP_FISTS, soldier(r), false); w >= 0) {
        Actor &n = police.a[w - NPC_N];
        n.job = Actor::FLEE, n.post = c.p;
      }
    }
    if (steel()) gDash.talk("ARMY", c.kind == VK_TANK ? "This one is done. Everybody out!" : "We are hit. Bail out, bail out!");
  }
  void unit(Unit &q, float dt) {
    Vehicle &c = cars.v[q.car];
    if (!c.on || c.gen != q.gen) return void(q.on = false);
    q.idle = c.beaten >= .75f || waterY(c.p.x, c.p.z) > c.p.y + 1 ? q.idle + dt : 0;  // cannot shoot any more, or lies in the river: nobody waits for ever for it
    if (!q.out && (c.wrecked || c.beaten >= 1 || c.driver != DR_COP || q.idle > 15)) leave(q, c);
    const float D = len(c.p - hero.p);
    if (q.out) return;
    if (clock < 0 || D > 500) {  // home, by the next road
      if (D > 150 && ::unseen(c.p, 90)) return lost |= clock >= 0, cars.remove(q.car), void(q.on = false);
      vec3 to = c.p + norm(flat(c.p - hero.p) + vec3{.01f, 0, 0}) * 160.f;
      q.pilot.way = Pilot::GO, q.pilot.prey = -1, q.pilot.care = Pilot::MINDS;
      c.in = q.pilot.drive(c, to, {0, 0, 0}, 11, false, dt);
      return;
    }
    const bool lav = c.kind == VK_LAV, his = steel();
    const int hurt = step_(c.beaten);
    gDash.blip(c.p, 0x9aa860, BI_TANK);
    const vec3 RING = lav ? LAV_RING : TANK_RING, GUN = lav ? LAV_GUN : TANK_GUN, ring = c.at(RING + vec3{0, GUN.y, 0});
    const bool known = police.unseen < 2;
    const vec3 to = known ? hero.p : police.last, chest = his ? cars.v[hero.veh].at({0, 1.6f, 0}) : hero.p + vec3{0, 1.2f, 0};
    if ((q.look -= dt) <= 0) q.look = .25f, q.sees = known && D < 260 && W.clear(ring, chest);
    if (q.sees && D < 160) police.spotted();
    // where to stand: in sight, not too near, and not for long in one place
    const float near_ = his ? lav ? 45 : 65 : 30, far_ = his ? lav ? 110 : 150 : 55;
    q.still = len(c.v) < 1 ? q.still + dt : 0;
    if (q.drive > 0) q.drive -= dt;
    if (q.still > (lav ? 9 : 16)) q.drive = lav ? 5 : 4;
    const bool halt = hurt >= TRACK || (q.sees && D < near_) || (q.sees && D < far_ && q.drive <= 0);
    if (halt) {
      c.in = VehCtl(), c.in.brk = 1;
      if (hurt == TRACK && !lav && q.sees) c.in.brk = .3f;
    } else {
      q.pilot.way = Pilot::GO, q.pilot.prey = -1, q.pilot.care = Pilot::SHOVES, q.pilot.warp = !here;
      c.in = q.pilot.drive(c, to, {0, 0, 0}, lav ? 17 : 11, true, dt);
    }
    // the gun: slower than his, and never at somebody on foot or in an ordinary car
    const vec3 at = c.local(chest) - c.local(ring);
    const float turn = hurt >= JAM || !q.sees ? 0 : wrapPi(atan2f(at.z, at.x) - c.aim), rise = clampf(atan2f(at.y, len(vec2{at.x, at.z})), -.17f, .8f) - c.tilt;
    c.aim = wrapPi(c.aim + clampf(turn, -.7f * dt, .7f * dt));
    if (q.sees && hurt < JAM) c.tilt += clampf(rise, -.4f * dt, .4f * dt);
    c.recoil = damp(c.recoil, 0, lav ? 18 : 5, dt);
    q.fire -= dt;
    if (!his || !q.sees || hurt >= JAM || q.fire > 0 || fabsf(turn) > .03f || fabsf(rise) > .05f) return;
    shoot(q, c, lav, D);
  }
  void shoot(Unit &q, Vehicle &c, bool lav, float D) {
    const vec3 RING = lav ? LAV_RING : TANK_RING, GUN = lav ? LAV_GUN : TANK_GUN;
    const quat a = qmul(qaxis({0, 1, 0}, -c.aim), qaxis({0, 0, 1}, c.tilt));
    const vec3 d0 = c.dir(qrot(a, {1, 0, 0})), m = c.at(RING + qrot(qaxis({0, 1, 0}, -c.aim), GUN) + qrot(a, {lav ? LAV_BARREL : TANK_BARREL, 0, 0}));
    const float hv = len(hero.v);
    const vec3 d = norm(d0 + r.dir() * ((lav ? .007f : .009f) * (1 + hv * .16f) * q.spread));  // the first ones go wide, and whoever drives is hard to hit
    q.spread = std::max(1.f, q.spread * .8f);
    c.recoil = 1, shots++;
    gEvents.push(EV_SHOT, m, 1, c.id, DR_COP);
    fx.flash(m, d);
    int car = -1;
    if (lav) {
      if (q.left <= 0) q.left = 4;
      q.fire = --q.left ? .32f : r.r(2.8f, 4.2f);
      noiseAt(SX_SHOT, m, 1, .62f);
      const float t = player.bullet(m, d, 300, 1.3f, DR_COP, -1, &car, nullptr, c.id);
      const vec3 p = m + d * t;
      if (t > 299) return;
      if (car >= 0 && armoured(cars.v[car].kind)) hit(car, p, d, .3f, DR_COP);
      else if (car >= 0) cars.hurt(car, p, d, .35f, DR_COP);
      hits += car == hero.veh;
      fx.dust(p - d * .15f, d * -1.2f + vec3{0, .6f, 0}, .35f);
      return;
    }
    q.fire = r.r(7, 9.5f);
    noiseAt(SX_BOOM, m, 1.1f, 1.3f);
    fx.fire(m, d * 6.f, 1.1f, .25f);
    for (int i = 0; i < 4; i++) fx.smoke(m + d * (.4f * i), d * (3.f - .4f * i) + vec3{0, .5f, 0}, .9f, .35f, 1.6f);
    float t = carsRay(m, d, W.ray(m, d, 300, true), &car, c.id);
    if (const float land = Player::landRay(m, d, t); land < t) t = land, car = -1;
    Trains::Struck s;
    if (const float w = trains.ray(m, d, t, &s); w < t) t = w, car = -1, trains.struck(s, 1);
    const vec3 p = m + d * t;
    if (car >= 0) hit(car, p, d, 1, DR_COP);
    hits += car >= 0 && car == hero.veh;
    if (t < 299) cars.blast(p - d * .2f, DR_COP, c.id);
  }
};
static Army army;
void Player::armour(int i, vec3 p, vec3 dir, float size) { army.hit(i, p, dir, size, DR_PLAYER); }
