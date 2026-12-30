  // ---- before the houses of a city pack: the driveway each has, and what is planted along its front ----
  // The strips are laid by driveways() in tools/city_bake.py. Which of its tries it took is not in the pack: found again on the land itself, by the same rule.
  struct Drive {
    vec2 a, out;  // on the line of the wall, and away from it
    float half, from, to;  // its half width; where along `out` a car may stand
    float x;      // of its middle along the wall
    vec2 at(float d, float side) const { return a + out * d + vec2{-out.y, out.x} * side; }
  };
  static bool houseDrive(const TownHouse &h, Drive &d) {
    if (h.kind != TB_HOUSE || h.y0 > 0 || h.p.size() < 3 || h.main >= (int)h.p.size() || gTown.looks[h.look].has("home")) return false;
    const vec2 s = h.p[(h.main + 1) % h.p.size()], t = h.p[h.main];
    const float w = len(t - s);
    if (w < 3) return false;
    const vec2 u = (t - s) * (1 / w), out{-u.y, u.x};
    const auto lot = [&](vec2 p) { return gTown.at(p.x, p.y) == TC_LOT; };
    if (const auto &p = h.plan; p.style) {  // where the city's map has it
      if (p.driveHalf <= 0) return false;
      const bool gate = p.gate != 255;
      d = {s + u * p.driveX + out * p.driveZ, out, p.driveHalf, 0, 0, p.driveX};
      if (!gate && !lot(d.at(1.2f, 0))) d.a = d.a + out * 6.f;  // no room beside the house: it ends at the line of the front
      if (!lot(d.at(1.2f, 0)) || !lot(d.at(3, 0)) || !lot(d.at(1.6f, std::min(.9f, d.half - .3f))) || !lot(d.at(1.6f, -std::min(.9f, d.half - .3f)))) return false;
      while (d.to < 32 && lot(d.at(d.to + .5f, 0))) d.to += .5f;
      while (d.from > -6 && !gate && lot(d.at(d.from - .5f, 0))) d.from -= .5f;
      // A neighbour's asphalt can continue behind the end of a parking space.
      if (d.from < 0 && inWalls(d.at(d.from * .5f, 0), out, {.45f - d.from * .5f, .95f}, h.p)) d.from = 0;
      if (gate || d.from == 0) d.from = .7f;
      const TownClass e = gTown.at(d.at(d.to + .8f, 0).x, d.at(d.to + .8f, 0).y);
      d.to -= e == TC_ROAD || e == TC_SETT ? 1.2f : .35f;
      d.to = std::min(d.to, 27.f);  // a long one: the cars stand near the house
      return d.to > d.from + 3;
    }
    const float g = houseFront(h, w).x;
    for (int k = 0; k < (g > 0 ? 1 : 2); k++) {
      const float x = g > 0 ? .7f + g / 2 : k ? -1.9f : w + 1.9f, half = g > 3 && h.era == TA_NEW ? 2.6f : g > 0 ? g / 2 + .05f : 1.35f, back = g > 0 ? .7f : -5.4f;
      d = {s + u * x, out, half, 0, 0, x};
      if (!lot(d.at(1.2f, 0)) || !lot(d.at(3, 0)) || !lot(d.at(1.6f, half - .3f)) || !lot(d.at(1.6f, .3f - half))) continue;
      if (lot(d.at(1.6f, half + .7f)) && lot(d.at(1.6f, -half - .7f))) continue;  // some yard of asphalt
      while (d.to < 32 && lot(d.at(d.to + .5f, 0))) d.to += .5f;
      while (d.from > back && lot(d.at(d.from - .5f, 0))) d.from -= .5f;
      if (g > 0) d.from = back;
      const TownClass e = gTown.at(d.at(d.to + .8f, 0).x, d.at(d.to + .8f, 0).y);
      d.to -= e == TC_ROAD || e == TC_SETT ? 1.2f : .35f;  // nobody parks across the pavement
      return d.to < 28;
    }
    return false;
  }

  // Whether a car at p, nose or tail along f, half as long and wide as h, touches a building.
  static bool inWalls(vec2 p, vec2 f, vec2 h, const std::vector<vec2> &wall) {
    bool in = false;  // the car altogether inside
    vec2 a;
    for (size_t i = 0, n = wall.size(); i <= n; i++) {
      const vec2 e = wall[i % n] - p, b{dot(e, f), dot(e, vec2{-f.y, f.x})};
      if (i) {
        float t0 = 0, t1 = 1;
        for (int k = 0; k < 2; k++) {
          const float o = k ? a.y : a.x, d = (k ? b.y : b.x) - o, w = k ? h.y : h.x;
          if (fabsf(d) < 1e-5f) {
            if (fabsf(o) > w) t1 = -1;
            continue;
          }
          const float x = (-w - o) / d, y = (w - o) / d;
          t0 = std::max(t0, std::min(x, y)), t1 = std::min(t1, std::max(x, y));
        }
        if (t0 <= t1) return true;
        if ((a.y > 0) != (b.y > 0) && a.x + (b.x - a.x) * -a.y / (b.y - a.y) > 0) in = !in;
      }
      a = b;
    }
    return in;
  }

  // ---- planting along the front ----
  struct Bed {  // from a to b along the wall (or the porch), the street on the side of out
    const TownHouse *h;
    vec2 a, b, out;
    float x0, x1;     // the part of it to plant
    std::vector<vec2> gap;  // from, to: a door, steps, a garage
  };
  std::vector<Bed> bed;  // found while the houses are built, planted by townYards()
  // Loose, bare in winter: hydrangea, spirea and the like.
  void shrub(vec3 c, float r, float h, Rng &q) {
    MB m = mb();
    const int n = 9 + (int)(r * 9);
    for (int i = 0; i < n; i++) {
      const float y = 1 - 1.15f * (i + .5f) / n, t = i * 2.39996f + q.r(-.3f, .3f), k = q.r(.84f, 1.16f), s = r * q.r(.50f, .66f);
      const vec3 d{cosf(t) * sqrtf(std::max(0.f, 1 - y * y)), std::max(y, .05f), sinf(t) * sqrtf(std::max(0.f, 1 - y * y))}, o = c + vec3{d.x * r * .45f, h * (.12f + .42f * d.y), d.z * r * .45f};
      const vec3 g = norm(d + vec3{0, .55f, 0} + q.dir() * .25f), w = norm(cross(g, norm(d + q.dir() * .5f)));
      m.st = S(vec3{.12f * k, .20f * (2 - k), .05f}, M_LEAF, .9f, 0, LEAF_BOUGH);
      leafCard(m, o - g * (s * .3f), g * (s * 1.7f), w * (s * .9f), cross(w, g) * (s * .25f), [&](vec3 v) { return norm((v - c) * .8f + vec3{0, .3f, 0}); }, [&](vec3 v) { return lerp(.45f, 1.f, sat((v.y - c.y) / h)); }, .30f + .6f * i / n);
    }
  }
  // Clipped or half wild evergreens: a closed dome with a ragged skin.
  void evergreen(vec3 c, float r, float h, unsigned col, float ragged, Rng &q) {
    MB m = mb();
    const int seg = 8, ring = 4;
    const float k = q.r(.85f, 1.15f), turn = q.r(0, 1);
    m.st = S(rgb(col) * k, M_LEAF, .9f, 0, 1);
    const uint32_t v0 = (uint32_t)mesh.v.size();
    float wob[8];
    for (float &w : wob) w = q.r(.90f, 1.08f);
    for (int j = 0; j <= ring; j++)
      for (int i = 0; i <= seg; i++) {
        const float a = (j / (float)ring) * PI * .5f, t = TAU * i / seg + turn, R = (j ? cosf(a) : .82f) * wob[i % seg], y = j ? sinf(a) * .94f + .06f : -.12f;  // drawn in at the foot
        const vec3 n{cosf(t) * cosf(a), .25f + sinf(a), sinf(t) * cosf(a)};
        m.vert(c + vec3{cosf(t) * R * r, y * h, sinf(t) * R * r}, norm(n), {t * r * 1.2f, y * h * 1.2f});
        mesh.v.back().c[3] = (uint8_t)(110 + 145 * sat(y));
      }
    for (int j = 0; j < ring; j++)
      for (int i = 0; i < seg; i++) {
        const uint32_t e = v0 + j * (seg + 1) + i;
        m.tri(e, e + seg + 1, e + seg + 2), m.tri(e, e + seg + 2, e + 1);
      }
    const int n = 5 + (int)(ragged * 8);
    for (int i = 0; i < n; i++) {
      const float t = i * 2.39996f + turn, a = q.r(.15f, 1.3f), s = r * lerp(.28f, .62f, ragged);
      const vec3 d{cosf(t) * cosf(a), sinf(a), sinf(t) * cosf(a)}, o = c + vec3{d.x * r, d.y * h, d.z * r} * .86f, g = norm(d + vec3{0, .5f, 0} + q.dir() * .3f), w = norm(cross(g, d + vec3{.01f, 0, .02f}));
      m.st = S(rgb(col) * (k * q.r(.95f, 1.3f)), M_LEAF, .9f, 0, LEAF_FIR);
      leafCard(m, o, g * s, w * (s * .45f), d * (s * .12f), [&](vec3) { return norm(d + vec3{0, .3f, 0}); }, [&](vec3) { return lerp(.6f, 1.f, d.y); }, 1);
    }
  }
  void clipped(vec2 a, vec2 b, float half, float h, unsigned col, Rng &q, float foot = CURB) {  // a hedge from a to b
    const vec2 d = b - a, u = norm(d), v{-u.y, u.x};
    const float L = len(d);
    const int n = std::max(1, (int)(L / 1.2f));
    MB m = mb();
    m.st = S(rgb(col) * q.r(.88f, 1.12f), M_LEAF, .9f, 0, 1);
    const auto row = [&](float s, float y, vec3 nn, float sh, int i) {
      const vec2 p = a + d * ((float)i / n) + v * s;
      m.vert({p.x, foot + y + ((i * 7 + 3) % 5 - 2) * .012f, p.y}, nn, {L * i / n * 1.1f, (y + s) * 1.1f});
      mesh.v.back().c[3] = (uint8_t)(255 * sh);
    };
    const vec3 V{v.x, 0, v.y}, Y{0, 1, 0};
    struct Ring_ {
      float s, y;
      vec3 n;
      float sh;
    } r[] = {{-half * .9f, -.1f, -V, .42f}, {-half, h * .85f, norm(Y * .3f - V), .85f}, {-half * .75f, h, norm(Y - V * .3f), 1}, {half * .75f, h, norm(Y + V * .3f), 1}, {half, h * .85f, norm(Y * .3f + V), .85f}, {half * .9f, -.1f, V, .42f}};
    const uint32_t v0 = (uint32_t)mesh.v.size();
    for (auto &e : r)
      for (int i = 0; i <= n; i++) row(e.s, e.y, e.n, e.sh, i);
    for (int j = 0; j < 5; j++)
      for (int i = 0; i < n; i++) {
        const uint32_t e = v0 + j * (n + 1) + i;
        m.tri(e, e + n + 1, e + n + 2), m.tri(e, e + n + 2, e + 1);
      }
    for (int e = 0; e < 2; e++) {  // its ends
      const uint32_t w = (uint32_t)mesh.v.size();
      for (auto &z : r) row(z.s, z.y, vec3{u.x, 0, u.y} * (e ? 1.f : -1.f), z.sh, e ? n : 0), mesh.v.back().uv = {z.s * 1.1f, z.y * 1.1f};
      for (uint32_t i = 1; i < 5; i++) m.tri(w, w + i, w + i + 1);
    }
    for (int i = 0; i < n * 2; i++) {
      const vec2 p = a + d * ((i + q.r(.2f, .8f)) / (n * 2)) + v * q.r(-half, half) * .7f;
      const vec3 g = norm(vec3{q.r(-.5f, .5f), 1, q.r(-.5f, .5f)}), w = norm(cross(g, q.dir()));
      const float s = q.r(.16f, .26f);
      m.st = S(rgb(col) * q.r(.95f, 1.3f), M_LEAF, .9f, 0, LEAF_FIR);
      leafCard(m, {p.x, foot + h * .93f, p.y}, g * s, w * (s * .5f), {0, 0, 0}, [&](vec3) { return Y; }, [&](vec3) { return 1.f; }, 1);
    }
  }
  static bool green(vec2 p) {
    const TownClass k = gTown.at(p.x, p.y);
    return k == TC_YARD || k == TC_GRASS;
  }
  // Three houses in four. Everything stands on the ground: heights come with drape().
  void townYards(const TownTile &t) {
    static const unsigned dark[] = {0x33452a, 0x3a4d2c, 0x2e4030, 0x46562f};
    for (auto &b : bed) {
      Rng q((uint32_t)b.h->seed * 53 + 11);
      if (!q.chance(.76f)) continue;
      const vec2 u = norm(b.b - b.a);
      const int age = houseAge(*b.h), style = q.i(4);  // 0 clipped balls, 1 a hedge, 2 and 3 of everything
      const float deep = q.r(1.05f, 1.45f);
      const bool mulch = q.chance(age == TA_OLD ? .55f : .85f);
      const unsigned soil = age == TA_NEW && q.chance(.5f) ? 0x2c2320 : 0x40322a, col = dark[q.i(4)];
      std::vector<vec2> run{{b.x0, b.x1}};
      for (vec2 g : b.gap) {
        std::vector<vec2> o;
        for (vec2 r : run) {
          if (g.y <= r.x || g.x >= r.y) {
            o.push_back(r);
            continue;
          }
          if (g.x > r.x) o.push_back({r.x, g.x});
          if (g.y < r.y) o.push_back({g.y, r.y});
        }
        run = o;
      }
      const auto at = [&](float x, float z) { return b.a + u * x + b.out * z; };
      const auto fits = [&](float x, float z, float r) {
        for (vec2 e : {vec2{x - r, z}, vec2{x + r, z}, vec2{x, z + r}})
          if (!green(at(e.x, e.y))) return false;
        for (auto &f : t.fixed)
          if (len(f.p - at(x, z)) < r + .3f) return false;
        return true;
      };
      for (vec2 r : run) {
        while (r.y - r.x > .8f && !fits(r.x + .4f, deep * .5f, deep * .5f)) r.x += .3f;  // a drive runs in from the side
        while (r.y - r.x > .8f && !fits(r.y - .4f, deep * .5f, deep * .5f)) r.y -= .3f;
        if (r.y - r.x < .9f) continue;
        if (mulch) {
          MB m = mb();
          m.st = S(rgb(soil) * q.r(.9f, 1.1f), M_ROOF, .95f);
          const int n = std::max(1, (int)((r.y - r.x) / 1.3f));
          const uint32_t v0 = (uint32_t)mesh.v.size();
          for (int i = 0; i <= n; i++) {
            const float x = lerp(r.x, r.y, (float)i / n), z = deep * (i == 0 || i == n ? .72f : q.r(.92f, 1.08f));
            for (float e : {0.f, z}) {
              const vec2 p = at(x, e);
              m.vert({p.x, CURB + (e > 0 ? .015f : .05f), p.y}, {0, 1, 0}, {p.x, p.y});
            }
          }
          const bool up = cross(mesh.v[v0 + 2].p - mesh.v[v0].p, mesh.v[v0 + 1].p - mesh.v[v0].p).y > 0;
          for (int i = 0; i < n; i++) {
            const uint32_t e = v0 + i * 2;
            up ? (m.tri(e, e + 2, e + 1), m.tri(e + 1, e + 2, e + 3)) : (m.tri(e, e + 1, e + 2), m.tri(e + 1, e + 3, e + 2));
          }
        }
        const auto put = [&](float x, float z) { const vec2 p = at(x, z); return vec3{p.x, CURB, p.y}; };
        if (style == 1 && r.y - r.x > 1.6f) {
          clipped(at(r.x + .15f, .62f), at(r.y - .15f, .62f), .30f, q.r(.65f, .95f), col, q);
          continue;
        }
        float x = r.x;
        for (int k = 0; x < r.y; k++) {
          const bool ball = style == 0 || q.chance(.45f);
          float R = ball ? q.r(.34f, .55f) : q.r(.42f, .68f), H = R * (ball ? q.r(1.35f, 1.8f) : q.r(1.3f, 1.75f));
          H = std::min(H, 1.1f);  // below the windows
          x += R;
          if (x + R > r.y + .1f) break;
          const float z = std::max(R + .12f, q.r(.45f, .75f));
          if (q.chance(style == 0 ? .95f : .84f) && fits(x, z, R * .8f)) {
            if (style != 0 && k == 0 && r.x <= b.x0 + .01f && q.chance(.30f)) evergreen(put(x, z), .36f, q.r(1.7f, 2.5f), 0x33432b, .8f, q);  // a column at the corner of the house
            else if (ball) evergreen(put(x, z), R, H, dark[q.i(4)], style == 0 ? .15f : .8f, q);
            else shrub(put(x, z), R, H, q);
          }
          x += R + q.r(.08f, style == 0 ? .35f : .45f);
        }
        if (mulch && q.chance(.6f)) {  // perennials along the edge
          MB m = mb();
          const int time = homeTime(gEnv.day);
          for (float x = r.x + .3f; x < r.y - .25f; x += q.r(.42f, .95f))
            if (q.chance(.75f) && fits(x, deep - .2f, .15f)) leaves(m, put(x, deep - q.r(.18f, .3f)), q.r(.17f, .3f), time == HT_GREEN && q.chance(.6f), q);
        }
      }
      Drive d;
      if (houseDrive(*b.h, d) && q.chance(.3f) && d.to > 5) {  // one more at the mouth of the drive
        const float s = q.chance(.5f) ? 1.f : -1.f, R = q.r(.42f, .62f);
        const vec2 p = d.at(d.to - q.r(1.2f, 2.f), s * (d.half + R + .25f));
        bool ok = green(p) && green(p + d.out * (R + .6f)) && green(p + vec2{d.out.y, -d.out.x} * (R * s)) && green(p - vec2{d.out.y, -d.out.x} * (R * s));
        for (auto &f : t.fixed) ok &= len(f.p - p) > R + .5f;
        if (ok) q.chance(.5f) ? shrub({p.x, CURB, p.y}, R, R * 1.5f, q) : evergreen({p.x, CURB, p.y}, R, R * 1.5f, col, .5f, q);
      }
    }
    bed.clear();
  }
