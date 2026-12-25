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
        {"mustang", 11779, 5341, 11, "TWO SCREENS. OPEN AT DUSK. Tune your radio, keep your parking lights on.", {}},
        {"gum", 1462, -649, 8, "Up under the roof, nearly gone: FOREST CITY GUM CO. A card in every pack.", {"They made gum and hockey cards in there. The whole street smelled of it.", "Those apartments? Bubble gum factory, 1928."}},
        {"games", 162, -198, 10, "The paint is nearly gone. A pyramid, an eye, and the word GAMES.", {"There was an arcade right here. Forty games and a pharaoh.", "I left a whole paper route's worth of quarters around here."}},
        {"biscuits", 3235, -1300, 5, "Four bolts and a clean rectangle. There was a plaque here once.", {"White as sugar when it opened, 1914. The sunshine palace, they called it.", "You could tell which cookie it was by the wind.", "A gym, a library and tennis courts. For a biscuit factory!"}},
        {"gardens", 3664, 7160, 22, "Where letters used to hang the wall has kept its colour: LONDON GARDENS.", {"February of '68. A man in black asked her to marry him, right on that stage.", "The Stones played fifteen minutes here before the police pulled the plug.", "Bicycles go round in there now. It used to be the Knights."}},
        {"wonderland", -3703, 1943, 5, "WONDERLAND GARDENS, 1935 to 2003. Dancing under the stars, by the river.", {"We danced here every Saturday. Under the stars, before they built the roof.", "Big bands in the forties, long hair in the sixties. Same dance floor.", "They had a television on an island. People came just to look at it."}},
        {"periscope", 200.5f, 71.8f, 4, "Behind the glass hangs the lower end of a submarine's periscope. The upper end looks out over the roofs.", {"Look up. No, higher. That's a periscope.", "You could get a tent, a trumpet and a trench coat in one shop."}},
        {"office", 261, 172, 6, "Layers of old posters. Every band you ever loved played here before you had heard of them.", {"Best bands I ever saw were in there. You could touch the drummer.", "It was a railway hotel once. The trains still shake the glasses.", "Dark since 2020. I still walk by, just in case."}},
        {"coaches", -85, 352, 8, nullptr, {"I met my wife at this bus station. She was leaving.", "The big grey dog doesn't stop here anymore. Others do.", "Is this the line for Toronto?"}},
        {"slice", -56, -300, 8, nullptr, {"You eat it out of the paper, standing up. That's the rule.", "Two in the morning, this whole block smelled of pizza."}},
        {"jeans", -100, -702, 9, nullptr, {"Before they brewed beer in there it was all cowboy boots and dollar nights.", "I lost a shoe on that dance floor in '96."}},
        {"fish", 1176, -4186, 16, nullptr, {"Same family since '72. Ask for extra crunchies.", "Friday night? You'll be in line behind half of Kipps Lane."}},
        {"cereal", 2990, -1130, 5, nullptr, {"They made breakfast for half the country in there, till 2014.", "Toasted corn on the west wind. That's how you knew it was Monday."}},
        {"pit", -5268, 3996, 9, "A ring of black stones. Somebody brought logs to sit on.", {}},
    };
    return all;
  }
  static const Past *pastNear(vec2 p, float r) {  // whose neighbours have something to tell
    if (!gTown.on || gTown.file != "london-on") return nullptr;
    for (auto &q : pasts())
      if (!q.say.empty() && len(p - vec2{q.x, q.z}) < r) return &q;
    return nullptr;
  }
  // The bush party: autumn, late, a weekend, dry.
  static constexpr float PIT_X = -5268, PIT_Z = 3996;
  static constexpr int E_BONFIRE = 7;
  static bool pitParty() {
    if (!gTown.on || gTown.file != "london-on" || gEnv.season != Env::AUTUMN || gEnv.rain > .15f) return false;
    const int w = Env::weekday(gEnv.day);
    return (gEnv.hour >= 21 && (w == 5 || w == 6)) || (gEnv.hour < 2 && (w == 6 || w == 0));
  }
  static bool clubNight() {  // Saturdays, when old London is back: a bass through the wall at York and Clarence, and nobody to be seen
    if (gTown.file != "london-on") return false;
    const int w = Env::weekday(gEnv.day);
    return (w == 6 && gEnv.hour >= 21) || (w == 0 && gEnv.hour < 2);
  }
  inline static vec4 tPast[3];
  static void paintPast() {  // while the atlas is being painted
    if (!gTown.on || gTown.file != "london-on") return;
    tPast[0] = gAtlas.add(1400, 80, [](Paint &p) {
      p.text("FOREST CITY GUM CO.   A CARD IN EVERY PACK", F_ROCK, 84, 700, 40, 0x7c5a38, 1380);
      weather(p, 260, 14, 41, .30f);
    });
    tPast[1] = gAtlas.add(800, 560, [](Paint &p) {
      p.all(0x8c806c);
      p.poly(0xa88c52, {{250, 250}, {550, 250}, {400, 500}});
      p.poly(0x7a6848, {{400, 500}, {550, 250}, {460, 250}});
      p.disc(0xc6bda6, 400, 350, 56, 26);
      p.disc(0x3c4a52, 400, 350, 20);
      p.text("GAMES", F_FUTURA, 180, 400, 150, 0x4c4238, 740);
      p.text("OVER 40  *  POOL TABLES", F_COND, 56, 400, 42, 0x5a5044, 720);
      weather(p, 60, 84, 43, .16f);
    });
    tPast[2] = gAtlas.add(1200, 150, [](Paint &p) { p.text("LONDON GARDENS", F_HELV, 150, 600, 75, 0xa29f97, 1180); });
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
  // ---- the drive-in on Wilton Grove Road: the sign after photographs of 2018, the ground behind it from memory of what such places are like ----
  void pastDriveSign() {
    const vec2 o{11779, 5343};
    const Mark from = mark();
    const mat4 X = mAt({o.x, CURB, o.y}, -7 * PI / 180);  // x along the road: seen by who comes from either side
    const float y0 = 1.5f, y1 = 8.3f;
    MB t = mb();
    t.X = X;
    t.st = S(0x4a4f52, M_METAL, .5f, 0, .4f);
    t.cyl({0, -.5f, -.35f}, {0, 7.5f, -.35f}, .13f, .13f, 10, false), t.cyl({0, -.5f, 1.2f}, {0, 7, 1.2f}, .1f, .1f, 8, false);
    static const unsigned pane[] = {0x7a3a8c, 0x2a6ab0, 0xc83a34, 0xd8942a, 0x2f8a58, 0x2a6ab0, 0xb03a5c};
    for (float s : {-1.f, 1.f}) {
      MB m = on(X, {s * .2f, 0, 0}, {s, 0, 0});
      // x of the wall runs the other way on the far side, the whole sign is the same from both but for the letters
      const auto X_ = [&](float z) { return -s * z; };
      const auto box = [&](float z0, float z1, float a, float b, Finish f, float d = .02f) { m.st = f; flatWall(m, std::min(X_(z0), X_(z1)), std::max(X_(z0), X_(z1)), a, b, d); };
      m.st = S(0x2a62c8, M_PLAIN, .4f, .32f);  // the blue pylon, wider at the top
      const float w0 = .32f, w1 = .62f;
      m.quad({X_(-.35f) - w0, y0, .02f}, {X_(-.35f) + w0, y0, .02f}, {X_(-.35f) + w1, y1, .02f}, {X_(-.35f) - w1, y1, .02f});
      const char *word = "MUSTANG";
      for (int i = 0; i < 7; i++) {
        const float y = y1 - .55f - i * .92f, w = lerp(w1, w0, (y1 - y) / (y1 - y0)) - .09f;
        m.st = S(pane[i], M_PLAIN, .5f, .10f);
        flatWall(m, X_(-.35f) - w, X_(-.35f) + w, y - .42f, y + .42f, .035f);
        const char c[2] = {word[i], 0};
        shopName(m, c, 1, X_(-.35f), y, .06f, w * 1.7f, .62f, 0xfff0a8, .42f);
      }
      box(-1.42f, -1.24f, y0 + .4f, y1 - .2f, S(0xd02a34, M_PLAIN, .4f, .3f), .03f);  // the red edge with its rungs of light
      for (int i = 0; i < 14; i++) box(-1.85f, -1.2f, y0 + .7f + i * .44f, y0 + .76f + i * .44f, S(0xf4e8dc, M_PLAIN, .4f, .34f), .045f);
      box(.42f, 3.1f, 2.5f, 6.6f, S(0xa8222a, M_PLAIN, .5f, .05f), .02f);  // the board, white in a red frame of bulbs
      box(.62f, 2.9f, 2.7f, 6.4f, S(0xf6f4ea, M_PLAIN, .5f, .28f), .035f);
      m.st = S(0xffe6b0, M_GLOW, .5f, .32f);
      for (int i = 0; i < 10; i++)
        for (float z : {.52f, 3.f}) m.box({X_(z), 2.75f + i * .4f, .05f}, {.035f, .035f, .02f}, 0);
      for (int i = 0; i < 6; i++)
        for (float y : {2.6f, 6.5f}) m.box({X_(.77f + i * .4f), y, .05f}, {.035f, .035f, .02f}, 0);
      static const char *row[] = {"SCREEN 1", "NIGHT OF THE GEESE", "SCREEN 2", "ROAD TO LUCAN", "OPEN AT DUSK"};
      for (int i = 0; i < 5; i++) shopName(m, row[i], 2, X_(1.76f), 6.02f - i * .72f, .055f, 2.1f, i & 1 ? .4f : .32f, 0x1c1c20, .02f, false);
      // a horse's head over the board: flat shapes, lit
      const auto part = [&](unsigned c, std::vector<vec2> p, float d) {
        m.st = S(c, M_PLAIN, .5f, .16f);
        for (vec2 &q : p) q = {X_(q.x), q.y};
        for (size_t i = 1; i + 1 < p.size(); i++) s < 0 ? m.quad({p[0].x, p[0].y, d}, {p[i].x, p[i].y, d}, {p[i + 1].x, p[i + 1].y, d}, {p[i + 1].x, p[i + 1].y, d}) : m.quad({p[i + 1].x, p[i + 1].y, d}, {p[i].x, p[i].y, d}, {p[0].x, p[0].y, d}, {p[0].x, p[0].y, d});
      };
      part(0xc8641c, {{1.0f, 6.6f}, {2.2f, 6.6f}, {2.15f, 7.3f}, {1.75f, 8.1f}, {1.3f, 7.9f}, {1.0f, 7.2f}}, .03f);
      part(0xc8641c, {{1.75f, 8.1f}, {2.1f, 7.35f}, {2.85f, 7.05f}, {3.0f, 7.3f}, {2.5f, 7.95f}, {2.05f, 8.3f}}, .031f);
      part(0xe8b838, {{.75f, 6.6f}, {1.1f, 6.6f}, {1.35f, 7.6f}, {1.85f, 8.35f}, {1.25f, 8.15f}, {.85f, 7.5f}}, .04f);
      part(0xc8641c, {{1.7f, 8.2f}, {1.95f, 8.25f}, {1.8f, 8.65f}}, .042f);
      part(0x1c1c20, {{2.2f, 7.85f}, {2.3f, 7.78f}, {2.36f, 7.88f}, {2.26f, 7.94f}}, .045f);
    }
    t.st = S(0x24303c, M_METAL, .5f, 0, .3f);
    t.bbox({-.2f, y0, -.67f}, {.2f, y1, -.03f}), t.bbox({-.2f, 2.5f, .42f}, {.2f, 6.6f, 3.1f}), t.bbox({-.12f, y0 + .4f, -1.42f}, {.12f, y1 - .2f, -1.24f});
    t.bbox({-.2f, 6.6f, 1.0f}, {.2f, 7.5f, 2.1f}), t.bbox({-.06f, y1 - 1, -1.3f}, {.06f, y1 - .9f, -.6f}), t.bbox({-.06f, y0 + 1, -1.3f}, {.06f, y0 + 1.1f, -.6f});
    lumpSolid(X, {-.2f, 0, -.48f}, {.2f, y1, -.2f}, SF_METAL), lumpSolid(X, {-.12f, 0, 1.08f}, {.12f, 6.6f, 1.32f}, SF_METAL), lumpSolid(X, {-.2f, 2.5f, -.67f}, {.2f, 6.6f, 3.1f}, SF_METAL);
    raise(from, gTown.lift(o.x, o.y));
    lights.push_back({{o.x, CURB + 4.5f + gTown.lift(o.x, o.y), o.y}, vec3{1, .82f, .62f} * 2.2f, 15, {0, 0, 0}, 0});
  }
  void pastScreen(vec2 o, float face, float w, float h, const char *a, const char *b, bool name) {  // white side towards face, a compass bearing
    const Mark from = mark();
    const mat4 X = mAt({o.x, CURB, o.y}, (face - 90) * PI / 180);
    const float y0 = 3.4f;
    lump(X, {-.12f, y0, -w * .5f}, {.12f, y0 + h, w * .5f}, S(0x8c9294, M_CORRUGATE, .6f), 0);
    for (int i = 0; i < 6; i++) {
      const float z = lerp(-w * .5f + .4f, w * .5f - .4f, i / 5.f);
      lump(X, {-.42f, -.8f, z - .13f}, {-.12f, y0 + h, z + .13f}, S(0x565c5e, M_METAL, .5f, 0, .4f), 0);
      MB m = mb();
      m.X = X;
      m.st = S(0x565c5e, M_METAL, .5f, 0, .4f);
      m.cyl({-4.2f, -.8f, z}, {-.4f, y0 + h * .72f, z}, .1f, .1f, 6, false);
      lumpSolid(X, {-.42f, 0, z - .13f}, {-.12f, y0 + .1f, z + .13f}, SF_METAL), lumpSolid(X, {-4.3f, 0, z - .1f}, {-3.6f, 2, z + .1f}, SF_METAL);
    }
    lumpSolid(X, {-.42f, y0, -w * .5f}, {.12f, y0 + h, w * .5f}, SF_METAL);
    MB m = on(X, {.12f, 0, w * .5f}, {1, 0, 0});
    m.st = S(0xe6e8e6, M_PLAIN, .8f);
    flatWall(m, 0, w, y0, y0 + h, .02f);
    m.st = S(0x27406c, M_PLAIN, .8f, .16f);  // what is on between two films
    flatWall(m, w * .06f, w * .94f, y0 + h * .06f, y0 + h * .94f, .04f);
    shopName(m, a, 6, w * .5f, y0 + h * .62f, .07f, w * .74f, h * .24f, 0xffe9a8, .2f, false);
    shopName(m, b, 5, w * .5f, y0 + h * .32f, .07f, w * .7f, h * .18f, 0xf2f0e6, .18f, false);
    if (name) {
      MB n = on(X, {-.12f, 0, -w * .5f}, {-1, 0, 0});
      MB q = n;  // written upwards, as on the back of the old one
      const float k = .09f, c = cosf(k), s = sinf(k);
      mat4 t;
      t.m[0] = c, t.m[1] = s, t.m[4] = -s, t.m[5] = c;
      q.X = n.X * t;
      shopName(q, "Mustang", 5, w * .5f + .8f, y0 + h * .56f - 1, .36f, w * .8f, h * .44f, 0x58e060, .5f, false);
    }
    raise(from, gTown.lift(o.x, o.y));
    lights.push_back({{o.x + sinf(face * PI / 180) * 7, CURB + 6 + gTown.lift(o.x, o.y), o.y - cosf(face * PI / 180) * 7}, vec3{.62f, .74f, 1} * 1.6f, 20, {0, 0, 0}, 0});
  }
  void pastDriveIn() {
    pastDriveSign();
    const Mark from = mark();
    MB m = mb();
    const Finish gravel = S(0x8a857a, M_ROCK, .95f, 0, .5f);
    m.st = gravel;
    const auto slab = [&](vec2 a, vec2 b, vec2 c, vec2 d) {
      const auto g = [](vec2 q) { return vec3{q.x, CURB + .035f, q.y}; };
      vec3 p[4] = {g(a), g(b), g(c), g(d)};
      dot(cross(p[1] - p[0], p[2] - p[0]), vec3{0, 1, 0}) > 0 ? m.quad(p[0], p[1], p[2], p[3]) : m.quad(p[3], p[2], p[1], p[0]);
    };
    slab({11785, 5334}, {11794, 5333}, {11799, 5480}, {11791, 5480});
    slab({11791, 5480}, {11799, 5480}, {11812, 5520}, {11806, 5528});
    slab({11806, 5514}, {11900, 5506}, {11911, 5620}, {11816, 5628});
    drape(from);
    // rows to park in, their front wheels up; a post with a hook for every two cars
    for (int r = 0; r < 6; r++) {
      const Mark b = mark();
      MB p = mb();
      p.st = gravel;
      for (int i = 0; i < 8; i++) {
        const float x = 11822 + i * 10.f + r * 1.2f, z = 5536 - i * .85f + r * 15.f;
        const vec3 a{x, CURB + .03f, z}, e{x + 9.4f, CURB + .03f, z - .8f}, n{.085f, 0, .996f}, up{0, .24f, 0};
        p.quad(a + n * 2.f, e + n * 2.f, e + up, a + up), p.quad(a + up, e + up, e - n * 1.f, a - n * 1.f);
      }
      drape(b);
      for (int i = 0; i < 8; i += 1 + (r + i) % 2) {
        const float x = 11826.7f + i * 10.f + r * 1.2f, z = 5535.6f - i * .85f + r * 15.f;
        const Mark c = mark();
        lump(mAt({x, CURB, z}), {-.04f, -.2f, -.04f}, {.04f, 1.15f, .04f}, S(0xb8bcb8, M_METAL, .5f, 0, .4f));
        solid(SOL_CYL, {x, 0, z}, {.05f, 0, .05f}, 0, CURB, CURB + 1.15f, CURB + 1.15f, SF_METAL, true);
        raise(c, gTown.lift(x, z));
      }
    }
    pastScreen({11856, 5505}, 175, 26, 11.5f, "INTERMISSION", "Let's all go for fries", true);
    pastScreen({11920, 5562}, 265, 20, 9, "NEXT FILM SOON", "Please drive out slowly", false);
    {  // where the fries come from
      const Mark b = mark();
      const vec2 o{11862, 5641};
      const mat4 X = mAt({o.x, CURB, o.y}, -95 * PI / 180);
      lump(X, {-3.6f, -.6f, -7}, {3.6f, 3.1f, 7}, S(0x9fb6c0, M_PLAIN, .7f), 0);
      lump(X, {-4.1f, 3.1f, -7.5f}, {4.7f, 3.4f, 7.5f}, S(0xc83a34, M_PLAIN, .6f), 0);
      lumpSolid(X, {-3.6f, 0, -7}, {3.6f, 3.4f, 7}, SF_BRICK);
      MB s = on(X, {3.6f, 0, 7}, {1, 0, 0});
      s.st = S(0xffe4a8, M_GLOW, .5f, .22f);
      flatWall(s, 1.2f, 6.2f, 1.15f, 2.35f, .02f), flatWall(s, 7.4f, 12.6f, 1.15f, 2.35f, .02f);
      s.st = S(0xd8d4c8, M_PLAIN, .6f);
      s.bbox({1, 1.05f, 0}, {12.8f, 1.13f, .45f}, 0);
      shopName(s, "SNACK BAR", 6, 7, 2.75f, .03f, 6, .55f, 0xc02a2a, .06f, false);
      raise(b, gTown.lift(o.x, o.y));
      lights.push_back({{o.x - .5f, CURB + 2.6f + gTown.lift(o.x, o.y), o.y - 6}, vec3{1, .8f, .5f} * 1.6f, 11, {0, 0, 0}, 0});
    }
  }
  // Bricks where windows were, and what was painted on them: a to b is the wall from left to right as one stands before it.
  void pastGhost(vec2 a, vec2 b, float x, float y, float w, float h, vec4 uv, unsigned brick) {
    const vec2 c = (a + b) * .5f;
    const Mark from = mark();
    MB m = pastWall(a, b);
    m.st = S(brick, M_BRICK, .9f, 0, .6f);
    m.bbox({x - .25f, y - .25f, -.2f}, {x + w + .25f, y + h + .25f, .16f}, 0);
    decal(m, {x, y, .175f}, {w, 0, 0}, {0, h, 0}, uv, 0, {.88f, .88f, .88f});
    raise(from, gTown.lift(c.x, c.y));
  }
  void pastFrieze() {  // over the top windows on Adelaide Street, as works had their names; the windows stay as they are
    const vec2 a{1460.1f, -667.6f}, b{1471.8f, -635.4f}, c = (a + b) * .5f;
    const Mark from = mark();
    MB m = pastWall(a, b);
    decal(m, {8.6f, 12.4f, .06f}, {17, 0, 0}, {0, .97f, 0}, tPast[0], 0, {.95f, .95f, .95f});
    raise(from, gTown.lift(c.x, c.y));
  }
  void pastPlaque() {  // the works on Dundas Street: the plaque of 1991 is missing, says the library
    const vec2 a{3228.9f, -1301.1f}, b{3241.4f, -1305.6f}, c = (a + b) * .5f;
    const Mark from = mark();
    MB m = pastWall(a, b);
    const float x = 2.2f, y = 1.35f;
    m.st = S(0xb9b4a4, M_PLAIN, .9f);
    flatWall(m, x - .5f, x + .5f, y - .4f, y + .4f, .34f);
    m.st = S(0xf2f0e6, M_PLAIN, .9f);  // cleaner than the wall round it
    flatWall(m, x - .44f, x + .44f, y - .34f, y + .34f, .345f);
    m.st = S(0x6e4630, M_METAL, .8f, 0, .3f);
    for (float u : {-.38f, .38f})
      for (float v : {-.28f, .28f}) {
        m.cyl({x + u, y + v, .33f}, {x + u, y + v, .39f}, .014f, .014f, 6);
        flatWall(m, x + u - .008f, x + u + .008f, y + v - .16f, y + v, .347f);  // rust runs down
      }
    raise(from, gTown.lift(c.x, c.y));
  }
  void pastGardens() {
    const vec2 a{3703.8f, 7182.6f}, b{3627.5f, 7148.1f}, c = (a + b) * .5f;
    const Mark from = mark();
    MB m = pastWall(a, b);
    const float L = len(b - a), w = 34;
    decal(m, {(L - w) * .5f, 7.4f, .09f}, {w, 0, 0}, {0, w * .125f, 0}, tPast[2], 0, {1, 1, 1});
    raise(from, gTown.lift(c.x, c.y));
  }
  void pastWonderland() {
    const vec2 o{-3703, 1943};
    const Mark from = mark();
    const mat4 X = mAt({o.x, CURB, o.y}, 35 * PI / 180);
    for (float z : {-.62f, .62f}) {
      lump(X, {-.05f, -.5f, z - .05f}, {.05f, 2.0f, z + .05f}, S(0x20262a, M_METAL, .5f, 0, .3f), 0);
      lumpSolid(X, {-.05f, 0, z - .05f}, {.05f, 2, z + .05f}, SF_METAL);
    }
    lump(X, {-.03f, .75f, -.57f}, {.03f, 1.9f, .57f}, S(0x1f4a3c, M_PLAIN, .5f), 0);
    lumpSolid(X, {-.04f, .75f, -.57f}, {.04f, 1.9f, .57f}, SF_METAL);
    MB m = on(X, {.03f, 0, .57f}, {1, 0, 0});
    shopName(m, "WONDERLAND GARDENS", 3, .57f, 1.77f, .012f, 1.04f, .1f, 0xf0ead8, 0, false);
    shopName(m, "1935 - 2003", 3, .57f, 1.64f, .012f, .6f, .075f, 0xe0c878, 0, false);
    m.st = S(0xd8d2c0, M_PLAIN, .6f);
    flatWall(m, .06f, .5f, 1.12f, 1.55f, .008f);
    m.st = S(0x5a5a54, M_PLAIN, .6f);  // a photograph: a low hall under trees, strings of bulbs
    flatWall(m, .08f, .48f, 1.14f, 1.3f, .01f), m.quad({.12f, 1.3f, .011f}, {.44f, 1.3f, .011f}, {.36f, 1.42f, .011f}, {.2f, 1.42f, .011f});
    m.st = S(0xe8e4d4, M_PLAIN, .6f);
    for (int i = 0; i < 9; i++) flatWall(m, .56f, 1.06f - (i % 4 == 3 ? .16f : i % 3 * .02f), 1.51f - i * .045f, 1.525f - i * .045f, .008f);
    for (int i = 0; i < 6; i++) flatWall(m, .08f, 1.04f - (i == 5 ? .4f : i % 3 * .03f), 1.04f - i * .042f, 1.055f - i * .042f, .008f);
    raise(from, gTown.lift(o.x, o.y));
  }
  // King Street: the store that sold everything had the periscope of a submarine through its roof, to look at the city with.
  void pastPeriscope() {
    const vec2 o{202.6f, 77.3f};
    const Mark from = mark();
    const mat4 X = mAt({o.x, CURB, o.y}, -110 * PI / 180);
    MB m = mb();
    m.X = X;
    m.st = S(0x707a78, M_METAL, .45f, 0, .5f);
    m.cyl({0, 10.5f, 0}, {0, 15.2f, 0}, .19f, .19f, 14, false);
    m.st = S(0x8f9896, M_METAL, .3f, 0, .7f);
    m.cyl({0, 15.2f, 0}, {0, 16.5f, 0}, .12f, .105f, 14, false), m.cyl({0, 14.9f, 0}, {0, 15.25f, 0}, .24f, .24f, 14), m.cyl({0, 16.9f, 0}, {0, 17.08f, 0}, .13f, .06f, 14);
    m.cyl({0, 16.45f, 0}, {0, 16.95f, 0}, .145f, .145f, 14);
    m.bbox({.05f, 16.5f, -.1f}, {.2f, 16.9f, .1f});
    m.st = S(0x16242c, M_METAL, .06f, 0, .9f);
    m.bbox({.2f, 16.55f, -.075f}, {.205f, 16.85f, .075f});
    m.st = S(0x5c6462, M_METAL, .5f, 0, .4f);
    for (int i = 0; i < 3; i++) m.cyl({0, 14.8f, 0}, {1.5f * cosf(i * TAU / 3 + .5f), 11.9f, 1.5f * sinf(i * TAU / 3 + .5f)}, .025f, .025f, 5, false);  // stays
    solid(SOL_CYL, {o.x, 0, o.y}, {.2f, 0, .2f}, 0, CURB + 11, CURB + 17, CURB + 17, SF_METAL, true);
    raise(from, gTown.lift(o.x, o.y));
  }
  // York and Clarence: bills pasted over bills beside the door of the old music club. The bands are made up.
  void pastOffice() {
    const vec2 a{260.6f, 180.2f}, b{254.7f, 164.1f}, c = (a + b) * .5f;
    const Mark from = mark();
    MB m = pastWall(a, b);
    static const char *band[] = {"THE POTHOLES", "BLACK SQUIRREL", "OTHER LONDON", "TRAIN AT RICHMOND", "WET MITTENS", "LAKE EFFECT", "THE DETOURS", "CORN MAZE"};
    static const unsigned back[] = {0xf0e6c8, 0xe8d23c, 0xe27a9a, 0xf2f0ea, 0x7ec0c8, 0xe88a3a, 0xb8d070, 0x1c1c20};
    Rng r(83);
    for (float x0 : {1.0f, 10.6f})
      for (int i = 0; i < 9; i++) {
        const float w = r.r(.42f, .58f), h = w * 1.4f, x = x0 + (i % 3) * .62f + r.r(-.08f, .08f), y = 1.0f + (i / 3) * .62f + r.r(-.06f, .06f), z = .09f + i * .004f;
        const int k = r.i(8), n = r.i(8);
        m.st = S(back[k], M_PLAIN, .9f);
        flatWall(m, x, x + w, y, y + h, z);
        cardPicture(m, x + w * .5f, y + h * .62f, w * .72f, h * .4f, z + .0015f, 900 + i * 7 + (int)(x0 * 3));
        shopName(m, band[n], n % 3 == 0 ? 11 : n % 3 == 1 ? 2 : 14, x + w * .5f, y + h * .24f, z + .003f, w * .9f, h * .2f, k == 7 ? 0xf0e6c8 : 0x1c1c20, 0);
        m.st = S(k == 7 ? 0xd0c8b0 : 0x4a4a48, M_PLAIN, .9f);
        flatWall(m, x + w * .2f, x + w * .8f, y + h * .07f, y + h * .1f, z + .003f);
      }
    raise(from, gTown.lift(c.x, c.y));
  }
  // York at Talbot: where the coaches go from. A timetable on two feet, a bench, somebody's idea of a farewell.
  void pastCoaches() {
    const vec2 a{-80.4f, 334.7f}, b{-106.6f, 343.3f}, c = (a + b) * .5f;
    const Mark from = mark();
    MB m = pastWall(a, b);
    const float x = 4.6f;
    m.st = S(0x2a2e32, M_METAL, .5f, 0, .3f);
    for (float q : {x - .95f, x + .87f}) m.bbox({q, -.3f, 1.0f}, {q + .08f, 2.35f, 1.08f});
    m.bbox({x - .87f, .95f, 1.01f}, {x + .87f, 2.3f, 1.07f});
    m.st = S(0xf0eee4, M_PLAIN, .6f, .05f);
    flatWall(m, x - .82f, x + .82f, 1.0f, 2.0f, 1.075f);
    shopName(m, "COACHES", 2, x, 2.15f, 1.08f, 1.2f, .17f, 0xf2c84a, .05f, false);
    static const char *to[] = {"TORONTO", "KITCHENER", "HAMILTON", "WINDSOR", "SARNIA"};
    for (int i = 0; i < 5; i++) {
      shopName(m, to[i], 2, x - .42f, 1.89f - i * .19f, 1.08f, .66f, .11f, 0x1c2430, 0, false);
      m.st = S(0x5a6068, M_PLAIN, .7f);
      for (int k = 0; k < 4; k++) flatWall(m, x + .08f + k * .18f, x + .21f + k * .18f, 1.86f - i * .19f, 1.91f - i * .19f, 1.078f);
    }
    const vec3 p = xform(m.X, {x, 0, 1.04f});
    solid(SOL_BOX, {p.x, 0, p.z}, {.95f, 0, .05f}, atan2f(m.X.m[2], m.X.m[0]), CURB, CURB + 2.35f, CURB + 2.35f, SF_METAL);
    raise(from, gTown.lift(c.x, c.y));
  }
  // The old gravel pit: a ring of stones, logs round it, what was left lying. On some nights there is more, see remember.h.
  static const std::vector<vec3> &pitLogs() {  // from the fire: x, z and the way it lies
    static const std::vector<vec3> l = {{2.9f, .3f, 1.6f}, {-.6f, 3.0f, .1f}, {-2.9f, -.7f, 1.4f}, {.8f, -3.1f, -.35f}};
    return l;
  }
  static const std::vector<vec3> &pitCars() {  // from the fire: x, z and which way they stand
    static const std::vector<vec3> l = {{9.5f, 2.2f, 2.7f}, {10.2f, -4.2f, 2.95f}, {6.8f, 8.6f, 2.2f}};
    return l;
  }
  static bool pitClear(vec2 p) {  // no tree there
    const vec2 q{p.x - PIT_X, p.y - PIT_Z};
    if (len(q) < 5.6f) return true;
    for (vec3 c : pitCars())
      if (len(q - vec2{c.x, c.y}) < 3.4f) return true;
    return false;
  }
  void pastPit() {
    const vec2 o{PIT_X, PIT_Z};
    const Mark flat_ = mark();
    MB g = mb();
    disc3(g, o, 3.9f, .02f, S(0x7c7058, M_PLAIN, .95f)), disc3(g, o, .95f, .035f, S(0x201d1b, M_PLAIN, .95f));
    drape(flat_);
    Rng r(519);
    for (int i = 0; i < 13; i++) {
      const float a = TAU * i / 13 + r.r(-.08f, .08f), k = r.r(.12f, .19f), x = o.x + cosf(a) * .92f, z = o.y + sinf(a) * .92f;
      const Mark b = mark();
      MB m = mb();
      m.st = S(mix3(0x4c4844, 0x8c867c, r.f()), M_ROCK, .95f, 0, .3f);
      m.ball({x, CURB + k * .45f, z}, {k * 1.2f, k * .8f, k}, 7, 5);
      raise(b, gTown.lift(x, z));
    }
    for (int i = 0; i < 6; i++) {  // charred ends
      const float a = i * 1.1f;
      const Mark b = mark();
      MB m = mb();
      m.st = S(0x241f1c, M_WOOD, .95f);
      m.cyl({o.x + cosf(a) * .62f, CURB + .06f, o.y + sinf(a) * .62f}, {o.x - cosf(a) * .1f, CURB + .3f, o.y - sinf(a) * .1f}, .06f, .05f, 6);
      raise(b, gTown.lift(o.x, o.y));
    }
    for (vec3 q : pitLogs()) {
      const float x = o.x + q.x, z = o.y + q.y, L = 1.15f;
      const vec3 d{cosf(q.z), 0, sinf(q.z)};
      const float a = gTown.lift(x - d.x * L, z - d.z * L), b = gTown.lift(x + d.x * L, z + d.z * L);
      MB m = mb();
      m.st = S(0x5c4a38, M_WOOD, .9f);
      m.cyl({x - d.x * L, CURB + a + .2f, z - d.z * L}, {x + d.x * L, CURB + b + .2f, z + d.z * L}, .23f, .21f, 9);
      const float y = (a + b) * .5f;
      solid(SOL_BOX, {x, 0, z}, {L, 0, .2f}, q.z, CURB + y - .5f, CURB + y + .42f, CURB + y + .42f, SF_WOOD);
    }
    for (int i = 0; i < 9; i++) {
      const float a = r.r(0, TAU), k = r.r(1.4f, 4.6f), x = o.x + cosf(a) * k, z = o.y + sinf(a) * k, w = r.r(0, TAU);
      const Mark b = mark();
      MB m = mb();
      m.st = S(i % 3 == 0 ? 0xb8bcc0 : i % 3 == 1 ? 0x2a62a0 : 0x6a3a1c, M_METAL, .35f, 0, .4f);
      m.cyl({x, CURB + .035f, z}, {x + cosf(w) * .12f, CURB + .035f, z + sinf(w) * .12f}, .033f, .033f, 7);
      raise(b, gTown.lift(x, z));
    }
    emit.push_back({E_BONFIRE, {o.x, CURB + gTown.lift(o.x, o.y) + .2f, o.y}});
  }
  static void disc3(MB &m, vec2 c, float r, float y, Finish f) {
    m.st = f;
    for (int i = 0; i < 24; i++) {
      const float a = TAU * i / 24, b = TAU * (i + 1) / 24;
      m.quad({c.x, CURB + y, c.y}, {c.x, CURB + y, c.y}, {c.x + r * cosf(b), CURB + y, c.y + r * sinf(b)}, {c.x + r * cosf(a), CURB + y, c.y + r * sinf(a)});
    }
  }
  void townPast(const TownTile &t, bool fine) {
    if (!fine || gTown.file != "london-on") return;
    const auto in = [&](float x, float z) { return x >= t.x0 && z >= t.z0 && x < t.x0 + Town::T && z < t.z0 + Town::T; };
    if (in(-720, 5)) pastField();
    if (in(11856, 5505)) pastDriveIn();
    if (in(1466, -651)) pastFrieze();
    if (in(153, -196)) pastGhost({156.9f, -187.5f}, {150.9f, -204.8f}, 4.2f, 2.8f, 8.6f, 6, tPast[1], 0xb8a884);
    if (in(3235, -1303)) pastPlaque();
    if (in(3665, 7165)) pastGardens();
    if (in(-3703, 1943)) pastWonderland();
    if (in(202, 77)) pastPeriscope();
    if (in(257, 172)) pastOffice();
    if (in(-93, 339)) pastCoaches();
    if (in(PIT_X, PIT_Z)) pastPit();
  }
