// Part of struct Kit, included by world_kit.h.
  // ---- places Londoners remember: what is left of them, or stands again where nothing of today is in the way. The sources of each, and what is a guess, are in
  //      llm-wiki/remembered-places.md. No marker on the map for any of them. What people nearby say, and the party in the pit, are in remember.h ----
  struct Past {
    const char *name;
    float x, z, r;                 // who is on foot within r reads the line, once each time he comes
    const char *line;              // may be null
    std::vector<const char *> say; // what people on the pavement within 90 m say now and then
  };
  static const std::vector<Past> &pasts() {
    static const std::vector<Past> all = {
        {"field", -766, -3.6f, 7, "Home plate. They have played ball on this ground since May of 1877.", {"Oldest ball ground in the world still in use, that one.", "My grandfather still called it Tecumseh Park.", "The river has been over second base more than once."}},
    };
    return all;
  }
  static const Past *pastNear(vec2 p, float r) {  // whose neighbours have something to tell
    if (!gTown.on || gTown.file != "london-on") return nullptr;
    for (auto &q : pasts())
      if (!q.say.empty() && len(p - vec2{q.x, q.z}) < r) return &q;
    return nullptr;
  }
  inline static vec4 tPast[3];
  static void paintPast() {  // while the atlas is being painted
    if (!gTown.on || gTown.file != "london-on") return;
  }
  // A wall seen from outside from a to b (left to right), x along it, y from the ground at its middle.
  MB pastWall(vec2 a, vec2 b, float y = 0) {
    const vec2 d = norm(b - a);
    return facade({a.x, CURB + y, a.y}, {d.x, 0, d.y}, {-d.y, 0, d.x});
  }
  // ---- the ball ground by the river. Read off the city's aerial photograph of 2026; the bases by the rules of the game ----
  void pastField() {
    static const vec2 H{-768.1f, -3.6f};
    const float ax = 10.9f * PI / 180;
    const vec2 c{cosf(ax), sinf(ax)}, u = norm(c - vec2{-c.y, c.x}), v = norm(c + vec2{-c.y, c.x});  // home plate, and the two foul lines
    const Mark from = mark();
    MB m = mb();
    const auto at = [&](float a, float b, float y) { const vec2 q = H + u * a + v * b; return vec3{q.x, CURB + y, q.y}; };
    const auto quad = [&](vec3 a, vec3 b, vec3 d, vec3 e) { dot(cross(b - a, d - a), vec3{0, 1, 0}) > 0 ? m.quad(a, b, d, e) : m.quad(e, d, b, a); };
    const auto rect = [&](float a0, float b0, float a1, float b1, float y) { quad(at(a0, b0, y), at(a1, b0, y), at(a1, b1, y), at(a0, b1, y)); };
    const auto round = [&](float a, float b, float r, float y, float rise, float r1) {
      for (int i = 0; i < 20; i++) {
        const float f = TAU * i / 20, g = TAU * (i + 1) / 20;
        quad(at(a + r * cosf(f), b + r * sinf(f), y), at(a + r * cosf(g), b + r * sinf(g), y), at(a + r1 * cosf(g), b + r1 * sinf(g), y + rise), at(a + r1 * cosf(f), b + r1 * sinf(f), y + rise));
      }
    };
    const Finish dirt = S(0x86553c, M_PLAIN, .95f), white = S(0xeeece4, M_PLAIN, .8f);
    m.st = dirt;
    static const vec2 rim[] = {{-781.4f, 4}, {-778.8f, 10.2f}, {-713.9f, 74.7f}, {-711.2f, 73.8f}, {-695.4f, 63.3f}, {-678.7f, 49.8f}, {-663.8f, 35}, {-654.6f, 22.9f}, {-652.4f, 16.6f}, {-652.9f, 8.9f}, {-657, -3.2f}, {-665.8f, -24.5f}, {-675.6f, -41.4f}, {-687.1f, -57.4f}, {-691.4f, -58.3f}, {-772.7f, -22.5f}, {-776.8f, -19.2f}};
    const int n = (int)(sizeof rim / sizeof *rim);
    vec2 in[sizeof rim / sizeof *rim];
    const vec2 mid{-716, 3};
    for (int i = 0; i < n; i++) {  // the warning track: 4.6 m of red dirt inside the fence
      const vec2 d = norm(rim[(i + 1) % n] - rim[(i + n - 1) % n]);
      vec2 o{-d.y, d.x};
      if (dot(o, mid - rim[i]) < 0) o = o * -1.f;
      in[i] = rim[i] + o * 4.6f;
    }
    for (int i = 0; i < n; i++) {
      const int k = (i + 1) % n;
      const auto g = [](vec2 q) { return vec3{q.x, CURB + .03f, q.y}; };
      quad(g(rim[i]), g(rim[k]), g(in[k]), g(in[i]));
    }
    // the skin: from the square of grass out to 29 m round the mound
    const float B = 27.43f, G = B - 3.2f, P = 13.04f, R = 28.96f, a0 = -asinf((P + 2.5f) / R), a1 = PI / 2 - a0;
    const auto inner = [&](float a) { const float s = cosf(a), t = sinf(a), k = (G - P) / std::max(s, t); return vec2{P + s * k, P + t * k}; };
    for (int i = 0; i < 28; i++) {
      const float f = lerp(a0, a1, i / 28.f), g = lerp(a0, a1, (i + 1) / 28.f);
      const vec2 p = inner(f), q = inner(g);
      quad(at(p.x, p.y, .03f), at(P + R * cosf(f), P + R * sinf(f), .03f), at(P + R * cosf(g), P + R * sinf(g), .03f), at(q.x, q.y, .03f));
    }
    const vec2 e = inner(a0);
    rect(G, -2.5f, e.x + .01f, e.y, .03f);
    quad(at(e.x, e.y, .03f), at(e.x, -2.5f, .03f), at(P + R * cosf(a0), -2.5f, .03f), at(P + R * cosf(a0), -2.49f, .03f));
    quad(at(e.y, e.x, .03f), at(-2.5f, e.x, .03f), at(-2.5f, P + R * cosf(a0), .03f), at(-2.49f, P + R * cosf(a0), .03f));
    rect(2, -.95f, G + .1f, .95f, .031f), rect(-.95f, 2, .95f, G + .1f, .031f);
    round(0, 0, 3.96f, .032f, 0, 0);
    round(P, P, 2.74f, .032f, .22f, .5f), round(P, P, .5f, .252f, 0, 0);
    m.st = white;
    rect(3, -.05f, 98, .05f, .045f), rect(-.05f, 3, .05f, 98, .045f);
    for (float s : {-1.f, 1.f})  // where the batters stand
      for (int i = 0; i < 4; i++) {
        const vec2 o{s * .75f, -s * .75f}, l = norm(vec2{1, 1}), w = norm(vec2{1, -1}) * s;
        const auto p = [&](float a, float b) { const vec2 q = o + l * a + w * b; return at(q.x, q.y, .046f); };
        i == 0 ? quad(p(-.9f, 0), p(.9f, 0), p(.9f, .07f), p(-.9f, .07f)) : i == 1 ? quad(p(-.9f, 1.15f), p(.9f, 1.15f), p(.9f, 1.22f), p(-.9f, 1.22f)) : quad(p(i == 2 ? .83f : -.9f, 0), p(i == 2 ? .9f : -.83f, 0), p(i == 2 ? .9f : -.83f, 1.2f), p(i == 2 ? .83f : -.9f, 1.2f));
      }
    quad(at(0, 0, .05f), at(.3f, 0, .05f), at(.3f, .3f, .05f), at(0, .3f, .05f));
    rect(P - .2f, P - .2f, P + .2f, P + .2f, .26f);
    drape(from);
    for (vec2 q : {vec2{B - .19f, .19f}, vec2{B, B}, vec2{.19f, B - .19f}}) {
      const Mark b = mark();
      const vec3 o = at(q.x, q.y, 0);
      const mat4 X = mAt(o, atan2f(u.y, u.x));
      lump(X, {-.19f, 0, -.19f}, {.19f, .09f, .19f}, white);
      raise(b, gTown.lift(o.x, o.z));
    }
    {  // the scoreboard: 40 feet by 19, since 1989
      const Mark b = mark();
      const vec2 o{-669.5f, 46.8f}, f = norm(H - o);
      const mat4 X = mAt({o.x, CURB, o.y}, atan2f(f.y, f.x));
      const float w = 6.1f, y0 = 2.6f, y1 = 8.4f;
      for (float z : {-4.6f, 0.f, 4.6f}) lump(X, {-.35f, -.5f, z - .14f}, {-.07f, y1, z + .14f}, S(0x5e6664, M_METAL, .5f, 0, .4f)), lumpSolid(X, {-.35f, 0, z - .14f}, {-.07f, y1, z + .14f}, SF_METAL);
      lump(X, {-.07f, y0, -w}, {.16f, y1, w}, S(0x1d4033, M_PLAIN, .6f), 0);
      lumpSolid(X, {-.35f, y0, -w}, {.16f, y1, w}, SF_METAL);
      MB s = on(X, {.16f, 0, w}, {1, 0, 0});
      shopName(s, "LONDON", 2, 2.2f, y0 + 2.7f, .03f, 3.2f, .75f, 0xf0eee2, .02f);
      shopName(s, "VISITORS", 2, 2.2f, y0 + 3.9f, .03f, 3.2f, .75f, 0xf0eee2, .02f);
      shopName(s, "BALL ON THIS GROUND SINCE 1877", 1, w, y1 - .55f, .03f, 11, .6f, 0xe8c860, .02f, false);
      shopName(s, "BALL     STRIKE     OUT", 2, w, y0 + 1.05f, .03f, 8, .5f, 0xf0eee2, .02f, false);
      s.st = S(0x0c0f0e, M_PLAIN, .4f);
      for (int j = 0; j < 2; j++)
        for (int i = 0; i < 10; i++) flatWall(s, 4.2f + i * .76f, 4.82f + i * .76f, y0 + 2.3f + j * 1.2f, y0 + 3.1f + j * 1.2f, .02f);
      raise(b, gTown.lift(o.x, o.y));
    }
    for (vec2 q : {vec2{-779, -46}, vec2{-743, -65.5f}, vec2{-660, 34.5f}, vec2{-693.5f, 66}}) {  // the lights
      const Mark b = mark();
      const vec2 f = norm(vec2{-735, 2} - q);
      const mat4 X = mAt({q.x, CURB, q.y}, atan2f(f.y, f.x));
      MB t = mb();
      t.X = X;
      t.st = S(0x9ca2a2, M_METAL, .5f, 0, .4f);
      t.cyl({0, -.5f, 0}, {0, 25, 0}, .3f, .16f, 9, false);
      for (int i = 0; i < 3; i++) {
        t.st = S(0x6c7272, M_METAL, .5f, 0, .4f);
        t.bbox({-.06f, 23.2f + i * .95f, -1.9f}, {.06f, 23.32f + i * .95f, 1.9f});
        for (int k = 0; k < 4; k++) {
          t.st = S(0x3a3e40, M_METAL, .5f, 0, .3f), t.bbox({.06f, 23.1f + i * .95f, -1.75f + k * 1.02f}, {.36f, 23.7f + i * .95f, -1.2f + k * 1.02f});
          t.st = S(0xdfe4e4, M_METAL, .12f, 0, .3f), t.bbox({.36f, 23.14f + i * .95f, -1.71f + k * 1.02f}, {.37f, 23.66f + i * .95f, -1.24f + k * 1.02f});
        }
      }
      solid(SOL_CYL, {q.x, 0, q.y}, {.3f, 0, .3f}, 0, CURB, CURB + 25, CURB + 25, SF_METAL);
      raise(b, gTown.lift(q.x, q.y));
    }
  }
  void townPast(const TownTile &t, bool fine) {
    if (!fine || gTown.file != "london-on") return;
    const auto in = [&](float x, float z) { return x >= t.x0 && z >= t.z0 && x < t.x0 + Town::T && z < t.z0 + Town::T; };
    if (in(-720, 5)) pastField();
  }
