// ============================================================================
//  TENNIS, a part of 11i. SPORTS
//     On the courts the pack knows, measured on aerial photos. A tie-break to
//     seven, two points ahead. The ball flies, dips and jumps by its spin; a
//     stroke is good when the racket meets it well before the body, and where
//     the keys point at that moment is where it goes. He is always at -x.
//     Under the domes at the university all year, from seven to eleven.
// ============================================================================

struct Tennis : Sport {
  static constexpr float L = 11.885f, W_ = 4.115f, BOX = 6.4f, BR = .033f, SWING = .17f;
  static float net(float z) { return lerp(.914f, 1.07f, sat(fabsf(z) / 6)); }
  struct Man : Runner {
    float swing = -1, meet = .17f, skill = .5f, late = 0, wait = 0, slow = 0;  // swing: seconds since it began, meet: when it is to meet the ball
    vec3 at;                                                                    // where, in the frame of the court
    float side = 1;                                                             // 1 forehand
    bool serve = false, hits = false;
    vec2 aim;
    vec3 head, face;  // the racket: middle of its strings, and where they look
  };
  Man man[2];
  mat4 X;
  int court = -1, foe = 0;
  bool match = false, here = false;
  vec3 b, bv;
  float spin = 0;  // turns forward, rad/s over 100
  enum { DEAD, TOSS, PLAY } st = DEAD;
  float t = 0, wait = 0, over_ = -1;
  int by = 0, bounces = 0, server = 0, faults = 0, score[2] = {0, 0}, rally = 0;
  bool fresh = false;  // a serve that has not come down yet
  Rng r{(uint32_t)time(nullptr) * 3u + 1};
  int sort() const override { return TENNIS; }
  const std::vector<Rival> *rivals() const override { return &ladder(); }
  const char *where() const override { return gEnv.season != Env::WINTER ? "Pick a court." : "Under the white domes at Western, it is warm in there."; }
  bool season() const override { return gEnv.season != Env::WINTER || !Grounds::domes().empty(); }
  static const std::vector<Rival> &ladder() {
    static const std::vector<Rival> all = {
        {"HELEN", "I play at seventy-one so I can still play at eighty. Your serve?", "Lovely. Same time tomorrow?", "You run too much, dear. I just stand where it lands.", .12f, 211, true},
        {"OMAR", "I learned on a wall. The wall never missed either.", "Better than the wall!", "Back to the wall with you.", .4f, 222, false},
        {"NICOLE", "I string rackets all day. Let's see what you do with one.", "Your strings are dead and you still won. Annoying.", "Bend your knees. And buy new strings.", .65f, 233, true},
        {"STEFAN", "Quarter-finals in Sarnia, twice. Warm up?", "Next week. I bring new balls.", "It was the wind. For you, I mean.", .9f, 244, false}};
    return all;
  }
  static bool privat(vec2 p) {  // clubs with members, and two gardens
    static const vec3 no[] = {{-7245, 80, 1165}, {-481, 25, -2627}, {-209, 25, -2752}, {-3555, 60, 9710}};
    for (auto &q : no)
      if (len(p - vec2{q.x, q.z}) < q.y) return true;
    return false;
  }
  struct Court {
    vec2 p;
    float yaw;
    const Grounds::Dome *dome;
    float off;  // from the middle of the dome, along it
    float floor() const { return (dome ? dome->X.m[13] : gTown.lift(p.x, p.y) + CURB) + .03f; }
    bool open() const { return dome ? gEnv.hour >= 7 && gEnv.hour < 23 : Tennis::open(); }
  };
  static const std::vector<Court> &courts() {
    static const std::vector<Court> all = [] {
      std::vector<Court> v;
      for (size_t i = 0; i < gTown.thing.size(); i++) {
        const TownLook &k = gTown.looks[gTown.thing[i].look];
        if (k.is("type", "court") && !k.is("sport", "pickleball") && !privat(gTown.thing[i].p)) v.push_back({gTown.thing[i].p, gTown.thing[i].yaw, nullptr, 0});
      }
      for (auto &d : Grounds::domes())
        for (float x : {-14.f, 0.f, 14.f}) {
          const vec3 q = xform(d.X, {x, 0, 0});
          v.push_back({{q.x, q.z}, d.yaw + PI * .5f, &d, x});
        }
      return v;
    }();
    return all;
  }
  const Grounds::Dome *roof() const { return court >= 0 ? courts()[(size_t)court].dome : nullptr; }
  void skin() {  // the ball against the dome
    const Grounds::Dome *d = roof();
    if (!d || st == TOSS) return;
    const float off = courts()[(size_t)court].off;
    const vec2 q{off - b.z, b.x};
    if (b.y < d->high(q) - .2f && d->rho(q) < .985f) return;
    const float e = .1f;  // which way it slopes
    vec3 n{d->high({q.x, q.y + e}) - d->high({q.x, q.y - e}), 2 * e, d->high({q.x - e, q.y}) - d->high({q.x + e, q.y})};
    n = norm(vec3{-n.x, n.y, -n.z}) * -1.f;  // in
    if (const float v = dot(bv, n); v < 0) bv = (bv - n * (1.5f * v)) * .5f, snd.at(SX_THUD, world(b), .2f, 1.4f);
    for (int k = 0; k < 40; k++) {
      const vec2 w{off - b.z, b.x};
      if (b.y < d->high(w) - .2f && d->rho(w) < .985f) break;
      b.x *= .99f, b.z = off - (off - b.z) * .99f, b.y = std::max(BR, b.y - .03f);
    }
    if (st == PLAY) bounces ? point(by, "Off the wall") : point(1 - by, "Into the roof");
  }
  vec3 world(vec3 q) const { return onGround(X, {q.x, q.z}, q.y); }
  static bool open() { return gEnv.hour >= 7 && gEnv.hour < 22 && gEnv.rain < .1f && gEnv.snow < .3f && gEnv.season != Env::WINTER; }

  // ---- the ball ----
  static void fly(vec3 &p, vec3 &v, float spin, float dt) {
    const float s = len(v);
    v -= v * (.0165f * s * dt);
    v.y -= (9.8f + .30f * spin * len(flat(v))) * dt;  // topspin pulls it down, a slice carries it
    p += v * dt;
  }
  static bool jump(vec3 &p, vec3 &v, float &spin) {
    if (p.y > BR || v.y > 0) return false;
    p.y = BR;
    v.y = -v.y * (spin < 0 ? .62f : .75f);
    const float s = len(flat(v)), k = (.70f + .16f * clampf(spin, -1, 1));
    if (s > 0) v.x *= k, v.z *= k;
    spin *= .4f;
    return true;
  }
  // The speed upwards that takes a ball from p, at v over the ground, down at a certain distance.
  static vec3 launch(vec3 p, vec2 to, float v, float spin) {
    const vec2 d = to - vec2{p.x, p.z}, u = norm(d);
    const float far_ = len(d);
    float lo = -v * .6f, hi = v * 1.1f;
    for (int k = 0; k < 16; k++) {
      const float up = (lo + hi) * .5f;
      vec3 q = p, w{u.x * v, up, u.y * v};
      for (int i = 0; i < 260 && (q.y > BR || w.y > 0); i++) fly(q, w, spin, 1 / 80.f);
      len(vec2{q.x - p.x, q.z - p.z}) < far_ ? lo = up : hi = up;
    }
    return {u.x * v, (lo + hi) * .5f, u.y * v};
  }
  static float overNet(vec3 p, vec3 v, float spin) {  // by how much it clears it, below 0: into it
    for (int i = 0; i < 400; i++) {
      const vec3 was = p;
      fly(p, v, spin, 1 / 120.f);
      if ((was.x < 0) != (p.x < 0)) return p.y - net(p.z) - BR;
    }
    return 9;
  }
  void strike(int i, vec2 to, float v, float sp) {
    vec3 w = launch(b, to, v, sp);
    for (int k = 0; k < 12 && overNet(b, w, sp) < .12f; k++) v *= .93f, w = launch(b, to, v, sp);  // softer and higher rather than into the net
    bv = w, spin = sp;
    by = i, bounces = 0, rally++;
    snd.at(SX_POP, world(b), sat(.35f + v * .012f), 1.15f - .008f * v);
    man[i].hits = false;
  }
  void point(int k, const char *why) {
    if (st == DEAD && wait < 90) return;
    if (!match) {
      st = DEAD, wait = 1.6f;
      return;
    }
    score[k]++;
    st = DEAD, wait = 2.0f, faults = 0;
    gDash.hint(std::string(why) + (k ? ". Point for " + std::string(ladder()[(size_t)foe].who) : rally > 7 ? ". Your point, what a rally" : ". Your point"), 1.9f);
    if (k == 0) snd.play(SX_CHECKPOINT, .3f);
    const int sum = score[0] + score[1];
    server = ((sum + 1) / 2) & 1 ? 1 - first : first;
    if (std::max(score[0], score[1]) >= 7 && abs(score[0] - score[1]) > 1) over_ = 0;
  }
  int first = 0;
  void fault(const char *why) {
    if (++faults > 1) return point(1 - server, "Double fault");
    st = DEAD, wait = 1.2f;
    if (match) gDash.hint(std::string(why) + ". Second serve", 1.6f);
  }
  void ball(float dt) {
    if (st != PLAY && !(st == DEAD && b.y > -5)) return;
    const vec3 was = b;
    fly(b, bv, spin, dt);
    if ((was.x < 0) != (b.x < 0) && b.y < net(b.z) + BR && fabsf(b.z) < 6.4f) {
      b.x = was.x < 0 ? -.05f : .05f;
      snd.at(SX_FLUTTER, world(b), .4f, .9f);
      const bool cord = b.y > net(b.z) - .035f;
      if (cord) b.x = -b.x, bv = bv * .35f, bv.y = .9f;
      else {
        bv = {-bv.x * .10f, bv.y * .1f, bv.z * .1f};
        if (st == PLAY) fresh ? fault("Into the net") : point(1 - by, "Into the net");
      }
    }
    if (jump(b, bv, spin)) {
      if (len(bv) > 1) snd.at(SX_THUD, world(b), sat(len(bv) / 24) * .5f, 2.9f);
      if (st != PLAY) return;
      const int s = b.x < 0 ? 0 : 1;
      if (++bounces > 1) return point(by, "Two bounces");
      const bool in = s != by && fabsf(b.x) < L + .06f && fabsf(b.z) < W_ + .06f;
      if (fresh) {
        const int odd = (score[0] + score[1]) & 1;
        const float d = (server ? -1.f : 1.f);  // from the right hand side first, across
        const float box = (odd ? 1.f : -1.f) * d;
        if (!in || fabsf(b.x) > BOX + .05f || b.z * box < -.05f) return fault("Out");
        fresh = false;
        return;
      }
      if (!in) point(1 - by, s == by ? "It never got over" : "Out");
    }
    if (len(vec2{b.x, b.z}) > 26 && st == PLAY) bounces ? point(by, "Out of reach") : point(1 - by, "Out");
    if (roof()) return skin();
    for (float e : {-1.f, 1.f})  // the fence behind
      if (b.x * e > L + 5.6f && bv.x * e > 0) b.x = e * (L + 5.6f), bv.x *= -.15f, bv.z *= .4f, snd.at(SX_CLANK, world(b), .15f, 1.6f);
  }

  // ---- strokes ----
  // When the ball will be before him, and where. Below 0: never.
  float comes(const Man &m, float dir, vec3 *at = nullptr, float most = .5f, float ahead = .42f) const {
    vec3 p = b, v = bv;
    float s = spin;
    const float plane = m.p.x + dir * ahead;
    if ((p.x - plane) * dir < 0) {
      if (at) *at = p;
      return (p.x - plane) * dir > -.55f ? 0 : -1;
    }
    for (float k = 0; k < most; k += 1 / 120.f) {
      fly(p, v, s, 1 / 120.f), jump(p, v, s);
      if ((p.x - plane) * dir <= 0) {
        if (at) *at = p;
        return k;
      }
    }
    return -1;
  }
  void begin(int i, vec3 at, float in) {
    Man &m = man[i];
    m.swing = 0, m.meet = std::max(.05f, in), m.at = at, m.hits = true, m.serve = false;
    const float z = (at.z - m.p.y) * (i ? -1.f : 1.f);  // to his right
    m.side = z > -.12f ? 1 : -1;
  }
  void hit(int i) {  // the racket is where the ball should be
    Man &m = man[i];
    const float dir = i ? -1.f : 1.f;
    const vec3 d = b - vec3{m.p.x + dir * .42f, 0, m.p.y};
    m.hits = false;
    if (fabsf(d.z) > 1.35f || b.y > 2.55f || fabsf(d.x) > .95f || st != PLAY || by == i || (fresh && bounces == 0)) {
      if (i == 0 && match && st == PLAY && by == 1 && len(d) < 3) gDash.hint(b.x < m.p.x ? "Too late" : "Not near enough", 1.2f);
      return;
    }
    const float reach = sat((fabsf(d.z) - .75f) / .6f), low = sat((.45f - b.y) / .4f), jam = sat((.28f - fabsf(d.z)) / .28f);
    if (i == 0) {
      const float e = m.meet - SWING;  // above 0: swung early
      errT = 1.2f, err = e;
      const float off = sat((fabsf(e) - .035f) / .13f), clean = 1 - off;
      vec2 to{lerp(8.3f, 10.4f, sat(m.aim.y)) - 5.2f * sat(-m.aim.y), m.aim.x * 3.2f};
      to.y += clampf(e, -.14f, .14f) * -9.f * m.side;  // early pulls it across, late pushes it down the line
      to.y += r.r(-1, 1) * (.25f + 1.1f * reach + .9f * off + .5f * jam), to.x += r.r(-1, 1) * (.3f + 1.2f * reach + 1.6f * off + .8f * low);
      const float v = (m.aim.y < -.3f ? 12.f : lerp(16.f, 25.f, clean)) * (1 - .22f * reach - .15f * low - .15f * jam);
      return strike(0, to, v, m.aim.y < -.3f ? -.6f : .55f);
    }
    const float k = m.skill, wild = lerp(3.5f, .45f, k) * (1 + 1.3f * reach + .6f * low);
    const float away = man[0].p.y > .4f ? -1.f : man[0].p.y < -.4f ? 1.f : r.chance(.5f) ? 1.f : -1.f;
    vec2 to{-lerp(6.8f, 9.6f, k), away * lerp(.6f, 3.0f, k * r.r(.5f, 1.f))};
    if (k > .5f && r.chance(.10f)) to.x = -3.2f;
    to.x += r.r(-1, 1) * wild * 1.1f, to.y += r.r(-1, 1) * wild;
    strike(1, to, lerp(13.f, 23.5f, k) * (1 - .25f * reach) * r.r(.9f, 1.05f) * (to.x > -4 ? .6f : 1), lerp(.15f, .6f, k));
  }
  void serveBall(int i, float e, float x) {  // e: seconds off the right moment
    const int odd = (score[0] + score[1]) & 1;
    const float dir = i ? -1.f : 1.f, box = (odd ? 1.f : -1.f) * dir, k = i ? man[1].skill : 0;
    const float off = i ? r.r(-1, 1) * lerp(.15f, .055f, k) : e, sec = faults ? .82f : 1;
    vec2 to{dir * (BOX - lerp(1.2f, .7f, sat(1 - fabsf(off) * 8))), box * (i ? r.chance(.5f) ? 3.3f : 1.0f : 2.05f) + (i ? 0 : clampf(x * 1.45f, -1.6f, 1.6f))};
    to.x += dir * (off * 11 + r.r(-.35f, .35f)), to.y += r.r(-1, 1) * (.25f + 3 * fabsf(off));
    const float v = (i ? lerp(17.f, 33.f, k) : lerp(33.f, 21.f, sat(fabsf(e) * 7))) * sec;
    st = PLAY, fresh = true, rally = 0;
    strike(i, to, v, .35f);
  }
  void moveSwing(int i, float dt) {
    Man &m = man[i];
    if (m.foot) snd.at(SX_STEP, world({m.p.x, 0, m.p.y}), .10f + .03f * len(m.v), 1.15f);
    if (m.swing < 0) return;
    const float was = m.swing;
    m.swing += dt;
    if (m.serve) {
      if (was < m.meet && m.swing >= m.meet) serveBall(i, m.late, m.aim.x), m.hits = false;
    } else if (m.hits && was < m.meet && m.swing >= m.meet) hit(i);
    if (m.swing > m.meet + .42f) m.swing = -1;
  }

  // ---- between the points ----
  vec2 place(int i) const {  // where he stands to begin
    const int odd = (score[0] + score[1]) & 1;
    const float dir = i ? -1.f : 1.f, right = (odd ? -1.f : 1.f) * dir;  // z of his own right hand side
    return i == server ? vec2{-dir * (L + .25f), right * .9f} : vec2{-dir * (L + .4f), right * 2.6f};
  }
  void ready(float dt) {
    if (st != DEAD) return;
    if ((wait -= dt) > 0) return;
    if (!match) {  // he knocks it about against nobody: a serve now and then
      st = TOSS, server = 1, t = 0, faults = 0;
      man[1].wait = .8f;
      return;
    }
    for (int i = 0; i < 2; i++)
      if (len(man[i].p - place(i)) > .5f) return;
    st = TOSS, t = -1, man[1].wait = 1.1f;
    b = held(server), bv = {0, 0, 0}, spin = 0;
  }
  vec3 held(int i) const {  // in the left hand, before the toss
    const float dir = i ? -1.f : 1.f;
    return {man[i].p.x + dir * .42f, 1.05f, man[i].p.y - dir * .12f};
  }
  void toss(int i, float dt) {
    if (t < 0) {
      b = held(i);
      return;
    }
    t += dt;
    if (man[i].swing < 0 || man[i].swing < man[i].meet) {
      const float dir = i ? -1.f : 1.f;
      b.y = 1.55f + 5.05f * t - 4.9f * t * t, b.x = man[i].p.x + dir * (.42f + .10f * t), b.z = man[i].p.y + dir * .10f * t, bv = {0, 0, 0};
      if (b.y < 1.0f) st = DEAD, wait = .6f, t = -1;  // let it drop, nothing lost
    }
  }
  static constexpr float TOP = .60f;  // when a tossed ball hangs where a stretched arm meets it

  void rival(float dt) {
    Man &m = man[1];
    const float k = m.skill, top = lerp(2.4f, 6.0f, k);
    vec2 want{0, 0};
    if (over_ >= 0) return m.go({0, 0}, 12, PI, dt);
    if (st == TOSS && server == 1) {
      if ((m.wait -= dt) < 0 && t < 0) t = 0;
      if (t > TOP - .17f && m.swing < 0) m.swing = 0, m.meet = .17f, m.serve = true, m.late = 0;
    } else if (st != PLAY || (by == 1)) {
      const vec2 to = st == PLAY ? vec2{L + .5f, clampf(-b.z * .15f, -1, 1)} : place(1), e = to - m.p;
      const float l = len(e);
      want = l > .12f ? e * (std::min(st == PLAY ? top * .7f : 2.6f, l * 4) / l) : vec2{0, 0};
      m.wait = lerp(.55f, .10f, k);
    } else if ((m.wait -= dt) < 0) {
      vec3 p = b, v = bv, best{};
      float s = spin, at = 0, bd = 1e9f;
      int n = bounces;
      for (float q = 0; q < 2.6f; q += 1 / 60.f) {  // where to meet it: after the first bounce, on its way down
        fly(p, v, s, 1 / 60.f);
        if (jump(p, v, s) && ++n > 1) break;
        if (p.x < .8f || (n < 1 && (fresh || p.y > 1.7f || p.x > 4.2f))) continue;
        const float d = len(vec2{p.x + .42f, p.z - .7f} - m.p) / (top * .8f) + .12f - q, c = (d > 0 ? 12 * d : std::max(d, -.15f) * 2) + fabsf(p.y - .95f) + (n < 1 ? .6f : 0);
        if (c < bd) bd = c, best = p, at = q;
      }
      if (bd < 1e8f) {
        const float side = best.z - m.p.y < .15f ? 1.f : -1.f;  // his right is -z
        const vec2 e = vec2{best.x + .42f, best.z + side * .68f} - m.p;
        const float l = len(e);
        want = l > .05f ? e * (std::min(top, l * 7) / l) : vec2{0, 0};
        (void)at;
      }
      vec3 q;
      const float in = comes(m, -1, &q, .2f);
      if (in >= 0 && in <= SWING && m.swing < 0 && fabsf(q.z - m.p.y) < 1.35f && q.y < 2.4f && (bounces || q.x < 5) && !(fresh && !bounces)) begin(1, q, in);
    }
    const bool set = m.swing >= 0 && !m.serve && m.swing < m.meet;
    if (set) want = {want.x * .2f, clampf((m.at.z + m.side * .68f - m.p.y) * 7, -4.f, 4.f)};  // the last step
    else if (m.swing >= 0) want = want * .35f;
    m.go(want, set ? 28 : lerp(10.f, 17.f, k), PI, dt);
    if (roof()) m.p.x = std::min(m.p.x, L + 2.9f), m.p.y = clampf(m.p.y, -6.4f, 6.4f);
  }
  void idle(float dt) override {
    here = false;
    int n = -1;
    float best = 55;
    const vec2 me{hero.p.x, hero.p.z};
    const Grounds::Dome *in = Grounds::domeAt(hero.p);
    for (size_t i = 0; i < courts().size(); i++)
      if (const Court &c = courts()[i]; c.dome == in && (in || c.open() || gEnv.season == Env::WINTER))
        if (const float d = len(me - c.p); d < best) best = d, n = (int)i;
    foe = sports.facing(TENNIS, ladder());
    if (n < 0 || !courts()[(size_t)n].open()) {
      if (n >= 0 && best < 12 && Sports::free())
        gDash.hint(in ? "Lights on, nobody here. They play from 7 in the morning until 11 at night" : Grounds::domes().empty() ? "The nets are up, the players are not. Come back in spring" : "Too cold. They play under the white domes at Western, 7 to 11", .2f);
      court = -1;
      return;
    }
    if (n != court || man[1].look < 0) {
      if (court >= 0 && man[1].look >= 0 && best > 9 && courts()[(size_t)court].dome == in && len(me - courts()[(size_t)court].p) < (in ? 14 : 50)) n = court;  // he does not hop from court to court with every step
      court = n;
      const Court &q = courts()[(size_t)n];
      X = mAt({q.p.x, q.floor(), q.p.y}, q.yaw);
      if (man[1].look < 0) {
        const Rival &v = ladder()[(size_t)foe];
        Look l = Sports::person(v.seed, v.fem, true);
        l.topT = l.topT > 1 ? 6 : 0, l.open = false, l.shoeT = 0, l.shoe = rgb(0xeceae4), l.part = PART_RUNS;
        if (foe == 0) l.age = 1, l.hair = rgb(0xd8d4cc);
        man[1] = Man();
        man[1].look = sports.cast(outside(l)), man[1].skill = v.skill;
      }
      match = false, score[0] = score[1] = 0, server = 1, st = DEAD, wait = 1, b = {0, -9, 0};
      man[1].p = place(1), man[1].yaw = PI;
    }
    here = true, sports.busy = this;
    if (st == TOSS && server == 1) toss(1, dt);
    rival(dt), moveSwing(1, dt), ball(dt), ready(dt);
    if (st == PLAY && b.x < -L - 5) st = DEAD, wait = 2.5f;
    const vec2 q = Grounds::into(X, hero.p);
    if (!Sports::free() || fabsf(q.x) > L + 3 || fabsf(q.y) > 7.5f || fabsf(hero.p.y - X.m[13]) > 3) return;
    if (!Sports::alone() || !sports.ask(std::string("play ") + ladder()[(size_t)foe].who + ", a tie-break to seven")) return;
    places.dip([this] {
      if (hero.mode != PM_FOOT || court < 0) return sports.settleBack();
      match = true, over_ = -1, score[0] = score[1] = 0, faults = 0, first = server = 0, st = DEAD, wait = .8f, b = {0, -9, 0};
      man[0] = Man(), man[0].p = place(0);
      man[1].p = place(1), man[1].v = {0, 0}, man[1].swing = -1;
      sports.begin(this);
      put();
      gDash.talk(ladder()[(size_t)foe].who, ladder()[(size_t)foe].hello);
      gDash.hint("Your serve: [SPACE] throws it up, [SPACE] again hits it when it hangs. In a rally swing just before it reaches you, and hold a way to aim", 9);
    });
  }
  void put() {
    const Man &m = man[0];
    hero.p = onGround(X, m.p), hero.v = xdir(X, {m.v.x, 0, m.v.y}), hero.yaw = wrapPi(m.yaw + atan2f(X.m[2], X.m[0]));
  }
  float err = 0, errT = 0;
  vec3 spot;
  void play(const Input &in, float dt) override {
    Man &m = man[0];
    vec2 w{in.along(), in.across()};
    if (len(w) > 1) w = norm(w);
    const bool hard = in.down[K_MANUAL] && hero.stamina > .02f, hit_ = in.hit[K_OLLIE] || in.hit[K_FIRE] || in.hit[K_ACT];
    hero.stamina = clampf(hero.stamina + (hard && len(w) > .2f ? -dt / 13 : dt / 8), 0, 1);
    vec2 want = w * (hard ? 6.4f : 4.6f);
    if (over_ >= 0) want = {0, 0};
    else if (st == DEAD) {  // walks to his place by himself
      const vec2 e = place(0) - m.p;
      const float l = len(e);
      if (wait < .9f) want = l > .1f ? e * (std::min(4.6f, l * 4) / l) : vec2{0, 0};
    } else if (st == TOSS) {
      want = {0, server == 0 && t < 0 ? w.y * 1.2f : server ? w.y * 3 : 0};
      if (server == 0) {
        if (hit_ && t < 0) t = 0, snd.play(SX_CLICK, .15f, 0, 1.6f);
        else if (hit_ && m.swing < 0 && t > .15f) m.swing = 0, m.meet = .13f, m.serve = true, m.late = t + .13f - TOP, m.aim = {w.y, 0}, err = m.late, errT = 1.2f;
      }
    } else if (hit_ && m.swing < 0) {
      vec3 at;
      const float k = comes(m, 1, &at, .42f);
      m.aim = {w.y, w.x};
      if (by == 1 && k >= 0) begin(0, at, k);
      else begin(0, {m.p.x + .5f, .9f, m.p.y + .7f}, .17f), m.hits = false, snd.play(SX_SWING, .15f, 0, 1.4f);
    }
    if (m.swing >= 0 && !m.serve) {  // the last step to it is made for him
      const float z = m.at.z - m.p.y, off = z - m.side * .72f;
      want = m.swing < m.meet ? vec2{want.x * .25f, clampf(off * 6, -3.0f, 3.0f)} : want * .4f;
    }
    if (server == 0 && st == TOSS) m.p.y = clampf(m.p.y, std::min(place(0).y * 3.6f, place(0).y * .2f), std::max(place(0).y * 3.6f, place(0).y * .2f));
    m.go(want, 18, 0, dt);
    m.p.x = clampf(m.p.x, roof() ? -L - 1.9f : -L - 3.0f, -.6f), m.p.y = clampf(m.p.y, roof() ? -6.4f : -7.5f, roof() ? 6.4f : 7.5f);  // benches between the courts
    spot = {0, -1e3f, 0};
    if (st == PLAY && by == 1 && foe < 2 && over_ < 0) {  // against the easier ones a spot shows where it can be met
      vec3 p = b, v = bv;
      float s = spin;
      int n = bounces;
      for (float q = 0; q < 2.4f; q += 1 / 60.f) {
        fly(p, v, s, 1 / 60.f);
        if (jump(p, v, s) && ++n > 1) break;
        if (n == 1 && v.y < 0 && p.y < 1.15f && p.x < -.8f) {
          spot = world({p.x - .42f, 0, p.z - .7f});
          break;
        }
      }
    }
    errT -= dt;
    if (st == TOSS) toss(server, dt);
    rival(dt);
    moveSwing(0, dt), moveSwing(1, dt);
    ball(dt), ready(dt);
    for (Man &q : man) q.crouch = damp(q.crouch, st == PLAY ? .28f : .10f, 6, dt);
    put();
    if (over_ >= 0 && (over_ += dt) > 2.2f) {
      over_ = -1e9f;
      sports.settle(TENNIS, ladder(), foe, score[0] > score[1], fmt("%d : %d", score[0], score[1]), "THE JAM JAR CUP");
      gone();
    }
    if (in.hit[K_ENTER] && over_ == -1) {
      if (sports.pot) gDash.talk(ladder()[(size_t)foe].who, "Oh. Well. The hat is mine then.");
      sports.pot = 0;
      gone();
    }
  }
  void gone() {
    sports.away([this] { if (match) leave(), sports.end(hero.p, hero.yaw); });
  }
  void leave() override {
    match = false, court = -1, man[1].look = -1;
    if (hero.mode == PM_SPORT) hero.p.y += .1f;
  }

  // ---- how they look ----
  // The strings travel from behind him through the ball and over the other shoulder; the hand is where the handle ends.
  Skel skel(int i, const Look &l, vec3 *a = nullptr, vec3 *e = nullptr, vec3 *n = nullptr) const {
    const Man &m = man[i];
    const vec3 g = onGround(X, m.p), F = yawDir(m.yaw), U{0, 1, 0}, R_ = cross(F, U);
    BodyIn in = m.stand(l, {0, 0, 0});
    const auto own = [&](vec3 q) { return vec3{q.x - m.p.x, q.y, q.z - m.p.y} / l.scale; };
    vec3 head = in.pelvis + F * .52f + U * .30f - R_ * .10f, up = norm(F * .35f + U * .75f - R_ * .55f), face = R_;  // waiting: before him, up
    bool both = true;
    float k = 1, tw = 0;
    if (m.swing >= 0 && m.serve) {
      const float u = m.swing / m.meet;
      const vec3 sh = shoulderAt(in, 1), at = own({m.p.x, 0, m.p.y}) + F * .50f + U * 2.62f + R_ * .12f;
      const vec3 back = sh - F * .42f + U * .10f + R_ * .10f, down = in.pelvis + F * .55f - U * .25f - R_ * .45f;
      head = u < 1 ? lerp(back, at, smooth(.25f, 1, u)) + U * (.10f * sinf(PI * sat(u))) : lerp(at, down, smooth(1, 2.6f, u)) + F * (.32f * sinf(PI * sat((u - 1) / 1.6f)));
      up = u < 1 ? norm(lerp(-U * .7f - F * .3f, U + F * .15f, smooth(.3f, 1, u))) : norm(lerp(U + F * .15f, F * .5f - U * .8f - R_ * .4f, smooth(1, 2.3f, u)));
      face = F, both = false, tw = lerp(-.7f, .5f, smooth(.2f, 1.6f, u));
    } else if (m.swing >= 0) {
      const float u = m.swing / m.meet, s = m.side;
      const vec3 at = own(m.at);
      const vec3 back = in.pelvis - F * .55f + R_ * (s * .75f) + U * .25f, end_ = in.pelvis + F * .30f - R_ * (s * .42f) + U * .78f;
      const float q = smooth(0, 1, u);
      if (u < 1) head = lerp(back, at, q * q) - U * (.14f * sinf(PI * q)) + R_ * (s * .10f * sinf(PI * q));
      else head = lerp(at, end_, smooth(1, 3.0f, u)) + F * (.42f * sinf(PI * sat((u - 1) / 2)));
      up = norm(u < 1 ? lerp(-F * .5f + R_ * s * .8f + U * .25f, R_ * s + U * .05f - F * .1f, q) : lerp(R_ * s + U * .05f, -F * .3f + U * .8f - R_ * (s * .5f), smooth(1, 2.8f, u)));
      face = F, both = s < 0, tw = s * lerp(-.75f, .65f, smooth(.1f, 2.2f, u));
      k = 1;
    } else if (st == TOSS && server == i) {
      const float u = t < 0 ? 0 : smooth(0, .42f, t);
      head = lerp(in.pelvis + F * .50f + U * .20f + R_ * .15f, shoulderAt(in, 1) - F * .30f + U * .50f + R_ * .22f, u);
      up = norm(lerp(F * .8f + U * .4f, U - F * .3f, u)), face = F, both = false, tw = -.6f * u;
    }
    in.shR = norm(projPlane(R_ * cosf(tw) + F * sinf(tw), in.spine)), in.hipR = norm(R_ * cosf(tw * .5f) + F * sinf(tw * .5f));
    const vec3 sr = shoulderAt(in, 1);
    vec3 hand = head - up * GRIP;
    if (const vec3 d = hand - sr; len(d) > .50f) hand = sr + norm(d) * .50f;  // the arm is as long as it is
    reachTo(in, 1, hand - up * .02f, -U * .7f + R_ * .5f - F * .3f, k);
    gripAlong(in, 1, up);
    if (both) {
      reachTo(in, 0, hand + up * .10f, -U * .7f - R_ * .7f, k);
      gripAlong(in, 0, up);
    } else if (st == TOSS && server == i && m.swing < 0) {
      const vec3 q = own(b);
      const float u = t < 0 ? 0 : smooth(0, .22f, t);
      reachTo(in, 0, t < .10f ? q - U * .08f : shoulderAt(in, 0) + F * .24f + U * lerp(.0f, .46f, u), -U + -R_ * .4f, 1, U * .07f);
      in.look = norm(q - (in.pelvis + in.spine * .6f));
    } else
      reachTo(in, 0, in.pelvis + F * .34f + U * .34f - R_ * .34f, -U * .7f - R_ * .7f, .8f);
    if (st == PLAY || m.swing >= 0) {
      const vec3 d = norm(own(b) - (in.pelvis + in.spine * .6f));
      in.look = norm(lerp(F, d, .7f * sat(dot(d, F) * 2)));
    }
    Skel s = sized(solveBody(in), {0, 0, 0}, l.scale);
    const quat q = qaxis({0, 1, 0}, -atan2f(X.m[2], X.m[0]));
    if (a) {
      const vec3 h = Sports::grip(s, 1);
      *a = g + qrot(q, h), *e = g + qrot(q, h + up * GRIP), *n = qrot(q, norm(projPlane(face, up)));
    }
    for (vec3 &j : s.j) j = g + qrot(q, j);
    return s;
  }
  static constexpr float GRIP = .50f;
  Skel body() const override { return court >= 0 ? skel(0, player.look) : player.sk; }
  void frame(SportFrame &f) override {
    if (court < 0) return;
    f.n = 0;
    for (int i = match ? 0 : 1; i < 2; i++) {
      SportMan &q = f.man[f.n++];
      q.look = i ? man[1].look : -1, q.kit = SportMan::RACKET;
      q.sk = skel(i, i ? sports.looks[man[1].look] : player.look, &q.a, &q.b, &q.n);
    }
    if (b.y > -1) f.ball = 3, f.p = world(b);
    if (match) f.spot = spot;
  }
  static void draw(MB &m, const SportMan &q, float d) {
    if (!(q.kit & SportMan::RACKET)) return;
    const vec3 u = norm(q.b - q.a), n = norm(projPlane(q.n, u)), s = cross(u, n);
    m.X = ::frame(u, n, s, q.a);
    m.st = S(0x1c1d21, M_RUBBER, .7f);
    m.cyl({-.09f, 0, 0}, {.09f, 0, 0}, .016f, .015f, 8);
    m.st = S(0x9a2a24, M_PLAIN, .35f);
    m.cyl({.09f, 0, 0}, {.24f, 0, 0}, .010f, .010f, 7, false);
    const float A = .172f, B = .130f, c = GRIP;
    for (float z : {-1.f, 1.f}) m.cyl({.24f, 0, 0}, {c - A * .80f, 0, z * B * .60f}, .008f, .008f, 6, false);
    vec3 was{c + A, 0, 0};
    for (int i = 1; i <= 24; i++) {
      const float t = TAU * i / 24;
      const vec3 p{c + A * cosf(t), 0, B * sinf(t)};
      m.cyl(was, p, .0085f, .0085f, 5, false);
      was = p;
    }
    if (d < 22) {
      m.st = S(0xd8d8d0, M_PLAIN, .5f);
      for (int i = -6; i <= 6; i++) {
        const float x = i * A / 7, z = B * sqrtf(1 - (x / A) * (x / A));
        m.bbox({c + x - .0009f, -.0009f, -z}, {c + x + .0009f, .0009f, z});
      }
      for (int i = -5; i <= 5; i++) {
        const float z = i * B / 6, x = A * sqrtf(1 - (z / B) * (z / B));
        m.bbox({c - x, -.0009f, z - .0009f}, {c + x, .0009f, z + .0009f});
      }
    }
    m.X = mat4();
  }
  vec3 eye, at;
  bool view(View &v, float, float, int mode, const Snap &s) override {
    const float D = mode == 1 ? 8.0f : mode == 2 ? 4.4f : 6.0f, H = mode == 1 ? 5.4f : mode == 2 ? 3.0f : 4.1f, dt = sports.since(s);
    const vec2 q = Grounds::into(X, s.pos);
    const float x = std::max(q.x - D, -L - (roof() ? 4.6f : 5.1f)), c = sat((D - (q.x - x)) / 3.6f);  // inside of it: closer, lower, over his shoulder
    vec3 e{x, lerp(H, 2.5f, c), q.y * .78f + .75f * c};
    const vec3 a{q.x + 9.f, lerp(.1f, .8f, c), q.y * .35f};
    if (const auto *d = roof())  // it comes down towards the sides
      for (int k = 0; k < 40 && d->high({courts()[(size_t)court].off - e.z, e.x}) < e.y + .4f; k++) e.x += .1f, e.z *= .97f;
    if (sports.viewT < .1f || len(e - eye) > 9) eye = e, at = a;
    eye = damp(eye, e, 5, dt), at = damp(at, a, 5, dt);
    v = View();
    v.eye = xform(X, eye), v.at = xform(X, at), v.fov = roof() ? lerp(.92f, 1.06f, c) : .92f, v.keep = hero.p;
    return true;
  }
  void show() override {
    Sports::board("YOU", fmt("%d", score[0]), fmt("%d", score[1]), ladder()[(size_t)foe].who, std::string(server ? "" : faults ? "Second serve" : "You serve") + (server ? sports.pot ? "$" + commas(sports.pot * 2) + " in the hat" : "First to seven" : ""));
    if (st == TOSS && server == 0 && t >= 0 && man[0].swing < 0) Sports::power(t / 1.02f, (TOP - .13f - .03f) / 1.02f, (TOP - .13f + .03f) / 1.02f, "HIT IT WHERE IT HANGS");
    else if (errT > 0) {
      const bool good = fabsf(err) < .04f;
      ink.text(FN_CAPS, 17, ink.W * .5f, ink.H - 128, Ink::C(good ? 0x7af08a : 0xf5c22a, sat(errT * 2)), good ? "CLEAN" : (err > 0) != man[0].serve ? "EARLY" : "LATE", 0);
    }
  }
  std::vector<KeyRow> keys() const override {
    if (st == TOSS && server == 0) return {{"SPACE", t < 0 ? "Throw it up" : "Hit it"}, {"A D", t < 0 ? "Move" : "Aim"}, {"F", "Go home"}};
    return {{"W A S D", "Move, aim"}, {"SPACE", "Swing"}, {"SHIFT", "Run"}, {"F", "Go home"}};
  }
};
static Tennis tennis;
