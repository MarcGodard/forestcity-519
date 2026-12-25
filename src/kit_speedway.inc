// Part of struct Kit, included by world_kit.h.
  // ---- Delaware Speedway (speedway.h): what stands on its ground. Places, lengths and the heights of land and roofs are measured (tools/city_speedway.py); heights
  //      of walls, fence and lamps, the boards and what is written on them are guesses after photographs, see llm-wiki/speedway.md ----
  static vec2 ovalStand(float x, float y) { return {-13680 + x / 6, 5800 + y / 6}; }  // as t() in the tool: points read off one photograph
  static constexpr float OVAL_WALL = .95f, OVAL_THICK = .4f, OVAL_PIT = .35f, OVAL_FENCE = 4.3f;
  static constexpr int OVAL_ROWS = 22;
  static bool ovalGate(vec2 p) { return p.x > -13749.5f && p.x < -13739.5f && p.y < 5775; }  // the opening in turn two that every car comes in by
  struct OvalStand {  // rows of benches from the front line a to the back line b, as one looks at the track from them
    vec2 a0, a1, b0, b1;
    int rows;
    float y0, y1;
    vec3 seat(int r, float u, vec3 *look = nullptr) const {  // u: 0..1 along the row; the board one sits on
      const float t = (r + .55f) / rows;
      const vec2 p = a0 + (b0 - a0) * t + (a1 + (b1 - a1) * t - (a0 + (b0 - a0) * t)) * u, d = norm(a0 - b0);
      if (look) *look = {d.x, 0, d.y};
      return {p.x, lerp(y0, y1, (float)r / (rows - 1)) + .42f, p.y};
    }
  };
  static OvalStand ovalSeats() {
    OvalStand s{ovalStand(265, 408), ovalStand(305, 682), ovalStand(362, 395), ovalStand(400, 672), OVAL_ROWS, 0, 0};
    const vec2 f = (s.a0 + s.a1) * .5f, b = (s.b0 + s.b1) * .5f;
    s.y0 = gTown.land(f.x + 1, f.y) + .55f, s.y1 = gTown.land(b.x, b.y) + .5f;
    return s;
  }
  static bool ovalAisle(float u) {  // stairs between the blocks
    for (float a : {.18f, .43f, .70f})
      if (fabsf(u - a) < .013f) return true;
    return false;
  }
  // What the grounds are laid with, after the aerial photographs: grey old asphalt, dark where everybody runs, pale concrete poured in bays along the pits and low in the
  // turns, brown dirt in the infield. All of it goes into the corners of the ground itself; how old asphalt is, stands in the blue of its colour, see townAsphalt().
  void ovalRubber(size_t from) {
    const Oval &O = gTown.oval;
    if (!O.on) return;
    for (size_t k = from; k < mesh.v.size(); k++) {
      Vtx &q = mesh.v[k];
      const bool tar = q.m[0] == M_ASPHALT, pale = q.m[0] == M_SIDEWALK;
      if ((!tar && !pale && q.m[0] != M_ROCK) || !O.in(q.p.x, q.p.z)) continue;
      Finish f = tar ? townAsphalt(.88f) : pale ? S(0xa6a398, M_SIDEWALK, .85f, 0, 1) : S(0x766e62, M_ROCK, .95f, 0, .5f);
      const vec2 p{q.p.x, q.p.z};
      float left = 0, bend = 0;
      const float s = O.along(p, &left);
      if ((tar || pale) && fabsf(left) < 9) {
        O.place(s, 0, nullptr, &bend);
        const float w = left > 0 ? 3.0f : 5.5f, dark = (1 - smooth(w * .25f, w, fabsf(left))) * (.20f + .34f * smooth(.006f, .02f, bend));
        if (tar) f = townAsphalt(.88f - 1.5f * dark);
        else f.col = lerp(f.col, vec3{.135f, .137f, .141f}, dark);
      }
      for (int c = 0; c < 3; c++) q.c[c] = (uint8_t)(clampf((&f.col.x)[c], 0, 1) * 255 + .5f);
      q.m[3] = (uint8_t)(clampf(f.param, 0, 1) * 255 + .5f);
    }
  }
  inline static vec4 tOval[14];
  static constexpr int OVAL_BOARDS = 9;
  static void paintOval() {  // while the atlas is being painted. Everything on the boards is made up
    if (!gTown.oval.on) return;
    static const struct {
      const char *a, *b;
      unsigned bg, ink, sub;
    } T[OVAL_BOARDS] = {{"BANKED TURN TIRE", "SLICKS  *  SNOWS  *  FLATS FIXED", 0xf0eee6, 0xb01e22, 0x202226},
                        {"LOBO GRAVEL & STONE", "WE MOVE THE EARTH", 0x1f3f7a, 0xf4f2ea, 0xf0c23c},
                        {"KILWORTH TOWING", "YOU SPIN IT  WE WIN IT", 0xe8b61e, 0x1a1a1c, 0x1a1a1c},
                        {"LOOSE NUT GARAGE", "KOMOKA", 0xb8231f, 0xf6f4ee, 0xf6f4ee},
                        {"GROOVE 98", "OLD ROCK FOR FAST CARS", 0x17181b, 0x59d06a, 0xe8e6de},
                        {"FORK OF THE RIVER FRIES", "BESIDE THE STANDS", 0xf4e7c4, 0x9c2a1c, 0x5a3a1e},
                        {"HALF MILE WELDING", "BENT IT?  BRING IT", 0xd9dadb, 0x1d3f86, 0x33363a},
                        {"THREE WIDE RADIATORS", "KEEP COOL IN TURN FOUR", 0x145a3c, 0xf2f0e6, 0xe8c640},
                        {"SECOND GROOVE COFFEE", "OPEN BEFORE THE HAULERS", 0x3a241a, 0xf0dcb4, 0xf0dcb4}};
    for (int i = 0; i < OVAL_BOARDS; i++)
      tOval[i] = gAtlas.add(900, 300, [&](Paint &p) {
        const auto &q = T[i];
        p.all(q.bg);
        p.text(q.a, i & 1 ? F_HELV : F_COND, 120, 450, 180, q.ink, 850);
        p.text(q.b, F_COND, 54, 450, 66, q.sub, 800);
        weather(p, 90, 30, 60 + i, .10f);
      });
    tOval[9] = gAtlas.add(1024, 160, [](Paint &p) {
      p.all(0x1c2a4c);
      p.text("DELAWARE SPEEDWAY", F_HELV, 130, 512, 82, 0xf4f2ea, 980);
    });
    tOval[10] = gAtlas.add(256, 256, [](Paint &p) {
      p.all(0xf0f0ec);
      for (int i = 0; i < 64; i++)
        if ((i + i / 8) & 1) p.fill(0x141416, i % 8 * 32, i / 8 * 32, 32, 32);
    });
  }
  // A low wall of concrete along a line, w thick to its left. how: which colour the panel at so many metres has
  template <class F>
  void ovalWall(const TownTile &t, const std::vector<vec2> &p, bool closed, float h, float w, bool fine, int rim, F &&how) {
    const size_t n = p.size();
    float at = 0;
    for (size_t i = 0; i + (closed ? 0 : 1) < n; i++) {
      const vec2 a = p[i], b = p[(i + 1) % n], c = p[(i + 2) % n], z = p[(i + n - 1) % n], m = (a + b) * .5f;
      const float L = len(b - a);
      at += L;
      if (m.x < t.x0 || m.y < t.z0 || m.x >= t.x0 + Town::T || m.y >= t.z0 + Town::T || L < .01f) continue;
      const auto side = [](vec2 d) { d = norm(d); return vec2{d.y, -d.x}; };
      const bool first = !closed && !i, last = !closed && i + 2 >= n;
      const vec2 na = side(first ? b - a : b - z) * w, nb = side(last ? b - a : c - a) * w;
      const Finish f = how(at, m);
      if (f.param < 0) continue;
      const float ya = gTown.land(a.x, a.y), yb = gTown.land(b.x, b.y);
      const vec3 A{a.x, ya, a.y}, B{b.x, yb, b.y}, C{b.x + nb.x, yb, b.y + nb.y}, D{a.x + na.x, ya, a.y + na.y}, up{0, h, 0}, dn{0, -1.2f, 0};
      MB q = mb();
      q.st = f;
      const vec3 fa = lerp(A, D, .16f), fb = lerp(B, C, .16f), ga = lerp(D, A, .16f), gb = lerp(C, B, .16f);  // leans in a little towards the top
      q.quad(B + dn, A + dn, fa + up, fb + up), q.quad(D + dn, C + dn, gb + up, ga + up);
      q.st = S(0xc9c7bf, M_STONE, .85f, 0, .5f);
      q.quad(fb + up, fa + up, ga + up, gb + up);
      if (first) q.quad(A + dn, D + dn, ga + up, fa + up);
      if (last) q.quad(C + dn, B + dn, fb + up, gb + up);
      if (!fine) continue;
      const vec2 o = m + (na + nb) * .25f;
      const float y0 = std::min(ya, yb) - 1.2f, y1 = (ya + yb) * .5f + h;
      solid(SOL_BOX, {o.x, 0, o.y}, {L * .5f + .06f, 0, w * .5f}, atan2f(b.y - a.y, b.x - a.x), y0, y1, y1, SF_CONCRETE);
      if (rim == 1 || (rim && !first && !last)) sol.back().rim = rim;
    }
  }
  // Lattice mast with floodlights that look at a place. Whether they burn: Speedway::lights().
  void ovalMast(vec2 p, float h, vec2 to, int lamps, bool fine) {
    const float y = gTown.lift(p.x, p.y), r = h > 12 ? .28f : .10f;
    MB m = mb();
    m.X = mAt({p.x, y, p.y}, atan2f(to.y - p.y, to.x - p.x));
    m.st = S(0xb4b0a6, M_STONE, .9f, 0, .5f);
    m.cyl({0, -.6f, 0}, {0, .5f, 0}, r + .28f, r + .24f, 10);
    m.st = S(0x7c8486, M_METAL, .5f, 0, .3f);
    if (h > 12) {
      vec3 f[3];
      for (int k = 0; k < 3; k++) f[k] = {cosf(TAU * k / 3) * r, .4f, sinf(TAU * k / 3) * r}, m.cyl(f[k], f[k] + vec3{0, h - .4f, 0}, .035f, .03f, fine ? 6 : 3, false);
      if (fine)
        for (int i = 0; i < (int)(h / .8f) - 1; i++)
          for (int k = 0; k < 3; k++) m.cyl(f[(k + i) % 3] + vec3{0, i * .8f, 0}, f[(k + i + 1) % 3] + vec3{0, i * .8f + .8f, 0}, .014f, .014f, 3, false);
    } else
      m.cyl({0, .4f, 0}, {0, h, 0}, r, r * .7f, fine ? 10 : 5);
    m.box({.12f, h - .1f, 0}, {.05f, .05f, lamps * .36f});
    m.box({.12f, h - 1.0f, 0}, {.05f, .05f, lamps * .36f});
    for (int i = 0; i < lamps * 2; i++) {
      const float z = (i % lamps - (lamps - 1) * .5f) * .72f, yy = h - .1f - i / lamps * .9f;
      m.st = S(0x55595c, M_METAL, .5f, 0, .3f);
      m.cyl({.18f, yy, z}, {.45f, yy - .16f, z}, .12f, .26f, fine ? 10 : 5);
    }
    if (fine) solid(SOL_CYL, {p.x, 0, p.y}, {r + .1f, 0, r + .1f}, 0, y - 1, y + h, y + h, SF_METAL);
  }
  void townOval(const TownTile &t, bool fine) {
    const Oval &O = gTown.oval;
    if (!O.on || t.x0 >= O.x1 || t.z0 >= O.z1 || t.x0 + Town::T <= O.x0 || t.z0 + Town::T <= O.z0) return;
    const auto here = [&](vec2 p) { return p.x >= t.x0 && p.y >= t.z0 && p.x < t.x0 + Town::T && p.y < t.z0 + Town::T; };
    const Mark from = mark();
    MB m = mb();
    const auto strip = [&](float s0, float s1, float a, float b, float y, float step = 4) {  // along the line of the cars, from a to b to the left of it
      const int n = std::max(1, (int)ceilf((s1 - s0) / step));
      for (int i = 0; i < n; i++) {
        const float u = lerp(s0, s1, (float)i / n), v = lerp(s0, s1, (i + 1.f) / n);
        const vec2 p = O.place(u, a), q = O.place(v, a), r = O.place(v, b), w = O.place(u, b);
        if (here((p + r) * .5f)) m.quad({p.x, y, p.y}, {q.x, y, q.y}, {r.x, y, r.y}, {w.x, y, w.y});
      }
    };
    m.st = S(0xe8e6de, M_PAINT, .7f, 0, .4f);
    if (fine || !farView) {
      const auto low = [&](float off, float s0, float s1, float w, bool dash) {  // beside the inner edge of the racing track
        const int n = (int)((s1 - s0) / 3);
        for (int i = 0; i < n; i++) {
          if (dash && i % 3 == 2) continue;
          const float u = lerp(s0, s1, (float)i / n), v = lerp(s0, s1, (i + 1.f) / n), a = O.wide(u).y - off, b = O.wide(v).y - off;
          const vec2 p = O.place(u, a), q = O.place(v, b), r = O.place(v, b + w), k = O.place(u, a + w);
          if (here((p + r) * .5f)) m.quad({p.x, .018f, p.y}, {q.x, .018f, q.y}, {r.x, .018f, r.y}, {k.x, .018f, k.y});
        }
      };
      const float R = O.round;
      low(-.6f, R * .13f, R * .87f, .12f, false);
      low(-3.4f, R * .15f, R * .42f, .12f, false);
      for (float s = 0; s < R; s += 9)  // the dashes between the lanes
        if (fine) strip(s, s + 3, -6.2f, -6.08f, .018f);
      strip(-.15f, .15f, -O.wide(0).x - 1, O.wide(0).y + 9, .02f);  // start and finish, on over the pit road
      const vec2 c = O.place(-1.9f, 0);
      vec2 d;
      O.place(0, 0, &d);
      const vec2 l{d.y, -d.x};
      if (here(c)) {  // squares of black and white before it
        const float a = O.wide(0).y - 5.2f;
        const vec2 o = O.place(.2f, a);
        m.st = S(0xffffff, M_SIGN, .8f);
        const vec4 q = tOval[10];
        const auto g = [&](float x, float y) { const vec2 r = o + d * x + l * y; return vec3{r.x, .022f, r.y}; };
        m.quadUV(g(0, 0), g(7.4f, 0), g(7.4f, 5), g(0, 5), q);
      }
      m.st = S(0xd8b22c, M_PAINT, .7f, 0, .4f);
      for (size_t k = 1; k < O.pitback[0].size(); k++) {  // places before the pits
        const vec2 a = O.pitback[0][k - 1], b = O.pitback[0][k], e = norm(b - a), u{-e.y, e.x};
        const float L = len(b - a);
        for (float s = 1; fine && s < L; s += 7.5f) {
          vec2 p = a + e * s, v = u;
          if (Oval::inside(O.island[1], p.x + v.x, p.y + v.y)) v = v * -1.f;
          if (!here(p)) continue;
          const vec2 q = p + v * .4f, r = p + v * 4.6f, w = e * .06f;
          m.quad({q.x + w.x, .018f, q.y + w.y}, {r.x + w.x, .018f, r.y + w.y}, {r.x - w.x, .018f, r.y - w.y}, {q.x - w.x, .018f, q.y - w.y});
          m.quad({q.x - w.x, .018f, q.y - w.y}, {r.x - w.x, .018f, r.y - w.y}, {r.x + w.x, .018f, r.y + w.y}, {q.x + w.x, .018f, q.y + w.y});
        }
      }
    }
    // whatever was drawn the wrong way round lies face down: turn it
    for (size_t k = from.i; k + 2 < mesh.i.size(); k += 3) {
      Vtx *v[3] = {&mesh.v[mesh.i[k]], &mesh.v[mesh.i[k + 1]], &mesh.v[mesh.i[k + 2]]};
      if (cross(v[1]->p - v[0]->p, v[2]->p - v[0]->p).y < 0) std::swap(mesh.i[k + 1], mesh.i[k + 2]);
      for (Vtx *q : v) q->n = {0, 1, 0};
    }
    drape(from);
    // -- the wall all round, white and blue as on the photographs, and what keeps wheels from flying out
    const Finish white = S(0xe2e0d8, M_STONE, .8f, 0, .35f), blue = S(0x1f3566, M_STONE, .75f, 0, .35f);
    Finish none;
    none.param = -1;
    std::vector<vec2> wall = O.wall;
    {
      float a = 0;
      for (size_t i = 0; i < wall.size(); i++) a += cross2(wall[i], wall[(i + 1) % wall.size()]);
      if (a < 0) std::reverse(wall.begin(), wall.end());  // so that its left is outside
    }
    ovalWall(t, wall, true, OVAL_WALL, OVAL_THICK, fine, 1, [&](float at, vec2 p) { return ovalGate(p) ? none : (int)(at / 9) % 3 == 1 && (p.y < 5850 || p.y > 5990) ? blue : white; });
    ovalWall(t, O.pitwall, false, .8f, OVAL_PIT, fine, 2, [&](float, vec2) { return white; });
    for (auto &q : O.pitback) ovalWall(t, q, false, .6f, .35f, fine, 0, [&](float, vec2) { return S(0xb8b4a8, M_STONE, .85f, 0, .5f); });
    const Finish steel = S(0x9aa2a4, M_METAL, .5f, 0, .3f);
    const size_t n = wall.size();
    float at = 0;
    for (size_t i = 0; i < n; i += 2) {
      const vec2 a = wall[i], b = wall[(i + 2) % n], d = norm(b - a), o{d.y, -d.x}, mid = (a + b) * .5f;
      const float L = len(b - a);
      at += L;
      if (!here(mid) || ovalGate(mid) || ovalGate(a) || ovalGate(b)) continue;
      const vec2 A = a + o * (OVAL_THICK + .12f), B = b + o * (OVAL_THICK + .12f);
      const float ya = gTown.land(a.x, a.y), yb = gTown.land(b.x, b.y), H = OVAL_FENCE;
      const vec3 in{-o.x * .75f, .55f, -o.y * .75f}, p{A.x, ya, A.y}, q{B.x, yb, B.y};
      m.X = mat4();
      m.st = S(0x8e989a, M_FENCE);
      const float y0 = OVAL_WALL - .1f, U = at;
      for (int s = 0; s < 2; s++) {  // from both sides
        const vec3 &f = s ? q : p, &g = s ? p : q;
        const vec3 up{0, H, 0}, lo{0, y0, 0};
        m.quadUV(f + lo, g + lo, g + up, f + up, {s ? U + L : U, 0, s ? U : U + L, H - y0});
        m.quadUV(f + up, g + up, g + up + in, f + up + in, {s ? U + L : U, H - y0, s ? U : U + L, H - y0 + .93f});
      }
      m.st = steel;
      m.cyl(p + vec3{0, -.8f, 0}, p + vec3{0, H, 0}, .05f, .05f, fine ? 7 : 3, false);
      m.cyl(p + vec3{0, H, 0}, p + vec3{0, H, 0} + in, .045f, .045f, fine ? 6 : 3, false);
      if (fine) {
        for (float y : {1.5f, 2.6f, H}) m.cyl(p + vec3{0, y, 0}, q + vec3{0, y, 0}, .012f, .012f, 3, false);
        const float y = (ya + yb) * .5f;
        const vec2 c = (A + B) * .5f;
        solid(SOL_BOX, {c.x, 0, c.y}, {L * .5f + .05f, 0, .05f}, atan2f(d.y, d.x), y + .5f, y + H, y + H, SF_METAL, true), sol.back().rim = 1;
      }
      // boards behind the fence, all but where the stands look out
      if ((i / 2) % 2 || mid.x > -13655) continue;
      const vec2 c0 = a + o * 1.9f, c1 = wall[(i + 3) % n] + o * 1.9f;
      const float y = std::min(gTown.land(c0.x, c0.y), gTown.land(c1.x, c1.y));
      const float top = std::max(ya, yb) + 4.1f;
      m.st = S(0x5c4a38, M_WOOD, .9f);
      for (float u : {.12f, .5f, .88f}) {
        const vec2 e = lerp(c0, c1, u) + o * .16f;
        m.bbox({e.x - .07f, y - .5f, e.y - .07f}, {e.x + .07f, top, e.y + .07f}, 4);
      }
      const vec3 P{c0.x, top - 2.6f, c0.y}, Q{c1.x, top - 2.6f, c1.y}, up{0, 2.6f, 0}, bk{o.x * .08f, 0, o.y * .08f};
      m.st = S(0x7a7264, M_WOOD, .9f);
      m.quad(Q + bk, P + bk, P + bk + up, Q + bk + up);
      m.st = S(0xffffff, M_SIGN, .8f);
      const int k = (int)((i / 4) * 5 % OVAL_BOARDS);
      m.quadUV(P, Q, Q + up, P + up, tOval[k]);
    }
    // -- the stand of the starter at the line
    {
      const vec2 l = O.place(0, 0), w = O.place(0, -O.wide(0).x - 1.4f), d = norm(w - l), c = w + d * (OVAL_THICK + 1.0f);
      if (here(c)) {
        const float y = gTown.land(w.x, w.y);
        const mat4 X = mAt({c.x, y, c.y}, atan2f(-d.y, -d.x));
        const Finish deck = S(0x8a8e90, M_METAL, .6f, 0, .3f), red = S(0xb02a24, M_PLAIN, .6f);
        for (float a : {-.8f, .8f})
          for (float b : {-1.3f, 1.3f}) lump(X, {a - .05f, -.6f, b - .05f}, {a + .05f, 2.5f, b + .05f}, deck);
        lump(X, {-.95f, 2.4f, -1.5f}, {1.5f, 2.5f, 1.5f}, deck, 0);
        for (float b : {-1.47f, 1.47f}) lump(X, {-.95f, 3.45f, b - .03f}, {1.5f, 3.52f, b + .03f}, red, 0);
        lump(X, {1.44f, 3.45f, -1.5f}, {1.5f, 3.52f, 1.5f}, red, 0);
        lump(X, {1.46f, 2.5f, -1.5f}, {1.49f, 3.45f, 1.5f}, S(0xe8e6de, M_PLAIN, .7f), 0);
        if (fine) {
          const float yaw = atan2f(-d.y, -d.x);
          const vec3 k = xform(X, {.27f, 0, 0});
          solid(SOL_BOX, {k.x, 0, k.z}, {1.22f, 0, 1.5f}, yaw, y + 2.3f, y + 2.5f, y + 2.5f, SF_METAL);
        }
      }
    }
    // -- benches up the hill
    {
      const OvalStand s = ovalSeats();
      const Finish tread = S(0x8f959a, M_METAL, .55f, 0, .35f), seat = S(0xb7c2cc, M_METAL, .5f, 0, .3f), blueSeat = S(0x2a55a0, M_PLAIN, .6f);
      for (int r = 0; r < s.rows; r++) {
        const float t0 = (float)r / s.rows, t1 = (r + 1.f) / s.rows, y = lerp(s.y0, s.y1, (float)r / (s.rows - 1));
        const vec2 a = lerp(s.a0, s.b0, t0), b = lerp(s.a1, s.b1, t0), c = lerp(s.a1, s.b1, t1), d = lerp(s.a0, s.b0, t1), md = (a + c) * .5f;
        if (!here(md)) continue;
        const vec2 back = norm(d - a);
        m.st = tread;
        const auto at3 = [](vec2 p, float y) { return vec3{p.x, y, p.y}; };
        m.quad(at3(b, y), at3(a, y), at3(d, y), at3(c, y));
        const float rise = (s.y1 - s.y0) / (s.rows - 1);
        m.quad(at3(a, y - rise - .04f), at3(b, y - rise - .04f), at3(b, y), at3(a, y)), m.quad(at3(b, y - rise - .04f), at3(a, y - rise - .04f), at3(a, y), at3(b, y));
        const int parts = fine ? 30 : 4;
        for (int k = 0; k < parts; k++) {
          const float u0 = (float)k / parts, u1 = (k + 1.f) / parts;
          if (fine && ovalAisle((u0 + u1) * .5f)) continue;
          const vec2 p = lerp(a, b, u0) + back * .34f, q = lerp(a, b, u1) + back * .34f, w = back * .26f;
          m.st = r < 4 ? blueSeat : seat;
          m.quad(at3(q, y + .42f), at3(p, y + .42f), at3(p + w, y + .42f), at3(q + w, y + .42f));
          m.quad(at3(p, y + .37f), at3(q, y + .37f), at3(q, y + .42f), at3(p, y + .42f)), m.quad(at3(q, y + .37f), at3(p, y + .37f), at3(p, y + .42f), at3(q, y + .42f));
        }
        if (fine) solidPoly({a, b, c, d}, y - 3, y, SF_METAL);
      }
      for (vec2 e : {s.a0, s.a1})  // rails at the sides
        if (here(e)) {
          const vec2 g = e.y < 5890 ? s.b0 : s.b1;
          m.st = steel;
          const vec3 p{e.x, s.y0 + 1, e.y}, q{g.x, s.y1 + 1, g.y};
          m.cyl(p, q, .03f, .03f, 6, false), m.cyl(p + vec3{0, -.45f, 0}, q + vec3{0, -.45f, 0}, .022f, .022f, 5, false);
          for (int k = 0; k <= 8; k++) m.cyl(lerp(p, q, k / 8.f) + vec3{0, -1.1f, 0}, lerp(p, q, k / 8.f), .025f, .025f, 5, false);
        }
      const vec2 e[2][4] = {{ovalStand(282, 105), ovalStand(320, 95), ovalStand(368, 280), ovalStand(330, 292)}, {ovalStand(293, 324), ovalStand(340, 315), ovalStand(352, 390), ovalStand(303, 399)}};
      for (int k = 0; k < 2; k++) {  // terrace of bare concrete to the north, and the tables between the two
        const int rows = k ? 6 : 8;
        const float y0 = gTown.land(e[k][0].x, e[k][0].y) + .15f, y1 = gTown.land((e[k][1].x + e[k][2].x) * .5f, (e[k][1].y + e[k][2].y) * .5f) + .25f;
        for (int r = 0; r < rows; r++) {
          const float t0 = (float)r / rows, t1 = (r + 1.f) / rows, y = lerp(y0, y1, (float)r / (rows - 1));
          const vec2 a = lerp(e[k][0], e[k][1], t0), b = lerp(e[k][3], e[k][2], t0), c = lerp(e[k][3], e[k][2], t1), d = lerp(e[k][0], e[k][1], t1);
          if (!here((a + c) * .5f)) continue;
          m.st = S(0xaaa69a, M_STONE, .9f, 0, .5f);
          m.quad({b.x, y, b.y}, {a.x, y, a.y}, {d.x, y, d.y}, {c.x, y, c.y});
          m.quad({a.x, y - 1.2f, a.y}, {b.x, y - 1.2f, b.y}, {b.x, y, b.y}, {a.x, y, a.y});
          if (fine) solidPoly({a, b, c, d}, y - 3, y, SF_CONCRETE);
          if (k && fine)
            for (int j = 0; j < 6; j++) {
              const vec2 p = lerp(lerp(a, d, .5f), lerp(b, c, .5f), (j + .5f) / 6);
              m.st = j & 1 ? S(0xf0f0ec, M_PLAIN, .6f) : S(0x3a78c0, M_PLAIN, .6f);
              m.cyl({p.x, y + .70f, p.y}, {p.x, y + .74f, p.y}, .42f, .42f, 12), m.cyl({p.x, y, p.y}, {p.x, y + .7f, p.y}, .04f, .04f, 5, false);
            }
        }
      }
    }
    // -- the name along the roof of race control
    {
      const vec2 a = ovalStand(415, 552), b = ovalStand(415, 602);
      if (here(a)) {
        const vec2 mid = ovalStand(450, 575);
        const float y = gTown.lift(mid.x, mid.y) + 3.4f;
        m.X = mat4();
        m.st = S(0xffffff, M_SIGN, .7f, .25f);
        m.quadUV({a.x - .3f, y, a.y}, {b.x - .3f, y, b.y}, {b.x - .3f, y + 1.35f, b.y}, {a.x - .3f, y + 1.35f, a.y}, tOval[9]);
      }
    }
    // -- lamps
    for (auto &p : O.poleIn)
      if (here(p)) ovalMast(p, 17, O.place(O.along(p), -4), 3, fine);
    for (auto &p : O.poleOut)
      if (here(p)) ovalMast(p, 13.5f, O.place(O.along(p), 0), 2, fine);
    for (auto &p : O.poleLot)
      if (here(p)) ovalMast(p, 9, p + vec2{8, 6}, 1, fine);
  }
