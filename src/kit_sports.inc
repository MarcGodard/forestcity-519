// Part of struct Kit, included by world_kit.h.
  // ---- what stands on the grounds of grounds.h. Real heights, as in kit_water.inc ----
  void sportPlaces(const TownTile &t) {
    if (!Grounds::here()) return;
    const auto mine = [&](float x, float z) { return x >= t.x0 && z >= t.z0 && x < t.x0 + Town::T && z < t.z0 + Town::T; };
    props.erase(std::remove_if(props.begin(), props.end(), [](const Prop &q) { return !(q.kind >= PR_FENCE && q.kind <= PR_FENCE_END) && Grounds::keepOff({q.p.x, q.p.z}); }), props.end());
    for (auto &c : Grounds::courts())
      if (mine(c.x, c.z)) {
        for (int k = 0; k < c.hoops; k++) hoopStand(c.end(k));
        if (!farView) courtLines(c);
      }
    if (!farView)
      for (auto &h : Grounds::holes()) {
        if (mine(h.x1, h.z1)) discBasket(h.basket());
        if (mine(h.x0, h.z0)) {
          const vec3 a = h.tee(), d = h.basket() - a;
          const mat4 X = mAt(a, atan2f(d.z, d.x));
          MB m = mb();
          m.X = X;
          m.st = S(0x9a978e, M_STONE, .85f);
          m.bbox({-1.9f, -.5f, -.75f}, {1.1f, .04f, .75f}, 4);
          solidIn(X, {-1.9f, -.5f, -.75f}, {1.1f, .04f, .75f}, SF_CONCRETE);
          m.st = S(0x8a7350, M_WOOD, .7f);
          m.cyl({-.4f, -.3f, -1.4f}, {-.4f, 1.1f, -1.4f}, .05f, .05f, 7);
          m.st = S(0x2f5a3a, M_PLAIN, .5f);
          m.bbox({-.44f, .75f, -1.62f}, {-.36f, 1.08f, -1.18f});
        }
      }
    if (farView) return;
    for (auto &r : Grounds::rinks())
      if (mine(r.x, r.z)) rinkSolids(r);
  }
  void hillMesh() {  // the jump, and two flags with a toque on each
    const auto &h = Grounds::hill();
    MB m = mb();
    const int n = 10;
    const auto at = [&](float s, float w, float up) {
      const vec2 q = h.at(s, w);
      return vec3{q.x, gTown.lift(q.x, q.y) + CURB + .10f + up, q.y};
    };
    m.st = S(0xf0f3f6, M_PLAIN, .95f);
    const float a = Grounds::Hill::J0, b = Grounds::Hill::J1, W_ = Grounds::Hill::JW;
    for (int i = 0; i < n; i++) {
      const float s0 = lerp(a, b, (float)i / n), s1 = lerp(a, b, (i + 1.f) / n), y0 = h.heap(s0 + .001f, 0), y1 = h.heap(s1 - .001f, 0);
      m.quad(at(s0, W_, y0), at(s1, W_, y1), at(s1, -W_, y1), at(s0, -W_, y0));
      for (float e : {-1.f, 1.f}) {
        const vec3 p = at(s0, e * W_, y0), q = at(s1, e * W_, y1), r = at(s1, e * (W_ + .55f), -.2f), t = at(s0, e * (W_ + .55f), -.2f);
        e > 0 ? m.quad(p, t, r, q) : m.quad(q, r, t, p);
      }
    }
    m.quad(at(b, W_, Grounds::Hill::JH), at(b + .35f, W_, -.2f), at(b + .35f, -W_, -.2f), at(b, -W_, Grounds::Hill::JH));
    for (float e : {-1.f, 1.f})  // round the corners from the sides to the front
      for (int i = 0; i < 4; i++) {
        const auto foot = [&](int k) { return at(b + .35f * sinf(k * PI / 8), e * (W_ + .55f * cosf(k * PI / 8)), -.2f); };
        const vec3 top = at(b, e * W_, Grounds::Hill::JH), p = foot(i), q = foot(i + 1);
        e > 0 ? m.quad(top, p, q, top) : m.quad(top, q, p, top);
      }
    for (float w : {-6.f, 6.f}) {
      const vec3 p = at(h.line, w, 0);
      m.st = S(0x8a7350, M_PLAIN, .6f);
      m.cyl(p - vec3{0, .3f, 0}, p + vec3{0, 1.55f, 0}, .014f, .012f, 6);
      m.st = S(w > 0 ? 0xb02a1c : 0x2c4a78, M_CLOTH, .95f);
      m.ball(p + vec3{0, 1.56f, 0}, {.10f, .13f, .10f}, 10, 7);
      m.st = S(0xe8e4da, M_CLOTH, .95f);
      m.ball(p + vec3{0, 1.70f, 0}, {.04f, .04f, .04f}, 8, 5);
    }
  }
  void hoopStand(const mat4 &X) {  // x into the court
    const float R = Grounds::Court::RIM, P = -1.65f;
    MB m = mb();
    m.X = X;
    m.st = S(0x4a5055, M_METAL, .5f, 0, .5f);
    m.cyl({P, -.4f, 0}, {P, 2.55f, 0}, .057f, .057f, 10, false);
    std::vector<vec3> neck;
    for (int i = 0; i <= 6; i++) {
      const float a = i / 6.f * 1.15f;
      neck.push_back({P + .75f * (1 - cosf(a)), 2.55f + .75f * sinf(a), 0});
    }
    neck.push_back({-.46f, R + .30f, 0});
    m.tube(neck, .05f, 9);
    m.st = S(0xe6e8e8, M_PLAIN, .35f);  // the board: rounded at the top, as they are in the parks
    std::vector<vec2> fan = {{-.55f, 0}, {.55f, 0}, {.69f, .32f}, {.69f, .55f}, {.52f, .82f}, {.25f, .93f}, {-.25f, .93f}, {-.52f, .82f}, {-.69f, .55f}, {-.69f, .32f}};
    for (vec2 &q : fan) q.y += R - .15f;
    const float bx = -.38f;
    for (size_t i = 0; i < fan.size(); i++) {
      const vec2 a = fan[i], b = fan[(i + 1) % fan.size()], c{0, R + .3f};
      m.quad({bx, c.y, c.x}, {bx, b.y, b.x}, {bx, a.y, a.x}, {bx, a.y, a.x});
      m.quad({bx - .04f, c.y, c.x}, {bx - .04f, a.y, a.x}, {bx - .04f, b.y, b.x}, {bx - .04f, b.y, b.x});
      m.quad({bx - .04f, a.y, a.x}, {bx, a.y, a.x}, {bx, b.y, b.x}, {bx - .04f, b.y, b.x});
    }
    if (farView) return;
    m.st = S(0xb8402a, M_PLAIN, .5f);
    const float e = bx + .004f;
    for (float z : {-.30f, .30f}) m.bbox({e - .003f, R + .02f, z - .025f}, {e, R + .47f, z + .025f});
    for (float y : {R + .02f, R + .47f}) m.bbox({e - .003f, y - .025f, -.325f}, {e, y + .025f, .325f});
    m.st = S(0xd8542a, M_METAL, .4f, 0, .3f);
    ringOf(m, {0, R, 0}, .2286f, .0095f);
    m.bbox({bx, R - .05f, -.09f}, {-.225f, R - .004f, .09f});
    m.st = S(0xb8bcc0, M_METAL, .4f, 0, .6f);  // chain
    const int n = 12;
    const float ry[] = {.222f, .178f, .140f, .122f}, dy[] = {-.01f, -.14f, -.27f, -.40f};
    for (int i = 0; i < n; i++)
      for (int k = 0; k < 3; k++)
        for (float s : {-.5f, .5f}) {
          const float a = TAU * (i + k * .5f) / n, b = TAU * (i + k * .5f + s) / n;
          m.cyl({cosf(a) * ry[k], R + dy[k], sinf(a) * ry[k]}, {cosf(b) * ry[k + 1], R + dy[k + 1], sinf(b) * ry[k + 1]}, .0035f, .0035f, 3, false);
        }
    solidIn(X, {P - .06f, -.3f, -.06f}, {P + .06f, 3.2f, .06f}, SF_METAL, true);
  }
  static void ringOf(MB &m, vec3 c, float R, float r) {
    vec3 was = c + vec3{R, 0, 0};
    for (int i = 1; i <= 20; i++) {
      const float a = TAU * i / 20;
      const vec3 p = c + vec3{cosf(a) * R, 0, sinf(a) * R};
      m.cyl(was, p, r, r, 6, false);
      was = p;
    }
  }
  void courtLines(const Grounds::Court &c) {
    MB m = mb();
    m.st = S(0xd8d6cc, M_PLAIN, .8f);
    for (int k = 0; k < c.hoops; k++) {
      const mat4 X = c.end(k);
      const auto stripe = [&](vec2 a, vec2 b, float w) {
        const vec2 u = norm(b - a), n{-u.y * w * .5f, u.x * w * .5f};
        const auto P = [&](vec2 q) {
          vec3 p = xform(X, {q.x, 0, q.y});
          p.y = gTown.lift(p.x, p.z) + CURB + .014f;
          return p;
        };
        m.quad(P(a - n), P(a + n), P(b + n), P(b - n));
      };
      const float out = c.hoops > 1 ? c.l * .5f - Grounds::Court::IN : c.l - 2 * Grounds::Court::IN + 1.2f, hw = c.w * .5f - .3f, b = -Grounds::Court::IN + .1f;
      stripe({b, -hw}, {b, hw}, .05f);
      for (float s : {-1.f, 1.f}) {
        stripe({b, s * hw}, {out, s * hw}, .05f);
        if (hw > 2.6f) stripe({b, s * 1.83f}, {4.2f, s * 1.83f}, .05f);
      }
      if (out > 4.4f) stripe({4.2f, -1.83f}, {4.2f, 1.83f}, .05f);
      stripe({out, -hw}, {out, hw}, .05f);
      const float R = std::min(6.0f, hw - .15f);
      for (int i = 0; i < 24 && out > R; i++) {
        const float a = (i / 24.f - .5f) * PI, e = ((i + 1) / 24.f - .5f) * PI;
        stripe(vec2{cosf(a), sinf(a)} * R, vec2{cosf(e), sinf(e)} * R, .05f);
      }
    }
  }
  void discBasket(vec3 p) {
    MB m = mb();
    m.X = mTrans(p);
    m.st = S(0x9aa0a4, M_METAL, .4f, 0, .7f);
    m.cyl({0, -.3f, 0}, {0, 1.46f, 0}, .025f, .025f, 8);
    ringOf(m, {0, .78f, 0}, .33f, .008f), ringOf(m, {0, .64f, 0}, .33f, .008f), ringOf(m, {0, .60f, 0}, .20f, .006f);
    for (int i = 0; i < 20; i++) {
      const float a = TAU * i / 20;
      const vec3 u{cosf(a), 0, sinf(a)};
      m.cyl(u * .33f + vec3{0, .78f, 0}, u * .33f + vec3{0, .61f, 0}, .004f, .004f, 4, false);
      m.cyl(u * .33f + vec3{0, .61f, 0}, u * .02f + vec3{0, .60f, 0}, .004f, .004f, 4, false);
    }
    m.st = S(0xe0b020, M_PLAIN, .4f);
    m.cyl({0, 1.36f, 0}, {0, 1.45f, 0}, .29f, .29f, 20);
    m.st = S(0xb8bcc0, M_METAL, .35f, 0, .7f);
    for (int i = 0; i < 12; i++) {
      const float a = TAU * i / 12;
      const vec3 u{cosf(a), 0, sinf(a)};
      vec3 was = u * .26f + vec3{0, 1.37f, 0};
      for (int k = 1; k <= 5; k++) {
        const float t = k / 5.f;
        const vec3 q = u * lerp(.26f, .045f, 1 - (1 - t) * (1 - t)) + vec3{0, 1.37f - .50f * t, 0};
        m.cyl(was, q, .005f, .005f, 4, false);
        was = q;
      }
    }
    solidIn(m.X, {-.03f, -.3f, -.03f}, {.03f, 1.46f, .03f}, SF_METAL, true);
  }
  // Ice and boards are there in winter only, see World::ice().
  void rinkSolids(const Grounds::Rink &r) {
    const auto put = [&](const mat4 &X, vec3 lo, vec3 hi, int surf, bool thin) { sol[solidIn(X, lo, hi, surf, thin)].house = Waters::ICE; };
    put(r.X, {-r.hl, -1.6f, -r.hw}, {r.hl, 0, r.hw}, SF_ICE, false);
    boardsOf(r, [&](vec2 a, vec2 b) {
      const vec3 A = xform(r.X, {a.x, 0, a.y}), B = xform(r.X, {b.x, 0, b.y});
      put(mAt((A + B) * .5f, atan2f(B.z - A.z, B.x - A.x)), {-len(B - A) * .5f, -1.6f, -.06f}, {len(B - A) * .5f, r.boards ? 1.0f : .28f, .06f}, SF_WOOD, true);
    });
    for (float a : {-1.f, 1.f})
      for (float b : {-1.f, 1.f}) {
        const vec3 p = xform(r.X, {a * r.hl * .8f, 0, b * (r.hw + 2.2f)});
        prop(PR_LAMPG, {p.x, gTown.lift(p.x, p.z) + CURB, p.z}, r.yaw - b * PI * .5f);
      }
  }
  template <class F>
  static void boardsOf(const Grounds::Rink &r, F &&f) {
    const auto o = r.outline(5);
    for (size_t i = 0; i < o.size(); i++) {
      const vec2 a = o[i], b = o[(i + 1) % o.size()];
      if (len(b - a) < .05f) continue;
      if (a.y > r.hw - .01f && b.y > r.hw - .01f) {  // the side with the gate, from +x to -x
        f(a, vec2{r.gate() + Grounds::GATE, a.y}), f(vec2{r.gate() - Grounds::GATE, a.y}, b);
        continue;
      }
      f(a, b);
    }
  }
  void rinkMesh(const Grounds::Rink &r) {
    MB m = mb();
    m.X = r.X;
    m.st = S(0xccdde6, M_PLAIN, .17f);
    const auto o = r.outline();
    for (size_t i = 0; i < o.size(); i++) {
      const vec2 a = o[i], b = o[(i + 1) % o.size()];
      if (len(b - a) > .01f) m.quad({0, 0, 0}, {b.x, 0, b.y}, {a.x, 0, a.y}, {a.x, 0, a.y});
    }
    Rng q((uint32_t)(r.hl * 77));
    m.st = S(0xeaf1f5, M_PLAIN, .5f);  // cut by a day of blades
    for (int i = 0; i < 260; i++) {
      const float a = q.r(0, TAU), R0 = q.r(1.5f, 7) * (q.chance(.5f) ? 1 : -1);
      vec2 p{q.r(-r.hl, r.hl), q.r(-r.hw, r.hw)};
      for (int k = 0; k < 6; k++) {
        const float t = a + k * .8f / R0;
        const vec2 d{cosf(t) * .8f, sinf(t) * .8f}, e = p + d;
        if (r.edge(e) > -.2f || r.edge(p) > -.2f) break;
        const vec3 n = vec3{-d.y, 0, d.x} * .013f, A{p.x, .003f, p.y}, B{e.x, .003f, e.y};
        m.quad(A - n, A + n, B + n, B - n);
        p = e;
      }
    }
    for (int i = 0; i < 40; i++) {  // snow scraped together along the edge
      const vec2 e = o[(size_t)q.i((int)o.size())], f = o[(size_t)q.i((int)o.size())];
      const vec2 c = lerpV(e, f, q.chance(.7f) ? 0.f : .02f) * q.r(.965f, .985f);
      m.st = S(0xf2f5f7, M_PLAIN, .9f);
      m.ball({c.x, -.02f, c.y}, {q.r(.2f, .7f), q.r(.03f, .08f), q.r(.15f, .4f)}, 8, 5);
    }
    boardsOf(r, [&](vec2 a, vec2 b) {
      const vec3 A{a.x, 0, a.y}, B{b.x, 0, b.y}, d = norm(B - A), n = vec3{-d.z, 0, d.x} * .05f;
      const auto bar = [&](float y0, float y1, float w, Finish f) {
        const vec3 s = n * w, u0{0, y0, 0}, u1{0, y1, 0};
        m.st = f;
        m.quad(A + s + u0, B + s + u0, B + s + u1, A + s + u1), m.quad(B - s + u0, A - s + u0, A - s + u1, B - s + u1);
        m.quad(A + s + u1, B + s + u1, B - s + u1, A - s + u1);
        m.quad(A - s + u0, A + s + u0, A + s + u1, A - s + u1), m.quad(B + s + u0, B - s + u0, B - s + u1, B + s + u1);
      };
      if (r.boards) {
        bar(-.7f, .96f, 1, S(0xdde0e1, M_PLAIN, .5f));
        bar(.01f, .20f, 1.25f, S(0xc8a020, M_PLAIN, .5f));
        bar(.96f, 1.02f, 1.5f, S(0x2a4a78, M_PLAIN, .5f));
      } else
        bar(-.7f, .26f, 2.2f, S(0x8a7350, M_PLAIN, .5f));
    });
    if (r.boards)  // red line in the middle, blue ones where they fit
      for (float x : {-r.hl * .36f, 0.f, r.hl * .36f}) {
        m.st = S(x == 0 ? 0xb8545a : 0x5a7eb0, M_PLAIN, .3f);
        m.quad({x - .12f, .002f, r.hw - .1f}, {x + .12f, .002f, r.hw - .1f}, {x + .12f, .002f, -r.hw + .1f}, {x - .12f, .002f, -r.hw + .1f});
      }
    m.st = S(0x4a4640, M_RUBBER, .5f);  // a mat to step in on, and a bench to lace up
    m.bbox({r.gate() - 1.2f, -.6f, r.hw + .02f}, {r.gate() + 1.2f, .01f, r.hw + 1.9f}, 4);
    m.st = S(0x8a7350, M_PLAIN, .5f);
    m.bbox({r.gate() + 1.9f, .36f, r.hw + .6f}, {r.gate() + 4.3f, .42f, r.hw + .95f});
    for (float x : {2.1f, 4.0f}) m.bbox({r.gate() + x, -.7f, r.hw + .65f}, {r.gate() + x + .08f, .36f, r.hw + .9f});
  }
  static vec2 lerpV(vec2 a, vec2 b, float t) { return a + (b - a) * t; }
