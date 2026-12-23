  // ---- a works behind a fence: things of tools/cities/<name>.json ----
  // gate:       across a drive, x out to the street. w (clear width) leaf (length of the leaf, slid open to the right of who comes in; negative: left) hut (1: a guard's box on the other side)
  // watertower: r (of the tank) h (its middle) legs cols (two colours of the checks)
  // vehicle:    traffic.h puts it there: kind tank | lav
  // Any thing with "map" has that name on the big map, with "say" and "r" a line for whoever comes that near: places.h
  void townGate(const mat4 &X, const TownLook &k, bool fine) {
    const float w = k.num("w", 8) * .5f, leaf = k.num("leaf", 8), s = leaf < 0 ? 1.f : -1.f, L = fabsf(leaf), H = 2.3f;
    const Finish steel = S(0x8a9092, M_METAL, .5f, 0, .5f);
    MB m = mb();
    m.X = X;
    m.st = steel;
    for (float z : {-w, w}) m.cyl({0, -.3f, z}, {0, H + .15f, z}, .075f, .075f, fine ? 10 : 5);
    const float a = s * (w + .1f), b = s * (w + .1f + L), z0 = std::min(a, b), z1 = std::max(a, b), x = -.22f;  // behind the fence
    for (float y : {.12f, 1.2f, H}) m.box({x, y, (z0 + z1) * .5f}, {.03f, .035f, (z1 - z0) * .5f});
    const int n = std::max(2, (int)(L / (fine ? .16f : .8f)));
    for (int i = 0; i <= n; i++) m.box({x, (H + .12f) * .5f, lerp(z0, z1, (float)i / n)}, {.012f, (H - .12f) * .5f, .012f}, 12);
    if (k.num("hut", 0) > 0) {
      const float z = -s * (w + 1.9f);
      lump(X, {-2.6f, -.2f, z - 1.1f}, {-.5f, 1.0f, z + 1.1f}, S(0xc8c6bc, M_PLAIN, .7f));
      lump(X, {-2.55f, 1.0f, z - 1.05f}, {-.55f, 2.15f, z + 1.05f}, S(0x1a2226, M_METAL, .1f, 0, .5f));
      lump(X, {-2.85f, 2.15f, z - 1.35f}, {-.25f, 2.4f, z + 1.35f}, S(0x4c5254, M_METAL, .5f, 0, .2f));
      if (fine) {
        m.st = S(0xc8c6bc, M_PLAIN, .7f);
        for (float e : {-2.57f, -.53f})
          for (float f : {-1.07f, 0.f, 1.07f}) m.box({e, 1.57f, z + f}, {.05f, .58f, .05f});
      }
    }
    if (!fine) return;
    lumpSolid(X, {x - .05f, 0, z0}, {x + .05f, H, z1}, SF_METAL);
    for (float z : {-w, w}) lumpSolid(X, {-.08f, 0, z - .08f}, {.08f, H, z + .08f}, SF_METAL);
    if (k.num("hut", 0) > 0) lumpSolid(X, {-2.6f, 0, -s * (w + 1.9f) - 1.1f}, {-.5f, 2.4f, -s * (w + 1.9f) + 1.1f}, SF_METAL);
  }
  void townWaterTower(const mat4 &X, const TownLook &k, bool fine) {
    const float R = k.num("r", 5), H = k.num("h", 28), foot = R * .92f;
    const unsigned c[2] = {k.ink("col", 0xd8602a), k.ink("col2", 0xe8e6de)};
    const int legs = (int)k.num("legs", 6), N = fine ? 24 : 12, J = fine ? 12 : 6;
    MB m = mb();
    m.X = X;
    auto P = [&](int i, int j) {
      const float a = TAU * i / N, b = PI * j / J - PI / 2;
      return vec3{cosf(b) * cosf(a) * R, H + sinf(b) * R * .82f, cosf(b) * sinf(a) * R};
    };
    for (int j = 0; j < J; j++)
      for (int i = 0; i < N; i++) {
        m.st = S(c[(i * 8 / N + j * 4 / J) & 1], M_PLAIN, .55f);
        m.quad(P(i + 1, j), P(i, j), P(i, j + 1), P(i + 1, j + 1));
      }
    m.st = S(0xb0b4b2, M_METAL, .6f, 0, .3f);
    m.cyl({0, -.2f, 0}, {0, H - R * .7f, 0}, .45f, .45f, fine ? 12 : 6, false);
    auto leg = [&](int i, float y) { return vec3{cosf(TAU * i / legs) * lerp(foot * 1.25f, foot, y / H), y, sinf(TAU * i / legs) * lerp(foot * 1.25f, foot, y / H)}; };
    for (int i = 0; i < legs; i++) {
      m.cyl(leg(i, -.3f), leg(i, H), .24f, .22f, fine ? 10 : 5, false);
      for (float y : {H * .3f, H * .62f}) m.cyl(leg(i, y), leg(i + 1, y), .09f, .09f, 5, false);
      if (fine) {
        const float y[] = {.3f, H * .3f, H * .62f, H * .92f};
        for (int q = 0; q < 3; q++) m.cyl(leg(i, y[q]), leg(i + 1, y[q + 1]), .035f, .035f, 4, false), m.cyl(leg(i + 1, y[q]), leg(i, y[q + 1]), .035f, .035f, 4, false);
        const vec3 f = xform(X, leg(i, 0));
        solid(SOL_CYL, {f.x, 0, f.z}, {.28f, 0, .28f}, 0, 0, H, H, SF_METAL);
      }
    }
    if (fine) solid(SOL_CYL, xform(X, {0, 0, 0}), {.45f, 0, .45f}, 0, 0, H, H, SF_METAL);
  }
