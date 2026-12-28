  // The inside edge of a balcony, looking across the opening.
  void mallRail(vec3 a, vec3 b, float thickness) {
    float w = len(b - a);
    if (w < .02f) return;
    MB m = mb();
    m.X = mAt(a, atan2f(b.z - a.z, b.x - a.x));
    m.st = insideMall(0xf8f8f8, .045f);
    m.bbox({0, -thickness, -.12f}, {w, 0, .01f});
    m.st = insideMall(0x50423c);
    m.box({w / 2, -.088f, .024f}, {w / 2, .084f, .025f});
    m.st = insideMall(0x8e9da2);
    m.box({w / 2, .055f, -.02f}, {w / 2, .063f, .048f});
    m.st = insideMall(0x405059);
    m.box({w / 2, 1.067f, -.02f}, {w / 2, .024f, .03f});
    hold(m, {0, -thickness, -.093f}, {w, 1.09f, .016f}, SF_METAL);
    int count = (int)ceilf(w / 1.58f);
    for (int i = 0; i < count; i++) {
      float x = w * i / count;
      m.st = insideMall(0x93abb1, .023f);
      m.box({x, .59f, -.02f}, {.009f, .47f, .012f});
      m.out = &glass;
      m.st = S(0x98b6c3, M_PANE, .1f, 0, .1f);
      m.quad({x, .1f, -.02f}, {x + w / count, .1f, -.02f}, {x + w / count, 1.06f, -.02f}, {x, 1.06f, -.02f});
      m.out = &mesh;
    }
  }

  void mallGallery(const Mall &p, const Mall::Gallery &g, float under) {
    const float w = len(g.b - g.a) * p.scale, b = g.half, h = p.roof;
    const bool moving = g.kind == Mall::Gallery::PAIR;
    MB m = mb();
    m.X = p.along(g.a, g.b);
    auto rail = [&](float x, float z, float X, float Z) {
      mallRail(xform(m.X, {x, h, z}), xform(m.X, {X, h, Z}), h - under);
    };
    rail(0, -b, w, -b);
    rail(w, b, 0, b);
    rail(0, b, 0, -b);
    if (g.kind == Mall::Gallery::WELL) return rail(w, -b, w, b);
    vec3 o = xform(m.X, {w * .5f, 0, 0});
    float angle = atan2f(m.X.m[2], m.X.m[0]);
    solid(SOL_WEDGE, o, {w / 2, 0, b}, angle, o.y - .02f, o.y, o.y + h, SF_METAL);
    int n = int(ceilf(h / (moving ? .204f : .17f)));
    float tread = w / n, riser = h / n;
    Finish face = insideMall(moving ? 0x56585c : 0xd4cec4), edge = insideMall(moving ? 0xefce4a : 0x807669);
    for (int i = 0; i < n; i++) {
      float x = i * tread, y = riser * (i + 1);
      m.st = face;
      m.bbox({x, y - riser, -b}, {x + tread, y, b});
      m.st = edge;
      m.box({x + .02f, y, 0}, {.022f, .006f, b});
    }
    for (float z : {-b + .09f, 0.f, b - .09f}) {
      if (!moving && z == 0) continue;
      m.st = insideMall(moving ? 0x848a8c : 0xede6dc);
      strut(m, {0, .1f, z}, {w, h + .1f, z}, .22f, .38f);
      m.st = insideMall(moving ? 0x21212a : 0x79624c);
      strut(m, {0, 1.06f, z}, {w, h + 1.06f, z}, .08f, .08f);
      for (int i = 0; i < n; i += 2) {
        float x = i * tread, y = i * riser;
        hold(m, {x, y, z - .078f}, {std::min(x + 2 * tread, w), y + 1.14f, z + .078f}, SF_METAL);
      }
      if (moving) {
        for (int end : {0, 1}) {
          vec3 a{end * w, end * h, z}, d{end ? .85f : -.85f, 0, 0};
          vec3 c = a + d;
          m.cyl(c + vec3{0, .62f, -.04f}, c + vec3{0, .62f, .04f}, .47f, .47f, 16);
          strut(m, a + vec3{0, 1.06f, 0}, c + vec3{0, 1.06f, 0}, .08f, .08f);
          hold(m, {std::min(a.x, c.x), a.y, z - .08f}, {std::max(a.x, c.x), a.y + 1.09f, z + .08f}, SF_METAL);
        }
      }
      m.out = &glass;
      m.st = S(0x8caeb8, M_PANE, .09f, 0, .1f);
      m.quad({0, .08f, z}, {w, h + .08f, z}, {w, h + 1.05f, z}, {0, 1.05f, z});
      m.out = &mesh;
    }
    for (float z : {-b, b}) {
      m.st = insideMall(0xb3b4b9);
      m.quad({0, 0, z}, {w, 0, z}, {w, h, z}, {0, 0, z});
    }
    m.st = insideMall(0xaaa7a2);
    m.bbox({w - .05f, 0, -b}, {w, h, b});
  }
