  // From pictures: McCOR and Corpfin Capital. The office wall wraps the old
  // west anchor. The main entrance still has its high blue glass lantern.
  static Finish westBrick(int i, bool upper) {
    if (i >= 37 && i <= 44) return S(upper ? 0x42434b : 0xbdbbb5, M_PLAIN, .82f);
    if (i >= 45 || i == 0) return S(0x686565, M_PLAIN, .84f);
    return S(0xaa795f, M_BRICK, .99f, 0, .86f);
  }
  void westPorch(MB m, float a, bool fine) {
    const Finish post = S(0x406476, M_PLAIN, .47f), glass = S(0x39576a, M_PLAIN, .19f);
    float h = 12.42f, peak = h + 4.58f, front = 2.42f;
    glassWall(m, -a, a, 4.94f, h, front, 2, 4.94f, 3.71f, 7);
    m.st = S(0x507a90, M_CURTAIN, .37f, 0, .29f);
    m.quadUV({-a, h, front}, {a, h, front}, {0, peak, front}, {0, peak, front}, {0, 0, 9.6f, 3.9f});
    for (float side : {-a, a}) {
      m.st = glass;
      m.quad({side, 4.94f, 0}, {side, 4.94f, front}, {side, h, front}, {side, h, 0});
      m.quad({side, h, front}, {side, h, 0}, {0, peak, 0}, {0, peak, front});
      m.st = post;
      strut(m, {side, h, 0}, {0, peak, 0}, .19f, .19f);
      for (float z : {.04f, 1.23f}) m.box({side, 8.7f, z}, {.072f, 3.78f, .072f});
      strut(m, {side, h, front}, {0, peak, front}, .22f, .22f);
      m.box({side, h / 2, front}, {.16f, h / 2, .16f});
      if (fine) hold(m, {side - .16f, 0, front - .16f}, {side + .16f, h, front + .16f}, SF_METAL);
      for (float y : {3.18f, 4.98f, 8.72f, h}) m.box({side, y, front / 2}, {.16f, .093f, front / 2});
    }
    m.box({0, 4.94f, front / 2}, {a, .088f, front / 2});
    for (int i = -2; i <= 2; i++) {
      float top = peak - fabsf(i / 3.f) * (peak - h);
      m.box({a * i / 3, (top + 3.18f) / 2, front}, {.059f, (top - 3.18f) / 2, .097f});
    }
    for (float y : {3.18f, 4.98f, 8.72f, h}) m.box({0, y, front}, {a, .094f, .14f});
    m.box({0, 3.15f, 1.35f}, {a + .16f, .096f, 1.46f});
    glassWall(m, -a, a, 3.18f, 4.94f, front - .01f, 2, 3.18f, 1.76f, 9);
    m.st = S(0xffca60, M_GLOW, .42f, .63f);
    m.box({0, 3.05f, 1.45f}, {a - .19f, .032f, .87f});
    for (float x : {-a, a}) m.box({x, 1.58f, 1.29f}, {.054f, 1.53f, .098f});
    if (!fine) return;
    m.st = S(0xd7c9af, M_PAVER, .86f);
    m.box({0, -.084f, 3.64f}, {a + .28f, .096f, 3.65f});
    hold(m, {-a, -.2f, 0}, {a, .014f, 7.28f}, SF_CONCRETE, false);
    Rng bushes(37655);
    for (float x : {-a, a}) {
      float sx = x / a, tx = x + sx * .48f;
      m.st = S(0xab7264, M_PLAIN, .77f);
      m.cyl({tx, 0, front}, {tx, 6.19f, front}, .26f, .26f, 12);
      m.st = S(0xd5cebc, M_PLAIN, .31f);
      m.cyl({tx, 5.91f, front}, {tx, 12.65f, front}, .29f, .29f, 12);
      m.st = post;
      for (float y : {2.f, 6.08f, 11.3f, 12.47f}) m.cyl({tx, y, front}, {tx, y + .11f, front}, .33f, .33f, 12);
      hold(m, {tx - .27f, 0, front - .27f}, {tx + .27f, h, front + .27f}, SF_METAL);
      m.st = S(0xb16d46, M_PLAIN, .72f);
      m.cyl({x, 0, 3.64f}, {x, .72f, 3.64f}, .26f, .41f, 12);
      hold(m, {x - .38f, 0, 3.26f}, {x + .38f, .72f, 4.02f}, SF_BRICK);
      evergreen(xform(m.X, {x, .69f, 3.64f}), .48f, 1.06f, 0x43632e, .16f, bushes);
      m.st = S(0xae9f8a, M_STONE, .83f);
      m.cyl({x, 0, front}, {x, 1.14f, front}, .4f, .38f, 12);
      hold(m, {x - .39f, 0, front - .39f}, {x + .39f, 1.14f, front + .39f}, SF_BRICK);
      m.st = S(0xffdc87, M_GLOW, .45f, .49f);
      m.box({x, 2.01f, front + .172f}, {.097f, .67f, .027f});
    }
  }
  void westOutside(MB m, int i, float w, bool fine) {
    if ((i >= 23 && i <= 36 && i != 29) || i == 3) {
      m.st = S(0x865547, M_BRICK, .96f, 0, .86f);
      for (float y : {4.16f, 5.62f, 11.42f}) if (i != 3 || y > 5) m.box({w / 2, y, .04f}, {w / 2, .11f, .124f});
      if (fine && (i == 30 || i == 28)) {
        for (float x : {1.f, w / 2, w - 1}) {
          m.st = S(0x473f39, M_PLAIN, .57f);
          m.box({x, 10.82f, .31f}, {.16f, .24f, .17f});
          m.st = S(0xffdd7e, M_GLOW, .49f, .91f);
          m.box({x, 10.63f, .31f}, {.14f, .061f, .18f});
        }
      }
      if (i == 30 || i == 28 || i == 31 || i == 27) {
        glassWall(m, .28f, w - .28f, .96f, 3.89f, .067f, 2, .96f, 2.93f, i);
        m.st = S(0x865547, M_BRICK, .96f, 0, .86f);
        if (i == 31) {
          shopName(m, "WESTMOUNT", 0, w / 2, 9.14f, .093f, w * .93f, 1.14f, 0x4bbacf, .15f);
          m.st = S(0x865547, M_BRICK, .96f, 0, .86f);
        }
        for (float x : {.2f, w - .2f}) m.box({x, 5.6f, .14f}, {.18f, 5.6f, .17f});
      }
    }
    if (i == 0 || i == 44) {
      glassWall(m, .08f, w - .08f, 1, 4.62f, .086f, 2, 1, 3.62f, i);
      glassWall(m, .08f, w - .08f, 6.5f, 10.98f, .086f, 2, 6.5f, 4.48f, i);
    }
    if (i == 37 || i == 38) {
      glassWall(m, 2, w - 6, 6.23f, 8.11f, .083f, 1, 6.23f, 1.88f, i);
      m.st = S(0x30333b, M_PLAIN, .69f);
      for (float y = 8.22f; y < 12; y += .32f) m.box({w / 2, y, .02f}, {w / 2, .013f, .021f});
      m.box({w - 2.92f, 7.65f, .08f}, {2.92f, 4.52f, .097f});
      if (i == 37) {
        float x = w - 10;
        glassWall(m, x - 7, x + 7, .19f, 3.12f, .105f, 1, 0, 2.36f, i);
        m.st = S(0x282932, M_PLAIN, .71f);
        m.box({x - 4, 4.67f, .22f}, {13, 1.55f, .13f});
        if (fine) {
          m.st = S(0xc8c6c1, M_PLAIN, .38f);
          for (float dx : {-2.4f, -1.2f, 0.f, 1.2f, 2.4f}) m.box({x + dx, 1.36f, .18f}, {.058f, 1.32f, .057f});
          for (float y : {.18f, 2.63f}) m.box({x, y, .18f}, {2.45f, .068f, .058f});
        }
        m.st = S(0xffb121, M_PLAIN, .45f);
        m.box({x - 4, 3.18f, .78f}, {13, .25f, .95f});
        shopName(m, "WOODFIELD FITNESS", 13, x, 4.42f, .37f, 12, 1.39f, 0xffc125, .08f);
        shopName(m, "24/7", 0, x + 7.36f, 4.51f, .37f, 2.21f, .88f, 0xffffed);
        shopName(m, "ENTRANCE", 0, x, 3.19f, 1.75f, 3.34f, .28f, 0xffffff);
        if (!fine) return;
        m.st = S(0x43444b, M_PLAIN, .5f);
        for (float dx : {-6.8f, 6.8f}) {
          m.cyl({x + dx, 0, 1.32f}, {x + dx, 2.95f, 1.32f}, .26f, .26f, 10);
          hold(m, {x + dx - .26f, 0, 1.06f}, {x + dx + .26f, 3, 1.58f}, SF_METAL);
        }
      } else {
        float x = w * .52f;
        glassWall(m, x - 4, x + 4, .18f, 13.22f, .44f, 2, .24f, 2.95f, i);
        m.st = S(0xbdbdc2, M_PLAIN, .39f);
        for (float y : {3.12f, 13.62f}) m.box({x, y, .41f}, {4.11f, .061f, .42f});
        for (float dx : {-4.f, -2.9f, 0.f, 2.9f, 4.f}) {
          m.st = S(0xbdbdc2, M_PLAIN, .39f);
          m.box({x + dx, 8.36f, .45f}, {.154f, 5.24f, .12f});
          if (fabsf(dx) < 4) {
            m.st = S(0x343579, M_PLAIN, .39f);
            m.box({x + dx, 7.79f, .575f}, {.107f, 4.56f, .039f});
          }
        }
        m.st = S(0xe3e0db, M_PLAIN, .43f);
        for (float dx : {-4.f, -2.f, -1.f, 0.f, 1.f, 2.f, 4.f}) m.box({x + dx, 1.57f, .5f}, {.047f, 1.54f, .044f});
        m.box({x, 2.31f, .5f}, {4, .049f, .05f});
        m.box({x, .14f, .5f}, {4, .083f, .054f});
        for (float dx : {-.09f, .09f}) m.box({x + dx, 1.14f, .59f}, {.028f, .33f, .029f});
        for (float y : {10.85f, 11.5f, 12.48f}) {
          m.st = S(0x29313c, M_PLAIN, .56f);
          m.box({x, y, .66f}, {3.42f, .046f, .04f});
        }
        shopName(m, "WESTMOUNT", 0, x, 12.02f, .72f, 6.48f, .93f, 0xffffff);
        shopName(m, "COMMONS", 0, x, 11.12f, .72f, 3.99f, .53f, 0xffffff);
        shopName(m, "5", 0, x, 4.61f, .72f, 2, 1.36f, 0xffffff);
      }
    }
    // The large tenants have their own street fronts.
    auto sign = [&](float x, float a, unsigned colour, const char *name) {
      glassWall(m, x - a, x + a, .14f, 4.62f, .081f, 2, 0, 2.43f, i);
      m.st = S(colour, M_PLAIN, .66f);
      m.box({x, 6.15f, .13f}, {a + .44f, 1.53f, .26f});
      shopName(m, name, 0, x, 6.21f, .42f, a * 1.86f, 1.21f, 0xf7f0e8);
      if (!fine) return;
      m.st = S(colour, M_PLAIN, .66f);
      m.box({x, 4.66f, .94f}, {a + .44f, .16f, 1.09f});
      m.st = S(0xccc7b9, M_PLAIN, .36f);
      for (float dx : {-1.66f, 0.f, 1.66f}) m.box({x + dx, 1.21f, .118f}, {.046f, 1.21f, .074f});
      m.box({x, 2.42f, .118f}, {1.7f, .061f, .074f});
    };
    if (i == 43) sign(w / 2, 5.27f, 0x245641, "RIVERBEND REPTILE ZOO");
    if (i == 56) sign(w / 2, 10, 0x244068, "SILVER MAPLE CINEMAS");
    if (i == 20) {
      sign(w * .66f, 11, 0x1c513e, "GARDEN GATE SUPERMARKET");
      sign(w * .23f, 9, 0x232529, "MEDWAY THREADS");
    }
  }

  // The central coffee tables sit in the sun between the two rows of columns.
  void westHall(const Mall &p) {
    MB m = mb();
    m.X = p.X;
    const Finish limestone = insideMall(0xf1ede1), trim = insideMall(0x436465), brass = insideMall(0xb59261);
    const Finish light = insideMall(0xffdfae, .54f);
    float ceiling = p.rise ? 5.36f : p.roof - .91f;
    for (float side : {-1.f, 1.f}) {
      float z = 36 + 5.77f * side;
      for (float x : {-80.f, -67.f, -54.f, -41.f, -28.f, -15.f, -1.f, 12.f, 25.f, 38.f, 51.f, 64.f, 75.f}) {
        m.st = limestone;
        m.cyl({x, 0, z}, {x, ceiling, z}, .33f, .33f, 14);
        hold(m, {x - .32f, 0, z - .32f}, {x + .32f, ceiling, z + .32f}, SF_BRICK);
        m.st = insideMall(0xc9b59d);
        m.cyl({x, 0, z}, {x, .81f, z}, .346f, .346f, 14);
        m.st = brass;
        m.cyl({x, .806f, z}, {x, .84f, z}, .35f, .35f, 14);
        m.st = light;
        m.box({x, 3.39f, z - side * .335f}, {.075f, .431f, .054f});
      }
      m.st = limestone;
      m.box({-4, ceiling - .13f, z}, {81.95f, .13f, .69f});
      m.st = insideMall(0xa96c4e);
      m.box({-4, ceiling - .26f, z - .67f * side}, {81.94f, .029f, .046f});
      for (float x = -83; x < 78; x += 3.25f) {
        m.st = brass;
        m.box({x, ceiling - .26f, z}, {.315f, .029f, .205f});
        m.st = light;
        m.box({x, ceiling - .292f, z}, {.27f, .013f, .16f});
      }
      for (float dx : {0.f, .29f}) {
        m.st = trim;
        m.box({-4, .004f, z + side * dx}, {81.95f, .004f, .069f}, 55);
      }
      m.st = insideMall(0x81695f);
      for (float x = -84; x < 77; x += 2.44f)
        m.box({x, .004f, z - side * .55f}, {.119f, .004f, .119f}, 55);
    }
    if (p.rise) {
      for (float x : {-57.f, -29.f, 3.5f, 29.f, 55.f}) {
        mallPlants(m, x, 36, 1.41f);
        for (float s : {-1.f, 1.f}) prop(PR_LOUNGE, p.at({x, 36 + .79f * s}), p.yaw + (s < 0 ? PI : 0));
      }
      // The diagonal skylight looks straight down into the parking passage.
      for (auto &g : p.galleries) {
        if (g.kind != Mall::Gallery::VOID_ROOM) continue;
        MB well = mb();
        well.X = p.along(g.a, g.b);
        float a = len(g.b - g.a) / 2;
        well.st = limestone;
        for (float s : {-1.f, 1.f}) {
          well.box({a, 2.28f, s * g.half}, {a, 3.2f, .08f});
          well.box({a * (1 + s), 2.28f, 0}, {.08f, 3.2f, g.half});
        }
      }
      // Living wall at the office entrance.
      m.X = p.along({-86, 44}, {-86, 28});
      m.st = insideMall(0x355532);
      m.box({8, 2.24f, .124f}, {6.8f, 2.24f, .043f});
      Rng r(37655);
      for (int i = 0; i < 2300; i++) {
        float x = r.r(1.25f, 14.75f), y = r.r(.11f, 4.42f), z = r.r(.17f, .225f);
        float dx = r.r(-.17f, .17f);
        m.st = insideMall(i % 3 ? (sinf(x + y * .66f) > .2f ? 0x7c9835 : 0x4c7624) : 0x284c1e);
        m.quad({x, y, z}, {x + dx + .111f, y - .08f, z + .081f}, {x + dx, y - .258f, z + .13f}, {x + dx - .11f, y - .13f, z + .09f});
      }
      shopName(m, "WESTMOUNT", 0, 8, 2.98f, .41f, 6.9f, .91f, 0xfff6de, .184f);
      shopName(m, "COMMONS", 0, 8, 2.08f, .41f, 4.1f, .47f, 0xfff6de, .184f);
      mallPlants(m, 8, .66f, 6.86f);
      mallPoster(p, {78, 28}, {78, 44}, 3);
      mallAmenity(p, {-26, 33}, PI / 2, 2);
      return;
    }
    MB security = mb();
    security.X = mAt(p.at(p.staff.security), p.yaw);
    security.st = trim;
    security.box({0, .54f, -.84f}, {.64f, .54f, .085f});
    hold(security, {-.64f, 0, -.94f}, {.64f, 1.63f, -.74f}, SF_WOOD);
    mallHiring(security, {0, 1.29f, -.84f}, "SECURITY", "LOST AND FOUND");
    for (float x : {-10.1f, -2.56f, .13f})
      for (float z : {32.76f, 35.75f, 38.71f}) prop(PR_CAFE, p.at({x, z}), p.yaw + (x < -5 ? .14f : x < 0 ? -.21f : .27f));
    for (float x : {-10.3f, -2.4f}) {
      m.st = limestone;
      m.box({x, .24f, 41.77f}, {1.78f, .24f, .39f});
      hold(m, {x - 1.78f, 0, 41.38f}, {x + 1.78f, .52f, 42.16f}, SF_BRICK);
      m.st = trim;
      m.box({x, .21f, 41.77f}, {1.79f, .139f, .4f});
    }
    m.st = trim;
    for (float x : {-10.22f, -9.79f, -3.04f, -2.61f}) m.box({x, .005f, 60}, {.09f, .004f, 15.98f}, 55);
    for (float z : {42.28f, 42.84f, 43.4f}) m.box({-6.4f, .005f, z}, {2.13f, .004f, .134f}, 55);
    m.st = insideMall(0xae8a72);
    for (float x : {-9.08f, -3.72f})
      for (float z = 45; z < 76; z += 1.46f) m.box({x, .005f, z}, {.162f, .004f, .162f}, 55);
    for (float x : {-73.f, -47.f, 18.f, 48.f, 69.f}) {
      mallPlants(m, x, 36, 1.84f);
      for (float s : {-1.f, 1.f}) prop(PR_LOUNGE, p.at({x, 36 + .79f * s}), p.yaw + (s < 0 ? PI : 0));
    }
    mallPlants(m, -13.76f, 41.77f, .71f);
    mallPlants(m, -10.98f, 68.2f, .42f);
    mallAmenity(p, {-4, 52}, 0, 2);
    mallAmenity(p, {-16.7f, 25}, 0, 2);
    mallAmenity(p, {-8.72f, 30.2f}, 0, 0);
    mallAmenity(p, {3.71f, 40.6f}, PI, 0);
    for (auto &a : p.machines) mallAmenity(p, a.at, a.angle, 1);
    mallPoster(p, {-11.6f, 51}, {-11.6f, 44}, 2);
    mallPoster(p, {-1.2f, 44}, {-1.2f, 51}, 0);
    mallPoster(p, {-18, 20}, {9.5f, 3.5f}, 2);
    mallPoster(p, {19.5f, 10}, {-8, 26}, 3);
    for (float x : {-69.f, 45.f}) {
      mallAmenity(p, {x, 39.31f}, PI, 0);
      mallAmenity(p, {x + 3.2f, 32.23f}, 0, 2);
    }
    prop(PR_KIOSK, p.at({7, 36}), p.yaw);
    masonGuide(p, {-6.4f, 71}, 0, "SHOPS   /   OFFICES", "VISCOUNT ROAD");
    masonGuide(p, {-12, 23}, 0, "NORTH PARKING", "WESTMOUNT");
  }
