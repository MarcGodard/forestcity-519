// ============================================================================
//  SKATING AND SHINNY, a part of 11i. SPORTS
//     Blades run along and hold across: he turns by leaning on an edge, pushes
//     off sideways and stops by standing across. Shinny is three a side to
//     five, two boots for a goal, nobody in it, and the puck stays down.
//     All of it is worked out in the frame of the rink, x from goal to goal.
// ============================================================================

struct Skating : Sport {
  static constexpr float SK = .062f;  // sole over the ice
  struct Man {
    vec2 p, v;
    float yaw = 0, lean = 0, ph = 0, push = 0, stopT = 0, side = 1, brake = 0, low = 0;
    // the stick: pulled back 0..1, seconds since he let go, since he reached out, clock of the hands
    float wind = 0, hit = 9, poke = 9, hands = 0, rest = 0, think = 0, late = 0;
    vec3 heel{.95f, 0, .3f};  // of the stick, in his own frame: ahead, up, right
    vec2 want, plan;
    float hard = 0, skill = .5f;
    int look = -1;
    vec3 from;  // of the scrape he is making
    bool scrape = false;
    vec2 f() const { return {cosf(yaw), sinf(yaw)}; }
    vec2 r() const { return {-sinf(yaw), cosf(yaw)}; }
    vec2 blade() const { return p + f() * (heel.x + .15f) + r() * (heel.z + .02f); }  // middle of it
    float speed() const { return len(v); }
  };
  static constexpr int MEN = 6;
  Man man[MEN];
  const Grounds::Rink *rink = nullptr;
  int here = 0;         // how many are on the ice
  bool sticks = false;  // shinny, else they only skate
  Rng r{(uint32_t)time(nullptr) * 13u + 7};

  // ---- one body on two blades ----
  void glide(Man &m, float dt, bool him) {
    const vec2 f = m.f(), s = m.r();
    vec2 want = m.want, at;
    if (rink->edge(m.p, &at) > -.6f)  // along the boards rather than into them
      if (const float in = dot(want, at); in > 0)
        if (const vec2 u = want - at * in; len(u) > .15f * len(want)) want = norm(u) * len(want);
    const float w = std::min(1.f, len(want)), sp = m.speed();
    float vf = dot(m.v, f), vr = dot(m.v, s);
    const float back = sp > .5f && w > .2f ? dot(norm(want), m.v * (1 / sp)) : 1;
    if (m.stopT <= 0 && sp > 2.2f && ((w > .2f && back < -.55f) || m.brake > .5f)) {
      m.stopT = 1;
      m.side = fabsf(vr) > .4f ? sgn(vr) : r.chance(.5f) ? 1.f : -1.f;
      if (him) snd.play(SX_SCRAPE, .30f, 0, 1.5f);
      else snd.at(SX_SCRAPE, world(m.p), .22f, 1.6f);
    }
    const float y0 = m.yaw;
    if (m.stopT > 0) {  // across the way he goes, snow flies
      const float to = atan2f(m.v.y, m.v.x) - m.side * PI * .5f;
      m.yaw += clampf(wrapPi(to - m.yaw), -11 * dt, 11 * dt);
      const float bite = fabsf(vr) / std::max(sp, .1f), a = 9.5f * bite + .3f;
      m.v = m.v * (std::max(0.f, sp - a * dt) / std::max(sp, 1e-3f));
      m.lean = damp(m.lean, -sgn(vr) * .38f * bite, 10, dt);
      m.push = damp(m.push, 0, 14, dt);
      m.low = damp(m.low, 1, 9, dt);
      if (bite > .5f && sp > 1.5f && r.chance(dt * 34)) {
        const vec3 d = turned(m.v);
        fx.tyre(world(m.p) + d * (.12f / std::max(sp, 1.f)), d * .55f, sat(sp / 7), SF_SNOW);
      }
      if (bite > .35f) {  // both blades scrape the ice white, as long as the foot
        const vec3 q = turned(m.v * (1 / std::max(sp, .1f))), p = world(m.p, .004f);
        if (m.scrape && len(p - m.from) > .16f) {
          for (float o : {-.17f, .17f}) fx.skid(m.from + q * o, p + q * o, .27f, .28f + .4f * bite, SF_ICE);
          m.from = p;
        } else if (!m.scrape) m.from = p;
        m.scrape = true;
      }
      if (sp < .9f || (back > .2f && w > .2f && m.brake < .5f)) m.stopT = 0;
    } else {
      m.low = damp(m.low, 0, 6, dt), m.scrape = false;
      const float top = lerp(5.4f, 7.6f, m.hard);
      if (w > .12f) {
        const float d = wrapPi(atan2f(want.y, want.x) - m.yaw), rate = std::min(7.f, 12.5f / std::max(sp, .5f));  // an edge holds a little over one g
        m.yaw += clampf(d * std::min(1.f, 9 * dt), -rate * dt, rate * dt);
        const float ahead = std::max(0.f, cosf(d));
        vf += w * ahead * lerp(5.2f, 7.4f, m.hard) * std::max(0.f, 1 - std::max(0.f, vf) / (top * w)) * dt;
        m.push = damp(m.push, ahead * sat(.35f + (top * w - vf) * .4f), 5, dt);
      } else
        m.push = damp(m.push, 0, 4, dt);
      vf -= sgn(vf) * std::min(fabsf(vf), (.18f + .010f * vf * vf) * dt);
      vr -= clampf(vr, -13 * dt, 13 * dt);
      m.v = m.f() * vf + m.r() * vr;
      const float turn = wrapPi(m.yaw - y0) / dt;
      m.lean = damp(m.lean, clampf(turn * vf / 9.8f, -.6f, .6f), 7, dt);
    }
    m.yaw = wrapPi(m.yaw);
    const float was = m.ph;
    m.ph += dt * TAU * lerp(.75f, 1.25f, sat(m.push * .6f + sp * .07f)) * smooth(.02f, .2f, m.push);
    if (floorf(was / PI) != floorf(m.ph / PI) && m.push > .3f) him ? snd.play(SX_SCRAPE, .07f + .05f * m.push, 0, 2.1f) : snd.at(SX_SCRAPE, world(m.p), .05f, 2.2f);
    m.p = m.p + m.v * dt;
    vec2 n;
    if (const float d = rink->edge(m.p, &n) + .42f; d > 0) {
      const float into = dot(m.v, n);
      m.p = m.p - n * d;
      if (into > 0) m.v = m.v - n * (into * 1.15f);
      if (into > 3) him ? snd.play(SX_THUD, .4f, 0, 1.2f) : snd.at(SX_THUD, world(m.p), .3f, 1.2f);
    }
    // lines cut into the ice, for as long as they stay sharp
    if (sp > .8f && (cutT += dt) > .05f) {
      cutT = 0;
      cuts[(size_t)(cut++ % CUTS)] = {world(m.p) , norm(turned(m.v)) * std::min(.5f, sp * .06f), gTime, fx.filling};
    }
  }
  static constexpr int CUTS = 1800;
  struct Cut {
    vec3 p, d;
    float t = -1e9f, fill = 0;
  };
  std::vector<Cut> cuts = std::vector<Cut>(CUTS);
  long cut = 0;
  float cutT = 0;

  void apart() {
    for (int a = 0; a < here; a++)
      for (int b = a + 1; b < here; b++) {
        const vec2 d = man[a].p - man[b].p;
        const float l = len(d);
        if (l > .74f || l < 1e-3f) continue;
        const vec2 n = d * (1 / l);
        man[a].p = man[a].p + n * ((.74f - l) * .5f), man[b].p = man[b].p - n * ((.74f - l) * .5f);
        const float c = dot(man[a].v - man[b].v, n);
        if (c < 0) man[a].v = man[a].v - n * (c * .55f), man[b].v = man[b].v + n * (c * .55f);
      }
  }

  // ---- how he looks: worked out where he stands, then carried into the world ----
  vec3 world(vec2 q, float y = 0) const { return xform(rink->X, {q.x, y, q.y}); }
  vec3 turned(vec2 q) const { return xdir(rink->X, {q.x, 0, q.y}); }
  static BodyIn stance(const Man &m, const Look &L) {
    BodyIn b;
    const vec3 o{m.p.x, 0, m.p.y}, F = yawDir(m.yaw), U{0, 1, 0}, R_ = cross(F, U);
    b.shW = L.fem ? .158f : .185f;
    const float a = m.push, c0 = m.ph / TAU, sp = m.speed();
    const vec3 tilt = norm(U * cosf(m.lean) + R_ * sinf(m.lean));
    float shift = 0;
    for (int q = 0; q < 2; q++) {
      const float k = q ? 1.f : -1.f;
      float c = c0 + (q ? 0 : .5f);
      c -= floorf(c);
      float out, back, y = 0, toe = .10f, dip = 0;
      if (c < .52f) {  // on the ice: glides under him, then pushes away along its own edge
        const float e = smooth(.10f, 1, c / .52f);
        out = .12f + .46f * a * e, back = -.05f + .40f * a * e * e, toe += .62f * a * e;
        shift -= k * .11f * a * smooth(0, .5f, e);
      } else {  // comes back over it
        const float u = (c - .52f) / .48f, e = smooth(0, 1, u);
        out = lerp(.12f + .46f * a, .12f, e), back = lerp(-.05f + .40f * a, -.05f, e), toe += .62f * a * (1 - e);
        y = .11f * a * sinf(PI * powf(u, .8f)), dip = -.35f * a * sinf(PI * u);
      }
      const float still = 1 - sat(a * 3);
      back += still * (q ? .10f : -.09f) * (1 - m.low), out += still * (.05f + .10f * m.low);
      const vec3 d0 = norm(F * cosf(toe) + R_ * (k * sinf(toe))), d = norm(d0 * cosf(dip) + U * sinf(dip)), up = norm(projPlane(tilt, d));
      const vec3 an = o + R_ * (k * out) - F * back + U * y + up * (ANKLE + SK);
      (q ? b.anR : b.anL) = an, (q ? b.toeR : b.toeL) = an + d * .15f, (q ? b.upR : b.upL) = up;
      (q ? b.kneeR : b.kneeL) = norm(F + d0 * .5f + R_ * (k * .18f));
    }
    const float bend = .055f * sat(sp / 4) + .05f * a + .10f * m.low;
    b.pelvis = o + tilt * (.845f + SK - bend) + R_ * shift - F * (.10f + .05f * m.low);
    b.up = norm(tilt + F * .30f);
    b.spine = norm(tilt + F * (.50f + .14f * a + .10f * m.low) + R_ * (shift * .8f));
    const float sw = cosf(TAU * c0) * a;
    b.hipR = norm(R_ + F * (.12f * sw));
    b.shR = norm(projPlane(R_ - F * (.10f * sw), b.spine));
    b.look = norm(F + U * -.06f);
    return b;
  }
  // Free arms swing across against the legs.
  static void swing(BodyIn &b, const Man &m) {
    const vec3 F = yawDir(m.yaw), U{0, 1, 0}, R_ = cross(F, U);
    for (int q = 0; q < 2; q++) {
      const float k = q ? 1.f : -1.f, a = cosf(m.ph + (q ? PI : 0)) * m.push;
      (q ? b.haR : b.haL) = shoulderAt(b, q) + F * (.12f + .26f * a) - U * (.44f - .10f * fabsf(a)) + R_ * (k * (.13f - .16f * std::max(0.f, a)));
      (q ? b.elbR : b.elbL) = -F - U * .5f + R_ * (k * .5f);
    }
  }
  static constexpr float SHAFT = 1.30f;  // from the upper hand to the heel
  // Both hands on the stick, the blade on the ice as near as they reach to where it is wanted.
  static vec3 holdStick(BodyIn &b, const Man &m) {
    const vec3 o{m.p.x, 0, m.p.y}, F = yawDir(m.yaw), U{0, 1, 0}, R_ = cross(F, U);
    vec3 heel = o + F * m.heel.x + R_ * m.heel.z + U * (m.heel.y + .035f);
    b.shR = norm(projPlane(b.shR + F * .22f - U * .10f, b.spine));
    const vec3 sl = shoulderAt(b, 0), sr = shoulderAt(b, 1);
    const vec3 want = b.pelvis + F * .34f + U * .08f - R_ * .06f + R_ * (.20f * sat(-m.heel.z));
    vec3 top = heel + norm(want - heel) * SHAFT;
    vec3 d = top - sl;
    if (len(d) > .50f) top = sl + norm(d) * .50f;
    {  // the shaft is as long as it is: the blade gives way, not the hands
      const vec3 e = flat(heel - top);
      const float drop = top.y - heel.y, run = sqrtf(std::max(.04f, SHAFT * SHAFT - drop * drop));
      heel = vec3{top.x, heel.y, top.z} + norm(e) * run;
    }
    const vec3 u = norm(heel - top);
    vec3 low = top + u * .46f;
    float best = 1e9f;
    for (float s = .26f; s < .72f; s += .04f) {
      const vec3 q = top + u * s;
      const float c = std::max(0.f, len(q - sr) - .50f) * 10 + fabsf(s - .48f);
      if (c < best) best = c, low = q;
    }
    reachTo(b, 0, top, -U * .4f - R_ * .7f - F * .4f, 1);
    reachTo(b, 1, low, -U * .6f + R_ * .8f - F * .3f, 1);
    gripAlong(b, 0, -u), gripAlong(b, 1, -u);
    // the wrist is behind what the fist holds
    for (int q = 0; q < 2; q++) {
      vec3 &h = q ? b.haR : b.haL;
      const vec3 fd = norm(h - shoulderAt(b, q));
      h -= norm(projPlane(fd, u) + fd * .001f) * .070f + norm(q ? b.pmR : b.pmL) * .028f;
    }
    b.look = norm(lerp(b.look, norm(heel - (b.pelvis + b.spine * .6f)), .25f));
    return heel;
  }
  Skel skel(const Man &m, const Look &L, bool stick, vec3 *a = nullptr, vec3 *b = nullptr, vec3 *n = nullptr) const {
    BodyIn in = stance(m, L);
    vec3 heel;
    if (stick) heel = holdStick(in, m);
    else swing(in, m);
    const vec3 o{m.p.x, 0, m.p.y};
    Skel k = sized(solveBody(in), o, L.scale);
    if (!stick) clearArms(k, L);
    if (stick && a) {
      const vec3 g = Sports::grip(k, 0), F = yawDir(m.yaw), R_ = cross(F, vec3{0, 1, 0});
      const vec3 u = norm(heel - g);
      *a = xform(rink->X, g - u * .07f), *b = xform(rink->X, heel);
      *n = xdir(rink->X, norm(F * .55f - R_ * .85f * sgn(m.heel.z + .3f) + u * -.1f));
    }
    for (vec3 &j : k.j) j = xform(rink->X, j);
    return k;
  }

  // ---- the puck ----
  static constexpr float PR = .014f, DRAG = .45f;
  vec3 pk, pv;
  int own = -1, last = -1, meant = -1;  // whose it is; who had it; whom it is passed to
  float loose = 0;
  static constexpr float MOUTH = .62f, BOOT = .13f;
  float line() const { return rink->hl - 2.8f; }  // x of the goals
  int score[2] = {0, 0};
  static int side(int i) { return i < 3 ? 0 : 1; }  // 0 goes towards +x
  static float way(int i) { return i < 3 ? 1.f : -1.f; }
  float puckT = 0, calmT = 0;
  bool match = false;
  int kick = 0;  // whose puck it is after a goal
  void lose(int i, vec2 v) {
    own = -1, last = i, loose = 0;
    pv = {v.x, pv.y, v.y};
    man[i].rest = .4f;
  }
  void puck(float dt) {
    loose += dt;
    if (own >= 0) {
      const Man &m = man[own];
      const vec2 t = m.blade(), e = t - vec2{pk.x, pk.z};
      if (len(e) > .95f) return lose(own, {pv.x, pv.z});
      const vec2 q = vec2{pk.x, pk.z} + e * std::min(1.f, 17 * dt);
      pv = {(q.x - pk.x) / dt, 0, (q.y - pk.z) / dt};
      pk = {q.x, PR, q.y};
      vec2 n;
      if (const float d = rink->edge(q, &n) + .05f; d > 0) pk.x -= n.x * d, pk.z -= n.y * d;
      return;
    }
    const vec3 was = pk;
    if (pk.y > PR + .002f || pv.y > 0) pv.y -= 9.8f * dt;
    else {
      const float s = len(flat(pv));
      if (s > 0) pv = flat(pv) * (std::max(0.f, s - DRAG * dt) / s);
    }
    pk += pv * dt;
    if (pk.y < PR) {
      if (pv.y < -1.2f) snd.at(SX_CLICK, world({pk.x, pk.z}), .35f, .8f);
      pk.y = PR, pv.y = pv.y < -1 ? -pv.y * .28f : 0;
    }
    vec2 n;
    if (const float d = rink->edge({pk.x, pk.z}, &n) + .045f; d > 0) {
      if (pk.y > (rink->boards ? 1.0f : .3f)) return over();
      const float in = pv.x * n.x + pv.z * n.y;
      pk.x -= n.x * d, pk.z -= n.y * d;
      if (in > 0) {
        pv.x -= n.x * in * 1.62f, pv.z -= n.y * in * 1.62f;
        pv.x *= .93f, pv.z *= .93f;
        if (in > 1.2f) snd.at(SX_LAND, world({pk.x, pk.z}), sat(in / 14), 1.5f);
      }
    }
    if (!sticks) return;
    for (float e : {-1.f, 1.f}) {
      for (float z : {-MOUTH, MOUTH}) {  // the boots
        const vec2 b{e * line(), z}, d = vec2{pk.x, pk.z} - b;
        const float l = len(d);
        if (l > BOOT + .038f || pk.y > .3f || l < 1e-4f) continue;
        const vec2 k = d * (1 / l);
        const float in = pv.x * k.x + pv.z * k.y;
        pk.x = b.x + k.x * (BOOT + .04f), pk.z = b.y + k.y * (BOOT + .04f);
        if (in < 0) pv.x -= k.x * in * 1.35f, pv.z -= k.y * in * 1.35f, snd.at(SX_THUD, world(b), sat(-in / 12) * .7f, 1.7f);
      }
      const float x = e * line();
      if ((was.x - x) * e < 0 && (pk.x - x) * e >= 0 && fabsf(lerp(was.z, pk.z, sat((x - was.x) / (pk.x - was.x + 1e-6f)))) < MOUTH - .05f && calmT <= 0) {
        if (pk.y > .32f) shout("NO LIFTING! That one never happened.");
        else goal(e > 0 ? 0 : 1);
        return;
      }
    }
    // who gets to it
    float best = 1e9f;
    int who = -1;
    for (int i = 0; i < here; i++) {
      Man &m = man[i];
      if (m.rest > 0 || pk.y > .22f || (calmT > 0 && side(i) != kick)) continue;
      const float d = std::min(len(m.blade() - vec2{pk.x, pk.z}), len(m.p + m.f() * .35f - vec2{pk.x, pk.z}) + .06f), fast = len(vec2{pv.x, pv.z} - m.v);
      const float reach = (i == meant ? .75f : i == 0 && match ? .56f : .46f) - .010f * std::max(0.f, fast - (i == meant ? 9.f : 5.f));
      if (d < reach && d < best) best = d, who = i;
    }
    if (who >= 0) {
      if (len(flat(pv)) > 4) snd.at(SX_CLICK, world({pk.x, pk.z}), .55f, .55f);
      own = who, last = who, meant = -1, puckT = 0;
      pv.y = 0;
    }
  }
  void over() {  // out into the snow: theirs who did not do it
    shout(r.chance(.5f) ? "Over the boards! Other team's puck." : "Go dig that one out of the snow. Our puck!");
    const int k = last >= 0 ? 1 - side(last) : 0;
    restart(k);
  }
  std::string said;
  float saidT = 0;
  virtual void shout(const char *s) { said = s, saidT = 2.6f; }
  void restart(int k) {
    kick = k, calmT = 2.2f, own = -1, meant = -1;
    pk = {(k ? 1.f : -1.f) * (line() - 2.5f), PR, 0}, pv = {0, 0, 0};
  }
  void goal(int k) {
    score[k]++;
    snd.at(SX_CHEER, world({pk.x, pk.z}), .5f, 1);
    if (last >= 0 && side(last) == k) shout(last == 0 && match ? "Off the stick and in! Yours." : k == 0 ? "Goal! Nice feed." : "Goal, lights.");
    else shout("In off your own team. Counts!");
    goalT = 0;
    restart(1 - k);
  }
  float goalT = 9;

  // ---- what the others do ----
  vec2 goalOf(int s) const { return {(s ? -1.f : 1.f) * line(), 0}; }  // where side s wants it
  float open(int i, vec2 to) const {  // how far the nearest of the others is from the line between
    float d = 9;
    const vec2 a = man[i].blade(), e = to - a;
    for (int k = 0; k < here; k++) {
      if (side(k) == side(i)) continue;
      const float t = clampf(dot(man[k].p - a, e) / std::max(.01f, dot(e, e)), 0, 1);
      d = std::min(d, len(man[k].p - a - e * t));
    }
    return d;
  }
  void shoot(int i, vec2 to, float v, float up = 0) {
    Man &m = man[i];
    m.hit = 0, m.wind = 0;
    const vec2 d = norm(to - vec2{pk.x, pk.z});
    lose(i, d * v);
    pv.y = up;
    snd.at(SX_POP, world(m.p), .35f + .02f * v, 1.35f);
  }
  void pass(int i, int k) {
    const vec2 from{pk.x, pk.z};
    vec2 to = man[k].blade();
    const float d = len(to - from), v = clampf(5.5f + d * .55f, 6, 13);
    to = to + man[k].v * (d / v * .9f);
    man[i].hit = .06f;
    lose(i, norm(to - from) * v);
    meant = k;
    snd.at(SX_CLICK, world(man[i].p), .5f, .6f);
  }
  void mind(int i, float dt) {
    Man &m = man[i];
    const int s = side(i);
    const vec2 net = goalOf(s), ours = goalOf(1 - s), P{pk.x, pk.z};
    m.brake = 0;
    if ((m.think -= dt) > 0) return;
    m.think = lerp(.30f, .10f, m.skill);
    m.hard = lerp(.15f, 1, m.skill) * (own < 0 || side(own) != s ? 1 : .7f);
    vec2 to = m.p;
    int first = -1;  // of his side, the one nearest to the puck
    float bd = 1e9f;
    for (int k = 0; k < here; k++)
      if (side(k) == s && !(k == 0 && match))
        if (const float d = len(man[k].p - P); d < bd) bd = d, first = k;
    const int lane = i % 3;
    if (calmT > 0) {  // everybody back to his own half
      const float x = -way(i) * (lane == 0 ? 3.f : 6.f);
      if (kick == s && first == i) return after(m, P);
      to = vec2{x, (lane - 1) * rink->hw * .5f};
    } else if (own == i) {
      const float d = len(net - m.p), clear = open(i, net);
      float near = 9;
      for (int k = 0; k < here; k++)
        if (side(k) != s) near = std::min(near, len(man[k].p - m.p));
      if ((d < 9.f + 3 * m.skill && clear > .55f && fabsf(net.x - m.p.x) > 1.2f && dot(m.f(), norm(net - m.p)) > .2f) || (d < 4 && clear > .3f)) {
        const float off = lerp(1.0f, .30f, m.skill) * d * .14f;
        return shoot(i, net + vec2{0, r.r(-.3f, .3f) + r.r(-off, off)}, r.r(9, 13) + 6 * m.skill);
      }
      int mate = -1;
      float best = near < 2.4f ? .8f : 2.6f;
      for (int k = 0; k < here; k++) {
        if (side(k) != s || k == i) continue;
        const float free_ = open(i, man[k].p), gain = (len(net - m.p) - len(net - man[k].p)) * .15f;
        if (len(man[k].p - m.p) > 2.5f && free_ + gain > best && dot(m.f(), norm(man[k].p - m.p)) > -.3f) best = free_ + gain, mate = k;
      }
      if (mate >= 0 && puckT > .5f && r.chance(near < 2.4f ? .55f : .22f)) return pass(i, mate);
      to = net + vec2{0, (m.p.y > 0 ? 1 : -1) * std::min(3.2f, d * .3f)};
      for (int k = 0; k < here; k++)  // round whoever stands in the way
        if (side(k) != s)
          if (const vec2 e = man[k].p - m.p; len(e) < 3.4f && dot(norm(e), norm(to - m.p)) > .3f) {
            const vec2 q{-e.y, e.x};
            to = to + q * ((dot(q, m.v) + (m.p.y > 0 ? -.4f : .4f) > 0 ? 1.f : -1.f) * 1.5f);
          }
    } else if (own < 0) {
      if (first == i || meant == i) {
        const float d = len(P - m.p);
        return after(m, P + vec2{pv.x, pv.z} * std::min(.9f, d / 8));
      } else
        to = {lerp(P.x, last >= 0 && side(last) == s ? net.x : ours.x, .45f), (lane - 1) * rink->hw * .55f + P.y * .2f};
    } else if (side(own) == s) {  // ours: get free
      const float ahead = lane == 1 ? 6.f : 3.f;
      to = {man[own].p.x + way(i) * ahead, (man[own].p.y > 0 ? -1.f : 1.f) * rink->hw * (lane == 0 ? .25f : .6f)};
      to.x = clampf(to.x, -line() + 1, line() - 1.5f);
      if (open(own, to) < 1) to.y *= .4f;
    } else {
      const Man &c = man[own];
      if (first == i) {  // to the puck, from the side of his own goal
        const vec2 lead = c.blade() + c.v * (.15f + .25f * m.skill);
        to = lead + norm(ours - lead) * .35f;
        if (len(c.blade() - m.p) < 1.75f && m.poke > lerp(1.5f, .7f, m.skill) && r.chance(.25f + .5f * m.skill)) m.poke = 0;
      } else {  // one stays home, one takes the free man
        to = lane == 1 ? lerp2(ours, P, .35f) : lerp2(ours, man[(own + 1) % 3 + 3 * side(own)].p, .7f);
      }
    }
    to.x = clampf(to.x, -rink->hl + .8f, rink->hl - .8f), to.y = clampf(to.y, -rink->hw + .8f, rink->hw - .8f);
    const vec2 d = to - m.p;
    const float l = len(d);
    m.want = l > .4f ? d * (std::min(1.f, .25f + l * .3f) / l) : vec2{0, 0};
    if (l < .6f && m.speed() > 2) m.brake = 1;
  }
  // Straight at a puck that lies free, so that the blade comes over it and not he.
  void after(Man &m, vec2 q) const {
    q.x = clampf(q.x, -rink->hl + .5f, rink->hl - .5f), q.y = clampf(q.y, -rink->hw + .5f, rink->hw - .5f);
    const vec2 d = q - m.p, e = q - m.r() * (.26f * sat(len(d) / 1.5f)) - m.p;
    m.want = norm(e) * clampf(.4f + len(d) * .2f, .4f, 1);
    if (len(d) < 2 && m.speed() > 3.5f && dot(norm(d), m.f()) < .5f) m.brake = 1;
  }
  static vec2 lerp2(vec2 a, vec2 b, float t) { return a + (b - a) * t; }
  // Reached for somebody else's puck: whether it comes loose is a matter of where his blade is.
  void pokes(float dt) {
    for (int i = 0; i < here; i++) {
      Man &m = man[i];
      m.poke += dt, m.hit += dt, m.rest = std::max(0.f, m.rest - dt), m.hands += dt * (own == i ? 7.5f : 1.5f);
      if (own < 0 || own == i || side(own) == side(i) || m.poke > .22f) continue;
      const bool him = i == 0 && match, his = own == 0 && match;
      if (len(m.blade() - vec2{pk.x, pk.z}) > (him ? .55f : .42f)) continue;
      const float hold = man[own].skill * .5f + (his ? .22f : 0);
      if (!r.chance(dt * lerp(5.f, 13.f, him ? .85f : m.skill) * (1 - hold))) continue;
      lose(own, m.f() * 3.2f + m.r() * r.r(-2.5f, 2.5f));
      man[last].rest = .55f, m.rest = 0;
      snd.at(SX_CLICK, world(m.p), .6f, .8f);
    }
  }
  void hands(float dt) {
    for (int i = 0; i < here; i++) {
      Man &m = man[i];
      vec3 h{.95f, 0, .30f};
      if (own == i) h = {.90f + .05f * sinf(m.hands * .5f), 0, .20f + .17f * sinf(m.hands)};
      if (m.wind > 0) h = lerp(h, vec3{.12f, .55f * smooth(.45f, 1, m.wind), .86f}, smooth(0, .6f, m.wind));
      float k = 14;
      if (m.poke < .24f) h = {1.42f, .01f, .12f}, k = 24;
      if (m.hit < .09f) h = {1.02f, 0, .05f}, k = 34;
      else if (m.hit < .42f) h = {1.12f, .42f, -.42f}, k = 15;
      if (own == i && m.wind > .02f) h.y = std::min(h.y, .5f);
      m.heel = damp(m.heel, h, k, dt);
    }
  }

  // ---- the people ----
  float dressed = -1;
  void gather(const Grounds::Rink &k, int n, bool game, uint32_t seed, float skill) {
    rink = &k, here = n, sticks = game;
    for (int i = 0; i < n; i++) {
      man[i] = Man();
      Look l = Sports::person(seed + i * 17 + (i > 2 ? 100 : 0), game && i != 2 && i != 5 ? 0 : -1);
      if (l.topT == 3 || l.topT == 4) l.topT = 2;
      if (game) {
        static const unsigned dark[] = {0x1c1d21, 0x1f2a40, 0x2a2c34}, light[] = {0xd8d4ca, 0xc9ccd0, 0xb8bcc0};
        l.topT = i % 3 == 1 ? 2 : 1, l.open = l.stripes = false, l.pat = 0;
        l.top = rgb(i < 3 ? dark[i % 3] : light[i % 3]), l.wear &= ~(WR_SCARF | WR_HOOD), l.longS = true;
        l.pants = rgb(i % 2 ? 0x23262e : 0x3a3d44);
      }
      l.wear = (l.wear & ~WR_SHORTS) | WR_GLOVES, l.glove = rgb(game && i > 2 ? 0x7c1a24 : 0x1c1d21);
      if (!l.hatT || l.hatT > 5) l.hatT = 1, l.hat = rgb(i < 3 ? 0x7c1a24 : 0x2c4a78);
      l.shoeT = 2, l.shoe = rgb(l.fem && !game ? 0xe4e2dc : 0x17181b), l.sole = rgb(0x1a1816);
      l.part = PART_DRESSED;
      man[i].look = sports.cast(l);
      man[i].skill = i < 3 ? .55f : skill;
      man[i].ph = r.r(0, TAU);
      if (game) man[i].p = {-way(i) * r.r(3, 8), (i % 3 - 1) * 4.f}, man[i].yaw = way(i) > 0 ? 0 : PI;
      else {
        const float a = TAU * i / n;
        man[i].p = {cosf(a) * (k.hl - 4), sinf(a) * (k.hw - 4)}, man[i].yaw = a + PI * .5f, man[i].hard = r.f() * .5f;
        man[i].skill = r.f();
      }
    }
    score[0] = score[1] = 0;
    restart(0), calmT = .5f;
    goalT = 9, said.clear();
  }
  // Round and round, as everybody does.
  void round(int i, float dt) {
    Man &m = man[i];
    if ((m.think -= dt) > 0) return;
    m.think = .12f;
    const float in = 2.6f + 2.2f * m.skill, a = atan2f(m.p.y / (rink->hw - in), m.p.x / (rink->hl - in)) + .55f;
    const vec2 to{cosf(a) * (rink->hl - in), sinf(a) * (rink->hw - in)};
    m.want = norm(to - m.p) * (.5f + .3f * m.skill);
    for (int k = 0; k < here; k++)
      if (const vec2 e = man[k].p - m.p; k != i && len(e) < 2.2f && dot(e, m.v) > 0) m.want = m.want - vec2{-e.y, e.x} * (.25f * sgn(-e.y * m.want.x + e.x * m.want.y));
    m.hard = 0;
  }
  void run(float dt) {  // everybody but him
    saidT = std::max(0.f, saidT - dt), goalT += dt, puckT += dt;
    if (calmT > 0) calmT = own >= 0 ? 0 : calmT - dt > .05f ? calmT - dt : .05f;  // nobody takes it from who is to begin
    for (int i = match || on ? 1 : 0; i < here; i++) sticks ? mind(i, dt) : round(i, dt);
    for (int i = 0; i < here; i++) glide(man[i], dt, i == 0 && (match || on));
    apart();
    if (sticks) pokes(dt), hands(dt), puck(dt);
  }
  bool on = false;  // he is on the ice, man 0

  static bool hours(bool game) { return gEnv.hour >= (game ? 8 : 9) && gEnv.hour < 23; }
  bool standsAt(const Grounds::Rink &k) const {
    const vec2 q = Grounds::into(k.X, hero.p);
    return fabsf(q.x - k.gate()) < 3.2f && q.y > k.hw - 1.5f && q.y < k.hw + 3.6f && fabsf(hero.p.y - k.X.m[13]) < 2;
  }
  void about(float dt, const Grounds::Rink &k, bool game, int n, float skill) {
    if (rink != &k || !here) gather(k, n, game, (uint32_t)(gEnv.day * 31 + (game ? 5 : 11)), skill);
    run(dt);
    if (game && (score[0] > 4 || score[1] > 4)) score[0] = score[1] = 0;
    sports.busy = this;
  }
  static bool close(const Grounds::Rink &k) { return Grounds::ice() && len(vec2{hero.p.x - k.x, hero.p.z - k.z}) < 95; }

  void onIce(Sport *s, vec2 at) {
    Man &m = man[0];
    m = Man();
    m.p = at, m.yaw = 0, m.skill = .6f;
    on = true;
    sports.begin(s);
    mcam.yaw = rink->yaw;
    put();
  }
  void put() {
    const Man &m = man[0];
    hero.p = world(m.p), hero.v = turned(m.v), hero.yaw = wrapPi(m.yaw + rink->yaw);
  }
  void leave() override {
    match = on = false;
    const vec3 p = xform(rink->X, {rink->gate(), 0, rink->hw + 1.6f});
    here = 0;
    if (hero.mode == PM_SPORT) hero.p = {p.x, gTown.lift(p.x, p.z) + CURB, p.z}, hero.yaw = rink->yaw + PI * .5f;
  }
  Skel body() const override { return rink ? skel(man[0], player.look, sticks) : player.sk; }
  void frame(SportFrame &f) override {
    if (!rink || !here) return;
    f.n = here;
    for (int i = 0; i < here; i++) {
      SportMan &q = f.man[i];
      const bool him = i == 0 && on;
      q.look = him ? -1 : man[i].look;
      q.kit = SportMan::SKATES | (sticks ? SportMan::STICK : 0);
      q.sk = skel(man[i], him ? player.look : sports.looks[man[i].look], sticks, &q.a, &q.b, &q.n);
    }
    if (sticks) f.ball = 1, f.p = xform(rink->X, pk);
  }
  void scratches(MB &m, const View &v) const {
    for (auto &c : cuts) {
      const float age = gTime - c.t;
      const float left = 1 - (fx.filling - c.fill) / Fx::FILLED;
      if (age < 0 || left <= 0 || len(c.p - v.eye) > 40) continue;
      const float w = .011f * smooth(0, .9f, left);
      const vec3 s = vec3{-c.d.z, 0, c.d.x} * (w / std::max(.01f, len(c.d))), y{0, .004f, 0};
      m.st = S(0xf4f8fa, M_PLAIN, .5f);
      m.quad(c.p - s + y, c.p + s + y, c.p + c.d + s + y, c.p + c.d - s + y);
    }
  }
  float eyeX = 0, eyeZ = 0;
};

struct FreeSkate : Skating {  // by the bandshell, for nothing but the pleasure, and against the clock
  float lap = 0, seen = -1;
  int part = 0;  // of the lap: quarters done
  bool runs = false;
  void idle(float dt) override {
    const auto &all = Grounds::rinks();
    if (all.size() < 2 || !close(all[1])) return void(here = 0);
    const bool open = hours(false);
    if (open) about(dt, all[1], false, 6, .5f);
    else rink = &all[1], here = 0;
    if (!Sports::free() || !standsAt(all[1])) return;
    if (!open) return gDash.hint("The rink is open from nine to eleven at night", .2f);
    if (!Sports::alone() || !sports.ask("lace up", false, 5)) return;
    places.dip([this] {
      if (hero.mode != PM_FOOT) return places.pay(5);
      stamps.earn(Stamps::RINK);
      onIce(this, {rink->gate(), rink->hw - 1.4f});
      man[0].yaw = -PI * .5f;
      runs = false, part = 0, seen = -1;
      gDash.hint("Push with [W], lean with [A] [D], stop with [S]. Once round along the boards is a lap, either way, and it is timed", 7);
    });
  }
  void play(const Input &in, float dt) override {
    Man &m = man[0];
    // from behind his back: W is the way he looks
    const float y = mcam.yaw - rink->yaw;
    const vec2 f{cosf(y), sinf(y)}, s{-sinf(y), cosf(y)};
    m.want = f * in.along() + s * in.across();
    if (len(m.want) > 1) m.want = norm(m.want);
    m.hard = damp(m.hard, in.down[K_MANUAL] && hero.stamina > .02f ? 1.f : .25f, 4, dt);
    hero.stamina = clampf(hero.stamina + (in.down[K_MANUAL] && m.push > .2f ? -dt / 16 : dt / 10), 0, 1);
    m.brake = in.down[K_OLLIE] ? 1.f : 0;
    run(dt);
    laps(dt);
    put();
    if (in.hit[K_ENTER]) sports.away([this] { if (on) leave(), sports.end(hero.p, hero.yaw); });
  }
  int first = 0, way = 0;  // way: the way round of this lap: 1 or 3 quarters on
  void laps(float dt) {
    const Man &m = man[0];
    const bool out = fabsf(m.p.x) > rink->hl * .55f || fabsf(m.p.y) > rink->hw * .55f;  // not across the middle
    const float a = atan2f(m.p.y, m.p.x) - PI * .5f;
    const int q = (int)floorf((a < 0 ? a + TAU : a) / (PI * .5f)) % 4;
    if (!out) return void((runs = false, seen = -1));
    if (!runs) {
      if (seen >= 0 && q != (int)seen) runs = true, way = (q - (int)seen + 4) % 4, first = q, part = 0, lap = 0;  // it begins at any quarter
      if (way == 2) runs = false;
    } else {
      lap += dt;
      if (q == (first + (part + 1) * way) % 4) {
        part++;
        if (part == 4) {
          const int t = (int)lroundf(lap * 100);
          int &b = sports.best(Sport::SHINNY);
          if (!b || t < b) {
            b = t;
            gDash.say(fmt("%.2f SECONDS", t * .01f), t < 1250 ? "People stop to look" : "Your best lap here", 0x7af08a, 2.6f);
          } else
            gDash.hint(fmt("%.2f s round, your best is %.2f s", t * .01f, b * .01f), 3);
          part = 0, lap = 0;
        }
      } else if (q != (first + part * way) % 4)
        runs = false;
    }
    seen = (float)q;
  }
  bool view(View &, float, float, int, const Snap &) override { return false; }  // the one behind his back will do
  void show() override {
    if (runs) Sports::board("LAP", fmt("%d", (int)lap), fmt("%02d", (int)(lap * 100) % 100), "", sports.best(Sport::SHINNY) ? fmt("Best %.2f s", sports.best(Sport::SHINNY) * .01f) : "");
  }
  std::vector<KeyRow> keys() const override { return {{"W A S D", "Skate"}, {"SHIFT", "Push hard"}, {"SPACE", "Stop"}, {"F", "Hand the skates back"}}; }
};

struct Shinny : Skating {
  static constexpr int TO = 5;
  int sort() const override { return SHINNY; }
  const std::vector<Rival> *rivals() const override { return &ladder(); }
  const char *where() const override { return "King's rink, any time after eight."; }
  bool season() const override { return Grounds::ice(); }
  static const std::vector<Rival> &ladder() {
    static const std::vector<Rival> L = {
        {"GORD", "Lights are one short of a brain and we still win. You in?", "Beginner's luck. My knee was acting up.", "Keep your head up and your stick down, eh.", .22f, 41, false},
        {"DENISE", "Night shift just got off. We have an hour and no mercy.", "Fine. You buy your own coffee, though.", "We do this after eight hours on our feet. Think about that.", .42f, 52, true},
        {"WALT", "Old timers. Forty years on the same line. We do not skate, we pass.", "Well played. Now help me find my other glove.", "You chase. We wait. That's the whole secret.", .62f, 63, false},
        {"TYLER", "Junior camp cut me by one spot. One. Drop the puck.", "Again. Next week. I mean it.", "That's why you keep your head up.", .85f, 74, false}};
    return L;
  }
  int foe = 0;
  float cam_ = 0, over_ = -1;
  vec3 eye, at;
  void idle(float dt) override {
    const auto &all = Grounds::rinks();
    if (all.empty() || !close(all[0])) return void(here = 0);
    const bool open = hours(true);
    foe = sports.facing(SHINNY, ladder());
    const Rival &q = ladder()[(size_t)foe];
    if (open) about(dt, all[0], true, 6, q.skill);
    else rink = &all[0], here = 0;
    if (!Sports::free() || !standsAt(all[0])) return;
    if (!open) return gDash.hint("Nobody out there now. They play from eight to eleven at night", .2f);
    if (!Sports::alone()) return;
    if (!sports.ask(std::string("play shinny against ") + q.who + "'s side, first to five")) return;
    places.dip([this] {
      if (hero.mode != PM_FOOT) return sports.settleBack();
      const Rival &q = ladder()[(size_t)foe];
      gather(*rink, 6, true, q.seed, q.skill);
      onIce(this, {-5, 0});
      match = true, over_ = -1, eye = {};
      gDash.talk(q.who, q.hello);
      gDash.hint("You play with the darks, that way. Boots are the goal. Hold [SPACE] to shoot, but keep it down", 8);
    });
  }
  void play(const Input &in, float dt) override {
    Man &m = man[0];
    // up the screen is their goal, whatever the camera does
    m.want = vec2{in.along(), in.across()};
    if (len(m.want) > 1) m.want = norm(m.want);
    const bool hard = in.down[K_MANUAL] && hero.stamina > .02f;
    m.hard = damp(m.hard, hard ? 1.f : .35f, 4, dt);
    hero.stamina = clampf(hero.stamina + (hard && m.push > .2f ? -dt / 14 : dt / 9), 0, 1);
    const bool a = in.down[K_OLLIE] || in.down[K_FIRE], hit = in.hit[K_OLLIE] || in.hit[K_FIRE];
    if (own == 0) {
      if (a && m.hit > .3f) m.wind = std::min(1.f, m.wind + dt / .85f);
      else if (m.wind > 0) {
        const vec2 net = goalOf(0), P{pk.x, pk.z};
        const bool facing = dot(m.f(), norm(net - P)) > -.1f;
        const float shaky = .05f + .035f * m.speed() * .25f + .10f * sat(fabsf(m.lean) * 2);
        vec2 to = facing ? net + vec2{0, in.across() * .42f} : P + m.f() * 9;
        const float d = len(to - P);
        to.y += r.r(-1, 1) * shaky * d * .28f;
        const float w = m.wind;
        shoot(0, to, 8 + 15 * w, w > .82f ? 2.2f + 9 * (w - .82f) : 0);
        calls = 0;
      }
      if (in.hit[K_ACT] || in.hit[K_Q] || in.hit[K_AIM]) {
        int best = 1;
        float bd = -9;
        for (int k = 1; k < 3; k++) {
          const vec2 e = man[k].p - m.p;
          const float s = (len(m.want) > .2f ? dot(norm(e), norm(m.want)) * 2 : e.x * .1f) + .15f * std::min(4.f, open(0, man[k].p));
          if (s > bd) bd = s, best = k;
        }
        m.wind = 0;
        pass(0, best);
      }
    } else {
      m.wind = 0;
      if (hit && m.poke > .45f) m.poke = 0, snd.play(SX_SWING, .15f, 0, 1.6f);
      if ((in.hit[K_ACT] || in.hit[K_Q]) && own > 0 && own < 3 && calls <= 0) {  // sticks on the ice: here
        calls = 1.2f;
        snd.play(SX_CLICK, .5f, 0, .5f);
        if (open(own, m.p) > .6f && r.chance(.8f)) pass(own, 0);
      }
    }
    calls -= dt;
    run(dt);
    put();
    if (over_ < 0 && (score[0] >= TO || score[1] >= TO)) over_ = 0;
    if (over_ >= 0 && (over_ += dt) > 1.6f) {
      over_ = -1e9f;
      const bool win = score[0] > score[1];
      sports.settle(SHINNY, ladder(), foe, win, fmt("%d : %d", score[0], score[1]), "THE SOUP CAN");
      out();
    }
    if (in.hit[K_ENTER] && over_ == -1) {
      if (sports.pot) gDash.talk(ladder()[(size_t)foe].who, "Leaving? The hat stays here, bud.");
      sports.pot = 0;
      out();
    }
  }
  float calls = 0;
  void out() {
    sports.away([this] { if (on) leave(), sports.end(hero.p, hero.yaw); });
  }
  void shout(const char *s) override {
    if (match) gDash.talk(s[0] == 'N' || s[0] == 'O' ? "EVERYBODY" : "SOMEBODY", s, 2.2f);
  }
  bool view(View &v, float, float, int mode, const Snap &s) override {
    if (!rink) return false;
    const vec2 me = Grounds::into(rink->X, s.pos);
    const float D = mode == 1 ? 11.f : mode == 2 ? 5.6f : 7.8f, H = mode == 1 ? 6.6f : mode == 2 ? 2.5f : 4.2f;
    const vec2 P{clampf(pk.x, me.x - 9, me.x + 9), clampf(pk.z, me.y - 7, me.y + 7)};
    const vec2 c = me * .72f + P * .28f;
    const vec3 e{me.x - D, H, c.y * .86f}, a{c.x + 3.2f, .5f, c.y};
    const float dt = sports.since(s);
    if (sports.viewT < .1f || len(e - eye) > 14) eye = e, at = a;
    eye = damp(eye, e, 5, dt), at = damp(at, a, 6, dt);
    v = View();
    v.eye = xform(rink->X, eye), v.at = xform(rink->X, at);
    v.fov = 1.02f;
    v.keep = hero.p;
    return true;
  }
  void show() override {
    Sports::board("YOU", fmt("%d", score[0]), fmt("%d", score[1]), ladder()[(size_t)foe].who, sports.pot ? "First to five, $" + commas(sports.pot * 2) + " in the hat" : "First to five");
    if (man[0].wind > 0 && own == 0) Sports::power(man[0].wind, .45f, .82f, "SHOT, TOO MUCH AND IT LIFTS");
  }
  std::vector<KeyRow> keys() const override {
    if (own == 0) return {{"W A S D", "Skate"}, {"SPACE", "Hold, let go: shoot"}, {"E", "Pass"}, {"SHIFT", "Push hard"}, {"F", "Go home"}};
    return {{"W A S D", "Skate"}, {"SPACE", "Reach for the puck"}, {"E", "Call for it"}, {"SHIFT", "Push hard"}, {"F", "Go home"}};
  }
  void boots(MB &m, const View &v) const {
    if (!here || !rink) return;
    for (int k = 0; k < 4; k++) {
      const vec2 b{(k & 1 ? 1 : -1) * line(), (k & 2 ? 1 : -1) * MOUTH};
      const vec3 p = world(b);
      if (len(p - v.eye) > 80) continue;
      m.X = mAt(p, rink->yaw + k * 1.9f);
      m.st = S(k & 2 ? 0x4a3626 : 0x23262e, M_PLAIN, .7f);
      m.cyl({-.03f, .06f, 0}, {-.045f, .33f, 0}, .062f, .078f, 10);
      m.roundBox({.045f, .055f, 0}, {.145f, .055f, .055f}, .04f);
      m.st = S(0x17181b, M_RUBBER, .8f);
      m.roundBox({.045f, .014f, 0}, {.155f, .014f, .062f}, .012f);
      m.st = S(0xc8c0b0, M_CLOTH, .95f);
      m.cyl({-.045f, .325f, 0}, {-.046f, .36f, 0}, .084f, .080f, 10);
      m.X = mat4();
    }
  }
};
static FreeSkate freeSkate;
static Shinny shinny;
