// A pumper as Canadian halls have them, part of CarBuild: cab over the engine with a long front overhang, a second row of seats under a raised roof, pump panel, compartments behind roller
// shutters round the tank, hose bed on top. Measures from the builders' drawings of such trucks (wheelbase 5.0 m, 9.5 m long, 2.5 m wide, 3.0 m high). Nobody's badge: the name is "fire" and "fire2" of the city's words.
static constexpr float PUMP_X0 = -.72f, PUMP_X1 = .68f, PUMP_Z = 1.20f, PUMP_TAIL = -4.66f, PUMP_BED = 2.36f, PUMP_TOP = 2.80f;
static vec3 pumpGun() { return {-.42f, 2.72f, 0}; }                       // where the monitor on its roof turns
static vec3 pumpPort(float side) { return {-.05f, 1.02f, side * 1.30f}; }  // where a hose goes on
static Finish pumpSteel() { return S(0xb9bec2, M_METAL, .34f, 0, .75f); }
static Finish pumpTread() { return S(0x9ea3a7, M_METAL, .48f, 0, .6f); }
void word(Mesh &d, const char *s_, vec3 c, vec3 right, float w, float h, unsigned ink, float em = .03f) {  // letters on a plain wall
  MB m(&d);
  const vec3 up{0, 1, 0};
  m.X = mTrans(c) * mQuat(qbasis(right, up));
  Kit::shopName(m, s_, 0, 0, 0, .004f, w, h, ink, em, false);
}
// One side of the box behind: q_ 1 right. Holes nowhere, the shutters lie on it.
void pumpSide(Mesh &d, float q_, int lv) {
  Pen k(&d);
  k.hy = 1.5f;
  const float z = 1.235f, ra = .67f, ax = s.axR, wy = s.wheelR;
  k.m.st = paint;
  Cuts X = cuts(PUMP_TAIL, PUMP_X0 - .02f, lv ? 2.f : .25f, {ax - ra, ax + ra});
  for (int i = 1, m = lv ? 4 : 12; i < m; i++) X.push_back(ax - ra * cosf(PI * i / m));
  std::sort(X.begin(), X.end());
  k.grid(X, lin(0, 1, lv ? 1 : 6), [&](float x, float v) {
    const float e = fabsf(x - ax), y0 = e < ra ? std::max(.52f, wy + sqrtf(ra * ra - e * e)) : .52f;
    return vec3{x, lerp(y0, PUMP_TOP, v), q_ * z};
  });
  k.m.st = dark;  // over the wheel
  k.in = true;
  k.grid(lin(0, PI, lv ? 6 : 14), {0, 1}, [&](float a, float t) { return vec3{ax + cosf(a) * ra, wy + sinf(a) * ra, q_ * lerp(z, .55f, t)}; });
  k.in = false;
  if (lv > 1) return;
  k.m.st = pumpSteel();
  k.grid(lin(0, PI, lv ? 5 : 22), {0, 1, 2}, [&](float a, float t) {
    const float r = ra + (t > .5f ? .045f : -.01f);
    return vec3{ax + cosf(a) * r, wy + sinf(a) * r, q_ * (z + (t > 1.5f ? .004f : .022f))};
  });
}
void shutter(Mesh &d, float x0, float x1, float y0, float y1, float q_) {  // slats of bare aluminium in a frame, a bar to lift it by
  MB m(&d);
  const float z = q_ * 1.237f;
  m.st = pumpSteel();
  const float a = std::min(z, z + q_ * .016f), b = std::max(z, z + q_ * .016f);
  m.bbox({x0, y0 - .035f, a}, {x1, y0, b}), m.bbox({x0, y1, a}, {x1, y1 + .03f, b});
  for (float x : {x0, x1}) m.bbox({x - .022f, y0 - .035f, a}, {x + .022f, y1 + .03f, b});
  if (!hi) {
    m.st = S(0xc2c6c9, M_METAL, .42f, 0, .35f);
    m.bbox({x0, y0, std::min(z, z + q_ * .006f)}, {x1, y1, std::max(z, z + q_ * .006f)});
    return;
  }
  const int N = (int)((y1 - y0) / .052f);
  for (int i = 0; i < N; i++) {
    const float u = lerp(y0, y1, (float)i / N), v = lerp(y0, y1, (i + .84f) / N), w = lerp(y0, y1, (i + 1.f) / N), o = z + q_ * .011f, l = z + q_ * .003f;
    const auto strip_ = [&](float ya, float za, float yb_, float zb) {
      q_ > 0 ? m.quad({x0, ya, za}, {x1, ya, za}, {x1, yb_, zb}, {x0, yb_, zb}) : m.quad({x1, ya, za}, {x0, ya, za}, {x0, yb_, zb}, {x1, yb_, zb});
    };
    m.st = S(0xccd0d3, M_METAL, .42f, 0, .35f), strip_(u, l, lerp(u, v, .5f), o), strip_(lerp(u, v, .5f), o, v, o);
    m.st = S(0x7c8084, M_METAL, .6f, 0, .3f), strip_(v, l, w, l);
  }
  m.st = pumpSteel();
  m.cyl({x0 + .06f, y0 + .05f, z + q_ * .034f}, {x1 - .06f, y0 + .05f, z + q_ * .034f}, .013f, .013f, 8);
  for (float x : {x0 + .10f, x1 - .10f}) m.box({x, y0 + .05f, z + q_ * .02f}, {.02f, .014f, .018f});
}
// The panel he stands before: gauges, levers with coloured tags, capped outlets, the big intake. The driver's side has all of it, the other only what hoses go on.
void pumpPanel(Mesh &d, float q_) {
  MB m(&d);
  const float z = PUMP_Z + .012f;
  const bool all = q_ < 0;
  const auto P = [&](float x, float y, float o_ = 0) { return vec3{x, y, q_ * (z + o_)}; };
  const auto plate_ = [&](float x, float y, float w, float h, unsigned c, float o_ = .004f) { m.st = S(c, M_PLAIN, .4f), m.box(P(x, y, o_), {w, h, .003f}); };
  m.st = S(0xaeb4b8, M_METAL, .30f, 0, .8f);
  m.bbox({PUMP_X0, .66f, q_ > 0 ? PUMP_Z - .02f : -z}, {PUMP_X1, 1.98f, q_ > 0 ? z : -PUMP_Z + .02f});
  if (!hi) {
    m.st = S(0x24272a, M_PLAIN, .5f);
    for (float x : {-.40f, .05f}) m.cyl(P(x, 1.72f), P(x, 1.72f, .02f), .10f, .10f, 8);
    m.cyl(P(.30f, .88f), P(.30f, .88f, .13f), .10f, .10f, 8);
    return;
  }
  const auto gauge = [&](float x, float y, float r, float at_) {
    m.st = chrome, m.cyl(P(x, y), P(x, y, .022f), r * 1.14f, r * 1.10f, 20);
    m.st = S(0xf2f1ea, M_PLAIN, .3f, .02f), m.cyl(P(x, y, .020f), P(x, y, .0235f), r, r, 20);
    m.st = S(0x16181a, M_PLAIN, .5f);
    for (int i = 0; i < 9; i++) {
      const float a = lerp(-.7f, PI + .7f, i / 8.f), c = cosf(a) * -q_ * -1.f, e = sinf(a);
      m.box(P(x + c * r * .82f, y + e * r * .82f, .0245f), {r * .05f, r * .05f, .0008f});
    }
    const float a = lerp(-.7f, PI + .7f, at_);
    m.st = S(0xc01c18, M_PLAIN, .4f);
    m.cyl(P(x, y, .026f), P(x + cosf(a) * r * .72f, y + sinf(a) * r * .72f, .026f), r * .05f, r * .02f, 5);
  };
  const auto cap = [&](float x, float y, float r, float o_) {  // a hose end with its lugs
    m.st = chrome;
    m.cyl(P(x, y), P(x, y, .02f), r * 1.45f, r * 1.45f, 18), m.cyl(P(x, y), P(x, y - r * .3f, o_), r * .95f, r * .95f, 18);
    m.cyl(P(x, y - r * .3f, o_ * .72f), P(x, y - r * .3f, o_ + .012f), r * 1.18f, r * 1.12f, 18);
    for (int i = 0; i < 4; i++) {
      const float a = PI * .5f * i + .4f;
      m.box(P(x + cosf(a) * r * 1.2f, y - r * .3f + sinf(a) * r * 1.2f, o_ * .9f), {r * .16f, r * .16f, .016f});
    }
  };
  if (all) {
    gauge(-.50f, 1.74f, .085f, .55f), gauge(-.27f, 1.74f, .085f, .30f);
    for (int i = 0; i < 6; i++) gauge(-.03f + (i % 3) * .135f, 1.80f - (i / 3) * .135f, .045f, .3f + .08f * i);
    plate_(.52f, 1.72f, .075f, .14f, 0x101214);  // tank level: a column of lamps
    for (int i = 0; i < 6; i++) m.st = S(i < 1 ? 0xd02018 : i < 3 ? 0xe0a018 : 0x2cae4a, M_PLAIN, .3f, .12f), m.box(P(.52f, 1.62f + i * .04f, .009f), {.045f, .013f, .002f});
    static const unsigned tag[] = {0xc8201c, 0xe8b81a, 0x1e5cb8, 0xf0f0ee, 0x1f8a44, 0xe06a1a, 0x7a4a24};
    for (int i = 0; i < 7; i++) {
      const float x = -.60f + i * .19f;
      m.st = S(0x24272a, M_PLAIN, .6f), m.box(P(x, 1.36f, .003f), {.020f, .085f, .004f});
      m.st = chrome, m.cyl(P(x, 1.36f), P(x, 1.345f, .085f), .008f, .008f, 6), m.ball(P(x, 1.345f, .092f), {.019f, .019f, .019f}, 8, 6);
      plate_(x, 1.485f, .055f, .018f, tag[i]);
    }
    plate_(-.02f, 1.56f, .62f, .004f, 0x2a2d30);
  } else {
    gauge(-.45f, 1.74f, .07f, .4f);
    plate_(.10f, 1.74f, .30f, .09f, 0x1c1f22);
    m.st = pumpSteel();
    for (int i = 0; i < 6; i++) m.box(P(.10f, 1.67f + i * .028f, .010f), {.27f, .006f, .004f});  // louvres
  }
  for (float x : {-.50f, -.05f}) cap(x, 1.02f, .042f, .12f), plate_(x, 1.14f, .05f, .016f, x < -.2f ? 0xe8b81a : 0x1e5cb8);
  cap(.36f, .92f, .088f, .15f);
  plate_(.36f, 1.12f, .10f, .018f, 0x8a1016);
  cap(-.27f, .80f, .030f, .07f);
  for (float x : {PUMP_X0 + .03f, PUMP_X1 - .03f})
    for (float y : {.72f, 1.3f, 1.92f}) m.st = chrome, m.cyl(P(x, y), P(x, y, .005f), .009f, .007f, 6);
}
// Folded hose: flat loops side by side. L along x, w across, h high.
static void flatHose(MB &m, vec3 lo, vec3 hi_, int n, unsigned a, unsigned b) {
  for (int i = 0; i < n; i++) {
    const float z0 = lerp(lo.z, hi_.z, (i + .06f) / n), z1 = lerp(lo.z, hi_.z, (i + .94f) / n);
    m.st = S(i & 1 ? b : a, M_CLOTH, .9f);
    m.bbox({lo.x, lo.y, z0}, {hi_.x, hi_.y - .012f * (i % 3), z1});
  }
}
void ladders(MB &m, float z) {  // two of them on edge on the right flank, on their hangers
  const Finish bare_ = S(0xb4b8bc, M_METAL, .36f, 0, .7f);
  for (int e = 0; e < 2; e++) {
    const float w = z + e * .075f, x0 = -4.52f + e * .5f, x1 = -.92f - e * .15f, y0 = 2.36f + e * .03f, y1 = 2.72f - e * .02f;
    m.st = bare_;
    for (float y : {y0, y1}) m.bbox({x0, y - .034f, w - .014f}, {x1, y + .034f, w + .014f});
    if (hi)
      for (float x = x0 + .16f; x < x1 - .1f; x += .31f) m.cyl({x, y0, w}, {x, y1, w}, .015f, .015f, 6, false);
    if (e) m.st = S(0xc01c18, M_PLAIN, .4f), m.bbox({x0 - .01f, y0 - .036f, w - .016f}, {x0 + .14f, y1 + .036f, w + .016f}, 0);
  }
  m.st = pumpSteel();
  for (float x : {-3.8f, -1.6f}) m.bbox({x - .025f, 2.28f, z - .06f}, {x + .025f, 2.80f, z + .115f});
}
void pumpBack(Mesh &d, int lv) {  // everything behind the cab. lv 0 near, 1 middle, 2 far off
  MB m(&d);
  const Finish steel = S(0x17181a, M_PLAIN, .8f);
  if (lv > 1) {
    m.st = steel, m.bbox({PUMP_TAIL, .62f, -.5f}, {3.9f, .9f, .5f});
    m.st = pumpSteel(), m.bbox({PUMP_X0, .66f, -PUMP_Z}, {PUMP_X1, 1.98f, PUMP_Z});
    for (float q_ : {-1.f, 1.f}) pumpSide(d, q_, 2);
    m.st = paint, m.bbox({PUMP_TAIL, PUMP_BED, -1.235f}, {PUMP_X0, PUMP_TOP, 1.235f}, 32 | 16), m.bbox({PUMP_TAIL - .01f, .52f, -1.235f}, {PUMP_TAIL, PUMP_TOP, 1.235f});
    m.st = S(0xc2c6c9, M_METAL, .42f, 0, .35f);
    for (float z : {-1.242f, 1.242f}) m.bbox({-4.52f, .70f, z - .004f}, {-3.30f, 2.2f, z + .004f}), m.bbox({-3.2f, 1.42f, z - .004f}, {-1.8f, 2.2f, z + .004f}), m.bbox({-1.7f, .70f, z - .004f}, {-.86f, 2.2f, z + .004f});
    m.st = S(0xe6c21c, M_PLAIN, .4f), m.bbox({PUMP_TAIL - .016f, .6f, .52f}, {PUMP_TAIL - .012f, 1.5f, 1.2f}), m.bbox({PUMP_TAIL - .016f, .6f, -1.2f}, {PUMP_TAIL - .012f, 1.5f, -.52f});
    return;
  }
  m.st = steel;  // frame, axle, what hangs under it
  for (float z : {-.43f, .43f}) m.bbox({PUMP_TAIL + .05f, .66f, z - .045f}, {4.0f, .92f, z + .045f});
  m.bbox({PUMP_X0, .50f, -.8f}, {PUMP_X1, .70f, .8f});
  if (hi) {
    m.cyl({s.axR, s.wheelR, -.9f}, {s.axR, s.wheelR, .9f}, .09f, .09f, 8), m.ball({s.axR, s.wheelR, 0}, {.25f, .23f, .25f}, 12, 7);
    m.cyl({s.axF, s.wheelR, -.95f}, {s.axF, s.wheelR, .95f}, .065f, .065f, 8), m.cyl({s.axR, .55f, 0}, {.4f, .72f, 0}, .055f, .055f, 8);
    m.st = S(0x3a3c3e, M_METAL, .5f, 0, .4f), m.cyl({.9f, .50f, .62f}, {1.7f, .50f, .62f}, .15f, .15f, 14), m.cyl({.95f, .50f, .62f}, {.95f, .46f, 1.18f}, .055f, .055f, 8);
    m.st = steel;
    for (float z : {-.98f, .98f}) m.box({s.axR - .74f, .42f, z}, {.008f, .24f, .28f}), m.box({s.axF - .72f, .42f, z}, {.008f, .22f, .20f});
  }
  // between cab and box: a dark gap, the panel, the trough above it with the hoses that lie across
  m.st = dark, m.bbox({PUMP_X0 + .02f, .9f, -PUMP_Z + .03f}, {PUMP_X1 - .02f, 2.0f, PUMP_Z - .03f});
  for (float q_ : {-1.f, 1.f}) pumpPanel(d, q_);
  m.st = pumpTread();
  for (float q_ : {-1.f, 1.f}) {  // the step he stands on
    const float a = q_ * .98f, b = q_ * 1.25f;
    m.bbox({PUMP_X0, .56f, std::min(a, b)}, {PUMP_X1, .61f, std::max(a, b)});
    if (hi)
      for (int i = 0; i < 9; i++) m.box({lerp(PUMP_X0 + .08f, PUMP_X1 - .08f, i / 8.f), .613f, q_ * 1.115f}, {.012f, .003f, .10f});
  }
  m.bbox({PUMP_X0, 1.98f, -PUMP_Z}, {PUMP_X1, 2.03f, PUMP_Z});
  const float xa = PUMP_X0 + .56f;  // the trough lies in front of it, the monitor behind
  for (float x : {xa, xa + .27f, xa + .54f, PUMP_X1 - .02f}) m.bbox({x - .012f, 2.03f, -PUMP_Z + .01f}, {x + .012f, 2.50f, PUMP_Z - .01f});
  if (hi) {
    static const unsigned C[3][2] = {{0xd8b21c, 0xc49e14}, {0xc4342a, 0xa8281f}, {0xe2dfd2, 0xcfcbbb}};
    for (int b = 0; b < 3; b++) {
      const float a = b < 2 ? xa + .27f * b + .02f : xa + .56f, e = b < 2 ? a + .23f : PUMP_X1 - .04f;
      for (int i = 0; i < 6; i++) {  // the ends of the folds show on either side
        m.st = S(C[b][i & 1], M_CLOTH, .9f);
        const float y = 2.035f + i * .066f;
        m.bbox({a, y, -1.18f + .012f * (i & 1)}, {e, y + .060f, 1.18f - .012f * (i & 1)});
        for (float q_ : {-1.f, 1.f}) m.cyl({a, y + .030f, q_ * 1.18f}, {e, y + .030f, q_ * 1.18f}, .030f, .030f, 7, true);
      }
      m.st = chrome;  // the nozzle of each
      m.cyl({(a + e) * .5f, 2.455f, -1.02f}, {(a + e) * .5f, 2.455f, -.74f}, .036f, .022f, 10);
    }
    m.st = S(0x232528, M_CLOTH, .85f), m.bbox({xa - .02f, 2.50f, -.62f}, {PUMP_X1, 2.52f, PUMP_Z - .02f});  // the cover, folded back over half of it
  } else
    m.st = S(0xc4a832, M_CLOTH, .9f), m.bbox({xa, 2.03f, -1.18f}, {PUMP_X1, 2.44f, 1.18f});
  m.st = pumpTread(), m.bbox({PUMP_X0, 2.03f, -PUMP_Z + .02f}, {xa - .012f, 2.42f, PUMP_Z - .02f});
  // the box
  for (float q_ : {-1.f, 1.f}) {
    pumpSide(d, q_, hi ? 0 : 1);
    shutter(d, -1.70f, -.84f, .66f, 2.22f, q_), shutter(d, -3.20f, -1.80f, 1.40f, 2.22f, q_), shutter(d, -4.54f, -3.30f, .66f, 2.22f, q_);
    m.st = S(0xf4f4f0, M_PLAIN, .28f);  // a white band that shines back, with a gold line on either side
    const float z = q_ * 1.262f;
    m.bbox({PUMP_TAIL, 1.16f, std::min(q_ * 1.236f, z)}, {PUMP_X0 - .02f, 1.31f, std::max(q_ * 1.236f, z)});
    m.st = S(0xc9a02c, M_METAL, .35f, 0, .3f);
    for (float y : {1.145f, 1.325f}) m.bbox({PUMP_TAIL, y - .009f, std::min(q_ * 1.236f, z)}, {PUMP_X0 - .02f, y + .009f, std::max(q_ * 1.236f, z)});
    m.st = pumpTread();
    for (vec2 e : {vec2{PUMP_TAIL, s.axR - .68f}, vec2{s.axR + .68f, PUMP_X0}}) m.bbox({e.x, .49f, std::min(q_ * 1.0f, q_ * 1.245f)}, {e.y, .525f, std::max(q_ * 1.0f, q_ * 1.245f)});
    m.st = pumpTread(), m.bbox({PUMP_TAIL, PUMP_TOP, std::min(q_ * .92f, q_ * 1.24f)}, {PUMP_X0, PUMP_TOP + .015f, std::max(q_ * .92f, q_ * 1.24f)});
    m.st = paint, m.bbox({PUMP_TAIL, PUMP_BED, std::min(q_ * .92f, q_ * .95f)}, {PUMP_X0, PUMP_TOP, std::max(q_ * .92f, q_ * .95f)});
  }
  m.st = paint;
  m.quad({PUMP_X0, .56f, -1.235f}, {PUMP_X0, .56f, 1.235f}, {PUMP_X0, PUMP_TOP, 1.235f}, {PUMP_X0, PUMP_TOP, -1.235f});
  m.quad({PUMP_X0 - .01f, PUMP_BED, 1.235f}, {PUMP_X0 - .01f, PUMP_BED, -1.235f}, {PUMP_X0 - .01f, PUMP_TOP, -1.235f}, {PUMP_X0 - .01f, PUMP_TOP, 1.235f});
  m.st = pumpTread(), m.bbox({PUMP_TAIL, PUMP_BED - .03f, -.95f}, {PUMP_X0, PUMP_BED, .95f});
  if (hi) {  // two sorts of supply line, flaked, and a divider
    flatHose(m, {PUMP_TAIL + .04f, PUMP_BED, -.90f}, {-1.05f, PUMP_BED + .30f, .02f}, 9, 0xd9b41e, 0xc7a216);
    flatHose(m, {PUMP_TAIL + .04f, PUMP_BED, .08f}, {-1.05f, PUMP_BED + .24f, .90f}, 11, 0xe4e1d5, 0xd3cfc0);
    for (int j = 0; j < 4; j++)  // the folds, seen from behind
      for (int i = 0; i < 20; i++) {
        const bool y_ = i < 9;
        const float z = y_ ? lerp(-.90f, .02f, (i + .5f) / 9) : lerp(.08f, .90f, (i - 8.5f) / 11), w = y_ ? .043f : .031f;
        m.st = S(y_ ? (j & 1 ? 0xd9b41e : 0xbd9812) : (j & 1 ? 0xe4e1d5 : 0xc6c2b2), M_CLOTH, .9f);
        m.cyl({PUMP_TAIL + .05f, PUMP_BED + .035f + j * (y_ ? .072f : .058f), z - w}, {PUMP_TAIL + .05f, PUMP_BED + .035f + j * (y_ ? .072f : .058f), z + w}, y_ ? .034f : .027f, y_ ? .034f : .027f, 7, true);
      }
    m.st = pumpSteel(), m.bbox({PUMP_TAIL + .02f, PUMP_BED, .04f}, {-1.0f, PUMP_TOP - .04f, .06f});
  } else
    m.st = S(0xd6b842, M_CLOTH, .9f), m.bbox({PUMP_TAIL + .04f, PUMP_BED, -.9f}, {-1.05f, PUMP_BED + .28f, .9f});
  ladders(m, 1.275f);
  m.st = S(0x17181a, M_RUBBER, .6f);  // on the left the hard suction in its trough
  m.cyl({-4.35f, 2.54f, -1.345f}, {-1.05f, 2.54f, -1.345f}, .082f, .082f, hi ? 14 : 7);
  if (hi) {
    for (int i = 0; i < 22; i++) m.cyl({-4.2f + i * .14f, 2.54f, -1.345f}, {-4.17f + i * .14f, 2.54f, -1.345f}, .088f, .088f, 12, false);
    m.st = chrome;
    for (float x : {-4.42f, -1.06f}) m.cyl({x, 2.54f, -1.345f}, {x + .09f, 2.54f, -1.345f}, .100f, .100f, 14);
  }
  m.st = pumpSteel();
  for (float x : {-3.9f, -2.7f, -1.5f}) m.bbox({x - .02f, 2.44f, -1.445f}, {x + .02f, 2.47f, -1.235f}), m.bbox({x - .02f, 2.44f, -1.46f}, {x + .02f, 2.58f, -1.44f});
  // the tail: stripes that point to the middle, a locker, lamps in stacks, a step and rails
  const float x = PUMP_TAIL;
  m.st = paint, m.quad({x, .52f, 1.235f}, {x, .52f, -1.235f}, {x, PUMP_BED, -1.235f}, {x, PUMP_BED, 1.235f});
  for (float q_ : {-1.f, 1.f}) m.quad({x, PUMP_BED, q_ > 0 ? 1.235f : -.92f}, {x, PUMP_BED, q_ > 0 ? .92f : -1.235f}, {x, PUMP_TOP, q_ > 0 ? .92f : -1.235f}, {x, PUMP_TOP, q_ > 0 ? 1.235f : -.92f});
  const float o1 = x - .004f;
  for (float q_ : {-1.f, 1.f})
    for (int i = hi ? -7 : -3; i < (hi ? 12 : 5); i++) {  // each a band that falls outwards, cut to the field between .52 and 1.22, up to 2.20
      const float st_ = hi ? .152f : .34f, za = .52f, zb = 1.225f, ya = .60f, yb_ = 2.26f, h0 = ya + i * 2 * st_ + .7f, fall = -.72f;
      const auto Y = [&](float z, float up) { return clampf(h0 + up + fall * (z - za), ya, yb_); };
      const vec3 a{o1, Y(za, 0), q_ * za}, b{o1, Y(zb, 0), q_ * zb}, c{o1, Y(zb, st_), q_ * zb}, e{o1, Y(za, st_), q_ * za};
      if (a.y >= e.y - .001f && b.y >= c.y - .001f) continue;
      m.st = S(0xe9cf1c, M_PLAIN, .28f, .02f);
      q_ > 0 ? m.quad(b, a, e, c) : m.quad(a, b, c, e);
    }
  m.st = S(0xc2c6c9, M_METAL, .42f, 0, .35f);
  m.bbox({x - .014f, .86f, -.47f}, {x, 1.98f, .47f});
  if (hi) {
    m.st = S(0x5c6064, M_METAL, .6f, 0, .4f);
    for (int i = 1; i < 21; i++) m.box({x - .0145f, .86f + i * .0535f, 0}, {.001f, .004f, .45f});
    m.st = pumpSteel();
    m.cyl({x - .045f, .92f, -.38f}, {x - .045f, .92f, .38f}, .013f, .013f, 8);
    for (float z : {-.50f, .50f}) m.cyl({x - .07f, 1.05f, z}, {x - .07f, 2.30f, z}, .016f, .016f, 8), m.cyl({x, 1.06f, z}, {x - .07f, 1.06f, z}, .013f, .013f, 6), m.cyl({x, 2.29f, z}, {x - .07f, 2.29f, z}, .013f, .013f, 6);
    m.cyl({x - .06f, 2.42f, -.80f}, {x - .06f, 2.42f, .80f}, .016f, .016f, 8);
    for (float z : {-.80f, .80f}) m.cyl({x, 2.42f, z}, {x - .06f, 2.42f, z}, .013f, .013f, 6);
    word(d, gTown.say("fire2", "FIRE").c_str(), {x - .016f, 2.10f, 0}, {0, 0, 1}, .80f, .17f, 0xf4f2ea);
  }
  m.st = pumpTread();
  m.bbox({x - .13f, .47f, -1.20f}, {x, .53f, 1.20f});
  for (float q_ : {-1.f, 1.f})  // folding steps up to the bed
    for (float y : {1.02f, 1.42f, 1.82f})
      if (hi) m.bbox({x - .15f, y, q_ * .60f - .10f}, {x - .02f, y + .022f, q_ * .60f + .10f});
}
// Lamps: what burns with the siren is in two halves that take turns, red on one side while the other is white.
void pumpLamps() {
  MB m(&o.body), hot[2] = {MB(&o.lit[LT_RED]), MB(&o.lit[LT_BLUE])};
  const auto rb = [&](MB &b, vec3 c, vec3 h, float r_) { hi ? b.roundBox(c, h, r_) : b.box(c, h); };
  const int seg = hi ? 12 : 6;
  const auto warn = [&](vec3 c, vec3 h, int side, bool white = false) {
    if (hi) m.st = S(0x24272a, M_PLAIN, .5f), m.box(c, h * 1.0f + vec3{h.x < .02f ? 0.f : .012f, .012f, h.z < .02f ? 0.f : .012f});
    const vec3 e{h.x + (h.x < .02f ? .006f : 0), h.y, h.z + (h.z < .02f ? .006f : 0)};
    m.st = S(white ? 0xd4d8da : 0x8c1218, M_PLAIN, .14f), m.box(c, e);
    MB &l = hot[side & 1];
    l.st = S(white ? 0xf6f8ff : 0xff2014, M_GLOW, .4f, white ? .45f : .6f), l.box(c, e + vec3{.003f, .003f, .003f});
  };
  const float roof = 2.56f;
  m.st = S(0x1a1c1e, M_PLAIN, .5f);  // the bar over the windscreen
  rb(m, {3.66f, roof + .10f, 0}, {.17f, .022f, .93f}, .015f);
  for (float z : {-.6f, .6f}) m.box({3.66f, roof + .045f, z}, {.05f, .05f, .03f});
  for (int i = 0; i < 6; i++) {
    const float z = -.78f + i * .312f;
    const bool white = i == 1 || i == 4;
    m.st = S(white ? 0xd8dcde : 0x941418, M_PLAIN, .1f);
    rb(m, {3.66f, roof + .165f, z}, {.155f, .045f, .148f}, .02f);
    MB &l = hot[(i < 3) ^ white];
    l.st = S(white ? 0xf6f8ff : 0xff2014, M_GLOW, .4f, white ? .5f : .7f), rb(l, {3.66f, roof + .165f, z}, {.158f, .047f, .150f}, .02f);
  }
  for (float q_ : {-1.f, 1.f}) {
    const int a = q_ > 0;
    warn({4.285f, 1.405f, q_ * .76f}, {.012f, .055f, .17f}, a);
    warn({1.02f, 2.66f, q_ * 1.135f}, {.10f, .05f, .012f}, a), warn({3.30f, 1.03f, q_ * 1.245f}, {.08f, .035f, .012f}, a);
    warn({-.98f, 2.66f, q_ * 1.24f}, {.10f, .05f, .012f}, a), warn({-4.42f, 2.62f, q_ * 1.24f}, {.10f, .05f, .012f}, !a, true);
    warn({PUMP_TAIL - .008f, 2.60f, q_ * 1.08f}, {.012f, .06f, .10f}, a), warn({PUMP_TAIL - .008f, 1.60f, q_ * 1.08f}, {.012f, .05f, .09f}, !a);
    m.st = S(0x1a1c1e, M_PLAIN, .5f), m.cyl({-4.48f, PUMP_TOP + .01f, q_ * 1.08f}, {-4.48f, PUMP_TOP + .06f, q_ * 1.08f}, .085f, .085f, seg);  // beacons at the rear corners
    m.st = S(0x941418, M_PLAIN, .1f), m.cyl({-4.48f, PUMP_TOP + .06f, q_ * 1.08f}, {-4.48f, PUMP_TOP + .17f, q_ * 1.08f}, .078f, .066f, seg);
    MB &l = hot[!a];
    l.st = S(0xff2014, M_GLOW, .4f, .7f), l.cyl({-4.48f, PUMP_TOP + .06f, q_ * 1.08f}, {-4.48f, PUMP_TOP + .173f, q_ * 1.08f}, .080f, .068f, seg);
  }
  // headlamps in bright frames beside the grille, turn signals at the corners
  for (float q_ : {-1.f, 1.f}) {
    m.st = chrome, rb(m, {4.283f, 1.275f, q_ * .765f}, {.030f, .215f, .215f}, .02f);
    m.st = S(0x15171a, M_PLAIN, .4f), m.box({4.312f, 1.195f, q_ * .765f}, {.006f, .075f, .185f});
    MB l(&o.part[q_ < 0 ? VP_LAMP_L : VP_LAMP_R]), g(&o.lit[q_ < 0 ? LT_HEAD_L : LT_HEAD_R]), day(&o.lit[q_ < 0 ? LT_DAY_L : LT_DAY_R]);
    for (float z : {.68f, .85f}) {
      l.st = S(0xe2e8ec, M_METAL, .12f, 0, .6f), rb(l, {4.318f, 1.195f, q_ * z}, {.008f, .062f, .072f}, .006f);
      g.st = S(0xfff6e6, M_GLOW, .5f, .55f), rb(g, {4.326f, 1.195f, q_ * z}, {.006f, .056f, .066f}, .005f);
      day.st = S(0xf4f8ff, M_GLOW, .4f, .12f), day.box({4.329f, 1.250f, q_ * z}, {.004f, .007f, .060f});
    }
    m.st = S(0xc46a12, M_PLAIN, .15f), rb(m, {4.20f, 1.195f, q_ * 1.125f}, {.085f, .058f, .075f}, .02f);
    MB t(&o.lit[q_ < 0 ? LT_IND_L : LT_IND_R]);
    t.st = S(0xff9a1e, M_GLOW, .4f, .35f), rb(t, {4.20f, 1.195f, q_ * 1.125f}, {.088f, .060f, .078f}, .02f);
    const auto lens = [&](float y, unsigned c0, int lt, unsigned c1, float e) {
      m.st = S(c0, M_PLAIN, .1f), rb(m, {PUMP_TAIL - .02f, y, q_ * 1.08f}, {.012f, .048f, .092f}, .008f);
      MB n_(&o.lit[lt]);
      n_.st = S(c1, M_GLOW, .4f, e), rb(n_, {PUMP_TAIL - .024f, y, q_ * 1.08f}, {.012f, .046f, .088f}, .008f);
    };
    m.st = chrome, rb(m, {PUMP_TAIL - .006f, 1.05f, q_ * 1.08f}, {.014f, .235f, .115f}, .01f);
    lens(1.215f, 0x9a1016, LT_TAIL, 0xa80f12, 0), lens(1.215f, 0x9a1016, LT_BRAKE, 0xff2214, .28f), lens(1.105f, 0x9a1016, LT_BRAKE, 0xff2214, .28f);
    lens(.995f, 0xc46a12, q_ < 0 ? LT_IND_L : LT_IND_R, 0xff9a1e, .3f), lens(.885f, 0xc9ced0, LT_REV, 0xf4f8ff, .25f);
  }
  if (hi) {
    MB l(&o.lit[LT_TAIL]);
    for (float z : {-.5f, -.12f, 0.f, .12f, .5f}) {
      m.st = S(0xc46a12, M_PLAIN, .15f), rb(m, {3.98f, 2.545f, z}, {.04f, .016f, .035f}, .01f);
      l.st = S(0xffa02a, M_GLOW, .4f, .10f), rb(l, {3.98f, 2.545f, z}, {.042f, .018f, .037f}, .01f);
    }
  }
  o.head = {4.32f, 1.195f, .77f}, o.tail = {PUMP_TAIL, 1.2f, 1.08f};
}
void pumper() {
  const std::string whose = gTown.say("fire", ""), fire2 = gTown.say("fire2", "FIRE"), name = whose.empty() ? fire2 : whose + " " + fire2;
  const CarDef &c = sh.d;
  hasLid[0] = hasLid[1] = false;
  seatF = S(0x23262a, M_PLAIN, .65f), inner = S(0x54575a, M_PLAIN, .8f);
  setHelm(.42f, .32f);
  o.helmTilt = 1.0f, o.helmR = .225f;
  const float t1 = sh.uOf(4.04f);
  const auto skin = [&](Pen &k, float x0, float x1) {
    k.grid(cols(x0, x1), rows(), [&](float x, float v) {
      const float u = sh.uOf(x);
      return sh.tub(u, row(u, std::max(c.yb, low(x)), v));
    });
  };
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    k.grid(cuts(0, t1, step), hi ? lin(c.yb, sh.sh(0) - c.rs, 8) : lin(c.yb, sh.sh(0) - c.rs, 2), [&](float t, float w) { return F(t, w); });
    k.grid(lin(0, t1, n(10)), {0, 1}, [&](float t, float v) {
      const vec3 p = F(t, sh.sh(t) - c.rs), q_ = sh.screen(false, clampf(p.z / sh.G(0, 0).z, 0, 1), 0);
      return lerp(p, q_, v);
    });
    skin(k, 1.885f, 3.155f), skin(k, .76f, .985f);
    k.grid({0, .4f, .8f, 1.15f}, {c.yb, 1.1f, sh.sh(sh.L)}, [&](float t, float w) { return B(t, w); });
  });
  lipAndWell(o.body, false);
  const Edge a = line(4.03f, 4.03f), b = line(3.165f, 3.165f), e = line(1.875f, 1.875f), g = line(.995f, .995f);
  door(0, b, a, inner, 3.32f, 1.36f), door(1, g, e, inner, 1.72f, 1.36f);
  o.pivot[VP_DOOR_FL] = {4.03f, 1.4f, -1.22f}, o.pivot[VP_DOOR_FR] = {4.03f, 1.4f, 1.22f};
  o.pivot[VP_DOOR_RL] = {1.875f, 1.4f, -1.22f}, o.pivot[VP_DOOR_RR] = {1.875f, 1.4f, 1.22f};
  glasshouse({{{0, .07f, 0}, {2, 3.24f, 3.24f}, 0}, {{2, 2.98f, 2.98f}, {2, 2.10f, 2.10f}, -1}, {{2, 1.80f, 1.80f}, {2, 1.07f, 1.07f}, 1}}, .80f, .87f, trim, paint, false);
  wipers();
  {  // back wall, and the roof that is higher over the second row
    Pen k(&o.body);
    k.m.st = paint;
    k.grid(cuts(-1, 1, hi ? .25f : 1), {0, .5f, 1}, [&](float b_, float h) { return sh.screen(true, b_, h); });
    k.hy = 0;
    const float x0 = .745f, x1 = 3.02f, x2 = 3.26f, Y0 = 2.44f, Y1 = 2.80f;
    k.grid(hi ? Cuts{x0, x0 + .02f, 1.3f, 1.9f, 2.5f, x1 - .03f, x1, x1 + .06f, x1 + .12f, x1 + .18f, x2} : Cuts{x0, x1, x2}, hi ? Cuts{-1, -.995f, -.985f, -.965f, -.93f, -.5f, 0, .5f, .93f, .965f, .985f, .995f, 1} : Cuts{-1, -.96f, 0, .96f, 1}, [&](float x, float b_) {
      const float up = 1 - smooth(x1 - .04f, x2, x), q_ = sqrtf(std::max(0.f, 1 - powf(fabsf(b_), 40))) * (x < x0 + .01f ? .96f : 1);
      return vec3{x, Y0 + (Y1 - Y0) * up * q_ + .02f * up * (1 - b_ * b_), b_ * lerp(1.09f, 1.125f, smooth(1, .9f, fabsf(b_)) * 0 + 1 - q_)};
    });
    k.m.st = paint;
    k.m.quad({x0, Y0 - .02f, 1.12f}, {x0, Y0 - .02f, -1.12f}, {x0, Y1, -1.09f}, {x0, Y1, 1.09f});
  }
  // inside: tunnel over the engine, four seats behind that look forward, bottles of air in their backs
  seats({s.seat}, 0);
  cockpit(4.02f, .80f, 1.66f, 1.08f, inner, .98f, false);
  if (hi) {
    MB m(&o.body);
    m.st = S(0x3a3d40, M_PLAIN, .75f), m.roundBox({2.85f, 1.24f, 0}, {.85f, .27f, .40f}, .07f);
    m.st = S(0x17191b, M_PLAIN, .5f), m.roundBox({3.42f, 1.62f, .05f}, {.10f, .13f, .17f}, .02f);  // switches for lights and siren
    for (int i = 0; i < 6; i++) m.st = S(i < 3 ? 0xc8201c : 0xd8dcde, M_PLAIN, .4f, .10f), m.box({3.318f, 1.68f - (i / 3) * .06f, -.05f + (i % 3) * .10f}, {.003f, .018f, .030f});
    for (float z : {-.78f, -.27f, .27f, .78f}) {
      seat(o.body, {1.18f, 1.40f, z}, .21f, seatF, .10f, .34f, false);
      m.st = S(0xd8b21c, M_PLAIN, .4f), m.cyl({.96f, 1.52f, z}, {.94f, 1.98f, z}, .075f, .075f, 10);
    }
  }
  mirrors(3.98f, 2.02f, chrome, {.05f, .25f, .105f}, true);
  {  // the front bumper, half a metre out: stripes, a tray for hose, siren and horns
    Mesh &d = o.part[VP_BUMP_F];
    MB m(&d);
    const float y0 = .50f, y1 = .80f;
    const vec2 q[] = {{4.24f, 1.24f}, {4.58f, 1.24f}, {4.75f, .98f}, {4.75f, 0}, {4.75f, -.98f}, {4.58f, -1.24f}, {4.24f, -1.24f}};
    for (int i = 0; i < 6; i++) {
      const vec2 A = q[i], B_ = q[i + 1];
      const int N = hi ? (i == 2 || i == 3 ? 6 : 2) : 1;
      for (int j = 0; j < N; j++) {
        const vec2 u = A + (B_ - A) * ((float)j / N), v = A + (B_ - A) * ((j + 1.f) / N);
        m.st = paint, m.quad({v.x, y0, v.y}, {u.x, y0, u.y}, {u.x, y1, u.y}, {v.x, y1, v.y});
        if (hi && i > 0 && i < 5) {
          const vec2 w = u + (v - u) * .55f, l = (v - u) * (i < 3 ? -.35f : .35f), nn = norm(vec2{-(v - u).y, (v - u).x}) * -.004f;
          const auto P = [&](vec2 p, float y) { return vec3{p.x + fabsf(nn.x), y, p.y + nn.y * 0}; };
          m.st = S(0xe9cf1c, M_PLAIN, .28f, .02f), m.quad(P(w, y0 + .02f), P(u, y0 + .02f), P(u + l * .6f, y1 - .03f), P(w + l * .6f, y1 - .03f));
        }
      }
    }
    m.st = pumpTread();
    for (int i = 0; i < 3; i++) m.quad({q[i].x, y1, q[i].y}, {q[i + 1].x, y1, q[i + 1].y}, {q[5 - i].x, y1, q[5 - i].y}, {q[6 - i].x, y1, q[6 - i].y}), m.quad({q[6 - i].x, y0, q[6 - i].y}, {q[5 - i].x, y0, q[5 - i].y}, {q[i + 1].x, y0, q[i + 1].y}, {q[i].x, y0, q[i].y});
    if (hi) {
      m.st = S(0x202326, M_PLAIN, .6f), m.bbox({4.36f, y1, -.42f}, {4.70f, y1 + .035f, .42f});
      flatHose(m, {4.38f, y1 + .03f, -.38f}, {4.68f, y1 + .075f, .38f}, 7, 0xd9b41e, 0xc7a216);
      m.st = chrome;  // the siren that growls, a drum with a grille; two horns
      m.cyl({4.42f, y1 + .13f, -.80f}, {4.72f, y1 + .13f, -.80f}, .115f, .125f, 20), m.cyl({4.50f, y1, -.80f}, {4.50f, y1 + .06f, -.80f}, .05f, .05f, 10);
      m.st = S(0x1a1c1e, M_METAL, .5f), m.cyl({4.722f, y1 + .13f, -.80f}, {4.726f, y1 + .13f, -.80f}, .102f, .102f, 20);
      m.st = chrome;
      for (int i = 0; i < 8; i++) m.box({4.728f, y1 + .13f, -.80f}, {.002f, .004f + .098f * fabsf(cosf(i * PI / 8)), .004f + .098f * fabsf(sinf(i * PI / 8))});
      for (float z : {.62f, .92f}) m.cyl({4.42f, y1 + .06f, z}, {4.62f, y1 + .06f, z}, .018f, .030f, 10), m.cyl({4.62f, y1 + .06f, z}, {4.74f, y1 + .06f, z}, .030f, .075f, 14);
      for (float z : {-.62f, .62f}) m.st = S(0x1a1c1e, M_PLAIN, .6f), m.cyl({4.745f, .64f, z}, {4.758f, .64f, z}, .062f, .062f, 14);
    }
    o.plateOn[0] = VP_BUMP_F;
    o.plate[0] = mTrans({4.757f, .64f, 0}) * mQuat(qbasis({0, 0, -1}, {0, 1, 0}));
  }
  {  // grille
    MB m(&o.body);
    m.st = chrome, hi ? m.roundBox({4.28f, 1.24f, 0}, {.035f, .36f, .47f}, .03f) : m.box({4.28f, 1.24f, 0}, {.035f, .36f, .47f});
    m.st = S(0x0c0d0e, M_PLAIN, .8f), m.box({4.316f, 1.21f, 0}, {.004f, .285f, .41f});
    m.st = S(0xb4b9bd, M_METAL, .25f, 0, .85f);
    for (int i = 0; i < (hi ? 11 : 3); i++) m.box({4.322f, lerp(.95f, 1.47f, i / (hi ? 10.f : 2.f)), 0}, {.006f, hi ? .008f : .03f, .41f});
    if (hi)
      for (float z : {-.205f, 0.f, .205f}) m.box({4.324f, 1.21f, z}, {.006f, .285f, .010f});
    if (hi) word(o.body, fire2.c_str(), {4.3365f, 1.555f, 0}, {0, 0, -1}, .60f, .062f, 0x8c1218);
    m.st = pumpTread();  // steps under the doors
    for (float q_ : {-1.f, 1.f})
      for (vec2 x : {vec2{3.20f, 4.02f}, vec2{1.0f, 1.86f}}) m.bbox({x.x, .44f, std::min(q_ * .95f, q_ * 1.245f)}, {x.y, .50f, std::max(q_ * .95f, q_ * 1.245f)});
    m.st = S(0xc8ccd0, M_METAL, .25f, 0, .85f);  // long bars to pull oneself up by
    if (hi)
      for (float q_ : {-1.f, 1.f})
        for (float x : {3.125f, 1.935f}) m.cyl({x, 1.10f, q_ * 1.285f}, {x, 2.02f, q_ * 1.285f}, .016f, .016f, 8), m.cyl({x, 1.12f, q_ * 1.23f}, {x, 1.12f, q_ * 1.285f}, .012f, .012f, 6), m.cyl({x, 2.0f, q_ * 1.18f}, {x, 2.0f, q_ * 1.285f}, .012f, .012f, 6);
  }
  // the band runs on over doors and flanks, FIRE stands on the front doors
  const auto band_ = [&](Pen &k, float x0, float x1) {
    k.m.st = S(0xf4f4f0, M_PLAIN, .28f), k.grid(cuts(x0, x1, .2f), {1.16f, 1.31f}, [&](float x, float w) { return sh.side(x, w, .005f); });
    k.m.st = S(0xc9a02c, M_METAL, .35f, 0, .3f);
    for (float y : {1.145f, 1.325f}) k.grid(cuts(x0, x1, .2f), {y - .009f, y + .009f}, [&](float x, float w) { return sh.side(x, w, .005f); });
  };
  pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) { band_(k, 3.18f, 4.015f); });
  pair(o.part[VP_DOOR_RL], o.part[VP_DOOR_RR], [&](Pen &k) { band_(k, 1.01f, 1.86f); });
  both(o.body, [&](Pen &k) { band_(k, 1.885f, 3.155f), band_(k, .77f, .985f); });
  if (hi)
    for (float q_ : {-1.f, 1.f})
    {
      Mesh &on = o.part[q_ < 0 ? VP_DOOR_FL : VP_DOOR_FR];
      word(on, fire2.c_str(), {3.66f, .80f, q_ * 1.262f}, {q_, 0, 0}, .56f, .19f, 0xf4f2ea);
      if (!whose.empty()) word(on, whose.c_str(), {3.66f, .99f, q_ * 1.262f}, {q_, 0, 0}, .62f, .075f, 0xf4f2ea);
      word(o.body, name.c_str(), {2.02f, 2.60f, q_ * 1.127f}, {q_, 0, 0}, 1.60f, .15f, 0xf4f2ea);
    }
  pumpBack(o.body, hi ? 0 : 1);
  pumpLamps();
  o.plateOn[1] = -1;
  o.plate[1] = mTrans({PUMP_TAIL - .018f, .70f, 0}) * mQuat(qbasis({0, 0, 1}, {0, 1, 0}));
}
// What turns on its roof: a base, an elbow, the barrel along x. part 0 the foot, 1 the head about pumpGun()
static void monitor(Mesh &d, int part) {
  MB m(&d);
  const Finish red = S(0xb01a18, M_PLAIN, .35f), met = S(0xc4c9cd, M_METAL, .25f, 0, .85f);
  if (!part) {
    const vec3 g = pumpGun();
    m.st = met, m.cyl({g.x, 2.42f, 0}, {g.x, g.y - .06f, 0}, .062f, .062f, 14), m.cyl({g.x, 2.42f, 0}, {g.x, 2.45f, 0}, .12f, .12f, 14);
    return;
  }
  m.st = red, m.ball({0, 0, 0}, {.085f, .085f, .085f}, 14, 9), m.cyl({0, -.09f, 0}, {0, 0, 0}, .075f, .075f, 14);
  m.st = met, m.cyl({0, 0, 0}, {.42f, 0, 0}, .055f, .045f, 14);
  m.st = S(0x17191b, M_PLAIN, .5f), m.cyl({.42f, 0, 0}, {.60f, 0, 0}, .062f, .070f, 14), m.cyl({.50f, 0, 0}, {.53f, 0, 0}, .078f, .078f, 14);
  m.st = red, m.cyl({-.05f, .02f, 0}, {-.30f, .06f, 0}, .014f, .014f, 6), m.cyl({-.30f, .06f, -.09f}, {-.30f, .06f, .09f}, .016f, .016f, 8);
}
