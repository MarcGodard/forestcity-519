  // ---- water places of London: the dam, the rink, the jets' nozzles, the boardwalk, and an old engine. Places and frames in water.h; heights here are the real ones, so nothing is draped ----
  static void extrude(MB &m, const std::vector<vec2> &p, float z0, float z1) {  // convex outline in x and y, anticlockwise as seen from +z
    const size_t n = p.size();
    for (size_t i = 0; i < n; i++) {
      const vec2 a = p[i], b = p[(i + 1) % n];
      m.quad({a.x, a.y, z1}, {a.x, a.y, z0}, {b.x, b.y, z0}, {b.x, b.y, z1});
    }
    for (size_t i = 1; i + 1 < n; i++) {
      m.quad({p[0].x, p[0].y, z1}, {p[i].x, p[i].y, z1}, {p[i + 1].x, p[i + 1].y, z1}, {p[i + 1].x, p[i + 1].y, z1});
      m.quad({p[0].x, p[0].y, z0}, {p[i + 1].x, p[i + 1].y, z0}, {p[i].x, p[i].y, z0}, {p[i].x, p[i].y, z0});
    }
  }
  int solidIn(const mat4 &X, vec3 lo, vec3 hi, int surf, bool thin = false) {
    const vec3 c = xform(X, (lo + hi) * .5f);
    return solid(SOL_BOX, {c.x, 0, c.z}, (hi - lo) * .5f, atan2f(X.m[2], X.m[0]), X.m[13] + lo.y, X.m[13] + hi.y, X.m[13] + hi.y, surf, thin);
  }
  void block(const mat4 &X, vec3 lo, vec3 hi, Finish f, int surf = SF_CONCRETE, int skip = 0) {
    MB m = mb();
    m.X = X;
    m.st = f;
    m.bbox(lo, hi, skip);
    if (!farView && surf >= 0) solidIn(X, lo, hi, surf);
  }
  void handrail(const mat4 &X, vec3 a, vec3 b, float h, Finish f) {
    MB m = mb();
    m.X = X;
    m.st = f;
    const float L = len(b - a);
    const int n = std::max(1, (int)(L / 2.4f));
    for (float y : {h, h * .55f}) m.cyl(a + vec3{0, y, 0}, b + vec3{0, y, 0}, .035f, .035f, 5, false);
    if (farView) return;
    for (int i = 0; i <= n; i++) {
      const vec3 q = lerp(a, b, (float)i / n);
      m.cyl(q, q + vec3{0, h, 0}, .035f, .035f, 5, false);
    }
    const vec3 A = xform(X, a), B = xform(X, b), c = (A + B) * .5f;
    solid(SOL_BOX, {c.x, 0, c.z}, {L * .5f, 0, .05f}, atan2f(B.z - A.z, B.x - A.x), std::min(A.y, B.y), std::max(A.y, B.y) + h, std::max(A.y, B.y) + h, SF_METAL, true);
  }
  // Concrete along a line on the map, from under the water up to just over the land beside it, or to y0 .. y1 where they are given.
  void riverWall(const std::vector<vec2> &p, float half, Finish f, float y0 = 0, float y1 = 0) {
    MB m = mb();
    float all = 0, at = 0;
    for (size_t i = 1; i < p.size(); i++) all += len(p[i] - p[i - 1]);
    for (size_t i = 1; i < p.size(); i++) {
      const vec2 e = p[i] - p[i - 1];
      const float L = len(e);
      const int n = std::max(1, (int)ceilf(L / 6));
      const vec2 u = e * (1 / L), o{-u.y * (half + 2), u.x * (half + 2)};
      const auto top = [&](float s) {
        const vec2 q = p[i - 1] + u * s;
        if (y1 != 0) return lerp(y0, y1, (at + s) / all);
        return std::max(gTown.lift(q.x + o.x, q.y + o.y), gTown.lift(q.x - o.x, q.y - o.y)) + CURB + .35f;
      };
      for (int k = 0; k < n; k++) {
        const float s0 = L * k / n, s1 = L * (k + 1) / n, t0 = top(s0), t1 = top(s1);
        const vec2 c = p[i - 1] + u * ((s0 + s1) * .5f);
        const float foot = std::min(gTown.waterAt(c.x, c.y), std::min(t0, t1)) - 1.5f, r = (s1 - s0) * .5f;
        m.X = mAt({c.x, 0, c.y}, atan2f(u.y, u.x));
        m.st = f;
        extrude(m, {{-r, foot}, {r, foot}, {r, t1}, {-r, t0}}, -half, half);
        if (!farView) solid(SOL_BOX, {c.x, 0, c.y}, {r, 0, half}, atan2f(u.y, u.x), foot, std::min(t0, t1), std::min(t0, t1), SF_CONCRETE);
      }
      at += L;
    }
  }

  static float chute(float x) {  // height of the water on its way down, from the crest of the dam
    static const vec2 p[] = {{Waters::FACE, -4.6f}, {Waters::FACE - 1.3f, -5.2f}, {Waters::FACE - 2.9f, -6.8f}, {Waters::FACE - 5.1f, -9.8f}, {Waters::FACE - 7.5f, -12.8f}, {Waters::TOE, -14.55f}};
    for (int i = 1; i < 6; i++)
      if (x >= p[i].x) return lerp(p[i].y, p[i - 1].y, (x - p[i].x) / (p[i - 1].x - p[i].x));
    return p[5].y;
  }
  void fanshawe() {
    const mat4 X = Waters::dam();
    const float S_ = Waters::SPAN, N_ = -32.5f, F = Waters::FACE, G = Waters::GATE, top = CURB + .02f;  // N_: the banks come closer at the north end
    const Finish con = S(0xb0a890, M_STONE, .88f, 0, .5f), pale = S(0x969082, M_STONE, .88f, 0, .5f), dark = S(0x26282a, M_PLAIN, .9f), steel = S(0x5c7280, M_METAL, .6f, 0, .2f), blue = S(0x4a80a8, M_METAL, .5f, 0, .3f);
    // floors on both sides of the road, and the body under them
    block(X, {F, -15.5f, -S_ - 3}, {-6.2f, top, S_ + 3}, pale, SF_CONCRETE, 4);
    block(X, {5.2f, -.9f, -S_ - 3}, {G + .1f, top, S_ + 3}, pale);
    block(X, {4.1f, -.9f, -5.6f}, {5.25f, top, 7.6f}, pale);  // the map's own deck in the middle is narrower than the road
    // the lake's side: six gates between piers
    std::vector<float> z{N_ - .9f};
    for (float q : Waters::piers()) z.push_back(q);
    z.push_back(S_ + .9f);
    MB m = mb();
    m.X = X;
    for (size_t i = 0; i + 1 < z.size(); i++) {
      const float a = z[i] + (i ? 1.25f : .9f), b = z[i + 1] - (i + 2 < z.size() ? 1.25f : .9f);
      block(X, {G, -10.5f, a}, {G + .3f, -.55f, b}, steel, SF_METAL);
      m.st = S(0x4c606c, M_METAL, .6f, 0, .2f);
      if (!farView)
        for (float y : {-6.2f, -4.6f, -3.f, -1.4f}) m.bbox({G + .3f, y - .12f, a}, {G + .48f, y + .12f, b}, 1);
      if (!farView)
        for (float q : {.2f, .5f, .8f}) m.bbox({G + .3f, -10, lerp(a, b, q) - .1f}, {G + .42f, -.6f, lerp(a, b, q) + .1f}, 1);
      // the river's side: water comes out under a lintel and slides down
      m.st = dark;
      m.quad({F - .03f, -4.7f, a}, {F - .03f, -4.7f, b}, {F - .03f, -3.1f, b}, {F - .03f, -3.1f, a});
      m.st = con;
      m.bbox({F - .7f, -3.1f, a - .2f}, {F, -2.5f, b + .2f}, 2);
      static const float at[] = {Waters::FACE, Waters::FACE - 1.3f, Waters::FACE - 2.9f, Waters::FACE - 5.1f, Waters::FACE - 7.5f, Waters::TOE};
      Rng r(40 + (int)i);
      const int n = farView ? 1 : 9;
      for (int k = 0; k < n; k++) {
        const float shade = farView ? .25f : r.r(.08f, .24f);
        for (int j = 0; j < 5; j++) {
          const float s0 = lerp(a, b, (float)k / n), s1 = lerp(a, b, (k + 1.f) / n), white = .14f * j;
          m.st = S(lerp(vec3{.30f, .36f, .36f}, vec3{.74f, .79f, .80f}, sat(white + shade)), M_PLAIN, .28f);
          m.quad({at[j], chute(at[j]), s0}, {at[j + 1], chute(at[j + 1]), s0}, {at[j + 1], chute(at[j + 1]), s1}, {at[j], chute(at[j]), s1});
        }
      }
    }
    const auto slope = [&](float x0, float y0, float x1, float y1, float z0, float z1, int surf) {  // what is felt is what is drawn
      if (farView) return;
      const vec3 c = xform(X, {(x0 + x1) * .5f, 0, (z0 + z1) * .5f});
      solid(SOL_WEDGE, {c.x, 0, c.z}, {(x1 - x0) * .5f, 0, (z1 - z0) * .5f}, atan2f(X.m[2], X.m[0]), X.m[13] - 17, X.m[13] + y0, X.m[13] + y1, surf);
    };
    static const float foot[] = {Waters::TOE, Waters::FACE - 7.5f, Waters::FACE - 5.1f, Waters::FACE - 2.9f, Waters::FACE - 1.3f, Waters::FACE};
    for (int j = 0; j < 5; j++) slope(foot[j], chute(foot[j]), foot[j + 1], chute(foot[j + 1]), -S_, S_, SF_WATER);  // his way out when he goes over the rail
    for (float q : Waters::piers()) {
      m.st = con;
      m.bbox({5.3f, -14, q - 1.25f}, {G + .1f, top - .06f, q + 1.25f}, 6);  // under the sidewalk
      m.bbox({G + .1f, -14, q - 1.25f}, {12.3f, .72f, q + 1.25f}, 6);
      for (float s : {-1.f, 1.f}) {  // pointed against the ice
        const vec3 a{12.3f, -14, q + s * 1.25f}, b{13.6f, -14, q}, u{0, 14.72f, 0};
        s > 0 ? m.quad(a, b, b + u, a + u) : m.quad(b, a, a + u, b + u);
      }
      m.quad({12.3f, .72f, q + 1.25f}, {13.6f, .72f, q}, {12.3f, .72f, q - 1.25f}, {12.3f, .72f, q - 1.25f});
      m.st = S(0x6e6a60, M_STONE, .9f, 0, .5f);  // wet as high as the lake comes
      m.bbox({12.28f, -8, q - 1.27f}, {12.34f, -6.3f, q + 1.27f}, 0);
      if (!farView) {
        solidIn(X, {5.3f, -14, q - 1.25f}, {G + .1f, top - .06f, q + 1.25f}, SF_CONCRETE);
        solidIn(X, {G + .1f, -14, q - 1.25f}, {13, .72f, q + 1.25f}, SF_CONCRETE);
      }
      m.st = con;
      extrude(m, {{F, -15.6f}, {F, -3.4f}, {F - 1.6f, -3.6f}, {F - 7.2f, -10.6f}, {F - 8.6f, -13.6f}, {F - 8.6f, -15.6f}}, q - .75f, q + .75f);
      slope(F - 8.6f, -13.6f, F - 7.2f, -10.6f, q - .75f, q + .75f, SF_CONCRETE);
      slope(F - 7.2f, -10.6f, F - 1.6f, -3.6f, q - .75f, q + .75f, SF_CONCRETE);
      slope(F - 1.6f, -3.6f, F, -3.4f, q - .75f, q + .75f, SF_CONCRETE);
    }
    for (float s : {-1.f, 1.f}) {
      const float a = s > 0 ? S_ : -S_ - 3, b = s > 0 ? S_ + 3 : N_;
      block(X, {5.3f, -14, a}, {15.5f, top - .01f, b}, con);
      block(X, {F - 13, -16, a}, {F, top - .01f, b}, con);
    }
    const auto map = [&](float x, float z) { const vec3 q = xform(X, {x, 0, z}); return vec2{q.x, q.z}; };
    riverWall({map(15, -S_ + .2f), map(25, -38.4f), map(33, -41.6f)}, .5f, con, Waters::CREST + .3f, Waters::CREST - 6.3f);
    riverWall({map(15, S_ + 1.5f), map(31, S_ + 8.5f)}, .5f, con, Waters::CREST + .3f, Waters::CREST - 6.3f);
    riverWall({map(F - 12.8f, N_ - .5f), {5462, -6471.4f}, {5440, -6470.6f}}, .45f, con);
    riverWall({map(F - 12.8f, S_ + .5f), {5462, -6400.8f}, {5448, -6395.8f}}, .45f, con);
    // a kerb of concrete that stops a car, with the rail on it
    const auto guard = [&](float x, float z0, float z1) {
      block(X, {x - .16f, top - .1f, z0}, {x + .16f, top + .55f, z1}, con);
      handrail(X, {x, top + .55f, z0}, {x, top + .55f, z1}, .55f, blue);
    };
    guard(F + .2f, -S_ - 3, S_ + 3);
    guard(G - .1f, -S_ - 3, S_ + 3);
    if (!farView) emit.push_back({Waters::E_DAM, xform(X, {F - 6, -8, 0})});
  }

  void forksJets() {
    const float y = gTown.lift(Waters::JET_X, Waters::JET_Z) + CURB;
    const mat4 X = mAt({Waters::JET_X, y, Waters::JET_Z}, 0);
    block(X, {-2.9f, -2.5f, -.55f}, {2.9f, .30f, .6f}, S(0xa8a49a, M_STONE, .85f, 0, .5f), SF_CONCRETE, 4);
    MB m = mb();
    m.X = X;
    m.st = S(0x8a9094, M_METAL, .4f, 0, .5f);
    for (int i = 0; i < 7; i++) {
      const float x = (i - 3) * .8f, big = i == 3 ? 1.9f : 1;
      m.cyl({x, .28f, 0}, {x + (i - 3) * .05f, .28f + .5f * big, .22f * big}, .06f * big, .035f * big, 8);
    }
    m.st = S(0x7a4aa0, M_GLOW, .4f, .5f);
    for (float x : {-2.4f, 2.4f}) m.cyl({x, .30f, .25f}, {x, .42f, .32f}, .13f, .13f, 8);
    if (!farView) emit.push_back({Waters::E_JET, {Waters::JET_X, y + 1.1f, Waters::JET_Z + .4f}});
  }

  // The rink is there in winter only: what is seen goes with the ploughed snow, what is felt is moved out of the world for the other seasons, see World::ice().
  void rinkSolids() {
    const mat4 X = Waters::rink();
    const float L = Waters::RINK_L, B = Waters::RINK_W;
    const auto put = [&](vec3 lo, vec3 hi, int surf, bool thin) { sol[solidIn(X, lo, hi, surf, thin)].house = Waters::ICE; };
    put({0, -1.6f, -B}, {L, 0, 0}, SF_ICE, false);
    for (auto &q : rinkBoards()) put({q.x, -1.6f, q.y}, {q.z, .95f, q.w}, SF_WOOD, true);
    emit.push_back({Waters::E_RINK, xform(X, {L * .5f, 4, -B * .5f})});
  }
  static std::vector<vec4> rinkBoards() {  // x0 z0 x1 z1
    const float L = Waters::RINK_L, B = Waters::RINK_W, w = .14f;
    return {{-w, 0, Waters::GAP0, w}, {Waters::GAP1, 0, L + w, w}, {-w, -B - w, L + w, -B}, {-w, -B, 0, 0}, {L, -B, L + w, 0}};
  }
  void rinkMesh() {
    const mat4 X = Waters::rink();
    const float L = Waters::RINK_L, B = Waters::RINK_W;
    MB m = mb();
    m.X = X;
    m.st = S(0xccdde6, M_PLAIN, .16f);
    m.quad({0, 0, 0}, {L, 0, 0}, {L, 0, -B}, {0, 0, -B});
    Rng r(86);
    m.st = S(0xeef4f8, M_PLAIN, .5f);  // cut by a day of blades
    for (int i = 0; i < 90; i++) {
      const float a = r.r(0, TAU), R0 = r.r(1.5f, 5), x = r.r(1, L - 1), z = -r.r(1, B - 1);
      vec3 p{x, .004f, z};
      for (int k = 0; k < 5; k++) {
        const float t = a + k * .28f / R0 * 3;
        const vec3 d{cosf(t) * .8f, 0, sinf(t) * .8f}, q = p + d, n = norm(vec3{-d.z, 0, d.x}) * .012f;
        if (q.x < .2f || q.x > L - .2f || q.z > -.2f || q.z < -B + .2f) break;
        m.quad(p + n, q + n, q - n, p - n);
        p = q;
      }
    }
    for (auto &q : rinkBoards()) {
      m.st = S(0xd8dcde, M_PLAIN, .5f);
      m.bbox({q.x, -.6f, q.y}, {q.z, .9f, q.w});
      m.st = S(0xc8a020, M_PLAIN, .5f);
      m.bbox({q.x - .012f, .02f, q.y - .012f}, {q.z + .012f, .2f, q.w + .012f}, 12);
      m.st = S(0x2a4a78, M_PLAIN, .5f);
      m.bbox({q.x - .02f, .9f, q.y - .02f}, {q.z + .02f, .96f, q.w + .02f});
    }
    m.st = S(0x4a4640, M_RUBBER, .5f);  // a mat to step in on
    m.bbox({Waters::GAP0, -.5f, .02f}, {Waters::GAP1, .01f, 1.5f}, 4);
    // four poles and a string of lights round and across
    const vec3 c[] = {{-.35f, 4.3f, .4f}, {L + .35f, 4.3f, .4f}, {L + .35f, 4.3f, -B - .4f}, {-.35f, 4.3f, -B - .4f}};
    for (auto &q : c) {
      m.st = S(0x2c2e30, M_METAL, .5f, 0, .3f);
      m.cyl({q.x, -.8f, q.z}, q, .06f, .045f, 8);
    }
    for (int k = 0; k < 6; k++) {
      const vec3 a = c[k < 4 ? k : k - 4], b = c[k < 4 ? (k + 1) % 4 : k - 2];
      vec3 was = a;
      const int n = k < 4 ? 16 : 22;
      for (int i = 1; i <= n; i++) {
        const float t = (float)i / n;
        const vec3 q = lerp(a, b, t) - vec3{0, (k < 4 ? 2.6f : 3.4f) * t * (1 - t), 0};
        m.st = S(0x1c1e20, M_PLAIN, .7f);
        m.cyl(was, q, .010f, .010f, 3, false);
        m.st = S(0xffd890, M_GLOW, .4f, .9f);
        if (i < n) m.ball(q - vec3{0, .07f, 0}, {.05f, .065f, .05f}, 6, 4);
        was = q;
      }
    }
  }

  void bog(const TownTile &t) {
    const auto &p = Waters::walk();
    const auto mine = [&](vec2 q) { return q.x >= t.x0 && q.y >= t.z0 && q.x < t.x0 + Town::T && q.y < t.z0 + Town::T; };
    const auto up = [](vec2 q) { return gTown.lift(q.x, q.y) + CURB; };
    constexpr float H = .26f, HW = .8f;
    MB m = mb();
    int no = 0;
    for (size_t i = 1; i < p.size(); i++) {
      const vec2 e = p[i] - p[i - 1];
      const float L = len(e), yaw = atan2f(e.y, e.x);
      const int n = std::max(1, (int)roundf(L / (farView ? 6.f : 3.f)));
      for (int k = 0; k < n; k++) {
        const vec2 c = p[i - 1] + e * ((k + .5f) / n);
        if (!mine(c)) continue;
        const float r = L * .5f / n + .06f, y = up(c) + H;  // ends lie under each other at a bend
        m.X = mAt({c.x, y, c.y}, yaw);
        if (farView) {
          m.st = S(0x8a7c68, M_WOOD, .8f);
          m.bbox({-r, -.3f, -HW}, {r, 0, HW}, 4);
          continue;
        }
        const int q = std::max(1, (int)roundf(r * 2 / .3f));
        for (int j = 0; j < q; j++) {
          const float x0 = -r + 2 * r * j / q, h = ((no * 7 + j * 13) % 11) / 11.f;
          m.st = S(lerp(vec3{.49f, .44f, .36f}, vec3{.60f, .54f, .46f}, h), M_PLAIN, .82f);
          m.bbox({x0, -.05f, -HW}, {x0 + 2 * r / q - .018f, 0, HW}, 4);
        }
        m.st = S(0x5a5044, M_PLAIN, .9f);
        for (float s : {-1.f, 1.f}) {
          m.bbox({-r, -.24f, s * (HW - .12f) - .05f}, {r, -.05f, s * (HW - .12f) + .05f}, 12);
          m.bbox({-r, .05f, s * (HW - .06f) - .045f}, {r, .13f, s * (HW - .06f) + .045f}, 0);  // kerb that keeps a wheelchair on it
          m.bbox({-.06f, -.7f, s * (HW + .02f) - .06f}, {.06f, .13f, s * (HW + .02f) + .06f}, 4);
        }
        no++;
        solidIn(m.X, {-r, -.6f, -HW}, {r, 0, HW}, SF_WOOD);
      }
    }
    if (!mine({-6175, 1319})) return;
    // the platform over the pond, and its dark water
    const mat4 X = mAt({-6175.5f, up({-6175.5f, 1318.6f}) + H, 1318.6f}, .12f);
    const float a = 4.4f, b = 3.4f;
    m.X = X;
    for (int j = 0, q = farView ? 1 : 28; j < q; j++) {
      m.st = S(lerp(vec3{.49f, .44f, .36f}, vec3{.60f, .54f, .46f}, (j * 13 % 11) / 11.f), M_PLAIN, .82f);
      m.bbox({-a + 2 * a * j / q, -.06f, -b}, {-a + 2 * a * (j + 1) / q - .018f, 0, b}, 4);
    }
    m.st = S(0x5a5044, M_PLAIN, .9f);
    m.bbox({-a, -.3f, -b}, {a, -.06f, b}, 12);
    for (float x : {-a + .2f, 0.f, a - .2f})
      for (float z : {-b + .2f, b - .2f}) m.cyl({x, -5, z}, {x, -.06f, z}, .12f, .12f, 6, false);
    if (!farView) solidIn(X, {-a, -.6f, -b}, {a, 0, b}, SF_WOOD);
    const Finish wood = S(0x9a8c78, M_PLAIN, .8f);
    handrail(X, {-a, 0, -b}, {-a, 0, b}, 1.05f, wood);
    handrail(X, {-a, 0, b}, {a, 0, b}, 1.05f, wood);
    handrail(X, {-a, 0, -b}, {a, 0, -b}, 1.05f, wood);
    block(X, {-1.2f, .38f, b - .75f}, {1.2f, .45f, b - .3f}, wood, SF_WOOD);
    for (float x : {-1.f, .95f}) block(X, {x, 0, b - .7f}, {x + .06f, .38f, b - .35f}, wood, -1);
    m.X = mat4();
    m.st = S(0x18160e, M_RIVER, .05f, 0, .8f);  // black with peat, no bed shows
    const float w = gTown.waterAt(-6181, 1330) + .05f;
    m.quad({-6212, w, 1364}, {-6143, w, 1364}, {-6143, w, 1298}, {-6212, w, 1298});  // under the land all round
    // what grows on a bog: cushions of moss, and spruces that are a hundred years old and as high as a man
    Rng r(1335);
    for (int i = 0; i < 420; i++) {
      const float g = r.r(0, TAU), d = sqrtf(r.f()) * 62;
      const vec2 q{-6168 + cosf(g) * d * 1.25f, 1326 + sinf(g) * d};
      const float far = Waters::offWalk(q), h = r.r(1.1f, 3.6f), k = r.r(.8f, 1.2f);
      const bool moss = r.chance(.45f);
      if (far < (moss ? 1.7f : 2.3f) || !Waters::keepOff(q) || len(q - vec2{-6175.5f, 1318.6f}) < 6.6f || !mine(q)) continue;
      bool land = true;
      for (float s : {-1.f, 1.f}) land &= gTown.at(q.x + s, q.y) == TC_WOOD && gTown.at(q.x, q.y + s) == TC_WOOD;
      if (!land) continue;
      const vec3 c{q.x, up(q), q.y};
      m.X = mAt(c, g);
      if (moss) {
        if (farView) continue;
        m.st = S(lerp(vec3{.20f, .25f, .10f}, vec3{.27f, .15f, .10f}, r.f() * r.f()), M_PLAIN, .95f);
        m.ball({0, 0, 0}, {.9f * k, .24f * k, .7f * k}, 8, 4);
      } else {
        m.st = S(vec3{.13f, .19f, .13f} * k, M_PLAIN, .95f);
        for (int j = 0; j < (farView ? 1 : 3); j++) m.cyl({0, h * (.10f + .27f * j), 0}, {0, farView ? h : h * (.56f + .22f * j), 0}, h * (.24f - .055f * j), .02f, farView ? 5 : 7, !j);
      }
    }
  }

  void engine86() {
    const mat4 X = Waters::engine() * mTrans({1.9f, 0, 0});
    MB m = mb();
    m.X = X;
    const Finish black = S(0x202124, M_PLAIN, .34f), soot = S(0x17171a, M_PLAIN, .55f), red = S(0x8a2a24, M_PLAIN, .5f), steel = S(0x9a9ea0, M_METAL, .35f, 0, .6f), wood = S(0x54483a, M_WOOD, .9f), brass = S(0xb08a40, M_METAL, .3f, 0, .7f);
    const int seg = farView ? 8 : 20;
    const auto box = [&](vec3 lo, vec3 hi, Finish f, int skip = 0) { m.st = f; m.bbox(lo, hi, skip); };
    box({-12.2f, -.4f, -1.55f}, {8.2f, .06f, 1.55f}, S(0x7c766c, M_ROCK, .95f), 4);
    if (!farView)
      for (float x = -11.8f; x < 8; x += .75f) box({x, .02f, -1.25f}, {x + .24f, .17f, 1.25f}, wood, 4);
    for (float z : {-.75f, .75f}) box({-12, .15f, z - .04f}, {8, .32f, z + .04f}, S(0x6a5448, M_METAL, .6f, 0, .4f), 4);
    const auto wheel = [&](float x, float R_, float z) {
      const float s = z > 0 ? 1 : -1, y = .32f + R_;
      m.st = steel;
      m.cyl({x, y, z - .07f}, {x, y, z + .07f}, R_, R_, seg);
      m.st = black;
      m.cyl({x, y, z + s * .071f}, {x, y, z + s * .078f}, R_ * .90f, R_ * .90f, seg);
      if (farView || R_ < .6f) return;
      m.st = red;
      for (int k = 0; k < 6; k++) {
        const float a = TAU * k / 12;
        const vec3 d{cosf(a) * R_ * .84f, sinf(a) * R_ * .84f, 0};
        m.cyl(vec3{x, y, z + s * .085f} - d, vec3{x, y, z + s * .085f} + d, .035f, .035f, 4, false);
      }
      m.cyl({x, y, z + s * .07f}, {x, y, z + s * .16f}, .17f, .17f, 10);
    };
    for (float s : {-1.f, 1.f}) {
      for (float x : {2.2f, .35f, -1.5f}) wheel(x, .8f, s * .82f);
      wheel(4.7f, .42f, s * .82f);
      for (float x : {-9.9f, -8.4f, -6.8f, -5.3f}) wheel(x, .42f, s * .82f);
      m.st = black;  // cylinder, rods, running board
      m.cyl({3.0f, 1.05f, s * 1.2f}, {4.15f, 1.05f, s * 1.2f}, .33f, .33f, seg);
      box({3.05f, 1.35f, s * 1.2f - .28f}, {4.1f, 1.72f, s * 1.2f + .28f}, black);
      box({-1.6f, .82f, s * 1.06f - .03f}, {2.3f, .94f, s * 1.06f + .03f}, steel);
      m.st = steel;
      m.cyl({3.1f, 1.05f, s * 1.14f}, {.35f, .9f, s * 1.14f}, .05f, .05f, 6);
      box({-2.2f, 1.98f, s > 0 ? .8f : -1.42f}, {4.9f, 2.05f, s > 0 ? 1.42f : -.8f}, black);
      box({-2.2f, 1.9f, s * 1.43f - .015f}, {4.9f, 2.05f, s * 1.43f + .015f}, red);
      if (!farView) {
        m.st = brass;
        m.cyl({-1.8f, 3.05f, s * .92f}, {4.6f, 3.05f, s * .92f}, .025f, .025f, 5, false);
      }
    }
    box({-2.6f, .75f, -.6f}, {4.9f, 1.5f, .6f}, soot);
    m.st = black;
    m.cyl({-2.4f, 2.5f, 0}, {4.2f, 2.5f, 0}, .84f, .80f, seg);
    m.st = soot;
    m.cyl({4.2f, 2.5f, 0}, {5.35f, 2.5f, 0}, .84f, .84f, seg);
    m.st = black;
    m.cyl({5.35f, 2.5f, 0}, {5.43f, 2.5f, 0}, .72f, .66f, seg);
    m.st = red;
    m.cyl({5.43f, 2.5f, 0}, {5.47f, 2.5f, 0}, .20f, .20f, 12);
    m.st = steel;
    if (!farView)
      for (float x : {-1.2f, .3f, 1.8f, 3.3f}) m.cyl({x, 2.5f, 0}, {x + .05f, 2.5f, 0}, .85f, .85f, seg, false);
    m.st = soot;  // stack, domes, bell, lamp
    m.cyl({4.7f, 3.2f, 0}, {4.7f, 4.25f, 0}, .24f, .30f, 14);
    m.cyl({4.7f, 4.2f, 0}, {4.7f, 4.32f, 0}, .36f, .36f, 14);
    m.st = black;
    for (float x : {2.7f, .4f}) m.cyl({x, 3.2f, 0}, {x, 3.72f, 0}, .36f, .33f, 14), m.ball({x, 3.72f, 0}, {.33f, .2f, .33f}, 12, 6);
    m.st = brass;
    m.cyl({1.55f, 3.42f, 0}, {1.55f, 3.72f, 0}, .24f, .09f, 12);
    m.st = black;
    for (float z : {-.3f, .3f}) m.cyl({1.55f, 3.25f, z}, {1.55f, 3.85f, z}, .03f, .03f, 5);
    box({5.0f, 3.35f, -.24f}, {5.45f, 3.85f, .24f}, black);
    m.st = S(0xe8e4d0, M_PLAIN, .2f);
    m.cyl({5.45f, 3.6f, 0}, {5.48f, 3.6f, 0}, .19f, .19f, 14);
    box({4.9f, .75f, -1.35f}, {5.7f, 1.15f, 1.35f}, red);  // beam and pilot
    m.st = black;
    for (int i = -4; i <= 4; i++) m.cyl({5.7f, 1.0f, i * .28f}, {6.7f - fabsf(i) * .16f, .42f, i * .17f}, .045f, .045f, 5, false);
    box({5.6f, .36f, -.7f}, {6.1f, .46f, .7f}, black);
    // cab
    for (float s : {-1.f, 1.f}) {
      box({-4.3f, 1.5f, s * 1.42f - .04f}, {-2.3f, 2.65f, s * 1.42f + .04f}, black);
      for (float x : {-4.3f, -3.35f, -2.4f}) box({x, 2.65f, s * 1.42f - .04f}, {x + .1f, 3.6f, s * 1.42f + .04f}, black);
    }
    box({-2.4f, 1.5f, -1.42f}, {-2.3f, 3.6f, 1.42f}, black);
    box({-4.6f, 1.42f, -1.42f}, {-2.3f, 1.5f, 1.42f}, wood);
    box({-4.7f, 3.6f, -1.6f}, {-2.1f, 3.7f, 1.6f}, soot);
    box({-4.5f, 3.7f, -1.1f}, {-2.3f, 3.84f, 1.1f}, soot, 4);
    // tender
    box({-10.6f, .95f, -1.35f}, {-4.7f, 1.3f, 1.35f}, soot);
    box({-10.5f, 1.3f, -1.42f}, {-4.9f, 2.85f, 1.42f}, black);
    box({-10.5f, 2.85f, -1.46f}, {-4.9f, 2.93f, 1.46f}, red);
    m.st = S(0x101012, M_ROCK, .8f);
    m.ball({-6.7f, 2.8f, 0}, {1.7f, .6f, 1.2f}, 10, 6);
    for (float s : {-1.f, 1.f}) {
      MB d = on(X, {-7.7f, 1.75f, s * 1.425f}, {0, 0, s});
      shopName(d, "86", 0, 0, .3f, .02f, 2, .85f, 0xf0ece0, .04f);
      MB c = on(X, {-3.3f, 1.85f, s * 1.465f}, {0, 0, s});
      shopName(c, "86", 0, 0, .2f, .01f, 1.2f, .45f, 0xf0ece0, .04f);
    }
    if (farView) return;
    solidIn(X, {-12.2f, -.6f, -1.55f}, {8.2f, .06f, 1.55f}, SF_DIRT);
    solidIn(X, {-10.6f, 0, -1.45f}, {-4.7f, 2.9f, 1.45f}, SF_METAL);
    solidIn(X, {-4.7f, 0, -1.5f}, {-2.2f, 3.8f, 1.5f}, SF_METAL);
    solidIn(X, {-2.2f, 0, -1.45f}, {4.9f, 2.05f, 1.45f}, SF_METAL);
    solidIn(X, {-2.2f, 0, -.84f}, {5.45f, 3.3f, .84f}, SF_METAL);
    solidIn(X, {4.9f, 0, -1.3f}, {6.3f, 1.15f, 1.3f}, SF_METAL);
  }

  void waterPlaces(const TownTile &t) {
    if (!Waters::here()) return;
    const auto mine = [&](float x, float z) { return x >= t.x0 && z >= t.z0 && x < t.x0 + Town::T && z < t.z0 + Town::T; };
    if (!farView) props.erase(std::remove_if(props.begin(), props.end(), [](const Prop &q) { return !(q.kind >= PR_FENCE && q.kind <= PR_FENCE_END) && Waters::keepOff({q.p.x, q.p.z}); }), props.end());
    if (mine(Waters::DAM_X, Waters::DAM_Z)) fanshawe();
    if (mine(Waters::JET_X, Waters::JET_Z)) forksJets();
    if (mine(-112, 148) && !farView) rinkSolids();
    if (mine(2338, -903.3f)) engine86();
    if (Waters::bog(t)) bog(t);
  }
