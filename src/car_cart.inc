// A golf cart, part of CarBuild: two seats side by side over the batteries, a thin roof on four posts, no doors. Nobody's badge. Measures of the common ones: 2.38 m long, 1.2 wide, 1.8 high,
// axles 1.63 m apart, tyres of 46 cm. What stands behind the seat is drawn by itself, see cartBack().
struct CartHalf {  // the skin of the cowl or of the body under the seat: x along it, v 0 the middle of the top, 1 its edge, 2 the lowest edge
  bool tail;
  vec3 operator()(float x, float v) const {
    const float ax = tail ? -.83f : .80f, end = tail ? -1.19f : 1.19f, from = tail ? .10f : .50f, u = sat((x - from) / (end - from)), e = fabsf(x - ax);
    const float top = tail ? lerp(.62f, .47f, smooth(.62f, 1, u)) : .905f - .10f * u - .30f * powf(u, 5), w = (tail ? .575f : .57f) * powf(std::max(0.f, 1 - powf(u, tail ? 7 : 4.2f)), .42f);
    const float edge = top - (tail ? .06f : .13f), low = e < .285f ? std::max(.27f, .23f + sqrtf(.285f * .285f - e * e)) : .27f;
    if (v <= 1) {
      const float a = v * PI * .5f;
      return {x, edge + (top - edge) * powf(std::max(0.f, cosf(a)), .55f), w * sgn(a) * powf(fabsf(sinf(a)), .62f)};
    }
    return {x, lerp(edge, std::min(low, edge - .02f), v - 1), w - .02f * (v - 1)};
  }
  vec3 out(float x, float v) const {  // the way it looks
    const vec3 a = (*this)(x + .004f, v) - (*this)(x - .004f, v), b = (*this)(x, v + .004f) - (*this)(x, v - .004f);
    vec3 n = norm(cross(a, b));
    return dot(n, vec3{tail ? -.4f : .4f, .4f, .4f}) < 0 ? -n : n;
  }
  vec3 on(float x, float v, float off) const { return (*this)(x, v) + out(x, v) * off; }
};
static constexpr float CART_ROOF = 1.755f;
void cart() {
  const CartHalf nose{false}, tail{true};
  const Finish black = S(0x1a1b1d, M_PLAIN, .7f), mat_ = S(0x232425, M_CLOTH, .95f), shell = S(0xe9e6dc, M_PLAIN, .4f), post = S(0x1d1f21, M_METAL, .5f, 0, .3f), vinyl = S(0xcfc5ae, M_PLAIN, .55f), seam = S(0xb3a88f, M_PLAIN, .6f);
  o.helm = {.275f, .985f, s.seat.z}, o.helmR = .172f, o.helmTilt = .72f;
  o.floorY = .305f, o.roofY = CART_ROOF - .03f;
  o.head = {1.15f, .62f, .36f}, o.tail = {-1.19f, .52f, .42f};
  Cuts V;
  for (int i = 0; i <= n(12); i++) V.push_back(powf((float)i / n(12), 1.35f));  // closer where it bends
  V.push_back(hi ? 1.5f : 2.f);
  if (hi) V.push_back(2);
  for (bool back : {false, true}) {
    const CartHalf &f = back ? tail : nose;
    Cuts X = lin(back ? -1.19f : .50f, back ? .10f : 1.19f, n(back ? 34 : 24));
    for (float x : back ? Cuts{-1.115f, -.545f, -1.17f, -1.183f} : Cuts{1.085f, .515f, 1.16f, 1.18f}) X.push_back(x);
    std::sort(X.begin(), X.end());
    both(o.body, [&](Pen &k) {
      k.hy = .45f;
      k.m.st = paint;
      k.grid(X, V, f);
      if (!hi) return;
      k.m.st = black;  // a rubber lip along the lowest edge and round the wheel
      k.grid(X, {0, 1}, [&](float x, float v) { return f.on(x, 2, .004f + .012f * v); });
      k.m.st = dark;
      const float ax = back ? s.axR : s.axF;
      k.in = true;
      k.grid(lin(.06f, PI - .06f, 12), {.30f, .555f}, [&](float a, float z) { return vec3{ax + cosf(a) * .283f, .23f + sinf(a) * .283f, z}; });
      k.in = false;
      for (int i = 0; i < 12; i++) {  // and its inner side
        const vec3 c{ax, .23f, .305f};
        const auto e = [&](float a) { return c + vec3{cosf(a) * .285f, sinf(a) * .285f, 0}; };
        k.m.quad(c, e(PI * i / 12), e(PI * (i + .5f) / 12), e(PI * (i + 1) / 12));
      }
    });
  }
  MB m(&o.body);
  m.st = pan;
  m.bbox({-1.05f, .19f, -.27f}, {1.02f, .27f, .27f});
  m.bbox({.05f, .255f, -.55f}, {.62f, .285f, .55f});
  m.st = mat_;
  m.bbox({.05f, .285f, -.55f}, {.70f, .305f, .55f});
  m.st = black;
  for (float z : {-.555f, .555f}) m.bbox({.06f, .245f, z - .015f}, {.55f, .315f, z + .015f});  // sill
  m.st = black;  // the wall before the feet, and the face of the dash
  m.quad({.72f, .30f, .55f}, {.72f, .30f, -.55f}, {.58f, .74f, -.55f}, {.58f, .74f, .55f});
  m.quad({.50f, .66f, .545f}, {.50f, .66f, -.545f}, {.46f, .885f, -.545f}, {.46f, .885f, .545f});
  m.quad({.50f, .66f, -.545f}, {.50f, .66f, .545f}, {.62f, .70f, .545f}, {.62f, .70f, -.545f});
  m.quad({.46f, .885f, .545f}, {.46f, .885f, -.545f}, {.56f, .905f, -.545f}, {.56f, .905f, .545f});
  m.st = black;  // body under the seat, seen from the front
  m.quad({.10f, .27f, -.555f}, {.10f, .27f, .555f}, {.10f, .60f, .555f}, {.10f, .60f, -.555f});
  if (hi) m.roundBox({-.18f, .635f, 0}, {.30f, .025f, .53f}, .02f);
  for (float z : {-.265f, .265f}) {  // two cushions and their backs, pale vinyl with a darker edge
    m.st = vinyl;
    m.roundBox({-.16f, .675f, z}, {.27f, .045f, .255f}, hi ? .035f : .01f);
    m.X = mTrans({-.375f, .93f, z}) * mQuat(qaxis({0, 0, 1}, .16f));
    m.roundBox({}, {.045f, .20f, .25f}, hi ? .035f : .01f);
    if (hi) {
      m.st = seam;
      m.box({.0455f, 0, 0}, {.0015f, .16f, .004f}), m.box({.0455f, .08f, 0}, {.0015f, .004f, .21f});
      m.st = black;
      m.box({-.048f, 0, 0}, {.006f, .17f, .22f});
    }
    m.X = mat4();
  }
  m.st = post;
  const int sg = hi ? 8 : 4;
  for (float z : {-1.f, 1.f}) {
    m.cyl({.585f, .86f, z * .515f}, {.435f, CART_ROOF - .02f, z * .505f}, .014f, .014f, sg, false);
    m.cyl({-.60f, .55f, z * .50f}, {-.66f, CART_ROOF - .02f, z * .505f}, .014f, .014f, sg, false);
    m.cyl({-.50f, .60f, z * .545f}, {-.46f, .86f, z * .555f}, .012f, .012f, sg, false);  // the bar beside the hip
    m.cyl({-.46f, .86f, z * .555f}, {-.18f, .86f, z * .555f}, .015f, .015f, sg, false);
    m.cyl({-.18f, .86f, z * .555f}, {-.12f, .62f, z * .545f}, .012f, .012f, sg, false);
  }
  if (hi) {
    m.cyl({-.63f, 1.10f, -.50f}, {-.63f, 1.10f, .50f}, .012f, .012f, 8, false);  // behind the backs
    for (float z : {-.35f, .35f}) m.cyl({-.63f, 1.10f, z}, {-.50f, 1.02f, z}, .009f, .009f, 6, false);
  }
  {  // roof: a shell a little higher in the middle, with a gutter at its edge
    Pen k(&o.body);
    const Cuts XR = lin(0, 1, n(16)), ZR = lin(-1, 1, n(14));
    const auto edge = [](float t) { return powf(std::max(0.f, 1 - powf(fabsf(2 * t - 1), 9)), .5f); };
    const auto up = [&](float t, float z) { return vec3{lerp(-.80f, .69f, t), CART_ROOF + .008f + .032f * (1 - z * z * z * z) * (1 - powf(fabsf(2 * t - 1), 6)), z * lerp(.50f, .59f, edge(t))}; };
    const auto low = [&](float t, float z) { return vec3{lerp(-.80f, .69f, t), CART_ROOF - .014f, z * lerp(.50f, .59f, edge(t))}; };
    k.m.st = shell;
    k.hy = 0;
    k.grid(XR, ZR, up);
    k.hy = 9;
    k.m.st = S(0xb9b6ad, M_PLAIN, .8f);
    k.grid(XR, ZR, low);
    k.hy = CART_ROOF;
    k.m.st = shell;
    for (float z : {-1.f, 1.f})
      for (size_t i = 0; i + 1 < XR.size(); i++) {
        const vec3 a = low(XR[i], z), b = low(XR[i + 1], z), c = up(XR[i + 1], z), d = up(XR[i], z);
        z > 0 ? k.m.quad(a, b, c, d) : k.m.quad(b, a, d, c);
      }
    for (float t : {0.f, 1.f})
      for (size_t i = 0; i + 1 < ZR.size(); i++) {
        const vec3 a = low(t, ZR[i]), b = low(t, ZR[i + 1]), c = up(t, ZR[i + 1]), d = up(t, ZR[i]);
        t > 0 ? k.m.quad(b, a, d, c) : k.m.quad(a, b, c, d);
      }
  }
  // windshield of clear plastic in two halves, the upper one folds down
  {
    MB g(&o.pane[VP_GLASS_F]);
    g.st = pane;
    if (!hi) g.st = S(0x9aa6ac, M_PANE, .1f, 0, .12f);
    const vec3 a{.592f, .88f, 0}, b{.443f, CART_ROOF - .03f, 0}, z{0, 0, .495f};
    g.quad(a + z, a - z, b - z, b + z), g.quad(a - z, a + z, b + z, b - z);
    m.st = black;
    const vec3 c = lerp(a, b, .34f);
    if (hi) m.box(c, {.008f, .008f, .50f});
    m.box(b, {.010f, .012f, .50f}), m.box(a, {.012f, .012f, .50f});
  }
  for (int q_ = 0; q_ < 2; q_++) {  // lamps: a patch of the skin itself
    const auto patch = [&](Mesh &d, const CartHalf &f, float x0, float x1, float v0, float v1, float off, Finish st) {
      Mesh t;
      Pen k(&t);
      k.m.st = st, k.hy = .45f;
      k.grid(lin(x0, x1, n(4)), lin(v0, v1, n(4)), [&](float x, float v) { return f.on(x, v, off); });
      addMesh(d, t, !q_);
    };
    const int R_ = q_ ? VP_LAMP_R : VP_LAMP_L;
    patch(o.part[R_], nose, 1.100f, 1.163f, 1.05f, 1.42f, .006f, S(0x16181a, M_PLAIN, .35f));
    patch(o.pane[R_], nose, 1.106f, 1.157f, 1.09f, 1.38f, .010f, S(0xdfe4e6, M_METAL, .12f, 0, .5f));
    patch(o.lit[q_ ? LT_HEAD_R : LT_HEAD_L], nose, 1.110f, 1.153f, 1.12f, 1.35f, .014f, S(0xfff3dc, M_GLOW, .5f, .55f));
    patch(o.body, tail, -1.180f, -1.150f, 1.08f, 1.45f, .006f, S(0x7a1216, M_PLAIN, .25f));
    patch(o.lit[LT_TAIL], tail, -1.178f, -1.152f, 1.12f, 1.40f, .010f, S(0xff1c10, M_GLOW, .5f, .22f));
    patch(o.lit[LT_BRAKE], tail, -1.178f, -1.152f, 1.10f, 1.42f, .013f, S(0xff1c10, M_GLOW, .5f, .6f));
  }
  m.st = black;
  m.roundBox({1.165f, .33f, 0}, {.035f, .055f, .30f}, .02f), m.roundBox({-1.165f, .33f, 0}, {.03f, .05f, .38f}, .02f);
  if (!hi) return;
  // dash: switch, forward and reverse, cups, charge; pedals
  const vec3 h = o.helm, col = norm(vec3{cosf(o.helmTilt), -sinf(o.helmTilt), 0});
  m.st = black;
  m.cyl(h + col * .02f, h + col * .42f, .022f, .028f, 10);
  for (float z : {-.13f, .13f}) {
    m.st = S(0x0a0b0c, M_PLAIN, .9f);
    m.cyl({.515f, .899f, z}, {.516f, .903f, z}, .041f, .041f, 16);
    m.st = black;
    for (int i = 0; i < 12; i++) {
      const float a = TAU * i / 12, b = TAU * (i + 1) / 12;
      m.cyl({.515f + .043f * cosf(a), .905f, z + .043f * sinf(a)}, {.515f + .043f * cosf(b), .905f, z + .043f * sinf(b)}, .004f, .004f, 5, false);
    }
  }
  const mat4 face = mTrans({.4755f, .79f, 0}) * mQuat(qbasis({0, 0, 1}, norm(vec3{-.04f, .225f, 0})));  // x to the right, y up, z to him
  m.X = face;
  m.st = S(0x2a2c2e, M_PLAIN, .5f), m.box({0, 0, .004f}, {.075f, .05f, .004f});
  m.st = S(0xc8cccf, M_METAL, .3f, 0, .8f), m.cyl({-.045f, .012f, .006f}, {-.045f, .012f, .018f}, .012f, .012f, 12);
  m.box({-.045f, .012f, .024f}, {.0035f, .013f, .010f});
  m.st = S(0x101214, M_PLAIN, .4f), m.box({.012f, 0, .012f}, {.012f, .024f, .008f});
  for (int i = 0; i < 5; i++) m.st = S(i < 1 ? 0xd23a2a : i < 2 ? 0xd8a020 : 0x3fae5a, M_PLAIN, .5f, .05f), m.box({.040f + i * .008f, 0, .009f}, {.003f, .008f, .001f});
  m.st = S(0x101112, M_PLAIN, .8f);
  for (float z : {-.36f, .36f}) m.box({z, -.01f, .002f}, {.13f, .055f, .003f});  // open boxes for balls and gloves
  m.X = mat4();
  m.st = S(0xf0efe8, M_PLAIN, .5f);
  for (int i = 0; i < 2; i++) m.ball({.478f, .757f, .30f + i * .05f}, {.0213f, .0213f, .0213f}, 10, 7);
  m.st = rubber;
  for (float z : {s.seat.z - .08f, s.seat.z + .10f}) m.X = mTrans({.60f, .40f, z}) * mQuat(qaxis({0, 0, 1}, .5f)), m.roundBox({}, {.012f, .055f, .045f}, .008f);
  m.X = mat4();
  m.st = S(0x2a2826, M_METAL, .6f, 0, .3f);
  for (float x : {s.axF, s.axR}) m.cyl({x, .23f, -s.track + .08f}, {x, .23f, s.track - .08f}, .026f, .026f, 8, false);
  m.st = S(0x3c3f42, M_METAL, .5f, 0, .5f);
  m.cyl({s.axR + .06f, .25f, -.10f}, {s.axR + .06f, .25f, .16f}, .085f, .085f, 14);  // motor
  // a long low mirror under the roof
  const vec3 g{.40f, CART_ROOF - .085f, 0};
  m.st = black;
  m.roundBox(g, {.012f, .038f, .20f}, .01f);
  for (float z : {-.12f, .12f}) m.cyl(g + vec3{0, .03f, z}, g + vec3{.01f, .075f, z}, .006f, .006f, 6, false);
  m.st = mirrorGlass;
  m.quadUV(g + vec3{-.013f, -.031f, -.19f}, g + vec3{-.013f, -.031f, .19f}, g + vec3{-.013f, .031f, .19f}, g + vec3{-.013f, .031f, -.19f}, {.24f, .30f, .76f, .70f});
  o.glass[2] = g;
}
// What a cart carries behind the seat. 0: the well for bags, 1: two bags with clubs in it, 2: a small cargo bed with tools instead.
static void cartBack(Mesh &d, int k, bool hi) {
  MB m(&d);
  const Finish black = S(0x1a1b1d, M_PLAIN, .7f), tube = S(0x1d1f21, M_METAL, .5f, 0, .3f), steel = S(0xb8bdc1, M_METAL, .3f, 0, .85f);
  const int sg = hi ? 8 : 4;
  if (k == 0) {
    m.st = black;
    m.bbox({-1.17f, .50f, -.42f}, {-.72f, .53f, .42f});
    m.bbox({-1.18f, .50f, -.42f}, {-1.155f, .60f, .42f});
    m.st = tube;
    m.cyl({-.86f, .98f, -.46f}, {-.86f, .98f, .46f}, .013f, .013f, sg, false);  // what the bags lean on, and its straps
    for (float z : {-.46f, .46f}) m.cyl({-.86f, .98f, z}, {-.65f, .98f, z * 1.08f}, .013f, .013f, sg, false);
    if (!hi) return;
    m.st = S(0x2a2c2e, M_CLOTH, .9f);
    for (float z : {-.22f, .22f}) m.box({-.875f, .98f, z}, {.004f, .02f, .14f});
    m.st = tube;  // a wire basket behind the backs
    for (float y : {.72f, .82f}) m.cyl({-.80f, y, -.40f}, {-.80f, y, .40f}, .005f, .005f, 5, false);
    for (int i = 0; i < 9; i++) m.cyl({-.80f, .66f, -.40f + i * .10f}, {-.80f, .82f, -.40f + i * .10f}, .003f, .003f, 4, false);
    return;
  }
  if (k == 1) {
    static const unsigned hue[2][2] = {{0x1f3552, 0xd8d8d2}, {0x8a2420, 0x1b1c1e}};
    for (int i = 0; i < 2; i++) {
      const float z = i ? .21f : -.21f;
      m.X = mTrans({-.99f, .53f, z}) * mQuat(qaxis({0, 0, 1}, -.10f));
      m.st = S(hue[i][0], M_CLOTH, .7f);
      m.cyl({0, 0, 0}, {0, .82f, 0}, .115f, .125f, hi ? 16 : 7);
      m.st = S(hue[i][1], M_CLOTH, .7f);
      m.cyl({0, .74f, 0}, {0, .84f, 0}, .130f, .130f, hi ? 16 : 7, hi);
      if (hi) {
        m.roundBox({-.115f, .22f, 0}, {.045f, .17f, .085f}, .03f), m.roundBox({-.115f, .56f, 0}, {.035f, .11f, .075f}, .025f);
        m.st = S(0x0c0c0d, M_PLAIN, .9f), m.cyl({0, .841f, 0}, {0, .842f, 0}, .115f, .115f, 14);
      }
      for (int c = 0; c < (hi ? 11 : 4); c++) {  // three under knitted hoods, the rest irons
        const float a = c * 2.4f + i, r = .03f + .06f * fmodf(c * .37f, 1.f), x = r * cosf(a), w = r * sinf(a), L = .93f + .035f * (c % 4) + (c < 3 ? .10f : 0);
        m.st = steel;
        m.cyl({x, .80f, w}, {x * 1.5f, L, w * 1.5f}, .006f, .006f, hi ? 5 : 3, false);
        if (c < 3) m.st = S(hue[i][c & 1], M_CLOTH, .95f), m.ball({x * 1.5f + .02f, L + .03f, w * 1.5f}, {.062f, .042f, .045f}, hi ? 9 : 5, hi ? 6 : 3);
        else m.box({x * 1.5f + .022f, L + .012f, w * 1.5f}, {.030f, .022f, .006f});
      }
      m.X = mat4();
    }
    return;
  }
  // the bed: a tub of black plastic, higher than the wheels, a flap behind
  const float x0 = -1.19f, x1 = -.56f, y0 = .63f, y1 = .84f, z = .57f;
  m.st = S(0x202224, M_PLAIN, .75f);
  m.bbox({x0, y0 - .02f, -z}, {x1, y0 + .01f, z});
  for (float q : {-1.f, 1.f}) m.bbox({x0, y0, std::min(q * z, q * (z - .025f))}, {x1, y1, std::max(q * z, q * (z - .025f))});
  m.bbox({x1 - .025f, y0, -z}, {x1, y1, z}), m.bbox({x0, y0, -z}, {x0 + .025f, y1, z});
  m.st = S(0x2c2f32, M_PLAIN, .6f);
  for (float q : {-1.f, 1.f}) m.bbox({x0 - .005f, y1, std::min(q * (z + .01f), q * (z - .035f))}, {x1 + .005f, y1 + .018f, std::max(q * (z + .01f), q * (z - .035f))});
  m.bbox({x0 - .008f, y1, -z}, {x0 + .035f, y1 + .018f, z}), m.bbox({x1 - .035f, y1, -z}, {x1 + .005f, y1 + .018f, z});
  if (hi) {
    for (int i = -3; i < 4; i++) m.bbox({x0 - .006f, y0 + .02f, i * .16f - .012f}, {x0, y1 - .01f, i * .16f + .012f});
    m.st = steel;
    for (float q : {-.44f, .44f}) m.box({x0 - .010f, y1 - .03f, q}, {.006f, .025f, .02f});
  }
  // a bucket, a coil of hose, a leaf rake and a shovel that lie across
  m.st = S(0xd8d6cc, M_PLAIN, .5f);
  m.cyl({-.74f, y0 + .01f, .36f}, {-.74f, y0 + .30f, .36f}, .115f, .140f, hi ? 16 : 7, false);
  m.st = S(0x3a3226, M_PLAIN, .95f);
  m.cyl({-.74f, y0 + .20f, .36f}, {-.74f, y0 + .24f, .36f}, .13f, .13f, hi ? 14 : 7);
  m.st = S(0x2f7a44, M_PLAIN, .5f);
  const int N = hi ? 18 : 8;
  for (int c = 0; c < (hi ? 4 : 1); c++)
    for (int i = 0; i < N; i++) {
      const float a = TAU * i / N, b = TAU * (i + 1) / N, r = .185f - .012f * (c & 1), y = y0 + .03f + .026f * c;
      m.cyl({-.88f + r * cosf(a), y, -.02f + r * sinf(a)}, {-.88f + r * cosf(b), y, -.02f + r * sinf(b)}, .015f, .015f, hi ? 6 : 4, false);
    }
  m.st = S(0xb08a54, M_WOOD, .7f);
  m.cyl({-1.10f, y0 + .05f, -.50f}, {-.30f, 1.33f, -.50f}, .014f, .014f, sg), m.cyl({-1.13f, y0 + .05f, -.42f}, {-.36f, 1.30f, -.42f}, .015f, .015f, sg);
  m.st = S(0x2f8a3e, M_PLAIN, .6f);
  for (int i = -3; i < 4; i++) m.cyl({-.30f, 1.33f, -.50f + i * .008f}, {-.17f, 1.47f, -.48f + i * .035f}, .005f, .004f, 4, false);
  m.st = S(0x6a6e72, M_METAL, .5f, 0, .5f);
  m.X = mTrans({-.29f, 1.36f, -.42f}) * mQuat(qaxis({0, 0, 1}, .72f));
  m.roundBox({}, {.12f, .008f, .085f}, .006f);
  m.X = mat4();
}
