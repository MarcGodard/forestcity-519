  void mallVault(const Mall &p, Mall::Sky sky, float under, bool fine) {
    MB m = mb();
    m.X = mAt(p.at(sky.at), p.yaw + sky.turn);
    const float a = sky.a, b = sky.b;
    const Finish white = insideMall(0xebeef2, .042f), blue = insideMall(0xc3def8, 0, .74f);
    for (float s : {-1.f, 1.f}) {
      m.st = white;
      float lo = -b, hi = b;
      // The long galleries open onto the octagon at Citi Plaza.
      if (sky.type == 6) lo = 5.35f - sky.at.y;
      if (p.seed == 37261 && sky.type == 5 && sky.at.x * s < 0) hi = -3.61f;
      m.box({s * a, (under + p.roof) * .5f, (lo + hi) * .5f}, {.1f, (p.roof - under) * .5f, (hi - lo) * .5f});
      m.box({0, (under + p.roof) * .5f, s * b}, {a, (p.roof - under) * .5f, .1f});
    }
    const Finish glassTop = S(0x58737d, M_METAL, .22f, 0, .51f), railTop = S(0x535b5c, M_METAL, .52f);
    vec3 up{0, .049f, 0};
    auto slope = [&](float z, float span, float width, float low, float high) {
      if (!fine) return;
      vec3 o = xform(m.X, {0, p.roof, z});
      solid(SOL_WEDGE, o, {span, 0, width}, p.yaw + sky.turn + (z < 0 ? PI / 2 : -PI / 2),
            o.y, o.y + low, o.y + high, SF_METAL);
    };
    if (sky.type == 6) return citiLantern(m, a, b, p.roof, fine);
    if (sky.type == 5) {
      const Finish steel = p.seed == 37261 ? white : insideMall(0x48788b, .044f);
      int bays = int(ceilf(a * 1.6f)), rows = int(ceilf(b * 1.24f));
      for (float z : {-b, b}) {
        vec3 l{-a, p.roof, z}, r{a, p.roof, z}, u{-a, p.roof + sky.rise, 0}, v{a, u.y, 0};
        slope(z / 2, b / 2, a, 0, sky.rise);
        m.st = insideMall(0xb8dcf4, .18f, .74f);
        m.quad(l, r, v, u);
        for (float x : {-a, a}) m.quad({x, l.y, z}, {x, u.y, 0}, {x, l.y, 0}, {x, l.y, 0});
        m.st = glassTop;
        m.quad(l + up, r + up, v + up, u + up);
        for (float x : {-a, a}) {
          float e = 1.001f * x;
          m.quad({e, l.y, z}, {e, u.y, 0}, {e, l.y, 0}, {e, l.y, 0});
        }
        m.st = steel;
        for (int i = 0; i <= bays; i++) {
          float x = a * (2.f * i / bays - 1);
          bool web = i % 4 == 0 || i == bays;
          if (fine || web) strut(m, {x, l.y, z}, {x, u.y, 0}, web ? .14f : .044f, web ? .24f : .075f);
        }
        for (int j = 0; j < rows; j++) {
          float f = float(j) / rows;
          if (fine || !j) strut(m, lerp(l, u, f), lerp(r, v, f), .055f, .076f);
        }
        for (float x : {-a, a})
          for (int j = 0; j < rows; j++) {
            float f = float(j) / rows;
            strut(m, {x, l.y, z * f}, {x, u.y - sky.rise * f, z * f}, .063f, .063f);
          }
      }
      m.box({0, p.roof + sky.rise, 0}, {a, .085f, .09f});
      return;
    }
    if (sky.type == 3) {
      m.st = blue;
      m.quad({-a, p.roof, -b}, {a, p.roof, -b}, {a, p.roof, b}, {-a, p.roof, b});
      m.st = white;
      int n = (int)ceilf(a * .75f);
      for (int i = -n; i <= n; i++) m.box({a * i / n, p.roof, 0}, {.052f, .16f, b}, 48);
      m.box({0, p.roof - .04f, 0}, {a, .12f, .05f}, 3);
      for (float z : {-b, b}) {
        vec3 l{-a, p.roof + .22f, z}, r{a, l.y, z}, u{-a, p.roof + .96f, 0}, v{a, u.y, 0};
        slope(z / 2, b / 2, a, .22f, .96f);
        m.st = glassTop;
        m.quad(l, r, v, u);
        for (float x : {-a, a}) m.quad({x, l.y, z}, {x, u.y, 0}, {x, l.y, 0}, {x, l.y, 0});
        m.st = railTop;
        m.box({0, p.roof + .13f, z}, {a + .1f, .135f, .104f});
        for (int i = -n; i <= n; i++) strut(m, {a * i / n, l.y, z}, {a * i / n, u.y, 0}, .083f, .10f);
      }
      m.box({0, p.roof + .95f, 0}, {a, .084f, .086f});
      return;
    }
    if (sky.type) {
      // A square lantern in the north court, an octagonal crown over Guest Services.
      int n = sky.type == 1 ? 24 : 16;
      float flat = sky.type == 2 ? .385f : .58f;
      if (fine) hold(m, {-a * flat, p.roof, -b * flat}, {a * flat, p.roof + sky.rise, b * flat}, SF_METAL, false);
      for (float sign : {-1.f, 1.f}) {
        float size = (1 - flat) * .5f;
        slope(sign * b * (1 - size), b * size, a * flat, 0, sky.rise);
        if (fine) {
          vec3 o = xform(m.X, {sign * a * (1 - size), p.roof, 0});
          solid(SOL_WEDGE, o, {a * size, 0, b * flat}, p.yaw + sky.turn + (sign > 0 ? PI : 0), o.y, o.y, o.y + sky.rise, SF_METAL);
          // The corners taper in both directions.
          for (int j = 0; j < 10; j++) {
            float x = a * (1 - (1 - flat) * (j + .5f) / 10);
            float z = b * x / a;
            float high = p.roof + sky.rise * (j + .5f) / 10;
            for (float side : {-1.f, 1.f}) {
              float w = (z - b * flat) / 2, centre = side * (z - w);
              hold(m, {sign * x - a * size / 10, p.roof, centre - w}, {sign * x + a * size / 10, high, centre + w}, SF_METAL, false);
              hold(m, {sign * (flat * a + w * a / b) - w * a / b, p.roof, side * z - b * size / 10},
                      {sign * (flat * a + w * a / b) + w * a / b, high, side * z + b * size / 10}, SF_METAL, false);
            }
          }
        }
      }
      auto corner = [&](int i, bool high) {
        float t = TAU * i / n, x = cosf(t), z = sinf(t), r = std::max(fabsf(x), fabsf(z));
        if (high) r = sky.type == 2 ? r * 2.6f : std::max(r, (fabsf(x) + fabsf(z)) * .7071f) * 1.65f;
        return vec3{x * a / r, p.roof + (high ? sky.rise : 0), z * b / r};
      };
      for (int i = 0; i < n; i++) {
        vec3 v = corner(i, false), w = corner(i + 1, false), u = corner(i, true), t = corner(i + 1, true);
        m.st = blue;
        m.quad(v, w, t, u);
        m.quad(u, t, {0, u.y, 0}, {0, u.y, 0});
        m.st = glassTop;
        m.quad(v + up, w + up, t + up, u + up);
        m.quad(u + up, t + up, {0, u.y + up.y, 0}, {0, u.y + up.y, 0});
        m.st = white;
        strut(m, v, u, .12f, .18f);
        strut(m, t, u, .14f, .26f);
        if (i % 2 == 0) strut(m, u, {0, u.y, 0}, .1f, .14f);
        if (fine) strut(m, lerp(u, v, .61f), lerp(t, w, .61f), .063f, .09f);
      }
      return;
    }
    // Paired curved trusses span the food court.
    auto rib = [&](float x, int i) {
      float t = i / 5.f - 1;
      return vec3{x, p.roof + sky.rise * (1 - t * t), b * t};
    };
    for (int i = 0; i < 10; i++) {
      vec3 l = rib(-a, i), r = rib(a, i), s = rib(a, i + 1), t = rib(-a, i + 1);
      m.st = blue;
      m.quad(l, r, s, t);
      m.st = glassTop;
      m.quad(l + up, r + up, s + up, t + up);
      slope((l.z + t.z) / 2, b * .1f, a, std::min(l.y, t.y) - p.roof, std::max(l.y, t.y) - p.roof + .06f);
      if (fine) {
        m.st = white;
        strut(m, l, r, .082f, .103f);
      }
      for (float side : {-a, a}) {
        vec3 x = rib(side, i), y = rib(side, i + 1);
        m.st = blue;
        m.quad(x, y, {side, p.roof, y.z}, {side, p.roof, x.z});
        vec3 out{copysignf(.036f, side), 0, 0};
        m.st = glassTop;
        m.quad(x + out, y + out, {side + out.x, p.roof, y.z}, {side + out.x, p.roof, x.z});
        m.st = white;
        if (i) strut(m, x, {side, p.roof, x.z}, .073f, .073f);
      }
    }
    int n = (int)ceilf(a / 1.35f);
    for (int i = 0; i <= n; i++) {
      float x = a * (2.f * i / n - 1);
      for (int j = 0; j < 10; j++) {
        vec3 s = rib(x, j), t = rib(x, j + 1), down{0, .47f, 0};
        m.st = white;
        strut(m, s, t, .112f, .15f);
        if (fine) {
          strut(m, s - down, t - down, .06f, .08f);
          strut(m, s - (j % 2 ? down : vec3{}), t - (j % 2 ? vec3{} : down), .042f, .042f);
        }
      }
    }
  }
  void mallRoof(const TownHouse &h, const Mall &p, bool fine) {
    const float under = p.above ? p.roof - .91f : 5.36f;
    auto lightsAbove = p.lights;
    MB m = mb();
    m.X = p.X;
    vec3 o = p.at(p.origin), u = xdir(p.X, {1, 0, 0}), v = xdir(p.X, {0, 0, 1});
    std::vector<std::vector<vec2>> pieces;
    for (auto &q : h.part) {
      std::vector<vec2> part;
      for (int i : q) {
        vec3 d = vec3{h.p[i].x, 0, h.p[i].y} - o;
        part.push_back({dot(u, d), dot(v, d)});
      }
      pieces.push_back(part);
    }
    auto faces = [&](float y, Finish f, bool below) {
      m.st = f;
      for (auto &part : pieces) {
        uint32_t start = (uint32_t)mesh.v.size();
        for (size_t i = 0; i < part.size(); i++) {
          vec2 pt = part[below ? i : part.size() - 1 - i];
          m.vert({pt.x, y, pt.y}, {0, below ? -1.f : 1.f, 0}, p.seed == 37261 && !y ? pt * 1.7f : pt);
          if (i > 1) m.tri(start, start + (uint32_t)i - 1, start + (uint32_t)i);
        }
      }
    };
    Finish stone = p.seed == 15344 ? insideMall(0xe3d8c8, 0, .21f) : insideMall(0xded9ce, 0, .2f);
    if (p.seed == 50885) stone = insideMall(0x9d826e, 0, .28f);
    if (p.seed == 37261) stone = insideMall(0xb1a590, 0, .2f);
    if (fine && !p.rise) faces(0, stone, false);
    if (p.above)
      for (auto &g : p.galleries) {
        vec2 d = g.b - g.a;
        lightsAbove.push_back({(g.a + g.b) * .5f, len(d) * p.scale * .5f, g.half, 0, 4, atan2f(d.y, d.x)});
        if (fine && g.kind != Mall::Gallery::VOID_ROOM) mallGallery(p, g, under);
      }
    for (auto &r : p.stairs) {
      mallStair(p, r, fine);
      vec2 d = r.b - r.a;
      lightsAbove.insert(lightsAbove.begin(), {(r.a + r.b) * .5f, len(d) * p.scale * .5f, 1.4f, 0, 4, atan2f(d.y, d.x)});
    }
    size_t stairs = p.stairs.size() + (p.above ? p.galleries.size() : 0);
    for (auto s : lightsAbove) {
      if (s.type != 4) mallVault(p, s, under, fine);
      vec2 c = (s.at - p.origin) * p.scale;
      std::vector<std::vector<vec2>> keep;
      for (auto &part : pieces) {
        bool apart = false;
        for (vec2 n : {vec2{1, 0}, vec2{-1, 0}, vec2{0, 1}, vec2{0, -1}})
          if (std::all_of(part.begin(), part.end(), [&](vec2 q) { return dot(q - c, n) > s.a + s.b; })) apart = true;
        if (apart) {
          keep.push_back(std::move(part));
          continue;
        }
        for (vec2 axis : {vec2{1, 0}, vec2{-1, 0}, vec2{0, 1}, vec2{0, -1}}) {
          vec2 n{cosf(s.turn) * axis.x - sinf(s.turn) * axis.y, sinf(s.turn) * axis.x + cosf(s.turn) * axis.y};
          if (part.empty()) break;
          std::vector<vec2> out, in;
          vec2 a = part.back();
          auto side = [&](vec2 pt) { return dot(n, pt - c) - (axis.x ? s.a : s.b); };
          for (vec2 b : part) {
            float l = side(a), r = side(b);
            if ((l > 0) != (r > 0)) {
              vec2 crossPoint = a + (b - a) * (l / (l - r));
              in.push_back(crossPoint), out.push_back(crossPoint);
            }
            (r > 0 ? out : in).push_back(b);
            a = b;
          }
          if (out.size() >= 3) keep.push_back(std::move(out));
          part.swap(in);
        }
      }
      pieces.swap(keep);
      if (s.type == 4 && --stairs == 0 && fine) {
        for (auto &part : pieces) {
          Poly roof;
          for (auto pt : part) {
            vec3 q = o + u * pt.x + v * pt.y;
            roof.push_back({q.x, q.z});
          }
          if (roof.size() <= 6) solidPoly(roof, o.y + under, o.y + p.roof, SF_BRICK);
          else
            for (size_t i = 2; i < roof.size(); i++)
              solidPoly({roof[0], roof[i - 1], roof[i]}, o.y + under, o.y + p.roof, SF_BRICK);
        }
      }
    }
    if (!p.above || fine) faces(p.roof, p.above ? stone : S(0x625f58, M_ROOF, .92f, 0, .1f), false);
    if (fine) {
      faces(under, p.seed == 15344 ? insideMall(0xfff4e7, .035f, .38f) : insideMall(0xf6f5f2, .06f, .4f), true);
      if (!p.rise) townSolid(h, 0, o.y);
      if (p.stairs.empty() && !p.above) townSolid(h, o.y + under, o.y + p.roof);
    }
  }

  // An exposed steel flight between roof levels.
  void mallFlight(MB m, float h) {
    float w = h * 1.66f;
    m.X = m.X * mTrans({-w, 0, 0});
    int n = int(ceilf(h / .18f));
    m.st = S(0x747879, M_METAL, .58f);
    for (int i = 0; i < n; i++)
      m.bbox({i * w / n, i * h / n, -.91f}, {(i + 1) * w / n, (i + 1) * h / n, .91f}, 6);
    vec3 o = xform(m.X, {w / 2, 0, 0});
    solid(SOL_WEDGE, o, {w / 2, 0, .91f}, atan2f(m.X.m[2], m.X.m[0]), o.y - .01f, o.y, o.y + h, SF_METAL);
    for (float z : {-.91f, .91f}) {
      strut(m, {0, 0, z}, {w, h, z}, .084f, .29f);
      m.st = S(0xe7a321, M_METAL, .49f);
      for (int i = 0; i < 5; i++) {
        float x = w * i * .25f, y = h * i * .25f;
        m.box({x, y + .54f, z}, {.027f, .54f, .027f});
        hold(m, {x - .03f, 0, z - .03f}, {x + .03f, y + 1.08f, z + .03f}, SF_METAL);
      }
      for (float y : {.54f, 1.08f}) strut(m, {0, y, z}, {w, h + y, z}, .06f, .06f);
      m.st = S(0x747879, M_METAL, .58f);
    }
  }
  void mallAir(const Mall &p, bool fine) {
    MB m = mb();
    mat4 roof = p.X * mTrans({0, p.roof, 0});
    // The big stores sit diagonally to the covered walks.
    auto plant = [&](vec2 c, bool align = true) {
      for (auto &d : p.decks) {
        vec3 v = xdir(mYaw(-d.turn), {c.x, 0, c.y});
        if (v.x > d.lo.x && v.x < d.hi.x && v.z > d.lo.y && v.z < d.hi.y)
          return roof * mTrans({c.x, d.rise, c.y}) * mYaw(align ? d.turn : 0);
      }
      return roof * mTrans({c.x, 0, c.y});
    };
    const Finish tin = S(0xa9a99e, M_METAL, .69f), trim = S(0x62635f, M_METAL, .52f), dark = S(0x27292a, M_METAL, .61f);
    for (auto &d : p.decks) {
      vec2 a = d.lo, b = d.hi;
      float h = d.rise;
      m.X = roof * mYaw(d.turn);
      m.st = S(0x89877f, M_CORRUGATE, .73f);
      m.bbox({a.x, 0, a.y}, {b.x, h, b.y}, 12);
      hold(m, {a.x, 0, a.y}, {b.x, h, b.y}, SF_METAL, false);
      m.st = S(d.colour, M_ROOF, .96f, 0, d.weathered ? .2f : .1f);
      m.quad({a.x, h, b.y}, {b.x, h, b.y}, {b.x, h, a.y}, {a.x, h, a.y});
      m.st = trim;
      for (float x : {a.x, b.x}) m.bbox({x - .105f, h - .11f, a.y}, {x + .105f, h + .09f, b.y});
      for (float z : {a.y, b.y}) m.bbox({a.x, h - .11f, z - .105f}, {b.x, h + .09f, z + .105f});
      if (!fine) continue;
      m.X = m.X * mAt({d.landing.x, 0, d.landing.y}, d.direction);
      mallFlight(m, h);
    }
    Rng r(p.seed);
    for (vec2 c : p.units) {
      m.X = plant(c) * mYaw(r.chance(.35f) ? PI / 2 : 0);
      float a = r.r(1.36f, 2.23f), b = r.r(.84f, 1.18f), h = r.r(1.45f, 2.04f);
      m.st = r.chance(.5f) ? tin : S(0x888881, M_METAL, .68f);
      m.bbox({-a, .14f, -b}, {a, h, b}, 4);
      if (!fine) continue;
      hold(m, {-a, 0, -b}, {a, h + .07f, b}, SF_METAL, false);
      m.st = trim;
      m.box({0, h, 0}, {a + .044f, .046f, b + .044f});
      m.st = dark;
      m.box({0, .11f, 0}, {a + .025f, .11f, b + .025f}, 12);
      for (float t : {-1.f, 1.f}) {
        m.st = dark;
        m.cyl({a * .51f * t, h + .04f, 0}, {a * .51f * t, h + .113f, 0}, .53f, .51f, 12);
        float z = (b + .017f) * t;
        m.box({-.33f, h * .51f, z}, {a - .51f, h * .291f, .016f}, 15);
        m.st = trim;
        for (int i = -4; i <= 4; i++)
          m.box({-.33f, h * (.51f + i * .062f), z + .035f * t}, {a - .51f, .027f, .022f}, 15);
        m.st = S(0x3c403f, M_METAL, .65f);
        for (float x : {a - .71f, a - .16f}) m.box({x, h * .54f, z}, {.017f, h * .37f, .017f}, 15);
        m.st = S(0xf6eed7);
        m.box({a - .425f, h * .7f, z}, {.177f, .096f, .023f}, 15);
        m.st = S(0xc54a18);
        m.box({a - .425f, h * .758f, z}, {.176f, .041f, .028f}, 15);
      }
    }
    if (!fine) return;
    for (vec2 c : p.vents) {
      m.X = plant(c);
      float h = r.r(.64f, 1.24f);
      m.st = dark;
      m.box({0, .132f, 0}, {.55f, .132f, .55f}, 4);
      m.st = trim;
      m.cyl({0, .24f, 0}, {0, h, 0}, .31f, .31f, 8);
      m.st = tin;
      m.cyl({0, h - .16f, 0}, {0, h, 0}, .57f, .38f, 8);
      hold(m, {-.38f, 0, -.38f}, {.38f, h, .38f}, SF_METAL);
    }
    for (const auto &q : p.ducts) {
      vec2 d = q.b - q.a;
      float w = len(d);
      m.X = plant(q.a, false) * mYaw(atan2f(d.y, d.x));
      m.st = tin;
      m.bbox({0, .19f, -.39f}, {w, .88f, .39f});
      hold(m, {0, 0, -.39f}, {w, .88f, .39f}, SF_METAL, false);
      m.st = trim;
      for (float x = .22f; x < w; x += 1.6f) m.box({x, .45f, 0}, {.044f, .46f, .424f}, 7);
    }
    for (auto &r : p.stairs) {
      vec2 d = r.b - r.a;
      m.X = roof * mTrans({(r.b.x - p.origin.x) * p.scale, 0, (r.b.y - p.origin.y) * p.scale}) * mYaw(atan2f(d.y, d.x));
      m.st = S(0x403f3d, M_ROOF, .94f);
      for (int j = 0; j < 5; j++) m.box({.52f + j * .91f, .014f, 0}, {.44f, .016f, 1.27f}, 4);
      m.st = S(0xe7a321, M_METAL, .62f);
      for (float z : {-1.14f, 1.14f}) m.box({2.37f, .033f, z}, {2.22f, .004f, .044f}, 55);
    }
  }
