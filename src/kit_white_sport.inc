  // Display bikes on the wall and in the glass, with a ticket at the stem.
  static void whiteCycle(MB m, unsigned colour) {
    const Finish tyre = insideMall(0x242427), metal = insideMall(0xaeaca8);
    vec3 front{.55f, .36f, 0}, rear{-.54f, .36f, 0};
    for (auto hub : {front, rear}) {
      m.st = tyre;
      hoop(m, hub, {0, 0, 1}, .33f, .031f, 22, 5);
      m.st = metal;
      m.cyl(hub - vec3{0, 0, .06f}, hub + vec3{0, 0, .06f}, .023f, .023f, 7);
      for (int j = 0; j < 8; j++) {
        vec3 r{.32f * cosf(j * PI / 8), .32f * sinf(j * PI / 8), 0};
        strip(m, hub - r, hub + r, {0, 0, 1}, .004f);
      }
    }
    vec3 crank{-.085f, .30f, 0}, bars{.32f, .92f, 0}, post{-.20f, .785f, 0};
    m.st = insideMall(colour);
    m.cyl(rear, post, .014f, .012f, 6, false);
    m.cyl(rear, crank, .017f, .016f, 6, false);
    m.cyl(crank, post, .022f, .019f, 6);
    m.cyl(post, bars, .023f, .026f, 6);
    m.cyl(crank, {.36f, .82f, 0}, .032f, .029f, 6);
    m.st = tyre;
    m.cyl(post, {-.243f, .97f, 0}, .015f, .015f, 6, false);
    m.box({-.264f, .98f, 0}, {.123f, .023f, .062f});
    m.cyl(front, {.29f, 1, 0}, .024f, .017f, 6);
    m.box({.331f, 1, 0}, {.052f, .014f, .013f});
    m.cyl({.38f, 1, -.309f}, {.38f, 1, .309f}, .016f, .016f, 6);
    m.cyl(crank, crank + vec3{0, 0, .042f}, .091f, .086f, 12);
    m.st = metal;
    strut(m, {-.23f, .24f, .051f}, {.059f, .36f, .051f}, .018f, .019f);
    m.box({-.23f, .24f, .087f}, {.034f, .012f, .045f});
    m.st = insideMall(0xfff9ec);
    m.box({.38f, .936f, .165f}, {.006f, .073f, .054f});
    m.st = insideMall(0xbb3021);
    m.box({.38f, .891f, .165f}, {.007f, .017f, .054f});
  }

  void whiteBikes(const Mall &p) {
    MB m = mb();
    m.X = p.along({50, 233}, {76, 193});
    const unsigned colours[] = {0x377895, 0xe34c20, 0x3a9d7d, 0x4a4953, 0xf6c735, 0xb73653};
    m.st = insideMall(0x343637);
    m.box({9.3f, 1.94f, 0}, {9.3f, 1.92f, .082f});
    hold(m, {0, 0, -.08f}, {18.6f, 2.55f, 1.14f}, SF_METAL);
    shopName(m, "CYCLING", 0, 9.3f, 3.27f, .097f, 8, .57f, 0xf7f7ec, .2f);
    m.st = insideMall(0xb32f28, .085f);
    m.box({9.3f, 2.89f, .09f}, {9.3f, .045f, .028f});
    for (int i = 0; i < 9; i++) {
      float x = 1.1f + i * 2.05f;
      for (int j = 0; j < 2; j++) {
        float y = j ? 1.51f : .142f, z = j ? .48f : .824f;
        m.st = insideMall(0x666769);
        m.box({x, y - .061f, z * .5f}, {.98f, .061f, z * .5f + .143f});
        m.box({x - .55f, y + .142f, z}, {.196f, .012f, .048f});
        MB bike = m;
        bike.X = m.X * mTrans({x, y, z});
        whiteCycle(bike, colours[(i * 5 + j * 2) % 6]);
      }
    }
  }

  void whiteTeam(const Mall &p) {
    MB m = mb();
    m.X = p.along({84, 305}, {84, 279});
    m.st = insideMall(0x343637);
    m.box({5.2f, 1.91f, .18f}, {5.21f, 1.89f, .098f});
    hold(m, {0, 0, .1f}, {10.4f, 2.25f, .73f}, SF_METAL);
    shopName(m, "BASEBALL", 0, 2.51f, 3.12f, .29f, 4.45f, .37f, 0xfffbee, .19f);
    shopName(m, "BASKETBALL", 0, 7.75f, 3.12f, .29f, 4.45f, .37f, 0xfffbee, .19f);
    const unsigned bat[] = {0xdbc696, 0x2f669c, 0xf7d24b, 0xb12d1f, 0xabb1b3};
    for (int j = 0; j < 2; j++) {
      float y = .234f + j * 1.15f;
      for (int i = 0; i < 22; i++) {
        float x = .26f + i * .214f;
        m.st = insideMall(bat[(i / 3 + 3 * j) % 5]);
        m.cyl({x, y, .433f}, {x, y + .58f, .433f}, .036f, .016f, 7);
        m.st = insideMall(0x181a1c);
        m.cyl({x, y + .58f, .433f}, {x, y + .85f, .433f}, .017f, .017f, 6, false);
        m.cyl({x, y + .85f, .433f}, {x, y + .879f, .433f}, .027f, .027f, 6);
      }
      m.st = insideMall(0x969594);
      m.box({2.51f, y + .827f, .381f}, {2.42f, .015f, .102f});
      m.box({2.51f, y - .026f, .452f}, {2.42f, .025f, .174f});
    }
    for (int j = 0; j < 4; j++) {
      float y = .31f + j * .524f;
      m.st = insideMall(0x969594);
      m.box({7.75f, y - .147f, .482f}, {2.53f, .025f, .249f});
      m.box({7.75f, y - .062f, .627f}, {2.53f, .022f, .011f});
      for (int i = 0; i < 14; i++) {
        vec3 c{5.43f + i * .356f, y, .491f};
        m.st = insideMall(i / 4 == j ? 0xba5935 : 0xd77938);
        m.ball(c, {.121f, .121f, .121f}, 10, 7);
        m.st = insideMall(0x302524);
        for (vec3 axis : {vec3{1, 0, 0}, {0, 1, 0}}) hoop(m, c, axis, .12f, .004f, 12, 3);
      }
    }
  }

  // The north windows and the return beside the square share a sill.
  void whiteSportGlass(MB m, const Fascia &f, float w, float yaw, bool cycle) {
    int panes = int((w - .4f) / 1.42f);
    float margin = (w - 1.42f * panes) / 2;
    m.st = insideMall(0x26292f);
    m.box({w / 2, 3.44f, 0}, {w / 2, .44f, .143f});
    for (float x : {0.f, w - margin}) {
      m.bbox({x, 0, -.111f}, {x + margin, 3, .111f});
      hold(m, {x, 0, -.111f}, {x + margin, 3, .111f}, SF_METAL);
    }
    for (int i = 0; i < panes; i++)
      prop(PR_DISPLAY, xform(m.X, {margin + .71f + i * 1.42f, 0, 0}), yaw);
    mallWindow(m, f, 'c', w, panes);
    for (float x : {2.43f, w - 2.43f}) prop(PR_RACK, xform(m.X, {x, 0, -1.29f}), yaw + PI / 2);
    if (cycle) {
      shopName(m, f.name, 0, w / 2, 3.46f, .16f, w - 1, .469f, 0xf8f6f1, .21f);
      m.st = insideMall(0x363739);
      m.box({w / 2, .196f, -.75f}, {1.21f, .18f, .497f});
      hold(m, {w / 2 - 1.21f, 0, -1.25f}, {w / 2 + 1.21f, 1.4f, -.25f}, SF_METAL);
      m.X = m.X * mTrans({w / 2, .38f, -.75f});
      whiteCycle(m, 0xde4727);
    } else {
      for (float x : {w / 2 - 1.16f, w / 2 + 1.16f}) prop(PR_FOLDED, xform(m.X, {x, 0, -1.22f}), yaw);
    }
  }
  // Pegboard along the shoe wall. One sample per facing, boxes below.
  void whiteRunners(MB m, int section) {
    const Finish steel = insideMall(0x908b88), ash = insideMall(0xd4c2a1, 0, 1), white = insideMall(0xf2f0e7);
    const unsigned colours[] = {0x273043, 0xddc5b5, 0x287069, 0xa73932, 0xe9e7db, 0x272626, 0x49899e};
    m.st = steel;
    m.box({0, 1.24f, .04f}, {1.79f, 1.24f, .04f}, 20);
    m.st = ash;
    m.box({0, .256f, .269f}, {1.79f, .256f, .217f}, 20);
    hold(m, {-1.79f, 0, 0}, {1.79f, 2.39f, .446f}, SF_WOOD);
    for (int i = -5; i <= 5; i++) {
      for (int j = 0; j < 3; j++) {
        m.st = insideMall(i % 3 ? 0xa6402f : 0x2a393f);
        m.box({i * .318f, .136f + j * .124f, .479f}, {.156f, .059f, .054f}, 31);
        m.st = white;
        m.box({i * .318f, .137f + j * .124f, .536f}, {.053f, .021f, .004f}, 31);
      }
    }
    for (int j = -3; j <= 3; j++) {
      float x = .494f * j;
      m.st = insideMall(0xbc4844, .24f);
      m.box({x - .102f, 1.502f, .087f}, {.046f, .962f, .009f}, 16);
      for (int i = 0; i < 6; i++) {
        float y = .639f + i * .309f;
        m.st = white;
        m.box({x, y, .225f}, {.128f, .013f, .147f}, 16);
        m.box({x - .023f, y + .033f, .275f}, {.12f, .019f, .058f}, 4);
        strut(m, {x + .094f, y + .033f, .275f}, {x + .153f, y + .05f, .275f}, .114f, .036f, true);
        m.st = insideMall(colours[(section * 4 + i * i + j + 3) % 7]);
        m.box({x - .084f, y + .092f, .275f}, {.053f, .046f, .056f}, 4);
        strut(m, {x - .046f, y + .092f, .275f}, {x + .139f, y + .068f, .275f}, .109f, .046f, true);
        strut(m, {x - .051f, y + .134f, .275f}, {x + .063f, y + .089f, .275f}, .103f, .032f, true);
        m.st = ash;
        for (int lace = 0; lace < 3; lace++)
          m.box({x - .016f + .022f * lace, y + .144f - .009f * lace, .275f}, {.005f, .005f, .042f}, 4);
      }
    }
  }

  // The deep anchor turns the corner behind the Bradley Avenue shops.
  void whiteSport(const Mall &p, MB front, const Mall::Bay &q, const Fascia &f, float c) {
    MB m = mb();
    const Finish black = insideMall(0x282b2c), steel = insideMall(0x58595a), white = insideMall(0xf8f8ec),
                 red = insideMall(0xb33429), spot = insideMall(0xfff8e9, .81f);
    // Cross sections stop at the sloping walls and the notch at receiving.
    auto bay = [&](float z, float a, float b, float end, float l, float r) {
      auto pt = [&](float x, float y, float t) { return vec3{.4f * x, y, .4f * t}; };
      m.X = mAt(p.at({0, 0}), p.yaw);
      m.st = insideMall(0x464545);
      m.quad(pt(a, 5.32f, z), pt(b, 5.32f, z), pt(r, 5.32f, end), pt(l, 5.32f, end));
      m.st = insideMall(0xb6aaa0, 0, .25f);
      m.quad(pt(a, .012f, z), pt(l, .012f, end), pt(r, .012f, end), pt(b, .012f, z));
      int n = std::max(1, int((end - z) / 9));
      for (int j = 0; j < n; j++) {
        float t = (j + .5f) / n, mid = lerp(z, end, t) * .4f;
        float x0 = lerp(a, l, t) * .4f, x1 = lerp(b, r, t) * .4f;
        m.st = black;
        m.box({(x0 + x1) / 2, 5.176f, mid}, {(x1 - x0) / 2, .149f, .085f}, 11);
        m.st = steel;
        m.box({(x0 + x1) / 2, 5.032f, mid}, {(x1 - x0) / 2, .025f, .151f}, 11);
        m.st = spot;
        for (float x = x0 + 2; x < x1 - 1.34f; x += 4.43f)
          m.box({x, 4.968f, mid}, {1.34f, .042f, .069f}, 8);
      }
    };
    bay(168, 90, 168, 179, 77, 168);
    bay(179, 77, 168, 192, 77, 168);
    bay(192, 77, 168, 235, 48, 168);
    bay(235, 48, 168, 270, 48, 168);
    bay(270, 48, 155, 274, 48, 155);
    bay(274, 48, 155, 278, 53, 155);
    bay(278, 84, 155, 301, 84, 155);
    bay(301, 84, 155, 306, 84, 150);
    bay(306, 84, 150, 315, 75, 141);
    bay(307, 52, 67, 312, 52, 72);
    bay(312, 52, 72, 315, 55, 75);
    bay(315, 55, 141, 358, 98, 98);

    // Dark panels wrap around the opening and meet the first display.
    m.X = p.along({155, 301}, {155, 284});
    m.st = insideMall(0x353842);
    m.box({3.4f, 1.931f, .113f}, {3.405f, 1.923f, .032f});
    m.st = black;
    for (float x : {1.36f, 2.72f, 4.08f, 5.44f})
      m.box({x, 1.93f, .146f}, {.007f, 1.921f, .003f});
    m.box({3.4f, .174f, .144f}, {3.4f, .173f, .011f});
    shopName(m, f.name, 0, 3.4f, 2.08f, .169f, 5.6f, .47f, 0xfffbf1, .29f);
    m.st = red;
    m.box({3.4f, 1.69f, .16f}, {1.21f, .037f, .012f});
    m.X = p.along({155, 270}, {168, 270});
    m.box({2.6f, 1.7f, .124f}, {2.6f, 1.7f, .042f});
    m.st = insideMall(0x792727);
    for (int j = 1; j < 5; j++)
      m.box({1.04f * j, 1.7f, .17f}, {.006f, 1.7f, .009f});
    m.box({2.6f, 2.31f, .17f}, {2.6f, .007f, .009f});
    m.st = black;
    m.box({2.6f, 3.633f, .14f}, {2.63f, .228f, .11f});
    m.X = front.X;
    m.box({c, 3.633f, .122f}, {c, .228f, .11f});
    m.st = insideMall(0xaa2928, .038f);
    m.box({c, 3.201f, -.469f}, {c, .207f, .732f});
    for (float x : {.09f, 2 * c - .09f}) {
      m.box({x, 1.5f, -.338f}, {.09f, 1.5f, .473f});
      hold(m, {x - .09f, 0, -.81f}, {x + .09f, 3, .135f}, SF_METAL);
    }
    for (int j = -3; j <= 3; j++) {
      m.st = spot;
      m.cyl({c + j * .68f, 2.978f, -.72f}, {c + j * .68f, 3, -.72f}, .069f, .069f, 8);
    }
    mallGrille(front, c, Mall::opening(2 * c) * 2, q.store.hours);
    mallCounter(front, f, c, -p.till(q));
    auto board = [&](vec2 pt, float turn, const char *name, float width, float height = 3.22f) {
      m.X = mAt(p.at(pt), p.yaw + turn);
      m.st = black;
      for (float s : {-.77f, .77f})
        m.box({s * width, (height + 5.32f) / 2, 0}, {.011f, (5.32f - height) / 2, .011f});
      m.box({0, height, 0}, {width, .42f, .057f});
      m.st = red;
      m.box({0, height - .374f, 0}, {width, .034f, .062f});
      for (int j = 0; j < 2; j++) {
        shopName(m, name, 0, 0, height + .033f, .065f, width * 1.78f, .37f, 0xfffaed, .19f);
        m.X = m.X * mYaw(PI);
      }
    };
    board({140, 277}, -PI / 2, "Checkout", 1.68f, 2.62f);
    board({112, 184}, 0, "Training", 2.38f);
    board({144, 251}, -PI / 2, "Outerwear", 2.16f);
    board({115, 291}, PI, "Team sports", 2.37f);
    board({101, 317}, PI, "Clearance", 2.32f);
    // The running lane is clear past the benches for trying shoes.
    m.X = mAt(p.at({62, 223.5f}), p.yaw);
    m.st = insideMall(0x914037, 0, .16f);
    m.box({15, .015f, 0}, {15, .002f, 1.33f}, 55);
    m.st = white;
    for (float z : {-1.24f, 0.f, 1.24f}) m.box({15, .019f, z}, {15, .001f, .021f}, 55);
    for (int i = 0; i <= 30; i++)
      m.box({.21f + i * .986f, .019f, 0}, {.019f, .001f, i % 5 ? .111f : 1.24f}, 55);
    for (float z : {241.f, 251.f, 261.f}) {
      m.X = mAt(p.at({48.5f, z}), p.yaw - PI / 2);
      whiteRunners(m, int(z));
      prop(PR_LOUNGE, p.at({58, z}), p.yaw + PI / 2);
    }
    board({49, 251}, -PI / 2, "Running", 5.21f);
    // Lit wall rails for outerwear.
    m.X = p.along({92, 168}, {166, 168});
    m.st = black;
    m.box({14.8f, 1.89f, .145f}, {14.8f, 1.87f, .134f}, 16);
    m.st = red;
    m.box({14.8f, 2.53f, .31f}, {14.8f, .062f, .071f});
    shopName(m, "THE FORKS OUTDOORS", 0, 14.8f, 3.16f, .288f, 11.32f, .57f, 0xfff7e5, .24f);
    m.st = spot;
    m.box({14.8f, 2.459f, .371f}, {14.8f, .013f, .101f});
    for (int i = 0; i < 15; i++)
      prop(i % 4 ? PR_RACK : PR_FOLDED, xform(m.X, {1.14f + 1.95f * i, 0, .793f}), p.yaw);
    whiteBikes(p);
    whiteTeam(p);
    // Rolled exercise mats below the kettlebells.
    m.X = p.along({77, 192}, {77, 179});
    m.st = black;
    m.box({2.6f, 1.92f, .054f}, {2.6f, 1.9f, .054f});
    shopName(m, "FITNESS", 0, 2.6f, 2.9f, .119f, 4.73f, .51f, 0xfff6e9, .16f);
    for (int j = 0; j < 4; j++) {
      float y = .184f + .557f * j;
      m.st = steel;
      m.box({2.6f, y, .46f}, {2.57f, .023f, .351f});
      for (int i = 0; i < 16; i++) {
        float x = .26f + .31f * i;
        if (j < 2) {
          m.st = insideMall(i < 6 ? 0x518688 : i < 12 ? 0x835281 : 0x424559);
          m.cyl({x, y + .147f, .183f}, {x, y + .147f, .799f}, .124f, .124f, 10);
          m.st = white;
          m.cyl({x, y + .147f, .48f}, {x, y + .147f, .71f}, .127f, .127f, 10, false);
        } else {
          m.st = insideMall(i % 8 < 4 ? 0x913b32 : 0x2e4249);
          m.ball({x, y + .129f, .567f}, {.115f, .113f, .115f}, 8, 5);
          hoop(m, {x, y + .237f, .567f}, {0, 0, 1}, .092f, .019f, 10, 4);
        }
      }
    }
    hold(m, {0, 0, 0}, {5.2f, 2.15f, .81f}, SF_METAL);
    for (float x : {83.f, 91.f}) {
      prop(PR_FOLDED, p.at({x, 194}), p.yaw + PI / 2);
      prop(PR_DENIM, p.at({x, 208}), p.yaw + PI / 2);
    }
    for (float x : {58.f, 63.f, 68.f, 73.f})
      prop(PR_RACK, p.at({x, 275}), p.yaw);
    // The last racks run up the two sides of the triangular clearance bay.
    for (auto edge : {Mall::Line{{53, 313}, {98, 358}}, Mall::Line{{98, 358}, {128, 328}}}) {
      m.X = p.along(edge.a, edge.b);
      float w = len(edge.b - edge.a) * p.scale, yaw = atan2f(m.X.m[2], m.X.m[0]);
      m.st = black;
      m.box({w / 2, 1.86f, -.122f}, {w / 2, 1.85f, .036f}, 32);
      m.st = red;
      m.box({w / 2, 2.26f, -.166f}, {w / 2, .044f, .032f});
      for (float x = 2; x < w - 1.41f; x += 2.16f)
        prop(int(x) % 3 ? PR_DENIM : PR_RACK, xform(m.X, {x, 0, -.67f}), yaw);
    }
    for (float x : {55.f, 60.f, 65.f})
      prop(PR_FOLDED, p.at({x, 309}), p.yaw);
    // Two winter racks face the entrance.
    MB winter = front;
    winter.X = front.X * mTrans({c - 7.2f, 0, 0});
    mallSports(winter, 14.4f, false);
    board({147, 287.75f}, -PI / 2, "Hockey", 1.68f);
    board({147, 266.25f}, -PI / 2, "Snow", 1.68f);
  }
