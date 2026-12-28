  void whiteOutside(MB m, int i, float a, float b, bool fine) {
    float w = b - a, c = (a + b) * .5f;
    if (i == 2 || i == 13 || i == 25) return;
    if (i <= 4) return whiteBradley(m, i, w, fine);
    if (i >= 11 && i <= 15) return whiteMarket(m, i, w, fine);
    if (i == 41) return whiteSouth(m, a, b, fine);
    if (i == 42) return whiteCarling(m, w);
    if (w < 4) return;
    // From pictures: Westdell gallery, Wellington plaza, Bradley and south doors, 2026.
    const Finish cap = S(0xd2d1cb, M_METAL, .48f, 0, .75f);
    const Finish stone = S(0xaba59b, M_PLAIN, .83f), charcoal = S(0x34353b, M_METAL, .53f, 0, .82f);
    auto board = [&](const char *name, unsigned col, float height, bool windows) {
      m.st = stone;
      m.box({c, 3.84f, .12f}, {w * .5f, 3.84f, .16f}, 20);
      m.st = S(col, M_METAL, .39f, 0, .68f);
      m.box({c, 5.33f, .38f}, {w * .49f, height, .17f});
      m.st = cap;
      m.box({c, 5.36f + height, .43f}, {w * .49f, .052f, .21f});
      shopName(m, name, 0, c, 5.33f, .585f, std::min(16.f, .83f * w), 1.25f, 0xfff8e3, .105f);
      if (!fine) return;
      if (windows) {
        glassWall(m, a + .45f, b - .45f, .38f, 5.32f - height, .32f, 2, 0, 4.5f, 19);
        m.st = charcoal;
        m.box({c, 3.51f, .81f}, {w * .47f, .107f, .87f});
        for (float x = a + .49f; x < b; x += 1.57f) m.box({x, 1.92f, .39f}, {.033f, 1.62f, .055f});
      } else {
        m.st = cap;
        for (float x = a + .56f; x < b; x += .54f) m.box({x, 1.84f, .295f}, {.018f, 1.84f, .012f});
      }
    };
    if (i == 24) board("BLACKFRIARS BREAD CO.", 0x53362b, 1.05f, true);
    else if (i == 31 && a > 1) board("FOREST CITY FURNITURE", 0x33475e, 1.48f, false);
    else {
      m.st = stone;
      m.box({c, 7.27f, .12f}, {w * .5f, .31f, .18f}, 16);
      if (fine)
        for (float x = a + 1; x < b - .7f; x += 7.25f) m.box({x, 3.94f, .05f}, {.22f, 3.27f, .18f}, 28);
    }
  }

  // The counter or dining room behind a street window. Tills face the mall.
  static void whiteGlass(MB m, float l, float r, float h, float depth, char trade, bool fine) {
    Town::Shop shop{0, 0, 0, trade};
    m.st = shopGlass(&shop, trade, unsigned(trade));
    // Room indices in interior() choose a desk, bar, clothing rail or shelves.
    int room = trade == 'O' ? 56 : trade == 'R' ? 50 : trade == 'C' ? 24 : 4;
    float u = 3 + room * 25.2f;
    m.quadUV({l, .17f, depth}, {r, .17f, depth}, {r, h, depth}, {l, h, depth}, {u, 0, u + r - l, 2.94f});
    m.st = S(0x9b9b97, M_METAL, .47f, 0, .76f);
    m.box({(l + r) / 2, 2.43f, depth + .026f}, {(r - l) / 2, .044f, .045f});
    if (!fine) return;
    int n = int(ceilf((r - l) / 1.65f));
    for (int i = 0; i <= n; i++)
      m.box({lerp(l, r, float(i) / n), h / 2, depth + .026f}, {.032f, h / 2, .046f});
  }

  void whiteBed(MB m, float x, float z, float a, float b, bool fine) {
    m.st = S(0xc9c1b3, M_PLAIN, .92f);
    m.box({x, .19f, z}, {a, .19f, b}, 4);
    hold(m, {x - a, .01f, z - b}, {x + a, .39f, z + b}, SF_CONCRETE, false);
    m.st = S(0x503931, M_PLAIN, .98f);
    m.box({x, .38f, z}, {a - .12f, .007f, b - .12f}, 55);
    Rng r(int((x + 70) * 29));
    int n = int(a * 2.7f);
    for (int i = 0; i < n; i++) {
      float u = x - a + (i + .5f) * 2 * a / n;
      m.st = S(i % 4 ? 0x456027 : 0x733e36, M_LEAF, .84f, 0, 1);
      m.box({u, .51f, z}, {a / n, r.r(.13f, .26f), b * .53f}, 4);
      if (fine) foliage(m, {u, .68f, z}, {.59f, .31f, b * .9f}, 42, r, .23f, .19f);
    }
  }

  // From Westdell's Bradley Avenue photos. The two outlying walls have
  // ribbed concrete between the sign panels, with a walk along the kerb.
  void whiteBradley(MB m, int i, float w, bool fine) {
    const Finish trim = S(0xc5c6c3, M_METAL, .49f, 0, .76f);
    const Finish dark = S(0x282932, M_PLAIN, .63f);
    const Finish red = S(0x9b2139, M_PLAIN, .6f);
    m.st = S(0x99958d, M_CORRUGATE, .88f, 0, .55f);
    ribs(m, 0, w, .02f, 7.82f, .09f);
    m.st = trim;
    m.box({w / 2, 7.89f, .1f}, {w / 2, .102f, .21f});
    if (i != 0 && i != 4) return;
    m.st = S(0xd4cec5, M_SIDEWALK, .9f);
    m.bbox({0, -.14f, 0}, {w, .026f, 5.24f}, 4);
    hold(m, {0, -.14f, 0}, {w, .026f, 5.24f}, SF_CONCRETE, false);
    if (i == 0) {
      m.st = S(0xb3b4b4, M_PLAIN, .83f);
      m.bbox({8, 0, .075f}, {21.4f, 7.75f, .17f}, 20);
      m.st = dark;
      m.box({14.7f, 6.36f, .204f}, {6.7f, 1.39f, .047f});
      m.box({20.1f, 1.15f, .184f}, {.592f, 1.15f, .04f});
      shopName(m, "THE FORKS OUTDOORS", 0, 14.7f, 6.68f, .29f, 11.84f, 1.47f, 0xf3f5f7, .105f);
      m.st = red;
      m.box({14.7f, 5.56f, .268f}, {3.62f, .093f, .02f});
      if (fine) {
        m.st = trim;
        m.box({19.69f, .97f, .258f}, {.104f, .045f, .04f});
        for (int j = 1; j < 24; j++) {
          float x = 8 + .56f * j;
          m.box({x, 3.76f, .173f}, {.013f, x > 19.5f && x < 20.7f ? 1.2f : 3.76f, .01f});
        }
        shopName(m, "EXIT ONLY", 0, 20.1f, 1.71f, .25f, .71f, .125f, 0xe9e9e6);
      }
      for (int j = 0; j < 6; j++) {
        float x = 9.3f + j * 2.13f;
        m.st = dark;
        m.cyl({x, 0, 2.17f}, {x, 1.01f, 2.17f}, .108f, .108f, 8);
        hold(m, {x - .11f, 0, 2.06f}, {x + .11f, 1.01f, 2.28f}, SF_METAL);
      }
      whiteBed(m, 4.39f, 1.04f, 3.4f, .79f, fine);
      whiteBed(m, 27.16f, 1.04f, 5.33f, .79f, fine);
    } else {
      for (float x : {7.63f, 24.55f}) {
        whiteGlass(m, x - 5.39f, x + 5.39f, 4.23f, .14f, 'O', fine);
        m.st = red;
        m.box({x, 6.06f, .16f}, {5.51f, 1.71f, .11f});
        m.st = trim;
        m.box({x, 4.22f, .21f}, {5.51f, .14f, .14f});
      }
      m.st = S(0x791a2f, M_PLAIN, .8f);
      m.box({21.16f, 6.07f, .3f}, {1.92f, 1.7f, .08f});
      shopName(m, "RSB", 3, 21.16f, 6.11f, .41f, 2.65f, 1.25f, 0xffefe9, .14f);
      shopName(m, "RIDOUT STREET BANK", 0, 26.44f, 5.3f, .3f, 6.16f, .69f, 0xffefe0, .14f);
      whiteBed(m, 16.05f, 1.06f, 2.64f, .84f, fine);
      whiteBed(m, 6.43f, 1.02f, 4.49f, .82f, fine);
    }
  }

  // South pickup lane, from Westdell's view across the parking rows.
  void whiteSteps(MB m, float b, bool fine) {
    m.st = S(0xd4ccc0, M_SIDEWALK, .92f);
    m.bbox({-b, -.84f, 0}, {b, .031f, 2.16f}, 4);
    hold(m, {-b, -.84f, 0}, {b, .031f, 2.16f}, SF_CONCRETE, false);
    for (int i = 1; i <= 5; i++) {
      float z = 2.16f + .36f * i, y = .031f - .131f * i;
      m.st = S(0xc4bdb1, M_PLAIN, .88f);
      m.bbox({-b, -.84f, z - .36f}, {b, y, z}, 4);
      hold(m, {-b, -.84f, z - .36f}, {b, y, z}, SF_CONCRETE, false);
      m.st = S(0x847d71, M_PLAIN, .86f);
      m.box({0, y, z - .044f}, {b, .004f, .024f});
    }
    for (float side : {-1.f, 1.f}) {
      for (float x : {side * 2.62f, side * (b - .22f)}) {
        vec3 a{x, .93f, 1.94f}, c{x, .27f, 3.8f};
        m.st = S(0xb0abaa, M_METAL, .37f, 0, .68f);
        for (vec3 t : {a, c}) {
          m.cyl(t - vec3{0, .92f, 0}, t, .038f, .038f, 8);
          m.cyl(t, t + vec3{0, 0, t.z < 2 ? -.33f : .33f}, .038f, .038f, 8);
        }
        m.cyl(a, c, .038f, .038f, 8);
        hold(m, {x - .04f, -.67f, 1.63f}, {x + .04f, .94f, 4.11f}, SF_METAL);
      }
      float x = side * (b + 1.62f);
      m.st = S(0xb2aaa0, M_PLAIN, .91f);
      m.box({x, -.414f, 1.87f}, {1.62f, .426f, 1.87f});
      hold(m, {x - 1.62f, -.84f, 0}, {x + 1.62f, .015f, 3.74f}, SF_CONCRETE, false);
      whiteBed(m, x, 1.87f, 1.62f, 1.87f, fine);
    }
  }

  void whiteSouth(MB m, float a, float b, bool fine) {
    float x = (a + b) / 2, half = (b - a) / 2;
    const Finish cap = S(0xc5c0b7, M_METAL, .5f, 0, .6f);
    m.st = S(0xaaa29a, M_STONE, .88f);
    m.box({x, .05f, .074f}, {half, .91f, .101f}, 20);
    m.st = S(a > 1 ? 0xded9cf : 0xb7a99e, M_PLAIN, .84f);
    m.box({x, 4.39f, .024f}, {half, 3.46f, .111f});
    m.st = cap;
    m.box({x, 7.91f, .163f}, {half, .099f, .27f});
    if (a < 1) return;
    const Finish teal = S(0x258984, M_PLAIN, .62f);
    float g = a + 7.58f;
    m.st = S(0xe7e5de, M_PLAIN, .75f);
    m.bbox({g - 2, -.85f, .13f}, {g + 2, 7.51f, .83f}, 20);
    hold(m, {g - 2, -.85f, 0}, {g + 2, 7.51f, .83f}, SF_BRICK, false);
    m.st = teal;
    m.box({x, 7.46f, .223f}, {half, .16f, .12f});
    m.box({g, 6, .87f}, {1.57f, 1.5f, .07f});
    m.quad({g - 2, 7.49f, .94f}, {g + 2, 7.49f, .94f}, {g, 8.69f, .94f}, {g, 8.69f, .94f});
    for (float s : {-1.f, 1.f}) {
      float u = g + 1.91f * s;
      m.st = S(0xb69c82, M_BRICK, .95f, 0, .94f);
      m.box({u, 3.31f, .86f}, {.36f, 4.15f, .31f});
      hold(m, {u - .36f, -.84f, 0}, {u + .36f, 7.46f, 1.17f}, SF_BRICK, false);
      m.st = cap;
      for (float y : {2.02f, 6.28f, 7.41f}) m.box({u, y, .89f}, {.41f, .083f, .35f});
      strut(m, {g + s * 2.67f, 7.31f, .73f}, {g, 8.88f, .73f}, 1.8f, .26f, true);
      m.st = teal;
      strut(m, {g + s * 2.67f, 7.51f, .73f}, {g, 9.08f, .73f}, 1.9f, .16f, true);
      float l = s < 0 ? a + 1.57f : g + 2.33f, r = s < 0 ? g - 2.38f : b - .24f;
      float width = r - l;
      m.quad({l, 2.74f, 1.42f}, {r, 2.74f, 1.42f}, {r, 4.07f, .16f}, {l, 4.07f, .16f});
      m.quad({r, 2.74f, 1.42f}, {l, 2.74f, 1.42f}, {l, 4.07f, .16f}, {r, 4.07f, .16f});
      m.quad({r, 2.74f, 1.42f}, {r, 2.74f, .16f}, {r, 4.07f, .16f}, {r, 4.07f, .16f});
      m.quad({l, 2.74f, .16f}, {l, 2.74f, 1.42f}, {l, 4.07f, .16f}, {l, 4.07f, .16f});
      m.box({(l + r) / 2, 2.63f, 1.37f}, {width / 2, .12f, .06f});
      hold(m, {l, 2.51f, .16f}, {r, 2.75f, 1.43f}, SF_METAL);
      if (fine)
        for (float j = l + .04f; j < r; j += 1.46f) {
          m.st = cap;
          strut(m, {j, 2.75f, 1.44f}, {j, 4.1f, .17f}, .027f, .042f);
        }
      if (s < 0) whiteGlass(m, l, r, 2.69f, .22f, 'C', fine);
    }
    shopName(m, "TALBOT", 3, a + 3.36f, 6.39f, .19f, 4.27f, 1.03f, 0x215754);
    shopName(m, "C O L L E C T I O N", 0, a + 3.36f, 5.45f, .19f, 4.32f, .57f, 0x226560);
    whiteBed(m, (g + 2.4f + b) / 2, 1.06f, (b - g - 2.4f) / 2, .75f, fine);
    m.st = S(0x948979, M_STONE, .89f);
    m.bbox({g + 2.4f, -.86f, .31f}, {b, .013f, 1.81f});
    hold(m, {g + 2.4f, -.86f, .31f}, {b, .013f, 1.81f}, SF_CONCRETE, false);
  }

  void whiteCarling(MB m, float w) {
    const Finish stone = S(0xb6a698, M_PLAIN, .9f), cap = S(0xd1c5b5, M_PLAIN, .91f);
    m.st = S(0x9d948a, M_STONE, .89f);
    m.box({w / 2, .03f, .061f}, {w / 2, .89f, .12f}, 20);
    m.st = cap;
    m.box({w / 2, 7.51f, .166f}, {w / 2, .388f, .21f});
    for (int i = 0; i < 7; i++) {
      float r = w / 14, x = r * (i * 2 + 1);
      m.st = stone;
      m.box({x, 4, .024f}, {r, 3.12f, .108f});
      m.st = cap;
      m.box({x - r + .26f, 4, .183f}, {.26f, 3.12f, .082f});
      if (i == 4) {
        shopName(m, "CARLING", 3, x + .26f, 4.82f, .184f, 4.68f, 1.56f, 0xaa1c2a);
        shopName(m, "OUTFITTERS", 0, x + .26f, 3.75f, .184f, 4.6f, .88f, 0x9c1e2b);
      }
      if (i != 3 && i != 5) continue;
      // Two framed prints, a different cut and colour on each.
      x += .26f;
      m.st = S(0x494346, M_PLAIN, .75f);
      m.box({x, 4, .171f}, {2.01f, 2.43f, .062f});
      m.st = S(i == 3 ? 0xf7efde : 0xe6edf2, M_PLAIN, .78f);
      m.box({x, 4, .241f}, {1.94f, 2.36f, .011f});
      for (float s : {-1.f, 1.f}) {
        float r0 = i == 3 ? .91f : .64f;
        m.st = S(i == 3 ? 0x313841 : 0x7b2933, M_PLAIN, .79f);
        vec3 a{x, 2.92f, .263f}, b{x + r0 * s, 2.92f, .263f}, c{x + .59f * s, 5.27f, .263f}, d{x, 5.45f, .263f};
        if (s > 0) m.quad(a, b, c, d);
        else m.quad(b, a, d, c);
        strut(m, {x + .52f * s, 5.12f, .267f}, {x + 1.02f * s, 3.54f, .267f}, .016f, .325f, true);
        m.st = S(i == 3 ? 0xbd967a : 0xf7b18b, M_PLAIN, .76f);
        vec3 t{x, 4.47f, .281f}, u{x + .33f * s, 5.36f, .281f}, v{x + .16f * s, 5.5f, .281f};
        if (s > 0) m.quad(t, u, v, v);
        else m.quad(t, v, u, u);
      }
      shopName(m, i == 3 ? "Outerwear" : "New cuts", 10, x, 2.34f, .281f, 3.22f, .59f, 0x302d32);
    }
  }

  // Glazed towers at the two ends of the long gallery.
  void whiteTower(MB m, float a, bool fine, bool south) {
    const Finish trim = S(0xbdbebd, M_METAL, .46f, 0, .74f);
    const Finish dark = S(0x263338, M_PLAIN, .49f);
    float b = a + .96f;
    if (south) whiteSteps(m, b, fine);
    else {
      m.st = S(0xd6d2c7, M_SIDEWALK, .9f);
      m.bbox({-b, -.14f, 0}, {b, .031f, 4.15f}, 4);
      hold(m, {-b, -.14f, 0}, {b, .031f, 4.15f}, SF_CONCRETE, false);
    }
    m.st = dark;
    m.box({0, 7.99f, .05f}, {b, .72f, .18f});
    glassWall(m, -b, b, 7.28f, 8.61f, .256f, 3, 0, 3, 22);
    for (float side : {-1.f, 1.f}) {
      float x = side * (a + .48f);
      m.st = dark;
      m.box({x, 3.64f, .057f}, {.48f, 3.64f, .164f});
      glassWall(m, x - .48f, x + .48f, .06f, 7.28f, .256f, 3, 0, 3, 7);
      hold(m, {x - .48f, 0, 0}, {x + .48f, 7.28f, .26f}, SF_METAL, false);
      m.st = trim;
      m.box({b * side, 4.31f, .23f}, {.052f, 4.31f, .081f});
      m.box({a * side, 4.31f, .24f}, {.06f, 4.31f, .084f});
    }
    m.st = trim;
    m.box({0, 8.71f, .03f}, {b + .13f, .144f, .46f});
    for (float y : {2.96f, 5.34f, 7.28f}) m.box({0, y, .242f}, {b, .054f, .082f});
    if (fine)
      for (int i = -2; i <= 2; i++) m.box({a * i / 3, 7.01f, .263f}, {.032f, 1.65f, .047f});
    disc(m, 0, 6.17f, 1.04f, .36f, trim, 32);
    disc(m, 0, 6.17f, .99f, .382f, dark, 32);
    shopName(m, "WHITE", 3, 0, 6.43f, .41f, 1.58f, .48f, 0xf5f4ea, .18f);
    shopName(m, "OAKS", 3, 0, 5.96f, .41f, 1.48f, .49f, 0xf5f4ea, .18f);
  }

  void whiteMarket(MB m, int i, float w, bool fine) {
    const Finish blue = S(0x215797, M_PLAIN, .62f), navy = S(0x1c3360, M_PLAIN, .69f);
    const Finish cap = S(0xd0cfca, M_METAL, .52f, 0, .71f);
    m.st = S(0x98958f, M_PLAIN, .84f);
    m.bbox({0, 7.87f, -.29f}, {w, 9.92f, .022f});
    hold(m, {0, 7.87f, -.29f}, {w, 9.92f, .022f}, SF_CONCRETE, false);
    if (i == 12 || i == 14) {
      m.st = S(0x284b80, M_PLAIN, .69f);
      m.box({w / 2, 2.02f, 0}, {w / 2, 2.02f, .19f}, 20);
      m.st = blue;
      m.box({w / 2, 7.05f, .49f}, {w / 2, 3.01f, .61f});
      hold(m, {0, 4.04f, 0}, {w, 10.06f, 1.1f}, SF_METAL, false);
      return;
    }
    m.st = S(0x9f9c92, M_CORRUGATE, .86f, 0, .56f);
    ribs(m, 0, w, 0, 9.92f, .085f);
    m.st = cap;
    m.box({w / 2, 9.97f, .064f}, {w / 2, .09f, .27f});
    bool west = i == 11;
    float x = west ? 6.69f : w - 3.18f, r = west ? 6.69f : 3.18f;
    m.st = navy;
    m.box({x, 4.17f, .123f}, {r, 4.17f, .151f});
    shopName(m, west ? "GROCERIES" : "PHARMACY", 0, x, 7.31f, .306f, r * 1.46f, .74f, 0xfffbf1, .13f);
    if (west) {
      whiteGlass(m, x + 1, x + 5.8f, 2.98f, .32f, 'D', fine);
      shopName(m, "Every day", 10, x, 6.34f, .306f, 4.77f, .58f, 0xf8bf57, .13f);
      if (fine)
        for (float j = 16; j < w - .48f; j += 4.32f) {
          m.st = S(0xb2afa5, M_PLAIN, .9f);
          m.box({j, 4.94f, .211f}, {.218f, 4.94f, .261f});
          hold(m, {j - .22f, 0, 0}, {j + .22f, 9.88f, .47f}, SF_CONCRETE, false);
        }
    }
  }

  void whiteMarketDoor(MB m, float a, const char *name, bool fine) {
    m.st = S(0x215797, M_PLAIN, .62f);
    m.box({0, 7.05f, .59f}, {15.77f, 3.01f, .74f});
    hold(m, {-15.77f, 4.04f, 0}, {15.77f, 10.06f, 1.33f}, SF_METAL, false);
    shopName(m, name, 0, 0, 7.53f, 1.37f, 19.4f, 1.97f, 0xfffbf3, .14f);
    shopName(m, "Superstore", 10, 0, 5.86f, 1.37f, 6.73f, 1.09f, 0xffc251, .13f);
    m.st = S(0xd6d0c7, M_SIDEWALK, .92f);
    m.bbox({-15.48f, -.15f, 0}, {15.48f, .029f, 4.21f}, 4);
    hold(m, {-15.48f, -.15f, 0}, {15.48f, .029f, 4.21f}, SF_CONCRETE, false);
    for (float side : {-1.f, 1.f}) {
      float x = side * (a + 1.89f);
      m.st = S(0x284b80, M_PLAIN, .69f);
      m.box({side * (a + 4.51f), 2.02f, .068f}, {4.51f, 2.02f, .132f});
      m.st = S(0x9a3832, M_PLAIN, .68f);
      m.box({x, 3.15f, .22f}, {1.87f, .85f, .094f});
      shopName(m, side < 0 ? "PICK UP" : "RETURNS", 0, x, 3.14f, .35f, 3.04f, .57f, 0xfff1da, .16f);
      whiteGlass(m, x - 1.86f, x + 1.86f, 2.28f, .249f, 'D', fine);
      if (!fine) continue;
      for (float dx : {0.f, 1.8f}) {
        float u = side * (a + dx);
        m.st = S(0xbb4641, M_METAL, .62f, 0, .8f);
        m.cyl({u, 0, 2.37f}, {u, .98f, 2.37f}, .11f, .11f, 10);
        hold(m, {u - .11f, 0, 2.26f}, {u + .11f, .98f, 2.48f}, SF_METAL);
      }
    }
  }

  // From Westdell's 2026 views of the Wellington entrance and forecourt.
  void whiteEast(MB m, float a, bool fine) {
    const Finish black = S(0x26262a, M_PLAIN, .58f), blue = S(0x214e92, M_PLAIN, .5f);
    const Finish trim = S(0xc9cacc, M_METAL, .44f, 0, .75f), stone = S(0xc3b19a, M_BRICK, .96f, 0, 1);
    m.st = S(0xd7d2ca, M_SIDEWALK, .85f);
    m.bbox({-36.9f, -.17f, 0}, {17.82f, .029f, 11.6f}, 4);
    hold(m, {-36.9f, -.17f, 0}, {17.82f, .029f, 11.6f}, SF_CONCRETE, false);
    m.st = S(0x827976, M_PAVER, .92f);
    m.box({0, .033f, 5.8f}, {2.12f, .005f, 5.8f}, 55);
    m.st = black;
    m.box({0, 8.18f, .62f}, {a + 1.32f, .94f, .85f});
    shopName(m, "W H I T E   O A K S", 0, 0, 8.18f, 1.51f, 7.25f, .84f, 0xfffcf5, .2f);
    for (float side : {-1.f, 1.f}) {
      float x = side * (a + .65f);
      m.st = black;
      m.box({x, 3.64f, .67f}, {.66f, 3.64f, .79f});
      hold(m, {x - .66f, 0, 0}, {x + .66f, 7.26f, 1.46f}, SF_METAL, false);
      m.st = trim;
      m.box({side * a, 3.85f, .91f}, {.08f, 3.85f, .54f});
    }
    m.st = trim;
    m.box({0, 3.6f, 1.2f}, {a + .97f, .36f, 1.25f});
    hold(m, {-a - .97f, 3.24f, 0}, {a + .97f, 3.96f, 2.45f}, SF_METAL);
    if (fine) {
      for (int j = -3; j <= 3; j++) {
        m.st = black;
        m.box({j * 1.48f, 3.61f, 2.46f}, {.009f, .34f, .009f});
        m.st = S(0xffefcf, M_GLOW, .6f, .42f);
        m.box({j * 1.35f, 3.23f, 1.72f}, {.126f, .02f, .126f});
      }
    }
    // The bank has a high blue and silver tower between two bands of glass.
    m.st = stone;
    m.bbox({-24.8f, 0, -.03f}, {-5.81f, 7.74f, .24f}, 20);
    whiteGlass(m, -23.46f, -6.9f, 3.68f, .26f, 'O', fine);
    m.st = trim;
    m.box({-15.18f, 4.39f, .32f}, {8.34f, .89f, .09f});
    m.st = blue;
    m.box({-15.18f, 4.39f, .41f}, {8.23f, .61f, .042f});
    m.st = S(0x263453, M_PLAIN, .53f);
    m.box({-15, 4.24f, .55f}, {3.39f, 4.24f, .31f});
    hold(m, {-18.39f, 0, 0}, {-11.61f, 8.48f, .86f}, SF_BRICK, false);
    whiteGlass(m, -17.27f, -12.73f, 3, .88f, 'O', fine);
    m.st = trim;
    for (float x : {-18.4f, -17.31f, -12.69f, -11.6f}) m.box({x, 4.26f, .89f}, {.052f, 4.24f, .052f});
    for (int i = 1; i <= 7; i++) m.box({-15, i * 1.06f, .87f}, {3.39f, .029f, .03f});
    m.st = blue;
    m.box({-15, 8.54f, .74f}, {3.95f, .14f, 1.02f});
    m.st = S(0xf1f1ee, M_PLAIN, .62f);
    m.box({-15, 5.24f, .92f}, {2.23f, 2.12f, .05f});
    shopName(m, "BLACKFRIARS", 0, -15, 5.57f, 1, 4, .69f, 0x193469, .084f);
    shopName(m, "B A N K", 3, -15, 4.61f, 1, 2.97f, .59f, 0x193469, .084f);
    m.st = S(0x5b453c, M_PLAIN, .77f);
    m.bbox({-36.98f, 0, -.03f}, {-24.81f, 7.5f, .27f}, 20);
    whiteGlass(m, -36, -25.8f, 3.72f, .3f, 'C', fine);
    shopName(m, "WORTLEY TAILORS", 3, -30.9f, 5.1f, .3f, 8.45f, .74f, 0xe2d2bc, .16f);

    m.st = stone;
    m.bbox({5.81f, 0, 0}, {17.82f, 7.45f, .23f}, 20);
    whiteGlass(m, 6, 17.52f, 4.05f, .26f, 'R', fine);
    m.st = black;
    m.box({11.81f, 4.27f, .6f}, {6, .26f, .66f});
    m.box({11.81f, 6.21f, .34f}, {6, .8f, .19f});
    shopName(m, "TALBOT ALE HOUSE", 0, 11.81f, 6.26f, .566f, 10.86f, 1.2f, 0xe04136, .33f);
    static const TownLook terrace("d=8\nw=9.6\ny=.076\nwall=aa9984\nmat=split\nshade=bc222e\n");
    townPatio(m.X * mAt({12.14f, 0, 5.02f}, PI / 2), terrace, fine);
    m.st = black;
    m.box({12.14f, 3.64f, 2.59f}, {4.92f, .16f, 2.49f});
    m.box({12.14f, 4.29f, 4.92f}, {4.92f, .52f, .16f});
    shopName(m, "PUBLIC HOUSE", 3, 12.14f, 4.29f, 5.12f, 7.55f, .72f, 0xfff6de, .19f);
    hold(m, {7.22f, 3.48f, .1f}, {17.06f, 3.8f, 5.08f}, SF_METAL);
    for (float x : {7.34f, 16.94f}) {
      m.st = black;
      m.box({x, 1.79f, 4.92f}, {.088f, 1.75f, .088f});
      hold(m, {x - .09f, .01f, 4.83f}, {x + .09f, 3.54f, 5.01f}, SF_METAL);
    }
    whiteBed(m, -13.4f, 6.14f, 7.45f, 1.83f, fine);
    whiteBed(m, 4.34f, 7.6f, 1.68f, 1.26f, fine);
    whiteBed(m, 12.14f, 1.28f, 4.66f, .48f, fine);
  }
