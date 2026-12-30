  // The print repeats across a row, so the shelf still falls as one piece.
  static void cartonFace(MB &m, float x, float y, float z, float w, float h, unsigned colour, int count, bool bottle = false) {
    m.st = insideMall(colour, 0, bottle ? .07f : .08f);
    m.quadUV({x - w, y, z}, {x + w, y, z}, {x + w, y + h, z}, {x - w, y + h, z}, {0, 0, float(count), 1});
  }
  void mallCartons(MB m) {
    static const unsigned pack[] = {0x205e91, 0xe6b638, 0xb33432, 0x30816f, 0xe78030, 0xeae2c8, 0x843058, 0x72984b, 0x334275};
    m.st = insideMall(0x4e5358);
    m.box({0, .88f, 0}, {.874f, .88f, .072f}, 4);
    for (float x : {-.869f, .869f}) m.box({x, .88f, 0}, {.014f, .88f, .369f}, 4);
    m.box({0, .055f, 0}, {.86f, .055f, .34f}, 12);
    for (int j = 0; j < 5; j++) {
      float y = .13f + j * .33f;
      m.st = insideMall(0xcbc8bb);
      m.box({0, y - .023f, 0}, {.857f, .023f, .382f}, 3);
      for (int i = 0; i < 4; i++) {
        float x = (i - 1.5f) * .427f, h = .204f + .026f * ((3 * i + j) % 4);
        float d = .346f - .022f * ((i + j * 3) % 3);
        m.st = insideMall(pack[(i + 3 * j) % 9]);
        m.box({x, y + h / 2, 0}, {.21f, h / 2, d}, 52);
        for (float side : {-1.f, 1.f}) {
          int a = i + j * 3 + (side < 0 ? 5 : 0);
          cartonFace(m, x, y, side * d, side * .21f, h, pack[a % 9], 2 + a % 3);
          m.st = insideMall(a % 4 ? 0xfffbdf : 0xfac341);
          m.box({x, y - .023f, side * .384f}, {.047f, .019f, .002f}, side < 0 ? 47 : 31);
        }
      }
    }
    solidBox({-.883f, 0, -.382f}, {.883f, 1.76f, .382f}, SF_METAL);
  }
  void marketCoolers(MB m, const char *name, int count, unsigned colour) {
    float w = count * .935f;
    m.st = insideMall(0x303539);
    m.bbox({-w, 0, 0}, {w, 2.32f, .82f});
    hold(m, {-w, 0, 0}, {w, 2.32f, .88f}, SF_METAL);
    m.st = insideMall(colour);
    m.box({0, 3.22f, .101f}, {w, .83f, .10f});
    shopName(m, name, 5, 0, 3.23f, .21f, 7.9f, .84f, 0xfff9ef, .145f);
    m.st = insideMall(0xe9f4ff, .62f);
    m.box({0, 2.18f, .822f}, {w, .058f, .022f});
    static const unsigned colours[] = {0xf9e8be, 0xb9895d, 0xc17850, 0x506f86, 0xe8c653, 0x618670};
    for (int j = 0; j < count; j++) {
      float x = -w + .935f + j * 1.87f;
      for (int i = 0; i < 6; i++) {
        float y = .31f + i * .294f;
        for (int k : {-1, 1})
          cartonFace(m, x + k * .462f, y, .823f, .452f, .229f, colours[(2 * j + k + i + 1) % 6], 4 + i % 3, colour == 0x2a526d || (colour == 0x295779 && i < 3));
        m.st = insideMall(0xdbdacc);
        m.box({x, y - .029f, .832f}, {.915f, .018f, .01f}, 31);
      }
      m.st = insideMall(0x151c22);
      for (float f : {-.913f, 0.f, .913f}) m.box({x + f, 1.14f, .867f}, {.025f, .96f, .026f}, 28);
      m.st = insideMall(0xaab4b6);
      for (float f : {-.084f, .084f}) m.box({x + f, 1.13f, .906f}, {.016f, .38f, .016f});
    }
    m.out = &glass;
    m.st = S(0xb4d3db, M_PANE, .1f, 0, .93f);
    m.quad({-w, .21f, .85f}, {w, .21f, .85f}, {w, 2.09f, .85f}, {-w, 2.09f, .85f});
  }
  void marketBin(MB m, int type) {
    static const unsigned fruit[][3] = {
        {0xb62d29,0xda4424,0x9f2025}, {0x96b33e,0xb7be4c,0x7b9a30}, {0xe48125,0xee9824,0xdb6d0c},
        {0xebc73d,0xffda45,0xe8b32b}, {0x42703c,0x618244,0x3c6632}, {0xd4954f,0xc28139,0xd09552},
        {0xcc3f28,0xb6201a,0xe2562c}, {0x274c23,0x346129,0x365727}, {0x462a4b,0x351937,0x622f52}};
    static const char *label[] = {"APPLES","PEARS","ORANGES","LEMONS","MELONS","ONIONS","TOMATOES","AVOCADOS","EGGPLANT"};
    static const char *price[] = {"1.98","2.49","1.77","3.97","4.87","2.96","1.74","1.27","2.68"};
    const Finish trim = insideMall(0x242422), steel = insideMall(0x767b79), red = insideMall(0xab2524);
    m.st = trim;
    m.box({0, .45f, 0}, {1.07f, .302f, .39f});
    hold(m, {-1.15f, 0, -.72f}, {1.15f, 1, .72f}, SF_WOOD);
    for (float x : {-.96f, .96f}) {
      m.st = trim;
      m.box({x, .078f, 0}, {.064f, .078f, .61f});
      m.st = steel;
      m.box({x, .447f, 0}, {.046f, .319f, .67f});
    }
    m.st = steel;
    m.box({0, .16f, 0}, {1.117f, .045f, .69f});
    for (int i = -1; i <= 1; i++)
      for (int j = 0; j < 2; j++) {
        float x = .585f * i, y = .315f + j * .225f;
        m.st = insideMall(j && type % 2 ? 0x708343 : 0xbb926b);
        m.box({x, y, 0}, {.282f, .107f, .645f}, 4);
        m.st = trim;
        m.box({x, y + .052f, 0}, {.087f, .019f, .648f}, 15);
        m.st = insideMall(0xfaf4df);
        m.box({x + .186f, y, 0}, {.052f, .042f, .648f}, 15);
      }
    m.st = insideMall(0xc59159, 0, 1);
    m.box({0, .734f, 0}, {1.134f, .075f, .702f});
    m.st = trim;
    m.box({0, .838f, 0}, {1.144f, .043f, .714f}, 4);
    if (type % 3 == 1) {
      m.box({0, 1.25f, 0}, {.027f, .51f, .03f});
      m.box({0, 1.65f, 0}, {.46f, .244f, .046f});
    }
    for (int j = 0; j < 2; j++) {
      MB face = m;
      if (j) face.X = m.X * mYaw(PI);
      face.st = red;
      face.box({0, .727f, .725f}, {.206f, .111f, .012f});
      face.st = insideMall(0xf4f0df);
      face.box({0, .725f, .74f}, {.189f, .092f, .004f}, 31);
      shopName(face, price[type], 0, 0, .725f, .747f, .301f, .128f, 0x252024);
      if (type % 3 == 1) {
        face.st = red;
        face.box({0, 1.65f, .048f}, {.443f, .229f, .006f}, 31);
        shopName(face, label[type], 0, 0, 1.787f, .059f, .74f, .085f, 0xfff9e6);
        shopName(face, "$", 0, -.335f, 1.608f, .059f, .108f, .117f, 0xffda52);
        shopName(face, price[type], 0, .038f, 1.568f, .059f, .59f, .22f, 0xffda52);
      }
    }
    m.st = insideMall(fruit[type][2]);
    m.ball({0, .842f, 0}, {1.069f, .209f, .638f}, 12, 6);
    Rng r(447 + type);
    int nx = type == 4 ? 9 : 16, nz = type == 4 ? 5 : type == 8 ? 6 : 10;
    float a = 1.082f / nx, b = .656f / nz;
    for (int j = 0; j < nz; j++)
      for (int i = 0; i < nx; i++) {
        float x = (2 * i + 1 - nx) * a, z = (2 * j + 1 - nz) * b;
        float rise = .192f * (1 - x * x * .78f) * (1 - z * z * 2.17f);
        float y = .882f + rise + r.r(-.023f, .023f);
        m.st = insideMall(fruit[type][r.i(3)]);
        float h = a * (type == 1 ? 1.45f : type == 7 ? 1.28f : 1.09f);
        m.ball({x + r.r(-.019f, .019f), y, z + r.r(-.017f, .017f)}, {a * 1.17f, h, b * 1.22f}, 6, 4);
        if (type < 2 && r.chance(.39f)) {
          m.st = insideMall(0x51402f);
          m.box({x, y + h, z}, {.006f, .016f, .006f}, 12);
        }
      }
  }
  // Checkouts at the parking lot end. The middle aisle leads to the mall.
  void whiteMarket(const Mall &p) {
    MB m = mb();
    m.X = mAt(p.at({514, 158}), p.yaw + PI);
    const Finish blue = insideMall(0x284366), dark = insideMall(0x323536), pale = insideMall(0xe5dfcf);
    for (int i = 0; i < 8; i++) {
      float x = (i < 4 ? -1 : 1) * (3.2f + (i % 4) * 3.3f);
      m.st = blue;
      m.box({x, .46f, 0}, {.53f, .46f, 1.69f});
      hold(m, {x - .53f, 0, -1.69f}, {x + .53f, .95f, 1.69f}, SF_METAL);
      m.st = dark;
      m.box({x, .94f, .19f}, {.43f, .034f, 1.42f});
      m.box({x + .244f, 1.19f, .68f}, {.038f, .26f, .033f});
      m.box({x + .244f, 1.38f, .68f}, {.072f, .157f, .233f});
      m.box({x, 1.84f, 1.56f}, {.034f, .91f, .034f});
      m.st = insideMall(0x2874a4, .13f);
      m.box({x, 2.78f, 1.56f}, {.37f, .31f, .081f});
      char num[2] = {char('1' + i), 0};
      shopName(m, num, 0, x, 2.78f, 1.65f, .41f, .43f, 0xfffce5, .19f);
      MB back = m;
      back.X = m.X * mYaw(PI);
      shopName(back, num, 0, -x, 2.78f, -1.47f, .41f, .43f, 0xfffce5, .19f);
      m.st = pale;
      for (float side : {-.48f, .48f}) m.box({x + side, .963f, .18f}, {.035f, .041f, 1.47f});
      m.st = insideMall(0x62b7c5, .25f);
      m.box({x + .318f, 1.38f, .68f}, {.005f, .124f, .187f});
      m.st = dark;
      m.box({x + .32f, 1.03f, -.28f}, {.061f, .115f, .105f});
      m.st = insideMall(0xb8b6ac);
      m.box({x, .982f, -.58f}, {.35f, .012f, .19f});
      m.st = dark;
      m.box({x, .996f, -.58f}, {.185f, .005f, .126f});
      m.box({x, .201f, -1.702f}, {.438f, .113f, .009f}, 47);
      m.st = insideMall(0x48749c);
      m.box({x, .672f, -1.702f}, {.474f, .084f, .008f}, 47);
      for (int j = 0; j < 3; j++) {
        float x1 = x - .29f + j * .281f;
        m.st = insideMall(0xb59866);
        m.box({x1, 1.143f, 1.18f}, {.117f, .168f, .139f}, 4);
        m.st = insideMall(0x68543e);
        m.box({x1, 1.313f, 1.18f}, {.104f, .003f, .127f}, 55);
      }
    }
    // Long lights follow the shelving. A lower ceiling hides the mall downlights.
    m.X = mAt(p.at({487, 268}), p.yaw);
    m.st = insideMall(0xc7c7c2, .05f);
    m.bbox({-60.6f, 5.24f, -49.5f}, {60.6f, 5.33f, 49.5f}, 8);
    for (float x = -58.4f; x < 60; x += 4.f) {
      m.st = insideMall(0x908f8d);
      m.box({x, 5.181f, 0}, {.128f, .062f, 49.4f}, 8);
      m.st = insideMall(0xfffef4, .87f);
      for (int i = -8; i <= 8; i++) m.box({x, 5.105f, i * 5.8f}, {.093f, .021f, 2.57f}, 59);
    }
    for (int x : {371, 421, 471, 537, 589})
      for (int z : {235, 302, 369}) {
        m.X = mAt(p.at({float(x), float(z)}), p.yaw);
        m.st = pale;
        m.box({0, 2.65f, 0}, {.215f, 2.65f, .215f}, 12);
        hold(m, {-.22f, 0, -.22f}, {.22f, 5.32f, .22f}, SF_CONCRETE);
        m.st = blue;
        m.box({0, .56f, 0}, {.24f, .56f, .24f}, 4);
        m.box({0, 3.41f, 0}, {.22f, .328f, .22f}, 12);
      }
    int index = 0;
    for (auto &aisle : whiteAisles) {
      float a = float(aisle.x);
      index++;
      for (float z : {228.78f, 361.78f}) {
        prop(PR_STOCK, p.at({a, z}), p.yaw, aisle.print((int)z));
        m.X = mAt(p.at({a, z}), p.yaw);
        m.st = dark;
        for (float dx : {-.6f, .6f}) m.box({dx, 3.97f, 0}, {.012f, 1.307f, .012f}, 12);
        m.st = blue;
        m.box({0, 2.455f, 0}, {.885f, .278f, .043f});
        m.st = insideMall(0xf2be42);
        m.box({-.635f, 2.455f, 0}, {.246f, .277f, .047f});
        char no[] = {char('0' + index / 10), char('0' + index % 10), 0};
        for (float s : {1.f, -1.f}) {
          if (s < 0) m.X = m.X * mYaw(PI);
          shopName(m, no, 0, -.636f * s, 2.455f, .051f, .398f, .3f, 0x1d2d48);
          shopName(m, aisle.label, 0, .245f * s, 2.455f, .051f, 1.09f, .178f, 0xfffafa);
        }
      }
    }
    auto sign = [&](vec2 at, const char *name, unsigned colour) {
      m.X = mAt(p.at(at), p.yaw);
      m.st = colour ? insideMall(colour) : blue;
      m.box({0, 3.89f, 0}, {3.64f, .516f, .075f});
      m.st = dark;
      for (float x : {-2.87f, 2.87f}) m.box({x, 4.88f, 0}, {.023f, .485f, .023f}, 12);
      for (int j = 0; j < 2; j++) {
        if (j) m.X = m.X * mYaw(PI);
        shopName(m, name, 5, 0, 3.89f, .086f, 6.19f, .65f, 0xfffbec, .155f);
      }
    };
    sign({362, 222}, "Fresh produce", 0x356346);
    sign({390, 372}, "Grocery", 0x356346);
    sign({447, 372}, "Household", 0);
    sign({493, 372}, "Home", 0);
    sign({572, 372}, "Kitchen", 0x8c3d3f);
    sign({615, 372}, "Apparel", 0);
    sign({514, 164}, "Checkout", 0x226596);
    sign({416, 173}, "Grocery", 0x356346);
    sign({472, 173}, "Health & beauty", 0x226596);
    sign({590, 192}, "Apparel", 0);
    sign({514, 387}, "Mall entrance", 0x226596);
    for (int i = 0; i < 9; i++) {
      m.X = mAt(p.at({350.f + 11 * (i / 3), 190.f + 5.8f * (i % 3)}), p.yaw + PI / 2);
      marketBin(m, i);
    }
    for (int j = 0; j < 4; j++) {
      const char *names[] = {"Dairy", "Cheese", "Frozen food", "Ice cream"};
      m.X = mAt(p.at({335, 195.f + 55 * j}), p.yaw - PI / 2);
      marketCoolers(m, names[j], 11, j < 2 ? 0x295779 : 0x3c6873);
    }
    m.X = mAt(p.at({397, 144}), p.yaw);
    marketCoolers(m, "Fresh food", 21, 0x356346);
    m.X = mAt(p.at({407, 393}), p.yaw + PI);
    marketCoolers(m, "Drinks", 28, 0x2a526d);
  }
