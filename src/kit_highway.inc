  // ---- the 401, the 402 and their ramps beside their lanes: the concrete wall in the middle, rumble strips, the gravel past the hard shoulder and steel rails
  // where the land falls away. Where all of it runs is worked out in highway.h ----
  static float frac_(float x) { return x - floorf(x); }
  // Pieces of an edge about step metres long that lie in t: fn(a, b, across, metres from its start, number)
  template <class F>
  static void alongEdge(const TownTile &t, const std::vector<vec2> &p, const std::vector<vec2> &n, float step, F &&fn) {
    float s = 0;
    int k = 0;
    for (size_t i = 1; i < p.size(); i++) {
      const float l = len(p[i] - p[i - 1]);
      const int c = std::max(1, (int)roundf(l / step));
      for (int j = 0; j < c; j++, k++) {
        const float u = (float)j / c, v = (j + 1.f) / c;
        const vec2 a = p[i - 1] + (p[i] - p[i - 1]) * u, b = p[i - 1] + (p[i] - p[i - 1]) * v, m = (a + b) * .5f;
        if (m.x < t.x0 || m.y < t.z0 || m.x >= t.x0 + Town::T || m.y >= t.z0 + Town::T) continue;
        fn(a, b, norm(n[i - 1] + (n[i] - n[i - 1]) * u), norm(n[i - 1] + (n[i] - n[i - 1]) * v), s + l * u, k);
      }
      s += l;
    }
  }
  static bool verge(TownClass k) { return !Town::low(k) && k != TC_HARD && k != TC_WATER && k != TC_WALK && k != TC_PATH && k != TC_APRON; }
  // Does the land fall away here, so that there is a rail? p on the outer edge of the shoulder, n away from the road.
  static bool falls(vec2 p, vec2 n) {
    const float y = gTown.lift(p.x, p.y);
    const vec2 a = p + n * 5, b = p + n * 10;
    return y - gTown.lift(a.x, a.y) > 1.2f && y - gTown.lift(b.x, b.y) > 1.9f;
  }
  bool guided(const TownSides::Edge &e, vec2 p, vec2 n) {  // for the whole of a stretch of some forty metres, so that no rail is a stump
    const vec2 d{-n.y, n.x};  // back, against the traffic
    for (float o : {-40.f, -20.f, 0.f, 20.f})
      if (falls(p + d * o, n)) return true;
    for (auto &f : roadside().frame) {  // and before the post of a sign over the road
      const vec2 w = vec2{f.p.x, f.p.z} - p;
      const float s = -dot(w, d);
      if (s > -6 && s < 46 && fabsf(dot(w, n)) < 30 && f.d.x * -d.x + f.d.z * -d.y > .9f) return true;
    }
    (void)e;
    return false;
  }
  void steelRail(vec2 a, vec2 b, vec2 na, vec2 nb, bool first, bool last, bool fine) {
    const auto at = [&](vec2 p, vec2 n, float o, float y) { return vec3{p.x + n.x * o, gTown.lift(p.x, p.y) + CURB + y, p.y + n.y * o}; };
    MB m = mb();
    const Finish steel = S(0x9da2a2, M_METAL, .55f, 0, .45f);
    m.st = steel;
    const float dip = first ? .35f : 0;  // its first metres come up out of the ground
    if (!fine) {
      for (int s : {0, 1}) {
        const float o = s ? .04f : -.04f;
        const vec3 q[4] = {at(a, na, o, .42f - dip), at(b, nb, o, .42f), at(b, nb, o, .74f), at(a, na, o, .74f - dip)};
        s ? m.quad(q[1], q[0], q[3], q[2]) : m.quad(q[0], q[1], q[2], q[3]);
      }
      return;
    }
    static const float P[7][2] = {{0, .43f}, {-.075f, .47f}, {-.075f, .525f}, {0, .585f}, {-.075f, .645f}, {-.075f, .70f}, {0, .74f}};
    for (int i = 0; i < 6; i++)
      for (int s : {0, 1}) {
        const float t = s ? .006f : 0;
        const vec3 q[4] = {at(a, na, P[i][0] + t, P[i][1] - dip), at(b, nb, P[i][0] + t, P[i][1]), at(b, nb, P[i + 1][0] + t, P[i + 1][1]), at(a, na, P[i + 1][0] + t, P[i + 1][1] - dip)};
        s ? m.quad(q[1], q[0], q[3], q[2]) : m.quad(q[0], q[1], q[2], q[3]);
      }
    const vec2 d = norm(b - a);
    const float yaw = atan2f(d.y, d.x);
    for (int i = 0; i < 2; i++) {
      const float u = .25f + i * .5f;
      const vec2 p = a + (b - a) * u, n = norm(na + (nb - na) * u);
      const vec3 q = at(p, n, .17f, 0);
      lump(mAt(q, yaw), {-.075f, -.4f, -.03f}, {.075f, .76f - dip * (1 - u), .17f}, S(0x6a6156, M_WOOD, .9f));
      lump(mAt(q, yaw), {-.07f, .44f - dip * (1 - u), -.17f}, {.07f, .73f - dip * (1 - u), -.03f}, S(0x6a6156, M_WOOD, .9f));
    }
    if (first || last) {  // a board with yellow and black bars, for those who come up to its end
      const vec2 p = first ? a : b, n = first ? na : nb;
      const vec3 q = at(p, n, .1f, 0);
      lump(mAt(q, yaw), {-.03f, -.3f, -.03f}, {.03f, 1.25f, .03f}, S(0x9aa0a0, M_METAL, .5f, 0, .4f));
      if (first) {
        MB o = on(mAt(q, yaw), {-.045f, .3f, 0}, {-1, 0, 0});
        o.st = S(0xe0b018, M_PLAIN, .5f, .08f);
        o.bbox({-.15f, 0, 0}, {.15f, .9f, .02f});
        o.st = S(0x16161a, M_PLAIN, .5f);
        for (int i = 0; i < 4; i++) {
          const float y = .02f + i * .23f;
          o.quad({-.15f, y + .12f, .024f}, {.15f, y - .0f, .024f}, {.15f, y + .11f, .024f}, {-.15f, y + .23f - .0f, .024f});
        }
      }
    }
    const vec3 A = at(a, na, 0, 0), B = at(b, nb, 0, 0), c = (A + B) * .5f;
    solid(SOL_BOX, {c.x, 0, c.z}, {len(b - a) * .5f + .02f, 0, .1f}, yaw, std::min(A.y, B.y) - .3f, std::max(A.y, B.y) + .74f, std::max(A.y, B.y) + .74f, SF_METAL);
  }
  void middleWall(const TownTile &t, const TownSides::Middle &m, bool fine) {
    const size_t n = m.p.size();
    const auto across = [&](size_t i) {
      const vec2 d = norm(m.p[std::min(i + 1, n - 1)] - m.p[i ? i - 1 : 0]);
      return vec2{-d.y, d.x};
    };
    static const float hi[] = {-.35f, .10f, .40f, 1.07f}, half[] = {.37f, .34f, .27f, .13f}, tone[] = {.60f, .66f, .92f, 1.04f};  // spray and soot low down
    MB q = mb();
    float s = 0;
    for (size_t i = 0; i + 1 < n; i++) {
      const vec2 a = m.p[i], b = m.p[i + 1], c = (a + b) * .5f;
      const float l = len(b - a), s0 = s;
      s += l;
      if (!m.wall[i] || c.x < t.x0 || c.y < t.z0 || c.x >= t.x0 + Town::T || c.y >= t.z0 + Town::T) continue;
      const vec2 u = across(i), v = across(i + 1);
      const float ya = gTown.lift(a.x, a.y) + CURB, yb = gTown.lift(b.x, b.y) + CURB;
      const auto P = [&](bool e, float o, float y) { const vec2 p = e ? b + v * o : a + u * o; return vec3{p.x, (e ? yb : ya) + y, p.y}; };
      const vec3 col = rgb(0xaaa292);
      for (int sd : {-1, 1})
        for (int k = fine ? 0 : 1; k < 3; k += fine ? 1 : 2) {
          const int j = fine ? k + 1 : 3;
          const float slope = (half[k] - half[j]) / (hi[j] - hi[k]);
          uint32_t id[4];
          for (int c = 0; c < 4; c++) {
            const bool e = c == 1 || c == 2;
            const int r = c < 2 ? k : j;
            const vec2 w = e ? v : u;
            q.st = S(col * tone[r], M_STONE, .88f, 0, 1);
            id[c] = q.vert(P(e, half[r] * sd, hi[r]), norm(vec3{w.x * sd, slope, w.y * sd}), {(s0 + (e ? l : 0)) * .4f, clampf(.03f + hi[r] * .86f, .03f, .97f)});
          }
          for (int c : sd > 0 ? std::initializer_list<int>{0, 1, 2, 0, 2, 3} : std::initializer_list<int>{0, 2, 1, 0, 3, 2}) mesh.i.push_back(id[c]);
        }
      q.st = S(col * 1.08f, M_STONE, .88f, 0, 1);
      uint32_t id[4];
      for (int c = 0; c < 4; c++) id[c] = q.vert(P(c == 1 || c == 2, c < 2 ? half[3] : -half[3], hi[3]), {0, 1, 0}, {(s0 + (c == 1 || c == 2 ? l : 0)) * .4f, c < 2 ? .1f : .3f});
      for (int c : {0, 1, 2, 0, 2, 3}) mesh.i.push_back(id[c]);
      for (int e : {0, 1})
        if (e ? !m.wall[i + 1] : !i || !m.wall[i - 1]) {
          q.st = S(col * .95f, M_STONE, .88f, 0, 1);
          const vec3 A = P(e, half[1], hi[0]), B = P(e, -half[1], hi[0]), C = P(e, -half[3], hi[3]), D = P(e, half[3], hi[3]);
          q.quad(A, B, C, D), q.quad(B, A, D, C);
        }
      if (fine) solid(SOL_BOX, {c.x, 0, c.y}, {l * .5f + .02f, 0, .3f}, atan2f(b.y - a.y, b.x - a.x), std::min(ya, yb) - .4f, (ya + yb) * .5f + hi[3], (ya + yb) * .5f + hi[3], SF_CONCRETE);
    }
  }
  // Reeds in the ditch, higher than a car, in long patches. Nobody mows there.
  void reeds(const TownTile &t, const TownSides::Edge &e, bool fine) {
    const TownRoad &r = gTown.road[e.road];
    MB m = mb();
    m.st = S(0x8a8050, M_LEAF, .9f, 0, .78f);
    for (int side : {0, 1})
      alongEdge(t, e.p, e.n, 2.6f, [&](vec2 a, vec2 b, vec2 na, vec2 nb, float, int) {
        const vec2 c = (a + b) * .5f;
        const float patch = sinf(c.x * .013f + side * 2 + 1.3f * sinf(c.y * .009f)) + sinf(c.y * .017f + 1.7f * sinf(c.x * .006f)) + .4f * sinf((c.x + c.y) * .11f);
        if (patch < .15f) return;
        const float sg = side ? -1.f : 1.f, o0 = side ? 2 * r.hw + e.wide + 2.6f : 2.9f, thick = sat((patch - .15f) * 1.6f), u = frac_(c.x * .37f + c.y * .61f);
        const auto stands = [&](vec2 q) { const TownClass k = gTown.at(q.x, q.y); return (k == TC_GRASS || k == TC_YARD || k == TC_FARM || k == TC_BANK || k == TC_WOOD) && clearOfRoads(q, 2.6f) && clearOfHouses(q, 3); };
        const int rows = fine ? 3 : 1;
        for (int i = 0; i < rows; i++) {
          const float o = o0 + (fine ? i * 1.05f : 1.f) + .5f * sinf(c.x * .5f + i * 2), h = (1.35f + .95f * frac_(u * 7 + i * .37f)) * (.7f + .3f * thick);
          const vec2 p = a + na * (o * sg), q = b + nb * (o * sg), g = (p + q) * .5f;
          if (!stands(g)) return;
          const auto card = [&](vec2 p, vec2 q, float f) {
            const float y0 = gTown.lift(p.x, p.y) + CURB - .08f, y1 = gTown.lift(q.x, q.y) + CURB - .08f, u0 = f > .5f ? .99f : .01f;
            const uint32_t k = m.vert({p.x, y0, p.y}, {0, .8f, 0}, {u0, 0});
            m.vert({q.x, y1, q.y}, {0, .8f, 0}, {1 - u0, 0}), m.vert({q.x, y1 + h, q.y}, {0, .8f, 0}, {1 - u0, 1}), m.vert({p.x, y0 + h, p.y}, {0, .8f, 0}, {u0, 1});
            for (int c : {0, 1, 2, 0, 2, 3}) mesh.i.push_back(k + c);
          };
          card(p, q, frac_(u * 3 + i * .41f));
          if (fine && i == 1) {
            const vec2 w = norm(na) * 1.3f, d = (b - a) * .28f;
            card(g - w + d, g + w - d, frac_(u * 5));
          }
        }
      });
  }
  void townHighway(const TownTile &t, bool fine) {
    const TownSides &H = gTown.sides;
    const size_t tile = (size_t)gTown.iz(t.z0 + 1) * gTown.nx + gTown.ix(t.x0 + 1);
    if (tile >= H.rims.size() || H.rims[tile].empty()) return;
    for (auto &m : H.middle) middleWall(t, m, fine);
    const Mark from = mark();
    if (fine)
      for (int id : H.rims[tile]) {
        const TownSides::Edge &e = H.edge[id];
        const TownRoad &r = gTown.road[e.road];
        MB m = mb();
        const auto up = [&](vec2 p) {
          float y = CURB;
          const TownClass k = gTown.get(gTown.ix(p.x), gTown.iz(p.y)).at(p.x, p.y, &y);  // the next tile too, else there is a step at the seam
          return Town::low(k) ? 0 : y;
        };
        const auto strip = [&](vec2 a, vec2 b, vec2 na, vec2 nb, float o0, float o1, float s, float l, float v0, float v1, float lift) {
          const vec2 q[4] = {a + na * o0, b + nb * o0, b + nb * o1, a + na * o1};
          uint32_t k[4];
          for (int i = 0; i < 4; i++) k[i] = m.vert({q[i].x, up(q[i]) + lift, q[i].y}, {0, 1, 0}, {s + (i == 1 || i == 2 ? l : 0), i < 2 ? v0 : v1});
          const vec2 x = q[1] - q[0], y = q[3] - q[0];
          for (int i : x.y * y.x - x.x * y.y > 0 ? std::initializer_list<int>{0, 1, 2, 0, 2, 3} : std::initializer_list<int>{0, 2, 1, 0, 3, 2}) mesh.i.push_back(k[i]);
        };
        const bool ramp = r.rank == 1;
        {
          m.st = townGround(TC_GRAVEL), m.st.param = .8f;
          alongEdge(t, e.p, e.n, 8, [&](vec2 a, vec2 b, vec2 na, vec2 nb, float s, int) {
            const vec2 c = (a + b) * .5f + na * .4f;
            if (verge(gTown.at(c.x, c.y)) && gTown.at(c.x - na.x * .8f, c.y - na.y * .8f) == TC_HARD) strip(a, b, na, nb, -.04f, .9f, s, len(b - a), 1, 0, .006f);
          });
          if (!ramp && e.wide > 3) {
            m.st = townAsphalt(.7f), m.st.param = .78f;
            alongEdge(t, e.p, e.n, 8, [&](vec2 a, vec2 b, vec2 na, vec2 nb, float s, int) {
              for (int sd : {0, 1}) {
                const float o = sd ? -(2 * r.hw + e.wide) - .22f : .22f - e.wide, w = sd ? -.36f : .36f;
                const auto hard = [&](vec2 p, vec2 n) { const vec2 q = p + n * (o + w * .5f); return gTown.at(q.x, q.y) == TC_HARD; };
                if (e.wide > 0 && hard(a + (b - a) * .1f, na) && hard((a + b) * .5f, na) && hard(b + (a - b) * .1f, nb)) strip(a, b, na, nb, o, o + w, s, len(b - a), 0, 1, .007f);
              }
            });
          }
        }
      }
    drape(from);
    for (int id : H.rims[tile]) reeds(t, H.edge[id], fine);
    for (int id : H.rims[tile]) {
      const TownSides::Edge &e = H.edge[id];
      if (gTown.road[e.road].town()) continue;
      const auto has = [&](vec2 a, vec2 b, vec2 na) {
        const vec2 c = (a + b) * .5f + na * .55f;
        const vec2 in = c - na * 1.1f;  // where there is no shoulder the road lies on a bank of its own, with its own rail
        return verge(gTown.at(c.x, c.y)) && gTown.at(in.x, in.y) == TC_HARD && clearOfRoads(c, .5f) && guided(e, c, na);
      };
      alongEdge(t, e.p, e.n, 3.8f, [&](vec2 a, vec2 b, vec2 na, vec2 nb, float, int) {
        if (!has(a, b, na)) return;
        const vec2 d = b - a;
        const float o = .55f;
        steelRail(a + na * o, b + nb * o, na, nb, !has(a - d, a, na), !has(b, b + d, nb), fine);
      });
    }
  }
