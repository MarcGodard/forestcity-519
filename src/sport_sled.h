// ============================================================================
//  TOBOGGANING, a part of 11i. SPORTS
//     Down the hill of Grounds::hill() against somebody on the track beside
//     his, best of three. Lying back is fast and steers badly, a sled that
//     does not point where it goes is slow, and in the middle stands a jump.
// ============================================================================

struct Sled : Sport {
  struct Man {
    vec3 p, v;
    float yaw = 0, steer = 0, tuck = 0, drag = 0, roll = 0, air = 0, done = -1, spin = 0, bob = 0, pushT = 0;
    vec3 up{0, 1, 0}, mark;  // mark: up to where his track is drawn
    float markYaw = 0;
    bool marks = false, fresh = false, fly = false;
    int look = -1;
  };
  Man man[2];
  Rng r{(uint32_t)time(nullptr) * 11u + 3};
  enum { WAITS, COUNT, RUNS, ENDS } st = WAITS;
  bool on = false, there = false;
  float t = 0, lane = 0, bump = 0;
  int foe = 0, wins[2] = {0, 0}, day = -1;
  int sort() const override { return SLED; }
  const std::vector<Rival> *rivals() const override { return &ladder(); }
  const char *where() const override { return "Top of the hill, bring gloves."; }
  bool season() const override { return snowy(); }
  static const std::vector<Rival> &ladder() {
    static const std::vector<Rival> L = {
        {"PRIYA", "First winter here. Somebody told me you just sit on it.", "I want one with brakes.", "I just sat on it!", .15f, 81, true},
        {"MARV", "This sled is older than you. My dad waxed it with a candle.", "The candle. I forgot the candle.", "Wax, bud. It's all in the wax.", .5f, 92, false},
        {"JO", "I work the lifts all week. This is my day off.", "Okay. Okay! Who are you?", "Lie back. Look at the sky a bit. You'll get it.", .9f, 103, true}};
    return L;
  }
  static const Grounds::Hill &hill() { return Grounds::hill(); }
  static float land(vec3 p, vec3 *n = nullptr) {
    const vec2 q = hill().of(p);
    const auto y = [](float x, float z) {
      const vec2 h = hill().of({x, 0, z});
      return W.ground(x, z, 1e4f).y + hill().heap(h.x, h.y);
    };
    if (n) {
      const float e = .35f;
      *n = norm(vec3{y(p.x - e, p.z) - y(p.x + e, p.z), 2 * e, y(p.x, p.z - e) - y(p.x, p.z + e)});
      if (fabsf(q.x - Grounds::Hill::J1) < .5f) *n = norm(vec3{-cosf(hill().yaw) * .1f, 1, -sinf(hill().yaw) * .1f});  // its edge is not a wall to who comes off it
    }
    return y(p.x, p.z);
  }
  void set(int i, float s, float w) {
    Man &m = man[i];
    const int look = m.look;
    m = Man();
    m.look = look;
    const vec2 q = hill().at(s, w);
    m.p = {q.x, 0, q.y}, m.p.y = land(m.p, &m.up);
    m.yaw = hill().yaw;
  }
  static bool snowy() { return Grounds::ice() && gEnv.snow > .4f; }
  void gather() {
    Look l = Sports::person(ladder()[(size_t)foe].seed, ladder()[(size_t)foe].fem);
    if (l.topT == 3 || l.topT == 4) l.topT = 5;
    if (!l.hatT) l.hatT = 1, l.hat = rgb(0xb02a1c);
    l.wear |= WR_GLOVES, l.glove = rgb(0x1c1d21), l.part = PART_DRESSED;
    man[1].look = sports.cast(l);
    day = gEnv.day * 8 + foe;
    set(1, 0, 3.f);
  }
  void idle(float dt) override {
    foe = sports.facing(SLED, ladder());
    there = false;
    if (!snowy() || len(vec2{hero.p.x - hill().x, hero.p.z - hill().z}) > 130 || gEnv.hour < 7 || gEnv.hour > 22) return;
    if (day != gEnv.day * 8 + foe) gather();
    there = true, sports.busy = this;
    const vec2 q = hill().of(hero.p);
    if (!Sports::free() || q.x < -7 || q.x > 6 || fabsf(q.y) > 8 || fabsf(hero.p.y - man[1].p.y) > 3) return;
    if (!Sports::alone() || !sports.ask(std::string("race ") + ladder()[(size_t)foe].who + " down the hill, best of three")) return;
    places.dip([this] {
      if (hero.mode != PM_FOOT) return sports.settleBack();
      on = true, wins[0] = wins[1] = 0;
      gather();
      sports.begin(this);
      line();
      gDash.talk(ladder()[(size_t)foe].who, ladder()[(size_t)foe].hello);
      gDash.hint("Push off with [W], then hold it to lie back: fast, but it hardly steers. [A] [D] lean, [S] drags your heels", 8);
    });
  }
  void line() {  // both at the top
    set(0, 0, -3), set(1, 0, 3);
    st = COUNT, t = 0;
    lane = r.r(-1.2f, 1.2f);
    mcam.yaw = hill().yaw;
    put();
  }
  void put() { hero.p = man[0].p, hero.v = man[0].v, hero.yaw = man[0].yaw; }

  // ---- what is left in the snow ----
  // How often a sled has pressed the snow here, 0..1: a used track is quicker. It goes with the marks, by the same clock.
  static constexpr int PS = 50, PW = 40;  // cells of 2 m down the hill, half a metre across
  struct Press {
    float k = 0, at = 0;
    float now() const { return k * smooth(0, .9f, 1 - (fx.filling - at) / Fx::FILLED); }
    void add(float d) { k = std::min(1.f, now() + d), at = fx.filling; }
  } press[PS][PW];
  static vec2 cell(vec3 p) {
    const vec2 q = hill().of(p);
    return {q.x * .5f, q.y * 2 + PW / 2};
  }
  float pressed(vec3 p) const {
    const vec2 c = cell(p);
    return c.x >= 0 && c.x < PS && c.y >= 0 && c.y < PW ? press[(int)c.x][(int)c.y].now() : 0;
  }
  static vec3 lies(vec3 p) { return {p.x, land(p) + .012f, p.z}; }
  static void lay(vec3 a, vec3 b, float w, float k, int surf, int form, int cap) {  // in two where the hill would stand through it
    const float L = len(b - a);
    const vec3 m = lies((a + b) * .5f);
    if (L > .5f && m.y - (a.y + b.y) * .5f > .006f) return lay(a, m, w, k, surf, form, cap & 1), lay(m, b, w, k, surf, form, cap & 2);
    if (const float r = w * .8f; cap && L > r * 2) {  // only the end itself is round
      const vec3 p = cap & 1 ? lies(a + (b - a) * (r / L)) : a, q = cap & 2 ? lies(b + (a - b) * (r / L)) : b;
      if (cap & 1) fx.skid(a, p, w, k, surf, form, 1);
      fx.skid(p, q, w, k, surf, form);
      if (cap & 2) fx.skid(q, b, w, k, surf, form, 2);
      return;
    }
    fx.skid(a, b, w, k, surf, form, cap);
  }
  static void groove(vec3 a, vec3 b, float side, float w, float k, int surf, int form = 0, int cap = 0) {  // beside the line from a to b
    const vec3 d = norm(flat(b - a)), s = vec3{-d.z, 0, d.x} * side;
    lay(lies(a + s), lies(b + s), w, k, surf, form, cap);
  }
  void track(Man &m, bool end = false) {
    const float L = len(flat(m.p - m.mark)), turn = fabsf(wrapPi(m.yaw - m.markYaw));
    if (m.fly || m.roll > 0 || !m.marks || L > 8) {
      if (m.marks && m.fly && L > .3f && L < 8) m.fly = false, track(m, true), m.fly = true;  // up to where he took off
      m.marks = m.fresh = !m.fly && m.roll <= 0, m.mark = m.p, m.markYaw = m.yaw;
      return;
    }
    if (L < .25f || (!end && !m.fresh && L < 3.2f && turn * L < .10f && !(m.drag > .3f && L > 1.2f))) return;  // long pieces on a straight run
    const float before = pressed((m.p + m.mark) * .5f), slip = sat(fabsf(dot(m.v, vec3{-sinf(m.yaw), 0, cosf(m.yaw)})) / 2.5f);
    const float half = .235f + .16f * slip;
    const int cap = (m.fresh ? 1 : 0) | (end ? 2 : 0);
    m.fresh = false;
    groove(m.mark, m.p, 0, half * 2 + .03f, .62f + .2f * before, SF_SNOW, 1, cap);  // as wide as the sled, smooth
    for (float s : {-1.f, 1.f}) {
      groove(m.mark, m.p, s * (half + .012f), .045f, .40f, SF_SNOW, 0, cap);  // the wall of it, also on a grey day
      groove(m.mark, m.p, s * (half + .070f), .070f, .75f, SF_ICE, 0, cap);   // and what was pushed aside
    }
    if (m.drag > .3f)
      for (float s : {-.33f, .33f}) groove(m.mark, m.p, s, .11f, sat(.5f + m.drag * .5f), SF_SNOW, 2, cap), groove(m.mark, m.p, s * 1.28f, .06f, .7f, SF_ICE);
    const vec2 a = cell(m.mark), b = cell(m.p);
    for (int k = 0; k <= 4; k++) {
      const vec2 c = a + (b - a) * (k / 4.f);
      for (int e = -1; e <= 1; e++)
        if (const int x = (int)c.x, y = (int)c.y + e; k * 2 % 4 == 0 && x >= 0 && x < PS && y >= 0 && y < PW) press[x][y].add(e ? .10f : .22f);
    }
    m.mark = m.p, m.markYaw = m.yaw;
  }
  void mess(vec3 p, float size) {  // where somebody landed in it: hollows and lumps, every way
    const float a = r.r(0, TAU), L = size * r.r(.5f, 1.1f);
    const vec3 q = p + vec3{r.r(-.5f, .5f), 0, r.r(-.5f, .5f)} * size, d = yawDir(a) * (L * .5f);
    fx.skid(lies(q - d), lies(q + d), size * r.r(.35f, .7f), r.r(.6f, 1.f), SF_SNOW, 2, 3);
    const vec3 e = q + yawDir(a + 1.4f) * (size * .5f);
    fx.skid(lies(e - d * .6f), lies(e + d * .6f), size * .22f, .8f, SF_ICE, 0, 3);
  }
  // On foot back to the top, the sled on its rope behind: a line of steps beside the runs.
  void climb(int i) {
    const vec2 q = hill().of(man[i].p);
    const float side = i ? 6.6f : -6.6f, out = side + r.r(-.5f, .5f);
    const float from = clampf(q.x, 10, 96), L = from + fabsf(out - q.y) * .4f, scale = i ? sports.looks[std::max(0, man[i].look)].scale : player.look.scale;
    const auto at = [&](float s) {  // s metres on the way
      const float k = sat(s / L), x = lerp(from, 1.f, k), w = lerp(q.y, out, smooth(0, .3f, k)) + .22f * sinf(x * .23f + i * 2 + out * 9);
      const vec2 h = hill().at(x, w);
      return vec3{h.x, W.ground(h.x, h.y, 1e4f).y, h.y};
    };
    int n = 0;
    for (float s = .5f; s < L; s += .62f, n++) {
      const vec3 a = at(s), b = at(s + .4f);
      Snow::foot(a, atan2f(b.z - a.z, b.x - a.x), n & 1, scale);
    }
    for (float s = 2; s + 3 < L; s += 3) groove(at(s), at(s + 3), .42f, .40f, .35f, SF_SNOW, 1);
  }

  void slide(Man &m, float dt, bool him, float wax) {
    move(m, dt, him, wax);
    track(m);
  }
  void move(Man &m, float dt, bool him, float wax) {
    if (m.roll > 0) {  // off, over and over
      m.roll -= dt, m.spin += len(m.v) * 1.6f * dt;
      m.v = m.v * std::max(0.f, 1 - 1.9f * dt);
      if (r.chance(dt * 25)) fx.tyre(m.p, m.v * .4f, .8f, SF_SNOW);
      if (r.chance(dt * 14)) mess(m.p, .75f);
      m.p += flat(m.v) * dt;
      m.p.y = land(m.p, &m.up);
      if (m.roll <= 0) m.spin = 0, m.yaw = atan2f(m.v.z, m.v.x);
      return;
    }
    vec3 n;
    const float sp = len(m.v);
    m.yaw = wrapPi(m.yaw + m.steer * lerp(1.15f, .42f, m.tuck) * smooth(.3f, 3, sp) * dt * (m.fly ? .5f : 1.f));
    if (m.fly) {
      m.air += dt;
      m.v.y -= 9.8f * dt;
      m.p += m.v * dt;
      const float y = land(m.p, &n);
      if (m.p.y > y) return;
      m.p.y = y;
      const float hard = -dot(m.v, n), off = fabsf(wrapPi(m.yaw - atan2f(m.v.z, m.v.x)));
      m.v = m.v + n * hard;
      m.fly = false;
      for (int i = 0; i < 5; i++) fx.tyre(m.p + r.dir() * .4f, m.v * .3f, sat(hard / 5), SF_SNOW);
      him ? snd.play(SX_THUD, sat(.2f + hard * .1f), 0, .8f) : snd.at(SX_THUD, m.p, .4f, .8f);
      if (him) player.shake = std::max(player.shake, sat(hard / 9));
      m.bob = -sat(hard / 8) * .12f;
      if (hard > .8f) mess(m.p, .5f + .05f * hard), mess(m.p, .6f);
      if (off > .55f && hard > 1.5f) tumble(m, him);
      else if (him && m.air > .45f) gDash.hint(fmt("%.1f m through the air", m.air * len(flat(m.v))), 2.5f);
      m.air = 0;
      return;
    }
    const float y = land(m.p, &n);
    m.up = norm(damp(m.up, n, 14, dt));
    const vec3 f = norm(projPlane(yawDir(m.yaw), n)), s = cross(f, n);
    float vf = dot(m.v, f), vs = dot(m.v, s);
    const vec3 g = vec3{0, -9.8f, 0} + n * (9.8f * n.y);
    vf += dot(g, f) * dt, vs += dot(g, s) * dt;
    const float mu = (.034f - .012f * wax) * (1 - .22f * pressed(m.p)) * 9.8f + m.drag * 3.4f + (gEnv.temp > 0 ? .12f : 0), air = lerp(.0135f, .0070f, m.tuck) * vf * vf;
    vf -= sgn(vf) * std::min(fabsf(vf), (mu + air) * dt);
    vs -= sgn(vs) * std::min(fabsf(vs), 3.1f * dt);  // a flat bottom lets go sooner than a runner
    if (m.pushT > 0) m.pushT -= dt, vf += 4.2f * dt;
    m.v = f * vf + s * vs;
    const float edge = sat((fabsf(vs) - .45f) / 1.8f) + .5f * fabsf(m.steer) * sat(sp / 9);
    if (sp > 2 && r.chance(dt * 60 * sat(edge))) fx.tyre(m.p - f * .45f + s * (.28f * sgn(vs != 0 ? vs : m.steer)), m.v * .30f + s * (1.4f * sgn(vs)), sat(edge * sp / 9), SF_SNOW);
    if (sp > 1.5f && m.drag > .3f && r.chance(dt * 34 * m.drag))  // off his heels
      for (float k : {-.32f, .32f}) fx.tyre(m.p + f * .45f + s * k, m.v * .55f, sat(sp / 9), SF_SNOW);
    const vec3 was = m.p;
    m.p += m.v * dt;
    const float y1 = land(m.p);
    if (was.y + m.v.y * dt > y1 + .05f && sp > 3 && y1 < y - .12f) {  // the ground falls away under him
      const vec2 h = hill().of(was);
      if (fabsf(h.x - Grounds::Hill::J1) < 1) m.v.y = sp * .16f;
      m.fly = true, m.air = 0, m.p.y = was.y + m.v.y * dt;
      return;
    }
    m.p.y = y1;
    if (vec3 k, q = m.p; W.collide(q, .45f, .35f, 1.2f, k)) {
      const float in = -dot(m.v, k);
      m.p = {q.x, m.p.y, q.z};
      if (in > 0) m.v += k * (in * 1.3f);
      if (in > 3.5f) tumble(m, him);
    }
    m.bob = damp(m.bob, .012f * sinf(m.p.x * 2.3f + m.p.z * 3.1f) * sat(sp / 6), 18, dt);
  }
  void tumble(Man &m, bool him) {
    m.roll = 1.5f, m.spin = 0;
    if (him) snd.play(SX_BAIL, .5f), gDash.hint("Snow in the collar. Point it where you are going", 3);
    m.v = m.v * .7f;
  }
  void rival(float dt) {
    Man &m = man[1];
    const float k = ladder()[(size_t)foe].skill;
    const vec2 q = hill().of(m.p);
    const float want = lerp(3.f, 2.2f + lane, sat(q.x / 30)) + (1 - k) * 1.1f * sinf(gTime * 1.3f + foe);
    const float to = hill().yaw + clampf((want - q.y) * .16f, -.4f, .4f);
    m.steer = clampf(wrapPi(to - m.yaw) * 4, -1, 1);
    m.tuck = damp(m.tuck, q.x > 5 ? lerp(.15f, 1, k) : 0, 3, dt);
    m.drag = q.x > hill().line + 6 ? 1 : 0;
  }
  void play(const Input &in, float dt) override {
    Man &m = man[0];
    t += dt;
    if (st == COUNT) {
      const int a = (int)(t / .8f), b = (int)((t - dt) / .8f);
      if (a != b && a > 0 && a < 4) snd.play(a < 3 ? SX_CLICK : SX_WHISTLE, .6f, 0, a < 3 ? .8f : 1.2f);
      if (t > 2.4f) st = RUNS, t = 0, pushes = 0, man[1].pushT = lerp(.55f, .85f, ladder()[(size_t)foe].skill);
    } else if (st == RUNS || st == ENDS) {
      const vec2 q = hill().of(m.p);
      if (in.hit[K_UP] && q.x < 9 && pushes < 4 && !m.fly) m.pushT = .24f, pushes++, snd.play(SX_PUSH, .3f, 0, .8f);  // hands in the snow
      m.steer = damp(m.steer, in.across(), 9, dt);
      m.tuck = damp(m.tuck, in.along() > .3f && len(m.v) > 2.5f ? 1.f : 0.f, 4, dt);
      m.drag = damp(m.drag, in.along() < -.3f ? 1.f : 0.f, 8, dt);
      slide(m, dt, true, .5f);
      rival(dt);
      slide(man[1], dt, false, ladder()[(size_t)foe].skill);
      for (Man &o : man)
        if (o.done < 0 && hill().of(o.p).x > hill().line) o.done = t;
      if (st == RUNS) hiss(dt, len(m.v));
      const auto dead = [&](const Man &o) { return o.done >= 0 || (t > 6 && len(o.v) < .25f && o.roll <= 0); };
      if (st == RUNS && dead(man[0]) && dead(man[1])) {
        st = ENDS, t = 0;
        for (Man &o : man) track(o, true);
        const float a = man[0].done < 0 ? 1e3f - hill().of(man[0].p).x : man[0].done, b = man[1].done < 0 ? 1e3f - hill().of(man[1].p).x : man[1].done;
        wins[a < b ? 0 : 1]++;
        if (man[0].done > 0) {
          stamps.earn(Stamps::SLED);
          int &best = sports.best(SLED);
          const int k = (int)lroundf(man[0].done * 100);
          if (!best || k < best) best = k;
          gDash.say(a < b ? "FIRST" : "SECOND", fmt("%.2f s, the other %s", man[0].done, man[1].done > 0 ? fmt("%.2f s", man[1].done).c_str() : "never got there"), a < b ? 0x7af08a : 0xf08a6a, 2.6f);
        } else
          gDash.say("STUCK", "It has to reach the flags", 0xf08a6a, 2.6f);
      } else if (st == ENDS && t > 3) {
        st = WAITS;
        if (wins[0] > 1 || wins[1] > 1) {
          climb(1);  // back at the top for whoever comes next
          sports.settle(SLED, ladder(), foe, wins[0] > 1, fmt("%d : %d", wins[0], wins[1]), "THE GOLDEN SHOVEL");
          out();
        } else
          places.dip([this] {
            if (!on) return;
            climb(0), climb(1);
            line();
          });
      }
    }
    put();
    if (in.hit[K_ENTER] && st != WAITS) {
      sports.pot = 0;
      if (st == RUNS) st = WAITS;
      out();
    }
  }
  int pushes = 0;
  float hissT = 0;
  void hiss(float dt, float v) {
    if (man[0].fly || v < 1.5f || (hissT -= dt) > 0) return;
    hissT = .16f;
    snd.play(SX_SKID, .03f + .012f * v, 0, .55f + .02f * v);
  }
  void out() {
    st = WAITS;
    sports.away([this] { if (on) leave(), sports.end(hero.p, hero.yaw); });
  }
  void leave() override {
    on = false, st = WAITS;
    if (hero.mode == PM_SPORT) hero.p = onLand(man[0].p + vec3{0, .3f, 0}), hero.yaw = man[0].yaw;
    day = -1;
  }

  static constexpr float SEAT = .10f;
  static Skel skel(const Man &m, const Look &L) {
    const vec3 o = m.p + vec3{0, m.bob, 0}, f = norm(projPlane(yawDir(m.yaw), m.up)), U = m.up, R_ = cross(f, U);
    BodyIn b;
    b.shW = L.fem ? .158f : .185f;
    const float lie = .30f + .75f * m.tuck - .35f * m.pushT * 3 * (m.pushT > 0), side = .30f * m.steer * (1 - .5f * m.tuck);
    b.pelvis = o + U * (SEAT + .115f) - f * .30f;
    b.up = norm(U - f * (lie * .6f) + R_ * (side * .6f));
    b.spine = norm(U - f * lie + R_ * side);
    b.hipR = R_;
    b.shR = norm(projPlane(R_, b.spine));
    b.look = norm(f + U * (.10f - .05f * m.tuck));
    for (int q = 0; q < 2; q++) {
      const float k = q ? 1.f : -1.f, heel = m.drag;
      const vec3 an = b.pelvis + f * lerp(.62f, .74f, std::max(m.tuck, heel)) + R_ * (k * lerp(.13f, .30f, heel)) + U * (lerp(.03f, -.09f, heel));
      const vec3 d = norm(U * .85f + f * .45f);
      (q ? b.anR : b.anL) = an, (q ? b.toeR : b.toeL) = an + d * .15f, (q ? b.upR : b.upL) = norm(U * .45f - f * .85f);
      (q ? b.kneeR : b.kneeL) = norm(U + R_ * (k * .25f) + f * .2f);
      if (m.pushT > 0) {  // both hands in the snow beside him
        const float u = m.pushT / .24f;
        reachTo(b, q, b.pelvis + f * lerp(-.30f, .18f, sat(u)) + R_ * (k * .42f) - U * .06f, -f + R_ * k, 1);
      } else {  // on the rope
        reachTo(b, q, b.pelvis + f * lerp(.40f, .34f, m.tuck) + R_ * (k * .07f + .06f * m.steer) + U * lerp(.20f, .16f, m.tuck), -U * .8f + R_ * (k * .7f), 1);
        gripAlong(b, q, norm(U * .3f + R_ * -k));
      }
    }
    Skel s = sized(solveBody(b), b.pelvis - U * .1f, L.scale);
    if (m.roll > 0) {  // curled up, over and over beside the sled
      const vec3 c = b.pelvis + U * .24f, ax = norm(R_ * .8f + f * .45f);
      const quat q = qaxis(ax, -m.spin);
      const float hop = .16f + .10f * fabsf(sinf(m.spin));
      for (vec3 &j : s.j) j = c + qrot(q, j - c) + U * hop;
    }
    return s;
  }
  Skel body() const override { return skel(man[0], player.look); }
  void frame(SportFrame &f) override {
    f.n = 2;
    for (int i = 0; i < 2; i++) {
      const bool him = i == 0;
      if (him && !on) {
        f.man[0] = f.man[1] = SportMan();
        f.n = 1;
        continue;
      }
      SportMan &q = f.man[on ? i : 0];
      const Man &m = man[i];
      const vec3 fw = norm(projPlane(yawDir(m.yaw), m.up));
      q.look = him ? -1 : m.look, q.kit = SportMan::SLED;
      q.sk = skel(m, him ? player.look : sports.looks[m.look]);
      q.a = m.p + vec3{0, m.bob, 0} - fw * .55f, q.b = q.a + fw * 1.1f, q.n = m.up;
    }
  }
  static void draw(MB &m, const SportMan &q, float d) {
    if (!(q.kit & SportMan::SLED)) return;
    const vec3 f = norm(q.b - q.a), U = norm(projPlane(q.n, f)), R_ = cross(f, U);
    m.X = ::frame(f, U, R_, q.a);
    const Finish wood = S(0xb07a40, M_PLAIN, .35f), dark = S(0x6a4424, M_PLAIN, .5f);
    const int n = 7;
    for (int i = 0; i < n; i++) {  // a wooden one: seven slats, turned up at the front
      const float z = (i - 3) * .064f;
      m.st = wood;
      m.bbox({-.05f, .015f, z - .028f}, {1.12f, .027f, z + .028f});
      vec3 p{1.12f, .021f, 0};
      for (int k = 1; k <= 6; k++) {
        const float a = k * .42f;
        const vec3 e{1.12f + .15f * sinf(a), .021f + .15f * (1 - cosf(a)), 0}, o = norm(cross(vec3{0, 0, 1}, e - p)) * .006f, zz{0, 0, .028f}, c{0, 0, z};
        m.quad(p + c + zz + o, e + c + zz + o, e + c - zz + o, p + c - zz + o);
        m.quad(p + c - zz - o, e + c - zz - o, e + c + zz - o, p + c + zz - o);
        p = e;
      }
    }
    m.st = dark;
    for (float x : {.05f, .42f, .80f, 1.10f}) m.bbox({x - .018f, .027f, -.22f}, {x + .018f, .045f, .22f});
    if (d < 25) {
      m.X = mat4();
      m.st = S(0xd8c8a0, M_CLOTH, .9f);
      for (int k = 0; k < 2; k++) {
        const vec3 h = Sports::grip(q.sk, k), e = q.a + f * 1.20f + U * .26f + R_ * (k ? .17f : -.17f);
        if (len(h - e) < 1.1f) m.cyl(h, e, .006f, .006f, 5, false);
      }
    }
    m.X = mat4();
  }
  vec3 eye, at;
  bool view(View &v, float, float, int mode, const Snap &s) override {
    const float sp = len(s.vel), D = mode == 1 ? 6.4f : mode == 2 ? 3.0f : 4.3f, dt = sports.since(s);
    const vec3 f = yawDir(sp > 1.5f ? lerpAng(s.heading, atan2f(s.vel.z, s.vel.x), .6f) : s.heading);
    vec3 e = f * -D + vec3{0, 1.0f + D * .20f, 0}, a = f * 5.f + vec3{0, .3f, 0};  // from him: the way he goes needs no catching up
    e.y = std::max(e.y, land(s.pos + e) + .7f - s.pos.y);
    if (sports.viewT < .1f) eye = e, at = a;
    eye = damp(eye, e * (1 + .02f * sp), 5, dt), at = damp(at, a, 6, dt);
    v = View();
    v.eye = s.pos + eye, v.at = s.pos + at;
    v.fov = 1.0f + .22f * smooth(3, 14, sp);
    v.keep = hero.p;
    return true;
  }
  void show() override {
    const Rival &q = ladder()[(size_t)foe];
    Sports::board("YOU", fmt("%d", wins[0]), fmt("%d", wins[1]), q.who, st == RUNS ? fmt("%.1f s   %d km/h", t, (int)lroundf(len(man[0].v) * 3.6f)) : sports.pot ? "Best of three, $" + commas(sports.pot * 2) + " in the hat" : "Best of three");
    if (st == COUNT) ink.text(FN_STEN, 74, ink.W * .5f, ink.H * .32f, Ink::C(0xffffff), t < .8f ? "3" : t < 1.6f ? "2" : "1", 0);
    else if (st == RUNS && t < .7f) ink.text(FN_STEN, 74, ink.W * .5f, ink.H * .32f, Ink::C(Ink::GO), "GO", 0);
  }
  std::vector<KeyRow> keys() const override { return {{"W", "Push off, then lie back"}, {"A D", "Lean"}, {"S", "Drag your heels"}, {"F", "Go home"}}; }
};
static Sled sled;
