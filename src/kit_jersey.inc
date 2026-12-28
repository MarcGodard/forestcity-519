// Part of struct Kit, included by world_kit.h.
  // ---- New Jersey: the land ----  grid terrain, basalt columns, roads and pavements. Each call draws what lies inside one tile.
  struct Rect {
    float x0, x1, z0, z1;
    bool has(float x, float z) const { return x >= x0 && x < x1 && z >= z0 && z < z1; }
    bool meets(float a, float b, float c, float d) const { return a < x1 && b > x0 && c < z1 && d > z0; }
  };
  // Smooth-shaded patch of the land itself. nx, nz: cells. skip leaves cells out; tint picks the finish from height and slope.
  void ground_mesh(float x0, float x1, float z0, float z1, int nx, int nz, const std::function<float(float, float)> &h,
                   const std::function<Finish(vec3, vec3)> &tint, const std::function<bool(float, float)> &skip = nullptr) {
    MB m = mb();
    uint32_t b = (uint32_t)mesh.v.size();
    float dx = (x1 - x0) / nx, dz = (z1 - z0) / nz;
    std::vector<float> g((nx + 1) * (nz + 1));
    for (int j = 0; j <= nz; j++)
      for (int i = 0; i <= nx; i++) g[j * (nx + 1) + i] = h(x0 + i * dx, z0 + j * dz);
    auto G = [&](int i, int j) { return g[std::max(0, std::min(nz, j)) * (nx + 1) + std::max(0, std::min(nx, i))]; };
    for (int j = 0; j <= nz; j++)
      for (int i = 0; i <= nx; i++) {
        vec3 p{x0 + i * dx, G(i, j), z0 + j * dz},
            n = norm(vec3{(G(i - 1, j) - G(i + 1, j)) / (dx * (i > 0 && i < nx ? 2 : 1)), 1, (G(i, j - 1) - G(i, j + 1)) / (dz * (j > 0 && j < nz ? 2 : 1))});
        m.st = tint(p, n);
        m.vert(p, n, fabsf(n.y) > .6f ? vec2{p.x, p.z} : vec2{p.z, p.y});
      }
    for (int j = 0; j < nz; j++)
      for (int i = 0; i < nx; i++) {
        if (skip && skip(x0 + (i + .5f) * dx, z0 + (j + .5f) * dz)) continue;
        uint32_t k = b + j * (nx + 1) + i, w = nx + 1;
        m.tri(k, k + w + 1, k + 1);
        m.tri(k, k + w, k + w + 1);
      }
  }
  static Finish earth(vec3 p, vec3 n) {
    float q = landNoise(p.x * .11f, p.z * .11f);
    return n.y < .70f   ? S(rgb(0x6e6258) * (.8f + .4f * q), M_ROCK, .95f)
           : n.y < .86f ? S(rgb(0x7a7048) * (.8f + .4f * q), M_GRASS, .95f)
                        : S(rgb(0x687a40) * (.82f + .36f * q), M_GRASS, .95f);
  }
  static Finish dirt(vec3 p, vec3 n) {
    float q = landNoise(p.x * .15f, p.z * .15f), w = landNoise(p.x * .9f, p.z * .9f);
    int i = (int)(p.x - PIT_X0), j = (int)(p.z - PIT_Z0);
    float r = i >= 0 && j >= 0 && i < NjLand::PX && j < NjLand::PZ ? njLand().rut[j * NjLand::PX + i] : 99;
    if (r < 5.2f && n.y > .5f) return S(lerp(rgb(0x5c4026), rgb(0x7c5a36), smooth(2.6f, 5.2f, r)) * (.86f + .2f * w + .1f * q), M_ROOF, .9f);
    return n.y < .62f && r > 20 ? S(rgb(0x8a7462) * (.75f + .5f * q), M_ROCK, .95f) : S(rgb(0x9e8565) * (.70f + .3f * q + .12f * w), M_ROOF, .95f);
  }  // bare rock only on the walls of the pit, not on banked earth beside the track
  void grass(float x0, float x1, float z0, float z1, float y, unsigned c = 0x687a40) {
    if (x1 - x0 < .05f || z1 - z0 < .05f) return;
    MB m = mb();
    m.st = S(c, M_GRASS, .95f);
    for (float x = x0; x < x1 - .01f; x += 45)
      for (float z = z0; z < z1 - .01f; z += 45) {
        float a = std::min(x1, x + 45), b = std::min(z1, z + 45);
        m.quad({x, y, b}, {a, y, b}, {a, y, z}, {x, y, z});
      }
  }
  // Level ground cut to the tile, in pieces small enough for exact depth.
  void floor_(const Rect &t, const Rect &r, float y, Finish f) {
    MB m = mb();
    m.st = f;
    float x0 = std::max(r.x0, t.x0), x1 = std::min(r.x1, t.x1), z0 = std::max(r.z0, t.z0), z1 = std::min(r.z1, t.z1);
    for (float x = x0; x < x1 - .01f; x += 45)
      for (float z = z0; z < z1 - .01f; z += 45) {
        float a = std::min(x1, x + 45), b = std::min(z1, z + 45);
        m.quad({x, y, b}, {a, y, b}, {a, y, z}, {x, y, z});
      }
  }
  // A sign that stands free above a roof: printed in front, grey sheet metal behind.
  void board(vec3 a, vec3 r, vec3 u, vec4 uv, float emis) {
    sign(a, r, u, uv, emis);
    vec3 n = norm(cross(r, u)) * .1f;
    MB m = mb();
    m.st = S(0x7c8084, M_METAL, .5f);
    m.quad(a + r - n, a - n, a + u - n, a + r + u - n);
    m.quad(a + u, a + r + u, a + r + u - n, a + u - n);
    m.quad(a - n, a, a + u, a + u - n);
    m.quad(a + r, a + r - n, a + r + u - n, a + r + u);
  }
  // The part of a rectangle inside the tile, as a pavement slab with solid and kerb. bed: an inner rectangle with a ground of its own.
  void slabIn(const Rect &t, float x0, float x1, float z0, float z1, float y, Finish top, bool fine, const Rect *bed = nullptr, Finish soil = Finish()) {
    float a = std::max(x0, t.x0), b = std::min(x1, t.x1), c = std::max(z0, t.z0), d = std::min(z1, t.z1);
    if (b - a < .01f || d - c < .01f) return;
    MB m = mb();
    float lo = y - .1f, hi = y + CURB;
    if (bed) {
      const Rect &q = *bed;
      floor_(t, q, hi, soil);
      floor_(t, {x0, x1, z0, q.z0}, hi, top);
      floor_(t, {x0, x1, q.z1, z1}, hi, top);
      floor_(t, {x0, q.x0, q.z0, q.z1}, hi, top);
      floor_(t, {q.x1, x1, q.z0, q.z1}, hi, top);
    } else
      floor_(t, {x0, x1, z0, z1}, hi, top);
    m.st = S(0xa8a296, M_STONE, .8f, 0, 1);
    if (a == x0) m.quad({a, lo, c}, {a, lo, d}, {a, hi, d}, {a, hi, c});
    if (b == x1) m.quad({b, lo, d}, {b, lo, c}, {b, hi, c}, {b, hi, d});
    if (c == z0) m.quad({b, lo, c}, {a, lo, c}, {a, hi, c}, {b, hi, c});
    if (d == z1) m.quad({a, lo, d}, {b, lo, d}, {b, hi, d}, {a, hi, d});
    if (fine) solidBox({a, y - .5f, c}, {b, hi, d}, SF_CONCRETE);
  }
  // Asphalt with paint. A straight road along x or z on level ground, cut to the tile. gaps: junctions along it, where no lines are drawn.
  void street_(const Rect &t, vec3 a, vec3 b, float hw, const std::vector<float> &gaps, bool fine) {
    bool ew = fabsf(b.x - a.x) > fabsf(b.z - a.z);
    float lo = ew ? std::min(a.x, b.x) : std::min(a.z, b.z), hi = ew ? std::max(a.x, b.x) : std::max(a.z, b.z), c = ew ? a.z : a.x, y = a.y,
          t0 = std::max(lo, ew ? t.x0 : t.z0), t1 = std::min(hi, ew ? t.x1 : t.z1), s0 = std::max(c - hw, ew ? t.z0 : t.x0),
          s1 = std::min(c + hw, ew ? t.z1 : t.x1);
    if (t1 - t0 < .01f || s1 - s0 < .01f) return;
    MB m = mb();
    m.st = S(0x434345, M_ASPHALT, .9f);
    if (ew)
      m.quad({t0, y, s1}, {t1, y, s1}, {t1, y, s0}, {t0, y, s0});
    else
      m.quad({s0, y, t1}, {s1, y, t1}, {s1, y, t0}, {s0, y, t0});
    if (!fine || c < (ew ? t.z0 : t.x0) || c >= (ew ? t.z1 : t.x1)) return;
    auto ln = [&](float o, float q0, float q1, float w, unsigned col) {
      if (q1 - q0 < .05f) return;
      if (ew)
        line(q0, c + o, q1, c + o, w, col, y + .012f);
      else
        line(c + o, q0, c + o, q1, w, col, y + .012f);
    };
    std::vector<float> g = gaps;
    std::sort(g.begin(), g.end());
    float from = lo;
    g.push_back(1e9f);
    for (float q : g) {
      float e = std::min(hi, q - hw - 5.2f), s = std::max(from, t0), f = std::min(e, t1);
      if (hw < 10) {
        ln(-.14f, s, f, .1f, 0xd8a81c);
        ln(.14f, s, f, .1f, 0xd8a81c);
        ln(-hw + .35f, s, f, .09f, 0xe0dccf);
        ln(hw - .35f, s, f, .09f, 0xe0dccf);
      }
      if (q > 1e8f) break;
      for (float sd : {-1.f, 1.f}) {
        float zc = q + sd * (hw + 2.4f);
        if (zc < t0 || zc >= t1 || zc < lo || zc > hi) continue;
        for (float o = -hw + .6f; o < hw; o += 1.15f)
          if (ew)
            line(zc - 1.4f, c + o, zc + 1.4f, c + o, .5f, 0xe0dccf, y + .012f);
          else
            line(c + o, zc - 1.4f, c + o, zc + 1.4f, .5f, 0xe0dccf, y + .012f);
        float st = zc + sd * 2.2f, side = ew ? sd : -sd;
        float u0 = side > 0 ? .3f : -hw + .4f, u1 = side > 0 ? hw - .4f : -.3f;
        if (ew)
          line(st, c + u0, st, c + u1, .35f, 0xe0dccf, y + .012f);
        else
          line(c + u0, st, c + u1, st, .35f, 0xe0dccf, y + .012f);
      }
      from = q + hw + 5.2f;
    }
  }
  // Jersey-side fittings: a wooden pole with cross-arm, transformer and street lamp; wires run to the next one.
  void utility(vec3 p, float yaw, bool lampOn, int seed) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(0x5a4632, M_WOOD, .9f, 0, .8f);
    m.cyl({0, -.3f, 0}, {0, 9.4f, 0}, .17f, .12f, 8);
    m.box({0, 8.6f, 0}, {.06f, .07f, 1.15f});
    m.box({0, 7.7f, 0}, {.05f, .06f, .8f});
    m.st = S(0x8a9a94, M_PLAIN, .4f);
    for (float z : {-1.0f, -.45f, .45f, 1.0f}) m.cyl({0, 8.66f, z}, {0, 8.84f, z}, .04f, .03f, 6);
    if (seed % 4 == 0) {
      m.st = S(0x7a8284, M_METAL, .5f);
      m.cyl({.32f, 6.4f, 0}, {.32f, 7.4f, 0}, .24f, .24f, 12);
    }
    if (lampOn) {
      m.st = S(0x8a9092, M_METAL, .5f);
      m.tube({{0, 6.9f, 0}, {.8f, 7.6f, 0}, {1.9f, 7.8f, 0}}, .035f, 6);
      m.box({2.2f, 7.8f, 0}, {.36f, .07f, .15f});
      m.st = streetLampGlass(.5f, 0xffd8a0);
      m.box({2.24f, 7.72f, 0}, {.26f, .02f, .1f});
      emit.push_back({6, xform(m.X, {2.24f, 7.7f, 0})});
    }
    solid(SOL_CYL, p, {.17f, 0, .17f}, 0, p.y - .3f, p.y + 9, p.y + 9, SF_WOOD, true);
  }
  void poleLine(const Rect &t, vec3 a, vec3 b, float yaw, int seed, const std::vector<float> &gaps) {
    vec3 d = norm(b - a);
    float L = len(b - a), step = 31;
    int n = (int)(L / step);
    vec3 r = yawDir(yaw), s{-r.z, 0, r.x};
    for (int i = 0; i < n; i++) {
      vec3 p = a + d * ((i + .5f) * L / n), q = p + d * (L / n);
      if (!t.has(p.x, p.z)) continue;
      float c = fabsf(d.x) > .5f ? p.x : p.z;
      bool hit = false;
      for (float g : gaps) hit |= fabsf(c - g) < 9;
      if (!hit)
        utility(p, yaw, i % 2 == 0, seed + i);
      else
        continue;
      if (i + 1 < n) {
        float c2 = fabsf(d.x) > .5f ? q.x : q.z;
        bool h2 = false;
        for (float g : gaps) h2 |= fabsf(c2 - g) < 9;
        if (h2) q = q + d * (L / n);
        for (float z : {-1.f, -.45f, .45f, 1.f}) wire(sag(p + s * z + vec3{0, 8.84f, 0}, q + s * z + vec3{0, 8.84f, 0}, .5f, 6), .012f);
        wire(sag(p + vec3{0, 6.6f, 0}, q + vec3{0, 6.6f, 0}, .55f, 6), .03f);
      }
    }
  }

  // ---- cliff and bank ----
  // Upright basalt columns in front of the brink: six-sided posts whose tops step down toward the river.
  void columns(const Rect &t, bool fine) {
    float z0 = std::max(t.z0, -1500.f), z1 = std::min(t.z1, 1200.f);
    const float step = fine ? 2.3f : 3.9f;
    for (float z = floorf(z0 / step) * step; z < z1; z += step) {
      if (z < z0) continue;
      if (cliffFace(z) < 6) continue;
      int rows = fine ? 3 : 1;
      for (int k = 0; k < rows; k++) {
        uint32_t hs = (uint32_t)((int)(z * 13.7f) * 7919 + k * 104729);
        Rng r((int)(hs & 0x7fffffff));
        float zc = z + r.r(-.5f, .5f), xb = brink(zc), x = xb + .7f + k * 1.55f + r.r(-.3f, .5f), base = terrainY(x + 1.6f, zc) - 1.5f;
        if (fabsf(zc - BR_Z) < 15 && x > BR_X2 - 6) continue;
        float drop = k == 0 ? r.r(.06f, 1.1f) : k == 1 ? r.r(1.5f, 9) : r.r(8, 18), top = NJ_Y - drop - (r.chance(.10f) ? r.r(1, 5) : 0);
        if (top < base + 1.4f) continue;
        if (hitsRoad(x, zc, 1.9f)) continue;
        float R0 = (fine ? 1.35f : 2.3f) * r.r(.85f, 1.15f), a0 = r.r(0, 1), sh = r.r(.72f, 1.12f);
        vec3 c = rgb(r.chance(.25f) ? 0x7a6250 : 0x6f665e) * sh;
        MB m = mb();
        const int N = fine ? 6 : 4;
        Poly p;
        for (int i = 0; i < N; i++) {
          float a = a0 + TAU * i / N;
          p.push_back({x + cosf(a) * R0, zc + sinf(a) * R0});
        }
        for (int i = 0; i < N; i++) {
          vec2 u = p[i], v = p[(i + 1) % N];
          float mx = (u.x + v.x) * .5f - x;
          if (mx < -R0 * .5f) continue;
          m.st = S(c * (.9f + .2f * r.f()), M_ROCK, .95f);
          m.quad({v.x, base, v.y}, {u.x, base, u.y}, {u.x, top, u.y}, {v.x, top, v.y});
        }
        m.st = k == 0 && r.chance(.8f) ? S(0x687a40, M_GRASS, .95f) : S(c * 1.12f, M_ROCK, .95f);
        uint32_t i0 = 0;
        for (int i = 0; i < N; i++) {
          vec2 u = p[N - 1 - i];
          uint32_t v = m.vert({u.x, top, u.y}, {0, 1, 0}, {u.x, u.y});
          if (!i) i0 = v;
        }
        for (int i = 1; i + 1 < N; i++) m.tri(i0, i0 + i, i0 + i + 1);
        if (fine) solidPoly(p, base, top, SF_CONCRETE);
      }
    }
  }
  static float cliffFace(float z) { return fabsf(terrainY(brink(z) + 4.2f, z) - NJ_Y); }  // how far the land has fallen just east of the brink
  static bool hitsRoad(float x, float z, float r) {
    if (z < -90 || z > 240) return false;
    static const Way w(cliffRoad());
    return w.dist({x, 0, z}) < NJ_HW + r;
  }
  void bank(const Rect &t, bool fine) {
    if (t.x1 < NjLand::CX0 || t.x0 > NJ_SHORE) return;
    const float xa = NjLand::CX0, xb = -1308, z0 = t.z0, z1 = t.z1;
    auto H = [](float x, float z) {
      float y = terrainY(std::min(x, -1306.1f), z);
      return hitsRoad(x, z, .6f) ? y - .14f : y;
    };
    const float g0 = NjLand::CZ0 + 2 * floorf((z0 - NjLand::CZ0) * .5f), g1 = NjLand::CZ0 + 2 * ceilf((z1 - NjLand::CZ0) * .5f);
    ground_mesh(
        xa, xb, fine ? g0 : z0, fine ? g1 : z1, fine ? 39 : 13, fine ? (int)roundf((g1 - g0) * .5f) : 15,
        [&](float x, float z) {
          if (x < NJ_TOP + 1 && fabsf(z - BR_Z) < BR_OUT + .3f) return std::min(H(x, z), NJ_Y - .08f);
          return x < NjLand::CX0 + .5f ? NJ_Y : H(x, z);
        },
        earth);
    columns(t, fine);  // under the end of the bridge road
    {
      MB m = mb();
      const float st = fine ? 2.f : 9.f;
      for (float z = std::max(fine ? g0 : z0, -90.f); z < std::min(z1, 240.f) - .01f; z += st) {
        float a = terrainY(-1308.02f, z), b = terrainY(-1308.02f, z + st);
        if (std::max(a, b) < NJ_LOW + .15f) continue;
        m.st = S(0x8a7e70, M_STONE, .95f, 0, .7f);
        m.quad({-1308, NJ_LOW - .2f, z + st}, {-1308, NJ_LOW - .2f, z}, {-1308, a + .05f, z}, {-1308, b + .05f, z + st});
        if (fine) solidBox({-1308.5f, NJ_LOW - 1, z}, {-1308, std::max(a, b) + .05f, z + st}, SF_CONCRETE);
      }
    }  // retaining wall behind River Road
    // cliff road and its walls
    if (t.meets(-1430, -1290, -60, 230)) {
      Way w(cliffRoad());
      size_t n = w.p.size() - 1;
      const Finish st = S(0x8a7e70, M_STONE, .95f, 0, .7f), cp = S(0xa89c8a, M_STONE, .85f, 0, 1);
      std::vector<vec3> rl[2];
      auto flush = [&](int e) {
        if (rl[e].size() > 1) rail(rl[e], SF_CONCRETE, "Cliff Road Wall");
        rl[e].clear();
      };
      for (size_t i = 0; i < n; i++) {
        vec3 a = w.p[i], b = w.p[i + 1], c = (a + b) * .5f;
        if (!t.has(c.x, c.z) || c.x < NJ_AV[0] + NJ_HW || c.x > RIVER_RD - NJ_HW + .5f) {
          flush(0);
          flush(1);
          continue;
        }
        ribbon(w, i, i + 1, -NJ_HW, NJ_HW, .006f, S(0x434345, M_ASPHALT, .9f));
        if (c.x < NjLand::CX0) continue;
        for (int e = 0; e < 2; e++) {
          float s = e ? 1 : -1;
          vec3 q0 = w.off(i, s * (NJ_HW + .55f)), q1 = w.off(i + 1, s * (NJ_HW + .55f)), out = c + (w.s[i] + w.s[i + 1]) * (.5f * s * (NJ_HW + 4.5f));
          float y = terrainY(out.x, out.z);
          if (c.x > -1312 && fabsf(c.z + 40) < 14) {
            if (fine) flush(e);
            continue;
          }
          bool up = y > c.y + 1.2f, dn = y < c.y - .5f;
          float h = up ? std::min(y - c.y + .4f, 3.2f) : dn || w.s[i].y != 0 ? .85f : .3f;
          Way g({q0, q1});
          wall(g, 0, 1, 0, .5f, -1.2f, h, st, cp);
          if (!fine) continue;
          slope(q0, q1, .25f, 1.2f, h, SF_CONCRETE, h < 1, .05f);
          if (h < 1) {
            if (rl[e].empty()) rl[e].push_back(q0 + vec3{0, h + .01f, 0});
            rl[e].push_back(q1 + vec3{0, h + .01f, 0});
          } else
            flush(e);
        }
      }
      flush(0);
      flush(1);
      if (fine) {
        auto in = [&](float s) {
          vec3 c = w.at(s);
          return t.has(c.x, c.z) && c.x > NJ_AV[0] + 12 && c.x < RIVER_RD - 12;
        };
        for (float s = 10; s < w.len_ - 12; s += 6)
          if (in(s) && in(s + 6)) {
            for (float o : {-.14f, .14f}) stripe(w, s, s + 6, o, .1f, 0xd8a81c);
            for (float o : {-6.1f, 6.1f}) stripe(w, s, s + 6, o, .09f, 0xe0dccf);
          }
        for (float s = 46; s < w.len_ - 30; s += 34)
          if (in(s)) {
            vec3 d, c = w.at(s, &d);
            vec3 r = norm(vec3{-d.z, 0, d.x});
            vec3 q = c + r * (NJ_HW + .55f);
            prop(PR_LAMP, {q.x, c.y - .1f, q.z}, atan2f(-r.z, -r.x));
          }
        for (float s : {w.len_ * .30f, w.len_ * .55f})
          if (in(s)) {
            vec3 d, c = w.at(s, &d), r = norm(vec3{-d.z, 0, d.x}), q = c + r * (NJ_HW + .2f);
            MB m = mb();
            m.st = S(0x9aa0a2, M_METAL, .5f);
            m.cyl(q, q + vec3{0, 2.2f, 0}, .035f, .035f, 6);
            vec3 f = norm(flat(d));
            decal(m, q + vec3{0, 2.0f, 0} - f * .06f - r * .55f, r * 1.1f, {0, 1.1f, 0}, tRoad[0]);
          }
      }
    }
    // low bank: river road, its verges and the bulkhead
    float sz0 = z0, sz1 = z1;
    const float R = RIVER_RD;
    MB m = mb();
    auto strip_ = [&](float x0, float x1, float a, float b, Finish f, float y) {
      a = std::max(a, sz0);
      b = std::min(b, sz1);
      if (b - a < .01f) return;
      m.st = f;
      m.quad({x0, y, b}, {x1, y, b}, {x1, y, a}, {x0, y, a});
    };
    const float ZN = -1000, ZS = 560;
    const Finish gr = S(0x687a40, M_GRASS, .95f), pv = S(0xaca496, M_SIDEWALK, .9f);
    street_(t, {R, NJ_LOW, ZN - 7}, {R, NJ_LOW, ZS + 7}, NJ_HW, {-40, ZS}, fine);
    strip_(-1308, NJ_SHORE, -3000, ZN - 7, gr, NJ_LOW);
    strip_(-1308, NJ_SHORE, ZS + 7, 3000, gr, NJ_LOW);
    strip_(-1308, R - NJ_HW, ZN - 7, ZS + 7, gr, NJ_LOW);
    strip_(R + NJ_HW, NJ_SHORE, ZN - 7, YARD_Z0, gr, NJ_LOW - .01f);
    strip_(R + NJ_HW, NJ_SHORE, YARD_Z0, ZS + 7, S(0x4c4c4e, M_ASPHALT, .95f), NJ_LOW);
    slabIn(t, R + NJ_HW, R + NJ_HW + 2.6f, ZN + 8, ZS - 7, NJ_LOW, pv, fine);
    m.st = S(0x6b6154, M_STONE, .95f, 0, .6f);
    if (!onFill(NJ_SHORE + 1, (z0 + z1) * .5f)) {
      float a = z0, b = z1;
      if (a < YARD_Z0 && b > YARD_Z0) b = YARD_Z0;
      m.quad({NJ_SHORE, RIVERBED, b}, {NJ_SHORE, RIVERBED, a}, {NJ_SHORE, NJ_LOW, a}, {NJ_SHORE, NJ_LOW, b});
      if (fine) solidBox({NJ_SHORE - 1.2f, RIVERBED, a}, {NJ_SHORE, NJ_LOW, b}, SF_CONCRETE);
    }
    const vec3 rd{R + 6.5f, NJ_LOW, ZN - 6};
    if (t.has(rd.x, rd.z)) {  // the road's northern end: a turning circle, a rail to sit on and a view of the bridge from below
      m.st = S(0x434345, M_ASPHALT, .9f);
      int n = fine ? 32 : 12;
      for (int i = 0; i < n; i++) {
        float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n;
        m.quad(rd + yawDir(a) * 13 + vec3{0, .012f, 0}, rd + vec3{0, .012f, 0}, rd + vec3{0, .012f, 0}, rd + yawDir(b) * 13 + vec3{0, .012f, 0});
      }
      if (fine) {
        std::vector<vec3> g;
        for (int i = 0; i <= 16; i++) g.push_back(rd + yawDir(-PI * .82f + PI * .98f * i / 16) * 13.3f);
        Way w(g);
        wall(w, 0, w.p.size() - 1, 0, .2f, -.2f, .42f, S(0x6a5238, M_WOOD, .9f), S(0x7a6248, M_WOOD, .9f));
        for (size_t i = 0; i + 1 < g.size(); i++) slope(g[i], g[i + 1], .1f, .2f, .42f, SF_WOOD, true, .02f);
        for (vec3 &v : g) v.y += .43f;
        rail(g, SF_WOOD, "Dead End Timber");
        prop(PR_BENCH, rd + vec3{8, 0, -15.5f}, -PI / 2);
        prop(PR_LAMP, rd + vec3{0, 0, -14.4f}, PI / 2);
        prop(PR_TRASH, rd + vec3{11, 0, -13.5f}, 0);
        decal(m, {R - 9.2f, NJ_LOW + 2.1f, ZN + 14}, {1.0f, 0, 0}, {0, 1.0f, 0}, tRoad[0]);
        m.st = S(0x9aa0a2, M_METAL, .5f);
        m.cyl({R - 8.7f, NJ_LOW, ZN + 13.9f}, {R - 8.7f, NJ_LOW + 2.2f, ZN + 13.9f}, .035f, .035f, 6);
      }
    }
    for (int i = 0; i < 46; i += fine ? 1 : 3) {
      Rng q(i * 977 + (int)z0 * 5 + 7);
      float x = q.r(-1368, -1313), z = q.r(z0, z1), y = terrainY(x, z);
      if (hitsRoad(x, z, 3.2f) || (y > 12 && terrainN(x, z).y < .5f) || fabsf(z - BR_Z) < 18) continue;
      if (q.chance(.6f))
        grove(x, y - .3f, z, q.r(5, 9), fall(q), i + (int)z, fine);
      else if (fine)
        foliage(m, {x, y + .4f, z}, {1.1f, .6f, 1.1f}, 26, q, .26f);
    }
    if (!fine) {
      for (float z = z0 + 20; z < z1; z += 32)
        if (z > ZN + 24 && z < ZS - 14 && fabsf(z + 26) > 12) {
          Rng q((int)z);
          grove(R - NJ_HW - 2.2f, NJ_LOW, z, 7.5f, fall(q), (int)z & 1023, false);
        }
      return;
    }
    Rng r((int)z0 * 3 + 11);
    for (float z = z0; z < z1; z += 1.5f) {
      if (z > YARD_Z0 - 1 && z < YARD_Z1) continue;
      float s = r.r(.5f, 1.2f);
      m.st = S(rgb(0x7a7268) * r.r(.7f, 1.15f), M_ROCK, .95f);
      m.ball({NJ_SHORE + r.r(.2f, 1.8f), WATER_Y + r.r(-.5f, .9f), z}, {s, s * .7f, s}, 6, 4);
    }  // riprap
    for (float z = ceilf(z0 / 60) * 60; z < z1; z += 60)
      if (z < YARD_Z0 - 4 || z > YARD_Z1 + 4) ladder({NJ_SHORE + 1.6f, WATER_Y, z + 13}, 0, NJ_LOW - WATER_Y);
    for (float z = z0 + 6; z < z1; z += 32)
      if (z > ZN + 10 && z < ZS - 14 && fabsf(z + 40) > 12) {
        prop(PR_LAMP, {R + NJ_HW + .5f, NJ_LOW, z}, PI);
        if (z > ZN + 24) grove(R - NJ_HW - 2.2f, NJ_LOW, z + 14, r.r(6, 9), fall(r), (int)(z * 7) & 1023, true);
      }
  }
  // Woods on level ground, with clearings full of brambles.
  void woods(const Rect &t, float x0, float x1, float z0, float z1, float y, float gap, bool fine) {
    if (!t.meets(x0, x1, z0, z1)) return;
    float k = fine ? gap : gap * 1.35f;
    for (float x = x0; x < x1; x += k)
      for (float z = z0; z < z1; z += k) {
        Rng r((int)(x * 31) * 1009 + (int)(z * 17));
        float a = x + r.r(0, k), b = z + r.r(0, k);
        const float wild = landNoise(a * .035f + 7, b * .035f);
        if (!t.has(a, b) || a >= x1 || b >= z1 || inPit(a, b)) continue;
        if (wild < .36f) {
          if (fine) {
            MB m = mb();
            foliage(m, {a, y + .5f, b}, {1.5f, .7f, 1.5f}, 30, r, .24f, .1f);
          }
          continue;
        }
        grove(a, y, b, r.r(5.5f, 9) + wild * 6, fall(r), (int)(a * 3 + b * 5) & 4095, fine);
      }
  }
  // ---- the quarry with its dirt track ----
  void quarry(const Rect &t, bool fine) {
    float a = std::max(t.x0, PIT_X0), b = std::min(t.x1, PIT_X1), c = std::max(t.z0, PIT_Z0), d = std::min(t.z1, PIT_Z1);
    if (b - a < .5f || d - c < .5f) return;
    float g = fine ? 1.f : 6.f;
    ground_mesh(
        a, b, c, d, std::max(1, (int)roundf((b - a) / g)), std::max(1, (int)roundf((d - c) / g)),
        [](float x, float z) { return njLand().pitY(std::min(x, PIT_X1 - .01f), std::min(z, PIT_Z1 - .01f)); }, dirt);
    if (!fine) return;
    Rng r((int)(a + c * 7));
    MB m = mb();
    const auto &C = njCourse();
    auto nearTrack = [&](float x, float z) {
      float q = 1e9f;
      for (size_t i = 0; i < C.p.size(); i += 4) q = std::min(q, (C.p[i].x - x) * (C.p[i].x - x) + (C.p[i].z - z) * (C.p[i].z - z));
      return sqrtf(q);
    };
    auto Y = [](float x, float z) { return terrainY(x, z); };
    for (size_t i = 0; i < C.gate.size(); i++) {
      vec2 q = C.gate[i];
      if (!t.has(q.x, q.y)) continue;
      size_t k = 0;
      float bd = 1e9f;
      for (size_t j = 0; j < C.p.size(); j++) {
        float e = len(vec2{C.p[j].x, C.p[j].z} - q);
        if (e < bd) {
          bd = e;
          k = j;
        }
      }
      vec3 f = norm(flat(C.p[(k + 2) % C.p.size()] - C.p[k])), s{-f.z, 0, f.x};
      for (float o : {-5.2f, 5.2f}) {
        vec3 p = C.p[k] + s * o;
        p.y = Y(p.x, p.z);
        m.st = S(i ? 0xe8b01a : 0xd8301f, M_PLAIN, .5f);
        m.cyl(p, p + vec3{0, i ? 1.6f : 5.f, 0}, i ? .16f : .1f, i ? .10f : .1f, 10);
        if (!i) solid(SOL_CYL, p, {.1f, 0, .1f}, 0, p.y, p.y + 5, p.y + 5, SF_METAL, true);
      }
      if (!i) {
        vec3 A = C.p[k] - s * 5.2f, B = C.p[k] + s * 5.2f;
        A.y = B.y = PIT_Y + 4.0f;
        roadSignBoard(A, B - A, 1.3f, tRoad[1], .08f);
        roadSignBoard(B + f * .1f, A - B, 1.3f, tRoad[1], .08f);
        m.st = S(0xf0ece2, M_PAINT, .8f);
        for (int u = 0; u < 8; u++)
          for (int v = 0; v < 2; v++)
            if ((u + v) & 1) {
              vec3 o = C.p[k] - s * 4 + s * (float)u + f * (float)v;
              o.y = PIT_Y + .13f;
              m.quad(o, o + s, o + s + f, o + f);
            }
      }
    }
    // tyre walls on the outside of the bends, hay bales, spectators' bank, a start hut and machines
    for (size_t i = 0; i + 40 < C.p.size(); i += 30) {
      vec3 u = norm(flat(C.p[i + 6] - C.p[i])), v = norm(flat(C.p[i + 30] - C.p[i + 24]));
      float tn = cross(u, v).y;
      if (fabsf(tn) < .35f) continue;
      vec3 q = C.p[i + 15], o = norm(vec3{-u.z, 0, u.x} + vec3{-v.z, 0, v.x}) * (tn > 0 ? 9.4f : -9.4f) + q;
      if (!t.has(o.x, o.z) || nearTrack(o.x, o.z) < 7) continue;
      o.y = Y(o.x, o.z);
      float yaw = r.r(0, 3);
      m.X = mAt(o, yaw);
      for (int k = 0; k < 5; k++)
        for (int h = 0; h < 2; h++) {
          m.st = S(h ? 0x1c1c1e : 0x242426, M_RUBBER, .95f);
          m.cyl({(k - 2) * .66f, h * .26f, 0}, {(k - 2) * .66f, h * .26f + .25f, 0}, .33f, .33f, 12);
        }
      m.X = mat4();
      solid(SOL_BOX, o, {1.65f, 0, .34f}, yaw, o.y, o.y + .5f, o.y + .5f, SF_DIRT, true);
    }
    for (int i = 0; i < 90; i++) {
      float x = r.r(a, b), z = r.r(c, d), y = Y(x, z);
      vec3 n = terrainN(x, z);
      if (nearTrack(x, z) < 6.5f || fabsf(x - (PIT_X0 + 12)) < 8) continue;
      float s = r.r(.3f, 1.3f);
      if (n.y > .8f && r.chance(.3f)) {
        foliage(m, {x, y + .3f, z}, {.8f, .5f, .8f}, 20, r, .22f);
        continue;
      }
      m.st = S(rgb(0x8a7462) * r.r(.7f, 1.1f), M_ROCK, .95f);
      m.ball({x, y + s * .2f, z}, {s, s * .7f, s * r.r(.7f, 1.2f)}, 7, 5);
      if (s > .7f) solid(SOL_CYL, {x, 0, z}, {s * .75f, 0, s * .75f}, 0, y - 1, y + s * .7f, y + s * .7f, SF_CONCRETE, true);
    }
    if (t.has(-1700, 556)) digger({-1700, Y(-1700, 556), 556}, .7f);
    if (t.has(-1660, 740)) digger({-1628, Y(-1628, 742), 742}, 3.6f);
  }
  void digger(vec3 p, float yaw) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(0x24262a, M_RUBBER, .9f);
    for (float z : {-1.25f, 1.25f}) m.roundBox({0, .5f, z}, {2.1f, .5f, .38f}, .3f);
    m.st = S(0xe0a21c, M_CARPAINT, .5f);
    m.box({-.5f, 1.7f, 0}, {1.9f, .7f, 1.3f});
    m.box({.8f, 2.5f, -.75f}, {.75f, .85f, .55f});
    m.st = S(0x24343a, M_METAL, .15f, 0, .8f);
    m.box({.82f, 2.7f, -.75f}, {.77f, .5f, .57f});
    m.st = S(0xe0a21c, M_CARPAINT, .5f);
    strut(m, {1.2f, 1.9f, .4f}, {4.4f, 5.0f, .4f}, .4f, .6f, true);
    strut(m, {4.4f, 5.0f, .4f}, {6.4f, 2.2f, .4f}, .32f, .42f, true);
    m.st = S(0x55585a, M_METAL, .6f);
    plate(m, {6.0f, 1.2f, 1.1f}, {7.2f, 1.6f, 1.1f}, {7.2f, 1.6f, -.3f}, {6.0f, 1.2f, -.3f}, .7f);
    solid(SOL_BOX, p, {2.4f, 0, 1.6f}, yaw, p.y, p.y + 2.4f, p.y + 2.4f, SF_METAL);
  }
  // ---- Palisade Heights ----  the town on the plateau
  void blk(vec3 lo, vec3 hi, Finish f, bool fine, int surf = SF_CONCRETE, int skip = 4) {
    MB m = mb();
    m.st = f;
    m.bbox(lo, hi, skip);
    if (fine) solidBox(lo, hi, surf);
  }
  // Sedan or van made of a few dozen faces, for car parks. p is the ground, nose +x.
  void tinCar(vec3 p, float yaw, int kind, unsigned tint, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    Finish body = S(tint, M_CARPAINT, .3f);
    if (!fine) {
      m.st = body;
      m.box({0, .72f, 0}, {2.4f, .3f, .9f}, 4);
      m.st = S(0x1a2226, M_METAL, .12f, 0, .85f);
      if (kind == 3)
        m.box({-.6f, 1.45f, 0}, {1.9f, .5f, .84f}, 4);
      else
        m.box({-.3f, 1.2f, 0}, {1.0f, .25f, .74f}, 4);
      return;
    }
    Finish gl = S(0x1a2226, M_METAL, .12f, 0, .85f);
    const bool van = kind == 3;
    const float L = van ? 2.6f : 2.45f, W_ = .92f, wr = van ? .82f : .68f;
    std::vector<vec2> pr =
        van ? std::vector<vec2>{{-L, .5f}, {-L, 1.1f}, {-L + .1f, 2.02f}, {.9f, 2.02f}, {1.7f, 1.2f}, {L, 1.02f}, {L, .45f}}
            : std::vector<vec2>{{-L, .48f}, {-L, .98f}, {-1.55f, 1.02f}, {-.95f, 1.43f}, {.35f, 1.45f}, {1.05f, 1.0f}, {L - .08f, .86f}, {L, .45f}};
    const float belt = van ? 1.2f : 1.0f;
    auto wd = [&](float y) { return y > belt ? lerp(W_, wr, sat((y - belt) / (van ? .8f : .42f))) : y < .6f ? W_ - .05f : W_; };
    for (size_t i = 0; i + 1 < pr.size(); i++) {
      vec2 a = pr[i], b = pr[i + 1];
      float wa = wd(a.y), wb = wd(b.y);
      bool g = van ? i == 3 : i == 2 || i == 4;
      m.st = body;
      m.quad({a.x, a.y, wa}, {b.x, b.y, wb}, {b.x, b.y, -wb}, {a.x, a.y, -wa});
      if (g) {
        m.st = gl;
        vec2 c = a + (b - a) * .12f, d = a + (b - a) * .9f;
        vec2 n = norm(vec2{-(b.y - a.y), b.x - a.x}) * .012f;
        float k = .86f;
        m.quad({c.x + n.x, c.y + n.y, wd(c.y) * k}, {d.x + n.x, d.y + n.y, wd(d.y) * k}, {d.x + n.x, d.y + n.y, -wd(d.y) * k},
               {c.x + n.x, c.y + n.y, -wd(c.y) * k});
      }
    }
    for (float s : {-1.f, 1.f}) {
      m.st = body;
      auto Q = [&](vec2 v) { return vec3{v.x, v.y, s * wd(v.y)}; };
      if (van) {
        m.quad(Q(pr[0]), Q(pr[6]), Q(pr[5]), Q(pr[1]));
        m.quad(Q(pr[1]), Q(pr[4]), Q(pr[3]), Q(pr[2]));
      } else {
        m.quad(Q(pr[0]), Q(pr[7]), Q(pr[6]), Q(pr[1]));
        m.quad(Q(pr[1]), Q(pr[6]), Q(pr[5]), Q(pr[2]));
        m.quad(Q(pr[2]), Q(pr[5]), Q(pr[4]), Q(pr[3]));
      }
      m.st = gl;
      auto P = [&](float x, float y) { return vec3{x, y, s * (wd(y) + .012f)}; };
      if (van)
        m.quad(P(.1f, 1.25f), P(1.5f, 1.25f), P(.95f, 1.85f), P(.1f, 1.85f));
      else
        m.quad(P(-1.35f, 1.05f), P(.88f, 1.05f), P(.3f, 1.37f), P(-.88f, 1.37f));
      if (fine) {
        m.st = body;
        m.quad(P(-.32f, 1.04f) + vec3{0, 0, s * .004f}, P(-.22f, 1.04f) + vec3{0, 0, s * .004f}, P(-.22f, 1.38f) + vec3{0, 0, s * .004f},
               P(-.32f, 1.38f) + vec3{0, 0, s * .004f});
      }
      for (float x : {-1.5f, 1.52f}) {
        m.st = S(0x141416, M_RUBBER, .9f);
        m.cyl({x, .33f, s * (W_ - .2f)}, {x, .33f, s * (W_ + .015f)}, .33f, .33f, fine ? 14 : 6);
        if (fine) {
          m.st = S(0xa8acb0, M_METAL, .35f, 0, .9f);
          m.cyl({x, .33f, s * (W_ + .01f)}, {x, .33f, s * (W_ + .025f)}, .19f, .19f, 10);
        }
      }
      for (float x : {-1.02f, .12f, 1.0f})
        if (!van || x > 0) {
          m.st = S(rgb(tint) * .45f, M_PLAIN, .8f);
          m.box({x, .74f, s * W_}, {.008f, .24f, .004f});
        }
      m.st = S(0x202224, M_PLAIN, .6f);
      m.box({.78f, belt + .06f, s * (W_ + .1f)}, {.07f, .06f, .1f});
      m.st = S(0xf4f0e0, M_PLAIN, .2f);
      m.box({L - .02f, .7f, s * .62f}, {.035f, .07f, .16f});
      m.st = S(0xa01818, M_PLAIN, .3f);
      m.box({-L - .0f, .82f, s * .68f}, {.02f, .07f, .15f});
    }
    m.st = S(0x1a1b1d, M_PLAIN, .9f);
    m.box({0, .3f, 0}, {L - .1f, .16f, W_ - .12f});
    m.st = S(van ? 0x2c2e30 : 0x9a9fa2, M_METAL, .4f, 0, .6f);
    m.box({L + .03f, .5f, 0}, {.07f, .09f, W_ - .04f});
    m.box({-L - .03f, .54f, 0}, {.07f, .09f, W_ - .04f});
    m.st = S(0x15161a, M_PLAIN, .6f);
    m.box({L - .015f, .72f, 0}, {.03f, .08f, .42f});
    m.st = S(0xe8e0c8, M_PLAIN, .6f);
    m.box({-L - .02f, .76f, 0}, {.02f, .075f, .16f});
    if (van) {
      m.st = gl;
      m.quad({-L + .03f, 1.35f, -.62f}, {-L + .03f, 1.35f, .62f}, {-L + .085f, 1.85f, .58f}, {-L + .085f, 1.85f, -.58f});
    }
    if (!fine) return;
    vec3 f = yawDir(yaw);
    if (van) {
      solid(SOL_BOX, p - f * .75f, {1.85f, 0, .9f}, yaw, p.y, p.y + 2.0f, p.y + 2.0f, SF_METAL, true);
      solid(SOL_WEDGE, p + f * 1.4f, {.5f, 0, .85f}, yaw + PI, p.y, p.y + 1.15f, p.y + 2, SF_METAL, true);
    } else {
      solid(SOL_BOX, p, {L, 0, .9f}, yaw, p.y, p.y + .93f, p.y + .93f, SF_METAL, true);
      solid(SOL_BOX, p - f * .3f, {.66f, 0, .7f}, yaw, p.y, p.y + 1.44f, p.y + 1.44f, SF_METAL, true);
    }
  }
  // Clapboard: overlapping strips, each a little proud at its lower edge. width(y) narrows the wall under a gable. Far away it is one face.
  void clap(vec3 o, vec3 r, vec3 n, float w, float y0, float y1, unsigned c, bool fine, float gable = 0) {
    MB m = facade(o, r, n);
    m.st = S(c, M_PLAIN, .75f);
    if (!fine) {
      m.quad({0, y0, 0}, {w, y0, 0}, {w, y1, 0}, {0, y1, 0});
      if (gable > 0) m.quad({0, y1, 0}, {w, y1, 0}, {w * .5f, y1 + gable, 0}, {w * .5f, y1 + gable, 0});
      return;
    }
    float h = .22f;
    for (float y = y0; y < y1 + gable - .02f; y += h) {
      float t = std::min(y + h, y1 + gable), a = y > y1 ? w * .5f * (y - y1) / gable : 0, b = t > y1 ? w * .5f * (t - y1) / gable : 0;
      m.quad({a, y, .028f}, {w - a, y, .028f}, {w - b, t, 0}, {b, t, 0});
      m.quad({a, y, 0}, {w - a, y, 0}, {w - a, y, .028f}, {a, y, .028f});
    }
  }
  // Pitched roof over a w (z) x d (x) box in the current frame, ridge along x or z.
  static void roof2(MB &m, float x0, float x1, float z0, float z1, float y, float h, bool ridgeX, float ov, Finish f) {
    m.st = f;
    if (ridgeX) {
      float zc = (z0 + z1) * .5f, k = h / (zc - z0) * ov;
      plate(m, {x0 - ov, y - k, z1 + ov}, {x1 + ov, y - k, z1 + ov}, {x1 + ov, y + h, zc}, {x0 - ov, y + h, zc}, .14f);
      plate(m, {x1 + ov, y - k, z0 - ov}, {x0 - ov, y - k, z0 - ov}, {x0 - ov, y + h, zc}, {x1 + ov, y + h, zc}, .14f);
    } else {
      float xc = (x0 + x1) * .5f, k = h / (xc - x0) * ov;
      plate(m, {x1 + ov, y - k, z1 + ov}, {x1 + ov, y - k, z0 - ov}, {xc, y + h, z0 - ov}, {xc, y + h, z1 + ov}, .14f);
      plate(m, {x0 - ov, y - k, z0 - ov}, {x0 - ov, y - k, z1 + ov}, {xc, y + h, z1 + ov}, {xc, y + h, z0 - ov}, .14f);
    }
  }
  // A dwelling. p: middle of the front wall on the ground, yaw: the way it faces.
  void house(vec3 p, float yaw, int seed, bool fine) {
    Rng r(seed * 7919 + 13);
    static const unsigned side[] = {0xe8e2d0, 0xc8d2d4, 0xd8cda8, 0xb8c4b0, 0xe0c8b0, 0x9aa8b0, 0xd0d0cc, 0xb09a88, 0x8fa08a, 0xe4dcc4},
                          tr[] = {0xf4f2ea, 0xf4f2ea, 0x3a4a3a, 0x6a2a24, 0x2a3a52}, rf[] = {0x4a4644, 0x5a4a40, 0x3c4246, 0x6a4a3c, 0x54504a};
    const int type = r.i(8);
    const bool brick = type == 1 || type == 5;
    const float w = type == 3 ? 8 : type == 4 ? 11 : r.r(7.4f, 9.2f), d = type == 4 ? 9 : r.r(10, 12.5f), F = 2.9f, b0 = brick ? .5f : r.r(.45f, .9f);
    const int fl = type == 3 ? 3 : type == 4 ? 1 : 2;
    const float h = b0 + fl * F, x0 = -d, z0 = -w * .5f, z1 = w * .5f;
    unsigned wall = brick ? (r.chance(.5f) ? 0x8a4a38 : 0xa06a4c) : side[r.i(10)], trim = tr[r.i(5)], rc = rf[r.i(5)];
    const bool flat_ = brick || type == 3;
    mat4 X = mAt(p, yaw);
    auto Wd = [&](vec3 q) { return xform(X, q); };
    auto Dr = [&](vec3 q) { return xdir(X, q); };
    MB m = mb();
    m.X = X;
    vec3 o[4] = {{0, 0, z1}, {x0, 0, z1}, {x0, 0, z0}, {0, 0, z0}}, rr[4] = {{0, 0, -1}, {1, 0, 0}, {0, 0, 1}, {-1, 0, 0}},
         nn[4] = {{1, 0, 0}, {0, 0, 1}, {-1, 0, 0}, {0, 0, -1}};
    const float wl[4] = {w, d, w, d};
    const float gh = flat_ ? 0 : w * r.r(.34f, .5f);
    const bool ridgeX = type != 2 && type != 4;
    m.st = S(0x9a9488, M_STONE, .9f, 0, .5f);
    m.bbox({x0 + .05f, 0, z0 + .05f}, {-.05f, b0, z1 - .05f}, fine ? 12 : 13);
    const float gz = type == 2 || type == 4 ? d * .32f : gh;
    for (int s = 0; s < 4; s++) {
      bool front = s == 0, gab = !flat_ && (ridgeX ? s % 2 == 0 : s % 2 == 1);
      if (brick) {
        MB q = facade(Wd(o[s]), Dr(rr[s]), Dr(nn[s]));
        q.st = S(wall, M_BRICK, .9f, 0, .6f);
        q.quad({0, b0, 0}, {wl[s], b0, 0}, {wl[s], h, 0}, {0, h, 0});
      } else
        clap(Wd(o[s]), Dr(rr[s]), Dr(nn[s]), wl[s], b0, h, wall, fine, gab ? gz : 0);
      int nx = s % 2 ? (fine ? 3 : 1) : !fine && s == 2 ? 2 : type == 4 ? 4 : 3;
      panes(Wd(o[s] + vec3{0, b0, 0}), Dr(rr[s]), Dr(nn[s]), wl[s], nx, fl, front ? 1.15f : .95f, 1.45f, .85f, F, seed * 3 + s,
            fine ? (brick ? 0xd8d0c0 : trim) : 0);
    }
    if (!brick && fine) {
      m.st = S(0xf4f2ea, M_PLAIN, .6f);
      for (float x : {x0, 0.f})
        for (float z : {z0, z1}) m.box({x, (b0 + h) * .5f, z}, {.09f, (h - b0) * .5f, .09f}, 12);
    }
    if (flat_) {
      m.st = S(0x55504a, M_ROOF, .95f);
      m.quad({x0, h, z1}, {0, h, z1}, {0, h, z0}, {x0, h, z0});
      m.st = S(brick ? 0xc8bfa8 : trim, M_STONE, .8f, 0, 1);
      m.bbox({-.05f, h - .35f, z0 - .1f}, {.32f, h + .45f, z1 + .1f}, fine ? 0 : 4);
      if (fine) {
        m.st = S(brick ? wall : 0x8a8478, brick ? M_BRICK : M_PLAIN, .9f, 0, .6f);
        for (float z : {z0, z1 - .2f}) m.bbox({x0, h, z}, {0, h + .35f, z + .2f}, 4);
      }
    } else {
      if (fine)
        roof2(m, x0, 0, z0, z1, h, gz, ridgeX, .45f, S(rc, M_ROOF, .95f));
      else {
        m.st = S(rc, M_ROOF, .95f);
        const float e = .45f;
        if (ridgeX)
          for (float s : {-1.f, 1.f}) m.quad({x0 - e, h - .2f, s * (z1 + e)}, {e, h - .2f, s * (z1 + e)}, {e, h + gz, 0}, {x0 - e, h + gz, 0});
        else
          for (float s : {-1.f, 1.f})
            m.quad({x0 * .5f + s * (d * .5f + e), h - .2f, z0 - e}, {x0 * .5f + s * (d * .5f + e), h - .2f, z1 + e}, {x0 * .5f, h + gz, z1 + e},
                   {x0 * .5f, h + gz, z0 - e});
      }
      if (fine && type != 4) {
        m.st = S(0x8a4a38, M_BRICK, .9f, 0, .6f);
        m.box({x0 * .62f, h + gz * .7f + .6f, z0 + w * .3f}, {.38f, gz * .3f + .8f, .32f});
      }
    }
    // the entrance: porch, stoop or stacked porches
    const float dz = type == 4 ? 1.2f : (r.chance(.5f) ? z0 + w * .5f / 3 : z1 - w * .5f / 3), pd = brick ? 0 : 2.1f;
    if (type == 0 || type == 6 || type == 7 || type == 3) {
      for (int f = 0; f < (type == 3 ? 3 : 1); f++) {
        float y = b0 + f * F;
        m.st = S(0x8a8478, M_WOOD, .8f, 0, .3f);
        m.bbox({0, y - .18f, z0}, {pd, y, z1}, fine ? 0 : 53);
        m.st = S(trim == 0x3a4a3a ? 0xf4f2ea : trim, M_PLAIN, .6f);
        for (float z : {z0 + .12f, 0.f, z1 - .12f})
          if (fine || z != 0) m.bbox({pd - .22f, y, z - .08f}, {pd - .06f, y + 2.5f, z + .08f}, 12);
        m.st = S(rc, M_ROOF, .95f);
        if (type != 3 || f == 2) m.bbox({-.05f, y + 2.5f, z0 - .15f}, {pd + .2f, y + 2.68f, z1 + .15f}, fine ? 0 : 1);
        if (fine) {
          m.st = S(0xf4f2ea, M_PLAIN, .6f);
          for (float s : {z0, z1}) m.bbox({.05f, y + .82f, s - .03f}, {pd - .1f, y + .9f, s + .03f});
          auto railz = [&](float a, float b) {
            if (b - a < .3f) return;
            m.bbox({pd - .18f, y + .82f, a}, {pd - .1f, y + .9f, b});
            for (float z = a + .1f; z < b; z += .17f) m.bbox({pd - .155f, y + .05f, z}, {pd - .125f, y + .82f, z + .03f}, 12);
            vec3 u = Wd({pd - .14f, y + .91f, a}), v = Wd({pd - .14f, y + .91f, b});
            rail({u, v}, SF_WOOD, "Porch Rail");
            solid(SOL_BOX, (u + v) * .5f, {.05f, 0, (b - a) * .5f}, yaw, p.y + y, p.y + y + .9f, p.y + y + .9f, SF_WOOD, true);
          };
          if (f == 0) {
            railz(z0, dz - .8f);
            railz(dz + .8f, z1);
          } else
            railz(z0, z1);
          solid(SOL_BOX, Wd({pd * .5f, 0, 0}), {pd * .5f, 0, w * .5f}, yaw, p.y + y - (f ? .18f : 1), p.y + y, p.y + y, SF_WOOD, f > 0);
          if (f == (type == 3 ? 2 : 0))
            solid(SOL_BOX, Wd({pd * .5f, 0, 0}), {pd * .5f + .1f, 0, w * .5f}, yaw, p.y + y + 2.5f, p.y + y + 2.68f, p.y + y + 2.68f, SF_WOOD, true);
        }
      }
    }
    if (fine) {
      float sx = pd > 0 && (type == 0 || type == 6 || type == 7 || type == 3) ? pd : 0;
      int k = std::max(2, (int)ceilf(b0 / .19f));
      m.st = brick ? S(0xb8ae9c, M_STONE, .85f, 0, .5f) : S(0xa8a296, M_STONE, .85f, 0, .5f);
      for (int i = 0; i < k; i++) m.bbox({sx, 0, dz - .75f}, {sx + .3f * (k - i), b0 * (i + 1) / k, dz + .75f}, 4);
      solid(SOL_WEDGE, Wd({sx + .15f * k, 0, dz}), {.15f * k, 0, .75f}, yaw + PI, p.y, p.y, p.y + b0, SF_CONCRETE, true);
      m.st = S(0x2a2c30, M_METAL, .5f);
      for (float s : {-.72f, .72f}) {
        vec3 a{sx + .3f * k, .85f, dz + s}, b{sx + .05f, b0 + .85f, dz + s};
        m.cyl(a, b, .025f, .025f, 6);
        m.cyl({a.x, 0, a.z}, a, .022f, .022f, 6, false);
        if (s > 0) rail({Wd(a) + vec3{0, .02f, 0}, Wd(b) + vec3{0, .02f, 0}}, SF_METAL, "Stoop Rail");
      }
      MB q = facade(Wd({0, b0, dz + .5f}), Dr({0, 0, -1}), Dr({1, 0, 0}));
      static const unsigned dc[] = {0x6a1f1c, 0x1f3a2c, 0x23324e, 0xf0ece2, 0x4a3422};
      q.st = S(0xf4f2ea, M_PLAIN, .6f);
      q.bbox({-.12f, 0, 0}, {1.12f, 2.35f, .05f}, 16);
      q.st = S(dc[r.i(5)], M_PLAIN, .5f);
      q.bbox({0, 0, .05f}, {1, 2.15f, .08f}, 16);
      q.st = S(0xffffff, M_WINDOW, .1f);
      q.quadUV({.25f, 1.3f, .085f}, {.75f, 1.3f, .085f}, {.75f, 1.95f, .085f}, {.25f, 1.95f, .085f}, {seed * 5.f, 1, seed * 5.f + .5f, 1.6f});
      q.st = S(0xffe0b0, M_GLOW, .5f, .35f);
      q.box({1.3f, 1.95f, .1f}, {.05f, .09f, .05f});
      if (brick) {
        static const unsigned ac[] = {0x2a5a3a, 0x8a2020, 0x2a3a6a};
        m.st = S(ac[seed % 3], M_CLOTH, .8f);
        m.quad({0, b0 + 2.75f, dz + .9f}, {1.4f, b0 + 2.35f, dz + .9f}, {1.4f, b0 + 2.35f, dz - .9f}, {0, b0 + 2.75f, dz - .9f});
        m.quad({1.4f, b0 + 2.35f, dz + .9f}, {1.4f, b0 + 2.15f, dz + .9f}, {1.4f, b0 + 2.15f, dz - .9f}, {1.4f, b0 + 2.35f, dz - .9f});
      }
      if (r.chance(.5f)) dish(m, {-.6f, h + (flat_ ? .1f : gz * .3f), z0 + 1}, .34f, r.r(0, 6));
    }
    // dormer or garage
    if (type == 2 && fine) {
      m.st = S(wall, M_PLAIN, .7f);
      m.bbox({-d * .32f, h, -1.3f}, {-.9f, h + 1.7f, 1.3f}, 4);
      m.st = S(0xffffff, M_WINDOW, .1f);
      m.quadUV({-.88f, h + .5f, .6f}, {-.88f, h + .5f, -.6f}, {-.88f, h + 1.5f, -.6f}, {-.88f, h + 1.5f, .6f}, {seed * 2.f, .9f, seed * 2.f + 1.2f, 1.9f});
      roof2(m, -d * .45f, -.9f, -1.3f, 1.3f, h + 1.7f, .8f, true, .2f, S(rc, M_ROOF, .95f));
    }
    if (type == 4) {
      MB q = facade(Wd({.02f, 0, z0 + 3.6f}), Dr({0, 0, -1}), Dr({1, 0, 0}));
      q.st = S(0xf0ece2, M_CORRUGATE, .7f);
      q.quad({0, .05f, .03f}, {2.9f, .05f, .03f}, {2.9f, 2.4f, .03f}, {0, 2.4f, .03f});
    }
    if (!fine) return;
    solid(SOL_BOX, Wd({x0 * .5f, 0, 0}), {d * .5f, 0, w * .5f}, yaw, p.y - .5f, p.y + h, p.y + h, brick ? SF_BRICK : SF_WOOD);
    if (!flat_) {
      if (ridgeX)
        for (float s : {-1.f, 1.f})
          solid(SOL_WEDGE, Wd({x0 * .5f, 0, s * w * .25f}), {w * .25f, 0, d * .5f}, yaw + (s > 0 ? -PI / 2 : PI / 2), p.y + h, p.y + h, p.y + h + gz, SF_WOOD);
      else
        for (float s : {-1.f, 1.f})
          solid(SOL_WEDGE, Wd({x0 * .5f + s * d * .25f, 0, 0}), {d * .25f, 0, w * .5f}, yaw + (s > 0 ? PI : 0), p.y + h, p.y + h, p.y + h + gz, SF_WOOD);
    }
  }
  // One lot: lawn, path, drive, fence, planting, and the house on it. p: middle of the lot's street edge; w: frontage; D: depth.
  void lot(vec3 p, float yaw, float w, float D, int seed, bool fine) {
    Rng r(seed * 31 + 7);
    mat4 X = mAt(p, yaw);
    auto Wd = [&](vec3 q) { return xform(X, q); };
    MB m = mb();
    m.X = X;
    float set = r.r(4.5f, 6.5f), hz = 1.4f;
    vec3 c = rgb(0x667a40) * r.r(.8f, 1.15f);
    m.st = S(c, M_GRASS, .95f);
    m.quad({-D, .05f, w * .5f}, {0, .05f, w * .5f}, {0, .05f, -w * .5f}, {-D, .05f, -w * .5f});
    house(Wd({-set, 0, hz}), yaw, seed, fine);
    if (!fine) {
      if (seed % 3) {
        vec3 q = Wd({-D + 4, 0, r.r(-w * .3f, w * .3f)});
        grove(q.x, q.y, q.z, r.r(6, 10), fall(r), seed, false);
      }
      return;
    }
    m.st = S(0x8a8680, M_SIDEWALK, .95f);
    m.quad({-set - 11, .075f, -w * .5f + 3.0f}, {0, .075f, -w * .5f + 3.0f}, {0, .075f, -w * .5f + .4f}, {-set - 11, .075f, -w * .5f + .4f});
    m.quad({-set, .075f, hz + .6f}, {0, .075f, hz + .6f}, {0, .075f, hz - .6f}, {-set, .075f, hz - .6f});
    if (r.chance(.42f)) {
      vec3 q = Wd({-set - r.r(1, 6), .045f, -w * .5f + 1.7f});
      tinCar(q, yaw + (r.chance(.8f) ? 0 : PI), r.chance(.75f) ? 1 : 3, carTint(r), true);
    }
    if (r.chance(.3f)) {
      vec3 q = Wd({-.6f, 0, -w * .5f + 4.4f});
      prop(PR_GARBAGE, q, yaw);
    } else {
      vec3 q = Wd({-set - 1.2f, 0, -w * .5f + 3.5f});
      prop(PR_TRASH, q, yaw);
    }
    for (int i = 0; i < 4; i++) {
      float z = r.r(hz - 4, w * .5f - .8f);
      if (fabsf(z - hz) < 1.6f) continue;
      foliage(m, {-set + .9f, .4f, z}, {.6f, .4f, .7f}, 18, r, .2f, .1f);
    }
    float pool = w * .5f - 3.2f;
    if (r.chance(.55f)) {
      const float tz = r.r(-w * .3f, w * .3f);
      if (tz > 0) pool = -pool;
      vec3 q = Wd({-D + r.r(3, 8), 0, tz});
      grove(q.x, q.y, q.z, r.r(6, 11), fall(r), seed, true);
    }
    int k = r.i(6);
    if (k == 0) {
      vec3 q = Wd({-D + 6, 0, pool});
      m.st = S(0x8fb8c8, M_PLAIN, .5f);
      m.cyl({-D + 6, 0, pool}, {-D + 6, 1.1f, pool}, 2.6f, 2.6f, 20, false);
      m.st = S(0x3aa0c8, M_WATER, .08f);
      m.cyl({-D + 6, .9f, pool}, {-D + 6, .95f, pool}, 2.55f, 2.55f, 20);
      solid(SOL_CYL, q, {2.6f, 0, 2.6f}, 0, q.y, q.y + 1.1f, q.y + 1.1f, SF_METAL, true);
    } else if (k == 1) {
      m.st = S(0x7a6a58, M_WOOD, .8f, 0, .4f);
      m.bbox({-D + .8f, 0, 2}, {-D + 3.4f, 2.1f, 4.8f}, 4);
      roof2(m, -D + .8f, -D + 3.4f, 2, 4.8f, 2.1f, .8f, true, .2f, S(0x4a4644, M_ROOF, .95f));
      solid(SOL_BOX, Wd({-D + 2.1f, 0, 3.4f}), {1.3f, 0, 1.4f}, yaw, p.y, p.y + 2.5f, p.y + 2.5f, SF_WOOD);
    } else if (k == 2) {
      m.st = S(0xd8d8d2, M_METAL, .5f);
      for (float z : {-2.5f, 2.5f}) m.cyl({-D + 5, 0, z}, {-D + 5, 2, z}, .04f, .04f, 6, false);
      laundry(Wd({-D + 5, 1.95f, -2.5f}), Wd({-D + 5, 1.95f, 2.5f}), seed);
    }
    // fences: chain link or pickets down the side, rail-able low iron at the street
    if (r.chance(.7f)) {
      vec3 a = Wd({-D, 0, w * .5f}), b = Wd({-set, 0, w * .5f});
      fence(a, b, 1.25f);
      rail({a + vec3{0, 1.28f, 0}, b + vec3{0, 1.28f, 0}}, SF_METAL, "Chain-link Fence");
    }
    if (r.chance(.4f)) {
      m.st = S(0xf0ece2, M_PLAIN, .7f);
      float a = hz + .9f, b = w * .5f - .1f;
      m.bbox({-.35f, .25f, a}, {-.31f, .33f, b});
      m.bbox({-.35f, .68f, a}, {-.31f, .76f, b});
      for (float z = a; z < b; z += .19f) m.bbox({-.3f, .05f, z}, {-.27f, .95f, z + .11f}, 4);
      vec3 u = Wd({-.3f, .96f, a}), v = Wd({-.3f, .96f, b});
      rail({u, v}, SF_WOOD, "Picket Fence");
      solid(SOL_BOX, (u + v) * .5f, {.05f, 0, (b - a) * .5f}, yaw, p.y, p.y + .95f, p.y + .95f, SF_WOOD, true);
    }
  }
  // Fills a block with dwellings along all four sides. faces: bit 0 north, 1 south, 2 west, 4... east.
  void homes(const Rect &t, Rect b, int id, bool fine, int faces = 15) {
    const float D = 34, WK = 3.4f, y = NJ_Y + CURB;
    Rng r(id * 977 + 3);
    int n = 0;
    auto row = [&](float a, float c, vec3 o, vec3 d, float yaw) {
      int k = std::max(1, (int)((c - a) / 13.2f));
      float w = (c - a) / k;
      for (int i = 0; i < k; i++) {
        vec3 p = o + d * (a + (i + .5f) * w);
        vec3 mid = p - yawDir(yaw) * (D * .35f);
        int sd = id * 100 + n++;
        if (t.has(mid.x, mid.z)) lot(p, yaw, w, D, sd, fine);
      }
    };
    float x0 = b.x0 + WK, x1 = b.x1 - WK, z0 = b.z0 + WK, z1 = b.z1 - WK;
    if (faces & 1) row(x0, x1, {0, y, z0}, {1, 0, 0}, -PI / 2);
    if (faces & 2) row(x0, x1, {0, y, z1}, {1, 0, 0}, PI / 2);
    float a = z0 + (faces & 1 ? D : 0), c = z1 - (faces & 2 ? D : 0);
    if (faces & 4) row(a, c, {x0, y, 0}, {0, 0, 1}, PI);
    if (faces & 8) row(a, c, {x1, y, 0}, {0, 0, 1}, 0);
  }
  // Lot surface of asphalt with stalls. rows along x; cars fill a share of the stalls.
  void carPark(const Rect &t, Rect b, float y, float full, int seed, bool fine, std::vector<float> rowsZ) {
    float a = std::max(b.x0, t.x0), c = std::min(b.x1, t.x1), e = std::max(b.z0, t.z0), f = std::min(b.z1, t.z1);
    if (c - a > 0 && f - e > 0) {
      MB m = mb();
      m.st = S(0x48484a, M_ASPHALT, .95f);
      m.quad({a, y + .03f, f}, {c, y + .03f, f}, {c, y + .03f, e}, {a, y + .03f, e});
    }
    Rng r(seed);
    for (size_t q = 0; q < rowsZ.size(); q++)
      for (float x = b.x0 + 2; x < b.x1 - 4.6f; x += 2.75f) {
        bool has = r.chance(full);
        unsigned tint = carTint(r);
        int kind = r.chance(.78f) ? 1 : 3;
        bool rev = r.chance(.5f);
        if (!t.has(x + 1.4f, rowsZ[q])) continue;
        if (fine) line(x, rowsZ[q] - 2.6f, x, rowsZ[q] + 2.6f, .1f, 0xe0dccf, y + .042f);
        if (has && (fine || !((int)(x * 4) & 7))) tinCar({x + 1.38f, y + .03f, rowsZ[q]}, rev ? PI / 2 : -PI / 2, kind, tint, fine);
      }
  }
  void poleSign(vec3 p, float yaw, float w, float h, vec4 uv, float up, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(0x8a9092, M_METAL, .5f);
    for (float s : {-w * .3f, w * .3f}) m.cyl({s, 0, 0}, {s, up, 0}, .13f, .13f, fine ? 8 : 4, false);
    m.st = S(0x2a2c30, M_METAL, .5f);
    m.box({0, up + h * .5f, 0}, {w * .5f + .12f, h * .5f + .12f, .24f});
    decal(m, {-w * .5f, up, .25f}, {w, 0, 0}, {0, h, 0}, uv, .45f);
    decal(m, {w * .5f, up, -.25f}, {-w, 0, 0}, {0, h, 0}, uv, .45f);
    if (fine)
      for (float s : {-w * .3f, w * .3f}) {
        vec3 q = xform(m.X, {s, 0, 0});
        solid(SOL_CYL, q, {.13f, 0, .13f}, 0, p.y, p.y + up, p.y + up, SF_METAL, true);
      }
  }

  // ---- places with a name ----
  void tollPlaza(const Rect &t, bool fine) {
    const float Y = NJ_Y, X = TOLL_X;
    if (!t.has(X, BR_Z)) return;
    MB m = mb();
    const Finish isl = S(0xb8b0a0, M_STONE, .85f, 0, 1);
    for (float o : {-17.1f, -11.5f, -6.1f, 0.f, 6.1f, 11.5f, 17.1f}) {
      float z = BR_Z + o;
      m.st = isl;
      m.bbox({X - 13, Y, z - .8f}, {X + 13, Y + .28f, z + .8f}, 4);
      if (fine) {
        solidBox({X - 13, Y - .2f, z - .8f}, {X + 13, Y + .28f, z + .8f}, SF_CONCRETE, true);
        for (float s : {-1.f, 1.f}) {
          rail({{X - 13, Y + .3f, z + s * .8f}, {X + 13, Y + .3f, z + s * .8f}}, SF_CONCRETE, "Toll Island");
          m.st = S(0xf2b01a, M_PLAIN, .5f);
          m.cyl({X + s * 12.3f, Y + .28f, z}, {X + s * 12.3f, Y + 1.25f, z}, .3f, .3f, 12);
          solid(SOL_CYL, {X + s * 12.3f, 0, z}, {.3f, 0, .3f}, 0, Y, Y + 1.25f, Y + 1.25f, SF_METAL, true);
        }
      }
      if (o == 0 || fabsf(o) > 17) {
        m.st = S(0x2c6a4a, M_METAL, .5f);
        m.cyl({X, Y, z}, {X, Y + 5.6f, z}, .22f, .22f, fine ? 10 : 5, false);
        if (fine) solid(SOL_CYL, {X, 0, z}, {.22f, 0, .22f}, 0, Y, Y + 5.6f, Y + 5.6f, SF_METAL, true);
        continue;
      }
      m.st = S(0x2c6a4a, M_METAL, .5f);
      m.bbox({X - 1.5f, Y + .28f, z - .62f}, {X + 1.5f, Y + 1.25f, z + .62f}, 4);
      m.st = S(0x24343a, M_METAL, .12f, 0, .85f);
      m.bbox({X - 1.42f, Y + 1.25f, z - .56f}, {X + 1.42f, Y + 2.3f, z + .56f}, 12);
      m.st = S(0x2c6a4a, M_METAL, .5f);
      m.bbox({X - 1.6f, Y + 2.3f, z - .7f}, {X + 1.6f, Y + 2.6f, z + .7f});
      m.cyl({X, Y + 2.6f, z}, {X, Y + 5.6f, z}, .16f, .16f, fine ? 8 : 4, false);
      if (fine) {
        solidBox({X - 1.5f, Y, z - .62f}, {X + 1.5f, Y + 2.6f, z + .62f}, SF_METAL);
        m.st = S(0xffd890, M_GLOW, .5f, .3f);
        m.box({X, Y + 2.24f, z}, {1.1f, .03f, .3f});
      }
    }
    m.st = S(0xe4e0d4, M_PLAIN, .6f);
    m.bbox({X - 6.5f, Y + 5.6f, BR_Z - 19.6f}, {X + 6.5f, Y + 6.7f, BR_Z + 19.6f});
    m.st = S(0x2c6a4a, M_PLAIN, .6f);
    m.bbox({X - 6.6f, Y + 5.55f, BR_Z - 19.7f}, {X + 6.6f, Y + 5.9f, BR_Z + 19.7f});
    if (fine) solidBox({X - 6.5f, Y + 5.6f, BR_Z - 19.6f}, {X + 6.5f, Y + 6.7f, BR_Z + 19.6f}, SF_METAL);
    for (int s = 0; s < 2; s++) {
      float x = X + (s ? -6.62f : 6.62f);
      sign({x, Y + 6.8f, BR_Z + (s ? -13.f : 13.f)}, {0, 0, s ? 26.f : -26.f}, {0, 1.6f, 0}, tRoad[2], .25f);
      m.st = S(0x2a2c30, M_METAL, .5f);
      m.box({X + (s ? -6.5f : 6.5f), Y + 7.6f, BR_Z}, {.08f, .84f, 13.1f});
    }
    if (!fine) return;
    for (float o : {-14.2f, -8.8f, -3.4f, 3.4f, 8.8f, 14.2f}) {
      bool w = o < 0;
      float x = X + (w ? 6.55f : -6.55f);
      sign({x + (w ? .02f : -.02f), Y + 4.75f, BR_Z + o + (w ? 1.3f : -1.3f)}, {0, 0, w ? -2.6f : 2.6f}, {0, .8f, 0}, tRoad[fabsf(o) < 5 ? 3 : 4], .4f);
      bool cash = fabsf(o) < 5;
      m.st = S(cash ? 0xff3018 : 0x18e060, M_GLOW, .5f, .8f);
      m.box({x, Y + 5.2f, BR_Z + o + (w ? -1.7f : 1.7f)}, {.05f, .16f, .16f});
      if (cash)
        prop(PR_TOLLARM, {X + (w ? -2.6f : 2.6f), Y + .28f, BR_Z + o + (w ? 1.95f : -1.95f)}, w ? PI : 0);
      else {
        vec3 q{X + (w ? -2.6f : 2.6f), Y + .28f, BR_Z + o + (w ? 1.95f : -1.95f)};
        m.st = S(0xf2b01a, M_METAL, .5f);
        m.box(q + vec3{0, .55f, 0}, {.16f, .55f, .16f});
        for (int i = 0; i < 8; i++) {
          m.st = S(i & 1 ? 0xf4f0e6 : 0xc81e1e, M_PLAIN, .5f);
          m.box(q + vec3{0, 1.2f + (i + .5f) * ARM_L / 8, 0}, {.03f, ARM_L / 16, .06f});
        }
      }
      m.st = S(0xfff0c8, M_GLOW, .5f, .25f);
      m.box({X, Y + 5.52f, BR_Z + o}, {3, .04f, .14f});
      for (int k = 0; k < 6; k++) {
        float q = X + (w ? 1 : -1) * (18.f + k * 1.3f);
        line(q, BR_Z + o - 1.6f, q, BR_Z + o + 1.6f, .28f, 0xe0dccf, Y + .012f);
      }
      line(X - 50, BR_Z + o + 2.7f, X - 15, BR_Z + o + 2.7f, .1f, 0xe0dccf, Y + .012f);
      line(X + 15, BR_Z + o + 2.7f, X + 50, BR_Z + o + 2.7f, .1f, 0xe0dccf, Y + .012f);
    }
    for (float s : {-1.f, 1.f})
      for (float q : {-1.f, 1.f}) line(X + s * 15, BR_Z + q * .3f, X + s * 60, BR_Z + q * .3f, .12f, 0xd8a81c, Y + .012f);
  }
  static constexpr float ARM_L = 3.7f;
  void tollArm() {
    MB m = mb();
    m.st = S(0xf2b01a, M_METAL, .5f);
    m.box({0, .55f, 0}, {.16f, .55f, .16f});
    for (int i = 0; i < 8; i++) {
      m.st = S(i & 1 ? 0xf4f0e6 : 0xc81e1e, M_PLAIN, .5f);
      float a = i * ARM_L / 8, b = (i + 1) * ARM_L / 8;
      m.box({0, .98f, -(a + b) * .5f}, {.03f, .06f, (b - a) * .5f});
    }
    solid(SOL_BOX, {0, 0, 0}, {.16f, 0, .16f}, 0, 0, 1.1f, 1.1f, SF_METAL, true);
    solid(SOL_BOX, {0, 0, -ARM_L * .5f}, {.05f, 0, ARM_L * .5f}, 0, .85f, 1.05f, 1.05f, SF_WOOD, true);
  }

  void gasStation(const Rect &t, vec3 c, bool fine) {  // canopy, four pumps, a small shop; the forecourt opens to the south and east
    if (!t.has(c.x, c.z)) return;
    const float y = c.y;
    MB m = mb();
    m.st = S(0x55565a, M_ASPHALT, .95f);
    m.quad({c.x - 20, y + .025f, c.z + 17}, {c.x + 20, y + .025f, c.z + 17}, {c.x + 20, y + .025f, c.z - 17}, {c.x - 20, y + .025f, c.z - 17});
    blk({c.x - 11, y + 4.8f, c.z - 2}, {c.x + 11, y + 5.9f, c.z + 12}, S(0xf0ece2, M_PLAIN, .5f), fine, SF_METAL, 0);
    m.st = S(0xd8301f, M_PLAIN, .5f);
    m.bbox({c.x - 11.1f, y + 5.1f, c.z - 2.1f}, {c.x + 11.1f, y + 5.5f, c.z + 12.1f});
    for (int s = 0; s < 2; s++) sign({c.x + (s ? 5.f : -5.f), y + 5.0f, c.z + (s ? -2.12f : 12.12f)}, {s ? -10.f : 10.f, 0, 0}, {0, .95f, 0}, tTown[0], .5f);
    for (float x : {-6.5f, 6.5f})
      for (float z : {1.5f, 8.5f}) {
        vec3 q{c.x + x, y, c.z + z};
        m.st = S(0xe0dcd0, M_METAL, .5f);
        m.box({q.x, y + 2.4f, q.z}, {.16f, 2.4f, .16f}, 12);
        if (fine) {
          m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
          m.bbox({q.x - 2.2f, y, q.z - .55f}, {q.x + 2.2f, y + .16f, q.z + .55f}, 4);
          solidBox({q.x - 2.2f, y, q.z - .55f}, {q.x + 2.2f, y + .16f, q.z + .55f}, SF_CONCRETE, true);
          for (float s : {-1.2f, 1.2f}) {
            m.st = S(0xd8301f, M_CARPAINT, .4f);
            m.box({q.x + s, y + .85f, q.z}, {.42f, .7f, .26f});
            m.st = S(0xf0ece2, M_PLAIN, .5f);
            m.box({q.x + s, y + 1.72f, q.z}, {.46f, .18f, .3f});
            m.st = S(0x90ff90, M_GLOW, .5f, .4f);
            for (float e : {-.265f, .265f}) m.box({q.x + s, y + 1.25f, q.z + e}, {.2f, .08f, .01f});
            m.st = S(0x17181a, M_RUBBER, .8f);
            m.tube(sag({q.x + s + .3f, y + 1.3f, q.z + .28f}, {q.x + s - .3f, y + 1.0f, q.z + .3f}, .5f, 8), .025f, 5);
            solidBox({q.x + s - .42f, y, q.z - .26f}, {q.x + s + .42f, y + 1.9f, q.z + .26f}, SF_METAL, true);
          }
        }
      }
    blk({c.x - 9, y, c.z - 15}, {c.x + 9, y + 3.9f, c.z - 7}, S(0xe8e4d8, M_PLAIN, .6f), fine);
    m.st = S(0xd8301f, M_PLAIN, .5f);
    m.bbox({c.x - 9.1f, y + 3.1f, c.z - 15.1f}, {c.x + 9.1f, y + 3.9f, c.z - 6.9f}, 4);
    sign({c.x - 5, y + 3.15f, c.z - 6.86f}, {10, 0, 0}, {0, .68f, 0}, tTown[1], .5f);
    m.st = S(0xffffff, M_WINDOW, .1f);
    m.quadUV({c.x - 8, y + .5f, c.z - 6.97f}, {c.x + 5, y + .5f, c.z - 6.97f}, {c.x + 5, y + 2.8f, c.z - 6.97f}, {c.x - 8, y + 2.8f, c.z - 6.97f},
             {400, .4f, 413, 2.7f});
    poleSign({c.x + 17, y, c.z + 13}, 0, 4, 3, tTown[2], 5.2f, fine);
    if (fine) {
      MB q = facade({c.x + 6, y, c.z - 7}, {1, 0, 0}, {0, 0, 1});
      steelDoor(q, .5f, 0);
      m.st = S(0x9ad0ff, M_PLAIN, .4f);
      m.bbox({c.x - 11.5f, y, c.z - 9}, {c.x - 9.4f, y + 1.8f, c.z - 7.8f}, 4);
      solidBox({c.x - 11.5f, y, c.z - 9}, {c.x - 9.4f, y + 1.8f, c.z - 7.8f}, SF_METAL, true);
      prop(PR_PHONE, {c.x + 12, y, c.z - 9}, PI / 2);
      prop(PR_TRASH, {c.x + 3, y, c.z - 5.6f});
      prop(PR_DUMPSTER, {c.x - 15, y, c.z - 13});
      m.st = S(0xffe8c0, M_GLOW, .5f, .5f);
      for (float x : {-6.f, 0.f, 6.f})
        for (float z : {2.f, 8.f}) m.box({c.x + x, y + 4.78f, c.z + z}, {.6f, .03f, .3f});
    }
  }
  void motel(const Rect &t, vec3 c, bool fine) {  // two storeys of doors round a pool, and a sign that can be read from the bridge
    if (!t.has(c.x, c.z)) return;
    const float y = c.y, W2 = 28, D2 = 8;
    MB m = mb();
    m.st = S(0x48484a, M_ASPHALT, .95f);
    m.quad({c.x - 34, y + .025f, c.z + 32}, {c.x + 34, y + .025f, c.z + 32}, {c.x + 34, y + .025f, c.z - 12}, {c.x - 34, y + .025f, c.z - 12});
    blk({c.x - W2, y, c.z - D2}, {c.x + W2, y + 6.2f, c.z}, S(0xe8d8b8, M_PLAIN, .8f), fine);
    blk({c.x - W2 - 8, y, c.z - D2}, {c.x - W2, y + 6.2f, c.z + 24}, S(0xe8d8b8, M_PLAIN, .8f), fine);
    m.st = S(0x2f7a86, M_PLAIN, .6f);
    m.bbox({c.x - W2 - 8.6f, y + 6.2f, c.z - D2 - .6f}, {c.x + W2 + .6f, y + 6.6f, c.z + 1.9f});
    m.bbox({c.x - W2 - 8.6f, y + 6.2f, c.z + 1.9f}, {c.x - W2 + 1.9f, y + 6.6f, c.z + 24.6f});
    m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
    m.bbox({c.x - W2, y + 2.95f, c.z}, {c.x + W2, y + 3.15f, c.z + 1.6f});
    m.bbox({c.x - W2, y + 2.95f, c.z + 1.6f}, {c.x - W2 + 1.6f, y + 3.15f, c.z + 24});
    if (fine) {
      solidBox({c.x - W2, y + 2.95f, c.z}, {c.x + W2, y + 3.15f, c.z + 1.6f}, SF_CONCRETE, true);
      solidBox({c.x - W2, y + 2.95f, c.z + 1.6f}, {c.x - W2 + 1.6f, y + 3.15f, c.z + 24}, SF_CONCRETE, true);
      auto bal = [&](vec3 a, vec3 b) {
        m.st = S(0x2f7a86, M_METAL, .5f);
        strut(m, a + vec3{0, 1, 0}, b + vec3{0, 1, 0}, .06f, .06f);
        strut(m, a + vec3{0, .5f, 0}, b + vec3{0, .5f, 0}, .04f, .04f);
        float L = len(b - a);
        for (float s = 0; s <= L; s += 3.5f) {
          vec3 p = lerp(a, b, s / L);
          m.cyl(p - vec3{0, 3.1f, 0}, p + vec3{0, 3.1f, 0}, .05f, .05f, 6, false);
        }
        rail({a + vec3{0, 1.04f, 0}, b + vec3{0, 1.04f, 0}}, SF_METAL, "Motel Balcony");
        vec3 d = b - a;
        solid(SOL_BOX, (a + b) * .5f, {len(d) * .5f, 0, .05f}, atan2f(d.z, d.x), a.y, a.y + 1, a.y + 1, SF_METAL, true);
      };
      bal({c.x - W2 + 1.6f, y + 3.15f, c.z + 1.6f}, {c.x + W2 - 4, y + 3.15f, c.z + 1.6f});
      bal({c.x - W2 + 1.6f, y + 3.15f, c.z + 1.6f}, {c.x - W2 + 1.6f, y + 3.15f, c.z + 24});
      vec3 a{c.x + W2 + 3.2f, y, c.z + .8f}, b{c.x + W2 - 2.8f, y + 3.15f, c.z + .8f};
      for (int i = 0; i < 15; i++) {
        vec3 p = lerp(a, b, (i + .5f) / 15);
        m.st = S(0xb8b0a0, M_STONE, .8f);
        m.box(p, {.21f, .06f, .75f});
      }
      slope(a, b, .75f, .1f, .05f, SF_CONCRETE, true);
    }
    for (int f = 0; f < 2; f++) {
      for (int i = 0; i < 12; i++) {
        float x = c.x - W2 + 3 + i * 4.4f;
        MB q = facade({x, y + f * 3.15f, c.z}, {1, 0, 0}, {0, 0, 1});
        if (fine) {
          q.st = S(i % 3 ? 0xd86a3a : 0x2f7a86, M_PLAIN, .6f);
          q.bbox({0, 0, 0}, {.95f, 2.1f, .05f}, 16);
        }
        q.st = S(0xffffff, M_WINDOW, .1f);
        q.quadUV({1.3f, .7f, .03f}, {3.4f, .7f, .03f}, {3.4f, 2.1f, .03f}, {1.3f, 2.1f, .03f}, {i * 3.1f + f * 50, .9f, i * 3.1f + 2.1f + f * 50, 2.3f});
      }
      for (int i = 0; i < 5; i++) {
        MB q = facade({c.x - W2, y + f * 3.15f, c.z + 22 - i * 4.4f}, {0, 0, -1}, {1, 0, 0});
        if (fine) {
          q.st = S(i % 3 ? 0xd86a3a : 0x2f7a86, M_PLAIN, .6f);
          q.bbox({0, 0, 0}, {.95f, 2.1f, .05f}, 16);
        }
        q.st = S(0xffffff, M_WINDOW, .1f);
        q.quadUV({1.3f, .7f, .03f}, {3.4f, .7f, .03f}, {3.4f, 2.1f, .03f}, {1.3f, 2.1f, .03f}, {i * 3.1f + f * 50 + 90, .9f, i * 3.1f + 92.1f + f * 50, 2.3f});
      }
    }
    m.st = S(0x3aa0c8, M_WATER, .06f);
    m.quad({c.x + 2, y + .05f, c.z + 26}, {c.x + 14, y + .05f, c.z + 26}, {c.x + 14, y + .05f, c.z + 19}, {c.x + 2, y + .05f, c.z + 19});
    m.st = S(0xe4dcc8, M_PAVER, .9f);
    m.quad({c.x - 1, y + .035f, c.z + 29}, {c.x + 17, y + .035f, c.z + 29}, {c.x + 17, y + .035f, c.z + 16}, {c.x - 1, y + .035f, c.z + 16});
    poleSign({c.x + 26, y, c.z + 27}, .0f, 7.5f, 5.6f, tTown[3], 7.5f, fine);
    if (!fine) return;
    Rng r(88);
    for (float x = c.x - 24; x < c.x + 24; x += 3)
      if (r.chance(.4f)) tinCar({x, y + .025f, c.z + 6}, PI / 2, r.chance(.8f) ? 1 : 3, carTint(r), true);
    fence({c.x - 1, y, c.z + 16}, {c.x + 17, y, c.z + 16}, 1.2f);
    fence({c.x + 17, y, c.z + 16}, {c.x + 17, y, c.z + 29}, 1.2f);
    rail({{c.x - 1, y + 1.22f, c.z + 16}, {c.x + 17, y + 1.22f, c.z + 16}}, SF_METAL, "Pool Fence");
    for (int i = 0; i < 4; i++) {
      m.st = S(i & 1 ? 0xf2efe8 : 0x2f7a86, M_CLOTH, .7f);
      m.box({c.x + 3 + i * 3.2f, y + .35f, c.z + 28}, {.35f, .04f, .9f});
    }
  }
  void diner(const Rect &t, vec3 c, bool fine) {  // stainless steel railway-car diner with neon bands
    if (!t.has(c.x, c.z)) return;
    const float y = c.y;
    MB m = mb();
    const float L = 12, D = 5.2f;
    m.st = S(0xb0a898, M_STONE, .8f, 0, .5f);
    m.bbox({c.x - L, y, c.z - D}, {c.x + L, y + .55f, c.z + D}, 4);
    m.st = S(0xc8ccd0, M_METAL, .22f, 0, .95f);
    m.bbox({c.x - L, y + .55f, c.z - D}, {c.x + L, y + 1.45f, c.z + D}, 12);
    m.st = S(0xffffff, M_WINDOW, .1f);
    auto W4 = [&](vec3 o, vec3 r, vec3 n, float w, float u) {
      MB q = facade(o, r, n);
      q.st = S(0xffffff, M_WINDOW, .1f);
      q.quadUV({0, 1.45f, 0}, {w, 1.45f, 0}, {w, 2.75f, 0}, {0, 2.75f, 0}, {u, 1, u + w, 2.3f});
      if (fine) {
        q.st = S(0xc8ccd0, M_METAL, .22f, 0, .95f);
        for (float x = 0; x <= w; x += w / roundf(w / 1.9f)) q.bbox({x - .07f, 1.45f, 0}, {x + .07f, 2.75f, .05f}, 16);
      }
    };
    W4({c.x - L, y, c.z + D}, {1, 0, 0}, {0, 0, 1}, L * 2, 500);
    W4({c.x + L, y, c.z - D}, {-1, 0, 0}, {0, 0, -1}, L * 2, 540);
    W4({c.x + L, y, c.z + D}, {0, 0, -1}, {1, 0, 0}, D * 2, 580);
    W4({c.x - L, y, c.z - D}, {0, 0, 1}, {-1, 0, 0}, D * 2, 600);
    m.st = S(0xc8ccd0, M_METAL, .22f, 0, .95f);
    m.bbox({c.x - L - .3f, y + 2.75f, c.z - D - .3f}, {c.x + L + .3f, y + 3.6f, c.z + D + .3f});
    m.st = S(0xb01c2c, M_PLAIN, .4f);
    m.bbox({c.x - L - .34f, y + 2.95f, c.z - D - .34f}, {c.x + L + .34f, y + 3.1f, c.z + D + .34f}, 12);
    m.st = S(0xff5080, M_GLOW, .5f, .7f);
    for (float q : {2.8f, 3.5f}) m.bbox({c.x - L - .37f, y + q, c.z - D - .37f}, {c.x + L + .37f, y + q + .05f, c.z + D + .37f}, 12);
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .8f);
    m.bbox({c.x - L + 1, y + 3.6f, c.z - D + 1}, {c.x + L - 1, y + 4.0f, c.z + D - 1}, 4);
    sign({c.x - 8, y + 3.7f, c.z + D + .3f}, {16, 0, 0}, {0, 2.0f, 0}, tTown[4], .8f);
    sign({c.x + L + .3f, y + 3.7f, c.z + 4.5f}, {0, 0, -9}, {0, 1.15f, 0}, tTown[4], .8f);
    blk({c.x - L - 6, y, c.z - D - 6}, {c.x + L, y + 3.4f, c.z - D}, S(0xd8d0c0, M_CORRUGATE, .7f), fine);
    {
      MB q = facade({c.x + L, y, c.z - D - 6}, {-1, 0, 0}, {0, 0, -1});
      sign({c.x + L - 3, y + .5f, c.z - D - 6.02f}, {-9.8f, 0, 0}, {0, 2.8f, 0}, tTown[30], .02f);
      if (fine) {
        q.st = S(0xb01c2c, M_PLAIN, .5f);
        q.bbox({0, 3.0f, 0}, {30, 3.25f, .05f}, 16);
        steelDoor(q, 16, 0);
        meters(q, 19, 1);
        for (float x : {21.f, 24.5f}) {
          q.st = S(0x9aa0a2, M_METAL, .4f, 0, .8f);
          q.bbox({x, 1.7f, 0}, {x + 1.3f, 2.5f, .35f}, 16);
          q.st = S(0x24282a, M_METAL, .6f);
          q.bbox({x + .1f, 1.8f, .35f}, {x + 1.2f, 2.4f, .37f}, 16);
        }
        m.st = S(0x9aa0a2, M_METAL, .4f, 0, .8f);
        for (float x : {-9.f, -2.f, 5.f}) {
          m.cyl({c.x + x, y + 3.4f, c.z - D - 3}, {c.x + x, y + 4.3f, c.z - D - 3}, .4f, .4f, 14);
          m.cyl({c.x + x, y + 4.3f, c.z - D - 3}, {c.x + x, y + 4.55f, c.z - D - 3}, .62f, .3f, 14);
        }
      }
    }
    if (fine) {
      solidBox({c.x - L - .3f, y, c.z - D - .3f}, {c.x + L + .3f, y + 3.7f, c.z + D + .3f}, SF_METAL);
      m.st = S(0xb0a898, M_STONE, .8f, 0, .5f);
      for (int i = 0; i < 3; i++) m.bbox({c.x - 1.6f, y, c.z + D}, {c.x + 1.6f, y + .55f * (i + 1) / 3, c.z + D + .35f * (3 - i)}, 4);
      solid(SOL_WEDGE, {c.x, 0, c.z + D + .52f}, {.52f, 0, 1.6f}, -PI / 2, y, y, y + .55f, SF_CONCRETE, true);
      prop(PR_NEWSBOX, {c.x + 3, y, c.z + D + 1.4f}, PI / 2);
      prop(PR_DUMPSTER, {c.x - L - 8, y, c.z - D - 3});
      prop(PR_BENCH, {c.x - 5, y, c.z + D + 1.2f}, 0);
    }
  }
  void carWash(const Rect &t, vec3 c, bool fine) {  // a tunnel one can really drive through, along x
    if (!t.has(c.x, c.z)) return;
    const float y = c.y;
    MB m = mb();
    const float L = 15;
    for (float s : {-1.f, 1.f}) {
      float a = c.z + s * 2.7f, b = c.z + s * 5.2f;
      blk({c.x - L, y, std::min(a, b)}, {c.x + L, y + 4.4f, std::max(a, b)}, S(s > 0 ? 0xf2f2ee : 0xe4ecf0, M_PLAIN, .5f), fine);
    }
    blk({c.x - L, y + 3.6f, c.z - 2.7f}, {c.x + L, y + 4.4f, c.z + 2.7f}, S(0xf2f2ee, M_PLAIN, .5f), fine, SF_CONCRETE, 0);
    m.st = S(0x1f5fb0, M_PLAIN, .5f);
    m.bbox({c.x - L - .1f, y + 3.7f, c.z - 5.3f}, {c.x + L + .1f, y + 4.3f, c.z + 5.3f}, 4);
    panes({c.x - L, y, c.z + 5.2f}, {1, 0, 0}, {0, 0, 1}, L * 2, 8, 1, 2.8f, 1.7f, 1, 3, 610);
    board({c.x + L + .12f, y + 4.4f, c.z + 6}, {0, 0, -12}, {0, 2.2f, 0}, tTown[5], .4f);
    board({c.x - 6, y + 4.4f, c.z + 5.3f}, {12, 0, 0}, {0, 2.2f, 0}, tTown[5], .4f);
    for (float s : {-1.f, 1.f}) {
      m.st = S(0x2a2c30, M_METAL);
      m.box({c.x + s * 6, y + 5.4f, c.z + 5.2f}, {.05f, 1.1f, .05f});
    }
    if (!fine) return;
    for (float x : {-9.f, -4.f, 1.f, 6.f})
      for (float s : {-1.f, 1.f}) {
        m.st = S((int)x & 1 ? 0x2a6ad0 : 0xd03a3a, M_CLOTH, .9f);
        m.cyl({c.x + x, y + .3f, c.z + s * 2.2f}, {c.x + x, y + 2.8f, c.z + s * 2.2f}, .55f, .55f, 12);
      }
    m.st = S(0x2a6ad0, M_CLOTH, .9f);
    for (float x : {-13.5f, 12.f})
      for (float z = -2.5f; z < 2.6f; z += .32f) m.box({c.x + x, y + 2.5f, c.z + z}, {.02f, 1.1f, .14f});
    m.st = S(0x8a9092, M_METAL, .4f);
    m.box({c.x, y + .03f, c.z - 1.6f}, {L, .03f, .06f});
  }
  // Row of shops under one roof, facing +z, with an arcade in front.
  void stripMall(const Rect &t, vec3 c, float w, bool fine) {
    if (!t.has(c.x, c.z)) return;
    const float y = c.y, D = 18;
    MB m = mb();
    blk({c.x - w * .5f, y, c.z - D}, {c.x + w * .5f, y + 5.4f, c.z}, S(0xc8b498, M_STONE, .9f, 0, .5f), fine);
    m.st = S(0x8a4a38, M_PLAIN, .7f);
    m.bbox({c.x - w * .5f - .3f, y + 3.6f, c.z}, {c.x + w * .5f + .3f, y + 5.9f, c.z + 3.4f});
    if (fine) solidBox({c.x - w * .5f - .3f, y + 3.6f, c.z}, {c.x + w * .5f + .3f, y + 5.9f, c.z + 3.4f}, SF_CONCRETE, true);
    int n = 7;
    float bw = w / n;
    for (int i = 0; i < n; i++) {
      float x = c.x - w * .5f + i * bw;
      MB q = facade({x, y, c.z}, {1, 0, 0}, {0, 0, 1});
      q.st = S(0xffffff, M_WINDOW, .1f);
      q.quadUV({.5f, .4f, .04f}, {bw - 2.2f, .4f, .04f}, {bw - 2.2f, 3.1f, .04f}, {.5f, 3.1f, .04f}, {i * 31.f + 700, .4f, i * 31.f + 700 + bw - 2.7f, 3.1f});
      sign({x + bw * .08f, y + 3.9f, c.z + 3.44f}, {bw * .84f, 0, 0}, {0, bw * .84f * .16f, 0}, tTown[8 + i], .45f);
      if (fine) {
        q.st = S(0x3a4a50, M_METAL, .4f);
        q.bbox({bw - 1.7f, 0, 0}, {bw - .6f, 2.5f, .06f}, 16);
        m.st = S(0xd8ccb4, M_STONE, .85f, 0, 1);
        m.bbox({x - .25f, y, c.z + 2.7f}, {x + .25f, y + 3.6f, c.z + 3.2f}, 12);
        solidBox({x - .25f, y, c.z + 2.7f}, {x + .25f, y + 3.6f, c.z + 3.2f}, SF_CONCRETE, true);
        if (i % 2)
          prop(PR_TRASH, {x + 1.2f, y, c.z + 2.2f});
        else
          prop(PR_BENCH, {x + bw * .4f, y, c.z + 1.0f}, 0);
        m.st = S(0x9a9f9f, M_METAL, .5f);
        m.box({x + bw * .5f, y + 5.9f, c.z - 8}, {1.1f, .55f, .9f});
      }
    }
    if (fine) {
      m.st = S(0xb8b0a0, M_SIDEWALK, .9f);
      m.bbox({c.x - w * .5f, y, c.z}, {c.x + w * .5f, y + .14f, c.z + 3.6f}, 4);
      solidBox({c.x - w * .5f, y, c.z}, {c.x + w * .5f, y + .14f, c.z + 3.6f}, SF_CONCRETE);
      rail({{c.x - w * .5f, y + .15f, c.z + 3.6f}, {c.x + w * .5f, y + .15f, c.z + 3.6f}}, SF_CONCRETE, "Mall Curb");
      for (int i = 0; i < 3; i++) prop(PR_DUMPSTER, {c.x - w * .3f + i * w * .3f, y, c.z - D - 1.6f});
    }
  }
  // Two- and three-storey brick shops shoulder to shoulder. o: left end of the front, r: along the front, n: toward the street.
  void mainStreet(const Rect &t, vec3 o, vec3 r, vec3 n, float L, int seed, bool fine) {
    Rng g(seed);
    float s = 0;
    int k = 0;
    while (s < L - 5) {
      float w = std::min(L - s, g.r(8, 11.5f));
      int fl = 2 + g.i(2), sty = g.i(4);
      unsigned c = (const unsigned[]){0x8a4a38, 0xa8785a, 0x6a4a42, 0xb8a080}[sty];
      vec3 a = o + r * s, mid = a + r * (w * .5f) - n * 6;
      s += w;
      k++;
      if (!t.has(mid.x, mid.z)) {
        continue;
      }
      float h = 4.2f + (fl - 1) * 3.4f;
      vec3 p1 = a + r * (w - .02f), p2 = p1 - n * 15.f, p3 = a - n * 15.f;
      auto wallq = [&](vec3 u, vec3 v, Finish f) {
        MB m = mb();
        m.st = f;
        m.quad(u, v, v + vec3{0, h, 0}, u + vec3{0, h, 0});
      };
      Finish br = S(c, M_BRICK, .9f, 0, .6f);
      if (fine) {
        MB m = facade(a, r, n);
        m.st = br;
        m.quad({0, 4.2f, 0}, {w, 4.2f, 0}, {w, h, 0}, {0, h, 0});
        storefront(m, .2f, w - .4f, (seed + k * 5) % 21, 4.0f, 0xd8ccb0, g, g.chance(.15f));
      } else {
        wallq(a, p1, br);
        MB m = facade(a, r, n);
        decal(m, {.5f, 3.0f, .05f}, {w - 1, 0, 0}, {0, 1, 0}, tShop[shopArt((seed + k * 5) % 21)], .2f);
        m.st = S(0x24343a, M_METAL, .1f, 0, .8f);
        m.quad({.6f, .5f, .04f}, {w - .6f, .5f, .04f}, {w - .6f, 2.8f, .04f}, {.6f, 2.8f, .04f});
      }
      wallq(p1, p2, br);
      wallq(p2, p3, br);
      wallq(p3, a, br);
      panes(a + vec3{0, 4.2f, 0}, r, n, w, (int)(w / 2.6f), fl - 1, 1.15f, 1.8f, .85f, 3.4f, seed + k, fine ? 0xd8ccb0 : 0);
      panes(p2, r * -1.f, n * -1.f, w, 3, fl, 1.1f, 1.6f, 1, 3.4f, seed + k + 40);
      MB m = mb();
      m.st = S(0x55504a, M_ROOF, .95f);
      vec3 u{0, h, 0};
      m.quad(a + u, p1 + u, p2 + u, p3 + u);
      {
        MB q = facade(a, r, n);
        q.st = S(sty & 1 ? 0xc8bfa8 : c, M_STONE, .8f, 0, 1);
        q.bbox({0, h - .5f, -.2f}, {w, h + .55f, .3f});
      }
      if (fine) {
        vec3 lo{std::min({a.x, p1.x, p2.x, p3.x}), a.y - .3f, std::min({a.z, p1.z, p2.z, p3.z})},
            hi{std::max({a.x, p1.x, p2.x, p3.x}), a.y + h, std::max({a.z, p1.z, p2.z, p3.z})};
        solidBox(lo, hi, SF_BRICK);
        if (g.chance(.3f)) {
          vec3 q = mid + vec3{0, h, 0};
          waterTower(q, .8f);
        }
      }
    }
  }
  void church(const Rect &t, vec3 c, bool fine) {  // brown stone, a square tower with a green spire on the street side
    if (!t.has(c.x, c.z)) return;
    const float y = c.y;
    MB m = mb();
    const Finish br = S(0x7a5a46, M_STONE, .95f, 0, .6f), tr = S(0xb8a88c, M_STONE, .85f, 0, 1);
    blk({c.x - 26, y, c.z - 9}, {c.x + 8, y + 9, c.z + 9}, br, fine);
    roof2(m, c.x - 26, c.x + 8, c.z - 9, c.z + 9, y + 9, 9, true, .5f, S(0x3c4a4a, M_ROOF, .9f));
    m.st = br;
    m.quad({c.x + 8, y + 9, c.z + 9}, {c.x + 8, y + 9, c.z - 9}, {c.x + 8, y + 18, c.z}, {c.x + 8, y + 18, c.z});
    m.quad({c.x - 26, y + 9, c.z - 9}, {c.x - 26, y + 9, c.z + 9}, {c.x - 26, y + 18, c.z}, {c.x - 26, y + 18, c.z});
    blk({c.x + 4, y, c.z + 9}, {c.x + 11, y + 23, c.z + 16}, br, fine);
    m.st = tr;
    m.bbox({c.x + 3.7f, y + 22.4f, c.z + 8.7f}, {c.x + 11.3f, y + 23.2f, c.z + 16.3f});
    m.st = S(0x4f8a72, M_ROOF, .8f);
    lathe(m, {c.x + 7.5f, y + 23.2f, c.z + 12.5f}, {0, 1, 0}, {{4.6f, 0}, {.08f, 17}}, 8);
    m.st = S(0xd8b04a, M_METAL, .3f, 0, .9f);
    m.box({c.x + 7.5f, y + 41.2f, c.z + 12.5f}, {.07f, 1.2f, .07f});
    m.box({c.x + 7.5f, y + 41.6f, c.z + 12.5f}, {.07f, .07f, .55f});
    m.st = S(0x1c2226, M_PLAIN, .9f);
    for (float s : {-1.f, 1.f}) {
      m.box({c.x + 7.5f + s * 3.52f, y + 19, c.z + 12.5f}, {.02f, 2, 1});
      m.box({c.x + 7.5f, y + 19, c.z + 12.5f + s * 3.52f}, {1, 2, .02f});
    }
    for (int s = 0; s < 2; s++) {
      MB q = facade({s ? c.x + 6 : c.x - 25, y, c.z + (s ? -9.02f : 9.02f)}, {s ? -1.f : 1.f, 0, 0}, {0, 0, s ? -1.f : 1.f});
      for (int i = 0; i < 6; i++) {
        float x = 1.5f + i * 5;
        if (!s && i > 4) continue;
        q.st = tr;
        if (fine) q.bbox({x - .2f, 1.8f, 0}, {x + 1.9f, 7.2f, .06f}, 16);
        static const unsigned gc[] = {0x8a2a3a, 0x2a4a8a, 0x3a7a4a, 0xc89a2a};
        for (int j = 0; j < 4; j++) {
          q.st = S(gc[(i + j) & 3], M_GLOW, .3f, .06f);
          q.quad({x, 2 + j * 1.25f, .08f}, {x + 1.7f, 2 + j * 1.25f, .08f}, {x + 1.7f, 3.2f + j * 1.25f, .08f}, {x, 3.2f + j * 1.25f, .08f});
        }
      }
    }
    m.st = S(0x7a3a8a, M_GLOW, .3f, .1f);
    {
      MB q = facade({c.x + 8.05f, y + 10.5f, c.z}, {0, 0, -1}, {1, 0, 0});
      q.st = tr;
      q.cyl({0, 1.5f, 0}, {0, 1.5f, .1f}, 2.7f, 2.7f, fine ? 24 : 10);
      q.st = S(0x3a4aa0, M_GLOW, .3f, .08f);
      q.cyl({0, 1.5f, .1f}, {0, 1.5f, .14f}, 2.3f, 2.3f, fine ? 24 : 10);
    }
    if (!fine) return;
    for (float s : {-1.f, 1.f}) solid(SOL_WEDGE, {c.x - 9, 0, c.z + s * 4.5f}, {4.5f, 0, 17}, s > 0 ? -PI / 2 : PI / 2, y + 9, y + 9, y + 18, SF_WOOD);
    m.st = S(0x4a2c1c, M_WOOD, .7f);
    m.box({c.x + 8.05f, y + 2.2f, c.z}, {.08f, 1.7f, 1.4f});
    for (int i = 0; i < 5; i++) {
      m.st = tr;
      m.bbox({c.x + 8, y, c.z - 4}, {c.x + 8 + .36f * (5 - i), y + .16f * (i + 1), c.z + 4}, 4);
    }
    solid(SOL_WEDGE, {c.x + 8.9f, 0, c.z}, {.9f, 0, 4}, PI, y, y, y + .8f, SF_CONCRETE, true);
    for (float s : {-4.f, 4.f}) {
      ledge({c.x + 8, y, c.z + s - .25f}, {c.x + 10.2f, y + .95f, c.z + s + .25f}, br, SF_CONCRETE, "Church Steps", tr, false);
    }
    poleSign({c.x + 15, y, c.z - 7}, PI / 2, 2.8f, 1.5f, tTown[16], .9f, true);
  }
  void townTower(vec3 c, bool fine) {  // municipal water tower with the town's name
    MB m = mb();
    m.st = S(0xa8bcc0, M_PLAIN, .55f);
    const float h = 27, R0 = 8.2f;
    int s = fine ? 28 : 12;
    lathe(m, {c.x, c.y + h, c.z}, {0, 1, 0},
          {{.8f, -5.5f}, {4, -4.6f}, {7, -2.2f}, {R0, 0}, {R0, 0}, {R0, 8}, {R0, 8}, {6.5f, 10.4f}, {3.4f, 12}, {.1f, 12.7f}}, s);
    m.cyl({c.x, c.y, c.z}, {c.x, c.y + h - 5, c.z}, .85f, .85f, fine ? 12 : 5, false);
    m.st = S(0x8fa4a8, M_METAL, .5f);
    for (int i = 0; i < 6; i++) {
      float a = TAU * i / 6;
      vec3 d{cosf(a), 0, sinf(a)};
      vec3 b = c + d * 9.6f, u = c + d * (R0 - .2f) + vec3{0, h, 0};
      m.cyl(b, u, .42f, .36f, fine ? 8 : 4, false);
      if (fine) solid(SOL_CYL, b, {.45f, 0, .45f}, 0, c.y, c.y + h, c.y + h, SF_METAL, true);
      float a2 = TAU * (i + 1) / 6;
      vec3 d2{cosf(a2), 0, sinf(a2)};
      for (float k : {.33f, .66f}) {
        vec3 p = lerp(b, u, k), q = lerp(c + d2 * 9.6f, c + d2 * (R0 - .2f) + vec3{0, h, 0}, k);
        m.cyl(p, q, .12f, .12f, 5, false);
        if (fine) {
          vec3 q0 = lerp(c + d2 * 9.6f, c + d2 * (R0 - .2f) + vec3{0, h, 0}, k - .33f);
          m.cyl(p, q0, .04f, .04f, 4, false);
        }
      }
    }
    m.cyl({c.x, c.y + h - .1f, c.z}, {c.x, c.y + h + .1f, c.z}, R0 + 1, R0 + 1, s);
    for (int f = 0; f < 2; f++) {
      const int N = fine ? 14 : 6;
      float a0 = f ? PI : 0;
      m.st = S(0xffffff, M_SIGN, .7f);
      for (int i = 0; i < N; i++) {
        float u0 = (float)i / N, u1 = (i + 1.f) / N, w = 2.5f, a = a0 + w * .5f - w * u0, b = a0 + w * .5f - w * u1;
        vec4 uv = tTown[17];
        float R1 = R0 + .05f;
        m.quadUV({c.x + cosf(a) * R1, c.y + h + 1.6f, c.z + sinf(a) * R1}, {c.x + cosf(b) * R1, c.y + h + 1.6f, c.z + sinf(b) * R1},
                 {c.x + cosf(b) * R1, c.y + h + 6.4f, c.z + sinf(b) * R1}, {c.x + cosf(a) * R1, c.y + h + 6.4f, c.z + sinf(a) * R1},
                 {lerp(uv.x, uv.z, u0), uv.y, lerp(uv.x, uv.z, u1), uv.w});
      }
    }
    m.st = S(0xff3020, M_GLOW, .5f, .8f);
    m.ball({c.x, c.y + h + 13.1f, c.z}, {.3f, .3f, .3f}, 8, 6);
    if (fine) solid(SOL_CYL, c, {.85f, 0, .85f}, 0, c.y, c.y + h, c.y + h, SF_METAL);
  }
  void fireHouse(const Rect &t, vec3 c, bool fine) {
    if (!t.has(c.x, c.z)) return;
    const float y = c.y;
    MB m = mb();
    blk({c.x - 14, y, c.z - 16}, {c.x + 14, y + 8, c.z}, S(0x94382c, M_BRICK, .9f, 0, .6f), fine, SF_BRICK);
    m.st = S(0xd8ccb0, M_STONE, .8f, 0, 1);
    m.bbox({c.x - 14.3f, y + 7.6f, c.z - 16.3f}, {c.x + 14.3f, y + 8.6f, c.z + .3f});
    m.bbox({c.x - 14.1f, y + 4.6f, c.z}, {c.x + 14.1f, y + 4.9f, c.z + .15f});
    docks({c.x - 13, y, c.z}, {1, 0, 0}, {0, 0, 1}, 18, 3, 4.6f, 4.2f);
    panes({c.x - 13, y, c.z}, {1, 0, 0}, {0, 0, 1}, 26, 9, 1, 1.3f, 1.8f, 5.4f, 3, 640);
    sign({c.x - 8, y + 7.65f, c.z + .32f}, {16, 0, 0}, {0, .9f, 0}, tTown[18]);
    m.st = S(0xb0a898, M_SIDEWALK, .95f);
    m.quad({c.x - 14, y + .07f, c.z + 14}, {c.x + 14, y + .07f, c.z + 14}, {c.x + 14, y + .07f, c.z}, {c.x - 14, y + .07f, c.z});
    if (fine) {
      m.st = S(0xd8d8d2, M_METAL);
      m.cyl({c.x + 12, y, c.z + 5}, {c.x + 12, y + 11, c.z + 5}, .08f, .05f, 8, false);
      decal(m, {c.x + 12.05f, y + 10.8f, c.z + 5}, {0, -1.9f, 0}, {3.4f, 0, 0}, tStars);
      prop(PR_HYDRANT, {c.x - 13, y, c.z + 13});
    }
  }
  // A concrete skate park behind the fire house: a spine and two quarter pipes, a pyramid with a ledge and rails, a wall to ride and a gap between two decks.
  void skatePark(const Rect &t, vec3 c, bool fine) {
    if (!t.has(c.x, c.z)) return;
    const float y = c.y + .02f;
    MB m = mb();
    const Finish con = S(0xb4b0a6, M_SIDEWALK, .7f), smoothC = S(0xc2beb2, M_STONE, .6f), iron = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
    m.st = con;
    m.quad({c.x - 20, y, c.z + 15}, {c.x + 20, y, c.z + 15}, {c.x + 20, y, c.z - 15}, {c.x - 20, y, c.z - 15});
    if (!fine) {
      m.st = S(0xb08a5a, M_PLY, .5f);
      for (float s : {-1.f, 1.f}) m.bbox({c.x + s * 18.6f - 1.4f, y, c.z - 11}, {c.x + s * 18.6f + 1.4f, y + 1.9f, c.z + 6});
      return;
    }
    quarter(c.x + 16.6f, c.z - 2.5f, 0, 1.25f, 8.5f, 2.05f, 1.0f, "Firehouse Quarter", y);
    quarter(c.x - 16.6f, c.z - 2.5f, PI, 1.25f, 8.5f, 1.85f, 1.0f, "Tower Quarter", y);
    quarter(c.x - 1.3f, c.z - 9.5f, 0, 1.2f, 3.6f, 1.55f, .05f, "Palisade Spine", y);
    quarter(c.x + 1.3f, c.z - 9.5f, PI, 1.2f, 3.6f, 1.55f, .05f, "Palisade Spine", y);
    const float h = .95f, bx = 2.6f, cz = c.z + 1.6f;
    m.st = smoothC;
    for (int i = 0; i < 4; i++) {
      vec3 f = yawDir(i * PI / 2), r{-f.z, 0, f.x};
      vec3 o{c.x, y, cz};
      m.quad(o + f * (bx + 3) + r * -bx + vec3{0, .004f, 0}, o + f * bx + r * -bx + vec3{0, h, 0}, o + f * bx + r * bx + vec3{0, h, 0},
             o + f * (bx + 3) + r * bx + vec3{0, .004f, 0});
      m.quad(o + f * (bx + 3) + r * bx + vec3{0, .004f, 0}, o + f * bx + r * bx + vec3{0, h, 0}, o + r * (bx + 3) + f * bx + vec3{0, .004f, 0},
             o + r * (bx + 3) + f * bx + vec3{0, .004f, 0});
      solid(SOL_WEDGE, o + f * (bx + 1.5f), {1.5f, 0, bx}, i * PI / 2 + PI, y - .1f, y, y + h, SF_CONCRETE);
    }
    m.quad({c.x - bx, y + h, cz + bx}, {c.x + bx, y + h, cz + bx}, {c.x + bx, y + h, cz - bx}, {c.x - bx, y + h, cz - bx});
    solidBox({c.x - bx, y - .1f, cz - bx}, {c.x + bx, y + h, cz + bx}, SF_CONCRETE);
    ledge({c.x - bx, y + h, cz - bx + .15f}, {c.x + bx, y + h + .38f, cz - bx + .7f}, S(0x8a3a2c, M_BRICK, .8f, 0, .3f), SF_CONCRETE, "Pyramid Ledge", iron);
    std::vector<vec3> k{{c.x - bx - 2.6f, y + .62f, cz + 1.7f},
                        {c.x - bx + .2f, y + h + .45f, cz + 1.7f},
                        {c.x + bx - .2f, y + h + .45f, cz + 1.7f},
                        {c.x + bx + 2.6f, y + .62f, cz + 1.7f}};
    for (int i = 0; i < 3; i++) {
      pipeRail(k[i], k[i + 1], .036f, S(0xf2c21a, M_METAL, .35f), nullptr, 1.8f);
      rails.pop_back();
    }
    rail(k, SF_METAL, "Double Kink");
    for (float s : {-1.f, 1.f}) {
      float x = c.x + s * 9;
      slab({x - 2.2f, y, c.z + 9.5f}, {x + 2.2f, y + .3f, c.z + 12.5f}, smoothC, SF_CONCRETE);
      m.st = iron;
      for (float z : {c.z + 9.5f, c.z + 12.5f}) {
        m.bbox({x - 2.2f, y + .25f, z - .02f}, {x + 2.2f, y + .305f, z + .02f});
        rail({{x - 2.2f, y + .305f, z}, {x + 2.2f, y + .305f, z}}, SF_METAL, "Two Decks");
      }
    }
    kicker(c.x + 9.8f, c.z - 12.6f, PI, 1.2f, 1.2f, .6f, y);
    pipeRail({c.x + 6, y + .4f, c.z - 6}, {c.x + 12.5f, y + .4f, c.z - 6}, .034f, S(0xd8301f, M_METAL, .35f), "Firehouse Flat Bar", 3, true);
    m.st = S(0x9a968c, M_STONE, .8f, 0, 1);
    m.quad({c.x - 14, y, c.z - 13.6f}, {c.x - 5, y, c.z - 13.6f}, {c.x - 5, y + 2.4f, c.z - 14.7f}, {c.x - 14, y + 2.4f, c.z - 14.7f});
    m.bbox({c.x - 14, y, c.z - 15}, {c.x - 5, y + 2.4f, c.z - 14.7f});
    solid(SOL_WEDGE, {c.x - 9.5f, 0, c.z - 14.15f}, {.55f, 0, 4.5f}, -PI / 2, y - .1f, y, y + 2.4f, SF_CONCRETE);
    rail({{c.x - 14, y + 2.42f, c.z - 14.75f}, {c.x - 5, y + 2.42f, c.z - 14.75f}}, SF_CONCRETE, "Wallride Lip");
    const vec3 up = norm(vec3{0, 2.4f, -1.1f});
    for (int i = 0; i < 2; i++) decal(m, vec3{c.x - 13.2f + i * 4.2f, y + .25f, c.z - 13.68f}, {3.6f, 0, 0}, up * 1.5f, tTags[i * 3 + 2]);
    groundArt({c.x + 8, 0, c.z + 3}, {3.2f, 0, 0}, {0, 0, -3.2f}, tTags[4], y + .012f);
    fence({c.x - 20, y, c.z - 15.2f}, {c.x + 20, y, c.z - 15.2f}, 3);
    fence({c.x + 20, y, c.z - 15}, {c.x + 20, y, c.z + 15}, 3);
    couch(c.x - 12, c.z + 13.6f, PI);
    picnic(c.x + 1, c.z + 13.4f, 0);
    for (float s : {-1.f, 1.f}) prop(PR_LAMP, {c.x + s * 18, y - CURB, c.z + 14.6f}, -PI / 2);
    prop(PR_TRASH, {c.x - 4, y, c.z + 14}, 0);
  }
  // Ball field with a backstop, a court with hoops, and a concrete drainage bowl skaters have claimed.
  void ballPark(const Rect &t, Rect b, bool fine) {
    const float y = NJ_Y + CURB;
    grass(std::max(b.x0 + 3.4f, t.x0), std::min(b.x1 - 3.4f, t.x1), std::max(b.z0 + 3.4f, t.z0), std::min(b.z1 - 3.4f, t.z1), y + .03f, 0x5f8a34);
    MB m = mb();
    vec3 h{b.x0 + 14, y, b.z0 + 14};
    if (t.has(h.x + 20, h.z + 20)) {
      m.st = S(0xa8784a, M_ROOF, .95f);
      const int N = fine ? 20 : 8;
      for (int i = 0; i < N; i++) {
        float a = PI / 2 * i / N, c = PI / 2 * (i + 1) / N;
        m.quad(h + vec3{0, .05f, 0}, h + vec3{cosf(a) * 34, .05f, sinf(a) * 34}, h + vec3{cosf(c) * 34, .05f, sinf(c) * 34}, h + vec3{0, .05f, 0});
      }
      m.st = S(0x5f8a34, M_GRASS, .95f);
      m.quad(h + vec3{3, .06f, 3}, h + vec3{3, .06f, 25}, h + vec3{25, .06f, 25}, h + vec3{25, .06f, 3});
      if (fine) {
        m.st = S(0xf0ece2, M_PAINT, .8f);
        for (vec2 q : {vec2{0, 0}, vec2{27, 0}, vec2{27, 27}, vec2{0, 27}}) m.box(h + vec3{q.x, .07f, q.y}, {.25f, .03f, .25f});
        line(h.x, h.z, h.x + 60, h.z, .1f, 0xf0ece2, y + .07f);
        line(h.x, h.z, h.x, h.z + 60, .1f, 0xf0ece2, y + .07f);
        fence(h + vec3{-6, 0, 5}, h + vec3{-6, 0, -6}, 5);
        fence(h + vec3{-6, 0, -6}, h + vec3{5, 0, -6}, 5);
        for (int i = 0; i < 2; i++) {
          vec3 q = h + (i ? vec3{-4, 0, 16} : vec3{16, 0, -4});
          bench(q.x, q.z, i ? PI / 2 : 0, "Dugout Bench");
        }
      }
    }
    vec3 c{b.x1 - 26, y, b.z1 - 22};
    if (t.has(c.x, c.z)) {
      m.st = S(0x4a6a5a, M_ASPHALT, .9f);
      m.quad({c.x - 14, y + .045f, c.z + 8}, {c.x + 14, y + .045f, c.z + 8}, {c.x + 14, y + .045f, c.z - 8}, {c.x - 14, y + .045f, c.z - 8});
      if (fine) {
        for (float z : {-7.5f, 7.5f}) line(c.x - 13.5f, c.z + z, c.x + 13.5f, c.z + z, .08f, 0xf0ece2, y + .055f);
        for (float s : {-1.f, 1.f}) {
          line(c.x + s * 13.5f, c.z - 7.5f, c.x + s * 13.5f, c.z + 7.5f, .08f, 0xf0ece2, y + .055f);
          vec3 q{c.x + s * 13.2f, y, c.z};
          m.st = S(0x5a6266, M_METAL, .5f);
          m.cyl(q, q + vec3{0, 3.2f, 0}, .09f, .08f, 8, false);
          m.st = S(0xf0ece2, M_PLAIN, .6f);
          m.box(q + vec3{-s * .5f, 3.4f, 0}, {.03f, .5f, .85f});
          m.st = S(0xe8641c, M_METAL, .5f);
          for (int k = 0; k < 10; k++) {
            float a = TAU * k / 10, e = TAU * (k + 1) / 10;
            vec3 o = q + vec3{-s * .95f, 3.05f, 0};
            m.cyl(o + vec3{cosf(a) * .23f, 0, sinf(a) * .23f}, o + vec3{cosf(e) * .23f, 0, sinf(e) * .23f}, .014f, .014f, 5, false);
          }
          solid(SOL_CYL, q, {.09f, 0, .09f}, 0, y, y + 3.2f, y + 3.2f, SF_METAL, true);
        }
      }
    }
    // a street course beside the court: banks, a ledge, a flat bar and quarter pipes
    vec3 k{b.x0 + 44, y, b.z1 - 24};
    if (!t.has(k.x, k.z)) return;
    m.st = S(0xb0aa9e, M_SIDEWALK, .85f);
    m.quad({k.x - 34, y + .045f, k.z + 12}, {k.x + 34, y + .045f, k.z + 12}, {k.x + 34, y + .045f, k.z - 12}, {k.x - 34, y + .045f, k.z - 12});
    if (!fine) return;
    quarter(k.x - 29, k.z, PI, 2.1f, 9, 2.1f, 1.2f, "Heights Quarter", y + .045f);
    quarter(k.x + 29, k.z, 0, 2.1f, 9, 2.1f, 1.2f, "Heights Quarter", y + .045f);
    ledge({k.x - 12, y, k.z - 6}, {k.x - 4, y + .5f, k.z - 5}, S(0xa8a296, M_STONE, .8f, 0, .3f), SF_CONCRETE, "Heights Ledge",
          S(0x8c9296, M_METAL, .3f, 0, .9f));
    pipeRail({k.x + 4, y + .55f, k.z + 5}, {k.x + 12, y + .55f, k.z + 5}, .035f, S(0xd8481f, M_METAL, .3f, 0, .7f), "Heights Rail", 2.4f);
    kicker(k.x - 2.6f, k.z + 1, 0, 1.6f, 2.4f, .75f, y + .045f);
    m.st = S(0xb0aa9e, M_STONE, .8f);
    m.bbox({k.x - 1, y, k.z - 1.4f}, {k.x + 3, y + .795f, k.z + 3.4f}, 4);
    solidBox({k.x - 1, y, k.z - 1.4f}, {k.x + 3, y + .795f, k.z + 3.4f}, SF_CONCRETE);
    kicker(k.x + 4.6f, k.z + 1, PI, 1.6f, 2.4f, .75f, y + .045f);
  }
  void bodyShop(const Rect &t, Rect b, bool fine) {  // repair garages, a used car lot under bunting, junked cars behind
    const float y = NJ_Y + CURB;
    MB m = mb();
    if (t.has(b.x0 + 40, b.z0 + 24)) {
      blk({b.x0 + 8, y, b.z0 + 10}, {b.x0 + 62, y + 6.4f, b.z0 + 32}, S(0xb8a888, M_STONE, .95f, 0, .5f), fine);
      m.st = S(0x2a4a86, M_PLAIN, .6f);
      m.bbox({b.x0 + 7.9f, y + 5, b.z0 + 9.9f}, {b.x0 + 62.1f, y + 6.6f, b.z0 + 32.1f}, 4);
      docks({b.x0 + 9, y, b.z0 + 32}, {1, 0, 0}, {0, 0, 1}, 52, 7, 5, 4.2f, fine ? 3 : -1);
      sign({b.x0 + 16, y + 5.1f, b.z0 + 32.14f}, {34, 0, 0}, {0, 1.4f, 0}, tTown[19], .2f);
    }
    carPark(t, {b.x0 + 4, b.x0 + 80, b.z0 + 34, b.z1 - 4}, y, .3f, 19, fine, {b.z0 + 46, b.z0 + 60});
    carPark(t, {b.x1 - 78, b.x1 - 4, b.z0 + 4, b.z1 - 4}, y, .92f, 20, fine, {b.z0 + 60, b.z0 + 74, b.z0 + 88, b.z0 + 102});
    vec3 o{b.x1 - 40, y, b.z0 + 24};
    if (t.has(o.x, o.z)) {
      blk({o.x - 12, y, o.z - 8}, {o.x + 12, y + 3.8f, o.z + 4}, S(0xf0ece2, M_PLAIN, .6f), fine);
      m.st = S(0xd8301f, M_PLAIN, .5f);
      m.bbox({o.x - 12.5f, y + 3.4f, o.z - 8.5f}, {o.x + 12.5f, y + 4.0f, o.z + 5.5f});
      panes({o.x - 12, y, o.z + 4}, {1, 0, 0}, {0, 0, 1}, 24, 6, 1, 3.4f, 2.2f, .5f, 3, 680);
      board({o.x - 9, y + 4, o.z + 5.4f}, {18, 0, 0}, {0, 2.6f, 0}, tTown[20], .4f);
      if (fine)
        for (int i = 0; i < 4; i++) {
          pennants({b.x1 - 74, y + 5.5f, b.z0 + 53 + i * 14.f}, {b.x1 - 8, y + 5.5f, b.z0 + 53 + i * 14.f}, 1.4f, 60 + i);
          m.st = S(0xd8d8d2, M_METAL);
          for (float x : {b.x1 - 74, b.x1 - 8}) m.cyl({x, y, b.z0 + 53 + i * 14.f}, {x, y + 5.6f, b.z0 + 53 + i * 14.f}, .06f, .05f, 6, false);
        }
    }
  }
  // A flyover the highway department never finished: up, a broken edge, a gap, and a stump to land on.
  void overpass(const Rect &t, bool fine) {
    const float X = -1806, Y = NJ_Y, HW = 5;
    Way w({{X, Y + CURB, -508}, {X, Y + 3, -540}, {X, Y + 9, -588}, {X, Y + 11.2f, -606}, {X, Y + 13, -622}}),
        w2({{X, Y + 9.6f, -652}, {X, Y + 9, -664}, {X, Y + 4, -700}, {X, Y + CURB, -730}});
    const Finish c = S(0xb4ac9c, M_STONE, .9f, 0, 1), cp = S(0xc4bdae, M_STONE, .85f, 0, 1);
    int part = 0;
    for (const Way *q : {&w, &w2}) {
      part++;
      for (size_t i = 0; i + 1 < q->p.size(); i++) {
        vec3 a = q->p[i], b = q->p[i + 1], m_ = (a + b) * .5f;
        if (!t.has(m_.x, m_.z)) continue;
        MB m = mb();
        ribbon(*q, i, i + 1, -HW, HW, .01f, S(0x9a968c, M_SIDEWALK, .95f));
        m.st = c;
        bool fill = std::max(a.y, b.y) < Y + 9.2f;
        float d0 = fill ? a.y - Y : 1.1f, d1 = fill ? b.y - Y : 1.1f;
        for (float s : {-1.f, 1.f}) {
          vec3 u = a + vec3{s * HW, 0, 0}, v = b + vec3{s * HW, 0, 0};
          m.quad(u - vec3{0, d0, 0}, v - vec3{0, d1, 0}, v, u);
          wall(*q, i, i + 1, s * (HW - .15f), .3f, 0, .8f, c, cp);
          if (fine) {
            vec3 e{s * (HW - .15f), 0, 0};
            slope(a + e, b + e, .15f, 0, .8f, SF_CONCRETE, true);
            rail({a + e + vec3{0, .82f, 0}, b + e + vec3{0, .82f, 0}}, SF_CONCRETE, "Dead End Flyover");
          }
        }
        m.quad(a - vec3{HW, d0, 0}, a - vec3{-HW, d0, 0}, b - vec3{-HW, d1, 0}, b - vec3{HW, d1, 0});
        for (int e = 0; e < 2; e++) {
          vec3 z = e ? b : a;
          float d = e ? d1 : d0;
          m.quad(z - vec3{HW, d, 0}, z - vec3{-HW, d, 0}, z + vec3{HW, 0, 0}, z - vec3{HW, 0, 0});
        }
        if (fine) slope(a, b, HW, fill ? std::min(a.y, b.y) - Y + .5f : 1.1f, 0, SF_CONCRETE);
      }
      vec3 e = part == 1 ? q->p.back() : q->p[0];
      float s = part == 1 ? -1.f : 1.f;
      if (t.has(e.x, e.z)) {
        MB m = mb();
        for (float x : {-3.2f, 3.2f}) {
          blk({e.x + x - .7f, Y, e.z - s * 4.7f - .7f}, {e.x + x + .7f, e.y - 1.1f, e.z - s * 4.7f + .7f}, c, fine);
        }
        m.st = c;
        m.bbox({e.x - HW, e.y - 1.9f, e.z - s * 4.7f - .9f}, {e.x + HW, e.y - 1.1f, e.z - s * 4.7f + .9f});
        if (fine) {
          Rng r(12);
          m.st = S(0x6a3a24, M_METAL, .8f);
          for (int i = 0; i < 16; i++) {
            vec3 p{e.x + r.r(-HW + .3f, HW - .3f), e.y - r.r(.15f, .9f), e.z};
            m.cyl(p, p + vec3{r.r(-.2f, .2f), r.r(-.5f, .2f), s * r.r(.5f, 1.6f)}, .022f, .018f, 5, false);
          }
          if (part == 1)
            for (float x : {-3.f, 0.f, 3.f}) prop(PR_SAWHORSE, {e.x + x, Y + 3.1f, -541}, PI / 2);
        }
      }
    }
  }
  // The mud round the flyover: spoil heaps, pipes, a cabin and a digger nobody has started since the money ran out.
  void site(const Rect &t, bool fine) {
    const float y = NJ_Y + CURB;
    float a = std::max(t.x0, -1830.f), b = std::min(t.x1, -1784.f);
    MB m = mb();
    for (vec2 z : {vec2{-744, -607}, vec2{-593, -490}}) {
      float c = std::max(t.z0, z.x), d = std::min(t.z1, z.y);
      if (b > a && d > c) {
        m.st = S(0x8a6c48, M_ROOF, .95f);
        m.quad({a, y + .07f, d}, {b, y + .07f, d}, {b, y + .07f, c}, {a, y + .07f, c});
      }
    }
    Rng r(66);
    for (int i = 0; i < 7; i++) {
      vec3 p{i & 1 ? r.r(-1828, -1818) : r.r(-1795, -1788), y, -725 + i * 34.f};
      float h = r.r(1.4f, 3), w = h * 1.7f;
      if (fabsf(p.z + 600) < 10 || !t.has(p.x, p.z)) continue;
      m.st = S(rgb(0x94744c) * r.r(.8f, 1.1f), M_ROOF, .95f);
      lathe(m, p, {0, 1, 0}, {{w, 0}, {w * .72f, h * .45f}, {w * .3f, h * .9f}, {.05f, h}}, fine ? 14 : 6);
      if (fine)
        for (float s : {0.f, PI}) solid(SOL_WEDGE, p - yawDir(s) * (w * .42f), {w * .42f, 0, w * .5f}, s, y, y, y + h * .85f, SF_DIRT);
    }
    if (!fine) return;
    if (t.has(-1796, -668)) {
      m.st = S(0x9a968c, M_STONE, .9f);
      for (int i = 0; i < 6; i++) {
        float z = -668 + (i % 3) * 1.75f + (i / 3) * .87f, h = .85f + (i / 3) * 1.5f;
        lathe(m, {-1799, y + h, z}, {1, 0, 0}, {{.62f, 0}, {.85f, 0}, {.85f, 0}, {.85f, 5}, {.85f, 5}, {.62f, 5}, {.62f, 5}, {.62f, 0}}, 16);
      }
      solidBox({-1799, y, -668.9f}, {-1794, y + 1.7f, -663.6f}, SF_CONCRETE);
      digger({-1822, y, -655}, 1.1f);
    }
    if (t.has(-1822, -520)) {
      blk({-1828, y, -526}, {-1822, y + 2.7f, -514}, S(0x3a6a9a, M_CORRUGATE, .7f), true, SF_METAL);
      panes({-1822, y, -514}, {0, 0, -1}, {1, 0, 0}, 12, 3, 1, 1.4f, 1, 1.1f, 3, 90);
    }
    for (float z = -738; z < -495; z += 16)
      if (t.has(-1783, z) && fabsf(z + 600) > 12) fence({-1783, y, z}, {-1783, y, z + 14.5f}, 2);
  }
  // Terrace on the cliff edge with the whole of Midtown in front of it.
  void lookout(const Rect &t, bool fine) {
    const vec3 c{-1392, NJ_Y + CURB, -560};
    if (!t.has(c.x, c.z)) return;
    MB m = mb();
    m.st = S(0xb8a890, M_PAVER, .9f);
    m.quad({c.x - 19, c.y + .045f, c.z + 26}, {c.x + 5.9f, c.y + .045f, c.z + 26}, {c.x + 5.9f, c.y + .045f, c.z - 26}, {c.x - 19, c.y + .045f, c.z - 26});
    const Finish st = S(0x9a8e7a, M_STONE, .9f, 0, .7f), cp = S(0xc4b8a0, M_STONE, .8f, 0, 1);
    m.st = st;
    m.cyl({c.x - 9, c.y, c.z}, {c.x - 9, c.y + .55f, c.z}, 3.2f, 3.2f, fine ? 28 : 10);
    m.st = cp;
    m.bbox({c.x - 10.4f, c.y + .55f, c.z - 1.4f}, {c.x - 7.6f, c.y + 1.5f, c.z + 1.4f}, 4);
    lathe(m, {c.x - 9, c.y + 1.5f, c.z}, {0, 1, 0}, {{1.3f, 0}, {.9f, 9.5f}, {.9f, 9.5f}, {.03f, 11}}, 4);
    m.st = S(0x6a5a34, M_METAL, .4f, 0, .7f);
    m.bbox({c.x - 7.6f, c.y + .7f, c.z - .9f}, {c.x - 7.54f, c.y + 1.35f, c.z + .9f});
    m.st = S(0xd8d8d2, M_METAL, .5f);
    for (float s : {-1.f, 1.f}) {
      vec3 q{c.x - 4, c.y, c.z + s * 14};
      m.cyl(q, q + vec3{0, 13, 0}, .1f, .06f, 8, false);
      decal(m, q + vec3{0, 12.8f, .05f}, {0, -2.4f, 0}, {4.4f, 0, 0}, tStars);
    }
    if (!fine) return;
    solid(SOL_CYL, {c.x - 9, 0, c.z}, {3.2f, 0, 3.2f}, 0, c.y - .2f, c.y + .55f, c.y + .55f, SF_CONCRETE);
    solid(SOL_CYL, {c.x - 9, 0, c.z}, {.9f, 0, .9f}, 0, c.y, c.y + 4.6f, c.y + 4.6f, SF_CONCRETE);
    {
      std::vector<vec3> rg;
      for (int i = 0; i < 28; i++) {
        float a = TAU * i / 28;
        rg.push_back({c.x - 9 + cosf(a) * 3.2f, c.y + .57f, c.z + sinf(a) * 3.2f});
      }
      rail(rg, SF_CONCRETE, "Monument Ring", true);
    }
    for (int i = 0; i < 6; i++) {
      float z = c.z - 20 + i * 8;
      vec3 p{c.x + 3.4f, c.y, z};
      if (i == 4) {
        prop(PR_BENCH, {c.x - 1.6f, c.y, z + 4}, PI / 2);
        continue;
      }
      m.st = S(0x3a6a8a, M_METAL, .4f, 0, .5f);
      m.cyl(p, p + vec3{0, 1.15f, 0}, .11f, .08f, 10, false);
      m.X = mAt(p + vec3{0, 1.4f, 0}, 0);
      m.ball({0, 0, 0}, {.32f, .2f, .22f}, 14, 10);
      for (float s : {-.09f, .09f}) m.cyl({.2f, .03f, s}, {.38f, .04f, s}, .06f, .07f, 10);
      m.X = mat4();
      solid(SOL_CYL, p, {.2f, 0, .2f}, 0, p.y, p.y + 1.6f, p.y + 1.6f, SF_METAL, true);
      prop(PR_BENCH, {c.x - 1.6f, c.y, z + 4}, PI / 2);
    }
    Rng fr(5);
    for (float s : {-1.f, 1.f}) {
      ledge({c.x - 16, c.y, c.z + s * 22 - .6f}, {c.x - 4, c.y + .6f, c.z + s * 22 + .6f}, st, SF_CONCRETE, "Lookout Planter", cp, false);
      foliage(m, {c.x - 10, c.y + .85f, c.z + s * 22}, {5.6f, .3f, .45f}, 90, fr, .22f, .2f);
    }
    prop(PR_HOTDOG, {c.x - 15, c.y, c.z + 13}, PI);
    poleSign({c.x - 17.5f, c.y, c.z - 13}, PI, 3.6f, 1.8f, tTown[21], 1.2f, true);
  }
  void greenGantry(const Rect &t, bool fine) {
    const float X = -1772, Y = NJ_Y;
    if (!t.has(X, BR_Z)) return;
    if (fine)
      gantry(X, Y, BR_Z - 9.5f, BR_Z + 9.5f, {{{BR_Z - 4.4f, 7.6f}, tGreen[9]}}, {{{BR_Z + 4.4f, 7.6f}, tGreen[0]}});
    else {
      MB m = mb();
      m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
      m.bbox({X - .5f, Y + 6, BR_Z - 9.5f}, {X + .5f, Y + 7.5f, BR_Z + 9.5f});
      for (float z : {-9.5f, 9.5f}) m.bbox({X - .4f, Y, BR_Z + z - .15f}, {X + .4f, Y + 7, BR_Z + z + .15f});
      m.st = S(0x0c5a3a, M_PLAIN, .6f);
      m.bbox({X + .6f, Y + 5.4f, BR_Z - 8.2f}, {X + .7f, Y + 8.1f, BR_Z - .6f});
    }
  }

  // ---- everything on one tile of the Jersey side ----
  void jersey(const Rect &t, bool fine) {
    const float Y = NJ_Y, HW = NJ_HW, xe = NjLand::CX0, ZN = NJ_ST[0] - HW, ZS = NJ_ST[9] + HW;
    bank(t, fine);
    lowBank(t, fine);
    noiseWall(t, fine);
    if (t.x0 >= xe) return;
    const float px1 = std::min(t.x1, xe);
    MB m = mb();
    const Finish pave = S(0xb0a99c, M_SIDEWALK, .92f);
    // open country north and south of the town, and round the quarry
    auto land = [&](float a, float b, float c, float d) { grass(std::max(a, t.x0), std::min(b, px1), std::max(c, t.z0), std::min(d, t.z1), Y); };
    land(-1960, xe, -1500, ZN);
    if (t.z1 > ZS) {
      land(-1960, xe, ZS, PIT_Z0);
      land(-1960, PIT_X0, PIT_Z0, PIT_Z1);
      land(PIT_X1, xe, PIT_Z0, PIT_Z1);
      land(-1960, xe, PIT_Z1, 1200);
      quarry(t, fine);
      m.st = S(0x9a7448, M_ROOF, .95f);
      if (t.has(-1790, 425)) {
        m.quad({-1806, Y + .02f, 453}, {-1794, Y + .02f, 453}, {-1735, Y + .02f, 412}, {-1747, Y + .02f, 405});
        m.quad({-1747, Y + .02f, 405}, {-1735, Y + .02f, 412}, {-1733.5f, Y + .02f, 400}, {-1746.5f, Y + .02f, 400});
      }
    }
    woods(t, -1960, -1392, -1500, ZN - 5, Y, 12, fine);
    woods(t, -1960, -1392, 775, 1200, Y, 12, fine);
    woods(t, -1560, -1392, ZS + 8, 775, Y, 11, fine);
    woods(t, -1960, -1826, ZS + 8, 775, Y, 11, fine);
    if (fine && t.meets(-1960, -1392, ZS, PIT_Z1 + 4)) {
      auto pf = [&](vec3 a, vec3 b) {
        vec3 d = norm(b - a);
        float L = len(b - a);
        for (float s = 0; s < L; s += 24) {
          vec3 p = a + d * s, q = a + d * std::min(L, s + 24);
          vec3 c = (p + q) * .5f;
          if (t.has(c.x, c.z)) {
            fence(p, q, 1.8f);
          }
        }
      };
      pf({PIT_X0 + 24, Y, PIT_Z0 - 2}, {PIT_X1 + 2, Y, PIT_Z0 - 2});
      pf({PIT_X1 + 2, Y, PIT_Z0 - 2}, {PIT_X1 + 2, Y, PIT_Z1 + 2});
    }
    // the street grid
    std::vector<float> avs(NJ_AV, NJ_AV + 3), sts(NJ_ST, NJ_ST + 10);
    for (int i = 0; i < 3; i++) street_(t, {NJ_AV[i], Y, ZN}, {NJ_AV[i], Y, ZS}, HW, sts, fine);
    for (int k = 0; k < 10; k++) {
      for (int i = 0; i < 2; i++) {
        bool toll = k == 2 && i == 0;
        street_(t, {NJ_AV[i + 1] + HW, Y, NJ_ST[k]}, {NJ_AV[i] - HW, Y, NJ_ST[k]}, toll ? TOLL_HW : HW, {NJ_AV[i], NJ_AV[i + 1]}, fine);
      }
    }
    street_(t, {-1960, Y, BR_Z}, {NJ_AV[2] - HW, Y, BR_Z}, 8, {NJ_AV[2]}, fine);
    street_(t, {NJ_AV[0] + HW, Y, BR_Z}, {BR_X2 + 1, Y, BR_Z}, BR_HW, {}, false);
    street_(t, {NJ_AV[0] + HW, Y, NJ_ST[8]}, {xe, Y, NJ_ST[8]}, HW, {}, false);
    street_(t, {NJ_AV[0] + HW, Y, NJ_ST[4]}, {xe, Y, NJ_ST[4]}, 5, {}, false);
    for (int i = 0; i < 3; i++)
      for (int k = 0; k < 10; k++) {
        vec3 n{NJ_AV[i], Y, NJ_ST[k]};
        if (!t.has(n.x, n.z) || !fine) continue;
        bool sig = (i == 0 && (k == 2 || k == 8)) || (i == 1 && k == 2) || (i == 2 && (k == 2 || k == 5));
        if (sig) {
          float e = k != 2 ? HW + 5 : i == 0 ? 19 : i == 1 ? TOLL_HW : HW + 5, w = k == 2 && i == 0 ? TOLL_HW : k == 2 && i == 2 ? 8 : HW;
          prop(PR_SIGNAL, {n.x + HW + .8f, Y, n.z + e + .8f}, PI);
          prop(PR_SIGNAL, {n.x - HW - .8f, Y, n.z - w - .8f}, 0);
        } else {
          for (float s : {-1.f, 1.f}) {
            vec3 q{n.x + s * (HW + 1.2f), Y + CURB, n.z - s * (HW + 5)};
            if (i == 0 && s > 0 && q.x > NJ_AV[0]) continue;
            m.st = S(0x9aa0a2, M_METAL, .5f);
            m.cyl(q, q + vec3{0, 2.6f, 0}, .035f, .035f, 6);
            decal(m, q + vec3{-.38f * -s, 1.85f, s * .05f}, {-s * .76f, 0, 0}, {0, .76f, 0}, tStop);
            solid(SOL_CYL, q, {.05f, 0, .05f}, 0, q.y, q.y + 2.6f, q.y + 2.6f, SF_METAL, true);
          }
        }
      }
    // blocks
    struct Bk {
      int c, k;
      Rect r;
    };
    std::vector<Bk> bk;
    for (int k = 0; k < 9; k++) {
      float a = NJ_ST[k] + HW, b = NJ_ST[k + 1] - HW;
      bk.push_back({0, k, {NJ_AV[1] + HW, NJ_AV[0] - HW, k == 2 ? BR_Z + TOLL_HW : a, k == 1 ? BR_Z - TOLL_HW : b}});
      bk.push_back({1, k, {NJ_AV[2] + HW, NJ_AV[1] - HW, a, b}});
      bk.push_back({2,
                    k,
                    {-1960, NJ_AV[2] - HW,
                     k == 0   ? ZN
                     : k == 2 ? BR_Z + 8
                     : k == 1 ? NJ_ST[1]
                              : NJ_ST[k],
                     k == 1   ? BR_Z - 8
                     : k == 8 ? ZS
                              : NJ_ST[k + 1]}});
      bk.push_back({3,
                    k,
                    {NJ_AV[0] + HW, xe,
                     k == 0   ? ZN
                     : k == 2 ? BR_Z + BR_HW
                     : k == 4 ? NJ_ST[4] + 5
                     : k == 8 ? NJ_ST[8] + HW
                              : NJ_ST[k],
                     k == 1   ? BR_Z - BR_HW
                     : k == 3 ? NJ_ST[4] - 5
                     : k == 7 ? NJ_ST[8] - HW
                     : k == 8 ? ZS
                              : NJ_ST[k + 1]}});
    }
    for (auto &q : bk) {
      const Rect &b = q.r;
      if (!t.meets(b.x0 - 3, b.x1 + 3, b.z0 - 3, b.z1 + 3)) continue;
      const float y = Y + CURB;
      int id = q.c * 10 + q.k;
      const bool lotted = id == 2 || id == 11 || id == 12 || id == 17 || id == 18;
      Rect bed{b.x0 + 3.4f, b.x1 - 3.4f, b.z0 + 3.4f, b.z1 - 3.4f};
      if (q.c == 2) bed = {b.x0, b.x1 - 3.4f, b.z0 + (q.k == 0 || q.k == 2 ? 3.4f : 0), b.z1 - (q.k == 1 || q.k == 8 ? 3.4f : 0)};
      if (q.c == 3) bed = {b.x0 + 4.4f, b.x1, b.z0 + 1, b.z1 - 1};
      slabIn(t, b.x0, b.x1, b.z0, b.z1, Y, pave, fine, &bed, lotted ? S(0x48484a, M_ASPHALT, .95f) : S(q.k & 1 ? 0x62723e : 0x64763e, M_GRASS, .95f));
      vec3 c{(b.x0 + b.x1) * .5f, y, (b.z0 + b.z1) * .5f};
      switch (id) {
        case 1:
          motel(t, {b.x0 + 40, y, b.z0 + 24}, fine);
          homes(t, {b.x0, b.x0 + 76, b.z0 + 62, b.z1}, id, fine, 4 | 8);
          homes(t, {b.x0 + 78, b.x1, b.z0, b.z0 + 42}, id + 50, fine, 1);
          gasStation(t, {b.x1 - 25, y, b.z1 - 21}, fine);
          break;
        case 2:
          carPark(t, {b.x0 + 4, b.x1 - 4, b.z0 + 4, b.z1 - 50}, y, .35f, 7, fine, {b.z0 + 40, b.z0 + 54});
          diner(t, {b.x1 - 30, y, b.z0 + 22}, fine);
          carWash(t, {b.x0 + 26, y, b.z0 + 16}, fine);
          homes(t, {b.x0, b.x1, b.z1 - 45, b.z1}, id, fine, 2);
          break;
        case 5:
          church(t, {b.x1 - 24, y, b.z0 + 32}, fine);
          homes(t, {b.x0, b.x1, b.z0 + 60, b.z1}, id, fine, 2 | 4 | 8);
          homes(t, {b.x0, b.x0 + 62, b.z0, b.z0 + 60}, id + 50, fine, 1);
          break;
        case 7:
          ballPark(t, b, fine);
          break;
        case 11:
          carPark(t, {b.x0 + 4, b.x1 - 4, b.z0 + 28, b.z1 - 4}, y, .42f, 11, fine, {b.z0 + 44, b.z0 + 56, b.z0 + 74, b.z0 + 86, b.z0 + 104, b.z0 + 116});
          stripMall(t, {c.x, y, b.z0 + 24}, 126, fine);
          if (t.has(b.x1 - 12, b.z1 - 10)) poleSign({b.x1 - 12, y, b.z1 - 10}, 0, 6, 7, tTown[22], 6, fine);
          if (fine) {
            for (float x = b.x0 + 24; x < b.x1; x += 38)
              for (float z : {b.z0 + 65, b.z0 + 95})
                if (t.has(x, z)) prop(PR_LAMP, {x, Y, z}, PI / 2);
            if (t.has(c.x + 30, b.z0 + 95)) kicker(c.x + 30, b.z0 + 95, PI / 2, 2.6f, 1.8f, 1.2f, y + .03f);
          }
          break;
        case 12:
          mainStreet(t, {b.x0 + 3.4f, y, b.z0 + 5}, {0, 0, 1}, {-1, 0, 0}, b.z1 - b.z0 - 10, 21, fine);
          mainStreet(t, {b.x1 - 3.4f, y, b.z1 - 5}, {0, 0, -1}, {1, 0, 0}, b.z1 - b.z0 - 10, 33, fine);
          mainStreet(t, {b.x0 + 24, y, b.z1 - 3.4f}, {1, 0, 0}, {0, 0, 1}, b.x1 - b.x0 - 48, 47, fine);
          carPark(t, {b.x0 + 24, b.x1 - 24, b.z0 + 4, b.z1 - 24}, y, .5f, 12, fine, {b.z0 + 20, b.z0 + 34, b.z0 + 58, b.z0 + 72});
          break;
        case 14:
          if (t.has(b.x0 + 34, b.z0 + 40)) townTower({b.x0 + 34, y, b.z0 + 40}, fine);
          fireHouse(t, {b.x1 - 30, y, b.z1 - 20}, fine);
          skatePark(t, {b.x1 - 21.6f, y, b.z0 + 79}, fine);
          homes(t, {b.x0 + 66, b.x1, b.z0, b.z0 + 60}, id, fine, 1);
          homes(t, {b.x0, b.x1 - 62, b.z0 + 80, b.z1}, id + 50, fine, 2);
          break;
        case 17:
          bodyShop(t, b, fine);
          break;
        case 18:
          carPark(t, {b.x0 + 4, b.x1 - 4, b.z0 + 60, b.z0 + 84}, y, .4f, 18, fine, {b.z0 + 66, b.z0 + 78});
          for (int s = 0; s < 2; s++) {
            float z0 = s ? b.z0 + 90 : b.z0 + 8, z1 = z0 + 48;
            vec3 mid{c.x, y, (z0 + z1) * .5f};
            if (t.has(mid.x, mid.z)) {
              shed(b.x0 + 12, b.x1 - 12, z0, z1, y, 9.5f, s ? 0x7a8a8c : 0xb0a088, 0x4a4a48, fine, true);
              docks({s ? b.x1 - 14 : b.x0 + 14, y, s ? z0 : z1}, {s ? -1.f : 1.f, 0, 0}, {0, 0, s ? -1.f : 1.f}, b.x1 - b.x0 - 28, 10, 4.4f, 4.2f,
                    fine ? 2 : -1);
              say(32 + s, {b.x0 + 30, y + 6.4f, z1 + .1f}, {18, 0, 0}, 3);
              billboard({c.x, y + 9.5f, mid.z}, 16, 7, s ? PI / 2 : -PI / 2, 3 + s, 2.4f);
            }
          }
          homes(t, {b.x0, b.x1, b.z1 - 42, b.z1}, id, fine, 2);
          break;
        default:
          if (q.c == 2) {
            homes(t, {b.x0, b.x1, b.z0, b.z1}, id, fine, 8);
            if (q.k != 2 && q.k != 3)
              homes(t, {-1960, -1826, b.z0, b.z1}, id + 50, fine, 8);
            else {
              woods(t, -1960, -1834, b.z0 + 2, b.z1 - 2, y, 11, fine);
              site(t, fine);
            }
          } else if (q.c == 3) {
            for (float z = b.z0 + 6; z < b.z1 - 4; z += fine ? 10.f : 15.f) {
              Rng r((int)(z * 13));
              float gx = -1392 - r.r(0, 12);
              if (t.has(gx, z) && fabsf(z + 560) > 30) grove(gx, y, z, r.r(6, 9.5f), fall(r), (int)(z * 3) & 1023, fine);
            }
          } else
            homes(t, b, id, fine);
      }
    }
    tollPlaza(t, fine);
    overpass(t, fine);
    lookout(t, fine);
    greenGantry(t, fine);
    // railing along the brink, with one gap where Duer Place runs out over the edge
    if (px1 > -1400) {
      std::vector<vec3> p;
      auto put = [&]() {
        if (p.size() > 1) {
          Way w(p);
          if (fine) {
            MB q = mb();
            for (size_t i = 0; i + 1 < p.size(); i++) {
              q.st = S(0x2c3a34, M_METAL, .5f, 0, .3f);
              strut(q, p[i] + vec3{0, 1.05f, 0}, p[i + 1] + vec3{0, 1.05f, 0}, .08f, .06f);
              strut(q, p[i] + vec3{0, .25f, 0}, p[i + 1] + vec3{0, .25f, 0}, .04f, .05f);
              for (int k = 0; k < 6; k++) q.box(lerp(p[i], p[i + 1], k / 6.f) + vec3{0, .54f, 0}, {.018f, .52f, .018f}, 12);
              slope(p[i], p[i + 1], .06f, .2f, 1.06f, SF_METAL, true);
            }
            std::vector<vec3> e;
            for (vec3 v : p) e.push_back(v + vec3{0, 1.09f, 0});
            rail(e, SF_METAL, "Palisade Railing");
          } else {
            MB q = mb();
            q.st = S(0x2c3a34, M_METAL, .5f);
            for (size_t i = 0; i + 1 < p.size(); i++)
              q.quad(p[i] + vec3{0, .8f, 0}, p[i + 1] + vec3{0, .8f, 0}, p[i + 1] + vec3{0, 1.05f, 0}, p[i] + vec3{0, 1.05f, 0});
          }
        }
        p.clear();
      };
      const float st = fine ? 2.5f : 15.f;
      for (float z = t.z0; z <= t.z1 + .01f; z += st) {
        bool gap = fabsf(z - BR_Z) < 17 || fabsf(z - NJ_ST[4]) < 5.5f || (z > 188 && z < 212) || z < ZN || z > ZS;
        if (gap) {
          put();
          continue;
        }
        p.push_back({std::min(brink(z) - .8f, -1377.f), Y, z});
      }
      put();
    }
    if (t.has(-1384, NJ_ST[4])) {
      float bx = brink(NJ_ST[4]);
      MB q = mb();
      vec3 a{bx - 15, Y + .02f, NJ_ST[4]}, b{bx + .6f, Y + 3.4f, NJ_ST[4]};
      Way w({a, b});
      ribbon(w, 0, 1, -4, 4, .02f, S(0xc49a62, M_PLY, .6f));
      q.st = S(0x8d6a40, M_WOOD, .8f);
      for (float s : {-4.f, 4.f}) q.quad({a.x, Y, a.z + s}, {b.x, Y, b.z + s}, {b.x, b.y, b.z + s}, {a.x, a.y, a.z + s});
      q.quad({b.x, Y - 2, b.z + 4}, {b.x, Y - 2, b.z - 4}, {b.x, b.y, b.z - 4}, {b.x, b.y, b.z + 4});
      for (int k = 0; k < 7; k++) {
        q.st = S(k & 1 ? 0xf2efe8 : 0xd8301f, M_PLAIN, .6f);
        q.quad({b.x - .5f, b.y + .02f - .11f, b.z - 4 + (k + 1) * 8 / 7.f}, {b.x, b.y + .03f, b.z - 4 + (k + 1) * 8 / 7.f},
               {b.x, b.y + .03f, b.z - 4 + k * 8 / 7.f}, {b.x - .5f, b.y + .02f - .11f, b.z - 4 + k * 8 / 7.f});
      }
      if (fine) {
        slope(a, b, 4, 2, .02f, SF_WOOD);
        for (float s : {-5.5f, 5.5f}) {
          prop(PR_SAWHORSE, {-1405, Y, NJ_ST[4] + s}, 0);
          prop(PR_CONE, {a.x, Y, a.z + s * .9f});
        }
      }
    }
    if (!fine) return;
    for (int i = 0; i < 3; i++) {
      poleLine(t, {NJ_AV[i] - HW - .7f, Y + CURB, ZN + 6}, {NJ_AV[i] - HW - .7f, Y + CURB, ZS - 6}, 0, i * 50, sts);
    }
    for (int k = 0; k < 10; k++)
      for (int i = 0; i < 2; i++) {
        float a = NJ_AV[i + 1] + HW + 12, b = NJ_AV[i] - HW - 12, hw = k == 2 && i == 0 ? TOLL_HW : HW;
        Rng r(k * 7 + i);
        for (float x = a; x < b; x += 14) {
          float z = NJ_ST[k] + hw + 1.3f;
          if (t.has(x, z)) {
            if ((int)((x - a) / 14) % 3 == 0)
              prop(PR_LAMP, {x, Y, z - .7f}, -PI / 2);
            else if (hw < 10)
              grove(x, Y + CURB, z, r.r(5.5f, 8), fall(r), (int)(x + z) & 1023, true);
          }
          z = NJ_ST[k] - hw - 1.3f;
          if (t.has(x + 7, z)) {
            if (r.chance(.2f))
              prop(PR_HYDRANT, {x + 7, Y + CURB, z + .4f});
            else if (hw < 10)
              grove(x + 7, Y + CURB, z, r.r(5.5f, 8), fall(r), (int)(x - z) & 1023, true);
          }
        }
      }
    for (float z = ZN + 20; z < ZS; z += 36)
      if (t.has(-1408, z) && fabsf(z - BR_Z) > 14 && fabsf(z - NJ_ST[8]) > 9 && fabsf(z - NJ_ST[4]) > 9) {
        prop(PR_LAMP, {NJ_AV[0] + HW + .5f, Y, z}, PI);
        prop(PR_BENCH, {-1389, Y + CURB, z + 12}, PI / 2);
      }
  }
  void jerseyNear(float x0, float x1, float z0, float z1) { jersey({x0, x1, z0, z1}, true); }
  void jerseyFar(float x0, float x1, float z0, float z1) { jersey({x0, x1, z0, z1}, false); }
  // ---- the low bank of the Jersey side: piers, marina, works, export terminal; and what can be seen beyond ----
  void sailBoat(vec3 p, float yaw, float L, int seed, bool fine) {
    Rng r(seed);
    MB m = mb();
    m.X = mAt(p, yaw);
    static const unsigned hc[] = {0xf2f0ea, 0x1f3a5c, 0xf2f0ea, 0x7a1f1c, 0xe4ddc8};
    const float B = L * .3f;
    unsigned hc_ = hc[r.i(5)];
    if (!fine) {
      m.st = S(hc_, M_CARPAINT, .35f);
      m.quad({0, -1, B * .4f}, {L * .6f, -1, B * .5f}, {L, -.6f, 0}, {L, -.6f, 0});
      m.quad({L * .6f, -1, -B * .5f}, {0, -1, -B * .4f}, {L, -.6f, 0}, {L, -.6f, 0});
      m.quad({0, -2.3f, B * .4f}, {L * .6f, -2.3f, B * .45f}, {L * .6f, -1, B * .5f}, {0, -1, B * .4f});
      m.quad({L * .6f, -2.3f, -B * .45f}, {0, -2.3f, -B * .4f}, {0, -1, -B * .4f}, {L * .6f, -1, -B * .5f});
      m.st = S(0xf0eee6, M_PLAIN, .45f);
      if (r.chance(.6f)) {
        m.st = S(0xd8dcdc, M_METAL, .3f, 0, .8f);
        strip(m, {L * .55f, -1, 0}, {L * .55f, L * 1.15f, 0}, {0, 0, 1}, .1f);
      } else
        m.box({L * .5f, -.2f, 0}, {L * .2f, .8f, B * .3f}, 4);
      return;
    }
    hull(m, L, B, -1.1f, 1.2f, S(hc_, M_CARPAINT, .35f), 0x3a1a18, 10, .45f, .5f, .75f);
    m.st = S(0xc8b48c, M_WOOD, .7f);
    deckTop(m, L, B, -1.12f, .45f, .75f, .5f, 8);
    m.st = S(0xf0eee6, M_PLAIN, .45f);
    if (r.chance(.6f)) {
      m.roundBox({L * .45f, -.85f, 0}, {L * .2f, .35f, B * .3f}, .15f);
      m.st = S(0xd8dcdc, M_METAL, .3f, 0, .8f);
      m.cyl({L * .55f, -1, 0}, {L * .55f, L * 1.15f, 0}, .06f, .04f, 7, false);
      m.cyl({L * .55f, .3f, 0}, {L * .12f, .4f, 0}, .05f, .05f, 5, false);
      m.st = S(0x2a4a7a, M_CLOTH, .8f);
      m.cyl({L * .53f, .42f, 0}, {L * .14f, .5f, 0}, .14f, .11f, 7);
      wire({xform(m.X, {L * .55f, L * 1.15f, 0}), xform(m.X, {L * .98f, -.6f, 0})}, .012f, 0x9aa0a2);
    } else {
      m.roundBox({L * .5f, -.5f, 0}, {L * .24f, .65f, B * .34f}, .2f);
      m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
      m.bbox({L * .3f, -.35f, -B * .35f}, {L * .72f, .0f, B * .35f}, 12);
      m.st = S(0xf0eee6, M_PLAIN, .45f);
      m.bbox({L * .3f, .9f, -B * .28f}, {L * .55f, 1.0f, B * .28f});
      for (float s : {-1.f, 1.f})
        for (float x : {.32f, .53f}) m.cyl({L * x, .1f, s * B * .26f}, {L * x, .9f, s * B * .26f}, .03f, .03f, 5, false);
    }
    hullSolid(p, yaw, L, B, -1.0f, SF_METAL);
  }
  void crane(vec3 p, float H, float reach, bool fine) {  // ship-to-shore gantry; its boom points along +x
    MB m = mb();
    m.st = S(0xd8641c, M_METAL, .55f);
    for (float x : {-9.f, 9.f})
      for (float z : {-7.f, 7.f}) {
        m.bbox({p.x + x - .6f, p.y, p.z + z - .6f}, {p.x + x + .6f, p.y + H, p.z + z + .6f}, 4);
        if (fine) solidBox({p.x + x - .8f, p.y, p.z + z - .8f}, {p.x + x + .8f, p.y + H, p.z + z + .8f}, SF_METAL);
      }
    for (float x : {-9.f, 9.f}) {
      strut(m, {p.x + x, p.y + 5, p.z - 7}, {p.x + x, p.y + 5, p.z + 7}, .8f, 1);
      strut(m, {p.x + x, p.y + H, p.z - 7}, {p.x + x, p.y + H, p.z + 7}, .9f, 1.2f);
      strut(m, {p.x + x, p.y + 5, p.z - 7}, {p.x + x, p.y + H, p.z + 7}, .4f, .4f);
    }
    for (float z : {-7.f, 7.f}) {
      strut(m, {p.x - 9, p.y + H * .55f, p.z + z}, {p.x + 9, p.y + H * .55f, p.z + z}, .8f, 1);
      strut(m, {p.x - 9, p.y + H * .55f, p.z + z}, {p.x + 9, p.y + H, p.z + z}, .4f, .4f);
    }
    for (float z : {-2.4f, 2.4f}) {
      strut(m, {p.x - 22, p.y + H + .8f, p.z + z}, {p.x + reach, p.y + H + .8f, p.z + z}, .6f, 1.6f, true);
      strut(m, {p.x + 4, p.y + H + 14, p.z + z * .4f}, {p.x + reach * .92f, p.y + H + 1.6f, p.z + z}, .14f, .14f);
      strut(m, {p.x + 4, p.y + H + 14, p.z + z * .4f}, {p.x - 20, p.y + H + 1.6f, p.z + z}, .14f, .14f);
      strut(m, {p.x + 9, p.y + H, p.z + z}, {p.x + 4, p.y + H + 14, p.z + z * .4f}, .6f, .6f);
      strut(m, {p.x - 9, p.y + H, p.z + z}, {p.x + 4, p.y + H + 14, p.z + z * .4f}, .5f, .5f);
    }
    if (fine)
      for (float x = -20; x < reach; x += 5) strut(m, {p.x + x, p.y + H + .8f, p.z - 2.4f}, {p.x + x, p.y + H + .8f, p.z + 2.4f}, .3f, .5f);
    m.st = S(0xf0ece2, M_PLAIN, .5f);
    m.bbox({p.x - 20, p.y + H + 1.6f, p.z - 2.6f}, {p.x - 12, p.y + H + 5, p.z + 2.6f}, 4);
    m.st = S(0x24343a, M_METAL, .15f, 0, .8f);
    m.box({p.x + 14, p.y + H - 1.6f, p.z}, {1.2f, 1.1f, 1.2f});
    m.st = S(0x1c1e20, M_METAL);
    for (float z : {-1.f, 1.f}) m.cyl({p.x + 18, p.y + 9, p.z + z}, {p.x + 18, p.y + H, p.z + z}, .04f, .04f, 4, false);
    m.st = S(0xd8b01c, M_METAL, .5f);
    m.box({p.x + 18, p.y + 8.8f, p.z}, {1.2f, .2f, 5.6f});
  }
  // Export terminal on the landfill. A painted square with a sign marks where cars for shipping are left (NJ_YARD).
  void yard(const Rect &t, bool fine) {
    const float Y = NJ_LOW;
    auto in = [&](float x, float z) { return t.has(std::min(x, -1261.f), z); };
    const Rect f{NJ_SHORE, YARD_X, YARD_Z0, YARD_Z1};
    float z0 = std::max(t.z0, f.z0), z1 = std::min(t.z1, f.z1);
    if (z1 <= z0) return;
    MB m = mb();
    m.st = S(0x5c5c5e, M_ASPHALT, .95f);
    m.quad({f.x0, Y, z1}, {f.x1, Y, z1}, {f.x1, Y, z0}, {f.x0, Y, z0});
    m.st = S(0x6b6154, M_STONE, .95f, 0, .6f);
    m.quad({f.x1, RIVERBED, z1}, {f.x1, RIVERBED, z0}, {f.x1, Y, z0}, {f.x1, Y, z1});
    if (z0 == f.z0) m.quad({f.x1, RIVERBED, z0}, {f.x0, RIVERBED, z0}, {f.x0, Y, z0}, {f.x1, Y, z0});
    if (z1 == f.z1) m.quad({f.x0, RIVERBED, z1}, {f.x1, RIVERBED, z1}, {f.x1, Y, z1}, {f.x0, Y, z1});
    if (fine) {
      solidBox({f.x1 - 1.2f, RIVERBED, z0}, {f.x1, Y, z1}, SF_CONCRETE);
      if (z0 == f.z0) {
        solidBox({f.x0, RIVERBED, z0}, {f.x1, Y, z0 + 1.2f}, SF_CONCRETE);
        ladder({f.x0 + 30, WATER_Y, z0}, -PI / 2, Y - WATER_Y);
      }
      if (z1 == f.z1) {
        solidBox({f.x0, RIVERBED, z1 - 1.2f}, {f.x1, Y, z1}, SF_CONCRETE);
        ladder({f.x0 + 30, WATER_Y, z1}, PI / 2, Y - WATER_Y);
      }
      for (float z = f.z0 + 10; z < f.z1; z += 26)
        if (z >= z0 && z < z1) {
          m.st = S(0x2c2e30, M_METAL, .6f);
          m.cyl({f.x1 - .8f, Y, z}, {f.x1 - .8f, Y + .5f, z}, .2f, .16f, 10);
          m.st = S(0x161718, M_RUBBER, .9f);
          m.cyl({f.x1 + .35f, WATER_Y + .4f, z + 6}, {f.x1 + .35f, WATER_Y + 3.4f, z + 6}, .45f, .45f, 12);
        }
      street_(t, {RIVER_RD + NJ_HW, Y + .006f, 560}, {-1160, Y + .006f, 560}, NJ_HW, {RIVER_RD}, true);
    }
    // stacks of boxes: rows along x, blocks separated by lanes for the trucks
    static const unsigned cc[] = {0x8a2c22, 0x1f4a7a, 0x2a6a4a, 0xc8761c, 0x6a6e72, 0x7a2a4a, 0xd0b03a, 0x2a7a8a, 0xb8b4a8};
    for (int b = 0; b < 4; b++) {
      float bz = b < 2 ? 482 + b * 29.f : 640 + (b - 2) * 27.f;
      for (int i = 0; i < 5; i++)
        for (int j = 0; j < 7; j++) {
          Rng r(b * 1000 + i * 50 + j);
          float x = -1262 + i * 13.1f + (b & 1) * 4, z = bz + j * 2.62f;
          int h = r.i(5);
          if (b == 3 && i > 2) h = std::max(0, 3 - j / 2);
          if (!in(-1230, z) || !h) continue;
          for (int k = 0; k < h; k++) {
            unsigned c = cc[r.i(9)];
            int tag = r.i(12);
            if (fine)
              container(m, {x, Y + k * 2.61f, z}, true, c, tag);
            else if (k == h - 1) {
              m.st = S(c, M_CORRUGATE, .7f);
              m.bbox({x, Y, z}, {x + 12.2f, Y + h * 2.61f, z + 2.44f}, 4);
            }
          }
          if (fine) solidBox({x, Y, z}, {x + 12.2f, Y + h * 2.61f, z + 2.44f}, SF_METAL);
          if (fine && h < 3) rail({{x, Y + h * 2.61f + .01f, z + 2.44f}, {x + 12.2f, Y + h * 2.61f + .01f, z + 2.44f}}, SF_METAL, "Container");
        }
    }
    // the ship and its cranes
    if (in(-1240, 600)) {
      vec3 p{-1134, 0, 716};
      {
        MB q = mb();
        q.X = mAt(p, -PI / 2);
        hull(q, 246, 27, 6, 12, S(0x7a1f1c, M_CARPAINT, .5f), 0x3a4a3a, fine ? 26 : 12, .74f, 1.4f, .92f);
        q.st = S(0x6a4a3c, M_PLAIN, .8f);
        deckTop(q, 246, 27, 6, .74f, .92f, 1.4f, fine ? 16 : 8);
        q.st = S(0xf0ece2, M_PLAIN, .5f);
        q.bbox({12, 6, -12}, {28, 27, 12}, 4);
        q.bbox({14, 27, -14.5f}, {24, 30, 14.5f}, 4);
        q.st = S(0x24343a, M_METAL, .12f, 0, .85f);
        q.bbox({13.9f, 28.2f, -14.6f}, {24.1f, 29.4f, 14.6f}, 12);
        q.st = S(0x7a1f1c, M_CARPAINT, .5f);
        q.bbox({6, 6, -4}, {12, 31, 4}, 4);
        decal(q, {70, 1.6f, -13.6f}, {-1, 0, 0}, {0, .1f, 0}, tSay[32]);
        for (int s = 0; s < 2; s++) decal(q, {s ? 150.f : 70, .4f, s ? -13.62f : 13.62f}, {s ? -80.f : 80, 0, 0}, {0, 4.6f, 0}, tSay[32]);
        Rng r(77);
        for (int i = 0; i < 13; i++)
          for (int j = 0; j < 9; j++) {
            int h = 1 + r.i(5);
            for (int k = 0; k < h; k++) {
              unsigned c = cc[r.i(9)];
              vec3 lo{36 + i * 13.f, 6.6f + k * 2.61f, -11.4f + j * 2.54f};
              if (fine)
                container(q, lo, true, c, -1);
              else if (k == h - 1 || ((j == 0 || j == 8) && i % 3 == 0)) {
                q.st = S(c, M_CORRUGATE, .7f);
                q.bbox({lo.x, k == h - 1 && j > 0 && j < 8 ? 6.f : lo.y, lo.z}, lo + vec3{12.2f, 2.6f, 2.44f}, k == h - 1 ? 4 : 12);
              }
            }
          }
      }
      if (fine) {
        hullSolid(p, -PI / 2, 246, 27, 6.6f);
        solidBox({-1146, 6, 516}, {-1122, 11.5f, 680}, SF_METAL);
        solidBox({-1146, 6, 686}, {-1122, 30, 706}, SF_METAL);
      }
    }
    for (float z : {516.f, 640.f})
      if (in(-1240, z)) crane({YARD_X - 12, Y, z}, 34, 44, fine);
    vec3 q = NJ_YARD;
    if (!in(q.x, q.z)) return;
    m.st = S(0xf2c21a, M_PAINT, .7f);
    for (float s : {-1.f, 1.f}) {
      m.quad({q.x - 5, Y + .02f, q.z + s * 3.6f + .12f}, {q.x + 5, Y + .02f, q.z + s * 3.6f + .12f}, {q.x + 5, Y + .02f, q.z + s * 3.6f - .12f},
             {q.x - 5, Y + .02f, q.z + s * 3.6f - .12f});
      m.quad({q.x + s * 5 - .12f, Y + .02f, q.z + 3.6f}, {q.x + s * 5 + .12f, Y + .02f, q.z + 3.6f}, {q.x + s * 5 + .12f, Y + .02f, q.z - 3.6f},
             {q.x + s * 5 - .12f, Y + .02f, q.z - 3.6f});
    }
    container(m, {q.x + 7, Y, q.z - 9}, false, 0x24303a, -1);
    for (float s : {-1.f, 1.f}) {
      m.st = S(0x24303a, M_CORRUGATE, .7f);
      plate(m, {q.x + 7 + (s > 0 ? 2.44f : 0), Y + 2.6f, q.z + 3.2f}, {q.x + 7 + (s > 0 ? 2.44f : 0), Y + .1f, q.z + 3.2f},
            {q.x + 7 + (s > 0 ? 3.4f : -1), Y + .1f, q.z + 4.1f}, {q.x + 7 + (s > 0 ? 3.4f : -1), Y + 2.6f, q.z + 4.1f}, .06f);
    }
    blk({q.x - 22, Y, q.z - 14}, {q.x - 12, Y + 3, q.z - 10.5f}, S(0xd8d0b8, M_CORRUGATE, .7f), fine);
    panes({q.x - 22, Y, q.z - 10.5f}, {1, 0, 0}, {0, 0, 1}, 10, 3, 1, 1.8f, 1.2f, 1, 3, 811);
    sign({q.x - 21, Y + 3.05f, q.z - 10.45f}, {8, 0, 0}, {0, 1.3f, 0}, tTown[23], .3f);
    if (!fine) return;
    solidBox({q.x + 7, Y, q.z - 9}, {q.x + 9.44f, Y + 2.6f, q.z + 3.2f}, SF_METAL);
    Rng r(4);
    for (int i = 0; i < 16; i++) tinCar({-1258 + (i % 8) * 3.1f, Y, 590.f + (i / 8) * 16}, i & 1 ? PI / 2 : -PI / 2, r.chance(.75f) ? 1 : 3, carTint(r), true);
    for (float x : {-1255.f, -1215.f, -1172.f}) prop(PR_LAMP, {x, Y, 572}, -PI / 2);
    {
      vec3 a{-1254, Y, 628}, b{-1242, Y + 3.2f, 628};
      m.st = S(0xb8a030, M_METAL, .6f);
      Way w({a, b});
      ribbon(w, 0, 1, -2.4f, 2.4f, .02f, S(0x8a8478, M_METAL, .7f));
      m.st = S(0xb8a030, M_METAL, .6f);
      for (float s : {-2.4f, 2.4f}) strut(m, a + vec3{0, -.1f, s}, b + vec3{0, -.25f, s}, .2f, .5f, true);
      strut(m, {b.x - .3f, Y, b.z - 2}, {b.x - .3f, b.y, b.z - 2}, .3f, .3f);
      strut(m, {b.x - .3f, Y, b.z + 2}, {b.x - .3f, b.y, b.z + 2}, .3f, .3f);
      slope(a, b, 2.4f, .1f, .02f, SF_METAL);
    }  // loading ramp left pointing at the river
  }
  void lowBank(const Rect &t, bool fine) {
    if (t.x1 < -1300) return;
    const float Y = NJ_LOW;
    MB m = mb();
    yard(t, fine);
    auto on = [&](float z) { return z >= t.z0 && z < t.z1; };
    const Finish wd = S(0x7a6a56, M_WOOD, .9f, 0, .5f);
    auto jetty = [&](float x0, float x1, float a, float b, Finish top, float y) {
      m.st = top;
      m.quad({x0, y, b}, {x1, y, b}, {x1, y, a}, {x0, y, a});
      m.st = S(0x4a3c30, M_WOOD, .9f, 0, .6f);
      m.bbox({x0, y - .5f, a}, {x1, y - .001f, b}, 12);
      if (fine) {
        solidBox({x0, RIVERBED, a}, {x1, y, b}, SF_WOOD);
        for (float x = x0 + 2; x < x1; x += 5)
          for (float z : {a + .2f, b - .2f}) m.cyl({x, RIVERBED + 4, z}, {x, y - .4f, z}, .18f, .18f, 6, false);
        ladder({x1 - 4, WATER_Y, b}, PI / 2, y - WATER_Y);
      }
    };
    if (on(-930)) {
      stumps(-1266, -1196, -952, -910, 301, fine);
      m.st = S(0x5a3a2c, M_METAL, .8f);
      for (float z : {-944.f, -918.f})
        for (float x : {-1258.f, -1246.f}) {
          m.bbox({x - .3f, RIVERBED, z - .3f}, {x + .3f, 15, z + .3f});
          if (fine) solidBox({x - .3f, RIVERBED, z - .3f}, {x + .3f, 15, z + .3f}, SF_METAL);
        }
      for (float x : {-1258.f, -1246.f}) {
        strut(m, {x, 14.5f, -944}, {x, 14.5f, -918}, .5f, 1.2f);
        strut(m, {x, 7, -944}, {x, 14, -918}, .25f, .25f);
        strut(m, {x, 14, -944}, {x, 7, -918}, .25f, .25f);
      }
      jetty(NJ_SHORE, -1210, -884, -872, wd, Y);
    }
    if (on(-880) && fine) {
      m.st = S(0x5a4030, M_METAL, .8f);
      for (float x = -1286; x < -1274; x += 6) {
        m.box({x, Y + .08f, -905}, {.06f, .07f, 50});
        m.box({x + 1.44f, Y + .08f, -905}, {.06f, .07f, 50});
      }
      m.st = S(0x4a3a2c, M_WOOD, .95f);
      for (float z = -954; z < -856; z += 1.2f)
        for (float x : {-1285.3f, -1279.3f}) m.box({x, Y + .02f, z}, {1.3f, .05f, .12f});
      boxcar({-1285.3f, Y, -930}, 0x7a3a24, 34);
      boxcar({-1285.3f, Y, -912}, 0x2a4a6a, 36);
      boxcar({-1279.3f, Y, -890}, 0x6a5a34, 32);
    }
    if (on(-640)) {
      shed(-1289, -1273, -694, -590, Y, 12, 0x8a5a44, 0x4a4540, fine, true);
      docks({-1289, Y, -692}, {0, 0, 1}, {-1, 0, 0}, 100, 9, 5, 4.4f, fine ? 4 : -1);
      sign({-1272.9f, Y + 7.6f, -600}, {0, 0, -84}, {0, 3.6f, 0}, tTown[24], .15f);
      jetty(NJ_SHORE, -1222, -650, -636, wd, Y);
    }
    if (on(-400)) {  // marina
      jetty(NJ_SHORE, -1186, -452, -446, wd, -.5f);
      jetty(NJ_SHORE, -1186, -402, -396, wd, -.5f);
      jetty(NJ_SHORE, -1186, -352, -346, wd, -.5f);
      if (fine)
        for (float z : {-449.f, -399.f, -349.f}) {
          slope({NJ_SHORE - 7, Y, z}, {NJ_SHORE + .2f, -.5f, z}, 2.4f, .5f, .02f, SF_WOOD);
          slope({NJ_SHORE + 6, -.5f, z}, {NJ_SHORE - 1, Y, z}, 2, .3f, .02f, SF_WOOD);
          m.st = wd;
          m.quad({NJ_SHORE + 6, -.48f, z + 2}, {NJ_SHORE + 6, -.48f, z - 2}, {NJ_SHORE - 1, Y + .02f, z - 2}, {NJ_SHORE - 1, Y + .02f, z + 2});
        }
      for (int k = 0; k < 3; k++)
        for (int i = 0; i < 11; i++)
          for (int s = 0; s < 2; s++) {
            Rng r(k * 100 + i * 2 + s);
            if (r.chance(.2f)) continue;
            float x = -1258 + i * 6.4f, z = -449 + k * 50.f + (s ? 3.8f : -3.8f);
            sailBoat({x, 0, z}, s ? PI / 2 : -PI / 2, r.r(8, 13), k * 100 + i * 2 + s, fine);
          }
      blk({-1290, Y, -372}, {-1276, Y + 6, -330}, S(0x8fa4b0, M_PLAIN, .8f), fine, SF_WOOD);
      {
        MB q = mb();
        roof2(q, -1290, -1276, -372, -330, Y + 6, 3.2f, false, .8f, S(0x4a4644, M_ROOF, .95f));
      }
      panes({-1276, Y, -330}, {0, 0, -1}, {1, 0, 0}, 42, 10, 2, 2.4f, 1.5f, .9f, 2.8f, 820, fine ? 0xf4f2ea : 0);
      panes({-1290, Y, -372}, {0, 0, 1}, {-1, 0, 0}, 42, 10, 2, 2.0f, 1.5f, .9f, 2.8f, 822, fine ? 0xf4f2ea : 0);
      sign({-1290.1f, Y + 4.6f, -362}, {0, 0, 22}, {0, 1.3f, 0}, tTown[25], .3f);
    }
    if (on(-165)) {  // the coffee works, with a cup that steams in neon toward Manhattan
      blk({-1290, Y, -232}, {-1273, Y + 24, -98}, S(0xb8a078, M_FACADE, .9f, 0, 6 / 8.f), fine);
      m.st = S(0xb8a078, M_BRICK, .9f, 0, .6f);
      m.bbox({-1290.3f, Y + 23.4f, -232.3f}, {-1272.7f, Y + 24.6f, -97.7f});
      panes({-1273, Y, -98}, {0, 0, -1}, {1, 0, 0}, 134, 26, 6, 3.6f, 2.4f, 1.2f, 3.8f, 830);
      panes({-1290, Y, -232}, {0, 0, 1}, {-1, 0, 0}, 134, 26, 6, 3.6f, 2.4f, 1.2f, 3.8f, 834);
      m.st = S(0x9a8462, M_BRICK, .9f, 0, .6f);
      m.cyl({-1282, Y + 24, -112}, {-1282, Y + 52, -112}, 2.4f, 1.8f, fine ? 20 : 8);
      if (fine) solid(SOL_CYL, {-1282, 0, -112}, {2.4f, 0, 2.4f}, 0, Y + 20, Y + 52, Y + 52, SF_BRICK);
      m.st = S(0x2a2c30, M_METAL, .5f);
      for (float z = -224; z < -128; z += 8) {
        m.cyl({-1275, Y + 24.6f, z}, {-1275, Y + 40, z}, .14f, .14f, 5, false);
        m.cyl({-1284, Y + 24.6f, z}, {-1275, Y + 36, z}, .09f, .09f, 4, false);
      }
      for (float h : {27.f, 33.f, 40.f}) m.cyl({-1275, Y + h, -224}, {-1275, Y + h, -128}, .1f, .1f, 5, false);
      sign({-1274.7f, Y + 27, -150}, {0, 0, -74}, {0, 10.5f, 0}, tTown[26], .9f);
      sign({-1274.7f, Y + 26, -128}, {0, 0, -19}, {0, 19, 0}, tTown[27], .9f);
      jetty(NJ_SHORE, -1236, -190, -170, S(0x8c867a, M_SIDEWALK, .9f), Y);
      if (fine) {
        docks({-1290, Y, -228}, {0, 0, 1}, {-1, 0, 0}, 60, 6, 5, 4.4f, 1);
        m.st = S(0x5a4632, M_CLOTH, .9f);
        for (int i = 0; i < 9; i++) m.roundBox({-1250 + (i % 3) * 1.3f, Y + .4f + (i / 6) * .7f, -186.f + (i % 2) * 1.1f}, {.6f, .36f, .5f}, .2f);
      }
    }
    if (on(110)) {
      m.st = S(0xc8b48c, M_ROOF, .95f);
      m.quad({RIVER_RD + NJ_HW + 2.6f, Y + .01f, 190}, {NJ_SHORE, Y + .01f, 190}, {NJ_SHORE, Y + .01f, 30}, {RIVER_RD + NJ_HW + 2.6f, Y + .01f, 30});
      m.st = S(0x6a4438, M_METAL, .8f);
      m.bbox({-1258, WATER_Y - 1, 70}, {-1212, .8f, 142}, 4);
      m.st = S(0x9a7448, M_ROOF, .95f);
      m.quad({-1257.5f, .82f, 122}, {-1212.4f, .82f, 122}, {-1212.4f, .82f, 90}, {-1257.5f, .82f, 90});
      m.quad({-1224, .82f, 118}, {-1212.4f, 3.4f, 116}, {-1212.4f, 3.4f, 96}, {-1224, .82f, 94});
      m.quad({-1212.4f, .8f, 118}, {-1212.4f, .8f, 94}, {-1212.4f, 3.4f, 96}, {-1212.4f, 3.4f, 116});
      m.quad({-1224, .82f, 118}, {-1212.4f, .8f, 118}, {-1212.4f, 3.4f, 116}, {-1212.4f, 3.4f, 116});
      m.quad({-1212.4f, .8f, 94}, {-1224, .82f, 94}, {-1212.4f, 3.4f, 96}, {-1212.4f, 3.4f, 96});
      if (fine) {
        solidBox({-1258, RIVERBED, 70}, {-1212, .8f, 142}, SF_METAL);
        solidBox({-1257.5f, .5f, 90}, {-1212.4f, .82f, 122}, SF_DIRT);
        solid(SOL_WEDGE, {-1218.2f, 0, 106}, {5.8f, 0, 11}, 0, .5f, .82f, 3.4f, SF_DIRT);
        ladder({-1212, WATER_Y, 84}, 0, .8f - WATER_Y);
        ladder({-1230, WATER_Y, 142}, PI / 2, .8f - WATER_Y);
        ladder({-1230, WATER_Y, 70}, -PI / 2, .8f - WATER_Y);
      }
      m.st = S(0x8a7058, M_ROOF, .95f);
      for (float z : {82.f, 129.f}) {
        m.cyl({-1247, .8f, z}, {-1247, 6.2f, z}, 7.5f, .4f, fine ? 22 : 8);
        if (fine)
          for (int k = 0; k < 6; k++) {
            float q = k * PI / 3;
            solid(SOL_WEDGE, vec3{-1247, 0, z} - yawDir(q) * 3.6f, {3.6f, 0, 2.2f}, q, .5f, .8f, 6.0f, SF_DIRT);
          }
      }
      vec3 a{-1283.6f, Y, 106}, b{-1270.6f, Y + 3.0f, 106};
      Way w({a, b});
      ribbon(w, 0, 1, -3.4f, 3.4f, .02f, S(0x9a7448, M_ROOF, .95f));
      m.st = S(0x9a7448, M_ROOF, .95f);
      for (float s : {-1.f, 1.f}) m.quad({a.x, Y, a.z + s * 3.4f}, {b.x, Y, b.z + s * 5.4f}, {b.x, b.y, b.z + s * 3.4f}, {a.x, a.y, a.z + s * 3.4f});
      m.quad({b.x, Y, b.z + 5.4f}, {b.x, Y, b.z - 5.4f}, {b.x, b.y, b.z - 3.4f}, {b.x, b.y, b.z + 3.4f});
      if (fine) {
        slope(a, b, 3.4f, .4f, .02f, SF_DIRT);
        Rng r(9);
        for (int i = 0; i < 7; i++) tinCar({-1286, Y + .01f, 40.f + i * 6}, r.chance(.5f) ? 0 : PI, 1, carTint(r), true);
      }
    }  // dirt barge and a jump onto it
    if (on(330)) {
      shed(-1290, -1274, 270, 400, Y, 9, 0x7a7466, 0x504a44, fine, true);
      stumps(-1266, -1206, 300, 344, 330, fine);
      if (fine) docks({-1290, Y, 274}, {0, 0, 1}, {-1, 0, 0}, 120, 10, 5, 4.6f, 0);
      say(35, {-1273.9f, Y + 5.4f, 360}, {0, 0, -26}, 3);
    }
    if (on(830))
      for (int i = 0; i < 6; i++) {
        float z = 745 + i * 34.f, x = -1291;
        if (z > 990) break;
        m.st = S(i % 3 == 1 ? 0xc8d0ce : 0xe0dccc, M_PLAIN, .6f);
        m.cyl({x, Y, z}, {x, Y + 11, z}, 13, 13, fine ? 36 : 14);
        m.st = S(0x9a9f9c, M_METAL, .6f);
        m.cyl({x, Y + 11, z}, {x, Y + 11.4f, z}, 13.2f, 13.2f, fine ? 36 : 14);
        if (i % 2 == 0) sign({x + 13.06f, Y + 5.5f, z + 5}, {0, 0, -10}, {0, 2.6f, 0}, tTown[28]);
        if (fine) {
          solid(SOL_CYL, {x, 0, z}, {13, 0, 13}, 0, Y - 1, Y + 11.4f, Y + 11.4f, SF_METAL);
          m.st = S(0xb8a030, M_METAL, .5f);
          const int N = 26;
          for (int k = 0; k < N; k++) {
            float a = -.6f + 2.6f * k / N;
            vec3 q{x + cosf(a) * 13.7f, Y + 11.f * (k + 1) / N, z + sinf(a) * 13.7f};
            m.box(q, {.7f, .04f, .7f});
            solid(SOL_BOX, q, {.8f, 0, .8f}, a, q.y - .1f, q.y, q.y, SF_METAL, true);
          }
        }
      }
  }
  void boxcar(vec3 p, unsigned c, int name) {
    MB m = mb();
    m.st = S(c, M_CORRUGATE, .75f);
    m.bbox({p.x - 1.5f, p.y + 1.1f, p.z - 7}, {p.x + 1.5f, p.y + 4.2f, p.z + 7});
    m.st = S(0x2a2624, M_METAL, .7f);
    m.bbox({p.x - 1.3f, p.y + .8f, p.z - 7.4f}, {p.x + 1.3f, p.y + 1.1f, p.z + 7.4f});
    for (float z : {-5.2f, -3.6f, 3.6f, 5.2f})
      for (float s : {-.78f, .78f}) m.cyl({p.x + s - .06f, p.y + .55f, p.z + z}, {p.x + s + .06f, p.y + .55f, p.z + z}, .42f, .42f, 14);
    decal(m, {p.x + 1.52f, p.y + 2.2f, p.z + 5}, {0, 0, -7}, {0, 1.4f, 0}, tSay[name]);
    decal(m, {p.x - 1.52f, p.y + 2.2f, p.z - 5}, {0, 0, 7}, {0, 1.4f, 0}, tSay[name]);
    solidBox({p.x - 1.5f, p.y, p.z - 7}, {p.x + 1.5f, p.y + 4.2f, p.z + 7}, SF_METAL);
    rail({{p.x + 1.5f, p.y + 4.21f, p.z - 7}, {p.x + 1.5f, p.y + 4.21f, p.z + 7}}, SF_METAL, "Boxcar");
  }
  // Everything past the edge of play: more plateau, refinery flares, ridge lines, the far shores up and down the river. One call for the whole map.
  // A house of the towns nobody can reach: four walls, a pitched roof.
  void gabled(MB &m, Rng &r, vec3 p) {
    static const unsigned side[] = {0xe0dac8, 0xc0cacc, 0xcfc49f, 0xb0bca8, 0x8a4a38, 0xa06a4c}, rf[] = {0x4a4644, 0x5a4a40, 0x3c4246};
    const float w = r.r(3.8f, 5.2f), d = r.r(5, 6.5f), h = r.chance(.3f) ? 3.4f : 6.f, g = w * .75f;
    vec3 a = p + vec3{-d, 0, -w}, b = p + vec3{d, h, w};
    const Finish wall = S(rgb(side[r.i(6)]) * r.r(.8f, 1.05f), M_FACADE, .9f, 0, 1 / 8.f);
    m.st = wall;
    m.bbox(a, b, 12);
    vec3 r0{a.x, b.y + g, p.z}, r1{b.x, b.y + g, p.z};
    m.st = S(rf[r.i(3)], M_ROOF, .95f);
    m.quad({a.x - .4f, b.y - .2f, b.z + .4f}, {b.x + .4f, b.y - .2f, b.z + .4f}, r1, r0);
    m.quad({b.x + .4f, b.y - .2f, a.z - .4f}, {a.x - .4f, b.y - .2f, a.z - .4f}, r0, r1);
    m.st = S(rgb(side[r.i(6)]) * .9f, M_PLAIN, .9f);
    m.quad({a.x, b.y, a.z}, {a.x, b.y, b.z}, r0, r0);
    m.quad({b.x, b.y, b.z}, {b.x, b.y, a.z}, r1, r1);
  }
  // The Jersey side ends at a highway noise wall: concrete panels between posts that step with the ground, creeper and paint on some of them. The two roads
  // that meet it are closed off.
  void noiseWall(const Rect &t, bool fine) {
    const float X = MAP_X0 - 6, Z0 = MAP_Z0 - 4, Z1 = MAP_Z1 + 4;
    struct Run {
      vec2 a, b;
    };
    for (Run q : {Run{{X, Z1}, {X, Z0}}, Run{{X, Z0}, {NJ_SHORE, Z0}}, Run{{NJ_SHORE, Z1}, {X, Z1}}}) {
      vec2 d = norm(q.b - q.a);
      float L = len(q.b - q.a);
      int n = (int)roundf(L / 5);
      for (int i = 0; i < n; i++) {
        vec2 u = q.a + d * (L * i / n), v = q.a + d * (L * (i + 1) / n), c = (u + v) * .5f;
        if (!t.has(c.x, c.y)) continue;
        float ya = terrainY(u.x, u.y), yb = terrainY(v.x, v.y), w = L / n;
        if (fabsf(ya - yb) > 5) continue;
        const float lo = std::min(ya, yb) - .8f, hi = std::max(ya, yb) + 4.6f;
        Rng r((int)(c.x * 3 + c.y * 7));
        MB m = facade({u.x, 0, u.y}, {d.x, 0, d.y}, {-d.y, 0, d.x});
        m.st = S(rgb(0xa39780) * r.r(.88f, 1.06f), M_STONE, .92f, 0, .6f);
        m.bbox({0, lo, -.12f}, {w, hi, .12f}, 4);
        if (!fine) continue;
        m.st = S(0x8f8674, M_STONE, .9f, 0, 1);
        m.bbox({-.22f, lo, -.24f}, {.22f, hi + .25f, .24f}, 4);
        m.bbox({.22f, hi - .14f, -.18f}, {w - .22f, hi + .1f, .18f});
        m.bbox({.22f, hi - 1.5f, .12f}, {w - .22f, hi - 1.36f, .17f}, 32);
        solidBox({std::min(u.x, v.x) - .15f, lo, std::min(u.y, v.y) - .15f}, {std::max(u.x, v.x) + .15f, hi, std::max(u.y, v.y) + .15f}, SF_CONCRETE);
        if (r.chance(.22f)) {
          const float h = r.r(.9f, 2.1f);
          foliage(m, {w * .5f, std::max(ya, yb) + h, .22f}, {w * .52f, h, .13f}, (int)(130 * h), r, .15f);
        } else if (r.chance(.10f))
          decal(m, {.8f, std::max(ya, yb) + .7f, .13f}, {3.4f, 0, 0}, {0, 1.4f, 0}, tTags[r.i(8)]);
      }
    }
    for (float z = Z0; z < Z1; z += 8)
      if (t.has(X - 6, z) && fabsf(z - BR_Z) > 10) {
        Rng r((int)(z * 5));
        grove(X - r.r(5, 14), NJ_Y, z + r.r(0, 6), r.r(9, 15), fall(r), (int)(z * 3) & 1023, fine);
      }
    auto shut = [&](vec3 p, float yaw) {
      if (!fine || !t.has(p.x, p.z)) return;
      MB m = mb();
      m.X = mAt(p, yaw);
      for (float s : {-1.f, 0.f, 1.f}) prop(PR_SAWHORSE, xform(m.X, {0, 0, s * 2.7f}), yaw);
      m.st = S(0x6a7072, M_METAL, .5f);
      for (float s : {-1.35f, 1.35f}) m.bbox({-1.5f, 0, s - .04f}, {-1.42f, 2.6f, s + .04f});
      board(xform(m.X, {-1.4f, 1.6f, 1.6f}), xdir(m.X, {0, 0, -3.2f}), {0, .97f, 0}, East::tClosed, .05f);
    };
    shut({X + 5, NJ_Y, BR_Z}, 0);
  }
  void horizon() {
    MB m = mb();
    m.st = S(0x62723e, M_GRASS, .95f);
    auto q = [&](float a, float b, float c, float d, float y) {
      for (float x = a; x < b - 1; x += 400)
        for (float z = c; z < d - 1; z += 400) {
          float e = std::min(b, x + 400), f = std::min(d, z + 400);
          m.quad({x, y, f}, {e, y, f}, {e, y, z}, {x, y, z});
        }
    };
    q(-3400, -1960, -3000, 3000, NJ_Y);
    q(-1960, -1378, -3000, -1500, NJ_Y);
    q(-1960, -1378, 1200, 3000, NJ_Y);
    m.st = S(0x687a40, M_GRASS, .95f);
    q(-1378, NJ_SHORE, -3000, -1500, NJ_LOW);
    q(-1378, NJ_SHORE, 1200, 3000, NJ_LOW);
    Rng r(2002);
    for (int s = 0; s < 2; s++)
      for (float z = s ? 1200.f : -3000; z < (s ? 3000.f : -1500); z += 26) {
        float x = -1374 + r.r(-4, 4), h = r.r(-4, 1);
        m.st = S(rgb(0x6f665e) * r.r(.7f, 1.1f), M_ROCK, .95f);
        m.bbox({x - 6, 2, z}, {x + r.r(2, 8), NJ_Y + h, z + 26.2f}, 4);
        m.st = S(rgb(0x5a6a34) * r.r(.8f, 1.2f), M_GRASS, .95f);
        m.quad({x, 18, z + 26}, {x + 40, 2, z + 26}, {x + 40, 2, z}, {x, 18, z});
      }
    for (int i = 0; i < 150; i++) {
      float x = r.r(-2700, -1990), z = r.r(-2400, 2400), h = r.r(8, 13), w = r.r(14, 30), d = r.r(12, 24);
      if (r.chance(.12f)) h = r.r(24, 62);
      m.st = S(rgb(r.chance(.5f) ? 0x8a7a68 : 0x9a5a48) * r.r(.7f, 1.2f), M_FACADE, .9f, 0, r.i(8) / 8.f);
      m.bbox({x, NJ_Y, z}, {x + w, NJ_Y + h, z + d}, 4);
    }
    // the next towns: streets of gabled houses that thin out to the west, trees between them, and a wooded ridge behind
    for (int k = 0; k < 8; k++) {
      float x = -1996 - k * 92.f;
      m.st = S(0x4c4c4e, M_ASPHALT, .95f);
      m.bbox({x - 4.5f, NJ_Y - 1, -2200}, {x + 4.5f, NJ_Y + .35f, 2200}, 4);
      for (float z = -2190; z < 2190; z += 14.5f)
        for (float s : {-1.f, 1.f}) {
          if (!r.chance(.80f - k * .07f)) {
            if (r.chance(.4f)) {
              float h = r.r(7, 13);
              m.crown({x + s * r.r(12, 40), NJ_Y + h * .55f, z}, {h * .5f, h * .5f, h * .5f}, rgb(fall(r)) * .8f, z);
            }
            continue;
          }
          gabled(m, r, {x + s * r.r(14, 17), NJ_Y, z});
        }
    }
    const int RN = 60, RM = 5;
    auto hill = [](int i, int j) {
      float z = -3000 + 6000.f * i / RN, u = (float)j / RM;
      return vec3{-2700 - 680 * u, NJ_Y - 1 + sinf(u * 2.5f) * (46 + 62 * landNoise(z * .0021f, 5.5f) + 16 * landNoise(z * .013f, 1.7f)), z};
    };
    const uint32_t v0 = (uint32_t)m.out->v.size();
    for (int i = 0; i <= RN; i++)
      for (int j = 0; j <= RM; j++) {
        m.st = S(rgb(0x5c5a34) * r.r(.7f, 1.2f), M_GRASS, .95f);
        vec3 q = hill(i, j);
        m.vert(q, {.35f, .94f, 0}, {q.x, q.z});
      }
    for (int i = 0; i < RN; i++)
      for (int j = 0; j < RM; j++) {
        uint32_t a = v0 + i * (RM + 1) + j, b = a + RM + 1;
        m.tri(a, a + 1, b + 1);
        m.tri(a, b + 1, b);
      }
    for (int i = 0; i < 1200; i++) {
      int a = r.i(RN), b = i < 300 ? 0 : r.i(RM - 1);
      vec3 q = lerp(lerp(hill(a, b), hill(a + 1, b), r.f()), lerp(hill(a, b + 1), hill(a + 1, b + 1), r.f()), r.f());
      float h = r.r(12, 24);
      m.crown(q + vec3{0, h * .3f, 0}, {h, h * .6f, h * 1.2f}, rgb(fall(r)) * .62f, q.z);
    }
    for (int i = 0; i < 520; i++) {
      float x = r.r(-1950, -1330), z = (i & 1 ? 1 : -1) * r.r(1210, 2300) - (i & 1 ? 0 : 300), h = r.r(9, 16);
      m.crown({x, (x > -1375 ? 12 : NJ_Y) + h * .5f, z}, {h * .55f, h * .55f, h * .55f}, rgb(fall(r)) * .8f, x);
    }
    // refinery to the south-west: tanks, columns, striped stacks
    for (int i = 0; i < 26; i++) {
      float x = r.r(-2300, -2020), z = r.r(850, 1500), k = r.r(12, 26);
      m.st = S(rgb(0xd8d4c4) * r.r(.8f, 1.05f), M_PLAIN, .6f);
      m.cyl({x, NJ_Y, z}, {x, NJ_Y + r.r(9, 15), z}, k, k, 14);
    }
    for (int i = 0; i < 16; i++) {
      float x = r.r(-2200, -2020), z = r.r(900, 1300), h = r.r(26, 70);
      m.st = S(0x8a9294, M_METAL, .5f);
      m.cyl({x, NJ_Y, z}, {x, NJ_Y + h, z}, 2.6f, 2.0f, 8);
      if (i % 4 == 0)
        for (int k = 0; k < 6; k++) {
          m.st = S(k & 1 ? 0xf0ece2 : 0xc8301f, M_PLAIN, .6f);
          m.cyl({x + 14, NJ_Y + k * 14.f, z}, {x + 14, NJ_Y + k * 14.f + 14, z}, 3.2f - k * .2f, 3.0f - k * .2f, 10);
        }
      if (i % 5 == 0) {
        m.st = S(0xffa040, M_GLOW, .5f, 1);
        m.ball({x + 14, NJ_Y + (i % 4 ? h : 86.f) + 3, z}, {1.6f, 3.6f, 1.6f}, 7, 6);
      }
    }
    // across the East River: low works, four striped chimneys, a soft-drink sign in lights, and a cantilever bridge going over
    m.st = S(0x6a6e66, M_STONE, .9f);
    m.bbox({2160, -9, -3000}, {3400, .4f, 3000}, 4);
    for (int i = 0; i < 360; i++) {
      float x = 2172 + r.f() * r.f() * 900, z = r.r(-2700, 2700), h = r.r(8, 26) + (r.chance(.05f) ? r.r(20, 60) : 0), w = r.r(20, 60), d = r.r(16, 50);
      m.st = S(rgb(r.chance(.5f) ? 0x8a5a48 : 0x8a8478) * r.r(.75f, 1.15f), M_FACADE, .9f, 0, r.chance(.6f) ? 6 / 8.f : r.i(8) / 8.f);
      m.bbox({x, 0, z}, {x + w, h, z + d}, 4);
    }
    for (int k = 0; k < 4; k++)
      for (int j = 0; j < 5; j++) {
        m.st = S(j == 4 ? 0xc8301f : j == 3 ? 0xf0ece2 : 0xa8a298, M_STONE, .8f);
        m.cyl({2205, j * 22.f, -360.f + k * 34}, {2205, j * 22.f + 22, -360.f + k * 34}, 5.4f - j * .4f, 5.0f - j * .4f, 14);
      }
    m.st = S(0x8a8478, M_STONE, .9f);
    m.bbox({2180, 0, -400}, {2250, 34, -230}, 4);
    m.st = S(0x24282a, M_METAL, .6f);
    for (float z = 64; z < 130; z += 11) {
      m.bbox({2164, 0, z}, {2164.6f, 21, z + .6f}, 4);
    }
    sign({2163.6f, 6, 60}, {0, 0, 72}, {0, 15, 0}, tTown[29], 1);
    const float BZ = -1040;
    m.st = S(0x7a7464, M_METAL, .6f);
    auto top = [](float x) {
      float d = std::min(fabsf(x - 1990), fabsf(x - 2150));
      return 54 + 40 * expf(-d * .035f);
    };
    for (float x = 1800; x < 2420; x += 10)
      for (float z : {BZ - 12, BZ + 12}) {
        strut(m, {x, 42, z}, {x + 10, 42, z}, 1, 1.6f);
        strut(m, {x, top(x), z}, {x + 10, top(x + 10), z}, 1, 1.4f);
        strut(m, {x, 42, z}, {x + 10, top(x + 10), z}, .5f, .6f);
        strut(m, {x, top(x), z}, {x, 42, z}, .5f, .6f);
      }
    m.st = S(0x55555a, M_ASPHALT, .9f);
    m.bbox({1800, 41, BZ - 12}, {2420, 42, BZ + 12});
    for (float x : {1990.f, 2150.f}) {
      m.st = S(0x9a927e, M_STONE, .9f, 0, .7f);
      m.bbox({x - 5, -9, BZ - 15}, {x + 5, 40, BZ - 7}, 4);
      m.bbox({x - 5, -9, BZ + 7}, {x + 5, 40, BZ + 15}, 4);
      m.st = S(0x7a7464, M_METAL, .6f);
      for (float z : {BZ - 12, BZ + 12}) lathe(m, {x, 94, z}, {0, 1, 0}, {{1.4f, 0}, {.9f, 5}, {.05f, 14}}, 6);
    }
    for (int s = 0; s < 2; s++)
      for (int i = 0; i < 240; i++) {
        float x = r.r(-440, 1860), z = s ? r.r(1250, 2900) : r.r(-2900, -1640), u = 1 - std::min(1.f, fabsf(x - 700) / 1300),
              h = r.r(16, 44) + (r.chance(.18f) ? u * r.r(20, s ? 150 : 60) : 0), w = r.r(26, 60), d = r.r(26, 60);
        m.st = S(rgb(r.chance(.5f) ? 0x8a6a58 : 0xa09684) * r.r(.75f, 1.1f), M_FACADE, .9f, 0, r.i(8) / 8.f);
        m.bbox({x, 0, z}, {x + w, h, z + d}, 4);
      }
    m.st = S(0x55555a, M_ASPHALT, .9f);
    m.bbox({SHORE_W, -9, 1174}, {SHORE_E, -.05f, 3000}, 4);
    m.bbox({SHORE_W, -9, -3000}, {SHORE_E, -.05f, -1420}, 4);
    // north of 60th Street the blocks go on either side of the park
    for (int e = 0; e < 2; e++) m.bbox({e ? 792.f : SHORE_W, -9, -1420}, {e ? SHORE_E : 264.f, -.05f, -1098}, 4);
    static const unsigned hue[] = {0x8a6a58, 0xa09684, 0x7a4a3c, 0xb8a888, 0x94816c, 0x9a5f48};
    for (int i = 0; i + 1 < AV_N; i++)
      for (int k = 0; k < 6; k++) {
        const float x0 = avX(i) + 13, x1 = avX(i + 1) - 13, z1 = -1106.f - k * 76;
        if (x1 > 120 && x0 < 930 && (k < 5 || (x0 > 264 && x1 < 792))) continue;
        m.st = S(0xa8a094, M_SIDEWALK, .95f);
        m.bbox({x0 - 5, -.2f, z1 - 65}, {x1 + 5, .2f, z1 + 5}, 4);
        for (int row = 0; row < 2; row++)
          for (float x = x0; x < x1 - 1;) {
            float w = r.r(15, 38), h = r.r(15, 36) + (r.chance(.16f) ? r.r(16, 60) : 0), za = z1 - row * 32 - 28;
            if (x1 - x - w < 12) w = x1 - x;
            m.st = S(rgb(hue[r.i(6)]) * r.r(.8f, 1.12f), M_FACADE, .9f, 0, r.i(8) / 8.f);
            m.bbox({x, 0, za}, {x + w - .3f, h, za + 28}, 4);
            x += w;
          }
      }
  }

  // ---- the East River front ----
  void east(int n, bool fine) {
    const float za = stZ(n + 1), zb = stZ(n), xw = avX(A1), xk = xw + 8, xd = EDR_X - EDR_HW, xe = EDR_X + EDR_HW;
    MB m = mb();
    Rng r(n * 53 + 9);
    m.st = S(0x434345, M_ASPHALT, .9f);
    m.quad({xw, 0, zb}, {xk, 0, zb}, {xk, 0, za}, {xw, 0, za});
    m.quad({xd, 0, zb}, {xe, 0, zb}, {xe, 0, za}, {xd, 0, za});
    auto cross_ = [](int s) { return s == 59 || s == 42 || s == 34; };
    float a = za + (cross_(n + 1) ? stHW(n + 1) : 0), b = zb - (cross_(n) ? stHW(n) : 0);
    if (cross_(n + 1)) m.quad({xk, 0, a}, {xd, 0, a}, {xd, 0, za}, {xk, 0, za});
    if (cross_(n)) m.quad({xk, 0, zb}, {xd, 0, zb}, {xd, 0, b}, {xk, 0, b});
    padPoly({{xk, a}, {xd - .02f, a}, {xd - .02f, b}, {xk, b}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
    padPoly({{xe, za}, {SHORE_E, za}, {SHORE_E, zb}, {xe, zb}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
    m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
    m.quad({SHORE_E, RIVERBED, zb}, {SHORE_E, RIVERBED, za}, {SHORE_E, CURB, za}, {SHORE_E, CURB, zb});
    const Finish conc = S(0xb8b0a0, M_STONE, .85f, 0, 1);
    m.st = conc;
    float g0 = za + (cross_(n + 1) ? 16.f : n == 59 ? 24.f : 0), g1 = zb - (cross_(n) ? 16.f : n == 33 ? 24.f : 0);
    m.bbox({EDR_X - .22f, 0, g0}, {EDR_X + .22f, .82f, g1}, 4);
    if (n >= 43 && n <= 47)
      council(n, fine);
    else if (n == 48 || n == 42 || n == 50 || n == 53) {
      lawn(xk + 4, xd - 1, a + 2, b - 2, CURB + .02f);
      for (int i = 0; i < 9; i++) grove(r.r(xk + 6, xd - 3), CURB, r.r(a + 4, b - 4), r.r(6, 10), fall(r), n * 10 + i, fine);
    } else {
      float x0 = xk + 4.6f, x1 = xd - 2, z0 = a + 1, z1 = b - 1, h = 26 + r.f() * r.f() * 90, sp = r.i(8);
      unsigned c = (const unsigned[]){0x8a5a48, 0xc8bca4, 0x9a8c7c, 0x7a4a3c, 0xb8b0a4}[r.i(5)];
      float mid = z0 + (z1 - z0) * r.r(.35f, .65f), h2 = r.r(18, 40);
      for (int k = 0; k < 2; k++) {
        float u = k ? mid + .3f : z0, v = k ? z1 : mid - .3f, H = k ? h2 : h;
        Finish f = S(k ? 0x94705c : c, M_FACADE, .9f, 0, (int)(sp + k * 3) % 8 / 8.f);
        vec3 cr[4] = {{x1, CURB, v}, {x1, CURB, u}, {x0, CURB, u}, {x0, CURB, v}};
        for (int s = 0; s < 4; s++) {
          vec3 p = cr[s], q = cr[(s + 1) % 4], d = norm(q - p);
          float w = len(q - p);
          MB g = facade(p, d, cross(d, vec3{0, 1, 0}));
          g.st = f;
          float U = (n * 4 + k * 2 + s) * 64.f;
          g.quadUV({0, 0, 0}, {w, 0, 0}, {w, H, 0}, {0, H, 0}, {U, 0, U + w, H});
        }
        m.st = S(0x5e5850, M_ROOF, .95f);
        m.quad({x0, CURB + H, v}, {x1, CURB + H, v}, {x1, CURB + H, u}, {x0, CURB + H, u});
        m.st = S(0xc8bfa8, M_STONE, .8f, 0, 1);
        m.bbox({x0 - .15f, CURB + H - .8f, u - .1f}, {x1 + .15f, CURB + H + .9f, v + .1f}, 12);
        m.bbox({x0 - .1f, CURB, u}, {x1 + .1f, CURB + 4.6f, v}, 12);
        if (fine) {
          solidBox({x0, 0, u}, {x1, CURB + H, v}, SF_BRICK);
          for (float z = u + 2; z < v - 3; z += 4.4f) {
            m.st = S(0x24343a, M_METAL, .12f, 0, .85f);
            m.bbox({x0 - .13f, CURB + .6f, z}, {x0 - .1f, CURB + 3.4f, z + 2.8f}, 60);
            m.bbox({x1 + .1f, CURB + .6f, z}, {x1 + .13f, CURB + 3.4f, z + 2.8f}, 60);
          }
          m.st = S(0x2a5a3a, M_CLOTH, .8f);
          m.box({x0 - 1.4f, CURB + 3.1f, (u + v) * .5f}, {1.3f, .1f, 1.5f});
        }
      }
    }
    if (!fine) return;
    solidBox({xk, -.5f, a}, {xd, CURB, b}, SF_CONCRETE);
    solidBox({xe, RIVERBED, za}, {SHORE_E, CURB, zb}, SF_CONCRETE);
    solidBox({EDR_X - .2f, 0, g0}, {EDR_X + .2f, .82f, g1}, SF_CONCRETE, true);
    rail({{EDR_X, .84f, g0}, {EDR_X, .84f, g1}}, SF_CONCRETE, "Drive Divider");
    for (float s : {-1.f, 1.f}) {
      line(EDR_X + s * .55f, g0, EDR_X + s * .55f, g1, .1f, 0xd8a81c);
      line(EDR_X + s * (EDR_HW - .4f), za, EDR_X + s * (EDR_HW - .4f), zb, .1f, 0xe8e4d8);
      for (float z = za + 3; z < zb - 3; z += 12) line(EDR_X + s * 3.7f, z, EDR_X + s * 3.7f, z + 3, .1f, 0xe8e4d8);
    }
    if (cross_(n)) {
      line(xk + 2, zb - .15f, xd - 5, zb - .15f, .1f, 0xd8a81c);
      for (float x = xk + 1.2f; x < xk + 1.3f; x += 1)
        for (float z = zb - 8; z < zb; z += 1.1f) line(x - 1, z, x + 1.4f, z, .5f, 0xe8e4d8);
      prop(PR_SIGNAL, {xd - .8f, 0, zb - stHW(n) - .8f}, PI / 2);
      prop(PR_SIGNAL, {xe + .6f, 0, zb + .1f - stHW(n)}, PI);
    }
    const float x = SHORE_E - .4f, ra = n == 41 ? za + 3.3f : za, rb = n == 42 ? zb - 3.3f : zb;
    {
      MB q = mb();  // the railing leaves a gap at the end of 42nd Street, where somebody built a ramp
      q.st = S(0x3c4a4a, M_METAL, .5f, 0, .3f);
      for (float y : {.4f, .72f, 1.03f}) strut(q, {x, CURB + y, ra}, {x, CURB + y, rb}, y > 1 ? .1f : .04f, .06f);
      for (float z = ra; z < rb; z += 2.53f) q.box({x, CURB + .5f, z}, {.04f, .5f, .04f}, 12);
    }
    solidBox({x - .05f, 0, ra}, {x + .05f, CURB + 1.06f, rb}, SF_METAL, true);
    rail({{x, CURB + 1.08f, ra}, {x, CURB + 1.08f, rb}}, SF_METAL, "East River Railing");
    ladder({SHORE_E, WATER_Y, za + 38}, 0, CURB - WATER_Y);
    for (float z = za + 8; z < zb - 4; z += 24) {
      prop(PR_LAMP, {xe + .7f, 0, z}, PI);
      prop(PR_BENCH, {SHORE_E - 1.6f, CURB, z + 9}, PI / 2);
      if (fabsf(z - a) > 6) prop(PR_LAMP, {xk + .6f, 0, z + 6}, PI);
      if (r.chance(.6f) && z + 15 > a + 1 && z + 15 < b - 1) prop(PR_TREE_A + r.i(3), {xk + 1.5f, CURB, z + 15});
    }
  }
  // The World Council: a marble-ended glass slab, a low hall with a saucer dome, a row of flags. Built tile by tile between 43rd and 48th Streets.
  void council(int n, bool fine) {
    MB m = mb();
    const float X0 = 1862, X1 = 1878;
    if (n == 46 || n == 45) {
      float z0 = n == 46 ? 18.f : 76, z1 = n == 46 ? 76.f : 112, H = 150;
      for (int s = 0; s < 2; s++) {
        MB q = facade({s ? X1 : X0, CURB, s ? z1 : z0}, {0, 0, s ? -1.f : 1.f}, {s ? 1.f : -1.f, 0, 0});
        float w = z1 - z0;
        q.st = S(0x6a9a94, M_CURTAIN, .15f, 0, 0);
        q.quadUV({0, 0, 0}, {w, 0, 0}, {w, H, 0}, {0, H, 0}, {z0 + 300, 0, z0 + 300 + w, H});
        q.st = S(0x8a928e, M_METAL, .5f);
        for (float y : {38.f, 78.f, 118.f}) q.bbox({0, y, 0}, {w, y + 3.4f, .12f}, 16);
      }
      m.st = S(0xe0dccf, M_STONE, .7f, 0, 1);
      if (n == 46)
        m.bbox({X0 - .3f, CURB, z0 - 1}, {X1 + .3f, H + 2, z0});
      else
        m.bbox({X0 - .3f, CURB, z1}, {X1 + .3f, H + 2, z1 + 1});
      m.bbox({X0 - .3f, H, z0}, {X1 + .3f, H + 2, z1});
      if (fine) solidBox({X0 - .3f, 0, z0 - (n == 46 ? 1 : 0)}, {X1 + .3f, H + 2, z1 + (n == 45 ? 1 : 0)}, SF_CONCRETE);
    }
    if (n == 47) {
      m.st = S(0xd8d4c6, M_STONE, .75f, 0, .4f);
      const int N = fine ? 20 : 8;
      patch(m, N, 1, [](float u, float v) {
        float z = lerp(-66, -4, u), h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
        return vec3{1885 - 0 * v, v * h, lerp(-4, -66, u) + 0 * z};
      });
      patch(m, N, 1, [](float u, float v) {
        float h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
        return vec3{1861.5f, v * h, lerp(-66, -4, u)};
      });
      patch(m, N, 1, [](float u, float v) {
        float h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
        return vec3{lerp(1885, 1861.5f, v), h, lerp(-4, -66, u)};
      });
      for (float z : {-66.f, -4.f}) m.quad({1861.5f, CURB, z}, {1885, CURB, z}, {1885, 16, z}, {1861.5f, 16, z});
      m.st = S(0x8fb0a0, M_METAL, .4f, 0, .5f);
      lathe(m, {1873, 11.0f, -38}, {0, 1, 0}, {{9, 0}, {9, 1.2f}, {8, 2.6f}, {5, 4.2f}, {.1f, 5}}, fine ? 28 : 12);
      m.st = S(0x24343a, M_METAL, .12f, 0, .85f);
      m.bbox({1861.4f, CURB + .3f, -58}, {1861.5f, 6, -12}, 60);
      if (fine) solidBox({1861.5f, 0, -66}, {1885, 11, -4}, SF_CONCRETE);
    }
    if (n == 44 || n == 43) lawn(1861, 1886, stZ(n + 1) + 6, stZ(n) - 6, CURB + .02f);
    static const unsigned fc[] = {0xb0202c, 0x1f4a8a, 0xf2c21a, 0x2a7a4a, 0xf0ece2, 0xe8641c, 0x141414, 0x5a9ad0};
    Rng r(n * 3);
    for (float z = stZ(n + 1) + 3; z < stZ(n); z += 5.2f) {
      vec3 p{1858.6f, CURB, z};
      m.st = S(0xd8d8d2, M_METAL, .4f);
      m.cyl(p, p + vec3{0, 9, 0}, .07f, .05f, fine ? 7 : 3, false);
      int a = r.i(8), b = r.i(8), k = r.i(3);
      for (int i = 0; i < 3; i++) {
        m.st = S(fc[i == 1 ? b : k ? a : r.i(8)], M_CLOTH, .8f);
        float u0 = i / 3.f, u1 = (i + 1) / 3.f;
        m.quad(p + vec3{-u0 * 1.9f, 7.6f - u0 * .5f, .12f * sinf(u0 * 6)}, p + vec3{-u1 * 1.9f, 7.6f - u1 * .5f, .12f * sinf(u1 * 6)},
               p + vec3{-u1 * 1.9f, 8.8f - u1 * .3f, .12f * sinf(u1 * 6)}, p + vec3{-u0 * 1.9f, 8.8f - u0 * .3f, .12f * sinf(u0 * 6)});
      }
    }
    if (n == 45 && fine) {
      fountainAt({1868, CURB, 132});
      say(22, {1859.4f, CURB + .5f, 124}, {0, 0, -9}, .8f);
      m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
      m.bbox({1859.4f, CURB, 114.6f}, {1859.9f, CURB + 1.5f, 124.4f}, 4);
      solidBox({1859.4f, 0, 114.6f}, {1859.9f, CURB + 1.5f, 124.4f}, SF_CONCRETE, true);
    }
  }
  void fountainAt(vec3 c) {
    MB m = mb();
    m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
    lathe(m, c, {0, 1, 0}, {{5, 0}, {5, .5f}, {5, .5f}, {4.6f, .5f}, {4.6f, .5f}, {4.6f, .1f}}, 32);
    m.st = S(0x3a7a8a, M_WATER, .06f);
    m.cyl(c, c + vec3{0, .34f, 0}, 4.6f, 4.6f, 32);
    m.st = S(0x5a7a6a, M_METAL, .4f, 0, .6f);
    lathe(m, c, {0, 1, 0}, {{.9f, .3f}, {.3f, 1.2f}, {1.4f, 2.2f}, {1.3f, 2.3f}, {.1f, 2.1f}}, 18);
    solid(SOL_CYL, c, {5, 0, 5}, 0, c.y - .2f, c.y + .5f, c.y + .5f, SF_CONCRETE);
    std::vector<vec3> p;
    for (int i = 0; i < 28; i++) {
      float a = TAU * i / 28;
      p.push_back({c.x + cosf(a) * 5, c.y + .52f, c.z + sinf(a) * 5});
    }
    rail(p, SF_CONCRETE, "Council Fountain", true);
  }
  void eastNear(int n) { east(n, true); }
  void eastFar(int n) { east(n, false); }
  // ---- printed matter: two atlas pages ----
  inline static vec4 tGreen[16], tLine[4], tStars, tSay[64], tTown[32], tRoad[8];
  // Highway sign: green (or another colour) with a white border. lines: text, size, and an optional shield before it.
  static void highway(Paint &p, unsigned bg, std::vector<std::pair<const char *, float>> lines, const char *foot = nullptr) {
    p.all(bg);
    p.frame(0xf4f4ee, 9, 5);
    float sum = 0;
    for (auto &l : lines) sum += l.second * 1.18f;
    float y0 = foot ? 52 : 8, y = y0 + (p.h - y0 - 8 + sum) * .5f;
    for (auto &l : lines) {
      y -= l.second * 1.18f;
      p.text(l.first, F_HELV, l.second, p.w * .5f, y + l.second * .56f, 0xf4f4ee, p.w - 50);
    }
    if (foot) {
      p.fill(0xf2c21a, 14, 14, p.w - 28, 44);
      p.text(foot, F_HELV, 34, p.w * .5f, 36, 0x141414, p.w - 60);
    }
  }
  static void arrow(Paint &p, unsigned c, float x, float y, float s, float a) {
    auto R_ = [&](float u, float v) { return vec2{x + (u * cosf(a) - v * sinf(a)) * s, y + (u * sinf(a) + v * cosf(a)) * s}; };
    p.poly(c, {R_(-1, -.16f), R_(.25f, -.16f), R_(.25f, .16f), R_(-1, .16f)});
    p.poly(c, {R_(.1f, -.55f), R_(1, 0), R_(.1f, .55f)});
  }
  inline static vec4 tStop, tStopBack, tYield, tYieldBack;
  void paintJersey() {
    tStop = gAtlas.add(200, 200, [](Paint &p) {
      std::vector<vec2> o;
      for (int i = 0; i < 8; i++) {
        float a = TAU * (i + .5f) / 8;
        o.push_back({100 + cosf(a) * 98, 100 + sinf(a) * 98});
      }
      p.poly(0xffffff, o);
      for (auto &q : o) q = {100 + (q.x - 100) * .93f, 100 + (q.y - 100) * .93f};
      p.poly(0xb3141b, o);
      p.text("STOP", F_COND, 76, 100, 100, 0xffffff, 160);
    });
    tStopBack = gAtlas.add(64, 64, [](Paint &p) {
      std::vector<vec2> o;
      for (int i = 0; i < 8; i++) o.push_back({32 + cosf(TAU * (i + .5f) / 8) * 31, 32 + sinf(TAU * (i + .5f) / 8) * 31});
      p.poly(0x9a9ea0, o);
    });
    tYield = gAtlas.add(200, 200, [](Paint &p) {
      p.poly(0xb3141b, {{3, 14}, {197, 14}, {100, 186}});
      p.poly(0xffffff, {{40, 36}, {160, 36}, {100, 142}});
    });
    tYieldBack = gAtlas.add(64, 64, [](Paint &p) { p.poly(0x9a9ea0, {{1, 4}, {63, 4}, {32, 60}}); });
    Atlas &A = gAtlas;
    auto G = [&](int i, std::vector<std::pair<const char *, float>> l, const char *foot = nullptr, unsigned bg = 0x0c5a3a) {
      tGreen[i] = A.add(500, 180, [&](Paint &p) { highway(p, bg, l, foot); });
    };
    G(0, {{"HUDSON BRIDGE", 56}, {"New Jersey", 48}}, "ALL LANES");
    G(1, {{"10 Avenue", 56}, {"W 57 St  Midtown", 48}}, "SIGNAL AHEAD");
    G(2, {{"Palisade Heights", 54}, {"Jersey Turnpike", 50}}, "TOLL AHEAD");
    tGreen[3] = A.add(500, 180, [](Paint &p) {
      highway(p, 0x0c5a3a, {{"West Side Hwy", 54}, {"12 Avenue", 48}}, "EXIT 1    RIGHT LANE");
      arrow(p, 0xf4f4ee, 448, 100, 30, -PI / 4);
    });
    G(4, {{"TOLL PLAZA  1/2 MILE", 44}, {"Cars $6   Trucks $6 per axle", 34}}, "QUIKTAG  ALL LANES");
    G(5, {{"Manhattan", 60}, {"W 57 St   West Side Hwy", 38}});
    G(6, {{"Boulevard East", 52}, {"Palisade Av   Bergenline Av", 38}}, "TOLLS");
    G(7, {{"HUDSON BRIDGE", 52}, {"New York City", 48}}, "SPEED LIMIT 45");
    tGreen[8] = A.add(500, 214, [](Paint &p) { highway(p, 0x0c5a3a, {{"HUDSON BRIDGE", 54}, {"New Jersey", 50}}, "TOLL BRIDGE"); });
    tLine[0] = A.add(300, 102, [](Paint &p) {
      p.all(0x1f3f7a);
      p.frame(0xf4f4ee, 5, 3);
      p.text("WELCOME TO", F_HELV, 24, 150, 78, 0xf4f4ee);
      p.text("NEW JERSEY", F_ROCK, 42, 150, 38, 0xf7d95a, 280);
    });
    tLine[1] = A.add(300, 102, [](Paint &p) {
      p.all(0x1f3f7a);
      p.frame(0xf4f4ee, 5, 3);
      p.text("WELCOME TO", F_HELV, 24, 150, 78, 0xf4f4ee);
      p.text("NEW YORK", F_ROCK, 42, 150, 38, 0xf7d95a, 280);
    });
    tLine[2] = A.add(900, 156, [](Paint &p) {
      p.text("HUDSON RIVER BRIDGE", F_COPPER, 74, 450, 108, 0x6e6452, 860);
      p.text("A.D.  MCMXXXI", F_COPPER, 44, 450, 34, 0x6e6452);
    });
    // plain lettering: text, face, ground, letters, and a second line
    struct T {
      int k;
      const char *s;
      const char *font;
      unsigned bg, fg;
      int w, h;
      const char *sub;
    };
    static const T say[] = {{1, "USS VIGILANCE", F_ROCK, 0x1f2f55, 0xf4f0e4, 500, 104, "SEA AIR AND SPACE MUSEUM"},
                            {2, "11", F_HELV, 0, 0xf0ece2, 200, 200, nullptr},
                            {3, "NO STEP", F_HELV, 0xb01c1c, 0xffffff, 120, 30, nullptr},
                            {4, "577", F_HELV, 0, 0xe8e4d8, 220, 76, nullptr},
                            {5, "AEROLINEA ATLANTICA", F_FUTURA, 0, 0x1f3f7a, 620, 44, nullptr},
                            {6, "MERIDIAN STAR", F_COPPER, 0, 0xf4f0e4, 520, 56, nullptr},
                            {7, "PASSENGER SHIP TERMINAL", F_HELV, 0x2f5f86, 0xf4f4ee, 800, 54, nullptr},
                            {8, "HUDSON TEES", F_IMPACT, 0x16402c, 0xf7e27a, 800, 62, nullptr},
                            {9, "MIDTOWN HELIPORT", F_HELV, 0x1f3f7a, 0xffffff, 540, 46, nullptr},
                            {10, "W 60 ST YARDS", F_ROCK, 0, 0xc8b8a0, 420, 64, nullptr},
                            {11, "MARINE TRANSFER STATION", F_COND, 0x3c5a4a, 0xe8e4d8, 560, 54, nullptr},
                            {12, "PIER 94  EXPO HALL", F_FUTURA, 0x2a2a30, 0xffffff, 700, 44, nullptr},
                            {13, "MARINE COMPANY 4", F_ROCK, 0x8a1c1c, 0xf7d95a, 440, 44, nullptr},
                            {14, "FIRE BOAT", F_HELV, 0, 0xffffff, 400, 46, nullptr},
                            {15, "USS VIGILANCE", F_HELV, 0x1f2f55, 0xf4f0e4, 420, 92, "ADULTS $14  KIDS $7  VETS FREE"},
                            {16, "HARBOR RING CRUISES", F_FUTURA, 0x2a7a4a, 0xffffff, 560, 64, nullptr},
                            {17, "THE RUSTY ANCHOR", F_BRUSH, 0x20303a, 0xffd060, 480, 46, nullptr},
                            {18, "TRANS-HUDSON FERRY", F_HELV, 0x1f3f8a, 0xffffff, 640, 46, nullptr},
                            {19, "TRANS-HUDSON", F_HELV, 0, 0x1f3f8a, 480, 54, nullptr},
                            {20, "TOW POUND  CASH ONLY", F_COND, 0xf2c21a, 0x141414, 560, 36, nullptr},
                            {22, "WORLD COUNCIL", F_COPPER, 0, 0x5a5444, 480, 48, nullptr},
                            {21, "ELEVENTH AV COLD STORAGE", F_ROCK, 0, 0xe8dcc0, 700, 42, nullptr},
                            {32, "KESTREL LINE", F_HELV, 0, 0xf4f4ee, 300, 60, nullptr},
                            {33, "OROSUN", F_IMPACT, 0, 0xf7e27a, 300, 60, nullptr},
                            {34, "NORDHAV", F_HELV, 0, 0xffffff, 300, 60, nullptr},
                            {35, "BLUE CAPE", F_FUTURA, 0, 0xd8ecff, 300, 60, nullptr},
                            {36, "TRANSPAC 7", F_COND, 0, 0xf4f4ee, 300, 60, nullptr},
                            {37, "MARISOL", F_BRUSH, 0, 0xffffff, 300, 60, nullptr}};
    for (auto &t : say)
      tSay[t.k] = A.add(t.w, t.h, [&](Paint &p) {
        if (t.bg) p.all(t.bg);
        float y = t.sub ? t.h * .62f : t.h * .5f, z = t.sub ? t.h * .5f : t.h * .78f;
        p.text(t.s, t.font, z, t.w * .5f, y, t.fg, t.w * .92f);
        if (t.sub) p.text(t.sub, F_HELV, t.h * .2f, t.w * .5f, t.h * .2f, t.fg, t.w * .9f);
      });
    G(9, {{"JERSEY TURNPIKE", 48}, {"Pay Toll Ahead   West  South", 34}}, "TRUCKS KEEP RIGHT");
    // the town's shop fronts and signs: name, second line, face, ground, letters, trim, script size
    struct B {
      int k;
      const char *s, *sub, *font;
      unsigned bg, fg, trim;
      int w, h;
    };
    static const B town[] = {{0, "PALCO", nullptr, F_IMPACT, 0xf0ece2, 0xd8301f, 0x1f4a8a, 300, 30},
                             {1, "PALCO MART", nullptr, F_HELV, 0xd8301f, 0xffffff, 0xffffff, 440, 30},
                             {4, "THE CHROMIUM DINER", "OPEN 24 HOURS", F_BRUSH, 0, 0xff4060, 0, 640, 80},
                             {5, "SUDZ  CAR WASH", nullptr, F_IMPACT, 0x1f5fb0, 0xffffff, 0xf2c21a, 480, 86},
                             {8, "FOODARAMA", nullptr, F_ROCK, 0xb01c1c, 0xffffff, 0xf2c21a, 380, 60},
                             {9, "HUDSON CARPETS", nullptr, F_COND, 0xf2c21a, 0x141414, 0x141414, 380, 60},
                             {10, "TV BARN", nullptr, F_IMPACT, 0x141414, 0xf2c21a, 0xd8301f, 380, 60},
                             {11, "SOL Y MAR BAKERY", nullptr, F_BRUSH, 0x2a7a8a, 0xffffff, 0xf7e27a, 380, 60},
                             {12, "DISCOUNT LIQUORS", nullptr, F_HELV, 0x1f5a34, 0xffffff, 0xffffff, 380, 60},
                             {13, "NAIL PALACE", nullptr, F_COPPER, 0xd86a9a, 0xffffff, 0xffffff, 380, 60},
                             {14, "MARINO'S PIZZA", nullptr, F_ROCK, 0xf0ece2, 0xb01c1c, 0x1f5a34, 380, 60},
                             {16, "ST. BRENDAN", "SUNDAY  8  10  NOON", F_COPPER, 0x2a2a30, 0xf0ece2, 0xc8b070, 260, 130},
                             {18, "PALISADE HEIGHTS ENGINE CO. 3", nullptr, F_ROCK, 0, 0x5a1c14, 0, 700, 40},
                             {19, "TRI-COUNTY COLLISION", "FREE ESTIMATES  24 HR TOWING", F_COND, 0x2a4a86, 0xffffff, 0xf2c21a, 760, 40},
                             {20, "HONEST GUS", "NO CREDIT?  NO PROBLEM!", F_IMPACT, 0xf2c21a, 0xb01c1c, 0x1f3f9a, 560, 82},
                             {21, "MIDTOWN VIEW", "PALISADE HEIGHTS PARKS DEPT", F_FUTURA, 0x3a4a3a, 0xf0ece2, 0xc8b070, 280, 140},
                             {23, "GARDEN STATE EXPORT", "CARS BOUGHT  NO QUESTIONS", F_COND, 0x24303a, 0xf2c21a, 0xf2c21a, 340, 56},
                             {24, "WEEHAWK TERMINAL WAREHOUSE", nullptr, F_ROCK, 0, 0xf0e4c8, 0, 1000, 46},
                             {25, "CLIFFSIDE MARINA", "BAIT  FUEL  SLIPS", F_BRUSH, 0x1f3f5a, 0xffffff, 0xf2c21a, 380, 40},
                             {30, "EAT", "BREAKFAST ALL DAY   PIE ALL NIGHT", F_IMPACT, 0x1f6a72, 0xfff2d8, 0xffd060, 420, 120},
                             {28, "HARGROVE OIL", nullptr, F_HELV, 0, 0x1f4a8a, 0, 400, 100}};
    for (auto &t : town)
      tTown[t.k] = A.add(t.w, t.h, [&](Paint &p) {
        if (t.bg) {
          p.all(t.bg);
          if (t.h > 50) p.frame(t.trim, 5, 3);
        }
        p.text(t.s, t.font, t.sub ? t.h * .50f : t.h * .70f, t.w * .5f, t.sub ? t.h * .62f : t.h * .5f, t.fg, t.w * .9f);
        if (t.sub) p.text(t.sub, F_HELV, t.h * .20f, t.w * .5f, t.h * .21f, t.bg ? t.trim : t.fg, t.w * .88f);
      });
    tTown[2] = A.add(180, 135, [](Paint &p) {
      p.all(0xf0ece2);
      p.fill(0xd8301f, 0, 88, 180, 47);
      p.text("PALCO", F_IMPACT, 40, 90, 111, 0xffffff);
      p.text("REG  1.39", F_HELV, 28, 90, 64, 0x141414, 164);
      p.text("SUP  1.57", F_HELV, 28, 90, 26, 0x141414, 164);
    });
    tTown[3] = A.add(320, 240, [](Paint &p) {
      p.all(0x2f7a86);
      p.frame(0xf7e27a, 8, 6);
      star(p, 0xf7e27a, 262, 190, 34, 5);
      p.text("SKYVIEW", F_BRUSH, 78, 150, 170, 0xffffff, 280);
      p.text("MOTOR LODGE", F_HELV, 30, 160, 108, 0xffffff, 280);
      p.fill(0xd8301f, 24, 26, 272, 48);
      p.text("POOL  CABLE  VACANCY", F_COND, 32, 160, 50, 0xffffff, 256);
    });
    tTown[17] = A.add(1000, 230, [](Paint &p) {
      p.text("PALISADE", F_ROCK, 108, 500, 166, 0x1f3f6a, 960);
      p.text("HEIGHTS", F_ROCK, 108, 500, 56, 0x1f3f6a, 960);
    });
    tTown[22] = A.add(280, 326, [](Paint &p) {
      p.all(0xf0ece2);
      p.fill(0x8a4a38, 0, 250, 280, 76);
      p.text("HEIGHTS PLAZA", F_ROCK, 36, 140, 288, 0xffffff, 260);
      static const char *s[] = {"FOODARAMA", "HUDSON CARPETS", "TV BARN", "SOL Y MAR", "LIQUORS"};
      static const unsigned c[] = {0xb01c1c, 0x141414, 0x1f3f9a, 0x2a7a8a, 0x1f5a34};
      for (int i = 0; i < 5; i++) {
        p.fill(c[i], 12, 204 - i * 48.f, 256, 40);
        p.text(s[i], F_HELV, 26, 140, 224 - i * 48.f, 0xffffff, 240);
      }
    });
    tTown[26] = A.add(1000, 142, [](Paint &p) { p.text("MONTALVO COFFEE", F_ROCK, 112, 500, 74, 0xff3a28, 980); });
    tTown[27] = A.add(260, 260, [](Paint &p) {
      p.poly(0xff3a28, {{40, 130}, {60, 34}, {160, 34}, {180, 130}});
      p.fill(0xff3a28, 20, 16, 180, 12);
      for (int i = 0; i < 20; i++) {
        float a = -1.4f + 2.8f * i / 19;
        p.disc(0xff3a28, 180 + cosf(a) * 32, 88 + sinf(a) * 30, 8);
      }
      for (int k = 0; k < 3; k++)
        for (int i = 0; i < 40; i++) {
          float v = i / 39.f;
          p.disc(0xffe0b0, 70 + k * 40 + sinf(v * 7 + k) * 10, 148 + v * 92, 5.5f - v * 2);
        }
    });
    tTown[29] = A.add(1000, 208, [](Paint &p) { p.text("Sparkle Cola", F_BRUSH, 190, 500, 108, 0xff2a2a, 980); });
    tRoad[0] = A.add(140, 140, [](Paint &p) {
      p.poly(0x141414, {{70, 2}, {138, 70}, {70, 138}, {2, 70}});
      p.poly(0xf2c21a, {{70, 8}, {132, 70}, {70, 132}, {8, 70}});
      for (int i = 0; i < 24; i++) {
        float t = i / 23.f;
        p.disc(0x141414, 70 + sinf(t * TAU) * 16, 34 + t * 66, 5);
      }
      arrow(p, 0x141414, 70, 104, 14, PI / 2);
    });
    tRoad[1] = A.add(700, 88, [](Paint &p) {
      p.all(0xf2c21a);
      p.frame(0x141414, 6, 4);
      p.text("PALISADE MX  QUARRY RACEWAY", F_IMPACT, 50, 350, 44, 0x141414, 650);
    });
    tRoad[2] = A.add(900, 56, [](Paint &p) {
      p.all(0x14402c);
      p.text("HUDSON BRIDGE    TOLL PLAZA", F_HELV, 40, 450, 28, 0xf4f4ee, 860);
    });
    tRoad[3] = A.add(260, 80, [](Paint &p) {
      p.all(0x0c0c0e);
      p.text("CASH  $6.00", F_COND, 50, 130, 40, 0xffb030, 240);
    });
    tRoad[4] = A.add(260, 80, [](Paint &p) {
      p.all(0x5a2a8a);
      p.text("QUIKTAG", F_HELV, 46, 130, 40, 0xffffff, 230);
    });
    tStars = A.add(270, 500, [](Paint &p) {
      for (int i = 0; i < 13; i++) p.fill(i & 1 ? 0xf0ece2 : 0xb0202c, i * 270.f / 13, 0, 270 / 13.f + .5f, 500);
      float cw = 270 * 7 / 13.f, ch = 200;
      p.fill(0x26356a, 0, 500 - ch, cw, ch);
      for (int r = 0; r < 11; r++)
        for (int c = 0; c < 9; c++)
          if (!((r + c) & 1)) star(p, 0xf0ece2, (c + 1) * cw / 10, 500 - ch + (r + 1) * ch / 12, 6.4f, 5, .42f, 0);
    });
  }
  void waterFar() {
    MB m = mb();
    m.st = S(0x2a4a50, M_RIVER, .05f, 0, .3f);
    for (float x = -3400; x < 3400; x += 200)
      if (x < SHORE_W || x + 200 > SHORE_E)
        for (float z = -3000; z < 3000; z += 200) m.quad({x, WATER_Y, z + 200}, {x + 200, WATER_Y, z + 200}, {x + 200, WATER_Y, z}, {x, WATER_Y, z});
    horizon();
  }
