  // From Westdell's views across the lot. The pack already has the grocery bands and three boards.
  void oxburyMarket(MB m, const TownHouse &h, const Town::Shop &s, float x, bool fine) {
    MB door = m;
    door.X = m.X * mTrans({0, 0, 1.18f});
    plazaWindow(door, h, &s, x, 5.07f, fine);
    m.st = S(0xc5c8cb, M_PLAIN, .65f);
    m.box({x, 4.27f, 1.34f}, {6.52f, .46f, .15f});
    m.box({x, 8.77f, 1.34f}, {6.52f, .34f, .15f});
    for (float dx : {-5.74f, 5.74f}) {
      m.st = S(0xb0b1ad, M_BRICK, .89f, 0, 1);
      m.box({x + dx, 4.34f, 1.24f}, {.68f, 4.3f, .26f});
    }
    if (!fine) return;
    for (float dx : {-5.85f, -2.09f, 2.09f, 5.85f}) {
      float u = x + dx, y = gTown.lift(xform(m.X, {u, 0, 3.53f})) - h.base;
      m.st = S(0xf0b82c, M_PLAIN, .59f);
      m.cyl({u, y - .11f, 3.53f}, {u, y + 1.13f, 3.53f}, .116f, .116f, 10);
      hold(m, {u-.12f, y, 3.41f}, {u+.12f, y+1.13f, 3.65f}, SF_METAL);
    }
    m.st = S(0x696a68, M_METAL, .46f);
    for (float u = 2; u < 47; u += 3.6f)
      m.box({u, 4.95f, .184f}, {.016f, 2.68f, .043f});
  }

  // The side of the entrance tower faces the pharmacy across the nick in the roof.
  void oxburyReturn(MB m, float w, bool fine) {
    m.st = S(0xdcddda, M_PLAIN, .76f);
    m.bbox({0, 0, 0}, {w, 7.7f, .14f});
    m.st = S(0x166947, M_PLAIN, .72f);
    m.bbox({.25f, 4.14f, .13f}, {w, 7.54f, .23f});
    m.st = S(0x029362, M_PLAIN, .62f);
    m.box({5.03f, 5.86f, .29f}, {3.84f, 1.49f, .11f});
    shopName(m, "MIDDLESEX FOODS", 3, 5.03f, 5.86f, .47f, 6.64f, 2.31f, 0xffdb50, .23f);
    glassWall(m, 1, 9.1f, .74f, 4.04f, .21f, 3, .74f, 3.3f, 5);
    if (!fine) return;
    for (int j = 0; j < 5; j++) {
      float x = 1.81f + j * 1.62f;
      m.st = S(j % 2 ? 0x206e53 : 0x4a3a63, M_PLAIN, .73f);
      m.box({x, 2.08f, .28f}, {.67f, .94f, .03f});
      shopName(m, j % 2 ? "FRESH" : "SAVE", 0, x, 2.66f, .34f, 1.12f, .28f, 0xfffdf0);
      shopName(m, j % 2 ? "3.00" : "2 FOR 5", 0, x, 1.99f, .34f, 1.15f, .61f, 0xffd760);
      m.st = S(0xb4b7b1, M_METAL, .54f);
      m.box({x-.81f, 2.37f, .27f}, {.044f, 1.68f, .061f});
    }
  }

  void oxburyGym(MB m, bool fine) {
    for (int i = 0; i < 2; i++) {
      float x = i ? 39.5f : 27.58f;
      m.st = S(0x41424c, M_PLAIN, .74f);
      m.box({x, 5.55f, .73f}, {5.92f, 1.99f, .31f});
      m.st = S(0x565465, M_PLAIN, .68f);
      m.box({x, 5.56f, 1.05f}, {5.53f, 1.57f, .061f});
      const char *word = i ? "fitness" : "medway";
      shopName(m, word, 10, x + .077f, 5.4f, 1.144f, 9.27f, 2.01f, 0x241933);
      shopName(m, word, 10, x, 5.49f, 1.21f, 9.27f, 2.01f, 0xd7619f, .27f);
      glassWall(m, x-5.67f, x+5.67f, .46f, 3.62f, .73f, 3, .46f, 3.16f, 7);
      if (!fine) continue;
      m.st = S(0x2f3239, M_PLAIN, .78f);
      for (int j = -3; j <= 4; j++) m.box({x + (j-.5f)*1.62f, 2.01f, .78f}, {.053f, 1.64f, .08f});
      m.box({x, 3.01f, .78f}, {5.72f, .047f, .08f});
      for (int j = 0; j < 2; j++) {
        float u = x - 4.82f + j * 1.62f;
        m.st = S(i ? 0x403357 : 0x256b88, M_PLAIN, .7f);
        m.box({u, 1.74f, .79f}, {.72f, 1.16f, .04f});
        shopName(m, j ? "24 HRS" : "JOIN", 0, u, 1.98f, .86f, 1.29f, .54f, 0xf9f2e5);
      }
    }
    disc(m, 49.73f, 5.79f, 1.62f, 1.24f, S(0xd1c5bc, M_PLAIN, .68f), 24);
    disc(m, 49.73f, 5.79f, 1.5f, 1.29f, S(0x272439, M_PLAIN, .7f), 24);
    shopName(m, "MF", 3, 49.73f, 5.79f, 1.34f, 2.12f, 1.27f, 0xffebe2, .21f);
  }

  void townOxbury(const TownHouse &h, const Plaza &p, bool fine) {
    townVolume(h, gTown.looks[h.look], fine);
    townWalls(h, [&](MB m, float w, int e, vec3, vec3) {
      if (e > 10 && e != 28) return;
      const Finish cap = S(0x303136, M_PLAIN, .69f), stone = S(0x88796e, M_BRICK, .95f, 0, 1);
      if (fine) plazaWalk(m, h, w, e == 10 ? 4.3f : e == 1 ? 3.75f : 3.09f);
      if (e == 9) return oxburyReturn(m, w, fine);
      if (e == 28) {
        m.st = S(0xc1bdb8, M_PLAIN, .79f);
        m.bbox({0, -2, 0}, {w, 6.85f, .13f});
        for (float x = 4; x < w; x += 3.2f)
          m.box({x, 2.41f, .145f}, {.036f, 4.39f, .04f});
        m.st = cap;
        m.box({w/2, 6.84f, .08f}, {w/2, .099f, .28f});
        for (float x : {8.f, 22.f, 41.f, 53.f}) {
          float y = gTown.lift(xform(m.X, {x, 0, 1})) - h.base;
          glassWall(m, x-4.18f, x+4.18f, y+.52f, y+3.38f, .22f, 3, y+.52f, 2.86f, 6);
        }
        return;
      }
      if (e == 1) {
        oxburyGym(m, fine);
        m.st = cap;
        m.box({w/2, 3.76f, .54f}, {w/2, .099f, .54f});
        m.box({w/2, 7.42f, .42f}, {w/2, .099f, .78f});
        for (float x : {22.35f, 33.54f, 45.57f, 53.84f, 76.68f, 101.87f}) {
          m.st = stone;
          m.box({x, 3.87f, .55f}, {.51f, 3.69f, .62f});
          m.st = cap;
          m.box({x, 7.56f, .55f}, {.59f, .12f, .72f});
        }
      }
      if (e == 0) {
        plazaWindow(m, h, nullptr, w/2, 2.73f, fine, true);
        m.st = S(0x797574, M_PLAIN, .73f);
        m.bbox({0, 3.67f, 0}, {w, 7.17f, .58f});
        shopName(m, "FOR LEASE", 0, w/2, 2.5f, .41f, 2.1f, .38f, 0xf6ede2);
      }
      for (size_t i = 0; i < p.front.size(); i++) {
        const auto &f = p.front[i];
        if (e != f.edge) continue;
        const auto &s = h.shop[i];
        float x = f.x, a = f.width / 2;
        if (e == 10) return oxburyMarket(m, h, s, x, fine);
        bool dollar = e == 1 && x == 66.24f, gym = e == 1 && x == 49.73f;
        float offset = e == 1 ? (gym ? .78f : .63f) : .08f;
        MB q = m;
        q.X = m.X * mTrans({0, 0, offset});
        plazaWindow(q, h, &s, x, a - .46f, fine);
        float z = e == 1 ? 1.16f : .83f;
        float top = gym || e == 8 || e == 3 ? 8.03f : e == 5 && x < 7 ? 6.32f : 7.46f;
        if (!dollar) {
          m.st = S(e == 3 || x > 76 ? 0x888589 : e == 2 ? 0x36383d : 0x585862, M_PLAIN, .75f);
          m.bbox({x-a, 3.74f, -.09f}, {x+a, top, z});
          if (fine) {
            m.st = S(0x44454a, M_PLAIN, .8f);
            for (float u = x-a+1.6f; u < x+a; u += 1.6f)
              m.box({u, (top+3.76f)/2, z}, {.012f, (top-3.76f)/2, .022f});
            m.box({x, top-.57f, z}, {a, .018f, .022f});
          }
        }
        m.st = cap;
        m.box({x, top, z/2}, {a+.051f, .105f, z/2+.159f});
        for (float side : {-1.f, 1.f}) {
          float u = x + side * (a-.18f);
          m.st = stone;
          m.box({u, 1.25f, z/2}, {.18f, 1.25f, z/2+.03f});
          m.st = cap;
          m.box({u, 3.13f, z/2}, {.18f, .65f, z/2+.03f});
          if (fine) hold(m, {u-.18f, 0, 0}, {u+.18f, 3.74f, z}, SF_BRICK, false);
        }
        if (dollar || gym) continue;
        float b = std::min(a-.57f, 5.36f), r = e == 5 && x < 7 ? .55f : e == 2 ? 1.06f : .82f;
        m.st = S(f.panel, M_PLAIN, .67f);
        m.box({x, 5.24f, z+.06f}, {b, r, .09f});
        shopName(m, f.name, e == 1 && x < 10 ? 3 : 0, x, 5.24f, z+.19f, 2*b-.41f, 2*r-.33f, f.ink, .21f);
        if (e == 8 || x > 86 || (e == 5 && x > 8 && x < 18))
          shopName(m, e == 8 ? "& MEDICAL CLINIC" : x > 86 ? "TESTS & HEARING AIDS" : "TAX OFFICE",
                   0, x, 4.13f, z+.11f, 2*b-.73f, .33f, 0xf5ece1, .14f);
      }
    });
  }
