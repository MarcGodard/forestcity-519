// Shells of today for city packs, part of CarBuild: crossover, crew cab pickup, sedan, five-door hatchback, minivan. Drawn in real metres, no
// copied designs. High belts, large wheels, thin lamps with diodes, black plastic below, dark glass behind the front seats.
static CarDef nowDef(int kind) {
  CarDef d;
  const VehSpec &s = CUT[kind];
  d.axF = s.axF, d.axR = s.axR, d.wy = s.wheelR, d.ra = s.wheelR + .05f;
  d.overF = .012f, d.overR = .016f, d.rs = .045f, d.flare = .010f, d.fade = .022f, d.bulge = .014f, d.bowT = .05f, d.edge = .055f;
  switch (cutOf(kind)) {
    case VK_CROSS:
      d.plan = {{2.31f, 0}, {2.297f, .329f}, {2.26f, .594f}, {2.16f, .783f}, {1.95f, .883f}, {1.48f, .918f}, {.5f, .925f}, {-.6f, .928f}, {-1.31f, .925f}, {-1.87f, .898f}, {-2.12f, .813f}, {-2.245f, .638f}, {-2.298f, .353f}, {-2.31f, 0}};
      d.sh = {{-2.31f, 1.16f}, {-1.6f, 1.165f}, {-.4f, 1.12f}, {.9f, 1.075f}, {1.5f, 1.055f}, {1.95f, 1.02f}, {2.21f, .968f}, {2.31f, .955f}};
      d.ctr = {{-2.31f, 1.17f}, {.9f, 1.155f}, {1.5f, 1.13f}, {1.95f, 1.08f}, {2.13f, 1.03f}, {2.24f, .968f}, {2.31f, .956f}};
      d.side = {{.22f, .1f}, {.3f, .045f}, {.38f, .012f}, {.52f, 0}, {.66f, .01f}, {.82f, .01f}, {.95f, 0}, {1.04f, .014f}, {1.14f, .036f}};
      d.nose = {{.22f, .15f}, {.32f, .045f}, {.42f, .004f}, {.56f, 0}, {.64f, .008f}, {.8f, .018f}, {.9f, .035f}, {.97f, .07f}};
      d.tail = {{.24f, .13f}, {.34f, .035f}, {.44f, 0}, {.6f, 0}, {.66f, .022f}, {.8f, .03f}, {.95f, .018f}, {1.16f, .055f}};
      d.over = {{-3, .016f}, {.91f, .014f}, {1.05f, .070f}};
      d.y0 = .235f, d.yb = .335f, d.yF = .600f, d.yR = .62f;
      d.A[0] = {.92f, 1.073f}, d.A[1] = {.49f, 1.445f}, d.A[2] = {.10f, 1.612f};
      d.C[0] = {-2.20f, 1.16f}, d.C[1] = {-2.11f, 1.45f}, d.C[2] = {-1.90f, 1.612f};
      d.roofUp = .034f, d.crown = .055f, d.roofW = .645f;
      d.bowF = .20f, d.bowR = .10f;
      break;
    case VK_PICKUP:  // one tub for cab and bed; the rail of the bed is its flange
      d.plan = {{2.95f, 0}, {2.94f, .42f}, {2.895f, .74f}, {2.77f, .915f}, {2.50f, .985f}, {2.0f, 1.01f}, {1.0f, 1.012f}, {-1.0f, 1.012f}, {-2.2f, 1.012f}, {-2.70f, 1.0f}, {-2.87f, .96f}, {-2.925f, .86f}, {-2.945f, .5f}, {-2.95f, 0}};
      d.sh = {{-2.95f, 1.375f}, {-1.3f, 1.365f}, {-1.1f, 1.33f}, {0, 1.305f}, {1.3f, 1.275f}, {2, 1.25f}, {2.55f, 1.205f}, {2.84f, 1.148f}, {2.95f, 1.135f}};
      d.ctr = {{-2.95f, 1.375f}, {-1.2f, 1.36f}, {1.3f, 1.345f}, {2, 1.32f}, {2.55f, 1.268f}, {2.76f, 1.212f}, {2.87f, 1.149f}, {2.95f, 1.136f}};
      d.side = {{.34f, .09f}, {.44f, .035f}, {.54f, .008f}, {.7f, 0}, {.84f, .009f}, {1, .009f}, {1.13f, 0}, {1.22f, .008f}, {1.34f, .03f}};
      d.nose = {{.34f, .16f}, {.46f, .04f}, {.55f, 0}, {.72f, 0}, {.77f, .02f}, {.95f, .022f}, {1.08f, .045f}, {1.16f, .08f}};
      d.tail = {{.42f, .10f}, {.50f, .02f}, {.56f, 0}, {.72f, 0}, {.76f, .05f}, {.90f, .055f}, {1.25f, .05f}, {1.36f, .035f}};
      d.over = {{-1.30f, .060f}, {-1.14f, .014f}, {1.30f, .014f}, {1.46f, .085f}};
      d.overR = .045f;
      d.y0 = .36f, d.yb = .49f, d.yF = .745f, d.yR = .74f;
      d.ra = s.wheelR + .07f, d.flare = .020f;
      d.A[0] = {1.34f, 1.273f}, d.A[1] = {.99f, 1.63f}, d.A[2] = {.64f, 1.835f};
      d.C[0] = {-1.12f, 1.332f}, d.C[1] = {-1.07f, 1.62f}, d.C[2] = {-.94f, 1.838f};
      d.roofUp = .022f, d.crown = .055f, d.roofW = .73f;
      d.bowF = .20f, d.bowR = .03f, d.bowT = .045f;
      break;
    case VK_SALOON:
      d.plan = {{2.375f, 0}, {2.362f, .325f}, {2.325f, .585f}, {2.225f, .772f}, {2.015f, .871f}, {1.53f, .905f}, {.5f, .912f}, {-.6f, .915f}, {-1.33f, .912f}, {-1.935f, .885f}, {-2.185f, .8f}, {-2.31f, .625f}, {-2.363f, .348f}, {-2.375f, 0}};
      d.sh = {{-2.375f, 1.03f}, {-2.2f, 1.045f}, {-1.5f, 1.035f}, {-.2f, .99f}, {.95f, .945f}, {1.5f, .915f}, {2, .86f}, {2.27f, .802f}, {2.375f, .79f}};
      d.ctr = {{-2.375f, 1.035f}, {-2.3f, 1.05f}, {-2.18f, 1.1f}, {-1.7f, 1.115f}, {.95f, 1.02f}, {1.5f, .985f}, {2, .915f}, {2.19f, .865f}, {2.3f, .803f}, {2.375f, .791f}};
      d.side = {{.16f, .11f}, {.23f, .055f}, {.31f, .016f}, {.44f, 0}, {.56f, .009f}, {.68f, .009f}, {.81f, 0}, {.9f, .014f}, {1.04f, .045f}};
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
      d.plan = {{2.14f, 0}, {2.127f, .319f}, {2.09f, .576f}, {1.99f, .76f}, {1.78f, .856f}, {1.38f, .89f}, {.5f, .897f}, {-.6f, .9f}, {-1.36f, .897f}, {-1.7f, .87f}, {-1.95f, .785f}, {-2.075f, .61f}, {-2.128f, .342f}, {-2.14f, 0}};
      d.sh = {{-2.14f, 1.06f}, {-1.6f, 1.07f}, {-.4f, 1.03f}, {.88f, .985f}, {1.4f, .955f}, {1.785f, .9f}, {2.035f, .842f}, {2.14f, .83f}};
      d.ctr = {{-2.14f, 1.07f}, {.88f, 1.06f}, {1.4f, 1.02f}, {1.785f, .955f}, {1.955f, .905f}, {2.065f, .843f}, {2.14f, .831f}};
      d.side = {{.16f, .11f}, {.23f, .055f}, {.31f, .015f}, {.44f, 0}, {.57f, .01f}, {.7f, .01f}, {.84f, 0}, {.93f, .013f}, {1.07f, .04f}};
      d.nose = {{.16f, .16f}, {.24f, .05f}, {.32f, .006f}, {.44f, 0}, {.52f, .006f}, {.68f, .024f}, {.77f, .046f}, {.84f, .08f}};
      d.tail = {{.18f, .13f}, {.28f, .035f}, {.38f, 0}, {.54f, 0}, {.6f, .026f}, {.76f, .032f}, {.91f, .018f}, {1.07f, .055f}};
      d.over = {{-3, .016f}, {.88f, .014f}, {1.02f, .066f}};
      d.y0 = .17f, d.yb = .255f, d.yF = .51f, d.yR = .56f;
      d.A[0] = {.90f, .983f}, d.A[1] = {.45f, 1.28f}, d.A[2] = {.03f, 1.392f};
      d.C[0] = {-1.99f, 1.065f}, d.C[1] = {-1.90f, 1.30f}, d.C[2] = {-1.70f, 1.388f};
      d.roofUp = .030f, d.crown = .045f, d.roofW = .595f;
      d.bowF = .18f, d.bowR = .085f;
      break;
    case VK_VAN:  // high roof, short nose
      d.plan = {{2.99f, 0}, {2.975f, .38f}, {2.92f, .69f}, {2.77f, .885f}, {2.50f, .975f}, {2.0f, 1.012f}, {1.0f, 1.025f}, {-1.8f, 1.025f}, {-2.55f, 1.018f}, {-2.86f, .99f}, {-2.95f, .91f}, {-2.985f, .5f}, {-2.99f, 0}};
      d.sh = {{-2.99f, 1.36f}, {1.4f, 1.36f}, {1.95f, 1.315f}, {2.35f, 1.225f}, {2.72f, 1.10f}, {2.99f, 1.02f}};
      d.ctr = {{-2.99f, 1.36f}, {1.9f, 1.43f}, {2.3f, 1.325f}, {2.62f, 1.19f}, {2.86f, 1.065f}, {2.99f, 1.021f}};
      d.side = {{.24f, .10f}, {.32f, .045f}, {.44f, .010f}, {.60f, 0}, {.80f, .008f}, {1.05f, .008f}, {1.20f, 0}, {1.36f, .020f}};
      d.nose = {{.24f, .15f}, {.34f, .04f}, {.44f, .004f}, {.58f, 0}, {.66f, .008f}, {.84f, .03f}, {.96f, .055f}, {1.04f, .085f}};
      d.tail = {{.28f, .10f}, {.36f, .01f}, {.42f, 0}, {.54f, 0}, {.58f, .02f}, {.62f, .04f}, {1.36f, .045f}};
      d.over = {{-3.2f, .010f}, {2.06f, .014f}, {2.22f, .070f}};
      d.overR = .010f;
      d.y0 = .29f, d.yb = .39f, d.yF = .66f, d.yR = .60f;
      d.A[0] = {2.10f, 1.300f}, d.A[1] = {1.70f, 1.87f}, d.A[2] = {1.26f, 2.33f};
      d.C[0] = {-2.92f, 1.36f}, d.C[1] = {-2.89f, 1.95f}, d.C[2] = {-2.80f, 2.41f};
      d.roofUp = .014f, d.crown = .10f, d.roofW = .865f;
      d.bulge = .020f, d.bowF = .20f, d.bowR = .02f, d.bowT = .08f, d.edge = .10f;
      break;
    case VK_WORK:
    case VK_SEMI:  // the cab and what is before it; frame, tanks and fairings are separate things
      d.plan = {{3.85f, 0}, {3.83f, .50f}, {3.74f, .84f}, {3.52f, 1.04f}, {3.1f, 1.13f}, {2.3f, 1.18f}, {1.5f, 1.20f}, {-.45f, 1.20f}, {-.69f, 1.17f}, {-.74f, 1.02f}, {-.75f, .5f}, {-.75f, 0}};
      d.sh = {{-.75f, 1.98f}, {1.6f, 1.96f}, {2.3f, 1.80f}, {3.0f, 1.62f}, {3.5f, 1.44f}, {3.85f, 1.32f}};
      d.ctr = {{-.75f, 1.98f}, {1.6f, 2.10f}, {2.3f, 1.98f}, {3.0f, 1.80f}, {3.5f, 1.57f}, {3.85f, 1.33f}};
      d.side = {{.50f, .10f}, {.62f, .04f}, {.78f, .008f}, {1.0f, 0}, {1.4f, 0}, {1.7f, .008f}, {1.96f, .03f}};
      d.nose = {{.40f, .14f}, {.48f, .03f}, {.58f, 0}, {.80f, 0}, {.92f, .012f}, {1.15f, .05f}, {1.33f, .11f}};
      d.tail = {{.5f, .02f}, {1.98f, .02f}};
      d.over = {{0, .012f}, {1.70f, .014f}, {1.86f, .06f}};
      d.y0 = .46f, d.yb = .62f, d.yF = .80f, d.yR = .90f;
      d.ra = .58f, d.flare = .016f, d.axR = -9;
      d.A[0] = {1.74f, 1.965f}, d.A[1] = {1.42f, 2.46f}, d.A[2] = {1.16f, 2.80f};
      d.C[0] = {-.68f, 1.98f}, d.C[1] = {-.68f, 2.40f}, d.C[2] = {-.66f, 2.86f};
      d.roofUp = .02f, d.crown = .08f, d.roofW = .99f;
      d.bowF = .22f, d.bowR = .02f, d.bowT = .08f, d.edge = .09f;
      break;
    case VK_PUMPER:  // the cab alone: a flat face over the bumper, which car_pumper.inc draws with the rest
      d.plan = {{4.27f, 0}, {4.268f, .50f}, {4.255f, .90f}, {4.20f, 1.12f}, {4.08f, 1.215f}, {3.8f, 1.24f}, {2.5f, 1.243f}, {.95f, 1.243f}, {.77f, 1.235f}, {.725f, 1.17f}, {.72f, .6f}, {.72f, 0}};
      d.sh = {{.72f, 1.66f}, {4.27f, 1.66f}};
      d.ctr = {{.72f, 1.66f}, {4.27f, 1.66f}};
      d.side = {{.44f, .03f}, {.54f, 0}, {1.66f, 0}};
      d.nose = {{.44f, .02f}, {.54f, 0}, {1.66f, 0}};
      d.tail = {{.44f, 0}, {1.66f, 0}};
      d.over = {{0, .006f}, {5, .006f}};
      d.overF = d.overR = .006f, d.rs = .02f;
      d.y0 = .44f, d.yb = .52f, d.yF = .52f, d.yR = .52f;
      d.ra = .615f, d.flare = .012f, d.axR = -9;
      d.A[0] = {4.20f, 1.67f}, d.A[1] = {4.15f, 2.12f}, d.A[2] = {4.02f, 2.50f};
      d.C[0] = {.75f, 1.67f}, d.C[1] = {.75f, 2.12f}, d.C[2] = {.75f, 2.50f};
      d.roofUp = .004f, d.crown = .045f, d.roofW = 1.12f;
      d.bulge = .010f, d.bowF = .05f, d.bowR = .003f, d.bowT = .045f, d.edge = .07f;
      break;
    default:  // minivan: the hood hardly more than a lid, long roof
      d.plan = {{2.58f, 0}, {2.567f, .355f}, {2.53f, .64f}, {2.43f, .844f}, {2.22f, .952f}, {1.7f, .99f}, {.5f, .997f}, {-.6f, 1}, {-1.47f, .997f}, {-2.14f, .97f}, {-2.39f, .885f}, {-2.515f, .71f}, {-2.568f, .38f}, {-2.58f, 0}};
      d.sh = {{-2.58f, 1.15f}, {-1.6f, 1.14f}, {0, 1.105f}, {1.3f, 1.07f}, {1.8f, 1.035f}, {2.22f, .97f}, {2.47f, .908f}, {2.58f, .895f}};
      d.ctr = {{-2.58f, 1.16f}, {1.3f, 1.15f}, {1.8f, 1.105f}, {2.22f, 1.025f}, {2.39f, .97f}, {2.5f, .909f}, {2.58f, .896f}};
      d.side = {{.18f, .11f}, {.26f, .05f}, {.35f, .014f}, {.5f, 0}, {.64f, .008f}, {.78f, .008f}, {.92f, 0}, {1, .01f}, {1.14f, .036f}};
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
  pair(o.lit[LT_DAY_L], o.lit[LT_DAY_R], [&](Pen &k) {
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
  MB l(&o.lit[LT_HIGH]);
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
  hood(2.09f, 1.06f, c.bowF * .8f);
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
  side4(line(.90f, .915f), line(-.09f, -.10f), line(-.10f, -.11f), line(-.82f, -1.02f, .4f, 1.0f), 1.86f, -1.90f, plastic);
  archTrim(.068f, plastic);
  glasshouse({{{0, .055f, 0}, {2, -.055f, -.115f}, 0}, {{2, -.145f, -.185f}, {2, -1.05f, -1.0f}, 1}, {{2, -1.115f, -1.065f}, {1, .22f, 0}, -1}}, .87f, .925f, gloss, gloss, false);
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
  hood(2.14f, 1.10f, c.bowF * .8f);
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
  side4(line(.94f, .955f), line(-.05f, -.07f), line(-.06f, -.08f), line(-.80f, -.935f, .3f, .95f), 1.90f, -1.95f, paint);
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
  hood(1.915f, 1.04f, c.bowF * .8f);
  const float l1 = sh.uOf(1.755f), tE = sh.uOf(1.685f);
  fascia(o.body, false, 0, tE, c.yF + .006f, {{0, .43f, .655f, .700f}, {.40f, l1, .700f, .775f}}, paint);
  grille(0, .43f, .655f, .700f, 0, 1, gloss, .04f);
  diodes(.40f, l1, .700f, .775f, .8f);
  emblem(false, .735f, .024f);
  bumper(false, .24f, c.yF, .56f, .275f, .455f, paint, .002f);
  vent(false, .66f, .77f, .29f, .46f, gloss);
  chin(false, .165f, .245f, plastic);
  const float r1 = sh.L - sh.uOf(-1.825f), r0 = .47f, v0 = .800f, v1 = .975f;
  fascia(o.body, true, .455f, sh.L - sh.uOf(-1.765f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
  taillight(r0, r1, v0, v1);
  bumper(true, .255f, c.yR, 0, 0, 0, paint, .012f);
  vent(true, 0, .66f, .28f, .385f, plastic, .021f);
  chin(true, .195f, .259f, plastic);
  markers(1.765f, .465f, -1.825f, .50f);
  side4(line(.86f, .875f), line(-.10f, -.12f), line(-.11f, -.13f), line(-.885f, -1.06f, .3f, .97f), 1.685f, -1.765f, paint);
  glasshouse({{{0, .055f, 0}, {2, -.085f, -.14f}, 0}, {{2, -.165f, -.205f}, {2, -1.09f, -1.02f}, 1}, {{2, -1.145f, -1.075f}, {1, .47f, 0}, -1}}, .87f, .925f, gloss, gloss, false);
  tailgate(.455f, c.yR + .012f, .075f);
  lipOverGate(.10f);
  gateTrim(.825f, .26f, true);
  emblem(true, .925f, .024f);
  seats({s.seat, {-.78f, .57f, 0}}, .56f);
  cockpit(.96f, -1.93f, 1.01f, .79f, inner, .235f);
  if (hi) {
    MB m(&o.body);
    m.st = S(0x17181a, M_CLOTH, .95f);
    m.bbox({-1.87f, .90f, -.66f}, {-1.14f, .915f, .66f});
  }
  underside(.18f, 1.915f, -1.94f, .74f);
  exhaust(-2.055f, .225f, .46f, .026f, .16f);
  engineBay(1.02f, 1.915f, .64f, .32f, .90f, 4, 0x1c1d1f);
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
  setHelm(.46f, .28f);
  o.helmTilt = .50f;
  hood(2.34f, 1.54f, c.bowF * .8f);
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
  mirrors(.84f, 1.19f, paint, {.060f, .075f, .105f});  // behind the divider of the little front window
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
  setHelm(.47f, .25f);
  o.helmTilt = .42f;
  o.helmR = .192f;
  hood(2.70f, 1.49f, c.bowF * .8f);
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
  cockpit(1.42f, -1.09f, 1.305f, .90f, inner, .56f);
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
void fairing(Mesh &d) {  // on the cab of a truck, up to the edge of its box
  Pen k(&d);
  k.hy = 0;
  k.m.st = paint;
  const auto P = [&](float a, float b) {
    const float x = lerp(2.85f, 1.42f, a), z = lerp(.74f, 1.02f, a);
    return vec3{x - .12f * b * b, 2.41f + .66f * sinf(a * 1.35f) - .05f * b * b, b * z};
  };
  k.grid(lin(0, 1, n(8)), lin(-1, 1, n(8)), P);
  for (int q_ : {-1, 1}) k.grid(lin(0, 1, n(8)), {0, 1}, [&](float a, float h) { return lerp(P(a, q_), vec3{P(a, q_).x, 2.36f, q_ * lerp(.74f, .98f, a)}, h); });
}
void fairing() { fairing(o.body); }
void nowSilhouette(Mesh &d) {  // the bed, instead of a lid
  Pen k(&d);
  k.hy = 0;
  k.m.st = S(0x1a1b1d, M_PLAIN, .85f);
  k.grid({BED_X0, BED_X1}, {-.93f, .93f}, [&](float x, float z) { return vec3{x, 1.02f, z}; });
}
void panelVan() {
  const CarDef &c = sh.d;
  hasLid[1] = false;
  seatF = S(0x4a4e54, M_PLAIN, .6f);
  inner = S(0x3c3e40, M_PLAIN, .8f);
  setHelm(.44f, .32f);
  o.helmTilt = .75f;
  hood(2.76f, 2.22f, c.bowF * .8f);
  const Finish bump = S(0x26282a, M_PLAIN, .62f);
  const float l1 = sh.uOf(2.50f);
  fascia(o.body, false, 0, sh.uOf(2.42f), c.yF + .006f, {{0, .60f, .70f, .885f}, {.56f, l1, .80f, .925f}}, paint);
  grille(0, .60f, .70f, .885f, 0, 3, gloss, .05f);
  surround(o.body, false, 0, .60f, .70f, .885f, .012f, bump, .007f);
  diodes(.56f, l1, .80f, .925f);
  emblem(false, .945f, .036f);
  bumper(false, .36f, c.yF, .62f, .42f, .54f, bump, .012f);
  vent(false, .74f, .88f, .42f, .54f, gloss);
  bumper(true, .38f, c.yR, 0, 0, 0, bump, .03f);
  const Edge a = [](float w) { return 1.40f + .48f * smooth(.45f, 1.0f, w); }, b = line(.42f, .40f);
  wing(o.body, a(.9f), 2.42f, [=](float w) { return a(w); }, false);
  arches(paint);
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    k.grid(
        cols(-2.82f, .40f), rows(),
        [&](float x, float v) {
          float u = sh.uOf(x);
          return sh.tub(u, row(u, low(x), v));
        },
        2 | 8);
  });
  door(0, b, a, inner, .60f, 1.16f);
  o.pivot[VP_DOOR_FL] = {1.76f, .9f, -1.0f};
  o.pivot[VP_DOOR_FR] = {1.76f, .9f, 1.0f};
  glasshouse({{{0, .06f, 0}, {2, 1.86f, 1.38f}, -1}, {{2, 1.80f, 1.32f}, {2, .48f, .46f}, 0}}, .66f, .74f, gloss, gloss, false);
  // rear doors: two leaves with a window each
  {
    fascia(o.body, true, .92f, sh.L - sh.uOf(-2.82f), c.yR + .006f, {{.955f, 1.05f, .70f, 1.22f}}, paint);
    taillight(.955f, 1.05f, .70f, 1.22f, true);
    Mesh &d = o.part[VP_TRUNK];
    Cuts U = cuts(-1, 1, hi ? .16f : .5f, {-.80f, -.10f, .10f, .80f}), V = cuts(0, 1, hi ? .2f : .4f, {.16f, .62f});
    auto hole = [&](int i, int j) {
      float b_ = fabsf(U[i] + U[i + 1]) * .5f, h = (V[j] + V[j + 1]) * .5f;
      return b_ > .10f && b_ < .80f && h > .16f && h < .62f;
    };
    Pen k(&d);
    k.m.st = paint;
    auto P = [&](float b_, float h) { return sh.screen(true, b_, h); };
    k.grid(U, V, P, 0, hole);
    Pen g(&o.pane[VP_GLASS_R]);
    g.m.st = pane;
    g.grid(
        U, V,
        [&](float b_, float h) {
          vec3 p = P(b_, h);
          p.x += .012f;
          return p;
        },
        0, [&](int i, int j) { return !hole(i, j); });
    both(d, [&](Pen &h) {
      h.m.st = paint;
      h.grid(
          cuts(0, .95f, step), hi ? Cuts{0, .3f, .6f, .85f, .95f, 1.1f} : Cuts{0, .9f, 1.1f},
          [&](float t, float v) {
            float u = sh.L - t, y1 = sh.sh(u) - c.rs, a_ = PI / 2 * c.rs;
            return sh.tub(u, v < .85f ? lerp(c.yR + .012f, y1, v / .85f) : y1 + (v - .85f) / .25f * (a_ + sh.over(u)));
          },
          2 | 4);
      if (hi) {
        h.m.st = trim;
        h.m.box({-2.962f, 1.10f, .06f}, {.012f, .05f, .012f});
        h.m.st = S(0x060606, M_PLAIN, .9f);
        h.m.box({-2.956f, 1.0f, 0}, {.004f, .38f, .0035f});
        h.grid({0, .004f}, lin(.02f, .97f, 5), [&](float b_, float y) { return P(b_, y) - vec3{.003f, 0, 0}; });
        h.m.st = rubber;
        for (float y : {.80f, 1.25f}) {
          vec3 q_ = B(.945f, y);
          h.m.box(q_ + vec3{-.004f, 0, 0}, {.012f, .035f, .014f});
        }
        vec3 hp = P(.95f, .62f);
        h.m.box(hp - vec3{.004f, 0, 0}, {.012f, .035f, .014f});
      }
    });
    o.pivot[VP_TRUNK] = {-2.93f, 1.4f, -.96f};
  }
  seats({s.seat}, 0);
  cockpit(2.18f, -2.86f, 1.40f, .88f, inner, .58f, false);
  underside(.32f, 2.70f, -2.76f, .84f);
  exhaust(-2.86f, .36f, .5f, .032f);
  engineBay(2.06f, 2.76f, .70f, .48f, 1.10f, 4, 0x1c1d1f);
  plates(.52f, .76f, VP_TRUNK, .028f);
  mirrors(1.62f, 1.56f, plastic, {.06f, .165f, .105f}, true);
  {  // the screen ends below the high roof
    Pen k(&o.body);
    k.hy = 0;
    k.m.st = paint;
    k.grid(lin(-1.01f, 1.01f, n(12)), hi ? Cuts{.745f, .755f, .85f, .95f, 1.0f} : Cuts{.75f, 1.0f}, [&](float b, float h) { return sh.screen(false, b, h) + vec3{h < .75f ? 0 : .016f, h < .75f ? 0 : .012f, 0}; });
  }
  // rubbing strips, and the rail its right side door runs along
  moulding(o.body, -2.80f, c.axR - c.ra - .02f, .66f, .055f, .010f, plastic);
  moulding(o.body, c.axR + c.ra + .02f, .30f, .66f, .055f, .010f, plastic);
  if (!hi) return;
  MB m(&o.body);
  m.st = S(0x8a8d90, M_PLAIN, .8f);
  for (float q_ : {-1.f, 1.f}) {
    for (float y : {1.0f, 1.45f, 1.9f}) m.bbox({-2.5f, y, q_ * .78f - .16f}, {-.2f, y + .02f, q_ * .78f + .16f});
  }
  for (int i = 0; i < 9; i++) {
    m.st = S(i % 3 == 0 ? 0xa8834e : i % 3 == 1 ? 0x8a6a3c : 0x3a5a7a, M_CLOTH, .9f);
    m.roundBox({-2.1f + i * .21f, 1.1f + (i % 2) * .45f, i % 2 ? .78f : -.78f}, {.09f, .08f, .12f}, .01f);
  }
  m.st = S(0x6a6c6e, M_METAL, .5f, 0, .5f);
  for (float z = -.8f; z < .85f; z += .15f) m.cyl({.35f, .6f, z}, {.35f, 2.35f, z}, .008f, .008f, 5, false);
  both(o.body, [&](Pen &k) {
    k.in = true;
    k.m.st = S(0x8a8d90, M_PLAIN, .8f);
    k.grid(cuts(-2.88f, .32f, .4f), lin(0, 1, 5), [&](float x, float h) {
      vec3 p = sh.G(clampf(sh.sX(x, x, h), 0, .97f), h * .97f);
      p.z -= .05f;
      return p;
    });
    k.m.bbox({-2.8f, .55f, .60f}, {.32f, 1.05f, .62f});
    k.m.bbox({-2.8f, 1.03f, .60f}, {.32f, 1.05f, .98f});
    k.in = false;
    k.m.st = S(0x08080a, M_PLAIN, .9f);
    auto ln = [&](float x) {
      k.grid({x - .0035f, x + .0035f}, lin(c.yb, 1.32f, 5), [&](float xx, float w) { return sh.side(xx, w, .0015f); });
      k.grid({x - .0035f, x + .0035f}, lin(0, .88f, 5), [&](float xx, float h) {
        float st_ = sh.sX(xx, xx, h);
        vec3 p = sh.G(st_, h);
        p.z += .0015f;
        return p;
      });
    };
    ln(.32f);
    ln(-1.02f);
    k.m.st = gloss;
    strip(k, -2.45f, -1.0f, 1.285f, .030f, .008f, gloss);
    k.m.st = plastic;
    k.m.roundBox({-.88f, 1.16f, 1.028f}, {.07f, .016f, .012f}, .008f);
    // pressed fields in the sheet above the belt
    k.m.st = S(0x101112, M_PLAIN, .8f);
    for (float x0 : {-2.72f, -.96f})
      for (int e = 0; e < 2; e++) k.grid(cuts(x0, x0 + (x0 < -2 ? 1.62f : 1.18f), .3f), {(e ? .80f : .08f) - .003f, (e ? .80f : .08f) + .003f}, [&](float x, float h) {
        vec3 p = sh.G(sh.sX(x, x, h), h);
        p.z += .0015f;
        return p;
      });
  });
}
// Behind the cab of a tractor unit: frame, coupling, tanks, the fairing up to the height of a trailer. lv: 0 near, 1 middle, 2 far.
void semiBack(Mesh &d, int lv) {
  MB m(&d);
  const Finish steel = S(0x17181a, M_PLAIN, .8f), alloy = S(0xb4b8bc, M_METAL, .28f, 0, .8f);
  m.st = steel;
  if (lv > 1) m.bbox({-3.85f, .78f, -.45f}, {.6f, 1.02f, .45f});
  else
    for (float z : {-.42f, .42f}) m.bbox({-3.85f, .78f, z - .045f}, {2.4f, 1.02f, z + .045f});
  m.roundBox({HITCH.x, 1.12f, 0}, {.48f, .05f, .46f}, .02f);
  Pen k(&d);
  k.hy = 0;
  k.m.st = paint;
  const int N_ = lv ? 3 : 9;
  const auto P = [&](float a, float b) {
    const float x = lerp(1.02f, -.72f, a), z = lerp(.90f, 1.20f, smooth(0, .6f, a));
    return vec3{x - .14f * b * b, 2.86f + 1.04f * sinf(a * 1.45f) - .06f * b * b * b * b, b * z};
  };
  k.grid(lin(0, 1, N_), lin(-1, 1, lv > 1 ? 2 : N_), P);
  for (int q_ : {-1, 1}) {
    k.grid(lin(0, 1, N_), {0, 1}, [&](float a, float h) { return lerp(P(a, q_), vec3{P(a, q_).x, 2.78f, q_ * lerp(1.0f, 1.12f, a)}, h); });
    // what closes the gap to the trailer
    k.m.st = lv > 1 ? paint : steel;
    k.m.bbox({-1.02f, 1.15f, q_ * 1.19f - .015f}, {-.70f, 3.80f, q_ * 1.19f + .015f});
    k.m.st = paint;
  }
  if (lv < 2) k.grid({0, 1}, {-1, 1}, [&](float h, float b) { return vec3{-.74f - .10f * h, lerp(2.80f, 3.84f, h), b * 1.18f}; });
  for (float z : {-1.0f, 1.0f}) {
    m.st = alloy;
    m.cyl({-.95f, .72f, z * .98f}, {.95f, .72f, z * .98f}, .30f, .30f, lv ? 8 : 20);
    if (lv > 1) continue;
    m.st = steel;
    m.box({.25f, 1.03f, z * 1.02f}, {.42f, .015f, .15f});
    for (float x : {-.55f, .55f}) m.cyl({x - .03f, .72f, z * .98f}, {x + .03f, .72f, z * .98f}, .308f, .308f, lv ? 8 : 20, false);
    m.box({-3.72f, .62f, z * .95f}, {.008f, .34f, .28f});  // mud flaps
    if (lv) continue;
    for (float x : {-.66f, .66f}) m.cyl({HITCH.x + x, .50f, 0}, {HITCH.x + x, .50f, z * .95f}, .07f, .07f, 8);
    m.box({-3.86f, .90f, z * .62f}, {.02f, .055f, .16f});
  }
}
void semi() {
  const CarDef &c = sh.d;
  hasLid[1] = false;
  seatF = S(0x2c2d30, M_CLOTH, .8f);
  inner = S(0x4a4742, M_PLAIN, .8f);
  setHelm(.50f, .36f);
  o.helmTilt = .95f, o.helmR = .225f;
  hood(3.58f, 1.90f, c.bowF * .8f);
  const float l1 = sh.uOf(3.30f);
  fascia(o.body, false, 0, sh.uOf(3.2f), c.yF + .006f, {{0, .58f, .84f, 1.255f}, {.66f, l1, .98f, 1.13f}}, paint);
  grille(0, .58f, .84f, 1.255f, 0, 6, chrome, .07f);
  surround(o.body, false, 0, .58f, .84f, 1.255f, .022f, chrome, .012f);
  diodes(.66f, l1, .98f, 1.13f, .8f);
  emblem(false, 1.29f, .035f);
  bumper(false, .42f, c.yF, .60f, .52f, .66f, paint, .012f);
  vent(false, .70f, .88f, .50f, .66f, gloss);
  chin(false, .36f, .43f, plastic);
  const Edge a = line(1.62f, 1.64f, 1.2f, 1.9f), b = line(.42f, .42f);
  wing(o.body, a(.9f), 3.25f, [=](float w) { return a(w); }, false);
  arches(paint);
  door(0, b, a, inner, .60f, 1.55f);
  o.pivot[VP_DOOR_FL] = {1.62f, 1.6f, -1.16f};
  o.pivot[VP_DOOR_FR] = {1.62f, 1.6f, 1.16f};
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    k.grid(cuts(-.55f, .41f, step), rows(), [&](float x, float v) {
      const float u = sh.uOf(x);
      return sh.tub(u, row(u, c.yb, v));
    });
    k.grid(cuts(0, .84f, .3f), {.62f, 1.2f, 1.96f}, [&](float t, float w) { return B(t, w); });
    k.grid(cuts(1.45f, .80f, .1f), {.62f, 1.2f, 1.96f}, [&](float t, float w) { return B(t, w); });
    k.m.st = plastic;  // steps under the door
    k.grid(cuts(-.6f, c.axF - c.ra - .02f, .3f), {c.y0, c.yb}, [&](float x, float w) { return sh.side(x, w, .004f); });
    if (hi)
      for (float y : {.70f, 1.02f}) k.m.roundBox({1.02f, y, 1.19f}, {.36f, .025f, .03f}, .012f);
  });
  glasshouse({{{0, .07f, 0}, {2, .47f, .47f}, 0}}, .72f, .80f, gloss, gloss, false);
  wipers();
  {  // back wall
    Pen k(&o.body);
    k.m.st = paint;
    k.grid(cuts(-1, 1, hi ? .25f : 1), {0, .5f, 1}, [&](float b_, float h) { return sh.screen(true, b_, h); });
    if (hi) {  // trim over the join between the upper and lower halves of the day cab
      k.m.st = inner;
      k.m.box({-.64f, 1.96f, 0}, {.035f, .055f, 1.08f});
      for (float z : {-1.f, 1.f}) k.m.box({-.10f, 1.96f, z * 1.095f}, {.54f, .055f, .045f});
    }
  }
  seats({s.seat}, 0);
  cockpit(1.72f, -.62f, 2.02f, 1.0f, inner, 1.16f, false);
  engineBay(1.95f, 3.4f, .60f, .75f, 1.45f, 6, 0x9a2a20);
  kind == VK_WORK ? workBack(o.body, hi ? 0 : 1) : semiBack(o.body, hi ? 0 : 1);
  mirrors(1.35f, 2.30f, gloss, {.06f, .28f, .11f}, true);
  o.plateOn[1] = -1;
  const float tail = kind == VK_WORK ? -4.75f - WORK_FWD : -3.87f;
  o.plate[1] = mTrans({tail, .70f, 0}) * mQuat(qbasis({0, 0, 1}, {0, 1, 0}));
  o.plate[0] = on(0, .60f, .024f);
  o.tail = {tail, .90f, .62f};
  backLamps(tail - .015f, .90f, .62f);
  if (!hi) return;
  MB m(&o.body), l(&o.lit[LT_TAIL]);
  for (float z : {-.62f, -.2f, 0.f, .2f, .62f}) {  // five on the roof, as the law asks of what is wider than two metres
    const vec3 p = vec3{.98f - .10f * z * z, 2.93f, z};
    m.st = S(0xc46a12, M_PLAIN, .15f);
    m.roundBox(p, {.05f, .018f, .035f}, .01f);
    l.st = S(0xffa02a, M_GLOW, .4f, .10f);
    l.roundBox(p, {.052f, .020f, .037f}, .01f);
  }
}
void backLamps(float x, float y, float z0) {  // tail, brake, turn signal, reversing, on both sides
  MB m(&o.body);
  for (float q_ : {-1.f, 1.f}) {
    const auto lens = [&](float z, float w_, unsigned c0, int lt, unsigned c1, float e) {
      m.st = S(c0, M_PLAIN, .1f);
      m.box({x, y, q_ * z}, {.004f, .045f, w_});
      MB l(&o.lit[lt]);
      l.st = S(c1, M_GLOW, .4f, e);
      l.box({x - .006f, y, q_ * z}, {.002f, .042f, w_ * .92f});
    };
    lens(z0 + .10f, .05f, 0x9a1016, LT_TAIL, 0xa80f12, 0);
    lens(z0 + .10f, .05f, 0x9a1016, LT_BRAKE, 0xff2214, .28f);
    lens(z0, .045f, 0xc46a12, q_ < 0 ? LT_IND_L : LT_IND_R, 0xff9a1e, .3f);
    lens(z0 - .09f, .04f, 0xc9ced0, LT_REV, 0xf4f8ff, .25f);
  }
}
// Fifty-three feet of trailer with skirts between the axles. Drawn as one closed box, nobody gets in.
void trailerBox(Mesh &d, int lv) {
  const float X0 = -8.05f, X1 = 8.05f, Y0 = 1.24f, Y1 = 4.09f, W_ = 1.295f;
  MB m(&d);
  const Finish wall = S(0xf4f4f2, M_CARPAINT, .45f), steel = S(0x1a1b1d, M_PLAIN, .8f), alloy = S(0xa8acb0, M_METAL, .35f, 0, .8f);
  if (lv > 1) {
    m.st = wall;
    m.bbox({X0, Y0, -W_}, {X1, Y1, W_});
    m.st = S(0xc8cacc, M_PLAIN, .5f);
    for (float z : {-1.2f, 1.2f}) m.bbox({-3.6f, .38f, z - .02f}, {3.9f, Y0, z + .02f});
    m.st = dark;
    for (float z : {-1.03f, 1.03f})
      for (float x : {-5.86f, -4.54f}) m.cyl({x, .5f, z - .14f}, {x, .5f, z + .14f}, .5f, .5f, 8);
    m.bbox({X0, .5f, -1.1f}, {X0 + .06f, .62f, 1.1f});
    return;
  }
  Pen k(&d);
  k.hy = 2;
  k.m.st = wall;
  const Cuts X = cuts(X0 + .05f, X1 - .12f, lv ? 2.7f : .45f), Y = lin(Y0 + .06f, Y1 - .05f, lv ? 2 : 6);
  for (float q_ : {-1.f, 1.f}) k.grid(X, Y, [&](float x, float y) { return vec3{x, y, q_ * (W_ - .01f)}; });
  k.hy = 0;
  k.grid(X, lin(-1, 1, lv ? 2 : 6), [&](float x, float b) { return vec3{x, Y1 - .012f, b * W_}; });
  k.grid(lin(-1, 1, lv ? 4 : 12), lin(Y0, Y1, lv ? 2 : 6), [&](float b, float y) { return vec3{X1 - .10f * b * b * b * b, y, b * W_}; });
  k.m.st = steel;
  k.grid(X, {-1, 1}, [&](float x, float b) { return vec3{x, Y0, b * W_}; });
  m.st = alloy;
  for (float z : {-W_, W_}) {
    m.bbox({X0, Y0 - .03f, z - .02f}, {X1 - .1f, Y0 + .08f, z + .02f});
    m.bbox({X0, Y1 - .07f, z - .02f}, {X1 - .1f, Y1, z + .02f});
    for (float x : {X0 + .03f, X1 - .11f}) m.bbox({x - .05f, Y0, z - .03f}, {x + .05f, Y1, z + .03f});
  }
  m.bbox({X0 - .02f, Y1 - .16f, -W_}, {X0 + .04f, Y1, W_});
  m.st = S(0xd6d8da, M_PLAIN, .5f);  // skirts
  for (float z : {-1.22f, 1.22f}) m.bbox({-3.6f, .38f, z - .012f}, {3.9f, Y0 - .02f, z + .012f});
  m.st = steel;
  for (float z : {-.5f, .5f}) m.bbox({-7.6f, 1.02f, z - .05f}, {-3.0f, 1.22f, z + .05f});
  for (float x : {-5.86f, -4.54f}) m.cyl({x, .5f, -.95f}, {x, .5f, .95f}, .07f, .07f, lv ? 5 : 8);
  for (float z : {-.78f, .78f}) {  // the legs it stands on, wound up while it is towed
    m.bbox({4.55f, .55f, z - .06f}, {4.67f, Y0, z + .06f});
    m.box({-6.75f, .66f, z * 1.25f}, {.008f, .36f, .28f});
  }
  // rear guard
  m.bbox({X0 - .01f, .50f, -1.15f}, {X0 + .07f, .62f, 1.15f});
  for (float z : {-.55f, .55f}) m.bbox({X0, .6f, z - .04f}, {X0 + .07f, Y0, z + .04f});
}
void trailer() {
  trailerBox(o.body, hi ? 0 : 1);
  const float X0 = -8.05f, W_ = 1.295f;
  MB m(&o.body);
  Mesh &d = o.part[VP_TRUNK];  // two doors with their locking bars
  MB g(&d);
  g.st = S(0xe8e8e6, M_CARPAINT, .45f);
  Pen k(&d);
  k.m.st = g.st;
  k.hy = 0;
  k.grid(lin(-1, 1, n(8)), lin(1.32f, 3.93f, n(6)), [&](float b, float y) { return vec3{X0 - .012f, y, -b * (W_ - .05f)}; });
  if (hi) {
    g.st = S(0x9a9ea2, M_METAL, .35f, 0, .8f);
    for (float z : {-.95f, -.30f, .30f, .95f}) {
      g.cyl({X0 - .035f, 1.36f, z}, {X0 - .035f, 3.90f, z}, .016f, .016f, 6);
      g.box({X0 - .045f, 2.05f, z + (z < 0 ? .12f : -.12f)}, {.012f, .02f, .14f});
    }
    g.st = S(0x060606, M_PLAIN, .9f);
    g.box({X0 - .0135f, 2.62f, 0}, {.001f, 1.30f, .006f});
  }
  o.pivot[VP_TRUNK] = {X0, 3.9f, 0};
  o.tail = {X0, 1.05f, .85f}, o.head = {8, 2, 1};
  o.plateOn[1] = -1;
  o.plate[1] = mTrans({X0 - .03f, .90f, 0}) * mQuat(qbasis({0, 0, 1}, {0, 1, 0}));
  m.st = S(0x1a1b1d, M_PLAIN, .8f);
  m.bbox({X0 - .01f, .98f, -1.25f}, {X0 + .06f, 1.22f, 1.25f});
  backLamps(X0 - .018f, 1.10f, .98f);
  if (!hi) return;
  // red and white tape along the lower edge and across the doors, marker lamps
  MB l(&o.lit[LT_TAIL]);
  for (int i = 0; i < 26; i++) {
    m.st = S(i & 1 ? 0xf0f0ee : 0xc01c18, M_PLAIN, .35f);
    const float x = lerp(X0 + .3f, 7.6f, (i + .5f) / 26);
    for (float z : {-W_ - .021f, W_ + .021f}) m.box({x, 1.265f, z}, {.14f, .025f, .001f});
    if (i < 8) m.box({X0 - .012f, .56f, lerp(-1.05f, 1.05f, (i + .5f) / 8)}, {.001f, .028f, .13f});
  }
  const auto lamp = [&](vec3 p, vec3 h, bool red) {
    m.st = S(red ? 0x9a1016 : 0xc46a12, M_PLAIN, .15f);
    m.box(p, h);
    l.st = S(red ? 0xc01014 : 0xd87a14, M_GLOW, .4f, .04f);
    l.box(p, h * 1.06f);
  };
  for (float z : {-1.f, 1.f}) {
    for (float x : {-7.9f, 0.f, 7.7f}) lamp({x, x == 0 ? 1.17f : 4.03f, z * (W_ + .025f)}, {.045f, .018f, .006f}, x < -1);
    lamp({X0 - .025f, 4.02f, z * 1.15f}, {.006f, .018f, .045f}, true);
    lamp({X0 - .025f, 4.02f, z * .12f}, {.006f, .018f, .045f}, true);
  }
}
