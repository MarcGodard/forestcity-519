  // Receiving opens onto the loading court, behind the shops at Centre Court.
  void masonService(const Mall &p) {
    MB m = mb();
    Finish trim = insideMall(0x354041), blue = insideMall(0x23556c, .08f, .63f);
    Finish stripe = insideMall(0xf2c04b, .04f, .63f), tube = insideMall(0xf2fffb, .69f, .63f);
    auto lane = [&](vec2 a, vec2 b, float width) {
      m.X = p.along(a, b);
      float w = len(b - a) * p.scale;
      m.st = insideMall(0x7d807e, .01f, .63f);
      m.box({w/2, .009f, 0}, {w/2, .009f, width});
      for (float side : {-1.f, 1.f}) {
        m.st = stripe;
        m.box({w/2, .021f, side * 1.29f}, {w/2, .003f, .046f});
        m.st = insideMall(side > 0 ? 0x973f34 : 0x697475);
        m.cyl({0, 4.39f, side}, {w, 4.39f, side}, .092f, .092f, 8);
      }
      for (float x = 2; x < w; x += 5) {
        m.st = trim;
        m.box({x, 4.18f, 0}, {.05f, .06f, 1.54f});
        m.box({x, 4.53f, 0}, {.023f, .48f, .041f});
        m.st = tube;
        m.box({x, 4.07f, 0}, {.083f, .051f, .74f});
      }
    };
    lane({401, 555.5f}, {497, 555.5f}, 1.63f);
    lane({504.5f, 561}, {504.5f, 511}, 2.28f);
    // Stockroom doors and a steel rub rail along the cart route.
    m.X = p.along({400, 550}, {497, 550});
    m.st = trim;
    m.box({15, .85f, .136f}, {15, .072f, .034f});
    for (float x : {9.1f, 15.8f, 24.7f}) {
      m.st = trim;
      m.box({x, 1.21f, .135f}, {.82f, 1.21f, .06f});
      m.st = insideMall(0x718385);
      m.box({x, 1.17f, .21f}, {.756f, 1.17f, .025f});
      m.st = insideMall(0xbec5c0);
      m.box({x, .24f, .24f}, {.74f, .218f, .014f});
      m.box({x + .52f, 1.04f, .276f}, {.138f, .023f, .045f});
      m.st = trim;
      m.box({x, 1.67f, .24f}, {.24f, .297f, .019f});
    }
    m.st = insideMall(0x9f7355);
    m.box({3.71f, 1.62f, .17f}, {1.34f, .62f, .067f});
    for (float x : {2.85f, 4.57f}) {
      m.st = insideMall(0xf0e8d8);
      m.box({x, 1.63f, .24f}, {.21f, .29f, .01f});
      m.st = trim;
      for (int j = 0; j < 6; j++) m.box({x, 1.82f - j*.069f, .256f}, {.144f, j ? .007f : .026f, .005f});
    }
    mallHiring(m, {3.71f, 1.63f, .24f}, "RECEIVING", "PLUS NIGHT CLEANING", true);
    m.st = blue;
    m.box({3.71f, 2.97f, .15f}, {1.86f, .31f, .063f});
    shopName(m, "CENTRE COURT   RIGHT", 0, 3.71f, 2.97f, .224f, 3.28f, .258f, 0xfff5dc, .28f);
    m.X = mAt(p.at({504.5f, 511}), p.yaw + PI);
    m.st = blue;
    m.box({0, 3.96f, 0}, {2.31f, 1.04f, .145f});
    m.st = trim;
    m.box({0, 3.52f, .147f}, {1.92f, .384f, .044f});
    shopName(m, "RECEIVING   /   DOCK  1", 0, 0, 3.52f, .204f, 3.45f, .277f, 0xfdf6df, .24f);
    m.X = mAt(p.at({504.5f, 554}), p.yaw + PI);
    m.st = blue;
    m.box({0, 3.36f, 0}, {1.47f, .31f, .057f});
    shopName(m, "DOCK  1    RIGHT", 0, 0, 3.36f, .067f, 2.67f, .251f, 0xfdf6df, .28f);
    for (vec2 q : {vec2{403, 568}, {403, 573}, {492, 558}})
      mallPallet(p, q, q.x * .027f);

    // The stair is visible from the roll-up door, even on night shift.
    m.X = p.along({421, 568}, {455, 568});
    m.st = blue;
    m.box({0, 3.63f, 0}, {.102f, .35f, 1.86f});
    MB entrance = on(m.X, {}, {-1, 0, 0});
    shopName(entrance, "ROOF ACCESS", 0, 0, 3.63f, .12f, 2.77f, .27f, 0xfff5dc, .32f);
    for (float side : {-1.f, 1.f}) {
      m.st = trim;
      m.box({0, 1.62f, side * 1.73f}, {.104f, 1.64f, .116f});
      m.st = stripe;
      m.box({-.11f, 1.01f, side * 1.73f}, {.019f, .94f, .091f});
      m.st = tube;
      for (float t : {.18f, .52f, .86f}) m.box({34 * p.scale * t, 2.61f + p.roof * t, side * 1.733f}, {.65f, .077f, .06f});
    }

    // Guest Services by the foot of the dining escalators.
    m.X = mAt(p.at(p.desk), p.yaw + PI / 4);
    m.st = insideMall(0xbe875b, 0, 1);
    m.box({0, .51f, 1.04f}, {1.95f, .51f, .42f});
    hold(m, {-1.95f, 0, .62f}, {1.95f, 1.06f, 1.46f}, SF_WOOD);
    m.st = trim;
    m.box({0, .13f, 1.46f}, {1.95f, .13f, .02f});
    for (int i = -15; i <= 15; i++) m.box({.124f*i, .63f, 1.46f}, {.009f, .37f, .009f});
    m.st = insideMall(0xf8f1df, .04f);
    m.box({0, 1.045f, 1.04f}, {2.01f, .044f, .47f});
    m.box({0, .66f, 1.49f}, {1.58f, .268f, .026f});
    shopName(m, "GUEST SERVICES", 3, 0, .66f, 1.53f, 2.86f, .29f, 0x302e2b);
    mallHiring(m, {-1.14f, 1.42f, 1.22f}, "SECURITY", "APPLY HERE");
    m.st = trim;
    m.box({.61f, 1.33f, .98f}, {.33f, .24f, .042f});
  }
