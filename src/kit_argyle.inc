  // From pictures: Clarke Road lot, July and September 2017. Use the new
  // tenant list over the old stepped cornices. C1 still has its high portal.
  bool townArgyle(const TownHouse &h, bool fine) {
    if (h.kind != TB_STORE || h.y0 || h.p.empty() || gTown.file != "london-on") return false;
    vec2 corner{6222.5f, -2364.9f};
    if (fabsf(h.p[0].x - corner.x) > 5 || len(h.p[0] - corner) > 5) return false;
    const TownLook &look = gTown.looks[h.look];
    // Omit the old continuous sheet of glass below the five mapped signs.
    if (h.p.size() == 4 && look.is("facade", "curtain") && len(h.p[1] - h.p[0]) > 330) return true;
    if (h.p.size() < 20 || !look.is("facade", "blank")) return false;
    townVolume(h, look, fine);
    townWalls(h, [&](MB &m, float w, int e, vec3, vec3 r) {
      bool row = w > 330 && r.z > .9f;
      bool north = r.x < -.9f && w > 75;
      bool anchor = w > 17 && w < 22 && r.z > .9f && !shopsOn(h, e).empty();
      if (!row && !north && !anchor) {
        // The long brick return of the department store beside the blue doors.
        bool cheek = w < 3 && len(h.p[e] - vec2{6353, -2025}) < 13;
        if (cheek || (r.z > .9f && w > 17)) {
          m.st = S(0xbc8661, M_BRICK, .99f, 0, .86f);
          m.bbox({0, -.42f, -.03f}, {w, 7.4f, .12f});
          m.st = S(0xd8b390, M_PLAIN, .85f);
          m.box({w / 2, 7.42f, .04f}, {w / 2, .096f, .18f});
          m.st = S(0x957966, M_BRICK, .99f, 0, .86f);
          m.box({w / 2, .32f, .08f}, {w / 2, .62f, .11f});
          if (fine && !cheek) plazaWalk(m, h, w, 4.1f);
        }
        return;
      }
      const Finish sand = S(0xdac7aa, M_PLAIN, .82f), cream = S(0xefe0c6, M_PLAIN, .83f);
      const Finish stone = S(0xa29080, M_PLAIN, .79f), clay = S(0xb69175, M_BRICK, .98f, 0, .86f);
      m.st = anchor ? clay : sand;
      m.bbox({0, -.66f, -.06f}, {w, 7.39f, .12f});
      m.st = cream;
      m.bbox({0, 7.31f, -.08f}, {w, 7.5f, .25f});
      m.st = stone;
      m.bbox({0, 3.66f, 0}, {w, 3.83f, .24f});
      if (fine) plazaWalk(m, h, w, 4.1f);
      if (anchor) {
        float c = w * .5f;
        m.st = S(0x214775, M_PLAIN, .56f);
        m.bbox({0, 3.56f, -.24f}, {w, 8.52f, 2.44f});
        m.quad({0, 8.5f, 2.44f}, {w, 8.5f, 2.44f}, {c, 10.56f, 2.44f}, {c, 10.56f, 2.44f});
        for (float side : {-1.f, 1.f}) {
          m.st = S(0x2f5f89, M_PLAIN, .58f);
          float u = c + (c - .49f) * side;
          m.box({u, 1.6f, 1.88f}, {.48f, 2, .56f});
          if (fine) hold(m, {u - .48f, -.4f, 1.32f}, {u + .48f, 3.6f, 2.44f}, SF_BRICK);
          strut(m, {c, 10.56f, 1.12f}, {c + side * (c + .27f), 8.51f, 1.12f}, 2.94f, .22f, true);
          if (fine) {
            m.st = S(0xa7a6a1, M_METAL, .52f);
            m.cyl({u, 0, 2.86f}, {u, 13.4f, 2.86f}, .057f, .048f, 8);
            vec3 centre{u - .95f, 12.61f, 2.86f};
            m.st = S(0xf6f3ee, M_CLOTH, .91f);
            m.box(centre, {.48f, .48f, .009f});
            m.st = S(0xc32732, M_CLOTH, .91f);
            for (float k : {-1.f, 1.f}) {
              m.box(centre + vec3{k * .715f, -.024f * k, 0}, {.24f, .48f, .011f});
              vec3 p = centre + vec3{0, 0, k * .013f};
              vec3 a{.119f * k, .09f, 0}, b{0, .38f, 0}, d{.37f * k, .144f, 0};
              m.quad(p - b * .61f, p + a, p + b, p - a);
              for (float j : {-1.f, 1.f})
                m.quad(p - b * .61f, p + d * j - b * .09f, p + d * (.64f * j) + b * .29f, p);
            }
            m.box(centre + vec3{0, -.254f, 0}, {.019f, .133f, .015f});
          }
        }
        for (int i : shopsOn(h, e)) {
          const auto &s = h.shop[i];
          float x = w * s.x;
          if (x < 2.6f || x > w - 2.6f) continue;
          if (s.sells == 'g') shopName(m, gTown.text(s.name), 0, c, 6.54f, 2.53f, w - 2, 3.84f, 0xf5f3e4, .25f);
          else shopName(m, gTown.text(s.name), 1, x, 4.12f, 2.53f, 6.8f, .58f, 0xffd98e, .18f);
          plazaWindow(m, h, &s, x, std::min({3.3f, x - 1, w - x - 1}), fine);
        }
        return;
      }
      if (row) {
        plazaWindow(m, h, nullptr, 7.5f, 5.35f, fine);
        plazaWindow(m, h, nullptr, 82, 5.42f, fine);
        // Between the higher entrances the pilasters meet a continuous block sill.
        if (fine) {
          m.st = S(0x948577, M_BRICK, .99f, 0, .86f);
          m.bbox({0, -.68f, .085f}, {w, .72f, .182f});
          m.st = cream;
          m.box({w / 2, .744f, .161f}, {w / 2, .049f, .057f});
          for (float x : {15.f, 33.6f, 50.f, 72.f, 94.f, 124.f, 171.f, 219.f, 252.f, 306.f, 326.f}) {
            m.st = sand;
            m.box({x, 3.46f, .18f}, {.413f, 3.96f, .161f});
            m.st = cream;
            m.box({x, 7.43f, .21f}, {.535f, .113f, .26f});
            m.box({x, 7.24f, .16f}, {.481f, .083f, .241f});
            m.st = stone;
            m.box({x, 4.43f, .379f}, {.29f, .122f, .18f});
            m.st = S(0xfff0d3, M_GLOW, .88f, .39f);
            m.box({x, 4.31f, .409f}, {.25f, .035f, .141f});
          }
          for (float x = 94; x < w; x += 4.5f) {
            m.st = S(0xc4ad95, M_PLAIN, .85f);
            m.box({x, 4.1f, .122f}, {.014f, 3.24f, .008f});
          }
        }
      }
      for (int i : shopsOn(h, e)) {
        const auto &s = h.shop[i];
        float x = w * s.x + doorOff(s, w);
        if (row && x < 92) {
          if (s.trade == 'C' || s.trade == 'S') plazaWindow(m, h, &s, x, x < 45 ? 3.54f : 5.58f, fine);
          continue;
        }
        if (north && x > w - 14) {
          if (x < w - 2.6f) plazaWindow(m, h, &s, x, std::min(5.f, w - x - .3f), fine);
          continue;
        }
        bool vacant = row && x > 177 && x < 218;
        bool grocery = row && x > 130 && x < 172;
        bool fashion = row && x > 281 && x < 306;
        bool narrow = row && x > 250 && x < 281;
        bool tall = vacant || grocery || fashion;
        bool gifts = narrow && x < 270;
        bool mobile = row && x > 306 && x < 325;
        bool sports = north && x > 25;
        bool cover = tall || north || (row && x < 125);
        float a = std::min({x, w - x, narrow ? 4.1f : vacant ? 13.4f : fashion ? 8.1f : tall ? 9.36f : north ? 10.f : 7.5f}) - .14f;
        if (a < 2.6f) continue;
        float top = vacant ? 10.12f : tall ? 9.63f : cover ? 8.94f : gifts ? 8.47f : narrow || mobile ? 7.54f : 8.28f;
        float z = cover ? 1.94f : .55f;
        Finish post = fashion ? S(0x4b4949, M_PLAIN, .7f) : sports ? S(0x85322e, M_PLAIN, .65f) : cover && !vacant ? stone : sand;
        m.st = post;
        m.bbox({x - a, 3.68f, -.7f}, {x + a, top, z});
        for (float side : {-1.f, 1.f}) {
          float u = x + side * (a - .43f);
          m.st = post;
          m.box({u, 1.62f, z - .38f}, {.43f, 2.14f, .4f});
          if (fine) hold(m, {u - .43f, -.5f, 0}, {u + .43f, 3.7f, z}, SF_BRICK, false);
          m.st = fashion ? post : clay;
          m.box({u, .33f, z - .36f}, {.47f, .58f, .44f});
          m.st = cream;
          m.box({u, .91f, z - .36f}, {.5f, .064f, .47f});
        }
        m.st = fashion ? post : cream;
        m.box({x, top, z / 2}, {a + .26f, .139f, z * .5f + .25f});
        m.box({x, top - .27f, z / 2}, {a + .14f, .14f, z * .5f + .135f});
        m.st = cream;
        m.box({x, 4.34f, z + .05f}, {a - .46f, .53f, .1f});
        float width = a - .64f;
        unsigned bg = fashion ? 0x28262b : grocery ? 0xf0c253 :
                      vacant ? 0xf2e5cc : mobile ? 0xfaf7eb : sports ? 0x24242a : north ? 0x313d44 : row && x < 125 ? 0xa03932 : 0xe9d9bf;
        m.st = S(bg, M_PLAIN, .73f);
        m.box({x, (top + 4.45f) / 2, z + .04f}, {width, (top - 5.36f) / 2, .13f});
        unsigned ink = light(bg) < .4f ? 0xfff2dc : gifts ? 0xb8362c : narrow ? 0x457428 : mobile ? 0x285088 : 0x253a4a;
        if (vacant && fine) {
          for (float dx : {-9.f, -3.f, 3.f, 9.f}) {
            m.st = S(0x923932, M_METAL, .54f);
            m.box({x + dx, 4.72f, z + .37f}, {.081f, .072f, .29f});
            m.box({x + dx, 4.73f, z + .67f}, {.235f, .082f, .15f});
          }
          m.st = sand;
          for (float dx : {-8.05f, 8.05f}) {
            m.box({x + dx, 1.63f, .99f}, {.42f, 2.1f, .88f});
            hold(m, {x + dx - .42f, -.47f, .11f}, {x + dx + .42f, 3.73f, 1.87f}, SF_BRICK, false);
          }
        }
        if (!vacant) shopName(m, gTown.text(s.name), narrow && !gifts ? 3 : 0, x, (top + 4.45f) / 2, z + .23f, width * (mobile ? 1.41f : 1.87f), tall ? 1.95f : 1.48f, ink, .17f);
        plazaWindow(m, h, &s, x, std::min(a - 1, 7.6f), fine, vacant);
        if (fine && (fashion || mobile || narrow || (row && x > 325))) {
          for (float side : {-1.f, 1.f}) {
            if (narrow && gifts == (side > 0)) continue;
            float l = x + side * a, r = l + side * (fashion || narrow ? 1.81f : 3.8f);
            glassWall(m, std::min(l, r), std::max(l, r), .78f, 3.59f, .226f, 3, .78f, 2.81f, 6);
          }
        }
        if (vacant) shopName(m, "FOR LEASE", 0, x, 1.6f, .44f, 2.16f, .4f, 0xffffff);
        if (!fine || !cover) continue;
        m.st = S(0xffefbf, M_GLOW, .62f, .74f);
        for (int j = -1; j <= 1; j++) m.box({x + width * .69f * j, 3.66f, 1.17f}, {.38f, .028f, .19f});
        m.st = S(0xd9b344, M_METAL, .62f);
        for (float side : {-1.f, 1.f}) {
          float u = x + side * 2;
          m.cyl({u, -.5f, 2.53f}, {u, 1, 2.53f}, .073f, .073f, 8);
          hold(m, {u - .077f, -.4f, 2.46f}, {u + .077f, 1, 2.6f}, SF_METAL);
        }
      }
    });
    return true;
  }
