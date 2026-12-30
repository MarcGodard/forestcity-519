  // The two departments share a floor and cash line. The arcade lobby cuts
  // into the far corner. A clear aisle leads from the hall to the tills.
  void masonStore(const Mall &p) {
    MB m = mb();
    m.X = p.along({411, 776}, {463, 828});
    float yaw = p.yaw + PI / 4;
    Finish blue = insideMall(0x264569), wine = insideMall(0x813641), white = insideMall(0xede9e3);
    Finish light = insideMall(0xfff8ed, .84f), oak = insideMall(0xb77f57, 0, 1), black = insideMall(0x373639);
    m.st = insideMall(0xddd1bd, .041f, .25f);
    m.bbox({-19.5f, 0, 8}, {50.7f, .012f, 47.4f});
    m.bbox({-19.5f, 0, 47.4f}, {23.4f, .012f, 66});
    m.st = insideMall(0xbe926e, 0, .94f);
    m.bbox({25, .012f, 8}, {50.7f, .015f, 47.4f});
    m.st = insideMall(0xeceae4, .034f, .48f);
    m.bbox({-19.6f, 4.17f, 8}, {51, 4.32f, 47.5f});
    m.bbox({-19.6f, 4.17f, 47.5f}, {23.6f, 4.32f, 66.6f});
    m.st = light;
    for (float x = -18; x < 51; x += 3.5f)
      for (float z = 10; z < (x < 23 ? 65 : 46); z += 4.2f) m.box({x, 4.154f, z}, {.116f, .022f, 1.32f});
    for (float z : {13.f, 30.f, 46.f}) {
      for (float x : {-15.f, 4.f, 24.f, 44.f}) {
        m.st = white;
        m.box({x, 2.09f, z}, {.34f, 2.09f, .34f});
        hold(m, {x - .34f, 0, z - .34f}, {x + .34f, 4.18f, z + .34f}, SF_BRICK);
        m.st = x < 24 ? blue : wine;
        m.box({x, 2.71f, z}, {.35f, .44f, .35f});
        m.st = black;
        m.box({x, .12f, z}, {.35f, .12f, .35f});
      }
    }
    auto board = [&](float x, float z, const char *name) {
      MB sign = m;
      for (int side : {0, 1}) {
        sign.X = m.X * mAt({x, 0, z}, side * PI);
        if (!side) {
          sign.st = x > 23 ? wine : blue;
          sign.box({0, 3.16f, 0}, {2.47f, .397f, .054f});
          sign.st = black;
          for (float a : {-2.f, 2.f}) sign.box({a, 3.86f, 0}, {.017f, .312f, .017f});
        }
        shopName(sign, name, 3, 0, 3.15f, .062f, 4.24f, .52f, 0xfff5e8, .19f);
      }
    };
    board(-7, 12, "FOOTWEAR");
    board(17, 12, "WOMEN");
    board(32, 12, "TALBOT HOME CO.");
    board(-7, 34, "MEN");
    board(17, 34, "ACTIVE");
    board(32, 34, "KITCHEN");
    board(-5, 55, "CHECKOUT");
    board(11, 55, "MALL");
    for (int i = 0; i < 11; i++) {
      float z = 11 + i * 3.48f;
      for (int j = 0; j < 12; j++) {
        float x = j < 6 ? -17.2f + j * 4.02f : 14.8f + (j - 6) * 3.46f;
        if (i == 5 || (i == 1 && j == 5) || (x > 24 && i < 6)) continue;
        int k = x > 24 ? PR_KITCHEN : i < 2 && j < 4 ? PR_SHOES : mallGoods('c', i + j);
        prop(k, xform(m.X, {x, 0, z}), yaw + (i % 3 ? PI / 2 : 0));
      }
    }
    for (float x : {37.f, 40.f, 43.f, 46.f, 49.f})
      for (float z : {33.f, 36.f, 39.f, 42.f}) prop(PR_STOCK, xform(m.X, {x, 0, z}), yaw);
    // Room settings with a reading lamp and side tables.
    for (int i = 0; i < 3; i++)
      for (int j = 0; j < 3; j++) {
        float x = 29.2f + j * 8.25f, z = 12.1f + i * 6.6f;
        m.st = insideMall((i + j) % 2 ? 0x896452 : 0x4f7572);
        m.box({x, .02f, z}, {2.76f, .004f, 2.06f});
        prop(PR_LOUNGE, xform(m.X, {x, 0, z - 1.22f}), yaw);
        prop(PR_LOUNGE, xform(m.X, {x - 1.75f, 0, z + .27f}), yaw - PI / 2);
        m.st = oak;
        m.box({x, .437f, z + .49f}, {.82f, .039f, .48f});
        hold(m, {x - .82f, 0, z}, {x + .82f, .48f, z + .98f}, SF_WOOD);
        for (float t : {-.68f, .68f}) m.box({x + t, .215f, z + .49f}, {.058f, .215f, .396f});
        m.st = black;
        m.cyl({x + 1.64f, 0, z - 1}, {x + 1.64f, 1.68f, z - 1}, .045f, .028f, 7);
        m.cyl({x + 1.64f, 0, z - 1}, {x + 1.64f, .07f, z - 1}, .23f, .22f, 8);
        m.st = insideMall(0xffdfaa, .47f);
        m.cyl({x + 1.64f, 1.39f, z - 1}, {x + 1.64f, 1.81f, z - 1}, .35f, .245f, 10);
      }
    for (float x = -17; x < 23; x += 3.3f) {
      if (x > -8 && x < -2) continue;
      for (float z : {49.f, 52.f}) prop(PR_FOLDED, xform(m.X, {x, 0, z}), yaw);
    }
    for (float z : {56.f, 59.f, 62.f, 65.f})
      for (float x : {14.f, 17.f, 20.f}) prop(z == 56 ? PR_SHOWCASE : PR_RACK, xform(m.X, {x, 0, z}), yaw);
    int number = 0;
    for (auto &t : p.counters) {
      if (!t.registerLane || t.hours != Mall::SHOP) continue;
      MB lane = mb();
      lane.X = mAt(t.p - vec3{0, p.base, 0}, yaw + PI);
      mallCounter(lane, shopLook(t.name, 'D'), 0, 0);
      lane.st = blue;
      lane.box({0, 2.54f, 0}, {.34f, .34f, .051f});
      char n[] = {char('1' + number++), 0};
      shopName(lane, n, 0, 0, 2.54f, .058f, .37f, .52f, 0xffffff, .42f);
      lane.st = black;
      lane.box({0, 3.51f, 0}, {.03f, .67f, .024f});
    }
  }
