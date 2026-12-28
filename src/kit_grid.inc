  // High voltage lines. The steelwork stands in both looks of the tile.
  static vec3 gridBase(const TownTile::Pylon &p) {
    return {p.p.x, gTown.lift(p.p.x, p.p.y) + CURB, p.p.y};
  }
  static float gridSag(float length) { return std::min(8.f, .00009f * length * length); }
  void townGrid(const TownTile &t, bool fine) {
    MB m = mb();
    const Finish steel = S(0x707c7e, M_METAL, .56f), dark = S(0x3b4343, M_METAL, .58f), cement = S(0x999388, M_STONE, .85f);
    const auto bar = [&](vec3 a, vec3 b, float r) { m.cyl(a, b, r, r, 3, false); };
    const auto pad = [&](vec3 p, float h, float r, float yaw) {
      m.st = cement;
      m.box(p + vec3{0, -.5f, 0}, {r, .92f, r});
      if (fine) {
        const vec3 c = xform(m.X, p);
        solid(SOL_BOX, c, {r, 0, r}, yaw, c.y - 1.5f, c.y + h, c.y + h, SF_METAL);
      }
    };
    for (auto &p : t.pylon) {
      const float w = p.width(), high = p.lower() + (p.single() ? 5.f : 9.5f);
      m.X = mAt(gridBase(p), p.yaw());
      if (p.form() == 1 || p.terminal()) {
        pad({0, 0, 0}, high, .88f, p.yaw());
        m.st = steel;
        m.cyl({0, 0, 0}, {0, high, 0}, .66f, .24f, fine ? 9 : 4, false);
      } else {
        const auto leg = [&](int i, float y) {
          const float h = .46f + 2.45f * std::max(0.f, 1 - y / (p.lower() + 2));
          return vec3{i & 2 ? h : -h, y, (i ^ (i >> 1)) & 1 ? h : -h};
        };
        for (int i = 0; i < 4; i++) {
          const int j = (i + 1) % 4;
          const int levels = fine ? 9 : 5;
          pad(leg(i, 0), 3.6f, .52f, p.yaw());
          m.st = steel;
          for (int l = 0; l < levels; l++) {
            const float a = high * l / levels, b = high * (l + 1) / levels;
            bar(leg(i, a), leg(i, b), fine ? .11f : .16f);
            bar(leg(i, a), leg(j, b), fine ? .058f : .1f);
            if (fine) {
              bar(leg(j, a), leg(i, b), .058f);
              bar(leg(i, b), leg(j, b), .06f);
            }
          }
        }
      }
      for (int k = 0; k < (p.single() ? 1 : 3); k++) {
        const float y = p.lower() + k * 4 + 1.45f;
        m.st = steel;
        bar({-w - .23f, y, 0}, {w + .23f, y, 0}, .15f);
        for (float s : {-w, w}) {
          m.st = steel;
          bar({0, y - 1.6f, 0}, {s, y, 0}, .11f);
          if (fine)
            for (float side : {-.48f, .48f}) bar({0, y, side}, {s, y, 0}, .09f);
          m.st = S(0x384948, M_PLAIN, .36f);
          bar({s, y, 0}, {s, y - 1.5f, 0}, .085f);
          if (fine)
            for (float a = .12f; a < 1.4f; a += .19f) bar({s, y - a, 0}, {s, y - a - .07f, 0}, .164f);
        }
      }
      if (p.single()) {
        m.st = steel;
        bar({-.6f, high, 0}, {.6f, high, 0}, .16f);
        bar({0, high - 1, 0}, {0, high, 0}, .12f);
      }
      if (p.terminal()) {
        m.st = dark;
        for (float side : {-1.f, 1.f})
          for (int k = 0; k < (p.single() ? 1 : 3); k++) {
            const vec3 a{side * w, p.lower() + 4.f * k, 0}, b{side * 1.8f, 5, (k - 1) * 1.3f};
            bar(a, b, .05f);
            bar(b, {b.x, 0, b.z}, .18f);
          }
        if (p.single()) {
          bar({0, high, 0}, {0, high - 2, 2.4f}, .05f);
          bar({0, high - 2, 2.4f}, {0, 0, 2.4f}, .08f);
        }
      }
    }
    for (auto &p : t.station) {
      m.X = mAt(gridBase(p), p.yaw());
      pad({0, 0, 0}, .4f, 4, p.yaw());
      m.st = S(0x707876, M_METAL, .55f);
      m.box({0, 2.4f, 0}, {2.7f, 2.1f, 1.6f});
      if (fine) {
        const vec3 c = gridBase(p);
        solid(SOL_BOX, c, {2.7f, 0, 1.95f}, p.yaw(), c.y, c.y + 4.5f, c.y + 4.5f, SF_METAL);
        m.st = dark;
        for (float a = -2.5f; a < 2.6f; a += .28f) m.box({a, 2.4f, 0}, {.05f, 1.55f, 1.95f});
      }
      m.st = steel;
      for (float a : {-3.5f, 3.5f}) bar({a, 0, 0}, {a, 9, 0}, .19f);
      bar({-3.5f, 8, 0}, {3.5f, 8, 0}, .18f);
      m.st = dark;
      for (float a : {-1.85f, 0.f, 1.85f}) {
        m.cyl({a, 4.5f, 0}, {a, 6.5f, 0}, .32f, .12f, 5, false);
        bar({a, 6.5f, 0}, {a, 8, 0}, .055f);
      }
    }
    m.X = mat4();
    m.st = S(0x34393b, M_PLAIN, .32f, 0, 1);
    for (auto &span : t.transmission) {
      const auto &a = span.first, &b = span.second;
      const vec3 d = flat(gridBase(b) - gridBase(a)), n{-d.z, 0, d.x};
      const float sag = gridSag(len(d));
      const int steps = fine ? 10 : 6;
      const auto pin = [&](const TownTile::Pylon &p, int i) {
        const float side = (i & 1 ? 1.f : -1.f) * (dot(n, yawDir(p.yaw())) < 0 ? -1.f : 1.f);
        const bool peak = p.single() && i == 2;
        return gridBase(p) + vec3{0, p.lower() + (peak ? 5 : (i / 2) * 4), 0} + yawDir(p.yaw()) * (peak ? 0.f : p.width() * side);
      };
      for (int i = 0; i < (a.single() || b.single() ? 3 : 6); i++) {
        const vec3 u = pin(a, i), v = pin(b, i);
        vec3 last = u;
        for (int k = 1; k <= steps; k++) {
          const float f = (float)k / steps;
          const vec3 q = lerp(u, v, f) - vec3{0, 4 * sag * f * (1 - f), 0};
          bar(last, q, .032f);
          last = q;
        }
      }
    }
  }
