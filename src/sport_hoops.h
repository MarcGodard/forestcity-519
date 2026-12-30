// ============================================================================
//  BASKETBALL, a part of 11i. SPORTS
//     One on one at any of the city's outdoor baskets, to eleven by ones and
//     twos. A shot is let go at the top of the jump. Whoever gets the ball
//     after the other one has had it takes it back past the arc first.
//     Everything is told from under the rim, x out into the court.
// ============================================================================

// Somebody on his feet: his steps are as long as the way he goes.
struct Runner {
  vec2 p, v;
  float yaw = 0, ph = 0, lean = 0, acc = 0, crouch = .25f, y = 0, vy = 0;  // y: off the ground
  int look = -1;
  bool foot = false;  // one comes down in this tick
  vec2 f() const { return {cosf(yaw), sinf(yaw)}; }
  vec2 r() const { return {-sinf(yaw), cosf(yaw)}; }
  void go(vec2 want, float hold, float face, float dt) {  // want: the speed he would like. hold: how fast he gets it, m/s2
    const float s0 = len(v), y0 = yaw;
    vec2 d = want - v;
    const float l = len(d), k = y > 0 ? 0 : hold * dt;
    v = v + (l > k ? d * (k / std::max(l, 1e-6f)) : d);
    p = p + v * dt;
    yaw = wrapPi(yaw + clampf(wrapPi(face - yaw), -9 * dt, 9 * dt));
    const float s1 = len(v);
    const float was = ph;
    const Look &build = look < 0 ? player.look : sports.looks[look];
    const float forward = s1 > .15f ? smooth(.36f, .97f, dot(v, f()) / s1) : 0;
    ph += s1 * dt * TAU / lerp(strideOf(s1), moveStride(build, s1), forward);
    foot = y <= 0 && s1 > 1 && floorf(was / PI) != floorf(ph / PI);
    acc = damp(acc, clampf((s1 - s0) / dt / 22, -1, 1), 8, dt);
    lean = damp(lean, clampf(wrapPi(yaw - y0) / dt * s1 * .015f + dot(d, r()) * .03f, -.22f, .22f), 7, dt);
    if (y > 0 || vy > 0) {
      y += vy * dt, vy -= 9.8f * dt;
      if (y <= 0) y = 0, vy = 0, crouch = .7f;
    }
  }
  BodyIn stand(const Look &L, vec3 o) const {  // at o, the ground under him
    Move m;
    m.phase = ph, m.speed = y > 0 ? 0 : len(v), m.lean = lean, m.acc = y > 0 ? 0 : acc, m.crouch = crouch;
    if (m.speed > .15f) m.dir = wrapPi(atan2f(v.y, v.x) - yaw);
    BodyIn b = moveBody(o, yaw, m, L, gTime);
    if (y > 0) {  // toes down, knees a little drawn up
      const vec3 F = yawDir(yaw), U{0, 1, 0};
      const float h = sat(y / .15f);
      for (int q = 0; q < 2; q++) {
        vec3 &an = q ? b.anR : b.anL, &toe = q ? b.toeR : b.toeL, &up = q ? b.upR : b.upL;
        an += (U * (.05f + .05f * q) - F * (.05f + .07f * q)) * h;
        const vec3 d = norm(lerp(norm(toe - an), F * .55f - U * .85f, h));
        toe = an + d * .15f, up = norm(projPlane(U + F * .6f * h, d));
      }
    }
    return b;
  }
};
static vec3 onGround(const mat4 &X, vec2 q, float h = 0) {  // courts lie as the land does
  const vec3 p = xform(X, {q.x, 0, q.y});
  return {p.x, W.ground(p.x, p.z, X.m[13] + 1.5f).y + h, p.z};
}

struct Hoops : Sport {
  static constexpr float RIM = Grounds::Court::RIM, RR = .2286f, BR = .12f, BOARD = -.375f, ARC = 6.0f, UP = .46f;  // UP: from the key to the top of the jump
  struct Man : Runner {
    float arms = 0, shot = -1, after = 9, reach = 9, slow = 0, cross = 9, skill = .5f, think = 0, late = 0;  // shot: seconds since he began to go up with it
    float side = 1, bounce = 0;                                                                              // hand he dribbles with, clock of the bounce 0..1
    vec2 to, seen;  // seen: where he thinks the other one is
    int jumped = -1;
    bool lay = false;
  };
  Man man[2];
  const Grounds::Court *court = nullptr;
  int end = 0;
  mat4 X;
  float half = 7, out = 12;  // half the width, how far out it goes
  vec3 b, bv, spin;          // the ball, y over the ground
  float turn = 0;
  int own = -1, last = 0, whose = -1;  // whose: only he may pick it up
  bool clear = false, flies = false, match = false, here = false, touched = false;
  int score[2] = {0, 0}, foe = 0, worth = 1, rolls = 0;
  float over_ = -1, looseT = 0, said = 0;
  Rng r{(uint32_t)time(nullptr) * 5u + 9};
  int sort() const override { return HOOPS; }
  const std::vector<Rival> *rivals() const override { return &ladder(); }
  const char *where() const override { return "Any court you like."; }
  bool season() const override { return gEnv.snow < .3f; }
  static const std::vector<Rival> &ladder() {
    static const std::vector<Rival> L = {
        {"RAY", "I come here on my lunch hour. Eleven by ones and twos?", "I have a meeting anyway.", "Lunch hour champion. Again.", .15f, 111, false},
        {"SIMONE", "Point guard, 2009 to 2013. The knees remember.", "Oh, you can play. Good.", "Hands up on defence. Free advice.", .42f, 122, true},
        {"BIG AL", "I don't run. I don't need to.", "Huh. Never happens.", "Told you. No running.", .65f, 133, false},
        {"DEV", "They call me every spring for a tryout. I like it here.", "Next week. Same basket. Bring water.", "You left your feet too early. Every time.", .9f, 144, false}};
    return L;
  }
  const char *name() const { return ladder()[(size_t)foe].who; }
  vec3 world(vec2 q, float h = 0) const { return onGround(X, q, h); }
  static bool open() { return gEnv.hour >= 8 && gEnv.hour < 22 && gEnv.rain < .2f && gEnv.snow < .3f; }
  void take(const Grounds::Court &c, int k) {
    court = &c, end = k, X = c.end(k);
    half = c.w * .5f - .3f;
    out = std::max(7.5f, std::min(12.f, c.l - 2.f));
  }
  void dress(Man &m, uint32_t seed, int fem, float skill) {
    Look l = Sports::person(seed, fem, true);
    if (l.topT > 1) l.topT = seed & 1 ? 0 : 1;
    l.open = false, l.shoeT = 0, l.shoe = rgb(0xe8e4da), l.part = PART_RUNS;
    if (!strcmp(ladder()[(size_t)foe].who, "BIG AL")) l.scale = 1.07f, l.bulk = 1.18f, l.belly = .4f;
    m.look = sports.cast(outside(l));
    m.skill = skill;
  }
  void idle(float dt) override {
    here = false;
    const Grounds::Court *n = nullptr;
    float best = 60;
    for (auto &c : Grounds::courts())
      if (const float d = len(vec2{hero.p.x - c.x, hero.p.z - c.z}); d < best) best = d, n = &c;
    foe = sports.facing(HOOPS, ladder());
    if (!n || !open()) {
      court = nullptr;
      if (n && best < 9 && Sports::free() && gEnv.snow >= .3f) gDash.hint("Nobody plays here before the snow is gone", .2f);
      return;
    }
    if (n != court || man[1].look < 0) {
      take(*n, 0);
      man[1] = Man(), dress(man[1], ladder()[(size_t)foe].seed, ladder()[(size_t)foe].fem, ladder()[(size_t)foe].skill);
      man[1].p = {5, 1}, own = 1, clear = true, flies = false, match = false;
      score[0] = score[1] = 0;
    }
    here = true, sports.busy = this;
    alone(dt);
    const vec2 q = Grounds::into(X, hero.p);
    if (!Sports::free() || q.x < -3 || q.x > court->l || fabsf(q.y) > half + 2 || fabsf(hero.p.y - X.m[13]) > 3) return;
    if (!Sports::alone() || !sports.ask(std::string("play ") + ladder()[(size_t)foe].who + " one on one, to eleven")) return;
    places.dip([this, q] {
      if (hero.mode != PM_FOOT || !court) return sports.settleBack();
      match = true, over_ = -1, score[0] = score[1] = 0;
      man[0] = Man(), man[0].p = {6.6f, 0}, man[0].yaw = PI, man[0].skill = .6f;
      man[1].p = {4.2f, .2f}, man[1].v = {0, 0}, man[1].yaw = 0, man[1].shot = -1;
      give(0), clear = true;
      sports.begin(this);
      put();
      gDash.talk(ladder()[(size_t)foe].who, ladder()[(size_t)foe].hello);
      gDash.hint("Hold [SPACE] to go up with it, let go at the top. From behind the arc it counts two", 8);
    });
  }
  void alone(float dt) {  // he shoots a few by himself
    Man &m = man[1];
    if (own == 1) brain(1, dt);
    else if (own < 0) {
      const vec2 d = vec2{b.x, b.z} + vec2{bv.x, bv.z} * .3f - m.p;
      const float l = len(d);
      m.go(l > .3f ? d * (std::min(3.6f, 1 + l) / l) : vec2{0, 0}, 9, atan2f(d.y, d.x), dt);
    }
    tail(m, dt), ball(dt);
  }

  // ---- the ball ----
  void give(int i) {
    if (own != i && last != i && match) clear = false;
    own = i, last = i, whose = -1, flies = false;
    man[i].bounce = .7f, man[i].shot = -1;
    if (len(vec2{man[i].p.x, man[i].p.y}) > ARC) clear = true;
  }
  static float hop(float u) {  // height of a dribbled ball by its clock: in the hand, down, up
    const float top = .80f;
    if (u < .16f) return top + .05f * sinf(PI * u / .16f);
    u = (u - .16f) / .84f;
    const float k = u < .46f ? u / .46f : 1 - (u - .46f) / .54f;
    return BR + (top - BR) * (1 - k * k * (.55f + .45f * k));
  }
  vec3 held(const Man &m) const {  // where the ball is while somebody has it
    const vec2 f = m.f(), s = m.r();
    if (m.shot >= 0) {
      const float g = smooth(0, .17f, m.shot), u = smooth(.12f, .38f, m.shot);
      const vec2 q = m.p + f * lerp(.36f, .22f, u) + s * lerp(m.side * .10f, .07f, u);
      return {q.x, lerp(lerp(.80f, 1.12f, g), 2.10f * scale(m), u) + m.y, q.y};
    }
    const float sp = len(m.v), sw = m.cross < .34f ? lerp(-m.side, m.side, smooth(0, .34f, m.cross)) : m.side;
    const vec2 q = m.p + f * (.30f + .05f * sp - .06f * fabsf(sw) + (m.cross < .34f ? .14f : 0)) + s * (.34f * sw);
    return {q.x, m.cross < .34f ? BR + .62f * powf(fabsf(m.cross / .17f - 1), 1.6f) : hop(m.bounce), q.y};
  }
  float scale(const Man &m) const { return (&m == man && match ? player.look : sports.looks[std::max(0, m.look)]).scale; }
  struct Knock {
    float board = 0, ring = 0, floor = 0;  // how hard it met them
    bool in = false;
  };
  static Knock through(vec3 &b, vec3 &bv, float h) {  // a ball nobody holds, for a moment
    Knock o;
    const vec3 was = b;
    bv.y -= 9.8f * h;
    b += bv * h;
    if (b.x < BOARD + BR && was.x >= BOARD + BR - .02f && fabsf(b.z) < .72f && b.y > RIM - .2f && b.y < RIM + .84f) {
      o.board = fabsf(bv.x) + .01f;
      b.x = BOARD + BR, bv.x = fabsf(bv.x) * .62f, bv.y *= .96f, bv.z *= .94f;
    }
    const float rd = sqrtf(b.x * b.x + b.z * b.z);
    if (fabsf(b.y - RIM) < .2f && rd > .02f) {
      const vec3 c{b.x / rd * RR, RIM, b.z / rd * RR}, d = b - c;
      const float l = len(d);
      if (l < BR + .01f && l > 1e-4f) {
        const vec3 n = d / l;
        const float in = dot(bv, n);
        b = c + n * (BR + .011f);
        if (in < 0) bv -= n * (in * 1.52f);
        o.ring = std::max(.01f, -in);
      }
    }
    o.in = was.y > RIM && b.y <= RIM && rd < RR;
    if (b.y < BR) {
      b.y = BR;
      o.floor = std::max(.01f, -bv.y);
      bv.y = bv.y < -.5f ? -bv.y * .74f : 0, bv.x *= .93f, bv.z *= .93f;
    }
    const vec2 pole{-1.65f, 0}, e = vec2{b.x, b.z} - pole;
    if (const float l = len(e); l < BR + .06f && b.y < 2.6f && l > 1e-4f) b.x += e.x / l * .05f, b.z += e.y / l * .05f, bv.x = -bv.x * .5f, bv.z = -bv.z * .5f;
    return o;
  }
  static bool drops(vec3 b, vec3 v) {
    for (int i = 0; i < 260; i++) {
      const Knock n = through(b, v, 1 / 120.f);
      if (n.in) return true;
      if (b.y < 2.2f && v.y < 0) return false;
    }
    return false;
  }
  static bool toss(vec3 b, vec3 aim, float el, vec3 &v) {  // the arc from b that comes down on aim
    const float run = len(vec2{aim.x - b.x, aim.z - b.z}), c = cosf(el), q = 2 * c * c * (run * tanf(el) - (aim.y - b.y));
    if (q < .02f || run < .02f) return false;
    const float s = sqrtf(9.8f * run * run / q);
    const vec2 u = norm(vec2{aim.x - b.x, aim.z - b.z});
    v = {u.x * s * c, s * sinf(el), u.y * s * c};
    return true;
  }
  void ball(float dt) {
    looseT += dt;
    turn += 9 * dt;
    if (own >= 0) {
      Man &m = man[own];
      const float was = m.bounce;
      if (m.shot < 0) {
        m.bounce += dt / .62f;
        if (was < .546f && m.bounce >= .546f) snd.at(SX_THUD, world(m.p), .35f, 2.3f);
        if (m.bounce >= 1) m.bounce -= 1;
      }
      const vec3 q = held(m);
      bv = (q - b) / dt, b = q;
      if (len(m.p) > ARC && !clear) {
        clear = true;
        if (own == 0 && match) gDash.hint("Past the line. Now it counts", 1.6f);
      }
      return;
    }
    for (int k = 0; k < 2; k++) {  // half a tick at a time: the ring is thin
      const Knock n = through(b, bv, dt * .5f);
      if (n.board > 0) snd.at(SX_LAND, world({b.x, b.z}, 3), .5f, .8f), touched = true;
      if (n.ring > 0) touched = true, n.ring > .7f ? snd.at(SX_CLANK, world({0, 0}, 3), sat(n.ring / 7) * .6f, 1.5f) : void();
      if (n.floor > .6f) snd.at(SX_THUD, world({b.x, b.z}), sat(n.floor / 7) * .55f, 2.1f);
      if (flies && n.in) {
        flies = false;
        bv.x *= .25f, bv.z *= .25f, bv.y *= .55f;  // the net takes the rest
        snd.at(SX_FLUTTER, world({0, 0}, 3), touched ? .35f : .6f, 1.3f);
        swish();
      }
      if (n.floor > 0) flies = false;
    }
    if (flies && looseT < .35f) return;
    for (int i = match ? 0 : 1; i < 2; i++) {
      const Man &m = man[i];
      if (m.after < .5f || m.slow > .3f || (whose >= 0 && whose != i)) continue;
      const vec2 d = vec2{b.x, b.z} + m.f() * -.15f - m.p;
      if (len(d) < .62f && b.y < 2.05f + m.y && b.y > .1f) return give(i);
    }
    if (looseT > 7 || (looseT > 1 && (b.x < -3.3f || b.x > out + 3.3f || fabsf(b.z) > half + 3.3f))) {  // over the fence: somebody fetches it
      const int k = match ? 1 - last : 1;
      give(k);
      if (match) gDash.hint(k ? "Out. Their ball" : "Out. Your ball", 2);
    }
  }
  bool fell = false;  // through the ring, for the tests
  void swish() {
    fell = true;
    if (!match) return;
    score[last] += worth;
    if (last == 0) snd.play(SX_CHECKPOINT, .35f);
    gDash.hint(last == 0 ? std::string(worth == 2 ? "Two!" : touched ? "In off the iron" : "Nothing but chain") : std::string(name()) + (worth == 2 ? " hits it from out there" : " scores"), 1.8f);
    clear = false;
    whose = last = 1 - last;  // who was scored on takes it out from under the basket
  }
  // Lets go of it. off: seconds from the top of the jump, below 0 too early.
  void loose(int i, float off, float cover) {
    Man &m = man[i];
    const vec2 p{b.x, b.z};
    const float d = len(p), hand = i == 0 && match ? 1.f : lerp(1.5f, .8f, m.skill);
    worth = len(m.p) > ARC ? 2 : 1;
    own = -1, flies = true, touched = false, looseT = 0, rolls = 0;
    m.after = 0, m.shot = -1;
    m.lay = d < 1.9f;
    // the best way there is from here, straight in or off the board: the one that forgives the most
    vec3 best{0, RIM + .02f, 0};
    float el = 1, most = -1;
    for (int k = 0; k < 14; k++) {
      const bool bank = k > 5;
      const vec3 aim = bank ? vec3{BOARD + BR + .005f, RIM + .24f + .09f * ((k - 6) % 4), b.z * (.18f + .16f * ((k - 6) / 4))} : vec3{.02f, RIM + .02f, 0};
      const float e = bank ? k & 1 ? 1.0f : 1.15f : .86f + .10f * k;
      vec3 v;
      float good = 0;
      for (float s : {0.f, -.05f, .05f})
        if (toss(b, aim + vec3{0, bank ? s : 0, bank ? 0 : s} + vec3{bank ? 0 : s * .5f, 0, 0}, e, v) && drops(b, v)) good += s == 0 ? 2 : 1;
      good -= fabsf(e - (m.lay ? 1.1f : .96f)) * .8f + (bank && !m.lay ? .6f : 0);
      if (good > most) most = good, best = aim, el = e;
    }
    const float wild = fabsf(off) * (m.lay ? .5f : 1.f), easy = .035f + .010f * std::max(0.f, 5 - d) - .012f * std::max(0.f, d - 5);
    const float err = std::max(0.f, wild - std::max(.012f, easy) * (1 - .6f * cover)) * 2.6f;
    const vec2 to = norm(vec2{best.x - p.x, best.z - p.y});
    const float far_ = sgn(off) * err * (.35f + d * .16f) + r.r(-1, 1) * (.012f + .010f * d + .10f * cover) * hand, wide = r.r(-1, 1) * (.012f + .009f * d + .14f * cover + err * .5f) * hand;
    const vec3 aim = best + vec3{to.x * far_ - to.y * wide, 0, to.y * far_ + to.x * wide};
    if (!toss(b, aim, el, bv)) bv = {to.x * 1.2f, 4.6f, to.y * 1.2f};
    snd.at(SX_SWING, world(m.p), .15f, 1.6f);
  }
  // How much the other one is in the way of a shot.
  float cover(int i) const {
    if (!match) return 0;
    const Man &m = man[i], &o = man[1 - i];
    const vec2 d = o.p - m.p, hoop = norm(m.p * -1.f);
    const float l = len(d);
    if (l > 1.9f || dot(norm(d), hoop) < .2f) return 0;
    return sat((1.9f - l) / 1.1f) * (.45f + .55f * sat(o.y / .3f + (o.arms > .6f ? .2f : 0)));
  }
  void rise(int i, float dt) {  // from the bend of the knees to the top and down
    Man &m = man[i];
    if (m.shot < 0) return;
    const float was = m.shot;
    m.shot += dt;
    if (was < .14f && m.shot >= .14f && m.y <= 0) m.vy = 9.8f * (UP - .14f), m.y = .001f, snd.at(SX_PUSH, world(m.p), .2f, 1.3f);
    const Man &o = man[1 - i];
    if (match && m.shot > .2f && o.y > .12f && len(o.p - m.p) < .95f && dot(norm(o.p - m.p), norm(m.p * -1.f)) > .35f && o.y + 2.2f * scale(o) > b.y + .02f && r.chance(dt * 9)) {  // a hand on it
      own = -1, flies = false, looseT = 0, m.after = 0, m.shot = -1, last = 1 - i;
      const vec2 u = norm(m.p - o.p + m.r() * r.r(-1, 1));
      bv = {u.x * 3.5f, 1.2f, u.y * 3.5f};
      snd.at(SX_PUNCH, world(m.p), .5f, 1.4f);
      gDash.hint(i ? std::string("Blocked!") : std::string(name()) + " got a hand on it", 1.8f);
    }
  }
  void tail(Man &m, float dt) {
    m.after += dt, m.reach += dt, m.cross += dt;
    m.slow = std::max(0.f, m.slow - dt);
    if (m.foot) snd.at(SX_STEP, world(m.p), .10f + .03f * len(m.v), 1.15f);
    m.arms = damp(m.arms, m.y > 0 && m.shot < 0 ? 1.f : 0.f, 14, dt);
    const bool has = own == (int)(&m - man);
    m.crouch = damp(m.crouch, m.shot >= 0 && m.shot < .13f ? .62f : m.y > 0 ? 0 : match && !has ? .42f : has ? .30f : .12f, 12, dt);
    m.p.x = clampf(m.p.x, -3.4f, out + 3.4f), m.p.y = clampf(m.p.y, -half - 3.4f, half + 3.4f);
    if (const vec2 d = m.p - vec2{-1.65f, 0}; len(d) < .4f) m.p = vec2{-1.65f, 0} + norm(d) * .4f;
  }

  // ---- the other one ----
  void brain(int i, float dt) {
    Man &m = man[i], &o = man[1 - i];
    const float top = lerp(3.7f, 5.4f, m.skill) * (m.slow > 0 ? .3f : 1);
    vec2 want{0, 0};
    float face = atan2f(-m.p.y, -m.p.x);
    if (m.shot >= 0) {
      const float let = UP + m.late;
      rise(i, dt);
      if (own == i && m.shot >= let) loose(i, m.late, cover(i));
      return m.go(m.lay ? m.v : vec2{0, 0}, 9, face, dt);
    }
    if (own == i) {
      const float d = len(m.p), gap = match ? len(o.p - m.p) : 9;
      m.think -= dt;
      if (match && !clear) {
        m.to = norm(m.p + vec2{1.5f, 0}) * (ARC + .7f);
        if (m.to.x < 1.5f) m.to = {ARC + .6f, m.to.y * .4f};
      } else if (m.think <= 0) {
        m.think = r.r(3.0f, 4.2f);
        const float a = r.r(-1.1f, 1.1f), k = r.chance(.45f) ? r.r(1.1f, 1.8f) : r.chance(.6f) ? r.r(3, 5) : r.r(ARC + .2f, ARC + .8f);
        m.to = {cosf(a) * k, sinf(a) * k};
        m.to.y = clampf(m.to.y, -half + .6f, half - .6f);
        if (match && gap < 1.4f && r.chance(.4f + .4f * m.skill)) {  // the other hand, and past him
          m.side = -m.side, m.cross = 0;
          const vec2 s = m.r() * m.side;
          m.to = m.p + (norm(m.p * -1.f) + s) * 2.2f;
        }
      }
      const vec2 e = m.to - m.p;
      const float l = len(e);
      want = l > .2f ? e * (std::min(top * .82f, l * 4) / l) : vec2{0, 0};
      if (l < .5f) m.think = std::min(m.think, .5f);  // somebody is in the way: elsewhere, soon
      if (l > .6f) face = lerpAng(atan2f(e.y, e.x), face, .35f);
      const float cov = cover(i);
      const bool can = (!match || clear) && m.cross > .4f, near = d < 2.0f && len(m.to) < 2.2f;
      if (can && ((near && cov < .6f) || (cov < .25f && l < .5f && (d < ARC + 1.2f)) || (match && cov < .12f && d < 5 && r.chance(dt * 1.2f)))) {
        m.shot = 0, m.lay = near, shots++;
        const float s = lerp(.19f, .045f, m.skill);
        m.late = (r.f() + r.f() + r.f() - 1.5f) * 1.6f * s;
        return;
      }
    } else if (own < 0 && whose == 1 - i) {  // his ball: get ready for him
      const vec2 q = norm(o.p + vec2{.5f, 0}) * 4.2f, e = q - m.p;
      want = len(e) > .3f ? e * (std::min(top * .6f, len(e) * 3) / len(e)) : vec2{0, 0}, face = atan2f(o.p.y - m.p.y, o.p.x - m.p.x), m.seen = o.p;
    } else if (own < 0) {
      vec3 q = b, w = bv;
      for (float t = 0; t < 1.6f && (q.y > 1.9f || w.y > 0); t += .05f) q += w * .05f, w.y -= .49f, q.y < BR ? (void)(q.y = BR, w.y = -w.y * .7f) : (void)0;
      const vec2 e = vec2{q.x, q.z} - m.p;
      const float l = len(e);
      want = l > .15f ? e * (std::min(top, l * 5) / l) : vec2{0, 0};
      face = atan2f(b.z - m.p.y, b.x - m.p.x);
    } else {  // between him and the basket, always a little behind the times
      m.seen = m.seen + (o.p + o.v * .12f - m.seen) * (1 - expf(-dt / lerp(.34f, .10f, m.skill)));
      const float off = clampf(len(m.seen) * .3f, .7f, lerp(1.7f, 1.05f, m.skill));
      const vec2 q = m.seen - norm(m.seen) * off, e = q - m.p;
      const float l = len(e);
      want = l > .06f ? e * (std::min(top, l * 7) / l) : vec2{0, 0};
      face = atan2f(o.p.y - m.p.y, o.p.x - m.p.x);
      if (o.shot > lerp(.34f, .20f, m.skill) && m.y <= 0 && len(o.p - m.p) < 1.8f && m.jumped != shots) {
        m.jumped = shots;
        if (r.chance(.35f + .5f * m.skill)) m.vy = 2.9f, m.y = .001f;
      }
      if (len(o.p - m.p) < 1.05f && o.shot < 0 && m.reach > 1.6f && o.bounce > .35f && o.bounce < .8f && r.chance(dt * lerp(.5f, 2.2f, m.skill))) steal(i);
    }
    m.go(want, lerp(9.f, 15.f, m.skill), face, dt);
  }
  int shots = 0;
  // A ball on its way to the floor and back belongs to nobody.
  void steal(int i) {
    Man &m = man[i], &o = man[1 - i];
    m.reach = 0;
    snd.at(SX_SWING, world(m.p), .2f, 1.5f);
    if (len(o.p - m.p) > 1.35f) return void(m.slow = .3f);
    const bool away = o.bounce > .24f && o.bounce < .88f && o.cross > .34f;
    const float turned = dot(o.f(), norm(m.p - o.p));  // he shields it with his back
    if (away && o.shot < 0 && r.chance((i == 0 ? .62f : .45f) * sat(.6f + turned))) {
      own = -1, last = i, flies = false, looseT = 0, o.after = .1f;
      const vec2 u = norm(o.p - m.p) * -1.f + m.r() * r.r(-.6f, .6f);
      bv = {u.x * 2.2f, .8f, u.y * 2.2f};
      if (match) gDash.hint(i ? std::string(name()) + " picked your pocket" : std::string("Stripped clean. Your ball"), 1.6f);
    } else
      m.slow = .55f;
  }

  void apart() {
    Man &m = man[0], &o = man[1];
    if (const vec2 d = m.p - o.p; len(d) < .62f && len(d) > 1e-3f) {  // nobody runs through anybody
      const vec2 n = d * (1 / len(d));
      const float k = .62f - len(d);
      m.p = m.p + n * (k * .5f), o.p = o.p - n * (k * .5f);
      if (const float c = dot(m.v - o.v, n); c < 0) m.v = m.v - n * (c * .5f), o.v = o.v + n * (c * .5f);
    }
  }
  void put() {
    const Man &m = man[0];
    hero.p = world(m.p), hero.v = xdir(X, {m.v.x, 0, m.v.y}), hero.yaw = wrapPi(m.yaw + atan2f(X.m[2], X.m[0]));
  }
  void play(const Input &in, float dt) override {
    Man &m = man[0], &o = man[1];
    const bool hard = in.down[K_MANUAL] && hero.stamina > .02f;
    vec2 w{-in.along(), -in.across()};  // the camera looks at the basket
    if (len(w) > 1) w = norm(w);
    hero.stamina = clampf(hero.stamina + (hard && len(w) > .2f ? -dt / 13 : dt / 8), 0, 1);
    const float top = (own == 0 ? hard ? 5.4f : 3.6f : hard ? 5.9f : 4.2f) * (m.slow > 0 ? .3f : 1);
    const bool a = in.down[K_OLLIE] || in.down[K_FIRE], hit = in.hit[K_OLLIE] || in.hit[K_FIRE], b_ = in.hit[K_ACT] || in.hit[K_Q];
    vec2 want = w * top;
    float face = len(w) > .1f ? atan2f(w.y, w.x) : atan2f(-m.p.y, -m.p.x);
    if (over_ >= 0) want = {0, 0};
    else if (m.shot >= 0) {
      want = m.lay ? m.v : vec2{0, 0}, face = atan2f(-m.p.y, -m.p.x);
      if (own == 0 && m.shot > .22f && (!a || m.shot > UP + .20f)) {
        const float off = m.shot - UP;
        late = off, lateT = 1.3f;
        loose(0, off, cover(0));
      }
    } else if (own == 0) {
      if (match && len(w) < .1f) face = atan2f(-m.p.y, -m.p.x);
      if (hit && m.y <= 0) {
        if (!clear) gDash.hint("Take it back past the arc first", 1.6f);
        else m.shot = 0, m.lay = len(m.p) < 1.9f, shots++;
      } else if (b_ && m.cross > .5f) {
        m.side = -m.side, m.cross = 0;
        const vec2 s = len(w) > .2f ? norm(w) : m.r() * m.side;
        m.v = m.v * .4f + s * 4.2f;
        snd.play(SX_STEP, .3f, 0, 1.3f);
        if (len(o.p - m.p) < 1.8f && r.chance(lerp(.8f, .25f, o.skill))) o.slow = .55f;  // he went for it
      }
    } else {
      if (own == 1) face = lerpAng(atan2f(o.p.y - m.p.y, o.p.x - m.p.x), face, hard ? .7f : 0);
      if (hit && m.y <= 0) m.vy = 2.95f, m.y = .001f, snd.play(SX_PUSH, .2f, 0, 1.3f);
      if (b_ && own == 1 && m.reach > .7f) steal(0);
    }
    lateT -= dt;
    rise(0, dt);
    m.go(want, m.slow > 0 ? 7 : own == 0 ? 15 : 18, face, dt);
    if (over_ < 0) brain(1, dt);
    else o.go({0, 0}, 12, o.yaw, dt);
    apart();
    tail(m, dt), tail(o, dt);
    ball(dt);
    put();
    if (over_ < 0 && (score[0] > 10 || score[1] > 10)) over_ = 0;
    if (over_ >= 0 && (over_ += dt) > 1.8f) {
      over_ = -1e9f;
      sports.settle(HOOPS, ladder(), foe, score[0] > score[1], fmt("%d : %d", score[0], score[1]), "THE MILK CRATE CUP");
      gone();
    }
    if (in.hit[K_ENTER] && over_ == -1) {
      if (sports.pot) gDash.talk(ladder()[(size_t)foe].who, "Leaving with the game on? Then I keep what's in the hat.");
      sports.pot = 0;
      gone();
    }
  }
  float late = 0, lateT = 0;
  void gone() {
    sports.away([this] { if (match) leave(), sports.end(hero.p, hero.yaw); });
  }
  void leave() override {
    match = false, court = nullptr;
    man[1].look = -1;
  }

  // ---- how they look ----
  Skel skel(int i, const Look &L) const {
    const Man &m = man[i];
    const vec3 g = world(m.p), o{0, 0, 0};
    BodyIn in = m.stand(L, o);
    const vec3 F = yawDir(m.yaw), U{0, 1, 0}, R_ = cross(F, U);
    const auto mine = [&](vec3 q) { return vec3{q.x - m.p.x, (q.y - m.y) / L.scale, q.z - m.p.y}; };  // from his feet
    if (own == i) {
      const vec3 q = mine(b);
      if (m.shot >= 0) {
        const float u = smooth(.12f, .38f, m.shot), g_ = smooth(0, .15f, m.shot);
        in.spine = norm(in.spine + F * (.10f * (1 - u)));
        reachTo(in, 1, q - U * lerp(.04f, .10f, u) - F * lerp(.02f, .08f, u) + R_ * lerp(.12f, .02f, u), -U * .6f + R_ * lerp(.8f, .35f, u) + F * .5f * u, g_, norm(F * .6f + U * .8f * u - R_ * (1 - u)) * .07f);
        reachTo(in, 0, q - R_ * .13f - U * .02f, -U * .7f - R_ * .7f, g_, R_ * .07f);
        in.look = norm(lerp(F, norm(vec3{-m.p.x, 1.5f, -m.p.y}), .8f));
      } else {
        const bool turnOver = m.cross < .34f;
        const int h = m.side > 0;
        const float s = h ? 1.f : -1.f, top = std::max(q.y + .125f, .86f);
        in.spine = norm(in.spine + F * .16f + R_ * (.05f * s));
        reachTo(in, h, vec3{q.x, top, q.z} - F * .05f, -U * .35f + R_ * (s * .8f) - F * .5f, turnOver ? smooth(.12f, .34f, m.cross) : 1, vec3{0, -.075f, 0});
        const vec3 guard = in.pelvis + F * .30f + U * .22f - R_ * (s * .26f);
        reachTo(in, !h, guard, -U * .6f - R_ * (s * .8f), .75f);
        in.look = norm(F + U * -.02f);
      }
    } else {
      const float follow = smooth(.62f, .30f, m.after) * (m.y > 0 || m.after < .35f);
      if (follow > .01f) {  // the wrist stays bent after the ball has left it
        const vec3 sh = shoulderAt(in, 1);
        reachTo(in, 1, sh + F * .30f + U * .42f, F * .3f - U * .5f + R_ * .5f, follow, norm(F * .5f - U) * .07f);
        in.look = norm(F + U * .3f);
      }
      if (m.arms > .02f && follow < .2f)
        for (int q = 0; q < 2; q++) reachTo(in, q, shoulderAt(in, q) + U * .48f + F * .14f + R_ * (q ? .05f : -.05f), F * .4f + R_ * (q ? .8f : -.8f), m.arms, F * .07f);
      else if (match && own == 1 - i) {  // hands out in front of him
        const float k = m.reach < .34f ? sinf(PI * m.reach / .34f) : 0;
        for (int q = 0; q < 2; q++) {
          const float s = q ? 1.f : -1.f;
          vec3 h = in.pelvis + F * .34f + U * (.30f + .06f * sinf(gTime * 3 + q * 2)) + R_ * (s * .40f);
          if (q && k > 0) h = lerp(h, in.pelvis + F * .52f + U * .02f + R_ * .05f, k);
          reachTo(in, q, h, -U * .7f + R_ * (s * .6f) - F * .3f, .9f, norm(F - R_ * (s * .4f)) * .07f);
        }
      }
    }
    Skel k = sized(solveBody(in), o, L.scale);
    clearArms(k, L);
    const float a = atan2f(X.m[2], X.m[0]);
    const quat q = qaxis({0, 1, 0}, -a);
    for (vec3 &j : k.j) j = g + qrot(q, j) + vec3{0, m.y, 0};
    return k;
  }
  Skel body() const override { return court ? skel(0, player.look) : player.sk; }
  void frame(SportFrame &f) override {
    if (!court) return;
    if (match) f.man[0].look = -1, f.man[0].kit = 0, f.man[0].sk = skel(0, player.look);
    SportMan &q = f.man[match ? 1 : 0];
    q.look = man[1].look, q.kit = 0, q.sk = skel(1, sports.looks[man[1].look]);
    f.n = match ? 2 : 1;
    f.ball = 2, f.p = world({b.x, b.z}, b.y), f.turn = wrapPi(turn), f.up = norm(xdir(X, {.3f, .2f, 1}));
  }
  vec3 eye, at;
  bool view(View &v, float, float, int mode, const Snap &s) override {
    const float D = mode == 1 ? 7.2f : mode == 2 ? 3.6f : 5.0f, H = mode == 1 ? 3.9f : mode == 2 ? 2.3f : 2.9f, dt = sports.since(s);
    const vec2 q = Grounds::into(X, s.pos);
    const vec3 e{q.x + D, H, q.y * .75f}, a{std::min(q.x - 1.6f, lerp(q.x, 0, .55f)), 1.75f, q.y * .45f + b.z * .1f};
    if (sports.viewT < .1f || len(e - eye) > 9) eye = e, at = a;
    eye = damp(eye, e, 5, dt), at = damp(at, a, 6, dt);
    v = View();
    v.eye = xform(X, eye), v.at = xform(X, at), v.fov = 1.05f, v.keep = hero.p;
    v.eye.y = std::max(v.eye.y, s.pos.y + 1.2f);
    return true;
  }
  void show() override {
    Sports::board("YOU", fmt("%d", score[0]), fmt("%d", score[1]), ladder()[(size_t)foe].who, own == 0 && !clear ? "Take it back past the arc" : sports.pot ? "To eleven, $" + commas(sports.pot * 2) + " in the hat" : "To eleven");
    const Man &m = man[0];
    if (own == 0 && m.shot >= 0) {
      const float w = std::max(.02f, (.035f + .010f * std::max(0.f, 5 - len(m.p)) - .012f * std::max(0.f, len(m.p) - 5)) * (1 - .6f * cover(0))) / (UP + .2f);
      Sports::power(m.shot / (UP + .2f), UP / (UP + .2f) - w, UP / (UP + .2f) + w, "LET GO AT THE TOP");
    } else if (lateT > 0)
      ink.text(FN_CAPS, 17, ink.W * .5f, ink.H - 128, Ink::C(fabsf(late) < .045f ? 0x7af08a : 0xf5c22a, sat(lateT * 2)), fabsf(late) < .045f ? "CLEAN" : late < 0 ? "EARLY" : "LATE", 0);
  }
  std::vector<KeyRow> keys() const override {
    if (own == 0) return {{"W A S D", "Move"}, {"SPACE", "Hold, let go: shoot"}, {"E", "Switch hands"}, {"SHIFT", "Sprint"}, {"F", "Go home"}};
    return {{"W A S D", "Move"}, {"SPACE", "Jump, block"}, {"E", "Reach for the ball"}, {"SHIFT", "Sprint"}, {"F", "Go home"}};
  }
};
static Hoops hoops;
