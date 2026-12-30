  // The shallow arches sit in front of the straight coping, at the ends and over the two middle shops.
  void oakridgeArch(MB m, float left, float right) {
    const float a = (right-left)/2, x = left+a;
    m.st = S(0x928868, M_PLAIN, .89f);
    m.bbox({left, 4.36f, -.47f}, {right, 7.83f, .51f});
    m.st = S(0xdfcfa8, M_PLAIN, .85f);
    auto arch = [&](float t) { return vec3{x+t*(a-.62f), 7.39f-1.66f*t*t, .538f}; };
    vec3 u = arch(-1);
    for (int i = 1; i <= 18; i++) {
      vec3 v = arch(i/9.f-1);
      m.quad({u.x, 4.36f, u.z}, {v.x, 4.36f, v.z}, v, u);
      u = v;
    }
    m.st = S(0xaf6754, M_PLAIN, .79f);
    for (float side : {-1.f, 1.f}) m.box({x+side*(a-.33f), 6.01f, .36f}, {.34f, 1.69f, .27f});
    m.st = S(0xab9f7d, M_PLAIN, .72f);
    m.box({x, 7.63f, .16f}, {a+.16f, .139f, .69f});
    m.st = S(0xe9ddbf, M_PLAIN, .71f);
    m.box({x, 7.91f, .13f}, {a+.12f, .153f, .6f});
  }

  void oakridgeAwning(MB m, float x, float a, bool fine) {
    float l = x-a+.082f, r = x+a-.082f;
    m.st = S(0x3b485c, M_PLAIN, .78f);
    m.quad({l, 3.77f, 1.78f}, {r, 3.77f, 1.78f}, {r, 4.4f, .27f}, {l, 4.4f, .27f});
    m.st = S(0x293446, M_PLAIN, .8f);
    m.bbox({l, 3.55f, .24f}, {r, 3.77f, 1.78f}, 8);
    m.quad({l, 3.75f, .25f}, {l, 3.75f, 1.78f}, {l, 4.4f, .25f}, {l, 4.4f, .25f});
    m.quad({r, 3.75f, 1.78f}, {r, 3.75f, .25f}, {r, 4.4f, .25f}, {r, 4.4f, .25f});
    if (!fine) return;
    for (float d = l+1.45f; d < r-.3f; d += 1.45f)
      strut(m, {d, 3.771f, 1.78f}, {d, 4.401f, .27f}, .013f, .013f);
  }

  void oakridgeShops(MB m, const TownHouse &h, const Plaza &p, float w, int e, bool fine) {
    if (e > 1 && e != 5) return;
    if (fine) plazaWalk(m, h, w, 2.38f);
    m.st = S(0x998267, M_BRICK, .94f, 0, 1);
    m.bbox({0, -1.05f, -.1f}, {w, 4.41f, .17f});
    m.st = S(0xdccba7, M_PLAIN, .86f);
    m.bbox({0, 4.37f, -.16f}, {w, 6.77f, .29f});
    m.st = S(0x9b906f, M_PLAIN, .8f);
    m.box({w/2, 6.56f, .14f}, {w/2, .34f, .24f});
    m.st = S(0xe5d8ba, M_PLAIN, .73f);
    m.box({w/2, 6.91f, .11f}, {w/2+.07f, .086f, .32f});
    if (fine) {
      m.st = S(0xab9d7d, M_PLAIN, .8f);
      for (float x = 1.8f; x < w; x += 1.8f) m.box({x, 5.31f, .29f}, {.012f, .94f, .012f});
      for (float y : {4.95f, 5.64f}) m.box({w/2, y, .29f}, {w/2, .012f, .011f});
    }
    if (e == 1) {
      oakridgeArch(m, w-11.2f, w);
      oakridgeAwning(m, w-5.6f, 5.6f, fine);
      shopName(m, "GORDONS", 10, w-5.6f, 5.59f, .63f, 6.13f, 1.11f, 0x18243e);
      for (float x : {w-8.7f, w-7.16f}) glassWall(m, x, x+1.36f, .31f, 3.52f, .23f, 3, .31f, 3.21f, 1);
      return;
    }
    if (e == 0) {
      oakridgeArch(m, 0, 11.2f);
      oakridgeArch(m, 37, 50);
      oakridgeArch(m, 72.38f, w);
    }
    for (size_t i = 0; i < p.front.size(); i++) {
      const auto &f = p.front[i];
      if (f.edge != e) continue;
      float a = f.width/2, x = f.x;
      bool raised = e == 0 && (x < 11 || (x > 37 && x < 50) || x > 72);
      float z = raised ? .64f : .38f, y = raised ? 5.39f : 5.29f;
      if (i == 0) y = 5.84f;
      plazaWindow(m, h, &h.shop[i], x, a-.31f, fine);
      m.st = S(0x9d876c, M_BRICK, .93f, 0, 1);
      for (float d : {x-a+.14f, x+a-.14f}) m.box({d, 1.87f, .19f}, {.14f, 2.48f, .29f});
      oakridgeAwning(m, x, a, fine);
      if (f.panel) {
        m.st = S(f.panel, M_PLAIN, .63f);
        m.box({x, y, z}, {a-.52f, .66f, .088f});
        z += .14f;
      }
      int font = f.trade == 'j' || f.trade == 'g' || f.trade == 'G' ? 10 : 0;
      float width = std::min(7.4f, f.width-1.38f), height = raised && !f.panel ? 1.21f : 1.01f;
      // The two narrow signs share an arch with inset brick piers.
      float centre = x;
      if (e == 0 && x > 72) {
        centre += x < 77 ? .35f : -.35f;
        width -= .62f;
      }
      shopName(m, f.name, font, centre+.045f, y-.055f, z, width, height, f.panel ? 0x232634 : 0xf6eedd);
      shopName(m, f.name, font, centre, y, z+.052f, width, height, f.ink, .18f);
      if (i == 0) shopName(m, "GOLD JEWELLERS", 3, x, y-.79f, z+.06f, 3.54f, .264f, 0x78511e);
      if (!fine || a < 2.98f) continue;
      // Narrow posters in the side panes leave the pair of doors clear.
      float u = x + (i % 2 ? 1 : -1) * (a+1)/2;
      float b = std::min(.62f, (a-1.9f)/2);
      m.st = S(i % 2 ? 0xf0e6d8 : 0x293541, M_PLAIN, .78f);
      m.box({u, 1.52f, .35f}, {b, .91f, .018f});
      const char *ad = i == 0 ? "GOLD" : i == 1 ? "ROSES" : i == 5 ? "SLICE" : i == 7 ? "GROOMING" : "OPEN";
      shopName(m, ad, 1, u, 1.91f, .389f, 1.73f*b, .34f, i % 2 ? 0x28344b : 0xf8ece6);
      disc(m, u, 1.24f, .56f*b, .385f, S(i == 1 ? 0xdf4764 : 0xe1af60, M_PLAIN, .78f), 12);
    }
  }

  void oakridgeBank(MB m, const TownHouse &h, const Plaza::Front &f, float w, int e, bool fine) {
    const Finish metal = S(0xd7d9d6, M_METAL, .52f);
    m.st = S(0xd3bd95, M_BRICK, .91f, 0, 1);
    m.bbox({0, -.51f, 0}, {w, 6.88f, .11f});
    m.st = metal;
    m.box({w/2, 6.92f, .11f}, {w/2+.15f, .13f, .16f});
    if (e > 2) return;
    if (fine) plazaWalk(m, h, w, 3.5f);
    bool tower = e == 0;
    float x = tower ? f.x : w/2;
    if (tower) {
      glassWall(m, x+1.6f, x+8.01f, .02f, 7.49f, .23f, 2, .05f, 7.44f, 4);
      m.st = metal;
      for (int i = 0; i <= 4; i++) m.box({x+1.6f+1.6f*i, 3.74f, .27f}, {i%4 ? .042f : .15f, 3.8f, .14f});
      for (float y : {2.39f, 3.28f, 6.35f, 6.91f}) m.box({x+4.8f, y, .28f}, {3.2f, .062f, .09f});
      m.box({x+4.8f, 7.51f, -.5f}, {3.76f, .22f, 1.75f});
      plazaWindow(m, h, &h.shop[0], x, 1.54f, fine);
      glassWall(m, x-8.09f, x-2.31f, .1f, 3.48f, .19f, 2, .1f, 3.38f, 4);
      x -= 3.26f;
    } else glassWall(m, x-4.97f, x+4.97f, .1f, 3.46f, .18f, 2, .1f, 3.36f, 3);
    float depth = tower ? 1.84f : .51f;
    m.st = metal;
    for (int i = 0; i <= 3; i++) {
      float u = x-4.93f+i*3.28f;
      if (tower && i == 2) continue;
      m.box({u, 1.61f, depth-.21f}, {.13f, 1.87f, .13f});
      if (fine) hold(m, {u-.13f, -.45f, depth-.34f}, {u+.13f, 3.5f, depth-.08f}, SF_METAL);
    }
    m.box({x, 3.86f, depth/2}, {5.23f, .059f, depth/2+.07f});
    m.st = S(f.panel, M_PLAIN, .66f);
    m.box({x, 3.56f, depth/2}, {5.21f, .273f, depth/2+.025f});
    shopName(m, f.name, 3, x, 3.56f, depth+.069f, 8.91f, .44f, f.ink, .27f);
    m.st = S(f.ink, M_PLAIN, .68f);
    m.box({x, 3.29f, depth}, {5.21f, .037f, .058f});
    if (e == 2) return;
    m.st = S(f.panel, M_PLAIN, .67f);
    m.box({x, 5.69f, .23f}, {1.51f, 1.33f, .18f});
    shopName(m, "RSB", 10, x, 5.78f, .46f, 2.46f, 1.36f, f.ink, .24f);
    shopName(m, "BANK", 3, x, 4.91f, .46f, 1.46f, .34f, 0xfff5da, .13f);
  }

  // A flat canopy on the clipped corner, with the post office on the right of the entrance.
  void oakridgeDrugs(MB m, const TownHouse &h, const Plaza::Front &f, float w, int e, bool fine) {
    if (e > 4) return;
    if (fine) plazaWalk(m, h, w, e == 2 ? 4.25f : 2.65f);
    const Finish silver = S(0xd1d3d1, M_PLAIN, .71f), grey = S(0xb6b6b1, M_PLAIN, .75f);
    m.st = S(0x9b907c, M_BRICK, .94f, 0, 1);
    m.bbox({0, -.87f, 0}, {w, .52f, .17f});
    m.st = silver;
    m.box({w/2, 6.75f, .14f}, {w/2+.072f, .18f, .19f});
    m.st = grey;
    m.bbox({0, .52f, 0}, {w, 6.61f, .12f});
    if (e == 4) return;
    bool door = e == 2;
    float x = door ? f.x : e == 3 ? w-4.8f : e == 0 ? 6.59f : w/2;
    if (door) {
      plazaWindow(m, h, &h.shop[0], x, 2.33f, fine);
      m.st = silver;
      m.box({x, 3.88f, 1.04f}, {4.24f, .24f, 1.58f});
      m.st = S(0x4f5155, M_METAL, .48f);
      m.box({x, 3.63f, 2.63f}, {4.29f, .033f, .045f});
      for (float d = -3; d <= 3; d++) m.box({x+d, 3.62f, 1.39f}, {.019f, .03f, 1.24f});
      m.st = grey;
      m.box({x, 5.58f, 0}, {3.43f, 1.49f, .51f});
      for (float d : {-2.29f, 2.29f}) m.box({x+d, 1.54f, .27f}, {.161f, 2.12f, .25f});
    } else {
      float r = e == 1 ? 1.58f : 4.02f;
      glassWall(m, x-r, x+r, .39f, 3.56f, .23f, 2, .39f, 3.17f, 5);
      for (int j = 0; j < (e == 1 ? 2 : 5); j++) {
        float d = x-r+.8f+1.6f*j;
        m.st = S(f.panel, M_PLAIN, .68f);
        m.box({d, 1.69f, .29f}, {.761f, 1.24f, .023f});
        m.st = silver;
        m.box({d-.8f, 1.99f, .31f}, {.038f, 1.62f, .04f});
        if (j % 2) shopName(m, "HEALTH ADVICE", 0, d, 1.98f, .344f, 1.33f, .78f, f.ink);
        else {
          m.box({d, 1.69f, .33f}, {.46f, .14f, .018f});
          m.box({d, 1.69f, .33f}, {.14f, .46f, .016f});
        }
      }
      if (e == 1) {
        m.st = S(0x9c392b, M_PLAIN, .65f);
        m.box({x, 4.77f, .22f}, {1.17f, .6f, .17f});
        shopName(m, "POST OFFICE", 0, x, 4.77f, .45f, 2.02f, .81f, 0xfff1e9);
        return;
      }
      if (e == 0) {
        m.st = grey;
        m.box({x+4.68f, 4.52f, 0}, {.99f, 3.37f, .5f});
        m.box({x+.99f, 5.95f, 0}, {3.94f, 1.94f, .5f});
      }
    }
    float y = e == 0 ? 7.57f : door ? 5.57f : 5.21f;
    if (e == 0) x += 4.33f;
    m.st = S(f.panel, M_PLAIN, .61f);
    m.box({x, y, .57f}, {2.42f, .82f, .19f});
    for (float d : {-2.41f, 2.41f}) disc(m, x+d, y, .82f, .761f, S(f.panel, M_PLAIN, .61f), 24);
    shopName(m, f.name, 8, x, y, .816f, 5.52f, .93f, f.ink, .31f, false);
  }

  void oakridgeMarket(MB m, const TownHouse &h, const Plaza &p, float w, int e, bool fine) {
    if (e != 6 && e != 9) return;
    bool front = e == 9;
    const Finish metal = S(0xa9acac, M_METAL, .52f), blue = S(0x244c73, M_PLAIN, .74f);
    if (fine) plazaWalk(m, h, w, front ? 4.56f : 2.71f);
    m.st = S(0xcdc6b8, M_PLAIN, .81f);
    m.bbox({0, -.63f, 0}, {w, 7.79f, .118f});
    m.st = S(0x917964, M_BRICK, .95f, 0, 1);
    m.bbox({0, -.62f, .1f}, {w, 1.41f, .16f});
    m.st = blue;
    m.box({w/2, 5.32f, .136f}, {w/2, .23f, .052f});
    glassWall(m, 0, w, 7.76f, 9.09f, .14f, 3, 7.76f, 1.33f, 4);
    m.st = metal;
    m.box({w/2, 9.29f, .07f}, {w/2, .21f, .24f});
    for (float x = 1; x < w; x += 3) {
      m.box({x, 8.42f, .17f}, {.049f, .67f, .07f});
      if (fine) m.box({x, 4.54f, .115f}, {.014f, 3.18f, .024f});
    }
    if (front) {
      float entry = p.front[1].x;
      m.st = blue;
      m.box({entry, 7.03f, .77f}, {12.61f, 2.24f, 1.16f});
      m.box({entry, 4.81f, 1.76f}, {13.22f, .19f, 1.97f});
      m.st = metal;
      m.box({entry, 9.37f, .74f}, {12.71f, .16f, 1.33f});
      shopName(m, p.front[1].name, 0, entry, 7.21f, 2.01f, 21.83f, 2.49f, 0xfffaf1, .28f);
      for (int j = 0; j < 4; j++) {
        float x = 10 + j*13.6f;
        glassWall(m, x-6.48f, x+6.48f, 1.43f, 4.78f, .19f, 3, 1.43f, 3.35f, 5);
        m.st = metal;
        for (int k = -4; k <= 4; k++) m.box({x+k*1.62f, 3.11f, .24f}, {.049f, 1.7f, .076f});
        if (!fine) continue;
        m.st = S(j%2 ? 0x376246 : 0x254873, M_PLAIN, .69f);
        m.box({x+.81f, 3.09f, .24f}, {.71f, 1.18f, .037f});
        const char *aisle[] = {"BAKERY", "PRODUCE", "DELI", "DAIRY"};
        shopName(m, aisle[j], 0, x+.81f, 3.71f, .306f, 1.26f, .36f, 0xfcf5e9);
        disc(m, x+.81f, 2.86f, .46f, .306f, S(j%2 ? 0xe38e39 : 0xeccf91, M_PLAIN, .86f), 16);
      }
      m.st = metal;
      for (float side : {-1.f, 1.f}) {
        for (float v : {4.14f, 12.39f}) {
          float u = entry+side*v;
          m.box({u, 2.29f, 3.26f}, {.189f, 2.49f, .19f});
          if (fine) hold(m, {u-.19f, -.31f, 3.07f}, {u+.19f, 4.8f, 3.45f}, SF_METAL);
        }
      }
    }
    for (size_t i = 0; i < p.front.size(); i++) {
      const auto &f = p.front[i];
      if (f.edge != e) continue;
      plazaWindow(m, h, &h.shop[i], f.x, f.width/2-.16f, fine);
      m.st = S(f.panel, M_PLAIN, .74f);
      m.box({f.x, front ? 4.12f : 4.96f, .34f}, {f.width/2, front ? .47f : 1.31f, .32f});
      shopName(m, i == 1 ? "WELCOME" : f.name, front ? 0 : 13, f.x, front ? 4.12f : 4.96f, .72f,
               f.width-1.6f, front ? .63f : 1.93f, f.ink, .24f);
    }
  }

  void townOakridge(const TownHouse &h, const Plaza &p, bool fine) {
    static const TownLook strip("facade=blank\nwall=b9ab90\nmat=plain\nparapet=.23\n");
    static const TownLook grey("facade=blank\nwall=b8b8b4\nmat=plain\nparapet=.18\n");
    townVolume(h, p.site == Plaza::OAKRIDGE ? strip : grey, fine);
    townWalls(h, [&](MB m, float w, int e, vec3, vec3) {
      if (p.site == Plaza::OAKRIDGE) oakridgeShops(m, h, p, w, e, fine);
      else if (p.site == Plaza::OAK_BANK) oakridgeBank(m, h, p.front[0], w, e, fine);
      else if (p.site == Plaza::OAK_DRUGS) oakridgeDrugs(m, h, p.front[0], w, e, fine);
      else oakridgeMarket(m, h, p, w, e, fine);
    });
  }
