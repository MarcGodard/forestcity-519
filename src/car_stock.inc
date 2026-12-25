// The stock car of the speedway, part of CarBuild: a late model as they run on short paved tracks, of no make. Welded frame under flat panels, a long low nose, a
// wide flat tail with a blade of clear plastic, no lamps and no glass in the doors; a net on the driver's side, bars in the other.
// Outside 4.95 x 1.99 x 1.27 m, wheels 2.67 m apart (105 inches), tyres 254 mm wide on 15 inch steel.
static CarDef stockDef() {
  CarDef d;
  const VehSpec &s = CUT[VK_STOCK];
  d.axF = s.axF, d.axR = s.axR, d.wy = s.wheelR, d.ra = s.wheelR + .060f;
  d.overF = .012f, d.overR = .014f, d.rs = .030f, d.flare = .004f, d.bulge = .010f, d.bowT = .05f, d.edge = .05f;
  d.plan = {{2.475f, 0}, {2.462f, .40f}, {2.415f, .70f}, {2.29f, .885f}, {2.05f, .965f}, {1.45f, .990f}, {.5f, .995f}, {-.6f, .995f}, {-1.5f, .992f}, {-2.15f, .975f}, {-2.385f, .945f}, {-2.448f, .84f}, {-2.468f, .5f}, {-2.475f, 0}};
  d.sh = {{-2.475f, .955f}, {-2.0f, .950f}, {-1.0f, .915f}, {.2f, .875f}, {1.0f, .835f}, {1.6f, .775f}, {2.05f, .690f}, {2.32f, .600f}, {2.475f, .560f}};
  d.ctr = {{-2.475f, .960f}, {-2.0f, .965f}, {-1.4f, .985f}, {.9f, .905f}, {1.5f, .850f}, {2.0f, .745f}, {2.3f, .630f}, {2.475f, .562f}};
  d.side = {{.10f, .020f}, {.20f, .006f}, {.34f, 0}, {.60f, 0}, {.78f, .010f}, {.90f, .024f}, {.97f, .034f}};
  d.nose = {{.09f, .030f}, {.18f, .004f}, {.28f, 0}, {.40f, .010f}, {.50f, .040f}, {.57f, .085f}};
  d.tail = {{.24f, .085f}, {.36f, .040f}, {.50f, .010f}, {.70f, 0}, {.90f, .004f}, {.97f, .012f}};
  d.over = {{-2.0f, .050f}, {-1.75f, .014f}, {.80f, .014f}, {1.0f, .060f}};
  d.y0 = .095f, d.yb = .150f, d.yF = .395f, d.yR = .47f;
  d.A[0] = {.80f, .845f}, d.A[1] = {.36f, 1.120f}, d.A[2] = {-.10f, 1.225f};
  d.C[0] = {-1.72f, .940f}, d.C[1] = {-1.30f, 1.140f}, d.C[2] = {-.86f, 1.230f};
  d.roofUp = .026f, d.crown = .032f, d.roofW = .565f;
  d.bowF = .14f, d.bowR = .08f;
  return d;
}
void stock() {
  const CarDef &c = sh.d;
  seatF = S(0x15161a, M_CLOTH, .8f);
  inner = S(0x8a9094, M_METAL, .5f, 0, .35f);  // bare sheet metal
  handleF = paint;
  setHelm(.50f, .30f);
  o.helmTilt = .30f;
  hood(2.23f, .98f, c.bowF * .8f);
  trunk(-2.36f, -1.90f, c.bowR * .6f, .76f, c.yR + .012f);
  // nose in one piece down to the road, an opening for the radiator low in it
  const float tE = sh.uOf(2.10f), oa = .46f, w0 = .20f, w1 = .315f;
  fascia(o.body, false, 0, tE, c.yF + .004f, {}, paint);
  fascia(o.part[VP_BUMP_F], false, 0, tE, c.y0, {{0, oa, w0, w1}}, paint, false);
  both(o.part[VP_BUMP_F], [&](Pen &k) {
    k.m.st = dark;
    k.recess(0, oa, w0, w1, .05f, [&](float t, float w, float dp) { return F(t, w, dp); }, n(5));
    k.m.st = S(0x5a5e62, M_METAL, .6f, 0, .3f);
    if (hi)
      for (float w : {.235f, .27f}) k.grid(lin(0, oa, 6), {w - .003f, w + .003f}, [&](float t, float y) { return F(t, y, .02f); });
    k.m.st = S(0x17181a, M_PLAIN, .8f);  // the splitter: a flat lip under the nose
    k.grid(lin(0, tE * .96f, n(10)), {0, 1}, [&](float t, float v) { return v == 0 ? F(t, c.y0, -.035f) : F(t, c.y0 + .012f, .01f); });
  });
  both(o.part[VP_BUMP_R], [&](Pen &k) {  // rear cover, open below
    k.m.st = paint;
    k.grid(cuts(0, sh.L - sh.uOf(-2.10f), step), {.30f, .38f, .47f}, [&](float t, float w) { return B(t, w); });
    k.m.st = dark;
    k.grid(lin(0, sh.L - sh.uOf(-2.10f), n(6)), {.14f, .30f}, [&](float t, float w) { return B(t, w, .10f); });
  });
  fascia(o.body, true, .755f, sh.L - sh.uOf(-2.10f), c.yR + .004f, {}, paint);
  const Edge a = line(.74f, .70f), d = line(-.60f, -.66f);
  wing(o.body, .73f, 2.10f, a, false);
  wing(o.body, -2.10f, -.65f, d, true);
  arches(paint);
  // the doors carry no handle and do not open on the real car: one climbs in by the window. Here they are parts that can be torn off
  door(0, d, a, inner, -.40f, -.5f);
  o.pivot[VP_DOOR_FL] = {.70f, .55f, -.97f}, o.pivot[VP_DOOR_FR] = {.70f, .55f, .97f};
  // roof, posts and screens. The panes of the sides stay out
  std::vector<Win> win = {{{0, .06f, 0}, {2, -.70f, -.62f}, -1}, {{2, -.78f, -.70f}, {2, -1.42f, -1.0f}, -1}};
  glasshouse(win, .90f, .94f, paint, paint);
  o.pane[VP_GLASS_L] = Mesh(), o.pane[VP_GLASS_RT] = Mesh();
  if (hi) {
    MB m(&o.body);
    const Finish tube = S(0xd8dadc, M_PLAIN, .45f);
    m.st = tube;
    const float zr = .50f, yr = 1.175f, yd = .84f;
    for (float q_ : {-1.f, 1.f}) {  // the cage: hoops before and behind him, bars in the doors
      m.cyl({.62f, .30f, q_ * .74f}, {.62f, yd, q_ * .74f}, .021f, .021f, 7, false);
      m.cyl({.62f, yd, q_ * .74f}, {-.08f, yr, q_ * zr}, .021f, .021f, 7, false);
      m.cyl({-.08f, yr, q_ * zr}, {-.80f, yr, q_ * zr}, .021f, .021f, 7, false);
      m.cyl({-.80f, yr, q_ * zr}, {-.80f, .30f, q_ * .74f}, .021f, .021f, 7, false);
      m.cyl({-.80f, yr - .02f, q_ * zr}, {-1.85f, .72f, q_ * .52f}, .019f, .019f, 7, false);
      for (float y : {.40f, .54f, .68f}) m.cyl({.62f, y, q_ * .76f}, {-.80f, y, q_ * .76f}, .019f, .019f, 7, false);
    }
    for (float x : {-.08f, -.80f}) m.cyl({x, yr, -zr}, {x, yr, zr}, .021f, .021f, 7, false);
    m.cyl({-.80f, yr, zr}, {-.80f, .55f, -.60f}, .019f, .019f, 7, false);
    m.st = S(0x9aa0a4, M_METAL, .5f, 0, .4f);
    for (float z : {-.16f, .16f}) m.cyl({.80f, .87f, z}, {-.02f, 1.225f, z * .9f}, .008f, .008f, 5, false);  // stone bars behind the windshield
    // window net on his side
    Pen k(&o.body);
    k.m.st = S(0x16171a, M_CLOTH, .9f);
    for (int i = 0; i <= 6; i++)
      k.grid(lin(.10f, .52f, 6), {i / 6.f * .78f + .06f, i / 6.f * .78f + .085f}, [&](float s_, float h) { vec3 p = sh.G(s_, h); return vec3{p.x, p.y, -p.z + .02f}; });
    for (int i = 0; i <= 7; i++)
      k.grid({lerp(.10f, .52f, i / 7.f) - .004f, lerp(.10f, .52f, i / 7.f) + .004f}, lin(.06f, .865f, 5), [&](float s_, float h) { vec3 p = sh.G(s_, h); return vec3{p.x, p.y, -p.z + .021f}; });
    // fuel cell between the frame rails, and the filler
    m.st = S(0x8e9296, M_METAL, .5f, 0, .4f);
    m.bbox({-2.22f, .30f, -.33f}, {-1.78f, .58f, .33f});
    m.st = S(0xc22420, M_PLAIN, .5f);
    const vec3 cap = sh.side(-1.62f, .86f);
    m.cyl({cap.x, cap.y, -cap.z + .01f}, {cap.x, cap.y, -cap.z - .012f}, .05f, .045f, 12);
  }
  {  // blade across the tail, 16 cm of clear plastic on two struts
    MB g(&o.pane[VP_GLASS_R]);
    g.st = S(0xaab6bc, M_PANE, .10f, 0, .10f);
    if (!hi) g.st = S(0x9aa6ac, M_METAL, .2f, 0, .2f);
    const vec3 p = sh.top(-2.42f, 0);
    const vec3 A{p.x + .03f, p.y - .01f, -.93f}, B_{p.x - .065f, p.y + .150f, -.93f}, C{B_.x, B_.y, .93f}, D{A.x, A.y, .93f};
    g.quad(D, A, B_, C), g.quad(A, D, C, B_);
    MB m(&o.part[VP_TRUNK]);
    m.st = paint;
    for (float z : {-.90f, -.30f, .30f, .90f}) {
      const vec3 t = sh.top(-2.20f, z * .9f);
      if (hi) m.cyl({t.x, t.y - .01f, z}, {B_.x + .012f, B_.y - .03f, z}, .007f, .007f, 5, false);
    }
    m.st = S(0x2a2c2f, M_METAL, .5f, 0, .4f);
    m.box({(A.x + B_.x) * .5f - .030f, A.y + .012f, 0}, {.012f, .016f, .93f});
  }
  seats({s.seat}, .27f);
  if (hi) {  // wings at the head of the seat, belts
    MB m(&o.body);
    m.st = seatF;
    for (float z : {-.19f, .19f}) m.roundBox({s.seat.x - .24f, s.seat.y + .58f, s.seat.z + z}, {.13f, .10f, .025f}, .02f);
    m.st = S(0xb0241e, M_CLOTH, .8f);
    for (float z : {-.07f, .07f}) m.box({s.seat.x - .11f, s.seat.y + .32f, s.seat.z + z}, {.012f, .17f, .022f});
  }
  cockpit(.86f, -1.55f, .885f, .80f, S(0x43474b, M_METAL, .6f, 0, .3f), .19f, false);
  underside(.125f, 2.0f, -2.2f, .80f);
  engineBay(.98f, 2.05f, .60f, .24f, .80f, 8, 0xd0601c);
  if (hi) {  // pipes out at the right behind the door, as the left turns want them
    MB m(&o.body);
    m.st = S(0x6a5a4c, M_METAL, .5f, 0, .5f);
    for (float x : {-.42f, -.54f}) m.cyl({x + .4f, .150f, .52f}, {x, .150f, 1.0f}, .038f, .038f, 10, false);
  }
}
// What is printed on number i: numbers on doors and roof, a second colour low on the sides and along the hood, names.
void stockPrint(Mesh &d, int i) {
  const StockPaint &q = RACER[i];
  const auto hue = [](unsigned h) { return S(h, M_CARPAINT, .32f); };
  both(d, [&](Pen &k) {
    k.m.st = hue(q.two);
    const auto wave = [&](float x) { return .33f + .17f * smooth(.9f, -1.9f, x) + .02f * sinf(x * 2.2f); };
    k.grid(cuts(-.93f, .97f, .12f), {0, 1}, [&](float x, float v) { return sh.side(x, lerp(.165f, wave(x), v), .0035f); });
    k.grid(cuts(-2.36f, -1.71f, .08f), {0, 1}, [&](float x, float v) { return sh.side(x, lerp(.50f, .50f + .22f * smooth(-1.7f, -2.3f, x) + .01f, v), .0035f); });
    k.hy = 0;
    if (i % 3 != 1)
      k.grid(cuts(1.02f, 2.18f, .10f), {i % 3 ? .0f : .16f, i % 3 ? .14f : .36f}, [&](float x, float z) { vec3 p = sh.top(x, z * lerp(1.f, .6f, sat((x - 1) / 1.2f))); p.y += .004f; return p; });
  });
  for (int s_ : {1, -1}) {
    decal(d, sh.uOf(.08f), .655f, .60f, .47f, stockNo[i], s_, .02f, {1, 1, 1}, .008f);
    decal(d, sh.uOf(-1.18f), .80f, .82f, .115f, stockBoard[i], s_, .01f, {1, 1, 1}, .008f);
    decal(d, sh.uOf(.66f), .55f, .34f, .20f, stockTape, s_, 0, {1, 1, 1}, .007f, 6);
  }
  {  // on the roof, to be read from the stands: they are on the right of the cars on the front stretch
    MB m(&d);
    m.st = S(0xffffff, M_SIGN, .4f);
    const int N = 6;
    const vec4 u = stockNo[i];
    for (int a = 0; a < N; a++)
      for (int b = 0; b < N; b++) {
        const auto P = [&](float a_, float b_) { vec3 p = sh.roof(lerp(.24f, .80f, a_ / N), lerp(-.80f, .80f, b_ / N)); p.y += .006f; return p; };
        const auto U = [&](float a_) { return lerp(u.z, u.x, a_ / N); };
        const auto V = [&](float b_) { return lerp(u.w, u.y, b_ / N); };
        const vec3 p0 = P(a, b), p1 = P(a, b + 1), p2 = P(a + 1, b + 1), p3 = P(a + 1, b), nn{0, 1, 0};
        const uint32_t v0 = m.vert(p0, nn, {U(a), V(b)});
        m.vert(p1, nn, {U(a), V(b + 1)}), m.vert(p2, nn, {U(a + 1), V(b + 1)}), m.vert(p3, nn, {U(a + 1), V(b)});
        if (cross(p1 - p0, p2 - p0).y > 0) m.tri(v0, v0 + 1, v0 + 2), m.tri(v0, v0 + 2, v0 + 3);
        else m.tri(v0, v0 + 2, v0 + 1), m.tri(v0, v0 + 3, v0 + 2);
      }
  }
  Pen n_(&d);
  const mat4 X = on(sh.L, .80f, .008f);
  flag(n_.m, X, .52f, .14f, stockNo[i]);
  const vec3 e = sh.G(.30f, .97f);
  for (float q_ : {1.f, -1.f}) flag(n_.m, mTrans({e.x, e.y + .022f, (e.z + .012f) * q_}) * mQuat(qbasis({q_, 0, 0}, {0, 1, 0})), .36f, .045f, stockWho[i]);
}
