  // Mitre each fold so the ribs and sign band turn with the recessed shopfronts.
  void adelaideRoof(MB m, const TownHouse &h, int e, float w, bool fine) {
    const int n = int(h.p.size());
    auto along = [&](int i) { return norm(h.p[i] - h.p[(i+1)%n]); };
    const vec2 r = along(e);
    auto joint = [&](vec2 t) { return (r.y*t.x-r.x*t.y)/(1+dot(r,t)); };
    const bool start = e == 20 || e == 0, end = e == 11 || e == 26;
    const float l = start ? 0 : joint(along((e+1)%n)), b = end ? 0 : joint(along((e+n-1)%n));
    const Finish cream = S(0xe0dcd2, M_PLAIN, .82f), trim = S(0x4a4140, M_METAL, .52f);
    const Finish tin = S(e <= 20 && e ? 0x593d38 : 0x38383a, M_PLAIN, .61f);
    const vec2 fold[] = {{3.46f, 0}, {3.46f, 1.51f}, {4.64f, 1.51f}, {4.72f, 1.55f},
                         {6.01f, .32f}, {6.56f, .32f}, {6.64f, .36f}, {6.64f, -.09f}};
    auto at = [&](int i, float t) {
      float z = fold[i].y;
      return vec3{lerp(l*z, w+b*z, t), fold[i].x, z};
    };
    for (int i = 0; i < 7; i++) {
      m.st = i == 3 ? tin : i == 2 || i == 5 || i == 6 ? trim : cream;
      m.quad(at(i,0), at(i,1), at(i+1,1), at(i+1,0));
    }
    for (int t : {0,1}) if (t ? end : start) {
      m.st = cream;
      for (int i = 1; i < 6; i++) {
        vec3 a = at(0,t), u = at(i,t), v = at(i+1,t);
        if (t) std::swap(u,v);
        m.quad(a, u, v, v);
      }
    }
    if (!fine) return;
    hold(m, {0, 3.46f, 0}, {w, 6.64f, 1.51f}, SF_METAL, false);
    int ribs = int(ceilf(w/.234f));
    for (int j = 0; j < ribs; j++) {
      float t = (j+.5f)/ribs;
      vec3 u = at(3,t), v = at(4,t);
      const vec3 a{.019f,0,0}, d{0,.024f,.025f};
      m.st = trim;
      m.quad(u-a, u+d, v+d, v-a);
      m.st = S(0x7d6a62, M_METAL, .53f);
      m.quad(u+d, u+a, v+a, v+d);
    }
    m.st = S(0xfff1d7, M_GLOW, .8f, .34f);
    for (float x = 1.7f; x < w-.57f; x += 3.4f) m.box({x, 3.45f, .93f}, {.16f, .024f, .091f});
  }

  // Low islands between the last parking spaces and the drive along the shops.
  void adelaideIsland(const TownHouse &h, float x, float z, float turn, float a) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, turn);
    auto at = [&](float x, float z) {
      float y = gTown.lift(xform(m.X, {x, 0, z})) - h.base;
      return vec3{x, y + .14f, z};
    };
    const vec3 drop{0, .32f, 0}, lip{0, .046f, 0};
    vec3 c = at(0, 0);
    for (int i = 0; i < 16; i++) {
      auto edge = [&](int j, float inset) {
        float t = PI * j / 8, u = cosf(t), v = sinf(t);
        float w = .96f + .26f * u;
        return at((a - inset) * u, (w - inset) * v);
      };
      vec3 l = edge(i, 0), r = edge(i + 1, 0), u = edge(i, .19f), v = edge(i + 1, .19f);
      m.st = S(0xb7b4ac, M_PLAIN, .88f);
      m.quad(l - drop, l, r, r - drop);
      m.quad(l, u, v, r);
      m.quad(u, u - lip, v - lip, v);
      m.st = S(0x6b693a, M_GRASS, .92f);
      m.quad(c - lip, v - lip, u - lip, u - lip);
      if (i < 8) {
        float w = (l.z + r.z) * .5f;
        hold(m, {r.x, l.y - .32f, -w}, {l.x, (r.y + l.y) * .5f - .02f, w}, SF_CONCRETE, false);
      }
    }
    Rng rng(int(x * 31));
    for (int i = -3; i <= 3; i++) {
      float y = rng.r(.15f, .36f);
      vec3 p = at(i * a * .23f, rng.r(-.14f, .14f));
      m.st = S(i & 1 ? 0x5c702d : 0x4b5c2a, M_LEAF, .86f, 0, 1);
      m.ball(p, {.6f, y, .42f}, 7, 4);
      foliage(m, p, {.71f, y * 1.14f, .55f}, 28, rng, .21f, .08f);
    }
  }

  // The north end faces Southdale. A flat brick tower separates the two runs of shops.
  void townAdelaide(const TownHouse &h, const Plaza &p, bool fine) {
    static const TownLook shell("facade=blank\nwall=8e4837\nmat=plain\nparapet=.03\n");
    townVolume(h, shell, fine);
    if (fine) {
      adelaideIsland(h, 2783.4f, 4446.1f, .23f, 4.87f);
      adelaideIsland(h, 2803.8f, 4450.2f, .18f, 4.69f);
      adelaideIsland(h, 2822.3f, 4450.9f, .05f, 4.67f);
      adelaideIsland(h, 2840.6f, 4451.2f, .04f, 4.57f);
    }
    townWalls(h, [&](MB m, float w, int e, vec3, vec3) {
      const Finish brick = S(0x984735, M_BRICK, .94f, 0, 1), frame = S(0x453c38, M_METAL, .61f);
      const bool tower = e >= 21 && e <= 25;
      m.st = brick;
      m.bbox({0, -1.2f, -.044f}, {w, 6.61f, .065f});
      if (e > 0 && e < 11) return;
      if (fine) plazaWalk(m, h, w, tower ? 1.77f : 2.27f);
      if (tower) {
        m.st = frame;
        m.box({w/2, 6.61f, .03f}, {w/2, .069f, .15f});
      } else adelaideRoof(m, h, e, w, fine);
      auto panel = [&](float x, float a, float y, float z, const char *name, unsigned bg, unsigned ink) {
        // Leave the mitres clear on the recessed insurance and pub bays.
        if (z > 1.5f) {
          float l = x-a, r = x+a;
          if (e == 16) l = std::max(l, 1.22f), r = std::min(r, w-1.f);
          if (e == 20) r = std::min(r, w-1.14f);
          if (e == 12) r = std::min(r, w-.86f);
          x = (l+r)/2, a = (r-l)/2;
        }
        m.st = frame;
        m.box({x, y, z}, {a, .538f, .063f});
        m.st = S(bg, M_PLAIN, .78f);
        m.box({x, y, z+.064f}, {a-.042f, .496f, .026f});
        if (*name) shopName(m, name, 0, x, y, z+.112f, 2*a-.33f, .78f, ink, .23f, true);
      };
      auto vacant = [&](float x, float a, const char *unit) {
        plazaWindow(m, h, nullptr, x, a-.36f, fine, true);
        panel(x, a-.11f, 4.04f, 1.56f, "", 0xe8e5de, 0);
        panel(x, 1.16f, 1.67f, .46f, unit, 0x214579, 0xfffbef);
      };
      if (e == 12) vacant(3.9f, 3.89f, "1B FOR LEASE");
      if (e == 26) {
        vacant(4.53f, 4.51f, "11 FOR LEASE");
        m.st = brick;
        m.box({21.78f, 1.42f, .24f}, {.31f, 2.04f, .29f});
        if (fine) hold(m, {21.47f, -.62f, 0}, {22.09f, 3.46f, .53f}, SF_BRICK, false);
      }
      for (size_t i = 0; i < p.front.size(); i++) {
        const auto &s = p.front[i];
        if (s.edge != e) continue;
        const float x = s.x, a = s.width/2;
        const bool anchor = s.width > 30;
        plazaWindow(m, h, &h.shop[i], x, anchor ? 6.08f : a-.39f, fine);
        if (anchor) {
          for (float dx : {-10.73f, 10.73f}) {
            m.st = shopGlass(&h.shop[i], s.trade, unsigned(x * 71));
            float l = x+dx-3.96f, r = x+dx+3.96f, u = (56 + 9 + 14) * 25.2f + 3;
            m.quadUV({l,.37f,.21f}, {r,.37f,.21f}, {r,3.39f,.21f}, {l,3.39f,.21f}, {u,0,u+r-l,2.96f});
            m.st = frame;
            for (int j = -2; j <= 2; j++) m.box({x+dx+1.97f*j, 1.88f, .24f}, {.043f, 1.52f, .053f});
            panel(x+dx, 1.41f, 1.73f, .39f, dx < 0 ? "PARTY" : "CRAFTS", 0xffd958, 0x244d36);
          }
        }
        panel(x, anchor ? 7.41f : a-.13f, tower ? 4.47f : 4.04f, tower ? .17f : 1.56f, s.name, s.panel, s.ink);
        if (e == 23) panel(x, 2.44f, 5.71f, .17f, "WALK IN CLINIC", 0x245793, 0xf4f4ec);
        if (e == 20 && s.trade == 'b') {
          m.st = S(0x1f4936, M_PLAIN, .77f);
          m.box({x, 2.97f, .35f}, {a-.34f, .33f, .05f});
          shopName(m, "PUB & EATERY", 0, x, 2.97f, .427f, 3.91f, .43f, 0xffe5b0);
        }
      }
    });
  }
