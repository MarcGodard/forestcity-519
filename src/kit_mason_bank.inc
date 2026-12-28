  // A steel fence on the walk, with the same rail down the stairs.
  void masonFence(MB m, vec3 a, vec3 b, bool fine) {
    m.st = S(0x343a3e, M_METAL, .51f);
    for (float h : {.16f, 1.05f}) {
      vec3 up{0, h, 0};
      strut(m, a + up, b + up, .067f, .056f, true);
    }
    int n = (int)ceilf(len(b - a) / 1.45f);
    for (int i = 0; i <= n; i++) {
      vec3 p = lerp(a, b, float(i) / n);
      m.box(p + vec3{0, .51f, 0}, {.042f, .55f, .042f});
      if (!fine || i == n) continue;
      vec3 q = lerp(a, b, float(i + 1) / n), d = q - p;
      solid(SOL_WEDGE, (p + q) * .5f, {len(flat(d)) / 2 + .02f, 0, .06f}, atan2f(d.z, d.x),
            std::min(p.y, q.y) - .08f, p.y + 1.08f, q.y + 1.08f, SF_METAL);
      for (int j = 1; j < 9; j++)
        m.box(lerp(p, q, j / 9.f) + vec3{0, .60f, 0}, {.011f, .45f, .011f});
    }
  }

  void masonSteps(MB m, bool fine) {
    const Finish concrete = S(0xbeb9ae, M_SIDEWALK, .86f);
    const float x = -2507, h = 8.79f;
    for (int j = 0; j < 2; j++) {
      float z = -4601 - j * 5.54f, y = h + j * 2.95f;
      if (fine) solid(SOL_WEDGE, {x, 0, z - 2.23f}, {2.23f, 0, 2}, -PI / 2, 8, y, y + 2.95f, SF_CONCRETE);
      for (int i = 0; i < 17; i++) {
        float k = y + (i + 1) * (2.95f / 17), edge = z - i * (4.46f / 17);
        m.st = S(i % 3 ? 0xbeb9ae : 0xb8b3a9, M_PLAIN, .87f);
        m.bbox({x - 2, 8, edge - 4.46f / 17}, {x + 2, k, edge}, 20);
        if (!fine) continue;
        m.st = S(0x69625a, M_PLAIN, .87f);
        m.box({x, k + .004f, edge - .041f}, {1.96f, .005f, .025f});
      }
      for (float u : {x - 1.91f, x, x + 1.91f})
        masonFence(m, {u, y + .08f, z}, {u, y + 3.03f, z - 4.46f}, fine);
    }
    auto landing = [&](float z, float w, float y) {
      m.st = concrete;
      m.bbox({x - 2, 8, z - w}, {x + 2, y, z}, 4);
      if (!fine) return;
      solidBox({x - 2, 8, z - w}, {x + 2, y, z}, SF_CONCRETE);
    };
    landing(-4599.4f, 1.6f, h);
    landing(-4605.46f, 1.08f, h + 2.95f);
    landing(-4611, 4.1f, h + 5.9f);
    for (float u : {x - 1.91f, x, x + 1.91f})
      masonFence(m, {u, h + 3.03f, -4605.46f}, {u, h + 3.03f, -4606.54f}, fine);
  }

  void masonGarden(MB m, float start, float end, bool fine) {
    const Finish cast = S(0xbbb5a6, M_PLAIN, .86f), cap = S(0xdcd5c6, M_STONE, .92f);
    Rng r(569);
    int n = (int)ceilf((end - start) * 1.5f);
    for (int i = 0; i < n; i++) {
      MasonBank a(lerp(start, end, float(i) / n)), b(lerp(start, end, float(i + 1) / n));
      auto course = [&](vec3 l, vec3 h, vec3 u, vec3 v, Finish top, int surf) {
        // From the rear pair to the exposed face, following the fall of the drive.
        vec3 foot{0, 7.8f, 0};
        auto base = [&](vec3 q) { return flat(q) + foot; };
        m.st = top;
        m.quad(l, u, v, h);
        m.st = cast;
        m.quad(base(u), base(v), v, u);
        m.quad(base(h), base(l), l, h);
        if (i == 0) m.quad(base(l), base(u), u, l);
        if (i + 1 == n) m.quad(base(v), base(h), h, v);
        if (fine) solidPoly({{l.x, l.z}, {h.x, h.z}, {v.x, v.z}, {u.x, u.z}}, foot.y, .5f * (u.y + v.y), surf);
      };
      auto walk = [](MasonBank p, float z) { return vec3{p.x, p.high + .19f, p.crest + z}; };
      auto path = [](MasonBank p, float z) { return vec3{p.x, p.low + .19f, p.toe + z}; };
      course(path(a, 0), path(b, 0), path(a, 1.6f), path(b, 1.6f), S(0xbeb9ae, M_SIDEWALK, .86f), SF_CONCRETE);
      course(walk(a, -4.1f), walk(b, -4.1f), walk(a, .43f), walk(b, .43f), S(0xb6aea0, M_SIDEWALK, .86f), SF_CONCRETE);
      for (int j = 0; j < 2; j++) {
        auto bed = [&](MasonBank p, bool front) {
          float z = j ? (front ? p.toe : (p.crest + p.toe) * .5f) : (front ? (p.crest + p.toe) * .5f : p.crest + .43f);
          return vec3{p.x, lerp(p.low, p.high, j ? .28f : .64f) + .19f, z};
        };
        vec3 l = bed(a, false), h = bed(b, false), u = bed(a, true), v = bed(b, true);
        course(l, h, u, v, S(0x554334, M_PLAIN, .95f), SF_DIRT);
        m.st = cap;
        strut(m, u + vec3{0,.04f,-.1f}, v + vec3{0,.04f,-.1f}, .29f, .12f, true);
        if (fine) {
          m.st = S(0x978f82, M_PLAIN, .95f);
          if (i % 3 == 0) m.box({u.x, u.y - .85f, u.z}, {.009f, .84f, .012f});
        }
        if (i % 2 || u.z - l.z < 1.25f || a.x == -2505 || (b.x > -2509.45f && end == -2509)) continue;
        vec3 p = lerp(l, u, r.r(.33f, .66f));
        float s = r.r(.61f, .94f), height = s * (j ? .64f : 1.19f);
        m.st = S(r.chance(.4f) ? 0x536924 : j ? 0x46602c : 0x284827, M_LEAF, .87f, 0, 1);
        m.ball(p + vec3{0, height * .4f, 0}, {s, height * .69f, s}, 7, 4);
        if (fine) foliage(m, p + vec3{0, height * .68f, 0}, {s, height * .74f, s}, 66, r, .29f, .18f);
      }
    }
    auto railPoint = [](MasonBank p) { return vec3{p.x, p.high + .19f, p.crest + .18f}; };
    for (float x = start; x < end; x += 4)
      masonFence(m, railPoint(MasonBank(x)), railPoint(MasonBank(std::min(end, x + 4))), fine);
  }

  void masonBench(MasonBank p) {
    MB m = mb();
    m.X = mAt({p.x, p.high + .19f, p.crest - .54f}, atan2f(.42f, 1.f));
    m.st = S(0x9b6644, M_WOOD, .78f);
    for (int i = 0; i < 5; i++) {
      m.box({0, .46f, -.2f + .1f * i}, {1.06f, .031f, .043f});
      m.box({0, .56f + .09f * i, .21f}, {1.06f, .034f, .027f});
    }
    m.st = S(0x30353a, M_METAL, .56f);
    for (float x : {-.85f, .85f}) {
      for (float z : {-.18f, .18f}) m.box({x, .18f, z}, {.038f, .24f, .036f});
      m.box({x, .4f, 0}, {.04f, .034f, .26f});
      m.box({x, .68f, .26f}, {.037f, .29f, .031f});
      m.box({x, .66f, 0}, {.034f, .029f, .24f});
      m.box({x, .55f, -.2f}, {.031f, .09f, .031f});
    }
    hold(m, {-1.06f, -.07f, -.25f}, {1.06f, .49f, .18f}, SF_WOOD, false);
    hold(m, {-1.06f, .48f, .18f}, {1.06f, .96f, .29f}, SF_WOOD);
  }

  void masonBank(const TownTile &t, bool fine) {
    if (!gTown.terrace.on || t.x0 > -2525 || t.x0 + Town::T <= -2525 || t.z0 > -4615 || t.z0 + Town::T <= -4615) return;
    MB m = mb();
    masonGarden(m, -2558, -2548, fine);
    masonGarden(m, -2548, -2509, fine);
    masonGarden(m, -2505, -2497.6f, fine);
    // Two broad clumps of juniper at the bend.
    Rng r(341);
    for (float x : {-2541.5f, -2534.4f})
      for (int i = -1; i <= 1; i++) {
        MasonBank b(x + i * 1.56f);
        for (int j : {0, 1}) {
          float y = lerp(b.low, b.high, j ? .28f : .64f) + .19f;
          evergreen({b.x, y, b.crest + (j ? 6.f : 2.5f)}, r.r(1.32f, 1.83f), r.r(1.55f, 2.38f),
                    r.chance(.55f) ? 0x334829 : 0x26402b, .86f, r);
        }
      }
    masonSteps(m, fine);
    if (fine)
      for (float x : {-2546.f, -2530.f, -2527.f, -2517.f}) masonBench(MasonBank(x));
  }
