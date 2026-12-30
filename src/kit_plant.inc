  // ---- a works behind a fence: things of tools/cities/<name>.json ----
  // gate:       across a drive, x out to the street. w (clear width) leaf (length of the leaf, slid open to the right of who comes in; negative: left) hut (1: a guard's box on the other side)
  // watertower: r (of the tank) h (its middle) legs cols (two colours of the checks)
  // vehicle:    traffic.h puts it there: kind tank | lav
  // Any thing with "map" has that name on the big map, with "say" and "r" a line for whoever comes that near: places.h
  // Victoria Park. The slab belongs to the park even after the Sherman has left.
  static constexpr float ROLLER_PAD = .255f;
  static void rollerPlaque(MB m, float z) {
    const Finish bronze = S(0xb18b56, M_METAL, .43f, 0, .55f);
    m.st = bronze;
    m.roundBox({.179f, .715f, z}, {.013f, .353f, .39f}, .005f);
    m.st = S(0x443a31, M_METAL, .68f, 0, .28f);
    m.box({.192f, .715f, z}, {.002f, .341f, .378f}, 1);
    m.st = bronze;
    for (float y : {.405f, 1.025f})
      for (float e : {z - .345f, z + .345f}) m.cyl({.194f, y, e}, {.201f, y, e}, .011f, .008f, 8);
    // Raised bronze strokes only. No lettering or insignia.
    m.box({.196f, .972f, z}, {.003f, .013f, .164f}, 1);
    m.box({.196f, .918f, z}, {.003f, .003f, .235f}, 1);
    const float line[] = {.26f, .29f, .28f, .30f, .19f, .29f, .265f, .30f, .275f, .15f};
    for (int i = 0; i < 10; i++) {
      const float w = line[(i + (z > 0 ? 5 : 0)) % 10];
      const float y = .862f - .039f * i - (i >= 5 ? .034f : 0);
      const float gap = .071f * ((i * 3) % 5 - 2);
      for (float s : {-1.f, 1.f}) {
        const float span = (w - s * gap) * .5f;
        m.box({.196f, y, z + s * (w - span)}, {.003f, .006f, span - .007f}, 1);
      }
    }
  }
  // A strip of bronze folded across two creases. The rim and the strokes
  // follow the sheet, including the short end folded back up by the impact.
  static void rollerBronze(MB m, float width, float bend, float curl) {
    // Rest the underside on the split face. Both torn ends bend away from it.
    const mat4 X = m.X * mTrans({0, .018f, 0});
    const Finish bronze = S(0xad8251, M_METAL, .47f, 0, .55f);
    const auto strip = [&](float z, float angle, float a, float b) {
      m.X = X * mTrans({0, 0, z}) * mQuat(qaxis({1, 0, 0}, angle));
      m.st = bronze;
      m.bbox({-width, -.018f, a}, {width, 0, b});
      m.st = S(0x43382e, M_METAL, .7f, 0, .28f);
      m.bbox({-width + .012f, 0, a}, {width - .009f, .002f, b});
      m.st = bronze;
      for (int i = -3; i <= 3; i++) {
        const float start = std::max(a, -.28f - z + (i == 1 ? .13f : 0));
        const float end = std::min(b, .29f - z - (i == -2 ? .09f : 0));
        const float x = i * width * .24f;
        if (end > start) m.bbox({x - .006f, .002f, start}, {x + .006f, .005f, end});
      }
    };
    strip(0, 0, -.17f, .15f);
    strip(-.17f, curl, -.16f, 0);
    strip(.15f, -bend, 0, .23f);
  }
  static void rollerRubble(MB m) {
    const mat4 X = m.X;
    Rng r(519);
    // A sloping split face with a different break along each edge. Return
    // its plane so a piece of the plaque can still lie against the granite.
    const auto shard = [&](float x, float z, float yaw, float a, float b, float h, float tilt, int n) {
      const vec3 at = xform(X, {x, 0, z});
      const bool paved = x > -.37f && x < 1.09f && fabsf(z) < 1.02f;
      const float y = paved ? .044f : terrainY(at.x, at.z) - at.y;
      m.X = X * mAt({x, y, z}, yaw);
      vec3 top[5], foot[5];
      for (int i = 0; i < n; i++) {
        const float t = -TAU * i / n + r.r(-.34f, .34f);
        const float u = a * cosf(t), v = b * sinf(t);
        top[i] = {u, h + tilt * u, v};
        foot[i] = {u * r.r(.68f, 1.29f), -.012f, v * r.r(.66f, 1.27f)};
      }
      m.st = S(rgb(0x757474) * r.r(.76f, 1.25f), M_ROCK, .89f);
      for (int i = 2; i < n; i++) m.quad(top[0], top[i - 1], top[i], top[i]);
      for (int i = 0; i < n; i++) {
        const int j = (i + 1) % n;
        m.st = S(rgb(0x635f5c) * r.r(.68f, 1.38f), M_ROCK, .87f);
        m.quad(foot[i], foot[j], top[i], top[i]);
        m.st.col = m.st.col * r.r(.67f, 1.26f);
        m.quad(top[i], foot[j], top[j], top[j]);
      }
      return m.X * mTrans({0, h, 0}) * mQuat(qaxis({0, 0, 1}, atanf(tilt)));
    };
    // Two pieces of the upright between the tracks, a broken foot and
    // a corner flung clear of the paving.
    MB plate = m;
    plate.X = shard(.14f, -.28f, -.51f, .47f, .41f, .245f, .24f, 5);
    rollerBronze(plate, .178f, .27f, .72f);
    shard(.68f, .40f, .78f, .46f, .37f, .19f, -.32f, 4);
    shard(-.11f, .41f, -.32f, .33f, .25f, .14f, .35f, 3);
    plate.X = shard(.28f, 1.72f, 2.2f, .30f, .23f, .14f, -.33f, 4);
    rollerBronze(plate, .13f, .63f, .19f);
    for (int i = 0; i < 86; i++) {
      const bool thrown = i < 30;
      const float x = thrown ? r.r(-1.05f, 1.83f) : r.r(-.47f, 1.19f);
      const float z = thrown ? (i % 2 ? 1 : -1) * r.r(1.36f, 2.38f) : r.r(-1.29f, 1.29f);
      const float a = r.r(.027f, .11f) * (i % 4 ? 1 : 2.1f);
      // The tracks grind two low bands through the smaller pieces.
      const bool pressed = fabsf(fabsf(z) - 1.05f) < .26f;
      float h = a * (pressed ? .21f : r.r(.34f, .96f));
      // Keep loose shards from piercing the folded sheets.
      if (len(vec2{x - .14f, z + .28f}) < .41f + a || len(vec2{x - .28f, z - 1.72f}) < .39f + a)
        h = std::min(h, .025f);
      const float b = a * r.r(.39f, 1.1f), tilt = h / a * r.r(-.9f, .9f), yaw = r.r(0, TAU);
      shard(x, z, yaw, a, b, h, tilt, 3 + r.i(3));
    }
    // Flakes of crushed granite in the two tread marks.
    for (float side : {-1.f, 1.f})
      for (int i = 0; i < 36; i++) {
        const float x = r.r(-.64f, 1.43f), z = side * r.r(.86f, 1.24f);
        const float a = r.r(.013f, .058f), yaw = r.r(-.65f, .65f);
        shard(x, z, yaw, a, a * .58f, .006f, .055f, 3 + i % 3);
      }
  }
  static void rollerMarker(MB m, bool down) {
    if (down) return rollerRubble(m);
    m.st = S(0x66635d, M_ROCK, .84f);
    m.roundBox({0, .135f, 0}, {.27f, .098f, .965f}, .022f);
    m.st = S(0x84827d, M_ROCK, .75f);
    m.roundBox({0, .695f, 0}, {.17f, .47f, .89f}, .027f);
    for (float z : {-.417f, .417f}) rollerPlaque(m, z);
  }
  // The post between the seats. The park lantern and its reach are estimates.
  void rollerPost(vec3 p, float yaw, bool fine) {
    const Mark base = mark();
    MB m = mb();
    m.X = mAt(p, yaw);
    const Finish iron = S(0x22292c, M_METAL, .48f, 0, .28f);
    m.st = iron;
    m.cyl({0, -.2f, 0}, {0, .44f, 0}, .135f, .10f, 10);
    m.cyl({0, .44f, 0}, {0, 4.15f, 0}, .071f, .05f, 10);
    m.cyl({0, 4.08f, 0}, {0, 4.20f, 0}, .072f, .145f, 8);
    m.st = streetLampGlass(.42f);
    m.cyl({0, 4.20f, 0}, {0, 4.62f, 0}, .134f, .205f, 8);
    m.st = iron;
    m.cyl({0, 4.62f, 0}, {0, 4.79f, 0}, .255f, .055f, 8);
    m.ball({0, 4.81f, 0}, {.046f, .07f, .046f}, 8, 4);
    if (fine) {
      for (float x : {-.10f, .10f})
        for (float z : {-.10f, .10f}) m.cyl({x, 4.19f, z}, {x * 1.5f, 4.63f, z * 1.5f}, .014f, .014f, 5);
      solid(SOL_CYL, p, {.115f, 0, .115f}, 0, 0, CURB + 4.8f, CURB + 4.8f, SF_METAL, true);
      lights.push_back({p + vec3{0, 4.4f, 0}, {6.f, 5.f, 3.7f}, 36, {0, 0, 0}, 0});
    }

    // Blue arch of the history panel. Only blocks of tone and lines on the face.
    const Finish blue = S(0x344f82, M_METAL, .58f);
    m.st = blue;
    m.roundBox({0, 1.31f, -.089f}, {.345f, .59f, .03f}, .01f);
    m.st = S(0xd4d0c4, M_PLAIN, .72f);
    m.box({0, 1.315f, -.12f}, {.338f, .575f, .003f}, 32);
    for (int i = 0; i < 12; i++) {
      auto crown = [](int n) {
        const float t = (n - 6) / 6.f;
        return vec3{.345f * t, 1.90f + .11f * (1 - t * t), -.125f};
      };
      vec3 a = crown(i), b = crown(i + 1), u{0, .061f, 0};
      m.quad({a.x, 1.88f, a.z}, a, b, {b.x, 1.88f, b.z});
      m.st = blue;
      m.quad(a, a + u, b + u, b);
      m.st = S(0xd4d0c4, M_PLAIN, .72f);
    }
    if (fine) {
      lumpSolid(m.X, {-.34f, .72f, -.12f}, {.34f, 2.03f, -.05f}, SF_METAL);
      m.st = blue;
      m.box({0, 1.805f, -.128f}, {.14f, .013f, .002f}, 32);
      for (int row = 0; row < 5; row++) {
        const float y = 1.61f - row * .19f, x = row % 2 ? .17f : -.17f;
        m.st = S(row % 2 ? 0x827b70 : 0x64666a, M_PLAIN, .8f);
        m.box({x, y, -.127f}, {.121f, .073f, .002f}, 32);
        for (int j = 0; j < 6; j++)
          m.box({-x * .87f, y + .06f - j * .023f, -.127f}, {j == 5 ? .075f : .135f, .003f, .002f}, 32);
      }
    }
    raise(base, gTown.lift(p));
  }
  void townRoller(const mat4 &X, const TownThing &q, bool fine) {
    // The marker and the raised end of the slab both face Central (-x).
    const float a = 3.72f, b = 2.12f, h = ROLLER_PAD, w = .21f, rise = .23f;
    // Unswept, so the snow settles here as on a roof.
    const Finish concrete = S(0x999995, M_PLAIN, .92f);
    const Mark slab = mark();
    MB m = mb();
    m.X = X;
    m.st = concrete;
    m.roundBox({0, (h - .35f) * .5f, 0}, {a, (h + .35f) * .5f, b}, .014f);
    m.roundBox({-a + w * .5f, h + rise * .5f - .01f, 0}, {w * .5f, rise * .5f + .01f, b}, .014f);
    if (fine) {
      lumpSolid(X, {-a, -.35f, -b}, {a, h, b}, SF_CONCRETE);
      // A low wall across the tracks. overWall() samples along its long axis.
      solid(SOL_BOX, xform(X, {-a + w * .5f, 0, 0}), {b, 0, w * .5f}, q.yaw + PI * .5f,
            CURB + h, CURB + h + rise, CURB + h + rise, SF_CONCRETE, true);
      // Approximate the lantern light reflected up by the pale concrete.
      // The lip and far edge catch light even on the shaded side of the hull.
      const vec3 bounce{3.2f, 2.72f, 2.1f};
      lights.push_back({xform(X, {-a, h + rise, 0}), bounce, 6, xdir(X, {1, 1, 0}), .18f});
      lights.push_back({xform(X, {0, h + .02f, -b + .1f}), bounce, 7, xdir(X, {0, 1, 1}), .12f});
    }
    raise(slab, gTown.lift(q.p.x, q.p.y));

    // Just beyond the raised end. The paving stays if the stone is hit.
    const vec3 at = rollerStone(q);
    const Mark paving = mark();
    m.X = mAt(at, q.yaw + PI);
    m.roundBox({.36f, -.056f, 0}, {.73f, .10f, 1.02f}, .012f);
    if (fine) {
      lumpSolid(m.X, {-.37f, -.16f, -1.02f}, {1.09f, .044f, 1.02f}, SF_CONCRETE);
      // The same reflected light on the bronze from the paving at its foot.
      lights.push_back({xform(m.X, {.99f, .06f, 0}), {1.65f, 1.41f, 1.1f}, 3, xdir(m.X, {-1, 1, 0}), .22f});
    }
    // World draws the marker separately so it can fall without waiting for a tile rebuild.
    if (fine) {
      const int id = Wrecks::pieceOf(q, -1);
      if (id >= 0 && !gWrecks.of(id).down) {
        const size_t first = sol.size();
        lumpSolid(m.X, {-.27f, .04f, -.965f}, {.27f, .233f, .965f}, SF_CONCRETE);
        lumpSolid(m.X, {-.17f, .23f, -.89f}, {.195f, 1.165f, .89f}, SF_CONCRETE);
        for (size_t i = first; i < sol.size(); i++) sol[i].house = id;
      }
    }
    raise(paving, gTown.lift(at));

    // Two seats on individual concrete pads, each level at its own height.
    const float yaw = q.yaw - .55f;
    for (vec3 d : {vec3{8.45f, 0, 11.25f}, vec3{12.75f, 0, 8.65f}}) {
      const Mark base = mark();
      const vec3 p = xform(X, d);
      m.X = mAt(p, yaw);
      m.st = concrete;
      m.roundBox({0, -.045f, 0}, {1.11f, .10f, .61f}, .012f);
      if (fine) {
        lumpSolid(m.X, {-1.11f, -.15f, -.61f}, {1.11f, .055f, .61f}, SF_CONCRETE);
        prop(PR_BENCH, p + vec3{0, .055f, 0}, yaw);
      }
      raise(base, gTown.lift(p));
    }
    rollerPost(xform(X, {10.6f, 0, 9.95f}), yaw, fine);
    // Evergreens west of the seats, between the hardwoods and the path.
    for (float x : {9.f, 13.7f, 18.2f}) {
      const vec3 p = xform(X, {x, 0, 19.f});
      const vec2 v{p.x, p.z};
      if (fine) plant(PR_SPRUCE, {v, 5, 180});
      else farSpruce(gTown.up(p), PR_SPRUCE, treeSize(PR_SPRUCE, v, 180));
    }
  }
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
