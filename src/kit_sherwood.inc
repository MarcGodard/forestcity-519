  // From pictures: Sherwood's directory header and November 2026 night visit.
  // The supermarket fascia and the three piers below the sign are in the pack.
  void sherwoodEntry(MB m, const TownHouse &h, float x, bool south, bool fine) {
    const Finish slate = S(0x373944, M_PLAIN, .66f), silver = S(0xbfc1c0, M_PLAIN, .59f);
    float a = south ? 6.29f : 5.06f, z = south ? 1.54f : 2.46f;
    m.st = slate;
    m.bbox({x - a, 3.83f, -.33f}, {x + a, 8.48f, z});
    if (fine) {
      m.st = S(0x474a56, M_PLAIN, .57f);
      for (float j = -a + .12f; j < a; j += .29f)
        m.box({x + j, 6.16f, z}, {.018f, 2.32f, .035f});
      m.st = S(0xfff2dd, M_GLOW, .67f, .86f);
      for (int j = -3; j <= 3; j++) m.box({x + a * .26f * j, 3.826f, z - .44f}, {.076f, .019f, .113f});
    }
    if (south) {
      shopName(m, "MIDDLESEX FOODS", 0, x - 2.97f, 4.35f, z + .11f, 4.38f, .63f, 0xffee9f, .45f);
      shopName(m, "LOONIE LANE", 0, x + 2.81f, 4.35f, z + .11f, 4.38f, .63f, 0xffe026, .53f);
    } else {
      shopName(m, "SHERWOOD", 3, x - .47f, 6.9f, z + .11f, 7.21f, 1.25f, 0xfef9f1, .4f);
      shopName(m, "FOREST MALL", 3, x + 1.89f, 5.96f, z + .11f, 4.11f, .52f, 0xfef9f1, .34f);
      shopName(m, "SHERWOOD LIBRARY", 0, x, 4.53f, z + .11f, 5.76f, .491f, 0xa7d3ea, .25f);
      plazaWindow(m, h, nullptr, x, a - .54f, fine);
      for (float side : {-1.f, 1.f}) {
        float u = x + side * (a - .29f);
        m.st = silver;
        m.box({u, 1.61f, z - .41f}, {.285f, 2.26f, .33f});
        if (fine) hold(m, {u - .29f, -.64f, z - .74f}, {u + .29f, 3.84f, z - .08f}, SF_CONCRETE, false);
      }
    }
    if (!fine) return;
    float y = gTown.lift(xform(m.X, {x, 0, z + .58f})) - h.base;
    for (float u : {x - a + .6f, x + a - .6f}) {
      m.st = S(0xe6b123, M_PLAIN, .56f);
      m.cyl({u, y - .2f, z + .58f}, {u, y + 1.11f, z + .58f}, .104f, .103f, 10);
      m.st = slate;
      for (float v : {.92f, 1.02f})
        m.cyl({u, y + v, z + .58f}, {u, y + v + .024f, z + .58f}, .107f, .107f, 10);
      hold(m, {u - .11f, y, z + .47f}, {u + .11f, y + 1.11f, z + .69f}, SF_METAL);
    }
    float u = x + a - 1.67f;
    m.st = slate;
    m.box({u, y + .42f, z + .39f}, {.48f, .49f, .38f});
    m.st = silver;
    m.box({u, y + .943f, z + .39f}, {.51f, .092f, .42f});
    m.st = slate;
    m.box({u, y + 1.04f, z + .39f}, {.33f, .014f, .135f});
    hold(m, {u - .5f, y, z}, {u + .5f, y + 1, z + .79f}, SF_METAL);
  }

  void townSherwood(const TownHouse &h, const Plaza &p, bool fine) {
    townVolume(h, gTown.looks[h.look], fine);
    townWalls(h, [&](MB m, float w, int e, vec3, vec3) {
      const Finish metal = S(0x44434a, M_PLAIN, .68f), edge = S(0xbebfc1, M_PLAIN, .62f);
      if (e != 0 && e != 1 && e != 3 && e != 5 && e != 25 && e != 27 && e != 29) return;
      if (fine) plazaWalk(m, h, w, e == 3 ? 3.95f : 3.34f);
      if (e == 5) {
        m.st = S(0xa4a6a8, M_PLAIN, .85f);
        m.bbox({0, -.62f, .21f}, {38.57f, 3.85f, .254f});
        m.st = edge;
        for (float y : {.16f, 3.73f}) m.box({19.26f, y, .26f}, {19.26f, .12f, .07f});
        m.st = S(0x147245, M_PLAIN, .72f);
        m.bbox({0, 3.83f, .21f}, {20.01f, 6.77f, .49f});
        if (fine) {
          for (float x = 1; x < 38; x += 3) {
            m.st = S(0x85888b, M_PLAIN, .82f);
            m.box({x, 1.87f, .26f}, {.016f, 1.72f, .016f});
          }
          for (float x = .16f; x < 38; x += .32f) {
            m.st = S(0x1a7947, M_PLAIN, .73f);
            bool high = x > 20.02f;
            m.box({x, high ? 6.02f : 5.27f, high ? .61f : .49f}, {.022f, high ? 2.15f : 1.45f, .036f});
          }
        }
        sherwoodEntry(m, h, 44.83f, true, fine);
      } else {
        m.st = S(0x95664d, M_BRICK, .99f, 0, .86f);
        m.bbox({0, -1, -.04f}, {w, 6.66f, .081f});
        m.st = metal;
        m.box({w / 2, 6.67f, .084f}, {w / 2, .087f, .18f});
        m.box({w / 2, 3.78f, .37f}, {w / 2, .087f, .41f});
        if (e == 3 || e == 1) {
          m.bbox({0, 4.95f, 0}, {w, 6.66f, .23f});
          strut(m, {w / 2, 4.88f, .66f}, {w / 2, 6.71f, .18f}, w, .12f, true);
          if (fine)
            for (float x = .2f; x < w; x += .42f)
              strut(m, {x, 4.88f, .72f}, {x, 6.71f, .24f}, .031f, .054f);
        }
        if (e == 3) sherwoodEntry(m, h, 88.19f, false, fine);
        if (e == 27) sherwoodEntry(m, h, 5.12f, false, fine);
      }
      for (size_t i = 0; i < p.front.size(); i++) {
        auto &f = p.front[i];
        if (f.edge != e) continue;
        const auto &s = h.shop[i];
        float x = f.x, a = f.width / 2;
        if (e == 5) {
          MB q = m;
          q.X = m.X * mTrans({0, 0, .21f});
          plazaWindow(q, h, &s, x, 2.16f, fine);
          continue;
        }
        bool high = f.width > 15, drug = e == 3 && high && x > 30;
        float z = high ? 1.12f : .85f, top = high ? (drug ? 7.69f : 6.61f) : 4.98f;
        unsigned tint = drug ? 0xe5e3d8 : e == 29 ? 0xc2b9a7 : f.panel;
        m.st = S(tint, M_PLAIN, .68f);
        m.bbox({x - a, 3.78f, .16f}, {x + a, top, z});
        m.st = metal;
        m.box({x, top, z - .32f}, {a, .051f, .41f});
        m.st = S(f.panel, M_PLAIN, .61f);
        if (high) m.box({x, 5.25f, z}, {std::min(a - .62f, 9.36f), 1.02f, .11f});
        shopName(m, f.name, f.trade == 'r' ? 3 : 0, x, high ? 5.25f : 4.36f,
                 z + .16f, std::min(f.width - (high ? 2 : .72f), 17.84f), high ? 1.19f : .728f, f.ink, .21f);
        float glassWidth = std::min(a - .26f, drug ? 5.4f : 8.3f);
        plazaWindow(m, h, &s, x, glassWidth, fine);
        if (!fine) continue;
        m.st = edge;
        for (float side : {-1.f, 1.f}) {
          m.box({x + side * (a - .09f), 1.62f, .207f}, {.085f, 2.17f, .168f});
          if (a - glassWidth < 2) continue;
          float c = x + side * (a + glassWidth) / 2, span = (a - glassWidth) / 2 - .34f;
          glassWall(m, c - span, c + span, .75f, 3.5f, .29f, 3, .75f, 2.75f, 3);
          m.st = edge;
          m.box({c, .73f, .262f}, {span, .069f, .086f});
          if (!drug) continue;
          m.st = S(side < 0 ? 0x34657b : 0x904557, M_PLAIN, .65f);
          m.box({c, 2.08f, .34f}, {2.12f, 1.17f, .018f});
          shopName(m, side < 0 ? "PHARMACY" : "BEAUTY", 3, c, 2.12f, .382f, 3.81f, .62f, 0xf6f2e8);
        }
      }
    });
  }
