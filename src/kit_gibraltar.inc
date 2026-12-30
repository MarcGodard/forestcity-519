  // Three uncovered nursery frames in the spring aerial, with cars underneath.
  void gibraltarHoops(const TownHouse &h, bool fine) {
    townWalls(h, [&](MB m, float w, int e, vec3, vec3) {
      if (e != 3) return;
      const float d = 27.28f, a = w/6;
      m.st = S(0x818680, M_METAL, .58f);
      for (int j = 0; j <= 3; j++) {
        float x = j*2*a;
        m.box({x, 2.72f, -d/2}, {.062f, .075f, d/2});
        if (j) m.box({x-a, 4.25f, -d/2}, {.044f, .043f, d/2});
        for (int i = 0; i <= 12; i += fine ? 1 : 3) {
          float z = -d*i/12;
          if (!(i%2)) {
            m.box({x, 1.23f, z}, {.055f, 1.51f, .055f});
            hold(m, {x-.066f, -.28f, z-.066f}, {x+.066f, 2.77f, z+.066f}, SF_METAL);
          }
          if (!j) continue;
          vec3 u{x, 2.72f, z};
          for (int k = 1; k <= 8; k++) {
            float t = k*.25f-1;
            vec3 v{x-a*(t+1), 4.25f-1.53f*t*t, z};
            strut(m, u, v, .037f, .037f);
            u = v;
          }
        }
      }
    });
  }

  // The return facing the market. The Dundas storefront keeps its own plan.
  void gibraltarSurplus(const TownHouse &h, bool fine) {
    townWalls(h, [&](MB m, float w, int e, vec3, vec3) {
      if (e != 1) return;
      const Finish blue = S(0x115272, M_PLAIN, .74f);
      m.st = blue;
      m.X = m.X * mTrans({0, 0, .1f});  // in front of the baked letters, which stand .13 out and showed under the fascia
      m.bbox({0, -.31f, -.07f}, {w, 4.92f, .115f});
      m.box({w/2, 4.61f, .21f}, {w/2, .55f, .19f});
      shopName(m, "FOREST CITY SURPLUS", 11, w/2, 4.6f, .44f, w-2.2f, .89f, 0xefece4);
      glassWall(m, .92f, 8.9f, .56f, 4.04f, .14f, 3, .56f, 3.48f, 5);
      glassWall(m, 10.7f, 13.38f, .03f, 3.1f, .15f, 3, .03f, 3.07f, 3);
      m.st = S(0x157578, M_PLAIN, .75f);
      m.quad({10.37f, 2.9f, 1.61f}, {13.72f, 2.9f, 1.61f}, {13.72f, 3.74f, .12f}, {10.37f, 3.74f, .12f});
      m.box({12.045f, 2.84f, .84f}, {1.675f, .072f, .78f});
      if (!fine) return;
      m.st = S(0xb5b5b1, M_METAL, .54f);
      for (int i = 0; i < 4; i++) m.box({10.7f + i*.89f, 1.52f, .18f}, {.038f, 1.52f, .063f});
      for (float y : {.91f, 2.39f}) m.box({12.04f, y, .18f}, {1.37f, .048f, .068f});
      const char *sale[] = {"CAMPING", "TOOLS", "OUTDOORS", "SURPLUS"};
      for (int j = 0; j < 4; j++) {
        float x = 1.92f+2*j;
        m.st = S(j%2 ? 0x324459 : 0xd4d8d4, M_PLAIN, .88f);
        m.box({x, 1.41f, .19f}, {.96f, .84f, .023f});
        shopName(m, sale[j], 0, x, 1.77f, .24f, 1.71f, .31f, j%2 ? 0xfff1d3 : 0x283b52);
        m.st = blue;
        m.box({x, .76f, .24f}, {.96f, .19f, .015f});
      }
      m.st = S(0xecab21, M_PLAIN, .78f);
      for (float x : {1.f, 5.f, 9.f, 10.64f, 13.43f}) {
        m.cyl({x, -.18f, .52f}, {x, 1.03f, .52f}, .075f, .075f, 8);
        hold(m, {x-.08f, -.18f, .44f}, {x+.08f, 1.03f, .6f}, SF_METAL);
      }
    });
  }

  void gibraltarEntry(MB m, const TownHouse &h, const Town::Shop &s, float x, bool front, bool fine) {
    // The deep teal reveal, wood welcome board and white lower panes by the picnic tables.
    m.st = S(0x123b41, M_PLAIN, .88f);
    m.box({x, 2.02f, .12f}, {3.49f, 2.36f, .05f});
    for (float side : {-1.f, 1.f}) {
      float u = x+side*3.43f;
      m.st = S(0x16535b, M_BRICK, .95f, 0, .87f);
      m.box({u, 1.99f, .51f}, {.182f, 2.37f, .48f});
      hold(m, {u-.18f, -.38f, 0}, {u+.18f, 4.36f, .99f}, SF_BRICK, false);
    }
    m.st = S(0x184951, M_PLAIN, .77f);
    m.box({x, 4.21f, .57f}, {3.66f, .17f, .59f});
    plazaWindow(m, h, &s, x, 2.98f, fine);
    m.st = S(0x593d36, M_WOOD, .89f);
    m.box({x, 3.25f, .39f}, {3.02f, .77f, .04f});
    shopName(m, "WELCOME TO", 0, x, 3.57f, .46f, 3, .29f, 0xefe6cf);
    shopName(m, "Gibraltar Weekend Market", 8, x, 2.98f, .46f, 5.39f, .46f, 0xfff3df);
    m.st = S(0xf9f1db, M_PLAIN, .81f);
    m.box({x, 5.63f, .15f}, {5.72f, .84f, .046f});
    shopName(m, front ? "GIBRALTAR TRADE CENTRE" : "GIBRALTAR MARKET", 1, x, 5.89f, .24f, 10.94f, .82f, 0xcb542b, .036f, false);
    shopName(m, front ? "FARMERS MARKET   FLEA MARKET" : "SATURDAY & SUNDAY   9 TO 5", 0, x, 5.23f, .24f, 9.5f, .39f, 0xb85733);
    if (!fine) return;
    float y = gTown.lift(xform(m.X, {x,0,1})) - h.base;
    for (float side : {-1.f, 1.f}) {
      float u = x + side*1.49f;
      m.st = S(0xe5e1d4, M_PLAIN, .8f);
      m.box({u, y+.48f, .308f}, {1.46f, .41f, .017f});
      shopName(m, "ENTRANCE", 1, u, y+.47f, .346f, 2.51f, .36f, 0xc5753d);
      m.st = S(0x323b3c, M_METAL, .65f);
      float lamp = x + side*3.72f;
      m.box({lamp, 6.82f, .41f}, {.03f, .03f, .38f});
      m.box({lamp, 6.8f, .77f}, {.22f, .087f, .16f});
      m.st = S(0xd9cfb3, M_PLAIN, .75f, .13f);
      m.box({lamp, 6.71f, .77f}, {.18f, .012f, .12f});
    }
    float b = x-3.87f;
    m.st = S(0xd79d22, M_PLAIN, .8f);
    m.box({b, y+.36f, .63f}, {.38f, .44f, .31f});
    m.box({b, y+.82f, .63f}, {.43f, .074f, .34f});
    hold(m, {b-.38f, y-.08f, .32f}, {b+.38f, y+.9f, .94f}, SF_METAL);
    if (!front) return;
    for (float u : {6.24f, 11.08f}) {
      float z = 4.25f, base = gTown.lift(xform(m.X, {u, 0, z})) - h.base;
      m.st = S(0x254989, M_WOOD, .78f);
      for (float side : {-1.f, 1.f}) {
        float v = z+side*.7f;
        m.box({u, base+.46f, v}, {1, .039f, .147f});
        hold(m, {u-1, base+.36f, v-.15f}, {u+1, base+.5f, v+.15f}, SF_WOOD);
        float t = u+side*.73f;
        m.box({t, base+.38f, z}, {.048f, .055f, .82f});
        for (float a : {-.6f,.6f})
          strut(m, {t, base-.04f, z+a}, {t, base+.72f, z+a*.27f}, .065f, .055f);
      }
      for (int i = -2; i <= 2; i++) m.box({u, base+.75f, z+i*.157f}, {1, .034f, .074f});
      hold(m, {u-1, base, z-.39f}, {u+1, base+.79f, z+.39f}, SF_WOOD);
    }
  }

  void townGibraltar(const TownHouse &h, const Plaza &p, bool fine) {
    static const TownLook shell("facade=blank\nwall=205961\nmat=plain\nparapet=.35\nroofcol=bdb8ad\n");
    townVolume(h, shell, fine);
    townWalls(h, [&](MB m, float w, int e, vec3, vec3) {
      if (e < 3 || e == 16) return;
      m.st = S(0x1a5961, M_BRICK, .93f, 0, .87f);
      m.bbox({0, -.97f, 0}, {w, 6.94f, .082f});
      m.st = S(0x98a8a4, M_METAL, .59f);
      m.box({w/2, 6.96f, .04f}, {w/2+.07f, .065f, .17f});
      if (e == 8 || e == 9 || e == 11 || e == 6) {
        for (float x = e == 6 ? 21 : 9; x < w-3; x += 14.1f) {
          m.st = S(0x253439, M_PLAIN, .85f);
          m.box({x, 1.66f, .15f}, {1.97f, 2.41f, .096f});
          m.st = S(0x748988, M_PLAIN, .8f);
          m.box({x, 1.62f, .253f}, {1.8f, 2.3f, .03f});
          if (!fine) continue;
          m.st = S(0x536869, M_PLAIN, .88f);
          for (float y = -.18f; y < 3.93f; y += .235f)
            m.box({x, y, .287f}, {1.8f, .012f, .016f});
        }
      }
      for (size_t i = 0; i < p.front.size(); i++) {
        const auto &f = p.front[i];
        if (e != f.edge) continue;
        float x = f.x;
        if ((e == 15 && x < 12) || (e == 10 && x < 16)) {
          if (e == 15 ? x < 7 : x > 5 && x < 8) gibraltarEntry(m, h, h.shop[i], e == 15 ? 6.2f : 8.4f, e == 15, fine);
          if (!fine) continue;
          float u = e == 15 && x < 7 ? 4.07f : x;
          m.st = S(f.panel, M_PLAIN, .84f);
          m.box({u, 1.73f, .38f}, {.79f, .49f, .027f});
          shopName(m, f.name, 0, u, 1.73f, .43f, 1.39f, .76f, f.ink);
          continue;
        }
        if (f.width < 4) {
          // A run of stall placards on either side of the common doors.
          bool door = (e == 7 && x > 5 && x < 8) || (e == 10 && x > 22 && x < 25) || (e == 14 && x > 11);
          if (door) plazaWindow(m, h, &h.shop[i], x, 1.51f, fine);
          m.st = S(f.panel, M_PLAIN, .81f);
          m.box({x, 3.75f, .29f}, {1.61f, .66f, .11f});
          shopName(m, f.name, 0, x, 3.75f, .43f, 2.93f, 1.14f, f.ink);
          if (!fine || door) continue;
          m.st = S(0x253839, M_PLAIN, .78f);
          m.box({x, 1.81f, .137f}, {1.22f, .72f, .052f});
          glassWall(m, x-1.15f, x+1.15f, 1.17f, 2.45f, .2f, 3, 1.17f, 1.28f, 2);
          m.st = S(0xbdbbb1, M_METAL, .61f);
          m.box({x, 1.07f, .31f}, {1.26f, .061f, .26f});
          continue;
        }
        float a = f.width*.48f;
        if (e == 15) {
          m.st = S(0x922e2b, M_PLAIN, .75f);
          m.box({x, 1.38f, .31f}, {2.26f, 1.67f, .31f});
          glassWall(m, x-1.74f, x+1.74f, 1.12f, 2.63f, .64f, 3, 1.12f, 1.51f, 3);
          m.st = S(0xbdb8ab, M_METAL, .51f);
          m.box({x, 1.08f, .76f}, {1.83f, .073f, .36f});
          hold(m, {x-2.26f, -.29f, 0}, {x+2.26f, 3.05f, .63f}, SF_METAL);
        } else plazaWindow(m, h, &h.shop[i], x, a-.23f, fine);
        m.st = S(f.panel, M_PLAIN, .76f);
        m.box({x, 3.96f, .29f}, {a, .79f, .109f});
        m.box({x, 3.09f, .69f}, {a+.036f, .088f, .72f});
        shopName(m, f.name, 0, x, 3.96f, .44f, 2*a-.3f, 1.23f, f.ink, .11f);
      }
    });
  }
