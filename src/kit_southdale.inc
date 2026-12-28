  // The post and the projecting panels need separate collision boxes.
  void southdaleBoard(const Plaza &p, vec3 foot, float yaw) {
    MB m = mb();
    m.X = mAt(foot, yaw);
    const Finish frame = S(0x443634, M_METAL, .61f);
    m.st = frame;
    m.box({0, 2.92f, 0}, {.24f, 3.31f, .21f});
    hold(m, {-.24f, -.39f, -.21f}, {.24f, 6.23f, .21f}, SF_METAL, false);
    for (float side : {-1.f, 1.f}) {
      const vec3 r{side, 0, 0};
      MB b = facade(foot, xdir(m.X, r), xdir(m.X, {0, 0, side}));
      auto sign = [&](float x, float y, float a, const char *name, unsigned bg, unsigned ink) {
        if (side > 0) {
          b.st = frame;
          b.box({x, y, 0}, {a, .51f, .189f});
          hold(b, {x-a, y-.51f, -.22f}, {x+a, y+.51f, .22f}, SF_METAL, false);
        }
        b.st = S(bg, M_PLAIN, .72f);
        b.box({x, y, .19f}, {a-.049f, .463f, .029f});
        shopName(b, name, 0, x, y, .242f, a*2-.24f, .71f, ink, .29f);
      };
      sign(0, 6.31f, 1.36f, "Southdale", 0xeee9de, 0x872e33);
      const int rows[] = {10, 3, 8, 7, 2, 6};
      for (int i = 0; i < 6; i++) {
        const auto &f = p.front[rows[i]];
        sign(i%2 ? 1.37f : -1.37f, 5.19f - 1.1f*(i/2), 1.24f, f.name, f.panel, f.ink);
      }
      sign(0, 1.89f, 1.21f, "775", 0xf2ede5, 0x282128);
    }
  }

  void southdalePier(MB m, const TownHouse &h, float x, bool fine) {
    const float z = 2.16f, y = gTown.lift(xform(m.X, {x, 0, z})) - h.base;
    m.st = S(0xb1937d, M_PLAIN, .85f);
    m.bbox({x-.253f, y, z-.29f}, {x+.253f, 6.54f, z+.29f});
    m.st = S(0x937966, M_BRICK, .92f, 0, 1);
    m.box({x, y+.42f, z}, {.295f, .57f, .326f});
    m.st = S(0xd2bca0, M_PLAIN, .81f);
    m.box({x, y+1.02f, z}, {.31f, .056f, .34f});
    if (!fine) return;
    hold(m, {x-.29f, y-.1f, z-.32f}, {x+.29f, 6.54f, z+.32f}, SF_BRICK, false);
    m.st = S(0x504742, M_METAL, .57f);
    for (float v : {1.87f, 3.49f, 5.78f}) m.box({x, v, z+.29f}, {.252f, .014f, .016f});
    m.box({x, 5.97f, z+.41f}, {.253f, .16f, .14f});
    m.st = S(0xffebc7, M_GLOW, .69f, .56f);
    m.box({x, 5.81f, z+.41f}, {.21f, .018f, .124f});
  }

  // The high corner and the covered walk in Prime's photographs of units 5 and 6.
  void townSouthdale(const TownHouse &h, const Plaza &p, bool fine) {
    static const TownLook shell("facade=blank\nwall=b6a48d\nmat=plain\nparapet=.12\n");
    townVolume(h, shell, fine);
    townWalls(h, [&](MB m, float w, int e, vec3, vec3) {
      const Finish brick = S(0x885243, M_BRICK, .94f, 0, 1), cap = S(0x514b49, M_METAL, .56f);
      const Finish sand = S(0xd0bea2, M_PLAIN, .85f), trim = S(0xab937e, M_PLAIN, .8f);
      m.st = brick;
      m.bbox({0, -2.1f, -.06f}, {w, 3.61f, .086f});
      if (e > 0 && e < 7) return;
      if (fine) plazaWalk(m, h, w, e == 0 ? 1.61f : 2.96f);
      if (e == 0) {
        m.st = sand;
        m.bbox({0, 3.55f, 0}, {w, 6.53f, .21f});
        m.bbox({w-10, .29f, .05f}, {w-4, 2.43f, .165f});
        glassWall(m, w-10, w-4, 2.47f, 3.43f, .18f, 3, 2.47f, .96f, 4);
        m.st = cap;
        m.box({w/2, 6.57f, .11f}, {w/2, .17f, .18f});
        return;
      }
      const bool anchor = e == 7;
      const float d = anchor ? 1.23f : 2.36f;
      // Allow for the turns at the chamfers so there is no daylight through the soffit.
      float l = e == 11 ? 0 : -.74f, r = anchor ? w : w+.76f;
      const float bottom = e == 11 ? 3.18f : 2.81f;
      m.st = sand;
      m.bbox({l, bottom, -.1f}, {r, 6.59f, d});
      m.st = trim;
      m.bbox({l, bottom+.18f, d-.07f}, {r, bottom+.43f, d+.05f});
      m.st = cap;
      m.bbox({l-.04f, 6.37f, -.12f}, {r+.04f, 6.78f, d+.12f});
      m.bbox({0, bottom-.06f, .14f}, {w, bottom+.07f, .48f});
      if (fine) {
        hold(m, {0, bottom, 0}, {w, 6.69f, d}, SF_CONCRETE, false);
        m.st = S(0x9d8d78, M_PLAIN, .83f);
        for (float x = 1.54f; x < w; x += 1.54f) m.box({x, 4.97f, d}, {.012f, 1.34f, .012f});
        m.st = S(0xffefd9, M_GLOW, .72f, .45f);
        for (float x = 1.53f; x < w; x += 3.08f) m.box({x, bottom, d*.55f}, {.16f, .02f, .096f});
      }
      if (e == 11) {
        for (float x : {.32f, 10.4f, 16.7f, 27.6f, 34.4f, 40.54f}) southdalePier(m, h, x, fine);
        plazaWindow(m, h, nullptr, 38.43f, 3.83f, fine, true);
        m.st = S(0xe2ddd4, M_PLAIN, .89f);
        m.box({38.43f, 4.96f, d+.05f}, {3.46f, .67f, .093f});
        m.st = S(0x275071, M_PLAIN, .75f);
        m.box({38.43f, 1.28f, .43f}, {1.29f, .58f, .032f});
        shopName(m, "FOR LEASE", 0, 38.43f, 1.46f, .493f, 2.33f, .4f, 0xfdf8ee);
        shopName(m, "UNITS 5 & 6", 0, 38.43f, 1.03f, .493f, 1.69f, .22f, 0xfdf8ee);
      } else if (e == 10) {
        for (float x : {1.04f, 7.f, 13.61f}) southdalePier(m, h, x, fine);
      } else if (e == 9) {
        for (float x : {9.4f, 16.2f, 24.3f}) southdalePier(m, h, x, fine);
      } else if (anchor) {
        m.st = trim;
        m.bbox({-.21f, bottom-.1f, 0}, {12.51f, 7.11f, d+.28f});
        m.st = sand;
        m.box({6.15f, 6.94f, d+.29f}, {6.46f, .23f, .19f});
        for (float x : {.19f, 12.23f}) {
          m.box({x, .54f, .53f}, {.26f, 2.34f, .52f});
          if (fine) hold(m, {x-.26f, -1.83f, 0}, {x+.26f, 2.89f, 1.05f}, SF_CONCRETE);
        }
        m.st = cap;
        m.box({18.47f, 2.91f, d+.11f}, {5.97f, .21f, .35f});
        glassWall(m, 12.58f, w-.31f, -.61f, 2.7f, .18f, 3, -.61f, 3.31f, 5);
        m.st = S(0x55534d, M_METAL, .58f);
        for (int i = 0; i <= 7; i++) m.box({12.58f+1.64f*i, 1.04f, .21f}, {.044f, 1.69f, .056f});
      }
      for (size_t i = 0; i < p.front.size(); i++) {
        const auto &f = p.front[i];
        if (f.edge != e) continue;
        float x = f.x, a = f.width/2;
        plazaWindow(m, h, &h.shop[i], x, a-(anchor ? .61f : .24f), fine);
        if (e == 10 && i == 5) {
          m.st = S(0x352c28, M_PLAIN, .72f);
          m.box({x, 1.54f, .39f}, {1.41f, .31f, .034f});
          shopName(m, "ORDER PICKUP", 0, x, 1.54f, .45f, 2.53f, .4f, 0xffefcd);
          continue;
        }
        float z = anchor ? d+.39f : d+.11f;
        float b = a-(anchor ? .34f : .47f), y = anchor ? 4.86f : 4.96f;
        m.st = S(0x554940, M_METAL, .53f);
        m.box({x, y, z}, {b, anchor ? 1.04f : .76f, .105f});
        m.st = S(f.panel, M_PLAIN, .71f);
        m.box({x, y, z+.11f}, {b-.051f, anchor ? .97f : .71f, .046f});
        shopName(m, f.name, i == 3 ? 10 : 0, x, y, z+.184f, 2*b-.37f, anchor ? 1.42f : 1.14f, f.ink, .24f, !anchor);
      }
    });
  }
