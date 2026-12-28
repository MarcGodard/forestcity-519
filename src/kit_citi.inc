  // From pictures: Tourism London, KartaView 2017 and The Loon, October 2026.
  void citiPorch(MB m, float a, bool fine, bool west) {
    Finish silver = S(0xc4c5c1, M_PLAIN, .44f), dark = S(0x394659, M_PLAIN, .42f);
    glassWall(m, -a, a, 5.02f, 11.76f, .116f, 1, 5.02f, 2.24f, 3);
    m.st = silver;
    for (float s : {-a, a}) m.box({s, 5.85f, .067f}, {.13f, 5.92f, .18f});
    m.box({0, 11.77f, .07f}, {a + .16f, .19f, .21f});
    m.box({0, 3.17f, 1.21f}, {a + .46f, .094f, 1.38f});
    m.cyl({-a - .44f, 3.18f, 2.58f}, {a + .44f, 3.18f, 2.58f}, .145f, .145f, 10);
    for (int i = -3; i <= 3; i++) {
      float x = a * i / 3;
      strut(m, {x, 5.16f, 0}, {x, 3.21f, 2.52f}, .069f, .087f);
      m.box({x, 8.4f, .14f}, {.029f, 3.29f, .043f});
    }
    m.out = &glass;
    m.st = S(0x678099, M_PANE, .1f, 0, .21f);
    m.quad({-a, 5.16f, 0}, {a, 5.16f, 0}, {a, 3.22f, 2.52f}, {-a, 3.22f, 2.52f});
    m.out = &mesh;
    m.st = dark;
    m.box({0, 3.88f, 2.41f}, {a, .531f, .061f});
    shopName(m, "CITI PLAZA", 3, 0, 3.91f, 2.5f, a * 1.83f, .94f, 0xe8ebec, .13f);
    if (!fine) return;
    // Keep the two grades on King. Clearance for traffic starts at the curb.
    float run = west ? 3.7f : 2.25f, drop = west ? 1.02f : .23f;
    m.st = S(0xc5bdb0, M_SIDEWALK, .84f);
    m.bbox({-a, -drop - .12f, -.16f}, {a, .058f, 1.13f});
    hold(m, {-a, -drop - .12f, -.16f}, {a, .058f, 1.13f}, SF_CONCRETE, false);
    int n = west ? 6 : 2;
    for (int i = 0; i < n; i++) {
      float y = .056f - drop * (i + 1) / n, z = 1.13f + i * run / n;
      m.st = S(0xbab4ac, M_SIDEWALK, .81f);
      m.bbox({-a, -drop - .12f, z}, {a, y, z + run / n});
      m.st = S(0xecc249, M_PLAIN, .82f);
      m.box({0, y, z + run / n - .035f}, {a, .005f, .04f});
    }
    vec3 o = xform(m.X, {0, .053f, 1.13f + run / 2});
    solid(SOL_WEDGE, o, {run / 2, 0, a}, atan2f(m.X.m[2], m.X.m[0]) - PI / 2, o.y - drop - .16f, o.y - drop, o.y, SF_CONCRETE);
    if (!west) return;
    m.st = silver;
    for (float x : {-a + .12f, a - .12f}) {
      for (float t : {0.f, .5f, 1.f}) {
        vec3 q{x, -drop * t, 1.13f + run * t};
        m.cyl(q + vec3{0, -.2f, 0}, q + vec3{0, 1, 0}, .031f, .031f, 8);
        hold(m, q - vec3{.03f, .15f, .03f}, q + vec3{.03f, 1, .03f}, SF_METAL);
      }
      strut(m, {x, 1, 1.13f}, {x, 1 - drop, 1.13f + run}, .06f, .06f);
    }
  }
  void citiOutside(MB m, int i, float w, bool fine) {
    if (i != 7 && i != 3 && i != 1 && i != 2) return;
    const Finish edge = S(0xd8c8b2, M_PLAIN, .77f);
    m.st = edge;
    m.box({w / 2, 11.42f, .04f}, {w / 2, .3f, .04f});
    if (i == 1 || i == 2) {
      float start = i == 1 ? 9.f : .12f;
      glassWall(m, start, w - .1f, 4, 11.22f, .135f, 1, 4, 1.45f, 2);
      if (fine) {
        m.st = S(0x9eaaab, M_PLAIN, .38f);
        for (int j = 0; j <= int((w - start) / 1.3f); j++)
          m.box({start + (w - start) * j / int((w - start) / 1.3f), 7.6f, .163f}, {.026f, 3.62f, .042f});
      }
      if (i == 1) glassWall(m, start, w - .1f, .31f, 3.36f, .086f, 1, .31f, 3.05f, 5);
      shopName(m, "RIDOUT STREET BANK", 0, i == 2 ? w / 2 : 16, 3.7f, .25f, 7.62f, .51f, 0xfff0d9, .064f);
      return;
    }
    for (float y : {4.4f, 9.1f}) m.box({w / 2, y, .037f}, {w / 2, .22f, .064f});
    int bays = int(w / 6.3f);
    for (int j = 0; j < bays; j++) {
      float x = w * (j + .5f) / bays;
      m.st = edge;
      m.box({x, 7.9f, .037f}, {.21f, 3.31f, .057f});
      if (j % 3 || i == 3) {
        m.st = S(0xb57b59, M_BRICK, .99f, 0, .86f);
        m.box({x + 1.59f, 7, .021f}, {.59f, .61f, .027f});
      } else glassWall(m, x + .71f, x + 2.6f, 5.11f, 8.04f, .13f, 1, 5.11f, 2.93f, j);
      if (i == 3 && (x < 43 || x > 94)) {
        glassWall(m, x - 2.46f, x + 2.46f, .37f, 3.92f, .13f, 3, .37f, 3.55f, j);
        continue;
      }
      if (fine && j % 4 == 1) {
        m.st = S(0x434143, M_PLAIN, .77f);
        m.box({x, 1.24f, .08f}, {.74f, 1.41f, .044f});
        m.box({x, 3.23f, .18f}, {.24f, .11f, .23f});
      }
    }
  }

  // The Wellington entrance south of King. Keep the shops at their street doors.
  void citiSouth(const TownHouse &h, bool fine) {
    if (h.kind != TB_ROW || h.y0 || h.p.size() < 9 || fabsf(h.p[0].x - 435) > 1 ||
        fabsf(h.p[0].y - 112) > 1 || gTown.file != "london-on") return;
    const Finish silver = S(0xd9dad7, M_PLAIN, .52f), steel = S(0x465159, M_PLAIN, .42f);
    const Finish stone = S(0xdacbb3, M_PLAIN, .84f);
    townWalls(h, [&](MB m, float w, int e, vec3, vec3 r) {
      if (r.z > -.82f || len(h.p[e] - vec2{404, 28}) > 26 || w < 20) return;
      bool entry = w > 60;
      const float a = entry ? w - 15.6f : 0, d = w - a, c = w - d / 2;
      m.st = steel;
      m.bbox({a, -.46f, .11f}, {w, 14.65f, .306f});
      glassWall(m, a, w, entry ? 4.6f : .39f, 14.41f, .32f, 3, 4.61f, 3.27f, 6);
      m.st = silver;
      m.box({c, 14.58f, .264f}, {d / 2, .344f, .163f});
      int spans = int(roundf(d / 1.6f));
      for (int i = 0; i <= spans; i++) {
        float x = a + d * i / spans;
        m.st = steel;
        m.box({x, 9.4f, .337f}, {.023f, 4.89f, .032f});
        if (!entry) {
          m.st = silver;
          m.box({x, 2.06f, .366f}, {.027f, 1.87f, .044f});
          strut(m, {x, 3.9f, .41f}, {x, 6.17f, .32f}, .062f, .111f);
        }
      }
      if (entry) {
        m.st = stone;
        m.bbox({a - 1.28f, -.41f, .1f}, {w, 4.67f, .36f});
        m.bbox({a - 1.28f, 4.67f, .1f}, {a, 14.7f, .4f});
        m.st = silver;
        for (float y : {9.46f, 11.44f}) m.box({c - 1, y, .431f}, {6.8f, .059f, .082f});
        m.box({c, 3.29f, 1.24f}, {7.62f, .086f, 1.14f});
        m.cyl({a + .17f, 3.28f, 2.38f}, {w - .17f, 3.28f, 2.38f}, .128f, .128f, 10);
        m.st = steel;
        m.box({c, 3.92f, 2.14f}, {4.57f, .565f, .072f});
        shopName(m, "CITI PLAZA", 3, c, 3.94f, 2.24f, 8.56f, 1.05f, 0xf4f4f2, .14f);
        glassWall(m, a + 2, w - 2, .07f, 3.23f, .39f, 3, .07f, 3.16f, 4);
        m.st = silver;
        for (int i = -5; i <= 5; i++) {
          float x = c + i * 1.15f;
          m.box({x, 1.63f, .433f}, {.048f, 1.6f, .053f});
          if (fine && i % 2) m.box({x, 1.03f, .527f}, {.15f, .19f, .056f});
        }
        for (float y : {.164f, 2.53f}) m.box({c, y, .426f}, {5.78f, .073f, .056f});
      } else {
        m.st = silver;
        for (float y : {3.86f, 6.23f, 9.28f}) m.box({c, y, .393f}, {d / 2, .109f, .059f});
        shopName(m, "RIVERSIDE BARBELL", 0, c, 3.13f, .48f, 9.42f, .71f, 0xc12b3a, .22f);
      }
      if (!fine) return;
      for (int i : shopsOn(h, e)) {
        const auto &s = h.shop[i];
        float x = w * s.x;
        if (x < a || !s.sells) continue;
        m.st = steel;
        m.box({x, 1.69f, .531f}, {1.51f, .218f, .058f});
        shopName(m, gTown.text(s.name), 0, x, 1.69f, .604f, 2.81f, .259f, 0xf6f2eb);
      }
    });
  }

  void citiVacant(MB m, float w) {
    const int id = int(fabsf(m.X.m[12]) * .81f) % 5;
    m.st = insideMall(id == 2 ? 0x876448 : id == 1 ? 0x28282c : 0xbcb5a8);
    m.box({w * .5f, 2, .14f}, {w * .5f, 2, .06f});
    if (id != 4) {
      m.st = insideMall(id ? 0x202528 : 0x3f4346);
      m.box({w * .5f, 1.56f, .2f}, {w * .5f - .32f, 1.55f, .032f});
      m.st = insideMall(id == 1 ? 0x626166 : 0x8a8783);
      for (float x = .38f; x < w - .3f; x += 1.38f) m.box({x, 1.54f, .254f}, {.026f, 1.54f, .03f});
      for (float y : {.14f, 2.62f}) m.box({w / 2, y, .25f}, {w / 2 - .34f, .04f, .04f});
      if (id == 1 || id == 3) {
        m.st = S(0x9d9a95, M_FENCE, .35f);
        m.quad({.32f, 0, .29f}, {w - .32f, 0, .29f}, {w - .32f, 3.12f, .29f}, {.32f, 3.12f, .29f});
      }
    }
    if (id < 3) return;
    m.st = insideMall(0xe4e3d8);
    m.box({w / 2, 1.58f, .318f}, {.68f, .53f, .016f});
    shopName(m, "FOR LEASE", 0, w / 2, 1.74f, .345f, 1.18f, .215f, 0x1e344d);
    shopName(m, "CITI PLAZA", 3, w / 2, 1.36f, .345f, .86f, .13f, 0x364355);
  }

  // Eight sloping lights around a flat centre, with the corners filled below.
  void citiLantern(MB m, float a, float b, float h, bool fine) {
    if (fine) {
      for (int i = 0; i < 9; i++) {
        float t = float(i) / 8, x = a * (1 - .55f * t), z = b * (1 - .55f * t);
        float y = h + 3.6f * t;
        hold(m, {-x, h - .1f, -.42f * z}, {x, y, .42f * z}, SF_METAL, false);
        hold(m, {-.71f * x, h - .1f, -.71f * z}, {.71f * x, y, .71f * z}, SF_METAL, false);
        hold(m, {-.42f * x, h - .1f, -z}, {.42f * x, y, z}, SF_METAL, false);
      }
    }
    vec3 rim[] = {{-a, h, -.42f*b}, {-.42f*a, h, -b}, {.42f*a, h, -b}, {a, h, -.42f*b},
                  {a, h, .42f*b}, {.42f*a, h, b}, {-.42f*a, h, b}, {-a, h, .42f*b}};
    const Finish frame = insideMall(0xf1ebe2, .09f);
    for (int i = 0; i < 8; i++) {
      vec3 l = rim[i], r = rim[(i + 1) % 8], c{0, h + 3.6f, 0};
      vec3 u{l.x * .45f, c.y, l.z * .45f}, v{r.x * .45f, c.y, r.z * .45f};
      m.st = insideMall(0xb9d9ec, 0, .74f);
      m.quad(c, u, v, v);
      m.st = S(0x586970, M_METAL, .33f);
      vec3 lip{0, .035f, 0};
      m.quad(c + lip, v + lip, u + lip, u + lip);
      m.st = frame;
      strut(m, c, u, .14f, .16f);
      strut(m, lerp(c, u, .5f), lerp(c, v, .5f), .076f, .12f);
      if (i % 2 == 0) {
        vec3 corner{copysignf(a, l.x), h, copysignf(b, l.z)};
        m.quad(l, r, corner, l);
        m.quad(l, corner, r, l);
      }
      m.st = insideMall(0xb9d9ec, 0, .74f);
      m.quad(l, r, v, u);
      m.st = S(0x586970, M_METAL, .33f);
      m.quad(l + lip, u + lip, v + lip, r + lip);
      m.st = frame;
      strut(m, l, u, .21f, .28f);
      strut(m, u, v, .18f, .28f);
      strut(m, l, r, .2f, .28f);
      if (!fine) continue;
      for (int j = 1; j < 6; j++) strut(m, lerp(l, r, j / 6.f), lerp(u, v, j / 6.f), .059f, .096f);
      for (int j = 1; j < 5; j++) strut(m, lerp(l, u, j / 5.f), lerp(r, v, j / 5.f), .052f, .083f);
    }
  }

  // The office gallery looks over the shops, with bridges crossing the well.
  void citiArcade(MB m, float a, float b) {
    const Finish iron = insideMall(0x2b4142), plaster = insideMall(0xf6f4ef, .06f);
    int spans = int(roundf((b - a) / 3.4f));
    float w = (b - a) / spans;
    for (float s : {-1.f, 1.f}) {
      float z = s * 2.83f;
      m.st = plaster;
      m.box({(a + b) / 2, 5.36f, s * 4.42f}, {(b - a) / 2, .41f, 1.64f});
      m.st = insideMall(0xfaffff, .63f);
      m.box({(a + b) / 2, 5.02f, s * 2.75f}, {(b - a) / 2, .057f, .047f});
      m.st = iron;
      for (float y : {5.89f, 6.68f, 6.81f}) m.box({(a + b) / 2, y, z}, {(b - a) / 2, .029f, .029f});
      for (int i = 0; i < spans; i++) {
        float x = a + w * i;
        m.st = insideMall(i % 3 ? 0x485555 : 0x243439);
        m.box({x + w / 2, 7.68f, s * 5.16f}, {w / 2, 1.91f, .062f});
        m.st = plaster;
        for (int j = 0; j < 3; j++) m.box({x + j * w / 3, 7.68f, s * 5.06f}, {.041f, 1.92f, .051f});
        m.box({x + w / 2, 8.64f, s * 5.04f}, {w / 2, .05f, .05f});
        m.box({x + w / 2, 9.67f, s * 5.01f}, {w / 2, .13f, .26f});
        // Curved haunches of the roof ribs.
        vec3 prev{x, 9.75f, s * 5.02f};
        for (int j = 1; j <= 6; j++) {
          float t = j * PI / 18;
          vec3 q{x, 9.75f + 2.8f * sinf(t), s * (2.22f + 2.8f * cosf(t))};
          strut(m, prev, q, .16f, .31f);
          prev = q;
        }
        strut(m, prev, {x, 14.73f, 0}, .16f, .3f);
        m.st = iron;
        for (int j = 0; j < 2; j++) {
          float l = x + w * j * .5f;
          m.box({l, 6.28f, z}, {.035f, .55f, .042f});
          for (float y : {5.89f, 6.68f}) strut(m, {l, y, z}, {l + .5f * w, 12.57f - y, z}, .023f, .023f);
        }
        if (i % 2) continue;
        m.cyl({x, 5.73f, z}, {x, 7.46f, z}, .053f, .046f, 6);
        for (float y : {7.42f, 8.82f}) m.box({x, y, z}, {.183f, .055f, .183f});
        for (float dx : {-.16f, .16f})
          for (float dz : {-.16f, .16f}) m.box({x + dx, 8.12f, z + dz}, {.014f, .7f, .014f});
        m.st = insideMall(0xfff4df, .39f);
        m.box({x, 8.12f, z}, {.15f, .687f, .15f});
      }
    }
    for (int i = 0; i <= spans; i += 5) {
      float x = a + w * i;
      m.st = plaster;
      m.box({x, 5.36f, 0}, {1.36f, .416f, 2.84f});
      m.st = iron;
      for (float edge : {x - 1.29f, x + 1.29f}) {
        for (float y : {5.86f, 6.7f, 6.8f}) m.box({edge, y, 0}, {.036f, .036f, 2.84f});
        for (int j = -4; j <= 4; j++) m.box({edge, 6.28f, .709f * j}, {.031f, .53f, .029f});
      }
    }
  }

  void citiLanding(MB m) {
    const Finish stone = insideMall(0xe9e6de), iron = insideMall(0x303d41);
    m.st = stone;
    m.bbox({-10.15f, 4.95f, -3.54f}, {-7.21f, 5.77f, 5.16f});
    m.bbox({-9, 4.95f, 4.54f}, {13, 5.77f, 9.08f});
    m.bbox({-9, 4.95f, -3.54f}, {13, 5.77f, -2.15f});
    for (float x : {-8.6f, 12.6f}) {
      m.cyl({x, 5.76f, 4.76f}, {x, 11.64f, 4.76f}, .31f, .31f, 12);
      m.cyl({x, 5.76f, -2.99f}, {x, 11.64f, -2.99f}, .31f, .31f, 12);
    }
    auto rail = [&](vec2 a, vec2 b) {
      MB leg = m;
      leg.X = m.X * mAt({a.x, 5.77f, a.y}, atan2f(b.y - a.y, b.x - a.x));
      leg.st = iron;
      float span = len(b - a);
      int n = int(ceilf(span / 1.54f));
      float w = span / n;
      for (float y : {.18f, .91f, 1.05f}) leg.box({span / 2, y, 0}, {span / 2, .028f, .031f});
      for (int j = 0; j <= n; j++) {
        float x = w * j;
        leg.box({x, .48f, 0}, {.033f, .58f, .031f});
        leg.box({x, -.062f, 0}, {.086f, .078f, .098f});
        if (j == n) break;
        for (float y : {.18f, .91f}) strut(leg, {x, y, 0}, {x + w, 1.09f - y, 0}, .019f, .019f);
        leg.box({x + w / 2, .545f, 0}, {.059f, .059f, .026f});
      }
    };
    rail({-7.2f, -2.14f}, {-7.2f, 4.53f});
    rail({-5.31f, 4.53f}, {13, 4.53f});
    rail({-5.31f, -2.14f}, {13, -2.14f});
    // Long strings of small lights over the old pool.
    for (float z : {-.84f, 2.34f, 5.52f}) {
      for (int i = -12; i < 12; i++) {
        auto pt = [&](int j) { return vec3{2 + j * .92f, 8.91f + j * j * .012f, z}; };
        vec3 q = pt(i);
        m.st = iron;
        strut(m, q, pt(i + 1), .014f, .016f);
        m.st = insideMall(0xffefd3, .88f);
        m.box(q - vec3{0, .05f, 0}, {.032f, .059f, .032f});
      }
    }
  }

  void citiPassage(const Mall &p, vec2 a, vec2 b, int start) {
    MB m = mb();
    m.X = p.along(a, b);
    float length = len(b - a);
    m.st = insideMall(0xbfb7a7);
    for (float y : {.27f, 3.88f}) m.box({length / 2, y, .125f}, {length / 2, .063f, .04f});
    int n = int(length / 5.35f);
    const char *name[] = {"FRIENDS", "CITI PLAZA", "LIBRARY"};
    const char *second[] = {"USED BOOKS", "SPACE FOR LEASE", "CENTRAL BRANCH"};
    const unsigned colour[] = {0x964b38, 0x274e5a, 0x455580};
    for (int i = 0; i < n; i++) {
      float x = length * (i + .5f) / n;
      if (i == 1) {
        m.st = insideMall(0x847a69);
        m.box({x, 1.25f, .17f}, {1.21f, 1.25f, .051f});
        for (float s : {-1.f, 1.f}) {
          m.st = insideMall(0x50494a);
          m.box({x + s * .563f, 1.21f, .226f}, {.554f, 1.21f, .035f});
          m.st = insideMall(0xb7b5b4);
          m.box({x + s * .552f, .96f, .284f}, {.514f, .042f, .039f});
        }
        shopName(m, "STAFF ONLY", 0, x, 1.87f, .27f, 1.12f, .14f, 0xd4d0c4);
        continue;
      }
      int k = (i + start) % 3;
      m.st = insideMall(0x282f32);
      m.box({x, 1.83f, .14f}, {1.29f, 1.18f, .054f});
      m.st = insideMall(colour[k], .09f);
      m.box({x, 1.83f, .2f}, {1.24f, 1.13f, .011f});
      for (int j = -3; j <= 3; j++) {
        float y = .97f - .022f * j * j;
        m.st = insideMall(j % 2 ? 0xe1bb7d : 0x90c7c9);
        m.box({x + j * .315f, 2.95f - y / 2, .224f}, {.142f, y / 2, .012f});
      }
      shopName(m, name[k], 3, x, 1.63f, .23f, 2.18f, .356f, 0xfff9e4, .16f);
      shopName(m, second[k], 0, x, 1.09f, .23f, 1.91f, .153f, 0xffefd8);
    }
  }

  void citiStair(MB m) {
    m.X = m.X * mAt({-6.25f, 0, 3.5f}, -PI / 2);
    const Finish white = insideMall(0xebe9e2), dark = insideMall(0x222327);
    // Out of service. The trestle at the comb closes off the office landing.
    for (float y : {0.f, 5.77f}) {
      m.st = white;
      strut(m, {0, y - .57f, 0}, {8.8f, y + 5.27f, 0}, 1.82f, 1.21f);
      m.box({.3f, y + .12f, 0}, {1.4f, .16f, .91f});
      m.st = dark;
      for (int j = 0; j < 30; j++) m.box({.147f + j * .293f, y + j * .1923f, 0}, {.15f, .193f, .75f});
      for (float s : {-.81f, .81f}) {
        m.st = white;
        strut(m, {0, y, s}, {8.8f, y + 5.77f, s}, .18f, .55f);
        m.st = dark;
        strut(m, {0, y + 1.16f, s}, {8.8f, y + 6.93f, s}, .079f, .083f);
        m.box({-.33f, y + 1.16f, s}, {.33f, .04f, .046f});
        for (int i = 0; i < 10; i++) {
          float t = i * PI / 10, t1 = (i + 1) * PI / 10;
          strut(m, {-.66f - .44f * sinf(t), y + .72f + .44f * cosf(t), s},
                   {-.66f - .44f * sinf(t1), y + .72f + .44f * cosf(t1), s}, .081f, .082f);
        }
        m.out = &glass;
        m.st = S(0xb3c8d2, M_PANE, .12f, 0, .28f);
        m.quad({0, y + .13f, s}, {8.8f, y + 5.9f, s}, {8.8f, y + 6.92f, s}, {0, y + 1.16f, s});
        m.out = &mesh;
      }
    }
    m.st = white;
    m.box({1.26f, .49f, 0}, {1.27f, .5f, .91f});
    m.st = insideMall(0x304441);
    m.box({.75f, .07f, 0}, {1.86f, .074f, .931f});
    hold(m, {-1.13f, 0, -.91f}, {5.2f, 4, .91f}, SF_METAL, false);
    MB sign = on(m.X, {-1.08f, 0, 0}, {-1, 0, 0});
    sign.st = dark;
    for (float x : {-.66f, .66f}) sign.box({x, .5f, 0}, {.037f, .5f, .053f});
    sign.box({0, .82f, 0}, {.68f, .17f, .06f});
    shopName(sign, "OUT OF SERVICE", 0, 0, .82f, .07f, 1.18f, .139f, 0xffda78);
  }

  void citiPalm(MB m, float x, float z) {
    m.X = m.X * mTrans({x, 0, z});
    m.st = insideMall(0x20252b);
    m.cyl({0, 0, 0}, {0, .44f, 0}, .24f, .39f, 12);
    m.cyl({0, .44f, 0}, {0, .51f, 0}, .39f, .38f, 12);
    hold(m, {-.29f, 0, -.29f}, {.29f, .8f, .29f}, SF_BRICK);
    Rng r(int(x * x + z * z));
    for (int j = 0; j < 3; j++) {
      vec3 tip{(j - 1) * .28f, j == 1 ? 2.43f : r.r(1.32f, 1.84f), r.r(-.25f, .25f)};
      m.st = insideMall(0x866646);
      m.cyl({tip.x * .47f, .48f, 0}, tip, .047f, .029f, 6);
      for (int i = 0; i < 64; i++) {
        vec3 u = yawDir(r.r(0, TAU)), v = vec3{-u.z, 0, u.x} * .021f;
        vec3 mid = tip + u * r.r(.08f, .35f) + vec3{0, r.r(.06f, .37f), 0};
        vec3 end = mid + u * .258f + vec3{0, r.r(-.83f, .21f), 0};
        m.st = insideMall(i % 2 ? 0x375027 : 0x607137);
        m.quad(tip, mid - v, end, mid + v);
      }
    }
  }

  void citiHall(const Mall &p) {
    MB m = mb();
    m.X = p.X;
    citiArcade(m, -63, -9);
    citiArcade(m, 13, 48);
    citiLanding(m);
    citiStair(m);
    citiPassage(p, {-84.9f, 19.45f}, {-65, 6}, 1);
    citiPassage(p, {-58, 6}, {-78, 26}, 2);
    citiPassage(p, {50, -6}, {77, 18}, 0);
    const Finish trim = insideMall(0x344440), stone = insideMall(0xe2d8c6);
    // The dark circle in the 2026 photograph marks the old fountain.
    m.st = trim;
    m.cyl({2, 0, 2}, {2, .012f, 2}, 2.46f, 2.46f, 48);
    m.st = insideMall(0x484644);
    m.cyl({2, .01f, 2}, {2, .015f, 2}, 2.09f, 2.09f, 48);
    m.st = trim;
    for (float s : {-1.f, 1.f}) {
      for (float a : {3.08f, 3.76f}) {
        m.box({-36, .003f, s * a}, {26.9f, .003f, .087f});
        m.box({30, .003f, s * a}, {17.03f, .003f, .087f});
        m.box({2, .003f, 2 + s * a}, {10.94f, .004f, .085f});
        m.box({2 + s * a, .004f, 4.59f}, {.089f, .004f, 8.08f});
      }
      for (float side : {-1.f, 1.f}) {
        m.st = insideMall(0x965f48);
        m.box({2 + s * 3.42f, .006f, 2 + side * 3.42f}, {.225f, .004f, .225f});
      }
      for (float x : {-9.f, 13.f}) {
        if (s < 0) continue;
        m.st = stone;
        m.cyl({x, 0, 4.76f * s}, {x, 5.4f, 4.76f * s}, .39f, .39f, 14);
        hold(m, {x - .38f, 0, 4.76f * s - .38f}, {x + .38f, 5.4f, 4.76f * s + .38f}, SF_BRICK);
      }
      m.st = trim;
    }
    for (float x : {-53.f, -40.f, -22.f, 22.f, 34.f}) {
      m.st = trim;
      for (float sign : {-1.f, 1.f})
        for (float z : {-3.04f, 3.04f})
          strut(m, {x, .009f, z}, {x + sign * 4.28f, .009f, 0}, .155f, .003f);
      citiPalm(m, x, 0);
    }
    for (vec2 q : {vec2{-6, 11}, {-3, -3}, {8, -3}, {11, 10}, {-59, 5}, {47, -4}}) citiPalm(m, q.x, q.y);
    for (float x : {-4.f, 8.f}) prop(PR_LOUNGE, p.at({x, 10.31f}), p.yaw + PI);
    mallAmenity(p, {-6.33f, 5.48f}, -PI / 2, 2);
    mallAmenity(p, {47, 3}, PI / 2, 2);
    mallAmenity(p, {-58, -5.14f}, 0, 0);
    for (auto &a : p.machines) mallAmenity(p, a.at, a.angle, 1);

    // Library passage and office windows on the far side of the former pool.
    m.st = insideMall(0x394544);
    m.bbox({-3.6f, 0, -3.48f}, {8, 3.96f, -3.33f});
    for (int j = 0; j < 8; j++) {
      float x = -2.83f + 1.43f * j;
      m.st = insideMall(0xa3a6a4);
      m.box({x - .71f, 1.49f, -3.31f}, {.05f, 1.49f, .074f});
      m.box({x, 2.47f, -3.31f}, {.71f, .047f, .074f});
      m.box({x, .12f, -3.31f}, {.71f, .12f, .074f});
      m.st = insideMall(j > 1 && j < 6 ? 0x354246 : 0x71817d);
      m.box({x, 1.36f, -3.32f}, {.65f, 1.13f, .028f});
    }
    shopName(m, "LONDON PUBLIC LIBRARY", 0, 2.23f, 3.44f, -3.21f, 8.17f, .529f, 0xfef7ec, .12f);
    shopName(m, "HUDSON BAY PASSAGEWAY", 0, 2.23f, 2.81f, -3.21f, 4.65f, .211f, 0xeaf3ee);
    for (float z : {-3.43f, 8.94f}) {
      m.st = insideMall(0x596566);
      m.box({2, 7.79f, z}, {10.93f, 2.36f, .073f});
      m.st = stone;
      m.box({2, 5.28f, z}, {10.95f, .436f, .27f});
      m.box({2, 9.46f, z}, {10.95f, .089f, .14f});
      for (int i = -7; i <= 7; i++) m.box({2 + i * 1.48f, 7.79f, z}, {.057f, 2.38f, .157f});
    }
    for (float x : {-46.125f, 30.5f}) {
      for (float s : {-1.f, 1.f}) {
        MB sign = on(m.X, {x, 0, 0}, {s, 0, 0});
        sign.st = trim;
        sign.box({0, 3.88f, .036f}, {1.92f, .26f, .042f});
        for (float u : {-1.54f, 1.54f}) sign.box({u, 4.59f, .039f}, {.017f, .52f, .017f});
        shopName(sign, s > 0 ? "CLARENCE STREET" : "WELLINGTON STREET", 0, 0, 3.88f, .086f, 3.41f, .21f, 0xf4f2ed);
      }
    }
    for (auto &line : p.halls) {
      MB lamps = mb();
      lamps.X = p.along(line.a, line.b);
      if (line.a.x >= -61 && line.a.x < 48) continue;
      for (float z : {-2.47f, 2.47f}) {
        float length = len(line.b - line.a);
        lamps.st = insideMall(0xe0d4c5);
        lamps.box({length / 2, 5.17f, z}, {length / 2, .19f, .61f});
        lamps.st = insideMall(0xfff3db, .61f);
        for (float x = 1; x < length; x += 2.85f) lamps.cyl({x, 4.96f, z}, {x, 5, z}, .16f, .16f, 8);
        lamps.st = trim;
        lamps.box({length / 2, .003f, z}, {length / 2, .003f, .092f});
      }
    }
  }
