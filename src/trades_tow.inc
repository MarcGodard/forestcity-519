  // ==== towing: a deck that slides back and tips, a winch, a car on it ====
  enum { BED_UP, BED_DOWN, BED_HOOK, BED_WINCH, BED_BACK, BED_FULL, BED_TIP, BED_OFF, BED_HOME };  // full: a car on it. tip, off: down with it again
  Missions::Slot bed, cargo;
  int stage = BED_UP;
  float along = 0, from_ = 0, side_ = 0, askew = 0, rest_ = 0, bedT = 0;  // along: where the middle of the car is, on the deck as if it lay flat
  bool nose = true;                                                    // it faces the cab
  static Vehicle *wrecker() { return hero.riding() && hero.veh >= 0 && tows(cars.v[hero.veh].kind, cars.v[hero.veh].col) && !cars.v[hero.veh].wrecked ? &cars.v[hero.veh] : nullptr; }
  static bool light(const Vehicle &c) { return c.s().cls == VC_CAR && c.s().half.x < 3 && c.s().mass < 3200 && !flies(c.kind) && !armoured(c.kind); }
  // A point of the middle line of the deck, `x` as on the flat deck; past its end it is on the ground behind it.
  static vec3 onDeck(const Vehicle &t, float x) {
    const float E = TowDeck::TAIL;
    if (x >= E) return t.at(TowDeck::at(t.run[0], {x, TowDeck::TOP, 0}));
    const vec3 f = TowDeck::at(t.run[0], {E, TowDeck::TOP, 0});
    vec3 p = t.at({f.x + x - E, 0, 0});
    p.y = W.ground(p.x, p.z, p.y + .6f).y;
    return p;
  }
  void lay(const Vehicle &t, Vehicle &c) const {
    const VehSpec &s = c.s();
    const float f = nose ? 1.f : -1.f, k = sat((along - from_) / std::max(.5f, TowDeck::TAIL - from_));  // it comes into line before it is on
    const vec3 a = onDeck(t, along + f * s.axF), b = onDeck(t, along + f * s.axR), d = norm(a - b), m = b + (a - b) * (-s.axR / (s.axF - s.axR));
    const vec3 z = t.right(), up = norm(cross(z * f, d)), u = up.y < 0 ? up * -1.f : up;
    const float w = askew * (1 - k);
    c.p = m + z * (side_ * (1 - k));
    c.q = qnorm(qmul(qaxis(u, -w), qbasis(d, u)));
    c.v = t.v, c.w = {0, 0, 0}, c.mode = VM_PARKED, c.idle = 9, c.driver = DR_NONE;
    for (float &q : c.susp) q = SUSP_REST;
  }
  void letGo(bool still_) {
    Vehicle *t = of(bed), *c = of(cargo);
    if (c) {
      c->tow = -1, c->mode = VM_SIM, c->idle = 0, c->locked = c->mission = false;
      if (still_) c->v = {0, 0, 0};
    }
    if (t) t->tow = -1;
    cargo = Missions::Slot();
  }
  // Before the cars are copied or thrown out: the car on the deck stands on the ground behind the truck, and the deck is up.
  void setDown() {
    Vehicle *t = of(bed), *c = of(cargo);
    if (t && c && stage >= BED_WINCH) {
      const float yaw = t->yaw() + (nose ? 0 : PI);
      vec3 p = t->at({TowDeck::TAIL - c->s().half.x - 1, 0, 0});
      vec2 s{0, 0};
      p.y = gTown.on && fabsf(t->p.y - gTown.lift(t->p.x, t->p.z)) < 1.5f ? gTown.lift(p.x, p.z, &s) : W.ground(p.x, p.z, t->p.y + 1).y;
      c->p = p, c->q = qbasis(norm(projPlane(yawDir(yaw), Town::normal(s))), Town::normal(s)), c->v = c->w = {0, 0, 0};
      letGo(true);
    }
    if (t) t->run[0] = 0;
    cargo = Missions::Slot(), stage = BED_UP, levers.on = false;
  }
  static bool reachable(const Vehicle &t, const Vehicle &c, float *x = nullptr, float *side = nullptr, float *bend = nullptr) {
    const vec3 l = t.local(c.p);
    const float a = wrapPi(c.yaw() - t.yaw()), b = fabsf(a) > PI / 2 ? wrapPi(a + PI) : a, gap = TowDeck::foot() - l.x - c.s().half.x;  // from the end of the deck to the car
    if (x) *x = gap;
    if (side) *side = l.z;
    if (bend) *bend = b;
    return gap > .2f && gap < 7 && fabsf(l.z) < 1.5f + gap * .1f && fabsf(b) < .42f && fabsf(l.y) < 1.2f;
  }
  bool mayTow(const Vehicle &c) const {
    if (!c.on || c.id == hero.veh || c.driver > 0 || c.guest || !light(c) || dot(c.v, c.v) > .2f || c.up().y < .7f || c.tow >= 0) return false;
    return c.wrecked || c.his || c.stolen || missions.his(c) || (of(called) == &c) || wanted(c) || c.health < .4f;  // somebody's parked car stays where it is
  }
  Missions::Slot called;

  // Nobody is in the way of what moves: the deck, and the car on the cable. Who is steps aside, and until then it waits.
  static bool clear_(const Vehicle &t, const Vehicle *c, float dt) {
    bool ok = true;
    const auto one = [&](vec3 &p) {
      if (fabsf(p.x - t.p.x) > 16 || fabsf(p.z - t.p.z) > 16 || fabsf(p.y - t.p.y) > 3) return;
      for (float h : {.45f, 1.1f}) {
        vec3 n;
        float d = gearBall(t, p + vec3{0, h, 0}, .46f, n);
        if (vec3 m; c)
          d = std::max(d, carBall(*c, p + vec3{0, h, 0}, .46f, m));
        if (d <= 0) continue;
        ok = false;
        const vec3 f = t.right() * sgn(t.local(p).z + .01f);  // to the side: between the deck and the car there is no other way out
        p += norm(flat(f)) * std::min(d + .01f, 1.1f * dt);
        vec3 z;
        W.collide(p, .26f, .4f, 1.6f, z);
        return;
      }
    };
    if (hero.mode == PM_FOOT) one(hero.p);
    if (hero.mode == PM_FOOT && !ok) gDash.hint("Stand clear of the deck", .3f);
    for (auto &n : life.npc)
      if (n.on && n.rag < 0) one(n.p);
    for (auto &a : missions.act)
      if (const vec3 was = a.p; a.on && (one(a.p), len(flat(a.p - was)) > 1e-4f)) a.to = a.p + norm(flat(a.p - was)) * 1.2f, a.stuck = 0;  // his place is there now
    return ok;
  }
  // The levers are on both sides of the truck, ahead of the wheels and a step out from all that moves. He walks there by himself; a key of his own
  // stops him, and then it all stands still until he is back, or sits in the cab. Once he is gone for good the rest runs without him.
  struct Levers {
    bool on = false;  // the work waits for him
    int side = 0, tried = 0;
    bool go = false, there = false, round = false;  // round: he is past the corner of the deck
    float t = 0, near_ = 1e9f;
  } levers;
  static vec3 leverSpot(const Vehicle &t, int side) { return t.at({TowDeck::LEVER, 0, TowDeck::STAND * side}); }
  static bool wayTo(const Vehicle &t, int side, float from) {
    for (float x = from; x < TowDeck::LEVER + 1; x += 1.2f) {
      const vec3 a = t.at({x, .9f, 1.3f * side});
      if (W.ray(a, t.right() * (float)side, 1.3f, true) < 1.1f) return false;
      for (auto &o : cars.v)
        if (vec3 n; o.on && o.id != t.id && (o.mode != VM_RAIL || dot(o.v, o.v) < .1f) && o.id != t.tow && carNear(o, a, 1) && carBall(o, t.at({x, .7f, TowDeck::STAND * side}), .32f, n) > 0) return false;
    }
    return true;
  }
  void toLevers(const Vehicle &t) {
    levers = Levers();
    const float x = std::min(t.local(hero.p).x, -6.f);
    levers.side = wayTo(t, 1, x) || !wayTo(t, -1, x) ? 1 : -1;  // away from the traffic if he can
    levers.on = levers.go = true, player.lead(t.right() * (float)levers.side);
  }
  bool atLevers(const Vehicle &t, const Vehicle *c, bool runs, float dt) {
    if (hero.dead || hero.busted || hero.riding() || len(flat(hero.p - t.p)) > 25) levers.on = false;
    if (!levers.on) return true;
    if (hero.mode != PM_FOOT) return false;
    const vec3 l = t.local(hero.p);
    levers.go &= player.led;  // else a key of his own
    if (!levers.go && !levers.there)
      for (int s : {1, -1})
        if (len(flat(leverSpot(t, s) - hero.p)) < .75f) levers.side = s, levers.there = true;
    const vec3 to = leverSpot(t, levers.side), d = flat(to - hero.p);
    if (levers.go && len(d) < .30f) levers.go = false, levers.there = true;
    if (levers.there && len(d) > 1.5f) levers.there = false;  // he may run a step past them: that is not leaving
    if (levers.there) {
      const vec3 f = t.right() * (float)-levers.side, r = cross(f, vec3{0, 1, 0});
      if (len(flat(player.hv)) < .6f) hero.p += d * std::min(1.f, 6 * dt);
      hero.yaw = lerpAng(hero.yaw, atan2f(f.z, f.x), std::min(1.f, 7 * dt));
      const vec3 k = t.at({TowDeck::LEVER, TowDeck::LEVER_Y + .03f, (TowDeck::LEVER_Z + .03f) * levers.side});
      for (int q = 0; q < 2; q++) player.lever[q] = k + r * (q ? .21f : -.21f) - f * (q && runs ? .05f + .015f * sinf(gTime * 9) : .02f);
      player.leverEye = c ? c->p + vec3{0, .5f, 0} : t.at({-4, 1.2f, 0}), player.leverOn = true;
      return len(d) < .35f;
    }
    if (levers.go) {
      if (!levers.round && l.z * levers.side > 1.75f) levers.round = true, levers.near_ = 1e9f, levers.t = 0;
      const vec3 a = levers.round ? to : t.at({std::min(l.x, TowDeck::foot() - .3f), 0, TowDeck::STAND * levers.side}), w = flat(a - hero.p);
      if (len(w) < levers.near_ - .1f) levers.near_ = len(w), levers.t = 0;
      if ((levers.t += dt) > 1.8f) {  // a tree, a fence
        if (levers.tried++) return levers.on = false, true;
        levers.side = -levers.side, levers.round = false, levers.near_ = 1e9f, levers.t = 0;
      }
      player.lead(norm(w) * (levers.round && len(w) < 1.2f ? .45f : .85f));
      return false;
    }
    for (int s : {1, -1}) beacons.add(onLand(leverSpot(t, s) + vec3{0, .5f, 0}), .35f, 0x4aa8ff);
    gDash.hint("The deck stops: go to the levers at the side of the truck, or into the cab", .3f);
    return false;
  }

  void towing(float dt) {
    Vehicle *t = of(bed), *c = of(cargo), *mine = wrecker();
    if (stage != BED_UP && t && mine && mine != t) setDown(), bed = Missions::Slot(), t = c = nullptr;  // he sits in another one
    if (stage != BED_UP && (!t || t->wrecked || (stage >= BED_WINCH && stage != BED_HOME && !c))) {
      if (t && !t->wrecked) stage = c ? stage : BED_HOME;
      if (!t || t->wrecked) letGo(false), stage = BED_UP, bed = Missions::Slot(), t = nullptr;
    }
    if (stage == BED_UP) {
      if (!mine) return;
      if (bed.i != mine->id || bed.gen != mine->gen) bed = {mine->id, mine->gen};
      t = mine;
    }
    if (!t) return;
    t->run[1] = !(paper.on && as == TOW) && (stage != BED_UP || (as == TOW && st == 0 && len(t->p - call.at) < 60));  // its lamps, not where he wants no eyes
    const bool still_ = len(t->v) < .3f, here = mine == t;
    bedT += dt;
    const auto move = [&](float to, float secs) {
      const float was = t->run[0];
      t->run[0] = to > was ? std::min(to, was + dt / secs) : std::max(to, was - dt / secs);
      if (t->run[0] != was && fmodf(gTime, .6f) < dt) noiseAt(SX_PACKER, t->at({-3, 1, 0}), .3f, .8f);
      return t->run[0] == to;
    };
    const bool alongside = stage == BED_WINCH || stage == BED_BACK;
    bool held = false;
    if (alongside && !here) held = !atLevers(*t, c, still_, dt);
    if (stage != BED_UP && stage != BED_HOOK && stage != BED_FULL) {
      const bool free_ = clear_(*t, stage >= BED_WINCH && stage < BED_HOME ? c : nullptr, dt);
      held = held || !free_;
    }
    const auto drivesOff = [&] {  // nothing of this is for a moving truck, or while somebody is in the way
      if (still_) return held;
      if (here && len(t->v) > .8f) t->v -= flat(t->v) * std::min(1.f, 5 * dt), gDash.hint("The deck is not up yet", .2f);
      return true;
    };
    switch (stage) {
      case BED_UP: {
        if (t->run[0] > 0 && clear_(*t, nullptr, dt)) move(0, 4);
        Vehicle *b = nullptr;
        float near_ = 1e9f;
        for (auto &q : cars.v) {
          if (!mayTow(q) || len(q.p - t->p) >= 18) continue;
          const float far_ = len(q.p - t->p) + (reachable(*t, q) ? 0 : t->local(q.p).x > 0 ? 40 : 20);  // the one behind him is meant
          if (far_ < near_) near_ = far_, b = &q;
        }
        if (!b || gDash.owned() || gigs.phone() || (paper.on && st == LEAVE)) return;
        float gap, off, bend;
        const bool ok = reachable(*t, *b, &gap, &off, &bend);
        if (!ok) {
          if ((of(called) == b || wanted(*b)) && len(t->v) < 4)
            gDash.hint(gap < .2f && fabsf(off) < 2 && t->local(b->p).x < 0 ? std::string("Too close. Leave room for the deck to come down") : t->local(b->p).x > -4 ? std::string("Pull past it, then back up to it") : gap < 9 ? fmt("Back up straight to it: %.1f m, %.1f m to the %s, %d degrees askew", std::max(0.f, gap), fabsf(off), off < 0 ? "driver's side" : "passenger side", (int)(fabsf(bend) * 57.3f)) : fmt("Back up to it: %.0f m", gap), .2f);
          return;
        }
        if (!still_) return gDash.hint(fmt("Good. Stop here: %.1f m", gap), .2f);
        gDash.own(wanted(*b) ? "E: let the deck down for " + plateOf(*b) : std::string("E: let the deck down"));
        if (!gKeys.act) return;
        gKeys.act = false;
        cargo = {b->id, b->gen}, stage = BED_DOWN, bedT = 0;
        return;
      }
      case BED_DOWN:
        if (drivesOff()) return;
        if (!move(1, 5)) return;
        stage = BED_HOOK, bedT = 0;
        if (here) gDash.hint("Get out and hook the cable to it", 5);
        return;
      case BED_HOOK: {
        if (!c || !mayTow(*c) || !reachable(*t, *c)) {
          stage = BED_HOME, cargo = Missions::Slot();
          return;
        }
        if (here) {
          if (drivesOff()) return;
          gDash.own("Get out and hook the cable to it.  E: deck up again");
          if (gKeys.act) gKeys.act = false, stage = BED_HOME, cargo = Missions::Slot();
          return;
        }
        const vec3 l = t->local(c->p);
        const vec3 at = t->at({l.x + c->s().half.x + .2f, 0, l.z});
        beacons.add(onLand(at + vec3{0, .5f, 0}), .5f, 0x4aa8ff);
        if (hero.mode != PM_FOOT || len(flat(hero.p - at)) > 2.2f) return;
        gDash.own("E: hook the cable to it");
        if (!gKeys.act) return;
        gKeys.act = false;
        nose = fabsf(wrapPi(c->yaw() - t->yaw())) < PI / 2;
        along = from_ = TowDeck::TAIL + (l.x - TowDeck::foot());
        side_ = l.z, askew = wrapPi(c->yaw() - t->yaw() - (nose ? 0 : PI));
        rest_ = restOf(c->kind, nose);
        t->recoil = 1;
        cars.couple(t->id, c->id), c->mission = c->locked = true, c->siren = false;
        noiseAt(SX_CLANK, at, .6f, 1.2f);
        stage = BED_WINCH, bedT = 0, toLevers(*t);
        return;
      }
      case BED_WINCH:
        if (drivesOff()) return lay(*t, *c);
        t->recoil = std::max(0.f, t->recoil - dt / .7f);  // first the cable comes tight
        along = std::min(rest_, along + .75f * dt * (1 - smooth(.1f, .5f, t->recoil)));
        if (fmodf(gTime, .7f) < dt) noiseAt(SX_PACKER, t->at({-.3f, 1.4f, 0}), .35f, 1.2f);
        lay(*t, *c);
        if (along >= rest_) stage = BED_BACK, bedT = 0, noiseAt(SX_CLANK, c->p, .5f, .8f);
        return;
      case BED_BACK:
        if (!drivesOff() && move(0, 5)) {
          stage = BED_FULL, bedT = 0, noiseAt(SX_THUD, t->p, .4f, .9f);
          gDash.hint("Straps on. Easy round the corners", 3);
        }
        return lay(*t, *c);
      case BED_FULL: {
        lay(*t, *c);
        if (!here || !still_ || gDash.owned()) return;
        const bool there = as == TOW && (st == 1 || (paper.on && st == PUTBACK)) && len(flat(t->p - drop_)) < 11;
        if (!there && !t->in.hand) {
          if (as != TOW) gDash.hint("A car on the deck. To let it down: hold the handbrake, then E", .2f);
          return;
        }
        if (!roomBehind(*t, *c)) return gDash.hint("No room behind the truck to let it down", .2f);
        gDash.own(there ? "E: let the car down here" : "E: let the car down");
        if (gKeys.act) gKeys.act = false, stage = BED_TIP, bedT = 0;
        return;
      }
      case BED_TIP:
        if (!drivesOff() && move(1, 5)) stage = BED_OFF, bedT = 0;
        return lay(*t, *c);
      case BED_OFF: {
        const float end = TowDeck::TAIL - c->s().half.x - .5f;
        from_ = -1e3f, side_ = askew = 0;
        if (!drivesOff()) along = std::max(end, along - .8f * dt * smooth(0, .6f, bedT));
        lay(*t, *c);
        if (along > end) return;
        letGo(true), stage = BED_HOME, bedT = 0;
        return;
      }
      case BED_HOME:
        if (!drivesOff() && move(0, 4)) stage = BED_UP;
        return;
    }
  }
  // Its nose before the winch, as long as its hind wheels are well on the deck: a long one reaches over the drum with its bumper.
  static float restOf(int kind, bool nose_) {
    const VehSpec &s = VEH[kind];
    return std::min(TowDeck::HEAD - .12f - s.half.x, std::max(TowDeck::HEAD - .90f - s.half.x, TowDeck::TAIL + .30f + (nose_ ? -s.axR : s.axF)));
  }
  // The cable from the drum to the car, and the straps over its wheels: all from the snapshot, so that films and replays have them too.
  static void cables(MB &b, const Snap &s, const View &v) {
    for (const VehS &t : s.veh_)
      if (t.kind == VK_WORK && tows(t.kind, t.col) && len(t.p - v.eye) < 70 && t.burn < .5f) cableOf(b, s, t);
  }
  static void cableOf(MB &b, const Snap &s, const VehS &t) {
    const mat4 was = b.X;
    const float u = t.ex[0], tip = TowDeck::tip(u);
    const auto deck = [&](vec3 p) { return t.p + qrot(t.q, TowDeck::at(u, p)); };
    const auto flat_ = [&](vec3 w) {  // the other way: into the axes of the deck as if it lay flat
      const vec3 l = qrot(qconj(t.q), w - t.p);
      const float x = l.x - TowDeck::PX, y = l.y - TowDeck::PY;
      return vec3{TowDeck::PX + TowDeck::slide(u) + cosf(tip) * x + sinf(tip) * y, TowDeck::PY - sinf(tip) * x + cosf(tip) * y, l.z};
    };
    const int k = (int)lroundf(t.ex[2]) - 1;
    const VehS *c = k >= 0 && k < VEH_MAX && s.veh_[k].kind >= 0 && VEH[s.veh_[k].kind].cls == VC_CAR && len(s.veh_[k].p - t.p) < 25 ? &s.veh_[k] : nullptr;
    const vec3 from = deck({TowDeck::DRUM - .02f, TowDeck::DRUM_Y + TowDeck::WOUND, 0});
    const float r = .0085f;
    vec3 to = deck({TowDeck::HEAD - .74f, TowDeck::TOP + .03f, .05f}), out = norm(deck({-1, TowDeck::TOP, 0}) - deck({0, TowDeck::TOP, 0}));
    float slack = .35f;
    if (c) {
      const int e = dot(qrot(c->q, {1, 0, 0}), qrot(t.q, {1, 0, 0})) < 0;
      vec3 p = carArt.info[c->kind].pull[e][c->broken >> (e ? VP_BUMP_R : VP_BUMP_F) & 1];
      if (c->dent >= 0) p += latticeAt(VEH[c->kind], gDents.d[c->dent].d, p);
      const vec3 ax = qrot(c->q, {e ? -1.f : 1.f, 0, 0});
      const vec3 eye = c->p + qrot(c->q, p) + ax * .035f;
      b.st = S(0x55585c, M_METAL, .5f, 0, .7f);
      b.cyl(eye - ax * .09f, eye + ax * .012f, .013f, .013f, 8, true);  // the tow eye of the car
      slack = sat(t.ex[3]), to = eye, out = norm(eye - from);
    }
    const vec3 up = deck({0, 1, 0}) - deck({0, 0, 0});
    const float L = len(to - from), hook = std::min(.13f, L * .4f);
    const vec3 end = to - out * hook;
    // tight it is a straight line, and that clears the edge of the deck; slack it lies on whatever is below it
    std::vector<vec3> w;
    const int N = slack > .01f ? 22 : 1;
    for (int i = 0; i <= N; i++) {
      const float q = i / (float)N;
      vec3 p = lerp(from, end, q) - up * (slack * std::min(.9f, .16f * L) * 4 * q * (1 - q));
      if (i && i < N) {
        const vec3 d = flat_(p);
        if (d.x > TowDeck::TAIL - .16f) p = deck({d.x, std::max(d.y, TowDeck::TOP + r + (fabsf(d.z) > 1.12f ? .10f : .012f)), d.z});
        else if (c)
          if (const vec3 l = qrot(qconj(c->q), p - c->p); l.y < r + .01f) p = c->p + qrot(c->q, {l.x, r + .01f, l.z});
      }
      w.push_back(p);
    }
    b.st = S(0x9a9ea3, M_METAL, .42f, 0, .75f);
    b.tube(w, r, 7);
    {  // the hook: a sleeve on the cable, a shank, the bend through the eye
      const vec3 d = norm(to - end), n = norm(projPlane(up, d));
      b.st = S(0x3b3d40, M_METAL, .5f, 0, .6f);
      b.cyl(end - d * .05f, end + d * .02f, .015f, .015f, 8, true);
      b.st = S(0xb02318, M_METAL, .5f, 0, .3f);
      std::vector<vec3> h{end + d * .02f};
      const vec3 m = to - d * .026f;
      for (int i = 0; i <= 7; i++) {
        const float a = lerp(-.75f, 1.45f, i / 7.f) * PI;
        h.push_back(m - d * (cosf(a) * .030f) - n * (sinf(a) * .030f));
      }
      if (hook > .08f) b.tube(h, .0095f, 6);
    }
    // the two cheeks of the drum turn with what it winds in
    const float turn = L / TowDeck::WOUND;
    b.X = mTrans(t.p) * mQuat(t.q);
    for (float z : {-.185f, .185f}) {
      const auto at = [&](float a, float q, float dz) { return TowDeck::at(u, {TowDeck::DRUM + cosf(a) * q, TowDeck::DRUM_Y + sinf(a) * q, z + dz}); };
      b.st = S(0x2c2e31, M_METAL, .5f, 0, .5f);
      b.cyl(at(0, 0, -.006f), at(0, 0, .006f), .118f, .118f, 14, true);
      b.st = S(0xd8b020, M_PLAIN, .5f);
      for (int i = 0; i < 4; i++) b.cyl(at(turn + i * PI / 2, .093f, -.010f), at(turn + i * PI / 2, .093f, .010f), .013f, .013f, 6, true);
    }
    // straps, once the deck is home: from the deck up over each tire and down again
    if (c && u < .002f) {
      const VehSpec &q = VEH[c->kind];
      const vec3 *dn = c->dent >= 0 ? gDents.d[c->dent].d : nullptr;
      b.X = mTrans(c->p) * mQuat(c->q);
      for (int i = 0; i < 4; i++) {
        if (c->broken >> (VP_WHEEL_FL + i) & 1) continue;
        const vec3 h = wheelHub(c->kind, i, c->susp[i], dn);
        const float mid = h.z + sgn(h.z) * q.wheelW * .20f, R_ = q.wheelR + .006f, a0 = .12f, foot = h.x > 0 ? 1.f : -1.f;
        std::vector<vec2> p{{R_ + .045f, .004f - h.y}};
        for (int j = 0; j <= 12; j++) {
          const float a = lerp(a0, PI - a0, j / 12.f);
          p.push_back({cosf(a) * R_, sinf(a) * R_});
        }
        p.push_back({-R_ - .045f, .004f - h.y});
        b.st = S(0xe0a21a, M_CLOTH, .85f);
        for (size_t j = 0; j + 1 < p.size(); j++) {
          const vec2 A = p[j], B = p[j + 1], t2 = norm(B - A), n{t2.y, -t2.x};
          const float hw = .026f, th = .005f;
          const auto P = [&](vec2 o, float side, float lift) { return vec3{h.x + o.x + n.x * lift, h.y + o.y + n.y * lift, mid + side * hw}; };
          b.quad(P(A, 1, th), P(B, 1, th), P(B, -1, th), P(A, -1, th));
          b.quad(P(A, -1, 0), P(B, -1, 0), P(B, 1, 0), P(A, 1, 0));
          for (float g : {1.f, -1.f}) {
            const vec3 a = P(A, g, 0), e = P(B, g, 0), f = P(B, g, th), d = P(A, g, th);
            g > 0 ? b.quad(a, e, f, d) : b.quad(d, f, e, a);
          }
        }
        b.st = S(0x8d9196, M_METAL, .45f, 0, .7f);
        b.box({h.x + foot * (R_ + .045f), .035f, mid}, {.012f, .035f, .034f});  // the ratchet, and a ring on the other side
        b.box({h.x - foot * (R_ + .045f), .012f, mid}, {.012f, .012f, .034f});
      }
    }
    b.X = was;
  }
  static bool roomBehind(const Vehicle &t, const Vehicle &c) {
    const float need = 2 * c.s().half.x + 1;
    for (float z : {-.7f, .7f})
      if (W.ray(t.at({TowDeck::TAIL - .2f, .7f, z}), t.fwd() * -1.f, need + 3) < need + 2) return false;
    for (auto &o : cars.v)
      if (o.on && o.id != t.id && o.id != c.id)
        if (const vec3 l = t.local(o.p); l.x < -4 && l.x > TowDeck::TAIL - 1.9f - need - o.s().half.x && fabsf(l.z) < 1.2f + o.s().half.z && fabsf(l.y) < 2) return false;
    return true;
  }

  // ---- the calls ----
  struct Trouble {
    const char *what, *says;
    float hurt, pays;
    int rank, season;  // season: only in this one, -1 always
  };
  static const std::vector<Trouble> &troubles() {
    static const std::vector<Trouble> L = {{"Will not start", "It clicks. It has clicked for an hour. I have started to click back.", 0, 1, 0, -1}, {"Boiled over", "There was steam, and then there was a lot of steam.", .3f, 1, 0, -1},
                                           {"Dead battery", "I only listened to the game. The whole game. And overtime.", 0, 1, 0, 3}, {"Met a hydro pole", "The pole is fine. Thanks for asking about the pole.", .5f, 1.2f, 0, -1},
                                           {"Met a deer", "It walked off. I would like to do that too.", .4f, 1.2f, 1, -1}, {"Rolled into a wall", "I put it in park. I am nearly sure I put it in park.", .35f, 1.2f, 1, -1},
                                           {"Badly smashed", "Everybody is all right. The car is not everybody.", .72f, 1.5f, 1, -1}, {"Summer tires in winter", "They said all-season. This is a season.", .3f, 1.3f, 0, 3},
                                           {"A collector's car", "Please do not breathe on it. Sorry. You may breathe. Over there.", .05f, 1.9f, 2, -1}};
    return L;
  }
  struct Call {
    int what = 0, lane = -1, kind = VK_SALOON;
    vec3 at, dir;
    std::string street;
    float near_ = 0, way = 0;
    long pay = 0;
    uint32_t seed = 0;
    bool repo = false;
    int dock = 0, shop = -1;  // which compound, or the garage when it can be mended
  } call;
  std::vector<Call> calls;
  vec3 drop_;
  struct Shop {
    std::string name;
    vec2 p;  // where a car is let down: the kerb before it, which every truck can reach
  };
  static const std::vector<Shop> &shops() {
    static const std::vector<Shop> all = [] {
      std::vector<Shop> o;
      const auto add = [&](const std::string &name, vec2 g) {
        float best = 1e9f;
        vec2 to = g;
        for (auto &l : gMap.lane) {
          if (l.link || l.right >= 0 || l.len < 30 || l.road < 0 || l.road >= (int)gTown.road.size() || gTown.road[l.road].rank < 2 || gTown.road[l.road].tunnel() || gTown.road[l.road].bridge()) continue;
          const TownRoad &w = gTown.road[l.road];
          for (float s = 14; s < l.len - 14; s += 6) {
            vec3 d;
            const vec3 p = gMap.at(int(&l - gMap.lane.data()), s, &d);
            const float off = len(vec2{p.x, p.z} - g);
            if (off >= best) continue;
            const float aside = std::max(0.f, w.hw - Kit::offRoad(w, {p.x, p.z}) - VEH[VK_WORK].half.z - .3f);
            best = off, to = {p.x - d.z * aside, p.z + d.x * aside};
          }
        }
        if (best < 150) o.push_back({name, to});
      };
      for (auto &g : Kit::garages()) add(nice(g.k->get("map")), {g.p.x, g.p.z});
      for (auto &j : Work::jobs())
        if (!strcmp(j.what, "garage")) add("the garage", j.at);
      return o;
    }();
    return all;
  }
  static bool mends(const Trouble &t) { return t.hurt < .6f; }
  vec2 goes(const Call &q) const { return q.shop >= 0 ? shops()[q.shop].p : docks()[q.dock].p; }
  std::string whither() const { return call.shop < 0 ? std::string("the compound on ") + (docks()[call.dock].name + strlen("the dock on ")) : shops()[call.shop].name; }
  void findCalls() {
    calls.clear();
    const int n = rank(TOW);
    const float far_ = 1500 + 900.f * n;
    for (int k = 0; k < 4000 && calls.size() < 3; k++) {
      Call q;
      q.lane = r.i((int)gMap.lane.size());
      const Lane &l = gMap.lane[q.lane];
      if (l.link || l.right >= 0 || l.len < 70 || l.spd > 17 || l.road < 0 || l.road >= (int)gTown.road.size()) continue;
      const TownRoad &w = gTown.road[l.road];
      if (w.rank < 4 || w.rank > 6 || w.tunnel() || w.bridge() || w.dips || w.low || w.hw < 3.8f || !*gTown.text(w.name)) continue;
      q.at = gMap.at(q.lane, l.len * r.r(.4f, .6f), &q.dir);
      q.near_ = len(flat(q.at - hero.p));
      if (q.near_ < 200 || q.near_ > far_) continue;
      do q.what = r.i((int)troubles().size());
      while (troubles()[q.what].rank > n || (troubles()[q.what].season >= 0 && troubles()[q.what].season != gEnv.season));
      bool same = false;
      for (auto &e : calls) same |= e.what == q.what;
      if (same) continue;
      const vec3 rt{-q.dir.z, 0, q.dir.x};
      q.kind = troubles()[q.what].pays > 1.8f ? (int)VK_MUSCLE : std::array<int, 6>{VK_SALOON, VK_HATCH, VK_CROSS, VK_MINIVAN, VK_PICKUP, VK_COMPACT}[r.i(6)];
      q.at += rt * std::max(0.f, w.hw - Kit::offRoad(w, {q.at.x, q.at.z}) - VEH[q.kind].half.z - .3f);
      q.at = ground({q.at.x, q.at.z});
      if (gTown.at(q.at.x, q.at.z) != TC_ROAD) continue;
      bool taken = false;
      for (auto &s : traffic.spot) taken |= s.kind >= 0 && !s.kerb && len(flat(s.p - q.at)) < 14;
      if (taken) continue;
      const auto &D = docks();
      for (int i = 1; i < (int)D.size(); i++)
        if (len(vec2{q.at.x, q.at.z} - D[i].p) < len(vec2{q.at.x, q.at.z} - D[q.dock].p)) q.dock = i;
      if (mends(troubles()[q.what]))
        for (int i = 0; i < (int)shops().size(); i++)
          if (q.shop < 0 || len(vec2{q.at.x, q.at.z} - shops()[i].p) < len(vec2{q.at.x, q.at.z} - shops()[q.shop].p)) q.shop = i;
      q.way = 1.35f * len(vec2{q.at.x, q.at.z} - goes(q));
      q.street = nice(gTown.text(w.name)), q.seed = r.next();
      q.pay = lroundf(((q.near_ * 1.35f + q.way) / 9 + 110) / 60 * 46 * troubles()[q.what].pays * (1 + .08f * n) / 5) * 5;
      if (REPO && n >= 1 && k < 2500 && calls.size() == 2 && (q.near_ < 350 || !repoCall(q))) continue;  // the third of the page
      calls.push_back(q);
    }
  }
  void tower(float dt) {  // in the cab without a job: E
    Vehicle *c = wrecker();
    (void)dt;
    if (!c || missions.cur >= 0 || missions.restT > 0 || hero.heat > 0 || stage != BED_UP || gigs.phone() || gDash.owned() || len(c->v) > .5f) return;
    gDash.hint("E: who needs a tow?", .2f);
    if (!gKeys.act) return;
    gKeys.act = false;
    if (gEnv.live) return gDash.hint("Calls are for your own game: others here would not see the car on the deck", 4);
    findCalls();
    gigs.row.clear();
    for (size_t i = 0; i < calls.size(); i++) gigs.row.push_back({Gigs::TRADE + 20 + (int)i, calls[i].repo ? fmt("$%ld  Repossession: ", calls[i].pay) + paperNext.what : fmt("$%ld  %s, %s", calls[i].pay, troubles()[calls[i].what].what, far_(calls[i].near_).c_str()), nullptr});
    gigs.row.push_back({Gigs::AWAY, calls.empty() ? "Everybody is on the road. Ask again" : "None of these", nullptr});
    gigs.title = "TOW CALLS", gigs.at = 0, gigs.pageT = -6;
    snd.play(SX_PAGER, .5f);
  }
  void takeCall(int k) {
    if (k < 0 || k >= (int)calls.size() || !wrecker() || missions.cur >= 0) return;
    call = calls[k];
    missions.sideBegin(Missions::TRADE);
    drop();
    as = TOW, shape = 1, knockT = sayT = 0, called = Missions::Slot(), hp0 = 1;
    drop_ = ground(call.shop >= 0 ? goes(call) : docks()[call.dock].p + outOf(docks()[call.dock]) * 26.f);
    clock = whole = (call.near_ * 1.35f) / 6 + 140;
    gigs.feelStart();
    if (call.repo) return takeRepo();
    gDash.talk("TOW DESK", std::string(troubles()[call.what].what) + " on " + call.street + ". They are cold, bored or both.");
  }
  float hp0 = 1;
  void towJob(float dt) {
    if (paper.on) return repoJob(dt);
    Vehicle *truck = of(bed);
    clock -= dt, sayT = std::max(0.f, sayT - dt), knockT = std::max(0.f, knockT - dt);
    if (giveUp("CALL DROPPED", "Another truck takes it", st ? .2f : .7f, dt)) return;
    CastMember &a = missions.act[0];
    Vehicle *c = of(called);
    if (!c && called.i >= 0) return failed("CAR LOST", "The owner has questions", 0);
    if (!c) {
      const int i = put(call.kind, call.at, atan2f(call.dir.z, call.dir.x), {-1, 0, 0});
      if (i >= 0) {
        c = &cars.v[i], called = {i, c->gen};
        const Trouble &T = troubles()[call.what];
        c->lights |= VL_LEFT | VL_RIGHT;
        if (T.hurt > .1f) {
          for (int q = 0; q < 1 + (int)(T.hurt * 4); q++) cars.hurt(i, c->at({c->s().half.x, .6f, r.r(-.6f, .6f)}), c->fwd() * -1.f, T.hurt * .5f);
          c->health = std::max(.24f, 1 - T.hurt), c->mode = VM_PARKED;
        }
        c->mission = true, c->locked = true, hp0 = c->health;
        const vec3 rt{-call.dir.z, 0, call.dir.x};
        a.put(C_FARE, onLand(call.at + rt * 2.6f + call.dir * 2.f + vec3{0, .5f, 0}), 0, call.seed);
      }
    }
    if (c && !st) c->lights |= VL_LEFT | VL_RIGHT;
    if (c && c->wrecked) return failed("CAR LOST", "There is nothing left to tow", 0);
    if (hero.veh != (truck ? truck->id : -2) && !(stage >= BED_DOWN && stage <= BED_BACK)) {
      if (!truckLost(wrecker(), dt, [](const Vehicle &q) { return tows(q.kind, q.col); })) return;
    } else
      away = 0;
    if (a.on && len(flat(a.p - hero.p)) < 20) a.face = atan2f(hero.p.z - a.p.z, hero.p.x - a.p.x);
    if (a.on && !told_ && len(flat(a.p - hero.p)) < 16 && c) told_ = true, gDash.talk("DRIVER", troubles()[call.what].says);
    if (c && called.i == cargo.i && called.gen == cargo.gen && stage >= BED_WINCH) {
      if (hp0 - c->health > .01f) shape = std::max(0.f, shape - (hp0 - c->health) * 2);
      hp0 = c->health;
    }
    if (!st) {
      gDash.timer = std::max(0.f, clock);
      gDash.thenOn = true, gDash.then = drop_;
      missions.goal(c ? c->p : call.at, stage == BED_HOOK ? "Hook the cable to the car" : stage > BED_UP && stage < BED_FULL ? "Wait for the winch" : std::string(troubles()[call.what].what) + ": " + call.street, 2.2f, stage == BED_UP);
      if (stage == BED_FULL && cargo.i == called.i && cargo.gen == called.gen) {
        st = 1, late_ = std::max(0.f, -clock);
        if (a.on) a.walk(a.p + call.dir * 40.f, 1.5f, true);
        gigs.feelStart();
      }
      return;
    }
    const bool has = stage >= BED_BACK && stage <= BED_OFF && cargo.i == called.i && cargo.gen == called.gen;
    if (has && truck) {
      float bad;
      const int f = gigs.feel(dt, bad, 5.5f);
      if (f & 1 && knockT <= 0) {
        shape = std::max(0.f, shape - .08f - bad * .5f), knockT = 1;
        if (sayT <= 0) gDash.hint("It jumped in its straps", 2.5f), sayT = 6;
      } else if (f & 2 && knockT <= 0) {
        shape = std::max(0.f, shape - .03f);
        if (sayT <= 0) gDash.hint("Easy: there is a car on your back", 2.5f), sayT = 8;
      }
      gDash.meter = shape, gDash.meterName = "THE CAR";
      return missions.goal(drop_, (call.shop < 0 ? "Past mending: take it to " : "Take it to ") + whither(), 4);
    }
    if (len(flat(c->p - drop_)) > 26) return missions.goal(c->p, "The car has to go to " + whither(), 2.2f);
    const int n = rank(TOW);
    const bool quick = late_ <= 0;
    c->mission = false, called = Missions::Slot();
    const long sum = std::max(20L, lroundf(call.pay * (.35f + .65f * shape) * (quick ? 1.1f : clampf(1 - late_ / 500, .6f, 1)) / 5) * 5);
    finish(TOW, sum, std::string(quick ? "quick" : "they had to wait") + (shape > .92f ? ", not a new scratch" : ", with a few new marks"));
    gDash.talk("TOW DESK", std::string(shape > .92f ? call.shop >= 0 && (gEnv.hour < 8 || gEnv.hour >= 18) ? "They open at eight. Its key went through the slot in the door." : "Signed for, and nobody shouted. Rare." : "The owner says it was longer before.") + promoted(TOW, n));
  }
  bool told_ = false;
  float late_ = 0;
