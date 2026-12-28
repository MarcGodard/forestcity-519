  // From pictures: McCOR and Corpfin Capital. The office wall wraps the old
  // west anchor. The main entrance still has its high blue glass lantern.
  static Finish westBrick(int i, bool upper) {
    if (i >= 37 && i <= 44) return S(upper ? 0x42434b : 0xbdbbb5, M_PLAIN, .82f);
    if (i >= 45 || i == 0) return S(0x686565, M_PLAIN, .84f);
    return S(0xad7863, M_BRICK, .99f, 0, .86f);
  }
  void westPorch(MB m, float a, bool fine) {
    const Finish post = S(0x406476, M_PLAIN, .47f), glass = S(0x39576a, M_PLAIN, .19f);
    float h = 12.42f, peak = h + 4.58f, front = 2.42f;
    glassWall(m, -a, a, 4.94f, h, front, 2, 4.94f, 3.71f, 7);
    m.st = glass;
    m.quad({-a, h, front}, {a, h, front}, {0, peak, front}, {0, peak, front});
    for (float side : {-a, a}) {
      m.st = glass;
      m.quad({side, 4.94f, 0}, {side, 4.94f, front}, {side, h, front}, {side, h, 0});
      m.quad({side, h, front}, {side, h, 0}, {0, peak, 0}, {0, peak, front});
      m.st = post;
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
    shopName(m, "WESTMOUNT", 3, 0, 4.08f, front + .14f, 6.98f, .82f, 0x88e8ed, .12f);
    if (!fine) return;
    m.st = S(0xd7c9af, M_PAVER, .86f);
    m.box({0, -.084f, 3.64f}, {a + .28f, .096f, 3.65f});
    hold(m, {-a, -.2f, 0}, {a, .014f, 7.28f}, SF_CONCRETE, false);
    for (float x : {-a, a}) {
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
      if (i == 30 || i == 28 || i == 31 || i == 27) {
        glassWall(m, .28f, w - .28f, .96f, 3.89f, .067f, 2, .96f, 2.93f, i);
        m.st = S(0x865547, M_BRICK, .96f, 0, .86f);
        if (i == 31) shopName(m, "WESTMOUNT", 3, w / 2, 9.14f, .093f, w * .93f, .79f, 0x4bbacf, .13f);
        for (float x : {.2f, w - .2f}) m.box({x, 5.6f, .14f}, {.18f, 5.6f, .17f});
      }
    }
    if (i == 38) {
      glassWall(m, 2, w - 2, 7.21f, 8.92f, .07f, 1, 7.21f, 1.71f, i);
      float x = w * .51f;
      glassWall(m, x - 9, x + 9, .28f, 3.36f, .11f, 1, 0, 3.36f, i);
      m.st = S(0x28272b, M_PLAIN, .69f);
      m.box({x, 4.78f, .16f}, {10, 1.5f, .22f});
      m.st = S(0xffb121, M_PLAIN, .45f);
      m.box({x, 3.36f, .57f}, {10, .14f, .61f});
      shopName(m, "WOODFIELD FITNESS", 0, x, 4.88f, .39f, 15, 1.1f, 0xffc125, .08f);
      x = w * .25f;
      glassWall(m, x - 4, x + 4, .2f, 12.36f, .24f, 2, 0, 3.1f, i);
      shopName(m, "WESTMOUNT", 0, x, 10.75f, .38f, 6.4f, .85f, 0xffffff);
      shopName(m, "COMMONS", 0, x, 9.7f, .38f, 4.5f, .61f, 0xffffff);
      shopName(m, "5", 0, x, 4.82f, .38f, 2, 1.29f, 0xffffff);
      m.st = S(0x636674, M_PLAIN, .47f);
      for (float dx : {-4.f, -2.9f, 2.9f, 4.f}) m.box({x + dx, 6.2f, .22f}, {.096f, 6.21f, .12f});
    }
    if (i == 20 || i == 56 || i == 22) {
      if (w < 24) return;
      float x = w * .5f;
      glassWall(m, x - 10, x + 10, .94f, 4.71f, .081f, 2, 0, 4.71f, i);
      m.st = S(i == 56 ? 0x244068 : i == 20 ? 0x1c513e : 0x232529, M_PLAIN, .66f);
      m.box({x, 6.21f, .13f}, {11, 1.5f, .26f});
      shopName(m, i == 56 ? "SILVER MAPLE CINEMAS" : i == 20 ? "Superking Supermarket" : "MEDWAY THREADS", 0, x, 6.21f, .42f, 18.8f, 1.21f, 0xf7f0e8);
      if (fine) m.box({x, 4.78f, .94f}, {11, .16f, 1.09f});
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
    for (float x : {-10.1f, -2.56f, .13f})
      for (float z : {32.76f, 35.75f, 38.71f}) prop(PR_DINING, p.at({x, z}), p.yaw + .14f);
    for (float x : {-10.3f, -2.4f}) {
      m.st = limestone;
      m.box({x, .24f, 41.77f}, {1.78f, .24f, .39f});
      hold(m, {x - 1.78f, 0, 41.38f}, {x + 1.78f, .52f, 42.16f}, SF_BRICK);
      m.st = trim;
      m.box({x, .21f, 41.77f}, {1.79f, .139f, .4f});
    }
    m.st = trim;
    for (float x : {-10.22f, -9.79f, -3.04f, -2.61f}) m.box({x, .005f, 60}, {.09f, .004f, 15.98f}, 55);
    for (float z : {46.f, 46.5f, 47.f, 47.5f}) m.box({-6.4f, .005f, z}, {3.21f, .004f, .134f}, 55);
    for (float x : {-73.f, -47.f, 18.f, 48.f, 69.f}) {
      mallPlants(m, x, 36, 1.84f);
      for (float s : {-1.f, 1.f}) prop(PR_LOUNGE, p.at({x, 36 + .79f * s}), p.yaw + (s < 0 ? PI : 0));
    }
    mallPlants(m, -13.76f, 41.77f, .71f);
    mallPlants(m, -10.98f, 68.2f, .42f);
    mallAmenity(p, {-4, 52}, 0, 2);
    mallAmenity(p, {-16.7f, 23}, 0, 2);
    mallAmenity(p, {-8.72f, 30.2f}, 0, 0);
    mallAmenity(p, {3.71f, 40.6f}, PI, 0);
    for (auto &a : p.machines) mallAmenity(p, a.at, a.angle, 1);
    mallPoster(p, {-11.6f, 51}, {-11.6f, 44}, 2);
    mallPoster(p, {-1.2f, 44}, {-1.2f, 51}, 0);
    mallPoster(p, {-18, 16}, {2, 4}, 2);
    mallPoster(p, {12, 9}, {-8, 21}, 3);
    prop(PR_KIOSK, p.at({7, 36}), p.yaw);
    masonGuide(p, {-6.4f, 71}, 0, "SHOPS   /   OFFICES", "VISCOUNT ROAD");
    masonGuide(p, {-13, 24}, 0, "NORTH PARKING", "WESTMOUNT");
  }
