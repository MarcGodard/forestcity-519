  // The inside edge of a balcony, looking across the opening.
  void mallRail(vec3 a, vec3 b, float thickness) {
    float w = len(b - a);
    if (w < .02f) return;
    MB m = mb();
    m.X = mAt(a, atan2f(b.z - a.z, b.x - a.x));
    m.st = insideMall(0xeef4ff, .17f);
    m.bbox({0, -thickness, -.12f}, {w, 0, .01f});
    m.st = insideMall(0x84675a);
    m.box({w / 2, -.088f, .024f}, {w / 2, .084f, .025f});
    // Recessed light and a silver reveal under the lip of the balcony.
    m.st = insideMall(0x908b85);
    m.box({w / 2, .109f - thickness, .016f}, {w / 2, .016f, .014f});
    m.st = insideMall(0xffedd6, .67f);
    m.box({w / 2, .077f - thickness, .015f}, {w / 2, .017f, .013f});
    m.st = insideMall(0xe4deda);
    m.box({w / 2, -thickness, -.24f}, {w / 2, .045f, .25f});
    m.st = insideMall(0x8e9da2);
    m.box({w / 2, .055f, -.02f}, {w / 2, .063f, .048f});
    m.st = insideMall(0x949ca3);
    m.box({w / 2, 1.067f, -.02f}, {w / 2, .024f, .03f});
    hold(m, {0, -thickness, -.093f}, {w, 1.09f, .016f}, SF_METAL);
    edgeRail(m, {0, 1.091f, -.02f}, {w, 1.091f, -.02f}, SF_METAL, "Mall Railing");
    int count = (int)ceilf(w / 1.58f);
    for (int i = 0; i < count; i++) {
      float x = w * i / count;
      m.st = insideMall(0x7b959c, .01f);
      m.box({x, .59f, -.02f}, {.006f, .47f, .012f});
      m.st = insideMall(0x7d7270);
      for (float y : {.21f, .96f}) m.box({x, y, -.02f}, {.038f, .029f, .027f});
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
    solid(SOL_WEDGE, o, {w / 2, 0, b}, angle, o.y - .02f, o.y, o.y + h, SF_CONCRETE);  // tiles; a belt hums like metal but does not ring under a shoe
    int n = int(ceilf(h / (moving ? .204f : .17f)));
    float tread = w / n, riser = h / n;
    if (moving) {
      // A steel comb at either end hides the return.
      for (int end : {0, 1}) {
        m.st = insideMall(0x847774, 0, .93f);
        m.box({end ? w + 1 : -1, end * h + .012f, 0}, {1, .009f, b + .37f});
        m.st = insideMall(0x858891);
        m.box({end ? w + .37f : -.37f, end * h + .021f, 0}, {.38f, .01f, b});
      }
    } else {
      for (int i = 0; i < n; i++) {
        float x = i * tread, y = riser * (i + 1);
        m.st = insideMall(0xd4cec4);
        m.bbox({x, y - riser, -b}, {x + tread, y, b});
        m.st = insideMall(0x807669);
        m.box({x + .02f, y, 0}, {.022f, .006f, b});
      }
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
          float sign = end ? 1.f : -1.f;
          vec3 a{end * w, end * h, z}, c = a + vec3{sign * .65f, .62f, 0};
          m.st = insideMall(0x767886);
          m.box(a + vec3{.46f * sign, .14f, 0}, {.47f, .14f, .114f});
          m.st = insideMall(end == (z > 0) ? 0x6bf397 : 0xff3f30, .52f);
          m.box(a + vec3{.93f * sign, .11f, 0}, {.012f, .035f, .058f});
          auto edge = [&](int i) {
            float angle = PI * i / 12;
            return c + vec3{sign * .44f * sinf(angle), .44f * cosf(angle), 0};
          };
          Finish rubber = insideMall(0x22222b);
          m.st = rubber;
          strut(m, a + vec3{0, 1.06f, 0}, edge(0), .08f, .063f);
          for (int i = 0; i < 12; i++) {
            m.st = rubber;
            strut(m, edge(i), edge(i + 1), .08f, .063f);
          }
          m.out = &glass;
          m.st = S(0x8caeb8, M_PANE, .09f, 0, .1f);
          m.quad(a + vec3{0, .18f, 0}, edge(12), edge(0), a + vec3{0, 1.06f, 0});
          for (int i = 0; i < 12; i++) m.quad(c, edge(i), edge(i + 1), c);
          m.out = &mesh;
          hold(m, {std::min(a.x, c.x) - .23f, a.y, z - .08f}, {std::max(a.x, c.x) + .23f, a.y + 1.09f, z + .08f}, SF_METAL);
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
  // Same clock in play and on film. The two runs level out as they pass the combs.
  static void mallTreads(MB m, const Mall &p, float time, vec3 eye) {
    for (auto &g : p.galleries) {
      if (g.kind != Mall::Gallery::PAIR || len(p.world(g.a) - eye) > 105) continue;
      m.X = p.along(g.a, g.b);
      m.X.m[13] += p.base;
      float w = len(g.b - g.a) * p.scale;
      int n = (int)ceilf(p.roof / .204f);
      float tread = w / n;
      float phase = p.open(Mall::HALL) ? fmodf(time * Mall::beltSpeed, tread) : 0;
      for (float s : {-1.f, 1.f}) {
        float a = s < 0 ? .11f - g.half : .09f, b = s < 0 ? -.09f : g.half - .11f;
        float low = .032f;
        for (int i = -3; i <= n + 2; i++) {
          float left = i * tread - phase * s;
          float x = std::max(-.54f, left), r = std::min(w + .54f, left + tread);
          if (r <= x) continue;
          float y = .032f + p.roof * sat((left + .62f * tread) / w);
          m.st = insideMall(0x494955);
          if (y > low) m.quad({x, low, a}, {x, low, b}, {x, y, b}, {x, y, a});
          float lip = std::min(x + .029f, r);
          m.st = insideMall(0xe9bd40, .05f);
          m.quad({x, y, b}, {lip, y, b}, {lip, y, a}, {x, y, a});
          if (r > lip) {
            m.st = insideMall(0x8e9096, 0, .87f);
            m.quad({lip, y, b}, {r, y, b}, {r, y, a}, {lip, y, a});
          }
          low = y;
        }
      }
    }
  }
