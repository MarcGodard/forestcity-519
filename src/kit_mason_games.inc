  // The arcade's own corner door leads upstairs from the lot. From pictures
  // of the 2018 opening and the venue's event guide. Room sizes are estimates.
  void masonGames(const Mall &p) {
    MB m = mb();
    m.X = p.gamesFrame();
    float yaw = p.yaw + PI / 4;
    Finish black = insideMall(0x202027), iron = insideMall(0x373841), maple = insideMall(0x98633d, 0, 1);
    Finish red = insideMall(0xb63231), hot = insideMall(0xff5534, .66f), gold = insideMall(0xffbd66, .64f);
    auto block = [&](Finish f, vec3 a, vec3 b) {
      m.st = f;
      m.bbox(a, b);
      hold(m, a, b, SF_METAL);
    };
    auto board = [&](vec3 at, float width, float angle, const char *words, unsigned ink = 0xfff3c9) {
      MB b = m;
      b.X = m.X * mAt(at, angle);
      b.st = black;
      b.box({}, {width * .5f, .58f, .095f});
      b.st = hot;
      b.box({0, -.56f, .1f}, {width * .5f, .014f, .014f});
      shopName(b, words, 0, 0, .04f, .105f, width * .87f, .69f, ink, .49f);
    };
    if (!p.rise) {
      // Line the stair rather than burying it in the big store's stockroom.
      m.st = insideMall(0x554f50, 0, .25f);
      m.bbox({23.8f, 0, 47.91f}, {51.38f, .016f, 66.32f});
      block(black, {23.72f, 0, 47.85f}, {40.57f, 4.98f, 66.35f});
      m.st = maple;
      for (int j = 0; j < 72; j++) m.box({40.59f, 2.46f, 48.1f + j * .25f}, {.066f, 2.44f, .083f});
      m.st = hot;
      m.box({40.69f, .29f, 57}, {.022f, .026f, 8.85f});
      board({40.81f, 2.6f, 61}, 7.8f, -PI / 2, "PLAY UPSTAIRS");
      board({48, 4.23f, 59.71f}, 5.7f, 0, "HIGH SCORE");
      for (float x : {43.f, 50.64f}) {
        m.st = gold;
        m.box({x, 4.93f, 57}, {.051f, .046f, 8.81f});
      }
      for (float z : {50.f, 53.f, 56.f}) prop(PR_LOUNGE, xform(m.X, {41.45f, 0, z}), yaw - PI / 2);
      return;
    }

    // Keep the floor and the exposed services clear of the stairwell.
    m.st = insideMall(0x423e48, 0, .25f);
    m.bbox({-19.4f, 0, 8.1f}, {51, .013f, 48.83f}, 55);
    m.bbox({-19.4f, 0, 48.83f}, {46.15f, .013f, 66.42f}, 55);
    m.bbox({46.15f, 0, 60.2f}, {51, .013f, 66.42f}, 55);
    m.bbox({2, 0, 1.4f}, {17, .013f, 8.1f}, 55);
    m.st = insideMall(0x9f6d46, 0, .94f);
    m.bbox({24, .014f, 8.1f}, {51, .021f, 36}, 55);
    m.st = black;
    m.bbox({-19.4f, 5.13f, 8}, {51, 5.31f, 66.48f}, 8);
    m.bbox({2, 5.13f, 1.4f}, {17, 5.31f, 8}, 8);
    for (float x = -17; x < 51; x += 5) {
      m.st = iron;
      m.box({x, 4.88f, 37}, {.09f, .23f, 28.91f});
      m.box({x, 4.65f, 37}, {.17f, .025f, 28.91f});
      if (x < 1) continue;
      for (float z = 12; z < 66; z += 9) {
        if (x > 45 && z > 45) continue;
        m.st = black;
        m.cyl({x, 3.64f, z}, {x, 4.7f, z}, .019f, .019f, 5);
        m.cyl({x, 3.47f, z}, {x, 3.89f, z}, .369f, .083f, 10);
        m.st = gold;
        m.cyl({x, 3.45f, z}, {x, 3.48f, z}, .31f, .31f, 10);
      }
    }
    for (float z : {10.f, 32.f, 48.f, 64.f}) {
      m.st = iron;
      m.cyl({-19, 4.28f, z}, {51, 4.28f, z}, .29f, .29f, 10);
      for (int x = -17; x < 51; x += 5)
        m.cyl({float(x), 4.28f, z}, {x + .08f, 4.28f, z}, .31f, .31f, 10);
    }
    for (float x : {-19.36f, 50.95f}) {
      block(black, {x - .09f, 0, 8}, {x + .09f, 5.12f, 66.6f});
      m.st = hot;
      m.box({x, 3.42f, 37.3f}, {.119f, .04f, 29.28f});
    }
    block(iron, {-19.44f, 0, 66.3f}, {51, 5.1f, 66.47f});
    block(iron, {-19.44f, 0, 7.98f}, {1.7f, 5.1f, 8.16f});
    block(iron, {18, 0, 7.98f}, {51, 5.1f, 8.16f});
    board({10, 3.52f, 6}, 9, PI, "GAMES   /   GRILL");
    board({10, 3.52f, 6.21f}, 9, 0, "MASONVILLE PLACE");
    board({47.8f, 3.53f, 46.8f}, 5.6f, PI, "EXIT   /   LOT");
    board({47.8f, 3.53f, 47.01f}, 5.6f, 0, "HIGH SCORE");
    board({-8, 3.52f, 8.34f}, 11, 0, "ONE MORE TRY", 0x72ffdb);

    // Back to back banks. Race seats face the glowing road on the cabinet.
    const unsigned ink[] = {0xfe5041, 0x48d6ff, 0xffb631, 0x6eeb9b, 0xa677ff};
    const char *titles[] = {"REDLINE", "DROP IN", "RUSH 97", "ORBIT", "VOLT"};
    auto machine = [&](float x, float z, float turn, int kind, bool race) {
      MB c = m;
      c.X = m.X * mAt({x, 0, z}, turn);
      Finish neon = insideMall(ink[kind], .63f);
      c.st = black;
      c.bbox({-.59f, 0, -.47f}, {.59f, 2.21f, .37f});
      hold(c, {-.59f, 0, -.47f}, {.59f, 2.28f, .64f}, SF_METAL);
      c.st = insideMall(0x26253b);
      c.box({0, .76f, .46f}, {.56f, .12f, .23f});
      c.box({0, 2.16f, .37f}, {.63f, .19f, .16f});
      c.st = neon;
      c.box({0, 2.34f, .37f}, {.63f, .018f, .175f});
      c.box({0, .78f, .69f}, {.56f, .026f, .011f});
      c.st = insideMall(0x563e91, .13f);
      for (float t : {-.59f, .59f}) c.box({t, 1.22f, 0}, {.012f, .88f, .23f});
      shopName(c, titles[kind], 0, 0, 2.15f, .542f, 1.09f, .21f, 0xffffff, .44f);
      c.st = neon;
      for (float t : {-.555f, .555f}) c.box({t, 1, .39f}, {.024f, .96f, .026f});
      c.box({0, .24f, .38f}, {.425f, .041f, .02f});
      if (race) {
        c.st = insideMall(0x334668, 0, .855f);
        c.quadUV({-.51f, .95f, .38f}, {.51f, .95f, .38f}, {.51f, 1.86f, .38f}, {-.51f, 1.86f, .38f}, {0, 0, 1, 1});
        c.st = black;
        c.cyl({0, .89f, .52f}, {0, .98f, .74f}, .15f, .18f, 9);
        c.box({0, .12f, 1.17f}, {.41f, .119f, .59f});
        c.st = red;
        c.box({0, .36f, 1.31f}, {.32f, .13f, .37f});
        c.box({0, .78f, 1.62f}, {.306f, .47f, .082f});
        c.box({0, 1.32f, 1.62f}, {.21f, .123f, .086f});
        c.st = black;
        c.box({0, .764f, 1.533f}, {.218f, .37f, .033f});
        c.box({0, .76f, 1.71f}, {.245f, .371f, .033f});
        c.st = neon;
        for (float t : {-1.f, 1.f}) {
          c.box({t * .31f, .733f, 1.622f}, {.014f, .44f, .097f});
          c.box({t * .418f, .17f, 1.16f}, {.016f, .023f, .604f});
          strut(c, {t * .15f, .64f, 1.751f}, {0, .46f, 1.751f}, .046f, .044f);
        }
        shopName(c, titles[kind], 0, 0, .912f, 1.75f, .44f, .09f, 0xffd7ac, .31f);
        hold(c, {-.38f, 0, .68f}, {.38f, 1.26f, 1.73f}, SF_METAL);
      } else {
        c.st = insideMall(0x362356, .28f);
        c.quad({-.51f, .95f, .38f}, {.51f, .95f, .38f}, {.51f, 1.86f, .38f}, {-.51f, 1.86f, .38f});
        c.st = neon;
        for (int j = 0; j < 4; j++) {
          float h = .31f + .19f * sinf(j * 5 + kind);
          c.box({j * .23f - .34f, 1.07f + h * .5f, .39f}, {.085f, h * .5f, .009f}, 31);
        }
        c.box({-.24f, .98f, .56f}, {.046f, .115f, .046f});
        for (float t : {.12f, .26f}) c.box({t, .893f, .56f}, {.05f, .02f, .05f});
      }
    };
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 3; j++)
        for (int k = 0; k < 4; k++)
          for (int s : {0, 1}) {
            bool race = (i + j) % 3 == 0;
            float x = (j == 2 ? 18.f : -13.f + j * 11) + (k - 1.5f) * 1.32f;
            machine(x, 14 + i * 6.55f + (s ? -.48f : .48f), s * PI, race ? (i % 2 ? 2 : 0) : (k + j + i) % 5, race);
          }
    for (float z : {14.f, 21.f, 28.f, 35.f}) {
      block(iron, {4, 0, z - .56f}, {5.35f, 4.89f, z + .56f});
      board({5.5f, 2.91f, z}, 1.65f, -PI / 2, z == 14 ? "RELOAD" : "PLAY");
      for (float x : {6.37f, 13.62f})
        for (int j = -1; j <= 1; j++)
          machine(x, z + j * 1.31f, x < 10 ? -PI / 2 : PI / 2, (int(z) + j) % 5, false);
    }
    // Prize wheels face the main aisle. The stair approach stays open behind them.
    for (float x : {6.f, 14.f, 19.f}) {
      block(black, {x - 1.51f, 0, 38.7f}, {x + 1.51f, 3.36f, 39.47f});
      board({x, 3.36f, 39.39f}, 3.26f, 0, "BIG SPIN", 0x8bffed);
      for (int s : {-1, 1}) {
        float z = s == 1 ? 39.52f : 38.66f;
        vec3 hub{x, 1.61f, z};
        auto point = [&](int i, float radius) {
          return hub + vec3{cosf(i * PI / 12), sinf(i * PI / 12), 0} * radius;
        };
        for (int i = 0; i < 24; i++) {
          m.st = insideMall(ink[(i + int(x)) % 5], i % 2 ? .25f : .04f);
          m.quad(hub, point(i, 1.16f), point(i + s, 1.16f), hub);
          m.st = i % 3 ? insideMall(0x51e7ff, .55f) : gold;
          strut(m, point(i, 1.28f), point(i + 1, 1.28f), .062f, .062f);
        }
        m.st = gold;
        m.cyl(hub, hub + vec3{0, 0, s * .12f}, .21f, .18f, 10);
      }
    }
    // A long prize wall above the redemption counter.
    board({37, 3.77f, 65.81f}, 11, PI, "TRADE YOUR POINTS", 0xffd755);
    block(black, {28, 0, 65.51f}, {46, 3.17f, 66.27f});
    for (int i = 0; i < 4; i++) {
      float y = .71f + i * .62f;
      m.st = maple;
      m.box({37, y, 65.37f}, {9, .044f, .32f});
      m.st = gold;
      m.box({37, y, 65.04f}, {9, .022f, .013f});
      for (int k = 0; k < 32; k++) {
        float x = 28.34f + .56f * k;
        m.st = insideMall(ink[(i + (k / 3)) % 5]);
        if (i % 2) m.cyl({x, y + .05f, 65.27f}, {x, y + .47f, 65.27f}, .16f, .12f, 6);
        else m.box({x, y + .263f, 65.26f}, {.21f, .22f, .166f}, 32);
      }
    }
    for (float x : {31.f, 37.f, 43.f}) {
      block(maple, {x - 2.82f, 0, 62.96f}, {x + 2.82f, 1, 63.61f});
      m.st = iron;
      m.box({x, 1, 63.28f}, {2.88f, .05f, .38f});
      m.st = hot;
      m.box({x, .91f, 62.94f}, {2.8f, .028f, .027f});
    }

    // Open kitchen and counter overlooking the dining tables.
    board({36.5f, 3.53f, 13.74f}, 11.8f, 0, "THE PIN GRILL");
    for (int i = 0; i < 3; i++) {
      float x = 25 + i * 8.f;
      MB grill = m;
      grill.X = m.X * mTrans({x, 0, 13.56f});
      block(maple, {x + 1.2f, 0, 12.78f}, {x + 7.8f, .99f, 13.56f});
      block(iron, {x + 1.13f, .99f, 12.69f}, {x + 7.87f, 1.05f, 13.64f});
      mallKitchen(grill, shopLook("THE PIN GRILL", 'B'), 8, 1.2f, Mall::menu({'B', "THE PIN GRILL"}));
    }
    for (int i = 0; i < 6; i++)
      for (float z : {17.f, 21.f, 26.f, 30.f, 34.f}) {
        float x = 26.5f + i * 3.99f;
        prop(PR_DINING, xform(m.X, {x, 0, z}), yaw);
        m.st = maple;
        m.cyl({x, 2.36f, z}, {x, 2.66f, z}, .37f, .077f, 8);
        m.st = gold;
        m.cyl({x, 2.35f, z}, {x, 2.38f, z}, .31f, .31f, 8);
        m.st = black;
        m.box({x, 3.87f, z}, {.017f, 1.23f, .017f});
      }
    for (float x : {26.f, 32.f, 42.f, 48.f}) {
      block(maple, {x - 2.6f, 0, 36.3f}, {x + 2.6f, 1.26f, 36.67f});
      m.st = hot;
      m.box({x, 1.26f, 36.48f}, {2.64f, .034f, .23f});
      prop(PR_LOUNGE, xform(m.X, {x, 0, 37.41f}), yaw);
    }

    // Stage and side room at the far end.
    block(black, {-19.3f, 0, 39}, {1, 5.1f, 39.2f});
    for (auto e : {vec2{39, 42}, {45, 52}, {57, 66.37f}})
      block(iron, {.8f, 0, e.x}, {1, 5.12f, e.y});
    block(iron, {-19.3f, 0, 48}, {.85f, 5.1f, 48.2f});
    board({1.14f, 3.42f, 54.5f}, 6, -PI / 2, "LIVE ROOM");
    board({1.14f, 3.42f, 43.5f}, 5, -PI / 2, "LOUNGE");
    block(black, {-19.3f, 0, 49.11f}, {-14.65f, .43f, 65.31f});
    block(iron, {-14.65f, 0, 53}, {-14, .215f, 61.3f});
    m.st = insideMall(0x70314e);
    for (int j = 0; j < 33; j++) m.box({-18.87f, 2.72f, 49 + .5f * j}, {.19f, 2.37f, .203f});
    board({-18.42f, 2.71f, 57}, 9.7f, -PI / 2, "LIVE IN LONDON");
    for (float z : {50.75f, 63.5f}) {
      block(black, {-16.4f, .43f, z - .51f}, {-15.55f, 2.63f, z + .51f});
      m.st = iron;
      for (float y : {1.06f, 2.f}) m.cyl({-15.6f, y, z}, {-15.51f, y, z}, .4f, .39f, 10);
    }
    for (float x : {-15.f, -11.f, -7.f, -3.f}) {
      prop(PR_LOUNGE, xform(m.X, {x, 0, 40.13f}), yaw);
      prop(PR_DINING, xform(m.X, {x, 0, 45}), yaw);
      if (x > -14)
        for (float z : {51.f, 54.f, 60.f, 63.f}) prop(PR_DINING, xform(m.X, {x, 0, z}), yaw);
    }

    board({20, 3.36f, 66.1f}, 11.4f, PI, "BILLIARDS");
    for (float x : {7.f, 15.f, 23.f, 31.f, 39.f})
      for (float z : {51.f, 60.f}) {
        bool hockey = x == 39;
        Finish felt = hockey ? insideMall(0xc1eeee, .19f) : insideMall(0x176e62, .038f);
        block(black, {x - 1.5f, .54f, z - .84f}, {x + 1.5f, .83f, z + .84f});
        for (float s : {-1.f, 1.f}) {
          m.st = iron;
          m.box({x + s * 1.06f, .27f, z}, {.14f, .27f, .62f});
          m.box({x + s, 3.69f, z}, {.016f, 1.43f, .016f});
          m.st = hockey ? insideMall(0x33ddff, .43f) : maple;
          m.box({x, .86f, z + s * .779f}, {1.51f, .058f, .071f});
          m.box({x + s * 1.44f, .86f, z}, {.065f, .058f, .72f});
          m.st = hockey ? red : black;
          if (hockey) m.cyl({x + s, .85f, z}, {x + s, .96f, z}, .124f, .063f, 8);
          else
            for (float a : {-1.38f, 0.f, 1.38f}) m.cyl({x + a, .85f, z + s * .72f}, {x + a, .93f, z + s * .72f}, .085f, .08f, 8);
        }
        m.st = felt;
        m.box({x, .835f, z}, {1.4f, .012f, .717f});
        m.st = black;
        m.box({x, 2.41f, z}, {1.24f, .11f, .22f});
        m.st = gold;
        m.box({x, 2.299f, z}, {1.21f, .016f, .183f});
        if (hockey) continue;
        for (int j = 0; j < 7; j++) {
          m.st = insideMall(j ? ink[j % 5] : 0xffffff);
          m.cyl({x + 1.13f * sinf(x + 8 * j), .85f, z + .51f * cosf(z + 4 * j)},
                {x + 1.13f * sinf(x + 8 * j), .913f, z + .51f * cosf(z + 4 * j)}, .036f, .027f, 6);
        }
      }
  }
