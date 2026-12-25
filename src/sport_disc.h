// ============================================================================
//  DISC GOLF, a part of 11i. SPORTS
//     The course in Rivers Edge, summer half of the year. The place is the real
//     one, where its holes run is not known, so these are laid by eye through
//     the trees that stand there. A disc is a wing that spins: it lifts, holds
//     its tilt, turns over when it is fast and falls off to the left at the end.
// ============================================================================

struct DiscGolf : Sport {
  struct Make {
    const char *name;
    float v, cl, cd, turn, fade;  // fastest throw, how it lifts and drags, how it rolls fast and slow
    unsigned col;
  };
  static const Make &make(int i) {
    static const Make M[] = {{"DRIVER", 25.5f, .15f, .058f, .42f, .50f, 0xe0483c}, {"MIDRANGE", 20.0f, .19f, .075f, .22f, .26f, 0x3a86c8}, {"PUTTER", 14.5f, .24f, .095f, .08f, .13f, 0xe8d23c}};
    return M[i];
  }
  struct Flight {
    vec3 p, v, n{0, 1, 0};  // n: the way its top looks
    float spin = 0, t = 0;
    int kind = 0;
    bool down = false, in = false, hitTree = false, lost = false;
  };
  int sort() const override { return DISC; }
  const std::vector<Rival> *rivals() const override { return &ladder(); }
  const char *where() const override { return "First tee in Rivers Edge."; }
  bool season() const override { return gEnv.season != Env::WINTER; }
  static const std::vector<Rival> &ladder() {
    static const std::vector<Rival> all = {
        {"KAREEM", "Found this one in a tree. That's the whole reason I started.", "I'll go climb a tree and think about it.", "Trees love me. Always have.", .15f, 411, false},
        {"ANNE", "The trees are ninety percent air, they say. They lie.", "All right, you listen to the wind. I saw that.", "It's all in the wrist. And in the not looking up.", .5f, 422, true},
        {"PETE", "I mow half of this grass. For free. Guess why.", "Nobody beats me here. Say that to nobody.", "Home course, my friend.", .9f, 433, false}};
    return all;
  }
  const std::vector<Grounds::Hole> &holes() const { return Grounds::holes(); }
  static bool open() { return gEnv.season != Env::WINTER && gEnv.snow < .2f && gEnv.hour >= 7 && gEnv.hour < 21; }
  // ---- how it flies ----
  static vec3 wind() {
    const float a = gEnv.day * 2.4f, w = 1.2f + 1.6f * (.5f + .5f * sinf(gEnv.day * 1.7f + gEnv.hour * .3f));
    return vec3{cosf(a), 0, sinf(a)} * w;
  }
  static void air(Flight &f, float dt) {
    const Make &m = make(f.kind);
    const vec3 u = f.v - wind(), d = norm(u);
    const float s = len(u), up = -dot(d, f.n), q = .195f * s * s;  // up: sine of the angle at which the air meets it from below
    const vec3 lift = norm(f.n - d * dot(f.n, d));
    f.v += (lift * (q * clampf(m.cl + 1.9f * up, -.6f, .9f)) - d * (q * (m.cd + 1.6f * up * up)) - vec3{0, 9.8f, 0}) * dt;
    // the air pushes on its front when it is fast, on its back when it is slow; spinning, it answers by rolling
    const float k = s / m.v, roll = (m.turn * smooth(.72f, 1.05f, k) - m.fade * smooth(.72f, .30f, k)) * f.spin;
    const quat r = qaxis(d, -roll * dt);
    f.n = norm(qrot(r, f.n));
    f.p += f.v * dt, f.t += dt;
  }
  static Flight thrown(vec3 from, float yaw, float power, float tilt, float nose, int kind) {
    Flight f;
    const float v = make(kind).v * power;
    const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
    const float up = nose;
    f.v = (F * cosf(up) + U * sinf(up)) * v;
    f.p = from, f.kind = kind, f.spin = 1;
    const vec3 flat_ = norm(U * cosf(up + .02f) - F * sinf(up + .02f));
    f.n = norm(flat_ * cosf(tilt) + R_ * sinf(tilt));
    return f;
  }
  static constexpr float POLE = 1.42f, TRAY = .78f, CHAIN = .28f;
  vec3 basket(int h) const { return holes()[(size_t)h].basket(); }
  // One tick through the world. Returns false once it lies.
  bool move(Flight &f, float dt, int h, bool sounds) const {
    if (f.down) return false;
    const vec3 was = f.p;
    air(f, dt);
    const vec3 b = basket(h), d = f.p - b;
    const float rd = len(flat(d)), sp = len(f.v);
    if (rd < CHAIN + .10f && d.y > TRAY && d.y < POLE) {  // the chains take what is not too fast and not too far off the middle
      const vec2 u = norm(vec2{f.v.x, f.v.z}), e{-d.x, -d.z};
      const float off = fabsf(u.x * e.y - u.y * e.x);
      if (sounds) snd.at(SX_CLANK, f.p, .7f, 2.2f);
      if (sp < 17 - off * 28) {
        f.down = f.in = true, f.p = b + vec3{.06f, TRAY - .06f, .04f}, f.n = {0, 1, 0};
        return false;
      }
      f.v = f.v * .25f + vec3{0, -1, 0};
    } else if (rd < .33f && d.y > TRAY - .22f && d.y <= TRAY) {
      if (sounds) snd.at(SX_CLANK, f.p, .4f, 1.6f);
      const vec3 k = norm(flat(d));
      f.v = f.v * .3f + k * 2.f, f.p = b + k * .36f + vec3{0, d.y, 0};
    }
    const vec3 go = f.p - was;
    const float L = len(go);
    if (L > 1e-4f) {  // a trunk
      const float hit = W.ray(was, go / L, L + .10f);
      if (hit < L + .10f && f.p.y > gTown.lift(f.p.x, f.p.z) + .25f) {
        if (sounds) snd.at(SX_THUD, was, sat(sp / 16), 1.5f);
        f.hitTree = true;
        f.p = was, f.v = vec3{-f.v.x, 0, -f.v.z} * .16f + vec3{gust(f.t * 31) * 1.4f, f.v.y * .2f, gust(f.t * 47) * 1.4f}, f.spin *= .3f;
      }
    }
    const float y = W.ground(f.p.x, f.p.z, std::max(f.p.y, was.y) + .5f).y;
    if (gTown.wet(f.p.x, f.p.z) && f.p.y < waterY(f.p.x, f.p.z)) {
      f.lost = f.down = true;
      if (sounds) snd.at(SX_SPLASH, f.p, .4f, 1.6f), fx.splash({f.p.x, waterY(f.p.x, f.p.z), f.p.z}, .3f);
      return false;
    }
    if (f.p.y <= y + .015f) {
      f.p.y = y + .015f;
      const float in = -f.v.y;
      if (sounds && in > .8f) snd.at(SX_STEP_SOFT, f.p, sat(in / 5) * .8f, 1.3f);
      f.v.y = in > 2.2f ? in * .22f : 0;
      f.v.x *= in > .5f ? .55f : 1 - 3.4f * dt, f.v.z *= in > .5f ? .55f : 1 - 3.4f * dt;
      f.n = norm(lerp(f.n, vec3{0, 1, 0}, .25f));
      if (len(flat(f.v)) < .35f && f.v.y < .1f) f.down = true, f.n = W.ground(f.p.x, f.p.z, f.p.y + .3f).n;
    }
    if (f.t > 14) f.down = true;
    return !f.down;
  }
  static float gust(float a) { return sinf(a * 12.9898f) * cosf(a * 4.1f); }

  enum { STANDS, DRAWS, THROWS, FLIES, WALKS } st = STANDS;
  bool match = false, here = false;
  int foe = 0, hole = 0, turn = 0, look = -1;  // turn: 0 his, 1 the other one's
  int strokes[2] = {0, 0}, here_[2] = {0, 0};  // the round, this hole
  bool done[2] = {false, false};
  vec3 lie[2];
  float yaw[2] = {0, 0}, t = 0, power = 0, tilt = 0, nose = .06f, over_ = -1, release = 0;
  int kind = 0, kindOf = 0;
  Flight fly;
  Rng r{(uint32_t)time(nullptr) * 15u + 4};
  // the other one tries a few throws in his head
  int tries = 0;
  float bestD = 0;
  float bestP[4] = {};
  int bestK = 0;

  static vec3 hand(vec3 at, float yaw) {  // where a disc leaves it
    const vec3 F = yawDir(yaw);
    return at + F * .62f + vec3{0, 1.18f, 0};
  }
  float toPin(int i) const { return len(flat(basket(hole) - lie[i])); }
  void face(int i) {
    const vec3 d = basket(hole) - lie[i];
    yaw[i] = atan2f(d.z, d.x);
  }
  void tee() {
    const auto &h = holes()[(size_t)hole];
    for (int i = 0; i < 2; i++) {
      const vec3 q = h.tee(), F = norm(flat(basket(hole) - q)), R_{-F.z, 0, F.x};
      lie[i] = i ? q - F * 2.6f + R_ * 2.4f : q;
      lie[i].y = gTown.lift(lie[i].x, lie[i].z) + CURB + (i ? 0 : .05f);
      face(i), done[i] = false, here_[i] = 0;
    }
    turn = 0, next();
  }
  void next() {  // who is further away throws, a hole in is out of it
    if (done[0] && done[1]) {
      if (++hole >= (int)holes().size()) {
        over_ = 0, hole = (int)holes().size() - 1, st = WALKS, t = -9;
        return;
      }
      return tee();  // it is dark already: a dip in a dip is not taken
    }
    turn = done[0] ? 1 : done[1] ? 0 : here_[0] + here_[1] == 0 ? 0 : here_[1] == 0 ? 1 : toPin(1) > toPin(0) ? 1 : 0;
    st = STANDS, t = 0, tries = 0, bestD = 1e9f, tilt = 0, power = 0, nose = .06f;
    face(turn);
    if (turn == 0) {
      const float d = toPin(0);
      kind = d > 62 ? 0 : d > 24 ? 1 : 2;
      mcam.yaw = yaw[0];
      if (here_[0] == 0) gDash.hint(fmt("Hole %d, %.0f m. ", hole + 1, d) + (hole ? "" : "Aim with [A] [D], tilt with [Q] [E], hold [SPACE] and let go near the top"), hole ? 3 : 8);
    }
  }
  static float par(float d) { return d > 95 ? 4 : 3; }
  void idle(float) override {
    here = false;
    if (holes().empty()) return;
    const vec3 q = holes()[0].tee();
    const float d = len(flat(hero.p - q));
    foe = sports.facing(DISC, ladder());
    if (d > 90 || !open()) {
      if (d < 8 && Sports::free() && gEnv.season == Env::WINTER) gDash.hint("The baskets stand in the snow. From spring on somebody plays here every day", .2f);
      look = -1;
      return;
    }
    if (look < 0) {
      Look l = Sports::person(ladder()[(size_t)foe].seed, ladder()[(size_t)foe].fem, true);
      if (l.topT > 2) l.topT = 0;
      l.part = PART_RUNS;
      look = sports.cast(outside(l));
      hole = 0;
      const vec3 F = norm(flat(basket(0) - q)), R_{-F.z, 0, F.x};
      lie[1] = q - F * 2.6f + R_ * 2.4f, lie[1].y = gTown.lift(lie[1].x, lie[1].z) + CURB, st = STANDS, turn = 0;
      face(1);
    }
    here = true, sports.busy = this;
    if (!Sports::free() || d > 6) return;
    if (!Sports::alone() || !sports.ask(std::string("play ") + ladder()[(size_t)foe].who + fmt(", %d holes", (int)holes().size()))) return;
    places.dip([this] {
      if (hero.mode != PM_FOOT || look < 0) return sports.settleBack();
      match = true, over_ = -1, hole = 0, strokes[0] = strokes[1] = 0;
      sports.begin(this);
      tee(), put();
      gDash.talk(ladder()[(size_t)foe].who, ladder()[(size_t)foe].hello);
    });
  }
  void put() { hero.p = lie[0], hero.v = {0, 0, 0}, hero.yaw = yaw[0]; }
  void let(int i, float p, float tl, float ns, int k, float swerve) {
    fly = thrown(hand(lie[i], yaw[i]), yaw[i] + swerve, p, tl, ns, k);
    here_[i]++, strokes[i]++;
    st = FLIES, t = 0, tt = 0;
    snd.at(SX_WHOOSH, lie[i], .3f, 1.3f);
  }
  float tt = 0;
  void lands() {
    const int i = turn;
    const float was = toPin(i);
    if (fly.lost) {
      strokes[i]++, here_[i]++;
      gDash.hint(i ? "In the river. One more on their card" : "In the river. That costs you one, and you throw again from here", 3);
    } else {
      vec3 p = fly.in ? basket(hole) + norm(flat(lie[i] - basket(hole))) * 1.1f : fly.p;
      const vec3 q = Player::freeNear({p.x, gTown.lift(p.x, p.z) + CURB + .1f, p.z}, 1e4f);
      if (len(flat(q - p)) < 6) p = q;
      p.y = W.ground(p.x, p.z, gTown.lift(p.x, p.z) + 1.5f).y;
      next_ = p;
    }
    if (fly.in) {
      done[i] = true;
      const int d = here_[i] - (int)par(len(flat(basket(hole) - holes()[(size_t)hole].tee())));
      const char *what = here_[i] == 1 ? "HOLE IN ONE" : d <= -2 ? "EAGLE" : d == -1 ? "BIRDIE" : d == 0 ? "PAR" : d == 1 ? "BOGEY" : "IN AT LAST";
      if (i == 0) {
        gDash.say(what, fmt("%d on this one, %d in all", here_[0], strokes[0]), d <= 0 ? 0x7af08a : 0xf5c22a, 2.4f);
        if (d < 0) snd.play(SX_CHEER, .4f);
        if (here_[0] == 1) places.pay(100, "Nobody there will believe it");
      } else
        gDash.hint(std::string(ladder()[(size_t)foe].who) + fmt(" is in with %d", here_[1]), 2.4f);
    } else if (here_[i] > 7) {
      done[i] = true;
      if (i == 0) gDash.hint("Eight is enough for one hole. On to the next", 3);
    } else if (!fly.lost && i == 0)
      gDash.hint(fly.hitTree ? fmt("Ninety percent air. %.0f m to go", len(flat(basket(hole) - next_))) : fmt("%.0f m thrown, %.0f to go", len(flat(next_ - lie[0])), len(flat(basket(hole) - next_))), 2.6f);
    (void)was;
    st = WALKS, t = 0;
  }
  vec3 next_;
  void rival(float dt) {
    const float k = ladder()[(size_t)foe].skill;
    if (st == STANDS) {
      const float d = toPin(1);
      for (int n = 0; n < 2 && tries < 90; n++, tries++) {  // which throw would come down nearest
        const int m = d > 62 ? 0 : d > 24 ? tries & 1 : 2;
        const float need = clampf(d / (m == 0 ? 92.f : m == 1 ? 58.f : 27.f), .30f, 1);
        const float a = r.r(-.28f, .28f) * sat(d / 25), p = clampf(need * r.r(.80f, 1.22f), .28f, 1), tl = r.r(-.40f, .40f) * sat(d / 25), ns = r.r(.02f, d < 24 ? .30f : .16f);
        Flight f = thrown(hand(lie[1], yaw[1]), yaw[1] + a, p, tl, ns, m);
        while (move(f, 1 / 40.f, hole, false)) {}
        const float e = f.in ? 0 : f.lost ? 1e3f : len(flat(f.p - basket(hole))) + (f.hitTree ? 4 : 0);
        if (e < bestD) bestD = e, bestP[0] = a, bestP[1] = p, bestP[2] = tl, bestP[3] = ns, bestK = m;
      }
      if (tries >= 90 && t > 1.4f) st = THROWS, t = 0, kindOf = bestK;
    } else if (st == THROWS && t > PULL) {
      const float d = toPin(1), w = lerp(1.f, .14f, k) * (d < 9 ? .5f : 1), g = (r.f() + r.f() - 1), h = (r.f() + r.f() - 1);
      let(1, clampf(bestP[1] * (1 + .16f * w * h), .2f, 1.03f), bestP[2] + .22f * w * g, bestP[3] + .05f * w * h, bestK, bestP[0] + .10f * w * g);
    }
    (void)dt;
  }
  static constexpr float PULL = .30f;  // from the turn of the shoulders to when it leaves the hand
  void play(const Input &in, float dt) override {
    t += dt;
    const bool a = in.down[K_OLLIE] || in.down[K_FIRE], hit = in.hit[K_OLLIE] || in.hit[K_FIRE];
    if (over_ >= 0) {
      if ((over_ += dt) > 2.2f && over_ < 90) {
        over_ = 99;
        if (strokes[0] == strokes[1]) sports.settleBack(), gDash.say(fmt("%d ALL", strokes[0]), "Nobody wins, the hat goes back", 0xe8e4da, 3);
        else sports.settle(DISC, ladder(), foe, strokes[0] < strokes[1], fmt("%d : %d", strokes[0], strokes[1]), "THE LOST DISC");
        gone();
      }
    } else if (st == WALKS) {
      if (t > 1.7f) {
        const int i = turn;
        t = -99;
        places.dip([this, i] {
          if (!match) return;
          if (!fly.lost && !done[i]) lie[i] = next_;
          else if (fly.in) lie[i] = next_;
          if (!gEnv.live) gEnv.pass(.7f);
          next();
        });
      }
    } else if (st == FLIES) {
      if (!move(fly, dt, hole, true) && (tt += dt) > .5f) lands();
    } else if (turn == 1) {
      rival(dt);
    } else if (st == STANDS) {
      yaw[0] = wrapPi(yaw[0] + in.across() * dt * (in.down[K_MANUAL] ? .9f : .35f) + in.mx * .0016f);
      if (in.hit[K_Q] || in.hit[K_AIM]) tilt = std::max(-.42f, tilt - .14f), snd.play(SX_CLICK, .3f, 0, 1.2f);
      if (in.hit[K_ACT]) tilt = std::min(.42f, tilt + .14f), snd.play(SX_CLICK, .3f, 0, 1.4f);
      if (in.hit[K_UP]) kind = (kind + 1) % 3, snd.play(SX_CLICK, .4f, 0, 1.1f);
      if (in.hit[K_DOWN]) kind = (kind + 2) % 3, snd.play(SX_CLICK, .4f, 0, 1.1f);
      if (hit && t > .25f) st = DRAWS, t = 0;
    } else if (st == DRAWS) {
      yaw[0] = wrapPi(yaw[0] + in.across() * dt * .35f + in.mx * .0016f);
      const float u = fmodf(t / 1.5f, 2);
      power = smooth(0, 1, u < 1 ? u : 2 - u) * 1.06f;
      if (!a) {
        if (t < .12f) st = STANDS;
        else st = THROWS, t = 0, release = power, kindOf = kind;
      }
    } else if (st == THROWS && t > PULL) {
      const float late = std::max(0.f, release - 1);  // held on too long: it goes off to the right
      const float d = toPin(0);
      let(0, clampf(.22f + .78f * std::min(release, 1.f), .22f, 1), tilt + late * 4 + r.r(-.015f, .015f), d < 16 ? .16f : .07f, kindOf, late * 3.2f + r.r(-.006f, .006f));
    }
    put();
    if (over_ < 0) beacons.add(basket(hole), .45f, 0xf0c020, false), gDash.blip(basket(hole), 0xf0c020, BI_GOAL, true);
    if (in.hit[K_ENTER] && over_ < 0) {
      if (sports.pot) gDash.talk(ladder()[(size_t)foe].who, "Giving me the round? I'll take it.");
      sports.pot = 0, over_ = 99;
      gone();
    }
  }
  void gone() {
    sports.away([this] { if (match) leave(), sports.end(hero.p, hero.yaw); });
  }
  void leave() override { match = false, look = -1, st = STANDS; }

  // ---- how it looks: side on, the disc drawn back across the chest, then pulled through on a level line ----
  Skel thrower(int i, const Look &l, vec3 *disc, vec3 *n) const {
    const bool on = turn == i && (match || i);
    const float u = !on ? 0 : st == DRAWS ? smooth(0, .45f, t) : st == THROWS ? 1 : 0, go = !on ? 0 : st == THROWS ? smooth(0, PULL, t) : st == FLIES ? 1 : 0;
    const float rest = on && st == FLIES ? smooth(1.0f, 1.7f, t) : 0;
    const float aim = yaw[i], turnB = lerp(0.f, -1.45f, std::max(u, on && (st == STANDS) ? .75f : u)) * (1 - rest);
    const float y = aim + lerp(turnB, -.35f, go * (1 - rest));
    const vec3 F = yawDir(y), U{0, 1, 0}, R_ = cross(F, U), T = yawDir(aim), S_ = cross(T, U);
    Move m;
    m.crouch = .12f + .14f * std::max(u, go) * (1 - rest);
    BodyIn b = moveBody({0, 0, 0}, y, m, l, gTime);
    // weight goes from the back foot to the front one
    const float shift = (lerp(-.07f, .12f, go) * std::max(u, go)) * (1 - rest);
    b.pelvis += T * shift;
    const float tw = (-.75f * u * (1 - go) + .55f * go) * (1 - rest);  // shoulders further than hips
    b.shR = norm(projPlane(R_ * cosf(tw) + F * sinf(tw), b.spine));
    b.spine = norm(b.spine + F * (.10f * u));
    const vec3 ch = b.pelvis + b.spine * .30f;
    const vec3 back = ch - T * .46f + F * .26f + U * .02f, mid = ch + F * .32f + T * .06f, front = ch + T * .66f + U * .06f, after = ch + T * .30f + S_ * .52f + U * .20f, low = b.pelvis + R_ * .30f + F * .12f - U * .02f;
    vec3 h = go <= 0 ? lerp(low, back, u) : go < .55f ? lerp(back, mid, smooth(0, .55f, go)) : lerp(mid, front, smooth(.55f, 1, go));
    if (on && st == FLIES) h = lerp(lerp(front, after, smooth(0, .35f, t)), low, rest);
    const vec3 along = go > 0 && !(on && st == FLIES) ? T : norm(F + T * .2f);
    reachTo(b, 1, h, -U * .5f - F * .4f + R_ * .5f, 1, -U * .08f);
    reachTo(b, 0, lerp(b.pelvis - R_ * .30f + F * .05f - U * .02f, b.pelvis - T * .28f + F * .20f + U * .10f, std::max(u, go) * (1 - rest)), -U * .6f - R_ * .6f - F * .3f, 1);
    b.look = norm(lerp(F, T, .8f) - U * .04f);
    Skel s = sized(solveBody(b), {0, 0, 0}, l.scale);
    clearArms(s, l);
    for (vec3 &j : s.j) j += lie[i];
    if (disc) {
      const vec3 g = Sports::grip(s, 1);
      const float tl = i ? 0 : tilt * std::max(u, .4f);
      *n = norm(U * cosf(tl) + S_ * sinf(tl));
      *disc = g + norm(projPlane(along, *n)) * .10f;
    }
    return s;
  }
  Skel body() const override { return thrower(0, player.look, nullptr, nullptr); }
  void frame(SportFrame &f) override {
    if (look < 0) return;
    vec3 d[2], n[2];
    for (int i = match ? 0 : 1; i < 2; i++) {
      SportMan &m = f.man[f.n++];
      m.look = i ? look : -1, m.kit = 0;
      m.sk = thrower(i, i ? sports.looks[look] : player.look, &d[i], &n[i]);
    }
    if (!match) {
      f.ball = 6, f.p = d[1], f.up = n[1], f.turn = 1;
      return;
    }
    if (st == FLIES || st == WALKS) f.ball = 6, f.p = fly.p, f.up = fly.n, f.turn = (float)fly.kind;
    else f.ball = 6, f.p = d[turn], f.up = n[turn], f.turn = (float)(turn ? kindOf : kind);
  }
  static void disc(MB &m, vec3 p, vec3 up, int k) {
    const vec3 x = norm(cross(up, vec3{.3f, .1f, 1})), z = cross(x, up);
    m.X = ::frame(x, up, z, p);
    m.st = S(make(std::max(0, std::min(2, k))).col, M_PLAIN, .3f);
    m.cyl({0, -.008f, 0}, {0, .006f, 0}, .106f, .100f, 22);
    m.cyl({0, .006f, 0}, {0, .010f, 0}, .100f, .070f, 22);
    m.X = mat4();
  }
  vec3 eye, at;
  bool view(View &v, float, float, int mode, const Snap &s) override {
    const float dt = sports.since(s), D = mode == 1 ? 6.2f : mode == 2 ? 2.8f : 4.0f;
    vec3 e, a;
    if ((st == FLIES && t > .35f) || (st == WALKS && t > -50)) {
      const vec3 from = lie[turn], d = norm(flat(fly.p - from) + vec3{1e-4f, 0, 0});
      e = fly.p - d * std::min(6.5f, len(flat(fly.p - from)) + 2) + vec3{0, 1.7f, 0}, a = fly.p + d * 2.f;
    } else {
      const int i = turn;
      const vec3 F = yawDir(yaw[i]), R_{-F.z, 0, F.x};
      e = lie[i] - F * D + R_ * 1.0f + vec3{0, 1.5f + D * .13f, 0};
      a = lie[i] + F * 12.f + vec3{0, .9f, 0};
      a.y = lerp(a.y, basket(hole).y + 1, .3f);
    }
    e.y = std::max(e.y, gTown.lift(e.x, e.z) + 1.2f);
    if (sports.viewT < .1f || len(e - eye) > 45) eye = e, at = a;
    eye = damp(eye, e, st == FLIES ? 5.5f : 3.4f, dt), at = damp(at, a, 7, dt);
    v = View();
    v.eye = eye, v.at = at, v.fov = .95f, v.keep = hero.p;
    return true;
  }
  void show() override {
    const float d = toPin(turn);
    Sports::board("YOU", fmt("%d", strokes[0]), fmt("%d", strokes[1]), ladder()[(size_t)foe].who, fmt("Hole %d of %d, %.0f m to the basket", hole + 1, (int)holes().size(), d));
    if (turn == 0 && (st == STANDS || st == DRAWS)) {
      static const char *T[] = {"HARD LEFT", "LEFT", "A LITTLE LEFT", "LEVEL", "A LITTLE RIGHT", "RIGHT", "HARD RIGHT"};
      const float x = ink.W * .5f, y = ink.H - 176;
      const std::string s = std::string(make(kind).name) + ", TILT " + T[std::max(0, std::min(6, (int)lroundf(tilt / .14f) + 3))];
      const float w = ink.width(FN_CAPS, 14, s) + 28;
      ink.plate(x - w * .5f, y, w, 28, .8f, 7);
      ink.text(FN_CAPS, 14, x, y + 14.5f, Ink::C(Ink::PAPER), s, 0);
      if (st == DRAWS) Sports::power(power / 1.06f, .84f, 1 / 1.06f, "POWER");
    }
  }
  std::vector<KeyRow> keys() const override {
    if (turn || st >= THROWS) return {{"F", "Go home"}};
    return {{"A D", "Aim"}, {"Q E", "Tilt"}, {"W S", "Other disc"}, {"SPACE", "Hold, let go: throw"}, {"F", "Go home"}};
  }
};
static DiscGolf discGolf;
