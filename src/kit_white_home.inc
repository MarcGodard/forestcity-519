  // Each display opens onto the aisle. The second set uses the other side of the wall.
  void whiteRoom(const Mall &p, const WhiteRoom &room) {
    MB m = mb();
    float turn = p.yaw + (room.north ? PI : 0);
    m.X = mAt(p.at(room.at), turn);
    const Finish black = insideMall(0x262829), white = insideMall(0xfaf6eb), oak = insideMall(0xc7996c, 0, 1),
                 fabric = insideMall(room.fabric), light = insideMall(0xffedbe, .51f);
    bool kitchen = room.style == WhiteRoom::KITCHEN, bed = room.style == WhiteRoom::BED;
    auto box = [&](vec3 at, vec3 half, Finish f, int surface = SF_WOOD) {
      m.st = f;
      m.box(at, half, 4);
      hold(m, at - half, at + half, surface);
    };
    m.st = kitchen ? insideMall(0xd7cbb9, 0, .25f) : insideMall(bed ? 0x966e4c : 0xbb926c, 0, .94f);
    m.box({0, .014f, 2.45f}, {3.25f, .003f, 2.45f}, 55);
    box({0, 1.39f, .055f}, {3.25f, 1.39f, .054f}, insideMall(room.wall));
    box({-3.18f, 1.39f, 1.22f}, {.07f, 1.39f, 1.11f}, insideMall(room.wall));
    m.st = white;
    m.box({0, .08f, .125f}, {3.11f, .08f, .019f});
    m.box({0, 2.78f, .125f}, {3.25f, .052f, .16f});
    m.st = light;
    m.box({0, 2.714f, .209f}, {3.06f, .015f, .047f}, 8);
    // Wide paper shades, pulled low over the tables.
    float y = bed ? 2.24f : 1.94f;
    m.st = black;
    m.cyl({0, y, 2.28f}, {0, 5.33f, 2.28f}, .012f, .012f, 5);
    m.st = light;
    m.cyl({0, y, 2.28f}, {0, y + .18f, 2.28f}, .32f, .437f, 14);
    m.cyl({0, y + .18f, 2.28f}, {0, y + .42f, 2.28f}, .437f, .23f, 14);
    m.st = white;
    for (int i = 0; i < 5; i++) {
      float r = i <= 2 ? .336f + .056f * i : .448f - .077f * (i - 2);
      m.cyl({0, y + .09f * i, 2.28f}, {0, y + .09f * i + .012f, 2.28f}, r, r, 14);
    }
    // One price card per set with the matching aisle number.
    const char *item[] = {"Loveseat", "Bed frame", "Dining set", "Island"};
    const char *price[] = {"$499", "$249", "$349", "$199"};
    m.st = black;
    m.box({-3.086f, 1.56f, 2.39f}, {.306f, .411f, .034f});
    m.st = white;
    m.box({-3.086f, 1.56f, 2.427f}, {.296f, .397f, .006f});
    shopName(m, item[room.style], 0, -3.086f, 1.81f, 2.439f, .48f, .1f, 0x253636);
    shopName(m, price[room.style], 0, -3.086f, 1.53f, 2.439f, .51f, .203f, 0x292524);
    char label[] = "AISLE 1";
    label[6] += room.style;
    m.st = insideMall(0xb83732);
    m.box({-3.086f, 1.259f, 2.439f}, {.29f, .091f, .004f});
    shopName(m, label, 0, -3.086f, 1.26f, 2.446f, .41f, .092f, 0xffffff);
    auto table = [&](float x, float z, float h, float a, float b) {
      m.st = oak;
      m.box({x, h - .025f, z}, {a, .025f, b});
      for (float i : {x - a + .06f, x + a - .06f})
        for (float j : {z - b + .06f, z + b - .06f}) m.box({i, h * .5f, j}, {.035f, h * .5f, .035f}, 12);
      hold(m, {x - a, 0, z - b}, {x + a, h, z + b}, SF_WOOD);
    };
    auto lamp = [&](float x, float h) {
      m.st = black;
      m.cyl({x, h, .61f}, {x, h + .044f, .61f}, .145f, .119f, 9);
      m.cyl({x, h, .61f}, {x, h + .45f, .61f}, .022f, .022f, 6);
      m.st = light;
      m.cyl({x, h + .29f, .61f}, {x, h + .59f, .61f}, .194f, .156f, 10);
    };
    if (kitchen) {
      box({0, .448f, .481f}, {2.61f, .448f, .355f}, black);
      m.st = oak;
      m.box({0, .912f, .496f}, {2.631f, .034f, .39f});
      for (int i = -3; i <= 3; i++) {
        float x = i * .74f;
        m.st = fabric;
        m.box({x, .484f, .85f}, {.367f, .396f, .021f}, 16);
        m.box({x, 1.965f, .344f}, {.367f, .429f, .222f}, 16);
        m.st = black;
        for (float h : {.807f, 1.63f}) m.box({x, h, h < 1 ? .89f : .58f}, {.112f, .014f, .023f});
        m.st = light;
        m.box({x, 1.523f, .476f}, {.36f, .013f, .04f});
      }
      m.st = black;
      m.box({-.74f, .959f, .5f}, {.48f, .014f, .31f});
      m.box({-.74f, .493f, .895f}, {.33f, .302f, .039f});
      m.st = insideMall(0xb2b3b3);
      m.box({-.74f, .72f, .942f}, {.29f, .029f, .02f});
      for (float x : {-1.13f, -.69f, -.32f}) {
        m.cyl({x, .966f, .556f}, {x, 1.11f, .556f}, .137f, .146f, 10);
        m.st = black;
        m.box({x, 1.1f, .556f}, {.191f, .016f, .023f});
        m.st = white;
      }
      m.box({1.21f, .954f, .577f}, {.419f, .016f, .261f});
      m.st = black;
      m.box({1.21f, .974f, .577f}, {.363f, .006f, .215f});
      m.box({1.21f, 1.133f, .302f}, {.024f, .193f, .024f});
      m.box({1.21f, 1.31f, .418f}, {.024f, .018f, .123f});
      prop(PR_KITCHEN, xform(m.X, {0, 0, 2.46f}), turn);
      return;
    }
    m.st = insideMall(bed ? 0xdbccac : 0x534f49, 0, .87f);
    m.box({0, .019f, 2.21f}, {1.81f, .002f, 1.45f}, 55);
    m.st = insideMall(bed ? 0x89837a : 0xbcaaa0);
    for (float s : {-1.f, 1.f})
      for (float d : {1.25f, 1.31f}) m.box({0, .0215f, 2.21f + s * d}, {1.81f, .0005f, .014f}, 55);
    // Framed prints above the headboard or sofa.
    for (float x : {-.51f, .51f}) {
      m.st = black;
      m.box({x, 1.83f, .156f}, {.426f, .536f, .044f});
      m.st = white;
      m.box({x, 1.83f, .204f}, {.404f, .514f, .006f});
      m.st = insideMall(x > 0 ? 0x929b8b : 0xe0c591);
      m.box({x, 1.83f, .214f}, {.32f, .413f, .005f}, 31);
      m.st = fabric;
      m.cyl({x - .08f, 1.96f, .219f}, {x - .08f, 1.96f, .226f}, .145f, .145f, 16);
      m.quad({x - .32f, 1.417f, .227f}, {x + .32f, 1.417f, .227f}, {x + .32f, 1.64f, .227f}, {x - .32f, 1.845f, .227f});
    }
    if (bed) {
      box({0, .218f, 1.38f}, {.893f, .218f, 1.147f}, oak);
      box({0, .566f, .256f}, {.922f, .566f, .094f}, oak);
      m.st = white;
      m.roundBox({0, .508f, 1.442f}, {.865f, .101f, 1.059f}, .081f);
      m.st = fabric;
      m.roundBox({0, .603f, 1.734f}, {.959f, .094f, .845f}, .079f);
      hold(m, {-.952f, .414f, .885f}, {.952f, .689f, 2.58f}, SF_WOOD);
      m.st = white;
      m.roundBox({0, .706f, 1.065f}, {.959f, .048f, .16f}, .045f);
      for (float s : {-1.f, 1.f}) {
        m.st = white;
        m.roundBox({s * .422f, .726f, .642f}, {.388f, .136f, .247f}, .117f);
        box({s * 1.367f, .256f, .531f}, {.319f, .256f, .339f}, oak);
        lamp(s * 1.367f, .514f);
      }
    } else if (room.style == WhiteRoom::LIVING) {
      prop(PR_LOUNGE, xform(m.X, {0, 0, .652f}), turn);
      prop(PR_LOUNGE, xform(m.X, {-1.676f, 0, 1.84f}), turn - PI / 2);
      table(0, 2.18f, .437f, .87f, .405f);
      table(1.49f, .603f, .585f, .326f, .341f);
      lamp(1.49f, .585f);
      for (int i = 0; i < 3; i++) {
        m.st = i == 1 ? white : fabric;
        m.box({.32f, .46f + i * .046f, 2.12f}, {.121f, .022f, .156f});
      }
    } else {
      table(0, 2.25f, .759f, .981f, .471f);
      for (float x : {-.466f, .466f})
        for (float s : {-1.f, 1.f}) {
          float z = 2.25f + s * .71f;
          m.st = white;
          m.cyl({x, .76f, 2.25f + s * .261f}, {x, .794f, 2.25f + s * .261f}, .11f, .138f, 9);
          table(x, z, .465f, .224f, .22f);
          m.st = fabric;
          m.roundBox({x, .752f, z + .2f * s}, {.222f, .297f, .032f}, .031f);
          hold(m, {x - .224f, .46f, z + s * .2f - .031f}, {x + .224f, 1.045f, z + s * .2f + .031f}, SF_WOOD);
        }
    }
    // Cube storage with a mix of doors and open shelves.
    box({2.53f, .851f, .377f}, {.542f, .851f, .234f}, oak);
    for (int i = 0; i < 12; i++) {
      float x = 2.53f + (i % 3 - 1) * .35f, h = .313f + .37f * (i / 3);
      m.st = i % 4 == 1 ? fabric : black;
      m.box({x, h, .621f}, {.161f, .172f, .01f}, 16);
      if (i % 4 == 1) continue;
      for (int j = 0; j < i % 5; j++) {
        m.st = j % 2 ? white : fabric;
        m.box({x - .113f + j * .06f, h - .058f, .649f}, {.026f, .108f, .018f}, 16);
      }
    }
  }
  void whitePacks(MB m, int row, bool south) {
    const Finish steel = insideMall(0x596470), beam = insideMall(0xc46235), label = insideMall(0xfff9e7);
    Rng r(1849 + row * 73 + south);
    // Both faces carry the same bin number.
    for (int j = 0; j <= 5; j++) {
      float x = j * 2.45f - 6.125f;
      m.st = steel;
      for (float s : {-.54f, .54f}) m.box({x, 1.965f, s}, {.047f, 1.965f, .048f}, 4);
      for (float y : {.154f, 1.11f, 2.07f, 3.03f}) m.box({x, y, 0}, {.042f, .039f, .51f});
    }
    hold(m, {-6.17f, 0, -.591f}, {6.17f, 3.93f, .591f}, SF_METAL, false);
    for (int level = 0; level < 4; level++) {
      float y = .184f + level * .96f;
      m.st = beam;
      m.box({0, y - .064f, 0}, {6.121f, .064f, .579f});
      for (int j = 0; j < 5; j++) {
        float x = (j - 2) * 2.45f;
        int n = 1 + (row + level + j) % 3;
        int bin = 1 + j + 5 * south + level * 10;
        char number[] = {char('0' + bin / 10), char('0' + bin % 10), 0};
        for (int i = 0; i < n; i++) {
          float a = 1.15f / n, u = x + (2 * i + 1 - n) * a;
          int count = r.r(0, 1) > .2f ? 2 + (i + level + j) % 3 : 1;
          float h = r.r(.233f, .366f) / count, d = r.r(.37f, .498f);
          for (int k = 0; k < count; k++) {
            float v = y + h * (2 * k + 1);
            m.st = insideMall(k % 2 ? 0xc3a57e : 0xb99669);
            m.box({u, v, 0}, {a - .021f, h - .004f, d}, 4);
            m.st = label;
            for (float s : {-1.f, 1.f}) m.box({u + .51f * a, v, s * (d + .002f)}, {.096f, .044f, .002f}, s > 0 ? 31 : 47);
          }
        }
        MB face = m;
        for (float s : {1.f, -1.f}) {
          if (s < 0) face.X = m.X * mYaw(PI);
          face.st = label;
          face.box({s * x, y - .063f, .583f}, {.214f, .059f, .005f}, 31);
          shopName(face, number, 0, s * x - .113f, y - .063f, .591f, .141f, .088f, 0x252525);
          face.st = steel;
          for (float h : {-.017f, .017f}) face.box({s * x + .083f, y - .063f + h, .591f}, {.084f, .008f, .001f}, 31);
        }
      }
    }
    for (float s : {1.f, -1.f}) {
      MB end = m;
      end.X = m.X * mAt({s * 6.192f, 0, 0}, -s * PI / 2);
      end.st = insideMall(0xb23428);
      end.box({0, 3.233f, 0}, {.56f, .66f, .046f});
      char no[] = {char('1' + row), 0};
      shopName(end, "AISLE", 0, 0, 3.658f, .052f, .71f, .195f, 0xfffbf1);
      shopName(end, no, 0, 0, 3.08f, .052f, .65f, .784f, 0xfffbf1);
    }
  }
  void whitePickup(const Mall &p) {
    MB m = mb();
    const Finish paint = insideMall(0xeee9dd), teal = insideMall(0x214b5a), black = insideMall(0x282728),
                 steel = insideMall(0xb7b9b6), yellow = insideMall(0xffb135);
    auto board = [&](vec2 at, float angle, float h, float w, const char *text) {
      m.X = mAt(p.at(at), p.yaw + angle);
      m.st = teal;
      m.box({0, h, 0}, {w, .448f, .047f});
      m.st = yellow;
      m.box({0, h - .397f, .051f}, {w, .034f, .007f});
      shopName(m, text, 0, 0, h + .02f, .057f, w * 1.8f, .424f, 0xfffbe9, .16f);
    };
    // Keep the middle of receiving clear from the dock to the shop.
    for (float x : {445.f, 458.f, 470.f, 488.f, 501.f, 510.f})
      for (float z : {699.f, 722.f}) {
        mallPallet(p, {x, z}, .072f * sinf(x));
        mallPallet(p, {x + 3.6f, z}, 0);
      }
    m.X = p.along({440, 711}, {521, 711});
    m.st = insideMall(0x88877e, .02f, .63f);
    m.box({16.2f, .015f, 0}, {16.18f, .009f, 6.66f}, 55);
    for (float s : {-1.f, 1.f}) {
      m.st = yellow;
      // The corner of the loading bay cuts into the south side of the lane.
      float z = s * 1.82f;
      m.box({18.8f, .028f, z}, {13.58f, .003f, .046f}, 55);
      m.quad({0, .031f, z - 2.97f}, {0, .031f, z - 2.85f}, {5.22f, .031f, z + .046f}, {5.22f, .031f, z - .046f});
      m.st = steel;
      m.cyl({0, 3.97f, s}, {32.39f, 3.97f, s}, .134f, .134f, 9);
    }
    m.st = yellow;
    m.box({9, .028f, 0}, {.5f, .003f, .057f}, 55);
    m.quad({8.1f, .031f, 0}, {8.5f, .031f, .27f}, {8.5f, .031f, -.27f}, {8.5f, .031f, -.27f});
    board({521.4f, 712.5f}, -PI / 2, 3.46f, 2.13f, "Staff only");
    m.st = black;
    for (float s : {-1.73f, 1.73f}) m.box({s, 4.61f, 0}, {.021f, .705f, .021f});
    board({512, 728.35f}, 0, 2.86f, 3.38f, "Exchanges and returns");
    m.st = teal;
    m.box({0, .49f, 2.56f}, {2.08f, .49f, .424f}, 4);
    hold(m, {-2.08f, 0, 2.14f}, {2.08f, 1.04f, 2.98f}, SF_WOOD);
    m.st = paint;
    m.box({0, 1.02f, 2.56f}, {2.13f, .04f, .49f});
    for (float s : {-1.31f, 1.31f}) {
      m.st = black;
      m.box({s, 1.19f, 2.58f}, {.036f, .13f, .042f});
      m.box({s, 1.416f, 2.58f}, {.284f, .166f, .037f});
      m.st = steel;
      m.box({s, 1.409f, 2.621f}, {.102f, .022f, .007f});
      m.st = insideMall(0x676969);
      m.box({s + .384f, 1.12f, 2.73f}, {.091f, .061f, .096f});
      m.st = insideMall(0x64bac2, .21f);
      m.box({s + .384f, 1.119f, 2.83f}, {.076f, .047f, .006f});
    }
    board({504.5f, 752}, -PI / 2, 2.97f, 4.42f, "Order pickup");
    m.st = black;
    m.box({0, 1.2f, .32f}, {4.42f, 1.2f, .345f}, 4);
    hold(m, {-4.42f, 0, -.024f}, {4.42f, 2.4f, .69f}, SF_METAL);
    for (int i = 0; i < 13; i++) {
      float x = (i - 6) * .677f;
      if (i == 6) {
        m.st = teal;
        m.box({0, 1.21f, .667f}, {.33f, 1.18f, .019f}, 31);
        m.st = insideMall(0x78c8cf, .32f);
        m.box({0, 1.46f, .69f}, {.212f, .274f, .008f});
        shopName(m, "Scan code", 0, 0, 1.46f, .704f, .373f, .067f, 0x183746);
        continue;
      }
      for (int j = 0; j < 4; j++) {
        float y = .356f + .578f * j;
        m.st = i % 3 ? paint : steel;
        m.box({x, y, .669f}, {.333f, .284f, .019f}, 31);
        int n = i * 4 + j + 1;
        char label[] = {char('0' + n / 10), char('0' + n % 10), 0};
        shopName(m, label, 0, x - .216f, y + .197f, .696f, .121f, .066f, 0x182732);
        m.st = black;
        m.box({x + .267f, y, .699f}, {.026f, .074f, .021f});
      }
    }
    // Flat carts nest with their handles staggered.
    auto carts = [&](vec2 at, float turn, int n) {
      m.X = mAt(p.at(at), p.yaw + turn);
      for (int i = 0; i < n; i++) {
        float z = i * .391f;
        m.st = steel;
        for (float x : {-.285f, .285f}) {
          m.box({x, .598f, z}, {.019f, .421f, .019f});
          m.box({x, .186f, z - .142f}, {.019f, .025f, .17f});
          m.st = black;
          for (float a : {z, z - .268f}) m.cyl({x - .022f, .071f, a}, {x + .022f, .071f, a}, .071f, .071f, 9);
          m.st = steel;
        }
        m.box({0, .185f, z - .139f}, {.265f, .024f, .167f});
        m.st = yellow;
        m.cyl({-.3f, 1.02f, z}, {.3f, 1.02f, z}, .026f, .026f, 8);
      }
      m.st = steel;
      m.box({0, .184f, -.681f}, {.305f, .036f, .378f});
      m.st = black;
      for (float x : {-.243f, .243f}) m.cyl({x - .022f, .071f, -.958f}, {x + .022f, .071f, -.958f}, .071f, .071f, 9);
      hold(m, {-.31f, 0, -1.056f}, {.31f, 1.046f, (n - 1) * .391f + .033f}, SF_METAL);
    };
    for (float x : {508.f, 510.f, 512.f}) carts({x, 775}, PI, 7);
    for (float x : {650.f, 652.f}) carts({x, 741}, 0, 5);
    board({511, 780.3f}, PI, 2.39f, 2.56f, "Cart return");
    board({602, 780.2f}, PI, 2.85f, 6.7f, "Linens and storage");
    for (float x : {569.f, 587.f, 605.f, 623.f, 641.f}) mallPallet(p, {x, 775}, 0);
    for (int i = 0; i < 4; i++) {
      float x = 661.f + i * 17;
      const char *items[] = {"Sofas", "Bedrooms", "Dining", "Kitchens"};
      board({x, 780}, PI, 3.14f, 2.41f, items[i]);
    }
  }

  void whiteBistro(const Mall &p) {
    MB m = mb();
    m.X = p.along({665, 651}, {690, 682});
    float w = len(p.at({665, 651}) - p.at({690, 682}));
    m.st = insideMall(0x64796e);
    m.box({w * .5f, 2.06f, .098f}, {w * .5f, 2.06f, .016f}, 31);
    m.st = insideMall(0xd3af7b, 0, 1);
    for (float x = .103f; x < w; x += .175f) m.box({x, .63f, .143f}, {.073f, .63f, .032f}, 28);
    m.box({w * .5f, 1.274f, .169f}, {w * .5f, .023f, .079f});
    for (int i = 0; i < 4; i++) {
      float x = 2.f + 3.84f * i;
      m.st = insideMall(0x333332);
      m.box({x, 2.61f, .159f}, {1.068f, .932f, .036f});
      m.st = insideMall(0xfff3d7);
      m.box({x, 2.61f, .199f}, {1.038f, .904f, .006f}, 31);
      unsigned sky[] = {0xdbc68b, 0xa3b3b0, 0xe6b590, 0xbbc4ac};
      m.st = insideMall(sky[i]);
      m.box({x, 2.61f, .21f}, {.961f, .827f, .006f}, 31);
      m.st = insideMall(i % 2 ? 0xffefb4 : 0xc36a47);
      m.cyl({x + .41f, 2.89f, .216f}, {x + .41f, 2.89f, .223f}, .296f, .296f, 24);
      for (int j = 0; j < 3; j++) {
        float z = .229f + j * .007f;
        m.st = insideMall(j ? j == 1 ? 0x49655f : 0x254645 : 0x869983);
        auto ridge = [&](int k) {
          float u = .12f * k;
          return vec3{x + u, 2.67f - j * .24f + .145f * cosf(4 * u + 3 * j + i), z};
        };
        for (int k = -8; k < 8; k++) {
          vec3 a = ridge(k), b = ridge(k + 1);
          m.quad({a.x, 1.781f, z}, {b.x, 1.781f, z}, b, a);
        }
      }
    }
    mallPlants(m, 4.05f, .53f, 1.49f);
    mallPlants(m, 10.52f, .53f, 1.97f);
    mallAmenity(p, {681, 679}, PI / 4, 0);
    m.X = mAt(p.at({657, 651}), p.yaw);
    m.st = insideMall(0x214b5a);
    m.box({0, 1.78f, .117f}, {3.15f, 1.78f, .036f});
    shopName(m, "Coffee and soft drinks", 0, 0, 2.57f, .159f, 5.18f, .315f, 0xfff9e7);
    m.st = insideMall(0xc49868, 0, 1);
    m.box({0, .45f, .591f}, {3.15f, .45f, .431f}, 4);
    hold(m, {-3.15f, 0, .16f}, {3.15f, .94f, 1.025f}, SF_WOOD);
    m.st = insideMall(0xf4ede3);
    m.box({0, .923f, .59f}, {3.18f, .031f, .449f});
    for (float x : {-2.1f, -.58f, 1.08f}) {
      m.st = insideMall(0x323332);
      m.box({x, 1.539f, .47f}, {.646f, .586f, .238f});
      m.box({x, 1.879f, .73f}, {.646f, .247f, .154f});
      hold(m, {x - .646f, .95f, .232f}, {x + .646f, 2.12f, .88f}, SF_METAL);
      for (int i = 0; i < 5; i++) {
        float u = x + (i - 2) * .239f;
        unsigned flavour[] = {0xb23736, 0x286687, 0x62a349, 0xdc8e35, 0x8b4171};
        m.st = insideMall(x > 0 ? 0x866045 : flavour[i], .18f);
        m.box({u, 1.864f, .889f}, {.112f, .192f, .012f});
        m.st = insideMall(0xc6c3bf);
        m.cyl({u, 1.639f, .789f}, {u, 1.566f, .789f}, .046f, .025f, 7);
        m.box({u, 1.46f, .72f}, {.032f, .123f, .016f});
      }
    }
    m.st = insideMall(0xffeed6);
    for (float x : {2.16f, 2.32f, 2.48f})
      for (int j = 0; j < 9; j++)
        m.cyl({x, .96f + .033f * j, .602f}, {x, 1.13f + .033f * j, .602f}, .042f, .064f, 10);
  }

  // From pictures of the September opening and the October plan. The old store
  // keeps a concrete floor. The white light grid sits below the exposed services.
  void whiteFurniture(const Mall &p) {
    MB m = mb();
    const Finish paint = insideMall(0xe6e7e4), teal = insideMall(0x214b5a), black = insideMall(0x282728);
    auto grid = [&](vec2 start, int nx, int nz, float d) {
      m.X = mAt(p.at(start), p.yaw);
      float w = nx * 4.f, pitch = d / nz;
      m.st = insideMall(0x837e76);
      m.bbox({0, 5.33f, 0}, {w, 5.35f, d}, 59);
      m.st = insideMall(0xb6b4ae);
      m.bbox({0, .004f, 0}, {w, .009f, d}, 55);
      for (int i = 0; i <= nx; i++) {
        float x = i * 4.f;
        if (i % 4 == 1) {
          m.st = insideMall(0xa19f9c);
          m.cyl({x, 5.218f, 0}, {x, 5.218f, d}, .219f, .219f, 8);
        }
        m.st = paint;
        if (i || start.x == 521) m.box({x, 4.864f, d * .5f}, {.066f, .101f, d * .5f}, 8);
        if (i == nx) continue;
        m.st = black;
        m.box({x + 2, 4.948f, d * .5f}, {.049f, .051f, d * .5f}, 8);
        m.st = insideMall(0xfff2da, .96f);
        for (int j = 0; j < nz; j++) m.box({x + 2, 4.87f, pitch * (j + .5f)}, {.071f, .033f, 1.27f}, 8);
      }
      m.st = paint;
      for (int i = 0; i <= nz; i++) m.box({w * .5f, 4.853f, i * pitch}, {w * .5f, .1f, .057f}, 8);
    };
    grid({521, 651}, 14, 13, 51.86f);
    grid({661, 682}, 6, 10, 39.34f);
    m.X = mAt(p.at({661, 651}), p.yaw);
    m.st = insideMall(0xb6b4ae);
    m.quad({0, .009f, 0}, {0, .009f, 12.4f}, {11.6f, .009f, 12.4f}, {1.6f, .009f, 0});
    m.bbox({24, .004f, 12.4f}, {26.4f, .009f, 51.74f}, 55);
    m.X = mAt(p.at({504, 728}), p.yaw);
    m.bbox({-.23f, .004f, 0}, {6.8f, .009f, 21.1f}, 55);
    whitePickup(p);
    whiteBistro(p);
    for (auto &room : whiteRooms) whiteRoom(p, room);
    for (int i = 0; i < 4; i++)
      for (bool south : {false, true}) {
        m.X = mAt(p.at({661.f + i * 17, south ? 755.f : 706.f}), p.yaw + PI / 2);
        whitePacks(m, i, south);
      }
    for (float x : {654.f, 661.f, 668.f})
      for (float z : {666.f, 675.f}) prop(PR_CAFE, p.at({x, z}), p.yaw);
    auto sign = [&](vec2 at, const char *words, bool cross = false) {
      m.X = mAt(p.at(at), p.yaw + (cross ? PI / 2 : 0));
      m.st = teal;
      m.box({0, 3.461f, 0}, {2.427f, .401f, .053f});
      m.st = black;
      for (float x : {-2.f, 2.f}) m.box({x, 4.59f, 0}, {.013f, .74f, .013f}, 12);
      for (int i = 0; i < 2; i++) {
        if (i) m.X = m.X * mYaw(PI);
        shopName(m, words, 0, 0, 3.457f, .061f, 4.37f, .411f, 0xfff7de, .13f);
      }
    };
    sign({594, 671}, "Showroom");
    sign({594, 724}, "Marketplace");
    sign({651, 729}, "Self serve", true);
    sign({545, 737}, "Checkout");
    sign({545, 776}, "Parking lot");
    sign({528, 722}, "Returns", true);
    sign({632, 683}, "Snack bar");
    for (float x : {527.f, 536.f, 554.f}) {
      m.X = mAt(p.at({x, 753}), p.yaw + PI);
      m.st = teal;
      m.box({0, .453f, 0}, {.49f, .453f, .965f}, 4);
      hold(m, {-.49f, 0, -.97f}, {.49f, 1.45f, .97f}, SF_METAL);
      m.st = paint;
      m.box({0, .919f, 0}, {.502f, .034f, .976f});
      m.st = black;
      m.box({0, 1.21f, 0}, {.039f, .26f, .043f});
      m.box({0, 1.366f, .071f}, {.292f, .217f, .049f});
      m.box({0, .965f, .46f}, {.163f, .019f, .143f});
      m.st = insideMall(0x78c8cf, .32f);
      m.box({0, 1.366f, .123f}, {.258f, .191f, .004f}, 31);
      shopName(m, "Self checkout", 0, 0, 1.367f, .131f, .441f, .053f, 0x183746);
      m.st = insideMall(0x9d2825, .26f);
      m.box({0, .987f, .46f}, {.14f, .004f, .109f}, 55);
      m.st = black;
      m.box({.391f, 1.857f, -.737f}, {.023f, .907f, .023f});
      m.st = teal;
      m.box({.391f, 2.78f, -.737f}, {.28f, .313f, .046f});
      m.st = insideMall(0x9bd391, .62f);
      m.box({.391f, 3.11f, -.737f}, {.268f, .032f, .042f});
      shopName(m, x == 527 ? "1" : x == 536 ? "2" : "3", 0, .391f, 2.78f, -.682f, .38f, .441f, 0xfff9e7);
    }
  }
