// Part of struct Kit, included by world_kit.h.
  // ---- the river, the bridge and New Jersey --------------------------------
  // A line through the world with distances and sideways vectors; roads, railings and cables are swept along it.
  struct Way {
    std::vector<vec3> p, s;
    std::vector<float> d;
    float len_ = 0;  // s: unit vector to the right of travel, stretched on the outside of bends so that offsets stay parallel
    explicit Way(std::vector<vec3> q) : p(std::move(q)) {
      size_t n = p.size();
      s.resize(n);
      d.assign(n, 0);
      for (size_t i = 0; i < n; i++) {
        vec3 a = i ? norm(flat(p[i] - p[i - 1])) : vec3{0, 0, 0}, b = i + 1 < n ? norm(flat(p[i + 1] - p[i])) : vec3{0, 0, 0};
        if (!i) a = b;
        if (i + 1 == n) b = a;
        vec3 t = norm(a + b);
        float k = 1 / std::max(.5f, dot(t, a));
        s[i] = vec3{-t.z, 0, t.x} * k;
        if (i) d[i] = d[i - 1] + len(p[i] - p[i - 1]);
      }
      len_ = d.back();
    }
    vec3 at(float q, vec3 *dir = nullptr) const {
      size_t i = 1;
      while (i + 1 < p.size() && d[i] < q) i++;
      vec3 e = p[i] - p[i - 1];
      if (dir) *dir = norm(e);
      return p[i - 1] + e * ((q - d[i - 1]) / std::max(1e-4f, d[i] - d[i - 1]));
    }
    vec3 off(size_t i, float o, float y = 0) const { return p[i] + s[i] * o + vec3{0, y, 0}; }
    // Distance on the map from a point to the line; y gets the height there.
    float dist(vec3 q, float *y = nullptr) const {
      float bd = 1e9f;
      for (size_t i = 1; i < p.size(); i++) {
        vec3 a = p[i - 1], e = p[i] - a;
        float t = sat(((q.x - a.x) * e.x + (q.z - a.z) * e.z) / std::max(1e-5f, e.x * e.x + e.z * e.z)), dx = q.x - a.x - e.x * t, dz = q.z - a.z - e.z * t,
              D = dx * dx + dz * dz;
        if (D < bd) {
          bd = D;
          if (y) *y = a.y + e.y * t;
        }
      }
      return sqrtf(bd);
    }
  };
  // Rectangular bar between two points: w across (level), h upright.
  static void strut(MB &m, vec3 a, vec3 b, float w, float h, bool caps = false) {
    vec3 d = norm(b - a), r = fabsf(d.y) > .99f ? vec3{0, 0, 1} : norm(cross(d, vec3{0, 1, 0})), u = cross(r, d);
    vec3 R_ = r * (w * .5f), U = u * (h * .5f);
    m.quad(a - R_ + U, a + R_ + U, b + R_ + U, b - R_ + U);
    m.quad(a + R_ - U, a - R_ - U, b - R_ - U, b + R_ - U);
    m.quad(a + R_ + U, a + R_ - U, b + R_ - U, b + R_ + U);
    m.quad(a - R_ - U, a - R_ + U, b - R_ + U, b - R_ - U);
    if (caps) {
      m.quad(a - R_ - U, a + R_ - U, a + R_ + U, a - R_ + U);
      m.quad(b + R_ - U, b - R_ - U, b - R_ + U, b + R_ + U);
    }
  }
  // Single flat strip between two points, for things seen from afar.
  static void strip(MB &m, vec3 a, vec3 b, vec3 n, float w) {
    vec3 s = norm(cross(b - a, n)) * (w * .5f);
    m.quad(a - s, a + s, b + s, b - s);
  }
  // Collision under a sloping line from a to b: the top runs from a.y + up to b.y + up, the underside is down below the lower end.
  int slope(vec3 a, vec3 b, float hw, float down, float up, int surf, bool thin = false, float grow = 0) {
    vec3 e = flat(b - a);
    float L = len(e);
    if (L < .01f) return -1;
    float g = (b.y - a.y) / L, yaw = atan2f(e.z, e.x);
    vec3 c = (a + b) * .5f;
    float hl = L * .5f + grow, lo = std::min(a.y, b.y) - fabsf(g) * grow + up, hi = std::max(a.y, b.y) + fabsf(g) * grow + up;
    if (hi - lo < .004f) return solid(SOL_BOX, c, {hl, 0, hw}, yaw, lo - up - down, hi, hi, surf, thin);
    return solid(SOL_WEDGE, c, {hl, 0, hw}, g >= 0 ? yaw : yaw + PI, lo - up - down, lo, hi, surf, thin);
  }
  // A strip of surface between two offsets to the right of a line.
  void ribbon(const Way &w, size_t i0, size_t i1, float a, float b, float y, Finish f) {
    MB m = mb();
    m.st = f;
    for (size_t i = i0; i < i1; i++) m.quad(w.off(i, b, y), w.off(i + 1, b, y), w.off(i + 1, a, y), w.off(i, a, y));
  }
  // Wall swept along a line: th thick, from y0 to y1 above it.
  void wall(const Way &w, size_t i0, size_t i1, float o, float th, float y0, float y1, Finish f, Finish cap) {
    MB m = mb();
    float a = o - th * .5f, b = o + th * .5f;
    for (size_t i = i0; i < i1; i++) {
      m.st = f;
      m.quad(w.off(i, b, y0), w.off(i + 1, b, y0), w.off(i + 1, b, y1), w.off(i, b, y1));
      m.quad(w.off(i + 1, a, y0), w.off(i, a, y0), w.off(i, a, y1), w.off(i + 1, a, y1));
      m.st = cap;
      m.quad(w.off(i, b, y1), w.off(i + 1, b, y1), w.off(i + 1, a, y1), w.off(i, a, y1));
    }
  }
  // Painted line along a road; dash > 0 breaks it into dashes with gaps.
  void stripe(const Way &w, float s0, float s1, float o, float wd, unsigned c, float dash = 0, float gap = 0, float y = .016f) {
    MB m = mb();
    m.st = S(c, M_PAINT, .7f);
    float s = s0;
    while (s < s1 - .2f) {
      float e = dash > 0 ? std::min(s1, s + dash) : s1;
      for (float q = s; q < e - .05f;) {
        float r = std::min(e, q + 4);
        vec3 da, db, a = w.at(q, &da), b = w.at(r, &db);
        vec3 na = norm(vec3{-da.z, 0, da.x}), nb = norm(vec3{-db.z, 0, db.x}), u{0, y, 0};
        a += na * o + u;
        b += nb * o + u;
        m.quad(a + na * (wd * .5f), b + nb * (wd * .5f), b - nb * (wd * .5f), a - na * (wd * .5f));
        q = r;
      }
      s = e + (dash > 0 ? gap : 1e9f);
    }
  }
  // Four-cornered plate of thickness th, corners counter-clockwise seen from its top.
  static void plate(MB &m, vec3 a, vec3 b, vec3 c, vec3 d, float th) {
    vec3 n = norm(cross(b - a, c - a)) * th;
    m.quad(a, b, c, d);
    m.quad(d - n, c - n, b - n, a - n);
    m.quad(a - n, b - n, b, a);
    m.quad(b - n, c - n, c, b);
    m.quad(c - n, d - n, d, c);
    m.quad(d - n, a - n, a, d);
  }
  // Rows of windows on a wall. o: bottom left, r: along it, n: out of it.
  void panes(vec3 o, vec3 r, vec3 n, float w, int nx, int ny, float ww, float wh, float y0, float fh, int seed, unsigned trim = 0) {
    MB m = facade(o, r, n);
    float bw = w / std::max(1, nx);
    for (int j = 0; j < ny; j++)
      for (int i = 0; i < nx; i++) {
        float x = i * bw + (bw - ww) * .5f, y = y0 + j * fh, u = i * 3.1f + (3.1f - ww) * .5f + seed * 31.f;
        if (trim) {
          m.st = S(trim, M_WOOD, .7f, 0, .1f);
          m.bbox({x - .1f, y - .12f, 0}, {x + ww + .1f, y + wh + .1f, .04f}, 16);
        }
        m.st = S(0xffffff, M_WINDOW, .1f);
        m.quadUV({x, y, .045f}, {x + ww, y, .045f}, {x + ww, y + wh, .045f}, {x, y + wh, .045f}, {u, y, u + ww, y + wh});
      }
  }
  // Ship's hull, stern at local x = 0 and bow at x = L; heights are the world's. Red below the waterline.
  static void hull(MB &m, float L, float B, float yd, float rake, Finish paint, unsigned boot, int n, float full = .66f, float sheer = 0, float stern = .8f) {
    auto P = [&](float t, float v, float s) {
      float f = full - .10f * (1 - v), q = t < f ? 0 : (t - f) / (1 - f),
            w = B * .5f * powf(std::max(0.f, 1 - q * q), lerp(1.15f, .7f, v)) * lerp(stern, 1, smooth(0, .14f, t)) * lerp(.86f, 1, smooth(0, .4f, v));
      return vec3{t * (L - rake * (1 - v)), lerp(WATER_Y - 1.4f, yd + sheer * t * t, v), s * std::max(w, .04f)};
    };
    float vw = (1.4f + .45f) / (yd - WATER_Y + 1.4f);
    for (float s : {-1.f, 1.f})
      for (int k = 0; k < 2; k++) {
        m.st = k ? paint : S(boot, M_METAL, .6f);
        float a = k ? vw : 0, b = k ? 1.f : vw;
        patch(m, n, k ? 3 : 1, [&](float u, float v) { return P(s > 0 ? u : 1 - u, lerp(a, b, v), s); }, {0, 0, L, yd});
      }
    m.st = paint;
    for (int k = 0; k < 4; k++) m.quad(P(0, k * .25f, -1), P(0, k * .25f, 1), P(0, k * .25f + .25f, 1), P(0, k * .25f + .25f, -1));
  }
  static void deckTop(MB &m, float L, float B, float y, float full, float stern, float sheer, int n) {
    auto W_ = [&](float t) {
      float q = t < full ? 0 : (t - full) / (1 - full);
      return B * .5f * powf(std::max(0.f, 1 - q * q), .7f) * lerp(stern, 1, smooth(0, .14f, t));
    };
    for (int i = 0; i < n; i++) {
      float a = (float)i / n, b = (i + 1.f) / n;
      m.quad({a * L, y + sheer * a * a, W_(a)}, {b * L, y + sheer * b * b, W_(b)}, {b * L, y + sheer * b * b, -W_(b)}, {a * L, y + sheer * a * a, -W_(a)});
    }
  }
  // Six-cornered solid for a hull; p, yaw as the mesh's transform.
  void hullSolid(vec3 p, float yaw, float L, float B, float y1, int surf = SF_METAL) {
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x};
    Poly q;
    for (vec2 c : {vec2{0, -.44f}, vec2{.72f, -.5f}, vec2{.99f, -.06f}, vec2{.99f, .06f}, vec2{.72f, .5f}, vec2{0, .44f}}) {
      vec3 w = p + f * (c.x * L) + r * (c.y * B);
      q.push_back({w.x, w.z});
    }
    solidPoly(q, RIVERBED, y1, surf);
  }
  // ---- the Hudson Bridge ----  steel towers, two pairs of cables, a stiffening truss, and the approach viaduct over W 57th Street
  static constexpr unsigned STEEL = 0x74868c, STEEL2 = 0x5d6f76;
  static constexpr float CAB_E = -463, CAB_W = -1352, TOWER_TOP = 116, CAB_GAP = .78f, CAB_R = .40f;
  static float cableY(float x) {  // centre of the main cables
    const float mid = (BR_TOWER_E + BR_TOWER_W) * .5f, h = (BR_TOWER_E - BR_TOWER_W) * .5f, low = bridgeY(mid) + 4.6f;
    if (x <= BR_TOWER_E && x >= BR_TOWER_W) {
      float u = (x - mid) / h;
      return low + (BR_TOWER_H - low) * u * u;
    }
    bool e = x > BR_TOWER_E;
    float x0 = e ? BR_TOWER_E : BR_TOWER_W, x1 = e ? CAB_E : CAB_W, y1 = bridgeY(x1) + .3f, u = sat((x - x0) / (x1 - x0));
    return lerp(BR_TOWER_H, y1, u) - 4 * (e ? 4.f : 9.f) * u * (1 - u);
  }
  static float cableZ(float x) {
    float t = std::max(0.f, 1 - std::min(fabsf(x - BR_TOWER_E), fabsf(x - BR_TOWER_W)) / 110);
    return 14.3f + 1.9f * t * t * (3 - 2 * t);
  }  // how far from the centre line; the planes lean out to the towers
  static bool mouth(float s, float x) { return s > 0 ? x > -559 && x < -535 : x > -566 && x < -550; }  // where a ramp breaks through the side of the deck
  static bool merge(float s, float x) { return s < 0 && x > -590 && x <= -566; }  // no kerb here: cars from the ramp swing wide into the slow lane
  static float trussDepth(float x) { return x > BR_X1 ? 0.f : x > BR_TOWER_E ? 2.4f : 5.6f; }
  Way deckWay(float x0, float x1) const {  // the deck from x1 west to x0, cut finely where it curves and at the ramps
    std::vector<float> xs;
    for (float x = x1; x > x0 + .1f; x -= x > -148 ? 5.f : 10.f) xs.push_back(x);
    xs.push_back(x0);
    for (float q : {-196.f, -535.f, -550.f, -559.f, -566.f, -590.f, BR_X1, CAB_E + 3, CAB_E - 3, CAB_W + 3, CAB_W - 3})
      if (q < x1 - .1f && q > x0 + .1f) xs.push_back(q);
    std::sort(xs.rbegin(), xs.rend());
    xs.erase(std::unique(xs.begin(), xs.end(), [](float a, float b) { return fabsf(a - b) < .2f; }), xs.end());
    std::vector<vec3> p;
    for (float x : xs) p.push_back({x, bridgeY(x), BR_Z});
    return Way(p);
  }
  // The bare steel of one tower. fine: every member as a box, else flat strips on the outside faces.
  void tower(float tx, bool fine) {
    MB m = mb();
    Finish st = S(STEEL, M_METAL, .5f), dk = S(STEEL2, M_METAL, .55f);
    const float zi = 13.5f, zo = 18.7f, HX = 4.4f;
    auto bar = [&](vec3 a, vec3 b, vec3 n, float w, float t = .32f) {
      if (fine) {
        vec3 d = norm(b - a), r = norm(cross(d, n));
        vec3 A = r * (w * .5f), N = n * (t * .5f);
        m.quad(a - A + N, a + A + N, b + A + N, b - A + N);
        m.quad(a + A - N, a - A - N, b - A - N, b + A - N);
        m.quad(a + A + N, a + A - N, b + A - N, b + A + N);
        m.quad(a - A - N, a - A + N, b - A + N, b - A - N);
      } else
        strip(m, a, b, n, w);
    };
    std::vector<float> lv = {5};
    float dkY = bridgeY(tx);
    while (lv.back() < TOWER_TOP - 5) lv.push_back(lv.back() + (lv.back() < dkY ? 8.2f : 7.6f));
    lv.back() = TOWER_TOP - 2;
    for (float s : {-1.f, 1.f}) {
      float z0 = s * zi, z1 = s * zo, cz = (z0 + z1) * .5f;
      m.st = S(0xa8a294, M_STONE, .85f, 0, 1);
      m.bbox({tx - 9, RIVERBED, BR_Z + s * 11 - (s < 0 ? 11.f : 0.f)}, {tx + 9, 4, BR_Z + s * 11 + (s > 0 ? 11.f : 0.f)});
      m.st = S(0x8c8678, M_STONE, .85f, 0, 1);
      m.bbox({tx - 7, 4, BR_Z + cz - 4.6f}, {tx + 7, 5.2f, BR_Z + cz + 4.6f});
      m.st = st;
      for (float x : {-HX, HX})
        for (float z : {z0, z1}) {
          float in = z == z0 ? s * .55f : -s * .55f;
          m.bbox({tx + x - .6f, 5, BR_Z + z + in - .55f}, {tx + x + .6f, TOWER_TOP - 1, BR_Z + z + in + .55f}, 12);
        }  // four corner posts
      for (size_t i = 0; i + 1 < lv.size(); i++) {
        float a = lv[i], b = lv[i + 1];
        m.st = st;
        for (float x : {-HX, HX}) {
          vec3 n{x > 0 ? 1.f : -1.f, 0, 0};
          float X = tx + x + n.x * .3f;
          bar({X, b, BR_Z + z0}, {X, b, BR_Z + z1}, n, .7f);
          bar({X, a, BR_Z + z0}, {X, b, BR_Z + z1}, n, .5f);
          bar({X, a, BR_Z + z1}, {X, b, BR_Z + z0}, n, .5f);
        }
        for (float z : {z0, z1}) {
          vec3 n{0, 0, z == z1 ? s : -s};
          float Z = BR_Z + z;
          bar({tx - HX, b, Z}, {tx + HX, b, Z}, n, .7f);
          m.st = dk;
          bar({tx - HX, a, Z}, {tx + HX, b, Z}, n, .5f);
          bar({tx + HX, a, Z}, {tx - HX, b, Z}, n, .5f);
          m.st = st;
        }
        if (fine && (i % 2)) {
          m.st = dk;
          m.bbox({tx - HX, b - .12f, BR_Z + std::min(z0, z1)}, {tx + HX, b, BR_Z + std::max(z0, z1)});
        }  // inspection floors
      }
      m.st = st;
      m.bbox({tx - HX - 1, TOWER_TOP - 2, BR_Z + std::min(z0, z1) - .8f}, {tx + HX + 1, TOWER_TOP, BR_Z + std::max(z0, z1) + .8f});
      m.st = dk;
      m.bbox({tx - 2.6f, TOWER_TOP, BR_Z + cz - 1.5f}, {tx + 2.6f, TOWER_TOP + 1.5f, BR_Z + cz + 1.5f});  // cable saddle
      if (fine) {
        m.st = st;
        for (float x : {-HX - .9f, HX + .9f})
          for (float y : {.55f, 1.05f}) strut(m, {tx + x, TOWER_TOP + y, BR_Z + s * (zi - .7f)}, {tx + x, TOWER_TOP + y, BR_Z + s * (zo + .7f)}, .07f, .07f);
        for (float y : {.55f, 1.05f})
          strut(m, {tx - HX - .9f, TOWER_TOP + y, BR_Z + s * (zo + .7f)}, {tx + HX + .9f, TOWER_TOP + y, BR_Z + s * (zo + .7f)}, .07f, .07f);
      }
    }
    // arches between the legs: one high over the road, one under it
    auto arch = [&](float spring, float crown, float top, int n) {
      for (float x : {-HX, HX}) {
        vec3 nn{x > 0 ? 1.f : -1.f, 0, 0};
        float X = tx + x + nn.x * .2f;
        auto P = [&](int k, bool up) {
          float z = lerp(-zi, zi, (float)k / n), q = z / zi, y = up ? top : lerp(spring, crown, sqrtf(std::max(0.f, 1 - q * q)));
          return vec3{X, y, BR_Z + z};
        };
        m.st = st;
        bar(P(0, true), P(n, true), nn, 1.0f, .5f);
        for (int k = 0; k < n; k++) {
          m.st = st;
          bar(P(k, false), P(k + 1, false), nn, 1.05f, .5f);
          if (k) bar(P(k, false), P(k, true), nn, .42f);
          m.st = dk;
          bar(P(k, false), P(k + 1, true), nn, .34f);
          bar(P(k + 1, false), P(k, true), nn, .34f);
          if (fine && x > 0) {
            vec3 o{-2 * X + 2 * tx, 0, 0};
            m.st = dk;
            if (k % 2 == 0) {
              bar(P(k, false), P(k, false) + o, {0, 1, 0}, .4f);
              bar(P(k, true), P(k, true) + o, {0, 1, 0}, .4f);
            }
          }
        }
      }
    };
    arch(66, 95, 106, 10);
    arch(9, dkY - 12, dkY - 7.2f, 10);
    m.st = st;
    for (float x : {-HX, HX}) m.bbox({tx + x - .5f, TOWER_TOP - 3.4f, BR_Z - zi}, {tx + x + .5f, TOWER_TOP - 2, BR_Z + zi});
    if (fine) {
      m.st = dk;
      m.bbox({tx - 1.6f, TOWER_TOP - .3f, BR_Z - zi}, {tx + 1.6f, TOWER_TOP, BR_Z + zi});
      m.st = st;
      for (float x : {-1.55f, 1.55f})
        for (float y : {.5f, 1.0f}) strut(m, {tx + x, TOWER_TOP + y, BR_Z - zi + .6f}, {tx + x, TOWER_TOP + y, BR_Z + zi - .6f}, .06f, .06f);
    }
    if (!fine) return;
    m.st = S(0xffffff, M_SIGN, .8f);
    for (float n : {-1.f, 1.f})
      if (tx == BR_TOWER_E) decal(m, {tx + n * 1.2f, 71, BR_Z + n * 5.1f}, {0, 0, -10.2f * n}, {0, 19, 0}, tStars);
    for (float s : {-1.f, 1.f}) {
      float a = BR_Z + s * zi, b = BR_Z + s * zo;
      solidBox({tx - HX - .6f, RIVERBED, std::min(a, b)}, {tx + HX + .6f, TOWER_TOP, std::max(a, b)}, SF_METAL);
      solidBox({tx - 9, RIVERBED, BR_Z + s * 11 - (s < 0 ? 11.f : 0.f)}, {tx + 9, 4, BR_Z + s * 11 + (s > 0 ? 11.f : 0.f)}, SF_CONCRETE);
      solidBox({tx - 2.6f, TOWER_TOP, BR_Z + s * (zi + zo) * .5f - 1.5f}, {tx + 2.6f, TOWER_TOP + 1.5f, BR_Z + s * (zi + zo) * .5f + 1.5f}, SF_METAL, true);
    }
    solidBox({tx - 1.6f, TOWER_TOP - 3, BR_Z - zi}, {tx + 1.6f, TOWER_TOP, BR_Z + zi}, SF_METAL, true);
    for (float s : {-1.f, 1.f})
      rail({{tx + s * 1.55f, TOWER_TOP + 1.03f, BR_Z - zi + .6f}, {tx + s * 1.55f, TOWER_TOP + 1.03f, BR_Z + zi - .6f}}, SF_METAL, "Tower Top");
    ladder({tx + 9, RIVERBED, BR_Z - 6}, 0, 4 - RIVERBED);
  }
  // Rungs on a wall that a swimmer can climb: a flight of shallow solids. p at the foot, yaw points away from the wall, h: height.
  void ladder(vec3 p, float yaw, float h) {
    MB m = mb();
    m.X = mAt({p.x, 0, p.z}, yaw);
    m.st = S(0xc8a21c, M_METAL, .5f);
    float y1 = p.y + h, y0 = WATER_Y - 1.4f;
    for (float s : {-.3f, .3f}) {
      m.cyl({.18f, y0, s}, {.18f, y1 + .95f, s}, .035f, .035f, 6, false);
      m.cyl({.18f, y1 + .95f, s}, {-.5f, y1 + .95f, s}, .035f, .035f, 6, false);
      m.cyl({-.5f, y1 + .95f, s}, {-.5f, y1, s}, .035f, .035f, 6, false);
    }
    for (float y = y0 + .2f; y < y1; y += .33f) m.cyl({.18f, y, -.3f}, {.18f, y, .3f}, .02f, .02f, 5, false);
    int n = std::max(3, (int)ceilf((y1 - WATER_Y + .9f) / .34f));
    for (int i = 0; i < n; i++) {
      float t = lerp(WATER_Y - .55f, y1, (i + 1.f) / n), d = .24f * (n - i);
      solid(SOL_BOX, vec3{p.x, 0, p.z} + yawDir(yaw) * (d * .5f), {d * .5f, 0, .55f}, yaw, t - .4f, t, t, SF_METAL, true);
    }
  }
  void roadSignBoard(vec3 a, vec3 r, float h, vec4 uv, float depth = .10f) {
    MB m = mb();
    vec3 u{0, h, 0}, n = norm(cross(r, u));
    m.st = S(0x9aa2a4, M_METAL, .5f, 0, .5f);
    vec3 b = a - n * depth;
    m.quad(b + r, b, b + u, b + r + u);
    m.quad(b, a, a + u, b + u);
    m.quad(a + r, b + r, b + r + u, a + r + u);
    m.quad(a + u, a + r + u, b + r + u, b + u);
    m.quad(b, b + r, a + r, a);
    decal(m, a, r, u, uv, .04f);
    m.st.param = 1;
  }
  // Truss across the road carrying signs. x0, z0..z1: feet; y: road level; face -1 reads for traffic heading west (east side of the truss), +1 for traffic
  // heading east.
  void gantry(float x, float y, float z0, float z1, const std::vector<std::pair<vec2, vec4>> &west, const std::vector<std::pair<vec2, vec4>> &east) {
    MB m = mb();
    m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
    const float h = 6.0f, H = 1.5f;
    for (float z : {z0, z1}) {
      for (float q : {-.55f, .55f}) m.cyl({x + q, y - .2f, z}, {x + q, y + h + H, z}, .13f, .11f, 8, false);
      for (int k = 0; k < 5; k++) strut(m, {x - .55f, y + .3f + k * 1.2f, z}, {x + .55f, y + 1.4f + k * 1.2f, z}, .05f, .05f);
      solid(SOL_BOX, {x, 0, z}, {.7f, 0, .16f}, 0, y - .2f, y + h + H, y + h + H, SF_METAL, true);
    }
    int n = std::max(4, (int)((z1 - z0) / 1.6f));
    for (float q : {-.55f, .55f})
      for (float v : {h, h + H}) m.cyl({x + q, y + v, z0}, {x + q, y + v, z1}, .075f, .075f, 6, false);
    for (int k = 0; k < n; k++) {
      float a = lerp(z0, z1, (float)k / n), b = lerp(z0, z1, (k + 1.f) / n);
      for (float q : {-.55f, .55f}) strut(m, {x + q, y + (k & 1 ? h : h + H), a}, {x + q, y + (k & 1 ? h + H : h), b}, .05f, .05f);
      strut(m, {x - .55f, y + h, a}, {x + .55f, y + h, b}, .05f, .05f);
      strut(m, {x - .55f, y + h + H, b}, {x + .55f, y + h + H, a}, .05f, .05f);
    }
    solidBox({x - .6f, y + h, z0}, {x + .6f, y + h + H, z1}, SF_METAL, true);
    for (int f = 0; f < 2; f++)
      for (auto &b : f ? east : west) {
        float w = b.first.y, c = b.first.x, hh = w * fabsf((b.second.w - b.second.y) / (b.second.z - b.second.x));
        if (f)
          roadSignBoard({x - .72f, y + h - .5f, c - w * .5f}, {0, 0, w}, hh, b.second);
        else
          roadSignBoard({x + .72f, y + h - .5f, c + w * .5f}, {0, 0, -w}, hh, b.second);
        m.st = S(0xfff0d0, M_GLOW, .5f, .2f);
        m.box({x + (f ? -1.5f : 1.5f), y + h - .7f, c}, {.12f, .05f, w * .35f});
        m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
      }
  }
  void bridgeNear(float x0, float x1) {
    Way w = deckWay(x0, x1);
    size_t n = w.p.size() - 1;
    const Finish conc = S(0xb9b2a4, M_STONE, .85f, 0, 1), cap = S(0xc6c0b2, M_STONE, .8f, 0, 1), st = S(STEEL, M_METAL, .5f), dk = S(STEEL2, M_METAL, .55f),
                 road = S(0x3a3a3c, M_ASPHALT, .9f);
    MB m = mb();
    ribbon(w, 0, n, -BR_HW, BR_HW, .004f, road);
    wall(w, 0, n, 0, .26f, 0, .34f, conc, cap);
    wall(w, 0, n, 0, .16f, .3f, .84f, conc, cap);
    for (size_t i = 0; i < n; i++) {
      vec3 a = w.p[i], b = w.p[i + 1];
      float xm = (a.x + b.x) * .5f;
      bool ground_ = xm > -196;
      slope(a, b, BR_OUT, ground_ ? 60.f : 1.5f, 0, SF_ASPHALT);
      slope(a, b, .14f, 0, .84f, SF_CONCRETE, true);
      m.st = dk;
      m.quad(a + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, BR_OUT}, a + vec3{0, -1.1f, BR_OUT});
      for (float s : {-1.f, 1.f}) {  // travelling west, the north side is on the right: offset o = -s * z
        bool open = mouth(s, xm), plat = fabsf(xm - CAB_E) < 3 || fabsf(xm - CAB_W) < 3;
        float o = -s;
        if (open) {
          ribbon(w, i, i + 1, std::min(o * BR_HW, o * BR_OUT), std::max(o * BR_HW, o * BR_OUT), .004f, road);
          continue;
        }
        if (a.x < -103) {  // kerb wall, walkway, railing
          if (merge(s, xm))
            ribbon(w, i, i + 1, std::min(o * BR_HW, o * BR_OUT), std::max(o * BR_HW, o * BR_OUT), .004f, road);
          else {
            wall(w, i, i + 1, o * 10.15f, .30f, 0, .30f, conc, cap);
            wall(w, i, i + 1, o * 10.15f, .16f, .30f, .86f, conc, cap);
            if (a.x < -116) slope(a + vec3{0, 0, s * 10.15f}, b + vec3{0, 0, s * 10.15f}, .13f, 0, .86f, SF_CONCRETE, true);
            ribbon(w, i, i + 1, std::min(o * 10.3f, o * BR_OUT), std::max(o * 10.3f, o * BR_OUT), .17f, S(0xb0a898, M_SIDEWALK, .9f));
            slope(a + vec3{0, 0, s * 11.55f}, b + vec3{0, 0, s * 11.55f}, 1.25f, 0, .17f, SF_CONCRETE);
          }
          if (!plat) {
            vec3 p = a + vec3{0, .17f, s * 12.62f}, q = b + vec3{0, .17f, s * 12.62f};
            int k = std::max(1, (int)roundf(len(b - a) / 2.5f));
            m.st = st;
            strut(m, p + vec3{0, 1.08f, 0}, q + vec3{0, 1.08f, 0}, .11f, .08f);
            for (float y : {.16f, .62f}) strut(m, p + vec3{0, y, 0}, q + vec3{0, y, 0}, .05f, .06f);
            for (int j = 0; j < k; j++) {
              vec3 c = lerp(p, q, (float)j / k), d = lerp(p, q, (j + 1.f) / k);
              m.box(c + vec3{0, .56f, 0}, {.05f, .56f, .05f}, 12);
              vec3 u{0, .16f, 0}, v{0, 1.04f, 0};
              strut(m, c + u, d + v, .03f, .04f);
              strut(m, c + v, d + u, .03f, .04f);
            }
            slope(p, q, .06f, .1f, 1.12f, SF_METAL, true);
          } else {
            for (float e : {-1.f, 1.f}) {
              vec3 c = (a + b) * .5f + vec3{e * 3, 0, 0};
              if (e > 0 ? i == 0 || fabsf(w.p[i].x - c.x) > .3f : fabsf(w.p[i + 1].x - c.x) > .3f) continue;
            }
          }
        }
        m.st = st;
        vec3 f{0, 0, s * BR_OUT};
        if (s < 0)
          m.quad(b + f + vec3{0, -1.5f, 0}, a + f + vec3{0, -1.5f, 0}, a + f + vec3{0, .18f, 0}, b + f + vec3{0, .18f, 0});
        else
          m.quad(a + f + vec3{0, -1.5f, 0}, b + f + vec3{0, -1.5f, 0}, b + f + vec3{0, .18f, 0}, a + f + vec3{0, .18f, 0});
      }
    }
    // grindable edges, one run per tile and side, broken where the ramps join
    auto run = [&](float s, float z, float up, const char *name, float xs) {
      std::vector<vec3> p;
      for (size_t i = 0; i <= n; i++) {
        float xm = i < n ? (w.p[i].x + w.p[i + 1].x) * .5f : 0;
        bool cut = z > 1 && i < n && (mouth(s, xm) || (z < 12 && merge(s, xm)));
        if (w.p[i].x < xs) p.push_back(w.p[i] + vec3{0, up, s * z});
        if ((cut || i == n) && p.size() > 1) rail(p, z > 12 ? SF_METAL : SF_CONCRETE, name);
        if (cut) p.clear();
      }
    };
    run(1, 0, .84f, "Median", -90);
    for (float s : {-1.f, 1.f}) {
      run(s, 10.15f, .86f, "Bridge Barrier", -116);
      run(s, 12.62f, 1.29f, "Bridge Railing", -104);
    }
    // paint
    float L = w.len_;
    for (float s : {-1.f, 1.f}) {
      stripe(w, 0, L, s * .52f, .12f, 0xd8a81c);
      stripe(w, 0, L, s * 9.72f, .12f, 0xe8e4d8);
      for (float q : {3.62f, 6.75f}) stripe(w, fmodf(12 - fmodf(-98 - x1, 12), 12), L, s * q, .11f, 0xe8e4d8, 3, 9);
    }
    // finger joints
    auto joint = [&](float x) {
      if (x < x0 + .3f || x > x1 - .3f) return;
      float y = bridgeY(x) + .012f;
      m.st = S(0x55595a, M_METAL, .4f, 0, .8f);
      m.quad({x - .34f, y, BR_Z + BR_HW}, {x + .34f, y, BR_Z + BR_HW}, {x + .34f, y, BR_Z - BR_HW}, {x - .34f, y, BR_Z - BR_HW});
      m.st = S(0x17181a, M_PLAIN, .9f);
      for (float z = -BR_HW + .1f; z < BR_HW; z += .42f)
        m.quad({x - .16f, y + .005f, BR_Z + z + .07f}, {x + .16f, y + .005f, BR_Z + z + .07f}, {x + .16f, y + .005f, BR_Z + z},
               {x - .16f, y + .005f, BR_Z + z});
    };
    for (float x : {-200.f, -360.f, BR_X1, BR_TOWER_E, -700.f, -870.f, -1040.f, BR_TOWER_W, -1260.f, BR_X2 + 1.5f}) joint(x);
    // lamps on both kerbs, staggered
    for (int k = 0; k < 40; k++) {
      float x = -128 - k * 34.f;
      if (x < x0 || x >= x1) continue;
      float s = k & 1 ? 1.f : -1.f;
      if (mouth(s, x) || mouth(s, x - 3) || mouth(s, x + 3) || merge(s, x)) continue;
      prop(PR_LAMP, {x, bridgeY(x) + .03f, BR_Z + s * 10.55f}, s > 0 ? -PI / 2 : PI / 2);
    }
    for (float tx : {BR_TOWER_E, BR_TOWER_W})
      if (tx >= x0 && tx < x1) tower(tx, true);
    under(x0, x1, true);
    cables(x0, x1, true);
    anchorages(x0, x1, true);
    auto on = [&](float x) { return x >= x0 && x < x1; };
    float g = 11.0f;
    if (on(-300)) gantry(-300, bridgeY(-300), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[0]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[1]}});
    if (on(-640)) gantry(-640, bridgeY(-640), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[2]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[3]}});
    if (on(-1000)) gantry(-1000, bridgeY(-1000), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[4]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[5]}});
    if (on(-1330)) gantry(-1330, bridgeY(-1330), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[6]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[7]}});
    if (on(-872))
      for (float s : {-1.f, 1.f}) {
        float y = bridgeY(-872) + 1.5f;
        vec3 a{-872 - s * .02f, y, BR_Z + s * 13.0f};
        m.st = st;
        strut(m, {-872, y - 1.4f, a.z}, {-872, y + 1.2f, a.z}, .1f, .1f);
        roadSignBoard({-872 + s * .06f, y, a.z + 1.1f * s}, {0, 0, -2.2f * s}, .75f, tLine[s > 0 ? 1 : 0], .06f);
      }
  }
  // Steel below the road, and what holds up the approach.
  void under(float x0, float x1, bool fine) {
    MB m = mb();
    Finish st = S(STEEL, M_METAL, .5f), dk = S(STEEL2, M_METAL, .55f);
    const float P = 10;
    auto bar = [&](vec3 a, vec3 b, float w, float h) {
      if (fine)
        strut(m, a, b, w, h);
      else
        strip(m, a, b, {0, 0, b.z > BR_Z ? 1.f : -1.f}, h);
    };
    for (float x = x1; x > x0 + .1f; x -= P) {
      float a = std::max(x0, x - P), D = trussDepth((a + x) * .5f), ya = bridgeY(a), yb = bridgeY(x);
      if (x > BR_X1 + .5f) {  // plate girders
        if (x > -190) continue;
        m.st = dk;
        for (float z : {-9.2f, -3.2f, 3.2f, 9.2f})
          if (fine || fabsf(z) > 5) bar({a, ya - 2.0f, BR_Z + z}, {x, yb - 2.0f, BR_Z + z}, .5f, 1.8f);
        if (fine) strut(m, {a, ya - 1.6f, BR_Z - 12.4f}, {a, ya - 1.6f, BR_Z + 12.4f}, .3f, .8f);
        continue;
      }
      for (float s : {-1.f, 1.f}) {
        float z = BR_Z + s * 12.35f;
        m.st = st;
        bar({a, ya - 1.3f, z}, {x, yb - 1.3f, z}, .45f, .6f);
        bar({a, ya - 1.2f - D, z}, {x, yb - 1.2f - D, z}, .5f, .6f);
        m.st = dk;
        bar({a, ya - 1.3f, z}, {a, ya - 1.2f - D, z}, .28f, .34f);
        bar({a, ya - 1.3f, z}, {x, yb - 1.2f - D, z}, .26f, .32f);
        bar({a, ya - 1.2f - D, z}, {x, yb - 1.3f, z}, .26f, .32f);
      }
      if (fine) {
        m.st = dk;
        strut(m, {a, ya - 1.65f, BR_Z - 14.2f}, {a, ya - 1.65f, BR_Z + 14.2f}, .4f, .9f);
        strut(m, {a, ya - 1.2f - D, BR_Z - 12.35f}, {a, ya - 1.2f - D, BR_Z + 12.35f}, .3f, .4f);
        strut(m, {a, ya - 1.2f - D, BR_Z - 12.35f}, {x, yb - 1.2f - D, BR_Z + 12.35f}, .22f, .22f);
        strut(m, {a, ya - 1.2f - D, BR_Z + 12.35f}, {x, yb - 1.2f - D, BR_Z - 12.35f}, .22f, .22f);
        strut(m, {a, ya - 2, BR_Z}, {a, ya - 1.2f - D, BR_Z - 12}, .18f, .2f);
        strut(m, {a, ya - 2, BR_Z}, {a, ya - 1.2f - D, BR_Z + 12}, .18f, .2f);
        for (float z : {-6.f, 0.f, 6.f}) strut(m, {a, ya - 1.45f, BR_Z + z}, {x, yb - 1.45f, BR_Z + z}, .22f, .55f);
      }
    }
    // stone ramp off 10th Avenue
    if (x1 > -196) {
      Way w = deckWay(std::max(x0, -196.f), x1);
      size_t n = w.p.size() - 1;
      for (size_t i = 0; i < n; i++)
        for (float s : {-1.f, 1.f}) {
          vec3 a = w.p[i], b = w.p[i + 1], f{0, 0, s * (BR_OUT - .06f)};
          m.st = S(0xa49a88, M_STONE, .9f, 0, .6f);
          vec3 A = a + f, B = b + f, A0{A.x, 0, A.z}, B0{B.x, 0, B.z};
          if (s < 0)
            m.quad(B0, A0, A, B);
          else
            m.quad(A0, B0, B, A);
          if (fine && a.y > 2.2f && i % 2 == 0) {
            m.st = S(0xb8ae9a, M_STONE, .85f, 0, 1);
            m.bbox({a.x - .5f, 0, A.z - (s < 0 ? .16f : 0.f)}, {a.x + .5f, a.y - .4f, A.z + (s > 0 ? .16f : 0.f)});
          }
        }
      if (x0 <= -196) {
        float y = bridgeY(-196) - 1;
        m.st = S(0xa49a88, M_STONE, .9f, 0, .6f);
        m.quad({-196, 0, BR_Z - 12.7f}, {-196, 0, BR_Z + 12.7f}, {-196, y, BR_Z + 12.7f}, {-196, y, BR_Z - 12.7f});
        if (fine) {
          m.st = S(0x2c3236, M_METAL, .6f);
          m.box({-196.04f, 1.1f, BR_Z + 5}, {.05f, 1.1f, .6f});
          sign({-196.08f, 1.2f, BR_Z - 4}, {0, 0, 5}, {0, 2.1f, 0}, tTags[2]);
        }
      }
    }
    // steel bents with arched knees
    for (float x : {-222.f, -248.f, -280.f, -304.f, -328.f, -352.f, -376.f, -400.f, -424.f})
      if (x >= x0 && x < x1) {
        float y = bridgeY(x) - 2.9f;
        m.st = st;
        strut(m, {x, y + .1f, BR_Z - 11.2f}, {x, y + .1f, BR_Z + 11.2f}, 1.0f, 1.3f, true);
        for (float s : {-1.f, 1.f}) {
          float z = BR_Z + s * 10.4f;
          m.st = st;
          m.bbox({x - .55f, 0, z - .55f}, {x + .55f, y, z + .55f}, 12);
          m.st = S(0xa49a88, M_STONE, .9f, 0, .6f);
          m.bbox({x - .85f, 0, z - .85f}, {x + .85f, 1.3f, z + .85f}, 4);
          if (fine) {
            solidBox({x - .8f, 0, z - .8f}, {x + .8f, y, z + .8f}, SF_METAL);
            m.st = dk;
            vec3 p{x, y - 6.0f, z - s * .5f};
            for (int k = 1; k <= 7; k++) {
              float t = PI * .5f * k / 7;
              vec3 q{x, y - 6.0f + 5.5f * sinf(t), z - s * (.5f + 7.5f * (1 - cosf(t)))};
              strut(m, p, q, .5f, .4f);
              p = q;
            }
            for (float h = 3.2f; h < y - 1; h += 2.6f) m.box({x, h, z}, {.62f, .07f, .62f});
          }
        }
        if (fine) {
          m.st = dk;
          strut(m, {x, y - 1.2f, BR_Z}, {x, y, BR_Z}, .3f, .3f);
          prop(PR_LAMP, {x + 8, CURB, BR_Z + 9.7f}, -PI / 2);
        }
      }
  }
  void cables(float x0, float x1, bool fine) {
    float a = std::max(x0, CAB_W), b = std::min(x1, CAB_E);
    if (a >= b) return;
    MB m = mb();
    Finish ca = S(0x8c9698, M_METAL, .5f), band = S(STEEL2, M_METAL, .5f), rope = S(0x9aa4a6, M_METAL, .5f);
    auto P = [&](float x, float s, float o, float up = 0) { return vec3{x, cableY(x) + up, BR_Z + s * (cableZ(x) + o)}; };
    std::vector<float> xs;
    for (float x = b; x > a + .1f; x -= fine ? 5.f : 12.5f) xs.push_back(x);
    xs.push_back(a);
    for (float t : {BR_TOWER_E, BR_TOWER_W})
      if (t < b - .1f && t > a + .1f) xs.push_back(t);
    std::sort(xs.rbegin(), xs.rend());
    xs.erase(std::unique(xs.begin(), xs.end(), [](float p, float q) { return fabsf(p - q) < .2f; }), xs.end());
    for (float s : {-1.f, 1.f}) {
      for (size_t i = 0; i + 1 < xs.size(); i++) {
        m.st = ca;
        if (!fine) {
          m.cyl(P(xs[i], s, 0), P(xs[i + 1], s, 0), .85f, .85f, 5, false);
          continue;
        }
        for (float o : {-CAB_GAP, CAB_GAP}) m.cyl(P(xs[i], s, o), P(xs[i + 1], s, o), CAB_R, CAB_R, 10, false);
        m.st = S(0x6c7678, M_METAL, .6f, 0, .5f);
        vec3 p = P(xs[i], s, 0, .36f), q = P(xs[i + 1], s, 0, .36f);
        strut(m, p, q, 1.1f, .05f);
        slope(p, q, CAB_GAP + .2f, .7f, .03f, SF_METAL, true, .05f);
        m.st = rope;
        for (float o : {-1.1f, 1.1f}) {
          strut(m, P(xs[i], s, o, 1.45f), P(xs[i + 1], s, o, 1.45f), .03f, .03f);
          m.box(P(xs[i], s, o, .85f), {.025f, .6f, .025f}, 12);
        }
      }
      for (float o : {-CAB_GAP, CAB_GAP})
        if (fine) {
          std::vector<vec3> p;
          for (float x : xs) p.push_back(P(x, s, o, CAB_R + .02f));
          rail(p, SF_METAL, "Main Cable");
        }
      for (float x = BR_X1; x > CAB_W; x -= 10) {
        if (x >= b || x < a || fabsf(x - BR_TOWER_E) < 6 || fabsf(x - BR_TOWER_W) < 6) continue;
        float yd = bridgeY(x) - 1.3f, yc = cableY(x);
        if (yc < yd + 2.2f || mouth(s, x)) continue;
        float zd = BR_Z + s * std::min(cableZ(x), 14.1f);
        m.st = rope;
        if (!fine) {
          strip(m, {x, yd, zd}, {x, yc, BR_Z + s * cableZ(x)}, {0, 0, s}, .22f);
          continue;
        }
        for (float o : {-.32f, .32f})
          for (float c : {-CAB_GAP, CAB_GAP})
            if (c * o > 0) strut(m, {x + o, yd, zd + s * c * .4f}, {x + o, yc, BR_Z + s * (cableZ(x) + c)}, .075f, .075f);
        m.st = band;
        for (float c : {-CAB_GAP, CAB_GAP}) {
          vec3 q = P(x, s, c), d = norm(P(x + .5f, s, c) - P(x - .5f, s, c));
          m.cyl(q - d * .45f, q + d * .45f, CAB_R + .07f, CAB_R + .07f, 10);
        }
      }
    }
  }
  // Masonry that takes the pull of the cables: a pierced block on the Manhattan shore, a bunker in the Palisades.
  void anchorages(float x0, float x1, bool fine) {
    MB m = mb();
    Finish st = S(0xb0a690, M_STONE, .9f, 0, .7f), tr = S(0xc2b8a2, M_STONE, .85f, 0, 1);
    const float E0 = -477, E1 = -454.5f;
    if (E1 >= x0 && E1 < x1) {
      float top = bridgeY(-466) - 1.4f, z0 = BR_Z - 17.5f, z1 = BR_Z + 17.5f, a = -471.2f, b = -461.8f, sp = 4.4f, cr = 8.6f;
      m.st = st;
      m.bbox({E0, -4, z0}, {a, top, z1}, 4);
      m.bbox({b, -4, z0}, {E1, top, z1}, 4);
      m.st = tr;
      m.bbox({E0 - .35f, top - 1.6f, z0 - .35f}, {E1 + .35f, top, z1 + .35f});
      m.bbox({E0 - .3f, 0, z0 - .3f}, {a, 1.4f, z1 + .3f}, 2);
      m.bbox({b, 0, z0 - .3f}, {E1 + .3f, 1.4f, z1 + .3f}, 1);
      const int N = fine ? 12 : 5;
      auto A = [&](int i) {
        float t = PI * i / N;
        return vec2{(a + b) * .5f - (b - a) * .5f * cosf(t), sp + (cr - sp) * sinf(t)};
      };
      for (int i = 0; i < N; i++) {
        vec2 p = A(i), q = A(i + 1);
        m.st = st;
        for (float z : {z0, z1}) m.quad({p.x, p.y, z}, {q.x, q.y, z}, {q.x, top, z}, {p.x, top, z});
        m.quad({p.x, p.y, z1}, {q.x, q.y, z1}, {q.x, q.y, z0}, {p.x, p.y, z0});
        if (fine) {
          m.st = tr;
          for (float z : {z0 - .12f, z1 + .12f}) {
            vec2 c{(a + b) * .5f, sp};
            vec2 u = p + norm(p - c) * .8f, v = q + norm(q - c) * .8f;
            m.quad({p.x, p.y, z}, {q.x, q.y, z}, {v.x, v.y, z}, {u.x, u.y, z});
          }
        }
      }
      for (float s : {-1.f, 1.f}) {
        float zc = BR_Z + s * 14.8f;
        m.st = tr;
        m.bbox({E0 + 6, top, zc - 2.6f}, {E1, top + 3.4f, zc + 2.6f});
        m.bbox({CAB_E + .5f, top, zc - 2.0f}, {E1 - .6f, top + 5.4f, zc + 2.0f});
        if (fine) solidBox({CAB_E + .5f, top, zc - 2.0f}, {E1 - .6f, top + 5.4f, zc + 2.0f}, SF_CONCRETE);
      }
      if (!fine) return;
      for (float s : {-1.f, 1.f}) {
        float y = bridgeY(CAB_E);
        m.st = tr;
        m.bbox({CAB_E - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_E + 3, y + .17f, BR_Z + s * 14.3f + 1.6f});
        solidBox({CAB_E - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_E + 3, y + .17f, BR_Z + s * 14.3f + 1.6f}, SF_CONCRETE);
      }
      solidBox({E0, -9, z0}, {a, top, z1}, SF_CONCRETE);
      solidBox({b, -9, z0}, {E1, top, z1}, SF_CONCRETE);
      solidBox({a, cr - .6f, z0}, {b, top, z1}, SF_CONCRETE);
      m.st = S(0xffe0a8, M_GLOW, .5f, .3f);
      for (float z = z0 + 5; z < z1; z += 8) m.box({(a + b) * .5f, cr - .2f, z}, {.5f, .06f, .12f});
      for (float s : {-1.f, 1.f})
        if (s > 0) sign({E1 + .34f, 14, BR_Z + 7.5f}, {0, 0, -15}, {0, 2.6f, 0}, tLine[2]);
    }
    if (CAB_W - 8 >= x0 && CAB_W - 8 < x1)
      for (float s : {-1.f, 1.f}) {
        float y = bridgeY(CAB_W), zc = BR_Z + s * 15.2f;
        m.st = st;
        m.bbox({CAB_W - 20, 2, zc - 2.4f}, {CAB_W - .5f, y + 3.6f, zc + 3.2f});
        m.st = tr;
        m.bbox({CAB_W - 20.3f, y + 3.6f, zc - 2.7f}, {CAB_W - .2f, y + 4.1f, zc + 3.5f});
        m.bbox({CAB_W - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_W + 3, y + .17f, BR_Z + s * 14.3f + 1.6f});
        if (fine) {
          solidBox({CAB_W - 20, 2, zc - 2.4f}, {CAB_W - .5f, y + 4.1f, zc + 3.2f}, SF_CONCRETE);
          solidBox({CAB_W - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_W + 3, y + .17f, BR_Z + s * 14.3f + 1.6f}, SF_CONCRETE);
        }
      }
    if (BR_X2 >= x0 && BR_X2 < x1) {
      m.st = st;
      m.bbox({BR_X2 - 3, 10, BR_Z - BR_OUT - 1}, {BR_X2 + 3.5f, bridgeY(BR_X2 + 3) - 1.2f, BR_Z + BR_OUT + 1});
      if (fine) solidBox({BR_X2 - 3, 2, BR_Z - BR_OUT - 1}, {BR_X2 + 3.5f, NJ_Y - 1.2f, BR_Z + BR_OUT + 1}, SF_CONCRETE);
    }
    for (float x : {-1290.f + 26, -1330.f})
      if (x >= x0 && x < x1) {
        float y = bridgeY(x) - 6.9f, g = x > NJ_SHORE ? RIVERBED : terrainY(x, BR_Z) - 1;
        for (float s : {-1.f, 1.f}) {
          m.st = tr;
          m.bbox({x - 2, g, BR_Z + s * 11 - 2}, {x + 2, y, BR_Z + s * 11 + 2}, 12);
          if (fine) solidBox({x - 2, g, BR_Z + s * 11 - 2}, {x + 2, y, BR_Z + s * 11 + 2}, SF_CONCRETE);
        }
        m.st = tr;
        m.bbox({x - 2.3f, y - 2.2f, BR_Z - 13.4f}, {x + 2.3f, y, BR_Z + 13.4f});
      }
  }
  void bridgeFar(float x0, float x1) {
    Way w = deckWay(x0, x1);
    size_t n = w.p.size() - 1;
    MB m = mb();
    ribbon(w, 0, n, -BR_HW, BR_HW, 0, S(0x3a3a3c, M_ASPHALT, .9f));
    wall(w, 0, n, 0, .26f, 0, .84f, S(0xb9b2a4, M_STONE, .85f, 0, 1), S(0xc6c0b2, M_STONE));
    for (size_t i = 0; i < n; i++) {
      vec3 a = w.p[i], b = w.p[i + 1];
      m.st = S(STEEL2, M_METAL, .55f);
      m.quad(a + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, BR_OUT}, a + vec3{0, -1.1f, BR_OUT});
      for (float s : {-1.f, 1.f}) {
        if (mouth(s, (a.x + b.x) * .5f)) continue;
        ribbon(w, i, i + 1, std::min(-s * 10.f, -s * BR_OUT), std::max(-s * 10.f, -s * BR_OUT), .17f, S(0xb0a898, M_SIDEWALK, .9f));
        vec3 f{0, 0, s * BR_OUT};
        m.st = S(STEEL, M_METAL, .5f);
        m.quad(a + f + vec3{0, -1.5f, 0}, b + f + vec3{0, -1.5f, 0}, b + f + vec3{0, .5f, 0}, a + f + vec3{0, .5f, 0});
      }
    }
    for (float tx : {BR_TOWER_E, BR_TOWER_W})
      if (tx >= x0 && tx < x1) tower(tx, false);
    under(x0, x1, false);
    cables(x0, x1, false);
    anchorages(x0, x1, false);
  }
  // ---- the interchange beside the eastern tower ----
  // Builds the parts of the three ramps whose middle lies between z0 and z1.
  void ramps(float z0, float z1, bool fine) {
    const Way wy[3] = {Way(rampUp()), Way(rampOff()), Way(rampOn())};
    const float hw[3] = {RAMP_HW, SPUR_HW, SPUR_HW};
    const Finish conc = S(0xb4ac9c, M_STONE, .85f, 0, 1), cap = S(0xc4bdae, M_STONE, .8f, 0, 1), road = S(0x3a3a3c, M_ASPHALT, .9f);
    MB m = mb();
    for (int k = 0; k < 3; k++) {
      const Way &w = wy[k];
      size_t n = w.p.size() - 1;
      std::vector<vec3> edge[2];
      auto flush = [&](int e) {
        if (edge[e].size() > 1) rail(edge[e], SF_CONCRETE, "Ramp Parapet");
        edge[e].clear();
      };
      for (size_t i = 0; i < n; i++) {
        vec3 a = w.p[i], b = w.p[i + 1], c = (a + b) * .5f;
        auto E = [&](size_t j, float o, float up = 0) {
          vec3 q = w.off(j, o, up), q0 = w.p[j];
          if (k) q.y += (bridgeY(q.x) - bridgeY(q0.x)) * (1 - smooth(BR_HW + 4, BR_HW + 16, fabsf(q0.z - BR_Z))) * (q0.y > bridgeY(q0.x) - 6 ? 1.f : 0.f);
          return q;
        };
        if (k == 0 && c.x > avX(A12) - 13) continue;
        if (c.z < z0 || c.z >= z1) {
          if (fine) {
            flush(0);
            flush(1);
          }
          continue;
        }
        float H = hw[k] + (k ? 0.f : 1.5f * smooth(RAMP_FORK.z + 30, RAMP_FORK.z + 4, a.z)),
              H2 = hw[k] + (k ? 0.f : 1.5f * smooth(RAMP_FORK.z + 30, RAMP_FORK.z + 4, b.z)), dz = fabsf(c.z - BR_Z);
        bool rim = dz < BR_OUT && c.y > bridgeY(c.x) - 3;
        if (!rim) {
          m.st = road;
          m.quad(E(i, H, .008f), E(i + 1, H2, .008f), E(i + 1, -H2, .008f), E(i, -H, .008f));
        }
        if (fine && !(rim && dz + H * .7f < BR_HW)) {
          if (k && dz < 26)
            for (float o : {-1.f, 0.f, 1.f}) slope(E(i, o * H * .667f), E(i + 1, o * H * .667f), H / 3 + .1f, 1.1f, 0, SF_ASPHALT, false, .2f);
          else
            slope(a, b, H, c.y < 3 ? 4.f : 1.1f, 0, SF_ASPHALT, false, .3f);
        }
        m.st = S(0x8c8678, M_STONE, .9f, 0, 1);
        m.quad(E(i, -H * .7f, -1.5f), E(i + 1, -H2 * .7f, -1.5f), E(i + 1, H2 * .7f, -1.5f), E(i, H * .7f, -1.5f));
        for (float s : {-1.f, 1.f}) m.quad(E(i, s * H * .7f, -1.5f), E(i + 1, s * H2 * .7f, -1.5f), E(i + 1, s * H2, -.35f), E(i, s * H, -.35f));
        for (int e = 0; e < 2; e++) {  // parapets, left out where another road runs through them
          float o = (e ? 1 : -1) * (H + .05f), o2 = (e ? 1 : -1) * (H2 + .05f);
          vec3 q = c + (w.s[i] + w.s[i + 1]) * (o * .5f);
          bool skip = (fabsf(q.z - BR_Z) < BR_OUT + .1f && q.y > bridgeY(q.x) - 3) || q.x > SHORE_W + 14;
          for (int j = 0; j < 3 && !skip; j++)
            if (j != k) {
              float y, d = wy[j].dist(q, &y);
              skip = d < hw[j] + (c.z < RAMP_FORK.z - 8 && dz > 40 ? 1.f : .1f) && fabsf(y - q.y) < 2.5f;
            }
          if (skip) {
            if (fine) flush(e);
            continue;
          }
          vec3 A = E(i, o), B = E(i + 1, o2);
          m.st = conc;
          Way ww({A, B});
          wall(ww, 0, 1, 0, .28f, -.4f, .82f, conc, cap);
          if (fine) {
            slope(A, B, .14f, .5f, .82f, SF_CONCRETE, true, .06f);
            if (edge[e].empty()) edge[e].push_back(A + vec3{0, .83f, 0});
            edge[e].push_back(B + vec3{0, .83f, 0});
          }
        }
        if (c.y < 3.2f && k == 0) {
          m.st = conc;
          for (float s : {-1.f, 1.f}) {
            vec3 A = w.off(i, s * H), B = w.off(i + 1, s * H);
            m.quad({A.x, -6, A.z}, {B.x, -6, B.z}, B, A);
          }
        }
        if ((int)((w.d[i + 1] + 10) / 24) != (int)((w.d[i] + 10) / 24)) {
          if (c.y > 3.2f && dz > 15 && dz < 400) {
            float gy = c.x > SHORE_W ? 0 : RIVERBED;
            m.st = conc;
            m.cyl({c.x, gy, c.z}, {c.x, c.y - 2.6f, c.z}, 1.0f, .9f, fine ? 14 : 6, false);
            vec3 r = norm(flat(w.s[i])) * (H * .72f);
            vec3 t{0, c.y - 2.0f, 0};
            vec3 f = flat(c);
            strut(m, f + t - r, f + t + r, 1.7f, 1.1f, true);
            m.st = S(0x8c8678, M_STONE, .9f, 0, 1);
            m.cyl({c.x, gy, c.z}, {c.x, std::max(gy + 1, WATER_Y + 1.2f), c.z}, 1.9f, 1.8f, fine ? 14 : 6);
            if (fine) solid(SOL_CYL, {c.x, 0, c.z}, {1.05f, 0, 1.05f}, 0, gy, c.y - 1.2f, c.y - 1.2f, SF_CONCRETE);
          }
        }
      }
      if (!fine) continue;
      flush(0);
      flush(1);
    }
    if (!fine) return;
    for (int k = 0; k < 3; k++) {  // paint and lamps, cut to this tile
      const Way &w = wy[k];
      for (float s = k ? 12.f : 32.f; s + 6 < w.len_; s += 6) {
        vec3 dr, c = w.at(s + 3, &dr), rt = norm(vec3{-dr.z, 0, dr.x});
        if (c.z < z0 || c.z >= z1) continue;
        auto open = [&](float q) {
          for (int j = 0; j < 3; j++)
            if (j != k && wy[j].dist(c + rt * (q * (hw[k] - .35f))) < hw[j]) return false;
          return true;
        };
        if (k == 0)
          for (float q : {-.13f, .13f}) stripe(w, s, s + 6, q, .1f, 0xd8a81c, 0, 0, .022f);
        for (float q : {-1.f, 1.f})
          if ((fabsf(c.z - BR_Z) > 20 || c.y < 24) && open(q)) stripe(w, s, s + 6, q * (hw[k] - .35f), .1f, 0xe8e4d8, 0, 0, .022f);
      }
      for (float s = 40; s < w.len_ - 20; s += 32) {
        vec3 d, c = w.at(s, &d);
        if (c.z < z0 || c.z >= z1 || c.y < 2 || fabsf(c.z - BR_Z) < 24 || fabsf(c.z - RAMP_FORK.z) < 27) continue;
        vec3 r{-d.z, 0, d.x};
        r = norm(r);
        vec3 q = c + r * (hw[k] + .05f);
        prop(PR_LAMP, {q.x, c.y + .66f, q.z}, atan2f(-r.z, -r.x));
      }
    }
    if (RAMP_FORK.z - 20 >= z0 && RAMP_FORK.z - 20 < z1) {
      vec3 c{-497.45f, RAMP_FORK.y + .5f, RAMP_FORK.z - 20};
      m.st = S(0xf2b01a, M_PLAIN, .5f);
      for (int i = 0; i < 5; i++) m.cyl({c.x, c.y - .5f, c.z - i * .72f}, {c.x, c.y + .5f, c.z - i * .72f}, .34f, .34f, 12);
      solidBox({c.x - .4f, c.y - .5f, c.z - 3.3f}, {c.x + .4f, c.y + .5f, c.z + .4f}, SF_METAL, true);
      m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
      m.cyl({c.x, c.y, c.z - 3.6f}, {c.x, c.y + 4.4f, c.z - 3.6f}, .09f, .09f, 8, false);
      roadSignBoard({c.x - 2.1f, c.y + 2.6f, c.z - 3.5f}, {4.2f, 0, 0}, 1.8f, tGreen[8], .06f);
      solid(SOL_CYL, {c.x, 0, c.z - 3.6f}, {.1f, 0, .1f}, 0, c.y, c.y + 4.4f, c.y + 4.4f, SF_METAL, true);
    }
  }
  // ---- the Manhattan side of the river: 12th Avenue, the promenade, the piers and what is tied up at them ----
  static constexpr float PROM = -466, KERB12 = -453;
  static float bikeX(float z) { return lerp(-457.4f, -466.5f, smooth(58, 26, fabsf(z - BR_Z))); }  // the bike path swings through the arch of the anchorage
  // Timber-edged pier from the bulkhead west to x1. Solid down to the riverbed, so a swimmer meets a wall and looks for a ladder.
  void pier(float x0, float x1, float z0, float z1, bool fine, Finish top, float y = CURB, bool curb = true) {
    MB m = mb();
    m.st = top;
    m.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0});
    m.st = S(0x6b6154, M_STONE, .9f, 0, .6f);
    m.bbox({x0, y - .9f, z0}, {x1, y - .001f, z1}, 12);
    m.st = S(0x14171a, M_PLAIN, .95f);
    m.bbox({x0 + 1.1f, RIVERBED, z0 + 1.1f}, {x1 - 1.1f, y - .9f, z1 - 1.1f}, 12);
    if (!fine) return;
    solidBox({x0, RIVERBED, z0}, {x1, y, z1}, SF_CONCRETE);
    m.st = S(0x4a3c30, M_WOOD, .9f, 0, .6f);
    for (float z : {z0 + .25f, z1 - .25f})
      for (float x = x0 + 1.5f; x < x1; x += 4.5f) m.cyl({x, RIVERBED + 4, z}, {x, y - .85f, z}, .22f, .2f, 7, false);
    for (float z = z0 + 3; z < z1; z += 4) m.cyl({x0 + .25f, RIVERBED + 4, z}, {x0 + .25f, y - .85f, z}, .22f, .2f, 7, false);
    if (curb) {
      const Finish tim = S(0x5c4a38, M_WOOD, .85f, 0, .5f);
      auto beam = [&](vec3 lo, vec3 hi) {
        MB q = mb();
        q.st = tim;
        q.bbox(lo, hi, 4);
        solidBox(lo, hi, SF_WOOD, true);
      };
      beam({x0, y, z0}, {x1 - .3f, y + .3f, z0 + .3f});
      beam({x0, y, z1 - .3f}, {x1 - .3f, y + .3f, z1});
      beam({x0, y, z0}, {x0 + .3f, y + .3f, z1});
      rail({{x1, y + .31f, z0 + .15f}, {x0 + .15f, y + .31f, z0 + .15f}, {x0 + .15f, y + .31f, z1 - .15f}, {x1, y + .31f, z1 - .15f}}, SF_WOOD, "Stringpiece");
    }
    m.st = S(0x2c2e30, M_METAL, .6f);
    for (float z : {z0 + .8f, z1 - .8f})
      for (float x = x0 + 5; x < x1 - 2; x += 16) {
        m.cyl({x, y, z}, {x, y + .5f, z}, .17f, .14f, 10, false);
        m.cyl({x, y + .5f, z}, {x, y + .62f, z}, .25f, .25f, 10);
      }
    for (float x : {x0 + 9, (x0 + x1) * .5f}) {
      ladder({x, WATER_Y, z0}, -PI / 2, y - WATER_Y);
      ladder({x + 6, WATER_Y, z1}, PI / 2, y - WATER_Y);
    }
  }
  // A pile that is all that is left of a pier.
  void stumps(float x0, float x1, float z0, float z1, int seed, bool fine) {
    Rng r(seed);
    MB m = mb();
    if (!fine) x1 = std::min(x1, x0 + 70);
    for (float x = x0; x < x1; x += 4.4f)
      for (float z = z0; z < z1; z += 3.6f) {
        if (r.chance(.24f)) continue;
        float h = r.r(-1.7f, .7f), a = r.r(-.16f, .16f);
        vec3 q{x + r.r(-.4f, .4f), 0, z + r.r(-.4f, .4f)};
        m.st = S(rgb(0x4c4034) * r.r(.7f, 1.15f), M_WOOD, .95f, 0, .7f);
        m.cyl({q.x, WATER_Y - 1.4f, q.z}, {q.x + a, h, q.z + a}, .2f, .17f, fine ? 8 : 3, fine);
        if (fine) solid(SOL_CYL, q, {.2f, 0, .2f}, 0, RIVERBED, h, h, SF_WOOD, true);
      }
  }
  // Long shed with a shallow roof along x. Doors on the shore end; windows down both sides.
  void shed(float x0, float x1, float z0, float z1, float y, float h, unsigned wall, unsigned roof, bool fine, bool flat_ = false) {
    MB m = mb();
    m.st = S(wall, M_CORRUGATE, .8f);
    m.bbox({x0, y, z0}, {x1, y + h, z1}, 12);
    float zc = (z0 + z1) * .5f, rise = flat_ ? 0 : (z1 - z0) * .11f;
    m.st = S(roof, M_ROOF, .9f);
    if (flat_)
      m.quad({x0, y + h, z1}, {x1, y + h, z1}, {x1, y + h, z0}, {x0, y + h, z0});
    else {
      const float e = .8f;
      m.quad({x0 - e, y + h - .1f, z1 + e}, {x1 + e, y + h - .1f, z1 + e}, {x1 + e, y + h + rise, zc}, {x0 - e, y + h + rise, zc});
      m.quad({x1 + e, y + h - .1f, z0 - e}, {x0 - e, y + h - .1f, z0 - e}, {x0 - e, y + h + rise, zc}, {x1 + e, y + h + rise, zc});
      m.st = S(wall, M_CORRUGATE, .8f);
      m.quad({x1, y + h, z1}, {x1, y + h, z0}, {x1, y + h + rise, zc}, {x1, y + h, z1});
      m.quad({x0, y + h, z0}, {x0, y + h, z1}, {x0, y + h + rise, zc}, {x0, y + h, z0});
    }
    int n = std::max(1, (int)((x1 - x0) / 7));
    panes({x0, y, z1}, {1, 0, 0}, {0, 0, 1}, x1 - x0, n, 1, 4.6f, 1.7f, h - 3.0f, 3, (int)x0);
    panes({x1, y, z0}, {-1, 0, 0}, {0, 0, -1}, x1 - x0, n, 1, 4.6f, 1.7f, h - 3.0f, 3, (int)x0 + 3);
    if (!fine) return;
    solidBox({x0, y - 1, z0}, {x1, y + h, z1}, SF_METAL);
    if (rise > 0)
      for (float s : {-1.f, 1.f})
        solid(SOL_WEDGE, {(x0 + x1) * .5f, 0, zc + s * (z1 - z0) * .25f}, {(z1 - z0) * .25f, 0, (x1 - x0) * .5f}, s * -PI / 2, y + h - .3f, y + h, y + h + rise,
              SF_METAL);
    m.st = S(0x55595a, M_METAL, .6f);
    for (int i = 0; i <= n; i++) {
      float x = lerp(x0, x1, (float)i / n);
      for (float s : {-1.f, 1.f}) m.box({x, y + h * .5f, (s < 0 ? z0 : z1) + s * .08f}, {.12f, h * .5f, .08f}, 12);
    }
    for (float s : {-1.f, 1.f}) m.box({(x0 + x1) * .5f, y + .5f, (s < 0 ? z0 : z1) + s * .05f}, {(x1 - x0) * .5f, .5f, .05f}, 4);
  }
  // Roll-up doors in a wall. o: foot of the wall, r: along, n: out.
  void docks(vec3 o, vec3 r, vec3 n, float w, int k, float dw, float dh, int tag = -1) {
    MB m = facade(o, r, n);
    for (int i = 0; i < k; i++) {
      float x = (i + .5f) * w / k - dw * .5f;
      rollGate(m, x, 0, dw, dh, tGate, tag < 0 ? -1 : tag + i);
      m.st = S(0xd8a81c, M_PAINT, .7f);
      m.bbox({x - .22f, 0, .02f}, {x - .08f, 1.1f, .14f}, 16);
      m.bbox({x + dw + .08f, 0, .02f}, {x + dw + .22f, 1.1f, .14f}, 16);
    }
  }
  void say(int k, vec3 a, vec3 r, float h, float emis = .05f) { sign(a, r, {0, h, 0}, tSay[k], emis); }
  void lawn(float x0, float x1, float z0, float z1, float y) {
    MB m = mb();
    m.st = S(0x64763e, M_GRASS, .9f);
    m.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0});
  }
  // Leafy crown for planting in numbers: a few hundred vertices near, one blob far away.
  void grove(float x, float y, float z, float h, unsigned leaf, int seed, bool fine) {
    Rng r(seed);
    MB m = mb();
    m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
    m.cyl({x, y - .4f, z}, {x + r.r(-.2f, .2f), y + h * .5f, z}, h * .028f, h * .016f, fine ? 7 : 4, false);
    vec3 c{x, y + h * .66f, z}, lc = rgb(leaf) * r.r(.8f, 1.1f);
    if (!fine) {
      m.crown(c, {h * .27f, h * .34f, h * .27f}, lc * .9f, (float)seed);
      return;
    }
    for (int b = 0; b < 4; b++) {
      float a = TAU * b / 4 + r.r(0, 1);
      m.cyl({x, y + h * r.r(.3f, .45f), z}, {x + cosf(a) * h * .16f, y + h * .66f, z + sinf(a) * h * .16f}, h * .012f, h * .006f, 5, false);
    }
    for (int i = 0; i < 130; i++) {
      vec3 d = r.dir(), t = c + vec3{d.x * h * .27f, d.y * h * .34f, d.z * h * .27f} * r.r(.32f, 1.05f), n = norm(d + r.dir() * .7f),
           u = norm(cross(n, r.dir())), w = cross(n, u);
      float s = h * r.r(.055f, .090f);
      m.st = S(lc * r.r(.65f, 1.2f), M_LEAF, .85f);
      vec2 o{(float)r.i(9), (float)r.i(9)};
      uint32_t k = m.vert(t - u * s - w * s, d, o);
      m.vert(t + u * s - w * s, d, {o.x + 1, o.y});
      m.vert(t + u * s + w * s, d, {o.x + 1, o.y + 1});
      m.vert(t - u * s + w * s, d, {o.x, o.y + 1});
      m.tri(k, k + 1, k + 2);
      m.tri(k, k + 2, k + 3);
    }
    solid(SOL_CYL, {x, 0, z}, {.2f, 0, .2f}, 0, y - .5f, y + 3, y + 3, SF_WOOD, true);
  }
  static unsigned fall(Rng &r) {
    static const unsigned c[] = {0x5f7a30, 0x6c8232, 0xb79a2a, 0xc8761c, 0xa8481f, 0x4f6e2c, 0xd0a030};
    return c[r.i(7)];
  }
  // Swept-wing carrier jet, nose +x. kind: 0 twin-tail fighter, 1 single-tail attack plane.
  void jet(vec3 p, float yaw, int kind, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    Finish sk = S(kind ? 0xb8bec0 : 0x8f999e, M_METAL, .55f), dk = S(0x4a5256, M_METAL, .6f);
    int seg = fine ? 14 : 6;
    m.st = sk;
    lathe(m, {-6.5f, 2.0f, 0}, {1, 0, 0}, {{.55f, 0}, {.8f, 1.2f}, {.95f, 4}, {.95f, 8}, {.72f, 11}, {.34f, 13.6f}, {.02f, 15}}, seg);
    m.st = dk;
    lathe(m, {-6.5f, 2.0f, 0}, {-1, 0, 0}, {{.55f, 0}, {.42f, .5f}, {.02f, .52f}}, seg);
    m.st = sk;
    for (float s : {-1.f, 1.f}) {
      m.st = sk;
      auto Q = [&](float x, float y, float z) { return vec3{x, y, z * s}; };
      plate(m, Q(2.6f, 2.0f, .7f), Q(-1.6f, 1.95f, 5.4f), Q(-3.3f, 1.95f, 5.4f), Q(-3.6f, 2.0f, .7f), .14f);
      plate(m, Q(-4.2f, 2.05f, .6f), Q(-6.0f, 2.05f, 2.9f), Q(-7.2f, 2.05f, 2.9f), Q(-6.7f, 2.05f, .6f), .1f);
      if (!kind) {
        plate(m, Q(-3.4f, 2.5f, .75f), Q(-5.6f, 5.0f, 1.25f), Q(-6.7f, 5.0f, 1.25f), Q(-6.0f, 2.5f, .75f), .1f);
        m.st = dk;
        m.box(Q(1.2f, 1.75f, 1.05f), {2.4f, .5f, .32f});
        m.st = sk;
      }
      if (fine) {
        m.st = S(0xe8e4d8, M_PLAIN, .6f);
        m.cyl(Q(-3.4f, 1.75f, 3.4f), Q(.2f, 1.75f, 3.4f), .12f, .1f, 8);
        m.st = S(0x2a2c2e, M_METAL, .5f);
        m.cyl(Q(-1.8f, .5f, 1.2f), Q(-1.8f, 1.6f, .7f), .07f, .07f, 6, false);
        m.st = S(0x141414, M_RUBBER, .9f);
        m.cyl(Q(-1.8f, .38f, 1.05f), Q(-1.8f, .38f, 1.35f), .38f, .38f, 14);
      }
    }
    m.st = sk;
    if (kind) plate(m, {-3.2f, 2.8f, .06f}, {-6.0f, 5.6f, .06f}, {-7.1f, 5.6f, .06f}, {-6.4f, 2.8f, .06f}, .12f);
    m.st = S(0x2a3a40, M_METAL, .12f, 0, .9f);
    m.ball({4.6f, 2.72f, 0}, {1.5f, .52f, .48f}, fine ? 14 : 6, fine ? 8 : 4);
    m.st = dk;
    m.cyl({5.2f, .3f, 0}, {5.0f, 1.5f, 0}, .08f, .08f, 6, false);
    if (fine) {
      m.st = S(0x141414, M_RUBBER, .9f);
      m.cyl({5.2f, .3f, -.12f}, {5.2f, .3f, .12f}, .3f, .3f, 14);
      vec3 f = yawDir(yaw);
      solid(SOL_BOX, p + f * .8f, {7.2f, 0, .95f}, yaw, p.y, p.y + 2.9f, p.y + 2.9f, SF_METAL, true);
      solid(SOL_BOX, p - f * 1.6f, {2.4f, 0, 5.2f}, yaw, p.y + 1.7f, p.y + 2.0f, p.y + 2.0f, SF_METAL, true);
    }
  }
  void helicopter(vec3 p, float yaw, unsigned c, unsigned trim, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(c, M_CARPAINT, .25f);
    int s = fine ? 18 : 8;
    m.ball({.4f, 1.75f, 0}, {2.3f, 1.15f, 1.05f}, s, s / 2);
    m.st = S(trim, M_CARPAINT, .3f);
    m.cyl({-1.4f, 2.1f, 0}, {-6.4f, 2.5f, 0}, .42f, .14f, s / 2, false);
    plate(m, {-5.9f, 2.4f, .05f}, {-7.2f, 4.0f, .05f}, {-7.7f, 4.0f, .05f}, {-6.6f, 2.4f, .05f}, .1f);
    m.st = S(0x1c2a30, M_METAL, .08f, 0, 1);
    m.ball({1.25f, 1.85f, 0}, {1.55f, .88f, .97f}, s, s / 2);
    m.st = S(0x2a2c2e, M_METAL, .5f);
    m.cyl({0, 2.8f, 0}, {0, 3.35f, 0}, .14f, .1f, 8);
    for (int k = 0; k < 4; k++) {
      float a = k * PI / 2 + .5f;
      vec3 d{cosf(a), 0, sinf(a)};
      strut(m, {d.x * .2f, 3.3f, d.z * .2f}, {d.x * 5.4f, 3.16f, d.z * 5.4f}, .3f, .035f);
    }
    if (!fine) return;
    m.cyl({-6.9f, 3.0f, .2f}, {-6.9f, 3.0f, .26f}, .85f, .85f, 16);
    for (float q : {-1.05f, 1.05f}) {
      m.cyl({-1.7f, .08f, q}, {2.1f, .08f, q}, .055f, .055f, 7);
      m.cyl({2.1f, .08f, q}, {2.5f, .3f, q}, .055f, .04f, 7);
      for (float x : {-1.f, 1.1f}) m.cyl({x, .08f, q}, {x, .95f, q * .6f}, .045f, .045f, 6, false);
    }
    solid(SOL_BOX, p + yawDir(yaw) * .3f, {2.2f, 0, 1.0f}, yaw, p.y, p.y + 2.8f, p.y + 2.8f, SF_METAL, true);
    solid(SOL_BOX, p - yawDir(yaw) * 4.4f, {2.6f, 0, .25f}, yaw, p.y + 1.7f, p.y + 2.7f, p.y + 2.7f, SF_METAL, true);
  }
  // Passenger boat with glazed decks, bow +x, stern at p. decks: how many; name: sign on its side, or -1.
  void tourBoat(vec3 p, float yaw, float L, float B, int decks, unsigned hullC, unsigned band_, int name, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    Finish wh = S(0xeeece4, M_PLAIN, .45f);
    float y = .1f;
    hull(m, L, B, y + .5f, 2.4f, S(hullC, M_CARPAINT, .4f), 0x5a1e18, fine ? 14 : 7, .6f, .8f, .86f);
    m.st = S(0x8a8f8e, M_PLAIN, .8f);
    deckTop(m, L, B, y, .6f, .86f, 0, fine ? 12 : 6);
    float a = L * .06f, b = L * .74f, w = B * .5f - .55f;
    for (int d = 0; d < decks; d++) {
      float y0 = y + d * 2.6f, k = d * .8f;
      m.st = wh;
      m.bbox({a + k, y0, -w}, {b - k * 2, y0 + .85f, w}, 4);
      m.bbox({a + k - .4f, y0 + 2.35f, -w - .25f}, {b - k * 2 + .6f, y0 + 2.6f, w + .25f});
      m.st = S(band_, M_PLAIN, .5f);
      m.bbox({a + k, y0 + .85f, -w - .02f}, {b - k * 2, y0 + 1.0f, w + .02f}, 12);
      for (int s = 0; s < 2; s++) {
        MB q = facade(xform(m.X, {s ? b - k * 2 : a + k, y0 + 1, s ? -w : w}), xdir(m.X, {s ? -1.f : 1.f, 0, 0}), xdir(m.X, {0, 0, s ? -1.f : 1.f}));
        q.st = S(0xffffff, M_WINDOW, .1f);
        float l = b - a - 3 * k;
        q.quadUV({0, 0, 0}, {l, 0, 0}, {l, 1.36f, 0}, {0, 1.36f, 0}, {s * 40.f + d * 13, 1, s * 40.f + d * 13 + l, 2.36f});
        q.st = wh;
        if (fine)
          for (float x = 0; x <= l; x += 2.4f) q.bbox({x - .07f, 0, 0}, {x + .07f, 1.36f, .05f}, 16);
      }
      m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
      m.quad({b - k * 2, y0 + 1, w}, {b - k * 2, y0 + 1, -w}, {b - k * 2, y0 + 2.36f, -w}, {b - k * 2, y0 + 2.36f, w});
      m.quad({a + k, y0 + 1, -w}, {a + k, y0 + 1, w}, {a + k, y0 + 2.36f, w}, {a + k, y0 + 2.36f, -w});
    }
    float yt = y + decks * 2.6f;
    m.st = wh;
    m.bbox({b * .55f, yt, -1.6f}, {b * .55f + 3.4f, yt + 1, 1.6f}, 4);
    m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
    m.bbox({b * .55f + .05f, yt + 1, -1.55f}, {b * .55f + 3.35f, yt + 1.7f, 1.55f}, 12);
    m.st = wh;
    m.bbox({b * .55f - .3f, yt + 1.7f, -1.9f}, {b * .55f + 3.8f, yt + 1.9f, 1.9f});
    m.cyl({b * .5f, yt, 0}, {b * .5f, yt + 4.6f, 0}, .07f, .04f, 6, false);
    if (name >= 0)
      for (int s = 0; s < 2; s++) {
        float w2 = L * .44f;
        decal(m, {s ? a + L * .56f : a + L * .12f, -1.25f, s ? -B * .5f - .06f : B * .5f + .06f}, {s ? -w2 : w2, 0, 0}, {0, w2 * .115f, 0}, tSay[name]);
      }
    if (!fine) return;
    m.st = S(0xb8bcbc, M_METAL, .4f, 0, .7f);
    for (float s : {-1.f, 1.f})
      for (float h : {.5f, 1.f}) {
        m.cyl({a + decks * .8f, yt + h, s * w}, {b - decks * 1.6f, yt + h, s * w}, .025f, .025f, 5, false);
        if (h > .9f)
          for (float x = a + decks * .8f; x < b - decks * 1.6f; x += 2) m.cyl({x, yt, s * w}, {x, yt + 1, s * w}, .02f, .02f, 5, false);
      }
    hullSolid(p, yaw, L, B, y, SF_METAL);
    vec3 f = yawDir(yaw);
    solid(SOL_BOX, p + f * ((a + b) * .5f), {(b - a) * .5f, 0, w}, yaw, y, yt, yt, SF_METAL);
  }
  void container(MB &m, vec3 lo, bool alongX, unsigned c, int tag, float L = 12.2f) {
    vec3 h = alongX ? vec3{L * .5f, 1.3f, 1.22f} : vec3{1.22f, 1.3f, L * .5f}, q = lo + vec3{alongX ? L * .5f : 1.22f, 1.3f, alongX ? 1.22f : L * .5f};
    m.st = S(c, M_CORRUGATE, .7f);
    m.box(q, h, 4);
    if (tag >= 0) {
      float s = tag & 1 ? 1.f : -1.f, w = 6;
      if (alongX)
        decal(m, {q.x - s * w * .5f, lo.y + .7f, q.z + s * 1.235f}, {s * w, 0, 0}, {0, w * .2f, 0}, tSay[32 + (tag >> 1) % 6]);
      else
        decal(m, {q.x + s * 1.235f, lo.y + .7f, q.z + s * w * .5f}, {0, 0, -s * w}, {0, w * .2f, 0}, tSay[32 + (tag >> 1) % 6]);
    }
  }

  // USS Vigilance: flight deck 15 m above the river, reached by a long ramp from the pier; a stunt jump over the bow.
  void carrier(bool fine) {
    const float XS = -488, L = 214, ZC = 46, Y = 15, B = 32;
    MB m = mb();
    vec3 p{XS, 0, ZC};
    m.X = mAt(p, PI);
    Finish gr = S(0x6d777c, M_PLAIN, .6f), dk = S(0x4b5054, M_ASPHALT, .9f);
    hull(m, L - 4, B - 4, Y - 1.4f, 14, S(0x7c868a, M_METAL, .75f, 0, .25f), 0x4e1d1a, fine ? 26 : 12, .62f, .0f, .8f);
    std::vector<vec2> o = {{0, -17},         {L * .42f, -17}, {L * .60f, -14}, {L * .97f, -9.5f}, {L, -7},        {L, 7},
                           {L * .97f, 9.5f}, {L * .78f, 14},  {L * .70f, 21},  {L * .22f, 21},    {L * .12f, 15}, {0, 15}};
    m.st = dk;
    for (size_t i = 0; i + 1 < o.size() / 2; i++) {
      vec2 a = o[i], b = o[i + 1], c = o[o.size() - 2 - i], d = o[o.size() - 1 - i];
      m.quad({d.x, Y, d.y}, {c.x, Y, c.y}, {b.x, Y, b.y}, {a.x, Y, a.y});
      m.st = S(0x5a6266, M_METAL, .7f);
      m.quad({a.x, Y - 1.6f, a.y}, {b.x, Y - 1.6f, b.y}, {c.x, Y - 1.6f, c.y}, {d.x, Y - 1.6f, d.y});
      m.st = dk;
    }
    m.st = gr;
    for (size_t i = 0; i < o.size(); i++) {
      vec2 a = o[i], b = o[(i + 1) % o.size()];
      m.quad({b.x, Y - 1.6f, b.y}, {a.x, Y - 1.6f, a.y}, {a.x, Y, a.y}, {b.x, Y, b.y});
    }
    const mat4 M0 = m.X;
    auto W_ = [&](vec3 q) { return xform(M0, q); };
    auto mark = [&](vec2 a, vec2 b, float w, unsigned c) {
      m.st = S(c, M_PAINT, .8f);
      vec2 d = norm(b - a), n{-d.y * w * .5f, d.x * w * .5f};
      m.quad({a.x + n.x, Y + .012f, a.y + n.y}, {b.x + n.x, Y + .012f, b.y + n.y}, {b.x - n.x, Y + .012f, b.y - n.y}, {a.x - n.x, Y + .012f, a.y - n.y});
    };
    mark({3, -5}, {L * .72f, 13}, .5f, 0xe8e4d8);
    mark({5, -14}, {L * .55f, 2}, .4f, 0xe8e4d8);
    for (int i = 0; i < 9; i++) {
      vec2 a{6.f + i * 14, -9 + i * 1.7f};
      mark(a, a + vec2{7, .85f}, .35f, 0xd8a81c);
    }
    mark({L * .6f, -6}, {L - 4, -4}, .35f, 0xd8d4c8);
    mark({L * .6f, 6}, {L - 4, 4}, .35f, 0xd8d4c8);
    m.st = S(0xffffff, M_SIGN, .8f);
    m.quadUV({L - 12, Y + .02f, 5}, {L - 12, Y + .02f, -5}, {L - 22, Y + .02f, -5}, {L - 22, Y + .02f, 5}, tSay[2]);
    for (int s = 0; s < 2; s++) decal(m, {s ? L - 9.f : L - 25, Y - 6.5f, s ? -6.9f : 6.9f}, {s ? -14.f : 14, 0, s ? -5.f : -5.f}, {0, 5, 0}, tSay[2]);
    const float ix = L * .47f;
    m.st = gr;
    auto bx = [&](vec3 lo, vec3 hi) {
      m.bbox(lo, hi, 4);
      if (fine) {
        vec3 a = W_(lo), b = W_(hi);
        solidBox({std::min(a.x, b.x), lo.y, std::min(a.z, b.z)}, {std::max(a.x, b.x), hi.y, std::max(a.z, b.z)}, SF_METAL);
      }
    };  // the island, on the starboard side
    bx({ix, Y, -16.6f}, {ix + 26, Y + 6, -10});
    bx({ix + 3, Y + 6, -16.2f}, {ix + 22, Y + 9.4f, -10.6f});
    bx({ix + 6, Y + 9.4f, -15.8f}, {ix + 18, Y + 12.4f, -10});
    m.bbox({ix + 8, Y + 12.4f, -15}, {ix + 13, Y + 18, -11.5f}, 4);
    m.st = S(0x26292b, M_METAL, .6f);
    m.bbox({ix + 7.8f, Y + 18, -15.2f}, {ix + 13.2f, Y + 19, -11.3f}, 4);
    m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
    m.bbox({ix + 5.9f, Y + 10.6f, -15.9f}, {ix + 18.1f, Y + 11.8f, -9.9f}, 12);
    m.st = S(0x6a7276, M_METAL, .6f);
    m.cyl({ix + 15.5f, Y + 12, -13}, {ix + 15.5f, Y + 31, -13}, .45f, .18f, fine ? 8 : 4, false);
    for (float h : {19.f, 23.f, 27.f}) m.bbox({ix + 15.2f, Y + h, -13 - (31 - h) * .4f}, {ix + 15.8f, Y + h + .25f, -13 + (31 - h) * .4f});
    m.bbox({ix + 13.4f, Y + 22, -15.6f}, {ix + 13.8f, Y + 25, -10.4f});
    for (int k = 0; k < 2; k++) decal(m, {ix + (k ? 25.f : 1), Y + 2.6f, k ? -16.65f : -9.95f}, {k ? -10.f : 10, 0, 0}, {0, 2.4f, 0}, tSay[1]);
    struct Pk {
      float x, z, a;
      int k;
    };
    for (Pk q : {Pk{L * .70f, 16.6f, -2.6f, 0}, Pk{L * .30f, -11, -.4f, 1}, Pk{L * .21f, -11, -.4f, 1}, Pk{L * .60f, 15.6f, -2.6f, 0},
                 Pk{L * .50f, 16.6f, -2.6f, 0}, Pk{L * .40f, 16.6f, -2.6f, 1}})
      jet(W_({q.x, Y, q.z}), PI + q.a, q.k, fine);
    helicopter(W_({L * .12f, Y, 9.5f}), 2.2f, 0x6a7a5a, 0x5a6a4c, fine);
    // the ramp up from the pier, and the pier's gangway shed
    vec3 a{-500, CURB, 17}, b{-606, Y, 17};
    Way w({a, b});
    ribbon(w, 0, 1, -3.4f, 3.4f, .01f, S(0x9a958a, M_SIDEWALK, .9f));
    m.X = mat4();
    m.st = S(0x7f8a8e, M_METAL, .6f);
    m.quad({a.x, -.3f, 20.4f}, {b.x, Y - .5f, 20.4f}, {b.x, Y - .5f, 13.6f}, {a.x, -.3f, 13.6f});
    for (float z : {13.6f, 20.4f}) {
      strut(m, {a.x, a.y - .1f, z}, {b.x, b.y - .1f, z}, .14f, .5f);
      if (z < 17) strut(m, {a.x, a.y + 1, z}, {b.x, b.y + 1, z}, .07f, .07f);
    }
    m.st = S(0x9a958a, M_SIDEWALK, .9f);
    m.bbox({-618, Y - .5f, 13.6f}, {-606, Y, 26.2f});
    m.st = S(0x7f8a8e, M_METAL, .6f);
    for (float x = -524; x > -620; x -= 15) {
      float y = std::min(Y, lerp(CURB, Y, (-500 - x) / 106)) - .5f;
      for (float z : {14.f, 20.f}) m.cyl({x, CURB, z}, {x, y, z}, .2f, .2f, 8, false);
      if (fine) solidBox({x - .25f, 0, 13.75f}, {x + .25f, y, 20.25f}, SF_METAL, true);
    }
    for (float z : {7.8f, 0.f})
      if (z > 1) {
        m.st = S(0xffffff, M_PLAIN);
        shed(-560, -492, 3.4f, 11.2f, CURB, 5, 0xd8d8d0, 0x4c5a66, fine);
        say(1, {-491.6f, 3, 11.2f}, {0, 0, -7.8f}, 1.6f);
      }
    if (!fine) return;
    slope(a, b, 3.4f, 1.2f, 0, SF_METAL, false, .2f);
    slope({a.x - 14, a.y + 1.98f, 13.6f}, {b.x, b.y, 13.6f}, .06f, .2f, 1.04f, SF_METAL, true);
    rail({{a.x, a.y + 1.05f, 13.6f}, {b.x, b.y + 1.05f, 13.6f}}, SF_METAL, "Gangway Rail");
    solidBox({-618, Y - 1.6f, 13.6f}, {-606, Y, 26.2f}, SF_METAL);
    for (vec2 z : {vec2{13.6f, 13.7f}}) solidBox({-618, Y, z.x}, {-606, Y + 1.04f, z.y}, SF_METAL, true);
    hullSolid(p, PI, L - 4, B - 4, Y - 1.4f);
    auto wp = [&](std::initializer_list<int> id) {
      Poly q;
      for (int i : id) {
        vec3 v = W_({o[i].x, 0, o[i].y});
        q.push_back({v.x, v.z});
      }
      solidPoly(q, Y - 1.6f, Y, SF_ASPHALT);
    };
    wp({0, 1, 2, 9, 10, 11});
    wp({2, 3, 6, 7, 8, 9});
    wp({3, 4, 5, 6});
    // safety nets along the deck edge, catwalk lights, planes' chocks and the jump
    m.st = S(0xb8a030, M_PAINT, .7f);
    for (size_t i = 0; i < o.size(); i++) {
      vec3 u = W_({o[i].x, Y + .06f, o[i].y}), v = W_({o[(i + 1) % o.size()].x, Y + .06f, o[(i + 1) % o.size()].y});
      if (i == 4) continue;
      m.st = S(0xc0b04a, M_METAL, .6f);
      strut(m, u, v, .22f, .14f);
      rail({u + vec3{0, .08f, 0}, v + vec3{0, .08f, 0}}, SF_METAL, "Flight Deck Edge");
    }
    kicker(XS - L + 9, ZC, PI, 7, 4, 2.6f, Y);
    say(3, {XS - L * .5f, Y + .02f, ZC - 1}, {-1, 0, 0}, .01f);
    ladder({XS - 60, WATER_Y, ZC + 16}, PI / 2, Y - WATER_Y);
  }
  void submarine(vec3 p, bool fine) {
    MB m = mb();
    m.X = mAt(p, PI);
    m.st = S(0x24282a, M_METAL, .6f);
    int s = fine ? 20 : 8;
    lathe(m, {0, WATER_Y + .2f, 0}, {1, 0, 0}, {{.1f, 0}, {1.4f, 8}, {2.7f, 20}, {2.9f, 32}, {2.9f, 66}, {2.4f, 78}, {1.3f, 84}, {.05f, 87}}, s);
    m.bbox({44, .4f, -.85f}, {53, 6.2f, .85f}, 4);
    m.bbox({47, 4.6f, -3}, {49, 4.8f, 3});
    m.bbox({22, .4f, -1.0f}, {66, .9f, 1.0f}, 4);
    m.cyl({50, 6, 0}, {50, 9.4f, 0}, .12f, .1f, 6);
    m.cyl({47.5f, 6, .3f}, {47.5f, 8.4f, .3f}, .09f, .08f, 6);
    m.st = S(0xffffff, M_SIGN);
    decal(m, {45.5f, 2.6f, .87f}, {5, 0, 0}, {0, 1.7f, 0}, tSay[4]);
    decal(m, {50.5f, 2.6f, -.87f}, {-5, 0, 0}, {0, 1.7f, 0}, tSay[4]);
    if (fine) {
      solidBox({p.x - 82, RIVERBED, p.z - 2.4f}, {p.x - 6, .9f, p.z + 2.4f}, SF_METAL);
      solidBox({p.x - 53, .9f, p.z - .85f}, {p.x - 44, 6.2f, p.z + .85f}, SF_METAL);
      rail({{p.x - 22, .92f, p.z + 1}, {p.x - 66, .92f, p.z + 1}}, SF_METAL, "Submarine");
    }
  }
  // Delta-winged airliner of another age, on a barge.
  void airliner(vec3 p, float yaw, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    Finish wh = S(0xf2f1ec, M_CARPAINT, .3f);
    int s = fine ? 18 : 8;
    m.st = wh;
    lathe(m, {-24, 5.2f, 0}, {1, 0, 0}, {{.06f, 0}, {.9f, 8}, {1.45f, 16}, {1.45f, 42}, {1.1f, 49}, {.5f, 54}, {.04f, 58}}, s);
    for (float q : {-1.f, 1.f}) {
      auto Q = [&](float x, float z) { return vec3{x, 4.6f, z * q}; };
      plate(m, Q(20, .8f), Q(2, 4.2f), Q(-16, 4.2f), Q(-18, .8f), .4f);
      plate(m, Q(2, 4.2f), Q(-13, 12.4f), Q(-16.5f, 12.4f), Q(-16, 4.2f), .25f);
      m.st = S(0xb8bcc0, M_METAL, .4f);
      m.box(Q(-11, 5.6f) - vec3{0, 1.1f, 0}, {5.5f, .8f, 1.3f});
      m.st = wh;
      m.st = S(0x2a2c2e, M_METAL, .6f);
      m.cyl({-4, 0, q * 3.4f}, {-4, 4.3f, q * 3.4f}, .2f, .2f, 6, false);
      m.st = wh;
    }
    plate(m, {-10, 6.4f, .12f}, {-22, 12.6f, .12f}, {-26, 12.6f, .12f}, {-23, 6, .12f}, .24f);
    m.st = S(0x2a2c2e, M_METAL, .6f);
    m.cyl({19, 0, 0}, {19, 4.2f, 0}, .18f, .18f, 6, false);
    m.st = S(0x24343a, M_METAL, .15f, 0, .8f);
    for (float q : {-1.f, 1.f}) m.bbox({-6, 5.55f, q * 1.40f - .05f}, {22, 5.8f, q * 1.40f + .05f}, 12);
    decal(m, {2, 6.0f, 1.32f}, {12, 0, 0}, {0, .85f, 0}, tSay[5]);
    decal(m, {14, 6.0f, -1.32f}, {-12, 0, 0}, {0, .85f, 0}, tSay[5]);
    if (fine) {
      vec3 f = yawDir(yaw);
      solid(SOL_BOX, p + f * 3, {26, 0, 1.4f}, yaw, 3.6f, 6.6f, 6.6f, SF_METAL);
      solid(SOL_BOX, p - f * 9, {9, 0, 10}, yaw, 4.2f, 4.65f, 4.65f, SF_METAL, true);
    }
  }
  // The cruise ship at the passenger terminal.
  void liner(bool fine) {
    const float XS = -486, L = 212, B = 27, ZC = -334;
    vec3 p{XS, 0, ZC};
    MB m = mb();
    m.X = mAt(p, PI);
    Finish wh = S(0xf2f0ea, M_PLAIN, .45f);
    hull(m, L, B, 7.5f, 16, S(0x1d2c52, M_CARPAINT, .45f), 0x7a2018, fine ? 26 : 12, .68f, 2.2f, .85f);
    m.st = S(0xa8805a, M_WOOD, .8f, 0, .4f);
    deckTop(m, L, B, 7.5f, .68f, .85f, 2.2f, fine ? 20 : 8);
    const int N = 6;
    for (int d = 0; d < N; d++) {
      float x0 = 10 + d * 1.6f, x1 = L * .80f - d * 4.2f, w = B * .5f - .6f - (d > 3 ? 1.2f : 0), y = 7.5f + d * 2.9f;
      m.st = wh;
      m.bbox({x0, y, -w}, {x1, y + 2.9f, w}, 4);
      m.bbox({x0 - .8f, y + 2.7f, -w - .6f}, {x1 + 1.2f, y + 2.9f, w + .6f});
      for (int s = 0; s < 2; s++) {
        MB q = facade(xform(m.X, {s ? x1 : x0, y, s ? -w : w}), xdir(m.X, {s ? -1.f : 1.f, 0, 0}), xdir(m.X, {0, 0, s ? -1.f : 1.f}));
        float l = x1 - x0;
        q.st = S(0xffffff, M_WINDOW, .1f);
        q.quadUV({1, .5f, .03f}, {l - 1, .5f, .03f}, {l - 1, 2.3f, .03f}, {1, 2.3f, .03f}, {d * 31.f + s * 77, .9f, d * 31.f + s * 77 + l - 2, 2.7f});
        if (fine) {
          q.st = wh;
          for (float x = 1; x < l; x += 3.1f) q.bbox({x - .09f, 0, 0}, {x + .09f, 2.7f, .5f}, 16);
          q.st = S(0x8fb0b8, M_METAL, .2f, 0, .6f);
          q.quad({1, .1f, .52f}, {l - 1, .1f, .52f}, {l - 1, 1.0f, .52f}, {1, 1.0f, .52f});
        }
      }
      m.st = S(0x24343a, M_METAL, .12f, 0, .9f);
      if (d >= 3) m.bbox({x1 - .1f, y + .9f, -w + .4f}, {x1 + .04f, y + 2.2f, w - .4f}, 12);
    }
    float yt = 7.5f + N * 2.9f;
    m.st = wh;
    m.bbox({60, yt, -8}, {120, yt + 3, 8}, 4);
    m.st = S(0x2f86b8, M_METAL, .08f, 0, .4f);
    m.quad({28, yt + .06f, 4}, {48, yt + .06f, 4}, {48, yt + .06f, -4}, {28, yt + .06f, -4});
    m.st = S(0xd8481f, M_CARPAINT, .4f);
    for (float x : {66.f, 88.f}) {
      vec3 a{x, yt + 3, 0}, b{x - 3.4f, yt + 12.5f, 0};
      m.cyl(a, b, 3.6f, 3.1f, fine ? 20 : 8, false);
      m.st = S(0x1d2c52, M_PLAIN, .5f);
      m.cyl(b - vec3{0, 1.8f, 0}, b + vec3{-.1f, .2f, 0}, 3.2f, 3.2f, fine ? 20 : 8);
      m.st = S(0xd8481f, M_CARPAINT, .4f);
    }
    m.st = wh;
    m.cyl({112, yt + 3, 0}, {110, yt + 15, 0}, .5f, .2f, 8, false);
    m.bbox({109.6f, yt + 9, -4}, {111.4f, yt + 9.4f, 4});
    for (int s = 0; s < 2; s++) {
      float z = (B * .5f + .9f) * (s ? -1 : 1);
      if (fine || s == 0)
        for (float x = 24; x < 150; x += 12) {
          m.st = S(0xe8641c, M_CARPAINT, .4f);
          m.ball({x, 11.2f, z}, {4.0f, 1.0f, 1.1f}, fine ? 10 : 6, fine ? 6 : 4);
          m.st = wh;
          m.box({x, 11.8f, z}, {3.2f, .7f, .9f});
        }
      decal(m, {s ? L * .93f : L * .72f, 4.6f, s ? -B * .5f + .8f : B * .5f - .8f}, {s ? -L * .2f : L * .2f, 0, s ? -4.2f : -4.2f}, {0, 2.9f, 0}, tSay[6]);
    }
    decal(m, {-.1f, 3, -7}, {0, 0, 14}, {0, 1.6f, 0}, tSay[6]);
    if (fine) {
      hullSolid(p, PI, L, B, 7.5f);
      solidBox({XS - L * .80f, 7.5f, ZC - B * .5f + .6f}, {XS - 10, yt, ZC + B * .5f - .6f}, SF_METAL);
      m.X = mat4();
      m.st = S(0xe8e8e2, M_METAL, .6f);
      strut(m, {-560, 9.6f, -315}, {-560, 9.6f, -320}, 3, 3);
    }
  }
  // A sand barge moored off the end of a jump: x1 its near end, L its length. The sand runs up at the far end, so that what lands on it stays on it.
  void landing(float x1, float zc, float L, bool fine) {
    const float Y = .9f, B = 10, x0 = x1 - L;
    MB m = mb();
    m.st = S(0x6a4438, M_METAL, .8f);
    m.bbox({x0, WATER_Y - 1.2f, zc - B}, {x1, Y, zc + B}, 4 | 8);
    const Finish sand = S(0xb89a68, M_ROOF, .95f), rim = S(0xd8a81c, M_METAL, .7f);
    m.st = sand;
    m.quad({x0 + 12, Y, zc + B}, {x1, Y, zc + B}, {x1, Y, zc - B}, {x0 + 12, Y, zc - B});
    m.quad({x0, Y + 3, zc + B}, {x0 + 12, Y, zc + B}, {x0 + 12, Y, zc - B}, {x0, Y + 3, zc - B});
    m.st = S(0x6a4438, M_METAL, .8f);
    for (float s : {-1.f, 1.f}) {
      vec3 a{x0, Y, zc + s * B}, b{x0 + 12, Y, zc + s * B}, c{x0, Y + 3, zc + s * B};
      if (s > 0)
        m.quad(a, b, b, c);
      else
        m.quad(b, a, c, b);
    }
    m.quad({x0, Y, zc - B}, {x0, Y, zc + B}, {x0, Y + 3, zc + B}, {x0, Y + 3, zc - B});
    m.st = rim;
    for (float s : {-1.f, 1.f}) m.bbox({x0 + 12, Y, zc + s * (B - .15f) - .15f}, {x1, Y + .45f, zc + s * (B - .15f) + .15f}, 4);
    m.st = S(0xf2f0e8, M_PAINT, .8f);
    for (int i = 0; i < 3; i++) {
      float x = x1 - 10 - i * 15.f;
      for (float s : {-1.f, 1.f}) m.quad({x - 4, Y + .015f, zc}, {x, Y + .015f, zc + s * 4}, {x + 1.6f, Y + .015f, zc + s * 4}, {x - 2.4f, Y + .015f, zc});
    }
    if (!fine) return;
    solidBox({x0, RIVERBED, zc - B}, {x1, Y, zc + B}, SF_DIRT);
    solid(SOL_WEDGE, {x0 + 6, 0, zc}, {6, 0, B}, PI, Y - .5f, Y, Y + 3, SF_DIRT);
    for (float s : {-1.f, 1.f}) {
      solidBox({x0 + 12, Y, zc + s * (B - .15f) - .15f}, {x1, Y + .45f, zc + s * (B - .15f) + .15f}, SF_METAL, true);
      ladder({x1 - 20, WATER_Y, zc + s * B}, s * PI / 2, Y - WATER_Y);
      ladder({x0 + 20, WATER_Y, zc + s * B}, s * PI / 2, Y - WATER_Y);
    }
    ladder({x1, WATER_Y, zc}, 0, Y - WATER_Y);
  }
  // Passenger terminal: a long two-storey shed whose roof is a car park reached by a ramp, with a jump off its river end.
  void terminal(bool fine) {
    const float X0 = -694, X1 = -492, Z0 = -306, Z1 = -240, H = 9;
    pier(-700, SHORE_W, -314, -232, fine, S(0x8c867a, M_SIDEWALK, .9f));
    MB m = mb();
    m.st = S(0xc8c0ae, M_STONE, .85f, 0, .5f);
    m.bbox({X0, CURB, Z0}, {X1, H, Z1}, 12);
    m.st = S(0x4a4a4c, M_ASPHALT, .9f);
    m.quad({X0, H, Z1}, {X1, H, Z1}, {X1, H, Z0}, {X0, H, Z0});
    int n = 28;
    for (int f = 0; f < 2; f++) {
      panes({X0, CURB, Z1}, {1, 0, 0}, {0, 0, 1}, X1 - X0, n, 1, 5.4f, 2.3f, .9f + f * 4.3f, 3, 11 + f);
      panes({X1, CURB, Z0}, {-1, 0, 0}, {0, 0, -1}, X1 - X0, n, 1, 5.4f, 2.3f, .9f + f * 4.3f, 3, 15 + f);
    }
    m.st = S(0x2f5f86, M_PLAIN, .6f);
    m.bbox({X0 - .3f, 4.3f, Z0 - .3f}, {X1 + .3f, 4.9f, Z1 + .3f});
    // portal toward the avenue
    m.st = S(0x2f5f86, M_PLAIN, .6f);
    m.bbox({X1, CURB, -291}, {X1 + 5, 11.5f, -289}, 4);
    m.bbox({X1, CURB, -257}, {X1 + 5, 11.5f, -255}, 4);
    m.bbox({X1, 8.6f, -291}, {X1 + 5, 11.5f, -255});
    say(7, {X1 + 5.06f, 9.0f, -257}, {0, 0, -32}, 2.1f, .15f);
    panes({X1, CURB, -240}, {0, 0, -1}, {1, 0, 0}, 14, 3, 2, 3.6f, 2.3f, .9f, 4.3f, 21);
    // roof ramp along the south side
    vec3 a{-490, CURB, -236}, b{-574, H, -236};
    Way w({a, b});
    ribbon(w, 0, 1, -3.8f, 3.8f, .012f, S(0x4a4a4c, M_ASPHALT, .9f));
    m.st = S(0xb8b0a0, M_STONE, .85f, 0, 1);
    m.quad({a.x, CURB, -232.2f}, {b.x, CURB, -232.2f}, {b.x, b.y, -232.2f}, {a.x, a.y, -232.2f});
    m.quad({b.x, CURB, -232.2f}, {b.x, CURB, -239.8f}, {b.x, b.y, -239.8f}, {b.x, b.y, -232.2f});
    m.bbox({-586, CURB, -240}, {-574, H, -232.2f}, 4);
    wall(w, 0, 1, -3.7f, .24f, 0, .8f, S(0xb8b0a0, M_STONE, .85f, 0, 1), S(0xc4bdae, M_STONE));
    m.st = S(0xb8b0a0, M_STONE, .85f, 0, 1);
    auto par = [&](vec3 lo, vec3 hi) {
      m.bbox(lo, hi, 4);
      if (fine) solidBox(lo, hi, SF_CONCRETE, true);
    };
    par({X0, H, Z0}, {X1, H + .85f, Z0 + .3f});
    par({X1 - .3f, H, Z0}, {X1, H + .85f, Z1});
    par({-574, H, Z1 - .3f}, {X1, H + .85f, Z1});
    par({X0, H, Z1 - .3f}, {-586, H + .85f, Z1});
    par({-586, H, -232.5f}, {-574, H + .85f, -232.2f});
    par({-586.3f, H, Z1}, {-586, H + .85f, -232.2f});
    par({X0, H, Z0}, {X0 + .3f, H + .85f, -279});
    par({X0, H, -267}, {X0 + .3f, H + .85f, Z1});
    m.st = S(0x9c9688, M_STONE, .8f);
    m.bbox({-640, H, -290}, {-633, H + 3, -284}, 4);
    if (fine) solidBox({-640, H, -290}, {-633, H + 3, -284}, SF_CONCRETE);
    landing(-718, -273, 70, fine);
    if (!fine) return;
    solidBox({X0, CURB, Z0}, {X1, H, Z1}, SF_CONCRETE);
    solidBox({-586, CURB, Z1}, {-574, H, -232.2f}, SF_CONCRETE);
    slope(a, b, 3.8f, 12, 0, SF_ASPHALT);
    slope(a + vec3{0, 0, 3.7f}, b + vec3{0, 0, 3.7f}, .12f, 0, .8f, SF_CONCRETE, true);
    rail({a + vec3{0, .82f, 3.7f}, b + vec3{0, .82f, 3.7f}}, SF_CONCRETE, "Terminal Ramp");
    rail({{X1, H + .87f, Z0 + .15f}, {X0, H + .87f, Z0 + .15f}}, SF_CONCRETE, "Terminal Roof");
    rail({{X1 - .15f, H + .87f, Z1}, {X1 - .15f, H + .87f, Z0}}, SF_CONCRETE, "Terminal Roof");
    Rng r(505);
    m.st = S(0xe8e4d8, M_PAINT, .7f);
    for (float z : {-300.f, -285.f, -262.f, -247.f})
      for (float x = X0 + 14; x < X1 - 6; x += 2.8f) {
        if (x > -645 && x < -628 && z > -290 && z < -255) continue;
        if (x < -570 && x > -592 && z > -250) continue;
        bool far_ = z == -300 || z == -262;
        m.st = S(0xe8e4d8, M_PAINT, .7f);
        float a0 = z - 2.6f;
        m.quad({x, H + .012f, a0 + 5.2f}, {x + .1f, H + .012f, a0 + 5.2f}, {x + .1f, H + .012f, a0}, {x, H + .012f, a0});
        if (r.chance(.24f)) tinCar({x + 1.45f, H, z}, far_ ? -PI / 2 : PI / 2, r.chance(.75f) ? 1 : 3, carTint(r), true);
      }
    for (float x : {-660.f, -600.f, -540.f})
      for (float z : {-292.f, -254.f}) prop(PR_LAMP, {x, H, z}, z < -270 ? PI / 2 : -PI / 2);
    kicker(-687, -273, PI, 6, 3.4f, 2.4f, H);
    docks({X1, CURB, -258}, {0, 0, -1}, {1, 0, 0}, 30, 4, 5, 3.8f);
  }
  static unsigned carTint(Rng &r) {
    static const unsigned c[] = {0x8a1c1c, 0x1f3a5c, 0x2c4a38, 0xb8b4a8, 0x202226, 0x6a7276, 0x7a6a4a, 0x9aa2a4, 0x3a2a44, 0xd8d4c8};
    return c[r.i(10)];
  }
  // A parked car whose wheels stand at p.y.
  void parkedAt(vec3 p, float yaw, int kind, unsigned tint) {
    size_t v0 = mesh.v.size(), g0 = glass.v.size(), s0 = sol.size();
    parked(p.x, p.z, yaw, kind, tint);
    for (size_t i = v0; i < mesh.v.size(); i++) mesh.v[i].p.y += p.y;
    for (size_t i = g0; i < glass.v.size(); i++) glass.v[i].p.y += p.y;
    for (size_t i = s0; i < sol.size(); i++) {
      sol[i].y0 += p.y;
      sol[i].ya += p.y;
      sol[i].yb += p.y;
    }
  }
  void drivingRange(bool fine) {
    const float X0 = -690, Z0 = 772, Z1 = 830, ZB = Z0 + 11;
    pier(X0, SHORE_W, Z0, Z1, fine, S(0x8c867a, M_SIDEWALK, .9f));
    lawn(X0 + 2, -520, Z0 + 2, Z1 - 2, CURB + .03f);
    MB m = mb();
    m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
    for (int f = 0; f < 4; f++) m.bbox({-516, CURB + f * 3.3f - (f ? .3f : 0), ZB}, {-504, CURB + f * 3.3f + (f ? 0 : .05f), Z1 - 3});
    m.st = S(0x3c5a4a, M_PLAIN, .6f);
    m.bbox({-504, CURB, ZB}, {-494, CURB + 13.2f, Z1 - 3}, 4);
    panes({-494, CURB, Z1 - 3}, {0, 0, -1}, {1, 0, 0}, Z1 - ZB - 3, 11, 4, 3.2f, 1.8f, 1, 3.3f, 61);
    say(8, {-493.9f, 10.2f, Z1 - 5}, {0, 0, -40}, 3.0f, .2f);
    for (int f = 0; f < 4; f++)
      for (float z = ZB + 1; z < Z1 - 3; z += fine ? 3.4f : 13.f) {
        m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
        m.bbox({-515.8f, CURB + f * 3.3f, z - .15f}, {-515.4f, CURB + f * 3.3f + 3, z + .15f}, 12);
        if (fine) {
          m.st = S(f & 1 ? 0x2f6a4a : 0x346e8a, M_PLAIN, .7f);
          m.box({-511, CURB + f * 3.3f + .55f, z}, {1.6f, .5f, .04f});
          m.st = S(0x3f7a3a, M_GRASS, .9f);
          m.box({-513.6f, CURB + f * 3.3f + .03f, z + 1.7f}, {.8f, .03f, .8f});
        }
      }
    m.st = S(0x5c4a38, M_WOOD);
    m.bbox({-516.4f, CURB + 13, ZB - 1}, {-493.5f, CURB + 13.4f, Z1 - 2});
    for (int i = 0; i < 6; i++) {
      float x = -550 - i * 24.f, z = 801 + (i % 3 - 1) * 14.f;
      m.st = S(0xe8e4d8, M_PAINT, .8f);
      m.cyl({x, CURB + .02f, z}, {x, CURB + .05f, z}, 5.f - i * .3f, 5.f - i * .3f, fine ? 28 : 12);
      m.st = S(i & 1 ? 0xc22a2a : 0x2a5ac2, M_PAINT, .8f);
      m.cyl({x, CURB + .03f, z}, {x, CURB + .07f, z}, 2.6f, 2.6f, fine ? 24 : 10);
      m.st = S(0xe8e4d8, M_METAL);
      m.cyl({x, CURB, z}, {x, CURB + 3, z}, .05f, .05f, 5, false);
      plate(m, {x, CURB + 3, z}, {x - 1.2f, CURB + 2.7f, z}, {x, CURB + 2.3f, z}, {x, CURB + 2.6f, z}, .02f);
    }
    const float H = 42;  // the net is torn away below at the end of the kicker
    m.st = S(0x4a5a52, M_METAL, .6f);
    std::vector<vec3> post;
    for (float x = -520; x > X0; x -= 24) {
      post.push_back({x, 0, Z0 + 1});
    }
    post.push_back({X0 + 1, 0, Z0 + 1});
    post.push_back({X0 + 1, 0, (Z0 + Z1) * .5f});
    post.push_back({X0 + 1, 0, Z1 - 1});
    for (float x = X0 + 24; x < -519; x += 24) post.push_back({x, 0, Z1 - 1});
    for (size_t i = 0; i < post.size(); i++) {
      vec3 a = post[i];
      m.st = S(0x4a5a52, M_METAL, .6f);
      m.cyl({a.x, CURB, a.z}, {a.x, H, a.z}, .42f, .2f, fine ? 8 : 4, false);
      if (fine) solid(SOL_CYL, a, {.42f, 0, .42f}, 0, 0, H, H, SF_METAL, true);
      if (i + 1 < post.size()) {
        vec3 b = post[i + 1];
        float L = len(b - a);
        const float lo = a.z < 774 && b.z > 774 ? 16 : CURB;
        m.st = S(0x5a6a62, M_FENCE);
        m.quadUV({a.x, lo, a.z}, {b.x, lo, b.z}, {b.x, H, b.z}, {a.x, H, a.z}, {0, 0, L * .5f, (H - lo) * .5f});
        if (fine) solid(SOL_BOX, (a + b) * .5f, {L * .5f, 0, .05f}, atan2f(b.z - a.z, b.x - a.x), lo, H, H, SF_METAL, true);
        m.st = S(0x4a5a52, M_METAL, .6f);
        m.cyl({a.x, H - .1f, a.z}, {b.x, H - .1f, b.z}, .06f, .06f, 4, false);
      }
    }
    landing(-702, 781, 80, fine);
    if (!fine) return;
    for (int f = 1; f < 4; f++) solidBox({-516, CURB + f * 3.3f - .3f, ZB}, {-504, CURB + f * 3.3f, Z1 - 3}, SF_CONCRETE);
    solidBox({-504, 0, ZB}, {-494, CURB + 13.2f, Z1 - 3}, SF_CONCRETE);
    kicker(-684, 781, PI, 6, 3.4f, 2.6f, CURB);
    docks({-494, CURB, Z1 - 10}, {0, 0, -1}, {1, 0, 0}, 12, 2, 4, 3);
    lamps(-486, Z0 + 6, Z1 - 4, 18);
  }
  void lamps(float x, float z0, float z1, float step, float yaw = 0) {
    for (float z = z0; z < z1; z += step) prop(PR_LAMP, {x, 0, z}, yaw);
  }
  void heliport(bool fine) {
    pier(-566, SHORE_W, 926, 966, fine, S(0x8c867a, M_SIDEWALK, .9f));
    MB m = mb();
    for (float x : {-502.f, -525.f, -548.f}) {
      m.st = S(0x55585a, M_ASPHALT, .9f);
      m.quad({x - 9, CURB + .01f, 957}, {x + 9, CURB + .01f, 957}, {x + 9, CURB + .01f, 939}, {x - 9, CURB + .01f, 939});
      m.st = S(0xe8b01a, M_PAINT, .7f);
      const int N = fine ? 32 : 12;
      for (int i = 0; i < N; i++) {
        float a = TAU * i / N, b = TAU * (i + 1) / N;
        m.quad({x + cosf(a) * 7.6f, CURB + .02f, 948 + sinf(a) * 7.6f}, {x + cosf(b) * 7.6f, CURB + .02f, 948 + sinf(b) * 7.6f},
               {x + cosf(b) * 7, CURB + .02f, 948 + sinf(b) * 7}, {x + cosf(a) * 7, CURB + .02f, 948 + sinf(a) * 7});
      }
      m.st = S(0xf0ece2, M_PAINT, .7f);
      for (float s : {-1.6f, 1.6f})
        m.quad({x + s - .35f, CURB + .02f, 950.6f}, {x + s + .35f, CURB + .02f, 950.6f}, {x + s + .35f, CURB + .02f, 945.4f},
               {x + s - .35f, CURB + .02f, 945.4f});
      m.quad({x - 1.6f, CURB + .02f, 948.35f}, {x + 1.6f, CURB + .02f, 948.35f}, {x + 1.6f, CURB + .02f, 947.65f}, {x - 1.6f, CURB + .02f, 947.65f});
    }
    helicopter({-525, CURB + .02f, 948}, -.6f, 0x1f4a8a, 0xf2efe8, fine);
    helicopter({-548, CURB + .02f, 948}, 2.6f, 0xc22a2a, 0xf2efe8, fine);
    m.st = S(0xd8d4c8, M_PLAIN, .7f);
    m.bbox({-498, CURB, 928.5f}, {-482, CURB + 4, 935}, 4);
    m.st = S(0x2f5f86, M_PLAIN, .6f);
    m.bbox({-498.4f, CURB + 4, 928.1f}, {-481.6f, CURB + 4.5f, 935.4f}, 4);
    panes({-498, CURB, 935}, {1, 0, 0}, {0, 0, 1}, 16, 5, 1, 2.6f, 1.6f, 1, 3, 71);
    say(9, {-497, CURB + 3.0f, 935.1f}, {12, 0, 0}, 1.0f, .2f);
    m.st = S(0xe8641c, M_CLOTH, .8f);
    m.cyl({-560, 6.4f, 929}, {-557.4f, 6.1f, 929.6f}, .34f, .16f, 10, false);
    m.st = S(0xd8d8d2, M_METAL);
    m.cyl({-560, CURB, 929}, {-560, 6.6f, 929}, .06f, .05f, 6, false);
    if (fine) {
      solidBox({-498, 0, 928.5f}, {-482, CURB + 4, 935}, SF_CONCRETE);
      fence({-481, CURB, 936}, {-481, CURB, 954}, 2.2f);
      for (float x : {-560.f, -536.f, -513.f})
        for (float z : {927.2f, 964.8f}) {
          m.st = S(0x50b0ff, M_GLOW, .5f, .5f);
          m.cyl({x, CURB + .3f, z}, {x, CURB + .55f, z}, .1f, .07f, 8);
        }
      prop(PR_CONE, {-512, CURB, 944});
      prop(PR_CONE, {-512, CURB, 952});
    }
  }
  void ventTower(vec3 c, bool fine) {
    MB m = mb();
    m.st = S(0xa8895e, M_BRICK, .9f, 0, .6f);
    m.bbox({c.x - 9, 0, c.z - 10}, {c.x + 9, 30, c.z + 10}, 12);
    m.bbox({c.x - 6.5f, 30, c.z - 7.5f}, {c.x + 6.5f, 38, c.z + 7.5f}, 4);
    m.st = S(0xb0a690, M_STONE, .9f, 0, .7f);
    m.bbox({c.x - 11, RIVERBED, c.z - 12}, {c.x + 11, .8f, c.z + 12});
    m.st = S(0xc8bfa8, M_STONE, .8f, 0, 1);
    m.bbox({c.x - 9.3f, 29, c.z - 10.3f}, {c.x + 9.3f, 30.2f, c.z + 10.3f});
    m.st = S(0x1c1f22, M_CORRUGATE, .8f);
    for (float s : {-1.f, 1.f})
      for (float q : {-5.f, 0.f, 5.f}) {
        m.box({c.x + s * 9.02f, 17, c.z + q * 1.2f}, {.05f, 9, 1.5f}, 12);
        m.box({c.x + q, 17, c.z + s * 10.02f}, {1.4f, 9, .05f}, 12);
      }
    if (fine) {
      solidBox({c.x - 11, RIVERBED, c.z - 12}, {c.x + 11, .8f, c.z + 12}, SF_CONCRETE);
      solidBox({c.x - 9, .8f, c.z - 10}, {c.x + 9, 30, c.z + 10}, SF_BRICK);
      solidBox({c.x - 6.5f, 30, c.z - 7.5f}, {c.x + 6.5f, 38, c.z + 7.5f}, SF_BRICK);
      ladder({c.x, WATER_Y, c.z + 12}, PI / 2, .8f - WATER_Y);
    }
  }
  // What stands on or lies at each stretch of the river front. n: the street at its southern end.
  void piers(int n, bool fine) {
    MB m = mb();
    const Finish deck = S(0x8c867a, M_SIDEWALK, .9f), plank = S(0x7a6a56, M_WOOD, .9f, 0, .5f);
    Rng r(n * 91 + 7);
    switch (n) {
      case 59: {  // rusting float-bridge gantry of the old rail yard
        m.st = S(0x5a3a2c, M_METAL, .8f);
        for (float z : {-968.f, -946.f}) {
          for (float x : {-484.f, -498.f})
            for (float q : {-3.f, 3.f}) {
              m.bbox({x - .3f, RIVERBED, z + q - .3f}, {x + .3f, 17, z + q + .3f}, 12);
              if (fine) solidBox({x - .3f, RIVERBED, z + q - .3f}, {x + .3f, 17, z + q + .3f}, SF_METAL);
            }
          for (float y : {5.f, 11.f, 17.f}) {
            strut(m, {-484, y, z - 3}, {-484, y, z + 3}, .3f, .4f);
            strut(m, {-498, y, z - 3}, {-498, y, z + 3}, .3f, .4f);
            for (float q : {-3.f, 3.f}) {
              strut(m, {-484, y, z + q}, {-498, y, z + q}, .3f, .4f);
              if (y > 6) {
                strut(m, {-484, y - 6, z + q}, {-498, y, z + q}, .2f, .2f);
                strut(m, {-498, y - 6, z + q}, {-484, y, z + q}, .2f, .2f);
              }
            }
          }
          m.bbox({-501, 17, z - 4.5f}, {-481, 20.5f, z + 4.5f});
        }
        strut(m, {-491, 15.5f, -968}, {-491, 15.5f, -946}, 1.2f, 2);
        say(10, {-480.9f, 17.6f, -950}, {0, 0, -14.4f}, 2.2f);
        stumps(-590, -506, -964, -942, 59, fine);
        break;
      }
      case 58:
        pier(-606, SHORE_W, -902, -866, fine, deck);
        shed(-600, -490, -898, -874, CURB, 9, 0x5f7a6a, 0x4a4f4c, fine);
        say(11, {-489.9f, 6.2f, -876}, {0, 0, -20}, 1.9f, .1f);
        if (fine) {
          docks({-490, CURB, -875}, {0, 0, -1}, {1, 0, 0}, 22, 3, 4.6f, 4.6f, 2);
          prop(PR_DUMPSTER, {-484, CURB, -870});
        }
        break;
      case 57:
        stumps(-560, -512, -826, -812, 57, fine);
        break;
      case 55:
        pier(-700, SHORE_W, -676, -618, fine, deck);
        shed(-694, -514, -672, -624, CURB, 11, 0xb8b0a0, 0x4a5a66, fine);
        say(12, {-513.9f, 7.4f, -627}, {0, 0, -42}, 2.6f, .1f);
        if (fine) {
          docks({-514, CURB, -626}, {0, 0, -1}, {1, 0, 0}, 44, 6, 5, 5, 0);
          for (int i = 0; i < 3; i++) parkedAt({-505, CURB, -634.f - i * 11}, PI / 2, 4, 0xe8e4d8);
        }
        break;
      case 53:
        stumps(-600, -512, -520, -500, 53, fine);
        break;
      case 51:
        liner(fine);
        break;
      case 50:
        terminal(fine);
        break;
      case 48:
        pier(-556, SHORE_W, -140, -124, fine, plank);
        m.st = S(0xa03a2c, M_BRICK, .9f, 0, .6f);
        m.bbox({-512, CURB, -139}, {-484, 8.5f, -127}, 4);
        m.st = S(0xf0ece2, M_STONE, .8f, 0, 1);
        m.bbox({-512.4f, 8.3f, -139.4f}, {-483.6f, 9, -126.6f});
        m.bbox({-496, 9, -136}, {-491, 13.5f, -131}, 4);
        m.st = S(0x3c4a52, M_METAL, .5f);
        lathe(m, {-493.5f, 13.5f, -133.5f}, {0, 1, 0}, {{3.4f, 0}, {2.2f, 1.6f}, {.05f, 3.4f}}, 8);
        panes({-512, CURB, -127}, {1, 0, 0}, {0, 0, 1}, 28, 7, 2, 1.5f, 1.9f, 1.2f, 3.8f, 48);
        say(13, {-483.9f, 5.8f, -127.6f}, {0, 0, -11}, 1.1f, .1f);
        tourBoat({-486, 0, -117}, PI, 36, 8, 1, 0xb01c1c, 0xb01c1c, 14, fine);
        if (fine) {
          solidBox({-512, 0, -139}, {-484, 9, -127}, SF_BRICK);
          docks({-484, CURB, -128}, {0, 0, -1}, {1, 0, 0}, 10, 2, 3.8f, 4);
          m.st = S(0xd8d4c8, M_METAL, .4f);
          for (float x : {-505.f, -516.f}) m.cyl({x, 2.6f, -117}, {x - 1.4f, 3.7f, -117}, .12f, .08f, 8);
        }
        break;
      case 47:
        m.st = S(0xa8a294, M_PAVER, .9f);
        m.quad({SHORE_W, CURB + .01f, -8}, {KERB12 - 7, CURB + .01f, -8}, {KERB12 - 7, CURB + .01f, -60}, {SHORE_W, CURB + .01f, -60});
        stumps(-600, -484, -64, -50, 47, fine);
        if (fine) {
          jet({-468, CURB, -34}, .8f, 1, true);
          helicopter({-468, CURB, -16}, 2.4f, 0x5a6a4c, 0x4c5a40, true);
          m.st = S(0x2a2c30, M_METAL);
          say(15, {-460.6f, 1, -25}, {0, 0, -5}, 1.1f);
          m.box({-460.7f, .9f, -27.5f}, {.06f, .9f, 2.6f});
        }
        break;
      case 46:
        pier(-700, SHORE_W, 2, 23, fine, deck);
        carrier(fine);
        landing(-736, 46, 76, fine);
        break;
      case 45:
        submarine({-492, 0, 84}, fine);
        m.st = S(0x5a4038, M_METAL, .8f);
        m.bbox({-566, WATER_Y - 1, 98}, {-484, .3f, 128}, 4);
        if (fine) {
          solidBox({-566, RIVERBED, 98}, {-484, .3f, 128}, SF_METAL);
          ladder({-540, WATER_Y, 128}, PI / 2, .3f - WATER_Y);
        }
        airliner({-527, .3f, 113}, PI, fine);
        m.st = S(0x9a958a, M_METAL, .7f);
        m.bbox({-484.2f, .2f, 109}, {-477.8f, .36f, 113});
        if (fine) solidBox({-484.2f, -1, 109}, {-477.8f, .36f, 113}, SF_METAL, true);
        break;
      case 44: {  // the green pier
        pier(-650, SHORE_W, 168, 214, fine, S(0xb4a68e, M_PAVER, .9f));
        lawn(-640, -496, 174, 187, CURB + .16f);
        lawn(-640, -496, 194, 208, CURB + .16f);
        m.st = S(0x9a938a, M_STONE, .8f, 0, 1);
        for (vec2 z : {vec2{174, 187}, vec2{194, 208}}) {
          m.bbox({-640.3f, CURB, z.x - .3f}, {-495.7f, CURB + .15f, z.y + .3f}, 4);
          if (fine) {
            solidBox({-640.3f, CURB, z.x - .3f}, {-495.7f, CURB + .16f, z.y + .3f}, SF_GRASS);
            rail({{-640, CURB + .17f, z.x - .3f}, {-496, CURB + .17f, z.x - .3f}}, SF_CONCRETE, "Lawn Curb");
            rail({{-640, CURB + .17f, z.y + .3f}, {-496, CURB + .17f, z.y + .3f}}, SF_CONCRETE, "Lawn Curb");
          }
        }
        for (int i = 0; i < (fine ? 26 : 14); i++) {
          float x = -632 + r.f() * 128, z = r.chance(.5f) ? r.r(176, 185) : r.r(196, 206);
          grove(x, CURB + .15f, z, r.r(5.5f, 8.5f), fall(r), 440 + i, fine);
        }
        for (float x : {-560.f, -600.f}) {
          m.st = S(0xf2efe8, M_CLOTH, .7f);
          vec3 top{x, 9, 191};
          for (int k = 0; k < 6; k++) {
            float a = TAU * k / 6, b = TAU * (k + 1) / 6;
            vec3 p{x + cosf(a) * 7, 3.6f + (k & 1) * .9f, 191 + sinf(a) * 7}, q{x + cosf(b) * 7, 3.6f + ((k + 1) & 1) * .9f, 191 + sinf(b) * 7};
            m.quad(p, q, top, top);
            if (fine) m.cyl({p.x, 0, p.z}, p, .06f, .06f, 6, false);
          }
          m.st = S(0x8c9296, M_METAL);
          m.cyl({x, 0, 191}, {x, 9.4f, 191}, .14f, .1f, 8, false);
        }
        if (fine) {
          for (float x = -632; x < -500; x += 13) {
            bench(x, 189.2f, 0);
            bench(x + 6, 191.8f, PI);
          }
          for (float x = -640; x < -490; x += 26) prop(PR_LAMP, {x, 0, 190.5f}, 0);
          pipeRail({-649, 1.05f, 170}, {-649, 1.05f, 212}, .04f, S(0x9aa0a2, M_METAL, .3f, 0, .9f), "Pier Railing", 2.4f);
        }
        break;
      }
      case 43:
        pier(-590, SHORE_W, 262, 274, fine, plank);
        tourBoat({-486, 0, 251}, PI, 52, 11, 2, 0xf2efe8, 0x2a7a4a, 16, fine);
        tourBoat({-490, 0, 285}, PI, 46, 10, 2, 0xf2efe8, 0x2a7a4a, 16, fine);
        m.st = S(0x2a7a4a, M_PLAIN, .6f);
        m.bbox({-476, CURB, 262}, {-466, 4, 272}, 4);
        m.st = S(0xf2efe8, M_PLAIN, .6f);
        m.bbox({-476.6f, 4, 261.4f}, {-465.4f, 5.4f, 272.6f});
        say(16, {-465.3f, 4.1f, 272}, {0, 0, -10}, 1.15f, .3f);
        if (fine) {
          solidBox({-476, 0, 262}, {-466, 5.4f, 272}, SF_WOOD);
          panes({-466, CURB, 272}, {0, 0, -1}, {1, 0, 0}, 10, 4, 1, 1.7f, 1.3f, 1.1f, 3, 43);
          prop(PR_HOTDOG, {-461, CURB, 278}, 0);
          for (int i = 0; i < 5; i++) prop(PR_BENCH, {-470, CURB, 281.f + i * 3}, PI / 2);
        }
        break;
      case 42:
        pier(-560, SHORE_W, 320, 331, fine, plank);
        tourBoat({-486, 0, 342}, PI, 40, 9, 2, 0xf2efe8, 0x2a7a4a, 16, fine);
        tourBoat({-486, 0, 310}, PI, 30, 7, 1, 0x1f3f7a, 0xf2c21a, -1, fine);
        break;
      case 41:
        pier(-520, SHORE_W, 414, 424, fine, plank);
        m.st = S(0x6b4a2a, M_WOOD, .8f);
        m.bbox({-560, -1, 402}, {-524, 6.5f, 436}, 4);
        m.st = S(0x2a4a5a, M_ROOF, .8f);
        m.quad({-561, 6.4f, 437}, {-523, 6.4f, 437}, {-528, 10, 419}, {-556, 10, 419});
        m.quad({-523, 6.4f, 401}, {-561, 6.4f, 401}, {-556, 10, 419}, {-528, 10, 419});
        m.quad({-523, 6.4f, 437}, {-523, 6.4f, 401}, {-528, 10, 419}, {-528, 10, 419});
        m.quad({-561, 6.4f, 401}, {-561, 6.4f, 437}, {-556, 10, 419}, {-556, 10, 419});
        panes({-524, 0, 436}, {0, 0, -1}, {1, 0, 0}, 34, 9, 2, 2.4f, 1.6f, .9f, 3, 41);
        panes({-560, 0, 436}, {1, 0, 0}, {0, 0, 1}, 36, 9, 2, 2.4f, 1.6f, .9f, 3, 42);
        say(17, {-523.5f, 6.8f, 428}, {0, 0, -18}, 1.7f, .4f);
        m.st = S(0x7a6a56, M_WOOD);
        m.bbox({-524, -.4f, 415}, {-519, CURB, 423}, 4);
        if (fine) {
          solidBox({-561, RIVERBED, 401}, {-524, 6.5f, 437}, SF_WOOD);
          solidBox({-524, RIVERBED, 415}, {-519, CURB, 423}, SF_WOOD);
          stringLights({-478, 3.4f, 414.5f}, {-520, 3.4f, 414.5f}, .7f);
          stringLights({-478, 3.4f, 423.5f}, {-520, 3.4f, 423.5f}, .7f);
        }
        break;
      case 40:
        pier(-540, SHORE_W, 466, 524, fine, deck);
        m.st = S(0xb8c4c4, M_CURTAIN, .2f, 0, .25f);
        m.bbox({-530, CURB, 474}, {-486, 9, 516}, 12);
        m.st = S(0xd8dcdc, M_METAL, .5f, 0, .5f);
        patch(m, fine ? 14 : 6, 1, [](float u, float v) { return vec3{lerp(-533, -484, v), 9 + 5.f * sinf(u * PI), lerp(471, 519, u)}; });
        m.quad({-484, 9, 519}, {-484, 9, 471}, {-484, 13, 487}, {-484, 13, 503});
        say(18, {-483.8f, 9.4f, 509}, {0, 0, -28}, 2.0f, .3f);
        tourBoat({-544, 0, 480}, PI, 30, 9, 2, 0xf2efe8, 0x1f3f8a, 19, fine);
        tourBoat({-544, 0, 508}, PI, 30, 9, 2, 0xf2efe8, 0x1f3f8a, 19, fine);
        if (fine) {
          solidBox({-530, 0, 474}, {-486, 9, 516}, SF_CONCRETE);
          solidBox({-533, 8.6f, 485}, {-484, 13.7f, 505}, SF_METAL);
          for (float s : {-1.f, 1.f}) solid(SOL_WEDGE, {-508.5f, 0, 495 + s * 17}, {7, 0, 24.5f}, -s * PI / 2, 8.6f, 9, 13.4f, SF_METAL);
          docks({-486, CURB, 508}, {0, 0, -1}, {1, 0, 0}, 26, 4, 4, 3);
          prop(PR_SHELTER, {-456, CURB, 495}, PI / 2);
        }
        break;
      case 39:
        ventTower({-524, 0, 574}, fine);
        break;
      case 38: {  // the tow pound
        pier(-630, SHORE_W, 618, 676, fine, S(0x55555a, M_ASPHALT, .9f));
        shed(-506, -486, 646, 672, CURB, 5.5f, 0x8a8f94, 0x3c4246, fine, true);
        say(20, {-485.9f, 3.9f, 670}, {0, 0, -22}, 1.4f, .1f);
        if (fine) {
          fence({-480, CURB, 619}, {-480, CURB, 628}, 2.6f);
          fence({-480, CURB, 640}, {-480, CURB, 675}, 2.6f);
          m.st = S(0xf2c21a, M_METAL, .5f);
          strut(m, {-480, 1.1f, 628.4f}, {-480, 1.1f, 633}, .1f, .12f);
          for (float z : {627.f, 641.f, 655.f, 669.f})
            for (float x = -622; x < (z > 641 ? -512 : -490); x += 3.1f)
              if (r.chance(.62f) && (z != 641 || x < -520)) tinCar({x, CURB, z}, r.chance(.5f) ? PI / 2 : -PI / 2, r.chance(.8f) ? 1 : 3, carTint(r), true);
          for (float x : {-610.f, -570.f, -530.f}) prop(PR_LAMP, {x, 0, 634}, PI / 2);
        }
        break;
      }
      case 37:
        stumps(-620, -486, 706, 736, 37, fine);
        break;
      case 36:
        drivingRange(fine);
        break;
      case 35:
        stumps(-560, -486, 868, 886, 35, fine);
        break;
      case 34:
        heliport(fine);
        break;
      case 33:
        pier(-600, SHORE_W, 1000, 1050, fine, deck);
        shed(-592, -496, 1005, 1045, CURB, 10, 0x8a5a44, 0x4a4540, fine);
        say(21, {-495.9f, 7, 1042}, {0, 0, -34}, 2.0f, .1f);
        if (fine) docks({-496, CURB, 1044}, {0, 0, -1}, {1, 0, 0}, 38, 5, 5, 4.6f, 1);
        break;
      default:
        break;
    }
  }
  // Stretches of a tile where the railing is left open: z ranges.
  static std::vector<vec2> openings(int n) {
    switch (n) {
      case 58:
        return {{-902, -866}};
      case 55:
        return {{-676, -618}};
      case 57:
      case 56:
        return {{-778, -742}};
      case 52:
      case 51:
        return {{-388, -372}, {-314, -232}};
      case 50:
        return {{-314, -232}};
      case 48:
        return {{-140, -124}};
      case 46:
        return {{2, 23}};
      case 45:
        return {{108, 114}};
      case 44:
        return {{168, 214}};
      case 43:
        return {{262, 274}};
      case 42:
        return {{320, 331}};
      case 41:
        return {{414, 424}};
      case 40:
        return {{466, 524}};
      case 38:
        return {{618, 676}};
      case 36:
        return {{772, 830}};
      case 34:
        return {{926, 966}};
      case 33:
        return {{1000, 1050}};
      default:
        return {};
    }
  }
  void shore(int n, bool fine) {
    const float za = stZ(n + 1), zb = stZ(n), xe = avX(A12), xk = KERB12;
    MB m = mb();
    roads(xk, xe, za, zb);
    Rng r(n * 37 + 1);
    auto rows = [&](float a, float b, auto &&fn) {
      std::vector<vec2> g = openings(n);
      float z = a;
      std::sort(g.begin(), g.end(), [](vec2 p, vec2 q) { return p.x < q.x; });
      for (vec2 q : g) {
        if (q.y <= a || q.x >= b) continue;
        if (q.x > z) fn(z, q.x);
        z = std::max(z, q.y);
      }
      if (z < b) fn(z, b);
    };
    const float RZ = RAMP_FOOT.z, G = RAMP_HW + 1.6f;
    auto pad = [&](float a, float b) {
      if (b - a < .1f) return;
      Poly q = {{SHORE_W, a}, {xk, a}, {xk, b}, {SHORE_W, b}};
      padPoly(q, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
      if (fine) solidBox({SHORE_W, RIVERBED, a}, {xk, CURB, b}, SF_CONCRETE);
      m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
      m.quad({SHORE_W, RIVERBED, a}, {SHORE_W, RIVERBED, b}, {SHORE_W, CURB, b}, {SHORE_W, CURB, a});
    };
    if (RZ > za && RZ - G < zb) {
      pad(za, RZ - G);
    } else if (RZ + G > za && RZ < zb)
      pad(RZ + G, zb);
    else
      pad(za, zb);
    if (fabsf(RZ - za) < 9 || fabsf(RZ - zb) < 9) {
      float a = std::max(za, RZ - G), b = std::min(zb, RZ + G);
      roads(SHORE_W, xk, a, b);
      m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
      m.quad({SHORE_W, RIVERBED, a}, {SHORE_W, RIVERBED, b}, {SHORE_W, 0, b}, {SHORE_W, 0, a});
      if (fine) solidBox({SHORE_W, RIVERBED, a}, {SHORE_W + 3, 0, b}, SF_ASPHALT);
    }
    std::vector<vec3> bp;
    for (float z = za; z <= zb + .1f; z += 4) bp.push_back({bikeX(z), 0, z});
    Way bw(bp);
    ribbon(bw, 0, bp.size() - 1, -2, 2, CURB + .006f, S(0x46484a, M_ASPHALT, .9f));
    if (fine) stripe(bw, 0, bw.len_, 0, .1f, 0xd8a81c, 1.5f, 1.5f, CURB + .014f);
    const std::vector<vec2> gates = openings(n);
    bool free_ = !(zb > BR_Z - 62 && za < BR_Z + 62) && n != 47 && n != 40 && n != 43;
    float ga = za + stHW(n + 1) + 6, gb = zb - stHW(n) - 6;
    if (n == 51) ga += 8;
    if (n == 52) gb -= 8;
    if (free_) {
      lawn(-465, -460, ga, gb, CURB + .02f);
      for (float z = ga + 5; z < gb - 3; z += fine ? 9.f : 14.f)
        if (std::none_of(gates.begin(), gates.end(), [&](vec2 q) { return z > q.x - 1 && z < q.y + 1 && q.y - q.x < 100; }))
          grove(-462.5f, CURB, z + r.r(-1, 1), r.r(6, 8.5f), fall(r), n * 100 + (int)z, fine);
    }
    // median: a low granite trough down the middle of the avenue
    const float ma = za + stHW(n + 1) + 9, mb_ = zb - stHW(n) - 9;
    std::vector<vec2> med = {{ma, mb_}};
    if (n == 34) med = {{ma, 950}, {973, mb_}};  // open where the jump over the dirt lot comes down
    for (vec2 q : med) {
      m.st = S(0x9a938a, M_STONE, .8f, 0, 1);
      m.bbox({xe - 1.2f, 0, q.x}, {xe + 1.2f, .34f, q.y}, 4);
      m.st = S(0x64763e, M_GRASS, .9f);
      m.quad({xe - .95f, .35f, q.y - .25f}, {xe + .95f, .35f, q.y - .25f}, {xe + .95f, .35f, q.x + .25f}, {xe - .95f, .35f, q.x + .25f});
    }
    piers(n, fine);
    ramps(za, zb, fine);
    if (!fine) return;
    for (vec2 q : med) {
      solidBox({xe - 1.2f, 0, q.x}, {xe + 1.2f, .34f, q.y}, SF_CONCRETE, true);
      for (float s : {-1.f, 1.f}) rail({{xe + s * 1.2f, .35f, q.x}, {xe + s * 1.2f, .35f, q.y}}, SF_CONCRETE, "Median Curb");
      foliage(m, {xe, .5f, (q.x + q.y) * .5f}, {.7f, .25f, (q.y - q.x) * .5f - 1}, (int)(900 * (q.y - q.x) / (mb_ - ma)), r, .12f, .05f);
      for (float z = q.x + 9; z < q.y - 4; z += 17)
        if (fabsf(z - BR_Z) > 16) grove(xe, .3f, z, 5.6f, fall(r), n * 100 + 50 + (int)z, true);
    }
    line(xk + .5f, ma, xk + .5f, mb_, .1f, 0xe8e4d8);  // the rest of the paint comes with roads()
    // promenade
    rows(za, zb, [&](float a, float b) {
      if (fabsf(a - RZ) < 9) a = std::max(a, RZ + G);
      if (fabsf(b - RZ) < 9) b = std::min(b, RZ - G);
      if (b - a < 2) return;
      float x = SHORE_W + .35f;
      MB q = mb();
      q.st = S(0x3c4a4a, M_METAL, .5f, 0, .3f);
      for (float y : {.42f, .74f}) strut(q, {x, CURB + y, a}, {x, CURB + y, b}, .03f, .05f);
      q.st = S(0x8c9696, M_METAL, .3f, 0, .8f);
      strut(q, {x, CURB + 1.03f, a}, {x, CURB + 1.03f, b}, .1f, .07f);
      q.st = S(0x3c4a4a, M_METAL, .5f, 0, .3f);
      int k = std::max(1, (int)((b - a) / 2.6f));
      for (int i = 0; i <= k; i++) q.box({x, CURB + .5f, lerp(a, b, (float)i / k)}, {.045f, .5f, .045f}, 12);
      solidBox({x - .05f, 0, a}, {x + .05f, CURB + 1.06f, b}, SF_METAL, true);
      rail({{x, CURB + 1.08f, a}, {x, CURB + 1.08f, b}}, SF_METAL, "River Railing");
    });
    std::vector<vec2> op = openings(n);
    auto blocked = [&](float z, float g) {
      if (fabsf(z - RZ) < 9 + g || fabsf(z - BR_Z) < 21 + g) return true;
      for (vec2 q : op)
        if (z > q.x - g && z < q.y + g) return true;
      return false;
    };
    if (!blocked(za + 30, 1))
      ladder({SHORE_W, WATER_Y, za + 30}, PI, CURB - WATER_Y);
    else if (!blocked(za + 5, 1))
      ladder({SHORE_W, WATER_Y, za + 5}, PI, CURB - WATER_Y);
    else if (!blocked(zb - 5, 1))
      ladder({SHORE_W, WATER_Y, zb - 5}, PI, CURB - WATER_Y);
    for (float z = za + 9; z < zb - 6; z += 19) {
      if (!blocked(z, 3)) {
        prop(PR_BENCH, {-474.6f, CURB, z}, -PI / 2);
        prop(PR_LAMP, {-471, 0, z + 6}, PI);
        if (r.chance(.5f)) prop(PR_TRASH, {-473.6f, CURB, z + 2.4f});
      }
      if (fabsf(z + 4 - RZ) > 12 && fabsf(z + 4 - BR_Z) > 14) {
        prop(PR_LAMP, {xk - .6f, 0, z + 4}, 0);
        if (r.chance(.35f)) prop(PR_HYDRANT, {xk - .8f, CURB, z + 9});
      }
    }
    if (float z = za + stHW(n + 1) + 1; fabsf(z - BR_Z) > 16 && fabsf(z - RZ) > 9) {
      prop(PR_SIGNAL, {xk - .5f, 0, z}, 0);
      prop(PR_SIGNPOST, {xk - .7f, CURB, z + 12}, 0);
    }
  }
  void shoreNear(int n) { shore(n, true); }
  void shoreFar(int n) { shore(n, false); }
