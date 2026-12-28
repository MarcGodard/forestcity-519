  // From pictures: London Tourism and Cherryhill Village. Raised bands of
  // painted metal follow the stucco arch, with a second arch around the name.
  void cherryPorch(MB m, float a, bool fine) {
    Finish stone = S(0xf2deb9, M_PLAIN, .86f), shadow = S(0xc5ac90, M_PLAIN, .79f);
    Finish green = S(0x29605a, M_PLAIN, .37f), edge = S(0x51877b, M_METAL, .34f);
    float w = std::max(a, 3.5f);
    m.st = stone;
    m.box({0, 4.65f, 1.22f}, {w + 1, 1.5f, 1.38f});
    m.st = shadow;
    m.box({0, 3.19f, 1.28f}, {w + 1.12f, .094f, 1.38f});
    m.st = green;
    m.box({0, 6.18f, 1.27f}, {w + 1.08f, .18f, 1.44f});
    for (float s : {-1.f, 1.f}) {
      float x = s * (w + .33f);
      m.st = stone;
      m.box({x, 1.57f, 1.95f}, {.67f, 1.57f, .68f});
      if (fine) hold(m, {x - .67f, 0, 1.27f}, {x + .67f, 3.18f, 2.63f}, SF_BRICK);
      for (float y : {3.06f, 3.24f, 5.92f}) {
        m.st = shadow;
        m.box({x, y, 1.94f}, {.743f, .063f, .76f});
        m.st = stone;
        m.box({x, y + .072f, 1.94f}, {.762f, .042f, .78f});
      }
      m.st = edge;
      m.ball({x, 6.47f, 2}, {.22f, .22f, .22f}, 10, 6);
      m.st = stone;
      for (float y : {1.34f, 4.81f}) m.box({x, y, 2.66f}, {.17f, .17f, .056f});
    }
    auto arch = [&](float r, float y, float rise, float bottom, float z, Finish face) {
      auto point = [&](int i) {
        float x = i / 12.f;
        return vec3{r * x, y + rise * (1 - x * x), z};
      };
      for (int i = -12; i < 12; i++) {
        vec3 l = point(i), h = point(i + 1);
        m.st = face;
        m.quad({l.x, bottom, z}, {h.x, bottom, z}, h, l);
        m.st = green;
        if (bottom > 5) {
          vec3 back{0, 0, -2.8f};
          m.quad(l, h, h + back, l + back);
          m.quad(l + back, h + back, {h.x, bottom, z - 2.8f}, {l.x, bottom, z - 2.8f});
          strut(m, l, h, .39f, .44f);
          m.st = edge;
          vec3 lip{0, .13f, .205f};
          strut(m, l + lip, h + lip, .057f, .082f);
        } else strut(m, l, h, .072f, .07f);
      }
    };
    arch(w, 6.19f, 1.67f, 5.8f, 2.78f, stone);
    arch(2.68f, 5.12f, 1.51f, 3.76f, 2.84f, S(0xfff9ed, M_PLAIN, .66f));
    m.st = green;
    for (float x : {-2.68f, 2.68f}) m.box({x, 4.44f, 2.84f}, {.046f, .68f, .035f});
    m.box({0, 3.76f, 2.84f}, {2.71f, .048f, .034f});
    shopName(m, "Cherryhill", 4, 0, 5.14f, 2.9f, 4.54f, 1.05f, 0x191e21, .04f);
    shopName(m, "V I L L A G E   M A L L", 3, 0, 4.18f, 2.9f, 4.47f, .37f, 0x26665d, .041f);
    if (!fine) return;
    m.st = S(0xd6cdbc, M_SIDEWALK, .89f);
    m.box({0, -.074f, 3.25f}, {w + 1.08f, .088f, 3.26f});
    hold(m, {-w - 1, -.24f, 0}, {w + 1, .014f, 6.5f}, SF_CONCRETE, false);
    Rng r(50885);
    for (float x : {-w, w}) {
      m.st = S(0xb96543, M_PLAIN, .78f);
      m.cyl({x, 0, 3.37f}, {x, .47f, 3.37f}, .21f, .33f, 12);
      hold(m, {x - .29f, 0, 3.08f}, {x + .29f, .56f, 3.66f}, SF_BRICK);
      evergreen(xform(m.X, {x, .42f, 3.37f}), .32f, .39f, 0x486335, .12f, r);
      for (int j = 0; j < 21; j++) {
        m.st = S(j % 3 ? 0xe8a729 : 0xac344f, M_PLAIN, .67f);
        m.ball({x + r.r(-.22f, .22f), r.r(.63f, .82f), 3.37f + r.r(-.21f, .21f)}, {.061f, .077f, .07f}, 6, 4);
      }
    }
  }
  void cherryOutside(MB m, int i, float w, bool fine) {
    if (i < 26 || i > 42 || w < 8) return;
    m.st = S(0x30625a, M_PLAIN, .47f);
    m.box({w / 2, 5.34f, .18f}, {w / 2, .135f, .32f});
    if (i == 27 || i == 40) return;
    if (fine) {
      glassWall(m, .59f, w - .59f, .88f, 3.56f, .083f, 1, .88f, 2.68f, i);
      m.st = S(0xdac8aa, M_PLAIN, .84f);
      for (int j = 0; j <= int(w / 8); j++) m.box({.36f + j * (w - .72f) / int(w / 8), 2.6f, .13f}, {.33f, 2.6f, .21f});
    }
    const char *name = i == 41 ? "THE FORKS GROCERS" : i == 26 ? "COVENT PHARMACY" :
                       i == 37 ? "SPRINGBANK BARGAINS" : i == 31 ? "MEDWAY PIZZERIA" : i == 30 ? "WESTERN COUNTIES BANK" : nullptr;
    if (name) shopName(m, name, 0, w / 2, 4.39f, .38f, std::min(w * .75f, 16.f), .96f, 0x24594e, .04f);
  }

  // The food court mural sits above the way to Oxford Street.
  void cherryMural(MB m) {
    m.st = insideMall(0xda8f4c);
    m.box({0, 4.14f, 0}, {5.1f, 1.17f, .09f});
    m.st = insideMall(0xb62f27);
    m.quad({-5, 3, .105f}, {1, 3, .105f}, {4.7f, 5.22f, .105f}, {-2.6f, 4.66f, .105f});
    auto oval = [&](float x, float y, float a, float b, float z, unsigned c) {
      m.st = insideMall(c);
      for (int i = 0; i < 28; i++) {
        float t = i * TAU / 28, u = t + TAU / 28;
        m.quad({x, y, z}, {x + a * cosf(t), y + b * sinf(t), z}, {x + a * cosf(u), y + b * sinf(u), z}, {x, y, z});
      }
    };
    for (int j = 0; j < 4; j++) oval(3, 4.16f, 1.79f - .28f * j, 1.04f - .15f * j, .114f + .01f * j, j % 2 ? 0xffe6b0 : 0xa65529);
    oval(.94f, 3.65f, .52f, .28f, .121f, 0x183f56);
    oval(.94f, 3.65f, .38f, .17f, .129f, 0xb63023);
    oval(-.43f, 3.75f, 1.31f, .64f, .14f, 0x12436a);
    oval(-.43f, 4.01f, 1.31f, .26f, .15f, 0x77bccc);
    oval(-.43f, 4.01f, 1.19f, .2f, .16f, 0x612516);
    m.st = insideMall(0xffeac4);
    m.quad({-3.86f, 3, .15f}, {-2.81f, 3, .15f}, {-2.31f, 4.93f, .15f}, {-4.67f, 4.56f, .15f});
    for (float x : {-.72f, -.34f, .04f}) {
      vec3 v{x, 4, .19f};
      for (int j = 1; j <= 14; j++) {
        vec3 h{x + .17f * sinf(.42f * j), 4 + .084f * j, .19f};
        strut(m, v, h, .046f, .032f);
        v = h;
      }
    }
    hold(m, {-5, 3, -.09f}, {5, 5.35f, .09f}, SF_BRICK);
  }
  // From pictures: Oxford West leasing photos, units 2 and 32, 2026.
  void cherryEnds(MB m) {
    Finish trim = insideMall(0xf1e8dc), dark = insideMall(0x252528), slat = insideMall(0xc18853, 0, 1);
    for (float x : {-78.f, 85.f}) {
      m.st = trim;
      m.box({x, 5.25f, 27}, {5.98f, .17f, 1.98f});
      for (int i = 0; i <= 6; i++) {
        float u = x + 1.75f * (i - 3);
        m.st = insideMall(0xb3a496);
        m.box({u, 5, 27}, {.064f, .11f, 1.79f});
        if (x < 0) continue;
        m.st = insideMall(0xe5a2ff, .43f);
        for (int j = -3; j <= 3; j++)
          m.box({u, 4.87f, 27 + j * .53f}, {.052f, .025f, .052f});
      }
      if (x < 0) {
        m.st = insideMall(0x243221);
        m.box({x, 4.86f, 27}, {4.2f, .13f, 1.56f});
        Rng r(185);
        for (int j = 0; j < 112; j++) {
          m.st = insideMall(j % 5 ? (j % 3 ? 0x4d712c : 0x81963a) : 0xe8a840);
          m.ball({x + r.r(-4, 4), 4.71f, 27 + r.r(-1.35f, 1.35f)}, {.31f, r.r(.1f, .31f), .24f}, 6, 4);
        }
      } else {
        m.st = insideMall(0xe5a2ff, .39f);
        for (float z : {25.24f, 28.76f}) m.box({x, 4.91f, z}, {5.31f, .035f, .03f});
      }
    }
    for (float s : {-1.f, 1.f}) {
      float z = 27 + s * .42f;
      m.st = dark;
      hold(m, {83.88f, 0, z - .38f}, {86.12f, .89f, z + .38f}, SF_METAL);
      for (float x : {84.1f, 85.9f}) {
        m.box({x, .2f, z}, {.036f, .2f, .21f});
        m.box({x, .63f, z - s * .29f}, {.039f, .34f, .045f});
        m.box({x, .6f, z}, {.039f, .037f, .3f});
      }
      m.st = slat;
      for (int j = 0; j < 5; j++) {
        m.box({85, .435f, z + j * .11f - .22f}, {1.05f, .023f, .048f});
        m.box({85, .54f + .098f * j, z - s * .26f}, {1.05f, .043f, .018f});
      }
    }
    m.st = dark;
    m.box({-77, .4f, 27}, {1.29f, .4f, .64f});
    hold(m, {-78.3f, 0, 26.35f}, {-75.7f, 1.07f, 27.65f}, SF_WOOD);
    const unsigned fruit[] = {0xca4933, 0x91ad38, 0xed9e2b, 0x5d8133};
    for (int i = 0; i < 4; i++) {
      float x = -77.96f + i * .64f;
      m.st = slat;
      m.box({x, .87f, 27}, {.308f, .105f, .66f});
      m.st = insideMall(fruit[i]);
      for (int j = 0; j < 32; j++)
        m.ball({x + .147f * (j % 4 - 1.5f), .99f, 27 + .158f * (j / 4 - 3.5f)}, {.077f, .088f, .078f}, 6, 4);
    }
  }
  void cherryHall(const Mall &p) {
    MB m = mb();
    m.X = p.X;
    cherryEnds(m);
    Finish lamp = insideMall(0xfff4de, .61f), tile = insideMall(0x916951, 0, .23f);
    for (float x : {-23.f, -16.f, -9.f, -2.f}) {
      m.st = insideMall(0xf4e1ca, .041f, .37f);
      for (float s : {-1.f, 1.f})
        strut(m, {x, 5.36f, 20}, {x + s * 3.5f, 4.88f, 20}, 26, .076f, true);
      for (float z : {9.f, 12.f, 15.f, 18.f, 21.f, 24.f, 27.f, 30.f, 32.72f}) {
        m.st = lamp;
        vec3 top{x, 5.29f, z};
        for (float s : {-1.f, 1.f}) strut(m, top, {x + s * 3.19f, 4.85f, z}, .26f, .062f);
      }
    }
    for (float x : {-19.8f, -6.54f}) {
      for (float z : {13.7f, 23.7f}) {
        m.st = insideMall(0x6d726c);
        m.box({x, 2.68f, z}, {.38f, 2.68f, .38f});
        hold(m, {x - .4f, 0, z - .4f}, {x + .4f, 5.36f, z + .4f}, SF_BRICK);
        m.st = insideMall(0x997353, 0, 1);
        m.box({x, .47f, z}, {.45f, .47f, .45f});
        for (float y : {1.f, 4.79f, 5.18f}) m.box({x, y, z}, {.424f, .07f, .424f});
        for (float s : {-1.f, 1.f}) {
          m.st = insideMall(0x342724);
          m.box({x + .554f * s, 2.49f, z}, {.18f, .061f, .082f});
          m.st = lamp;
          m.ball({x + .69f * s, 2.74f, z}, {.194f, .216f, .194f}, 10, 7);
        }
      }
    }
    for (float x : {-23.f, -19.8f, -16.6f, -9.6f, -6.54f, -3.4f})
      for (float z : {11.f, 14.4f, 17.8f, 21.2f, 24.6f}) {
        if ((x == -19.8f || x == -6.54f) && (z == 14.4f || z == 24.6f)) continue;
        prop(PR_CAFE, p.at({x, z}), p.yaw + .17f * sinf(x * z));
      }
    for (float x : {-52.f, 23.f, 48.f}) {
      mallPlants(m, x, 27, 1.55f);
      for (float s : {-1.f, 1.f}) prop(PR_LOUNGE, p.at({x, 27 + s * .84f}), p.yaw + (s > 0 ? 0 : PI));
    }
    for (float z : {22.43f, 31.57f}) {
      for (float x : {-55.f, 38.5f}) {
        float a = x < 0 ? 27 : 38.5f;
        m.st = tile;
        m.box({x, .004f, z}, {a, .004f, .27f});
        m.st = insideMall(0xf2e5d2);
        m.box({x, 5.19f, z}, {a, .165f, .63f});
        m.st = lamp;
        for (float dx = 1; dx < 2 * a; dx += 3.23f) m.box({x - a + dx, 5.01f, z}, {.29f, .017f, .16f});
      }
    }
    for (float x : {-26.f, -1.f}) {
      m.st = tile;
      m.box({x, .004f, 16.5f}, {.27f, .004f, 5.94f});
    }
    mallPoster(p, {-34, 21}, {-27, 21}, 1);
    prop(PR_KIOSK, p.at({-36, 27}), p.yaw);
    for (float x : {-39.11f, -32.89f}) prop(PR_SHOWCASE, p.at({x, 27}), p.yaw);
    mallAmenity(p, {-17, 30}, PI, 0);
    mallAmenity(p, {-8, 9}, 0, 0);
    mallAmenity(p, {-16.64f, -6}, -PI / 2, 2);
    mallAmenity(p, {58, 29}, PI / 2, 2);
    mallAmenity(p, {-73, 24}, PI / 2, 2);
    for (auto &a : p.machines) mallAmenity(p, a.at, a.angle, 1);
    m.X = p.along({-14, 33}, {-19, 33});
    cherryMural(m);
  }
  // The branch sightline goes from the checkout desk to the reading chairs
  // under the roof light. See the 2010 branch walk and 2026 LPL master plan.
  void cherryLibrary(MB m, float yaw) {
    const Finish oak = insideMall(0xb58457, 0, 1), ink = insideMall(0x283331);
    for (float x : {8.47f, 15.53f}) {
      m.st = insideMall(0xf7f7f0);
      m.box({x, 2.33f, .07f}, {.29f, 1.61f, .18f});
      for (int j = -2; j <= 2; j++) m.box({x + j * .105f, 1.94f, .264f}, {.029f, 1.03f, .024f});
      m.st = insideMall(0x4c595d);
      m.box({x, .47f, .073f}, {.304f, .47f, .2f});
      m.st = insideMall(0x657577);
      m.box({x, .46f, .282f}, {.216f, .325f, .011f});
      hold(m, {x - .3f, 0, -.12f}, {x + .3f, 3, .27f}, SF_BRICK);
    }
    // New arrivals, face out on the trestle tables.
    for (float x : {2.51f, 5.94f, 20.71f}) {
      m.st = x < 4 ? oak : insideMall(0x285861);
      m.box({x, .75f, -1.18f}, {1.52f, .069f, .45f});
      hold(m, {x - 1.52f, 0, -1.63f}, {x + 1.52f, .81f, -.73f}, SF_WOOD);
      m.st = oak;
      for (float a : {-1.41f, 1.41f})
        for (float z : {-1.52f, -.84f}) m.box({x + a, .36f, z}, {.034f, .36f, .034f});
      const unsigned jacket[] = {0x376364, 0x92a865, 0xe4ba6c, 0x466b87, 0x743232};
      for (int i = 0; i < 11; i++) {
        float px = x + (i - 5) * .25f, y = .92f + .021f * (i % 3);
        m.st = insideMall(jacket[(i + int(x)) % 5]);
        m.box({px, y, -.92f}, {.096f, y - .816f, .025f});
        m.st = insideMall(0xf9e8c8);
        m.box({px, y + .049f, -.893f}, {.069f, .017f, .003f});
      }
    }
    m.st = insideMall(0x918f78, 0, .13f);
    m.box({12, .01f, -19.74f}, {11.92f, .005f, 19.71f});
    for (float x : {2.f, 4.42f, 6.84f, 9.26f, 14.74f, 17.16f, 19.58f, 22.f}) {
      for (float z : {-10.f, -17.f, -25.f, -33.f}) {
        if (z == -25 && x > 6 && x < 18) continue;
        for (int i = -1; i <= 1; i++) prop(PR_BOOKS, xform(m.X, {x, 0, z + i * 1.82f}), yaw + PI / 2);
      }
    }
    for (float x : {3.f, 7.5f, 10.f, 14.5f, 19.f}) {
      m.st = insideMall(0xfaf0d8, .39f);
      for (float z : {-6.f, -13.f, -20.f, -27.f, -34.f}) {
        if (fabsf(x - 11) < 5 && fabsf(z + 23) < 7) continue;
        m.box({x, 5.24f, z}, {.13f, .1f, 2.39f});
      }
    }
    for (float dx : {-1.f, 1.f}) {
      for (float x : {9.f, 13.f}) prop(PR_LOUNGE, xform(m.X, {x, 0, -23 + dx * 1.47f}), yaw + (dx > 0 ? PI : 0));
      prop(PR_LOUNGE, xform(m.X, {3, 0, -4 + dx * 1.33f}), yaw + (dx > 0 ? PI : 0));
      mallPlants(m, 11 + dx * 4.16f, -23, .72f);
    }
    for (float x : {3.f, 9.f, 13.f}) {
      float z = x == 3 ? -4.f : -23.f;
      m.st = oak;
      m.box({x, .26f, z}, {.78f, .26f, .37f});
      hold(m, {x - .78f, 0, z - .37f}, {x + .78f, .52f, z + .37f}, SF_WOOD);
    }
    for (float x : {8.f, 17.f}) {
      bool desk = x > 12;
      m.st = desk ? insideMall(0xfff7ef) : oak;
      m.box({x, .42f, -4.7f}, {2.53f, .42f, .52f});
      hold(m, {x - 2.55f, 0, -5.25f}, {x + 2.55f, .88f, -4.15f}, SF_WOOD);
      m.st = ink;
      m.box({x, .84f, -4.7f}, {2.62f, .046f, .55f});
      for (int i = -1; i <= 1; i++) {
        float px = x + i * 1.59f;
        m.st = ink;
        m.box({px, 1, -4.8f}, {.053f, .16f, .03f});
        m.box({px, 1.24f, -4.8f}, {.32f, .21f, .04f});
        m.box({px, .9f, -4.8f + (desk ? -.26f : .26f)}, {.23f, .02f, .085f});
        m.st = insideMall(0x5489ac, .15f);
        m.box({px, 1.24f, -4.8f + (desk ? -.042f : .042f)}, {.30f, .192f, .005f});
      }
      if (desk) {
        m.st = insideMall(0x565451);
        m.box({x, .53f, -4.169f}, {2.54f, .185f, .01f});
      }
      shopName(m, desk ? "BORROW   |   RETURNS" : "PUBLIC COMPUTERS", 0, x, .53f, -4.148f, 3.93f, .215f, 0xfff6db);
    }
    m.st = insideMall(0x214e57);
    m.box({12, 3.42f, -39.37f}, {11.91f, .67f, .068f});
    shopName(m, "CHERRYHILL BRANCH", 0, 12, 3.4f, -39.28f, 9, .68f, 0xffffff, .11f);
  }
