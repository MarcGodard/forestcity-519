  // From pictures: Everywhere Ontario (2023), CF's renovation gallery and
  // April 2026 property sheet. Edge numbers on the City aerial, clockwise.
  static Finish masonBrick(int i) {
    if (i >= 17 && i <= 34) return S(0x2b4775, M_PLAIN, .76f);
    if (i >= 65 && i <= 71) return S(0xc5b6a2, M_BRICK, .99f, 0, .86f);
    if (i == 1 || i >= 97 || i == 0) return S(0xa06e58, M_BRICK, .99f, 0, .86f);
    return S(0xa97662, M_BRICK, .99f, 0, .86f);
  }

  // At the upper doors the name sits above a pair of tenants on the canopy.
  // The three low entrances have the same frame, taller above the brick.
  void masonPorch(MB m, float a, int number, bool fine) {
    const Finish metal = S(0xe5e5e2, M_METAL, .45f, 0, .33f), dark = S(0x39393d, M_METAL, .54f, 0, .66f);
    const bool high = number <= 2, paired = number == 1 || number == 6;
    const float height = high ? 9.25f : number == 6 ? 13.76f : 11.37f;
    const float e = a + (high ? 1.16f : 1.85f), fascia = height - (high ? 3.57f : 4.8f);
    const float roof = high ? (paired ? 4.44f : 3.94f) : paired ? 7.02f : 4.3f;
    const float depth = high && paired ? 1.63f : 3.39f;
    m.st = metal;
    m.bbox({-e, fascia, -.46f}, {e, height, depth - .18f});
    m.st = S(0xd3cbc2, M_PLAIN, .73f);
    m.bbox({.34f - e, fascia + .25f, depth - .19f}, {e - .34f, height - .25f, depth - .13f});
    m.st = metal;
    for (float s : {-1.f, 1.f}) m.box({s * (e - .168f), (height + fascia) / 2, depth - .1f}, {.168f, (height - fascia) / 2, .11f});
    for (float y : {height - .12f, fascia + .12f}) m.box({0, y, depth - .12f}, {e, .13f, .16f});
    float y = .5f * (height + fascia);
    shopName(m, "Masonville Place", 5, 0, y - .22f, depth - .084f, 1.74f * e, high ? .98f : 1.37f, 0x25242a, .025f);
    shopName(m, "L O N D O N", 0, 0, y + (high ? .72f : 1.04f), depth - .084f, 4, .36f, 0x60422d, .034f);
    m.st = metal;
    m.bbox({-e, roof, -.1f}, {e, fascia, depth - .43f});
    if (paired) {
      shopName(m, "RICHMOND WOMAN", 3, -.49f * e, (roof + fascia) * .5f, depth - .395f, e * .85f, .7f, 0x18181d, .036f);
      shopName(m, "CARLING OUTFITTERS", 0, .49f * e, (roof + fascia) * .5f, depth - .395f, e * .85f, .7f, 0xab1931, .054f);
    } else if (number == 2)
      shopName(m, "FOREST CITY GRILL HOUSE", 3, 0, (roof + fascia) * .5f, depth - .395f, 1.74f * e, .62f, 0x372e2c);
    else {
      for (int j = -5; j <= 5; j++) m.box({j * e / 6, (roof + fascia) * .5f, depth - .422f}, {.022f, (fascia - roof) * .5f, .018f});
    }
    m.st = number == 4 ? dark : metal;
    m.box({0, 3.32f, depth * .5f}, {e, .36f, depth * .5f});
    std::string entry = "Entrance " + std::to_string(number);
    shopName(m, entry.c_str(), 5, 0, 3.34f, depth + .02f, 3.6f, .41f, number == 4 ? 0xfff5d8 : 0x252329);
    m.st = metal;
    for (float s : {-1.f, 1.f}) {
      float x = s * (a + .25f), z = depth - .55f;
      m.box({x, roof * .5f, .21f}, {.27f, roof * .5f, .32f});
      m.cyl({x, 0, z}, {x, roof, z}, .255f, .255f, 12);
      if (fine) hold(m, {x - .26f, 0, z - .26f}, {x + .26f, roof, z + .26f}, SF_METAL);
    }
    if (!fine) return;
    m.st = S(0xbba38d, M_PAVER, .81f);
    m.box({0, -.088f, 2.98f}, {e + .9f, .106f, 3.04f});
    hold(m, {-e - .9f, -.23f, 0}, {e + .9f, .018f, 6.02f}, SF_CONCRETE, false);
    m.st = S(0xfff4d2, M_GLOW, .6f, .42f);
    for (int j = -2; j <= 2; j++) m.box({j * a * .38f, 2.96f, depth * .68f}, {.15f, .02f, .16f});
    for (float s : {-1.f, 1.f}) {
      for (float l : {a - .85f, a + 1.28f}) {
        float x = l * s;
        m.st = S(0xc7bbb1, M_STONE, .81f);
        m.cyl({x, 0, 4.94f}, {x, .91f, 4.94f}, .146f, .128f, 10);
        hold(m, {x - .14f, 0, 4.8f}, {x + .14f, .92f, 5.08f}, SF_CONCRETE);
        m.st = dark;
        m.cyl({x, .83f, 4.94f}, {x, .89f, 4.94f}, .132f, .132f, 10);
      }
      prop(PR_PLANTER, xform(m.X, {s * e, .018f, 3.82f}), 0);
      if (number == 1) {
        float x = s * (a + 1.51f);
        m.st = metal;
        m.cyl({x, 0, 5.48f}, {x, 10.95f, 5.48f}, .083f, .04f, 8);
        m.cyl({x, 0, 5.48f}, {x, .39f, 5.48f}, .32f, .28f, 8);
        hold(m, {x - .15f, 0, 5.33f}, {x + .15f, 10.95f, 5.63f}, SF_METAL);
        for (int j = 0; j < 8; j++) {
          auto edge = [&](int k) { return vec3{x - k * .26f, 10.72f - k * .053f, 5.48f + .14f * sinf(k * 1.4f)}; };
          vec3 b = edge(j), c = edge(j + 1), d{0, 1.03f, 0};
          m.st = S(j < 2 || j > 5 ? (s < 0 ? 0xc72827 : 0x58515d) : 0xf2efec, M_CLOTH, .88f);
          m.quad(b, c, c - d, b - d), m.quad(c, b, b - d, c - d);
        }
      }
    }
  }

  // Double film reels on the canopy, with the sign standing free above it.
  void masonMarquee(MB m, float w, bool fine) {
    m.X = m.X * mTrans({w * .5f, 0, 0});
    Finish red = S(0x883a3c, M_PLAIN, .55f), dark = S(0x252634, M_PLAIN, .53f), bright = S(0xebe9dc, M_PLAIN, .46f, .19f);
    glassWall(m, -9.5f, 9.5f, 3.27f, 9.4f, .25f, 3, 0, 4.6f, 24);
    for (float x : {-9.5f, 4.65f}) glassWall(m, x, x + 4.85f, .05f, 3.27f, .25f, 0, 0, 3.27f, 4);
    m.st = red;
    for (float s : {-1.f, 1.f}) {
      m.box({s * 5.05f, 1.85f, .34f}, {.41f, 1.85f, .42f});
      float x = s * 8.84f;
      m.cyl({x, 0, 3.56f}, {x, 7.88f, 3.56f}, .71f, 1.18f, 20);
      if (fine) hold(m, {x - .81f, 0, 2.75f}, {x + .81f, 7.88f, 4.37f}, SF_METAL, false);
    }
    m.box({0, 3.45f, .37f}, {5.46f, .41f, .52f});
    m.st = dark;
    m.box({0, 8.77f, 2.5f}, {9, 1.1f, 2.74f});
    m.cyl({0, 7.66f, 1.13f}, {0, 9.86f, 1.13f}, 5.47f, 5.47f, 40);
    if (fine) hold(m, {-9, 7.67f, 0}, {9, 9.88f, 5.3f}, SF_METAL, false);
    for (float x : {-8.84f, 8.84f}) {
      m.st = dark;
      m.cyl({x, 7.42f, 3.56f}, {x, 9.97f, 3.56f}, 3.97f, 3.97f, 32);
      if (fine) {
        for (int j = 0; j < 32; j++) {
          float r = (j - 15.5f) * PI / 32;
          vec3 q{x + 3.99f * sinf(r), 0, 3.56f + 3.99f * cosf(r)}, u{.122f * cosf(r), 0, -.122f * sinf(r)};
          m.st = bright;
          for (float y : {7.83f, 9.31f}) {
            vec3 a = q + vec3{0, y, 0}, b = a + vec3{0, .235f, 0};
            m.quad(a - u, a + u, b + u, b - u);
          }
        }
        m.st = S(0x616170, M_PLAIN, .46f);
        for (int j = 0; j < 6; j++) {
          vec3 q{x + 2.42f * sinf(j * PI / 3), 7.4f, 3.56f + 2.42f * cosf(j * PI / 3)};
          m.cyl(q, q + vec3{0, .05f, 0}, .8f, .8f, 10);
        }
        hold(m, {x - 3.14f, 7.42f, .45f}, {x + 3.14f, 9.97f, 6.71f}, SF_METAL, false);
      }
    }
    m.st = S(0x253058, M_PLAIN, .45f);
    m.box({1.91f, 11.06f, 6.16f}, {7.17f, 1.19f, .21f});
    shopName(m, "SILVER MAPLE", 0, 1.91f, 11.1f, 6.42f, 13.96f, 2.17f, 0xfaf6e9, .38f, false);
    shopName(m, "CINEMAS", 3, 0, 8.83f, 6.64f, 5.34f, .88f, 0xffc044, .37f);
    m.st = bright;
    for (int j = 0; j < 18; j++) {
      auto point = [](int k) { return vec3{8.15f * cosf(k * PI / 18), 10 + 5.51f * sinf(k * PI / 18), 3.83f}; };
      strut(m, point(j), point(j + 1), .094f, .096f);
    }
    if (!fine) return;
    m.st = S(0xd9dde0, M_PLAIN, .74f);
    m.box({0, 4.93f, .28f}, {6.62f, .76f, .12f});
    shopName(m, "NOW PLAYING     /     RESERVE YOUR SEATS", 0, 0, 4.94f, .42f, 11.92f, .69f, 0x242739);
  }

  void masonArcade(MB m, float w, bool facing, bool fine) {
    // Wrap the glazed corner. The other side shares the wall with HomeSense.
    const Finish dark = S(0x403f43, M_PLAIN, .67f), trim = S(0x232328, M_PLAIN, .59f);
    float a = facing ? 0 : w - 36, b = a + 36;
    m.st = dark;
    m.bbox({a, 5.39f, .01f}, {b, 13.54f, .22f});
    m.st = trim;
    m.bbox({facing ? a + 8 : a, 0, .1f}, {facing ? b : b - 8, 5.55f, .31f});
    m.box({(a + b) / 2, 5.76f, .79f}, {18, .37f, .97f});
    if (!fine) glassWall(m, facing ? a : b - 8, facing ? a + 8 : b, .06f, 5.39f, .34f, 3, 0, 4, 21);
    glassWall(m, facing ? a + 9 : a + 6, facing ? a + 28 : b - 13, 6.13f, 10.23f, .25f, 3, 0, 3.57f, 22);
    float x = facing ? a : b - 8;
    m.st = trim;
    m.bbox({x, 6.14f, 0}, {x + 8, 14.2f, .51f});
    const char *text[] = {"SCORE", "HIGH ", "     ", "     "};
    for (int j = 0; j < 4; j++)
      for (int i = 0; i < 5; i++) {
        char c = facing ? ' ' : text[j][i];
        float u = x + .8f + i * 1.6f, v = 7.14f + 2 * j;
        m.st = c == ' ' ? S(0xd8d6ce, M_METAL, .65f) : dark;
        m.box({u, v, .53f}, {.764f, .958f, .044f});
        if (c != ' ') {
          char letter[] = {c, 0};
          shopName(m, letter, 0, u, v, .595f, 1.32f, 1.25f, 0xfffff9, .27f);
        }
      }
    shopName(m, facing ? "HIGH SCORE" : "EATS & ENTERTAINMENT", 0, a + (facing ? 18.5f : 14.5f), 11.73f, .275f, 17, 1.46f, 0xfffaf0, .24f);
    if (facing) {
      shopName(m, "GAMES   +   GRILL", 3, a + 18.5f, 5.72f, 1.78f, 12, .56f, 0xfffaf0, .17f);
      glassWall(m, 11, 30, .45f, 4.97f, .34f, 3, 0, 5, 23);
    } else {
      shopName(m, "TALBOT MERCANTILE", 3, 15, 10, .18f, 19, 1.47f, 0x27416c);
      shopName(m, "TALBOT HOME CO.", 5, 15, 7.49f, .18f, 17, 1.33f, 0x8a2328);
      if (fine) {
        for (float x : {5.f, 18.8f}) glassWall(m, x, x + 6.2f, .26f, 4.93f, .24f, 3, 0, 5, 24);
      } else glassWall(m, 5, 25, .26f, 4.93f, .24f, 3, 0, 5, 24);
      m.st = trim;
      m.box({15, 5, .85f}, {10.46f, .26f, 1.21f});
    }
    if (!fine) return;
    m.st = trim;
    if (facing) {
      for (int j = 0; j <= 5; j++) m.box({x + 1.6f * j, 2.65f, .37f}, {.064f, 2.66f, .066f});
      MB pane = m;
      pane.out = &glass;
      pane.st = S(0x7793a6, M_PANE, .13f, 0, .08f);
      pane.quad({0, 0, .34f}, {8, 0, .34f}, {8, 5.39f, .34f}, {0, 5.39f, .34f});
      hold(m, {0, 0, .28f}, {8, 5.39f, .4f}, SF_METAL);
    } else {
      m.box({x - .38f, 2.65f, .37f}, {.4f, 2.66f, .066f});
      MB end = m;
      end.X = m.X * mAt({x - .38f, 2.7f, .45f}, 0);
      for (int j = 0; j < 6; j++) {
        char letter[] = {"COMEIN"[j], 0};
        shopName(end, letter, 0, 0, 1.85f - j * .7f, 0, .47f, .51f, 0xffedcd, .22f);
      }
    }
    for (float y : {2.73f, 4.68f}) m.box({x + 4, y, .37f}, {4, .055f, .066f});
    m.box({x + 4, -.027f, 1.91f}, {4.04f, .042f, 2.07f});
  }

  void masonOutside(MB m, int i, float w, bool fine) {
    const Finish trim = S(0x424047, M_PLAIN, .62f), pale = S(0xe6e4dd, M_METAL, .57f);
    if (i == 34) return masonMarquee(m, w, fine);
    if (i == 66 || i == 67) return masonArcade(m, w, i == 66, fine);
    if (i >= 17 && i <= 34) {
      if (w < 7) return;
      m.st = S(0x99654e, M_BRICK, .99f, 0, .86f);
      m.box({w / 2, 1.15f, .055f}, {w / 2, 1.15f, .07f});
      m.st = pale;
      m.box({w / 2, 2.34f, .087f}, {w / 2, .054f, .085f});
      if (i == 25 || i == 32 || i == 20) {
        m.st = S(0x365ca0, M_PLAIN, .87f);
        for (int j = -5; j <= 5; j++) {
          float x = .5f * w + j * 1.12f, y = 7.48f + j * .78f;
          strut(m, {x - .55f, y - .39f, .07f}, {x + .55f, y + .39f, .07f}, .038f, .49f);
        }
        shopName(m, i == 32 ? "GIANT SCREEN" : "SILVER MAPLE", 0, w * .5f, 8.12f, .39f, w * .74f, 1.44f, 0xfdf9ed, .23f);
        shopName(m, i == 32 ? "DIGITAL    /    3D" : "CINEMAS", 3, w * .5f, 6.77f, .39f, w * .48f, .67f, 0xffddb1, .21f);
        for (int j = 0; j < 8; j++) {
          vec3 c{w * (j % 2 ? .85f : .16f) + 1.24f * cosf(j * 4.f), 4.13f + j * 1.07f, .36f};
          float r = j % 3 ? .27f : .62f;
          m.st = pale;
          auto tip = [&](int k) { return c + vec3{sinf(k * TAU / 5), cosf(k * TAU / 5), 0} * r; };
          for (int k = 0; k < 5; k++) m.quad(c, tip(k + 2), tip(k), c);
        }
      }
      return;
    }
    if (i != 4 && i != 43 && i != 60 && i != 64 && i != 86 && i != 94) {
      m.st = S(0x814f40, M_BRICK, .99f, 0, .86f);
      for (float y : {4.44f, 8.77f, 12.45f}) {
        m.box({w / 2, y, .016f}, {w / 2, .124f, .042f});
        if (fine) {
          m.st = pale;
          m.box({w / 2, y + .14f, .042f}, {w / 2, .021f, .041f});
          m.st = S(0x814f40, M_BRICK, .99f, 0, .86f);
        }
      }
    }
    if (w < 7) return;
    auto panes = [&](float a, float b, float y, float h) {
      m.st = trim;
      m.bbox({a - .15f, y, .12f}, {b + .15f, y + h, .31f});
      glassWall(m, a, b, y + .11f, y + h - .19f, .36f, 3, y, h, 32 + i);
      m.st = trim;
      m.box({(a + b) * .5f, y + h, 1.06f}, {(b - a) * .5f + .3f, .13f, 1.15f});
      if (!fine) return;
      for (float x = a; x < b; x += 1.56f) m.box({x, y + h * .5f, .39f}, {.037f, h * .5f, .071f});
      m.box({(a + b) * .5f, y + 2.75f, .39f}, {(b - a) * .5f, .06f, .071f});
    };
    if (i == 82 || i == 81 || i == 83) {
      bool end = i == 82;
      float a = i == 81 ? 0 : i == 83 ? w - 9 : 0, b = i == 81 ? 10 : w, c = (a + b) * .5f;
      m.st = trim;
      m.bbox({a, 0, .01f}, {b, 13.52f, .19f});
      if (end) {
        m.st = S(0xb42729, M_METAL, .56f);
        m.bbox({.32f, 0, .18f}, {w - .32f, 7.48f, .28f});
        panes(.71f, w - 1.05f, 0, 7.1f);
        m.st = trim;
        m.box({c, 3.72f, 1.02f}, {w / 2, .18f, 1.48f});
      }
      shopName(m, "THE FORKS", 0, c, 11.78f, .237f, b - a - .81f, 1.29f, 0xfffdf9, .21f);
      shopName(m, "OUTDOORS", 0, c, 9.46f, .237f, b - a - 2.22f, .88f, 0xfffdf9, .21f);
      m.st = S(0xd94440, M_METAL, .47f, .12f);
      m.box({c, 10.64f, .25f}, {2.37f, .098f, .082f});
      if (i == 83) {
        panes(3.5f, 16.5f, .28f, 4.2f);
        shopName(m, "RIVER PASTRY HOUSE", 5, 10, 5.55f, .14f, 12, 1.05f, 0x272228);
      }
    } else if (i == 93 || i == 9) {
      float a = i == 93 ? 3.f : .55f, b = w - .54f;
      m.st = trim;
      m.bbox({0, 5.85f, .01f}, {w, 13.18f, .18f});
      m.st = S(0xd1cbc0, M_STONE, .85f, 0, .35f);
      m.bbox({a - .4f, 5.89f, .03f}, {a + 7.22f, 12.26f, .29f});
      panes(a, b, 5.92f, 3.68f);
      shopName(m, i == 93 ? "SPRINGBANK" : "FOREST CITY", 3, a + 3.4f, 11.12f, .317f, 6.57f, .85f, 0x222028);
      shopName(m, "GRILL HOUSE", 0, a + 3.4f, 10.34f, .317f, 5.15f, .48f, 0x9b3432);
    } else if (i == 86) {
      panes(.53f, 9.73f, .15f, 3.93f);
      shopName(m, "Thaifoon", 5, 5.1f, 5.05f, .12f, 8.23f, 1.27f, 0x262129);
    } else if (i == 63) {
      m.st = S(0x244365, M_METAL, .67f);
      m.bbox({w - 27, .01f, .02f}, {w, 8.6f, .14f});
      panes(w - 25.8f, w - 1.2f, .33f, 4.32f);
      shopName(m, "COVENT PHARMACY", 0, w - 13.5f, 6.63f, .18f, 20.59f, 1.66f, 0xfffafa, .21f);
    } else if (i == 57 || i == 1 || i == 79 || i == 98) {
      float x = i == 98 ? 18 : w * .5f;
      shopName(m, "Masonville Place", 5, x + .08f, 9.68f, .107f, 19.8f, 1.8f, 0x462e25, .014f);
      shopName(m, "Masonville Place", 5, x, 9.8f, .137f, 19.8f, 1.8f, 0xf3eae2, .18f);
      if (i == 98 || i == 1) {
        // Former department store. The old vestibule remains boarded.
        float c = i == 98 ? w - 28 : w * .5f;
        m.st = S(0xd8d5d1, M_METAL, .68f);
        m.box({c, 5.93f, .91f}, {8, 1.33f, 1.31f});
        glassWall(m, c - 7.5f, c + 7.5f, 0, 4.62f, 1.48f, 1, 0, 4.7f, 45);
        m.st = trim;
        m.box({c, 2.29f, .69f}, {7.52f, 2.31f, .75f});
        if (fine) hold(m, {c - 7.51f, 0, 0}, {c + 7.51f, 4.61f, 1.48f}, SF_METAL, false);
      }
    }
  }
