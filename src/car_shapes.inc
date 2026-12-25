// Shells of today for city packs, part of CarBuild: crossover, crew cab pickup, sedan, five-door hatchback, minivan. Drawn in real metres, no
// copied designs. High belts, large wheels, thin lamps with diodes, black plastic below, dark glass behind the front seats.
static CarDef nowDef(int kind) {
  CarDef d;
  const VehSpec &s = CUT[kind];
  d.axF = s.axF, d.axR = s.axR, d.wy = s.wheelR, d.ra = s.wheelR + .05f;
  d.overF = .012f, d.overR = .016f, d.rs = .045f, d.flare = .012f, d.bulge = .014f, d.bowT = .05f, d.edge = .055f;
  switch (cutOf(kind)) {
    case VK_CROSS:
      d.plan = {{2.31f, 0}, {2.297f, .329f}, {2.26f, .594f}, {2.16f, .783f}, {1.95f, .883f}, {1.48f, .918f}, {.5f, .925f}, {-.6f, .928f}, {-1.31f, .925f}, {-1.87f, .898f}, {-2.12f, .813f}, {-2.245f, .638f}, {-2.298f, .353f}, {-2.31f, 0}};
      d.sh = {{-2.31f, 1.16f}, {-1.6f, 1.165f}, {-.4f, 1.12f}, {.9f, 1.075f}, {1.5f, 1.055f}, {1.95f, 1.02f}, {2.21f, .968f}, {2.31f, .955f}};
      d.ctr = {{-2.31f, 1.17f}, {.9f, 1.155f}, {1.5f, 1.13f}, {1.95f, 1.08f}, {2.13f, 1.03f}, {2.24f, .968f}, {2.31f, .956f}};
      d.side = {{.22f, .1f}, {.3f, .045f}, {.38f, .014f}, {.5f, .004f}, {.62f, .014f}, {.76f, .02f}, {.89f, .006f}, {.935f, 0}, {.99f, .01f}, {1.14f, .036f}};
      d.nose = {{.22f, .15f}, {.32f, .045f}, {.42f, .004f}, {.56f, 0}, {.64f, .008f}, {.8f, .018f}, {.9f, .035f}, {.97f, .07f}};
      d.tail = {{.24f, .13f}, {.34f, .035f}, {.44f, 0}, {.6f, 0}, {.66f, .022f}, {.8f, .03f}, {.95f, .018f}, {1.16f, .055f}};
      d.over = {{-3, .016f}, {.91f, .014f}, {1.05f, .070f}};
      d.y0 = .235f, d.yb = .335f, d.yF = .600f, d.yR = .62f, d.flare = .014f;
      d.A[0] = {.92f, 1.073f}, d.A[1] = {.49f, 1.445f}, d.A[2] = {.10f, 1.612f};
      d.C[0] = {-2.20f, 1.16f}, d.C[1] = {-2.11f, 1.45f}, d.C[2] = {-1.90f, 1.612f};
      d.roofUp = .034f, d.crown = .055f, d.roofW = .645f;
      d.bowF = .20f, d.bowR = .10f;
      break;
    case VK_PICKUP:  // one tub for cab and bed; the rail of the bed is its flange
      d.plan = {{2.95f, 0}, {2.94f, .42f}, {2.895f, .74f}, {2.77f, .915f}, {2.50f, .985f}, {2.0f, 1.01f}, {1.0f, 1.012f}, {-1.0f, 1.012f}, {-2.2f, 1.012f}, {-2.70f, 1.0f}, {-2.87f, .96f}, {-2.925f, .86f}, {-2.945f, .5f}, {-2.95f, 0}};
      d.sh = {{-2.95f, 1.375f}, {-1.3f, 1.365f}, {-1.1f, 1.33f}, {0, 1.305f}, {1.3f, 1.275f}, {2, 1.25f}, {2.55f, 1.205f}, {2.84f, 1.148f}, {2.95f, 1.135f}};
      d.ctr = {{-2.95f, 1.375f}, {-1.2f, 1.36f}, {1.3f, 1.345f}, {2, 1.32f}, {2.55f, 1.268f}, {2.76f, 1.212f}, {2.87f, 1.149f}, {2.95f, 1.136f}};
      d.side = {{.34f, .09f}, {.44f, .035f}, {.54f, .008f}, {.70f, 0}, {.86f, .012f}, {1.02f, .012f}, {1.10f, 0}, {1.18f, .006f}, {1.34f, .030f}};
      d.nose = {{.34f, .16f}, {.46f, .04f}, {.55f, 0}, {.72f, 0}, {.77f, .02f}, {.95f, .022f}, {1.08f, .045f}, {1.16f, .08f}};
      d.tail = {{.42f, .10f}, {.50f, .02f}, {.56f, 0}, {.72f, 0}, {.76f, .05f}, {.90f, .055f}, {1.25f, .05f}, {1.36f, .035f}};
      d.over = {{-1.30f, .060f}, {-1.14f, .014f}, {1.30f, .014f}, {1.46f, .085f}};
      d.overR = .045f;
      d.y0 = .36f, d.yb = .49f, d.yF = .745f, d.yR = .74f;
      d.ra = s.wheelR + .07f, d.flare = .026f;
      d.A[0] = {1.34f, 1.273f}, d.A[1] = {.99f, 1.63f}, d.A[2] = {.64f, 1.835f};
      d.C[0] = {-1.12f, 1.332f}, d.C[1] = {-1.07f, 1.62f}, d.C[2] = {-.94f, 1.838f};
      d.roofUp = .022f, d.crown = .055f, d.roofW = .73f;
      d.bowF = .20f, d.bowR = .03f, d.bowT = .045f;
      break;
    case VK_SALOON:
      d.plan = {{2.375f, 0}, {2.362f, .325f}, {2.325f, .585f}, {2.225f, .772f}, {2.015f, .871f}, {1.53f, .905f}, {.5f, .912f}, {-.6f, .915f}, {-1.33f, .912f}, {-1.935f, .885f}, {-2.185f, .8f}, {-2.31f, .625f}, {-2.363f, .348f}, {-2.375f, 0}};
      d.sh = {{-2.375f, 1.03f}, {-2.2f, 1.045f}, {-1.5f, 1.035f}, {-.2f, .99f}, {.95f, .945f}, {1.5f, .915f}, {2, .86f}, {2.27f, .802f}, {2.375f, .79f}};
      d.ctr = {{-2.375f, 1.035f}, {-2.3f, 1.05f}, {-2.18f, 1.1f}, {-1.7f, 1.115f}, {.95f, 1.02f}, {1.5f, .985f}, {2, .915f}, {2.19f, .865f}, {2.3f, .803f}, {2.375f, .791f}};
      d.side = {{.16f, .11f}, {.23f, .055f}, {.31f, .018f}, {.42f, .004f}, {.54f, .014f}, {.68f, .018f}, {.79f, .002f}, {.83f, 0}, {.89f, .014f}, {1.04f, .045f}};
      d.nose = {{.16f, .17f}, {.24f, .05f}, {.32f, .008f}, {.44f, 0}, {.54f, .008f}, {.66f, .026f}, {.74f, .05f}, {.8f, .085f}};
      d.tail = {{.18f, .14f}, {.28f, .04f}, {.38f, .004f}, {.52f, 0}, {.6f, .028f}, {.74f, .04f}, {.89f, .026f}, {1.03f, .055f}};
      d.over = {{-1.92f, .075f}, {-1.72f, .014f}, {.94f, .014f}, {1.08f, .070f}};
      d.overR = .030f;
      d.y0 = .17f, d.yb = .255f, d.yF = .505f, d.yR = .56f;
      d.A[0] = {.96f, .943f}, d.A[1] = {.47f, 1.235f}, d.A[2] = {-.02f, 1.347f};
      d.C[0] = {-1.95f, 1.04f}, d.C[1] = {-1.42f, 1.285f}, d.C[2] = {-.95f, 1.360f};
      d.roofUp = .036f, d.crown = .050f, d.roofW = .585f;
      d.bowF = .20f, d.bowR = .14f, d.edge = .06f;
      break;
    case VK_HATCH:
      d.plan = {{2.175f, 0}, {2.162f, .319f}, {2.125f, .576f}, {2.025f, .76f}, {1.815f, .856f}, {1.4f, .89f}, {.5f, .897f}, {-.6f, .9f}, {-1.38f, .897f}, {-1.735f, .87f}, {-1.985f, .785f}, {-2.11f, .61f}, {-2.163f, .342f}, {-2.175f, 0}};
      d.sh = {{-2.175f, 1.06f}, {-1.6f, 1.07f}, {-.4f, 1.03f}, {.88f, .985f}, {1.4f, .955f}, {1.82f, .9f}, {2.07f, .842f}, {2.175f, .83f}};
      d.ctr = {{-2.175f, 1.07f}, {.88f, 1.06f}, {1.4f, 1.025f}, {1.82f, .955f}, {1.99f, .905f}, {2.1f, .843f}, {2.175f, .831f}};
      d.side = {{.16f, .11f}, {.23f, .055f}, {.31f, .016f}, {.42f, .004f}, {.54f, .014f}, {.7f, .019f}, {.81f, .002f}, {.855f, 0}, {.91f, .012f}, {1.07f, .04f}};
      d.nose = {{.16f, .16f}, {.24f, .05f}, {.32f, .006f}, {.44f, 0}, {.52f, .006f}, {.68f, .024f}, {.77f, .046f}, {.84f, .08f}};
      d.tail = {{.18f, .13f}, {.28f, .035f}, {.38f, 0}, {.54f, 0}, {.6f, .026f}, {.76f, .032f}, {.91f, .018f}, {1.07f, .055f}};
      d.over = {{-3, .016f}, {.88f, .014f}, {1.02f, .066f}};
      d.y0 = .17f, d.yb = .255f, d.yF = .51f, d.yR = .56f;
      d.A[0] = {.90f, .983f}, d.A[1] = {.45f, 1.28f}, d.A[2] = {.03f, 1.392f};
      d.C[0] = {-2.07f, 1.065f}, d.C[1] = {-1.93f, 1.295f}, d.C[2] = {-1.64f, 1.388f};
      d.roofUp = .030f, d.crown = .045f, d.roofW = .595f;
      d.bowF = .18f, d.bowR = .085f;
      break;
    default:  // minivan: the hood hardly more than a lid, long roof
      d.plan = {{2.58f, 0}, {2.567f, .355f}, {2.53f, .64f}, {2.43f, .844f}, {2.22f, .952f}, {1.7f, .99f}, {.5f, .997f}, {-.6f, 1}, {-1.47f, .997f}, {-2.14f, .97f}, {-2.39f, .885f}, {-2.515f, .71f}, {-2.568f, .38f}, {-2.58f, 0}};
      d.sh = {{-2.58f, 1.15f}, {-1.6f, 1.14f}, {0, 1.105f}, {1.3f, 1.07f}, {1.8f, 1.035f}, {2.22f, .97f}, {2.47f, .908f}, {2.58f, .895f}};
      d.ctr = {{-2.58f, 1.16f}, {1.3f, 1.15f}, {1.8f, 1.105f}, {2.22f, 1.025f}, {2.39f, .97f}, {2.5f, .909f}, {2.58f, .896f}};
      d.side = {{.18f, .11f}, {.26f, .05f}, {.35f, .014f}, {.48f, .002f}, {.62f, .010f}, {.76f, .012f}, {.86f, 0}, {.94f, .008f}, {1.08f, .034f}};
      d.nose = {{.18f, .17f}, {.27f, .05f}, {.36f, .006f}, {.5f, 0}, {.6f, .008f}, {.76f, .026f}, {.84f, .046f}, {.91f, .085f}};
      d.tail = {{.22f, .12f}, {.32f, .03f}, {.42f, 0}, {.58f, 0}, {.64f, .03f}, {.85f, .035f}, {1.10f, .065f}};
      d.over = {{-3, .016f}, {1.36f, .014f}, {1.50f, .066f}};
      d.y0 = .20f, d.yb = .295f, d.yF = .555f, d.yR = .60f;
      d.A[0] = {1.38f, 1.067f}, d.A[1] = {.93f, 1.415f}, d.A[2] = {.45f, 1.630f};
      d.C[0] = {-2.46f, 1.15f}, d.C[1] = {-2.37f, 1.48f}, d.C[2] = {-2.18f, 1.662f};
      d.roofUp = .030f, d.crown = .060f, d.roofW = .70f;
      d.bulge = .018f, d.bowF = .22f, d.bowR = .085f, d.edge = .065f;
  }
  return d;
}

const Finish gloss = S(0x08090a, M_PLAIN, .12f), plastic = S(0x1d1f21, M_PLAIN, .62f), satin = S(0x9da2a6, M_METAL, .30f, 0, .8f);

// Plastic round the wheel arches, w wide.
void archTrim(float w, Finish f, float off = .014f) {
  const CarDef &c = sh.d;
  for (int e = 0; e < 2; e++) {
    const float ax = e ? c.axR : c.axF, a0 = asinf(clampf((c.yb - c.wy) / c.ra, -.6f, .6f));
    both(o.body, [&](Pen &k) {
      k.m.st = f;
      k.grid(lin(a0, PI - a0, n(20)), hi ? Cuts{0, .82f, 1} : Cuts{0, 1}, [&](float a, float t) {
        const float r = c.ra - .006f + w * t;
        return sh.side(ax + cosf(a) * r, c.wy + sinf(a) * r, t > .9f ? .002f : off);
      });
    });
  }
}
// A dark field on a bumper: an air curtain, a housing for fog lamps, a frame round the plate.
void vent(bool rear, float t0, float t1, float w0, float w1, Finish f, float off = .019f) {
  both(o.part[rear ? VP_BUMP_R : VP_BUMP_F], [&](Pen &k) {
    k.m.st = f;
    k.grid(lin(t0, t1, n(10)), lin(w0, w1, n(4)), [&](float t, float w) { return rear ? B(t, w, -off) : F(t, w, -off); });
  });
}
// Headlamp with diodes: a black box under clear plastic, two lenses, a line of light along its upper edge that burns by day too, drop: how far it turns
// down at the inner end. The turn signal is that line in amber.
void diodes(float t0, float t1, float w0, float w1, float drop = .5f) {
  const float dt = t1 - t0, dw = w1 - w0, wl = w1 - dw * .16f;
  o.head = F(t0 + dt * .42f, w0 + dw * .45f, .02f);
  const auto line = [=](Pen &k, float off, float fat) {
    k.grid(lin(t0 + dt * .05f, t1 - dt * .04f, n(8)), {wl - .007f * fat, wl + .007f * fat}, [&](float t, float w) { return F(t, w, -off); });
    if (drop > 0) k.grid({t0 + dt * .05f - .006f * (fat - 1), t0 + dt * .05f + .014f * fat}, {lerp(w1, w0, drop), wl}, [&](float t, float w) { return F(t, w, -off); });
  };
  pair(o.part[VP_LAMP_L], o.part[VP_LAMP_R], [&](Pen &k) {
    if (!hi) {
      k.m.st = S(0x23272b, M_METAL, .10f, 0, .35f);
      k.grid(lin(t0, t1, 3), {w0, w1}, [&](float t, float w) { return F(t, w); });
      k.m.st = S(0xd8dee2, M_PLAIN, .2f);
      line(k, .003f, 1);
      return;
    }
    k.m.st = S(0x141618, M_PLAIN, .3f);
    k.recess(t0, t1, w0, w1, .045f, [&](float t, float w, float dp) { return F(t, w, dp); }, 6);
    for (float a : {.36f, .62f}) {
      const vec3 p = F(t0 + dt * a, w0 + dw * .42f, .008f);
      const float r = std::min(dw * .34f, .036f);
      k.m.st = S(0x6a7076, M_METAL, .2f, 0, .8f);
      k.turn(p - vec3{.02f, 0, 0}, {1, 0, 0}, {{r * 1.25f, .014f}, {r * 1.05f, .010f}, {r, 0}}, 12);
      k.m.st = S(0xb8c6d0, M_METAL, .04f, 0, .5f);
      k.turn(p - vec3{.02f, 0, 0}, {1, 0, 0}, {{r, 0}, {r * .8f, .010f}, {r * .4f, .015f}, {.0005f, .017f}}, 12);
    }
    k.m.st = S(0xdfe5e8, M_PLAIN, .25f);
    line(k, -.006f, 1);
  });
  if (hi)
    pair(o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], [&](Pen &k) {
      k.m.st = S(0xc8d2d6, M_PANE, .04f, 0, .02f);
      k.grid(lin(t0, t1, 6), {w0, w1}, [&](float t, float w) { return F(t, w, .001f); });
    });
  pair(o.lit[LT_HEAD_L], o.lit[LT_HEAD_R], [&](Pen &k) {
    k.m.st = S(0xf4f7ff, M_GLOW, .5f, .6f);
    for (float a : {.36f, .62f}) k.turn(F(t0 + dt * a, w0 + dw * .42f, .002f), {1, 0, 0}, {{std::min(dw * .32f, .034f), 0}, {.0001f, .004f}}, 10);
  });
  pair(o.lit[LT_DAY], o.lit[LT_DAY], [&](Pen &k) {
    k.m.st = S(0xf2f6ff, M_GLOW, .5f, .34f);
    line(k, .004f, 1.15f);
  });
  pair(o.lit[LT_IND_L], o.lit[LT_IND_R], [&](Pen &k) {
    k.m.st = S(0xff9a1e, M_GLOW, .5f, .45f);
    line(k, .007f, 1.7f);
  });
}
// Tail lamp in one piece: dark red glass with a line of diodes round it, below or beside it amber and white.
void taillight(float t0, float t1, float w0, float w1, bool tall = false) {
  o.tail = B((t0 + t1) * .5f, (w0 + w1) * .5f, 0);
  const float a = tall ? t0 : lerp(t0, t1, .02f), b = tall ? t1 : lerp(t0, t1, .46f), c = lerp(w0, w1, tall ? .20f : .24f), e = lerp(w0, w1, tall ? .38f : .24f);
  taillamp(t0, t1, e, w1, 0, 0);
  taillamp(a, b, w0, c, 2, 0, true, 0x5e6266);
  if (tall) taillamp(a, b, c, e, 1, 0, true, 0x7c2210);
  else taillamp(b, t1, w0, c, 1, 0, true, 0x7c2210);  // amber behind red glass
  if (!hi) return;
  both(o.body, [&](Pen &k) {
    k.m.st = S(0x2c0508, M_PLAIN, .06f);
    const float mt = (t1 - t0) * .16f, mw = (w1 - e) * .28f;
    k.grid(lin(t0 + mt, t1 - mt, 5), {e + mw, w1 - mw}, [&](float t, float w) { return B(t, w, -.0055f); });
  });
}
// Reflectors at the corners, amber in front and red behind, as the law asks for here.
void markers(float xf, float yf, float xr, float yr) {
  if (!hi) return;
  for (int e = 0; e < 2; e++)
    both(o.part[e ? VP_BUMP_R : VP_BUMP_F], [&](Pen &k) {
      k.m.st = S(e ? 0x9a1016 : 0xd9791a, M_PLAIN, .15f);
      const float x = e ? xr : xf, y = e ? yr : yf;
      k.grid(lin(x - .055f, x + .055f, 2), {y - .013f, y + .013f}, [&](float a, float w) { return sh.side(a, w, e ? .016f : .008f); });
    });
}
// Wiper on the rear window, high third brake light, handle and plate recess of a tailgate.
void gateTrim(float w, float hw, bool wipe_) {
  if (!hi) return;
  Pen k(&o.part[VP_TRUNK]);
  k.m.st = plastic;
  k.grid(lin(-hw, hw, 6), {w - .012f, w + .022f}, [&](float t, float y) { return sh.skin(sh.L - t, y, .010f); });
  if (wipe_) {
    const vec3 p = sh.screen(true, .02f, .05f), q_ = sh.screen(true, .62f, .16f);
    k.m.st = rubber;
    k.bar(p + vec3{-.02f, .01f, 0}, q_ + vec3{-.018f, .01f, 0}, .006f, .007f);
  }
}
void lipOverGate(float reach) {  // spoiler at the end of the roof, third brake light in it
  Pen k(&o.part[VP_TRUNK]);
  k.hy = 0;
  k.m.st = paint;
  k.grid({0, .5f, 1}, lin(-.93f, .93f, n(10)), [&](float a, float b) {
    vec3 p = sh.roof(.985f, b);
    return p + vec3{-reach * a * (1 - .25f * b * b), .008f - .018f * a, 0};
  });
  k.m.st = gloss;
  k.grid({0, 1}, lin(-.93f, .93f, n(10)), [&](float a, float b) {
    vec3 p = sh.roof(.985f, b);
    return p + vec3{-reach * (1 - .25f * b * b) * (1 - a), -.010f - .02f * a, 0};
  });
  if (!hi) return;
  const vec3 p = sh.roof(.985f, 0) + vec3{-reach - .002f, -.008f, 0};
  k.m.st = S(0x7a0c12, M_PLAIN, .15f);
  k.m.box(p, {.004f, .007f, .14f});
  MB l(&o.lit[LT_BRAKE]);
  l.st = S(0xff2214, M_GLOW, .5f, .28f);
  l.box(p, {.006f, .008f, .142f});
}
void rails(float a, float b, float z, Finish f) {  // along the roof
  MB m(&o.body);
  m.st = f;
  for (float q_ : {-1.f, 1.f}) {
    if (!hi) {
      const vec3 p = sh.roof(a, q_ * z), q = sh.roof(b, q_ * z);
      m.box((p + q) * .5f + vec3{0, .03f, 0}, {(p.x - q.x) * .5f, .010f, .012f});
      continue;
    }
    std::vector<vec3> r;
    for (int i = 0; i <= 6; i++) r.push_back(sh.roof(lerp(a, b, i / 6.f), q_ * z) + vec3{0, i == 0 || i == 6 ? .004f : .036f, 0});
    m.tube(r, .013f, 6);
  }
}
void emblem(bool rear, float w, float r) {  // of no make: a bright oval
  if (!hi) return;
  Pen k(rear ? &o.part[VP_TRUNK] : &o.body);
  mat4 K = k.m.X;
  k.m.X = on(rear ? sh.L : 0, w, .012f);
  k.m.st = chrome;
  k.turnFlat({0, 0, 0}, {r * 1.5f, 0, 0}, {0, r, 0}, 18);
  k.m.st = gloss;
  k.turnFlat({0, 0, .002f}, {r * 1.2f, 0, 0}, {0, r * .68f, 0}, 18);
  k.m.X = K;
}
void sharkFin(float s_) {
  if (!hi) return;
  MB m(&o.body);
  const vec3 p = sh.roof(s_, 0);
  m.st = gloss;
  m.tri(m.vert(p + vec3{.10f, .0f, 0}, {0, 0, 1}, {0, 0}), m.vert(p + vec3{-.06f, .055f, 0}, {0, 0, 1}, {0, 0}), m.vert(p + vec3{-.08f, 0, .02f}, {0, 0, 1}, {0, 0}));
  m.tri(m.vert(p + vec3{.10f, .0f, 0}, {0, 0, -1}, {0, 0}), m.vert(p + vec3{-.08f, 0, -.02f}, {0, 0, -1}, {0, 0}), m.vert(p + vec3{-.06f, .055f, 0}, {0, 0, -1}, {0, 0}));
}
void lowerDoors(float y0, float y1, float x0, float x1, float x2, float x3, Finish f) {  // cladding, or a crease of bright metal
  doorStrips((y0 + y1) * .5f, y1 - y0, x0, x1, x2, x3, f);
}

void crossover() {
  const CarDef &c = sh.d;
  const bool cop = kind == VK_POLICE;
  hasLid[1] = false;
  seatF = S(cop ? 0x22262e : 0x202225, M_CLOTH, .75f);
  inner = S(cop ? 0x3a3c40 : 0x34363a, M_PLAIN, .8f);
  handleF = cop ? plastic : paint;
  privacy = .74f;
  setHelm(.46f, .31f);
  o.helmTilt = .36f;
  hood(2.17f, 1.06f, c.bowF * .8f);
  const float l1 = sh.uOf(1.93f), tE = sh.uOf(1.86f);
  fascia(o.body, false, 0, tE, c.yF + .006f, {{0, .50f, .612f, .815f}, {.46f, l1, .840f, .902f}}, paint);
  grille(0, .50f, .612f, .815f, cop ? 0 : 3, cop ? 5 : 6, gloss, .05f);
  surround(o.body, false, 0, .50f, .612f, .815f, .012f, cop ? plastic : satin, .008f);
  diodes(.46f, l1, .840f, .902f);
  emblem(false, .735f, .034f);
  bumper(false, .285f, c.yF, .56f, .335f, .455f, paint, .002f);
  vent(false, 0, .46f, .490f, .596f, gloss);
  vent(false, .68f, .82f, .36f, .56f, gloss);
  chin(false, .235f, .290f, plastic);
  bumperStrip(false, .318f, .040f, .010f, plastic);
  const float r1 = sh.L - sh.uOf(-1.96f), r0 = .47f, v0 = .86f, v1 = 1.045f;
  fascia(o.body, true, .455f, sh.L - sh.uOf(-1.90f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
  taillight(r0, r1, v0, v1);
  bumper(true, .30f, c.yR, 0, 0, 0, paint, .012f);
  vent(true, 0, .74f, .335f, .455f, plastic, .021f);
  chin(true, .24f, .304f, plastic);
  markers(1.93f, .545f, -1.93f, .52f);
  side4(line(.90f, .915f), line(-.09f, -.10f), line(-.10f, -.11f), line(-.845f, -1.045f, .4f, 1.0f), 1.86f, -1.90f, plastic);
  archTrim(.068f, plastic);
  glasshouse({{{0, .055f, 0}, {2, -.055f, -.115f}, 0}, {{2, -.145f, -.185f}, {2, -1.075f, -1.025f}, 1}, {{2, -1.14f, -1.09f}, {1, .22f, 0}, -1}}, .87f, .925f, gloss, gloss, false);
  tailgate(.455f, c.yR + .012f, .075f);
  lipOverGate(.11f);
  gateTrim(.865f, .30f, true);
  emblem(true, .985f, .026f);
  seats({s.seat, {-.76f, .70f, 0}}, .60f);
  if (cop) cage(-.32f, 1.06f, 1.52f, .74f, .58f);
  cockpit(.99f, -2.14f, 1.10f, .82f, inner, .33f);
  if (hi) {
    MB m(&o.body);
    m.st = S(0x17181a, M_CLOTH, .95f);
    m.bbox({-2.05f, .62f, -.70f}, {-1.16f, .64f, .70f});
  }
  underside(.24f, 2.05f, -2.1f, .78f);
  exhaust(-2.20f, .27f, .52f, .030f, .16f, true);
  engineBay(1.05f, 2.08f, .68f, .38f, 1.02f, 4, 0x1c1d1f);
  plates(.545f, .765f, VP_TRUNK, .020f, .014f);
  mirrors(.73f, 1.165f, cop ? plastic : paint, {.055f, .065f, .10f});
  sharkFin(.86f);
  if (cop) {
    antenna(sh.roof(.80f, .30f), .45f, {-.1f, 1, 0});
    return;
  }
  lowerDoors(.340f, .520f, .90f, -.09f, -.10f, -.835f, plastic);
  rails(.10f, .92f, .88f, gloss);
  if (hi) {
    MB g(&o.part[VP_TRUNK]);
    flag(g, on(sh.L - .30f, .800f, .006f), .24f, .050f, CarSigns::badge[8]);
  }
}
void saloon() {
  const CarDef &c = sh.d;
  const bool taxi = kind == VK_CAB;
  seatF = S(taxi ? 0x1e2226 : 0x1e2023, taxi ? M_PLAIN : M_CLOTH, taxi ? .5f : .75f);
  inner = S(0x303236, M_PLAIN, .8f);
  handleF = paint;
  setHelm(.46f, .30f);
  o.helmTilt = .38f;
  hood(2.225f, 1.10f, c.bowF * .8f);
  trunk(-2.225f, -2.08f, c.bowR * .85f, .44f, c.yR + .012f);
  const float l1 = sh.uOf(1.97f), tE = sh.uOf(1.90f);
  fascia(o.body, false, 0, tE, c.yF + .006f, {{0, .47f, .520f, .664f}, {.44f, l1, .682f, .738f}}, paint);
  grille(0, .47f, .520f, .664f, 0, 5, gloss, .05f);
  surround(o.body, false, 0, .47f, .520f, .664f, .010f, taxi ? plastic : chrome, .007f);
  diodes(.44f, l1, .682f, .738f, .6f);
  emblem(false, .605f, .030f);
  bumper(false, .235f, c.yF, .58f, .280f, .395f, paint, .002f);
  vent(false, 0, .43f, .425f, .500f, gloss);
  vent(false, .68f, .80f, .29f, .47f, gloss);
  chin(false, .165f, .240f, plastic);
  const float r1 = sh.L - sh.uOf(-2.03f), r0 = .45f, v0 = .800f, v1 = .945f;
  fascia(o.body, true, .445f, sh.L - sh.uOf(-1.95f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
  taillight(r0, r1, v0, v1);
  bumper(true, .26f, c.yR, 0, 0, 0, paint, .012f);
  vent(true, 0, .70f, .285f, .36f, plastic, .021f);
  chin(true, .195f, .264f, plastic);
  markers(1.96f, .46f, -1.90f, .50f);
  side4(line(.94f, .955f), line(-.05f, -.07f), line(-.06f, -.08f), line(-.86f, -1.045f, .3f, .95f), 1.90f, -1.95f, paint);
  glasshouse({{{0, .055f, 0}, {2, -.035f, -.095f}, 0}, {{2, -.115f, -.16f}, {1, .36f, .0f}, 1}}, .87f, .925f, gloss, gloss);
  seats({s.seat, {-.80f, .55f, 0}}, .57f);
  shelf(-1.16f, 1.015f, .76f);
  cockpit(1.02f, -1.18f, .985f, .81f, inner, .235f);
  underside(.18f, 2.12f, -2.18f, .76f);
  exhaust(-2.27f, .225f, .50f, .028f, .16f, true);
  engineBay(1.08f, 2.13f, .66f, .32f, .87f, 4, 0x1c1d1f);
  boot(-2.24f, -1.80f, .68f, .42f, 1.0f);
  plates(.455f, .845f, VP_TRUNK, .020f);
  mirrors(.76f, 1.030f, paint, {.055f, .058f, .098f});
  sharkFin(.93f);
  if (hi) {
    MB g(&o.part[VP_TRUNK]);
    if (!taxi) flag(g, on(sh.L - .30f, .965f, .006f), .20f, .042f, CarSigns::badge[10]);
    Pen b(&o.part[VP_TRUNK]);
    emblem(true, .950f, .022f);
  }
  if (!taxi) return;
  antenna({-2.02f, 1.105f, .30f}, .45f, {-.2f, 1, 0});
  for (int q_ : {1, -1}) {
    decal(o.part[q_ > 0 ? VP_DOOR_FR : VP_DOOR_FL], sh.uOf(.44f), .665f, .56f, .235f, CarSigns::cabDoor, q_);
    if (hi) decal(o.part[q_ > 0 ? VP_DOOR_RR : VP_DOOR_RL], sh.uOf(-.44f), .69f, .26f, .12f, CarSigns::cabMedal, q_);
  }
  roofLamp(sh.roof(.16f, 0));
}
void hatch5() {
  const CarDef &c = sh.d;
  hasLid[1] = false;
  seatF = S(0x25282c, M_CLOTH, .8f);
  inner = S(0x2e3034, M_PLAIN, .8f);
  handleF = paint;
  setHelm(.45f, .30f);
  o.helmTilt = .38f;
  hood(2.03f, 1.04f, c.bowF * .8f);
  const float l1 = sh.uOf(1.79f), tE = sh.uOf(1.72f);
  fascia(o.body, false, 0, tE, c.yF + .006f, {{0, .43f, .655f, .700f}, {.40f, l1, .700f, .775f}}, paint);
  grille(0, .43f, .655f, .700f, 0, 1, gloss, .04f);
  diodes(.40f, l1, .700f, .775f, .8f);
  emblem(false, .735f, .024f);
  bumper(false, .24f, c.yF, .56f, .275f, .455f, paint, .002f);
  vent(false, .66f, .77f, .29f, .46f, gloss);
  chin(false, .165f, .245f, plastic);
  const float r1 = sh.L - sh.uOf(-1.86f), r0 = .47f, v0 = .800f, v1 = .975f;
  fascia(o.body, true, .455f, sh.L - sh.uOf(-1.80f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
  taillight(r0, r1, v0, v1);
  bumper(true, .255f, c.yR, 0, 0, 0, paint, .012f);
  vent(true, 0, .66f, .28f, .385f, plastic, .021f);
  chin(true, .195f, .259f, plastic);
  markers(1.80f, .465f, -1.86f, .50f);
  side4(line(.86f, .875f), line(-.10f, -.12f), line(-.11f, -.13f), line(-.93f, -1.105f, .3f, .97f), 1.72f, -1.80f, paint);
  glasshouse({{{0, .055f, 0}, {2, -.085f, -.14f}, 0}, {{2, -.165f, -.205f}, {2, -1.135f, -1.07f}, 1}, {{2, -1.19f, -1.125f}, {1, .20f, 0}, -1}}, .87f, .925f, gloss, gloss, false);
  tailgate(.455f, c.yR + .012f, .075f);
  lipOverGate(.10f);
  gateTrim(.825f, .26f, true);
  emblem(true, .925f, .024f);
  seats({s.seat, {-.78f, .57f, 0}}, .56f);
  cockpit(.96f, -2.0f, 1.01f, .79f, inner, .235f);
  if (hi) {
    MB m(&o.body);
    m.st = S(0x17181a, M_CLOTH, .95f);
    m.bbox({-1.94f, .90f, -.66f}, {-1.14f, .915f, .66f});
  }
  underside(.18f, 1.95f, -1.98f, .74f);
  exhaust(-2.09f, .225f, .46f, .026f, .16f);
  engineBay(1.02f, 1.95f, .64f, .32f, .90f, 4, 0x1c1d1f);
  plates(.525f, .715f, VP_TRUNK, .020f, .014f);
  mirrors(.70f, 1.075f, paint, {.052f, .058f, .095f});
  sharkFin(.86f);
  if (hi) {
    MB g(&o.part[VP_TRUNK]);
    flag(g, on(sh.L - .31f, .755f, .006f), .18f, .038f, CarSigns::badge[11]);
  }
}
void minivan() {
  const CarDef &c = sh.d;
  hasLid[1] = false;
  seatF = S(0x2c2c2e, M_CLOTH, .75f);
  inner = S(0x45433f, M_PLAIN, .8f);
  handleF = paint;
  privacy = .74f;
  setHelm(.46f, .32f);
  o.helmTilt = .50f;
  hood(2.43f, 1.54f, c.bowF * .8f);
  const float l1 = sh.uOf(2.18f), tE = sh.uOf(2.10f);
  fascia(o.body, false, 0, tE, c.yF + .006f, {{0, .56f, .575f, .735f}, {.50f, l1, .765f, .838f}}, paint);
  grille(0, .56f, .575f, .735f, 0, 4, gloss, .05f);
  surround(o.body, false, 0, .56f, .575f, .735f, .010f, chrome, .007f);
  diodes(.50f, l1, .765f, .838f);
  emblem(false, .790f, .032f);
  bumper(false, .27f, c.yF, .60f, .315f, .435f, paint, .002f);
  vent(false, .72f, .86f, .33f, .47f, gloss);
  chin(false, .195f, .275f, plastic);
  const float r1 = sh.L - sh.uOf(-2.24f), r0 = .60f, v0 = .84f, v1 = 1.07f;
  fascia(o.body, true, .585f, sh.L - sh.uOf(-2.18f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
  taillight(r0, r1, v0, v1);
  bumper(true, .285f, c.yR, 0, 0, 0, paint, .012f);
  vent(true, 0, .78f, .31f, .40f, plastic, .021f);
  chin(true, .225f, .289f, plastic);
  markers(2.16f, .50f, -2.10f, .53f);
  side4(line(1.135f, 1.16f, .3f, 1.0f), line(.10f, .08f), line(.09f, .07f), line(-.97f, -.99f), 2.10f, -2.18f, paint);
  glasshouse({{{0, .06f, 0}, {2, .965f, .40f}, -1}, {{2, .93f, .365f}, {2, .115f, .065f}, 0}, {{2, .055f, .025f}, {2, -.98f, -.94f}, 1}, {{2, -1.03f, -.99f}, {1, .13f, 0}, -1}}, .87f, .92f, gloss, gloss, false);
  tailgate(.585f, c.yR + .012f, .075f);
  lipOverGate(.09f);
  gateTrim(.875f, .30f, true);
  emblem(true, 1.0f, .026f);
  seats({s.seat, {-.52f, .76f, 0}, {-1.52f, .78f, 0}}, .62f);
  cockpit(1.46f, -2.42f, 1.105f, .88f, inner, .33f);
  underside(.21f, 2.32f, -2.38f, .84f);
  exhaust(-2.48f, .26f, .55f, .030f, .16f);
  engineBay(1.53f, 2.34f, .72f, .36f, .98f, 6, 0x1c1d1f);
  plates(.520f, .765f, VP_TRUNK, .020f, .014f);
  mirrors(1.10f, 1.19f, paint, {.060f, .075f, .105f});
  sharkFin(.90f);
  // the rail its rear door slides along
  moulding(o.body, -2.14f, -1.0f, 1.035f, .020f, .003f, gloss);
  lowerDoors(.335f, .365f, 1.13f, .10f, .09f, -.95f, chrome);
  rails(.18f, .92f, .88f, satin);
  if (hi) {
    MB g(&o.part[VP_TRUNK]);
    flag(g, on(sh.L - .36f, .81f, .006f), .28f, .050f, CarSigns::badge[12]);
  }
}
// The bed behind the cab, open above; the tailgate is hinged at its floor.
static constexpr float BED_X0 = -2.875f, BED_X1 = -1.235f, BED_Y = .88f;
void bed() {
  const Finish liner = S(0x1a1b1d, M_PLAIN, .85f);
  const float zi = .80f, top_ = sh.sh(sh.uOf(-2.0f));
  const auto rim = [&](float x) { const vec2 r = sh.lip(sh.uOf(x), sh.over(sh.uOf(x))); return vec3{x, sh.sh(sh.uOf(x)), r.y}; };
  both(o.body, [&](Pen &k) {
    k.in = true;
    k.m.st = liner;
    k.grid(cuts(BED_X0, BED_X1, hi ? .28f : 1.7f), {0, .12f, 1}, [&](float x, float v) {
      const vec3 a = rim(x);
      return v < .5f ? vec3{x, a.y - v * .5f, lerp(a.z, zi, v / .12f)} : vec3{x, BED_Y, zi};
    });
    k.in = false;
    k.m.st = S(0x232527, M_PLAIN, .6f);  // cap of the rail
    k.grid(cuts(BED_X0, BED_X1, hi ? .28f : 1.7f), {0, 1}, [&](float x, float v) {
      const float u = sh.uOf(x);
      const vec2 r = sh.lip(u, sh.over(u) * v - .012f * (1 - v));
      return vec3{r.x, sh.sh(u) + .006f, r.y};
    });
    const float a = s.axR;
    k.m.st = liner;  // the wheel's hump
    k.m.bbox({a - .44f, BED_Y, .60f}, {a + .44f, BED_Y + .22f, zi + .01f});
  });
  Pen k(&o.body);
  k.hy = 0;
  k.m.st = liner;
  k.grid(cuts(BED_X0, BED_X1, hi ? .35f : 1.7f), lin(-zi, zi, hi ? 6 : 1), [&](float x, float z) { return vec3{x, BED_Y, z}; });
  k.m.bbox({BED_X1, BED_Y - .02f, -.93f}, {BED_X1 + .025f, top_, .93f});
  if (hi) {
    k.m.st = S(0x111213, M_PLAIN, .9f);
    for (int i = -5; i <= 5; i++) k.m.box({(BED_X0 + BED_X1) * .5f, BED_Y + .004f, i * .105f}, {(BED_X1 - BED_X0) * .5f - .03f, .006f, .022f});
    k.m.st = satin;
    for (float x : {-2.72f, -1.40f})
      for (float z : {-.775f, .775f}) k.m.box({x, 1.16f, z}, {.025f, .008f, .018f});
    k.m.st = S(0x0b0b0c, M_PLAIN, .9f);
    k.m.bbox({BED_X0 + .02f, BED_Y - .16f, -.72f}, {BED_X1, BED_Y - .03f, .72f});
  }
  // tailgate
  const float ft = .815f;
  Mesh &g = o.part[VP_TRUNK];
  both(g, [&](Pen &h) {
    h.m.st = paint;
    h.grid(cuts(0, ft, step, {.58f}), hi ? Cuts{0, .16f, .24f, .72f, .80f, .92f, 1} : Cuts{0, 1}, [&](float t, float v) {
      const float u = sh.L - t, y1 = sh.sh(u) - sh.d.rs, w = lerp(sh.d.yR + .012f, y1 + sh.d.rs * PI / 2, v);
      return sh.skin(u, w, v > .2f && v < .76f && t < .60f ? -.012f : 0);
    }, 2 | 4);
    h.m.st = liner;
    h.in = true;
    h.grid({0, ft}, {BED_Y - .04f, top_ - .02f}, [&](float t, float w) { return vec3{BED_X0 + .012f, w, t}; });
    h.in = false;
    h.hy = 0;
    h.m.st = S(0x232527, M_PLAIN, .6f);
    h.grid(lin(0, ft, n(4)), {0, 1}, [&](float t, float v) {
      const vec3 a = sh.tub(sh.L - t, sh.sh(sh.L - t) - sh.d.rs + sh.d.rs * PI / 2);
      return v < .5f ? a + vec3{0, .004f, 0} : vec3{BED_X0 + .012f, a.y - .018f, a.z};
    });
    if (hi) {
      h.m.st = plastic;
      h.m.box({-2.905f, 1.275f, 0}, {.012f, .030f, .12f});
    }
  });
  o.pivot[VP_TRUNK] = {-2.90f, BED_Y - .06f, 0};
}
void pickup() {
  const CarDef &c = sh.d;
  hasLid[1] = false;
  seatF = S(0x2b2a2a, M_CLOTH, .75f);
  inner = S(0x3a3b3d, M_PLAIN, .8f);
  handleF = plastic;
  privacy = .74f;
  setHelm(.47f, .33f);
  o.helmTilt = .42f;
  o.helmR = .192f;
  hood(2.79f, 1.49f, c.bowF * .8f);
  const float l1 = sh.uOf(2.60f), tE = sh.uOf(2.53f);
  fascia(o.body, false, 0, tE, c.yF + .006f, {{0, .60f, .785f, 1.065f}, {.635f, l1, .905f, 1.055f}}, paint);
  grille(0, .60f, .785f, 1.065f, 0, 5, S(0x2c2f32, M_METAL, .3f, 0, .5f), .07f);
  surround(o.body, false, 0, .60f, .785f, 1.065f, .024f, chrome, .014f);
  diodes(.635f, l1, .905f, 1.055f, .9f);
  if (hi)
    both(o.body, [&](Pen &k) {
      k.m.st = chrome;
      k.grid(lin(.075f, .59f, 4), {.910f, .945f}, [&](float t, float w) { return F(t, w, -.006f); });
    });
  emblem(false, .928f, .048f);
  bumper(false, .475f, c.yF, .48f, .585f, .690f, chrome, .024f);
  vent(false, .56f, .74f, .575f, .675f, gloss, .028f);
  chin(false, .355f, .480f, plastic);
  const float r0 = .845f, r1 = sh.L - sh.uOf(-2.80f), v0 = .90f, v1 = 1.285f;
  fascia(o.body, true, .825f, sh.L - sh.uOf(-2.72f), c.yR + .006f, {{r0, r1, v0, v1}}, paint, false);
  both(o.body, [&](Pen &k) {  // over the lamps
    k.m.st = paint;
    k.grid(lin(.825f, sh.L - sh.uOf(-2.72f), n(4)), {0, .5f, 1, 2}, [&](float t, float a) {
      const float u = sh.L - t, y1 = sh.sh(u) - c.rs, e = c.rs * PI / 2;
      return sh.tub(u, a <= 1 ? y1 + e * a : lerp(y1 + e, sh.wTop(u), a - 1));
    });
  });
  taillight(r0, r1, v0, v1, true);
  bumper(true, .52f, c.yR, 0, 0, 0, chrome, .055f);
  if (hi) {
    Pen k(&o.part[VP_BUMP_R]);
    k.m.st = plastic;
    k.m.bbox({-3.00f, c.yR - .004f, -.62f}, {-2.90f, c.yR + .010f, .62f});  // step
    k.m.st = S(0x1a1b1d, M_PLAIN, .7f);
    k.m.box({-2.98f, .485f, 0}, {.07f, .040f, .040f});  // for a hitch
    k.m.st = dark;
    k.m.box({-3.045f, .485f, 0}, {.007f, .026f, .026f});
  }
  markers(2.58f, .70f, -2.55f, .70f);
  // cab, a strip behind the rear door, then the side of the bed
  const Edge a = line(1.265f, 1.285f, .5f, 1.2f), b = line(.075f, .065f, .5f, 1.2f), d = line(-.985f, -1.005f, .5f, 1.2f);
  const Edge b2 = line(.065f, .055f, .5f, 1.2f);
  wing(o.body, a(.9f), 2.53f, a, false);
  arches(plastic);
  door(0, b, a, inner, b(.9f) + .16f, 1.13f);
  door(1, d, b2, inner, d(.9f) + .16f, 1.14f);
  o.pivot[VP_DOOR_FL] = {a(.6f), .6f, -sh.side(a(.6f), .7f).z + .03f};
  o.pivot[VP_DOOR_FR] = o.pivot[VP_DOOR_FL] * vec3{1, 1, -1};
  o.pivot[VP_DOOR_RL] = {b(.6f), .6f, o.pivot[VP_DOOR_FL].z};
  o.pivot[VP_DOOR_RR] = o.pivot[VP_DOOR_RL] * vec3{1, 1, -1};
  const float gap = -1.150f;
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    k.grid({0, 1}, rows(), [&](float t, float v) {
      const vec2 q = shut([&](float w) { return lerp(gap + .008f, d(w), t); }, v, 0);
      return sh.tub(q.x, q.y);
    }, 1 | 2 | 8);
    k.grid(cols(-2.72f, gap - .012f), rows(), [&](float x, float v) {
      const float u = sh.uOf(x);
      return sh.tub(u, row(u, low(x), v));
    }, 2 | 8);
    k.m.st = dark;
    k.grid({gap - .02f, gap + .02f}, {c.yb, .9f, 1.34f}, [&](float x, float w) { return sh.side(x, std::min(w, sh.sh(sh.uOf(x)) - c.rs), -.03f); });
  });
  archTrim(.055f, plastic, .016f);
  glasshouse({{{0, .06f, 0}, {2, .105f, .035f}, 0}, {{2, .035f, -.025f}, {1, .13f, 0}, 1}}, .865f, .92f, gloss, gloss);
  {  // back of the cab under its window
    Pen k(&o.body);
    k.m.st = paint;
    k.hy = 1.1f;
    k.grid({0, 1}, lin(-1, 1, n(8)), [&](float v, float q_) {
      const vec3 e = sh.screen(true, q_, 0);
      return v < .5f ? e : vec3{-1.165f, .70f, q_ * .95f};
    });
  }
  bed();
  seats({s.seat, {-.60f, .95f, 0}}, .66f);
  cockpit(1.42f, -1.09f, 1.285f, .90f, inner, .56f);
  underside(.40f, 2.68f, -2.85f, .60f);
  exhaust(-2.70f, .47f, .62f, .036f, .3f);
  engineBay(1.46f, 2.66f, .74f, .55f, 1.20f, 8, 0x1c1d1f);
  o.plate[0] = on(0, .640f, .034f), o.plate[1] = on(sh.L, .640f, .064f), o.plateOn[1] = VP_BUMP_R;
  mirrors(1.10f, 1.385f, plastic, {.065f, .105f, .115f});
  sharkFin(.55f);
  {  // running boards
    MB m(&o.body);
    m.st = plastic;
    for (float q_ : {-1.f, 1.f}) m.box({.13f, .425f, q_ * .985f}, {1.18f, .022f, .070f});
    if (hi) {
      m.st = satin;
      for (float q_ : {-1.f, 1.f}) m.box({.13f, .449f, q_ * .99f}, {1.10f, .003f, .045f});
    }
  }
  if (hi) {
    MB g(&o.part[VP_TRUNK]);
    flag(g, on(sh.L, 1.06f, .004f), .62f, .11f, CarSigns::badge[9]);
  }
}
// What lies in the bed of one pickup in two.
void cargo(Mesh &d, int i) {
  MB m(&d);
  if (i == 1) {  // tool box across the bed behind the cab
    m.st = S(0xaab0b4, M_METAL, .35f, 0, .75f);
    m.roundBox({-1.47f, 1.22f, 0}, {.20f, .19f, .80f}, .02f);
    m.st = S(0x6a6e72, M_METAL, .4f, 0, .7f);
    for (float z : {-.45f, .45f}) m.box({-1.675f, 1.33f, z}, {.006f, .02f, .05f});
  } else if (i == 2) {  // boards and two boxes
    m.st = S(0xb8935c, M_WOOD, .85f);
    for (int k = 0; k < 7; k++) m.box({-2.02f, BED_Y + .04f + (k / 4) * .045f, -.42f + (k % 4) * .10f}, {.78f, .019f, .045f});
    m.st = S(0x9a7a4c, M_PLAIN, .9f);
    m.box({-1.52f, BED_Y + .19f, .30f}, {.22f, .18f, .20f});
    m.st = S(0x2f5f8a, M_PLAIN, .5f);
    m.roundBox({-2.02f, BED_Y + .19f, .36f}, {.28f, .17f, .18f}, .03f);
  }
}
void nowSilhouette(Mesh &d) {  // the bed, instead of a lid
  Pen k(&d);
  k.hy = 0;
  k.m.st = S(0x1a1b1d, M_PLAIN, .85f);
  k.grid({BED_X0, BED_X1}, {-.93f, .93f}, [&](float x, float z) { return vec3{x, 1.02f, z}; });
}
