  // ---- a repair garage one can drive into: things of type "garage" in a city's file. m: middle of the front at its foot, face: out of it. The whole house stands here, its outline is "gone" from the map ----
  // w d eave rise     the front house: width, depth, height of its walls and of the steep roof on them, the ridge along the front
  // front             the front from left to right, "wall:1.8,bay:3.1,win:4.9": metres of wall, garage door, glass with a door in it. doorh: height of the garage doors
  // back              the flat house behind: from:to along the front, depth, height, middle and width of the garage door in its right wall
  // board             the sign, lines apart by "|". pole: across:out of a sign on posts. flags, tubs: across:out,... (tubs with a colour)
  // pad               asphalt, across:out of its corners. rows: of parking lines, across:out of the first, how many, 1 when they stand sideways
  // wall roofcol trim ink    colours
  // map open days busy       see garages(): what src/garage.h needs
  // "across" runs to the right as one looks at the front, 0 in the middle; "out" towards who looks.
  struct Garage {
    struct Bay {
      vec3 mid;  // of the doorway on the ground, in the frame X
      float yaw, w, h, deep;  // the way out, in the world; size of the opening; room behind it
      bool lift = false;      // a car stands in it
    };
    const TownLook *k;
    mat4 X;  // x: out, z: to the left of who looks at it, y 0 on the ground
    vec3 p;
    float yaw;
    std::vector<Bay> bay;
    int from = 8, to = 18, days = 62;  // opening hours; one bit a day, 1 is Sunday
    vec3 at(vec3 q) const { return xform(X, q); }
  };
  static const std::vector<Garage> &garages() {
    static const std::vector<Garage> all = [] {
      std::vector<Garage> o;
      for (auto &q : gTown.thing) {
        const TownLook &k = gTown.looks[q.look];
        if (!k.is("type", "garage")) continue;
        Garage g;
        g.k = &k, g.yaw = q.yaw;
        g.p = {q.p.x, CURB + gTown.lift(q.p.x, q.p.y), q.p.y};
        g.X = mAt(g.p, q.yaw);
        const float w = k.num("w", 17), d = k.num("d", 7), h = k.num("doorh", 2.7f);
        float x = -w * .5f;
        for (auto &e : partList(k.get("front"))) {
          const float n = partNum(e, 1, 3);
          if (e[0] == "bay") g.bay.push_back({{0, 0, -(x + n * .5f)}, q.yaw, n, h, d - .3f});
          x += n;
        }
        for (auto &b : partList(k.get("back"))) g.bay.push_back({{-d - partNum(b, 4, 4), 0, -partNum(b, 1, 0)}, q.yaw - PI * .5f, partNum(b, 5, 3.2f), h + .3f, partNum(b, 1, 0) - partNum(b, 0, 0) - .3f});
        const std::vector<float> t = k.nums("open");
        if (t.size() > 1) g.from = (int)t[0], g.to = (int)t[1];
        g.days = (int)k.num("days", 62);
        const int busy = (int)k.num("busy", 0);  // bits: bays with a car on the lift
        for (size_t i = 0; i < g.bay.size(); i++) g.bay[i].lift = busy >> i & 1;
        o.push_back(g);
      }
      return o;
    }();
    return all;
  }
  // The small garage in the south end of the bandshell, for the cart of who looks after the park: the owner remembers it. The City's aerial photograph of 2026 shows paving up to that wall and
  // KartaView of 2017 no door in the one to the west; which part of the south wall it is in is a guess. As one of garages(), for the door: up from 7 to 19.
  static constexpr float SHED_X = -.2f, SHED_W = 2.5f, SHED_H = 2.3f, SHED_DEEP = 4.6f, SHED_IN = 1.7f;  // middle along the wall, doorway, room behind it and half its width
  inline static int shedHouse = 0;  // for gWrecks
  static const Garage *shed() {
    static const std::vector<Garage> one = [] {
      std::vector<Garage> o;
      if (gTown.file != "london-on") return o;
      const TownTile &t = gTown.get(gTown.ix(14), gTown.iz(-589));
      for (auto &h : t.house) {
        if (h.look < 0 || !gTown.looks[h.look].is("type", "shell")) continue;
        const TownFront T = townFront(h, gTown.looks[h.look]);
        Garage g;
        g.k = nullptr;
        g.yaw = atan2f(T.X.m[2], T.X.m[0]) + PI * .5f;
        g.p = xform(T.X, {SHED_X, 0, T.b});
        g.p.y = h.base + CURB + .01f;
        g.X = mAt(g.p, g.yaw);
        g.bay.push_back({{0, 0, 0}, g.yaw, SHED_W, SHED_H, SHED_DEEP - .3f});
        g.from = 7, g.to = 19, g.days = 127;
        shedHouse = Wrecks::id(t, (int)(&h - t.house.data()));
        o.push_back(g);
      }
      return o;
    }();
    return one.empty() ? nullptr : &one[0];
  }
  static bool shedFloor(vec2 p) {  // concrete there, whatever the map says
    const Garage *s = p.x > 0 && p.x < 40 && p.y > -580 && p.y < -550 ? shed() : nullptr;
    if (!s) return false;
    const vec3 l = qrot(qaxis({0, 1, 0}, s->yaw), vec3{p.x, 0, p.y} - flat(s->p));
    return l.x > -SHED_DEEP && l.x < 2.7f && fabsf(l.z) < SHED_IN + .1f;
  }
  static bool honest(vec3 p) {  // so near a real garage nobody's crime begins
    for (auto &g : garages())
      if (const vec3 d = g.p - p; d.x * d.x + d.z * d.z < 150 * 150) return true;
    return false;
  }
  void townGarage(const mat4 &X, const TownLook &k, bool fine) {
    const float w = k.num("w", 17), d = k.num("d", 7), E = k.num("eave", 3.1f), rise = k.num("rise", 4), dh = k.num("doorh", 2.7f), t = .22f;
    const Finish W_ = S(k.ink("wall", 0xe8e6e0), M_PLAIN, .85f), dark = S(k.ink("trim", 0x24262a), M_PLAIN, .6f), roof = S(k.ink("roofcol", 0x6a2420), M_ROOF, .9f), in = S(0xd4d2ca, M_PLAIN, .9f),
                 slab = S(0x8a8880, M_SIDEWALK, .8f), glassy = S(0x20282c, M_PLAIN, .1f);
    const unsigned ink = k.ink("ink", 0xb02a28);
    const auto wall = [&](vec3 a, vec3 b, Finish f) {  // a piece of wall that holds
      lump(X, a, b, f);
      if (fine) lumpSolid(X, a, b, SF_CONCRETE);
    };
    const auto pad = partList(k.get("pad"));
    if (pad.size() > 2) {
      MB m = mb();
      m.X = X;
      m.st = S(0x55534f, M_ASPHALT, .92f);
      const auto P = [&](size_t i) { return vec3{partNum(pad[i], 1, 0), .02f, (float)-atof(pad[i][0].c_str())}; };
      for (size_t i = 1; i + 1 < pad.size(); i++) {
        const vec3 a = P(0), b = P(i), c = P(i + 1);
        cross(b - a, c - a).y > 0 ? m.quad(a, b, c, c) : m.quad(a, c, b, b);
      }
    }
    if (fine)
      for (auto &q : partList(k.get("rows"))) {
        const float x = (float)atof(q[0].c_str()), z = partNum(q, 1, 0);
        const int n = (int)partNum(q, 2, 4);
        const bool side = partNum(q, 3, 0) > 0;
        for (int i = 0; i <= n; i++) {
          const float s = i * 2.75f;
          side ? lump(X, {z + s - .05f, 0, -x - 5}, {z + s + .05f, .03f, -x}, S(0xd0b04a, M_PAINT, .8f)) : lump(X, {z, 0, -x - s - .05f}, {z + 5, .03f, -x - s + .05f}, S(0xd0b04a, M_PAINT, .8f));
        }
      }
    // the front, and what is behind its doors
    float x = -w * .5f, shop = w * .5f;  // shop: where the workshop ends and the office begins
    MB f = on(X, {0, 0, w * .5f}, {1, 0, 0});
    const auto parts = partList(k.get("front"));
    bool any = false;
    for (auto &e : parts) {
      const float n = partNum(e, 1, 3), a = x, b = x + n;
      x = b;
      const float u = a + w * .5f, v = b + w * .5f;  // along f
      if (e[0] == "bay") {
        any = true, shop = b + .3f;
        wall({-t, dh, -b}, {0, E, -a}, W_);
        f.st = dark;
        f.bbox({u - .06f, 0, -.05f}, {u + .06f, dh + .06f, .05f}, 0), f.bbox({v - .06f, 0, -.05f}, {v + .06f, dh + .06f, .05f}, 0), f.bbox({u, dh - .02f, -.05f}, {v, dh + .08f, .05f}, 0);
      } else if (e[0] == "win") {
        wall({-t, 0, -b}, {-.06f, E, -a}, W_);
        glassWall(f, u, v, .3f, E - .35f, -.05f, 2, 0, E, 11);
        f.st = S(0x9a9c9a, M_PLAIN, .7f);
        f.bbox({u, 0, -.06f}, {v, .32f, 0}, 0);
        f.st = dark;
        f.bbox({u, E - .4f, -.06f}, {v, E, .01f}, 0);
        const float c = u + n * .56f;  // its door
        for (float q : {u + .04f, u + n * .28f, c - .5f, c + .5f, v - .04f}) f.bbox({q - .04f, .1f, -.06f}, {q + .04f, E - .35f, .02f}, 0);
        f.bbox({c - .5f, 2.1f, -.06f}, {c + .5f, 2.17f, .02f}, 0);
        f.st = glassy, f.quad({c - .46f, .1f, .005f}, {c + .46f, .1f, .005f}, {c + .46f, .34f, .005f}, {c - .46f, .34f, .005f});
        f.st = S(0xc8cacc, M_METAL, .3f, 0, .5f), f.bbox({c + .34f, .95f, 0}, {c + .38f, 1.25f, .06f}, 0);
      } else
        wall({-t, 0, -b}, {0, E, -a}, W_);
    }
    wall({-d, 0, w * .5f - t}, {-.05f, E + .08f, w * .5f}, W_), wall({-d, 0, -w * .5f}, {-.05f, E + .08f, -w * .5f + t}, W_), wall({-d, 0, -w * .5f}, {-d + t, E, w * .5f}, W_);
    if (any) {
      if (shop < w * .5f - 1) wall({-d + t, 0, -shop - .15f}, {-t, E, -shop}, in);
      lump(X, {-d + t, -.3f, -shop}, {.05f, .025f, w * .5f - t}, slab);
      MB m = mb();
      m.X = X;
      m.st = in;
      m.quad({-d, E - .02f, w * .5f}, {-d, E - .02f, -shop}, {0, E - .02f, -shop}, {0, E - .02f, w * .5f});  // from below
      if (fine) {
        for (auto &c : {vec4{.62f, .9f, -w * .5f + .9f, 0xa82c24}, vec4{.55f, .95f, -w * .5f + 3.6f, 0x3a5a8a}}) {
          const float z = -c.z, D = -d + t;
          lump(X, {D, 0, z - .8f}, {D + c.x, c.y, z + .8f}, S((unsigned)c.w, M_PLAIN, .4f), 0);  // tool chests along the back wall
          for (int i = 1; i < 4; i++) lump(X, {D + c.x, c.y * i / 4 - .012f, z - .76f}, {D + c.x + .012f, c.y * i / 4 + .012f, z + .76f}, S(0xc8cacc, M_METAL, .4f), 0);
        }
        lump(X, {-d + t, 1.35f, -shop + .3f}, {-d + t + .03f, 2.2f, -shop + 2.6f}, S(0x5a4a38, M_WOOD, .9f), 0);  // tools on a board
        for (int i = 0; i < 9; i++) lump(X, {-d + t + .03f, 1.45f + .07f * (i * 5 % 4), -shop + .45f + i * .23f}, {-d + t + .05f, 2.05f, -shop + .5f + i * .23f}, S(0xb8bcc0, M_METAL, .4f), 0);
      }
    }
    for (auto &g : garages()) {  // lifts, and tubes under the ceiling
      if (g.k != &k) continue;
      for (auto &b : g.bay) {
        const mat4 L = X * mTrans(b.mid) * mYaw(b.yaw - g.yaw);
        const float c = -std::min(b.deep * .5f, 3.2f);
        if (fine) lumpSolid(L, {-.08f, 0, -b.w * .5f}, {.08f, b.h, b.w * .5f}, SF_METAL);  // the leaf, moved by garage.h
        for (float z : {-.7f, .7f}) lump(L, {c - 1.6f, b.h + .1f, z - .05f}, {c + 1.6f, b.h + .16f, z + .05f}, S(0xf4f6ff, M_GLOW, .5f, .35f), 0);
        if (!b.lift) continue;
        for (float s : {-1.f, 1.f}) {
          lump(L, {c - .15f, 0, s * 1.3f - .1f}, {c + .15f, b.h - .15f, s * 1.3f + .1f}, S(0x2a5a9a, M_PLAIN, .5f), 0);
          for (float e : {-.8f, .8f}) lump(L, {c + std::min(0.f, e), LIFT - .02f, s * 1.0f - .25f}, {c + std::max(0.f, e), LIFT + .1f, s * 1.0f + .25f}, S(0xd8b02a, M_PLAIN, .5f), 0);
        }
        if (fine) lumpSolid(L, {c - 2.2f, 0, -1.4f}, {c + 2.2f, b.h, 1.4f}, SF_METAL);
      }
    }
    // the steep roof and its gables of boards
    const mat4 R_ = X * mTrans({-d * .5f, 0, 0}) * mYaw(PI * .5f);
    ridge(R_, -w * .5f, w * .5f, 0, d * .5f, E + .08f, rise, roof, W_, .3f);  // a little higher, or the walls look through
    if (fine) lumpSolid(X, {-d * .75f, E, -w * .5f}, {-d * .25f, E + rise * .5f, w * .5f}, SF_CONCRETE);
    for (float s : {-1.f, 1.f}) {
      const float z = s * w * .5f;
      MB g = on(X, {s < 0 ? 0 : -d, 0, z}, {0, 0, s});
      if (fine) {
        g.st = S(0xb8b8b2, M_PLAIN, .9f);
        for (float y = E + .02f; y < E + rise - .3f; y += .3f) {
          const float h = d * .5f * (1 - (y - E) / rise) - .06f;
          g.bbox({d * .5f - h, y, 0}, {d * .5f + h, y + .025f, .02f}, 16);
        }
      }
      g.st = dark;
      const vec3 top{d * .5f, E + rise + .05f, .17f}, dn{0, -.24f, 0};
      const vec3 l{-.3f, E - .3f * rise / (d * .5f) + .05f, .17f}, r{d + .3f, l.y, .17f};
      g.quad(l + dn, top + dn, top, l), g.quad(top + dn, r + dn, r, top);
    }
    const auto say = [&] {  // the lines of the sign
      std::vector<std::string> o{""};
      for (const char *p = k.get("board"); *p; p++) *p == '|' ? o.push_back("") : o.back().push_back(*p);
      return o;
    }();
    {  // on the gable to the right, over a window
      MB g = on(X, {0, 0, -w * .5f}, {0, 0, -1});
      g.st = dark, g.bbox({1.5f, .95f, -.02f}, {4.1f, 2.45f, .03f}, 16);
      glassWall(g, 1.6f, 4, 1.05f, 2.35f, .04f, 2, 0, E, 17);
      const float c = d * .5f;
      g.st = S(0xf2f0ea, M_PLAIN, .7f), g.bbox({c - 1.75f, E + .1f, 0}, {c + 1.75f, E + 1.25f, .05f}, 16);
      for (size_t i = 0; i < say.size(); i++) shopName(g, say[i].c_str(), 2, c, E + 1.25f - 1.15f * (i + .5f) / say.size(), .06f, 3.2f, i ? .36f : .46f, ink, .06f, false);
      g.st = S(0x9a9c98, M_PLAIN, .7f), g.bbox({c - .75f, E + 1.55f, 0}, {c + .75f, E + 2.6f, .22f}, 16);
      g.st = S(0x1f6a44, M_PLAIN, .4f, .15f), g.quad({c - .7f, E + 2.1f, .225f}, {c + .7f, E + 2.1f, .225f}, {c + .7f, E + 2.55f, .225f}, {c - .7f, E + 2.55f, .225f});
      g.st = S(0xf0f0ea, M_PLAIN, .4f, .2f), g.quad({c - .7f, E + 1.6f, .225f}, {c + .7f, E + 1.6f, .225f}, {c + .7f, E + 2.1f, .225f}, {c - .7f, E + 2.1f, .225f});
      shopName(g, "REPAIRS", 2, c, E + 2.33f, .23f, 1.2f, .26f, 0xf4f4f0, .2f, false), shopName(g, say[0].c_str(), 2, c, E + 1.85f, .23f, 1.2f, .24f, ink, .2f, false);
    }
    {  // the box of light over the first door
      const float z = .55f;
      lump(X, {-.2f, E - .05f, w * .5f - 4.3f}, {z, E + .85f, w * .5f - .8f}, S(0x9a9c98, M_PLAIN, .7f), 0);
      MB b = on(X, {z + .01f, E, w * .5f - .8f}, {1, 0, 0});
      b.st = S(0x1f6a44, M_PLAIN, .4f, .2f), b.quad({.05f, 0, 0}, {1.35f, 0, 0}, {1.35f, .8f, 0}, {.05f, .8f, 0});
      b.st = S(0xf0f0ea, M_PLAIN, .4f, .25f), b.quad({1.35f, 0, 0}, {3.45f, 0, 0}, {3.45f, .8f, 0}, {1.35f, .8f, 0});
      shopName(b, "REPAIRS", 2, .7f, .4f, .01f, 1.15f, .3f, 0xf4f4f0, .25f, false);
      for (size_t i = 0; i < say.size(); i++) shopName(b, say[i].c_str(), 2, 2.4f, .8f - .8f * (i + .5f) / say.size(), .01f, 1.95f, .32f, ink, .25f, false);
    }
    for (auto &q : partList(k.get("back"))) {  // the flat house behind
      const float a = (float)atof(q[0].c_str()), b = partNum(q, 1, 0), D = partNum(q, 2, 7), H = partNum(q, 3, 5), c = d + partNum(q, 4, 4), hw = partNum(q, 5, 3.2f) * .5f, h = dh + .3f;
      wall({-d - D, 0, -a - t}, {-d, H, -a}, W_), wall({-d - D, 0, -b}, {-d - D + t, H, -a}, W_), wall({-d - t, E, -b}, {-d, H, -a}, W_);
      wall({-c + hw, 0, -b}, {-d, H, -b + t}, W_), wall({-d - D, 0, -b}, {-c - hw, H, -b + t}, W_), wall({-c - hw, h, -b}, {-c + hw, H, -b + t}, W_);
      lump(X, {-d - D, H - .3f, -b}, {-d, H - .12f, -a}, S(0x9a978e, M_ROOF, .9f), 0);
      lump(X, {-d - D - .04f, H - .08f, -b - .04f}, {-d, H + .04f, -b + t}, dark, 0), lump(X, {-d - D - .04f, H - .08f, -b}, {-d - D + t, H + .04f, -a + .04f}, dark, 0), lump(X, {-d - D, H - .08f, -a - t}, {-d, H + .04f, -a + .04f}, dark, 0);
      lump(X, {-d - D, -.3f, -b - .05f}, {-d, .025f, -a}, slab);
      MB m = mb();
      m.X = X, m.st = in;
      m.quad({-d - D, H - .31f, -a}, {-d - D, H - .31f, -b}, {-d, H - .31f, -b}, {-d, H - .31f, -a});
      MB g = on(X, {-c + hw, 0, -b}, {0, 0, -1});
      g.st = dark;
      g.bbox({-.06f, 0, -.05f}, {.06f, h + .06f, .05f}, 0), g.bbox({2 * hw - .06f, 0, -.05f}, {2 * hw + .06f, h + .06f, .05f}, 0), g.bbox({0, h - .02f, -.05f}, {2 * hw, h + .08f, .05f}, 0);
      if (fine) lumpSolid(X, {-d - D, H - .3f, -b}, {-d, H, -a}, SF_CONCRETE);
    }
    for (auto &q : partList(k.get("pole"))) {  // the sign on two posts, seen along the street
      const float z = -(float)atof(q[0].c_str()), o = partNum(q, 1, 15);
      for (float s : {-.75f, .75f}) wall({o + s - .06f, 0, z - .06f}, {o + s + .06f, 4.9f, z + .06f}, dark);
      lump(X, {o - .7f, 2.3f, z - .06f}, {o + .7f, 4.8f, z + .06f}, S(0xf4f3ee, M_PLAIN, .6f), 0);
      for (float s : {-1.f, 1.f}) {
        MB m = on(X, {o, 0, z + s * .07f}, {0, 0, s});
        std::vector<std::string> word{""};  // one below the other
        for (const char *p = k.get("board"); *p; p++) *p == '|' || *p == ' ' ? word.push_back("") : word.back().push_back(*p);
        for (size_t i = 0; i < word.size(); i++) shopName(m, word[i].c_str(), 2, 0, 4.7f - 2.3f * (i + .5f) / word.size(), .01f, 1.25f, .62f, i ? ink : 0x24346a, .08f, false);
      }
    }
    if (!fine) return;
    for (vec3 q : {vec3{.5f, E + .1f, w * .12f}, vec3{.5f, E + .1f, -w * .3f}, vec3{-d * .5f, E + 2.9f, -w * .5f - .5f}}) {  // lamps under the eaves and over the sign
      lump(X, q - vec3{.12f, .06f, .12f}, q + vec3{.12f, 0, .12f}, S(0xfff2d8, M_GLOW, .5f, .5f), 0);
      lights.push_back({xform(X, q - vec3{0, .25f, 0}), vec3{1, .9f, .72f} * 2.4f, 9, {0, 0, 0}, 0});
    }
    for (auto &q : partList(k.get("flags"))) {
      const float z = -(float)atof(q[0].c_str()), o = partNum(q, 1, 15);
      wall({o - .04f, 0, z - .04f}, {o + .04f, 5.6f, z + .04f}, S(0xd8d8d4, M_METAL, .4f, 0, .4f));
      for (float s : {-1.f, 1.f}) {
        MB m = on(X, {o, 0, z + s * .015f}, {0, 0, s});
        const float r = s > 0 ? 1 : -1;  // both sides of one cloth
        for (int i = 0; i < 3; i++) {
          const float a = .05f + (i ? i == 1 ? .4f : 1.2f : 0), b = .05f + (i ? i == 1 ? 1.2f : 1.6f : .4f);
          m.st = S(i == 1 ? 0xf2f0ea : 0xc8242c, M_CLOTH, .9f);
          m.quad({std::min(a * r, b * r), 4.6f, 0}, {std::max(a * r, b * r), 4.6f, 0}, {std::max(a * r, b * r), 5.45f, 0}, {std::min(a * r, b * r), 5.45f, 0});
        }
        m.st = S(0xc8242c, M_CLOTH, .9f), lozenge(m, .85f * r, 5.02f, .2f, .28f, .005f);
      }
    }
    for (auto &q : partList(k.get("tubs"))) {
      const float z = -(float)atof(q[0].c_str()), o = partNum(q, 1, 15);
      wall({o - .3f, 0, z - .3f}, {o + .3f, .4f, z + .3f}, S(partInk(q, 2, 0xc8a02a), M_PLAIN, .7f));
      MB m = mb();
      m.X = X, m.st = S(0x4a6a34, M_PLAIN, .9f);
      m.ball({o, .5f, z}, {.3f, .2f, .3f}, 8, 5);
      for (int i = 0; i < 9; i++) lump(X, {o - .2f + .05f * (i * 5 % 9), .58f + .03f * (i % 3), z - .2f + .05f * i}, {o - .13f + .05f * (i * 5 % 9), .68f + .03f * (i % 3), z - .13f + .05f * i}, S(i & 1 ? 0xe8485a : 0xf0c83a, M_PLAIN, .8f), 0);
    }
  }
  static constexpr float LIFT = .95f;  // how high a car stands on the lift
