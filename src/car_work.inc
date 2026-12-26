// The heavy truck of those who work: the day cab of the tractor unit on a longer frame. Included by vehicles.h twice, once inside struct CarBuild (WORK_CAB) for what is the
// same on all of them, in the axes of the tractor, WORK_FWD further back than the truck has them; once inside struct CarArt for what each carries, in body axes.
#ifdef WORK_CAB
void workBack(Mesh &d, int lv) {
  MB m(&d);
  const auto X = [](float x) { return x - WORK_FWD; };
  const Finish steel = S(0x17181a, M_PLAIN, .8f), alloy = S(0xb4b8bc, M_METAL, .28f, 0, .8f);
  m.st = steel;
  if (lv > 1) m.bbox({X(-4.72f), .78f, -.45f}, {X(1.5f), 1.02f, .45f});
  else
    for (float z : {-.42f, .42f}) m.bbox({X(-4.72f), .78f, z - .045f}, {X(3.3f), 1.02f, z + .045f});
  m.st = alloy;
  m.cyl({X(.30f), .72f, -.98f}, {X(1.75f), .72f, -.98f}, .30f, .30f, lv ? 8 : 20);
  m.st = steel;
  m.bbox({X(.45f), .46f, .72f}, {X(1.55f), .98f, 1.16f});  // batteries and air
  if (lv > 1) return;
  m.st = S(0xc4c8cb, M_METAL, .2f, 0, .9f);  // the exhaust stands behind the cab
  m.cyl({X(-.02f), 1.0f, .98f}, {X(-.02f), 3.18f, .98f}, .07f, .07f, lv ? 6 : 12);
  m.cyl({X(-.02f), 1.45f, .98f}, {X(-.02f), 2.55f, .98f}, .115f, .115f, lv ? 8 : 16);
  m.st = steel;
  for (float z : {-1.f, 1.f}) {
    m.box({X(-4.02f), .64f, z * .95f}, {.008f, .33f, .28f});
    for (float x : {-.66f, .66f}) m.cyl({X(-2.6f + x), .50f, 0}, {X(-2.6f + x), .50f, z * .95f}, .07f, .07f, lv ? 5 : 8);
    for (float x : {.6f, 1.5f}) m.box({X(x), .72f, -.98f}, {.03f, .31f, .31f});
  }
}
#else
// ---- the snowplough: a dump body with salt in it, a blade of twelve feet at an angle, a wing at the right side, a spinner behind ----
static constexpr float BLADE_X = 5.70f, BLADE_H = 1.08f, BLADE_UP = .40f;
static vec3 blade(float u, float y) {  // u: -1 its left end .. 1 its right one, which lies further back, so that the snow goes to the kerb
  const float bow = 1.0f * (y - .42f) * (y - .42f);
  return vec3{BLADE_X + bow, .04f + y * (1 + .10f * (1 - u) * .5f), 0} + vec3{-.70f, 0, 1.56f} * u;
}
static constexpr float WING_X = 2.75f, WING_Z = 1.36f;  // the hinge of the wing, behind the front wheel
static mat4 wingAt(float out) { return mTrans({WING_X, .42f * (1 - out), WING_Z}) * mQuat(qaxis({0, 1, 0}, lerp(.03f, .60f, out))); }  // out: 0 folded to the side .. 1
static void sheetOf(MB &m, const std::function<vec3(float, float)> &at, float H, vec3 back, int rows, unsigned col) {
  for (int j = 0; j < rows; j++) {
    const float y0 = H * j / rows, y1 = H * (j + 1) / rows;
    const vec3 a = at(-1, y0), b = at(1, y0), c = at(1, y1), e = at(-1, y1);
    m.st = j ? S(col, M_PLAIN, .5f) : S(0x4a4c50, M_METAL, .5f);  // a steel edge below
    m.quad(b, a, e, c);
    m.quad(a + back, b + back, c + back, e + back);
  }
  m.quad(at(-1, H), at(-1, H) + back, at(1, H) + back, at(1, H));
}
static void ploughGear(Mesh &d, int part) {
  MB m(&d);
  const Finish coat = S(0xffffff, M_CARPAINT, .38f), steel = S(0x1c1d20, M_PLAIN, .7f), grey = S(0x5a5c60, M_METAL, .5f);
  const float bar = 3.12f;
  if (part == PG_LIT) {  // blue, as only these may have them here, and amber
    for (float z : {-.62f, .62f}) m.st = S(0x2050ff, M_GLOW, .4f, 1.0f), m.box({.72f, bar + .075f, z}, {.10f, .055f, .20f});
    m.st = S(0xffa010, M_GLOW, .4f, .8f), m.box({.72f, bar + .075f, 0}, {.10f, .055f, .30f});
    for (float z : {-1.12f, 1.12f}) m.box({-4.80f, 2.30f, z}, {.012f, .06f, .06f});
    return;
  }
  if (part == PG_LAMPS) {  // second pair of headlamps above the blade, and the bar of beacons at rest
    m.st = steel;
    for (float z : {-.98f, .98f}) {
      m.cyl({3.95f, 1.45f, z}, {4.02f, 1.98f, z * 1.02f}, .02f, .02f, 6, true);
      m.roundBox({4.04f, 2.05f, z * 1.02f}, {.07f, .085f, .12f}, .02f);
      m.st = S(0xe8eef0, M_PLAIN, .1f), m.box({4.113f, 2.05f, z * 1.02f}, {.003f, .065f, .10f});
      m.st = steel;
    }
    for (float z : {-.7f, .7f}) m.bbox({.68f, 2.86f, z - .03f}, {.76f, bar + .02f, z + .03f});
    m.bbox({.60f, bar - .01f, -.88f}, {.84f, bar + .025f, .88f});
    for (float z : {-.62f, .62f}) m.st = S(0x18306a, M_PLAIN, .2f), m.box({.72f, bar + .075f, z}, {.095f, .05f, .19f});
    m.st = S(0xa05808, M_PLAIN, .25f), m.box({.72f, bar + .075f, 0}, {.095f, .05f, .29f});
    return;
  }
  if (part == PG_BLADE) {
    const float H = BLADE_H;
    sheetOf(m, [](float u, float y) { return blade(u, y); }, H, {-.05f, 0, -.022f}, 7, 0xd8741c);
    m.st = S(0x141516, M_RUBBER, .85f);  // the flap along the top keeps the snow off the glass
    for (int i = 0; i < 6; i++) {
      const vec3 a = blade(-1 + i / 3.f, H), b = blade(-1 + (i + 1) / 3.f, H), o{.16f, .15f, 0};
      m.quad(b, a, a + o, b + o), m.quad(b + o, a + o, a, b);
    }
    m.st = S(0x2a2c30, M_PLAIN, .6f);
    for (float u : {-.86f, -.5f, -.16f, .16f, .5f, .86f}) {  // ribs behind it
      const vec3 a = blade(u, .10f), b = blade(u, .55f), c = blade(u, 1.0f), o{-.10f, 0, -.03f};
      m.cyl(a + o, b + o, .05f, .05f, 6, true), m.cyl(b + o, c + o, .05f, .05f, 6, true);
    }
    for (float y : {.22f, .78f}) m.cyl(blade(-.95f, y) + vec3{-.12f, 0, 0}, blade(.95f, y) + vec3{-.12f, 0, 0}, .055f, .055f, 6, true);
    for (float z : {-.55f, .55f}) m.cyl({4.62f, .52f, z}, {BLADE_X - .16f - .45f * z, .36f, z}, .07f, .07f, 7, true);  // push frame
    m.bbox({4.58f, .40f, -.75f}, {4.74f, .66f, .75f});
    m.st = grey;
    for (float z : {-.7f, .7f}) m.cyl({4.70f, .62f, z * .5f}, blade(z, .5f) + vec3{-.16f, 0, 0}, .04f, .04f, 7, true);  // the rams that turn it
    m.cyl({4.66f, 1.10f, 0}, {BLADE_X - .25f, .62f, 0}, .05f, .05f, 7, true);
    m.st = steel;
    m.bbox({4.56f, .60f, -.10f}, {4.72f, 1.16f, .10f});
    for (float u : {-1.f, 1.f}) {  // rods by which the driver sees where it ends
      const vec3 a = blade(u * .98f, H);
      m.st = S(0xe8501a, M_PLAIN, .5f);
      m.cyl(a, a + vec3{0, .75f, 0}, .014f, .014f, 5, true);
    }
    m.st = S(0xf0f0ee, M_PLAIN, .4f);  // stripes at the ends
    for (int i = 0; i < 2; i++) {
      const float u = i ? .93f : -.93f;
      const vec3 a = blade(u - .03f, .35f), b = blade(u + .03f, .35f), c = blade(u + .03f, .95f), e = blade(u - .03f, .95f), o{.006f, 0, .002f};
      m.quad(b + o, a + o, e + o, c + o);
    }
    return;
  }
  if (part == PG_WING) {  // about its hinge, along -x; it is turned out when it works
    sheetOf(m, [](float u, float y) { return vec3{-1.25f - 1.25f * u, .02f + y, .55f * (y - .4f) * (y - .4f)}; }, .82f, {0, 0, -.045f}, 5, 0xd8741c);
    m.st = S(0x2a2c30, M_PLAIN, .6f);
    for (float x : {-.4f, -1.25f, -2.1f}) m.cyl({x, .1f, -.05f}, {x, .8f, -.05f}, .04f, .04f, 6, true);
    m.cyl({-.1f, .45f, -.08f}, {-2.4f, .45f, -.08f}, .045f, .045f, 6, true);
    m.st = S(0xe8501a, M_PLAIN, .5f);
    m.cyl({-2.45f, .85f, 0}, {-2.45f, 1.55f, 0}, .013f, .013f, 5, true);
    return;
  }
  if (part == PG_WATER) {  // the tank that takes the place of the body, a pipe with nozzles in front, another behind
    const int N = 22, R = 6;
    m.st = coat;
    const auto ring = [&](float x, float k) {
      Ring r{{x, 2.02f, 0}, {0, .82f * k, 0}, {0, 0, 1.16f * k}, {1, 1, 1}, M_CARPAINT, .38f};
      return r;
    };
    const Ring rg[] = {ring(-4.62f, .80f), ring(-4.55f, .93f), ring(-4.42f, 1), ring(-.52f, 1), ring(-.39f, .93f), ring(-.32f, .80f)};
    m.loft(rg, R, N, true, .8f);
    m.st = grey;
    for (float x : {-4.0f, -2.47f, -.95f}) {  // straps, and what it lies on
      const Ring b[] = {{{x - .04f, 2.02f, 0}, {0, .828f, 0}, {0, 0, 1.168f}, rgb(0x7c8084), M_METAL, .4f}, {{x + .04f, 2.02f, 0}, {0, .828f, 0}, {0, 0, 1.168f}, rgb(0x7c8084), M_METAL, .4f}};
      m.loft(b, 2, N, false, .8f);
      m.st = steel, m.bbox({x - .08f, 1.02f, -.75f}, {x + .08f, 1.32f, .75f}), m.st = grey;
    }
    m.cyl({-2.47f, 2.80f, 0}, {-2.47f, 2.94f, 0}, .30f, .30f, 18, true);  // the lid
    for (float z : {-.24f, .24f}) m.cyl({-4.70f, .80f, z}, {-4.70f, 2.75f, z}, .018f, .018f, 6, true);
    for (int i = 0; i < 6; i++) m.cyl({-4.70f, .95f + i * .30f, -.24f}, {-4.70f, .95f + i * .30f, .24f}, .014f, .014f, 5, true);
    m.st = S(0xf4f6f8, M_PLAIN, .4f);  // a white band along it
    for (float z : {-1.f, 1.f})
      for (int i = 0; i < 1; i++) m.bbox({-4.2f, 1.96f, z * 1.163f - .004f}, {-.7f, 2.10f, z * 1.163f + .004f});
    m.st = grey;
    m.cyl({4.78f, .44f, -1.05f}, {4.78f, .44f, 1.05f}, .05f, .05f, 8, true);
    for (float z : {-.95f, -.5f, 0.f, .5f, .95f}) m.cyl({4.78f, .44f, z}, {4.92f, .36f, z}, .03f, .05f, 7, true);
    for (float z : {-.6f, .6f}) m.cyl({4.4f, .58f, z}, {4.78f, .44f, z}, .03f, .03f, 6, true);
    m.cyl({-4.80f, .56f, -1.05f}, {-4.80f, .56f, 1.05f}, .04f, .04f, 8, true);
    return;
  }
  // PG_BODY: floor, walls with posts, tailgate, and the salt
  const float x0 = -4.72f, x1 = -.12f, y0 = 1.16f, y1 = 2.42f, W = 1.22f;
  m.st = coat;
  for (float z : {-1.f, 1.f}) {
    m.bbox({x0, y0, std::min(z * W, z * (W - .05f))}, {x1, y1, std::max(z * W, z * (W - .05f))});
    m.bbox({x0, y1 - .06f, z * (W - .01f) - .06f}, {x1, y1 + .06f, z * (W - .01f) + .06f});
    m.bbox({x0, y0 - .04f, z * (W - .01f) - .05f}, {x1, y0 + .08f, z * (W - .01f) + .05f});
    for (int i = 0; i < 7; i++) m.box({lerp(x0 + .06f, x1 - .06f, i / 6.f), (y0 + y1) * .5f, z * (W + .025f)}, {.045f, (y1 - y0) * .5f, .035f});
  }
  m.bbox({x1 - .05f, y0, -W}, {x1, y1 + .32f, W});       // headboard and the shield over the cab
  m.quad({x1, y1 + .32f, W}, {x1 + .62f, y1 + .52f, W}, {x1 + .62f, y1 + .52f, -W}, {x1, y1 + .32f, -W});
  m.quad({x1, y1 + .29f, -W}, {x1 + .62f, y1 + .49f, -W}, {x1 + .62f, y1 + .49f, W}, {x1, y1 + .29f, W});
  m.bbox({x0 - .06f, y0, -W + .02f}, {x0, y1 - .10f, W - .02f});  // tailgate
  for (float z : {-.7f, 0.f, .7f}) m.box({x0 - .085f, (y0 + y1) * .5f - .05f, z}, {.03f, .56f, .045f});
  m.st = steel;
  m.bbox({x0, y0 - .06f, -W + .04f}, {x1, y0, W - .04f});
  for (float z : {-.34f, .34f}) m.bbox({x0 + .1f, 1.0f, z - .05f}, {x1, y0 - .04f, z + .05f});
  {  // a heap of it, grey white
    const int A = 9, B = 5;
    m.st = S(0xc9c6bd, M_PLAIN, .95f);
    const auto at = [&](int i, int k) {
      const float a = i / (float)A, b = k / (float)B * 2 - 1;
      return vec3{lerp(x0 + .02f, x1 - .06f, a), 1.92f + .52f * sinf(PI * clampf(a, .04f, .96f)) * (1 - .75f * b * b) + .035f * sinf(i * 2.3f + k * 4.1f), b * (W - .06f)};
    };
    for (int i = 0; i < A; i++)
      for (int k = 0; k < B; k++) m.quad(at(i, k), at(i, k + 1), at(i + 1, k + 1), at(i + 1, k));
  }
  m.st = grey;  // the spreader: a trough across, a chute, the disc
  m.bbox({x0 - .42f, .92f, -1.05f}, {x0 - .08f, 1.20f, 1.05f});
  m.bbox({x0 - .38f, .62f, -.16f}, {x0 - .12f, .92f, .16f});
  m.cyl({x0 - .28f, .40f, 0}, {x0 - .28f, .44f, 0}, .30f, .30f, 16, true);
  for (int i = 0; i < 4; i++) m.box({x0 - .28f + .15f * cosf(i * PI / 2), .46f, .15f * sinf(i * PI / 2)}, {i & 1 ? .015f : .13f, .025f, i & 1 ? .13f : .015f});
  for (int i = 0; i < 8; i++) m.st = S(i & 1 ? 0xf0f0ee : 0xe0641a, M_PLAIN, .35f), m.box({x0 - .425f, 1.06f, lerp(-.95f, .95f, i / 7.f)}, {.003f, .09f, .10f});
  m.st = S(0xa05808, M_PLAIN, .25f);
  for (float z : {-1.12f, 1.12f}) m.box({x0 - .07f, 2.30f, z}, {.008f, .055f, .055f});
}
// ---- the deck of the tow truck. 0 the deck, as it lies flat; 1 what stays on the frame; 2 the lamps alight ----
static void towGear(Mesh &d, int part) {
  MB m(&d);
  const float a = TowDeck::TAIL, b = TowDeck::HEAD, y = TowDeck::TOP, w = 1.20f;
  const Finish steel = S(0x1a1b1d, M_PLAIN, .8f), alloy = S(0xa8acb0, M_METAL, .4f, 0, .8f);
  const float bar = 3.10f;
  if (part == 2) {
    m.st = S(0xffa010, M_GLOW, .4f, .8f);
    for (float z : {-.72f, -.36f, .36f, .72f}) m.box({.62f, bar, z}, {.10f, .05f, .15f});
    return;
  }
  if (part == 1) {
    m.st = alloy;  // headboard
    for (float z : {-1.12f, 1.12f}) m.bbox({.00f, 1.05f, z - .04f}, {.09f, 2.62f, z + .04f});
    for (float h : {1.45f, 1.85f, 2.25f, 2.60f}) m.bbox({.01f, h - .03f, -1.12f}, {.08f, h + .03f, 1.12f});
    m.st = steel;
    for (float z : {-.7f, .7f}) m.bbox({.58f, 2.86f, z - .03f}, {.66f, bar - .04f, z + .03f});
    m.bbox({.50f, bar - .07f, -.95f}, {.74f, bar - .045f, .95f});
    m.st = S(0xa05808, M_PLAIN, .25f);
    for (float z : {-.72f, -.36f, .36f, .72f}) m.box({.62f, bar, z}, {.095f, .045f, .145f});
    for (float z : {-1.f, 1.f}) {  // boxes for chains and straps
      m.st = alloy;
      m.bbox({-1.25f, .50f, std::min(z * .72f, z * 1.18f)}, {.10f, 1.0f, std::max(z * .72f, z * 1.18f)});
      m.st = steel;
      for (float x : {-.92f, -.25f}) m.box({x, .78f, z * 1.185f}, {.12f, .02f, .008f});
      m.bbox({TowDeck::LEVER - .30f, .86f, std::min(z * 1.17f, z * 1.27f)}, {TowDeck::LEVER + .30f, .97f, std::max(z * 1.17f, z * 1.27f)});  // the levers, the same ones on both sides
      for (int i = 0; i < 4; i++) {
        const float x = TowDeck::LEVER - .21f + .14f * i;
        m.st = S(0xb8bcc0, M_METAL, .3f, 0, .8f), m.cyl({x, .94f, z * 1.24f}, {x, TowDeck::LEVER_Y - .02f, z * TowDeck::LEVER_Z}, .011f, .011f, 6, true);
        m.st = S(i & 1 ? 0xa01814 : 0x101113, M_PLAIN, .35f), m.ball({x, TowDeck::LEVER_Y, z * TowDeck::LEVER_Z}, {.026f, .026f, .026f}, 8, 6);
        m.st = steel;
      }
    }
    m.cyl({TowDeck::PX, TowDeck::PY - .06f, -.7f}, {TowDeck::PX, TowDeck::PY - .06f, .7f}, .06f, .06f, 8, true);
    return;
  }
  m.st = alloy;
  m.bbox({a, y - .10f, -w}, {b, y, w});
  m.st = S(0x7c8084, M_METAL, .5f, 0, .6f);
  for (float x = a + .35f; x < b - .2f; x += .45f) m.box({x, y + .004f, 0}, {.012f, .006f, w - .12f});
  m.st = steel;
  for (float z : {-w + .03f, w - .03f}) m.bbox({a + .15f, y, z - .03f}, {b, y + .10f, z + .03f});
  for (float z : {-.42f, .42f}) m.bbox({a + .3f, y - .20f, z - .05f}, {b, y - .10f, z + .05f});
  m.bbox({a - .16f, y - .10f, -w + .06f}, {a, y - .045f, w - .06f});  // the lip it rides up on
  m.st = S(0x2c2e31, M_METAL, .5f);
  const float wx = TowDeck::DRUM, wy = TowDeck::DRUM_Y;  // the winch: what turns on it is drawn by Trades::cables()
  m.bbox({b - .36f, y, -.32f}, {b - .04f, y + .05f, .32f});
  for (float z : {-.215f, .215f}) m.bbox({wx - .05f, y + .05f, z - .012f}, {wx + .05f, wy + .03f, z + .012f});
  m.cyl({wx, wy, .22f}, {wx, wy, .36f}, .075f, .075f, 12, true);  // its motor
  m.st = S(0x8d9196, M_METAL, .45f, 0, .7f);
  for (int i = 0; i < 12; i++) m.cyl({wx, wy, lerp(-.17f, .17f, i / 12.f)}, {wx, wy, lerp(-.17f, .17f, (i + 1) / 12.f)}, TowDeck::WOUND, TowDeck::WOUND - .006f, 12, false);
  for (int i = 0; i < 12; i++)
    for (float z : {-w - .001f, w + .001f}) m.st = S(i & 1 ? 0xf0f0ee : 0xc01c18, M_PLAIN, .35f), m.box({lerp(a + .3f, b - .3f, i / 11.f), y - .05f, z}, {.16f, .025f, .002f});
}
#endif
