  // The 2017 plans called for recliners in all twelve rooms. Keep a
  // level aisle down to the front, with the stepped aisle opposite it.
  void masonScreen(MB m, const Mall::Screen &s, int number) {
    m.X = s.frame(m.X);
    float w = (s.right - s.left) / 2, depth = s.depth();
    bool wide = s.giant();
    Finish night = insideMall(0x1e1c28), velvet = insideMall(0x6d2337), ash = insideMall(0x343243);
    Finish edge = insideMall(0xffb871, .47f), vinyl = insideMall(0x292737), trim = insideMall(0x16161c);
    auto wall = [&](vec3 a, vec3 b) {
      m.st = night;
      m.bbox(a, b);
      hold(m, a, b, SF_BRICK, false);
    };
    wall({-w, 0, -depth}, {w, 10, .16f - depth});
    wall({-w, 0, -depth + .16f}, {.16f - w, 10, 0});
    wall({w - .16f, 0, -depth + .16f}, {w, 10, 0});
    wall({2.03f - w, 0, -.21f}, {w - .16f, 10, 0});
    wall({.16f - w, 2.56f, -.21f}, {2.03f - w, 10, 0});
    m.st = ash;
    m.bbox({-w, 0, .16f - depth}, {w, .017f, -.1f}, 55);
    m.st = night;
    m.bbox({-w, 9.8f, -depth}, {w, 10, 0});
    // Projection and acoustic panels.
    float b = s.halfWidth(), h = s.height(), z = .57f - depth;
    m.st = trim;
    m.box({0, 1.41f + h * .5f, z - .12f}, {b + .24f, h * .5f + .23f, .11f});
    m.st = insideMall(0x10ffff + ((number * 19) << 16), 0, .89f);
    m.quadUV({-b, 1.41f, z}, {b, 1.41f, z}, {b, 1.41f + h, z}, {-b, 1.41f + h, z}, {0, 0, 1, 1});
    for (float side : {-1.f, 1.f}) {
      float x = (w - .207f) * side;
      for (float f = -1.61f; f > 1 - depth; f -= 2.59f) {
        m.st = velvet;
        m.box({x, 3.77f, f}, {.045f, 3.69f, 1.22f});
        m.st = edge;
        m.box({x - side * .055f, 1.27f, f}, {.023f, .052f, .167f});
        m.st = trim;
        m.box({x - side * .11f, 4.52f, f}, {.17f, .355f, .24f});
      }
    }
    m.st = trim;
    m.box({0, 6.2f, -.24f}, {.78f, .38f, .11f});
    m.st = insideMall(0xbddeff, .98f);
    m.box({0, 6.2f, -.37f}, {.16f, .11f, .021f});
    MB back = m;
    back.X = m.X * mAt({}, PI);
    shopName(back, "EXIT", 0, w - 1.1f, 2.83f, .226f, .87f, .26f, 0x75ffb3, .76f);
    m.st = velvet;
    m.box({1.09f - w, 3.51f, .07f}, {.94f, .88f, .091f});
    std::string no = std::to_string(number);
    shopName(m, no.c_str(), 0, 1.09f - w, 3.51f, .175f, 1.05f, 1.22f, 0xffdc8c, .57f);
    shopName(m, wide ? "GIANT SCREEN" : "RECLINERS", 0, .94f, 2.61f, .019f, w * .91f, .34f, 0xd7ebff, .34f);
    m.st = edge;
    m.box({1.09f - w, 2.57f, .02f}, {.96f, .027f, .065f});
    for (int j = 0; j < s.rows(); j++) {
      vec3 seat = s.chair(0, j);
      float y = seat.y, t = seat.z, half = s.seats() * .495f;
      if (y > 0) {
        m.st = ash;
        m.bbox({-half, .01f, t - 1.06f}, {half, y, t + .7f});
        hold(m, {-half, 0, t - 1.06f}, {half, y, t + .7f}, SF_WOOD);
        for (int k = 0; k < 2; k++) {
          float a = y - k * .15f, d = t - .18f - k * .88f;
          m.st = ash;
          m.bbox({half, .01f, d}, {w - .23f, a, d + .88f});
          hold(m, {half, 0, d}, {w - .23f, a, d + .88f}, SF_WOOD);
          m.st = edge;
          m.box({half + .159f, a, d}, {.145f, .009f, .015f});
        }
      }
      hold(m, {-half, y, t - .36f}, {half, y + 1.12f, t + .42f}, SF_WOOD);
      for (int i = 0; i < s.seats(); i++) {
        float x = s.chair(i, j).x;
        m.st = vinyl;
        m.box({x, y + .26f, t}, {.48f, .214f, .39f}, 4);
        m.st = wide ? velvet : insideMall(0x514557);
        m.box({x, y + .756f, t + .28f}, {.384f, .35f, .128f}, 4);
        m.st = vinyl;
        m.box({x, y + 1.081f, t + .254f}, {.35f, .14f, .151f}, 4);
        m.st = trim;
        m.box({x + .398f, y + .556f, t - .063f}, {.079f, .123f, .34f}, 4);
        m.st = ash;
        m.box({x + .398f, y + .683f, t - .28f}, {.052f, .005f, .052f}, 55);
      }
    }
  }

  // The older multiplex opens into the east lot and the entrance 3 corridor.
  void masonCinema(const Mall &p) {
    MB m = mb();
    m.X = p.cinemaFrame();
    Finish blue = insideMall(0x192442), red = insideMall(0xa72439), steel = insideMall(0xb2acaa);
    Finish black = insideMall(0x171a24), light = insideMall(0xffc550, .65f), white = insideMall(0xffeed2, .45f);
    auto block = [&](Finish f, vec3 a, vec3 b) {
      m.st = f;
      m.bbox(a, b);
      hold(m, a, b, SF_BRICK, false);
    };
    int n = 0;
    for (auto &s : p.screens) masonScreen(m, s, ++n);
    block(blue, {-49, 0, -50}, {-48.74f, 9.94f, -45});
    block(blue, {15.74f, 0, -50}, {16, 9.94f, -45});
    block(blue, {-6, 0, -45}, {-5.8f, 10, -30.5f});
    block(blue, {-1.2f, 0, -45}, {-1, 10, -30.5f});
    block(blue, {-12.66f, 0, -30.71f}, {-12.38f, 5, 0});
    block(blue, {-12.48f, 0, -30.57f}, {-6, 5, -30.34f});
    block(blue, {-1, 0, -30.57f}, {10.51f, 5, -30.34f});
    block(blue, {10.21f, 0, -30.45f}, {10.5f, 5, -24.24f});
    block(blue, {10.21f, 0, -14.62f}, {10.47f, 5, -.01f});
    block(blue, {10.46f, 0, -.37f}, {12.69f, 4, -.03f});
    m.st = insideMall(0x562639, 0, .25f);
    m.bbox({-49, 0, -50}, {16, .021f, -45}, 55);
    m.bbox({-6, 0, -45}, {-1, .021f, -30.44f}, 55);
    m.st = insideMall(0x52404b, 0, .16f);
    m.bbox({-12.51f, 0, -30.44f}, {10.34f, .021f, -.11f}, 55);
    m.st = black;
    m.bbox({-49, 4.78f, -50}, {16, 5, -45});
    m.bbox({-6, 4.78f, -45}, {-1, 5, -30.44f});
    m.bbox({-12.51f, 4.78f, -30.44f}, {10.34f, 4.98f, -.42f});
    m.st = light;
    for (float z : {-49.6f, -45.4f}) m.box({-16.5f, 4.68f, z}, {32.43f, .057f, .046f});
    for (float x : {-5.51f, -1.49f}) m.box({x, 4.68f, -37.75f}, {.046f, .057f, 7.25f});
    for (float x : {-8.f, -3.5f, 1.f, 5.5f})
      for (float z = -3; z >= -28; z -= 4.1f) {
        m.st = blue;
        m.cyl({x, 4.52f, z}, {x, 4.83f, z}, 1.78f, 1.78f, 16);
        m.st = light;
        m.cyl({x, 4.55f, z}, {x, 4.64f, z}, 1.81f, 1.81f, 16);
        m.st = white;
        m.cyl({x, 4.48f, z}, {x, 4.52f, z}, .29f, .29f, 9);
      }
    m.st = blue;
    m.box({-3.5f, 3.67f, -30.39f}, {2.53f, 1.11f, .13f});
    shopName(m, "SCREENS   1   TO   12", 0, -3.5f, 3.43f, -30.24f, 4.68f, .39f, 0xffd476, .55f);
    shopName(m, "SILVER MAPLE", 0, 4.52f, 3.28f, -30.31f, 9.59f, 1.16f, 0xf3f6ff, .52f);
    m.st = red;
    m.box({4.5f, 2.39f, -30.23f}, {5.57f, .091f, .095f});
    for (float x : {1.f, 3.3f, 5.6f, 7.9f}) prop(PR_LOUNGE, xform(m.X, {x, 0, -29.44f}), p.yaw + PI / 4);
    // Ticket machines and one-sheets facing the mall.
    for (float x : {4.9f, 6.29f, 7.68f, 9.07f}) {
      block(blue, {x - .49f, 0, -8.5f}, {x + .49f, 1.86f, -7.84f});
      m.st = steel;
      m.box({x, 1.32f, -7.81f}, {.448f, .397f, .063f});
      m.st = insideMall(0x225b9d, .43f);
      m.box({x, 1.36f, -7.739f}, {.397f, .314f, .023f});
      shopName(m, "TICKETS", 0, x, 1.45f, -7.71f, .72f, .145f, 0xffffff, .39f);
      m.st = white;
      m.box({x, 1.21f, -7.698f}, {.17f, .046f, .015f});
      m.st = black;
      m.box({x, .85f, -7.79f}, {.28f, .036f, .08f});
    }
    for (float side : {1.f, -1.f}) {
      MB b = m;
      b.X = m.X * mAt({side > 0 ? -12.19f : 10.04f, 0, -4.82f}, -side * PI / 2);
      const char *titles[] = {"THE SOUND", "AFTER FIVE", "NORTHBOUND"};
      for (int i = 0; i < 3; i++) {
        float x = (i - 1) * 2.34f;
        b.st = white;
        b.box({x, 1.93f, 0}, {.94f, 1.39f, .043f});
        b.st = i == 1 ? red : blue;
        b.box({x, 1.93f, .04f}, {.88f, 1.33f, .025f});
        disc(b, x, 2.27f, .62f, .07f, i == 2 ? white : light);
        b.st = black;
        for (int j = -5; j <= 5; j++) {
          float h = .52f + .29f * sinf(j * 1.71f + i);
          b.box({x + j * .15f, 1.41f + h * .5f, .08f}, {.074f, h * .5f, .012f});
        }
        shopName(b, titles[i], 0, x, 1.19f, .09f, 1.61f, .25f, 0xfff2d2, .49f);
      }
    }
    // Popcorn bins along the back bar, four sales lanes and illuminated menus.
    MB b = m;
    b.X = m.X * mAt({-8, 0, -18}, -PI / 2);
    auto counter = [&](float z, Finish f) {
      b.st = f;
      b.box({0, .52f, z}, {8, .52f, .48f});
      hold(b, {-8, 0, z - .48f}, {8, 1.07f, z + .48f}, SF_WOOD);
      b.st = steel;
      b.box({0, 1.04f, z}, {8.04f, .037f, .5f});
    };
    counter(0, red);
    counter(-3.72f, black);
    b.st = light;
    b.box({0, .83f, .49f}, {7.97f, .046f, .017f});
    b.box({0, .09f, .49f}, {7.97f, .029f, .017f});
    b.st = red;
    b.box({0, 3.85f, -2.29f}, {8.27f, .6f, 1.04f});
    shopName(b, "POPCORN    AND    SWEETS", 0, 0, 3.86f, -1.22f, 11.67f, .74f, 0xfff6ce, .61f);
    for (float x : {-6.f, -2.f, 2.f, 6.f}) {
      b.st = black;
      b.box({x, 1.18f, .03f}, {.052f, .11f, .059f});
      b.box({x, 1.35f, .03f}, {.264f, .166f, .047f});
      b.box({x + .44f, 1.16f, .29f}, {.091f, .083f, .082f});
      b.box({x, 2.83f, -1.42f}, {1.93f, .49f, .09f});
      b.st = insideMall(0x71cbd3, .13f);
      b.box({x + .44f, 1.171f, .375f}, {.067f, .039f, .005f});
      shopName(b, "POPCORN AND A POP   8", 0, x, 2.86f, -1.31f, 3.43f, .29f, 0xffe054, .45f);
      b.st = red;
      b.box({x, 2.19f, -3.57f}, {1.23f, .132f, .47f});
      b.st = insideMall(0xf1c372, .065f);
      b.box({x, 1.21f, -3.57f}, {1.19f, .132f, .46f});
      for (int j = 0; j < 7; j++)
        b.ball({x + (j - 3) * .31f, 1.32f, -3.57f}, {.255f, .09f + .029f * (j % 3), .425f}, 7, 4);
      b.st = insideMall(0x565357);
      for (float u : {x - .55f, x + .55f}) {
        b.cyl({u, 1.61f, -3.53f}, {u, 1.84f, -3.53f}, .185f, .255f, 10);
        b.cyl({u, 1.84f, -3.53f}, {u, 2.08f, -3.53f}, .028f, .028f, 6);
      }
      for (float u : {x - 1.17f, x, x + 1.17f}) {
        b.st = steel;
        b.box({u, 1.62f, -3.14f}, {.046f, .56f, .066f});
      }
      for (int j = 0; j < 5; j++) {
        float u = x + 1.19f + .147f * j;
        b.st = red;
        b.cyl({u, 1.08f, .28f}, {u, 1.31f, .28f}, .057f, .082f, 8);
        b.st = insideMall(0xffeed2);
        b.cyl({u, 1.145f, .28f}, {u, 1.231f, .28f}, .067f, .075f, 8);
        b.st = insideMall(0xffdfa2, .045f);
        b.cyl({u, 1.31f, .28f}, {u, 1.348f, .28f}, .081f, .046f, 8);
      }
    }
  }
