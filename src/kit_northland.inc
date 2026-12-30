  // From pictures: front of Northland by day and November 2026 at night.
  void northlandEntry(MB m, const TownHouse &h, const Plaza &p, float w, bool fine) {
    const Finish cream = S(0xe8dfc9, M_PLAIN, .79f), sand = S(0xc9b798, M_PLAIN, .8f);
    const Finish ledge = S(0x987760, M_BRICK, .96f, 0, 1);
    constexpr float c = 12;
    m.st = sand;
    m.bbox({0, 3.61f, -.3f}, {w, 4.19f, 3.61f});
    m.bbox({c - 5.32f, 3.62f, -.41f}, {c + 5.32f, 7.95f, 3.92f});
    m.st = cream;
    m.bbox({c - 5.06f, 4.02f, 3.91f}, {c + 5.06f, 7.45f, 3.97f});
    m.box({c, 7.94f, 3.91f}, {5.31f, .19f, .18f});
    m.box({c, 8.16f, 3.92f}, {5.33f, .058f, .26f});
    m.box({w / 2, 4.17f, 3.59f}, {w / 2, .099f, .12f});
    m.st = sand;
    m.bbox({18.6f, 4.16f, 0}, {w, 5.87f, 3.49f});
    for (float d : {-11.1f, -6.08f, -2.17f, 2.17f, 6.08f, 11.9f}) {
      const bool wide = fabsf(d) == 6.08f;
      float x = c + d, a = wide ? 1.03f : .36f, z = wide ? 3.5f : 3.1f, b = wide ? .73f : .37f;
      m.st = ledge;
      m.box({x, wide ? 4.04f : .59f, z}, {a, wide ? 4.28f : .79f, b});
      m.st = sand;
      if (!wide) m.box({x, 2.49f, z}, {a, 1.22f, b});
      m.st = cream;
      m.box({x, .13f, z}, {a + .045f, .126f, b + .045f});
      if (wide) {
        m.box({x, 8.4f, z}, {1.12f, .118f, .81f});
        m.box({x, 8.59f, z}, {1.19f, .086f, .91f});
      } else m.box({x, 1.38f, z}, {.395f, .052f, .412f});
      if (fine) hold(m, {x-a, -.2f, z-b}, {x+a, wide ? 8.6f : 3.64f, z+b}, SF_BRICK, false);
    }
    shopName(m, "Northland", 10, c+.061f, 5.42f, 4.01f, 8.62f, 1.59f, 0x151732);
    shopName(m, "Northland", 10, c, 5.49f, 4.09f, 8.62f, 1.59f, 0x183178, .42f);
    shopName(m, "MALL", 1, c+2.23f, 6.68f, 4.09f, 2.13f, .45f, 0x183178, .41f);
    for (size_t i = 0; i < p.front.size(); i++) {
      const auto &f = p.front[i];
      if (f.edge != 4) continue;
      bool salon = f.x > 18;
      plazaWindow(m, h, &h.shop[i], f.x, f.width / 2 - .1f, fine);
      if (salon) {
        shopName(m, f.name, 0, f.x, 5.02f, 3.56f, 5.86f, 1.14f, f.ink, .11f);
      } else {
        m.st = S(f.panel, M_PLAIN, .62f);
        m.box({f.x, 2.92f, .32f}, {1.63f, .354f, .053f});
        shopName(m, f.name, 0, f.x, 2.92f, .403f, 3.08f, .56f, f.ink, .26f);
      }
    }
    if (!fine) return;
    m.st = S(0xffefd7, M_GLOW, .64f, .86f);
    for (int i = -4; i <= 4; i++)
      m.box({c + i * 2.65f, 3.605f, 1.81f}, {.12f, .018f, .103f});
    m.st = S(0x343237, M_PLAIN, .6f);
    m.box({3.85f, .64f, .36f}, {.51f, .59f, .29f});
    m.st = S(0x93948e, M_METAL, .47f);
    m.box({3.85f, 1.25f, .36f}, {.53f, .075f, .31f});
    hold(m, {3.33f, 0, 0}, {4.37f, 1.32f, .69f}, SF_METAL);
    // Yellow bars across the fire lane follow the grade.
    m.st = S(0xd9ae4b, M_PAINT, .78f);
    auto lot = [&](float x, float z) {
      vec3 pt = xform(m.X, {x, 0, z});
      return vec3{x, gTown.lift(pt) + gTown.lotRise({pt.x, pt.z}) - h.base - CURB + .018f, z};
    };
    for (float z = 4.74f; z < 12; z += .93f)
      for (float x = c - 6; x < c + 6; x += 3)
        m.quad(lot(x, z + .32f), lot(x + 3, z + .32f), lot(x + 3, z), lot(x, z));
  }

  // The grocery entrance is in the mall. Carts stand behind the long side window.
  void northlandMarket(MB m, float w, bool fine) {
    m.st = S(0xffcb1e, M_PLAIN, .71f);
    m.bbox({0, -.4f, -.06f}, {15, 7.19f, .17f});
    m.st = S(0xf3eee1, M_PLAIN, .74f);
    m.bbox({15, 4.14f, -.06f}, {w, 7.19f, .17f});
    m.box({w/2, 7.22f, 0}, {w/2, .081f, .25f});
    m.st = S(0x282a30, M_PLAIN, .62f);
    m.bbox({15, 3.66f, 0}, {w, 4.46f, .51f});
    shopName(m, "SPRINGBANK", 0, 7.5f, 4.16f, .26f, 13.2f, 1.65f, 0xa61625, .16f);
    shopName(m, "FOOD MARKET", 1, 7.5f, 2.86f, .26f, 10.7f, 1.02f, 0x282735, .12f);
    glassWall(m, 15, w, .56f, 3.68f, .13f, 3, .56f, 3.12f, 18);
    if (!fine) return;
    m.st = S(0xe7e6dd, M_PLAIN, .8f);
    for (float y = 4.56f; y < 7.16f; y += .189f)
      m.box({(w+15)/2, y, .17f}, {(w-15)/2, .014f, .019f});
    m.st = S(0xe8b631, M_PLAIN, .76f);
    for (float x = 16; x < w - .6f; x += .39f)
      strut(m, {x, .66f, .16f}, {x+.28f, 1.4f, .16f}, .043f, .036f);
    m.st = S(0xc6c8c4, M_PLAIN, .67f);
    for (float x = 15; x < w; x += 1.63f) m.box({x, 2.12f, .24f}, {.045f, 1.55f, .089f});
    for (float y : {.61f, 2.94f}) m.box({(w+15)/2, y, .21f}, {(w-15)/2, .06f, .066f});
  }

  void townNorthland(const TownHouse &h, const Plaza &p, bool fine) {
    static const TownLook shell("facade=blank\nwall=cac0af\nmat=plain\nparapet=.52\n");
    townVolume(h, shell, fine);
    townWalls(h, [&](MB m, float w, int e, vec3, vec3) {
      const bool store = p.site == Plaza::NORTH_STORE, grocery = p.site == Plaza::NORTH_MARKET;
      if (store ? e != 5 : grocery ? e != 1 : e != 0 && e != 4 && e != 10) return;
      if (fine) plazaWalk(m, h, w, e == 4 ? 4.51f : 3.8f);
      if (grocery) return northlandMarket(m, w, fine);
      const Finish sand = S(0xd8c7a9, M_PLAIN, .81f), edge = S(0xe5dbc5, M_PLAIN, .77f);
      m.st = store ? S(0xa28d76, M_BRICK, .96f, 0, 1) : sand;
      m.bbox({0, -.55f, -.1f}, {w, 7.09f, .078f});
      m.st = store ? S(0x245384, M_PLAIN, .62f) : edge;
      m.box({w/2, 7.12f, .05f}, {w/2, .11f, .236f});
      if (e == 4) return northlandEntry(m, h, p, w, fine);
      if (store) {
        m.st = S(0xc1ab8c, M_PLAIN, .89f);
        m.box({w/2, 4.91f, .076f}, {w/2, .21f, .04f});
        for (float x = 3; x < w; x += 8)
          m.box({x, 3.3f, .08f}, {.34f, 3.78f, .11f});
      } else {
        m.st = edge;
        m.box({w/2, 3.86f, .68f}, {w/2, .24f, .87f});
      }
      for (size_t i = 0; i < p.front.size(); i++) {
        const auto &f = p.front[i];
        if (f.edge != e) continue;
        float x = f.x, a = f.width/2;
        bool high = store || e == 10 || x > 40;
        float z = store ? 2.63f : high ? 1.89f : 1.56f;
        float top = store ? 9.61f : high ? 8.16f : 6.52f;
        m.st = S(f.panel, M_PLAIN, .71f);
        m.bbox({x-a, 3.66f, 0}, {x+a, top, z});
        m.st = edge;
        m.box({x, top, z/2}, {a+.1f, .091f, z/2+.14f});
        shopName(m, f.name, f.trade == 'r' ? 3 : 0, x, (3.66f+top)/2, z+.08f, f.width-2, store ? 3.53f : 1.88f, f.ink, .23f);
        if (!high) shopName(m, f.trade == 'r' ? "VIETNAMESE RESTAURANT" : "LEASE TO OWN", 0,
                            x, 4.16f, z+.08f, f.width-2, .39f, f.ink, .2f);
        plazaWindow(m, h, &h.shop[i], x, a-1.07f, fine);
        for (float side : {-1.f, 1.f}) {
          float u = x+side*(a-.45f);
          m.st = S(0x997961, M_BRICK, .95f, 0, 1);
          m.bbox({u-.45f, -.52f, .09f}, {u+.45f, top-.12f, z+.14f});
          m.st = edge;
          for (float y : {.19f, 3.64f, top-.13f}) m.box({u, y, z/2}, {.49f, .107f, z/2+.23f});
          if (!fine) continue;
          hold(m, {u-.45f, -.52f, .09f}, {u+.45f, top, z+.14f}, SF_BRICK, false);
          if (!store) continue;
          for (int j = 0; j < 3; j++) {
            float b = x+side*(3.23f+j*1.71f);
            float y = gTown.lift(xform(m.X, {b, 0, 3.13f})) - h.base;
            m.st = S(0xedbd39, M_PLAIN, .65f);
            m.cyl({b,y-.13f,3.13f}, {b,y+1.12f,3.13f}, .132f, .132f, 10);
            hold(m, {b-.13f,y,3}, {b+.13f,y+1.12f,3.26f}, SF_METAL);
          }
        }
      }
    });
  }
