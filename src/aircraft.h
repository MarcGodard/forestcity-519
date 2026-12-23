// ============================================================================
//  WHAT FLIES
//     A four-seat training plane and an air ambulance. Both drive as one more
//     kind of car (VK_PLANE, VK_HELI): here is the shape, crash.h has the air.
//     Body frame as every vehicle: +x nose, +y up, +z right, ground at y 0.
// ============================================================================
static const vec3 HELI_MAST{0, 3.04f, 0}, PLANE_PROP{2.02f, 1.32f, 0};
static const float WING_TIP = 5.45f, WING_Y = 2.12f, ROTOR_R = 5.0f, PLANE_STALL = 25;

struct AirArt {
  static Ring ring(float x, float y, float h, float w, vec3 c) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, c, M_CARPAINT, .28f}; }
  static void both(MB &m, vec3 a, vec3 b, vec3 c, vec3 d) { m.quad(a, b, c, d), m.quad(d, c, b, a); }
  // A flat surface with a rounded nose between two sections: le, te: x of its front and back edge, t half as thick.
  static void wing(MB &m, vec3 a, float ac, vec3 b, float bc, float t) {
    static const vec2 S_[] = {{0, 0}, {.05f, .55f}, {.28f, 1}, {.62f, .7f}, {1, .06f}};  // back from the front edge, above the middle
    const bool up = fabsf(b.y - a.y) > fabsf(b.z - a.z);
    const auto at = [&](vec3 r, float c, vec2 s, float k) { return r + vec3{-s.x * c, up ? 0 : s.y * t * k, up ? s.y * t * k : 0}; };
    for (float k : {1.f, -1.f})
      for (int i = 0; i < 4; i++) both(m, at(a, ac, S_[i], k), at(b, bc, S_[i], k), at(b, bc, S_[i + 1], k), at(a, ac, S_[i + 1], k));
    for (int i = 0; i < 4; i++) both(m, at(b, bc, S_[i], 1), at(b, bc, S_[i], -1), at(b, bc, S_[i + 1], -1), at(b, bc, S_[i + 1], 1));
  }
  static void plane(Mesh &o, bool fine) {
    MB m(&o);
    const vec3 white = rgb(0xeceae4), red = rgb(0xa82a24);
    const Ring body[] = {ring(1.98f, 1.30f, .20f, .22f, white), ring(1.80f, 1.28f, .40f, .44f, white), ring(1.1f, 1.28f, .46f, .52f, white), ring(.7f, 1.34f, .56f, .56f, white),
                         ring(-.7f, 1.38f, .60f, .56f, white),  ring(-1.5f, 1.36f, .46f, .44f, white), ring(-3.2f, 1.42f, .26f, .22f, red),  ring(-5.2f, 1.52f, .12f, .08f, red)};
    m.loft(body, 8, fine ? 18 : 8, true, .8f);
    m.st = S(0x10161c, M_CARPAINT, .06f);  // cabin glass under the wing
    m.ball({.12f, 1.76f, 0}, {.98f, .36f, .50f}, fine ? 16 : 8, fine ? 8 : 5);
    m.st = S(white, M_CARPAINT, .3f);
    for (float z : {-1.f, 1.f}) {
      wing(m, {.62f, WING_Y, 0}, 1.60f, {.50f, WING_Y + .16f, z * WING_TIP}, 1.12f, .10f);
      wing(m, {-4.45f, 1.60f, 0}, .95f, {-4.62f, 1.60f, z * 1.72f}, .62f, .045f);
      m.st = S(0xb8bcc0, M_CARPAINT, .35f);
      m.cyl({.15f, 1.0f, z * .50f}, {.10f, WING_Y - .02f, z * 2.6f}, .045f, .045f, 6, false);  // strut
      m.cyl({-.45f, .92f, z * .42f}, {-.55f, .30f, z * 1.18f}, .05f, .04f, 6, false);          // leg
      m.st = S(0x1c1c1e, M_RUBBER, .9f);
      m.cyl({-.55f, .27f, z * 1.12f}, {-.55f, .27f, z * 1.30f}, .27f, .27f, fine ? 16 : 8);
      m.st = S(white, M_CARPAINT, .3f);
    }
    m.st = S(0xb8bcc0, M_CARPAINT, .35f);
    m.cyl({1.45f, .95f, 0}, {1.50f, .30f, 0}, .05f, .04f, 6, false);
    m.st = S(0x1c1c1e, M_RUBBER, .9f);
    m.cyl({1.50f, .24f, -.07f}, {1.50f, .24f, .07f}, .24f, .24f, fine ? 14 : 8);
    m.st = S(red, M_CARPAINT, .3f);
    wing(m, {-4.05f, 1.55f, 0}, 1.35f, {-4.75f, 2.95f, 0}, .70f, .05f);
    m.st = S(0xb0b4b8, M_METAL, .3f, 0, .7f);
    m.ball({2.02f, 1.32f, 0}, {.22f, .15f, .15f}, 10, 6);
    if (!fine) return;
    m.st = S(red, M_CARPAINT, .3f);
    for (float z : {-1.f, 1.f}) m.bbox({-1.4f, 1.18f, z > 0 ? .50f : -.575f}, {1.1f, 1.26f, z > 0 ? .575f : -.50f});
    m.st = S(0xff2a1a, M_GLOW, .5f, 2);
    m.ball({.1f, WING_Y + .16f, -WING_TIP}, {.08f, .05f, .05f}, 6, 4);
    m.st = S(0x20e050, M_GLOW, .5f, 2);
    m.ball({.1f, WING_Y + .16f, WING_TIP}, {.08f, .05f, .05f}, 6, 4);
  }
  static void prop(Mesh &o) {
    MB m(&o);
    m.st = S(0x1c1d20, M_METAL, .5f, 0, .3f);
    for (float s : {-1.f, 1.f}) {
      m.box({.05f, s * .50f, 0}, {.015f, .44f, .07f});
      m.st = S(0xd8b020, M_METAL, .5f, 0, .3f);
      m.box({.05f, s * .92f, 0}, {.016f, .05f, .065f});
      m.st = S(0x1c1d20, M_METAL, .5f, 0, .3f);
    }
  }
  static void heli(Mesh &o, bool fine) {
    MB m(&o);
    const vec3 low = rgb(0xe8641c), top = rgb(0x1c3a6a), white = rgb(0xeeeeea);
    const Ring body[] = {ring(2.75f, 1.02f, .10f, .12f, low),  ring(2.5f, 1.06f, .36f, .42f, low),   ring(1.9f, 1.18f, .62f, .74f, low),   ring(1.0f, 1.32f, .84f, .94f, low),
                         ring(.1f, 1.42f, .95f, 1.0f, low),    ring(-.9f, 1.5f, .90f, .96f, low),    ring(-1.7f, 1.68f, .62f, .66f, low),  ring(-2.4f, 1.92f, .34f, .32f, white),
                         ring(-3.1f, 1.98f, .29f, .27f, white), ring(-3.3f, 2.0f, .28f, .26f, top),  ring(-4.6f, 2.1f, .22f, .20f, top),   ring(-6.4f, 2.28f, .15f, .13f, top)};
    m.loft(body, 12, fine ? 18 : 8, true, .82f);
    m.st = S(0x0a0f16, M_CARPAINT, .06f);
    m.ball({1.45f, 1.52f, 0}, {1.12f, .66f, .82f}, fine ? 18 : 8, fine ? 10 : 5);
    for (float z : {-1.f, 1.f}) both(m, {.75f, 1.45f, z * 1.012f}, {-.75f, 1.52f, z * 1.01f}, {-.75f, 1.98f, z * .86f}, {.75f, 1.95f, z * .84f});
    m.st = S(top, M_CARPAINT, .3f);
    m.box({-.35f, 2.42f, 0}, {.85f, .24f, .36f});
    m.box({-6.25f, 2.9f, 0}, {.32f, .72f, .035f});
    m.box({-6.05f, 1.86f, 0}, {.22f, .34f, .03f});
    m.box({-5.2f, 2.2f, 0}, {.22f, .025f, 1.05f});
    m.st = S(0x2a2d33, M_METAL, .45f, 0, .5f);
    m.cyl({0, 2.5f, 0}, {0, 3.02f, 0}, .10f, .08f, 8);
    for (float z : {-1.08f, 1.08f}) {
      m.tube({{-1.75f, .06f, z}, {1.55f, .06f, z}, {2.0f, .14f, z}, {2.25f, .34f, z}}, .045f, fine ? 8 : 4);
      for (float x : {-.95f, .85f}) m.cyl({x, .06f, z}, {x, .72f, z * .55f}, .04f, .05f, 6, false);
    }
    if (!fine) return;
    m.st = S(white, M_CARPAINT, .3f);
    for (float z : {-1.f, 1.f}) {  // a cross on each door
      const float k = z > 0 ? 1.0f : -1.03f;
      m.bbox({-1.30f, .92f, k}, {-.70f, 1.10f, k + .03f});
      m.bbox({-1.09f, .71f, k}, {-.91f, 1.31f, k + .03f});
    }
    m.st = S(0xff2a1a, M_GLOW, .5f, 3);
    m.ball({-6.25f, 3.66f, 0}, {.07f, .06f, .07f}, 6, 4);
  }
  static void rotor(Mesh &o) {
    MB r(&o);
    for (int i = 0; i < 4; i++) {
      r.X = mQuat(qaxis({0, 1, 0}, i * PI / 2));
      r.st = S(0x17191d, M_METAL, .5f, 0, .4f);
      r.box({2.55f, 0, 0}, {2.3f, .018f, .13f});
      r.st = S(0xd8b020, M_METAL, .5f, 0, .4f);
      r.box({4.88f, 0, 0}, {.12f, .019f, .132f});
    }
    r.X = mat4();
    r.st = S(0x24272c, M_METAL, .4f, 0, .6f);
    r.ball({0, 0, 0}, {.2f, .1f, .2f}, 8, 5);
  }
  static void tail(Mesh &o) {
    MB r(&o);
    r.st = S(0x1a1c20, M_METAL, .4f, 0, .5f);
    r.box({0, 0, 0}, {.72f, .07f, .012f});
    r.box({0, 0, 0}, {.07f, .72f, .012f});
  }
};
