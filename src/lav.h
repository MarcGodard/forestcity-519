// ============================================================================
//  THE LAV FROM OXFORD STREET
//     An eight wheeled armoured vehicle of the LAV 6.0 class, as built in
//     London: 7.83 m long, 3.25 wide, 3.27 to the top of the sight, 28.6 t.
//     One more kind of car (VK_LAV) with four contact points: crash.h works out
//     where eight wheels carry it, this has the shape.
//     Body frame as every vehicle: +x nose, +y up, +z right, road at y 0.
// ============================================================================
static const vec3 LAV_RING{-.55f, 2.15f, 0}, LAV_GUN{.86f, .33f, 0};  // turret ring; where the gun tilts, from there
static const float LAV_BARREL = 2.45f, LAV_R = .59f, LAV_TRACK = 1.25f;
static const float LAV_AX[4] = {2.20f, .90f, -.52f, -1.82f};  // the first two steer
static const float LAV_BUMP = .20f;                           // how far above its place at rest a wheel can go

struct LavArt {
  static Finish coat(float k = 1) { return S(vec3{.200f, .213f, .163f} * k, M_PLAIN, .82f); }
  static Finish iron() { return S(0x2e2f2c, M_METAL, .6f, 0, .4f); }
  static Finish glass() { return S(0x10161a, M_METAL, .1f, 0, .4f); }
  // A flat plate that looks away from `in`, whichever way round it is given.
  static void plate(MB &m, vec3 a, vec3 b, vec3 c, vec3 d, vec3 in) {
    vec3 n = cross(b - a, c - a);
    if (dot(n, n) < 1e-9f) n = cross(c - a, d - a);
    if (dot(n, (a + b + c + d) * .25f - in) < 0)
      m.quad(d, c, b, a);
    else
      m.quad(a, b, c, d);
  }
  static void bolts(MB &m, vec3 a, vec3 b, int n, vec3 out, float r = .022f) {
    for (int i = 0; i < n; i++) {
      const vec3 p = lerp(a, b, n > 1 ? i / (n - 1.f) : .5f);
      m.cyl(p, p + out * .018f, r, r * .8f, 6);
    }
  }
  // Cross-section of the hull, right half from the belly up: keel, under the sponson at the hull and at its edge, shoulder, edge of the roof.
  struct Rib {
    float x;
    vec2 p[5];  // z, y
  };
  static vec3 on(const Rib &r, int i, float s) { return {r.x, r.p[i].y, r.p[i].x * s}; }
  static const std::vector<Rib> &ribs() {
    static const std::vector<Rib> r = {{3.86f, {{.98f, 1.12f}, {1.12f, 1.16f}, {1.30f, 1.20f}, {1.32f, 1.42f}, {1.24f, 1.48f}}},
                                       {3.05f, {{.82f, .74f}, {.92f, 1.10f}, {1.46f, 1.20f}, {1.48f, 1.55f}, {1.30f, 1.70f}}},
                                       {2.20f, {{.76f, .54f}, {.86f, 1.34f}, {1.50f, 1.34f}, {1.50f, 1.68f}, {1.28f, 1.92f}}},
                                       {1.25f, {{.74f, .50f}, {.86f, 1.34f}, {1.50f, 1.34f}, {1.50f, 1.84f}, {1.28f, 2.13f}}},
                                       {-2.55f, {{.74f, .50f}, {.86f, 1.34f}, {1.50f, 1.34f}, {1.50f, 1.90f}, {1.32f, 2.15f}}},
                                       {-3.42f, {{.82f, .86f}, {.90f, 1.20f}, {1.50f, 1.24f}, {1.50f, 1.90f}, {1.32f, 2.15f}}}};
    return r;
  }
  static void shell(MB &m) {
    const auto &r = ribs();
    for (size_t k = 0; k + 1 < r.size(); k++) {
      const vec3 in{(r[k].x + r[k + 1].x) * .5f, 1.25f, 0};
      plate(m, on(r[k], 0, -1), on(r[k + 1], 0, -1), on(r[k + 1], 0, 1), on(r[k], 0, 1), in);
      plate(m, on(r[k], 4, -1), on(r[k + 1], 4, -1), on(r[k + 1], 4, 1), on(r[k], 4, 1), in);
      for (float s : {-1.f, 1.f})
        for (int i = 0; i < 4; i++) {
          const vec3 a = on(r[k], i, s), b = on(r[k], i + 1, s);
          const vec3 from = i == 1 ? vec3{in.x, 1.8f, s * 1.2f} : vec3{in.x, 1.25f, 0};  // the floor of a sponson looks down
          plate(m, a, on(r[k + 1], i, s), on(r[k + 1], i + 1, s), b, from);
        }
    }
    for (const Rib *e : {&r.front(), &r.back()})
      for (int i = 0; i < 4; i++) plate(m, on(*e, i, -1), on(*e, i, 1), on(*e, i + 1, 1), on(*e, i + 1, -1), {0, 1.25f, 0});
  }
  static vec3 glacis(float x, float z, float up = 0) {  // on the long slope of the front
    const auto &r = ribs();
    const int k = x > r[1].x ? 0 : x > r[2].x ? 1 : 2;
    const float t = (r[k].x - x) / (r[k].x - r[k + 1].x), y = lerp(r[k].p[4].y, r[k + 1].p[4].y, t);
    return {x, y + up, z};
  }
  static void hull(Mesh &d, bool hi) {
    MB m(&d);
    m.st = coat();
    shell(m);
    // plates bolted on along the sides, the exhaust between them on the right
    static const float seam[] = {1.55f, .62f, -.38f, -1.38f, -2.38f, -3.30f};
    for (float s : {-1.f, 1.f}) {
      for (int i = 0; i < 5; i++) {
        const float a = seam[i + 1] + .025f, b = seam[i] - .025f;
        m.st = coat(i & 1 ? .96f : 1.03f);
        m.bbox({a, 1.38f, std::min(s * 1.49f, s * 1.585f)}, {b, 1.87f, std::max(s * 1.49f, s * 1.585f)});
        if (!hi) continue;
        m.st = coat(.8f);
        bolts(m, {a + .08f, 1.82f, s * 1.583f}, {b - .08f, 1.82f, s * 1.583f}, 4, {0, 0, s});
        m.st = S(0x14160f, M_PLAIN, .95f);
        for (int h = 0; h < 5; h++) {
          const float x = lerp(a + .1f, b - .1f, h / 4.f);
          m.cyl({x, 1.47f, s * 1.58f}, {x, 1.47f, s * 1.588f}, .038f, .038f, 8);
        }
      }
      // boxes on both sides of the ramp
      m.st = coat(.93f);
      m.roundBox({-3.65f, 1.66f, s * 1.13f}, {.25f, .30f, .36f}, .03f);
      m.st = S(0x5a0c0a, M_PLAIN, .25f);
      m.box({-3.905f, 1.40f, s * 1.30f}, {.012f, .055f, .075f});
      m.st = S(0x9a6418, M_PLAIN, .3f);
      m.box({-3.905f, 1.40f, s * 1.13f}, {.012f, .055f, .045f});
      // headlamps sunk into the nose
      m.st = S(0x0c0e0d, M_PLAIN, .7f);
      m.box({3.862f, 1.33f, s * 1.02f}, {.012f, .072f, .21f});
      m.st = S(0xc8ccd0, M_METAL, .15f, 0, .5f);
      for (int i = 0; i < 3; i++) m.cyl({3.868f, 1.33f, s * (.89f + .13f * i)}, {3.882f, 1.33f, s * (.89f + .13f * i)}, .05f, .05f, hi ? 10 : 6);
      if (!hi) continue;
      m.st = S(0xb06a1c, M_PLAIN, .35f);
      m.roundBox(glacis(3.35f, s * 1.18f, .07f), {.05f, .045f, .075f}, .015f);
      m.st = iron();  // shackles
      for (float x : {3.86f, -3.42f})
        for (int i = 0; i < 6; i++) {
          const float a = PI * i / 6, b = PI * (i + 1) / 6, y = x > 0 ? 1.08f : 1.0f, X = x + (x > 0 ? .0f : -.03f);
          m.cyl({X, y - sinf(a) * .13f, s * .86f + cosf(a) * .075f}, {X, y - sinf(b) * .13f, s * .86f + cosf(b) * .075f}, .021f, .021f, 6);
        }
      // mirrors
      const vec3 foot{2.35f, 1.62f, s * 1.47f}, top{2.50f, 2.02f, s * 1.56f};
      m.st = iron();
      m.cyl(foot, top, .014f, .014f, 6);
      m.st = coat(.7f);
      m.roundBox(top + vec3{0, .12f, 0}, {.03f, .15f, .065f}, .012f);
      m.st = S(0x9aa4a8, M_METAL, .05f, 0, .9f);
      m.box(top + vec3{-.032f, .12f, 0}, {.003f, .125f, .05f});
      // hatches over the men in the back
      m.st = coat(.92f);
      if (s < 0)
        m.roundBox({-2.60f, 2.185f, -.37f}, {.66f, .035f, .34f}, .02f);
      else {
        m.st = S(0x090b0a, M_PLAIN, 1);
        m.box({-2.60f, 2.154f, .37f}, {.62f, .005f, .31f});
      }
      m.st = iron();
      m.cyl({-2.1f, 2.215f, s * .72f}, {-1.95f, 2.215f, s * .72f}, .025f, .025f, 6);
      m.cyl({-3.1f, 2.215f, s * .72f}, {-2.95f, 2.215f, s * .72f}, .025f, .025f, 6);
      m.cyl({-3.25f, 2.14f, s * 1.18f}, {-3.25f, 2.32f, s * 1.18f}, .035f, .03f, 8);  // aerials
      m.cyl({-3.25f, 2.32f, s * 1.18f}, {-3.38f, 4.25f, s * 1.20f}, .012f, .004f, 5);
      // arms of the suspension, seen between the wheels
      m.st = coat(.55f);
      for (float x : LAV_AX) m.roundBox({x, .66f, s * .90f}, {.13f, .10f, .16f}, .03f);
    }
    // the ramp, hinged at its foot, with a door in it
    m.st = coat(.97f);
    m.box({-3.44f, 1.52f, 0}, {.035f, .56f, .74f});
    m.st = coat(.86f);
    m.box({-3.485f, 1.56f, 0}, {.02f, .42f, .40f});
    if (!hi) return;
    m.st = iron();
    m.cyl({-3.50f, .97f, -.70f}, {-3.50f, .97f, .70f}, .035f, .035f, 8);
    m.box({-3.52f, 1.55f, .30f}, {.02f, .09f, .02f});
    m.cyl({-3.44f, .86f, 0}, {-3.62f, .86f, 0}, .05f, .05f, 8);
    m.st = glass();
    m.box({-3.508f, 1.82f, 0}, {.006f, .035f, .12f});
    // driver on the left behind the slope, the engine to his right
    const vec3 up = norm(vec3{.22f, 1, 0});
    const vec3 h = glacis(1.52f, -.66f);
    m.st = coat(.9f);
    m.cyl(h - up * .05f, h + up * .11f, .37f, .35f, 20);
    m.st = S(0x090b0a, M_PLAIN, 1);
    m.cyl(h + up * .11f, h + up * .113f, .30f, .30f, 20);
    m.st = glass();
    for (float a : {-.75f, 0.f, .75f}) {
      const vec3 q = h + vec3{cosf(a) * .33f, .10f, sinf(a) * .33f};
      m.X = mTrans(q) * mQuat(qaxis({0, 1, 0}, -a));
      m.box({0, 0, 0}, {.05f, .045f, .085f});
    }
    m.X = mat4();
    m.st = coat(.55f);
    for (int i = 0; i < 9; i++) m.box(glacis(2.20f - i * .115f, .52f, .012f), {.035f, .014f, .46f});
    m.st = coat(.8f);
    for (float z : {-1.1f, -.35f, .35f, 1.1f}) bolts(m, glacis(3.6f, z), glacis(2.5f, z), 5, norm(vec3{.3f, 1, 0}));
    m.st = iron();
    for (float z : {-1.f, 1.f}) m.tube({glacis(2.95f, z * .3f), glacis(2.95f, z * .3f, .07f), glacis(2.95f, z * .62f, .07f), glacis(2.95f, z * .62f)}, .015f, 6);  // grips
    m.st = S(0x2c2622, M_METAL, .8f, 0, .2f);
    m.roundBox({1.86f, 1.62f, 1.54f}, {.22f, .11f, .07f}, .03f);  // exhaust
    TankArt::print(m, {3.866f, 1.33f, 0}, {0, 0, -1}, {0, 1, 0}, .46f, .15f, CarSigns::lavPlate);
    TankArt::print(m, {-3.903f, 1.62f, -1.13f}, {0, 0, 1}, {0, 1, 0}, .46f, .15f, CarSigns::lavPlate);
  }
  static void turret(Mesh &d, bool hi) {  // about the ring
    MB m(&d);
    m.st = coat(.8f);
    m.cyl({0, -.03f, 0}, {0, .09f, 0}, 1.0f, 1.0f, hi ? 28 : 12);
    static const vec2 P[] = {{.98f, .36f}, {.62f, .92f}, {-.72f, .98f}, {-1.20f, .66f}}, Q[] = {{.62f, .32f}, {.36f, .70f}, {-.66f, .78f}, {-1.10f, .54f}};
    const float y0 = .08f, y1 = .56f;
    m.st = coat(1.04f);
    const vec3 in{-.2f, .3f, 0};
    for (int i = 0; i < 4; i++)
      for (float s : {-1.f, 1.f}) {
        if (i < 3) plate(m, {P[i].x, y0, P[i].y * s}, {P[i + 1].x, y0, P[i + 1].y * s}, {Q[i + 1].x, y1, Q[i + 1].y * s}, {Q[i].x, y1, Q[i].y * s}, in);
        if (i < 3) plate(m, {Q[i].x, y1, Q[i].y * s}, {Q[i + 1].x, y1, Q[i + 1].y * s}, {Q[i + 1].x, y1, 0}, {Q[i].x, y1, 0}, in);
      }
    for (int i : {0, 3}) plate(m, {P[i].x, y0, -P[i].y}, {P[i].x, y0, P[i].y}, {Q[i].x, y1, Q[i].y}, {Q[i].x, y1, -Q[i].y}, in);
    m.roundBox({.82f, .33f, 0}, {.14f, .20f, .24f}, .05f);  // where the gun comes out
    m.st = coat(.9f);
    m.roundBox({.22f, .70f, -.42f}, {.20f, .17f, .17f}, .03f);  // sights of gunner and commander
    m.roundBox({.18f, .76f, .40f}, {.17f, .23f, .16f}, .03f);
    m.cyl({-.38f, .56f, .40f}, {-.38f, .66f, .40f}, .34f, .33f, hi ? 20 : 8);
    if (!hi) return;
    m.cyl({-.38f, .66f, .40f}, {-.38f, .70f, .40f}, .28f, .26f, 20);
    m.cyl({-.38f, .56f, -.40f}, {-.38f, .62f, -.40f}, .31f, .30f, 20);
    m.st = glass();
    m.box({.422f, .72f, -.42f}, {.004f, .10f, .11f});
    m.box({.352f, .82f, .40f}, {.004f, .11f, .10f});
    m.st = iron();  // smoke dischargers at the front corners
    for (float s : {-1.f, 1.f})
      for (int i = 0; i < 4; i++) {
        const vec3 o{.52f + .07f * (i & 1), .26f + .15f * (i >> 1), s * (.94f - .04f * (i >> 1) - .10f * (i & 1))}, to = norm(vec3{.75f, .42f, s * .62f});
        m.cyl(o, o + to * .24f, .048f, .048f, 10);
      }
    m.st = coat(.7f);  // basket behind
    for (float y : {.14f, .30f, .46f}) m.tube({{-1.12f, y, -.68f}, {-1.52f, y, -.60f}, {-1.52f, y, .60f}, {-1.12f, y, .68f}}, .014f, 5);
    for (int i = 0; i < 6; i++) m.cyl({-1.52f, .14f, -.6f + .24f * i}, {-1.52f, .46f, -.6f + .24f * i}, .010f, .010f, 5);
    m.st = S(0x4a4a36, M_CLOTH, .95f);
    m.roundBox({-1.33f, .26f, -.18f}, {.15f, .12f, .36f}, .06f);
    m.st = iron();  // the commander's machine gun: its sight is the highest point, 3.27 m
    m.cyl({-.10f, .70f, .72f}, {-.10f, .94f, .72f}, .025f, .025f, 8);
    m.box({-.12f, .99f, .72f}, {.24f, .055f, .04f});
    m.cyl({.10f, 1.0f, .72f}, {.62f, 1.01f, .72f}, .016f, .013f, 8);
    m.box({-.22f, 1.085f, .72f}, {.02f, .035f, .012f});
  }
  static void gun(Mesh &d) {  // along x from where it tilts
    MB m(&d);
    m.st = coat(.95f);
    m.cyl({-.05f, 0, 0}, {.22f, 0, 0}, .17f, .15f, 16);
    m.cyl({.22f, 0, 0}, {.50f, 0, 0}, .13f, .065f, 16);
    m.st = iron();
    m.cyl({.48f, 0, 0}, {LAV_BARREL - .16f, 0, 0}, .036f, .029f, 10, false);
    m.cyl({LAV_BARREL - .17f, 0, 0}, {LAV_BARREL, 0, 0}, .043f, .043f, 10);
    m.st = S(0x050505, M_PLAIN, .9f);
    m.cyl({LAV_BARREL, 0, 0}, {LAV_BARREL + .003f, 0, 0}, .020f, .020f, 8);
    m.cyl({.20f, .04f, .20f}, {.36f, .04f, .20f}, .022f, .018f, 8);
  }
  static void wheel(Mesh &d, bool hi) {
    MB m(&d);
    const int n = hi ? 32 : 14;
    const float R = LAV_R, w = .20f, base = hi ? R - .022f : R;
    m.st = S(0x1a1a19, M_PLAIN, .95f);
    m.cyl({0, 0, -w + .035f}, {0, 0, w - .035f}, base, base, n, false);
    for (float s : {-1.f, 1.f}) {
      m.st = S(0x1a1a19, M_PLAIN, .95f);
      m.cyl({0, 0, s * (w - .035f)}, {0, 0, s * w}, base, R - .07f, n, false);
      m.cyl({0, 0, s * w}, {0, 0, s * (w - .012f)}, R - .07f, .345f, n, false);
      ring(m, R - .07f, .335f, s * w, s * (w - .012f), n);
      m.st = coat(.92f);
      ring(m, .335f, .30f, s * (w - .012f), s * (w - .02f), n);
      ring(m, .30f, .17f, s * (w - .02f), s * (w - .085f), n);
      m.cyl({0, 0, s * (w - .10f)}, {0, 0, s * (w + .015f)}, .165f, .145f, hi ? 20 : 8);
      if (!hi) continue;
      m.cyl({0, 0, s * w}, {0, 0, s * (w + .045f)}, .075f, .065f, 12);
      m.st = coat(.6f);
      for (int i = 0; i < 10; i++) {
        const float a = TAU * i / 10;
        const vec3 p{cosf(a) * .215f, sinf(a) * .215f, 0};
        m.cyl(p + vec3{0, 0, s * (w - .08f)}, p + vec3{0, 0, s * (w - .035f)}, .020f, .018f, 6);
      }
    }
    if (!hi) return;
    m.st = S(0x1d1d1c, M_PLAIN, .95f);
    for (int i = 0; i < 44; i++) {  // coarse tread, blocks of the two halves out of step
      const float a = TAU * i / 44, s = i & 1 ? 1.f : -1.f;
      m.X = mQuat(qmul(qaxis({0, 0, 1}, a), qaxis({1, 0, 0}, s * .28f)));
      m.box({R - .016f, 0, s * .098f}, {.016f, .027f, .088f}, 1);
    }
    m.X = mat4();
  }
  static void ring(MB &m, float r0, float r1, float z0, float z1, int n) {  // a side of the wheel between two circles
    for (int i = 0; i < n; i++) {
      const float a = TAU * i / n, b = TAU * (i + 1) / n;
      plate(m, {cosf(a) * r0, sinf(a) * r0, z0}, {cosf(b) * r0, sinf(b) * r0, z0}, {cosf(b) * r1, sinf(b) * r1, z1}, {cosf(a) * r1, sinf(a) * r1, z1}, {0, 0, 0});
    }
  }
  // What glows: 0 left headlamps, 1 right, 2 tail, 3 brakes, 4 and 5 indicators left and right, 6 reversing. Order of CarLit.
  static void lamp(Mesh &d, int k) {
    MB m(&d);
    if (k < 2) {
      const float s = k ? 1.f : -1.f;
      m.st = S(0xfff3dc, M_GLOW, .5f, .55f);
      for (int i = 0; i < 3; i++) m.cyl({3.874f, 1.33f, s * (.89f + .13f * i)}, {3.886f, 1.33f, s * (.89f + .13f * i)}, .047f, .047f, 10);
      return;
    }
    for (float s : {-1.f, 1.f}) {
      if ((k == 4 && s > 0) || (k == 5 && s < 0)) continue;
      m.st = k == 6 ? S(0xffffff, M_GLOW, .5f, .4f) : k > 3 ? S(0xff9a1e, M_GLOW, .5f, .4f) : S(0xff1c10, M_GLOW, .5f, k == 3 ? .6f : .22f);
      const float z = k > 3 ? 1.13f : 1.30f;
      m.box({-3.918f, k == 6 ? 1.29f : 1.40f, s * z}, {.006f, k == 6 ? .03f : .05f, k > 3 ? .04f : .07f});
      if (k == 4 || k == 5) m.roundBox(glacis(3.35f, s * 1.18f, .07f), {.054f, .049f, .079f}, .015f);
    }
  }
  static void whole(Mesh &d) {  // from afar, without the turret: that one turns
    hull(d, false);
    for (int i = 0; i < 8; i++) {
      Mesh w;
      wheel(w, false);
      for (auto &v : w.v) v.p += vec3{LAV_AX[i >> 1], LAV_R, i & 1 ? LAV_TRACK : -LAV_TRACK};
      addMesh(d, w, false);
    }
  }
};
