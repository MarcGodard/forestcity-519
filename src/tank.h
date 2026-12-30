// ============================================================================
//  THE TANK IN THE PARK
//     A Sherman III like the Holy Roller, which landed on D-Day, came home with
//     the 1st Hussars and stands in Victoria Park. Drives as one more kind of
//     car (VK_TANK): crash.h has the tracks, player.h the gun, this the shape.
//     Body frame as every vehicle: +x nose, +y up, +z right, road at y 0.
// ============================================================================
static const float TANK_LOW = -.17f;  // no lower, or the barrel goes into the hull; the LAV's too
static const vec3 TANK_RING{.20f, 1.88f, 0};  // middle of the turret ring
static const vec3 TANK_GUN{.98f, .34f, 0};    // where the gun tilts, from there
static const float TANK_BARREL = 2.05f, TANK_Z = 1.05f, TANK_LINK = .152f;  // gun ahead of that; middle of a track; one shoe

static void addMesh(Mesh &o, const Mesh &a, bool mirror);
struct TankArt {
  static Finish coat(float k = 1) { return S(vec3{.205f, .215f, .125f} * k, M_PLAIN, .78f); }
  static Finish iron() { return S(0x34322e, M_METAL, .6f, 0, .4f); }
  // Outline in x and y, counter-clockwise seen from +z, drawn out from z0 to z1.
  static void prism(MB &m, const std::vector<vec2> &p, float z0, float z1) {
    const size_t n = p.size();
    for (size_t i = 0; i < n; i++) {
      const vec2 a = p[i], b = p[(i + 1) % n];
      m.quad({a.x, a.y, z0}, {b.x, b.y, z0}, {b.x, b.y, z1}, {a.x, a.y, z1});
    }
    for (size_t i = 1; i + 1 < n; i++) {
      m.quad({p[0].x, p[0].y, z1}, {p[i].x, p[i].y, z1}, {p[i + 1].x, p[i + 1].y, z1}, {p[i + 1].x, p[i + 1].y, z1});
      m.quad({p[0].x, p[0].y, z0}, {p[i + 1].x, p[i + 1].y, z0}, {p[i].x, p[i].y, z0}, {p[i].x, p[i].y, z0});
    }
  }
  static void print(MB &m, vec3 at, vec3 right, vec3 up, float w, float h, vec4 uv) {
    m.st = S(0xffffff, M_SIGN, .7f);
    const vec3 r = right * (w * .5f), u = up * (h * .5f);
    m.quadUV(at - r - u, at + r - u, at + r + u, at - r + u, uv);
  }
  // The way of a track round its wheels: place and heading of a shoe s metres along. From the front down, back along the ground, up and forward over the top.
  struct Path {
    std::vector<vec3> p;  // x, y, metres so far
    float len = 0;
    Path() {
      std::vector<vec2> q;
      for (int i = 0; i <= 8; i++) q.push_back(vec2{2.32f, .76f} + vec2{cosf(1.45f - i * .29f), sinf(1.45f - i * .29f)} * .36f);
      for (int i = 0; i <= 12; i++) q.push_back({1.80f - i * .30f, .035f});
      for (int i = 0; i <= 8; i++) q.push_back(vec2{-2.36f, .66f} + vec2{cosf(4.2f - i * .31f), sinf(4.2f - i * .31f)} * .32f);
      for (int i = 0; i <= 12; i++) {
        const float k = i / 12.f;
        q.push_back({lerp(-2.2f, 2.2f, k), lerp(1.0f, 1.11f, k) - .05f * fabsf(sinf(k * PI * 3))});
      }
      q.push_back(q[0]);
      for (size_t i = 0; i < q.size(); i++) {
        if (i) len += ::len(q[i] - q[i - 1]);
        p.push_back({q[i].x, q[i].y, len});
      }
    }
    vec2 at(float s, vec2 &d) const {
      s = fmodf(fmodf(s, len) + len, len);
      size_t i = 1;
      while (i + 1 < p.size() && p[i].z < s) i++;
      const vec2 a{p[i - 1].x, p[i - 1].y}, b{p[i].x, p[i].y};
      const float l = p[i].z - p[i - 1].z;
      if (l > 1e-5f) d = (b - a) * (1 / l);
      return a + (b - a) * (l > 1e-5f ? (s - p[i - 1].z) / l : 0);
    }
  };
  static const Path &path() {
    static const Path p;
    return p;
  }
  static void hull(Mesh &d, bool hi) {
    MB m(&d);
    m.st = coat(.8f);
    prism(m, {{-2.62f, .95f}, {-2.35f, .50f}, {2.05f, .46f}, {2.62f, .72f}, {2.78f, .98f}, {2.62f, 1.22f}, {-2.62f, 1.22f}}, -.83f, .83f);
    m.st = coat();
    prism(m, {{-2.72f, 1.18f}, {2.56f, 1.18f}, {2.46f, 1.26f}, {1.62f, 1.90f}, {-.85f, 1.90f}, {-2.72f, 1.68f}}, -1.31f, 1.31f);
    m.cyl({2.36f, .92f, -.84f}, {2.36f, .92f, .84f}, .42f, .42f, hi ? 18 : 8);  // cast housing of the final drive
    if (!hi) return;
    for (float z : {-.28f, .28f}) {  // it is bolted together from three pieces
      m.cyl({2.36f, .92f, z - .025f}, {2.36f, .92f, z + .025f}, .45f, .45f, 18);
      for (int i = 0; i < 7; i++) {
        const float a = -.9f + i * .33f;
        m.cyl({2.36f + cosf(a) * .43f, .92f + sinf(a) * .43f, z - .045f}, {2.36f + cosf(a) * .43f, .92f + sinf(a) * .43f, z + .045f}, .017f, .017f, 6);
      }
    }
    for (float q : {-1.f, 1.f}) {
      m.st = coat();
      m.roundBox({1.70f, 1.80f, q * .56f}, {.34f, .17f, .30f}, .07f);  // hoods over driver and co-driver
      m.cyl({1.52f, 1.94f, q * .56f}, {1.52f, 1.98f, q * .56f}, .32f, .31f, 18);
      m.st = S(0x090b0a, M_PLAIN, 1);
      m.cyl({1.52f, 1.98f, q * .56f}, {1.52f, 1.983f, q * .56f}, .28f, .28f, 18);
      m.st = S(0x101418, M_METAL, .1f, 0, .4f);
      m.box({2.03f, 1.84f, q * .56f}, {.02f, .035f, .13f});
      m.st = coat(.9f);
      m.bbox({-2.72f, 1.13f, q > 0 ? 1.24f : -1.34f}, {2.50f, 1.18f, q > 0 ? 1.34f : -1.24f});
      m.box({2.60f, 1.17f, q * TANK_Z}, {.30f, .015f, .23f});  // mudguard
      m.st = iron();
      m.cyl({2.22f, 1.44f, q * .98f}, {2.31f, 1.44f, q * .98f}, .085f, .10f, 12);
      m.st = S(0xd8d4c0, M_PLAIN, .1f);
      m.cyl({2.31f, 1.44f, q * .98f}, {2.318f, 1.44f, q * .98f}, .082f, .082f, 12);
      m.st = coat(.7f);
      for (float x : {-1.45f, 0.f, 1.45f}) {  // the three bogies of a side
        m.roundBox({x, .52f, q * .93f}, {.16f, .20f, .09f}, .04f);
        for (float e : {-1.f, 1.f}) m.cyl({x, .56f, q * .95f}, {x + e * .33f, .33f, q * .95f}, .06f, .05f, 8);
        m.cyl({x - .1f, .86f, q * .92f}, {x - .1f, .86f, q * 1.16f}, .085f, .085f, 10);
      }
      m.st = iron();
      m.cyl({-2.2f, 1.74f, q * 1.18f}, {.2f, 1.88f, q * 1.24f}, .018f, .018f, 6);  // tow cable
      m.st = S(0x6a5a3c, M_WOOD, .9f);
      m.cyl({-1.9f, 1.80f, q * 1.05f}, {-.9f, 1.89f, q * 1.05f}, .02f, .02f, 6);
    }
    m.st = coat(.62f);
    for (int i = 0; i < 9; i++) m.box({-1.15f - i * .15f, 1.865f - i * .0165f, 0}, {.05f, .012f, .72f});  // engine grilles
    m.box({-2.73f, 1.42f, 0}, {.02f, .20f, .95f});
    m.st = coat(.9f);
    m.roundBox({-2.92f, 1.38f, 0}, {.20f, .24f, .85f}, .05f);  // stowage behind
    m.st = iron();
    for (float q : {-1.f, 1.f}) m.cyl({-2.70f, .95f, q * .5f}, {-2.86f, .90f, q * .5f}, .06f, .06f, 10);
    m.cyl({1.98f, 1.52f, .62f}, {2.42f, 1.55f, .62f}, .022f, .018f, 8);  // bow machine gun
    m.ball({2.02f, 1.52f, .62f}, {.11f, .11f, .11f}, 10, 6);
  }
  // Only the park tank carries these. Four bronze panels behind the name on the left,
  // with the same suggestion of raised writing as on the stone.
  static void memorial(Mesh &d) {
    MB m(&d);
    const vec3 up = norm(vec3{-.84f, .64f, 0}), out = norm(vec3{.64f, .84f, 0});
    print(m, vec3{2.04f, 1.58f, -.05f} + out * .012f, {0, 0, -1}, up, .34f, .34f, CarSigns::tankMark);
    for (float q : {-1.f, 1.f}) {
      m.st = coat(.92f);
      m.roundBox({.93f, 1.47f, q * 1.32f}, {.43f, .24f, .019f}, .012f);
      print(m, {.93f, 1.42f, q * 1.342f}, {q, 0, 0}, {0, 1, 0}, .785f, .154f, CarSigns::tankName);
    }
    const Finish bronze = S(0xc59f70, M_METAL, .54f, 0, .45f);
    auto plaque = [&](float x, float y, float w, float h, int n) {
      m.st = bronze;
      m.box({x, y, -1.32f}, {w, h, .017f}, 32);
      m.st = S(0x463832, M_METAL, .62f, 0, .25f);
      m.box({x, y, -1.338f}, {w - .009f, h - .009f, .002f}, 32);
      m.st = bronze;
      for (int i = 0; i < n; i++)
        m.box({x, y + h * (.64f - 1.28f * i / (n - 1)), -1.342f},
              {w * (!i ? .42f : i == n - 1 ? .54f : i % 2 ? .81f : .73f), !i ? .009f : .004f, .003f}, 32);
    };
    plaque(.29f, 1.47f, .186f, .25f, 7);
    plaque(-.125f, 1.665f, .168f, .093f, 4);
    plaque(-.125f, 1.37f, .213f, .15f, 6);
    plaque(-.67f, 1.425f, .309f, .205f, 8);
  }
  // The army's extra welded plates.
  static void plates(Mesh &d) {
    MB m(&d);
    m.st = coat(.94f);
    for (float q : {-1.f, 1.f}) m.box({.15f, 1.56f, q * 1.327f}, {.92f, .17f, .022f});
    m.X = mTrans({2.045f, 1.587f, -.05f}) * mQuat(qaxis({0, 0, 1}, atan2f(.606f, -.795f)));
    m.box({0, 0, 0}, {.20f, .022f, .19f});
    m.X = mat4();
  }
  static void turret(Mesh &d, bool hi) {  // about the ring
    MB m(&d);
    m.st = coat(1.04f);
    const int N = hi ? 24 : 10;
    static const float R[][2] = {{.93f, 0}, {1.0f, .16f}, {.98f, .36f}, {.88f, .56f}, {.70f, .66f}, {.40f, .70f}};
    auto P = [&](int i, int j) {
      const float a = TAU * i / N, c = cosf(a), s = sinf(a), k = R[j][0];
      const float x = c > 0 ? c * 1.02f : c * 1.22f, z = s * .97f;  // the back overhangs
      return vec3{x * k, R[j][1] + (c < -.5f && j == 0 ? .14f : 0), z * k};
    };
    for (int j = 0; j < 5; j++)
      for (int i = 0; i < N; i++) m.quad(P(i + 1, j), P(i, j), P(i, j + 1), P(i + 1, j + 1));
    for (int i = 0; i < N; i++) m.quad({0, .71f, 0}, P(i + 1, 5), P(i, 5), P(i, 5));
    m.roundBox({.93f, .33f, 0}, {.14f, .26f, .46f}, .08f);  // gun shield
    if (!hi) return;
    m.cyl({-.18f, .64f, .40f}, {-.18f, .78f, .40f}, .33f, .31f, 18);  // commander's hatch
    m.st = coat(.85f);
    m.cyl({-.18f, .78f, .40f}, {-.18f, .81f, .40f}, .27f, .27f, 18);
    m.roundBox({.30f, .70f, -.42f}, {.12f, .05f, .10f}, .03f);
    m.roundBox({-1.20f, .36f, 0}, {.16f, .20f, .52f}, .05f);
    m.st = iron();
    m.cyl({-.86f, .60f, -.48f}, {-.95f, 2.5f, -.48f}, .012f, .005f, 5);  // aerial
    m.st = iron();
    m.cyl({-.18f, .81f, .40f}, {-.18f, .98f, .40f}, .03f, .03f, 8);
    m.cyl({-.42f, 1.02f, .40f}, {.62f, 1.05f, .40f}, .035f, .018f, 8);
    m.box({-.20f, 1.0f, .40f}, {.20f, .06f, .05f});
  }
  static void gun(Mesh &d) {  // along x from where it tilts
    MB m(&d);
    m.st = coat(1.0f);
    m.cyl({-.05f, 0, 0}, {.32f, 0, 0}, .17f, .13f, 14);
    m.cyl({.3f, 0, 0}, {TANK_BARREL, 0, 0}, .078f, .062f, 14, false);
    m.cyl({TANK_BARREL - .10f, 0, 0}, {TANK_BARREL, 0, 0}, .072f, .072f, 14, false);
    m.st = S(0x050505, M_PLAIN, .9f);
    m.cyl({TANK_BARREL - .02f, 0, 0}, {TANK_BARREL - .008f, 0, 0}, .066f, .066f, 12);
  }
  static void shoe(Mesh &d) {
    MB m(&d);
    m.st = S(0x2b2a27, M_METAL, .65f, 0, .25f);
    m.box({0, 0, 0}, {.066f, .020f, .205f});
    m.box({0, -.026f, 0}, {.022f, .014f, .200f});
    m.box({0, .035f, 0}, {.028f, .032f, .022f});
  }
  static void wheel(Mesh &d, float r, float w, bool teeth) {
    MB m(&d);
    m.st = S(0x1c1b1a, M_PLAIN, .9f);
    if (!teeth) m.cyl({0, 0, -w}, {0, 0, w}, r, r, 20);
    m.st = coat(.9f);
    m.cyl({0, 0, -w - .006f}, {0, 0, w + .006f}, r * .78f, r * .78f, 20);
    m.cyl({0, 0, -w - .03f}, {0, 0, w + .03f}, r * .28f, r * .24f, 12);
    m.st = coat(.55f);
    for (int i = 0; i < 6; i++) {
      const vec3 c = vec3{cosf(i * TAU / 6), sinf(i * TAU / 6), 0} * (r * .52f);
      m.cyl(c - vec3{0, 0, w + .012f}, c + vec3{0, 0, w + .012f}, r * .15f, r * .15f, 8);
    }
    if (teeth) {
      m.st = iron();
      for (float z : {-w * .8f, w * .8f})
        for (int i = 0; i < 13; i++) {
          m.X = mQuat(qaxis({0, 0, 1}, TAU * i / 13));
          m.box({r * .92f, 0, z}, {r * .14f, r * .09f, .02f});
        }
      m.X = mat4();
    }
  }
  // Seen from afar: all in one, tracks as dark bands.
  static void whole(Mesh &d) {
    hull(d, false);
    MB m(&d);
    m.st = S(0x24231f, M_PLAIN, .9f);
    for (float q : {-1.f, 1.f})
      prism(m, {{-1.85f, .02f}, {1.85f, .02f}, {2.62f, .60f}, {2.62f, .92f}, {2.3f, 1.12f}, {-2.3f, 1.0f}, {-2.66f, .72f}, {-2.6f, .5f}}, q * TANK_Z - .21f, q * TANK_Z + .21f);
    Mesh t;
    turret(t, false);
    MB g(&t);
    g.st = coat();
    g.cyl(TANK_GUN, TANK_GUN + vec3{TANK_BARREL, 0, 0}, .075f, .065f, 6);
    for (auto &v : t.v) v.p += TANK_RING;
    addMesh(d, t, false);
  }
};
